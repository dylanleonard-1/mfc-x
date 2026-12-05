#pragma once
#include <string>
namespace mfc::faults {
enum class FaultKind { conveyor_failure, scanner_timeout, conveyor_jam, network_delay, duplicate_event };
enum class Severity { low, medium, high, critical };
struct FaultInjected { FaultKind kind; std::string asset_id; std::string description; Severity severity; };
std::string to_string(FaultKind kind);
std::string to_string(Severity severity);
}
