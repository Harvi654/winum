/* from dlls/msi/tests/db.c */
static UINT where_query(MSIHANDLE db, const char *where, MSIHANDLE params, UINT *execute, char *keys)
{
    MSIHANDLE view, row;
    char query[256];
    DWORD size;
    UINT r;

    keys[0] = 0;
    *execute = 0xdead;
    sprintf(query, "SELECT `K` FROM `T` WHERE %s", where);
    r = MsiDatabaseOpenViewA(db, query, &view);
    if (r) return r;
    *execute = MsiViewExecute(view, params);
    while (!*execute && !MsiViewFetch(view, &row))
    {
        size = 8;
        MsiRecordGetStringA(row, 1, keys + strlen(keys), &size);
        MsiCloseHandle(row);
    }
    MsiCloseHandle(view);
    return ERROR_SUCCESS;
}

static void test_where_types(void)
{
    static const char *setup[] =
    {
        "CREATE TABLE `T` (`K` CHAR(8) NOT NULL, `S` CHAR(8), `S2` CHAR(8), `I` SHORT, `L` LONG, `D` OBJECT PRIMARY KEY `K`)",
        "INSERT INTO `T` (`K`, `S`, `S2`, `I`, `L`) VALUES ('a', '1', '1', 1, 1)",
        "INSERT INTO `T` (`K`, `S`, `S2`) VALUES ('b', 'x', 'y')",
        "INSERT INTO `T` (`K`, `I`, `L`) VALUES ('c', -5, 70000)",
    };
    static const struct
    {
        const char *where;
        UINT open;
        const char *keys;
    }
    literals[] =
    {
        /* a string column and a number, or the other way round */
        {"`S` = 1", ERROR_BAD_QUERY_SYNTAX},
        {"`S` <> 1", ERROR_BAD_QUERY_SYNTAX},
        {"`I` = '1'", ERROR_BAD_QUERY_SYNTAX},
        {"`I` = ''", ERROR_BAD_QUERY_SYNTAX},
        {"`I` <> ''", ERROR_BAD_QUERY_SYNTAX},
        {"`L` = '1'", ERROR_BAD_QUERY_SYNTAX},
        {"`S` = `I`", ERROR_BAD_QUERY_SYNTAX},
        {"`I` = `S`", ERROR_BAD_QUERY_SYNTAX},
        {"`S` = 'x' AND `I` = ''", ERROR_BAD_QUERY_SYNTAX},
        {"`S` = 'x' OR `I` = ''", ERROR_BAD_QUERY_SYNTAX},
        /* a stream can only be null or not */
        {"`D` = ''", ERROR_BAD_QUERY_SYNTAX},
        {"`D` = 1", ERROR_BAD_QUERY_SYNTAX},
        {"`D` = ?", ERROR_BAD_QUERY_SYNTAX},
        {"`D` IS NULL", ERROR_SUCCESS, "abc"},
        {"`D` IS NOT NULL", ERROR_SUCCESS, ""},
        {"`S` = '1'", ERROR_SUCCESS, "a"},
        {"`S` = `S2`", ERROR_SUCCESS, "ac"},
        {"`I` = `L`", ERROR_SUCCESS, "ab"},
        /* null is not less and not greater than a number, but it is another value */
        {"`I` < 1", ERROR_SUCCESS, "c"},
        {"`I` <= 1", ERROR_SUCCESS, "ac"},
        {"`I` > -10", ERROR_SUCCESS, "ac"},
        {"`I` >= -5", ERROR_SUCCESS, "ac"},
        {"`I` <> 1", ERROR_SUCCESS, "bc"},
        {"`L` < 1", ERROR_SUCCESS, ""},
        {"`L` > 1", ERROR_SUCCESS, "c"},
        {"`L` <> 1", ERROR_SUCCESS, "bc"},
        {"`I` IS NULL", ERROR_SUCCESS, "b"},
        {"`L` IS NOT NULL", ERROR_SUCCESS, "ac"},
    };
    enum { NONE, EMPTY, STRING, INTEGER, NULLINT, MORE };
    static const struct
    {
        const char *where;
        int type;
        const char *string;
        int integer;
        UINT execute;
        const char *keys;
    }
    params[] =
    {
        {"`S` = ?", NONE, NULL, 0, ERROR_FUNCTION_FAILED, ""},
        {"`I` = ?", NONE, NULL, 0, ERROR_FUNCTION_FAILED, ""},
        {"`S` = ? AND `I` = ?", STRING, "1", 0, ERROR_FUNCTION_FAILED, ""},
        {"`S` = ?", MORE, "1", 0, ERROR_SUCCESS, "a"},
        {"`S` = ?", STRING, "x", 0, ERROR_SUCCESS, "b"},
        {"`S` = ?", STRING, "", 0, ERROR_SUCCESS, "c"},
        {"`S` = ?", EMPTY, NULL, 0, ERROR_SUCCESS, "c"},
        {"`S` = ?", INTEGER, NULL, 1, ERROR_SUCCESS, "a"},
        {"`S` = ?", INTEGER, NULL, 2, ERROR_SUCCESS, ""},
        {"`S` <> ?", INTEGER, NULL, 1, ERROR_SUCCESS, "bc"},
        {"`S` = ?", NULLINT, NULL, 0, ERROR_SUCCESS, "c"},
        {"`I` = ?", INTEGER, NULL, 1, ERROR_SUCCESS, "a"},
        {"`I` = ?", STRING, "1", 0, ERROR_FUNCTION_FAILED, ""},
        {"`I` <> ?", STRING, "x", 0, ERROR_FUNCTION_FAILED, ""},
        {"`L` = ?", STRING, "1", 0, ERROR_FUNCTION_FAILED, ""},
        {"`I` = ?", STRING, "", 0, ERROR_SUCCESS, "b"},
        {"`I` = ?", EMPTY, NULL, 0, ERROR_SUCCESS, "b"},
        {"`I` <> ?", EMPTY, NULL, 0, ERROR_SUCCESS, "ac"},
        {"`L` = ?", EMPTY, NULL, 0, ERROR_SUCCESS, "b"},
    };
    MSIHANDLE db, view, record;
    UINT i, r, execute;
    char keys[64];

    DeleteFileA("wheretypes.msi");
    r = MsiOpenDatabaseA("wheretypes.msi", (const char *)MSIDBOPEN_CREATE, &db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(setup); i++)
    {
        r = MsiDatabaseOpenViewA(db, setup[i], &view);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        r = MsiViewExecute(view, 0);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        MsiCloseHandle(view);
    }

    for (i = 0; i < ARRAY_SIZE(literals); i++)
    {
        winetest_push_context("%s", literals[i].where);
        r = where_query(db, literals[i].where, 0, &execute, keys);
        ok(r == literals[i].open, "got %u, expected %u\n", r, literals[i].open);
        if (!r && !literals[i].open)
        {
            ok(execute == ERROR_SUCCESS, "got %u\n", execute);
            ok(!strcmp(keys, literals[i].keys), "got rows %s, expected %s\n", keys, literals[i].keys);
        }
        winetest_pop_context();
    }

    for (i = 0; i < ARRAY_SIZE(params); i++)
    {
        winetest_push_context("%u: %s", i, params[i].where);
        record = 0;
        if (params[i].type != NONE) record = MsiCreateRecord(params[i].type == MORE ? 2 : 1);
        if (params[i].string) MsiRecordSetStringA(record, 1, params[i].string);
        if (params[i].type == INTEGER) MsiRecordSetInteger(record, 1, params[i].integer);
        if (params[i].type == NULLINT) MsiRecordSetInteger(record, 1, MSI_NULL_INTEGER);
        r = where_query(db, params[i].where, record, &execute, keys);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        ok(execute == params[i].execute, "got %u, expected %u\n", execute, params[i].execute);
        ok(!strcmp(keys, params[i].keys), "got rows %s, expected %s\n", keys, params[i].keys);
        /* the record of the caller is not changed */
        if (params[i].type == INTEGER)
            ok(MsiRecordGetInteger(record, 1) == params[i].integer, "got %d\n", MsiRecordGetInteger(record, 1));
        MsiCloseHandle(record);
        winetest_pop_context();
    }

    /* the types are checked also when there are no rows */
    r = MsiDatabaseOpenViewA(db, "DELETE FROM `T` WHERE `I` = ''", &view);
    ok(r == ERROR_BAD_QUERY_SYNTAX, "got %u\n", r);
    r = MsiDatabaseOpenViewA(db, "DELETE FROM `T`", &view);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiViewExecute(view, 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(view);
    r = where_query(db, "`I` = '1'", 0, &execute, keys);
    ok(r == ERROR_BAD_QUERY_SYNTAX, "got %u\n", r);
    record = MsiCreateRecord(1);
    MsiRecordSetStringA(record, 1, "1");
    r = where_query(db, "`I` = ?", record, &execute, keys);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(execute == ERROR_FUNCTION_FAILED, "got %u\n", execute);
    MsiCloseHandle(record);

    MsiCloseHandle(db);
    DeleteFileA("wheretypes.msi");
}

static void test_database_arguments(void)
{
    static const char *tables[] =
    {
        "CREATE TABLE `T` (`K` CHAR(8) NOT NULL, `N` SHORT PRIMARY KEY `K`)",
        "INSERT INTO `T` (`K`, `N`) VALUES ('a', %u)",
    };
    MSIHANDLE db[2], view;
    unsigned int i, j, r;
    char dir[MAX_PATH], sql[128];

    for (i = 0; i < ARRAY_SIZE(db); i++)
    {
        r = MsiOpenDatabaseA(i ? "arguments2.msi" : "arguments.msi", (const char *)MSIDBOPEN_CREATE, &db[i]);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        for (j = 0; j < ARRAY_SIZE(tables); j++)
        {
            sprintf(sql, tables[j], i);
            r = run_query(db[i], 0, sql);
            ok(r == ERROR_SUCCESS, "got %u\n", r);
        }
    }

    /* a query that ends with a minus */
    r = MsiDatabaseOpenViewA(db[0], "SELECT * FROM `T` WHERE `N` = -", &view);
    todo_wine ok(r == ERROR_SUCCESS, "got %u\n", r);
    if (!r) MsiCloseHandle(view);

    GetCurrentDirectoryA(sizeof(dir), dir);
    r = MsiDatabaseExportA(db[0], NULL, dir, "arguments.idt");
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);

    /* a conflict without a table for it */
    r = MsiDatabaseMergeA(db[0], db[1], NULL);
    ok(r == ERROR_FUNCTION_FAILED, "got %u\n", r);

    MsiCloseHandle(db[0]);
    MsiCloseHandle(db[1]);
    DeleteFileA("arguments.msi");
    DeleteFileA("arguments2.msi");
}

struct query
{
    const char *sql, *error;
};

static void create_error_database(MSIHANDLE *db)
{
    static const char *queries[] =
    {
        "CREATE TABLE `T` (`K` CHAR(8) NOT NULL, `N` SHORT, `R` CHAR(4), `O` OBJECT PRIMARY KEY `K`)",
        "CREATE TABLE `U` (`K` CHAR(8) NOT NULL, `M` LONG PRIMARY KEY `K`)",
        "INSERT INTO `T` (`K`, `N`) VALUES ('a', 1)",
        "INSERT INTO `U` (`K`, `M`) VALUES ('a', 1)",
    };
    unsigned int i, r;

    r = MsiOpenDatabaseA("error.msi", (const char *)MSIDBOPEN_CREATE, db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(queries); i++)
    {
        r = run_query(*db, 0, queries[i]);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
    }
}

/* the fields of the last error, # is the database and $ the query */
static const char *last_error(const char *sql)
{
    static char ret[1024];
    char value[512];
    MSIHANDLE record;
    unsigned int i;
    DWORD size;

    ret[0] = 0;
    if (!(record = MsiGetLastErrorRecord())) return ret;
    ok(MsiRecordIsNull(record, 0), "field 0 is not null\n");
    for (i = 1; i <= MsiRecordGetFieldCount(record); i++)
    {
        size = sizeof(value);
        value[0] = 0;
        MsiRecordGetStringA(record, i, value, &size);
        ok(!MsiRecordIsNull(record, i), "field %u is null\n", i);
        if (!*value) ok(MsiRecordGetInteger(record, i) == MSI_NULL_INTEGER, "field %u is a number\n", i);
        if (i > 1) strcat(ret, "|");
        if (i == 2 && !strcmp(value, "error.msi")) strcat(ret, "#");
        else if (*value && sql && !strcmp(value, sql)) strcat(ret, "$");
        else strcat(ret, value);
    }
    MsiCloseHandle(record);
    ok(!MsiGetLastErrorRecord(), "there is another error\n");
    return ret;
}
#define check_last_error(a, b, c) check_last_error_(__LINE__, a, b, c)
static void check_last_error_(unsigned int line, UINT r, UINT expect, const char *error)
{
    const char *last = last_error(NULL);
    ok_(__FILE__, line)(r == expect, "got %u, expected %u\n", r, expect);
    ok_(__FILE__, line)(!strcmp(last, error), "got %s, expected %s\n", last, error);
}

static void check_queries(MSIHANDLE db, MSIHANDLE record, const struct query *queries, unsigned int count)
{
    const char *last, *error;
    unsigned int i, r;
    MSIHANDLE view;

    for (i = 0; i < count; i++)
    {
        error = queries[i].error;
        view = 0;
        r = MsiDatabaseOpenViewA(db, queries[i].sql, &view);
        if (!strncmp(error, "open ", 5))
        {
            error += 5;
            ok(r == ERROR_BAD_QUERY_SYNTAX, "%s: got %u\n", queries[i].sql, r);
        }
        else
        {
            ok(r == ERROR_SUCCESS, "%s: got %u\n", queries[i].sql, r);
            r = MsiViewExecute(view, record);
            ok(r == (*error ? ERROR_FUNCTION_FAILED : ERROR_SUCCESS), "%s: got %u\n", queries[i].sql, r);
            if (*error) error += 8;
        }
        last = last_error(queries[i].sql);
        ok(!strcmp(last, error), "%s: got %s, expected %s\n", queries[i].sql, last, error);
        if (view) MsiCloseHandle(view);
    }
}

static DWORD WINAPI last_error_thread(void *arg)
{
    strcpy(arg, last_error(NULL));
    return 0;
}

