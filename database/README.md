# MFC-X Oracle persistence

Implementation status: the ODPI-C repository adapter, Oracle schema and PL/SQL package are implemented. The default build remains database-free. A live Oracle Database Free integration run is still required before describing Oracle persistence as runtime-verified.

## Architecture

The C++ bridge owns the Oracle connection. FastAPI continues to communicate with the bridge; it does not duplicate database logic or connect separately.

    Browser dashboard
        -> FastAPI REST / WebSocket
        -> C++ line protocol bridge
        -> SimulationRuntime snapshot
        -> OracleRepository (ODPI-C)
        -> MFCX_PERSISTENCE PL/SQL package
        -> Oracle Database

Each snapshot persistence operation is one transaction. The PL/SQL package does not commit; C++ commits after all run, snapshot, equipment, pallet, incident and audit writes succeed. On an error, C++ rolls the transaction back and reports the failure to the bridge caller.

## Data model

| Table | Purpose |
|---|---|
| MFCX_SIMULATION_RUN | One named simulation run and last-seen timestamp |
| MFCX_SIMULATION_SNAPSHOT | Durable point-in-time event counters for each persisted snapshot |\n| MFCX_SNAPSHOT_EQUIPMENT | Immutable equipment state captured for each snapshot |\n| MFCX_SNAPSHOT_PALLET | Immutable pallet state captured for each snapshot |
| MFCX_EQUIPMENT | Latest known status, occupancy, capacity and last-seen time for each conveyor |
| MFCX_PALLET | Latest known pallet status, current station, destination and active conveyor |
| MFCX_INCIDENT | Incident identity, deduplication key, severity, lifecycle state, root cause and resolution |
| MFCX_INCIDENT_AUDIT | Append-only incident workflow history with actor, action, detail and timestamp |

Every persisted snapshot receives a unique snapshot ID and stores a complete copy of the runtime's equipment and pallet collections in MFCX_SNAPSHOT_EQUIPMENT and MFCX_SNAPSHOT_PALLET. These child rows are immutable; the separate MFCX_EQUIPMENT and MFCX_PALLET tables continue to hold each run's latest state for fast recovery. Snapshot rows and incident audit rows are retained as history. Incident audit writes are idempotent on incident, timestamp, action and actor, so persisting the same runtime snapshot again does not duplicate an audit event.

## 1. Start Oracle Database Free

The project handbook recommends running Oracle Database Free in a supported container instead of installing its server RPM directly on Kali. Oracle Database server installation is not officially supported on Debian/Kali.

Example using Podman and an Oracle container secret (set up the secret according to your local Podman policy):

    podman run -d --name oracle-db --secret=oracle_pwd -p 1521:1521 -v oradata:/opt/oracle/oradata container-registry.oracle.com/database/free:latest

Confirm the database is ready and identify the service name exposed by your selected image. Oracle Free commonly provides a pluggable database service; use the actual service name reported by the running container in the connect string.

## 2. Create an application schema and install the database objects

Connect as an administrator using SQL*Plus or SQLcl. Create a dedicated application user and grant only the privileges needed to own and use the MFC-X objects. Do not run MFC-X as SYS or SYSTEM.

From the repository root, connect as that application user and run:

    cd database
    sqlplus MFCX_APP@//localhost:1521/FREEPDB1 @install.sql

The command assumes that you created MFCX_APP and that FREEPDB1 is the service name in your environment. SQL*Plus will prompt for the password. The installer runs the table DDL and compiles the package specification and body in order. For an existing installation created before run-scoped recovery, back up the schema and apply `@migrations/002_run_scoped_recovery.sql`, then `@migrations/003_snapshot_entity_state.sql`, before reinstalling the updated package specification and body with `@packages/001_mfcx_persistence.pks.sql` and `@packages/002_mfcx_persistence.pkb.sql`.

Verify package compilation and tables:

    SELECT object_name, object_type, status
    FROM user_objects
    WHERE object_name LIKE 'MFCX_%'
    ORDER BY object_type, object_name;

    SELECT table_name FROM user_tables WHERE table_name LIKE 'MFCX_%' ORDER BY table_name;

## 3. Install Oracle Instant Client and ODPI-C on Kali

The C++ application uses ODPI-C and Oracle Instant Client. ODPI-C wraps OCI and still requires Oracle Client libraries at runtime.

- Install the Oracle Instant Client Basic package compatible with your architecture and Oracle Database version.
- Configure the dynamic linker so the Instant Client libraries can be found (for example, add the Instant Client directory to /etc/ld.so.conf.d/ and run sudo ldconfig).
- Obtain ODPI-C from the official project: https://github.com/oracle/odpi
- Build and install ODPI-C using its Makefile. The default install prefix is /usr/local; review the ODPI-C installation guide for supported client and platform combinations: https://oracle.github.io/odpi/doc/installation.html

