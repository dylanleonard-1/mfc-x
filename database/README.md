# Oracle database layer

**Status: planned.** No Oracle schema or live database integration is included in the initial C++ foundation.

## Intended approach
- Run Oracle Database Free in a supported container deployment rather than installing its server RPM directly on Kali.
- Use Oracle Instant Client with ODPI-C for C/C++ connectivity, after verifying compatibility for the selected versions.
- Keep DDL and PL/SQL source under version control.
- Keep credentials out of Git; use environment variables or an untracked local configuration file.
- Let the application/service boundary control transactions. Reusable PL/SQL routines should not commit unexpectedly.

Oracle Database server installation is not officially supported on Kali Linux. Verify current Oracle Free container instructions, Instant Client prerequisites and ODPI-C compatibility before implementation.
