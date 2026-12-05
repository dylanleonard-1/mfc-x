#include "mfc/simulation/simulation_runtime.hpp"
#include "mfc/core/station.hpp"
#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <utility>
namespace mfc::simulation {
namespace {
std::string conveyor_status(core::ConveyorStatus status) {
 switch(status) {
 case core::ConveyorStatus::operational: return "OPERATIONAL";
 case core::ConveyorStatus::stopped: return "STOPPED";
 case core::ConveyorStatus::maintenance: return "MAINTENANCE";
 case core::ConveyorStatus::faulted: return "FAULTED";
 }
 return "UNKNOWN";
}
}
SimulationRuntime::SimulationRuntime(std::size_t count)
 :monitor_(warehouse_,incidents_),injector_(queue_),worker_count_(count) {
 if(count==0) throw std::invalid_argument("Simulation requires at least one worker");
}
SimulationRuntime::~SimulationRuntime(){try{stop();}catch(...){}}
void SimulationRuntime::add_station(core::Station station) {
 std::lock_guard lock(state_mutex_);
 if(started_) throw std::logic_error("Warehouse topology is immutable after start");
 warehouse_.add_station(std::move(station));
}
void SimulationRuntime::add_conveyor(core::Conveyor conveyor) {
 std::lock_guard lock(state_mutex_);
 if(started_) throw std::logic_error("Warehouse topology is immutable after start");
 warehouse_.add_conveyor(std::move(conveyor));
}
void SimulationRuntime::connect(std::string belt,std::string from,std::string to,double cost,bool bidirectional) {
 std::lock_guard lock(state_mutex_);
 if(started_) throw std::logic_error("Warehouse topology is immutable after start");
 warehouse_.connect(std::move(belt),std::move(from),std::move(to),cost,bidirectional);
}
void SimulationRuntime::add_pallet(std::string id,std::string origin,std::string destination) {
 std::lock_guard lock(state_mutex_);
 if(started_) throw std::logic_error("Add pallets before starting the simulation");
 if(!warehouse_.has_station(origin)||!warehouse_.has_station(destination))
  throw std::invalid_argument("Pallet origin and destination must exist");
 auto [it,inserted]=pallets_.try_emplace(id,core::Pallet{id,destination},origin);
 (void)it;
 if(!inserted) throw std::invalid_argument("Duplicate pallet ID: "+id);
}
void SimulationRuntime::restore(const RuntimeSnapshot& saved) {
 std::lock_guard lock(state_mutex_);
 if(started_||stopped_) throw std::logic_error("Restore must occur before the simulation starts");
 if(saved.pallets.size()!=pallets_.size()) throw std::invalid_argument("Saved pallet set does not match configured warehouse");
 for(const auto& item:saved.equipment){
  auto& belt=warehouse_.conveyor(item.id); core::ConveyorStatus status;
  if(item.status=="OPERATIONAL")status=core::ConveyorStatus::operational;
  else if(item.status=="STOPPED")status=core::ConveyorStatus::stopped;
  else if(item.status=="MAINTENANCE")status=core::ConveyorStatus::maintenance;
  else if(item.status=="FAULTED")status=core::ConveyorStatus::faulted;
  else throw std::invalid_argument("Unknown restored equipment status: "+item.status);
  if(item.capacity!=belt.capacity()) throw std::invalid_argument("Saved conveyor capacity differs from configured topology: "+item.id);
  belt.restore_state(status,item.occupancy);
 }
 for(const auto& item:saved.pallets){
  auto found=pallets_.find(item.id); if(found==pallets_.end()) throw std::invalid_argument("Saved pallet is not present in configured topology: "+item.id);
  if(found->second.pallet.destination()!=item.destination||!warehouse_.has_station(item.current_station)) throw std::invalid_argument("Saved pallet topology is incompatible: "+item.id);
  auto& run=found->second; run.current_station=item.current_station; run.active_conveyor.reset(); run.active_destination.clear();
  if(item.status=="CREATED")run.pallet.restore_state(core::PalletStatus::created);
  else if(item.status=="IN_TRANSIT")run.pallet.restore_state(core::PalletStatus::in_transit);
  else if(item.status=="DELIVERED")run.pallet.restore_state(core::PalletStatus::delivered);
  else if(item.status=="EXCEPTION")run.pallet.restore_state(core::PalletStatus::exception,item.exception_reason.empty()?"Restored exception state":item.exception_reason);
  else throw std::invalid_argument("Unknown restored pallet status: "+item.status);
  if(!item.active_conveyor.empty()){
   auto& belt=warehouse_.conveyor(item.active_conveyor);
   const auto edge=std::find_if(warehouse_.edges().begin(),warehouse_.edges().end(),[&](const core::RouteEdge& candidate){return candidate.conveyor_id==item.active_conveyor&&candidate.from_station==item.current_station;});
   if(edge==warehouse_.edges().end()||belt.status()!=core::ConveyorStatus::operational) throw std::invalid_argument("Saved active conveyor is incompatible with pallet position: "+item.id);
   run.active_conveyor=item.active_conveyor; run.active_destination=edge->to_station;
   refresh_route(run);
  }
 }
 incidents_.restore(saved.incidents);
 restored_events_processed_=saved.events_processed;
}
void SimulationRuntime::start() {
 std::lock_guard lifecycle_lock(lifecycle_mutex_);
 std::lock_guard state_lock(state_mutex_);
 if(started_) throw std::logic_error("Simulation already started");
 if(stopped_) throw std::logic_error("A stopped simulation cannot be restarted");
 if(pallets_.empty()) throw std::logic_error("Add at least one pallet before starting");
 auto pool=std::make_unique<events::WorkerPool>(queue_,worker_count_,
  [this](const events::Event& event){handle_event(event);});
 workers_=std::move(pool);
 started_=true;
}
std::uint64_t SimulationRuntime::next_event_id() noexcept {
 return event_id_.fetch_add(1,std::memory_order_relaxed);
}
void SimulationRuntime::publish_occupancy(const core::Conveyor& belt) {
 events::Event event{next_event_id(),std::chrono::system_clock::now(),
  events::ConveyorOccupancyChanged{belt.id(),belt.occupancy(),belt.capacity()}};
 {std::lock_guard pending_lock(pending_mutex_);++pending_;}
 try {
  if(!queue_.push(std::move(event))) {
   std::lock_guard pending_lock(pending_mutex_);
   --pending_;
   pending_changed_.notify_all();
  }
 } catch(...) {
  std::lock_guard pending_lock(pending_mutex_);
  --pending_;
  pending_changed_.notify_all();
  throw;
 }
}
void SimulationRuntime::refresh_route(PalletRun& run) {
 routing::RoutePlanner planner(warehouse_);
 run.route=planner.shortest_path(run.current_station,run.pallet.destination());
 run.next_conveyor=0;
}
bool SimulationRuntime::tick() {
 std::lock_guard lock(state_mutex_);
 if(!started_||stopped_) throw std::logic_error("Start the simulation before ticking");
 for(auto& [id,run]:pallets_) {
  (void)id;
  if(run.pallet.status()==core::PalletStatus::delivered||run.pallet.status()==core::PalletStatus::exception) continue;
  if(run.active_conveyor) {
   auto& belt=warehouse_.conveyor(*run.active_conveyor);
   if(belt.status()!=core::ConveyorStatus::operational) {
    belt.unload(); publish_occupancy(belt); run.active_conveyor.reset(); run.active_destination.clear();
    try { refresh_route(run); }
    catch(const std::exception& error) {
     run.pallet.mark_exception(error.what());
     incidents_.create("NO_ROUTE:"+run.pallet.id(),"Pallet route unavailable: "+run.pallet.id(),error.what(),run.pallet.id(),faults::Severity::critical);
     continue;
    }
   } else {
    belt.unload(); publish_occupancy(belt); run.current_station=run.active_destination;
    run.active_conveyor.reset(); run.active_destination.clear();
    if(run.current_station==run.pallet.destination()) { run.pallet.deliver(); continue; }
    refresh_route(run); return true;
   }
  }
  if(run.pallet.status()==core::PalletStatus::created) run.pallet.dispatch();
  try { refresh_route(run); }
  catch(const std::exception& error) {
   run.pallet.mark_exception(error.what());
   incidents_.create("NO_ROUTE:"+run.pallet.id(),"Pallet route unavailable: "+run.pallet.id(),error.what(),run.pallet.id(),faults::Severity::critical);
   continue;
  }
  if(run.next_conveyor>=run.route.conveyor_ids.size()) {
   if(run.current_station==run.pallet.destination()) run.pallet.deliver();
   continue;
  }
  const auto edge=std::find_if(warehouse_.edges().begin(),warehouse_.edges().end(),[&](const core::RouteEdge& candidate){
   return candidate.conveyor_id==run.route.conveyor_ids[run.next_conveyor]&&candidate.from_station==run.current_station;
  });
  if(edge==warehouse_.edges().end()) throw std::logic_error("Route edge missing from warehouse topology");
  auto& belt=warehouse_.conveyor(edge->conveyor_id);
  if(!belt.can_accept()) {
   try { refresh_route(run); }
   catch(const std::exception& error) {
    run.pallet.mark_exception(error.what());
    incidents_.create("NO_ROUTE:"+run.pallet.id(),"Pallet route unavailable: "+run.pallet.id(),error.what(),run.pallet.id(),faults::Severity::critical);
    continue;
   }
   if(run.route.conveyor_ids.empty()) continue;
   const auto alternate=std::find_if(warehouse_.edges().begin(),warehouse_.edges().end(),[&](const core::RouteEdge& candidate){
    return candidate.conveyor_id==run.route.conveyor_ids.front()&&candidate.from_station==run.current_station;
   });
   if(alternate==warehouse_.edges().end()) continue;
   auto& alternative_belt=warehouse_.conveyor(alternate->conveyor_id);
   if(!alternative_belt.can_accept()) continue;
   alternative_belt.load(); run.active_conveyor=alternative_belt.id(); run.active_destination=alternate->to_station;
   publish_occupancy(alternative_belt); return true;
  }
  belt.load(); run.active_conveyor=belt.id(); run.active_destination=edge->to_station;
  publish_occupancy(belt); return true;
 }
 return false;
}
bool SimulationRuntime::inject_fault(faults::FaultKind kind,std::string asset,std::string description,faults::Severity severity) {
 std::lock_guard lifecycle_lock(lifecycle_mutex_);
 {
  std::lock_guard state_lock(state_mutex_);
  if(!started_||stopped_) throw std::logic_error("Simulation is not running");
 }
 if(asset.empty()||description.empty()) throw std::invalid_argument("Fault asset and description are required");
 const auto id=next_event_id();
 {std::lock_guard lock(pending_mutex_);++pending_;}
 try {
  const bool queued=injector_.inject(kind,std::move(asset),std::move(description),severity,id);
  if(!queued) { std::lock_guard lock(pending_mutex_); --pending_; pending_changed_.notify_all(); }
  return queued;
 } catch(...) {
  std::lock_guard lock(pending_mutex_); --pending_; pending_changed_.notify_all(); throw;
 }
}
bool SimulationRuntime::fail_conveyor(const std::string& id) {
 return inject_fault(faults::FaultKind::conveyor_failure,id,"Conveyor stopped unexpectedly during pallet movement",faults::Severity::critical);
}
void SimulationRuntime::investigate_incident(const std::string& id,std::string actor,std::string note) {
 std::lock_guard lock(state_mutex_); incidents_.start_investigation(id,std::move(actor),std::move(note));
}
void SimulationRuntime::resolve_incident(const std::string& id,std::string actor,std::string cause,std::string resolution) {
 std::lock_guard lock(state_mutex_); incidents_.resolve(id,std::move(actor),std::move(cause),std::move(resolution));
}
void SimulationRuntime::close_incident(const std::string& id,std::string actor,std::string note) {
 std::lock_guard lock(state_mutex_); incidents_.close(id,std::move(actor),std::move(note));
}
void SimulationRuntime::handle_event(const events::Event& event) {
 try {
  {
   std::lock_guard lock(state_mutex_); monitor_.process(event);
   if(const auto* fault=std::get_if<faults::FaultInjected>(&event.payload))
    if(fault->kind==faults::FaultKind::conveyor_failure||fault->kind==faults::FaultKind::conveyor_jam) reroute_active_pallets();
  }
 } catch(...) {
  std::lock_guard lock(pending_mutex_); --pending_; pending_changed_.notify_all(); throw;
 }
 { std::lock_guard lock(pending_mutex_); --pending_; }
 pending_changed_.notify_all();
}
void SimulationRuntime::reroute_active_pallets() {
 for(auto& [id,run]:pallets_) {
  (void)id; if(!run.active_conveyor) continue;
  auto& belt=warehouse_.conveyor(*run.active_conveyor);
  if(belt.status()==core::ConveyorStatus::operational) continue;
  belt.unload(); publish_occupancy(belt); run.active_conveyor.reset(); run.active_destination.clear();
  try { refresh_route(run); }
  catch(const std::exception& error) {
   run.pallet.mark_exception(error.what());
   incidents_.create("NO_ROUTE:"+run.pallet.id(),"Pallet stranded after equipment failure: "+run.pallet.id(),error.what(),run.pallet.id(),faults::Severity::critical);
  }
 }
}
void SimulationRuntime::wait_until_idle() {
 std::unique_lock lock(pending_mutex_); pending_changed_.wait(lock,[this]{return pending_==0;});
}
void SimulationRuntime::stop() {
 std::lock_guard lifecycle_lock(lifecycle_mutex_); bool should_wait=false;
 { std::lock_guard state_lock(state_mutex_); if(stopped_) return; should_wait=started_; }
 if(should_wait) wait_until_idle();
 if(workers_) workers_->shutdown();
 { std::lock_guard state_lock(state_mutex_); stopped_=true; }
}
RuntimeSnapshot SimulationRuntime::snapshot() const {
 std::lock_guard lock(state_mutex_); RuntimeSnapshot result;
 for(const auto& [id,run]:pallets_) result.pallets.push_back({id,run.pallet.destination(),run.current_station,std::string(core::to_string(run.pallet.status())),run.active_conveyor.value_or(""),run.pallet.exception_reason()});
 for(const auto& edge:warehouse_.edges()) {
  const auto& belt=warehouse_.conveyor(edge.conveyor_id);
  if(std::none_of(result.equipment.begin(),result.equipment.end(),[&](const EquipmentSnapshot& item){return item.id==belt.id();}))
   result.equipment.push_back({belt.id(),conveyor_status(belt.status()),belt.occupancy(),belt.capacity()});
 }
 result.incidents=incidents_.all(); result.events_processed=restored_events_processed_+(workers_?workers_->processed_count():0);
 { std::lock_guard pending_lock(pending_mutex_); result.events_pending=pending_; }
 return result;
}
}
