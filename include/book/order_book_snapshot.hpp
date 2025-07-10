#pragma once

#include "core/types.hpp"
#include <vector>

namespace mdp {

struct BookLevel {
    double price;
    double quantity;
};

struct OrderBookSnapshot {
    InstrumentId id;
    VenueId      venue;
    std::vector<BookLevel> bids;  // sorted descending by price
    std::vector<BookLevel> asks;  // sorted ascending by price
    Timestamp    ts;

    double best_bid() const { return bids.empty() ? 0.0 : bids.front().price; }
    double best_ask() const { return asks.empty() ? 0.0 : asks.front().price; }
    double mid_price() const {
        double bb = best_bid(), ba = best_ask();
        if (bb == 0.0 || ba == 0.0) return bb + ba;
        return (bb + ba) / 2.0;
    }
    double spread() const { return best_ask() - best_bid(); }
};

} // namespace mdp
