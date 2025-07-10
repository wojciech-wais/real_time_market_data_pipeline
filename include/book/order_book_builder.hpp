#pragma once

#include "book/order_book_snapshot.hpp"
#include "core/events.hpp"
#include <unordered_map>

namespace mdp {

class OrderBookBuilder {
public:
    static constexpr size_t kMaxLevels = 20;

    void on_event(const NormalizedEvent& ev);

    const OrderBookSnapshot* get_snapshot(InstrumentId id, VenueId venue) const;

private:
    // Key: (uint64_t(venue) << 32) | instrument
    std::unordered_map<uint64_t, OrderBookSnapshot> books_;

    static uint64_t make_key(InstrumentId id, VenueId venue) {
        return (static_cast<uint64_t>(venue) << 32) | id;
    }

    void apply_l1(const L1QuoteEvent& ev);
    void apply_l2(const L2UpdateEvent& ev);

    static void update_side(std::vector<BookLevel>& levels, double price,
                            double size, bool is_bid);
    static void trim_levels(std::vector<BookLevel>& levels, size_t max_levels);
};

} // namespace mdp
