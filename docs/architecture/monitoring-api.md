# Monitoring API and C++ bridge

FastAPI is a control-plane adapter, not a second simulation engine. It validates HTTP requests and translates them into a small line-delimited command protocol consumed by mfcx_bridge. The bridge owns one SimulationRuntime and returns JSON snapshots generated from the runtime snapshot API.

Commands are SNAPSHOT, TICK, FAULT<TAB>kind<TAB>asset<TAB>description<TAB>severity, and STOP. One JSON response is emitted per command. Tabs and line breaks are rejected in fault fields to protect protocol framing. JSON output escapes control characters.

REST endpoints expose health, state, simulation ticks and fault injection. /ws streams snapshots to browser clients at one-second intervals. This is a snapshot stream, not a durable event log.

The bridge starts the sample A/B/C/D warehouse topology. The API process serializes commands, so requests cannot interleave on stdin/stdout. Simulation state and incidents remain in memory and are lost when the API process exits. Authentication, durable event delivery, database persistence, and production deployment hardening remain future work.
