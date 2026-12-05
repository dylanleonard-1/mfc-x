#pragma once
#include "mfc/events/event_queue.hpp"
#include <atomic>
#include <cstddef>
#include <exception>
#include <functional>
#include <thread>
#include <vector>
namespace mfc::events {
class WorkerPool final {
public:
 using Handler=std::function<void(const Event&)>;
 using ErrorHandler=std::function<void(const Event&,const std::exception_ptr&)>;
 WorkerPool(EventQueue& queue,std::size_t worker_count,Handler handler,ErrorHandler on_error={});
 ~WorkerPool();
 WorkerPool(const WorkerPool&)=delete;
 WorkerPool& operator=(const WorkerPool&)=delete;
 void shutdown();
 std::size_t processed_count()const noexcept;
private:
 void run();
 EventQueue& queue_;
 Handler handler_;
 ErrorHandler on_error_;
 std::vector<std::thread> workers_;
 std::atomic<std::size_t> processed_{0};
 std::atomic<bool> stopped_{false};
};
}
