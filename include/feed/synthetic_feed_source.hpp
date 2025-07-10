#pragma once

#include "feed/feed_source.hpp"
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace mdp {

struct SyntheticConfig {
    VenueId venue = 1;
    std::vector<std::string> symbols = {"AAPL", "MSFT", "GOOG"};
    double base_price = 150.0;
    double volatility = 0.001;     // per-tick price change std-dev (fraction)
    size_t max_events = 1'000'000;
    uint64_t seed = 42;
};

/// Generates synthetic market data: random walk trades, quotes, and L2 updates.
class SyntheticFeedSource : public IFeedSource {
public:
    explicit SyntheticFeedSource(const SyntheticConfig& cfg = {});

    bool next(RawFeedEvent& out) override;

private:
    SyntheticConfig cfg_;
    size_t events_generated_ = 0;
    std::mt19937_64 rng_;

    // Per-symbol state
    struct SymbolState {
        double mid_price;
        double spread;
    };
    std::vector<SymbolState> states_;

    Timestamp current_ts_;
    std::uniform_int_distribution<int> type_dist_{0, 2};
    std::uniform_int_distribution<size_t> sym_dist_;
    std::normal_distribution<double> price_dist_{0.0, 1.0};
    std::uniform_int_distribution<int> qty_dist_{1, 1000};
    std::exponential_distribution<double> arrival_dist_{100000.0}; // ~10us mean inter-arrival
};

} // namespace mdp
