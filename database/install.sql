-- Run from the database/ directory using SQL*Plus or SQLcl.
-- Example:
-- sqlplus MFCX_APP/'your-password'@//localhost:1521/FREEPDB1 @install.sql
WHENEVER SQLERROR EXIT SQL.SQLCODE
SET DEFINE OFF
@schema/001_create_tables.sql
@packages/001_mfcx_persistence.pks.sql
@packages/002_mfcx_persistence.pkb.sql
SHOW ERRORS PACKAGE MFCX_PERSISTENCE
SHOW ERRORS PACKAGE BODY MFCX_PERSISTENCE
PROMPT MFC-X Oracle schema and package installation completed.