static void test_last_error_queries(void)
{
    static const struct query queries[] =
    {
        {"", "open 2237|#||"},
        {" ", "open 2237|#|$|"},
        {"nonsense", "open 2237|#|$|"},
        {"SELECT", "open 2238|#|$|"},
        {"SELECT `K`", "open 2238|#|$|"},
        {"SELECT `K` FROM", "open 2227|#||$"},
        {"SELECT `K`, FROM `T`", "open 2227|#|FROM|$"},
        {"SELECT * FROM `T` garbage", "open 2237|#|$|"},
        {"SELECT * FROM `T` WHERE", "open 2232|#||$"},
        {"SELECT * FROM `T` WHERE `K`", "open 2236|#||$"},
        {"SELECT * FROM `T` WHERE `K` =", "open 2232|#||$"},
        {"SELECT * FROM `T` WHERE `K` = 5", "open 2232|#|5|$"},
        {"SELECT * FROM `T` WHERE `N` = 'a'", "open 2232|#|a|$"},
        {"SELECT * FROM `T` WHERE `Q` = 5", "open 2235|#|Q|$"},
        {"SELECT * FROM `T` WHERE `T`.`Q` = 5", "open 2235|#|Q|$"},
        {"SELECT * FROM `T` WHERE `X`.`K` = 'a'", "open 2228|#|X|$"},
        {"SELECT * FROM `T` WHERE `K` = 'a", "open 2232|#||$"},
        {"SELECT * FROM `T` WHERE `O` = 'a'", "open 2232|#|a|$"},
        {"SELECT * FROM `T` WHERE (`K` = 'a'", "open 2231|#|$|"},
        {"SELECT * FROM `T` ORDER BY `Q`", "open 2235|#|Q|$"},
        {"SELECT `Q`, `R` FROM `T`", "open 2235|#|Q|$"},
        {"SELECT `T`.`Q` FROM `T`", "open 2235|#|Q|$"},
        {"SELECT `X`.`K` FROM `T`", "open 2228|#|X|$"},
        {"SELECT * FROM `Missing`", "open 2228|#|Missing|$"},
        {"SELECT * FROM `T`, `Missing`", "open 2228|#|Missing|$"},
        {"SELECT * FROM `Missing`, `Missing2`", "open 2228|#|Missing|$"},
        {"SELECT * FROM `T`, `U`", ""},
        {"SELECT * FROM `T` WHERE `K` = ?", "execute 2208|#||"},
        {"INSERT INTO `Missing` (`K`) VALUES ('a')", "open 2228|#|Missing|$"},
        {"INSERT INTO `T` (`Q`) VALUES ('a')", "open 2235|#|Q|$"},
        {"INSERT INTO `T` (`K`, `N`) VALUES ('b')", "open 2239|#|$|"},
        {"INSERT INTO `T` (`K`) VALUES ('b', 'c')", "open 2239|#|$|"},
        {"INSERT INTO `T` (`K`) VALUES (NULL)", "execute 2210|#|0"},
        {"INSERT INTO `T` (`N`) VALUES (1)", "execute 2259|#||"},
        {"INSERT INTO `T` (`K`) VALUES ('')", "execute 2210|#|0"},
        {"INSERT INTO `T` (`K`) VALUES (5)", ""},
        {"INSERT INTO `T` (`K`, `N`) VALUES ('b', 'c')", ""},
        {"INSERT INTO `T` (`K`, `N`) VALUES ('b', 99999)", "execute 2210|#|1"},
        {"INSERT INTO `T` (`K`) VALUES ('a')", "execute 2259|#||"},
        {"INSERT INTO `T` (`K`, `R`) VALUES ('long', '123456789')", ""},
        {"INSERT INTO `T` (`K`, `K`) VALUES ('x', 'y')", ""},
        {"INSERT INTO `U` (`K`) VALUES ('a')", "execute 2259|#||"},
        {"INSERT INTO `T` `K` VALUES ('a')", "open 2237|#|$|"},
        {"UPDATE `Missing` SET `K` = 'a'", "open 2228|#|Missing|$"},
        {"UPDATE `T` SET `Q` = 'a'", "open 2235|#|Q|$"},
        {"UPDATE `T` SET `K` = 'z'", "execute 2259|#||"},
        {"UPDATE `T` SET `N` = 'z'", ""},
        {"UPDATE `T` SET `N` = 1 WHERE `Q` = 1", "open 2235|#|Q|$"},
        {"UPDATE `T` SET", "open 2232|#||$"},
        {"DELETE FROM `Missing`", "open 2228|#|Missing|$"},
        {"DELETE FROM `T` WHERE `Q` = 1", "open 2235|#|Q|$"},
        {"DELETE `T`", "open 2238|#|$|"},
        {"CREATE TABLE `T` (`K` CHAR(8) NOT NULL PRIMARY KEY `K`)", "open 2204|#|T|$"},
        {"CREATE TABLE `N` (`K` CHAR(8) NOT NULL)", "open 2237|#|$|"},
        {"CREATE TABLE `N` (`K` CHAR(8) NOT NULL PRIMARY KEY `Q`)", "open 2235|#|Q|$"},
        {"CREATE TABLE `N` (`K` FOO NOT NULL PRIMARY KEY `K`)", "open 2244|#|FOO|$"},
        {"CREATE TABLE `N` (`K` CHAR(8) NOT NULL, `K` SHORT PRIMARY KEY `K`)", "open 2242|#|K|$"},
        {"CREATE TABLE `N` (`K` CHAR(8) NOT NULL PRIMARY KEY `K`", "open 2237|#|$|"},
        {"CREATE TABLE `N` ()", "open 2227|#|)|$"},
        {"CREATE TABLE `N`", "open 2237|#|$|"},
        {"CREATE TABLE `_Tables` (`K` CHAR(8) NOT NULL PRIMARY KEY `K`)", "open 2204|#|_Tables|$"},
        {"ALTER TABLE `Missing` HOLD", "open 2228|#|Missing|$"},
        {"ALTER TABLE `T` ADD `K` SHORT", "open 2242|#|K|$"},
        {"ALTER TABLE `T` ADD `W` FOO", "open 2244|#|FOO|$"},
        {"ALTER TABLE `T` DROP `K`", "open 2237|#|$|"},
        {"ALTER TABLE `T` FREE", ""},
        {"DROP TABLE `Missing`", "open 2228|#|Missing|$"},
        {"DROP TABLE `T` garbage", "open 2237|#|$|"},
        {"DROP `T`", "open 2237|#|$|"},
        {"INSERT INTO `_Tables` (`Name`) VALUES ('T')", "execute 2259|#||"},
        {"SELECT * FROM `T`", ""},
    };
    static const struct query more[] =
    {
        {"SELECT FROM `T`", "open 2227|#|FROM|$"},
        {"SELECT DISTINCT", "open 2238|#|$|"},
        {"SELECT DISTINCT `K`", "open 2238|#|$|"},
        {"SELECT `K` `N` FROM `T`", "open 2237|#|$|"},
        {"SELECT `K FROM `T`", "open 2238|#|$|"},
        {"SELECT * FROM `T", "open 2227|#||$"},
        {"SELECT * FROM 'T'", "open 2227|#|T|$"},
        {"SELECT * FROM", "open 2227|#||$"},
        {"SELECT * FROM `T`,", "open 2227|#||$"},
        {"SELECT * FROM `T` ORDER", "open 2237|#|$|"},
        {"SELECT * FROM `T` ORDER BY", "open 2227|#||$"},
        {"SELECT * FROM `T` ORDER BY `K`,", "open 2227|#||$"},
        {"SELECT * FROM `T` WHERE = 'a'", "open 2232|#|=|$"},
        {"SELECT * FROM `T` WHERE `K` 'a'", "open 2236|#|a|$"},
        {"SELECT * FROM `T` WHERE `K` = FROM", "open 2232|#|FROM|$"},
        {"SELECT * FROM `T` WHERE `K` = )", "open 2232|#|)|$"},
        {"SELECT * FROM `T` WHERE `K` = 'a' AND", "open 2232|#||$"},
        {"SELECT * FROM `T` WHERE `K` = 'a' OR", "open 2232|#||$"},
        {"SELECT * FROM `T` WHERE `K` = 'a' `N` = 1", "open 2237|#|$|"},
        {"SELECT * FROM `T` WHERE `K` = 'a')", "open 2237|#|$|"},
        {"SELECT * FROM `T` WHERE (`K` = )", "open 2232|#|)|$"},
        {"SELECT * FROM `T` WHERE ()", "open 2232|#|)|$"},
        {"SELECT * FROM `T` WHERE 'a' = `K`", "open 2232|#|a|$"},
        {"SELECT * FROM `T` WHERE `K` IS", "open 2236|#|IS|$"},
        {"SELECT * FROM `T` WHERE `K` IS NOT", "open 2236|#||$"},
        {"SELECT * FROM `T` WHERE `K` IS 'a'", "open 2236|#|IS|$"},
        {"SELECT * FROM `T` WHERE `K` < 'b'", "open 2237|#|$|"},
        {"SELECT * FROM `T` WHERE `K` = `N`", "open 2237|#|$|"},
        {"SELECT * FROM `T` WHERE `N` = `K`", "open 2237|#|$|"},
        {"SELECT * FROM `T` WHERE `K` = `Q`", "open 2235|#|Q|$"},
        {"SELECT * FROM `T` WHERE `N` = -5", ""},
        {"SELECT * FROM `T` WHERE `K` = -5", "open 2232|#|-5|$"},
        {"SELECT * FROM `T` WHERE `N` = 99999", ""},
        {"SELECT `T`.`K`, `X`.`N` FROM `T`", "open 2228|#|X|$"},
        {"SELECT `K` FROM `Missing` WHERE `Q` = 1", "open 2228|#|Missing|$"},
        {"SELECT * FROM `Missing` garbage", "open 2228|#|Missing|$"},
        {"INSERT", "open 2237|#|$|"},
        {"INSERT `T`", "open 2237|#|$|"},
        {"INSERT INTO", "open 2227|#||$"},
        {"INSERT INTO `T`", "open 2237|#|$|"},
        {"INSERT INTO `T` () VALUES ()", "open 2232|#|)|$"},
        {"INSERT INTO `T` (`K`) VALUES ()", "open 2227|#|)|$"},
        {"INSERT INTO `T` (`K`)", "open 2237|#|$|"},
        {"INSERT INTO `T` (`K`,) VALUES ('q')", "open 2232|#|)|$"},
        {"INSERT INTO `T` (`K`) VALUES ('q',)", "open 2239|#|$|"},
        {"INSERT INTO `T` (`K`) VALUES ('q'", "open 2237|#|$|"},
        {"INSERT INTO `T` (`K`) VALUES ('q", "open 2227|#||$"},
        {"INSERT INTO `T` (`K`) VALUES (q)", "open 2227|#|q|$"},
        {"INSERT INTO `T` (`K`) VALUES ('q') garbage", "open 2237|#|$|"},
        {"INSERT INTO `T` (`K`) 'q'", "open 2237|#|$|"},
        {"UPDATE", "open 2227|#||$"},
        {"UPDATE `T`", "open 2237|#|$|"},
        {"UPDATE `T` SET `N`", "open 2237|#|$|"},
        {"UPDATE `T` SET `N` =", "open 2227|#|N|$"},
        {"UPDATE `T` SET `N` = 1,", "open 2232|#||$"},
        {"UPDATE `T` SET `N` = 1 WHERE", "open 2232|#||$"},
        {"UPDATE `T` SET 1", "open 2232|#|1|$"},
        {"DELETE", "open 2238|#|$|"},
        {"DELETE FROM", "open 2227|#||$"},
        {"DELETE FROM `T` WHERE", "open 2232|#||$"},
        {"DELETE FROM `T` garbage", "open 2237|#|$|"},
        {"CREATE", "open 2237|#|$|"},
        {"CREATE TABLE", "open 2227|#||$"},
        {"CREATE TABLE `N` (", "open 2227|#||$"},
        {"CREATE TABLE `N` (`K`", "open 2244|#||$"},
        {"CREATE TABLE `N` (`K`)", "open 2244|#|)|$"},
        {"CREATE TABLE `N` (`K` CHAR(", "open 2237|#|$|"},
        {"CREATE TABLE `N` (`K` CHAR(8)", "open 2237|#|$|"},
        {"CREATE TABLE `N` (`K` CHAR(x) PRIMARY KEY `K`)", "open 2237|#|$|"},
        {"CREATE TABLE `N` (`K` CHAR(8) NOT PRIMARY KEY `K`)", "open 2237|#|$|"},
        {"CREATE TABLE `N` (`K` CHAR(8), PRIMARY KEY `K`)", "open 2227|#|PRIMARY|$"},
        {"CREATE TABLE `N` (`K` CHAR(8) PRIMARY KEY)", "open 2227|#|)|$"},
        {"CREATE TABLE `N` (`K` CHAR(8) PRIMARY `K`)", "open 2237|#|$|"},
        {"CREATE TABLE `N` (`K` CHAR(8) FOO PRIMARY KEY `K`)", "open 2237|#|$|"},
        {"CREATE TABLE `T` (`K` CHAR(8) NOT NULL TEMPORARY PRIMARY KEY `K`) HOLD", "open 2204|#|T|$"},
        {"CREATE TABLE `T` (`K` CHAR(8) NOT NULL TEMPORARY PRIMARY KEY `K`)", "open 2204|#|T|$"},
        {"ALTER", "open 2237|#|$|"},
        {"ALTER TABLE", "open 2227|#||$"},
        {"ALTER TABLE `T` ADD", "open 2227|#||$"},
        {"ALTER TABLE `T` ADD `W`", "open 2244|#||$"},
        {"ALTER TABLE `T` ADD `W` SHORT garbage", "open 2237|#|$|"},
        {"DROP", "open 2237|#|$|"},
        {"DROP TABLE", "open 2227|#||$"},
        {"DROP TABLE `T", "open 2227|#||$"},
        {"CREATE TABLE `M` (`K` CHAR(8) NOT NULL, `N` SHORT NOT NULL, `L` LONG, `S` CHAR(4) NOT NULL PRIMARY KEY `K`)", ""},
        {"INSERT INTO `M` (`K`, `N`) VALUES ('a', 1)", "execute 2259|#||"},
        {"INSERT INTO `M` (`K`, `S`) VALUES ('a', 's')", "execute 2259|#||"},
        {"INSERT INTO `M` (`N`, `K`, `S`) VALUES (99999, 'a', 's')", "execute 2210|#|0"},
        {"INSERT INTO `M` (`S`, `K`, `N`) VALUES ('', 'a', 1)", "execute 2210|#|0"},
        {"INSERT INTO `M` (`K`, `N`, `S`) VALUES ('a', -32768, 's')", ""},
        {"INSERT INTO `M` (`K`, `N`, `S`) VALUES ('b', -32767, 's')", ""},
        {"INSERT INTO `M` (`K`, `N`, `S`) VALUES ('c', 32767, 's')", ""},
        {"INSERT INTO `M` (`K`, `N`, `S`) VALUES ('d', 32768, 's')", "execute 2210|#|1"},
        {"INSERT INTO `M` (`K`, `N`, `L`, `S`) VALUES ('e', 1, 99999, 5)", ""},
        {"INSERT INTO `M` (`K`, `N`, `S`) VALUES ('f', 'x', 's')", "execute 2259|#||"},
        {"UPDATE `M` SET `N` = 99999", "execute 2210|#|0"},
        {"UPDATE `M` SET `S` = ''", "execute 2210|#|0"},
        {"UPDATE `M` SET `N` = ?", "execute 2208|#||"},
        {"SELECT * FROM `M` WHERE `N` = ? AND `K` = ?", "execute 2208|#||"},
    };
    static const struct query parameters[] =
    {
        {"SELECT * FROM `T` WHERE `N` = ?", "execute 2258|#|1"},
        {"SELECT * FROM `T` WHERE `K` = ? AND `N` = ?", "execute 2208|#||"},
        {"INSERT INTO `T` (`N`) VALUES (?)", "execute 2259|#||"},
        {"SELECT * FROM `T` WHERE `K` = ?", ""},
    };
    MSIHANDLE db, db2, view, record, copy;
    unsigned int i, r;
    static const char nonsense[] = "2238|#|SELECT nonsense|";
    const char *error;
    HANDLE thread;
    char value[32], other[1024];
    DWORD size;

    while ((record = MsiGetLastErrorRecord())) MsiCloseHandle(record);

    create_error_database(&db);
    check_queries(db, 0, queries, ARRAY_SIZE(queries));
    record = MsiCreateRecord(1);
    MsiRecordSetStringA(record, 1, "text");
    check_queries(db, record, parameters, ARRAY_SIZE(parameters));
    MsiCloseHandle(record);
    r = MsiDatabaseOpenViewA(db, NULL, &view);
    check_last_error(r, ERROR_BAD_QUERY_SYNTAX, "2237|#||");
    MsiCloseHandle(db);

    create_error_database(&db);
    check_queries(db, 0, more, ARRAY_SIZE(more));

    /* a row that cannot be inserted does not stay */
    r = MsiDatabaseOpenViewA(db, "SELECT * FROM `M`", &view);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiViewExecute(view, 0);
    for (i = 0; !MsiViewFetch(view, &record); i++) MsiCloseHandle(record);
    ok(i == 4, "got %u rows\n", i);
    MsiCloseHandle(view);

    /* views */
    r = MsiDatabaseOpenViewA(db, "SELECT * FROM `T`", &view);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiViewExecute(view, 0);
    r = MsiViewFetch(view, &record);
    check_last_error(r, ERROR_SUCCESS, "");
    r = MsiViewModify(view, 99, record);
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    r = MsiViewModify(view, MSIMODIFY_INSERT, record);
    check_last_error(r, ERROR_FUNCTION_FAILED, "2259|#||");
    MsiRecordSetStringA(record, 1, "nokey");
    r = MsiViewModify(view, MSIMODIFY_UPDATE, record);
    check_last_error(r, ERROR_FUNCTION_FAILED, "2259|#||");
    MsiRecordSetStringA(record, 1, NULL);
    r = MsiViewModify(view, MSIMODIFY_INSERT, record);
    check_last_error(r, ERROR_FUNCTION_FAILED, "2210|#|0");
    MsiCloseHandle(record);

    /* what clears it */
#define set_error() MsiDatabaseOpenViewA(db, "SELECT nonsense", &copy)
    r = set_error();
    check_last_error(r, ERROR_BAD_QUERY_SYNTAX, "2238|#|SELECT nonsense|");
    set_error();
    r = MsiViewExecute(view, 0);
    check_last_error(r, ERROR_SUCCESS, "");
    set_error();
    r = MsiViewModify(view, 99, 0);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiViewModify(0, 99, 0);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiViewModify(view, MSIMODIFY_INSERT, 0);
    ok(r == ERROR_INVALID_HANDLE, "got %u\n", r);
    r = MsiViewFetch(view, &record);
    check_last_error(r, ERROR_SUCCESS, "2238|#|SELECT nonsense|");
    set_error();
    r = MsiViewModify(view, 99, record);
    check_last_error(r, ERROR_INVALID_PARAMETER, "2238|#|SELECT nonsense|");
    set_error();
    r = MsiCloseHandle(record);
    check_last_error(r, ERROR_SUCCESS, "2238|#|SELECT nonsense|");
    set_error();
    r = MsiViewClose(view);
    check_last_error(r, ERROR_SUCCESS, "");
    set_error();
    r = MsiCloseHandle(view);
    check_last_error(r, ERROR_SUCCESS, "2238|#|SELECT nonsense|");
    set_error();
    r = MsiDatabaseCommit(db);
    check_last_error(r, ERROR_SUCCESS, "");
    set_error();
    r = MsiGetSummaryInformationA(db, NULL, 0, &record);
    check_last_error(r, ERROR_SUCCESS, "");
    MsiCloseHandle(record);
    set_error();
    r = MsiOpenDatabaseA("other.msi", (const char *)MSIDBOPEN_CREATE, &db2);
    check_last_error(r, ERROR_SUCCESS, "");
    MsiCloseHandle(db2);
    DeleteFileA("other.msi");
    set_error();
    r = MsiDatabaseGetPrimaryKeysA(db, "T", &record);
    check_last_error(r, ERROR_SUCCESS, "2238|#|SELECT nonsense|");
    MsiCloseHandle(record);
    set_error();
    r = MsiDatabaseCommit(0);
    check_last_error(r, ERROR_INVALID_HANDLE, "2238|#|SELECT nonsense|");

    /* it belongs to the thread, before Windows 11 to the process. Exactly one of both threads gets it, once: last_error
     * checks that a second read returns nothing. */
    set_error();
    strcpy(other, "not run");
    thread = CreateThread(NULL, 0, last_error_thread, other, 0, NULL);
    ok(!!thread, "got error %lu\n", GetLastError());
    r = WaitForSingleObject(thread, 10000);
    ok(r == WAIT_OBJECT_0, "got %u\n", r);
    CloseHandle(thread);
    error = last_error(NULL);
    ok((!*other && !strcmp(error, nonsense)) || broken(!strcmp(other, nonsense) && !*error) /* before Windows 11 */,
       "the other thread got '%s', this one '%s'\n", other, error);
    trace("the last error belongs to the %s\n", *error ? "thread" : "process");

    /* and the record to the caller */
    set_error();
    record = MsiGetLastErrorRecord();
    set_error();
    r = MsiRecordSetStringA(record, 2, "changed");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    copy = MsiGetLastErrorRecord();
    size = sizeof(value);
    r = MsiRecordGetStringA(copy, 2, value, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!strcmp(value, "error.msi"), "got %s\n", value);
    MsiCloseHandle(copy);
    MsiCloseHandle(record);
#undef set_error

    MsiCloseHandle(db);
    DeleteFileA("error.msi");
}

