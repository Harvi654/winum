# SQLite through ADO and ODBC

`ado.c` does what a program does that keeps its data in SQLite through ADO: sets `ConnectionString`, calls `Open` with an empty text, makes a table, and
reads it with cursors on the server and on the client. It prints what each call returned. A second argument gives the text to `Open` instead.

It needs an SQLite driver for ODBC, for example [sqliteodbc](https://github.com/softace/sqliteodbc) (its own free licence), registered under
`HKLM\Software\ODBC\ODBCINST.INI`. No binary of it is kept here.

    ado.exe "Driver={SQLite3 ODBC Driver};Database=C:\t.db;"

**Not run yet**, neither in Wine nor on Windows. For the candidate `patches/candidates/msado15-open-connection-string`.
