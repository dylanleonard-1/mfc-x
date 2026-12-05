#include "mfc/core/conveyor.hpp"
#include <stdexcept>
#include <utility>
namespace mfc::core {
Conveyor::Conveyor(std::string id,std::size_t capacity):id_(std::move(id)),capacity_(capacity) {
 if(id_.empty()) throw std::invalid_argument("Conveyor ID cannot be empty");
 if(capacity_==0) throw std::invalid_argument("Conveyor capacity must be positive");
}
const std::string& Conveyor::id() const noexcept{return id_;}
std::size_t Conveyor::capacity() const noexcept{return capacity_;}
std::size_t Conveyor::occupancy() const noexcept{return occupancy_;}
ConveyorStatus Conveyor::status() const noexcept{return status_;}
std::size_t Conveyor::available_capacity() const noexcept{return capacity_-occupancy_;}
bool Conveyor::can_accept(std::size_t load) const noexcept{return status_==ConveyorStatus::operational && load>0 && load<=available_capacity();}
void Conveyor::load(std::size_t amount){
 if(status_!=ConveyorStatus::operational) throw std::logic_error("Cannot load a non-operational conveyor");
 if(amount==0 || amount>available_capacity()) throw std::out_of_range("Conveyor capacity exceeded or invalid load");
 occupancy_+=amount;
}
void Conveyor::unload(std::size_t amount){
 if(amount==0 || amount>occupancy_) throw std::out_of_range("Cannot unload more than current occupancy");
 occupancy_-=amount;
}
void Conveyor::set_status(ConveyorStatus status) noexcept{status_=status;}
void Conveyor::restore_state(ConveyorStatus status,std::size_t occupancy){
 if(occupancy>capacity_) throw std::out_of_range("Restored conveyor occupancy exceeds capacity");
 occupancy_=occupancy; status_=status;
}
}
