#include "config/symbol_mapper.hpp"
#include "feed/synthetic_feed_source.hpp"
#include "normalize/normalizer.hpp"
#include "book/order_book_builder.hpp"
#include "window/rolling_window_store.hpp"
#include "ohlc/ohlc_builder.hpp"
#include "pipeline/pipeline.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <vector>

static void benchmark_single_thread(size_t num_events) {
    std::cout << "\n=== Single-Thread Benchmark (" << num_events << " events) ===\n";

    mdp::SymbolMapper mapper;
    std::vector<std::string> symbols = {"AAPL", "MSFT", "GOOG", "AMZN", "TSLA"};
    for (size_t i = 0; i < symbols.size(); ++i) {
        mapper.add_instrument({
            static_cast<mdp::InstrumentId>(i + 1),
            symbols[i], symbols[i], 1, 0.01
        });
    }

    mdp::SyntheticConfig cfg;
    cfg.symbols = symbols;
    cfg.max_events = num_events;
    mdp::SyntheticFeedSource source(cfg);

    mdp::Normalizer normalizer(mapper);
    mdp::OrderBookBuilder book_builder;
    mdp::RollingWindowStore window_store;
    mdp::OHLCBuilder ohlc_1s(1'000'000'000ULL);

    std::vector<int64_t> norm_latencies;
    std::vector<int64_t> book_latencies;
    norm_latencies.reserve(num_events);
    book_latencies.reserve(num_events);

    mdp::RawFeedEvent raw;
    mdp::NormalizedEvent normalized;
    uint64_t count = 0;
    uint64_t dropped = 0;

    auto wall_start = std::chrono::high_resolution_clock::now();

    while (source.next(raw)) {
        auto t0 = std::chrono::high_resolution_clock::now();

        if (!normalizer.normalize(raw, normalized)) {
            ++dropped;
            continue;
        }

        auto t1 = std::chrono::high_resolution_clock::now();

        book_builder.on_event(normalized);
        window_store.on_event(normalized);
        if (normalized.type == mdp::NormalizedEventType::Trade) {
            ohlc_1s.on_trade(normalized.trade);
        }

        auto t2 = std::chrono::high_resolution_clock::now();

        norm_latencies.push_back(
            std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
        book_latencies.push_back(
            std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count());
        ++count;
    }

    auto wall_end = std::chrono::high_resolution_clock::now();
    double elapsed_s = std::chrono::duration<double>(wall_end - wall_start).count();

    // Sort latencies for percentile calculation
    std::sort(norm_latencies.begin(), norm_latencies.end());
    std::sort(book_latencies.begin(), book_latencies.end());

    auto percentile = [](const std::vector<int64_t>& v, double p) -> int64_t {
        if (v.empty()) return 0;
        size_t idx = static_cast<size_t>(p * v.size());
        if (idx >= v.size()) idx = v.size() - 1;
        return v[idx];
    };

    auto mean = [](const std::vector<int64_t>& v) -> double {
        if (v.empty()) return 0.0;
        return static_cast<double>(std::accumulate(v.begin(), v.end(), int64_t{0})) / v.size();
    };

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Processed:    " << count << " events (" << dropped << " dropped)\n";
    std::cout << "Wall time:    " << elapsed_s << " s\n";
    std::cout << "Throughput:   " << static_cast<uint64_t>(count / elapsed_s) << " events/sec\n";
    std::cout << "\nNormalization latency (ns):\n";
    std::cout << "  Mean:  " << mean(norm_latencies) << "\n";
    std::cout << "  p50:   " << percentile(norm_latencies, 0.50) << "\n";
    std::cout << "  p95:   " << percentile(norm_latencies, 0.95) << "\n";
    std::cout << "  p99:   " << percentile(norm_latencies, 0.99) << "\n";
    std::cout << "\nBook update latency (ns):\n";
    std::cout << "  Mean:  " << mean(book_latencies) << "\n";
    std::cout << "  p50:   " << percentile(book_latencies, 0.50) << "\n";
    std::cout << "  p95:   " << percentile(book_latencies, 0.95) << "\n";
    std::cout << "  p99:   " << percentile(book_latencies, 0.99) << "\n";

    auto bars = ohlc_1s.flush_ready_bars();
    std::cout << "\nOHLC 1s bars generated: " << bars.size() << "\n";
}

static void benchmark_pipeline(size_t num_events) {
    std::cout << "\n=== Multi-Thread Pipeline Benchmark (" << num_events << " events) ===\n";

    mdp::SymbolMapper mapper;
    std::vector<std::string> symbols = {"AAPL", "MSFT", "GOOG", "AMZN", "TSLA"};
    for (size_t i = 0; i < symbols.size(); ++i) {
        mapper.add_instrument({
            static_cast<mdp::InstrumentId>(i + 1),
            symbols[i], symbols[i], 1, 0.01
        });
    }

    mdp::SyntheticConfig cfg;
    cfg.symbols = symbols;
    cfg.max_events = num_events;

    std::vector<std::unique_ptr<mdp::IFeedSource>> sources;
    sources.push_back(std::make_unique<mdp::SyntheticFeedSource>(cfg));

    mdp::Pipeline pipeline(std::move(sources), std::move(mapper));
    pipeline.add_ohlc_builder(std::make_unique<mdp::OHLCBuilder>(1'000'000'000ULL));

    auto start = std::chrono::high_resolution_clock::now();
    pipeline.run();
    auto end = std::chrono::high_resolution_clock::now();

    double elapsed_s = std::chrono::duration<double>(end - start).count();
    const auto& stats = pipeline.stats();
    uint64_t ingested = stats.events_ingested.load();
    uint64_t normalized = stats.events_normalized.load();

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Ingested:     " << ingested << "\n";
    std::cout << "Normalized:   " << normalized << "\n";
    std::cout << "Dropped:      " << stats.events_dropped.load() << "\n";
    std::cout << "Wall time:    " << elapsed_s << " s\n";
    std::cout << "Throughput:   " << static_cast<uint64_t>(ingested / elapsed_s) << " events/sec\n";
    if (normalized > 0) {
        std::cout << "Avg norm lat: "
                  << stats.normalize_latency_sum_ns.load() / normalized << " ns\n";
        std::cout << "Avg book lat: "
                  << stats.book_latency_sum_ns.load() / normalized << " ns\n";
    }

    auto bars = pipeline.flush_ohlc_bars();
    std::cout << "OHLC bars:    " << bars.size() << "\n";
}

int main(int argc, char* argv[]) {
    size_t n = 5'000'000;
    if (argc > 1) {
        n = std::stoull(argv[1]);
    }

    benchmark_single_thread(n);
    benchmark_pipeline(n);

    return 0;
}
