# Development roadmap

Status vocabulary: **Planned** = design only; **Implemented** = code exists; **Tested** = automated tests pass; **Measured** = benchmark evidence recorded.

| Milestone | Deliverable | Acceptance criteria | Status |
|---|---|---|---|
| 1 | C++ domain foundation and pallet lifecycle | Build and lifecycle tests | Tested in CI |
| 2 | Conveyor, station and warehouse topology | Capacity, state, duplicate IDs and invalid connections covered | Tested in CI |
| 3 | Dijkstra routing | Shortest path, no path, disabled equipment, invalid nodes, congestion penalties and full-conveyor exclusion covered | Tested in CI |
| 4 | Event queue and worker pool | Thread-safe push/pop, close-and-drain, multiple workers, handler error isolation | Tested in CI |
| 5 | Simulated devices | Conveyor occupancy/status events and barcode scan validation | Tested in CI |
| 6 | Fault injection and detection | Repeatable fault events; monitor detects failures; affected conveyor state updated | Tested in CI |
| 7 | Incident management | Idempotent ticket creation, lifecycle validation, root cause and audit history | Tested in CI |
| 8 | Simulation orchestration and recovery | Pallet journeys, worker-driven event handling, automatic incident creation, failed-conveyor recovery and alternate routing | Tested in CI |
| 9 | Monitoring backend and C++ bridge | REST snapshots, tick/fault commands, WebSocket snapshots and process integration tests | Tested in CI |
| 10 | Browser dashboard | Live equipment, pallet and incident views; operator controls; incident lifecycle actions | Implemented; CI pending |
| 11 | Oracle and PL/SQL | Persist incidents and simulation state; integration tests against Oracle | Planned |
| 12 | Quality and portfolio | Reproducible benchmarks, screenshots, runbooks and demo video | Planned |

Routing uses a configurable quadratic congestion penalty based on conveyor utilization. The monitoring API is an adapter over the C++ runtime: it does not duplicate simulation or incident logic. The dashboard receives periodic snapshots rather than a durable event log. The bridge currently launches the sample A/B/C/D warehouse. State and incidents remain in memory and reset when the API process exits.

Do not report a feature as complete until its acceptance criteria are met.
