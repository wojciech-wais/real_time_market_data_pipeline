#include "book/order_book_builder.hpp"
#include <gtest/gtest.h>

using namespace mdp;

TEST(OrderBookBuilder, L1Quote) {
    OrderBookBuilder builder;

    NormalizedEvent ev;
    ev.type = NormalizedEventType::L1Quote;
    ev.l1 = {1, 1, 150.0, 150.10, 100, 200, 1000};

    builder.on_event(ev);

    const auto* snap = builder.get_snapshot(1, 1);
    ASSERT_NE(snap, nullptr);
    EXPECT_DOUBLE_EQ(snap->best_bid(), 150.0);
    EXPECT_DOUBLE_EQ(snap->best_ask(), 150.10);
    EXPECT_NEAR(snap->spread(), 0.10, 1e-10);
}

TEST(OrderBookBuilder, L2Updates) {
    OrderBookBuilder builder;

    auto make_l2 = [](InstrumentId id, bool is_bid, double price, double size, Timestamp ts) {
        NormalizedEvent ev;
        ev.type = NormalizedEventType::L2Update;
        ev.l2 = {id, 1, is_bid, price, size, ts};
        return ev;
    };

    // Build a book with multiple levels
    builder.on_event(make_l2(1, true,  100.00, 500, 1));
    builder.on_event(make_l2(1, true,  99.90,  300, 2));
    builder.on_event(make_l2(1, true,  99.80,  200, 3));
    builder.on_event(make_l2(1, false, 100.10, 400, 4));
    builder.on_event(make_l2(1, false, 100.20, 250, 5));

    const auto* snap = builder.get_snapshot(1, 1);
    ASSERT_NE(snap, nullptr);

    // Bids sorted descending
    ASSERT_EQ(snap->bids.size(), 3u);
    EXPECT_DOUBLE_EQ(snap->bids[0].price, 100.00);
    EXPECT_DOUBLE_EQ(snap->bids[1].price, 99.90);
    EXPECT_DOUBLE_EQ(snap->bids[2].price, 99.80);

    // Asks sorted ascending
    ASSERT_EQ(snap->asks.size(), 2u);
    EXPECT_DOUBLE_EQ(snap->asks[0].price, 100.10);
    EXPECT_DOUBLE_EQ(snap->asks[1].price, 100.20);

    EXPECT_DOUBLE_EQ(snap->best_bid(), 100.00);
    EXPECT_DOUBLE_EQ(snap->best_ask(), 100.10);
}

TEST(OrderBookBuilder, L2RemoveLevel) {
    OrderBookBuilder builder;

    auto make_l2 = [](InstrumentId id, bool is_bid, double price, double size, Timestamp ts) {
        NormalizedEvent ev;
        ev.type = NormalizedEventType::L2Update;
        ev.l2 = {id, 1, is_bid, price, size, ts};
        return ev;
    };

    builder.on_event(make_l2(1, true, 100.00, 500, 1));
    builder.on_event(make_l2(1, true, 99.90, 300, 2));

    // Remove a level (size=0)
    builder.on_event(make_l2(1, true, 100.00, 0, 3));

    const auto* snap = builder.get_snapshot(1, 1);
    ASSERT_NE(snap, nullptr);
    ASSERT_EQ(snap->bids.size(), 1u);
    EXPECT_DOUBLE_EQ(snap->bids[0].price, 99.90);
}

TEST(OrderBookBuilder, L2UpdateExistingLevel) {
    OrderBookBuilder builder;

    auto make_l2 = [](InstrumentId id, bool is_bid, double price, double size, Timestamp ts) {
        NormalizedEvent ev;
        ev.type = NormalizedEventType::L2Update;
        ev.l2 = {id, 1, is_bid, price, size, ts};
        return ev;
    };

    builder.on_event(make_l2(1, false, 100.10, 400, 1));
    builder.on_event(make_l2(1, false, 100.10, 800, 2));  // update size

    const auto* snap = builder.get_snapshot(1, 1);
    ASSERT_NE(snap, nullptr);
    ASSERT_EQ(snap->asks.size(), 1u);
    EXPECT_DOUBLE_EQ(snap->asks[0].quantity, 800.0);
}

TEST(OrderBookBuilder, TradeDoesNotAffectBook) {
    OrderBookBuilder builder;

    NormalizedEvent ev;
    ev.type = NormalizedEventType::Trade;
    ev.trade = {1, 1, 150.0, 100, 1000};

    builder.on_event(ev);

    const auto* snap = builder.get_snapshot(1, 1);
    EXPECT_EQ(snap, nullptr);  // trades don't create book entries
}

TEST(OrderBookBuilder, UnknownInstrument) {
    OrderBookBuilder builder;
    EXPECT_EQ(builder.get_snapshot(999, 1), nullptr);
}