static void test_last_error_files(void)
{
    static const struct
    {
        const char *name, *text, *error;
    }
    files[] =
    {
        /* Windows can crash with an empty file and one without lines */
        {"type.idt", "A\tB\r\ns72\tz9\r\nI\tA\r\nx\ty\r\n", "2216|#|type.idt|2"},
        {"number.idt", "A\tB\r\ns72\ti2\r\nI\tA\r\nx\ty\r\n", "2216|#|number.idt|4"},
        {"twice.idt", "A\tB\r\ns72\ti2\r\nJ\tA\r\nx\t1\r\nx\t2\r\n", "2216|#|twice.idt|5"},
        {"short.idt", "A\tB\r\ns72\ti2\r\nL\tA\r\nx\r\n", "2216|#|short.idt|4"},
        {"key.idt", "A\tB\r\ns72\ti2\r\nM\tQ\r\nx\t1\r\n", "2216|#|key.idt|3"},
    };
    static const char *merge[] =
    {
        "CREATE TABLE `V` (`K` CHAR(8) NOT NULL, `N` SHORT PRIMARY KEY `K`)",
        "CREATE TABLE `W` (`K` CHAR(8) NOT NULL, `N` SHORT PRIMARY KEY `K`)",
    };
    char dir[MAX_PATH], sql[128];
    const char *error;
    MSIHANDLE db, other, record;
    unsigned int i, r;

    GetCurrentDirectoryA(sizeof(dir), dir);
    create_error_database(&db);

    r = MsiOpenDatabaseA("nosuch.msi", (const char *)MSIDBOPEN_READONLY, &other);
    check_last_error(r, ERROR_OPEN_FAILED, "2203|nosuch.msi|-2147287038");
    r = MsiOpenDatabaseA("nosuch.msi", (const char *)MSIDBOPEN_TRANSACT, &other);
    check_last_error(r, ERROR_OPEN_FAILED, "2203|nosuch.msi|-2147287038");
    r = MsiOpenDatabaseA("nosuch.msi", "out.msi", &other);
    check_last_error(r, ERROR_OPEN_FAILED, "2203|nosuch.msi|-2147287038");
    r = MsiOpenDatabaseA("nosuch\\x.msi", (const char *)MSIDBOPEN_CREATE, &other);
    check_last_error(r, ERROR_CREATE_FAILED, "2203|nosuch\\x.msi|-2147287037");
    r = MsiOpenDatabaseA("", (const char *)MSIDBOPEN_READONLY, &other);
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    r = MsiOpenDatabaseA(NULL, (const char *)MSIDBOPEN_READONLY, &other);
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    r = MsiGetSummaryInformationA(0, "nosuch.msi", 0, &record);
    check_last_error(r, ERROR_INSTALL_PACKAGE_OPEN_FAILED, "2203|nosuch.msi|-2147287038");
    r = MsiDatabaseApplyTransformA(db, "nosuch.mst", 0);
    check_last_error(r, ERROR_OPEN_FAILED, "2203|nosuch.mst|-2147287038");
    write_file("garbage.mst", "garbage", 7);
    r = MsiDatabaseApplyTransformA(db, "garbage.mst", 0);
    check_last_error(r, ERROR_OPEN_FAILED, "2203|garbage.mst|-2147286960");
    r = MsiOpenDatabaseA("garbage.mst", (const char *)MSIDBOPEN_READONLY, &other);
    check_last_error(r, ERROR_OPEN_FAILED, "2203|garbage.mst|-2147286960");
    r = MsiInstallProductA("garbage.mst", NULL);
    check_last_error(r, ERROR_INSTALL_PACKAGE_INVALID, "");

    record = MsiCreateRecord(1);
    r = MsiRecordSetStreamA(record, 1, "nosuch.bin");
    check_last_error(r, ERROR_BAD_PATHNAME, "1101|nosuch.bin|2");
    r = MsiRecordSetStreamA(record, 1, "nosuch\\x.bin");
    check_last_error(r, ERROR_BAD_PATHNAME, "1101|nosuch\\x.bin|3");
    r = MsiRecordSetStreamA(record, 9, "garbage.mst");
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    r = MsiRecordSetStringA(record, 9, "x");
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    MsiCloseHandle(record);
    DeleteFileA("garbage.mst");

    r = MsiDatabaseImportA(db, "nosuch", "x.idt");
    check_last_error(r, ERROR_BAD_PATHNAME, "1314|nosuch");
    r = MsiDatabaseImportA(db, "", "x.idt");
    check_last_error(r, ERROR_BAD_PATHNAME, "2343");
    r = MsiDatabaseImportA(db, NULL, "x.idt");
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    r = MsiDatabaseImportA(db, dir, NULL);
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    r = MsiDatabaseImportA(db, dir, "x.idt");
    check_last_error(r, ERROR_FUNCTION_FAILED, "2215|#|x.idt|");
    for (i = 0; i < ARRAY_SIZE(files); i++)
    {
        write_file(files[i].name, files[i].text, strlen(files[i].text));
        r = MsiDatabaseImportA(db, dir, files[i].name);
        check_last_error(r, ERROR_FUNCTION_FAILED, files[i].error);
        DeleteFileA(files[i].name);
    }

    r = MsiDatabaseExportA(db, "Missing", dir, "x.idt");
    check_last_error(r, ERROR_FUNCTION_FAILED, "2205|#|Missing");
    DeleteFileA("x.idt");
    r = MsiDatabaseExportA(db, "T", "nosuch", "x.idt");
    check_last_error(r, ERROR_BAD_PATHNAME, "1314|nosuch");
    r = MsiDatabaseExportA(db, "T", dir, "nosuch\\x.idt");
    check_last_error(r, ERROR_FUNCTION_FAILED, "2214|#|nosuch\\x.idt|");
    r = MsiDatabaseExportA(db, NULL, dir, "x.idt");
    check_last_error(r, ERROR_INVALID_PARAMETER, "");
    r = MsiDatabaseExportA(db, "T", dir, NULL);
    check_last_error(r, ERROR_INVALID_PARAMETER, "");

    r = MsiOpenDatabaseA("other.msi", (const char *)MSIDBOPEN_CREATE, &other);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(merge); i++)
    {
        r = run_query(db, 0, merge[i]);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        r = run_query(other, 0, merge[i]);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
    }
    for (i = 0; i < 3; i++)
    {
        sprintf(sql, "INSERT INTO `V` (`K`, `N`) VALUES ('k%u', 1)", i);
        run_query(db, 0, sql);
        sprintf(sql, "INSERT INTO `V` (`K`, `N`) VALUES ('k%u', 2)", i);
        run_query(other, 0, sql);
    }
    /* the number of tables, not of rows */
    r = MsiDatabaseMergeA(db, other, NULL);
    check_last_error(r, ERROR_FUNCTION_FAILED, "2268|#|1");
    run_query(db, 0, "INSERT INTO `W` (`K`, `N`) VALUES ('a', 1)");
    run_query(other, 0, "INSERT INTO `W` (`K`, `N`) VALUES ('a', 2)");
    r = MsiDatabaseMergeA(db, other, NULL);
    check_last_error(r, ERROR_FUNCTION_FAILED, "2268|#|2");
    MsiCloseHandle(other);
    r = MsiOpenDatabaseA("other.msi", (const char *)MSIDBOPEN_CREATE, &other);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiDatabaseMergeA(db, other, NULL);
    check_last_error(r, ERROR_SUCCESS, "");
    run_query(other, 0, "CREATE TABLE `V` (`K` CHAR(8) NOT NULL, `M` SHORT PRIMARY KEY `K`)");
    r = MsiDatabaseMergeA(db, other, NULL);
    check_last_error(r, ERROR_DATATYPE_MISMATCH, "2270|#|V|2");
    MsiCloseHandle(other);

    /* a database is not a patch, MSIDBOPEN_READONLY + MSIDBOPEN_PATCHFILE */
    r = MsiDatabaseCommit(db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(db);
    r = MsiOpenDatabaseW(L"error.msi", (const WCHAR *)32, &other);
    ok(r == ERROR_OPEN_FAILED, "got %u\n", r);
    error = last_error(NULL);
    ok(!*error || broken(!strcmp(error, "2219|#||")) /* before Windows 11 */, "got %s\n", error);
    trace("a database that is opened as a patch leaves %s\n", *error ? error : "no error");
    DeleteFileA("other.msi");
    DeleteFileA("error.msi");
}

