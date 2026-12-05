# MFC-X Monitoring API and Dashboard

FastAPI exposes the live state of the C++ simulation. The C++ engine remains authoritative for routing, equipment state, fault detection, recovery, and incident creation. The browser dashboard is served by FastAPI from the same origin.

## Architecture

Browser dashboard → FastAPI REST + WebSocket → line-delimited stdin/stdout bridge → C++ runtime.

The API owns one long-lived C++ process. Commands and snapshots are serialized over stdin/stdout; each response is one JSON line. The bridge starts the sample four-station warehouse topology.

## Build and run (Kali/Linux)

From the repository root:

    sudo apt update
    sudo apt install -y build-essential cmake ninja-build python3-venv
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel
    python3 -m venv .venv
    source .venv/bin/activate
    pip install -r api/requirements.txt
    uvicorn mfc_api.main:app --app-dir api --host 127.0.0.1 --port 8000

Open http://127.0.0.1:8000 for the operations dashboard and http://127.0.0.1:8000/docs for the API reference.

## Dashboard functions

- Live equipment status and conveyor capacity utilization.
- Pallet status, current station, active conveyor and destination.
- Incident queue with severity/status filtering.
- Incident lifecycle actions: OPEN → INVESTIGATING → RESOLVED → CLOSED, including actor, investigation note, root cause, resolution and verification note.
- Fault injection and simulation tick controls.
- WebSocket snapshot refresh approximately once per second.

## API endpoints

- GET /health — verifies that the C++ process can start.
- GET /api/v1/snapshot — pallets, equipment, incidents and event counters.
- POST /api/v1/simulation/tick — advances one simulation step and returns the resulting snapshot.
- POST /api/v1/faults — injects a supported fault into the C++ engine.
- POST /api/v1/incidents/{id}/investigate — start an investigation.
- POST /api/v1/incidents/{id}/resolve — record root cause and resolution.
- POST /api/v1/incidents/{id}/close — record verification and close.
- WS /ws — sends a fresh snapshot approximately once per second.

Example fault:

    curl -X POST http://127.0.0.1:8000/api/v1/faults -H 'Content-Type: application/json' -d '{"kind":"CONVEYOR_FAILURE","asset_id":"CV-AB","description":"Injected test failure","severity":"CRITICAL"}'

This is an educational simulator, not an industrial control interface. It has no authentication or authorization and should remain bound to localhost. State and incident audit history are in-memory only and reset when the API process exits.
