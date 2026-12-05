#pragma once
#include "mfc/incidents/incident.hpp"
#include <string>
#include <unordered_map>
#include <vector>
namespace mfc::incidents {
struct CreateIncidentResult { std::string incident_id; bool created; };
class IncidentManager final {
public:
 CreateIncidentResult create(std::string deduplication_key,std::string title,std::string description,std::string asset_id,faults::Severity severity);
 void start_investigation(const std::string& id,std::string actor,std::string note);
 void resolve(const std::string& id,std::string actor,std::string root_cause,std::string resolution);
 void close(const std::string& id,std::string actor,std::string verification_note);
 const Incident& get(const std::string& id) const;
 const std::vector<Incident>& all() const noexcept;
 void restore(std::vector<Incident> incidents);
private:
 Incident& get_mutable(const std::string& id);
 std::vector<Incident> incidents_;
 std::unordered_map<std::string,std::size_t> by_id_;
 std::unordered_map<std::string,std::string> by_deduplication_key_;
 std::size_t next_id_{1};
};
}
