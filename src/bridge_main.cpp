#include "mfc/core/conveyor.hpp"
#ifdef MFCX_WITH_ORACLE
#include "mfc/database/oracle_repository.hpp"
#endif
#include "mfc/core/station.hpp"
#include "mfc/faults/fault.hpp"
#include "mfc/simulation/simulation_runtime.hpp"
#include <chrono>
#include <cstdlib>
#include <memory>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace {
#ifdef MFCX_WITH_ORACLE
std::unique_ptr<mfc::database::OracleRepository> repository;
#endif
std::string database_status="DISABLED";
std::string run_id="MFCX-LOCAL";
std::string esc(const std::string& s) {
 std::ostringstream o;
 for(unsigned char c:s) { switch(c) {
 case '"': o<<"\\\""; break; case '\\': o<<"\\\\"; break; case '\b': o<<"\\b"; break;
 case '\f': o<<"\\f"; break; case '\n': o<<"\\n"; break; case '\r': o<<"\\r"; break; case '\t': o<<"\\t"; break;
 default: if(c<0x20) o<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<static_cast<int>(c)<<std::dec; else o<<static_cast<char>(c);
 }} return o.str();
}
std::string q(const std::string& s){return "\""+esc(s)+"\"";}
std::string time_string(std::chrono::system_clock::time_point value) {
 auto t=std::chrono::system_clock::to_time_t(value); std::tm tm{};
#ifdef _WIN32
 gmtime_s(&tm,&t);
#else
 gmtime_r(&t,&tm);
#endif
 std::ostringstream o; o<<std::put_time(&tm,"%Y-%m-%dT%H:%M:%SZ"); return o.str();
}
std::string json(const mfc::simulation::RuntimeSnapshot& s) {
#ifdef MFCX_WITH_ORACLE
 if(repository) repository->persist_snapshot(run_id,s);
#endif
 std::ostringstream o; o<<"{\"pallets\":[";
 for(std::size_t i=0;i<s.pallets.size();++i){const auto& p=s.pallets[i];if(i)o<<',';
 o<<"{\"id\":"<<q(p.id)<<",\"destination\":"<<q(p.destination)<<",\"current_station\":"<<q(p.current_station)<<",\"status\":"<<q(p.status)<<",\"active_conveyor\":"<<q(p.active_conveyor)<<",\"exception_reason\":"<<q(p.exception_reason)<<'}';}
 o<<"],\"equipment\":[";
 for(std::size_t i=0;i<s.equipment.size();++i){const auto& e=s.equipment[i];if(i)o<<',';
 o<<"{\"id\":"<<q(e.id)<<",\"status\":"<<q(e.status)<<",\"occupancy\":"<<e.occupancy<<",\"capacity\":"<<e.capacity<<'}';}
 o<<"],\"incidents\":[";
 for(std::size_t i=0;i<s.incidents.size();++i){const auto& x=s.incidents[i];if(i)o<<',';
 o<<"{\"id\":"<<q(x.id)<<",\"title\":"<<q(x.title)<<",\"description\":"<<q(x.description)<<",\"asset_id\":"<<q(x.asset_id)
 <<",\"severity\":"<<q(mfc::faults::to_string(x.severity))<<",\"status\":"<<q(mfc::incidents::to_string(x.status))
 <<",\"created_at\":"<<q(time_string(x.created_at))<<",\"root_cause\":"<<q(x.root_cause)<<",\"resolution\":"<<q(x.resolution)<<",\"audit\":[";
 for(std::size_t j=0;j<x.audit.size();++j){const auto& a=x.audit[j];if(j)o<<',';o<<"{\"at\":"<<q(time_string(a.at))<<",\"action\":"<<q(a.action)<<",\"actor\":"<<q(a.actor)<<",\"detail\":"<<q(a.detail)<<'}';}
 o<<"]}";}
 o<<"],\"events_processed\":"<<s.events_processed<<",\"events_pending\":"<<s.events_pending<<",\"database_status\":"<<q(database_status)<<'}';return o.str();
}
std::vector<std::string> fields(const std::string& line){std::vector<std::string> v;std::istringstream in(line);std::string x;while(std::getline(in,x,'\t'))v.push_back(x);return v;}
mfc::faults::FaultKind kind(const std::string& s){
 if(s=="CONVEYOR_FAILURE")return mfc::faults::FaultKind::conveyor_failure;
 if(s=="SCANNER_TIMEOUT")return mfc::faults::FaultKind::scanner_timeout;
 if(s=="CONVEYOR_JAM")return mfc::faults::FaultKind::conveyor_jam;
 if(s=="NETWORK_DELAY")return mfc::faults::FaultKind::network_delay;
 if(s=="DUPLICATE_EVENT")return mfc::faults::FaultKind::duplicate_event;
 throw std::invalid_argument("Unsupported fault kind");
}
mfc::faults::Severity severity(const std::string& s){
 if(s=="LOW")return mfc::faults::Severity::low;if(s=="MEDIUM")return mfc::faults::Severity::medium;
 if(s=="HIGH")return mfc::faults::Severity::high;if(s=="CRITICAL")return mfc::faults::Severity::critical;
 throw std::invalid_argument("Unsupported severity");
}
void error(const std::string& s){std::cout<<"{\"error\":"<<q(s)<<"}"<<std::endl;}
}
int main(){
 try {
 mfc::simulation::SimulationRuntime r{3};
 r.add_station({"A","Inbound"});r.add_station({"B","North transfer"});r.add_station({"C","South transfer"});r.add_station({"D","Outbound"});
 r.add_conveyor({"CV-AB",2});r.add_conveyor({"CV-BD",2});r.add_conveyor({"CV-AC",2});r.add_conveyor({"CV-CD",2});
 r.connect("CV-AB","A","B",1.0,false);r.connect("CV-BD","B","D",1.0,false);r.connect("CV-AC","A","C",2.0,false);r.connect("CV-CD","C","D",2.0,false);
 r.add_pallet("PLT-1001","A","D");
 const char* enabled=std::getenv("MFCX_ORACLE_ENABLED");
 const bool use_oracle=enabled&&std::string(enabled)=="1";
 run_id="MFCX-"+std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
 const char* configured_run=std::getenv("MFCX_SIMULATION_RUN_ID");
 const bool explicit_run_id=configured_run&&*configured_run;
 if(explicit_run_id) run_id=configured_run;
#ifdef MFCX_WITH_ORACLE
 if(use_oracle) {
  const char* user=std::getenv("MFCX_ORACLE_USER");
  const char* password=std::getenv("MFCX_ORACLE_PASSWORD");
  const char* connect=std::getenv("MFCX_ORACLE_CONNECT_STRING");
  if(!user||!password||!connect) throw std::runtime_error("Oracle enabled but required environment variables are missing");
  repository=std::make_unique<mfc::database::OracleRepository>(user,password,connect);
  database_status="CONNECTED";
  if(!explicit_run_id) {
   auto recovered=repository->load_latest_active_run();
   if(recovered) { run_id=recovered->run_id; r.restore(recovered->snapshot); }
  }
 }
#else
 if(use_oracle) throw std::runtime_error("Oracle support is not compiled in; use -DMFCX_ENABLE_ORACLE=ON with ODPI-C installed");
#endif
 r.start();
#ifdef MFCX_WITH_ORACLE
 if(repository) repository->persist_snapshot(run_id,r.snapshot());
#endif
 std::string line;
 while(std::getline(std::cin,line)){try{auto f=fields(line);
 if(!f.empty()&&f[0]=="SNAPSHOT"){r.wait_until_idle();std::cout<<json(r.snapshot())<<std::endl;}
 else if(!f.empty()&&f[0]=="TICK"){bool advanced=r.tick();r.wait_until_idle();std::cout<<"{\"advanced\":"<<(advanced?"true":"false")<<",\"snapshot\":"<<json(r.snapshot())<<'}'<<std::endl;}
 else if(f.size()==5&&f[0]=="FAULT"){bool accepted=r.inject_fault(kind(f[1]),f[2],f[3],severity(f[4]));r.wait_until_idle();std::cout<<"{\"accepted\":"<<(accepted?"true":"false")<<",\"snapshot\":"<<json(r.snapshot())<<'}'<<std::endl;}
 else if(f.size()==4&&f[0]=="INVESTIGATE"){r.investigate_incident(f[1],f[2],f[3]);std::cout<<"{\"snapshot\":"<<json(r.snapshot())<<'}'<<std::endl;}
 else if(f.size()==5&&f[0]=="RESOLVE"){r.resolve_incident(f[1],f[2],f[3],f[4]);std::cout<<"{\"snapshot\":"<<json(r.snapshot())<<'}'<<std::endl;}
 else if(f.size()==4&&f[0]=="CLOSE"){r.close_incident(f[1],f[2],f[3]);std::cout<<"{\"snapshot\":"<<json(r.snapshot())<<'}'<<std::endl;}
#ifdef MFCX_WITH_ORACLE
 else if(!f.empty()&&f[0]=="HISTORY_RUNS"&&f.size()==1){
  if(!repository) throw std::runtime_error("Historical retrieval requires Oracle persistence");
  std::cout<<repository->historical_runs_json()<<std::endl;
 }
 else if(!f.empty()&&f[0]=="HISTORY_INCIDENTS"&&(f.size()==2||f.size()==3)){
  if(!repository) throw std::runtime_error("Historical retrieval requires Oracle persistence");
  std::cout<<repository->historical_incidents_json(f[1],f.size()==3?f[2]:std::string{})<<std::endl;
 }
 else if(!f.empty()&&f[0]=="HISTORY_AUDIT"&&(f.size()==2||f.size()==3)){
  if(!repository) throw std::runtime_error("Historical retrieval requires Oracle persistence");
  std::cout<<repository->historical_audit_json(f[1],f.size()==3?f[2]:std::string{})<<std::endl;
 }
 else if(!f.empty()&&f[0]=="HISTORY_SNAPSHOTS"&&f.size()==2){
  if(!repository) throw std::runtime_error("Historical retrieval requires Oracle persistence");
  std::cout<<repository->historical_snapshots_json(f[1])<<std::endl;
 }
#endif
 else if(!f.empty()&&f[0]=="STOP"){r.stop();std::cout<<"{\"stopped\":true}"<<std::endl;break;}
 else error("Unknown command or invalid field count");
 }catch(const std::exception& e){error(e.what());}}
 r.stop();
 }catch(const std::exception& e){error(e.what());return 1;}return 0;
}
