# MFC-X — Material Flow Control Simulator

**C++20 · Warehouse Domain · Dijkstra Routing · Oracle PL/SQL (planned)**

MFC-X is an independent portfolio project simulating material movement through an automated warehouse. The design models pallets, conveyors, stations, warehouse topology, routing, sensor events, equipment faults, incident tickets and Oracle-backed operational history.

This is a software simulation for learning and demonstration. It does not connect to or control real industrial machinery.

## Implemented

- C++20 project with CMake and CTest
- Pallet lifecycle validation: CREATED → IN_TRANSIT → DELIVERED, or EXCEPTION
- Conveyor capacity, occupancy and equipment states
- Station model and warehouse topology with validated conveyor connections
- Dijkstra shortest-path routing over operational conveyors
- Automatic alternate path selection when a conveyor is stopped or faulted
- Unit tests for lifecycle, capacity, topology validation, shortest route, unavailable paths and rerouting
- GitHub Actions build-and-test workflow

## Build on Linux

Requirements: C++20 compiler (GCC 11+ or compatible Clang), CMake 3.20+ and Ninja (optional).

    sudo apt update
    sudo apt install -y build-essential cmake ninja-build gdb git

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel
    ./build/mfcx
    ctest --test-dir build --output-on-failure

Optional sanitizers:

    cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DMFCX_ENABLE_SANITIZERS=ON
    cmake --build build-asan --parallel
    ctest --test-dir build-asan --output-on-failure

## Architecture and roadmap

- [Architecture overview](docs/architecture/overview.md)
- [Development roadmap](docs/roadmap.md)
- [Oracle integration notes](database/README.md)
- [Benchmark methodology](docs/benchmarks/README.md)

The event queue, worker pool, simulated sensors, fault injection, incident management, Oracle integration and dashboard remain planned. They will be marked implemented only after code and tests exist.

## Planned technology direction

Core: C++20/STL/CMake. Database: Oracle Database Free, SQL and PL/SQL. C/C++ database access: ODPI-C with compatible Oracle Instant Client. Monitoring: FastAPI/WebSockets and TypeScript dashboard.

Oracle Database server installation is not officially supported on Kali Linux. The intended development approach is a supported Oracle Free container environment with a compatible client from Kali.

## License

MIT. See [LICENSE](LICENSE).