/* from dlls/msi/tests/package.c */
static MSIHANDLE create_states_package(void)
{
    static const char *tables[] =
    {
        "CREATE TABLE `Property` (`Property` CHAR(72) NOT NULL, `Value` CHAR(255) PRIMARY KEY `Property`)",
        "CREATE TABLE `Directory` (`Directory` CHAR(72) NOT NULL, `Directory_Parent` CHAR(72), `DefaultDir` CHAR(255) NOT NULL PRIMARY KEY `Directory`)",
        "CREATE TABLE `Component` (`Component` CHAR(72) NOT NULL, `ComponentId` CHAR(38), `Directory_` CHAR(72) NOT NULL, `Attributes` SHORT NOT NULL, `Condition` CHAR(255), `KeyPath` CHAR(72) PRIMARY KEY `Component`)",
        "CREATE TABLE `Feature` (`Feature` CHAR(38) NOT NULL, `Feature_Parent` CHAR(38), `Title` CHAR(64), `Description` CHAR(255), `Display` SHORT, `Level` SHORT NOT NULL, `Directory_` CHAR(72), `Attributes` SHORT NOT NULL PRIMARY KEY `Feature`)",
        "CREATE TABLE `FeatureComponents` (`Feature_` CHAR(38) NOT NULL, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Feature_`, `Component_`)",
        "CREATE TABLE `File` (`File` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `FileName` CHAR(255) NOT NULL, `FileSize` LONG NOT NULL, `Version` CHAR(72), `Language` CHAR(20), `Attributes` SHORT, `Sequence` SHORT NOT NULL PRIMARY KEY `File`)",
        "CREATE TABLE `Media` (`DiskId` SHORT NOT NULL, `LastSequence` LONG NOT NULL, `DiskPrompt` CHAR(64), `Cabinet` CHAR(255), `VolumeLabel` CHAR(32), `Source` CHAR(72) PRIMARY KEY `DiskId`)",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductCode', '{6B1F0C30-4A53-4D0B-8E6C-3F2A9D7B5E20}')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductName', 'valid states')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductVersion', '1.0.0')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductLanguage', '1033')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('Manufacturer', 'Wine')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('INSTALLLEVEL', '3')",
        "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('TARGETDIR', '', 'SourceDir')",
        "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('ProgramFilesFolder', 'TARGETDIR', '.')",
        "INSERT INTO `Media` (`DiskId`, `LastSequence`) VALUES (1, 99)",
    };
    MSIHANDLE db, view, info;
    UINT i, r;

    DeleteFileA("states.msi");
    r = MsiOpenDatabaseA("states.msi", (const char *)MSIDBOPEN_CREATE, &db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(tables); i++)
    {
        r = MsiDatabaseOpenViewA(db, tables[i], &view);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        r = MsiViewExecute(view, 0);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        MsiCloseHandle(view);
    }
    r = MsiGetSummaryInformationA(db, NULL, 10, &info);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiSummaryInfoSetPropertyA(info, PID_TITLE, VT_LPSTR, 0, NULL, "Installation Database");
    MsiSummaryInfoSetPropertyA(info, PID_TEMPLATE, VT_LPSTR, 0, NULL, ";1033");
    MsiSummaryInfoSetPropertyA(info, PID_REVNUMBER, VT_LPSTR, 0, NULL, "{6B1F0C31-4A53-4D0B-8E6C-3F2A9D7B5E21}");
    MsiSummaryInfoSetPropertyA(info, PID_PAGECOUNT, VT_I4, 100, NULL, NULL);
    MsiSummaryInfoSetPropertyA(info, PID_WORDCOUNT, VT_I4, 0, NULL, NULL);
    r = MsiSummaryInfoPersist(info);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(info);
    return db;
}

static void test_MsiGetFeatureValidStates(void)
{
#define A (1 << INSTALLSTATE_ADVERTISED)
#define N (1 << INSTALLSTATE_ABSENT)
#define L (1 << INSTALLSTATE_LOCAL)
#define S (1 << INSTALLSTATE_SOURCE)
    static const struct
    {
        const char *name, *parent;
        int attributes, component; /* attributes of its component, -1 without one */
        DWORD open, costed;        /* states after CostInitialize and after CostFinalize */
    }
    features[] =
    {
        {"plocal", "", 0, 0, A|N|L, A|N|L},
        {"psource", "", 0, 1, A|N|S, A|N|S},
        {"pboth", "", 0, 2, A|N|L|S, A|N|L|S},
        {"pempty", "", 0, -1, A|N|L|S, A|N|L|S},
        {"noadvertise", "", msidbFeatureAttributesDisallowAdvertise, 2, A|N|L|S, N|L|S},
        {"noabsent", "", msidbFeatureAttributesUIDisallowAbsent, 2, A|N|L|S, A|L|S},
        {"favorsource", "", msidbFeatureAttributesFavorSource, 0, A|N|L, A|N|L},
        {"favoradvertise", "", msidbFeatureAttributesFavorAdvertise, 0, A|N|L, A|N|L},
        {"local_local", "plocal", msidbFeatureAttributesFollowParent, 0, A|N|L, A|N|L},
        {"local_source", "plocal", msidbFeatureAttributesFollowParent, 1, A|N|S, A|N|S},
        {"local_both", "plocal", msidbFeatureAttributesFollowParent, 2, A|N|L|S, A|N|L},
        {"local_free", "plocal", 0, 2, A|N|L|S, A|N|L|S},
        {"source_both", "psource", msidbFeatureAttributesFollowParent, 2, A|N|L|S, N|S},
        {"source_local", "psource", msidbFeatureAttributesFollowParent, 0, A|N|L, A|N|L},
        {"both_both", "pboth", msidbFeatureAttributesFollowParent, 2, A|N|L|S, A|N|L},
    };
    char sql[512], path[MAX_PATH + 16];
    MSIHANDLE db, view, package;
    DWORD states;
    UINT i, j, r;

    db = create_states_package();
    for (i = 0; i < ARRAY_SIZE(features); i++)
    {
        for (j = 0; j < (features[i].component < 0 ? 1 : 4); j++)
        {
            if (j == 0) sprintf(sql, "INSERT INTO `Feature` (`Feature`, `Feature_Parent`, `Display`, `Level`, `Attributes`) VALUES ('%s', '%s', %u, 1, %d)",
                                features[i].name, features[i].parent, i + 1, features[i].attributes);
            if (j == 1) sprintf(sql, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('c%s', '{6B1F0C32-4A53-4D0B-8E6C-3F2A9D7B5E%02X}', 'ProgramFilesFolder', %d, 'f%s')",
                                features[i].name, i, features[i].component, features[i].name);
            if (j == 2) sprintf(sql, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('f%s', 'c%s', 'states%u.txt', 5, 8192, %u)",
                                features[i].name, features[i].name, i, i + 1);
            if (j == 3) sprintf(sql, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('%s', 'c%s')",
                                features[i].name, features[i].name);
            r = MsiDatabaseOpenViewA(db, sql, &view);
            ok(r == ERROR_SUCCESS, "%s: got %u\n", sql, r);
            r = MsiViewExecute(view, 0);
            ok(r == ERROR_SUCCESS, "%s: got %u\n", sql, r);
            MsiCloseHandle(view);
        }
    }
    r = MsiDatabaseCommit(db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiGetFeatureValidStatesA(db, "plocal", &states);
    ok(r == ERROR_INVALID_HANDLE, "got %u\n", r);
    MsiCloseHandle(db);

    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    GetCurrentDirectoryA(MAX_PATH, path);
    strcat(path, "\\states.msi");
    r = MsiOpenPackageA(path, &package);
    if (r == ERROR_INSTALL_PACKAGE_REJECTED)
    {
        skip("Not enough rights to perform tests\n");
        DeleteFileA("states.msi");
        return;
    }
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    states = 0xdead;
    r = MsiGetFeatureValidStatesA(package, "plocal", &states);
    ok(r == ERROR_INVALID_HANDLE_STATE, "got %u\n", r);
    ok(states == 0xdead, "got %#lx\n", states);
    r = MsiGetFeatureValidStatesA(0, "plocal", &states);
    ok(r == ERROR_INVALID_HANDLE, "got %u\n", r);

    r = MsiDoActionA(package, "CostInitialize");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(features); i++)
    {
        states = 0xdead;
        r = MsiGetFeatureValidStatesA(package, features[i].name, &states);
        ok(r == ERROR_SUCCESS, "%s: got %u\n", features[i].name, r);
        ok(states == features[i].open, "%s: got %#lx, expected %#lx\n", features[i].name, states, features[i].open);
    }
    r = MsiGetFeatureValidStatesA(package, "nosuch", &states);
    ok(r == ERROR_UNKNOWN_FEATURE, "got %u\n", r);
    r = MsiGetFeatureValidStatesA(package, "", &states);
    ok(r == ERROR_UNKNOWN_FEATURE, "got %u\n", r);
    r = MsiGetFeatureValidStatesA(package, NULL, &states);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);

    r = MsiDoActionA(package, "FileCost");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiDoActionA(package, "CostFinalize");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(features); i++)
    {
        states = 0xdead;
        r = MsiGetFeatureValidStatesA(package, features[i].name, &states);
        ok(r == ERROR_SUCCESS, "%s: got %u\n", features[i].name, r);
        ok(states == features[i].costed, "%s: got %#lx, expected %#lx\n", features[i].name, states, features[i].costed);
    }

    /* the parent decides where the feature can run */
    r = MsiSetFeatureStateA(package, "pboth", INSTALLSTATE_SOURCE);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiGetFeatureValidStatesA(package, "both_both", &states);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(states == (N|S), "got %#lx\n", states);
    r = MsiSetFeatureStateA(package, "pboth", INSTALLSTATE_ABSENT);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiGetFeatureValidStatesA(package, "both_both", &states);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(states == (A|N|L|S), "got %#lx\n", states);
    r = MsiSetFeatureStateA(package, "plocal", INSTALLSTATE_ABSENT);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiGetFeatureValidStatesA(package, "local_both", &states);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(states == (A|N|L), "got %#lx\n", states);

    MsiCloseHandle(package);
    DeleteFileA("states.msi");
#undef A
#undef N
#undef L
#undef S
}

static void test_MsiVerifyDiskSpace(void)
{
    UINT (WINAPI *pMsiVerifyDiskSpace)(MSIHANDLE);
    static const char *actions[] = {"CostInitialize", "FileCost", "CostFinalize"};
    MSIHANDLE db, package;
    char path[MAX_PATH + 16];
    UINT i, r;

    if (!(pMsiVerifyDiskSpace = (void *)GetProcAddress(GetModuleHandleA("msi.dll"), "MsiVerifyDiskSpace")))
    {
        win_skip("MsiVerifyDiskSpace is not available\n");
        return;
    }

    r = pMsiVerifyDiskSpace(0);
    ok(r == ERROR_INVALID_HANDLE, "got %u\n", r);

    db = create_states_package();
    r = MsiDatabaseCommit(db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(db);

    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    GetCurrentDirectoryA(MAX_PATH, path);
    strcat(path, "\\states.msi");
    r = MsiOpenPackageA(path, &package);
    if (r == ERROR_INSTALL_PACKAGE_REJECTED)
    {
        skip("Not enough rights to perform tests\n");
        DeleteFileA("states.msi");
        return;
    }
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    r = pMsiVerifyDiskSpace(package);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(actions); i++)
    {
        r = MsiDoActionA(package, actions[i]);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
    }
    r = pMsiVerifyDiskSpace(package);
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    MsiCloseHandle(package);
    DeleteFileA("states.msi");
}

struct cost_feature
{
    const char *name, *parent;
    int files, size, attributes; /* attributes of its component */
    int local, existing;         /* what it costs, what its files take now */
};

static MSIHANDLE create_cost_package(const struct cost_feature *features, unsigned int count)
{
    unsigned int i, r, sequence = 1;
    char sql[512];
    MSIHANDLE db;
    int j;

    db = create_states_package();
    r = run_query(db, 0, "INSERT INTO `Property` (`Property`, `Value`) VALUES ('PRIMARYFOLDER', 'TARGETDIR')");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < count; i++)
    {
        const struct cost_feature *feature = &features[i];

        sprintf(sql, "INSERT INTO `Feature` (`Feature`, `Feature_Parent`, `Display`, `Level`, `Attributes`) VALUES ('%s', '%s', %u, 1, 0)",
                feature->name, feature->parent, i + 1);
        r = run_query(db, 0, sql);
        ok(r == ERROR_SUCCESS, "%s: got %u\n", sql, r);
        sprintf(sql, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('c_%s', '{6B1F0C33-4A53-4D0B-8E6C-3F2A9D7B5E%02X}', 'TARGETDIR', %d, '%s0')",
                feature->name, i, feature->attributes, feature->name);
        r = run_query(db, 0, sql);
        ok(r == ERROR_SUCCESS, "%s: got %u\n", sql, r);
        sprintf(sql, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('%s', 'c_%s')", feature->name, feature->name);
        r = run_query(db, 0, sql);
        ok(r == ERROR_SUCCESS, "%s: got %u\n", sql, r);
        for (j = 0; j < feature->files; j++)
        {
            sprintf(sql, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('%s%d', 'c_%s', '%s%d', %d, 8192, %u)",
                    feature->name, j, feature->name, feature->name, j, feature->size, sequence++);
            r = run_query(db, 0, sql);
            ok(r == ERROR_SUCCESS, "%s: got %u\n", sql, r);
        }
    }
    return db;
}

static MSIHANDLE open_cost_package(MSIHANDLE db, const char *folder)
{
    static const char *actions[] = {"CostInitialize", "FileCost", "CostFinalize"};
    char path[MAX_PATH + 16], target[MAX_PATH + 16];
    MSIHANDLE package = 0;
    unsigned int i, r;

    r = MsiDatabaseCommit(db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(db);

    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    GetCurrentDirectoryA(MAX_PATH, path);
    sprintf(target, "%s\\%s", path, folder);
    strcat(path, "\\states.msi");
    r = MsiOpenPackageA(path, &package);
    if (r == ERROR_INSTALL_PACKAGE_REJECTED)
    {
        skip("Not enough rights to perform tests\n");
        return 0;
    }
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSetPropertyA(package, "TARGETDIR", target);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(actions); i++)
    {
        r = MsiDoActionA(package, actions[i]);
        ok(r == ERROR_SUCCESS, "%s: got %u\n", actions[i], r);
    }
    return package;
}

static void write_zeros(const char *name, DWORD size)
{
    HANDLE file = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);

    ok(file != INVALID_HANDLE_VALUE, "cannot create %s\n", name);
    SetFilePointer(file, size, NULL, FILE_BEGIN);
    SetEndOfFile(file);
    CloseHandle(file);
}

