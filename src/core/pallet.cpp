#include "mfc/core/pallet.hpp"
#include <stdexcept>
#include <utility>
namespace mfc::core {
std::string_view to_string(PalletStatus status) noexcept {
 switch(status) {
 case PalletStatus::created: return "CREATED";
 case PalletStatus::in_transit: return "IN_TRANSIT";
 case PalletStatus::delivered: return "DELIVERED";
 case PalletStatus::exception: return "EXCEPTION";
 }
 return "UNKNOWN";
}
Pallet::Pallet(std::string id, std::string destination) : id_(std::move(id)), destination_(std::move(destination)) {
 if(id_.empty()) throw std::invalid_argument("Pallet ID cannot be empty");
 if(destination_.empty()) throw std::invalid_argument("Pallet destination cannot be empty");
}
const std::string& Pallet::id() const noexcept { return id_; }
const std::string& Pallet::destination() const noexcept { return destination_; }
PalletStatus Pallet::status() const noexcept { return status_; }
const std::string& Pallet::exception_reason() const noexcept { return exception_reason_; }
void Pallet::dispatch() {
 if(status_ != PalletStatus::created) throw std::logic_error("Only CREATED pallets can be dispatched");
 status_ = PalletStatus::in_transit;
}
void Pallet::deliver() {
 if(status_ != PalletStatus::in_transit) throw std::logic_error("Only IN_TRANSIT pallets can be delivered");
 status_ = PalletStatus::delivered;
}
void Pallet::restore_state(PalletStatus status, std::string reason) {
 if(status==PalletStatus::exception && reason.empty()) throw std::invalid_argument("Restored exception pallets require a reason");
 if(status!=PalletStatus::exception && !reason.empty()) throw std::invalid_argument("Only exception pallets may have an exception reason");
 status_=status; exception_reason_=std::move(reason);
}
void Pallet::mark_exception(std::string reason) {
 if(status_ == PalletStatus::delivered || status_ == PalletStatus::exception) throw std::logic_error("Cannot change a terminal pallet state");
 if(reason.empty()) throw std::invalid_argument("An exception reason is required");
 exception_reason_ = std::move(reason);
 status_ = PalletStatus::exception;
}
}
