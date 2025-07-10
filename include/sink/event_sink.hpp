#pragma once

#include "core/events.hpp"

namespace mdp {

class IEventSink {
public:
    virtual ~IEventSink() = default;
    virtual void on_event(const NormalizedEvent& ev) = 0;
};

} // namespace mdp
