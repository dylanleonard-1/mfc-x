# MFC-X architecture

MFC-X is an educational warehouse material-flow simulation. It does not control real machinery.

```mermaid
flowchart TD
 SIM[Simulation Engine] --> CORE[Warehouse Domain Model]
 CORE --> ROUTE[Dijkstra Route Planner]
 SIM --> QUEUE[Thread-safe Event Queue]
 QUEUE --> WORKERS[Worker Pool]
 WORKERS --> DEVICES[Simulated Scanner and Conveyor Sensor]
 WORKERS --> FAULTS[Fault Detection and Recovery]
 FAULTS --> INCIDENTS[Incident Management]
 INCIDENTS --> DB[(Oracle Database and PL/SQL)]
 SIM --> API[Monitoring API]
 DB --> API
 API --> UI[Live Dashboard]
```

## Implemented domain and processing boundaries

- `Pallet` owns and validates the pallet lifecycle.
- `Conveyor` owns capacity, occupancy and equipment status.
- `Station` identifies a warehouse location.
- `Warehouse` owns stations, conveyors and directed route edges.
- `RoutePlanner` uses Dijkstra's algorithm and excludes non-operational conveyors.
- `EventQueue` provides synchronized multi-producer/multi-consumer event delivery. Closing the queue rejects new events and allows queued events to drain.
- `WorkerPool` runs a configurable number of threads. Handler failures are isolated and can be passed to an error callback.
- `ConveyorSensor` emits occupancy and status snapshots.
- `BarcodeScanner` emits accepted/rejected scan events after basic required-field validation.

The core does not depend on Oracle, HTTP or dashboard code. The dashboard is a simulator interface, never a hardware control interface.

## Planned components

Fault injection, automatic recovery, incident management, persistence, API and dashboard are not yet implemented.
