#include "config/symbol_mapper.hpp"
#include "normalize/normalizer.hpp"
#include <gtest/gtest.h>

using namespace mdp;

class NormalizerTest : public ::testing::Test {
protected:
    void SetUp() override {
        mapper_.add_instrument({1, "AAPL", "AAPL", 1, 0.01});
        mapper_.add_instrument({2, "MSFT", "MSFT", 1, 0.01});
    }

    SymbolMapper mapper_;
};

TEST_F(NormalizerTest, NormalizeTrade) {
    Normalizer normalizer(mapper_);

    RawFeedEvent raw;
    raw.venue = 1;
    raw.venue_symbol = "AAPL";
    raw.type = RawEventType::Trade;
    raw.recv_ts = 1000000;
    raw.payload = "150.25,100";

    NormalizedEvent out;
    ASSERT_TRUE(normalizer.normalize(raw, out));
    EXPECT_EQ(out.type, NormalizedEventType::Trade);
    EXPECT_EQ(out.trade.id, 1u);
    EXPECT_EQ(out.trade.venue, 1);
    EXPECT_DOUBLE_EQ(out.trade.price, 150.25);
    EXPECT_DOUBLE_EQ(out.trade.quantity, 100.0);
    EXPECT_EQ(out.trade.ts, 1000000u);
}

TEST_F(NormalizerTest, NormalizeQuote) {
    Normalizer normalizer(mapper_);

    RawFeedEvent raw;
    raw.venue = 1;
    raw.venue_symbol = "MSFT";
    raw.type = RawEventType::Quote;
    raw.recv_ts = 2000000;
    raw.payload = "300.10,300.20,500,600";

    NormalizedEvent out;
    ASSERT_TRUE(normalizer.normalize(raw, out));
    EXPECT_EQ(out.type, NormalizedEventType::L1Quote);
    EXPECT_EQ(out.l1.id, 2u);
    EXPECT_DOUBLE_EQ(out.l1.best_bid, 300.10);
    EXPECT_DOUBLE_EQ(out.l1.best_ask, 300.20);
    EXPECT_DOUBLE_EQ(out.l1.best_bid_size, 500.0);
    EXPECT_DOUBLE_EQ(out.l1.best_ask_size, 600.0);
}

TEST_F(NormalizerTest, NormalizeBookUpdate) {
    Normalizer normalizer(mapper_);

    RawFeedEvent raw;
    raw.venue = 1;
    raw.venue_symbol = "AAPL";
    raw.type = RawEventType::BookUpdate;
    raw.recv_ts = 3000000;
    raw.payload = "1,149.90,200";

    NormalizedEvent out;
    ASSERT_TRUE(normalizer.normalize(raw, out));
    EXPECT_EQ(out.type, NormalizedEventType::L2Update);
    EXPECT_EQ(out.l2.id, 1u);
    EXPECT_TRUE(out.l2.is_bid);
    EXPECT_DOUBLE_EQ(out.l2.price, 149.90);
    EXPECT_DOUBLE_EQ(out.l2.size, 200.0);
}

TEST_F(NormalizerTest, RejectUnknownSymbol) {
    Normalizer normalizer(mapper_);

    RawFeedEvent raw;
    raw.venue = 1;
    raw.venue_symbol = "UNKNOWN";
    raw.type = RawEventType::Trade;
    raw.recv_ts = 1000;
    raw.payload = "100.0,50";

    NormalizedEvent out;
    EXPECT_FALSE(normalizer.normalize(raw, out));
}

TEST_F(NormalizerTest, RejectBadPayload) {
    Normalizer normalizer(mapper_);

    RawFeedEvent raw;
    raw.venue = 1;
    raw.venue_symbol = "AAPL";
    raw.type = RawEventType::Trade;
    raw.recv_ts = 1000;
    raw.payload = "garbage";

    NormalizedEvent out;
    EXPECT_FALSE(normalizer.normalize(raw, out));
}
