#include "mfc/faults/fault_monitor.hpp"
#include <stdexcept>
#include <string>
namespace mfc::faults {
FaultMonitor::FaultMonitor(core::Warehouse& warehouse,incidents::IncidentManager& incidents):warehouse_(warehouse),incidents_(incidents){}
std::size_t FaultMonitor::duplicate_events_ignored()const noexcept{return duplicates_ignored_;}
bool FaultMonitor::process(const events::Event& event){
 if(!processed_event_ids_.insert(event.id).second){++duplicates_ignored_;return false;}
 if(const auto* fault=std::get_if<FaultInjected>(&event.payload)){
  if(fault->kind==FaultKind::conveyor_failure||fault->kind==FaultKind::conveyor_jam){
   try{warehouse_.conveyor(fault->asset_id).set_status(core::ConveyorStatus::faulted);}catch(const std::out_of_range&){}
  }
  return incidents_.create("FAULT:"+to_string(fault->kind)+":"+fault->asset_id,to_string(fault->kind)+" on "+fault->asset_id,fault->description,fault->asset_id,fault->severity).created;
 }
 if(const auto* occupancy=std::get_if<events::ConveyorOccupancyChanged>(&event.payload)){
  if(occupancy->capacity>0&&occupancy->occupancy>=occupancy->capacity){
   try{warehouse_.conveyor(occupancy->conveyor_id).set_status(core::ConveyorStatus::stopped);}catch(const std::out_of_range&){}
   return incidents_.create("JAM:"+occupancy->conveyor_id,"Conveyor capacity reached: "+occupancy->conveyor_id,"Conveyor occupancy reached or exceeded its capacity",occupancy->conveyor_id,Severity::high).created;
  }
  return false;
 }
 if(const auto* status=std::get_if<events::ConveyorStatusChanged>(&event.payload)){
  if(status->status!="OPERATIONAL")return incidents_.create("STATUS:"+status->conveyor_id+":"+status->status,"Conveyor is "+status->status+": "+status->conveyor_id,"Conveyor reported a non-operational status: "+status->status,status->conveyor_id,Severity::high).created;
  return false;
 }
 if(const auto* scan=std::get_if<events::BarcodeScanned>(&event.payload)){
  if(!scan->accepted)return incidents_.create("SCAN:"+scan->scanner_id+":"+scan->pallet_id,"Barcode scan rejected: "+scan->scanner_id,scan->detail,scan->scanner_id,Severity::medium).created;
 }
 return false;
}
}
