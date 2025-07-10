#include "pipeline/pipeline.hpp"
#include <chrono>
#include <cstring>
#include <thread>

namespace mdp {

Pipeline::Pipeline(std::vector<std::unique_ptr<IFeedSource>> sources,
                   SymbolMapper mapper)
    : sources_(std::move(sources))
    , mapper_(std::move(mapper))
    , normalizer_(mapper_)
    , queue_(std::make_unique<Queue>())
{}

void Pipeline::add_sink(std::unique_ptr<IEventSink> sink) {
    sinks_.push_back(std::move(sink));
}

void Pipeline::add_ohlc_builder(std::unique_ptr<OHLCBuilder> builder) {
    ohlc_builders_.push_back(std::move(builder));
}

Pipeline::QueuedRawEvent Pipeline::to_queued(const RawFeedEvent& raw) {
    QueuedRawEvent q{};
    q.venue = raw.venue;
    q.type = raw.type;
    q.recv_ts = raw.recv_ts;

    size_t sym_len = std::min(raw.venue_symbol.size(), sizeof(q.venue_symbol) - 1);
    std::memcpy(q.venue_symbol, raw.venue_symbol.c_str(), sym_len);
    q.venue_symbol[sym_len] = '\0';

    size_t pay_len = std::min(raw.payload.size(), sizeof(q.payload) - 1);
    std::memcpy(q.payload, raw.payload.c_str(), pay_len);
    q.payload[pay_len] = '\0';

    return q;
}

RawFeedEvent Pipeline::from_queued(const QueuedRawEvent& q) {
    RawFeedEvent raw;
    raw.venue = q.venue;
    raw.venue_symbol = q.venue_symbol;
    raw.type = q.type;
    raw.recv_ts = q.recv_ts;
    raw.payload = q.payload;
    return raw;
}

void Pipeline::run() {
    std::thread ingestion(&Pipeline::ingestion_thread, this);
    std::thread processing(&Pipeline::processing_thread, this);

    ingestion.join();
    processing.join();
}

void Pipeline::stop() {
    stop_requested_.store(true, std::memory_order_release);
}

std::vector<OHLCBar> Pipeline::flush_ohlc_bars() {
    std::vector<OHLCBar> all;
    for (auto& builder : ohlc_builders_) {
        auto bars = builder->flush_ready_bars();
        all.insert(all.end(), bars.begin(), bars.end());
    }
    return all;
}

void Pipeline::ingestion_thread() {
    RawFeedEvent raw;
    for (auto& source : sources_) {
        while (!stop_requested_.load(std::memory_order_acquire) && source->next(raw)) {
            auto queued = to_queued(raw);
            // Spin until we can push (back-pressure)
            while (!queue_->try_push(queued)) {
                if (stop_requested_.load(std::memory_order_acquire)) {
                    ingestion_done_.store(true, std::memory_order_release);
                    return;
                }
                std::this_thread::yield();
            }
            stats_.events_ingested.fetch_add(1, std::memory_order_relaxed);
        }
    }
    ingestion_done_.store(true, std::memory_order_release);
}

void Pipeline::processing_thread() {
    QueuedRawEvent queued;

    while (true) {
        if (queue_->try_pop(queued)) {
            RawFeedEvent raw = from_queued(queued);

            auto t0 = std::chrono::high_resolution_clock::now();

            NormalizedEvent normalized;
            if (!normalizer_.normalize(raw, normalized)) {
                stats_.events_dropped.fetch_add(1, std::memory_order_relaxed);
                continue;
            }

            auto t1 = std::chrono::high_resolution_clock::now();

            // Feed to order book builder
            book_builder_.on_event(normalized);

            auto t2 = std::chrono::high_resolution_clock::now();

            // Feed to rolling window store
            window_store_.on_event(normalized);

            // Feed to OHLC builders
            if (normalized.type == NormalizedEventType::Trade) {
                for (auto& builder : ohlc_builders_) {
                    builder->on_trade(normalized.trade);
                }
            }

            // Feed to sinks
            for (auto& sink : sinks_) {
                sink->on_event(normalized);
            }

            auto norm_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
            auto book_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
            stats_.normalize_latency_sum_ns.fetch_add(norm_ns, std::memory_order_relaxed);
            stats_.book_latency_sum_ns.fetch_add(book_ns, std::memory_order_relaxed);
            stats_.events_normalized.fetch_add(1, std::memory_order_relaxed);
        } else {
            if (ingestion_done_.load(std::memory_order_acquire) && queue_->empty()) {
                break;  // All done
            }
            std::this_thread::yield();
        }
    }
}

} // namespace mdp
