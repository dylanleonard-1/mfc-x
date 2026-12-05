#include "mfc/core/conveyor.hpp"
#include "mfc/core/station.hpp"
#include "mfc/simulation/simulation_runtime.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
void worker_runtime_detects_failure_and_reroutes() {
 mfc::simulation::SimulationRuntime runtime{3};
 runtime.add_station({"A","Inbound"});
 runtime.add_station({"B","Transfer North"});
 runtime.add_station({"C","Transfer South"});
 runtime.add_station({"D","Outbound"});
 runtime.add_conveyor({"CV-AB",2});
 runtime.add_conveyor({"CV-BD",2});
 runtime.add_conveyor({"CV-AC",2});
 runtime.add_conveyor({"CV-CD",2});
 runtime.connect("CV-AB","A","B",1.0,false);
 runtime.connect("CV-BD","B","D",1.0,false);
 runtime.connect("CV-AC","A","C",2.0,false);
 runtime.connect("CV-CD","C","D",2.0,false);
 runtime.add_pallet("PLT-1001","A","D");
 runtime.start();
 if(!runtime.tick()) throw std::runtime_error("pallet dispatch failed");
 runtime.wait_until_idle();
 auto before=runtime.snapshot();
 if(before.pallets.size()!=1||before.pallets[0].active_conveyor!="CV-AB") throw std::runtime_error("initial shortest route not selected");
 if(!runtime.fail_conveyor("CV-AB")) throw std::runtime_error("failure event not accepted");
 runtime.wait_until_idle();
 auto after_fault=runtime.snapshot();
 auto failed=std::find_if(after_fault.equipment.begin(),after_fault.equipment.end(),[](const auto& e){return e.id=="CV-AB";});
 if(failed==after_fault.equipment.end()||failed->status!="FAULTED") throw std::runtime_error("failed conveyor status not updated");
 if(!after_fault.pallets[0].active_conveyor.empty()) throw std::runtime_error("pallet not recovered from failed conveyor");
 if(after_fault.incidents.empty()||after_fault.incidents[0].asset_id!="CV-AB") throw std::runtime_error("worker did not create equipment incident");
 if(!runtime.tick()) throw std::runtime_error("pallet did not start alternate route");
 runtime.wait_until_idle();
 if(runtime.snapshot().pallets[0].active_conveyor!="CV-AC") throw std::runtime_error("pallet was not rerouted through alternate conveyor");
 for(int i=0;i<4&&runtime.snapshot().pallets[0].status!="DELIVERED";++i) {
  runtime.tick();
  runtime.wait_until_idle();
 }
 const auto final=runtime.snapshot();
 if(final.pallets[0].status!="DELIVERED") throw std::runtime_error("pallet did not reach destination");
 if(final.events_processed<3) throw std::runtime_error("worker threads did not process queued events");
 runtime.stop();
}
void invalid_fault_does_not_leak_pending_event_count() {
 mfc::simulation::SimulationRuntime runtime{2};
 runtime.add_station({"A","Inbound"});
 runtime.add_station({"B","Outbound"});
 runtime.add_conveyor({"CV-AB",2});
 runtime.connect("CV-AB","A","B",1.0,false);
 runtime.add_pallet("PLT-INVALID-FAULT","A","B");
 runtime.start();
 if(!runtime.tick()) throw std::runtime_error("pallet dispatch failed before invalid fault test");
 runtime.wait_until_idle();
 bool rejected=false;
 try {
  (void)runtime.inject_fault(mfc::faults::FaultKind::conveyor_failure,"","missing asset",mfc::faults::Severity::critical);
 } catch(const std::invalid_argument&) {
  rejected=true;
 }
 if(!rejected) throw std::runtime_error("empty fault asset should be rejected");
 if(!runtime.fail_conveyor("CV-AB")) throw std::runtime_error("valid fault was not accepted after invalid request");
 runtime.wait_until_idle();
 const auto state=runtime.snapshot();
 if(state.events_pending!=0) throw std::runtime_error("invalid fault left pending-event accounting unbalanced");
 if(state.incidents.empty()) throw std::runtime_error("valid fault was not processed after invalid request");
 runtime.stop();
}

void runtime_restores_pallet_equipment_incidents_and_counters() {
 mfc::simulation::SimulationRuntime runtime{2};
 runtime.add_station({"A","Inbound"}); runtime.add_station({"B","North transfer"});
 runtime.add_station({"C","South transfer"}); runtime.add_station({"D","Outbound"});
 runtime.add_conveyor({"CV-AB",2}); runtime.add_conveyor({"CV-BD",2});
 runtime.add_conveyor({"CV-AC",2}); runtime.add_conveyor({"CV-CD",2});
 runtime.connect("CV-AB","A","B",1.0,false); runtime.connect("CV-BD","B","D",1.0,false);
 runtime.connect("CV-AC","A","C",2.0,false); runtime.connect("CV-CD","C","D",2.0,false);
 runtime.add_pallet("PLT-1001","A","D");
 mfc::simulation::RuntimeSnapshot saved;
 saved.events_processed=17;
 saved.equipment={{"CV-AB","OPERATIONAL",1,2},{"CV-BD","OPERATIONAL",0,2},{"CV-AC","FAULTED",0,2},{"CV-CD","OPERATIONAL",0,2}};
 saved.pallets={{"PLT-1001","D","A","IN_TRANSIT","CV-AB",""}};
 mfc::incidents::Incident incident;
 incident.id="INC-000004"; incident.deduplication_key="CV-AC:FAILURE";
 incident.title="Conveyor failure"; incident.description="Restored test incident";
 incident.asset_id="CV-AC"; incident.severity=mfc::faults::Severity::critical;
 incident.status=mfc::incidents::IncidentStatus::investigating;
 incident.audit.push_back({std::chrono::system_clock::now(),"CREATED","SYSTEM","Created"});
 saved.incidents.push_back(incident);
 runtime.restore(saved);
 runtime.start();
 const auto restored=runtime.snapshot();
 if(restored.events_processed!=17) throw std::runtime_error("processed event counter was not restored");
 if(restored.pallets.size()!=1||restored.pallets[0].active_conveyor!="CV-AB") throw std::runtime_error("active pallet conveyor was not restored");
 const auto belt=std::find_if(restored.equipment.begin(),restored.equipment.end(),[](const auto& item){return item.id=="CV-AC";});
 if(belt==restored.equipment.end()||belt->status!="FAULTED") throw std::runtime_error("equipment status was not restored");
 if(restored.incidents.size()!=1||restored.incidents[0].status!=mfc::incidents::IncidentStatus::investigating) throw std::runtime_error("incident workflow state was not restored");
 runtime.stop();
}
int main(){try{runtime_restores_pallet_equipment_incidents_and_counters();worker_runtime_detects_failure_and_reroutes();invalid_fault_does_not_leak_pending_event_count();std::cout<<"All simulation runtime tests passed.\n";return 0;}catch(const std::exception& error){std::cerr<<"Test failure: "<<error.what()<<'\n';return 1;}}
