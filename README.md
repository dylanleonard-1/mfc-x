# MFC-X — Material Flow Control Simulator

**C++20 · Warehouse Routing · Concurrent Event Processing · Fault Recovery · Incident Management**

MFC-X is an educational software simulation of pallet movement through a small automated warehouse. It demonstrates warehouse topology, Dijkstra routing, concurrent event processing, fault detection, equipment recovery and incident ticketing. It does not connect to or control physical industrial machinery.

## Implemented

- C++20 domain model for pallets, conveyors, stations and warehouse topology
- Dijkstra routing that excludes non-operational conveyors
- Thread-safe event queue and configurable worker pool
- Simulated conveyor sensors and barcode scanner
- Deterministic fault injection for conveyor failures/jams, scanner timeouts, network delays and duplicate events
- Automatic fault monitoring and incident creation
- Incident lifecycle: OPEN → INVESTIGATING → RESOLVED → CLOSED
- Simulation runtime that owns the warehouse, pallet journeys, event queue, workers, fault monitor and incident manager
- Pallet movement across route edges, conveyor occupancy events and alternate-route recovery after a conveyor failure
- Thread-safe runtime snapshots for live console display of pallets, equipment, incidents and event processing
- Automated tests for domain, routing, event processing, fault/incident handling and runtime recovery

## Run on Linux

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

## Runtime demonstration

The executable builds a four-station warehouse with a primary and alternate route, dispatches a pallet, injects a conveyor failure while the pallet is on that conveyor, and prints the equipment/incident dashboard as the pallet is recovered and rerouted.

The event queue is processed by a configurable pool of worker threads. Runtime state changes and dashboard snapshots are synchronized. The runtime currently uses explicit simulation ticks rather than a wall-clock conveyor physics engine.

## Current limitations

- The live display is a console dashboard; a browser-based dashboard and monitoring API are future work.
- Faults and incidents are in-memory only; they are not durable across restarts.
- Network delay is a simulated fault event, not a real socket delay.
- Conveyor movement is discrete and tick-driven; it does not model physical speed, distance, collision physics or real-time sensor hardware.
- The worker pool and monitor are connected by the runtime, but production-grade persistence, authentication, API backpressure and operational telemetry are not implemented.
- Oracle persistence and PL/SQL integration remain planned.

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
