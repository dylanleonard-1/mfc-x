# MFC-X architecture

MFC-X is an educational warehouse material-flow simulation. It does not control real machinery.

```mermaid
flowchart TD
 SIM[Simulation Engine] --> CORE[Warehouse Domain Model]
 CORE --> ROUTE[Dijkstra Route Planner]
 SIM --> QUEUE[Event Queue]
 QUEUE --> WORKERS[Worker Pool]
 WORKERS --> DEVICES[Simulated Sensors and Scanners]
 WORKERS --> FAULTS[Fault Detection and Recovery]
 FAULTS --> INCIDENTS[Incident Management]
 INCIDENTS --> DB[(Oracle Database and PL/SQL)]
 SIM --> API[Monitoring API]
 DB --> API
 API --> UI[Live Dashboard]
```

## Implemented domain boundaries

- `Pallet` owns and validates the pallet lifecycle.
- `Conveyor` owns capacity, occupancy and equipment status.
- `Station` identifies a warehouse location.
- `Warehouse` owns stations, conveyors and directed route edges. Connections are bidirectional by default, but can be explicitly directed.
- `RoutePlanner` uses Dijkstra's algorithm and excludes conveyors that are not operational.

The domain and route planner do not depend on Oracle, HTTP or dashboard code. The dashboard is a simulator interface, never a hardware control interface.

## Planned components

Event processing, device simulation, fault detection, incident management, persistence, API and dashboard are not yet implemented.
