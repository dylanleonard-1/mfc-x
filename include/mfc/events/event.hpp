#pragma once
#include "mfc/faults/fault.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <variant>
namespace mfc::events {
struct ConveyorOccupancyChanged { std::string conveyor_id; std::size_t occupancy; std::size_t capacity; };
struct ConveyorStatusChanged { std::string conveyor_id; std::string status; };
struct BarcodeScanned { std::string scanner_id; std::string pallet_id; std::string destination; bool accepted; std::string detail; };
using EventPayload=std::variant<ConveyorOccupancyChanged,ConveyorStatusChanged,BarcodeScanned,faults::FaultInjected>;
struct Event {
 std::uint64_t id{0};
 std::chrono::system_clock::time_point occurred_at{std::chrono::system_clock::now()};
 EventPayload payload;
};
}
