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

/* from dlls/msi/tests/source.c */
#define CHANGE_PRODUCT   "{6B1F0C21-4A53-4D0B-8E6C-3F2A9D7B5E10}"
#define CHANGE_SQUASHED  "12C0F1B635A4B0D4E8C6F3A2D9B7E501"
#define CHANGE_UNKNOWN   "{6B1F0C22-4A53-4D0B-8E6C-3F2A9D7B5E11}"
#define NET (MSICODE_PRODUCT | MSISOURCETYPE_NETWORK)
#define URL (MSICODE_PRODUCT | MSISOURCETYPE_URL)

static char *change_sid;

static void check_source_list(unsigned int line, DWORD type, const char *expect)
{
    char list[512] = "", source[MAX_PATH];
    DWORD i, size;
    UINT r;

    for (i = 0; i < 20; i++)
    {
        size = sizeof(source);
        r = MsiSourceListEnumSourcesA(CHANGE_PRODUCT, change_sid, MSIINSTALLCONTEXT_USERUNMANAGED, type, i, source, &size);
        if (r) break;
        sprintf(list + strlen(list), "%s|", source);
    }
    ok(r == ERROR_NO_MORE_ITEMS, "line %u: got %u\n", line, r);
    ok(!strcmp(list, expect), "line %u: got %s, expected %s\n", line, list, expect);
}

static void check_last_used(unsigned int line, const char *expect)
{
    char value[MAX_PATH] = "";
    DWORD size = sizeof(value);
    HKEY key;
    LONG res;

    res = RegOpenKeyA(HKEY_CURRENT_USER, "Software\\Microsoft\\Installer\\Products\\" CHANGE_SQUASHED "\\SourceList", &key);
    ok(!res, "line %u: got %ld\n", line, res);
    res = RegQueryValueExA(key, "LastUsedSource", NULL, NULL, (BYTE *)value, &size);
    if (res) strcpy(value, "none");
    ok(!strcmp(value, expect), "line %u: got %s, expected %s\n", line, value, expect);
    RegCloseKey(key);
}

static UINT add_source(DWORD type, const char *source, DWORD index)
{
    return MsiSourceListAddSourceExA(CHANGE_PRODUCT, change_sid, MSIINSTALLCONTEXT_USERUNMANAGED, type, source, index);
}

static UINT clear_source(DWORD type, const char *source)
{
    return MsiSourceListClearSourceA(CHANGE_PRODUCT, change_sid, MSIINSTALLCONTEXT_USERUNMANAGED, type, source);
}

