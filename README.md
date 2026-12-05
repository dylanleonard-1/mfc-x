# MFC-X — Material Flow Control Simulator

**C++20 · Warehouse Domain · Dijkstra Routing · Concurrent Events · Fault Injection · Incident Management**

MFC-X is an independent portfolio project simulating material movement through an automated warehouse. It models pallets, conveyors, stations, warehouse topology, routing, typed sensor events, worker threads, simulated devices, injected equipment faults and incident tickets.

This is a software simulation for learning and demonstration. It does not connect to or control real industrial machinery.

## Implemented

- C++20 project with CMake, CTest and GitHub Actions
- Pallet lifecycle validation
- Conveyor capacity, occupancy and equipment states
- Station model and validated warehouse topology
- Dijkstra shortest-path routing that excludes non-operational conveyors
- Thread-safe event queue with close-and-drain behavior
- Configurable worker pool using multiple C++ threads
- Worker exception isolation with optional error callback
- Simulated conveyor sensor and barcode scanner
- Fault injection for conveyor failures/jams, scanner timeouts, network delays and duplicate events
- Fault monitor that converts injected failures, full-conveyor snapshots, non-operational status and rejected scans into incidents
- Incident ticket lifecycle: OPEN → INVESTIGATING → RESOLVED → CLOSED
- Incident deduplication, root-cause/resolution fields and timestamped audit entries
- Separate automated test executables for domain, routing, event processing and fault/incident workflows

## Build on Linux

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

## Current limitations

- Fault injection is deterministic and event-driven; it does not simulate physical conveyor dynamics or real network sockets.
- Fault monitor and incident manager currently run in process memory; incidents are not durable across restarts.
- Incident deduplication is in-memory and keyed by fault category and asset.
- Barcode validation checks required fields only; it does not yet query pallet master data.
- Conveyor sensors emit snapshots when called; they are not connected to a real-time simulation clock.
- Oracle persistence, API and dashboard remain future milestones.

## Architecture and roadmap

- [Architecture overview](docs/architecture/overview.md)
- [Development roadmap](docs/roadmap.md)
- [Oracle integration notes](database/README.md)
- [Benchmark methodology](docs/benchmarks/README.md)

## Planned technology direction

Core: C++20/STL/CMake. Database: Oracle Database Free, SQL and PL/SQL. C/C++ database access: ODPI-C with compatible Oracle Instant Client. Monitoring: FastAPI/WebSockets and TypeScript dashboard.

Oracle Database server installation is not officially supported on Kali Linux. The intended approach is a supported Oracle Free container environment with a compatible client from Kali.

## License

MIT. See [LICENSE](LICENSE).
