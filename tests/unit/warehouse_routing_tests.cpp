#include "mfc/core/warehouse.hpp"
#include "mfc/routing/route_planner.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
namespace {
void check(bool ok,const std::string& msg){if(!ok)throw std::runtime_error(msg);}
template<class E,class F>void throws(F f,const std::string& msg){try{f();}catch(const E&){return;}throw std::runtime_error(msg);}
mfc::core::Warehouse sample(){
 mfc::core::Warehouse w;
 for(const auto& id:{"A","B","C","D"})w.add_station({id,std::string("Station ")+id});
 for(const auto& id:{"AB","BC","AC","CD","BD"})w.add_conveyor({id,10});
 w.connect("AB","A","B",2);w.connect("BC","B","C",2);w.connect("AC","A","C",8);w.connect("CD","C","D",1);w.connect("BD","B","D",9);return w;
}
void shortest_route(){auto w=sample();mfc::routing::RoutePlanner p(w);auto r=p.shortest_path("A","D");check(r.station_ids==std::vector<std::string>({"A","B","C","D"}),"Expected shortest station sequence");check(r.conveyor_ids==std::vector<std::string>({"AB","BC","CD"}),"Expected shortest conveyor sequence");check(std::abs(r.total_cost-5.0)<1e-9,"Expected total route cost 5");}
void failed_conveyor_reroutes(){auto w=sample();w.conveyor("BC").set_status(mfc::core::ConveyorStatus::faulted);mfc::routing::RoutePlanner p(w);auto r=p.shortest_path("A","D");check(r.station_ids==std::vector<std::string>({"A","C","D"}),"Should reroute around faulted conveyor");check(std::abs(r.total_cost-9.0)<1e-9,"Reroute cost");}
void congested_conveyor_reroutes(){auto w=sample();w.conveyor("BC").load(8);mfc::routing::RoutePlanner p(w);const auto r=p.shortest_path("A","D");check(r.conveyor_ids==std::vector<std::string>({"AC","CD"}),"Should prefer the less congested alternate route");check(std::abs(r.total_cost-9.0)<1e-9,"Alternate route effective cost should be 9");}
void full_conveyor_is_excluded(){auto w=sample();w.conveyor("BC").load(10);mfc::routing::RoutePlanner p(w);const auto r=p.shortest_path("A","D");check(r.conveyor_ids==std::vector<std::string>({"AC","CD"}),"A full conveyor must not be selected");}
void no_route_when_all_paths_blocked(){auto w=sample();w.conveyor("AB").set_status(mfc::core::ConveyorStatus::stopped);w.conveyor("AC").load(10);mfc::routing::RoutePlanner p(w);throws<std::runtime_error>([&]{(void)p.shortest_path("A","D");},"Should fail when every route from origin is unavailable");}
void invalid_routing_options(){auto w=sample();mfc::routing::RoutePlanner p(w);throws<std::invalid_argument>([&]{(void)p.shortest_path("A","D",{-1.0,1});},"Negative congestion weight should fail");throws<std::invalid_argument>([&]{(void)p.shortest_path("A","D",{1.0,0});},"Zero required capacity should fail");throws<std::invalid_argument>([&]{(void)p.shortest_path("A","D",{std::numeric_limits<double>::infinity(),1});},"Infinite congestion weight should fail");}
void no_route(){mfc::core::Warehouse w;w.add_station({"A","A"});w.add_station({"B","B"});mfc::routing::RoutePlanner p(w);throws<std::runtime_error>([&]{p.shortest_path("A","B");},"Disconnected stations should fail");}
void invalid_nodes(){auto w=sample();mfc::routing::RoutePlanner p(w);throws<std::invalid_argument>([&]{p.shortest_path("missing","A");},"Unknown source should fail");throws<std::invalid_argument>([&]{p.shortest_path("A","missing");},"Unknown destination should fail");}
void validation(){mfc::core::Warehouse w;w.add_station({"A","A"});w.add_station({"B","B"});w.add_conveyor({"C1",1});throws<std::invalid_argument>([&]{w.connect("bad","A","B");},"Unknown conveyor");throws<std::invalid_argument>([&]{w.connect("C1","A","missing");},"Unknown station");throws<std::invalid_argument>([&]{w.connect("C1","A","B",0);},"Invalid cost");}
void capacity_and_state(){mfc::core::Conveyor c{"CV-1",2};check(c.can_accept(2),"Should accept within capacity");c.load(2);check(c.occupancy()==2&&!c.can_accept(),"Should be full");throws<std::out_of_range>([&]{c.load();},"Capacity overflow");c.unload();check(c.occupancy()==1,"Unload one unit");c.set_status(mfc::core::ConveyorStatus::stopped);check(!c.can_accept(),"Stopped conveyor cannot accept load");throws<std::logic_error>([&]{c.load();},"Cannot load stopped conveyor");}
}
int main(){try{shortest_route();failed_conveyor_reroutes();congested_conveyor_reroutes();full_conveyor_is_excluded();no_route_when_all_paths_blocked();invalid_routing_options();no_route();invalid_nodes();validation();capacity_and_state();std::cout<<"All warehouse and routing tests passed.\n";return 0;}catch(const std::exception& e){std::cerr<<"Test failure: "<<e.what()<<'\n';return 1;}}
