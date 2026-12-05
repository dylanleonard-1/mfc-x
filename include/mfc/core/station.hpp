#pragma once
#include <string>
namespace mfc::core {
class Station final {
public:
 Station(std::string id,std::string name);
 const std::string& id() const noexcept;
 const std::string& name() const noexcept;
private:
 std::string id_;
 std::string name_;
};
}
