#include "mfc/core/conveyor.hpp"
#include "mfc/core/station.hpp"
#include "mfc/simulation/simulation_runtime.hpp"
#include <exception>
#include <iostream>
#include <string>
namespace {
void print_dashboard(const mfc::simulation::RuntimeSnapshot& state,const std::string& heading) {
 std::cout<<"\n=== MFC-X LIVE OPERATIONS: "<<heading<<" ===\n";
 std::cout<<"Events processed: "<<state.events_processed<<" | Pending: "<<state.events_pending<<"\n\n";
 std::cout<<"PALLETS\n";
 for(const auto& pallet:state.pallets)
  std::cout<<"  "<<pallet.id<<" | "<<pallet.status<<" | station="<<pallet.current_station<<" | conveyor="<<(pallet.active_conveyor.empty()?"—":pallet.active_conveyor)<<" | destination="<<pallet.destination<<"\n";
 std::cout<<"\nEQUIPMENT\n";
 for(const auto& item:state.equipment)
  std::cout<<"  "<<item.id<<" | "<<item.status<<" | load="<<item.occupancy<<"/"<<item.capacity<<"\n";
 std::cout<<"\nINCIDENTS\n";
 if(state.incidents.empty()) std::cout<<"  No incidents\n";
 for(const auto& incident:state.incidents)
  std::cout<<"  "<<incident.id<<" | "<<mfc::incidents::to_string(incident.status)<<" | "<<mfc::faults::to_string(incident.severity)<<" | "<<incident.title<<"\n";
 std::cout<<std::flush;
}
}
int main() {
 try {
  std::cout<<"MFC-X | Material Flow Control Simulator\n";
  mfc::simulation::SimulationRuntime runtime{3};
  runtime.add_station({"A","Inbound"});
  runtime.add_station({"B","North transfer"});
  runtime.add_station({"C","South transfer"});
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

  runtime.tick();
  runtime.wait_until_idle();
  print_dashboard(runtime.snapshot(),"NORMAL FLOW");
  std::cout<<"\nInjecting conveyor failure: CV-AB\n";
  runtime.fail_conveyor("CV-AB");
  runtime.wait_until_idle();
  print_dashboard(runtime.snapshot(),"FAULT DETECTED / PALLET REROUTED");

  for(int step=0;step<6;++step) {
   const auto state=runtime.snapshot();
   if(!state.pallets.empty()&&state.pallets.front().status=="DELIVERED") break;
   runtime.tick();
   runtime.wait_until_idle();
   print_dashboard(runtime.snapshot(),"SIMULATION STEP "+std::to_string(step+1));
  }
  runtime.stop();
  std::cout<<"\nSimulation completed.\n";
 } catch(const std::exception& error) {
  std::cerr<<"MFC-X error: "<<error.what()<<'\n';
  return 1;
 }
 return 0;
}
