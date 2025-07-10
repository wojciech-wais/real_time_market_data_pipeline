#include "window/rolling_window_store.hpp"
#include <gtest/gtest.h>

using namespace mdp;

TEST(RollingWindowStore, StoreTrades) {
    RollingWindowStore store;

    NormalizedEvent ev;
    ev.type = NormalizedEventType::Trade;
    ev.trade = {1, 1, 150.0, 100, 1000};
    store.on_event(ev);

    ev.trade = {1, 1, 151.0, 200, 2000};
    store.on_event(ev);

    const auto& trades = store.trades(1);
    EXPECT_EQ(trades.size(), 2u);
    EXPECT_DOUBLE_EQ(trades[0].price, 150.0);
    EXPECT_DOUBLE_EQ(trades[1].price, 151.0);
}

TEST(RollingWindowStore, StoreQuotes) {
    RollingWindowStore store;

    NormalizedEvent ev;
    ev.type = NormalizedEventType::L1Quote;
    ev.l1 = {2, 1, 300.0, 300.10, 100, 200, 5000};
    store.on_event(ev);

    const auto& quotes = store.quotes(2);
    EXPECT_EQ(quotes.size(), 1u);
    EXPECT_DOUBLE_EQ(quotes[0].best_bid, 300.0);
}

TEST(RollingWindowStore, EmptyForUnknownInstrument) {
    RollingWindowStore store;

    const auto& trades = store.trades(999);
    EXPECT_TRUE(trades.empty());

    const auto& quotes = store.quotes(999);
    EXPECT_TRUE(quotes.empty());
}

TEST(RollingWindowStore, L2EventsNotStored) {
    RollingWindowStore store;

    NormalizedEvent ev;
    ev.type = NormalizedEventType::L2Update;
    ev.l2 = {1, 1, true, 100.0, 500, 1000};
    store.on_event(ev);

    const auto& trades = store.trades(1);
    EXPECT_TRUE(trades.empty());
    const auto& quotes = store.quotes(1);
    EXPECT_TRUE(quotes.empty());
}

TEST(RollingWindowStore, WindowOverflow) {
    RollingWindowStore store;

    // Push more than 4096 trades
    for (size_t i = 0; i < 5000; ++i) {
        NormalizedEvent ev;
        ev.type = NormalizedEventType::Trade;
        ev.trade = {1, 1, 100.0 + i * 0.01, 1.0, static_cast<Timestamp>(i)};
        store.on_event(ev);
    }

    const auto& trades = store.trades(1);
    EXPECT_EQ(trades.size(), 4096u);  // capped at ring buffer size
    // Oldest should be event 904 (5000 - 4096)
    EXPECT_EQ(trades[0].ts, 904u);
}
