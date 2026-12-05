from __future__ import annotations
import json
import os
import subprocess
import threading
from pathlib import Path
from typing import Any

class BridgeError(RuntimeError):
    pass

class SimulationBridge:
    """Own one C++ process and serialize its line-delimited protocol."""
    def __init__(self, executable: str | None = None) -> None:
        self.executable = str(Path(executable or os.getenv("MFCX_BRIDGE_BIN", "build/mfcx_bridge")).expanduser())
        self._process: subprocess.Popen[str] | None = None
        self._lock = threading.RLock()

    def start(self) -> None:
        with self._lock:
            if self._process is not None and self._process.poll() is None:
                return
            binary = Path(self.executable)
            if not binary.is_file():
                raise BridgeError(f"C++ bridge executable not found at {binary}. Build with: cmake --build build --target mfcx_bridge")
            self._process = subprocess.Popen([str(binary.resolve())], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                             stderr=subprocess.PIPE, text=True, bufsize=1)
            if self._process.poll() is not None:
                detail = self._process.stderr.read() if self._process.stderr else ""
                raise BridgeError(f"C++ bridge exited during startup: {detail.strip()}")

    def _request(self, command: str) -> dict[str, Any]:
        with self._lock:
            self.start()
            process = self._process
            if process is None or process.stdin is None or process.stdout is None:
                raise BridgeError("C++ bridge pipes are unavailable")
            try:
                process.stdin.write(command + "\n")
                process.stdin.flush()
                line = process.stdout.readline()
            except (BrokenPipeError, OSError) as exc:
                raise BridgeError(f"Unable to communicate with C++ bridge: {exc}") from exc
            if not line:
                detail = process.stderr.read() if process.stderr else ""
                raise BridgeError(f"C++ bridge terminated: {detail.strip()}")
            result = json.loads(line)
            if "error" in result:
                raise BridgeError(result["error"])
            return result

    @staticmethod
    def _fields(values: tuple[str, ...]) -> str:
        if any(not value.strip() for value in values):
            raise ValueError("All command fields are required")
        if any(any(c in value for c in "\t\r\n") for value in values):
            raise ValueError("Command fields cannot contain tabs or newlines")
        return "\t".join(values)

    def snapshot(self) -> dict[str, Any]:
        return self._request("SNAPSHOT")

    def tick(self) -> dict[str, Any]:
        return self._request("TICK")

    def inject_fault(self, kind: str, asset_id: str, description: str, severity: str) -> dict[str, Any]:
        return self._request("FAULT\t" + self._fields((kind, asset_id, description, severity)))

    def investigate(self, incident_id: str, actor: str, note: str) -> dict[str, Any]:
        return self._request("INVESTIGATE\t" + self._fields((incident_id, actor, note)))

    def resolve(self, incident_id: str, actor: str, root_cause: str, resolution: str) -> dict[str, Any]:
        return self._request("RESOLVE\t" + self._fields((incident_id, actor, root_cause, resolution)))

    def close_incident(self, incident_id: str, actor: str, note: str) -> dict[str, Any]:
        return self._request("CLOSE\t" + self._fields((incident_id, actor, note)))

    def historical_runs(self) -> dict[str, Any]:
        return self._request("HISTORY_RUNS")

    def historical_incidents(self, run_id: str, incident_id: str | None = None) -> dict[str, Any]:
        values = (run_id, incident_id) if incident_id else (run_id,)
        return self._request("HISTORY_INCIDENTS\\t" + self._fields(values))

    def historical_snapshots(self, run_id: str) -> dict[str, Any]:
        return self._request("HISTORY_SNAPSHOTS\\t" + self._fields((run_id,)))

    def historical_audit(self, run_id: str, incident_id: str | None = None) -> dict[str, Any]:
        values = (run_id, incident_id) if incident_id else (run_id,)
        return self._request("HISTORY_AUDIT\\t" + self._fields(values))

    def close(self) -> None:
        with self._lock:
            process = self._process
            if process is None:
                return
            if process.poll() is None and process.stdin is not None:
                try:
                    process.stdin.write("STOP\n")
                    process.stdin.flush()
                    if process.stdout is not None:
                        process.stdout.readline()
                except (BrokenPipeError, OSError):
                    pass
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.terminate()
                try:
                    process.wait(timeout=2)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()
            self._process = None
