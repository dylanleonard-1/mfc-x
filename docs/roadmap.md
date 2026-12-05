# Development roadmap

Status vocabulary: **Planned** = design only; **Implemented** = code exists; **Tested** = automated tests pass; **Measured** = benchmark evidence recorded.

| Milestone | Deliverable | Acceptance criteria |
|---|---|---|
| 1 | C++ domain foundation | Clean build; pallet lifecycle and invalid-transition tests pass |
| 2 | Conveyor, station, warehouse | Capacity, status, lookup and validation tests pass |
| 3 | Graph and Dijkstra routing | Shortest path, no path, disabled edge and invalid-node tests |
| 4 | Event queue and worker pool | Multi-worker tests, clean shutdown, race review |
| 5 | Sensor and scanner simulation | Deterministic sensor events and barcode validation tests |
| 6 | Fault injection and recovery | Repeatable failure scenarios with recovery or explicit exception |
| 7 | Incident management | Idempotent ticket creation, lifecycle validation and audit history |
| 8 | Oracle and PL/SQL | Real Oracle integration test creates and reads incidents |
| 9 | Monitoring API and dashboard | Live state and incidents visible; controls validated |
| 10 | Quality and portfolio | CI, reproducible benchmarks, documentation, screenshots and demo video |

Do not report a feature as complete until its acceptance criteria are met.
