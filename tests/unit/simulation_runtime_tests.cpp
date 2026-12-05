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
int main(){try{worker_runtime_detects_failure_and_reroutes();std::cout<<"All simulation runtime tests passed.\n";return 0;}catch(const std::exception& error){std::cerr<<"Test failure: "<<error.what()<<'\n';return 1;}}
