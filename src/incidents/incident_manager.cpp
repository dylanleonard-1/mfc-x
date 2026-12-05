#include "mfc/incidents/incident_manager.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>
namespace mfc::incidents {
std::string to_string(IncidentStatus s){switch(s){case IncidentStatus::open:return "OPEN";case IncidentStatus::investigating:return "INVESTIGATING";case IncidentStatus::resolved:return "RESOLVED";case IncidentStatus::closed:return "CLOSED";}return "UNKNOWN";}
CreateIncidentResult IncidentManager::create(std::string key,std::string title,std::string description,std::string asset,faults::Severity severity){
 if(key.empty()||title.empty()||description.empty()||asset.empty())throw std::invalid_argument("Incident key, title, description and asset are required");
 if(auto it=by_deduplication_key_.find(key);it!=by_deduplication_key_.end())return {it->second,false};
 std::ostringstream id;id<<"INC-"<<std::setw(6)<<std::setfill('0')<<next_id_++;
 Incident item;item.id=id.str();item.deduplication_key=key;item.title=std::move(title);item.description=std::move(description);item.asset_id=std::move(asset);item.severity=severity;
 item.audit.push_back({item.created_at,"CREATED","SYSTEM","Incident automatically created"});
 by_id_[item.id]=incidents_.size();by_deduplication_key_[item.deduplication_key]=item.id;incidents_.push_back(std::move(item));return {incidents_.back().id,true};
}
Incident& IncidentManager::get_mutable(const std::string& id){auto it=by_id_.find(id);if(it==by_id_.end())throw std::out_of_range("Unknown incident: "+id);return incidents_.at(it->second);}
const Incident& IncidentManager::get(const std::string& id)const{auto it=by_id_.find(id);if(it==by_id_.end())throw std::out_of_range("Unknown incident: "+id);return incidents_.at(it->second);}
const std::vector<Incident>& IncidentManager::all()const noexcept{return incidents_;}
void IncidentManager::restore(std::vector<Incident> restored){
 incidents_.clear(); by_id_.clear(); by_deduplication_key_.clear(); next_id_=1;
 for(auto& item:restored){
  if(item.id.empty()||item.deduplication_key.empty()) throw std::invalid_argument("Restored incidents require IDs and deduplication keys");
  if(by_id_.contains(item.id)||by_deduplication_key_.contains(item.deduplication_key)) throw std::invalid_argument("Duplicate restored incident identity");
  by_id_[item.id]=incidents_.size(); by_deduplication_key_[item.deduplication_key]=item.id;
  if(item.id.rfind("INC-",0)==0){try{next_id_=std::max(next_id_,static_cast<std::size_t>(std::stoull(item.id.substr(4))+1));}catch(...) {}}
  incidents_.push_back(std::move(item));
 }
}
void IncidentManager::start_investigation(const std::string& id,std::string actor,std::string note){auto& i=get_mutable(id);if(i.status!=IncidentStatus::open)throw std::logic_error("Only OPEN incidents can enter investigation");if(actor.empty()||note.empty())throw std::invalid_argument("Actor and investigation note are required");i.status=IncidentStatus::investigating;i.audit.push_back({std::chrono::system_clock::now(),"INVESTIGATING",std::move(actor),std::move(note)});}
void IncidentManager::resolve(const std::string& id,std::string actor,std::string cause,std::string resolution){auto& i=get_mutable(id);if(i.status!=IncidentStatus::investigating)throw std::logic_error("Only INVESTIGATING incidents can be resolved");if(actor.empty()||cause.empty()||resolution.empty())throw std::invalid_argument("Actor, root cause and resolution are required");i.root_cause=std::move(cause);i.resolution=std::move(resolution);i.status=IncidentStatus::resolved;i.audit.push_back({std::chrono::system_clock::now(),"RESOLVED",std::move(actor),i.resolution});}
void IncidentManager::close(const std::string& id,std::string actor,std::string note){auto& i=get_mutable(id);if(i.status!=IncidentStatus::resolved)throw std::logic_error("Only RESOLVED incidents can be closed");if(actor.empty()||note.empty())throw std::invalid_argument("Actor and verification note are required");i.status=IncidentStatus::closed;i.audit.push_back({std::chrono::system_clock::now(),"CLOSED",std::move(actor),std::move(note)});}
}
