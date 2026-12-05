# MFC-X — Material Flow Control Simulator

**C++20 · Warehouse Routing · Concurrent Event Processing · Fault Recovery · Incident Management · Oracle Persistence · Monitoring Dashboard**

MFC-X is an educational software simulation of pallet movement through a small automated warehouse. It demonstrates warehouse topology, Dijkstra routing, concurrent event processing, fault detection, equipment recovery, incident ticketing and optional Oracle persistence. It does not connect to or control physical industrial machinery.

## Implemented

- C++20 domain model for pallets, conveyors, stations and warehouse topology
- Dijkstra routing with congestion-aware path selection and capacity checks
- Thread-safe event queue and configurable worker pool
- Simulated conveyor sensors and barcode scanner
- Deterministic fault injection and automatic incident creation
- Incident lifecycle: OPEN → INVESTIGATING → RESOLVED → CLOSED, including audit history
- Simulation runtime with pallet journeys and alternate-route recovery
- C++ bridge process exposing line-delimited commands and JSON runtime snapshots
- FastAPI REST monitoring endpoints and WebSocket snapshot stream
- Browser dashboard for equipment status, pallet tracking, incident workflow and simulation controls
- Read-only REST history endpoints for prior incidents, audit trails and timestamped simulation event-counter snapshots
- Optional C++ ODPI-C Oracle repository and PL/SQL persistence package for equipment, pallets, incidents, audit history and simulation snapshots
- Automated C++ and FastAPI/bridge tests; Oracle adapter compile check in CI

## Run without Oracle

    sudo apt update
    sudo apt install -y build-essential cmake ninja-build gdb git python3-venv
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    python3 -m venv .venv
    source .venv/bin/activate
    pip install -r api/requirements.txt
    uvicorn mfc_api.main:app --app-dir api --host 127.0.0.1 --port 8000

Open http://127.0.0.1:8000 for the operations dashboard and http://127.0.0.1:8000/docs for the REST API.

## Enable Oracle persistence

Install Oracle Instant Client and ODPI-C, then deploy the schema and PL/SQL package in database/. Configure CMake with MFCX_ENABLE_ORACLE=ON and export MFCX_ORACLE_ENABLED, MFCX_ORACLE_USER, MFCX_ORACLE_PASSWORD, MFCX_ORACLE_CONNECT_STRING and MFCX_SIMULATION_RUN_ID before starting Uvicorn.

Follow [Oracle persistence setup](database/README.md) for exact instructions and SQL verification queries. Oracle persistence is optional; the default build does not require Oracle dependencies.

## Current limitations

- WebSocket clients receive periodic snapshots, not a durable event stream.
- With Oracle disabled, simulation state and incidents remain in memory and are lost when the API process exits.
- With Oracle enabled, snapshots, run-scoped equipment/pallet state, incidents and audit history are retained in Oracle. The bridge loads the latest ACTIVE run at startup and restores its equipment, pallet, incident and processed-event state before starting workers. Existing installations must apply `database/migrations/002_run_scoped_recovery.sql` and reinstall the PL/SQL package before enabling recovery. A live Oracle restart test is still required.
- The API currently launches a sample four-station warehouse topology.
- The API has no authentication or authorization and must remain bound to localhost.
- Network delay is a simulated fault event, not a real socket delay.
- Conveyor movement is discrete and tick-driven; it does not model physical speed, distance, collision physics or real-time sensor hardware.
- A live Oracle Database Free runtime test is still required before claiming end-to-end persistence verification.

## Architecture and roadmap

- [Architecture overview](docs/architecture/overview.md)
- [Monitoring API and C++ bridge](docs/architecture/monitoring-api.md)
- [Monitoring API and dashboard setup](api/README.md)
- [Development roadmap](docs/roadmap.md)
- [Oracle integration notes](database/README.md)
- [Benchmark methodology](docs/benchmarks/README.md)

Oracle Database server installation is not officially supported on Kali Linux. The intended approach is a supported Oracle Free container environment with a compatible client from Kali.

## License

MIT. See [LICENSE](LICENSE).
