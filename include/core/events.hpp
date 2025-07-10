#pragma once

#include "core/types.hpp"
#include <string>

namespace mdp {

// ── Raw feed events (pre-normalization) ─────────────────────────────

enum class RawEventType : uint8_t {
    Trade,
    Quote,       // top-of-book
    BookUpdate,  // depth L2
};

struct RawFeedEvent {
    VenueId      venue;
    std::string  venue_symbol;  // e.g. "AAPL", "AAPL.NQ"
    RawEventType type;
    Timestamp    recv_ts;       // receive timestamp
    std::string  payload;       // format depends on feed (JSON/CSV/synthetic)
};

// ── Normalized events ───────────────────────────────────────────────

enum class NormalizedEventType : uint8_t {
    Trade,
    L1Quote,   // best bid/ask
    L2Update,  // depth update
};

struct TradeEvent {
    InstrumentId id;
    VenueId      venue;
    double       price;
    double       quantity;
    Timestamp    ts;
};

struct L1QuoteEvent {
    InstrumentId id;
    VenueId      venue;
    double       best_bid;
    double       best_ask;
    double       best_bid_size;
    double       best_ask_size;
    Timestamp    ts;
};

struct L2UpdateEvent {
    InstrumentId id;
    VenueId      venue;
    bool         is_bid;
    double       price;
    double       size;  // size at level after update
    Timestamp    ts;
};

struct NormalizedEvent {
    NormalizedEventType type;
    union {
        TradeEvent   trade;
        L1QuoteEvent l1;
        L2UpdateEvent l2;
    };
};

} // namespace mdp
