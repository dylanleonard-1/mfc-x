#pragma once
#include <cstddef>
#include <string>
namespace mfc::core {
enum class ConveyorStatus { operational, stopped, maintenance, faulted };
class Conveyor final {
public:
 Conveyor(std::string id, std::size_t capacity);
 const std::string& id() const noexcept;
 std::size_t capacity() const noexcept;
 std::size_t occupancy() const noexcept;
 ConveyorStatus status() const noexcept;
 std::size_t available_capacity() const noexcept;
 bool can_accept(std::size_t load = 1) const noexcept;
 void load(std::size_t amount = 1);
 void unload(std::size_t amount = 1);
 void set_status(ConveyorStatus status) noexcept;
 void restore_state(ConveyorStatus status, std::size_t occupancy);
private:
 std::string id_;
 std::size_t capacity_;
 std::size_t occupancy_{0};
 ConveyorStatus status_{ConveyorStatus::operational};
};
}
