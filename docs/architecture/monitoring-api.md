# Monitoring API, C++ bridge and Oracle persistence

FastAPI is a control-plane adapter, not a second simulation engine. It validates HTTP requests and translates them into a small line-delimited command protocol consumed by mfcx_bridge. The bridge owns one SimulationRuntime and returns JSON snapshots generated from the runtime snapshot API.

Commands are SNAPSHOT, TICK, FAULT<TAB>kind<TAB>asset<TAB>description<TAB>severity, INVESTIGATE, RESOLVE, CLOSE, HISTORY_INCIDENTS, HISTORY_SNAPSHOTS and STOP. One JSON response is emitted per command. Tabs and line breaks are rejected in fault fields to protect protocol framing. JSON output escapes control characters.

REST endpoints expose health, state, simulation ticks, fault injection and incident workflow actions. /ws streams snapshots to browser clients at one-second intervals. This is a snapshot stream, not a durable event log.

## Oracle persistence

When built with MFCX_ENABLE_ORACLE=ON and started with MFCX_ORACLE_ENABLED=1, the bridge creates an ODPI-C connection using environment-supplied credentials. It persists each snapshot through OracleRepository and the MFCX_PERSISTENCE PL/SQL package. One C++ transaction covers the run row, snapshot record, current equipment and pallet state, incident records and incident audit history.

The bridge snapshot includes database_status. DISABLED means the runtime is operating in memory only; CONNECTED means the Oracle connection was created. If Oracle is explicitly enabled but connection setup or a persistence write fails, the bridge returns an error rather than silently treating the operation as durable.

The database schema, package scripts, installation steps and verification queries are documented in database/README.md. The standard CI build remains Oracle-free; a separate CI job compiles the Oracle-enabled C++ targets against ODPI-C but does not connect to a live database.

## Historical reads

Read-only REST endpoints expose a run catalog and run-scoped history:

- `GET /api/v1/history/runs`
- `GET /api/v1/history/runs/{run_id}/snapshots`
- `GET /api/v1/history/runs/{run_id}/incidents`
- `GET /api/v1/history/runs/{run_id}/incidents/{incident_id}`
- `GET /api/v1/history/runs/{run_id}/audit` (optional `incident_id` filter)

Incident and audit responses retain run identity, avoiding ambiguity when incident IDs repeat across runs. Snapshot responses include timestamped event counters and complete immutable equipment and pallet arrays captured at that point in the run.

## Current boundaries

The bridge starts the sample A/B/C/D warehouse topology. A new unique simulation run ID is generated at startup unless MFCX_SIMULATION_RUN_ID is set. Oracle retains immutable full-state snapshots, incident audit rows and latest-state equipment/pallet tables. The dashboard history browser can inspect historical runs, incidents, audit entries and captured pallet/equipment state without mutating those runs. Authentication, durable event delivery, connection pooling and production deployment hardening remain future work.
