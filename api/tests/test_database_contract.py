from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

def test_oracle_schema_has_persistent_entities():
    schema = (ROOT / "database/schema/001_create_tables.sql").read_text()
    for table in (
        "MFCX_SIMULATION_RUN",
        "MFCX_SIMULATION_SNAPSHOT",
        "MFCX_SNAPSHOT_EQUIPMENT",
        "MFCX_SNAPSHOT_PALLET",
        "MFCX_EQUIPMENT",
        "MFCX_PALLET",
        "MFCX_INCIDENT",
        "MFCX_INCIDENT_AUDIT",
    ):
        assert f"CREATE TABLE {table}" in schema

def test_plsql_package_exposes_repository_operations():
    spec = (ROOT / "database/packages/001_mfcx_persistence.pks.sql").read_text()
    body = (ROOT / "database/packages/002_mfcx_persistence.pkb.sql").read_text()
    for procedure in (
        "TOUCH_RUN",
        "RECORD_SNAPSHOT",
        "RECORD_SNAPSHOT_EQUIPMENT",
        "RECORD_SNAPSHOT_PALLET",
        "UPSERT_EQUIPMENT",
        "UPSERT_PALLET",
        "UPSERT_INCIDENT",
        "ADD_INCIDENT_AUDIT",
    ):
        assert f"PROCEDURE {procedure}" in spec
        assert f"PROCEDURE {procedure}" in body

def test_plsql_does_not_commit_application_transactions():
    package = (ROOT / "database/packages/002_mfcx_persistence.pkb.sql").read_text().upper()
    assert "COMMIT;" not in package
    assert "ROLLBACK;" not in package

def test_oracle_credentials_are_environment_configured():
    bridge = (ROOT / "src/bridge_main.cpp").read_text()
    assert "MFCX_ORACLE_USER" in bridge
    assert "MFCX_ORACLE_PASSWORD" in bridge
    assert "MFCX_ORACLE_CONNECT_STRING" in bridge
    assert "MFCX_ORACLE_ENABLED" in bridge

def test_recovery_schema_is_run_scoped_and_migratable():
    schema = (ROOT / "database/schema/001_create_tables.sql").read_text()
    migration = (ROOT / "database/migrations/002_run_scoped_recovery.sql").read_text()
    package = (ROOT / "database/packages/001_mfcx_persistence.pks.sql").read_text()
    repository = (ROOT / "src/database/oracle_repository.cpp").read_text()
    assert "PRIMARY KEY (RUN_ID, EQUIPMENT_ID)" in schema
    assert "PRIMARY KEY (RUN_ID, PALLET_ID)" in schema
    assert "EXCEPTION_REASON" in schema
    assert "ADD (RUN_ID VARCHAR2(100))" in migration
    assert "load_latest_active_run" in repository
    assert "RUN_STATUS='ACTIVE'" in repository
    assert "PROCEDURE UPSERT_EQUIPMENT(p_run_id" in package
    assert "PROCEDURE UPSERT_PALLET(p_run_id" in package

def test_equipment_and_pallet_upserts_are_isolated_per_run():
    body = (ROOT / "database/packages/002_mfcx_persistence.pkb.sql").read_text()
    repository = (ROOT / "src/database/oracle_repository.cpp").read_text()
    schema = (ROOT / "database/schema/001_create_tables.sql").read_text()

    equipment_merge = body.split("PROCEDURE UPSERT_EQUIPMENT", 1)[1].split("END UPSERT_EQUIPMENT;", 1)[0]
    pallet_merge = body.split("PROCEDURE UPSERT_PALLET", 1)[1].split("END UPSERT_PALLET;", 1)[0]

    assert "target.RUN_ID = source.run_id AND target.EQUIPMENT_ID = source.id" in equipment_merge
    assert "target.RUN_ID = source.run_id AND target.PALLET_ID = source.id" in pallet_merge
    assert "INSERT (RUN_ID, EQUIPMENT_ID" in equipment_merge
    assert "INSERT (RUN_ID, PALLET_ID" in " ".join(pallet_merge.split())
    assert '("p_run_id",run_id)' in repository
    assert "FOREIGN KEY (RUN_ID)" in schema
    assert "PRIMARY KEY (RUN_ID, EQUIPMENT_ID)" in schema
    assert "PRIMARY KEY (RUN_ID, PALLET_ID)" in schema

def test_oracle_history_queries_are_run_scoped_and_audited():
    repository = (ROOT / "src/database/oracle_repository.cpp").read_text()
    bridge = (ROOT / "src/bridge_main.cpp").read_text()
    api = (ROOT / "api/mfc_api/main.py").read_text()
    assert "historical_incidents_json" in repository
    assert " ".join("FROM MFCX_INCIDENT_AUDIT WHERE RUN_ID=:p_run_id AND INCIDENT_ID=:p_incident_id".split()) in " ".join(repository.split())
    assert "FROM MFCX_SIMULATION_SNAPSHOT" in repository
    assert "HISTORY_INCIDENTS" in bridge
    assert "HISTORY_SNAPSHOTS" in bridge
    assert "/api/v1/history/runs" in api
    assert "/api/v1/history/runs/{run_id}/snapshots" in api
    assert "/api/v1/history/runs/{run_id}/incidents" in api
    assert "/api/v1/history/runs/{run_id}/audit" in api
    assert "historical_runs_json" in repository
    assert "historical_audit_json" in repository

def test_snapshots_capture_complete_immutable_entity_state():
    schema = (ROOT / "database/schema/001_create_tables.sql").read_text()
    migration = (ROOT / "database/migrations/003_snapshot_entity_state.sql").read_text()
    spec = (ROOT / "database/packages/001_mfcx_persistence.pks.sql").read_text()
    body = (ROOT / "database/packages/002_mfcx_persistence.pkb.sql").read_text()
    repository = (ROOT / "src/database/oracle_repository.cpp").read_text()

    for table in ("MFCX_SNAPSHOT_EQUIPMENT", "MFCX_SNAPSHOT_PALLET"):
        assert f"CREATE TABLE {table}" in schema
        assert f"CREATE TABLE {table}" in migration
        assert table in repository
    assert "MFCX_SNAPSHOT_SEQ.NEXTVAL" in repository
    assert "RECORD_SNAPSHOT_EQUIPMENT" in spec
    assert "RECORD_SNAPSHOT_PALLET" in spec
    assert "INSERT INTO MFCX_SNAPSHOT_EQUIPMENT" in body
    assert "INSERT INTO MFCX_SNAPSHOT_PALLET" in body
    assert '"equipment\\":[' in repository
    assert '"pallets\\":[' in repository
    assert "MFCX_SNAPSHOT_SEQ" in schema
