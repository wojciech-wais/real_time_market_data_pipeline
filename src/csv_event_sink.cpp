#include "sink/csv_event_sink.hpp"
#include <iomanip>

namespace mdp {

CsvEventSink::CsvEventSink(const std::string& path) : file_(path) {
    if (!file_.is_open()) {
        throw std::runtime_error("CsvEventSink: cannot open file: " + path);
    }
    write_header();
}

CsvEventSink::~CsvEventSink() {
    if (file_.is_open()) file_.close();
}

void CsvEventSink::write_header() {
    file_ << "timestamp_ns,instrument_id,venue,type,price,size,bid,ask,bid_size,ask_size,is_bid\n";
}

void CsvEventSink::on_event(const NormalizedEvent& ev) {
    file_ << std::fixed << std::setprecision(6);

    switch (ev.type) {
        case NormalizedEventType::Trade:
            file_ << ev.trade.ts << ","
                  << ev.trade.id << ","
                  << static_cast<int>(ev.trade.venue) << ","
                  << "T" << ","
                  << ev.trade.price << ","
                  << ev.trade.quantity << ","
                  << ",,,\n";
            break;
        case NormalizedEventType::L1Quote:
            file_ << ev.l1.ts << ","
                  << ev.l1.id << ","
                  << static_cast<int>(ev.l1.venue) << ","
                  << "Q" << ","
                  << ",,"
                  << ev.l1.best_bid << ","
                  << ev.l1.best_ask << ","
                  << ev.l1.best_bid_size << ","
                  << ev.l1.best_ask_size << ",\n";
            break;
        case NormalizedEventType::L2Update:
            file_ << ev.l2.ts << ","
                  << ev.l2.id << ","
                  << static_cast<int>(ev.l2.venue) << ","
                  << "B" << ","
                  << ev.l2.price << ","
                  << ev.l2.size << ","
                  << ",,,"
                  << (ev.l2.is_bid ? 1 : 0) << "\n";
            break;
    }
}

} // namespace mdp
