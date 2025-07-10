#pragma once

#include "core/types.hpp"
#include <string>

namespace mdp {

struct InstrumentConfig {
    InstrumentId id;
    std::string  symbol;        // canonical symbol e.g. "AAPL"
    std::string  venue_symbol;  // per venue e.g. "AAPL.NQ"
    VenueId      venue;
    double       tick_size;
};

} // namespace mdp
