# SQLite through ADO and ODBC

`ado.c` does what a program does that keeps its data in SQLite through ADO: sets `ConnectionString`, calls `Open` with an empty text, makes a table, and
reads it with cursors on the server and on the client. It prints what each call returned. A second argument gives the text to `Open` instead.

It needs an SQLite driver for ODBC, for example [sqliteodbc](https://github.com/softace/sqliteodbc) (its own free licence), registered under
`HKLM\Software\ODBC\ODBCINST.INI`. No binary of it is kept here.

    ado.exe "Driver={SQLite3 ODBC Driver};Database=C:\t.db;"

**Wine 11.23** (winum-11.23-2), 2026-12-30: `Open` returns 80004005 both ways. With the candidate it opens, all statements that write return 0, and
each of the four reads ends with 80004001 from `get_EOF`. **Windows: not run yet.** For the candidate `patches/candidates/msado15-open-connection-string`.
