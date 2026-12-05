#include "mfc/core/conveyor.hpp"
#include "mfc/devices/barcode_scanner.hpp"
#include "mfc/devices/conveyor_sensor.hpp"
#include "mfc/events/event_queue.hpp"
#include "mfc/events/worker_pool.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
namespace {
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void queue_close_drains(){mfc::events::EventQueue q;check(q.push({1,{},mfc::events::BarcodeScanned{"S","P","D",true,"ok"}}),"push before close");q.close();check(!q.push({2,{},mfc::events::BarcodeScanned{"S","P","D",true,"ok"}}),"reject after close");check(q.wait_pop().has_value(),"drain queued event");check(!q.wait_pop().has_value(),"closed empty queue returns empty");}
void sensors_emit_events(){mfc::events::EventQueue q;mfc::core::Conveyor c{"CV-1",4};c.load(2);mfc::devices::ConveyorSensor sensor{"SNS-1","CV-1",q};check(sensor.report_occupancy(c,1),"occupancy event");c.set_status(mfc::core::ConveyorStatus::faulted);check(sensor.report_status(c,2),"status event");auto e1=q.wait_pop();auto e2=q.wait_pop();check(std::get<mfc::events::ConveyorOccupancyChanged>(e1->payload).occupancy==2,"occupancy captured");check(std::get<mfc::events::ConveyorStatusChanged>(e2->payload).status=="FAULTED","fault status captured");}
void scanner_validates(){mfc::events::EventQueue q;mfc::devices::BarcodeScanner scanner{"SCAN-1",q};auto ok=scanner.scan("PALLET-1","DOCK-2",1);auto bad=scanner.scan("","",2);check(ok.accepted,"valid scan accepted");check(!bad.accepted,"empty scan rejected");check(std::get<mfc::events::BarcodeScanned>(q.wait_pop()->payload).accepted,"valid event emitted");check(!std::get<mfc::events::BarcodeScanned>(q.wait_pop()->payload).accepted,"invalid event emitted");}
void worker_pool_processes_all(){mfc::events::EventQueue q;std::atomic<int> handled{0};{mfc::events::WorkerPool pool(q,4,[&](const mfc::events::Event&){handled.fetch_add(1);});for(int i=0;i<100;++i)check(q.push({static_cast<std::uint64_t>(i),{},mfc::events::BarcodeScanned{"S","P","D",true,"ok"}}),"queue accepts event");pool.shutdown();check(pool.processed_count()==100,"all events processed");}check(handled.load()==100,"handler called for every event");}
void worker_errors_do_not_kill_pool(){mfc::events::EventQueue q;std::atomic<int> errors{0};std::atomic<int> handled{0};{mfc::events::WorkerPool pool(q,2,[&](const mfc::events::Event& e){if(e.id==1)throw std::runtime_error("simulated handler failure");handled.fetch_add(1);},[&](const mfc::events::Event&,const std::exception_ptr&){errors.fetch_add(1);});q.push({1,{},mfc::events::BarcodeScanned{"S","P","D",true,"ok"}});q.push({2,{},mfc::events::BarcodeScanned{"S","P","D",true,"ok"}});pool.shutdown();check(errors.load()==1,"failure routed to error handler");check(handled.load()==1,"other event still processed");}}
}
int main(){try{queue_close_drains();sensors_emit_events();scanner_validates();worker_pool_processes_all();worker_errors_do_not_kill_pool();std::cout<<"All event processing tests passed.\n";return 0;}catch(const std::exception& e){std::cerr<<"Test failure: "<<e.what()<<'\n';return 1;}}
