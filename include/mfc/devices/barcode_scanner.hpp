#pragma once
#include "mfc/events/event_queue.hpp"
#include <cstdint>
#include <string>
namespace mfc::devices {
struct ScanResult { bool accepted; std::string detail; };
class BarcodeScanner final {
public:
 BarcodeScanner(std::string scanner_id,mfc::events::EventQueue& queue);
 ScanResult scan(std::string barcode,std::string destination,std::uint64_t event_id)const;
private:
 std::string scanner_id_;
 mfc::events::EventQueue& queue_;
};
}
