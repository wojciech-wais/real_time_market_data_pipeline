#include "normalize/normalizer.hpp"
#include <cstring>
#include <sstream>

namespace mdp {

Normalizer::Normalizer(const SymbolMapper& symbols) : symbols_(symbols) {}

bool Normalizer::normalize(const RawFeedEvent& raw, NormalizedEvent& out) {
    auto id_opt = symbols_.resolve(raw.venue, raw.venue_symbol);
    if (!id_opt.has_value()) {
        return false;  // unknown symbol
    }

    InstrumentId id = *id_opt;

    switch (raw.type) {
        case RawEventType::Trade:
            return parse_trade(raw.payload, id, raw.venue, raw.recv_ts, out);
        case RawEventType::Quote:
            return parse_quote(raw.payload, id, raw.venue, raw.recv_ts, out);
        case RawEventType::BookUpdate:
            return parse_book_update(raw.payload, id, raw.venue, raw.recv_ts, out);
    }
    return false;
}

// Payload format for trade: "price,quantity"
bool Normalizer::parse_trade(const std::string& payload, InstrumentId id,
                              VenueId venue, Timestamp ts, NormalizedEvent& out) {
    char* end = nullptr;
    const char* p = payload.c_str();

    double price = std::strtod(p, &end);
    if (end == p || *end != ',') return false;
    p = end + 1;

    double quantity = std::strtod(p, &end);
    if (end == p) return false;

    out.type = NormalizedEventType::Trade;
    out.trade = TradeEvent{id, venue, price, quantity, ts};
    return true;
}

// Payload format for quote: "bid,ask,bid_size,ask_size"
bool Normalizer::parse_quote(const std::string& payload, InstrumentId id,
                              VenueId venue, Timestamp ts, NormalizedEvent& out) {
    char* end = nullptr;
    const char* p = payload.c_str();

    double bid = std::strtod(p, &end);
    if (end == p || *end != ',') return false;
    p = end + 1;

    double ask = std::strtod(p, &end);
    if (end == p || *end != ',') return false;
    p = end + 1;

    double bid_size = std::strtod(p, &end);
    if (end == p || *end != ',') return false;
    p = end + 1;

    double ask_size = std::strtod(p, &end);
    if (end == p) return false;

    out.type = NormalizedEventType::L1Quote;
    out.l1 = L1QuoteEvent{id, venue, bid, ask, bid_size, ask_size, ts};
    return true;
}

// Payload format for book update: "is_bid(0/1),price,size"
bool Normalizer::parse_book_update(const std::string& payload, InstrumentId id,
                                    VenueId venue, Timestamp ts, NormalizedEvent& out) {
    char* end = nullptr;
    const char* p = payload.c_str();

    long is_bid_val = std::strtol(p, &end, 10);
    if (end == p || *end != ',') return false;
    p = end + 1;

    double price = std::strtod(p, &end);
    if (end == p || *end != ',') return false;
    p = end + 1;

    double size = std::strtod(p, &end);
    if (end == p) return false;

    out.type = NormalizedEventType::L2Update;
    out.l2 = L2UpdateEvent{id, venue, is_bid_val != 0, price, size, ts};
    return true;
}

} // namespace mdp
