#include "mfc/core/pallet.hpp"
#include <exception>
#include <iostream>
int main() {
 try {
  std::cout << "MFC-X | Material Flow Control Simulator\n\n";
  mfc::core::Pallet pallet{"PLT-0001", "DOCK-07"};
  std::cout << "Pallet: " << pallet.id() << '\n' << "Destination: " << pallet.destination() << '\n' << "Initial status: " << mfc::core::to_string(pallet.status()) << '\n';
  pallet.dispatch();
  std::cout << "After dispatch: " << mfc::core::to_string(pallet.status()) << '\n';
  pallet.deliver();
  std::cout << "Final status: " << mfc::core::to_string(pallet.status()) << '\n';
 } catch(const std::exception& error) { std::cerr << "MFC-X error: " << error.what() << '\n'; return 1; }
 return 0;
}
