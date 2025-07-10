#include "ohlc/ohlc_builder.hpp"
#include <gtest/gtest.h>

using namespace mdp;

static constexpr uint64_t NS_PER_SEC = 1'000'000'000ULL;

TEST(OHLCBuilder, SingleBar) {
    OHLCBuilder builder(NS_PER_SEC);

    // All trades within the same 1-second window
    Timestamp base = 10 * NS_PER_SEC;
    builder.on_trade({1, 1, 100.0, 10, base});
    builder.on_trade({1, 1, 102.0, 20, base + 100});
    builder.on_trade({1, 1, 98.0,  15, base + 200});
    builder.on_trade({1, 1, 101.0, 25, base + 300});

    auto bars = builder.flush_ready_bars();
    ASSERT_EQ(bars.size(), 1u);

    EXPECT_EQ(bars[0].id, 1u);
    EXPECT_EQ(bars[0].start_ts, base);
    EXPECT_DOUBLE_EQ(bars[0].open, 100.0);
    EXPECT_DOUBLE_EQ(bars[0].high, 102.0);
    EXPECT_DOUBLE_EQ(bars[0].low, 98.0);
    EXPECT_DOUBLE_EQ(bars[0].close, 101.0);
    EXPECT_DOUBLE_EQ(bars[0].volume, 70.0);
}

TEST(OHLCBuilder, MultipleBars) {
    OHLCBuilder builder(NS_PER_SEC);

    Timestamp bar1_start = 10 * NS_PER_SEC;
    Timestamp bar2_start = 11 * NS_PER_SEC;

    builder.on_trade({1, 1, 100.0, 10, bar1_start});
    builder.on_trade({1, 1, 105.0, 20, bar1_start + 500'000'000});

    // This trade starts a new bar, completing the first
    builder.on_trade({1, 1, 110.0, 30, bar2_start});

    auto bars = builder.flush_ready_bars();
    ASSERT_EQ(bars.size(), 2u);

    // First bar
    EXPECT_DOUBLE_EQ(bars[0].open, 100.0);
    EXPECT_DOUBLE_EQ(bars[0].high, 105.0);
    EXPECT_DOUBLE_EQ(bars[0].close, 105.0);
    EXPECT_DOUBLE_EQ(bars[0].volume, 30.0);

    // Second bar (flushed as active)
    EXPECT_DOUBLE_EQ(bars[1].open, 110.0);
    EXPECT_DOUBLE_EQ(bars[1].volume, 30.0);
}

TEST(OHLCBuilder, MultipleInstruments) {
    OHLCBuilder builder(NS_PER_SEC);

    Timestamp base = 10 * NS_PER_SEC;
    builder.on_trade({1, 1, 100.0, 10, base});
    builder.on_trade({2, 1, 200.0, 20, base});

    auto bars = builder.flush_ready_bars();
    ASSERT_EQ(bars.size(), 2u);

    bool found_1 = false, found_2 = false;
    for (const auto& bar : bars) {
        if (bar.id == 1) { found_1 = true; EXPECT_DOUBLE_EQ(bar.open, 100.0); }
        if (bar.id == 2) { found_2 = true; EXPECT_DOUBLE_EQ(bar.open, 200.0); }
    }
    EXPECT_TRUE(found_1);
    EXPECT_TRUE(found_2);
}
