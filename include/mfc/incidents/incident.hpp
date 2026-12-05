#pragma once
#include "mfc/faults/fault.hpp"
#include <chrono>
#include <string>
#include <vector>
namespace mfc::incidents {
enum class IncidentStatus { open, investigating, resolved, closed };
struct IncidentAuditEntry { std::chrono::system_clock::time_point at; std::string action; std::string actor; std::string detail; };
struct Incident {
 std::string id;
 std::string deduplication_key;
 std::string title;
 std::string description;
 std::string asset_id;
 faults::Severity severity;
 IncidentStatus status{IncidentStatus::open};
 std::chrono::system_clock::time_point created_at{std::chrono::system_clock::now()};
 std::string root_cause;
 std::string resolution;
 std::vector<IncidentAuditEntry> audit;
};
std::string to_string(IncidentStatus status);
}
