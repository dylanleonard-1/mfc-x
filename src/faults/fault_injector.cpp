#include "mfc/faults/fault_injector.hpp"
#include <chrono>
#include <stdexcept>
#include <utility>
namespace mfc::faults {
FaultInjector::FaultInjector(events::EventQueue& queue):queue_(queue){}
bool FaultInjector::inject(FaultKind kind,std::string asset,std::string description,Severity severity,std::uint64_t id)const {
 if(asset.empty()||description.empty()) throw std::invalid_argument("Fault asset and description are required");
 return queue_.push({id,std::chrono::system_clock::now(),FaultInjected{kind,std::move(asset),std::move(description),severity}});
}
bool FaultInjector::fail_conveyor(std::string id,std::uint64_t event_id)const{return inject(FaultKind::conveyor_failure,std::move(id),"Conveyor stopped unexpectedly",Severity::critical,event_id);}
bool FaultInjector::timeout_scanner(std::string id,std::uint64_t event_id)const{return inject(FaultKind::scanner_timeout,std::move(id),"Barcode scanner timed out",Severity::high,event_id);}
bool FaultInjector::jam_conveyor(std::string id,std::uint64_t event_id)const{return inject(FaultKind::conveyor_jam,std::move(id),"Conveyor jam detected",Severity::high,event_id);}
bool FaultInjector::delay_network(std::string id,std::uint64_t event_id)const{return inject(FaultKind::network_delay,std::move(id),"Network communication delayed",Severity::medium,event_id);}
bool FaultInjector::duplicate_event(std::string id,std::uint64_t event_id)const{return inject(FaultKind::duplicate_event,std::move(id),"Duplicate sensor event detected",Severity::medium,event_id);}
}
