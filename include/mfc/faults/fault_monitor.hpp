#pragma once
#include "mfc/core/warehouse.hpp"
#include "mfc/events/event.hpp"
#include "mfc/incidents/incident_manager.hpp"
#include <cstdint>
#include <unordered_set>
namespace mfc::faults {
class FaultMonitor final {
public:
 FaultMonitor(core::Warehouse& warehouse,incidents::IncidentManager& incidents);
 bool process(const events::Event& event);
 std::size_t duplicate_events_ignored() const noexcept;
private:
 core::Warehouse& warehouse_;
 incidents::IncidentManager& incidents_;
 std::unordered_set<std::uint64_t> processed_event_ids_;
 std::size_t duplicates_ignored_{0};
};
}
