#include "mfc/core/station.hpp"
#include <stdexcept>
#include <utility>
namespace mfc::core {
Station::Station(std::string id,std::string name):id_(std::move(id)),name_(std::move(name)){
 if(id_.empty()) throw std::invalid_argument("Station ID cannot be empty");
 if(name_.empty()) throw std::invalid_argument("Station name cannot be empty");
}
const std::string& Station::id() const noexcept{return id_;}
const std::string& Station::name() const noexcept{return name_;}
}