If ODPI-C is installed in non-standard locations, set ODPI_C_INCLUDE_DIR to the directory containing dpi.h and ODPI_C_LIB_DIR to the directory containing libodpic.so. Ensure the Oracle Instant Client libraries are on the runtime linker path.

## 4. Build MFC-X with Oracle enabled

Configure the C++ project with the optional Oracle integration:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DMFCX_ENABLE_ORACLE=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

The normal CI build uses MFCX_ENABLE_ORACLE=OFF, so it does not require Oracle headers, libraries or credentials.

## 5. Configure credentials and run

Export credentials in the shell that starts Uvicorn. Do not commit passwords or .env files.

    export MFCX_ORACLE_ENABLED=1
    export MFCX_ORACLE_USER='MFCX_APP'
    export MFCX_ORACLE_PASSWORD='your-local-secret'
    export MFCX_ORACLE_CONNECT_STRING='localhost:1521/FREEPDB1'
    # Leave MFCX_SIMULATION_RUN_ID unset to resume the latest ACTIVE run

    source .venv/bin/activate
    uvicorn mfc_api.main:app --app-dir api --host 127.0.0.1 --port 8000

The C++ bridge connects to Oracle when it starts. If Oracle is explicitly enabled but credentials, client libraries or the database are unavailable, bridge startup fails instead of silently pretending that data is persisted. The bridge snapshot includes database_status (CONNECTED or DISABLED).

When `MFCX_SIMULATION_RUN_ID` is unset, the bridge automatically resumes the most recently seen ACTIVE run if one exists; otherwise it generates a new run ID. Set `MFCX_SIMULATION_RUN_ID` to a new, unique value when you intentionally want to start a separate run instead of resuming the latest one.

## 6. Verify persistence

After starting the dashboard, inject a fault and advance the simulation. Then query Oracle:

    SELECT * FROM MFCX_SIMULATION_RUN ORDER BY STARTED_AT DESC;
    SELECT * FROM MFCX_SIMULATION_SNAPSHOT ORDER BY SNAPSHOT_ID DESC FETCH FIRST 20 ROWS ONLY;
    SELECT * FROM MFCX_EQUIPMENT ORDER BY EQUIPMENT_ID;
    SELECT * FROM MFCX_PALLET ORDER BY PALLET_ID;
    SELECT * FROM MFCX_INCIDENT ORDER BY CREATED_AT DESC;
    SELECT * FROM MFCX_INCIDENT_AUDIT ORDER BY OCCURRED_AT DESC;

Stop and restart the API using the same database without setting `MFCX_SIMULATION_RUN_ID`. The bridge should load the latest ACTIVE run and restore its equipment status/occupancy, pallet position/status/active conveyor, incident workflow and audit entries, and latest processed-event counter before starting the worker pool. The warehouse topology must still match the topology used by the saved run. A full live Oracle restart test is required to verify this behavior.

## Historical retrieval API

The read-only history endpoints query Oracle through the C++ bridge:

- `GET /api/v1/history/runs` lists prior and current runs with status, start/last-seen timestamps, snapshot count and incident count.
- `GET /api/v1/history/runs/{run_id}/snapshots` returns up to 500 timestamped snapshots for one run, including the complete equipment and pallet state captured in each snapshot.
- `GET /api/v1/history/runs/{run_id}/incidents` lists incidents for one run.
- `GET /api/v1/history/runs/{run_id}/incidents/{incident_id}` returns one run-specific incident.
- `GET /api/v1/history/runs/{run_id}/audit` returns the run's audit trail; add `?incident_id={incident_id}` to filter to one incident.

The run ID is part of every run-scoped query because incident and entity identifiers can recur across runs. Each snapshot contains capture time, event counters, and immutable arrays of equipment (status, occupancy, capacity) and pallets (destination, station, status, active conveyor, exception reason). Historical state is read from the snapshot child tables rather than inferred from the latest-state tables. All history endpoints are read-only and require Oracle to be enabled.

## Transaction and failure behavior

- The repository persists a complete runtime snapshot inside one transaction.
- The PL/SQL package contains no COMMIT or ROLLBACK; the C++ repository owns the transaction boundary.
- Any failed write rolls back the snapshot transaction and returns an error.
- No Oracle password is stored in source code or committed configuration.
- This is a development integration. Configure connection pooling, retries, database least privilege, monitoring and operational secret management before multi-user deployment.
