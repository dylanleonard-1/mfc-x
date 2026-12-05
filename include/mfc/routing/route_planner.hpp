#pragma once
#include "mfc/core/warehouse.hpp"
#include <string>
#include <vector>
namespace mfc::routing {
struct Route { std::vector<std::string> station_ids; std::vector<std::string> conveyor_ids; double total_cost{0.0}; };
class RoutePlanner final {
public:
 explicit RoutePlanner(const core::Warehouse& warehouse);
 Route shortest_path(const std::string& source,const std::string& destination) const;
private:
 const core::Warehouse& warehouse_;
};
}