static void test_change_source_list(void)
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
        {CHANGE_PRODUCT, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, 0, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, MSISOURCETYPE_MEDIA, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET | URL, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, NULL, ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, NULL, MSIINSTALLCONTEXT_MACHINE, NET, "C:\\one", ERROR_UNKNOWN_PRODUCT},
        {CHANGE_PRODUCT, "S-1-5-32-544", MSIINSTALLCONTEXT_MACHINE, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, "S-1-5-18", MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, "S-1-1-0", MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, NULL, 0, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_PRODUCT, NULL, 7, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {CHANGE_UNKNOWN, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_UNKNOWN_PRODUCT},
        {"garbage", NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
        {NULL, NULL, MSIINSTALLCONTEXT_USERUNMANAGED, NET, "C:\\one", ERROR_INVALID_PARAMETER},
    };
    HMODULE msi = GetModuleHandleA("msi.dll");
    char name[256], label[32], prompt[32];
    char buffer[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
    HANDLE token;
    HKEY key, list;
    DWORD i, size, size2, disk;
    LONG res;
    UINT r;

    /* without its sid Windows does not find a product that was not installed */
    OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token);
    size = sizeof(buffer);
    GetTokenInformation(token, TokenUser, buffer, size, &size);
    CloseHandle(token);
    ConvertSidToStringSidA(((TOKEN_USER *)buffer)->User.Sid, &change_sid);

    pMsiSourceListClearMediaDiskA = (void *)GetProcAddress(msi, "MsiSourceListClearMediaDiskA");
    pMsiSourceListForceResolutionExA = (void *)GetProcAddress(msi, "MsiSourceListForceResolutionExA");

    res = RegCreateKeyA(HKEY_CURRENT_USER, "Software\\Microsoft\\Installer\\Products\\" CHANGE_SQUASHED, &key);
    ok(!res, "got %ld\n", res);
    res = RegCreateKeyA(key, "SourceList", &list);
    ok(!res, "got %ld\n", res);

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

    /* nothing in the list */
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
    r = MsiSourceListSetInfoA(CHANGE_PRODUCT, change_sid, user, NET, INSTALLPROPERTY_LASTUSEDSOURCEA, "C:\\two");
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
    r = MsiSourceListSetInfoA(CHANGE_PRODUCT, change_sid, user, NET, INSTALLPROPERTY_LASTUSEDSOURCEA, "C:\\three\\");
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
    r = MsiSourceListSetInfoA(CHANGE_PRODUCT, change_sid, user, URL, INSTALLPROPERTY_LASTUSEDSOURCEA, "http://one.invalid/");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_last_used(__LINE__, "u;1;http://one.invalid/");
    r = MsiSourceListForceResolutionA(CHANGE_PRODUCT, NULL, 1);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiSourceListForceResolutionA("garbage", NULL, 0);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiSourceListForceResolutionA(CHANGE_UNKNOWN, NULL, 0);
    ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
    r = MsiSourceListForceResolutionA(CHANGE_PRODUCT, "nosuchuser", 0);
    ok(r == ERROR_BAD_USERNAME, "got %u\n", r);
    check_last_used(__LINE__, "u;1;http://one.invalid/");
    size = sizeof(name);
    GetUserNameA(name, &size);
    r = MsiSourceListForceResolutionA(CHANGE_PRODUCT, name, 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_last_used(__LINE__, "none");

    if (pMsiSourceListForceResolutionExA)
    {
        r = MsiSourceListSetInfoA(CHANGE_PRODUCT, change_sid, user, NET, INSTALLPROPERTY_LASTUSEDSOURCEA, "C:\\two\\");
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        check_last_used(__LINE__, "n;1;C:\\two\\");
        r = pMsiSourceListForceResolutionExA(CHANGE_PRODUCT, NULL, MSIINSTALLCONTEXT_MACHINE, MSICODE_PRODUCT);
        ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
        r = pMsiSourceListForceResolutionExA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        check_last_used(__LINE__, "none");
    }
    else win_skip("MsiSourceListForceResolutionExA is not available\n");

    /* disks */
    r = MsiSourceListAddMediaDiskA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT, 1, "one", "prompt one");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSourceListAddMediaDiskA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT, 7, "seven", "prompt seven");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    if (pMsiSourceListClearMediaDiskA)
    {
        r = pMsiSourceListClearMediaDiskA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT | MSISOURCETYPE_NETWORK, 7);
        ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
        r = pMsiSourceListClearMediaDiskA(CHANGE_UNKNOWN, NULL, user, MSICODE_PRODUCT, 7);
        ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
        for (i = 0; i < 2; i++)
        {
            r = pMsiSourceListClearMediaDiskA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT, 7);
            ok(r == ERROR_SUCCESS, "got %u\n", r);
        }
        size = sizeof(label);
        size2 = sizeof(prompt);
        r = MsiSourceListEnumMediaDisksA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT, 0, &disk, label, &size, prompt, &size2);
        ok(r == ERROR_SUCCESS, "got %u\n", r);
        ok(disk == 1, "got %lu\n", disk);
        ok(!strcmp(label, "one"), "got %s\n", label);
        size = sizeof(label);
        size2 = sizeof(prompt);
        r = MsiSourceListEnumMediaDisksA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT, 1, &disk, label, &size, prompt, &size2);
        ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    }
    else win_skip("MsiSourceListClearMediaDiskA is not available\n");

    /* clear all of one kind */
    r = MsiSourceListSetInfoA(CHANGE_PRODUCT, change_sid, user, URL, INSTALLPROPERTY_LASTUSEDSOURCEA, "http://one.invalid/");
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSourceListClearAllA(CHANGE_PRODUCT, name, 1);
    ok(r == ERROR_INVALID_PARAMETER, "got %u\n", r);
    r = MsiSourceListClearAllA(CHANGE_PRODUCT, NULL, 0);
    ok(r == ERROR_UNKNOWN_PRODUCT, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\two\\|C:\\four\\|");
    r = MsiSourceListClearAllA(CHANGE_PRODUCT, name, 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "");
    check_source_list(__LINE__, URL, "http://one.invalid/|http://two.invalid/|");
    check_last_used(__LINE__, "u;1;http://one.invalid/");
    r = MsiSourceListClearAllExA(CHANGE_PRODUCT, change_sid, user, URL);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, URL, "");
    check_last_used(__LINE__, "none");
    r = MsiSourceListClearAllExA(CHANGE_PRODUCT, change_sid, user, MSISOURCETYPE_MEDIA);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiSourceListEnumMediaDisksA(CHANGE_PRODUCT, change_sid, user, MSICODE_PRODUCT, 0, NULL, NULL, NULL, NULL, NULL);
    ok(r == ERROR_NO_MORE_ITEMS, "got %u\n", r);
    r = MsiSourceListClearAllExA(CHANGE_PRODUCT, change_sid, user, NET);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = add_source(NET, "C:\\again", 0);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    check_source_list(__LINE__, NET, "C:\\again\\|");

    LocalFree(change_sid);
    RegDeleteKeyA(list, "Net");
    RegDeleteKeyA(list, "URL");
    RegDeleteKeyA(list, "Media");
    RegCloseKey(list);
    RegDeleteKeyA(key, "SourceList");
    RegCloseKey(key);
    res = RegDeleteKeyA(HKEY_CURRENT_USER, "Software\\Microsoft\\Installer\\Products\\" CHANGE_SQUASHED);
    ok(!res, "got %ld\n", res);
}
#undef NET
#undef URL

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

