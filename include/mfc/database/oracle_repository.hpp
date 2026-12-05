#pragma once
#include "mfc/simulation/simulation_runtime.hpp"
#include <memory>
#include <optional>
#include <string>
namespace mfc::database {
struct RecoveredSimulation {
 std::string run_id;
 simulation::RuntimeSnapshot snapshot;
};
class OracleRepository final {
public:
 OracleRepository(const std::string& user, const std::string& password, const std::string& connect_string);
 ~OracleRepository();
 OracleRepository(const OracleRepository&)=delete;
 OracleRepository& operator=(const OracleRepository&)=delete;
 void persist_snapshot(const std::string& run_id, const simulation::RuntimeSnapshot& snapshot);
 std::optional<RecoveredSimulation> load_latest_active_run();
 std::string historical_runs_json();
 std::string historical_incidents_json(const std::string& run_id = {}, const std::string& incident_id = {});
 std::string historical_audit_json(const std::string& run_id, const std::string& incident_id = {});
 std::string historical_snapshots_json(const std::string& run_id = {});
private:
 struct Impl;
 std::unique_ptr<Impl> impl_;
};
}
