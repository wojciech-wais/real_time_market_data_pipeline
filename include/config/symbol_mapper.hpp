#pragma once

#include "config/instrument_config.hpp"
#include <optional>
#include <unordered_map>
#include <string>

namespace mdp {

class SymbolMapper {
public:
    void add_instrument(const InstrumentConfig& cfg);

    std::optional<InstrumentId> resolve(VenueId venue,
                                        const std::string& venue_symbol) const;

    const InstrumentConfig* get(InstrumentId id) const;

private:
    // Key: (venue << 56) XOR hash of venue_symbol — but simpler: use string key
    // "venue_id:venue_symbol" -> InstrumentId
    std::unordered_map<std::string, InstrumentId> venue_map_;
    std::unordered_map<InstrumentId, InstrumentConfig> instruments_;

    static std::string make_key(VenueId venue, const std::string& venue_symbol);
};

} // namespace mdp
