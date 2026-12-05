# Development roadmap

Status vocabulary: **Planned** = design only; **Implemented** = code exists; **Tested** = automated tests pass; **Measured** = benchmark evidence recorded.

| Milestone | Deliverable | Acceptance criteria | Status |
|---|---|---|---|
| 1 | C++ domain foundation and pallet lifecycle | Build and lifecycle tests | Tested in CI |
| 2 | Conveyor, station and warehouse topology | Capacity, state, duplicate IDs and invalid connections covered | Tested in CI |
| 3 | Dijkstra routing | Shortest path, no path, disabled equipment, invalid nodes, congestion penalties and full-conveyor exclusion covered | Implemented; CI pending |
| 4 | Event queue and worker pool | Thread-safe push/pop, close-and-drain, multiple workers, handler error isolation | Tested in CI |
| 5 | Simulated devices | Conveyor occupancy/status events and barcode scan validation | Tested in CI |
| 6 | Fault injection and detection | Repeatable fault events; monitor detects failures; affected conveyor state updated | Tested in CI |
| 7 | Incident management | Idempotent ticket creation, lifecycle validation, root cause and audit history | Tested in CI |
| 8 | Simulation orchestration and recovery | Pallet journeys, worker-driven event handling, automatic incident creation, failed-conveyor recovery and alternate routing | Tested in CI |
| 9 | Live monitoring interface | Live equipment/pallet/incident status in a browser dashboard and API | Console dashboard implemented; web dashboard planned |
| 10 | Oracle and PL/SQL | Persist incidents and simulation state; integration tests against Oracle | Planned |
| 11 | Quality and portfolio | CI, reproducible benchmarks, documentation, screenshots and demo video | Planned |

Routing uses a configurable quadratic congestion penalty based on conveyor utilization. A conveyor must have enough free capacity for the requested load to be eligible. The reported route cost is the effective cost after congestion penalties, not just the sum of physical edge costs.

Do not report a feature as complete until its acceptance criteria are met.
