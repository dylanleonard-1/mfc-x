CREATE OR REPLACE PACKAGE MFCX_PERSISTENCE AS
    PROCEDURE TOUCH_RUN(p_run_id IN VARCHAR2);
    PROCEDURE RECORD_SNAPSHOT(p_run_id IN VARCHAR2, p_snapshot_id IN NUMBER, p_events_processed IN NUMBER, p_events_pending IN NUMBER);
    PROCEDURE RECORD_SNAPSHOT_EQUIPMENT(p_run_id IN VARCHAR2, p_snapshot_id IN NUMBER, p_id IN VARCHAR2, p_status IN VARCHAR2, p_occupancy IN NUMBER, p_capacity IN NUMBER);
    PROCEDURE RECORD_SNAPSHOT_PALLET(p_run_id IN VARCHAR2, p_snapshot_id IN NUMBER, p_id IN VARCHAR2, p_destination IN VARCHAR2, p_station IN VARCHAR2, p_status IN VARCHAR2, p_conveyor IN VARCHAR2, p_exception_reason IN VARCHAR2);
    PROCEDURE UPSERT_EQUIPMENT(p_run_id IN VARCHAR2, p_id IN VARCHAR2, p_status IN VARCHAR2, p_occupancy IN NUMBER, p_capacity IN NUMBER);
    PROCEDURE UPSERT_PALLET(p_run_id IN VARCHAR2, p_id IN VARCHAR2, p_destination IN VARCHAR2, p_station IN VARCHAR2, p_status IN VARCHAR2, p_conveyor IN VARCHAR2, p_exception_reason IN VARCHAR2);
    PROCEDURE UPSERT_INCIDENT(
        p_run_id IN VARCHAR2, p_id IN VARCHAR2, p_dedupe IN VARCHAR2,
        p_title IN VARCHAR2, p_description IN VARCHAR2, p_asset IN VARCHAR2,
        p_severity IN VARCHAR2, p_status IN VARCHAR2, p_created IN VARCHAR2,
        p_root_cause IN VARCHAR2, p_resolution IN VARCHAR2
    );
    PROCEDURE ADD_INCIDENT_AUDIT(
        p_run_id IN VARCHAR2, p_incident_id IN VARCHAR2, p_at IN VARCHAR2,
        p_action IN VARCHAR2, p_actor IN VARCHAR2, p_detail IN VARCHAR2
    );
END MFCX_PERSISTENCE;
/