#pragma once

#include "book/order_book_builder.hpp"
#include "config/symbol_mapper.hpp"
#include "core/events.hpp"
#include "core/spsc_queue.hpp"
#include "feed/feed_source.hpp"
#include "normalize/normalizer.hpp"
#include "ohlc/ohlc_builder.hpp"
#include "sink/event_sink.hpp"
#include "window/rolling_window_store.hpp"

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

namespace mdp {

struct PipelineStats {
    std::atomic<uint64_t> events_ingested{0};
    std::atomic<uint64_t> events_normalized{0};
    std::atomic<uint64_t> events_dropped{0};
    std::atomic<uint64_t> normalize_latency_sum_ns{0};
    std::atomic<uint64_t> book_latency_sum_ns{0};
};

/// Two-threaded pipeline: ingestion -> normalization/book/window/ohlc/sink.
/// Uses an SPSC queue to connect the two threads.
class Pipeline {
public:
    Pipeline(std::vector<std::unique_ptr<IFeedSource>> sources,
             SymbolMapper mapper);

    void add_sink(std::unique_ptr<IEventSink> sink);
    void add_ohlc_builder(std::unique_ptr<OHLCBuilder> builder);

    /// Run the pipeline (blocks until all sources are exhausted).
    void run();

    /// Request a graceful stop.
    void stop();

    const PipelineStats& stats() const { return stats_; }
    const OrderBookBuilder& book_builder() const { return book_builder_; }
    const RollingWindowStore& window_store() const { return window_store_; }
    std::vector<OHLCBar> flush_ohlc_bars();

private:
    // NormalizedEvent is trivially copyable so we wrap RawFeedEvent data
    // into a queue-friendly struct
    struct QueuedRawEvent {
        VenueId      venue;
        char         venue_symbol[32];
        RawEventType type;
        Timestamp    recv_ts;
        char         payload[256];
    };

    static QueuedRawEvent to_queued(const RawFeedEvent& raw);
    static RawFeedEvent from_queued(const QueuedRawEvent& q);

    void ingestion_thread();
    void processing_thread();

    std::vector<std::unique_ptr<IFeedSource>> sources_;
    SymbolMapper mapper_;
    Normalizer normalizer_;
    OrderBookBuilder book_builder_;
    RollingWindowStore window_store_;
    std::vector<std::unique_ptr<IEventSink>> sinks_;
    std::vector<std::unique_ptr<OHLCBuilder>> ohlc_builders_;

    using Queue = SPSCQueue<QueuedRawEvent, 65536>;
    std::unique_ptr<Queue> queue_;  // heap-allocated (too large for stack)
    std::atomic<bool> ingestion_done_{false};
    std::atomic<bool> stop_requested_{false};

    PipelineStats stats_;
};

} // namespace mdp
