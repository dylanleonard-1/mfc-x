#pragma once
#include "mfc/core/conveyor.hpp"
#include "mfc/core/station.hpp"
#include <string>
#include <unordered_map>
#include <vector>
namespace mfc::core {
struct RouteEdge { std::string conveyor_id; std::string from_station; std::string to_station; double cost; };
class Warehouse final {
public:
 void add_station(Station station);
 void add_conveyor(Conveyor conveyor);
 void connect(std::string conveyor_id,std::string from,std::string to,double cost=1.0,bool bidirectional=true);
 const Station& station(const std::string& id) const;
 const Conveyor& conveyor(const std::string& id) const;
 Conveyor& conveyor(const std::string& id);
 const std::vector<RouteEdge>& edges() const noexcept;
 std::vector<RouteEdge> outgoing(const std::string& station_id) const;
 bool has_station(const std::string& id) const noexcept;
private:
 std::unordered_map<std::string,Station> stations_;
 std::unordered_map<std::string,Conveyor> conveyors_;
 std::vector<RouteEdge> edges_;
};
}