static void test_file_costs(void)
{
    static const struct cost_feature features[] =
    {
        {"zero", "", 1, 0, 0, 0, 0},
        {"one", "", 1, 1, 0, 8, 0},
        {"block", "", 1, 4096, 0, 8, 0},
        {"more", "", 1, 4097, 0, 16, 0},
        {"three", "", 3, 100, 0, 24, 0},
        {"source", "", 1, 5000, 1, 16, 0},
        {"big", "", 2, 0x7fffffff, 0, 8388608, 0},
        {"same", "", 1, 5000, 0, 0, 16},
        {"grow", "", 1, 50000, 0, 88, 16},
        {"shrink", "", 1, 100, 0, -96, 104},
        {"child", "three", 1, 5000, 0, 16, 0},
        {"grandchild", "child", 1, 1, 0, 8, 0},
    };
    static const struct
    {
        const char *name;
        MSICOSTTREE tree;
        int cost;
    }
    trees[] =
    {
        {"three", MSICOSTTREE_SELFONLY, 24}, {"three", MSICOSTTREE_CHILDREN, 48}, {"three", MSICOSTTREE_PARENTS, 24},
        {"child", MSICOSTTREE_SELFONLY, 16}, {"child", MSICOSTTREE_CHILDREN, 24}, {"child", MSICOSTTREE_PARENTS, 40},
        {"grandchild", MSICOSTTREE_CHILDREN, 8}, {"grandchild", MSICOSTTREE_PARENTS, 48},
    };
    static const INSTALLSTATE valid[] =
    {
        INSTALLSTATE_LOCAL, INSTALLSTATE_ABSENT, INSTALLSTATE_SOURCE, INSTALLSTATE_DEFAULT, INSTALLSTATE_UNKNOWN,
    };
    static const INSTALLSTATE invalid[] = {INSTALLSTATE_ADVERTISED, INSTALLSTATE_BROKEN, INSTALLSTATE_INVALIDARG, 6};
    static const struct cost_feature huge = {"huge", "", 513, 2147000000, 0, -2143773616, 0};
    ULARGE_INTEGER space;
    char component[32], drive[8], dir[MAX_PATH];
    INSTALLSTATE state;
    int cost, temp, expect;
    unsigned int i, j, r;
    MSIHANDLE package;
    DWORD size;

    GetCurrentDirectoryA(sizeof(dir), dir);
    CreateDirectoryA("costs", NULL);
    write_zeros("costs\\same0", 5000);
    write_zeros("costs\\grow0", 5000);
    write_zeros("costs\\shrink0", 50000);
    if (!(package = open_cost_package(create_cost_package(features, ARRAY_SIZE(features)), "costs"))) goto done;
    r = MsiDoActionA(package, "InstallValidate");
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    for (i = 0; i < ARRAY_SIZE(features); i++)
    {
        sprintf(component, "c_%s", features[i].name);
        for (j = 0; j < ARRAY_SIZE(valid); j++)
        {
            /* the default is what is requested for the component */
            state = valid[j];
            if (state == INSTALLSTATE_DEFAULT) state = features[i].attributes ? INSTALLSTATE_SOURCE : INSTALLSTATE_LOCAL;

            if (state == INSTALLSTATE_LOCAL) expect = features[i].local;
            else if (state == INSTALLSTATE_ABSENT) expect = -features[i].existing;
            else expect = 0;

            cost = temp = 0xdead;
            size = sizeof(drive);
            r = MsiEnumComponentCostsA(package, component, 0, valid[j], drive, &size, &cost, &temp);
            ok(r == ERROR_SUCCESS, "%s, %d: got %u\n", component, valid[j], r);
            ok(size == 2 && drive[0] == dir[0] && drive[1] == ':', "%s, %d: got %s\n", component, valid[j], drive);
            ok(cost == expect, "%s, %d: got %d, expected %d\n", component, valid[j], cost, expect);
            expect = state == INSTALLSTATE_LOCAL || state == INSTALLSTATE_ABSENT ? features[i].existing : 0;
            ok(temp == expect, "%s, %d: got %d, expected %d\n", component, valid[j], temp, expect);
            size = sizeof(drive);
            r = MsiEnumComponentCostsA(package, component, 1, valid[j], drive, &size, &cost, &temp);
            ok(r == ERROR_NO_MORE_ITEMS, "%s, %d: got %u\n", component, valid[j], r);

            if (valid[j] == INSTALLSTATE_LOCAL) expect = features[i].local;
            else if (valid[j] == INSTALLSTATE_ABSENT) expect = -features[i].existing;
            else expect = 0;
            cost = 0xdead;
            r = MsiGetFeatureCostA(package, features[i].name, MSICOSTTREE_SELFONLY, valid[j], &cost);
            ok(r == ERROR_SUCCESS, "%s, %d: got %u\n", features[i].name, valid[j], r);
            ok(cost == expect, "%s, %d: got %d, expected %d\n", features[i].name, valid[j], cost, expect);
        }
    }
    for (i = 0; i < ARRAY_SIZE(invalid); i++)
    {
        size = sizeof(drive);
        r = MsiEnumComponentCostsA(package, "c_one", 0, invalid[i], drive, &size, &cost, &temp);
        ok(r == ERROR_INVALID_PARAMETER, "%d: got %u\n", invalid[i], r);
        r = MsiGetFeatureCostA(package, "one", MSICOSTTREE_SELFONLY, invalid[i], &cost);
        ok(r == ERROR_INVALID_PARAMETER, "%d: got %u\n", invalid[i], r);
    }
    for (i = 0; i < ARRAY_SIZE(trees); i++)
    {
        cost = 0xdead;
        r = MsiGetFeatureCostA(package, trees[i].name, trees[i].tree, INSTALLSTATE_LOCAL, &cost);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        ok(cost == trees[i].cost, "%u: got %d, expected %d\n", i, cost, trees[i].cost);
    }
    r = MsiGetFeatureCostA(package, "one", 5, INSTALLSTATE_LOCAL, &cost);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);

    /* it is not the cost of the state that was asked for */
    r = MsiSetFeatureStateA(package, "three", INSTALLSTATE_ABSENT);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiGetFeatureCostA(package, "three", MSICOSTTREE_SELFONLY, INSTALLSTATE_LOCAL, &cost);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(cost == 24, "got %d\n", cost);
    MsiCloseHandle(package);

    /* more than an int can hold */
    if (!(package = open_cost_package(create_cost_package(&huge, 1), "costs"))) goto done;
    size = sizeof(drive);
    r = MsiEnumComponentCostsA(package, "c_huge", 0, INSTALLSTATE_LOCAL, drive, &size, &cost, &temp);
    ok(r == ERROR_SUCCESS || broken(r == ERROR_FUNCTION_NOT_CALLED), "got %u\n", r);
    if (r == ERROR_SUCCESS) ok(cost == huge.local, "got %d\n", cost);
    GetDiskFreeSpaceExA(NULL, &space, NULL, NULL);
    r = MsiDoActionA(package, "InstallValidate");
    if (space.QuadPart < 1000000000000)
        ok(r == ERROR_INSTALL_FAILURE || broken(r == ERROR_SUCCESS) /* misses it */, "got %u\n", r);
    size = sizeof(drive);
    r = MsiEnumComponentCostsA(package, "c_huge", 0, INSTALLSTATE_LOCAL, drive, &size, &cost, &temp);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(cost == huge.local, "got %d\n", cost);
    r = MsiGetFeatureCostA(package, "huge", MSICOSTTREE_SELFONLY, INSTALLSTATE_LOCAL, &cost);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(cost == huge.local, "got %d\n", cost);
    MsiCloseHandle(package);

done:
    DeleteFileA("states.msi");
    DeleteFileA("costs\\same0");
    DeleteFileA("costs\\grow0");
    DeleteFileA("costs\\shrink0");
    RemoveDirectoryA("costs");
}

static unsigned int disk_messages;
static int disk_reply;