/* from dlls/msi/tests/msi.c */
#define USE_MACHINE  "{6B1F0C40-4A53-4D0B-8E6C-3F2A9D7B5E30}"
#define USE_USER     "{6B1F0C41-4A53-4D0B-8E6C-3F2A9D7B5E31}"
#define USE_UNKNOWN  "{6B1F0C42-4A53-4D0B-8E6C-3F2A9D7B5E32}"
#define USE_SHARED   "{6B1F0C43-4A53-4D0B-8E6C-3F2A9D7B5E33}"
#define USE_OWN      "{6B1F0C44-4A53-4D0B-8E6C-3F2A9D7B5E34}"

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
        UINT ret;
    }
    errors[] =
    {
        {NULL, NULL, 7, ERROR_INVALID_PARAMETER},
        {"", NULL, 7, ERROR_INVALID_PARAMETER},
        {"garbage", NULL, 7, ERROR_INVALID_PARAMETER},
        {USE_SHARED, NULL, 8, ERROR_INVALID_PARAMETER},
        {USE_SHARED, "", 7, ERROR_INVALID_PARAMETER},
        {USE_SHARED, "garbage", 7, ERROR_INVALID_PARAMETER},
        {USE_SHARED, "S-1-5-18", MSIINSTALLCONTEXT_MACHINE, ERROR_INVALID_PARAMETER},
        {USE_SHARED, "S-1-1-0", MSIINSTALLCONTEXT_MACHINE, ERROR_INVALID_PARAMETER},
        {USE_UNKNOWN, NULL, 7, ERROR_NO_MORE_ITEMS},
        {USE_SHARED, NULL, 0, ERROR_NO_MORE_ITEMS},
        {USE_SHARED, NULL, MSIINSTALLCONTEXT_USERMANAGED, ERROR_NO_MORE_ITEMS},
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
        ok(r == errors[i].ret, "%lu: got %u, expected %u\n", i, r, errors[i].ret);
    }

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

