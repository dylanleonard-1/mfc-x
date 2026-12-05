#pragma once
#include "mfc/events/event_queue.hpp"
#include "mfc/faults/fault.hpp"
#include <cstdint>
#include <string>
namespace mfc::faults {
class FaultInjector final {
public:
 explicit FaultInjector(events::EventQueue& queue);
 bool inject(FaultKind kind, std::string asset_id, std::string description, Severity severity, std::uint64_t event_id) const;
 bool fail_conveyor(std::string conveyor_id, std::uint64_t event_id) const;
 bool timeout_scanner(std::string scanner_id, std::uint64_t event_id) const;
 bool jam_conveyor(std::string conveyor_id, std::uint64_t event_id) const;
 bool delay_network(std::string link_id, std::uint64_t event_id) const;
 bool duplicate_event(std::string source_id, std::uint64_t event_id) const;
private:
 events::EventQueue& queue_;
};
}
