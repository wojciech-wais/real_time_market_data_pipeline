#include "config/symbol_mapper.hpp"
#include <gtest/gtest.h>

using namespace mdp;

TEST(SymbolMapper, AddAndResolve) {
    SymbolMapper mapper;
    mapper.add_instrument({1, "AAPL", "AAPL", 1, 0.01});
    mapper.add_instrument({2, "MSFT", "MSFT.NQ", 1, 0.01});
    mapper.add_instrument({3, "GOOG", "GOOG", 2, 0.01});

    auto id = mapper.resolve(1, "AAPL");
    ASSERT_TRUE(id.has_value());
    EXPECT_EQ(*id, 1u);

    id = mapper.resolve(1, "MSFT.NQ");
    ASSERT_TRUE(id.has_value());
    EXPECT_EQ(*id, 2u);

    id = mapper.resolve(2, "GOOG");
    ASSERT_TRUE(id.has_value());
    EXPECT_EQ(*id, 3u);
}

TEST(SymbolMapper, ResolveUnknown) {
    SymbolMapper mapper;
    mapper.add_instrument({1, "AAPL", "AAPL", 1, 0.01});

    auto id = mapper.resolve(1, "UNKNOWN");
    EXPECT_FALSE(id.has_value());

    // Wrong venue
    id = mapper.resolve(2, "AAPL");
    EXPECT_FALSE(id.has_value());
}

TEST(SymbolMapper, GetInstrument) {
    SymbolMapper mapper;
    mapper.add_instrument({42, "TSLA", "TSLA", 1, 0.05});

    const auto* cfg = mapper.get(42);
    ASSERT_NE(cfg, nullptr);
    EXPECT_EQ(cfg->symbol, "TSLA");
    EXPECT_DOUBLE_EQ(cfg->tick_size, 0.05);

    EXPECT_EQ(mapper.get(999), nullptr);
}
