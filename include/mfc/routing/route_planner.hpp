#pragma once
#include "mfc/core/warehouse.hpp"
#include <cstddef>
#include <string>
#include <vector>
namespace mfc::routing {
struct Route {
 std::vector<std::string> station_ids;
 std::vector<std::string> conveyor_ids;
 // Sum of base edge costs adjusted by the configured congestion penalty.
 double total_cost{0.0};
};
struct RoutingOptions {
 // Congestion penalty multiplier. Zero disables congestion weighting.
 double congestion_weight{4.0};
 // Minimum free conveyor capacity required for a route to be considered.
 std::size_t required_capacity{1};
};
class RoutePlanner final {
public:
 explicit RoutePlanner(const core::Warehouse& warehouse);
 Route shortest_path(const std::string& source,const std::string& destination,
                     const RoutingOptions& options={}) const;
private:
 const core::Warehouse& warehouse_;
};
}
