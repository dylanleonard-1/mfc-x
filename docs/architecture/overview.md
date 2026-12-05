# MFC-X architecture

MFC-X is an educational warehouse material-flow simulation. It does not control real machinery.

~~~mermaid
flowchart TD
 SIM[Simulation Runtime] --> CORE[Warehouse Domain Model]
 CORE --> ROUTE[Dijkstra Route Planner]
 SIM --> PALLETS[Pallet Journey State]
 SIM --> QUEUE[Thread-safe Event Queue]
 QUEUE --> WORKERS[Worker Pool]
 WORKERS --> MONITOR[Fault Monitor]
 MONITOR --> INCIDENTS[Incident Manager]
 MONITOR --> RECOVERY[Conveyor Recovery and Rerouting]
 RECOVERY --> ROUTE
 SIM --> BRIDGE[C++ Monitoring Bridge]
 BRIDGE --> API[FastAPI REST and WebSocket]
 API --> UI[Browser Dashboard]
 BRIDGE --> REPO[OracleRepository via ODPI-C]
 REPO --> PKG[MFCX_PERSISTENCE PL/SQL]
 PKG --> DB[(Oracle Database)]
~~~

## Runtime ownership

SimulationRuntime composes the warehouse, route planner, event queue, worker pool, fault injector, fault monitor and incident manager. It owns pallet journey state and exposes a synchronized snapshot for monitoring.

The C++ bridge owns the Oracle connection when Oracle support is enabled. FastAPI does not duplicate simulation or persistence logic.

## Event flow

1. The simulation advances pallets through one conveyor segment per tick.
2. Conveyor occupancy snapshots and injected faults are published to the event queue.
3. Worker threads consume events and call the fault monitor.
4. The monitor updates equipment status and creates deduplicated incidents.
5. On a conveyor failure or jam, the runtime recovers pallets from failed equipment and recalculates a route from the last safe station.
6. The bridge serializes a synchronized runtime snapshot to JSON.
7. When Oracle persistence is enabled, OracleRepository writes the run, snapshot counters, equipment, pallets, incidents and audit entries in one transaction through the MFCX_PERSISTENCE PL/SQL package.
8. FastAPI returns the same bridge snapshot to REST and WebSocket clients; the browser dashboard renders it.

## Concurrency boundary

The worker pool can run multiple threads. Runtime state mutation, monitor processing and dashboard snapshots are protected by a runtime mutex. Pending-event accounting has a separate mutex and condition variable so wait_until_idle() does not return while a handler is still processing or has queued follow-up events.

## Implemented domain and processing boundaries

- Pallet validates lifecycle transitions.
- Conveyor owns capacity, occupancy and equipment status.
- Warehouse owns stations, conveyors and directed route edges.
- RoutePlanner uses Dijkstra and excludes non-operational conveyors.
- EventQueue synchronizes producers and consumers.
- WorkerPool processes events concurrently.
- FaultInjector publishes deterministic fault events.
- FaultMonitor detects faults and creates incidents.
- IncidentManager enforces OPEN → INVESTIGATING → RESOLVED → CLOSED and records audit entries.
- SimulationRuntime advances pallet journeys, publishes occupancy events, connects the queue to worker threads, recovers pallets from failed conveyors, recalculates routes and exposes snapshots.
- OracleRepository owns the ODPI-C connection and transaction boundary.
- MFCX_PERSISTENCE owns reusable PL/SQL upsert operations and does not commit application transactions.

## Current boundaries

Oracle support is optional and requires Oracle Instant Client, ODPI-C and a separately provisioned Oracle database. Database writes are implemented but a live Oracle runtime test remains required. Historical records are durable when Oracle is enabled, but the bridge does not yet restore a prior simulation's pallet/equipment state or expose historical incident search in the browser. The WebSocket feed is periodic snapshots, not a durable event stream. Network delay is represented as an injected event, not a real socket delay. Conveyor movement is discrete and tick-driven, not physical simulation.
