# Development roadmap

Status vocabulary: **Planned** = design only; **Implemented** = code exists; **Tested** = automated tests pass; **Measured** = benchmark evidence recorded.

| Milestone | Deliverable | Acceptance criteria | Status |
|---|---|---|---|
| 1 | C++ domain foundation and pallet lifecycle | Build and lifecycle tests | Tested in GitHub Actions |
| 2 | Conveyor, station and warehouse topology | Capacity, state, duplicate IDs and invalid connections covered | Tested in GitHub Actions |
| 3 | Dijkstra routing | Shortest path, no path, disabled equipment and invalid nodes covered | Tested in GitHub Actions |
| 4 | Event queue and worker pool | Thread-safe push/pop, close-and-drain, multiple workers, handler error isolation | Tested in GitHub Actions |
| 5 | Simulated devices | Conveyor occupancy/status events and barcode scan validation | Tested in GitHub Actions |
| 6 | Fault injection and detection | Repeatable fault events; monitor detects failures; affected conveyor state updated | Implemented; CI verification pending |
| 7 | Incident management | Idempotent ticket creation, lifecycle validation, root cause and audit history | Implemented; CI verification pending |
| 8 | Oracle and PL/SQL | Real Oracle integration test creates and reads incidents | Planned |
| 9 | Monitoring API and dashboard | Live state and incidents visible; controls validated | Planned |
| 10 | Quality and portfolio | CI, reproducible benchmarks, documentation, screenshots and demo video | Planned |

Do not report a feature as complete until its acceptance criteria are met.
