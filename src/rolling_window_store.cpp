#include "window/rolling_window_store.hpp"

namespace mdp {

const CircularBuffer<TradeEvent, 4096> RollingWindowStore::empty_trades_;
const CircularBuffer<L1QuoteEvent, 4096> RollingWindowStore::empty_quotes_;

void RollingWindowStore::on_event(const NormalizedEvent& ev) {
    switch (ev.type) {
        case NormalizedEventType::Trade:
            trades_[ev.trade.id].push(ev.trade);
            break;
        case NormalizedEventType::L1Quote:
            quotes_[ev.l1.id].push(ev.l1);
            break;
        case NormalizedEventType::L2Update:
            // L2 updates are handled by OrderBookBuilder, not stored here
            break;
    }
}

const CircularBuffer<TradeEvent, 4096>& RollingWindowStore::trades(InstrumentId id) const {
    auto it = trades_.find(id);
    if (it == trades_.end()) return empty_trades_;
    return it->second;
}

const CircularBuffer<L1QuoteEvent, 4096>& RollingWindowStore::quotes(InstrumentId id) const {
    auto it = quotes_.find(id);
    if (it == quotes_.end()) return empty_quotes_;
    return it->second;
}

} // namespace mdp
