#pragma once
#include <string>
#include <string_view>
namespace mfc::core {
enum class PalletStatus { created, in_transit, delivered, exception };
[[nodiscard]] std::string_view to_string(PalletStatus status) noexcept;
class Pallet final {
public:
 Pallet(std::string id, std::string destination);
 [[nodiscard]] const std::string& id() const noexcept;
 [[nodiscard]] const std::string& destination() const noexcept;
 [[nodiscard]] PalletStatus status() const noexcept;
 [[nodiscard]] const std::string& exception_reason() const noexcept;
 void dispatch();
 void deliver();
 void mark_exception(std::string reason);
 void restore_state(PalletStatus status, std::string exception_reason = {});
private:
 std::string id_;
 std::string destination_;
 PalletStatus status_{PalletStatus::created};
 std::string exception_reason_;
};
}
