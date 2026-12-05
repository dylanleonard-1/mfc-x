from __future__ import annotations
import asyncio
from contextlib import asynccontextmanager
from pathlib import Path
from typing import Any, Literal
from fastapi import FastAPI, HTTPException, WebSocket, WebSocketDisconnect
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field
from .bridge import BridgeError, SimulationBridge

class FaultRequest(BaseModel):
    kind: Literal["CONVEYOR_FAILURE", "SCANNER_TIMEOUT", "CONVEYOR_JAM", "NETWORK_DELAY", "DUPLICATE_EVENT"]
    asset_id: str = Field(min_length=1, max_length=100)
    description: str = Field(min_length=1, max_length=500)
    severity: Literal["LOW", "MEDIUM", "HIGH", "CRITICAL"] = "HIGH"

class InvestigationRequest(BaseModel):
    actor: str = Field(min_length=1, max_length=100)
    note: str = Field(min_length=1, max_length=1000)

class ResolutionRequest(BaseModel):
    actor: str = Field(min_length=1, max_length=100)
    root_cause: str = Field(min_length=1, max_length=1000)
    resolution: str = Field(min_length=1, max_length=1000)

class CloseRequest(BaseModel):
    actor: str = Field(min_length=1, max_length=100)
    verification_note: str = Field(min_length=1, max_length=1000)

class BridgeController:
    def __init__(self) -> None:
        self.bridge = SimulationBridge()
    def start(self) -> None: self.bridge.start()
    def close(self) -> None: self.bridge.close()
    def snapshot(self) -> dict[str, Any]: return self.bridge.snapshot()
    def tick(self) -> dict[str, Any]: return self.bridge.tick()
    def inject_fault(self, request: FaultRequest) -> dict[str, Any]:
        return self.bridge.inject_fault(request.kind, request.asset_id, request.description, request.severity)

controller = BridgeController()

@asynccontextmanager
async def lifespan(app: FastAPI):
    try: controller.start()
    except BridgeError: pass
    yield
    controller.close()

app = FastAPI(title="MFC-X Monitoring API", version="0.2.0",
              description="Monitoring and control API for the MFC-X C++ warehouse simulation.", lifespan=lifespan)

def require_bridge() -> BridgeController:
    try:
        controller.start()
        return controller
    except BridgeError as exc:
        raise HTTPException(status_code=503, detail=str(exc)) from exc

def bridge_action(action):
    try:
        return action()
    except ValueError as exc:
        raise HTTPException(status_code=422, detail=str(exc)) from exc
    except BridgeError as exc:
        raise HTTPException(status_code=409, detail=str(exc)) from exc

@app.get("/health")
def health() -> dict[str, str]:
    try:
        controller.start()
        state = controller.snapshot()
        return {"status": "ok", "engine": "connected", "database": state.get("database_status", "DISABLED")}
    except BridgeError as exc:
        raise HTTPException(status_code=503, detail=str(exc)) from exc

@app.get("/api/v1/snapshot")
def get_snapshot() -> dict[str, Any]:
    return bridge_action(lambda: require_bridge().snapshot())

@app.post("/api/v1/simulation/tick")
def advance_simulation() -> dict[str, Any]:
    return bridge_action(lambda: require_bridge().tick())

@app.post("/api/v1/faults")
def inject_fault(request: FaultRequest) -> dict[str, Any]:
    return bridge_action(lambda: require_bridge().inject_fault(request))

@app.post("/api/v1/incidents/{incident_id}/investigate")
def investigate_incident(incident_id: str, request: InvestigationRequest) -> dict[str, Any]:
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.investigate(incident_id, request.actor, request.note))

@app.post("/api/v1/incidents/{incident_id}/resolve")
def resolve_incident(incident_id: str, request: ResolutionRequest) -> dict[str, Any]:
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.resolve(incident_id, request.actor, request.root_cause, request.resolution))

@app.post("/api/v1/incidents/{incident_id}/close")
def close_incident(incident_id: str, request: CloseRequest) -> dict[str, Any]:
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.close_incident(incident_id, request.actor, request.verification_note))

@app.get("/api/v1/history/runs")
def historical_runs() -> dict[str, Any]:
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.historical_runs())

@app.get("/api/v1/history/runs/{run_id}/snapshots")
def historical_run_snapshots(run_id: str) -> dict[str, Any]:
    if not run_id or len(run_id) > 100:
        raise HTTPException(status_code=422, detail="Run ID must be 1-100 characters")
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.historical_snapshots(run_id))

@app.get("/api/v1/history/runs/{run_id}/incidents")
def historical_run_incidents(run_id: str) -> dict[str, Any]:
    if not run_id or len(run_id) > 100:
        raise HTTPException(status_code=422, detail="Run ID must be 1-100 characters")
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.historical_incidents(run_id))

@app.get("/api/v1/history/runs/{run_id}/incidents/{incident_id}")
def historical_run_incident(run_id: str, incident_id: str) -> dict[str, Any]:
    if not run_id or len(run_id) > 100 or not incident_id or len(incident_id) > 100:
        raise HTTPException(status_code=422, detail="Run ID and incident ID must be 1-100 characters")
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.historical_incidents(run_id, incident_id))

@app.get("/api/v1/history/runs/{run_id}/audit")
def historical_run_audit(run_id: str, incident_id: str | None = None) -> dict[str, Any]:
    if not run_id or len(run_id) > 100:
        raise HTTPException(status_code=422, detail="Run ID must be 1-100 characters")
    if incident_id is not None and (not incident_id or len(incident_id) > 100):
        raise HTTPException(status_code=422, detail="Incident ID must be 1-100 characters")
    bridge = require_bridge()
    return bridge_action(lambda: bridge.bridge.historical_audit(run_id, incident_id))

@app.websocket("/ws")
async def live_updates(websocket: WebSocket) -> None:
    await websocket.accept()
    try:
        while True:
            try:
                state = await asyncio.to_thread(controller.snapshot)
                await websocket.send_json({"type": "snapshot", "data": state})
            except BridgeError as exc:
                await websocket.send_json({"type": "error", "detail": str(exc)})
            await asyncio.sleep(1)
    except WebSocketDisconnect:
        return

dashboard_dir = Path(__file__).resolve().parent.parent / "dashboard"
app.mount("/static", StaticFiles(directory=dashboard_dir), name="dashboard-static")
app.mount("/", StaticFiles(directory=dashboard_dir, html=True), name="dashboard")
