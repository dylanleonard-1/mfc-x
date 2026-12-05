#include "mfc/events/worker_pool.hpp"
#include <stdexcept>
#include <utility>
namespace mfc::events {
WorkerPool::WorkerPool(EventQueue& queue,std::size_t count,Handler handler,ErrorHandler on_error)
 :queue_(queue),handler_(std::move(handler)),on_error_(std::move(on_error)){
 if(count==0)throw std::invalid_argument("Worker count must be greater than zero");
 if(!handler_)throw std::invalid_argument("Worker handler is required");
 workers_.reserve(count);
 try{for(std::size_t i=0;i<count;++i)workers_.emplace_back([this]{run();});}
 catch(...){shutdown();throw;}
}
WorkerPool::~WorkerPool(){shutdown();}
void WorkerPool::run(){
 while(auto event=queue_.wait_pop()){
  try{handler_(*event);processed_.fetch_add(1,std::memory_order_relaxed);}
  catch(...){if(on_error_){try{on_error_(*event,std::current_exception());}catch(...){}}}
 }
}
void WorkerPool::shutdown(){
 if(stopped_.exchange(true))return;
 queue_.close();
 for(auto& worker:workers_)if(worker.joinable())worker.join();
 workers_.clear();
}
std::size_t WorkerPool::processed_count()const noexcept{return processed_.load(std::memory_order_relaxed);}
}
