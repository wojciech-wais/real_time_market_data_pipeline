#include "book/order_book_builder.hpp"
#include <algorithm>

namespace mdp {

void OrderBookBuilder::on_event(const NormalizedEvent& ev) {
    switch (ev.type) {
        case NormalizedEventType::L1Quote:
            apply_l1(ev.l1);
            break;
        case NormalizedEventType::L2Update:
            apply_l2(ev.l2);
            break;
        case NormalizedEventType::Trade:
            // Trades don't directly update the book
            break;
    }
}

const OrderBookSnapshot* OrderBookBuilder::get_snapshot(InstrumentId id,
                                                         VenueId venue) const {
    auto it = books_.find(make_key(id, venue));
    if (it == books_.end()) return nullptr;
    return &it->second;
}

void OrderBookBuilder::apply_l1(const L1QuoteEvent& ev) {
    uint64_t key = make_key(ev.id, ev.venue);
    auto& book = books_[key];
    book.id = ev.id;
    book.venue = ev.venue;
    book.ts = ev.ts;

    // Set top-of-book: replace level 0 or insert
    if (ev.best_bid_size > 0.0) {
        if (book.bids.empty()) {
            book.bids.push_back({ev.best_bid, ev.best_bid_size});
        } else {
            book.bids[0] = {ev.best_bid, ev.best_bid_size};
        }
    }
    if (ev.best_ask_size > 0.0) {
        if (book.asks.empty()) {
            book.asks.push_back({ev.best_ask, ev.best_ask_size});
        } else {
            book.asks[0] = {ev.best_ask, ev.best_ask_size};
        }
    }
}

void OrderBookBuilder::apply_l2(const L2UpdateEvent& ev) {
    uint64_t key = make_key(ev.id, ev.venue);
    auto& book = books_[key];
    book.id = ev.id;
    book.venue = ev.venue;
    book.ts = ev.ts;

    if (ev.is_bid) {
        update_side(book.bids, ev.price, ev.size, true);
        trim_levels(book.bids, kMaxLevels);
    } else {
        update_side(book.asks, ev.price, ev.size, false);
        trim_levels(book.asks, kMaxLevels);
    }
}

void OrderBookBuilder::update_side(std::vector<BookLevel>& levels,
                                    double price, double size, bool is_bid) {
    // Find existing level at this price
    auto it = std::find_if(levels.begin(), levels.end(),
                           [price](const BookLevel& l) { return l.price == price; });

    if (size <= 0.0) {
        // Remove level
        if (it != levels.end()) {
            levels.erase(it);
        }
        return;
    }

    if (it != levels.end()) {
        // Update existing level
        it->quantity = size;
    } else {
        // Insert new level
        levels.push_back({price, size});
    }

    // Sort: bids descending, asks ascending
    if (is_bid) {
        std::sort(levels.begin(), levels.end(),
                  [](const BookLevel& a, const BookLevel& b) { return a.price > b.price; });
    } else {
        std::sort(levels.begin(), levels.end(),
                  [](const BookLevel& a, const BookLevel& b) { return a.price < b.price; });
    }
}

void OrderBookBuilder::trim_levels(std::vector<BookLevel>& levels, size_t max_levels) {
    if (levels.size() > max_levels) {
        levels.resize(max_levels);
    }
}

} // namespace mdp
