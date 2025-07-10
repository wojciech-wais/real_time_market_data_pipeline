#pragma once

#include "core/events.hpp"
#include "window/circular_buffer.hpp"
#include <unordered_map>

namespace mdp {

class RollingWindowStore {
public:
    void on_event(const NormalizedEvent& ev);

    const CircularBuffer<TradeEvent, 4096>& trades(InstrumentId id) const;
    const CircularBuffer<L1QuoteEvent, 4096>& quotes(InstrumentId id) const;

private:
    std::unordered_map<InstrumentId, CircularBuffer<TradeEvent, 4096>> trades_;
    std::unordered_map<InstrumentId, CircularBuffer<L1QuoteEvent, 4096>> quotes_;

    static const CircularBuffer<TradeEvent, 4096> empty_trades_;
    static const CircularBuffer<L1QuoteEvent, 4096> empty_quotes_;
};

} // namespace mdp
