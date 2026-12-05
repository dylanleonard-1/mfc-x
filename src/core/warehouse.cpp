#include "mfc/core/warehouse.hpp"
#include <cmath>
#include <stdexcept>
#include <utility>
namespace mfc::core {
void Warehouse::add_station(Station s){auto id=s.id(); if(stations_.contains(id)) throw std::invalid_argument("Duplicate station ID: "+id); stations_.emplace(id,std::move(s));}
void Warehouse::add_conveyor(Conveyor c){auto id=c.id(); if(conveyors_.contains(id)) throw std::invalid_argument("Duplicate conveyor ID: "+id); conveyors_.emplace(id,std::move(c));}
void Warehouse::connect(std::string conveyor_id,std::string from,std::string to,double cost,bool bidirectional){
 if(!conveyors_.contains(conveyor_id)) throw std::invalid_argument("Unknown conveyor: "+conveyor_id);
 if(!stations_.contains(from)||!stations_.contains(to)) throw std::invalid_argument("Connection references unknown station");
 if(from==to) throw std::invalid_argument("A conveyor must connect two different stations");
 if(!std::isfinite(cost)||cost<=0.0) throw std::invalid_argument("Route cost must be finite and positive");
 for(const auto& e:edges_) if(e.conveyor_id==conveyor_id) throw std::invalid_argument("Conveyor is already connected");
 edges_.push_back({conveyor_id,from,to,cost});
 if(bidirectional) edges_.push_back({conveyor_id,to,from,cost});
}
const Station& Warehouse::station(const std::string& id)const{auto i=stations_.find(id);if(i==stations_.end())throw std::out_of_range("Unknown station: "+id);return i->second;}
const Conveyor& Warehouse::conveyor(const std::string& id)const{auto i=conveyors_.find(id);if(i==conveyors_.end())throw std::out_of_range("Unknown conveyor: "+id);return i->second;}
Conveyor& Warehouse::conveyor(const std::string& id){auto i=conveyors_.find(id);if(i==conveyors_.end())throw std::out_of_range("Unknown conveyor: "+id);return i->second;}
const std::vector<RouteEdge>& Warehouse::edges()const noexcept{return edges_;}
std::vector<RouteEdge> Warehouse::outgoing(const std::string& id)const{if(!stations_.contains(id))throw std::out_of_range("Unknown station: "+id);std::vector<RouteEdge> result;for(const auto& e:edges_)if(e.from_station==id)result.push_back(e);return result;}
bool Warehouse::has_station(const std::string& id)const noexcept{return stations_.contains(id);}
}
