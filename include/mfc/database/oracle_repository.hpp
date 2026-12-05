#pragma once
#include "mfc/simulation/simulation_runtime.hpp"
#include <memory>
#include <string>
namespace mfc::database {
class OracleRepository final {
public:
 OracleRepository(const std::string& user, const std::string& password, const std::string& connect_string);
 ~OracleRepository();
 OracleRepository(const OracleRepository&)=delete;
 OracleRepository& operator=(const OracleRepository&)=delete;
 void persist_snapshot(const std::string& run_id, const simulation::RuntimeSnapshot& snapshot);
private:
 struct Impl;
 std::unique_ptr<Impl> impl_;
};
}
