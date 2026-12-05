from fastapi.testclient import TestClient
from mfc_api.main import app, controller

class FakeBridge:
    def __init__(self):
        self.state = {"pallets": [], "equipment": [], "incidents": [], "events_processed": 0, "events_pending": 0, "database_status": "DISABLED"}
    def start(self): pass
    def close(self): pass
    def snapshot(self): return self.state
    def tick(self): return {"advanced": True, "snapshot": self.state}
    def inject_fault(self, kind, asset_id, description, severity):
        return {"accepted": True, "snapshot": self.state}
    def investigate(self, incident_id, actor, note): return {"snapshot": self.state}
    def resolve(self, incident_id, actor, root_cause, resolution): return {"snapshot": self.state}
    def close_incident(self, incident_id, actor, note): return {"snapshot": self.state}
    def historical_runs(self):
        return {"runs": [{"run_id": "RUN-OLD", "status": "ARCHIVED"}]}
    def historical_incidents(self, run_id, incident_id=None):
        return {"incidents": [{"run_id": run_id, "incident_id": incident_id or "INC-OLD"}]}
    def historical_snapshots(self, run_id):
        return {"snapshots": [{"run_id": run_id, "events_processed": 12}]}
    def historical_audit(self, run_id, incident_id=None):
        return {"audit": [{"run_id": run_id, "incident_id": incident_id or "INC-OLD", "action": "INVESTIGATE"}]}

def test_monitoring_endpoints(monkeypatch):
    monkeypatch.setattr(controller, "bridge", FakeBridge())
    with TestClient(app) as client:
        assert client.get("/health").json()["engine"] == "connected"
        assert client.get("/api/v1/snapshot").json()["events_processed"] == 0
        assert client.post("/api/v1/simulation/tick").json()["advanced"] is True
        response = client.post("/api/v1/faults", json={"kind":"CONVEYOR_FAILURE","asset_id":"CV-AB","description":"Test failure","severity":"CRITICAL"})
        assert response.status_code == 200 and response.json()["accepted"] is True

def test_incident_workflow_endpoints(monkeypatch):
    monkeypatch.setattr(controller, "bridge", FakeBridge())
    with TestClient(app) as client:
        assert client.post("/api/v1/incidents/INC-000001/investigate", json={"actor":"operator","note":"Investigating conveyor"}).status_code == 200
        assert client.post("/api/v1/incidents/INC-000001/resolve", json={"actor":"operator","root_cause":"Belt jam","resolution":"Cleared obstruction"}).status_code == 200
        assert client.post("/api/v1/incidents/INC-000001/close", json={"actor":"operator","verification_note":"Tested successfully"}).status_code == 200

def test_fault_validation(monkeypatch):
    monkeypatch.setattr(controller, "bridge", FakeBridge())
    with TestClient(app) as client:
        response = client.post("/api/v1/faults", json={"kind":"INVALID","asset_id":"CV-AB","description":"bad"})
        assert response.status_code == 422

def test_dashboard_is_served(monkeypatch):
    monkeypatch.setattr(controller, "bridge", FakeBridge())
    with TestClient(app) as client:
        response = client.get("/")
        assert response.status_code == 200
        assert "Operations overview" in response.text
        assert client.get("/static/app.js").status_code == 200

def test_cpp_bridge_round_trip():
    import os
    import pytest
    from mfc_api.bridge import SimulationBridge
    executable = os.getenv("MFCX_BRIDGE_BIN")
    if not executable:
        pytest.skip("MFCX_BRIDGE_BIN is not configured")
    bridge = SimulationBridge(executable)
    try:
        initial = bridge.snapshot()
        assert initial["pallets"][0]["id"] == "PLT-1001"
        assert initial["database_status"] == "DISABLED"
        assert len(initial["equipment"]) == 4
        result = bridge.inject_fault("CONVEYOR_FAILURE", "CV-AB", "Integration-test conveyor failure", "CRITICAL")
        assert result["accepted"] is True
        state = result["snapshot"]
        assert any(item["id"] == "CV-AB" and item["status"] == "FAULTED" for item in state["equipment"])
        incident = next(item for item in state["incidents"] if item["asset_id"] == "CV-AB")
        bridge.investigate(incident["id"], "ci", "Investigating injected fault")
        bridge.resolve(incident["id"], "ci", "Injected failure test", "Test recovery")
        bridge.close_incident(incident["id"], "ci", "Recovery verified")
        updated = bridge.snapshot()
        closed = next(item for item in updated["incidents"] if item["id"] == incident["id"])
        assert closed["status"] == "CLOSED"
        assert len(closed["audit"]) == 4
        tick = bridge.tick()
        assert tick["advanced"] is True
        assert tick["snapshot"]["pallets"][0]["active_conveyor"] == "CV-AC"
    finally:
        bridge.close()

def test_run_scoped_history_endpoints(monkeypatch):
    monkeypatch.setattr(controller, "bridge", FakeBridge())
    with TestClient(app) as client:
        runs = client.get("/api/v1/history/runs")
        assert runs.status_code == 200
        assert runs.json()["runs"][0]["run_id"] == "RUN-OLD"

        snapshots = client.get("/api/v1/history/runs/RUN-OLD/snapshots")
        assert snapshots.status_code == 200
        assert snapshots.json()["snapshots"][0]["run_id"] == "RUN-OLD"

        incidents = client.get("/api/v1/history/runs/RUN-OLD/incidents")
        assert incidents.status_code == 200
        assert incidents.json()["incidents"][0]["run_id"] == "RUN-OLD"

        incident = client.get("/api/v1/history/runs/RUN-OLD/incidents/INC-000001")
        assert incident.status_code == 200
        assert incident.json()["incidents"][0]["incident_id"] == "INC-000001"

        audit = client.get("/api/v1/history/runs/RUN-OLD/audit?incident_id=INC-000001")
        assert audit.status_code == 200
        assert audit.json()["audit"][0]["action"] == "INVESTIGATE"

        invalid = client.get("/api/v1/history/runs//snapshots")
        assert invalid.status_code == 404
