#include "mfc/database/oracle_repository.hpp"
#include <dpi.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <functional>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <unordered_map>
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
std::chrono::system_clock::time_point parse_timestamp(const std::string& value) {
 std::tm tm{}; std::istringstream input(value);
 input>>std::get_time(&tm,"%Y-%m-%dT%H:%M:%S");
 if(input.fail()) throw std::runtime_error("Invalid timestamp returned by Oracle: "+value);
#ifdef _WIN32
 auto result=std::chrono::system_clock::from_time_t(_mkgmtime(&tm));
#else
 auto result=std::chrono::system_clock::from_time_t(timegm(&tm));
#endif
 const auto dot=value.find('.');
 if(dot!=std::string::npos) {
  std::string digits=value.substr(dot+1,6);
  digits.resize(6,'0');
  result+=std::chrono::microseconds(std::stoll(digits));
 }
 return result;
}
std::uint32_t length(const std::string& value) {
 if(value.size()>UINT32_MAX) throw std::length_error("Oracle bind value exceeds ODPI-C length limit");
 return static_cast<std::uint32_t>(value.size());
}
std::string severity_name(faults::Severity value) { return faults::to_string(value); }
faults::Severity parse_severity(const std::string& value) {
 if(value=="LOW")return faults::Severity::low;
 if(value=="MEDIUM")return faults::Severity::medium;
 if(value=="HIGH")return faults::Severity::high;
 if(value=="CRITICAL")return faults::Severity::critical;
 throw std::runtime_error("Unknown incident severity returned by Oracle: "+value);
}
incidents::IncidentStatus parse_incident_status(const std::string& value) {
 if(value=="OPEN")return incidents::IncidentStatus::open;
 if(value=="INVESTIGATING")return incidents::IncidentStatus::investigating;
 if(value=="RESOLVED")return incidents::IncidentStatus::resolved;
 if(value=="CLOSED")return incidents::IncidentStatus::closed;
 throw std::runtime_error("Unknown incident status returned by Oracle: "+value);
}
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
 void bind(dpiStmt* statement,const std::vector<std::pair<std::string,std::string>>& binds) {
  for(const auto& [name,value]:binds) {
   dpiData data{};
   dpiData_setBytes(&data,const_cast<char*>(value.data()),length(value));
   if(dpiStmt_bindValueByName(statement,name.data(),length(name),DPI_NATIVE_TYPE_BYTES,&data)<0)
    fail("bind "+name);
  }
 }
 void execute(const std::string& sql,const std::vector<std::pair<std::string,std::string>>& binds={}) {
  dpiStmt* statement=nullptr;
  if(dpiConn_prepareStmt(connection,0,sql.data(),length(sql),nullptr,0,&statement)<0)
   fail("prepare statement");
  try {
   bind(statement,binds);
   uint32_t query_columns=0;
   if(dpiStmt_execute(statement,DPI_MODE_EXEC_DEFAULT,&query_columns)<0) fail("execute statement");
   if(dpiStmt_release(statement)<0) fail("release statement");
  } catch(...) {
   dpiStmt_release(statement);
   throw;
  }
 }
 void query(const std::string& sql,const std::vector<std::pair<std::string,std::string>>& binds,
            const std::function<void(const std::vector<std::string>&)>& consume) {
  dpiStmt* statement=nullptr;
  if(dpiConn_prepareStmt(connection,0,sql.data(),length(sql),nullptr,0,&statement)<0)
   fail("prepare query");
  try {
   bind(statement,binds);
   uint32_t columns=0;
   if(dpiStmt_execute(statement,DPI_MODE_EXEC_DEFAULT,&columns)<0) fail("execute query");
   int found=0; uint32_t row=0;
   while(true) {
    if(dpiStmt_fetch(statement,&found,&row)<0) fail("fetch query row");
    if(!found) break;
    std::vector<std::string> values; values.reserve(columns);
    for(uint32_t i=1;i<=columns;++i) {
     dpiNativeTypeNum native_type{}; dpiData* data=nullptr;
     if(dpiStmt_getQueryValue(statement,i,&native_type,&data)<0) fail("read query column");
     if(dpiData_getIsNull(data)) { values.emplace_back(); continue; }
     if(native_type!=DPI_NATIVE_TYPE_BYTES) throw std::runtime_error("Oracle query returned a non-text value");
     const dpiBytes* bytes=dpiData_getBytes(data);
     values.emplace_back(bytes->ptr,bytes->length);
    }
    consume(values);
   }
   if(dpiStmt_release(statement)<0) fail("release query");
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
  std::string snapshot_id;
  impl_->query("SELECT TO_CHAR(MFCX_SNAPSHOT_SEQ.NEXTVAL) FROM DUAL",{},
   [&](const auto& row){if(!row.empty()) snapshot_id=row.at(0);});
  if(snapshot_id.empty()) throw std::runtime_error("Oracle did not allocate a snapshot ID");
  impl_->execute("BEGIN MFCX_PERSISTENCE.RECORD_SNAPSHOT(:p_run_id,:p_snapshot_id,:p_events_processed,:p_events_pending); END;",
   {{"p_run_id",run_id},{"p_snapshot_id",snapshot_id},{"p_events_processed",std::to_string(snapshot.events_processed)},{"p_events_pending",std::to_string(snapshot.events_pending)}});
  for(const auto& item:snapshot.equipment) {
   impl_->execute("BEGIN MFCX_PERSISTENCE.RECORD_SNAPSHOT_EQUIPMENT(:p_run_id,:p_snapshot_id,:p_id,:p_status,:p_occupancy,:p_capacity); END;",
    {{"p_run_id",run_id},{"p_snapshot_id",snapshot_id},{"p_id",item.id},{"p_status",item.status},
     {"p_occupancy",std::to_string(item.occupancy)},{"p_capacity",std::to_string(item.capacity)}});
   impl_->execute("BEGIN MFCX_PERSISTENCE.UPSERT_EQUIPMENT(:p_run_id,:p_id,:p_status,:p_occupancy,:p_capacity); END;",
    {{"p_run_id",run_id},{"p_id",item.id},{"p_status",item.status},{"p_occupancy",std::to_string(item.occupancy)},{"p_capacity",std::to_string(item.capacity)}});
  }
  for(const auto& item:snapshot.pallets) {
   impl_->execute("BEGIN MFCX_PERSISTENCE.RECORD_SNAPSHOT_PALLET(:p_run_id,:p_snapshot_id,:p_id,:p_destination,:p_station,:p_status,:p_conveyor,:p_exception_reason); END;",
    {{"p_run_id",run_id},{"p_snapshot_id",snapshot_id},{"p_id",item.id},{"p_destination",item.destination},
     {"p_station",item.current_station},{"p_status",item.status},{"p_conveyor",item.active_conveyor},{"p_exception_reason",item.exception_reason}});
   impl_->execute("BEGIN MFCX_PERSISTENCE.UPSERT_PALLET(:p_run_id,:p_id,:p_destination,:p_station,:p_status,:p_conveyor,:p_exception_reason); END;",
    {{"p_run_id",run_id},{"p_id",item.id},{"p_destination",item.destination},{"p_station",item.current_station},{"p_status",item.status},
     {"p_conveyor",item.active_conveyor},{"p_exception_reason",item.exception_reason}});
  }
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
std::optional<RecoveredSimulation> OracleRepository::load_latest_active_run() {
 std::optional<RecoveredSimulation> recovered;
 impl_->query("SELECT RUN_ID FROM MFCX_SIMULATION_RUN WHERE RUN_STATUS='ACTIVE' ORDER BY LAST_SEEN_AT DESC FETCH FIRST 1 ROW ONLY",{},
  [&](const auto& row){if(!row.empty()) {recovered.emplace();recovered->run_id=row[0];}});
 if(!recovered) return std::nullopt;
 auto& snapshot=recovered->snapshot;
 impl_->query("SELECT TO_CHAR(EVENTS_PROCESSED),TO_CHAR(EVENTS_PENDING) FROM MFCX_SIMULATION_SNAPSHOT WHERE RUN_ID=:p_run_id ORDER BY CAPTURED_AT DESC,SNAPSHOT_ID DESC FETCH FIRST 1 ROW ONLY",
  {{"p_run_id",recovered->run_id}},[&](const auto& row){snapshot.events_processed=std::stoull(row.at(0));snapshot.events_pending=0;});
 impl_->query("SELECT EQUIPMENT_ID,STATUS,TO_CHAR(OCCUPANCY),TO_CHAR(CAPACITY) FROM MFCX_EQUIPMENT WHERE RUN_ID=:p_run_id ORDER BY EQUIPMENT_ID",
  {{"p_run_id",recovered->run_id}},[&](const auto& row){snapshot.equipment.push_back({row.at(0),row.at(1),static_cast<std::size_t>(std::stoull(row.at(2))),static_cast<std::size_t>(std::stoull(row.at(3)))});});
 impl_->query("SELECT PALLET_ID,DESTINATION,CURRENT_STATION,STATUS,NVL(ACTIVE_CONVEYOR,' '),NVL(EXCEPTION_REASON,' ') FROM MFCX_PALLET WHERE RUN_ID=:p_run_id ORDER BY PALLET_ID",
  {{"p_run_id",recovered->run_id}},[&](const auto& row){snapshot.pallets.push_back({row.at(0),row.at(1),row.at(2),row.at(3),row.at(4)==" "?std::string{}:row.at(4),row.at(5)==" "?std::string{}:row.at(5)});});
 impl_->query("SELECT INCIDENT_ID,DEDUPLICATION_KEY,TITLE,DESCRIPTION,ASSET_ID,SEVERITY,STATUS,TO_CHAR(CREATED_AT,'YYYY-MM-DD\"T\"HH24:MI:SS.FF6TZH:TZM'),NVL(ROOT_CAUSE,' '),NVL(RESOLUTION,' ') FROM MFCX_INCIDENT WHERE RUN_ID=:p_run_id ORDER BY CREATED_AT,INCIDENT_ID",
  {{"p_run_id",recovered->run_id}},[&](const auto& row){
   incidents::Incident item;item.id=row.at(0);item.deduplication_key=row.at(1);item.title=row.at(2);item.description=row.at(3);item.asset_id=row.at(4);
   item.severity=parse_severity(row.at(5));item.status=parse_incident_status(row.at(6));item.created_at=parse_timestamp(row.at(7));
   item.root_cause=row.at(8)==" "?std::string{}:row.at(8);item.resolution=row.at(9)==" "?std::string{}:row.at(9);
   snapshot.incidents.push_back(std::move(item));
  });
 impl_->query("SELECT INCIDENT_ID,TO_CHAR(OCCURRED_AT,'YYYY-MM-DD\"T\"HH24:MI:SS.FF6TZH:TZM'),ACTION,ACTOR,DETAIL FROM MFCX_INCIDENT_AUDIT WHERE RUN_ID=:p_run_id ORDER BY OCCURRED_AT,AUDIT_ID",
  {{"p_run_id",recovered->run_id}},[&](const auto& row){
   auto incident=std::find_if(snapshot.incidents.begin(),snapshot.incidents.end(),[&](const auto& item){return item.id==row.at(0);});
   if(incident!=snapshot.incidents.end())incident->audit.push_back({parse_timestamp(row.at(1)),row.at(2),row.at(3),row.at(4)});
  });
 return recovered;
}

namespace {
std::string json_string(const std::string& value) {
 std::ostringstream out; out << '"';
 for (unsigned char ch : value) {
  switch (ch) {
   case '"': out << "\\\""; break;
   case '\\': out << "\\\\"; break;
   case '\b': out << "\\b"; break;
   case '\f': out << "\\f"; break;
   case '\n': out << "\\n"; break;
   case '\r': out << "\\r"; break;
   case '\t': out << "\\t"; break;
   default: if (ch < 0x20) out << ' '; else out << static_cast<char>(ch);
  }
 }
 out << '"'; return out.str();
}
}
std::string OracleRepository::historical_runs_json() {
 std::ostringstream out; out << "{\"runs\":[";
 bool first=true;
 impl_->query(
  "SELECT r.RUN_ID,r.RUN_STATUS,"
  "TO_CHAR(r.STARTED_AT,'YYYY-MM-DD\"T\"HH24:MI:SS.FF6TZH:TZM'),"
  "TO_CHAR(r.LAST_SEEN_AT,'YYYY-MM-DD\"T\"HH24:MI:SS.FF6TZH:TZM'),"
  "TO_CHAR((SELECT COUNT(*) FROM MFCX_SIMULATION_SNAPSHOT s WHERE s.RUN_ID=r.RUN_ID)),"
  "TO_CHAR((SELECT COUNT(*) FROM MFCX_INCIDENT i WHERE i.RUN_ID=r.RUN_ID)) "
  "FROM MFCX_SIMULATION_RUN r ORDER BY r.STARTED_AT DESC,r.RUN_ID",
  {},[&](const auto& row) {
   if(!first) out << ','; first=false;
   out << "{\"run_id\":" << json_string(row.at(0)) << ",\"status\":" << json_string(row.at(1))
       << ",\"started_at\":" << json_string(row.at(2)) << ",\"last_seen_at\":" << json_string(row.at(3))
       << ",\"snapshot_count\":" << row.at(4) << ",\"incident_count\":" << row.at(5) << '}';
  });
 out << "]}"; return out.str();
}
std::string OracleRepository::historical_incidents_json(const std::string& run_id,const std::string& incident_id) {
 std::ostringstream out; out << "{\"incidents\":[";
 bool first=true;
 std::string sql =
  "SELECT RUN_ID,INCIDENT_ID,TITLE,DESCRIPTION,ASSET_ID,SEVERITY,STATUS,"
  "TO_CHAR(CREATED_AT,'YYYY-MM-DD\"T\"HH24:MI:SS.FF6TZH:TZM'),NVL(ROOT_CAUSE,' '),NVL(RESOLUTION,' ') "
  "FROM MFCX_INCIDENT WHERE 1=1 ";
 std::vector<std::pair<std::string,std::string>> binds;
 if(!run_id.empty()) { sql += "AND RUN_ID=:p_run_id "; binds.emplace_back("p_run_id",run_id); }
 if(!incident_id.empty()) { sql += "AND INCIDENT_ID=:p_incident_id "; binds.emplace_back("p_incident_id",incident_id); }
 sql += "ORDER BY CREATED_AT DESC,RUN_ID,INCIDENT_ID";
 impl_->query(sql,binds,[&](const auto& r) {
  if(!first) out << ','; first=false;
  out << "{\"run_id\":" << json_string(r.at(0)) << ",\"incident_id\":" << json_string(r.at(1))
      << ",\"title\":" << json_string(r.at(2)) << ",\"description\":" << json_string(r.at(3))
      << ",\"asset_id\":" << json_string(r.at(4)) << ",\"severity\":" << json_string(r.at(5))
      << ",\"status\":" << json_string(r.at(6)) << ",\"created_at\":" << json_string(r.at(7))
      << ",\"root_cause\":" << json_string(r.at(8)==" "?std::string{}:r.at(8))
      << ",\"resolution\":" << json_string(r.at(9)==" "?std::string{}:r.at(9)) << '}';
 });
 out << "]}"; return out.str();
}
std::string OracleRepository::historical_audit_json(const std::string& run_id,const std::string& incident_id) {
 if(run_id.empty()) throw std::invalid_argument("Run ID is required for audit history");
 std::ostringstream out; out << "{\"audit\":[";
 bool first=true;
 std::string sql =
  "SELECT RUN_ID,INCIDENT_ID,TO_CHAR(OCCURRED_AT,'YYYY-MM-DD\"T\"HH24:MI:SS.FF6TZH:TZM'),ACTION,ACTOR,DETAIL "
  "FROM MFCX_INCIDENT_AUDIT WHERE RUN_ID=:p_run_id ";
 std::vector<std::pair<std::string,std::string>> binds{{"p_run_id",run_id}};
 if(!incident_id.empty()) { sql += "AND INCIDENT_ID=:p_incident_id "; binds.emplace_back("p_incident_id",incident_id); }
 sql += "ORDER BY OCCURRED_AT,AUDIT_ID";
 impl_->query(sql,binds,[&](const auto& row) {
  if(!first) out << ','; first=false;
  out << "{\"run_id\":" << json_string(row.at(0)) << ",\"incident_id\":" << json_string(row.at(1))
      << ",\"occurred_at\":" << json_string(row.at(2)) << ",\"action\":" << json_string(row.at(3))
      << ",\"actor\":" << json_string(row.at(4)) << ",\"detail\":" << json_string(row.at(5)) << '}';
 });
 out << "]}"; return out.str();
}
std::string OracleRepository::historical_snapshots_json(const std::string& run_id) {
 if(run_id.empty()) throw std::invalid_argument("Run ID is required for snapshot history");
 struct SnapshotRow { std::string id,run,at,processed,pending; };
 std::vector<SnapshotRow> snapshots;
 impl_->query(
  "SELECT TO_CHAR(SNAPSHOT_ID),RUN_ID,"
  "TO_CHAR(CAPTURED_AT,'YYYY-MM-DD\"T\"HH24:MI:SS.FF6TZH:TZM'),"
  "TO_CHAR(EVENTS_PROCESSED),TO_CHAR(EVENTS_PENDING) FROM MFCX_SIMULATION_SNAPSHOT "
  "WHERE RUN_ID=:p_run_id ORDER BY CAPTURED_AT DESC,SNAPSHOT_ID DESC FETCH FIRST 500 ROWS ONLY",
  {{"p_run_id",run_id}},[&](const auto& row) {
   snapshots.push_back({row.at(0),row.at(1),row.at(2),row.at(3),row.at(4)});
  });
 std::unordered_map<std::string,std::vector<std::vector<std::string>>> equipment,pallets;
 impl_->query(
  "SELECT TO_CHAR(SNAPSHOT_ID),EQUIPMENT_ID,STATUS,TO_CHAR(OCCUPANCY),TO_CHAR(CAPACITY) "
  "FROM MFCX_SNAPSHOT_EQUIPMENT WHERE RUN_ID=:p_run_id ORDER BY SNAPSHOT_ID DESC,EQUIPMENT_ID",
  {{"p_run_id",run_id}},[&](const auto& row) {
   equipment[row.at(0)].push_back({row.at(1),row.at(2),row.at(3),row.at(4)});
  });
 impl_->query(
  "SELECT TO_CHAR(SNAPSHOT_ID),PALLET_ID,DESTINATION,CURRENT_STATION,STATUS,"
  "NVL(ACTIVE_CONVEYOR,' '),NVL(EXCEPTION_REASON,' ') FROM MFCX_SNAPSHOT_PALLET "
  "WHERE RUN_ID=:p_run_id ORDER BY SNAPSHOT_ID DESC,PALLET_ID",
  {{"p_run_id",run_id}},[&](const auto& row) {
   pallets[row.at(0)].push_back({row.at(1),row.at(2),row.at(3),row.at(4),
                                  row.at(5)==" "?std::string{}:row.at(5),
                                  row.at(6)==" "?std::string{}:row.at(6)});
  });
 std::ostringstream out; out << "{\"snapshots\":[";
 for(std::size_t i=0;i<snapshots.size();++i) {
  const auto& snapshot=snapshots[i]; if(i) out << ',';
  out << "{\"snapshot_id\":" << json_string(snapshot.id)
      << ",\"run_id\":" << json_string(snapshot.run)
      << ",\"captured_at\":" << json_string(snapshot.at)
      << ",\"events_processed\":" << snapshot.processed
      << ",\"events_pending\":" << snapshot.pending << ",\"equipment\":[";
  bool first=true;
  for(const auto& item:equipment[snapshot.id]) {
   if(!first) out << ','; first=false;
   out << "{\"id\":" << json_string(item.at(0)) << ",\"status\":" << json_string(item.at(1))
       << ",\"occupancy\":" << item.at(2) << ",\"capacity\":" << item.at(3) << '}';
  }
  out << "],\"pallets\":[";
  first=true;
  for(const auto& item:pallets[snapshot.id]) {
   if(!first) out << ','; first=false;
   out << "{\"id\":" << json_string(item.at(0)) << ",\"destination\":" << json_string(item.at(1))
       << ",\"current_station\":" << json_string(item.at(2)) << ",\"status\":" << json_string(item.at(3))
       << ",\"active_conveyor\":" << json_string(item.at(4))
       << ",\"exception_reason\":" << json_string(item.at(5)) << '}';
  }
  out << "]}";
 }
 out << "]}"; return out.str();
}

}
