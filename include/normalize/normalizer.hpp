#pragma once

#include "config/symbol_mapper.hpp"
#include "core/events.hpp"

namespace mdp {

class Normalizer {
public:
    explicit Normalizer(const SymbolMapper& symbols);

    /// Parse a RawFeedEvent into a NormalizedEvent.
    /// Returns false if the event cannot be normalized (unknown symbol, bad payload).
    bool normalize(const RawFeedEvent& raw, NormalizedEvent& out);

private:
    const SymbolMapper& symbols_;

    bool parse_trade(const std::string& payload, InstrumentId id,
                     VenueId venue, Timestamp ts, NormalizedEvent& out);
    bool parse_quote(const std::string& payload, InstrumentId id,
                     VenueId venue, Timestamp ts, NormalizedEvent& out);
    bool parse_book_update(const std::string& payload, InstrumentId id,
                           VenueId venue, Timestamp ts, NormalizedEvent& out);
};

} // namespace mdp
