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
| 10 | Browser dashboard | Live equipment, pallet and incident views; operator controls; incident lifecycle actions | Tested in CI |
| 11 | Oracle and PL/SQL persistence | ODPI-C repository, schema, PL/SQL package, transactional snapshots and audit persistence | Implemented; ODPI-C compile CI pending; live Oracle verification pending |
| 12 | Runtime recovery and historical views | Restore current pallet/equipment state; expose historical incidents and snapshots in dashboard | Planned |
| 13 | Quality and portfolio | Reproducible benchmarks, screenshots, runbooks and demo video | Planned |

Routing uses a configurable quadratic congestion penalty based on conveyor utilization. The monitoring API is an adapter over the C++ runtime: it does not duplicate simulation or incident logic. When Oracle is enabled, the C++ bridge persists each returned runtime snapshot in one transaction. Equipment and pallet rows represent the latest known state; simulation snapshots and incident audit rows provide retained history.

The current bridge starts a sample A/B/C/D warehouse on each process launch. Database persistence does not yet hydrate the runtime from a previous run. The dashboard shows the active runtime; historical database search and restore behavior are separate follow-on milestones.

Do not report a feature as complete until its acceptance criteria are met.