static INT CALLBACK disk_handler(void *context, UINT type, MSIHANDLE record)
{
    char value[64], drive[8];
    DWORD size;
    UINT r;

    if ((type & 0xff000000) != INSTALLMESSAGE_OUTOFDISKSPACE) return 0;

    disk_messages++;
    ok(type == (INSTALLMESSAGE_OUTOFDISKSPACE | MB_RETRYCANCEL), "got %#x\n", type);
    ok(MsiRecordGetFieldCount(record) == 4, "got %u\n", MsiRecordGetFieldCount(record));
    ok(MsiRecordGetInteger(record, 1) == 1601, "got %d\n", MsiRecordGetInteger(record, 1));
    size = sizeof(drive);
    r = MsiRecordGetStringA(record, 2, drive, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(drive[1] == ':' && !drive[2], "got %s\n", drive);
    size = sizeof(value);
    r = MsiRecordGetStringA(record, 3, value, &size);
    ok(r == ERROR_SUCCESS && *value, "got %u, %s\n", r, value);
    size = sizeof(value);
    r = MsiRecordGetStringA(record, 4, value, &size);
    ok(r == ERROR_SUCCESS && *value, "got %u, %s\n", r, value);
    return disk_messages < 3 ? disk_reply : IDCANCEL;
}

static void check_disk_space_(unsigned int line, MSIHANDLE package, BOOL full)
{
    UINT (WINAPI *pMsiVerifyDiskSpace)(MSIHANDLE) = (void *)GetProcAddress(GetModuleHandleA("msi.dll"), "MsiVerifyDiskSpace");
    static const char *names[] = {"OutOfDiskSpace", "OutOfNoRbDiskSpace"};
    char value[16];
    unsigned int i, r;
    DWORD size;

    r = pMsiVerifyDiskSpace(package);
    ok_(__FILE__, line)(r == (full ? ERROR_DISK_FULL : ERROR_SUCCESS), "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(names); i++)
    {
        size = sizeof(value);
        r = MsiGetPropertyA(package, names[i], value, &size);
        ok_(__FILE__, line)(r == ERROR_SUCCESS, "got %u\n", r);
        ok_(__FILE__, line)(!strcmp(value, full ? "1" : "0"), "%s: got %s\n", names[i], value);
    }
}
#define check_disk_space(a, b) check_disk_space_(__LINE__, a, b)

static void test_out_of_disk_space(void)
{
    static const struct { int reply; UINT ret, messages; } replies[] =
    {
        {0, ERROR_INSTALL_FAILURE, 1}, {IDOK, ERROR_INSTALL_FAILURE, 1}, {IDCANCEL, ERROR_INSTALL_USEREXIT, 1},
        {IDABORT, ERROR_INSTALL_USEREXIT, 1}, {IDRETRY, ERROR_INSTALL_USEREXIT, 3},
    };
    struct cost_feature features[] =
    {
        {"huge", "", 0, 2147000000, 0},
        {"small", "", 1, 5, 0},
    };
    static const char *volume[] = {"PrimaryVolumeSpaceRequired", "PrimaryVolumeSpaceAvailable", "PrimaryVolumeSpaceRemaining"};
    char dir[MAX_PATH], path[MAX_PATH + 16], value[16], numbers[ARRAY_SIZE(volume)][24];
    INSTALLUI_HANDLER_RECORD old;
    ULONGLONG available;
    MSIHANDLE db, package;
    ULARGE_INTEGER space;
    unsigned int i, r;
    DWORD size;

    if (!GetProcAddress(GetModuleHandleA("msi.dll"), "MsiVerifyDiskSpace"))
    {
        win_skip("MsiVerifyDiskSpace is not available\n");
        return;
    }
    GetCurrentDirectoryA(sizeof(dir), dir);
    GetDiskFreeSpaceExA(NULL, &space, NULL, NULL);
    if (space.QuadPart > 800000000000)
    {
        skip("the disk has too much space\n");
        return;
    }
    features[0].files = space.QuadPart / features[0].size + 5;

    db = create_cost_package(features, ARRAY_SIZE(features));
    r = run_query(db, 0, "CREATE TABLE `InstallExecuteSequence` (`Action` CHAR(72) NOT NULL, `Condition` CHAR(255), `Sequence` SHORT PRIMARY KEY `Action`)");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    run_query(db, 0, "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('CostInitialize', 800)");
    run_query(db, 0, "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('FileCost', 900)");
    run_query(db, 0, "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('CostFinalize', 1000)");
    run_query(db, 0, "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('InstallValidate', 1400)");
    if (!(package = open_cost_package(db, "space")))
    {
        DeleteFileA("states.msi");
        return;
    }

    /* the space is looked at by InstallValidate */
    check_disk_space(package, FALSE);
    r = MsiDoActionA(package, "InstallValidate");
    ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
    check_disk_space(package, TRUE);
    size = sizeof(value);
    r = MsiGetPropertyA(package, "CostingComplete", value, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!strcmp(value, "1"), "got %s\n", value);
    size = sizeof(value);
    r = MsiGetPropertyA(package, "PrimaryVolumePath", value, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(value[0] == dir[0] && !strcmp(value + 1, ":"), "got %s\n", value);
    for (i = 0; i < ARRAY_SIZE(volume); i++)
    {
        size = sizeof(numbers[i]);
        r = MsiGetPropertyA(package, volume[i], numbers[i], &size);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
    }
    ok(atoi(numbers[0]) / 4193360 >= features[0].files, "got %s for %d files\n", numbers[0], features[0].files);
    available = _strtoui64(numbers[1], NULL, 10);
    ok(available > space.QuadPart / 512 - 2000000 && available < space.QuadPart / 512 + 2000000, "got %s\n", numbers[1]);
    /* what is missing is not negative */
    sprintf(path, "%I64u", available - atoi(numbers[0]));
    ok(!strcmp(numbers[2], path), "got %s, expected %s\n", numbers[2], path);

    /* and from then on when something changes */
    r = MsiSetFeatureStateA(package, "huge", INSTALLSTATE_ABSENT);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_disk_space(package, FALSE);
    r = MsiDoActionA(package, "InstallValidate");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_disk_space(package, FALSE);
    r = MsiSetFeatureStateA(package, "huge", INSTALLSTATE_LOCAL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    sprintf(path, "%s\\space\\sub", dir);
    r = MsiSetTargetPathA(package, "TARGETDIR", path);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_disk_space(package, TRUE);
    r = MsiDoActionA(package, "InstallValidate");
    ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
    MsiCloseHandle(package);

    if (!is_process_elevated()) skip("process is limited\n");
    else
    {
        r = MsiSetExternalUIRecord(disk_handler, INSTALLLOGMODE_OUTOFDISKSPACE, NULL, &old);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        sprintf(path, "TARGETDIR=\"%s\\space\"", dir);
        for (i = 0; i < ARRAY_SIZE(replies); i++)
        {
            disk_reply = replies[i].reply;
            disk_messages = 0;
            r = MsiInstallProductA("states.msi", path);
            ok(r == replies[i].ret, "%d: got %u\n", disk_reply, r);
            ok(disk_messages == replies[i].messages, "%d: got %u messages\n", disk_reply, disk_messages);
        }
        MsiSetExternalUIRecord(old, 0, NULL, NULL);
    }

    DeleteFileA("states.msi");
    RemoveDirectoryA("space\\sub");
    RemoveDirectoryA("space");
}

/* from dlls/msi/tests/msi.c */
#define USE_MACHINE  "{6B1F0C40-4A53-4D0B-8E6C-3F2A9D7B5E30}"
#define USE_USER     "{6B1F0C41-4A53-4D0B-8E6C-3F2A9D7B5E31}"
#define USE_UNKNOWN  "{6B1F0C42-4A53-4D0B-8E6C-3F2A9D7B5E32}"
#define USE_SHARED   "{6B1F0C43-4A53-4D0B-8E6C-3F2A9D7B5E33}"
#define USE_OWN      "{6B1F0C44-4A53-4D0B-8E6C-3F2A9D7B5E34}"
#define USE_THIRD   "{6B1F0C48-4A53-4D0B-8E6C-3F2A9D7B5E38}"
#define USE_EXTRA   "{6B1F0C49-4A53-4D0B-8E6C-3F2A9D7B5E39}"

/* a product with the feature "main" that is installed and "absent" that is not */
static void create_use_package(const char *file, const char *product, const char *package, BOOL machine)
{
    static const char *common[] =
    {
        "CREATE TABLE `Property` (`Property` CHAR(72) NOT NULL, `Value` CHAR(255) PRIMARY KEY `Property`)",
        "CREATE TABLE `Directory` (`Directory` CHAR(72) NOT NULL, `Directory_Parent` CHAR(72), `DefaultDir` CHAR(255) NOT NULL PRIMARY KEY `Directory`)",
        "CREATE TABLE `Component` (`Component` CHAR(72) NOT NULL, `ComponentId` CHAR(38), `Directory_` CHAR(72) NOT NULL, `Attributes` SHORT NOT NULL, `Condition` CHAR(255), `KeyPath` CHAR(72) PRIMARY KEY `Component`)",
        "CREATE TABLE `Feature` (`Feature` CHAR(38) NOT NULL, `Feature_Parent` CHAR(38), `Title` CHAR(64), `Description` CHAR(255), `Display` SHORT, `Level` SHORT NOT NULL, `Directory_` CHAR(72), `Attributes` SHORT NOT NULL PRIMARY KEY `Feature`)",
        "CREATE TABLE `FeatureComponents` (`Feature_` CHAR(38) NOT NULL, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Feature_`, `Component_`)",
        "CREATE TABLE `File` (`File` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `FileName` CHAR(255) NOT NULL, `FileSize` LONG NOT NULL, `Version` CHAR(72), `Language` CHAR(20), `Attributes` SHORT, `Sequence` SHORT NOT NULL PRIMARY KEY `File`)",
        "CREATE TABLE `Media` (`DiskId` SHORT NOT NULL, `LastSequence` LONG NOT NULL, `DiskPrompt` CHAR(64), `Cabinet` CHAR(255), `VolumeLabel` CHAR(32), `Source` CHAR(72) PRIMARY KEY `DiskId`)",
        "CREATE TABLE `InstallExecuteSequence` (`Action` CHAR(72) NOT NULL, `Condition` CHAR(255), `Sequence` SHORT PRIMARY KEY `Action`)",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductName', 'product use')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductVersion', '1.0.0')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductLanguage', '1033')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('Manufacturer', 'Wine')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('INSTALLLEVEL', '3')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('MSIFASTINSTALL', '7')",
        "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('TARGETDIR', '', 'SourceDir')",
        "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('ProgramFilesFolder', 'TARGETDIR', '.')",
        "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('APP', 'ProgramFilesFolder', 'msiuse')",
        "INSERT INTO `Media` (`DiskId`, `LastSequence`) VALUES (1, 9)",
        "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('shared', '" USE_SHARED "', 'APP', 0, 'shared.txt')",
        "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('shared.txt', 'shared', 'shared.txt', 5, 8192, 1)",
        "INSERT INTO `Feature` (`Feature`, `Display`, `Level`, `Attributes`) VALUES ('main', 1, 1, 0)",
        "INSERT INTO `Feature` (`Feature`, `Display`, `Level`, `Attributes`) VALUES ('absent', 2, 100, 0)",
        "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('main', 'shared')",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('CostInitialize', 800)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('FileCost', 900)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('CostFinalize', 1000)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('InstallValidate', 1400)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('InstallInitialize', 1500)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('ProcessComponents', 1600)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('UnpublishFeatures', 1800)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('RemoveFiles', 3500)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('InstallFiles', 4000)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('RegisterProduct', 6100)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('PublishFeatures', 6300)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('PublishProduct', 6400)",
        "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('InstallFinalize', 6600)",
    };
    static const char *machine_only[] =
    {
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ALLUSERS', '1')",
        "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('own', '" USE_OWN "', 'APP', 0, 'own.txt')",
        "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('own.txt', 'own', 'own.txt', 5, 8192, 2)",
        "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('main', 'own')",
    };
    UINT i, r, count = ARRAY_SIZE(common) + 1 + (machine ? ARRAY_SIZE(machine_only) : 0);
    MSIHANDLE db, view, info;
    char sql[256];

    DeleteFileA(file);
    r = MsiOpenDatabaseA(file, (const char *)MSIDBOPEN_CREATE, &db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    sprintf(sql, "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductCode', '%s')", product);
    for (i = 0; i < count; i++)
    {
        r = MsiDatabaseOpenViewA(db, i < ARRAY_SIZE(common) ? common[i] : i == ARRAY_SIZE(common) ? sql :
                                 machine_only[i - ARRAY_SIZE(common) - 1], &view);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        r = MsiViewExecute(view, 0);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        MsiCloseHandle(view);
    }
    r = MsiGetSummaryInformationA(db, NULL, 10, &info);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiSummaryInfoSetPropertyA(info, PID_TITLE, VT_LPSTR, 0, NULL, "Installation Database");
    MsiSummaryInfoSetPropertyA(info, PID_TEMPLATE, VT_LPSTR, 0, NULL, ";1033");
    MsiSummaryInfoSetPropertyA(info, PID_REVNUMBER, VT_LPSTR, 0, NULL, package);
    MsiSummaryInfoSetPropertyA(info, PID_PAGECOUNT, VT_I4, 100, NULL, NULL);
    MsiSummaryInfoSetPropertyA(info, PID_WORDCOUNT, VT_I4, 0, NULL, NULL);
    r = MsiSummaryInfoPersist(info);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(info);
    r = MsiDatabaseCommit(db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(db);
}

static void check_use_clients(void)
{
    UINT (WINAPI *pMsiEnumClientsExA)(const char *, const char *, DWORD, DWORD, char *, MSIINSTALLCONTEXT *, char *, DWORD *);
    UINT (WINAPI *pMsiEnumClientsExW)(const WCHAR *, const WCHAR *, DWORD, DWORD, WCHAR *, MSIINSTALLCONTEXT *, WCHAR *, DWORD *);
    static const WCHAR sharedW[] = {'{','6','B','1','F','0','C','4','3','-','4','A','5','3','-','4','D','0','B','-','8','E','6','C','-',
                                    '3','F','2','A','9','D','7','B','5','E','3','3','}',0};
    static const struct
    {
        const char *component, *sid;
        DWORD context;
    }
    errors[] =
    {
        {NULL, NULL, 7},
        {"", NULL, 7},
        {"garbage", NULL, 7},
        {USE_SHARED, NULL, 8},
        {USE_SHARED, "", 7},
        {USE_SHARED, "garbage", 7},
        {USE_SHARED, "S-1-5-18", MSIINSTALLCONTEXT_MACHINE},
        {USE_SHARED, "S-1-1-0", MSIINSTALLCONTEXT_MACHINE},
    };
    HMODULE msi = GetModuleHandleA("msi.dll");
    MSIINSTALLCONTEXT context;
    char product[39], sid[256];
    WCHAR productW[39], sidW[256];
    DWORD i, size, len;
    UINT r;

    r = MsiEnumClientsA(USE_UNKNOWN, 0, product);
    ok(r == ERROR_UNKNOWN_COMPONENT, "got %u\n", r);

    /* the clients of the user come before those of the machine */
    r = MsiEnumClientsA(USE_SHARED, 0, product);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!strcmp(product, USE_USER), "got %s\n", product);
    r = MsiEnumClientsA(USE_SHARED, 1, product);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!strcmp(product, USE_MACHINE), "got %s\n", product);
    r = MsiEnumClientsA(USE_SHARED, 2, product);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);

    pMsiEnumClientsExA = (void *)GetProcAddress(msi, "MsiEnumClientsExA");
    pMsiEnumClientsExW = (void *)GetProcAddress(msi, "MsiEnumClientsExW");
    if (!pMsiEnumClientsExA)
    {
        win_skip("MsiEnumClientsExA is not available\n");
        return;
    }

    for (i = 0; i < ARRAY_SIZE(errors); i++)
    {
        size = sizeof(sid);
        r = pMsiEnumClientsExA(errors[i].component, errors[i].sid, errors[i].context, 0, product, &context, sid, &size);
        ok(r == ERROR_INVALID_PARAMETER, "%lu: got %u\n", i, r);
    }

    /* Windows remembers the last enumeration, and fails once when another one follows before its end */
    for (i = 0; i < 3; i++)
    {
        r = pMsiEnumClientsExA(USE_UNKNOWN, NULL, MSIINSTALLCONTEXT_ALL, 0, product, NULL, NULL, NULL);
        if (r == ERROR_NO_MORE_ITEMS) break;
    }
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);

    for (i = 0; i < 2; i++)
    {
        winetest_push_context("%lu", i);
        size = sizeof(sid);
        context = 0xdead;
        r = pMsiEnumClientsExA(USE_SHARED, i ? "S-1-1-0" : NULL, MSIINSTALLCONTEXT_ALL, 0, product, &context, sid, &size);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        ok(!strcmp(product, USE_USER), "got %s\n", product);
        ok(context == MSIINSTALLCONTEXT_USERUNMANAGED, "got %d\n", context);
        ok(!strncmp(sid, "S-1-", 4), "got %s\n", sid);
        ok(size == strlen(sid), "got %lu\n", size);
        size = sizeof(sid);
        r = pMsiEnumClientsExA(USE_SHARED, i ? "S-1-1-0" : NULL, MSIINSTALLCONTEXT_ALL, 1, product, &context, sid, &size);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        ok(!strcmp(product, USE_MACHINE), "got %s\n", product);
        ok(context == MSIINSTALLCONTEXT_MACHINE, "got %d\n", context);
        ok(!sid[0], "got a sid\n");
        ok(!size, "got %lu\n", size);
        r = pMsiEnumClientsExA(USE_SHARED, i ? "S-1-1-0" : NULL, MSIINSTALLCONTEXT_ALL, 2, product, &context, NULL, NULL);
        ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
        winetest_pop_context();
    }

    r = pMsiEnumClientsExA(USE_UNKNOWN, NULL, MSIINSTALLCONTEXT_ALL, 0, product, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    r = pMsiEnumClientsExA(USE_SHARED, NULL, 0, 0, product, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_USERMANAGED, 0, product, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);

    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_MACHINE, 0, product, NULL, NULL, NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!strcmp(product, USE_MACHINE), "got %s\n", product);
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_MACHINE, 1, product, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);

    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_ALL, 0, NULL, NULL, NULL, NULL);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_ALL, 0, product, &context, sid, NULL);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);

    /* the size of the sid */
    size = sizeof(sid);
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, product, NULL, sid, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    len = strlen(sid);
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 1, product, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    size = 5;
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, product, NULL, sid, &size);
    ok(r == ERROR_MORE_DATA, "got %u\n", r);
    ok(size == 5, "got %lu\n", size);
    size = len + 1;
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, product, NULL, sid, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(size == len, "got %lu\n", size);
    r = pMsiEnumClientsExA(USE_SHARED, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 1, product, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    size = len;
    r = pMsiEnumClientsExW(sharedW, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, productW, NULL, sidW, &size);
    ok(r == ERROR_MORE_DATA, "got %u\n", r);
    ok(size == len, "got %lu\n", size);
    size = 0;
    r = pMsiEnumClientsExW(sharedW, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, productW, NULL, NULL, &size);
    ok(r == ERROR_MORE_DATA, "got %u\n", r);
    ok(size == len, "got %lu\n", size);
    size = len + 1;
    r = pMsiEnumClientsExW(sharedW, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, productW, NULL, sidW, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(size == len, "got %lu\n", size);
}

static void check_use_elevated(void)
{
    BOOL elevated;
    UINT r;

    elevated = 0xdead;
    r = MsiIsProductElevatedA(USE_MACHINE, &elevated);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(elevated == TRUE, "got %d\n", elevated);
    elevated = 0xdead;
    r = MsiIsProductElevatedA(USE_USER, &elevated);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(elevated == FALSE, "got %d\n", elevated);
    elevated = 0xdead;
    r = MsiIsProductElevatedA(USE_UNKNOWN, &elevated);
    ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
    ok(elevated == FALSE, "got %d\n", elevated);
    elevated = 0xdead;
    r = MsiIsProductElevatedA("garbage", &elevated);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiIsProductElevatedA(NULL, &elevated);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    ok(elevated == 0xdead, "got %d\n", elevated);
    r = MsiIsProductElevatedA(USE_MACHINE, NULL);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
}

static WORD use_date(void)
{
    WORD date, time;
    FILETIME now, local;

    GetSystemTimeAsFileTime(&now);
    FileTimeToLocalFileTime(&now, &local);
    FileTimeToDosDateTime(&local, &date, &time);
    return date;
}

static void check_use_count(unsigned int line, DWORD expect)
{
    DWORD count = 0xdead;
    UINT r;

    r = MsiGetFeatureUsageA(USE_MACHINE, "main", &count, NULL);
    ok(r == ERROR_SUCCESS, "line %u: got %u\n", line, r);
    ok(count == expect, "line %u: got %lu, expected %lu\n", line, count, expect);
}

static void check_use_usage(void)
{
    WORD date, before;
    INSTALLSTATE state;
    DWORD count;
    UINT r;

    count = 0xdead;
    date = 0xbeef;
    r = MsiGetFeatureUsageA(USE_MACHINE, "main", &count, &date);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!count, "got %lu\n", count);
    ok(!date, "got %#x\n", date);
    count = 0xdead;
    date = 0xbeef;
    r = MsiGetFeatureUsageA(USE_MACHINE, "nosuch", &count, &date);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!count, "got %lu\n", count);
    ok(!date, "got %#x\n", date);
    r = MsiGetFeatureUsageA(USE_MACHINE, NULL, &count, &date);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiGetFeatureUsageA(USE_UNKNOWN, "main", &count, &date);
    ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
    r = MsiGetFeatureUsageA("garbage", "main", &count, &date);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiGetFeatureUsageA(NULL, "main", &count, &date);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiGetFeatureUsageA(USE_MACHINE, "main", NULL, NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    /* asking for the state is not a use */
    state = MsiQueryFeatureStateA(USE_MACHINE, "main");
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    check_use_count(__LINE__, 0);

    before = use_date();
    state = MsiUseFeatureA(USE_MACHINE, "main");
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    r = MsiGetFeatureUsageA(USE_MACHINE, "main", &count, &date);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(count == 1, "got %lu\n", count);
    ok(date == before || date == use_date(), "got %#x, expected %#x\n", date, before);

    state = MsiUseFeatureExA(USE_MACHINE, "main", INSTALLMODE_NODETECTION, 0);
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    check_use_count(__LINE__, 2);
    state = MsiUseFeatureExA(USE_MACHINE, "main", INSTALLMODE_EXISTING, 0);
    ok(state == INSTALLSTATE_INVALIDARG, "got %d\n", state);
    state = MsiUseFeatureExA(USE_MACHINE, "main", REINSTALLMODE_FILEMISSING, 0);
    ok(state == INSTALLSTATE_INVALIDARG, "got %d\n", state);
    state = MsiUseFeatureA(USE_MACHINE, "absent");
    ok(state == INSTALLSTATE_ABSENT, "got %d\n", state);
    state = MsiUseFeatureA(USE_MACHINE, "nosuch");
    ok(state == INSTALLSTATE_UNKNOWN, "got %d\n", state);
    check_use_count(__LINE__, 2);
    r = MsiGetFeatureUsageA(USE_MACHINE, "absent", &count, NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!count, "got %lu\n", count);

    /* the products are counted separately */
    r = MsiGetFeatureUsageA(USE_USER, "main", &count, NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!count, "got %lu\n", count);
    state = MsiUseFeatureA(USE_USER, "main");
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    r = MsiGetFeatureUsageA(USE_USER, "main", &count, NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(count == 1, "got %lu\n", count);
    check_use_count(__LINE__, 2);
}

static void check_use_broken(void)
{
    char path[MAX_PATH], saved[MAX_PATH + 4];
    INSTALLSTATE state;
    DWORD size;
    BOOL ret;

    size = sizeof(path);
    state = MsiGetComponentPathA(USE_MACHINE, USE_OWN, path, &size);
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    sprintf(saved, "%s.sav", path);
    ret = MoveFileA(path, saved);
    ok(ret, "got error %lu\n", GetLastError());

    state = MsiQueryFeatureStateA(USE_MACHINE, "main");
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    state = MsiUseFeatureA(USE_MACHINE, "main");
    ok(state == INSTALLSTATE_BROKEN, "got %d\n", state);
    check_use_count(__LINE__, 2);
    state = MsiUseFeatureExA(USE_MACHINE, "main", INSTALLMODE_NODETECTION, 0);
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    check_use_count(__LINE__, 3);

    ret = MoveFileA(saved, path);
    ok(ret, "got error %lu\n", GetLastError());
}

static void check_use_provide(void)
{
    static const struct
    {
        const char *product, *feature, *component;
        DWORD mode;
        UINT ret;
    }
    tests[] =
    {
        {USE_MACHINE, "main", USE_OWN, INSTALLMODE_NODETECTION, ERROR_SUCCESS},
        {USE_MACHINE, "main", USE_OWN, INSTALLMODE_EXISTING, ERROR_SUCCESS},
        {USE_MACHINE, "main", USE_OWN, INSTALLMODE_NOSOURCERESOLUTION, ERROR_SUCCESS},
        {USE_MACHINE, "main", USE_OWN, INSTALLMODE_DEFAULT, ERROR_SUCCESS},
        {USE_MACHINE, "main", USE_OWN, REINSTALLMODE_FILEMISSING, ERROR_SUCCESS},
        {USE_MACHINE, "main", USE_OWN, INSTALLMODE_NODETECTION_ANY, ERROR_INVALID_PARAMETER},
        {USE_MACHINE, "main", USE_OWN, 0x10000, ERROR_INVALID_PARAMETER},
        {USE_MACHINE, "main", USE_UNKNOWN, INSTALLMODE_DEFAULT, ERROR_INSTALL_FAILURE},
        {USE_MACHINE, "main", USE_UNKNOWN, INSTALLMODE_EXISTING, ERROR_INSTALL_FAILURE},
        {USE_MACHINE, "nosuch", USE_OWN, INSTALLMODE_DEFAULT, ERROR_UNKNOWN_FEATURE},
        {USE_MACHINE, "nosuch", USE_OWN, INSTALLMODE_EXISTING, ERROR_UNKNOWN_FEATURE},
        {USE_MACHINE, "absent", USE_OWN, INSTALLMODE_EXISTING, ERROR_FILE_NOT_FOUND},
        {USE_UNKNOWN, "main", USE_OWN, INSTALLMODE_DEFAULT, ERROR_UNKNOWN_PRODUCT},
        {USE_UNKNOWN, "main", USE_OWN, INSTALLMODE_EXISTING, ERROR_UNKNOWN_PRODUCT},
        {"garbage", "main", USE_OWN, INSTALLMODE_EXISTING, ERROR_INVALID_PARAMETER},
        {USE_MACHINE, NULL, USE_OWN, INSTALLMODE_EXISTING, ERROR_INVALID_PARAMETER},
        {USE_MACHINE, "main", NULL, INSTALLMODE_EXISTING, ERROR_INVALID_PARAMETER},
        /* its component is also the one of the other product */
        {USE_USER, "main", USE_SHARED, INSTALLMODE_DEFAULT, ERROR_SUCCESS},
    };
    char path[MAX_PATH], file[MAX_PATH];
    DWORD i, size, uses = 3;
    INSTALLSTATE state;
    BOOL ret;
    UINT r;

    size = sizeof(file);
    state = MsiGetComponentPathA(USE_MACHINE, USE_OWN, file, &size);
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
    check_use_count(__LINE__, uses);

    for (i = 0; i < ARRAY_SIZE(tests); i++)
    {
        winetest_push_context("%lu", i);
        path[0] = 0;
        size = sizeof(path);
        r = MsiProvideComponentA(tests[i].product, tests[i].feature, tests[i].component, tests[i].mode, path, &size);
        ok(r == tests[i].ret, "got %u, expected %u\n", r, tests[i].ret);
        if (!tests[i].ret) ok(path[0], "got no path\n");
        if (!tests[i].ret && !strcmp(tests[i].product, USE_MACHINE)) uses++;
        check_use_count(__LINE__, uses);
        winetest_pop_context();
    }

    size = 3;
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_OWN, INSTALLMODE_DEFAULT, path, &size);
    ok(r == ERROR_MORE_DATA, "got %u\n", r);
    ok(size == strlen(file), "got %lu\n", size);
    check_use_count(__LINE__, uses);

    /* a file is missing */
    ret = DeleteFileA(file);
    ok(ret, "got error %lu\n", GetLastError());
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_OWN, INSTALLMODE_NODETECTION, path, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(!strcmp(path, file), "got %s\n", path);
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_OWN, INSTALLMODE_EXISTING, path, &size);
    ok(r == ERROR_FILE_NOT_FOUND, "got %u\n", r);
    /* the whole feature is checked */
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_SHARED, INSTALLMODE_EXISTING, path, &size);
    ok(r == ERROR_FILE_NOT_FOUND, "got %u\n", r);
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_OWN, INSTALLMODE_NOSOURCERESOLUTION, path, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(GetFileAttributesA(file) == INVALID_FILE_ATTRIBUTES, "file exists\n");
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_SHARED, INSTALLMODE_DEFAULT, path, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(GetFileAttributesA(file) != INVALID_FILE_ATTRIBUTES, "file is missing\n");

    ret = DeleteFileA(file);
    ok(ret, "got error %lu\n", GetLastError());
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_OWN, REINSTALLMODE_FILEMISSING, path, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(GetFileAttributesA(file) != INVALID_FILE_ATTRIBUTES, "file is missing\n");

    /* the source is missing too */
    ret = DeleteFileA(file);
    ok(ret, "got error %lu\n", GetLastError());
    ret = MoveFileA("msiuse", "msiuse2");
    ok(ret, "got error %lu\n", GetLastError());
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_OWN, INSTALLMODE_DEFAULT, path, &size);
    ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
    ret = MoveFileA("msiuse2", "msiuse");
    ok(ret, "got error %lu\n", GetLastError());
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "main", USE_OWN, INSTALLMODE_DEFAULT, path, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    ok(GetFileAttributesA(file) != INVALID_FILE_ATTRIBUTES, "file is missing\n");

    /* a feature that is not installed */
    state = MsiQueryFeatureStateA(USE_MACHINE, "absent");
    ok(state == INSTALLSTATE_ABSENT, "got %d\n", state);
    size = sizeof(path);
    r = MsiProvideComponentA(USE_MACHINE, "absent", USE_OWN, INSTALLMODE_DEFAULT, path, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    state = MsiQueryFeatureStateA(USE_MACHINE, "absent");
    ok(state == INSTALLSTATE_LOCAL, "got %d\n", state);
}

