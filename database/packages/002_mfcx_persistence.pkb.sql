CREATE OR REPLACE PACKAGE BODY MFCX_PERSISTENCE AS
    PROCEDURE TOUCH_RUN(p_run_id IN VARCHAR2) IS
    BEGIN
        MERGE INTO MFCX_SIMULATION_RUN target
        USING (SELECT p_run_id AS run_id FROM dual) source
        ON (target.RUN_ID = source.run_id)
        WHEN MATCHED THEN UPDATE SET target.LAST_SEEN_AT = SYSTIMESTAMP, target.RUN_STATUS = 'ACTIVE'
        WHEN NOT MATCHED THEN INSERT (RUN_ID, RUN_STATUS) VALUES (source.run_id, 'ACTIVE');
    END TOUCH_RUN;

    PROCEDURE RECORD_SNAPSHOT(p_run_id IN VARCHAR2, p_snapshot_id IN NUMBER, p_events_processed IN NUMBER, p_events_pending IN NUMBER) IS
    BEGIN
        INSERT INTO MFCX_SIMULATION_SNAPSHOT(SNAPSHOT_ID, RUN_ID, EVENTS_PROCESSED, EVENTS_PENDING)
        VALUES (p_snapshot_id, p_run_id, p_events_processed, p_events_pending);
    END RECORD_SNAPSHOT;

    PROCEDURE RECORD_SNAPSHOT_EQUIPMENT(p_run_id IN VARCHAR2, p_snapshot_id IN NUMBER, p_id IN VARCHAR2, p_status IN VARCHAR2, p_occupancy IN NUMBER, p_capacity IN NUMBER) IS
    BEGIN
        INSERT INTO MFCX_SNAPSHOT_EQUIPMENT(RUN_ID, SNAPSHOT_ID, EQUIPMENT_ID, STATUS, OCCUPANCY, CAPACITY)
        VALUES (p_run_id, p_snapshot_id, p_id, p_status, p_occupancy, p_capacity);
    END RECORD_SNAPSHOT_EQUIPMENT;

    PROCEDURE RECORD_SNAPSHOT_PALLET(p_run_id IN VARCHAR2, p_snapshot_id IN NUMBER, p_id IN VARCHAR2, p_destination IN VARCHAR2, p_station IN VARCHAR2, p_status IN VARCHAR2, p_conveyor IN VARCHAR2, p_exception_reason IN VARCHAR2) IS
    BEGIN
        INSERT INTO MFCX_SNAPSHOT_PALLET(RUN_ID, SNAPSHOT_ID, PALLET_ID, DESTINATION, CURRENT_STATION, STATUS, ACTIVE_CONVEYOR, EXCEPTION_REASON)
        VALUES (p_run_id, p_snapshot_id, p_id, p_destination, p_station, p_status, p_conveyor, p_exception_reason);
    END RECORD_SNAPSHOT_PALLET;

    PROCEDURE UPSERT_EQUIPMENT(p_run_id IN VARCHAR2, p_id IN VARCHAR2, p_status IN VARCHAR2, p_occupancy IN NUMBER, p_capacity IN NUMBER) IS
    BEGIN
        MERGE INTO MFCX_EQUIPMENT target
        USING (SELECT p_run_id run_id, p_id id FROM dual) source
        ON (target.RUN_ID = source.run_id AND target.EQUIPMENT_ID = source.id)
        WHEN MATCHED THEN UPDATE SET
            target.STATUS = p_status, target.OCCUPANCY = p_occupancy,
            target.CAPACITY = p_capacity, target.LAST_SEEN_AT = SYSTIMESTAMP
        WHEN NOT MATCHED THEN INSERT (RUN_ID, EQUIPMENT_ID, STATUS, OCCUPANCY, CAPACITY)
            VALUES (p_run_id, p_id, p_status, p_occupancy, p_capacity);
    END UPSERT_EQUIPMENT;

    PROCEDURE UPSERT_PALLET(p_run_id IN VARCHAR2, p_id IN VARCHAR2, p_destination IN VARCHAR2, p_station IN VARCHAR2, p_status IN VARCHAR2, p_conveyor IN VARCHAR2, p_exception_reason IN VARCHAR2) IS
    BEGIN
        MERGE INTO MFCX_PALLET target
        USING (SELECT p_run_id run_id, p_id id FROM dual) source
        ON (target.RUN_ID = source.run_id AND target.PALLET_ID = source.id)
        WHEN MATCHED THEN UPDATE SET
            target.DESTINATION = p_destination, target.CURRENT_STATION = p_station,
            target.STATUS = p_status, target.ACTIVE_CONVEYOR = p_conveyor,
            target.EXCEPTION_REASON = p_exception_reason, target.LAST_SEEN_AT = SYSTIMESTAMP
        WHEN NOT MATCHED THEN INSERT
            (RUN_ID, PALLET_ID, DESTINATION, CURRENT_STATION, STATUS, ACTIVE_CONVEYOR, EXCEPTION_REASON)
            VALUES (p_run_id, p_id, p_destination, p_station, p_status, p_conveyor, p_exception_reason);
    END UPSERT_PALLET;

    PROCEDURE UPSERT_INCIDENT(
        p_run_id IN VARCHAR2, p_id IN VARCHAR2, p_dedupe IN VARCHAR2,
        p_title IN VARCHAR2, p_description IN VARCHAR2, p_asset IN VARCHAR2,
        p_severity IN VARCHAR2, p_status IN VARCHAR2, p_created IN VARCHAR2,
        p_root_cause IN VARCHAR2, p_resolution IN VARCHAR2
    ) IS
    BEGIN
        MERGE INTO MFCX_INCIDENT target
        USING (SELECT p_run_id run_id, p_id id FROM dual) source
        ON (target.RUN_ID = source.run_id AND target.INCIDENT_ID = source.id)
        WHEN MATCHED THEN UPDATE SET
            target.STATUS = p_status, target.ROOT_CAUSE = p_root_cause,
            target.RESOLUTION = p_resolution, target.UPDATED_AT = SYSTIMESTAMP
        WHEN NOT MATCHED THEN INSERT
            (RUN_ID, INCIDENT_ID, DEDUPLICATION_KEY, TITLE, DESCRIPTION, ASSET_ID,
             SEVERITY, STATUS, CREATED_AT, ROOT_CAUSE, RESOLUTION)
            VALUES (p_run_id, p_id, p_dedupe, p_title, p_description, p_asset,
                    p_severity, p_status,
                    TO_TIMESTAMP_TZ(p_created, 'YYYY-MM-DD"T"HH24:MI:SS.FF6TZH:TZM'),
                    p_root_cause, p_resolution);
    END UPSERT_INCIDENT;

    PROCEDURE ADD_INCIDENT_AUDIT(
        p_run_id IN VARCHAR2, p_incident_id IN VARCHAR2, p_at IN VARCHAR2,
        p_action IN VARCHAR2, p_actor IN VARCHAR2, p_detail IN VARCHAR2
    ) IS
    BEGIN
        MERGE INTO MFCX_INCIDENT_AUDIT target
        USING (
            SELECT p_run_id run_id, p_incident_id incident_id,
                   TO_TIMESTAMP_TZ(p_at, 'YYYY-MM-DD"T"HH24:MI:SS.FF6TZH:TZM') occurred_at,
                   p_action action_name, p_actor actor_name
            FROM dual
        ) source
        ON (target.RUN_ID = source.run_id AND target.INCIDENT_ID = source.incident_id
            AND target.OCCURRED_AT = source.occurred_at
            AND target.ACTION = source.action_name AND target.ACTOR = source.actor_name)
        WHEN NOT MATCHED THEN INSERT
            (RUN_ID, INCIDENT_ID, OCCURRED_AT, ACTION, ACTOR, DETAIL)
            VALUES (p_run_id, p_incident_id,
                    TO_TIMESTAMP_TZ(p_at, 'YYYY-MM-DD"T"HH24:MI:SS.FF6TZH:TZM'),
                    p_action, p_actor, p_detail);
    END ADD_INCIDENT_AUDIT;
END MFCX_PERSISTENCE;
/