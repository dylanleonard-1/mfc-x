#include "mfc/database/oracle_repository.hpp"
#include <dpi.h>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace mfc::database {
namespace {
std::string timestamp(std::chrono::system_clock::time_point value) {
 const auto seconds=std::chrono::time_point_cast<std::chrono::seconds>(value);
 const auto micros=std::chrono::duration_cast<std::chrono::microseconds>(value-seconds).count();
 const auto raw=std::chrono::system_clock::to_time_t(value);
 std::tm tm{};
#ifdef _WIN32
 gmtime_s(&tm,&raw);
#else
 gmtime_r(&raw,&tm);
#endif
 std::ostringstream out;
 out<<std::put_time(&tm,"%Y-%m-%dT%H:%M:%S")<<'.'<<std::setw(6)<<std::setfill('0')<<micros<<"+00:00";
 return out.str();
}
std::uint32_t length(const std::string& value) {
 if(value.size()>UINT32_MAX) throw std::length_error("Oracle bind value exceeds ODPI-C length limit");
 return static_cast<std::uint32_t>(value.size());
}
std::string severity_name(faults::Severity value) { return faults::to_string(value); }
}
struct OracleRepository::Impl {
 dpiContext* context{nullptr};
 dpiConn* connection{nullptr};
 explicit Impl(const std::string& user,const std::string& password,const std::string& connect_string) {
  dpiErrorInfo error{};
  if(dpiContext_create(DPI_MAJOR_VERSION,DPI_MINOR_VERSION,&context,&error)<0)
   throw std::runtime_error(std::string("ODPI-C context creation failed: ")+(error.message?error.message:"unknown error"));
  if(dpiConn_create(context,user.data(),length(user),password.data(),length(password),
      connect_string.data(),length(connect_string),nullptr,nullptr,&connection)<0) {
   dpiContext_getError(context,&error);
   const std::string message=error.message?std::string(error.message,error.messageLength):"unknown Oracle connection error";
   dpiContext_destroy(context);context=nullptr;
   throw std::runtime_error("Oracle connection failed: "+message);
  }
 }
 ~Impl() {
  if(connection) dpiConn_release(connection);
  if(context) dpiContext_destroy(context);
 }
 void execute(const std::string& sql,const std::vector<std::pair<std::string,std::string>>& binds={}) {
  dpiStmt* statement=nullptr;
  if(dpiConn_prepareStmt(connection,0,sql.data(),length(sql),nullptr,0,&statement)<0)
   fail("prepare statement");
  try {
   for(const auto& [name,value]:binds) {
    dpiData data{};
    dpiData_setBytes(&data,const_cast<char*>(value.data()),length(value));
    if(dpiStmt_bindValueByName(statement,name.data(),length(name),DPI_NATIVE_TYPE_BYTES,&data)<0)
     fail("bind "+name);
   }
   uint32_t query_columns=0;
   if(dpiStmt_execute(statement,DPI_MODE_EXEC_DEFAULT,&query_columns)<0) fail("execute statement");
   dpiStmt_release(statement);
  } catch(...) {
   dpiStmt_release(statement);
   throw;
  }
 }
 [[noreturn]] void fail(const std::string& action) {
  dpiErrorInfo error{};dpiContext_getError(context,&error);
  const std::string message=error.message?std::string(error.message,error.messageLength):"unknown ODPI-C error";
  throw std::runtime_error("Oracle "+action+" failed: "+message);
 }
};
OracleRepository::OracleRepository(const std::string& user,const std::string& password,const std::string& connect_string)
 :impl_(std::make_unique<Impl>(user,password,connect_string)) {}
OracleRepository::~OracleRepository()=default;
void OracleRepository::persist_snapshot(const std::string& run_id,const simulation::RuntimeSnapshot& snapshot) {
 if(run_id.empty()) throw std::invalid_argument("Simulation run ID cannot be empty");
 try {
  impl_->execute("BEGIN MFCX_PERSISTENCE.TOUCH_RUN(:p_run_id); END;",{{"p_run_id",run_id}});
  impl_->execute("BEGIN MFCX_PERSISTENCE.RECORD_SNAPSHOT(:p_run_id,:p_events_processed,:p_events_pending); END;",
   {{"p_run_id",run_id},{"p_events_processed",std::to_string(snapshot.events_processed)},{"p_events_pending",std::to_string(snapshot.events_pending)}});
  for(const auto& item:snapshot.equipment)
   impl_->execute("BEGIN MFCX_PERSISTENCE.UPSERT_EQUIPMENT(:p_id,:p_status,:p_occupancy,:p_capacity); END;",
    {{"p_id",item.id},{"p_status",item.status},{"p_occupancy",std::to_string(item.occupancy)},{"p_capacity",std::to_string(item.capacity)}});
  for(const auto& item:snapshot.pallets)
   impl_->execute("BEGIN MFCX_PERSISTENCE.UPSERT_PALLET(:p_id,:p_destination,:p_station,:p_status,:p_conveyor); END;",
    {{"p_id",item.id},{"p_destination",item.destination},{"p_station",item.current_station},{"p_status",item.status},{"p_conveyor",item.active_conveyor}});
  for(const auto& item:snapshot.incidents) {
   impl_->execute("BEGIN MFCX_PERSISTENCE.UPSERT_INCIDENT(:p_run_id,:p_id,:p_dedupe,:p_title,:p_description,:p_asset,:p_severity,:p_status,:p_created,:p_root_cause,:p_resolution); END;",
    {{"p_run_id",run_id},{"p_id",item.id},{"p_dedupe",item.deduplication_key},{"p_title",item.title},{"p_description",item.description},{"p_asset",item.asset_id},
     {"p_severity",severity_name(item.severity)},{"p_status",incidents::to_string(item.status)},{"p_created",timestamp(item.created_at)},
     {"p_root_cause",item.root_cause},{"p_resolution",item.resolution}});
   for(const auto& audit:item.audit)
    impl_->execute("BEGIN MFCX_PERSISTENCE.ADD_INCIDENT_AUDIT(:p_run_id,:p_incident_id,:p_at,:p_action,:p_actor,:p_detail); END;",
     {{"p_run_id",run_id},{"p_incident_id",item.id},{"p_at",timestamp(audit.at)},{"p_action",audit.action},{"p_actor",audit.actor},{"p_detail",audit.detail}});
  }
  if(dpiConn_commit(impl_->connection)<0) impl_->fail("commit transaction");
 } catch(...) {
  dpiConn_rollback(impl_->connection);
  throw;
 }
}
}
