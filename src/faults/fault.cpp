#include "mfc/faults/fault.hpp"
namespace mfc::faults {
std::string to_string(FaultKind kind) {
 switch(kind) {
 case FaultKind::conveyor_failure: return "CONVEYOR_FAILURE";
 case FaultKind::scanner_timeout: return "SCANNER_TIMEOUT";
 case FaultKind::conveyor_jam: return "CONVEYOR_JAM";
 case FaultKind::network_delay: return "NETWORK_DELAY";
 case FaultKind::duplicate_event: return "DUPLICATE_EVENT";
 }
 return "UNKNOWN";
}
std::string to_string(Severity severity) {
 switch(severity) {
 case Severity::low: return "LOW";
 case Severity::medium: return "MEDIUM";
 case Severity::high: return "HIGH";
 case Severity::critical: return "CRITICAL";
 }
 return "UNKNOWN";
}
}
