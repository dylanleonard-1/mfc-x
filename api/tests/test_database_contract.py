from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

def test_oracle_schema_has_persistent_entities():
    schema = (ROOT / "database/schema/001_create_tables.sql").read_text()
    for table in (
        "MFCX_SIMULATION_RUN",
        "MFCX_SIMULATION_SNAPSHOT",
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
