#pragma once
#include "mfc/core/pallet.hpp"
#include "mfc/core/station.hpp"
#include "mfc/core/warehouse.hpp"
#include "mfc/events/event_queue.hpp"
#include "mfc/events/worker_pool.hpp"
#include "mfc/faults/fault_injector.hpp"
#include "mfc/faults/fault_monitor.hpp"
#include "mfc/incidents/incident.hpp"
#include "mfc/incidents/incident_manager.hpp"
#include "mfc/routing/route_planner.hpp"
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
namespace mfc::simulation {
struct PalletSnapshot { std::string id; std::string destination; std::string current_station; std::string status; std::string active_conveyor; std::string exception_reason; };
struct EquipmentSnapshot { std::string id; std::string status; std::size_t occupancy; std::size_t capacity; };
struct RuntimeSnapshot { std::vector<PalletSnapshot> pallets; std::vector<EquipmentSnapshot> equipment; std::vector<incidents::Incident> incidents; std::size_t events_processed{0}; std::size_t events_pending{0}; };
class SimulationRuntime final {
public:
 explicit SimulationRuntime(std::size_t worker_count=3);
 ~SimulationRuntime();
 SimulationRuntime(const SimulationRuntime&)=delete;
 SimulationRuntime& operator=(const SimulationRuntime&)=delete;
 void add_station(core::Station station);
 void add_conveyor(core::Conveyor conveyor);
 void connect(std::string conveyor_id,std::string from,std::string to,double cost=1.0,bool bidirectional=true);
 void add_pallet(std::string id,std::string origin,std::string destination);
 void restore(const RuntimeSnapshot& snapshot);
 void start();
 bool tick();
 bool inject_fault(faults::FaultKind kind,std::string asset_id,std::string description,faults::Severity severity);
 bool fail_conveyor(const std::string& conveyor_id);
 void investigate_incident(const std::string& id,std::string actor,std::string note);
 void resolve_incident(const std::string& id,std::string actor,std::string root_cause,std::string resolution);
 void close_incident(const std::string& id,std::string actor,std::string verification_note);
 void wait_until_idle();
 void stop();
 RuntimeSnapshot snapshot() const;
private:
 struct PalletRun {
  core::Pallet pallet;
  std::string current_station;
  routing::Route route;
  std::size_t next_conveyor{0};
  std::optional<std::string> active_conveyor;
  std::string active_destination;
  PalletRun(core::Pallet value,std::string origin):pallet(std::move(value)),current_station(std::move(origin)){}
 };
 void handle_event(const events::Event& event);
 void reroute_active_pallets();
 void refresh_route(PalletRun& run);
 void publish_occupancy(const core::Conveyor& conveyor);
 std::uint64_t next_event_id() noexcept;
 events::EventQueue queue_;
 core::Warehouse warehouse_;
 incidents::IncidentManager incidents_;
 faults::FaultMonitor monitor_;
 faults::FaultInjector injector_;
 std::unique_ptr<events::WorkerPool> workers_;
 std::unordered_map<std::string,PalletRun> pallets_;
 mutable std::mutex state_mutex_;
 mutable std::mutex pending_mutex_;
 std::mutex lifecycle_mutex_;
 std::condition_variable pending_changed_;
 std::size_t pending_{0};
 std::atomic<std::uint64_t> event_id_{1};
 std::size_t worker_count_;
 std::size_t restored_events_processed_{0};
 bool started_{false};
 bool stopped_{false};
};
}
