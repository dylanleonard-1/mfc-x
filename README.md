# MFC-X — Material Flow Control Simulator

**C++20 · Warehouse Routing · Concurrent Event Processing · Fault Recovery · Incident Management**

MFC-X is an educational software simulation of pallet movement through a small automated warehouse. It demonstrates warehouse topology, Dijkstra routing, concurrent event processing, fault detection, equipment recovery and incident ticketing. It does not connect to or control physical industrial machinery.

## Implemented

- C++20 domain model for pallets, conveyors, stations and warehouse topology
- Dijkstra routing with congestion-aware path selection and capacity checks
- Thread-safe event queue and configurable worker pool
- Simulated conveyor sensors and barcode scanner
- Deterministic fault injection for conveyor failures/jams, scanner timeouts, network delays and duplicate events
- Automatic fault monitoring and incident creation
- Incident lifecycle: OPEN → INVESTIGATING → RESOLVED → CLOSED
- Simulation runtime with pallet journeys, conveyor occupancy events and alternate-route recovery
- C++ bridge process exposing line-delimited commands and JSON runtime snapshots
- FastAPI REST monitoring endpoints and WebSocket snapshot stream
- Automated C++ tests and FastAPI/bridge integration tests in CI

## Run the C++ simulator

    sudo apt update
    sudo apt install -y build-essential cmake ninja-build gdb git
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel
    ./build/mfcx
    ctest --test-dir build --output-on-failure

## Run the monitoring API

    sudo apt install -y python3-venv
    python3 -m venv .venv
    source .venv/bin/activate
    pip install -r api/requirements.txt
    uvicorn mfc_api.main:app --app-dir api --host 127.0.0.1 --port 8000

The API starts the C++ bridge automatically. Open http://127.0.0.1:8000/docs for the REST API documentation. See [api/README.md](api/README.md) for endpoints and example fault injection.

## Current limitations

- The API streams periodic snapshots; it is not yet a durable event stream.
- Faults, incidents and simulation state are in-memory only and are lost when the API process exits.
- The API currently launches a sample four-station warehouse topology.
- The API has no authentication or authorization and must remain bound to localhost.
- Network delay is a simulated fault event, not a real socket delay.
- Conveyor movement is discrete and tick-driven; it does not model physical speed, distance, collision physics or real-time sensor hardware.
- Oracle persistence and PL/SQL integration remain planned.

## Architecture and roadmap

- [Architecture overview](docs/architecture/overview.md)
- [Monitoring API and C++ bridge](docs/architecture/monitoring-api.md)
- [Monitoring API setup](api/README.md)
- [Development roadmap](docs/roadmap.md)
- [Oracle integration notes](database/README.md)
- [Benchmark methodology](docs/benchmarks/README.md)

Oracle Database server installation is not officially supported on Kali Linux. The intended approach is a supported Oracle Free container environment with a compatible client from Kali.

## License

MIT. See [LICENSE](LICENSE).
