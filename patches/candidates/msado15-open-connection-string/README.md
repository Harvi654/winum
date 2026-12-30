# ADO opens the connection string that was set before

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only, not run yet**: `patches/series` is unchanged. Written on 2026-12-30 against Wine 11.23.

## Problem

SOLIDWORKS CAM 2026: "SOLIDWORKS CAM detected an issue with SQLite Database Engine and hence could not be loaded." The trace of the maintainer's
desktop, just before that message, four times:

```
msado15:connection_put_ConnectionString  "<hidden>"
msado15:connection_Open  "", "", ffffffff
odbc:SQLDriverConnectW  "DSN=(null);"
warn:odbc:SQLDriverConnectW can't find driver filename
```

- `connection_Open` opens only the text it is given. CAM gives an empty one and has set `ConnectionString` before, which Wine forgets.
- `dbinit_Initialize` of `msdasql` writes `DSN=(null);` when no data source was given. By reading, a string that names a driver would still fail because of it.
- The string of CAM is not known: Wine's trace hides it. That it names an SQLite driver of ODBC is assumed from the message.

Newer Wine (master, 2026-12-30) has the same code.

## The patches

- `msado15-open-connection-string.patch`: without a string, or with an empty one, `Open` takes the one of `ConnectionString`. With a test.
- `msdasql-no-empty-dsn.patch`: `DSN=` only when there is a data source.

## Probably not enough for CAM

By reading, `dlls/msdasql/session.c` cannot return data: `IAccessor` (`CreateAccessor`, `ReleaseAccessor`) and the methods of `IRowset` that fetch rows
are stubs with `E_NOTIMPL`. A program that reads rows through ADO and ODBC will stop there. That is the next and larger part.

## Results

| Check | Result |
| --- | --- |
| Both architectures build, the patches apply without fuzz | yes |
| Wine's own tests of `msado15` and `msdasql` | **not run** |
| [Reproducer](../../../docs/wine-repro/msado15-sqlite/README.md) with a real SQLite driver | **not run** |
| Windows: `Open(NULL)` uses the stored string | the existing test of Wine expects the error of a missing data source |
| Windows: `Open("")` | **not measured** |
| CAM | **not tried** |
