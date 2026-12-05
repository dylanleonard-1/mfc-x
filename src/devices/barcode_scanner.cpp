#include "mfc/devices/barcode_scanner.hpp"
#include <utility>
#include <stdexcept>
namespace mfc::devices {
BarcodeScanner::BarcodeScanner(std::string id,mfc::events::EventQueue& queue):scanner_id_(std::move(id)),queue_(queue){
 if(scanner_id_.empty())throw std::invalid_argument("Scanner ID cannot be empty");
}
ScanResult BarcodeScanner::scan(std::string barcode,std::string destination,std::uint64_t event_id)const{
 const bool valid=!barcode.empty()&&!destination.empty();
 const std::string detail=valid?"Barcode and destination accepted":"Missing barcode or destination";
 const bool queued=queue_.push({event_id,std::chrono::system_clock::now(),mfc::events::BarcodeScanned{scanner_id_,barcode,destination,valid,detail}});
 if(!queued)return {false,"Event queue is closed"};
 return {valid,detail};
}
}
