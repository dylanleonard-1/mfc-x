#pragma once
#include "mfc/events/event.hpp"
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <queue>
namespace mfc::events {
class EventQueue final {
public:
 bool push(Event event);
 std::optional<Event> wait_pop();
 void close();
 bool is_closed() const;
 std::size_t size() const;
private:
 mutable std::mutex mutex_;
 std::condition_variable ready_;
 std::queue<Event> events_;
 bool closed_{false};
};
}
