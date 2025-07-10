#include "feed/synthetic_feed_source.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace mdp {

SyntheticFeedSource::SyntheticFeedSource(const SyntheticConfig& cfg)
    : cfg_(cfg)
    , rng_(cfg.seed)
    , current_ts_(1'000'000'000'000'000'000ULL)  // ~2001 epoch in ns
    , sym_dist_(0, cfg.symbols.empty() ? 0 : cfg.symbols.size() - 1)
{
    states_.reserve(cfg_.symbols.size());
    for (size_t i = 0; i < cfg_.symbols.size(); ++i) {
        double base = cfg_.base_price * (1.0 + 0.1 * static_cast<double>(i));
        states_.push_back({base, base * 0.001});  // 0.1% spread
    }
}

bool SyntheticFeedSource::next(RawFeedEvent& out) {
    if (events_generated_ >= cfg_.max_events) {
        return false;
    }

    // Advance time by Poisson inter-arrival (in nanoseconds)
    double dt = arrival_dist_(rng_);
    current_ts_ += static_cast<uint64_t>(dt);

    // Pick random symbol
    size_t sym_idx = sym_dist_(rng_);
    auto& state = states_[sym_idx];

    // Random walk on mid-price
    double move = price_dist_(rng_) * cfg_.volatility * state.mid_price;
    state.mid_price = std::max(0.01, state.mid_price + move);

    // Pick event type
    int type_val = type_dist_(rng_);

    out.venue = cfg_.venue;
    out.venue_symbol = cfg_.symbols[sym_idx];
    out.recv_ts = current_ts_;

    std::ostringstream payload;
    payload.precision(6);
    payload << std::fixed;

    switch (type_val) {
        case 0: {
            // Trade
            out.type = RawEventType::Trade;
            double trade_price = state.mid_price + price_dist_(rng_) * state.spread * 0.5;
            int qty = qty_dist_(rng_);
            payload << trade_price << "," << qty;
            break;
        }
        case 1: {
            // Quote (L1)
            out.type = RawEventType::Quote;
            double bid = state.mid_price - state.spread * 0.5;
            double ask = state.mid_price + state.spread * 0.5;
            int bid_sz = qty_dist_(rng_);
            int ask_sz = qty_dist_(rng_);
            payload << bid << "," << ask << "," << bid_sz << "," << ask_sz;
            break;
        }
        case 2: {
            // Book update (L2)
            out.type = RawEventType::BookUpdate;
            bool is_bid = (rng_() % 2) == 0;
            double offset = (1 + static_cast<int>(rng_() % 5)) * state.spread;
            double price = is_bid
                ? state.mid_price - offset
                : state.mid_price + offset;
            int size = qty_dist_(rng_);
            // 10% chance of removal (size=0)
            if (rng_() % 10 == 0) size = 0;
            payload << (is_bid ? 1 : 0) << "," << price << "," << size;
            break;
        }
    }

    out.payload = payload.str();
    ++events_generated_;
    return true;
}

} // namespace mdp
