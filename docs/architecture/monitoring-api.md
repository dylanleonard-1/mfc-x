# Monitoring API, C++ bridge and Oracle persistence

FastAPI is a control-plane adapter, not a second simulation engine. It validates HTTP requests and translates them into a small line-delimited command protocol consumed by mfcx_bridge. The bridge owns one SimulationRuntime and returns JSON snapshots generated from the runtime snapshot API.

Commands are SNAPSHOT, TICK, FAULT<TAB>kind<TAB>asset<TAB>description<TAB>severity, INVESTIGATE, RESOLVE, CLOSE and STOP. One JSON response is emitted per command. Tabs and line breaks are rejected in fault fields to protect protocol framing. JSON output escapes control characters.

REST endpoints expose health, state, simulation ticks, fault injection and incident workflow actions. /ws streams snapshots to browser clients at one-second intervals. This is a snapshot stream, not a durable event log.

## Oracle persistence

When built with MFCX_ENABLE_ORACLE=ON and started with MFCX_ORACLE_ENABLED=1, the bridge creates an ODPI-C connection using environment-supplied credentials. It persists each snapshot through OracleRepository and the MFCX_PERSISTENCE PL/SQL package. One C++ transaction covers the run row, snapshot record, current equipment and pallet state, incident records and incident audit history.

The bridge snapshot includes database_status. DISABLED means the runtime is operating in memory only; CONNECTED means the Oracle connection was created. If Oracle is explicitly enabled but connection setup or a persistence write fails, the bridge returns an error rather than silently treating the operation as durable.

The database schema, package scripts, installation steps and verification queries are documented in database/README.md. The standard CI build remains Oracle-free; a separate CI job compiles the Oracle-enabled C++ targets against ODPI-C but does not connect to a live database.

## Current boundaries

The bridge starts the sample A/B/C/D warehouse topology. A new unique simulation run ID is generated at startup unless MFCX_SIMULATION_RUN_ID is set. Oracle retains historical snapshots and incident audit rows; equipment and pallet tables hold latest state. The application does not yet hydrate a restarted runtime from those tables or provide historical incident/snapshot browsing in the dashboard. Authentication, durable event delivery, connection pooling and production deployment hardening remain future work.
