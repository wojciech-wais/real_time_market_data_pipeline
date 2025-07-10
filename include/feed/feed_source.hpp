#pragma once

#include "core/events.hpp"

namespace mdp {

class IFeedSource {
public:
    virtual ~IFeedSource() = default;
    virtual bool next(RawFeedEvent& out) = 0;  // false when done
};

} // namespace mdp
