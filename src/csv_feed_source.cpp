#include "feed/csv_feed_source.hpp"
#include <sstream>

namespace mdp {

CsvFeedSource::CsvFeedSource(const std::string& path) : file_(path) {
    if (!file_.is_open()) {
        throw std::runtime_error("CsvFeedSource: cannot open file: " + path);
    }
    // Skip header line
    std::string header;
    std::getline(file_, header);
}

bool CsvFeedSource::next(RawFeedEvent& out) {
    std::string line;
    if (!std::getline(file_, line)) {
        return false;
    }

    // Expected format: venue,venue_symbol,type(T/Q/B),timestamp_ns,payload...
    std::istringstream ss(line);
    std::string token;

    // venue
    if (!std::getline(ss, token, ',')) return false;
    out.venue = static_cast<VenueId>(std::stoi(token));

    // venue_symbol
    if (!std::getline(ss, out.venue_symbol, ',')) return false;

    // type
    if (!std::getline(ss, token, ',')) return false;
    if (token == "T") out.type = RawEventType::Trade;
    else if (token == "Q") out.type = RawEventType::Quote;
    else if (token == "B") out.type = RawEventType::BookUpdate;
    else return false;

    // timestamp_ns
    if (!std::getline(ss, token, ',')) return false;
    out.recv_ts = std::stoull(token);

    // remainder is payload
    if (!std::getline(ss, out.payload)) return false;

    return true;
}

} // namespace mdp
