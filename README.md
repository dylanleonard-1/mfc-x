# MFC-X — Material Flow Control Simulator

**C++20 · Warehouse Routing · Concurrent Event Processing · Oracle PL/SQL (planned)**

MFC-X is an independent portfolio project that simulates material movement through an automated warehouse. The long-term design models pallets, conveyors, stations, routing, sensor events, equipment faults, incident tickets and Oracle-backed operational history.

This is a **software simulation for learning and demonstration**. It does not connect to or control real industrial machinery.

## Current status

The initial foundation implements:
- C++20 project configuration with CMake
- A validated pallet lifecycle: CREATED → IN_TRANSIT → DELIVERED, or EXCEPTION
- Unit tests for valid transitions, invalid transitions, input validation and exception state
- CTest integration
- GitHub Actions build-and-test workflow

Routing, multithreading, simulated devices, fault injection, incident management, Oracle integration and the dashboard are **planned**, not yet implemented. See [the roadmap](docs/roadmap.md).

## Architecture

See [architecture overview](docs/architecture/overview.md).

## Build on Linux

Requirements: C++20 compiler (GCC 11+ or compatible Clang), CMake 3.20+ and Ninja (optional).

On Kali/Debian:

    sudo apt update
    sudo apt install -y build-essential cmake ninja-build gdb git

Configure, build, run and test:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel
    ./build/mfcx
    ctest --test-dir build --output-on-failure

Optional AddressSanitizer and UndefinedBehaviorSanitizer build:

    cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DMFCX_ENABLE_SANITIZERS=ON
    cmake --build build-asan --parallel
    ctest --test-dir build-asan --output-on-failure

## Planned technology direction

- Core: C++20, STL and CMake
- Database: Oracle Database Free, SQL and PL/SQL
- C/C++ database access: ODPI-C with a compatible Oracle Instant Client (to be verified and integrated)
- Monitoring: FastAPI/WebSockets and a TypeScript dashboard
- Quality: CTest, GoogleTest as the suite grows, sanitizers, GDB and GitHub Actions

Oracle Database server installation is not officially supported on Kali Linux. The intended development approach is to run Oracle Database Free in a supported container environment and connect from Kali using a compatible Oracle client. See [database setup notes](database/README.md).

## Project quality and evidence

Performance figures, coverage percentages, screenshots and demo videos will be added only after they have been produced and verified. See [benchmark methodology](docs/benchmarks/README.md).

## Development roadmap

See [docs/roadmap.md](docs/roadmap.md) for milestone deliverables and acceptance criteria.

## License

MIT. See [LICENSE](LICENSE).
