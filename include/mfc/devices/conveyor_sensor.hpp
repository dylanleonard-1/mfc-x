#pragma once
#include "mfc/core/conveyor.hpp"
#include "mfc/events/event_queue.hpp"
#include <cstdint>
#include <string>
namespace mfc::devices {
class ConveyorSensor final {
public:
 ConveyorSensor(std::string sensor_id,std::string conveyor_id,mfc::events::EventQueue& queue);
 bool report_occupancy(const mfc::core::Conveyor& conveyor,std::uint64_t event_id)const;
 bool report_status(const mfc::core::Conveyor& conveyor,std::uint64_t event_id)const;
private:
 std::string sensor_id_;
 std::string conveyor_id_;
 mfc::events::EventQueue& queue_;
};
}
