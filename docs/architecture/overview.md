# MFC-X architecture

MFC-X is an educational warehouse material-flow simulation. It does not control real machinery.

```mermaid
flowchart TD
 SIM[Simulation Engine] --> CORE[Warehouse Domain Model]
 CORE --> ROUTE[Routing and Path Planner]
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

## Design boundaries
- Core domain and routing do not depend on Oracle, HTTP, or dashboard code.
- Events represent operational facts and commands.
- Shared mutable state requires explicit synchronization.
- Persistence is accessed through an adapter so core tests do not require Oracle.
- Application/service boundaries own transaction completion; reusable PL/SQL routines should not commit unexpectedly.
- The dashboard is a simulator interface, never a hardware control interface.

## Current implementation
Only the pallet model and its unit tests are implemented in the initial foundation. Other components are planned.
