#pragma once

#include "feed/feed_source.hpp"
#include <fstream>
#include <string>

namespace mdp {

/// Reads raw feed events from a CSV file.
/// Expected CSV format: venue,venue_symbol,type(T/Q/B),timestamp_ns,payload
class CsvFeedSource : public IFeedSource {
public:
    explicit CsvFeedSource(const std::string& path);

    bool next(RawFeedEvent& out) override;

private:
    std::ifstream file_;
};

} // namespace mdp
