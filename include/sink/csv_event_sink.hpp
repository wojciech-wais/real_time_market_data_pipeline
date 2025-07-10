#pragma once

#include "sink/event_sink.hpp"
#include <fstream>
#include <string>

namespace mdp {

class CsvEventSink : public IEventSink {
public:
    explicit CsvEventSink(const std::string& path);
    ~CsvEventSink() override;

    void on_event(const NormalizedEvent& ev) override;

private:
    std::ofstream file_;
    void write_header();
};

} // namespace mdp
