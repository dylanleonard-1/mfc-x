#include "mfc/routing/route_planner.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <unordered_map>
namespace mfc::routing {
RoutePlanner::RoutePlanner(const core::Warehouse& warehouse):warehouse_(warehouse){}
Route RoutePlanner::shortest_path(const std::string& source,const std::string& destination,
                                  const RoutingOptions& options)const{
 if(!warehouse_.has_station(source))throw std::invalid_argument("Unknown source station: "+source);
 if(!warehouse_.has_station(destination))throw std::invalid_argument("Unknown destination station: "+destination);
 if(!std::isfinite(options.congestion_weight)||options.congestion_weight<0.0)
  throw std::invalid_argument("Congestion weight must be finite and non-negative");
 if(options.required_capacity==0)
  throw std::invalid_argument("Required conveyor capacity must be positive");
 using Entry=std::pair<double,std::string>;
 std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> queue;
 std::unordered_map<std::string,double> distance;
 std::unordered_map<std::string,core::RouteEdge> previous;
 for(const auto& edge:warehouse_.edges()){
  distance.try_emplace(edge.from_station,std::numeric_limits<double>::infinity());
  distance.try_emplace(edge.to_station,std::numeric_limits<double>::infinity());
 }
 distance[source]=0.0;
 queue.emplace(0.0,source);
 while(!queue.empty()){
  auto [cost,current]=queue.top();
  queue.pop();
  if(cost>distance.at(current))continue;
  if(current==destination)break;
  for(const auto& edge:warehouse_.outgoing(current)){
   const auto& belt=warehouse_.conveyor(edge.conveyor_id);
   if(belt.status()!=core::ConveyorStatus::operational||
      belt.available_capacity()<options.required_capacity)continue;
   const double utilization=static_cast<double>(belt.occupancy())/
                            static_cast<double>(belt.capacity());
   const double congestion_multiplier=1.0+options.congestion_weight*utilization*utilization;
   const double effective_edge_cost=edge.cost*congestion_multiplier;
   const double candidate=cost+effective_edge_cost;
   if(candidate<distance.at(edge.to_station)){
    distance[edge.to_station]=candidate;
    previous.insert_or_assign(edge.to_station,edge);
    queue.emplace(candidate,edge.to_station);
   }
  }
 }
 if(!distance.contains(destination)||!std::isfinite(distance.at(destination)))
  throw std::runtime_error("No operational route with available capacity from "+source+" to "+destination);
 Route route;
 route.total_cost=distance.at(destination);
 std::string cursor=destination;
 route.station_ids.push_back(cursor);
 while(cursor!=source){
  const auto it=previous.find(cursor);
  if(it==previous.end())throw std::logic_error("Route reconstruction failed");
  route.conveyor_ids.push_back(it->second.conveyor_id);
  cursor=it->second.from_station;
  route.station_ids.push_back(cursor);
 }
 std::reverse(route.station_ids.begin(),route.station_ids.end());
 std::reverse(route.conveyor_ids.begin(),route.conveyor_ids.end());
 return route;
}
}
