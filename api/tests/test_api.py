from fastapi.testclient import TestClient
from mfc_api.main import app, controller

class FakeBridge:
    def __init__(self):
        self.state = {"pallets": [], "equipment": [], "incidents": [], "events_processed": 0, "events_pending": 0}
    def start(self): pass
    def close(self): pass
    def snapshot(self): return self.state
    def tick(self): return {"advanced": True, "snapshot": self.state}
    def inject_fault(self, kind, asset_id, description, severity):
        return {"accepted": True, "snapshot": self.state}

def test_monitoring_endpoints(monkeypatch):
    monkeypatch.setattr(controller, "bridge", FakeBridge())
    with TestClient(app) as client:
        assert client.get("/health").json()["engine"] == "connected"
        assert client.get("/api/v1/snapshot").json()["events_processed"] == 0
        assert client.post("/api/v1/simulation/tick").json()["advanced"] is True
        response = client.post("/api/v1/faults", json={"kind":"CONVEYOR_FAILURE","asset_id":"CV-AB","description":"Test failure","severity":"CRITICAL"})
        assert response.status_code == 200 and response.json()["accepted"] is True

def test_fault_validation(monkeypatch):
    monkeypatch.setattr(controller, "bridge", FakeBridge())
    with TestClient(app) as client:
        response = client.post("/api/v1/faults", json={"kind":"INVALID","asset_id":"CV-AB","description":"bad"})
        assert response.status_code == 422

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
        assert len(initial["equipment"]) == 4
        result = bridge.inject_fault("CONVEYOR_FAILURE", "CV-AB", "Integration-test conveyor failure", "CRITICAL")
        assert result["accepted"] is True
        state = result["snapshot"]
        assert any(item["id"] == "CV-AB" and item["status"] == "FAULTED" for item in state["equipment"])
        assert any(item["asset_id"] == "CV-AB" for item in state["incidents"])
        tick = bridge.tick()
        assert tick["advanced"] is True
        assert tick["snapshot"]["pallets"][0]["active_conveyor"] == "CV-AC"
    finally:
        bridge.close()
