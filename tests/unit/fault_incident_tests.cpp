#include "mfc/core/warehouse.hpp"
#include "mfc/faults/fault_injector.hpp"
#include "mfc/faults/fault_monitor.hpp"
#include "mfc/incidents/incident_manager.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class E,class F>void throws(F&& fn,const char* message){try{fn();}catch(const E&){return;}throw std::runtime_error(message);}
void injected_failure_creates_ticket_and_faults_belt(){
 mfc::core::Warehouse warehouse;warehouse.add_station({"A","Inbound"});warehouse.add_station({"B","Outbound"});warehouse.add_conveyor({"CV-1",4});warehouse.connect("CV-1","A","B");
 mfc::events::EventQueue queue;mfc::faults::FaultInjector injector(queue);mfc::incidents::IncidentManager incidents;mfc::faults::FaultMonitor monitor(warehouse,incidents);
 check(injector.fail_conveyor("CV-1",101),"fault event queued");auto event=queue.wait_pop();check(event.has_value(),"fault event available");check(monitor.process(*event),"incident created");check(warehouse.conveyor("CV-1").status()==mfc::core::ConveyorStatus::faulted,"failed belt marked faulted");check(incidents.all().size()==1,"one incident recorded");check(incidents.all()[0].severity==mfc::faults::Severity::critical,"critical severity assigned");
}
void duplicate_events_are_ignored(){
 mfc::core::Warehouse warehouse;mfc::incidents::IncidentManager incidents;mfc::faults::FaultMonitor monitor(warehouse,incidents);mfc::events::Event e{7,{},mfc::faults::FaultInjected{mfc::faults::FaultKind::scanner_timeout,"SCAN-1","Scanner timeout",mfc::faults::Severity::high}};
 check(monitor.process(e),"first event processed");check(!monitor.process(e),"duplicate event ignored");check(monitor.duplicate_events_ignored()==1,"duplicate counter increments");check(incidents.all().size()==1,"duplicate does not create second ticket");
}
void lifecycle_and_audit_are_enforced(){
 mfc::incidents::IncidentManager manager;auto created=manager.create("K1","Scanner timeout","No response","SCAN-1",mfc::faults::Severity::high);check(created.created,"incident created");check(!manager.create("K1","Duplicate","Duplicate","SCAN-1",mfc::faults::Severity::low).created,"deduplication key is idempotent");
 throws<std::logic_error>([&]{manager.close(created.incident_id,"tech","verified");},"cannot close an open incident");
 manager.start_investigation(created.incident_id,"tech","Checking scanner connectivity");manager.resolve(created.incident_id,"tech","Scanner network path unavailable","Restored scanner link");manager.close(created.incident_id,"supervisor","Test scan succeeded");
 const auto& item=manager.get(created.incident_id);check(item.status==mfc::incidents::IncidentStatus::closed,"incident closed");check(item.root_cause=="Scanner network path unavailable","root cause retained");check(item.audit.size()==4,"all lifecycle steps audited");
}
void scanner_rejection_creates_incident(){
 mfc::core::Warehouse warehouse;mfc::incidents::IncidentManager incidents;mfc::faults::FaultMonitor monitor(warehouse,incidents);
 mfc::events::Event e{44,{},mfc::events::BarcodeScanned{"SCAN-2","PALLET-9","",false,"Missing destination"}};
 check(monitor.process(e),"rejected scan creates incident");check(incidents.all()[0].asset_id=="SCAN-2","scanner identified as affected asset");
}
}
int main(){try{injected_failure_creates_ticket_and_faults_belt();duplicate_events_are_ignored();lifecycle_and_audit_are_enforced();scanner_rejection_creates_incident();std::cout<<"All fault and incident tests passed.\\n";return 0;}catch(const std::exception& e){std::cerr<<"Test failure: "<<e.what()<<'\\n';return 1;}}
