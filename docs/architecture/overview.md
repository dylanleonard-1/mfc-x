# MFC-X architecture

MFC-X is an educational warehouse material-flow simulation. It does not control real machinery.

\`\`\`mermaid
flowchart TD
 SIM[Simulation Engine] --> CORE[Warehouse Domain Model]
 CORE --> ROUTE[Dijkstra Route Planner]
 SIM --> QUEUE[Thread-safe Event Queue]
 QUEUE --> WORKERS[Worker Pool]
 WORKERS --> DEVICES[Simulated Scanner and Conveyor Sensor]
 WORKERS --> INJECT[Fault Injector]
 INJECT --> QUEUE
 QUEUE --> MONITOR[Fault Monitor]
 MONITOR --> INCIDENTS[Incident Manager]
 INCIDENTS --> DB[(Oracle Database and PL/SQL)]
 SIM --> API[Monitoring API]
 DB --> API
 API --> UI[Live Dashboard]
\`\`\`

## Implemented domain and processing boundaries

- \`Pallet\` owns and validates the pallet lifecycle.
- \`Conveyor\` owns capacity, occupancy and equipment status.
- \`Station\` identifies a warehouse location.
- \`Warehouse\` owns stations, conveyors and directed route edges.
- \`RoutePlanner\` uses Dijkstra's algorithm and excludes non-operational conveyors.
- \`EventQueue\` provides synchronized multi-producer/multi-consumer event delivery. Closing the queue rejects new events and allows queued events to drain.
- \`WorkerPool\` runs a configurable number of threads. Handler failures are isolated and can be passed to an error callback.
- \`ConveyorSensor\` emits occupancy and status snapshots.
- \`BarcodeScanner\` emits accepted/rejected scan events after basic required-field validation.
- \`FaultInjector\` publishes deterministic fault events for conveyor failure/jam, scanner timeout, network delay and duplicate-event scenarios.
- \`FaultMonitor\` detects injected faults, full-conveyor snapshots, non-operational conveyor status and rejected barcode scans. It marks affected conveyor equipment unavailable and requests incident creation.
- \`IncidentManager\` deduplicates incidents in memory, enforces OPEN → INVESTIGATING → RESOLVED → CLOSED, and records timestamped audit entries with root cause and resolution.

The core does not depend on Oracle, HTTP or dashboard code. The dashboard is a simulator interface, never a hardware control interface.

## Current boundaries

Fault and incident state is in memory only. Network delay is represented as a fault event, not a real socket delay. The worker pool and monitor are separate building blocks; a later simulation orchestration layer will connect the event queue, workers and monitor into a single runtime.
