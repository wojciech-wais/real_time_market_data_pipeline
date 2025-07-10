#include "ohlc/ohlc_builder.hpp"
#include <algorithm>

namespace mdp {

OHLCBuilder::OHLCBuilder(uint64_t bar_ns) : bar_ns_(bar_ns) {}

void OHLCBuilder::on_trade(const TradeEvent& trade) {
    Timestamp bs = bar_start(trade.ts);
    auto& state = current_bars_[trade.id];

    if (!state.active) {
        // Start a new bar
        state.bar.id = trade.id;
        state.bar.start_ts = bs;
        state.bar.end_ts = bs + bar_ns_;
        state.bar.open = trade.price;
        state.bar.high = trade.price;
        state.bar.low = trade.price;
        state.bar.close = trade.price;
        state.bar.volume = trade.quantity;
        state.active = true;
        return;
    }

    // Check if this trade belongs to the current bar
    if (bs != state.bar.start_ts) {
        // The current bar is complete; emit it
        completed_bars_.push_back(state.bar);

        // Start a new bar
        state.bar.start_ts = bs;
        state.bar.end_ts = bs + bar_ns_;
        state.bar.open = trade.price;
        state.bar.high = trade.price;
        state.bar.low = trade.price;
        state.bar.close = trade.price;
        state.bar.volume = trade.quantity;
        return;
    }

    // Update current bar
    state.bar.high = std::max(state.bar.high, trade.price);
    state.bar.low = std::min(state.bar.low, trade.price);
    state.bar.close = trade.price;
    state.bar.volume += trade.quantity;
}

std::vector<OHLCBar> OHLCBuilder::flush_ready_bars() {
    std::vector<OHLCBar> result = std::move(completed_bars_);
    completed_bars_.clear();

    // Also flush all active bars (for end-of-stream)
    for (auto& [id, state] : current_bars_) {
        if (state.active) {
            result.push_back(state.bar);
            state.active = false;
        }
    }

    return result;
}

} // namespace mdp
