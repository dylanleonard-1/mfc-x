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
 SIM --> CONSOLE[Live Console Snapshot]
 INCIDENTS -. future persistence .-> DB[(Oracle and PL/SQL)]
 CONSOLE -. future UI .-> API[Monitoring API and Web Dashboard]
~~~

## Runtime ownership

SimulationRuntime composes the warehouse, route planner, event queue, worker pool, fault injector, fault monitor and incident manager. It owns pallet journey state and exposes a synchronized snapshot for monitoring.

## Event flow

1. The simulation advances pallets through one conveyor segment per tick.
2. Conveyor occupancy snapshots and injected faults are published to the event queue.
3. Worker threads consume events and call the fault monitor.
4. The monitor updates equipment status and creates deduplicated incidents.
5. On a conveyor failure or jam, the runtime recovers pallets from failed equipment and recalculates a route from the last safe station.
6. The console dashboard reads a synchronized snapshot of pallet, equipment, incident and queue state.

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

## Current boundaries

Fault and incident state is in memory only. The live dashboard is a console view, not a web application. Network delay is represented as an injected event, not a real socket delay. Conveyor movement is discrete and tick-driven, not physical simulation. Oracle persistence, API and browser dashboard remain future work.
