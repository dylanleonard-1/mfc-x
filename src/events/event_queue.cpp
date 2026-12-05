#include "mfc/events/event_queue.hpp"
#include <utility>
namespace mfc::events {
bool EventQueue::push(Event event){
 {std::lock_guard lock(mutex_);if(closed_)return false;events_.push(std::move(event));}
 ready_.notify_one();return true;
}
std::optional<Event> EventQueue::wait_pop(){
 std::unique_lock lock(mutex_);ready_.wait(lock,[this]{return closed_||!events_.empty();});
 if(events_.empty())return std::nullopt;
 Event event=std::move(events_.front());events_.pop();return event;
}
void EventQueue::close(){ {std::lock_guard lock(mutex_);closed_=true;}ready_.notify_all();}
bool EventQueue::is_closed()const{std::lock_guard lock(mutex_);return closed_;}
std::size_t EventQueue::size()const{std::lock_guard lock(mutex_);return events_.size();}
}
