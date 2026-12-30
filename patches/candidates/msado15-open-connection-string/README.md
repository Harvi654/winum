# ADO opens the connection string that was set before

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only**: `patches/series` is unchanged. Written on 2026-12-30 against Wine 11.23.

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
- `dbinit_Initialize` of `msdasql` writes `DSN=(null);` when no data source was given. A string that names a driver fails because of it, also when `Open` gets it (measured).
- The string of CAM is not known: Wine's trace hides it. That it names an SQLite driver of ODBC is assumed from the message.

Newer Wine (master, 2026-12-30) has the same code.

## The patches

- `msado15-open-connection-string.patch`: without a string, or with an empty one, `Open` takes the one of `ConnectionString`. With a test.
- `msdasql-no-empty-dsn.patch`: `DSN=` only when there is a data source.

## Not enough for a program that reads

With the patches a real SQLite driver opens the database, and `CREATE`, `INSERT`, `UPDATE` and a transaction return `S_OK`. A `Recordset` opens and
has its fields, but `get_EOF` returns `E_NOTIMPL`: in `dlls/msdasql/session.c` `IAccessor` and the methods of `IRowset` that fetch rows are stubs.
Whether CAM reads this way is not known, but it is likely. That is the next and larger part.

## Results

2026-12-30, in a container, winum-11.23-2 against a copy of it with only these two libraries replaced.

| Check | winum-11.23-2 | with the patches |
| --- | --- | --- |
| Both architectures build, the patches apply without fuzz | - | yes |
| `msado15:msado15` with a data source `wine_msado_test` (SQLite, interactive mode), x86_64 and i386 | 2 failures, both new checks | **0 of 1965** |
| `msado15:msado15` as in CI, x86_64 and i386 (the new checks are skipped, there is no driver) | 0 failures | 0 failures |
| `msdasql:provider`, x86_64 and i386 | 0 failures | 0 failures |
| [Reproducer](../../../docs/wine-repro/msado15-sqlite/README.md), string set before `Open("")`, x86_64 | `Open` 80004005 | **opens**, 4 reads fail; i386 the same |
| Reproducer, string given to `Open`, x86_64 | `Open` 80004005 | **opens**, 4 reads fail |

- `test_Connection_Open` needs a driver. On 64-bit Windows it is skipped too, unless there is a data source.
- **Windows:** `Open(NULL)` uses the stored string as far as the existing test shows (the error of a missing data source). `Open("")` is **not measured**.
- **CAM: not tried.**

## Open

- Measure on Windows: `Open("")`, and the string that `ConnectionString` returns afterwards.
- Reading rows in `msdasql`.
- Cross review by a second assistant, L0 and L2 in CI, L4 in CAM.
