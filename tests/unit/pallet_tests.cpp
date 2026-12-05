#include "mfc/core/pallet.hpp"
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
namespace {
void require(bool ok,const std::string& message) { if(!ok) throw std::runtime_error(message); }
template<class E,class F> void require_throws(F&& fn,const std::string& message) { try { std::forward<F>(fn)(); } catch(const E&) { return; } throw std::runtime_error(message); }
void test_creation() { const mfc::core::Pallet p{"P1","D1"}; require(p.id()=="P1","ID"); require(p.destination()=="D1","destination"); require(p.status()==mfc::core::PalletStatus::created,"initial status"); }
void test_lifecycle() { mfc::core::Pallet p{"P2","D2"}; p.dispatch(); require(p.status()==mfc::core::PalletStatus::in_transit,"dispatch"); p.deliver(); require(p.status()==mfc::core::PalletStatus::delivered,"delivery"); }
void test_invalid_transitions() { mfc::core::Pallet p{"P3","D3"}; require_throws<std::logic_error>([&]{p.deliver();},"created cannot deliver"); p.dispatch(); require_throws<std::logic_error>([&]{p.dispatch();},"double dispatch"); p.deliver(); require_throws<std::logic_error>([&]{p.mark_exception("late");},"delivered terminal"); }
void test_validation() { require_throws<std::invalid_argument>([]{mfc::core::Pallet p{"","D"};},"empty ID"); require_throws<std::invalid_argument>([]{mfc::core::Pallet p{"P",""};},"empty destination"); }
void test_exception() { mfc::core::Pallet p{"P4","D4"}; p.dispatch(); p.mark_exception("CV-3 stopped"); require(p.status()==mfc::core::PalletStatus::exception,"exception state"); require(p.exception_reason()=="CV-3 stopped","exception reason"); }
}
int main() { try { test_creation(); test_lifecycle(); test_invalid_transitions(); test_validation(); test_exception(); std::cout<<"All pallet tests passed.\n"; return 0; } catch(const std::exception& e) { std::cerr<<"Test failure: "<<e.what()<<'\n'; return 1; } }
