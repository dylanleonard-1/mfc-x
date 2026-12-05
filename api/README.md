# MFC-X Monitoring API and Dashboard

FastAPI exposes the live state of the C++ simulation. The C++ engine remains authoritative for routing, equipment state, fault detection, recovery, incident creation and optional Oracle persistence.

## Run without Oracle

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel
    python3 -m venv .venv
    source .venv/bin/activate
    pip install -r api/requirements.txt
    uvicorn mfc_api.main:app --app-dir api --host 127.0.0.1 --port 8000

## Run with Oracle

Install Oracle Instant Client and ODPI-C, install the database objects under database/, and configure:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DMFCX_ENABLE_ORACLE=ON
    cmake --build build --parallel

    export MFCX_ORACLE_ENABLED=1
    export MFCX_ORACLE_USER='MFCX_APP'
    export MFCX_ORACLE_PASSWORD='your-local-secret'
    export MFCX_ORACLE_CONNECT_STRING='localhost:1521/FREEPDB1'
    export MFCX_SIMULATION_RUN_ID='MFCX-DEV-001'

    uvicorn mfc_api.main:app --app-dir api --host 127.0.0.1 --port 8000

See database/README.md for database setup, ODPI-C installation, schema deployment and verification queries.

The C++ bridge owns the database connection. Every snapshot returned to the dashboard is persisted transactionally when Oracle is enabled. The snapshot contains database_status so callers can distinguish connected persistence from the default in-memory mode.

## Endpoints

- GET /health
- GET /api/v1/snapshot
- POST /api/v1/simulation/tick
- POST /api/v1/faults
- POST /api/v1/incidents/{id}/investigate
- POST /api/v1/incidents/{id}/resolve
- POST /api/v1/incidents/{id}/close
- WS /ws

This is an educational simulator, not an industrial control interface. The API has no authentication or authorization and should remain bound to localhost.
