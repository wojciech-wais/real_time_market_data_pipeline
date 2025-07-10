#pragma once

#include "core/events.hpp"
#include "core/types.hpp"
#include <unordered_map>
#include <vector>

namespace mdp {

struct OHLCBar {
    InstrumentId id;
    Timestamp    start_ts;
    Timestamp    end_ts;
    double       open;
    double       high;
    double       low;
    double       close;
    double       volume;
};

class OHLCBuilder {
public:
    explicit OHLCBuilder(uint64_t bar_ns);

    void on_trade(const TradeEvent& trade);

    /// Return all completed bars and remove them from internal state.
    std::vector<OHLCBar> flush_ready_bars();

private:
    uint64_t bar_ns_;

    struct BarState {
        OHLCBar bar;
        bool    active = false;
    };

    std::unordered_map<InstrumentId, BarState> current_bars_;
    std::vector<OHLCBar> completed_bars_;

    Timestamp bar_start(Timestamp ts) const {
        return (ts / bar_ns_) * bar_ns_;
    }
};

} // namespace mdp