#define NET (MSICODE_PRODUCT | MSISOURCETYPE_NETWORK)
#define URL (MSICODE_PRODUCT | MSISOURCETYPE_URL)

static void check_source_list(unsigned int line, DWORD type, const char *expect)
{
    char list[512] = "", source[MAX_PATH];
    DWORD i, size;
    UINT r;

    for (i = 0; i < 20; i++)
    {
        size = sizeof(source);
        r = MsiSourceListEnumSourcesA(USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, type, i, source, &size);
        if (r) break;
        sprintf(list + strlen(list), "%s|", source);
    }
    ok(r == ERROR_NO_MORE_ITEMS, "line %u: got %u\n", line, r);
    ok(!strcmp(list, expect), "line %u: got %s, expected %s\n", line, list, expect);
}

static void check_last_used(unsigned int line, const char *expect)
{
    char value[MAX_PATH] = "";
    DWORD type, size = sizeof(value);
    HKEY key;
    LONG res;

    res = RegOpenKeyA(HKEY_CURRENT_USER, "Software\\Microsoft\\Installer\\Products\\14C0F1B635A4B0D4E8C6F3A2D9B7E513\\SourceList", &key);
    ok(!res, "line %u: got %ld\n", line, res);
    res = RegQueryValueExA(key, "LastUsedSource", NULL, &type, (BYTE *)value, &size);
    if (res) strcpy(value, "none");
    else ok(type == REG_EXPAND_SZ, "line %u: got type %lu\n", line, type);
    ok(!strcmp(value, expect), "line %u: got %s, expected %s\n", line, value, expect);
    RegCloseKey(key);
}

static UINT add_source(DWORD type, const char *source, DWORD index)
{
    return MsiSourceListAddSourceExA(USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, type, source, index);
}

static UINT clear_source(DWORD type, const char *source)
{
    return MsiSourceListClearSourceA(USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, type, source);
}

/* the source that was used last follows the list, whatever its spelling is */
static void check_use_last_source(DWORD type, BOOL separator)
{
    static const struct
    {
        int action; /* 0: used, -1: removed, else: moved to this place */
        const char *name;
        BOOL other; /* the separator is the other way */
        int index;
        const char *last;
    }
    steps[] =
    {
        {0, "two", FALSE, 2, "two"}, {4, "two", FALSE, 4, "two"}, {1, "two", FALSE, 1, "two"},
        {3, "TWO", TRUE, 3, "two"}, {1, "three", FALSE, 3, "two"}, {-1, "one", FALSE, 2, "two"},
        {0, "two", TRUE, 2, "two"}, {1, "two", FALSE, 1, "two"}, {0, "TWO", FALSE, 1, "TWO"},
        {1, "four", FALSE, 2, "TWO"}, {-1, "two", TRUE, 0, NULL}, {0, "new", FALSE, 3, "new"},
        {-1, "four", FALSE, 2, "new"},
    };
    static const char *names[] = {"one", "two", "three", "four"};
    const char *format = type == URL ? "http://%s.invalid%s" : "C:\\%s%s", *end = type == URL ? "/" : "\\";
    BOOL last_separator = separator;
    char source[64], expect[64];
    unsigned int i, r;

    r = MsiSourceListClearAllExA(USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, type);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(names); i++)
    {
        sprintf(source, format, names[i], "");
        r = add_source(type, source, 0);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
    }
    for (i = 0; i < ARRAY_SIZE(steps); i++)
    {
        winetest_push_context("%lu, %d, %u", type, separator, i);
        sprintf(source, format, steps[i].name, separator != steps[i].other ? end : "");
        if (!steps[i].action)
        {
            r = MsiSourceListSetInfoA(USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, type,
                                      INSTALLPROPERTY_LASTUSEDSOURCEA, source);
            last_separator = separator != steps[i].other;
        }
        else if (steps[i].action < 0) r = clear_source(type, source);
        else r = add_source(type, source, steps[i].action);
        ok(r == ERROR_SUCCESS, "got %u\n", r);

        if (!steps[i].last) strcpy(expect, "none");
        else
        {
            sprintf(expect, "%c;%d;", type == URL ? 'u' : 'n', steps[i].index);
            sprintf(expect + strlen(expect), format, steps[i].last, last_separator ? end : "");
        }
        check_last_used(__LINE__, expect);
        winetest_pop_context();
    }
    r = MsiSourceListClearAllExA(USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, type);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
}

