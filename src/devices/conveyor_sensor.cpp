#include "mfc/devices/conveyor_sensor.hpp"
#include <stdexcept>
#include <utility>
namespace mfc::devices {
ConveyorSensor::ConveyorSensor(std::string sensor_id,std::string conveyor_id,mfc::events::EventQueue& queue)
 :sensor_id_(std::move(sensor_id)),conveyor_id_(std::move(conveyor_id)),queue_(queue){
 if(sensor_id_.empty()||conveyor_id_.empty())throw std::invalid_argument("Sensor and conveyor IDs are required");
}
bool ConveyorSensor::report_occupancy(const mfc::core::Conveyor& conveyor,std::uint64_t id)const{
 if(conveyor.id()!=conveyor_id_)throw std::invalid_argument("Sensor is bound to a different conveyor");
 return queue_.push({id,std::chrono::system_clock::now(),mfc::events::ConveyorOccupancyChanged{conveyor_id_,conveyor.occupancy(),conveyor.capacity()}});
}
bool ConveyorSensor::report_status(const mfc::core::Conveyor& conveyor,std::uint64_t id)const{
 if(conveyor.id()!=conveyor_id_)throw std::invalid_argument("Sensor is bound to a different conveyor");
 return queue_.push({id,std::chrono::system_clock::now(),mfc::events::ConveyorStatusChanged{conveyor_id_,std::string(conveyor.status()==mfc::core::ConveyorStatus::operational?"OPERATIONAL":conveyor.status()==mfc::core::ConveyorStatus::stopped?"STOPPED":conveyor.status()==mfc::core::ConveyorStatus::maintenance?"MAINTENANCE":"FAULTED")}});
}
}
