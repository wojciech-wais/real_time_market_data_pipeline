#include "config/symbol_mapper.hpp"

namespace mdp {

void SymbolMapper::add_instrument(const InstrumentConfig& cfg) {
    venue_map_[make_key(cfg.venue, cfg.venue_symbol)] = cfg.id;
    instruments_[cfg.id] = cfg;
}

std::optional<InstrumentId> SymbolMapper::resolve(VenueId venue,
                                                   const std::string& venue_symbol) const {
    auto it = venue_map_.find(make_key(venue, venue_symbol));
    if (it == venue_map_.end()) return std::nullopt;
    return it->second;
}

const InstrumentConfig* SymbolMapper::get(InstrumentId id) const {
    auto it = instruments_.find(id);
    if (it == instruments_.end()) return nullptr;
    return &it->second;
}

std::string SymbolMapper::make_key(VenueId venue, const std::string& venue_symbol) {
    return std::to_string(venue) + ":" + venue_symbol;
}

} // namespace mdp