static void check_use_sources(void)
{
    UINT (WINAPI *pMsiSourceListClearMediaDiskA)(const char *, const char *, MSIINSTALLCONTEXT, DWORD, DWORD);
    UINT (WINAPI *pMsiSourceListForceResolutionExA)(const char *, const char *, MSIINSTALLCONTEXT, DWORD);
    static const MSIINSTALLCONTEXT user = MSIINSTALLCONTEXT_USERUNMANAGED;
    static const struct
    {
        const char *product, *sid;
        DWORD context, options;
        const char *source;
        UINT ret;
    }
    errors[] =
    {
        {USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, MSISOURCETYPE_MEDIA, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET | URL, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, NULL, ERROR_INVALID_PARAMETER},
        {USE_USER, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "", ERROR_INVALID_PARAMETER},
        {USE_USER, NULL, MSIINSTALLCONTEXT_MACHINE, NET, "C:\\one", ERROR_UNKNOWN_PRODUCT},
        {USE_USER, "S-1-5-32-544", MSIINSTALLCONTEXT_MACHINE, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_USER, "S-1-5-18", MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_USER, "S-1-1-0", MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_USER, NULL, 0, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_USER, NULL, 7, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {USE_UNKNOWN, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_UNKNOWN_PRODUCT},
        {"garbage", NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {NULL, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
    };
    HMODULE msi = GetModuleHandleA("msi.dll");
    char name[256], label[32], prompt[32];
    DWORD i, size, size2, disk;
    UINT r;

    pMsiSourceListClearMediaDiskA = (void *)GetProcAddress(msi, "MsiSourceListClearMediaDiskA");
    pMsiSourceListForceResolutionExA = (void *)GetProcAddress(msi, "MsiSourceListForceResolutionExA");

    for (i = 0; i < ARRAY_SIZE(errors); i++)
    {
        winetest_push_context("%lu", i);
        r = MsiSourceListClearSourceA(errors[i].product, errors[i].sid, errors[i].context, errors[i].options, errors[i].source);
        ok(r == errors[i].ret, "got %u, expected %u\n", r, errors[i].ret);
        /* without a source MsiSourceListClearAllEx has nothing to complain about */
        if (errors[i].source && errors[i].source[0] && errors[i].options != MSISOURCETYPE_MEDIA)
        {
            r = MsiSourceListClearAllExA(errors[i].product, errors[i].sid, errors[i].context, errors[i].options);
            ok(r == errors[i].ret, "got %u, expected %u\n", r, errors[i].ret);
        }
        winetest_pop_context();
    }

    /* what the installation put there */
    r = MsiSourceListClearAllExA(USE_USER, NULL, user, NET);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "");
    check_last_used(__LINE__, "none");
    r = MsiSourceListClearAllExA(USE_USER, NULL, user, MSISOURCETYPE_MEDIA);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSourceListEnumMediaDisksA(USE_USER, NULL, user, MSICODE_PRODUCT, 0, NULL, NULL, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);

    r = clear_source(NET, "C:\\one");
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    /* the order of more than two sources */
    r = add_source(NET, "C:\\one", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(NET, "C:\\two", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(NET, "C:\\three\\", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(NET, "C:\\four", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(URL, "http://one.invalid", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(URL, "http://two.invalid", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\one\\|C:\\two\\|C:\\three\\|C:\\four\\|");
    r = add_source(NET, "C:\\new", 3);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\one\\|C:\\two\\|C:\\new\\|C:\\three\\|C:\\four\\|");

    /* a source that is in the list already */
    r = add_source(NET, "C:\\TWO", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\one\\|C:\\two\\|C:\\new\\|C:\\three\\|C:\\four\\|");
    r = MsiSourceListSetInfoA(USE_USER, NULL, user, NET, INSTALLPROPERTY_LASTUSEDSOURCEA, "C:\\two");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(NET, "C:\\two\\", 4);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\one\\|C:\\new\\|C:\\three\\|C:\\two\\|C:\\four\\|");
    r = add_source(NET, "C:\\two", 1);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\two\\|C:\\one\\|C:\\new\\|C:\\three\\|C:\\four\\|");

    /* clear one */
    r = clear_source(NET, "C:\\nosuch");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = clear_source(NET, "C:\\NEW\\");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\two\\|C:\\one\\|C:\\three\\|C:\\four\\|");
    r = MsiSourceListSetInfoA(USE_USER, NULL, user, NET, INSTALLPROPERTY_LASTUSEDSOURCEA, "C:\\three\\");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_last_used(__LINE__, "n;3;C:\\three\\");
    r = clear_source(NET, "C:\\one");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\two\\|C:\\three\\|C:\\four\\|");
    r = clear_source(NET, "C:\\Three");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\two\\|C:\\four\\|");
    check_last_used(__LINE__, "none");
    check_source_list(__LINE__, URL, "http://one.invalid/|http://two.invalid/|");

    /* the source that was used last */
    r = MsiSourceListSetInfoA(USE_USER, NULL, user, URL, INSTALLPROPERTY_LASTUSEDSOURCEA, "http://one.invalid/");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_last_used(__LINE__, "u;1;http://one.invalid/");
    r = MsiSourceListForceResolutionA(USE_USER, NULL, 1);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiSourceListForceResolutionA("garbage", NULL, 0);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiSourceListForceResolutionA(USE_UNKNOWN, NULL, 0);
    ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
    r = MsiSourceListForceResolutionA(USE_USER, "nosuchuser", 0);
    ok(r == ERROR_BAD_USERNAME, "got %u\n", r);
    check_last_used(__LINE__, "u;1;http://one.invalid/");
    size = sizeof(name);
    GetUserNameA(name, &size);
    r = MsiSourceListForceResolutionA(USE_USER, name, 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_last_used(__LINE__, "none");

    if (pMsiSourceListForceResolutionExA)
    {
        r = MsiSourceListSetInfoA(USE_USER, NULL, user, NET, INSTALLPROPERTY_LASTUSEDSOURCEA, "C:\\two\\");
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        check_last_used(__LINE__, "n;1;C:\\two\\");
        r = pMsiSourceListForceResolutionExA(USE_USER, NULL, MSIINSTALLCONTEXT_MACHINE, MSICODE_PRODUCT);
        ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
        r = pMsiSourceListForceResolutionExA(USE_USER, NULL, user, MSICODE_PRODUCT);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        check_last_used(__LINE__, "none");
    }
    else win_skip("MsiSourceListForceResolutionExA is not available\n");

    /* disks */
    r = MsiSourceListAddMediaDiskA(USE_USER, NULL, user, MSICODE_PRODUCT, 1, "one", "prompt one");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSourceListAddMediaDiskA(USE_USER, NULL, user, MSICODE_PRODUCT, 7, "seven", "prompt seven");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    if (pMsiSourceListClearMediaDiskA)
    {
        r = pMsiSourceListClearMediaDiskA(USE_USER, NULL, user, MSICODE_PRODUCT | MSISOURCETYPE_NETWORK, 7);
        ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
        r = pMsiSourceListClearMediaDiskA(USE_UNKNOWN, NULL, user, MSICODE_PRODUCT, 7);
        ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
        for (i = 0; i < 2; i++)
        {
            r = pMsiSourceListClearMediaDiskA(USE_USER, NULL, user, MSICODE_PRODUCT, 7);
            ok(r == ERROR_SUCCESS, "got %u\n", r);
        }
        size = sizeof(label);
        size2 = sizeof(prompt);
        r = MsiSourceListEnumMediaDisksA(USE_USER, NULL, user, MSICODE_PRODUCT, 0, &disk, label, &size, prompt, &size2);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        ok(disk == 1, "got %lu\n", disk);
        ok(!strcmp(label, "one"), "got %s\n", label);
        size = sizeof(label);
        size2 = sizeof(prompt);
        r = MsiSourceListEnumMediaDisksA(USE_USER, NULL, user, MSICODE_PRODUCT, 1, &disk, label, &size, prompt, &size2);
        ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    }
    else win_skip("MsiSourceListClearMediaDiskA is not available\n");

    for (i = 0; i < 2; i++)
    {
        check_use_last_source(NET, i);
        check_use_last_source(URL, i);
    }
    r = add_source(NET, "C:\\two", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(NET, "C:\\four", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(URL, "http://one.invalid", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(URL, "http://two.invalid", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    /* clear all of one kind */
    r = MsiSourceListSetInfoA(USE_USER, NULL, user, URL, INSTALLPROPERTY_LASTUSEDSOURCEA, "http://one.invalid/");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSourceListClearAllA(USE_USER, name, 1);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiSourceListClearAllA(USE_USER, NULL, 0);
    ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\two\\|C:\\four\\|");
    r = MsiSourceListClearAllA(USE_USER, name, 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "");
    check_source_list(__LINE__, URL, "http://one.invalid/|http://two.invalid/|");
    check_last_used(__LINE__, "u;1;http://one.invalid/");
    r = MsiSourceListClearAllExA(USE_USER, NULL, user, URL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, URL, "");
    check_last_used(__LINE__, "none");
    r = MsiSourceListClearAllExA(USE_USER, NULL, user, MSISOURCETYPE_MEDIA);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSourceListEnumMediaDisksA(USE_USER, NULL, user, MSICODE_PRODUCT, 0, NULL, NULL, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    r = MsiSourceListClearAllExA(USE_USER, NULL, user, NET);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(NET, "C:\\again", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\again\\|");

    LocalFree(NULL);
}
#undef NET
#undef URL

static void check_use_configured(unsigned int line, INSTALLUILEVEL level, INSTALLSTATE expect)
{
    INSTALLUILEVEL old = MsiSetInternalUI(level, NULL);
    INSTALLSTATE state;
    char name[32];
    DWORD size;
    UINT r;

    ok(old == level, "line %u: got level %d\n", line, old);
    state = MsiQueryProductStateA(USE_THIRD);
    ok(state == INSTALLSTATE_DEFAULT, "line %u: got %d\n", line, state);
    state = MsiQueryFeatureStateA(USE_THIRD, "main");
    ok(state == INSTALLSTATE_LOCAL, "line %u: got %d\n", line, state);
    state = MsiQueryFeatureStateA(USE_THIRD, "absent");
    ok(state == expect, "line %u: got %d, expected %d\n", line, state, expect);
    size = sizeof(name);
    r = MsiGetProductInfoA(USE_THIRD, "InstalledProductName", name, &size);
    ok(r == ERROR_SUCCESS, "line %u: got %u\n", line, r);
}

/* the level of the user interface belongs to the caller, and a failed change leaves the product as it was */
static void check_use_configure(void)
{
    static const INSTALLUILEVEL levels[] =
    {
        INSTALLUILEVEL_NONE, INSTALLUILEVEL_BASIC | INSTALLUILEVEL_PROGRESSONLY, INSTALLUILEVEL_NONE | INSTALLUILEVEL_SOURCERESONLY,
    };
    static const char *extra[] =
    {
        "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('extra', '" USE_EXTRA "', 'APP', 0, 'extra.txt')",
        "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('extra.txt', 'extra', 'extra.txt', 5, 8192, 3)",
        "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('absent', 'extra')",
    };
    char path[MAX_PATH];
    MSIHANDLE db, view;
    unsigned int i, r;
    DWORD size;
    BOOL ret;

    create_use_package("msiuse3.msi", USE_THIRD, "{6B1F0C47-4A53-4D0B-8E6C-3F2A9D7B5E37}", TRUE);
    r = MsiOpenDatabaseA("msiuse3.msi", (const char *)MSIDBOPEN_TRANSACT, &db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(extra); i++)
    {
        r = MsiDatabaseOpenViewA(db, extra[i], &view);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        r = MsiViewExecute(view, 0);
        ok(r == ERROR_SUCCESS, "%u: got %u\n", i, r);
        MsiCloseHandle(view);
    }
    r = MsiDatabaseCommit(db);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    MsiCloseHandle(db);
    ret = CopyFileA("msiuse\\own.txt", "msiuse\\extra.txt", FALSE);
    ok(ret, "got error %lu\n", GetLastError());

    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    r = MsiInstallProductA("msiuse3.msi", NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    for (i = 0; i < ARRAY_SIZE(levels); i++)
    {
        winetest_push_context("level %#x", levels[i]);
        MsiSetInternalUI(levels[i], NULL);
        check_use_configured(__LINE__, levels[i], INSTALLSTATE_ABSENT);
        r = MsiConfigureFeatureA(USE_THIRD, "absent", INSTALLSTATE_LOCAL);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        check_use_configured(__LINE__, levels[i], INSTALLSTATE_LOCAL);
        r = MsiConfigureFeatureA(USE_THIRD, "absent", INSTALLSTATE_ABSENT);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        check_use_configured(__LINE__, levels[i], INSTALLSTATE_ABSENT);
        r = MsiConfigureFeatureA(USE_THIRD, "nosuch", INSTALLSTATE_LOCAL);
        ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
        check_use_configured(__LINE__, levels[i], INSTALLSTATE_ABSENT);

        ret = MoveFileA("msiuse", "msiuse_moved");
        ok(ret, "got error %lu\n", GetLastError());
        r = MsiConfigureFeatureA(USE_THIRD, "absent", INSTALLSTATE_LOCAL);
        ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
        check_use_configured(__LINE__, levels[i], INSTALLSTATE_ABSENT);
        size = sizeof(path);
        r = MsiProvideComponentA(USE_THIRD, "absent", USE_EXTRA, INSTALLMODE_DEFAULT, path, &size);
        ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
        check_use_configured(__LINE__, levels[i], INSTALLSTATE_ABSENT);
        r = MsiInstallProductA("msiuse3.msi", "ADDLOCAL=absent");
        ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
        check_use_configured(__LINE__, levels[i], INSTALLSTATE_ABSENT);
        ret = MoveFileA("msiuse_moved", "msiuse");
        ok(ret, "got error %lu\n", GetLastError());
        winetest_pop_context();
    }

    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    r = MsiInstallProductA("msiuse3.msi", "REMOVE=ALL");
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    /* nothing is left of a product that was not there */
    ret = MoveFileA("msiuse", "msiuse_moved");
    ok(ret, "got error %lu\n", GetLastError());
    r = MsiInstallProductA("msiuse3.msi", "ADDLOCAL=absent");
    ok(r == ERROR_INSTALL_FAILURE, "got %u\n", r);
    ok(MsiQueryProductStateA(USE_THIRD) == INSTALLSTATE_UNKNOWN, "got %d\n", MsiQueryProductStateA(USE_THIRD));
    ret = MoveFileA("msiuse_moved", "msiuse");
    ok(ret, "got error %lu\n", GetLastError());

    DeleteFileA("msiuse\\extra.txt");
    DeleteFileA("msiuse3.msi");
}

static void test_product_use(void)
{
    static const char *files[] = {"msiuse\\shared.txt", "msiuse\\own.txt"};
    DWORD i, size;
    HANDLE file;
    UINT r;

    if (!is_process_elevated())
    {
        skip("process is limited\n");
        return;
    }

    CreateDirectoryA("msiuse", NULL);
    for (i = 0; i < ARRAY_SIZE(files); i++)
    {
        file = CreateFileA(files[i], GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        ok(file != INVALID_HANDLE_VALUE, "got error %lu\n", GetLastError());
        WriteFile(file, "wine", 5, &size, NULL);
        CloseHandle(file);
    }
    create_use_package("msiuse1.msi", USE_MACHINE, "{6B1F0C45-4A53-4D0B-8E6C-3F2A9D7B5E35}", TRUE);
    create_use_package("msiuse2.msi", USE_USER, "{6B1F0C46-4A53-4D0B-8E6C-3F2A9D7B5E36}", FALSE);

    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    r = MsiInstallProductA("msiuse1.msi", NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiInstallProductA("msiuse2.msi", NULL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    check_use_clients();
    check_use_elevated();
    check_use_usage();
    check_use_broken();
    check_use_provide();
    check_use_sources();
    check_use_configure();

    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    r = MsiInstallProductA("msiuse2.msi", "REMOVE=ALL");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiInstallProductA("msiuse1.msi", "REMOVE=ALL");
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    DeleteFileA("msiuse1.msi");
    DeleteFileA("msiuse2.msi");
    for (i = 0; i < ARRAY_SIZE(files); i++) DeleteFileA(files[i]);
    RemoveDirectoryA("msiuse");
}

