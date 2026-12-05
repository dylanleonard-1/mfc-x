# Development roadmap

Status vocabulary: **Planned** = design only; **Implemented** = code exists; **Tested** = automated tests pass; **Measured** = benchmark evidence recorded.

| Milestone | Deliverable | Acceptance criteria | Status |
|---|---|---|---|
| 1 | C++ domain foundation and pallet lifecycle | Build and lifecycle tests | Implemented; CI verification pending |
| 2 | Conveyor, station and warehouse topology | Capacity, state, duplicate IDs and invalid connections covered | Implemented; CI verification pending |
| 3 | Dijkstra routing | Shortest path, no path, disabled equipment and invalid nodes covered | Implemented; CI verification pending |
| 4 | Event queue and worker pool | Thread-safe push/pop, close-and-drain, multiple workers, handler error isolation | Implemented; CI verification pending |
| 5 | Simulated devices | Conveyor occupancy/status events and barcode scan validation | Implemented; CI verification pending |
| 6 | Fault injection and recovery | Repeatable failures with recovery or explicit exception | Planned |
| 7 | Incident management | Idempotent ticket creation, lifecycle validation and audit history | Planned |
| 8 | Oracle and PL/SQL | Real Oracle integration test creates and reads incidents | Planned |
| 9 | Monitoring API and dashboard | Live state and incidents visible; controls validated | Planned |
| 10 | Quality and portfolio | CI, reproducible benchmarks, documentation, screenshots and demo video | Planned |

Do not report a feature as complete until its acceptance criteria are met.
