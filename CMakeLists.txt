cmake_minimum_required(VERSION 3.20)
project(MFCX VERSION 0.7.0 LANGUAGES CXX)
option(MFCX_ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)
option(MFCX_ENABLE_ORACLE "Enable Oracle persistence through ODPI-C" OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Threads REQUIRED)
add_library(mfc_core
    src/core/pallet.cpp
    src/core/conveyor.cpp
    src/core/station.cpp
    src/core/warehouse.cpp
    src/routing/route_planner.cpp
    src/events/event_queue.cpp
    src/events/worker_pool.cpp
    src/devices/conveyor_sensor.cpp
    src/devices/barcode_scanner.cpp
    src/faults/fault.cpp
    src/faults/fault_injector.cpp
    src/faults/fault_monitor.cpp
    src/incidents/incident_manager.cpp
    src/simulation/simulation_runtime.cpp
)
target_include_directories(mfc_core PUBLIC include)
target_compile_features(mfc_core PUBLIC cxx_std_20)
target_link_libraries(mfc_core PUBLIC Threads::Threads)
if(MFCX_ENABLE_ORACLE)
    find_path(ODPIC_INCLUDE_DIR dpi.h HINTS ${ODPI_C_INCLUDE_DIR} ENV ODPI_C_INCLUDE_DIR PATH_SUFFIXES include)
    if(NOT ODPIC_INCLUDE_DIR)
        find_path(ODPIC_INCLUDE_DIR dpi.h HINTS ${ODPI_C_INCLUDE_DIR} ENV ODPI_C_INCLUDE_DIR)
    endif()
    find_library(ODPIC_LIBRARY NAMES odpic HINTS ${ODPI_C_LIB_DIR} ENV ODPI_C_LIB_DIR PATH_SUFFIXES lib lib64)
    if(NOT ODPIC_LIBRARY)
        find_library(ODPIC_LIBRARY NAMES odpic HINTS ${ODPI_C_LIB_DIR} ENV ODPI_C_LIB_DIR)
    endif()
    if(NOT ODPIC_INCLUDE_DIR OR NOT ODPIC_LIBRARY)
        message(FATAL_ERROR "MFCX_ENABLE_ORACLE=ON requires ODPI-C headers (dpi.h) and the odpic library. Set ODPI_C_INCLUDE_DIR and ODPI_C_LIB_DIR if needed.")
    endif()
    target_sources(mfc_core PRIVATE src/database/oracle_repository.cpp)
    target_include_directories(mfc_core PRIVATE ${ODPIC_INCLUDE_DIR})
    target_link_libraries(mfc_core PUBLIC ${ODPIC_LIBRARY})
endif()
if(MSVC)
    target_compile_options(mfc_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(mfc_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(MFCX_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(mfc_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(mfc_core PUBLIC -fsanitize=address,undefined)
endif()
add_executable(mfcx src/main.cpp)
target_link_libraries(mfcx PRIVATE mfc_core)
add_executable(mfcx_bridge src/bridge_main.cpp)
target_link_libraries(mfcx_bridge PRIVATE mfc_core)
if(MFCX_ENABLE_ORACLE)
 target_compile_definitions(mfcx_bridge PRIVATE MFCX_WITH_ORACLE=1)
endif()
include(CTest)
if(BUILD_TESTING)
    add_executable(mfcx_pallet_tests tests/unit/pallet_tests.cpp)
    target_link_libraries(mfcx_pallet_tests PRIVATE mfc_core)
    add_test(NAME mfcx_pallet_tests COMMAND mfcx_pallet_tests)
    add_executable(mfcx_warehouse_routing_tests tests/unit/warehouse_routing_tests.cpp)
    target_link_libraries(mfcx_warehouse_routing_tests PRIVATE mfc_core)
    add_test(NAME mfcx_warehouse_routing_tests COMMAND mfcx_warehouse_routing_tests)
    add_executable(mfcx_event_processing_tests tests/unit/event_processing_tests.cpp)
    target_link_libraries(mfcx_event_processing_tests PRIVATE mfc_core)
    add_test(NAME mfcx_event_processing_tests COMMAND mfcx_event_processing_tests)
    add_executable(mfcx_fault_incident_tests tests/unit/fault_incident_tests.cpp)
    target_link_libraries(mfcx_fault_incident_tests PRIVATE mfc_core)
    add_test(NAME mfcx_fault_incident_tests COMMAND mfcx_fault_incident_tests)
    add_executable(mfcx_simulation_runtime_tests tests/unit/simulation_runtime_tests.cpp)
    target_link_libraries(mfcx_simulation_runtime_tests PRIVATE mfc_core)
    add_test(NAME mfcx_simulation_runtime_tests COMMAND mfcx_simulation_runtime_tests)
endif()
