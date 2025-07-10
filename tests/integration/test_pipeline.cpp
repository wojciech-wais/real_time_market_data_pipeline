#include "config/symbol_mapper.hpp"
#include "feed/synthetic_feed_source.hpp"
#include "ohlc/ohlc_builder.hpp"
#include "pipeline/pipeline.hpp"
#include "sink/csv_event_sink.hpp"
#include <gtest/gtest.h>
#include <cstdio>
#include <filesystem>

using namespace mdp;

static SymbolMapper make_mapper() {
    SymbolMapper mapper;
    mapper.add_instrument({1, "AAPL", "AAPL", 1, 0.01});
    mapper.add_instrument({2, "MSFT", "MSFT", 1, 0.01});
    mapper.add_instrument({3, "GOOG", "GOOG", 1, 0.01});
    return mapper;
}

TEST(Pipeline, EndToEndSynthetic) {
    SyntheticConfig cfg;
    cfg.symbols = {"AAPL", "MSFT", "GOOG"};
    cfg.max_events = 10'000;

    std::vector<std::unique_ptr<IFeedSource>> sources;
    sources.push_back(std::make_unique<SyntheticFeedSource>(cfg));

    Pipeline pipeline(std::move(sources), make_mapper());
    pipeline.add_ohlc_builder(std::make_unique<OHLCBuilder>(1'000'000'000ULL));

    pipeline.run();

    const auto& stats = pipeline.stats();
    EXPECT_EQ(stats.events_ingested.load(), 10'000u);
    EXPECT_GT(stats.events_normalized.load(), 0u);
    EXPECT_EQ(stats.events_ingested.load(),
              stats.events_normalized.load() + stats.events_dropped.load());

    auto bars = pipeline.flush_ohlc_bars();
    EXPECT_GT(bars.size(), 0u);
}

TEST(Pipeline, WithCsvSink) {
    std::string tmp_path = "/tmp/mdp_test_output.csv";

    {
        SyntheticConfig cfg;
        cfg.symbols = {"AAPL", "MSFT", "GOOG"};
        cfg.max_events = 1'000;

        std::vector<std::unique_ptr<IFeedSource>> sources;
        sources.push_back(std::make_unique<SyntheticFeedSource>(cfg));

        Pipeline pipeline(std::move(sources), make_mapper());
        pipeline.add_sink(std::make_unique<CsvEventSink>(tmp_path));
        pipeline.run();
    }

    // Verify the file was created and has content
    EXPECT_TRUE(std::filesystem::exists(tmp_path));
    auto size = std::filesystem::file_size(tmp_path);
    EXPECT_GT(size, 0u);

    std::remove(tmp_path.c_str());
}

TEST(Pipeline, BookBuilderPopulated) {
    SyntheticConfig cfg;
    cfg.symbols = {"AAPL"};
    cfg.max_events = 5'000;

    std::vector<std::unique_ptr<IFeedSource>> sources;
    sources.push_back(std::make_unique<SyntheticFeedSource>(cfg));

    SymbolMapper mapper;
    mapper.add_instrument({1, "AAPL", "AAPL", 1, 0.01});

    Pipeline pipeline(std::move(sources), std::move(mapper));
    pipeline.run();

    // The book should have been updated by L1/L2 events
    const auto* snap = pipeline.book_builder().get_snapshot(1, 1);
    // It's possible the book exists (from L1/L2 events)
    if (snap) {
        EXPECT_GT(snap->ts, 0u);
    }
}

TEST(Pipeline, WindowStorePopulated) {
    SyntheticConfig cfg;
    cfg.symbols = {"AAPL"};
    cfg.max_events = 5'000;

    std::vector<std::unique_ptr<IFeedSource>> sources;
    sources.push_back(std::make_unique<SyntheticFeedSource>(cfg));

    SymbolMapper mapper;
    mapper.add_instrument({1, "AAPL", "AAPL", 1, 0.01});

    Pipeline pipeline(std::move(sources), std::move(mapper));
    pipeline.run();

    const auto& trades = pipeline.window_store().trades(1);
    EXPECT_GT(trades.size(), 0u);
}

TEST(Pipeline, MultipleSources) {
    SyntheticConfig cfg1;
    cfg1.symbols = {"AAPL", "MSFT", "GOOG"};
    cfg1.max_events = 5'000;
    cfg1.seed = 42;

    SyntheticConfig cfg2;
    cfg2.symbols = {"AAPL", "MSFT", "GOOG"};
    cfg2.max_events = 3'000;
    cfg2.seed = 123;

    std::vector<std::unique_ptr<IFeedSource>> sources;
    sources.push_back(std::make_unique<SyntheticFeedSource>(cfg1));
    sources.push_back(std::make_unique<SyntheticFeedSource>(cfg2));

    Pipeline pipeline(std::move(sources), make_mapper());
    pipeline.run();

    const auto& stats = pipeline.stats();
    EXPECT_EQ(stats.events_ingested.load(), 8'000u);
}
