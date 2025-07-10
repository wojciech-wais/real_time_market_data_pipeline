#include "config/instrument_config.hpp"
#include "config/symbol_mapper.hpp"
#include "feed/csv_feed_source.hpp"
#include "feed/synthetic_feed_source.hpp"
#include "ohlc/ohlc_builder.hpp"
#include "pipeline/pipeline.hpp"
#include "sink/csv_event_sink.hpp"

#include <chrono>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

static void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog << " [options]\n"
              << "Options:\n"
              << "  --synthetic N       Generate N synthetic events (default: 1000000)\n"
              << "  --csv FILE          Read from CSV file instead of synthetic\n"
              << "  --log FILE          Log normalized events to CSV file\n"
              << "  --ohlc-1s           Enable 1-second OHLC bars\n"
              << "  --ohlc-1m           Enable 1-minute OHLC bars\n"
              << "  --ohlc-log FILE     Write OHLC bars to CSV file\n"
              << "  --help              Show this help\n";
}

int main(int argc, char* argv[]) {
    size_t synthetic_count = 1'000'000;
    std::string csv_file;
    std::string log_file;
    std::string ohlc_log_file;
    bool ohlc_1s = false;
    bool ohlc_1m = false;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--synthetic") == 0 && i + 1 < argc) {
            synthetic_count = std::stoull(argv[++i]);
        } else if (std::strcmp(argv[i], "--csv") == 0 && i + 1 < argc) {
            csv_file = argv[++i];
        } else if (std::strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            log_file = argv[++i];
        } else if (std::strcmp(argv[i], "--ohlc-1s") == 0) {
            ohlc_1s = true;
        } else if (std::strcmp(argv[i], "--ohlc-1m") == 0) {
            ohlc_1m = true;
        } else if (std::strcmp(argv[i], "--ohlc-log") == 0 && i + 1 < argc) {
            ohlc_log_file = argv[++i];
        } else if (std::strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown option: " << argv[i] << "\n";
            print_usage(argv[0]);
            return 1;
        }
    }

    // Set up symbol mapper with default instruments
    mdp::SymbolMapper mapper;
    std::vector<std::string> symbols = {"AAPL", "MSFT", "GOOG"};
    for (size_t i = 0; i < symbols.size(); ++i) {
        mapper.add_instrument({
            static_cast<mdp::InstrumentId>(i + 1),
            symbols[i],
            symbols[i],
            1,  // venue
            0.01
        });
    }

    // Create feed sources
    std::vector<std::unique_ptr<mdp::IFeedSource>> sources;
    if (!csv_file.empty()) {
        sources.push_back(std::make_unique<mdp::CsvFeedSource>(csv_file));
    } else {
        mdp::SyntheticConfig cfg;
        cfg.symbols = symbols;
        cfg.max_events = synthetic_count;
        sources.push_back(std::make_unique<mdp::SyntheticFeedSource>(cfg));
    }

    // Build pipeline
    mdp::Pipeline pipeline(std::move(sources), std::move(mapper));

    // Add sinks
    if (!log_file.empty()) {
        pipeline.add_sink(std::make_unique<mdp::CsvEventSink>(log_file));
    }

    // Add OHLC builders
    constexpr uint64_t NS_PER_SEC = 1'000'000'000ULL;
    if (ohlc_1s) {
        pipeline.add_ohlc_builder(std::make_unique<mdp::OHLCBuilder>(NS_PER_SEC));
    }
    if (ohlc_1m) {
        pipeline.add_ohlc_builder(std::make_unique<mdp::OHLCBuilder>(60 * NS_PER_SEC));
    }

    std::cout << "Starting market data pipeline...\n";
    auto start = std::chrono::high_resolution_clock::now();

    pipeline.run();

    auto end = std::chrono::high_resolution_clock::now();
    double elapsed_s = std::chrono::duration<double>(end - start).count();

    // Print stats
    const auto& stats = pipeline.stats();
    uint64_t ingested = stats.events_ingested.load();
    uint64_t normalized = stats.events_normalized.load();
    uint64_t dropped = stats.events_dropped.load();

    std::cout << "\n=== Pipeline Statistics ===\n";
    std::cout << "Events ingested:    " << ingested << "\n";
    std::cout << "Events normalized:  " << normalized << "\n";
    std::cout << "Events dropped:     " << dropped << "\n";
    std::cout << "Elapsed time:       " << std::fixed << std::setprecision(3) << elapsed_s << " s\n";
    if (elapsed_s > 0) {
        std::cout << "Throughput:         " << static_cast<uint64_t>(ingested / elapsed_s)
                  << " events/sec\n";
    }
    if (normalized > 0) {
        std::cout << "Avg normalize lat:  "
                  << stats.normalize_latency_sum_ns.load() / normalized << " ns\n";
        std::cout << "Avg book update lat:"
                  << stats.book_latency_sum_ns.load() / normalized << " ns\n";
    }

    // Write OHLC bars
    if (!ohlc_log_file.empty()) {
        auto bars = pipeline.flush_ohlc_bars();
        std::ofstream ohlc_file(ohlc_log_file);
        ohlc_file << "instrument_id,start_ts,end_ts,open,high,low,close,volume\n";
        ohlc_file << std::fixed << std::setprecision(6);
        for (const auto& bar : bars) {
            ohlc_file << bar.id << ","
                      << bar.start_ts << ","
                      << bar.end_ts << ","
                      << bar.open << ","
                      << bar.high << ","
                      << bar.low << ","
                      << bar.close << ","
                      << bar.volume << "\n";
        }
        std::cout << "OHLC bars written:  " << bars.size() << " to " << ohlc_log_file << "\n";
    }

    return 0;
}
