/* MEASURE, second round: what the first one left open. It uses the packages
 * and helpers of measure.c, which stays as it was measured. Facts only.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define main measure_main
#include "measure.c"
#undef main
#ifndef MEASURE2_MAIN
#define MEASURE2_MAIN main
#endif

static void squash(const char *guid, char *out)
{
    static const int order[] = {8,7,6,5,4,3,2,1, 13,12,11,10, 18,17,16,15, 21,20,23,22, 26,25,28,27,30,29,32,31,34,33,36,35};
    int i;
    for (i = 0; i < 32; i++) out[i] = guid[order[i]];
    out[32] = 0;
}

static void dump(HKEY root, const char *path, int depth, BOOL data)
{
    char name[256], value[1024];
    DWORD i, size, length, type;
    HKEY key;

    if (RegOpenKeyExA(root, path, 0, KEY_READ | KEY_WOW64_64KEY, &key)) { printf("%*sno key\n", depth * 2, ""); return; }
    for (i = 0;; i++)
    {
        size = sizeof(name); length = sizeof(value) - 1;
        if (RegEnumValueA(key, i, name, &size, NULL, &type, (BYTE *)value, &length)) break;
        value[length] = 0;
        if (!data) printf("%*s'%s' type %lu\n", depth * 2, "", name, type);
        else if (type == REG_DWORD) printf("%*s'%s' = %#lx\n", depth * 2, "", name, *(DWORD *)value);
        else printf("%*s'%s' type %lu = [%s]\n", depth * 2, "", name, type, mask(value));
    }
    for (i = 0;; i++)
    {
        size = sizeof(name);
        if (RegEnumKeyExA(key, i, name, &size, NULL, NULL, NULL, NULL)) break;
        printf("%*s[%s]\n", depth * 2, "", name);
        dump(key, name, depth + 1, data);
    }
    RegCloseKey(key);
}

static void source_key(const char *when)
{
    char path[256], code[33];
    squash(PRODUCT_A, code);
    sprintf(path, "Software\\Classes\\Installer\\Products\\%s\\SourceList", code);
    printf("registry, %s\n", when);
    dump(HKEY_LOCAL_MACHINE, path, 2, TRUE);
}

/* ---------------------------------------------------------------- clients */

static UINT quiet(const char *component, const char *sid, DWORD context, DWORD index)
{
    char product[39];
    return enum_clients_ex(component, sid, context, index, product, NULL, NULL, NULL);
}

static void fresh(void)
{
    UINT i;
    for (i = 0; i < 20 && quiet(UNKNOWN, NULL, 7, 0) != ERROR_NO_MORE_ITEMS; i++) ;
    printf(" fresh after %s\n", i < 2 ? "at most one call" : "more");
}

static DWORD WINAPI other_thread(void *arg)
{
    clients("other thread", SHARED, NULL, 7, (DWORD)(DWORD_PTR)arg);
    return 0;
}

static void measure_client_order(void)
{
    char product[39], user[128];
    MSIINSTALLCONTEXT context;
    HANDLE thread;
    DWORD size;
    UINT r;

    printf("\n== order of the calls\n");
    fresh(); clients("0", SHARED, NULL, 7, 0); clients("0 again", SHARED, NULL, 7, 0); clients("0 once more", SHARED, NULL, 7, 0);
    fresh(); clients("0", SHARED, NULL, 7, 0); clients("1", SHARED, NULL, 7, 1); clients("1 again", SHARED, NULL, 7, 1); clients("2", SHARED, NULL, 7, 2);
    fresh(); clients("0", SHARED, NULL, 7, 0); clients("2, skips one", SHARED, NULL, 7, 2); clients("1", SHARED, NULL, 7, 1);
    fresh(); clients("5 first", SHARED, NULL, 7, 5); clients("6", SHARED, NULL, 7, 6);
    fresh(); clients("0", SHARED, NULL, 7, 0); clients("1 of another component", OWN, NULL, 7, 1);
    fresh(); clients("0", SHARED, NULL, 7, 0); clients("0 of another component", OWN, NULL, 7, 0);
    fresh(); clients("0", SHARED, NULL, 7, 0); clients("1 of another context", SHARED, NULL, 4, 1);
    fresh(); clients("0", SHARED, NULL, 7, 0);
    thread = CreateThread(NULL, 0, other_thread, (void *)0, 0, NULL); WaitForSingleObject(thread, INFINITE);
    clients("1", SHARED, NULL, 7, 1);
    fresh(); clients("0", SHARED, NULL, 7, 0);
    thread = CreateThread(NULL, 0, other_thread, (void *)1, 0, NULL); WaitForSingleObject(thread, INFINITE);
    clients("1", SHARED, NULL, 7, 1);
    fresh(); clients("everyone, user", SHARED, EVERYONE, 2, 0);
    fresh(); clients("everyone, machine", SHARED, EVERYONE, 4, 0);
    fresh(); clients("everyone, managed", SHARED, EVERYONE, 1, 0);
    fresh(); clients("everyone, no context", SHARED, EVERYONE, 0, 0);
    fresh(); clients("bad sid", SHARED, "garbage", 7, 0);
    fresh(); clients("empty sid", SHARED, "", 7, 0);
    fresh(); clients("system, machine", SHARED, "S-1-5-18", 4, 0);
    fresh(); clients("system, user", SHARED, "S-1-5-18", 2, 0);
    fresh(); clients("unknown user", SHARED, "S-1-5-21-1-2-3-1000", 7, 0);
    fresh(); clients("unknown user", SHARED, "S-1-5-21-1-2-3-1000", 2, 0);
    fresh(); clients("bad component", "garbage", NULL, 7, 0);
    fresh(); clients("no context", SHARED, NULL, 0, 0);
    fresh(); r = enum_clients_ex(SHARED, NULL, 4, 0, NULL, NULL, NULL, NULL); printf("nothing to return: %u\n", r);
    fresh(); r = enum_clients_ex(SHARED, NULL, 4, 0, product, &context, user, NULL); printf("sid without size: %u\n", r);
    fresh(); size = 0xdead; r = enum_clients_ex(SHARED, NULL, 2, 0, product, &context, NULL, &size); printf("user, only the size: %u %s\n", r, size > 20 && size < 100 ? "a length" : "other");
    clients("after it, 1", SHARED, NULL, 2, 1);
    fresh(); size = 0; strcpy(user, "x"); r = enum_clients_ex(SHARED, NULL, 4, 0, product, &context, user, &size); printf("machine, size 0: %u %lu\n", r, size);
    fresh(); size = 5; strcpy(user, "untouched"); r = enum_clients_ex(SHARED, NULL, 2, 0, product, &context, user, &size);
    printf("user, size 5: %u %s '%.4s' %u\n", r, size > 20 && size < 100 ? "a length" : "other", user, context);
    clients("again with room", SHARED, NULL, 2, 0);
}

/* ---------------------------------------------------------------- sources */

static UINT add(const char *source, DWORD index)
{
    return MsiSourceListAddSourceExA(PRODUCT_A, NULL, MSIINSTALLCONTEXT_MACHINE, NET, source, index);
}

static void set_last(const char *type, const char *source, DWORD options)
{
    UINT r = MsiSourceListSetInfoA(PRODUCT_A, NULL, MSIINSTALLCONTEXT_MACHINE, options, "LastUsedSource", source);
    printf("  last used %s: %u\n", type, r);
}

#define M MSIINSTALLCONTEXT_MACHINE
static void measure_source_registry(void)
{
    UINT (WINAPI *clear_all_ex)(const char *, const char *, MSIINSTALLCONTEXT, DWORD) = (void *)GetProcAddress(msi, "MsiSourceListClearAllExA");
    UINT (WINAPI *force_ex)(const char *, const char *, MSIINSTALLCONTEXT, DWORD) = (void *)GetProcAddress(msi, "MsiSourceListForceResolutionExA");
    char user[256];
    DWORD size = sizeof(user);

    printf("\n== source list in the registry\n");
    source_key("installed");
    fill_sources(PRODUCT_A, M);
    source_key("filled");
    printf("clear two: %u\n", MsiSourceListClearSourceA(PRODUCT_A, NULL, M, NET, "C:\\two\\"));
    source_key("two cleared");
    printf("add ONE at the end: %u\n", add("C:\\ONE\\", 0)); sources(PRODUCT_A, M);
    printf("add one at 1: %u\n", add("C:\\one\\", 1)); sources(PRODUCT_A, M);
    printf("add three at 1: %u\n", add("C:\\three", 1)); sources(PRODUCT_A, M);
    printf("add one at 3: %u\n", add("C:\\one", 3)); sources(PRODUCT_A, M);
    printf("add four at 2: %u\n", add("C:\\four", 2)); sources(PRODUCT_A, M);
    printf("add two at 9: %u\n", add("C:\\two", 9)); sources(PRODUCT_A, M);
    source_key("added");
    set_last("url", "http://one.invalid/", URL);
    source_key("last used is a url");
    printf("clear all network: %u\n", clear_all_ex(PRODUCT_A, NULL, M, MSISOURCETYPE_NETWORK));
    source_key("network cleared, url used last");
    printf("clear all url: %u\n", clear_all_ex(PRODUCT_A, NULL, M, MSISOURCETYPE_URL));
    source_key("url cleared too");
    fill_sources(PRODUCT_A, M);
    set_last("one", "C:\\one\\", NET);
    source_key("last used is one");
    printf("clear two: %u\n", MsiSourceListClearSourceA(PRODUCT_A, NULL, M, NET, "C:\\two\\"));
    source_key("two cleared, one used last");
    printf("clear all media: %u\n", clear_all_ex(PRODUCT_A, NULL, M, MSISOURCETYPE_MEDIA));
    source_key("media cleared, one used last");
    printf("force resolution: %u\n", MsiSourceListForceResolutionA(PRODUCT_A, NULL, 0));
    source_key("forced");
    set_last("three", "C:\\three\\", NET);
    if (!wine) printf("force ex: %u\n", force_ex(PRODUCT_A, NULL, M, 0));
    source_key("forced ex");
    set_last("one", "C:\\one\\", NET);
    printf("clear ONE: %u\n", MsiSourceListClearSourceA(PRODUCT_A, NULL, M, NET, "C:\\ONE"));
    source_key("ONE cleared, it was used last");
    GetUserNameA(user, &size);
    printf("user's name, machine product: clear all %u, force %u\n", MsiSourceListClearAllA(PRODUCT_A, user, 0), MsiSourceListForceResolutionA(PRODUCT_A, user, 0));
    fill_sources(PRODUCT_U, MSIINSTALLCONTEXT_USERUNMANAGED);
    printf("user's name, user product: force %u, clear all %u\n", MsiSourceListForceResolutionA(PRODUCT_U, user, 0), MsiSourceListClearAllA(PRODUCT_U, user, 0));
    sources(PRODUCT_U, MSIINSTALLCONTEXT_USERUNMANAGED);
    printf("empty user, machine: clear all %u, force %u\n", MsiSourceListClearAllA(PRODUCT_A, "", 0), MsiSourceListForceResolutionA(PRODUCT_A, "", 0));
    sources(PRODUCT_A, M);
}

/* ------------------------------------------------------------------ usage */

static void usage(const char *what, const char *product)
{
    SYSTEMTIME now;
    WORD dos, dostime, date = 0xdead;
    FILETIME ft;
    DWORD count = 0xdeadbeef;
    UINT r = MsiGetFeatureUsageA(product, "main", &count, &date);

    GetLocalTime(&now);
    SystemTimeToFileTime(&now, &ft);
    FileTimeToDosDateTime(&ft, &dos, &dostime);
    printf("usage after %s: %u %#lx %s\n", what, r, count, date == dos ? "today" : date ? "other date" : "no date");
}

static void measure_usage(void)
{
    char path[256], code[33], buffer[MAX_PATH];
    DWORD size;

    printf("\n== usage\n");
    squash(PRODUCT_A, code);
    sprintf(path, "Software\\Microsoft\\Windows\\CurrentVersion\\Installer\\UserData\\S-1-5-18\\Products\\%s", code);
    printf("keys of the product\n");
    dump(HKEY_LOCAL_MACHINE, path, 1, FALSE);
    usage("nothing", PRODUCT_A);
    printf("query state: %d\n", MsiQueryFeatureStateA(PRODUCT_A, "main")); usage("query", PRODUCT_A);
    size = sizeof(buffer);
    printf("get component path: %d\n", MsiGetComponentPathA(PRODUCT_A, OWN, buffer, &size)); usage("component path", PRODUCT_A);
    size = sizeof(buffer);
    printf("provide component: %u\n", MsiProvideComponentA(PRODUCT_A, "main", OWN, 0, buffer, &size)); usage("provide", PRODUCT_A);
    size = sizeof(buffer);
    printf("provide, no detection: %u\n", MsiProvideComponentA(PRODUCT_A, "main", OWN, INSTALLMODE_NODETECTION, buffer, &size)); usage("provide", PRODUCT_A);
    size = sizeof(buffer);
    printf("provide, existing: %u\n", MsiProvideComponentA(PRODUCT_A, "main", OWN, INSTALLMODE_EXISTING, buffer, &size)); usage("provide", PRODUCT_A);
    printf("use: %d\n", MsiUseFeatureA(PRODUCT_A, "main")); usage("use", PRODUCT_A);
    printf("use ex, no detection: %d\n", MsiUseFeatureExA(PRODUCT_A, "main", INSTALLMODE_NODETECTION, 0)); usage("use ex", PRODUCT_A);
    printf("use absent: %d\n", MsiUseFeatureA(PRODUCT_A, "absent"));
    printf("use unknown feature: %d\n", MsiUseFeatureA(PRODUCT_A, "nosuch"));
    printf("use user's: %d\n", MsiUseFeatureA(PRODUCT_U, "main")); usage("use", PRODUCT_U);
    printf("keys of the product\n");
    dump(HKEY_LOCAL_MACHINE, path, 1, FALSE);
}

/* ---------------------------------------------------------------- queries */

static void execute(MSIHANDLE db, const char *sql, int fields, const char *text, int number)
{
    MSIHANDLE view, record = fields >= 0 ? MsiCreateRecord(fields) : 0, row;
    UINT r, count = 0;

    if (fields > 0 && text) MsiRecordSetStringA(record, 1, text);
    if (fields > 0 && !text) MsiRecordSetInteger(record, 1, number);
    printf("%s | %d fields '%s' %d: ", sql, fields, text ? text : "", number);
    r = MsiDatabaseOpenViewA(db, sql, &view);
    printf("open %u", r);
    if (!r)
    {
        r = MsiViewExecute(view, record);
        while (!r && !MsiViewFetch(view, &row)) { count++; MsiCloseHandle(row); }
        printf(" execute %u, %u rows", r, count);
        MsiCloseHandle(view);
    }
    printf("\n");
    MsiCloseHandle(record);
}

static void measure_more_queries(void)
{
    MSIHANDLE db, view, record;
    UINT i;
    static const char *literals[] =
    {
        "SELECT `K` FROM `E` WHERE `I` = '1'", "SELECT `K` FROM `E` WHERE `S` = 1", "SELECT `K` FROM `T` WHERE `D` = ''",
        "SELECT `K` FROM `T` WHERE `D` IS NULL", "SELECT `K` FROM `T` WHERE `D` IS NOT NULL", "SELECT `K` FROM `T` WHERE `D` = 1",
        "SELECT `K` FROM `T` WHERE `S` < `K`", "SELECT `K` FROM `T` WHERE `I` < 1", "SELECT `K` FROM `T` WHERE `I` <= -1",
        "SELECT `K` FROM `T` WHERE `I` > -40000", "SELECT `K` FROM `T` WHERE `I` = -32768", "SELECT `K` FROM `T` WHERE `L` < 0",
        "SELECT `T`.`K` FROM `T`, `E` WHERE `T`.`I` = `E`.`S`", "SELECT `T`.`K` FROM `T`, `E` WHERE `T`.`S` = `E`.`S`",
        "DELETE FROM `E` WHERE `I` = '1'", "UPDATE `E` SET `S` = 'a' WHERE `I` = '1'", "UPDATE `E` SET `S` = 'a' WHERE `S` = 1",
    };

    printf("\n== more queries\n");
    if (MsiOpenDatabaseA("query2.msi", MSIDBOPEN_CREATE, &db)) return;
    run(db, "CREATE TABLE `E` (`K` CHAR(8) NOT NULL, `S` CHAR(20), `I` SHORT PRIMARY KEY `K`)");
    run(db, "CREATE TABLE `T` (`K` CHAR(8) NOT NULL, `S` CHAR(20), `I` SHORT, `L` LONG, `D` OBJECT PRIMARY KEY `K`)");
    run(db, "INSERT INTO `T` (`K`, `S`, `I`, `L`) VALUES ('one', '1', 1, 1)");
    run(db, "INSERT INTO `T` (`K`, `S`, `I`, `L`) VALUES ('minus', '-1', -1, -1)");
    run(db, "INSERT INTO `T` (`K`) VALUES ('null')");
    write_file("stream.bin");
    record = MsiCreateRecord(1);
    MsiRecordSetStreamA(record, 1, "stream.bin");
    if (!MsiDatabaseOpenViewA(db, "INSERT INTO `T` (`K`, `D`) VALUES ('data', ?)", &view))
    {
        printf("stream: %u\n", MsiViewExecute(view, record));
        MsiCloseHandle(view);
    }
    MsiCloseHandle(record);
    DeleteFileA("stream.bin");
    for (i = 0; i < sizeof(literals) / sizeof(literals[0]); i++) execute(db, literals[i], -1, NULL, 0);
    execute(db, "SELECT `K` FROM `E` WHERE `I` = ?", 1, "1", 0);
    execute(db, "SELECT `K` FROM `E` WHERE `I` = ?", 1, "x", 0);
    execute(db, "SELECT `K` FROM `E` WHERE `S` = ?", 1, NULL, 1);
    execute(db, "SELECT `K` FROM `T` WHERE `S` = ?", 1, NULL, -1);
    execute(db, "SELECT `K` FROM `T` WHERE `S` = ?", 0, NULL, 0);
    execute(db, "SELECT `K` FROM `T` WHERE `I` = ?", 0, NULL, 0);
    execute(db, "SELECT `K` FROM `T` WHERE `S` = ? AND `I` = ?", 1, "1", 0);
    execute(db, "SELECT `K` FROM `T` WHERE `S` = ? AND `I` = ?", 2, "1", 0);
    execute(db, "SELECT `K` FROM `T` WHERE `S` = ?", 3, "1", 0);
    execute(db, "SELECT `K` FROM `T` WHERE `I` > ?", 1, NULL, 0);
    execute(db, "SELECT `K` FROM `T` WHERE `I` > ?", 1, "0", 0);
    execute(db, "SELECT `K` FROM `T` WHERE `I` > ?", 1, NULL, -100000);
    execute(db, "SELECT `K` FROM `T` WHERE `I` = ?", 1, NULL, 65537);
    execute(db, "SELECT `K` FROM `T` WHERE `S` > ?", 1, "0", 0);
    execute(db, "SELECT `K` FROM `T` WHERE `D` = ?", 1, "", 0);
    execute(db, "UPDATE `T` SET `S` = ? WHERE `K` = 'one'", 1, NULL, 5);
    execute(db, "SELECT `K` FROM `T` WHERE `S` = '5'", -1, NULL, 0);
    execute(db, "UPDATE `T` SET `I` = ? WHERE `K` = 'one'", 1, "5", 0);
    execute(db, "SELECT `K` FROM `T` WHERE `I` = 5", -1, NULL, 0);
    if (!wine) execute(db, "SELECT `K` FROM `E` WHERE `S` = ?", -1, NULL, 0);
    if (!wine) execute(db, "UPDATE `T` SET `S` = ? WHERE `K` = 'one'", -1, NULL, 0);
    MsiCloseHandle(db);
    DeleteFileA("query2.msi");
}

/* ----------------------------------------------------- states, disk space */

static MSIHANDLE open_states(const char *code, const struct feature *list, UINT count, int words, int condition, int huge)
{
    char sql[512], path[MAX_PATH + 32];
    MSIHANDLE db, package = 0, info;
    UINT i, r;

    db = create_package("states2.msi", code, "{5A0C1D34-3B77-4E0A-9C51-0D8E6F2A7B25}");
    run(db, "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('ProgramFilesFolder', 'TARGETDIR', '.')");
    for (i = 0; i < count; i++)
    {
        const struct feature *f = &list[i];
        sprintf(sql, "INSERT INTO `Feature` (`Feature`, `Feature_Parent`, `Display`, `Level`, `Attributes`) VALUES ('%s', '%s', %u, %d, %d)", f->name, f->parent, i + 1, f->level, f->attributes);
        run(db, sql);
        if (f->component < 0) continue;
        sprintf(sql, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `Condition`, `KeyPath`) VALUES ('c%s', '{5A0C1D41-3B77-4E0A-9C51-0D8E6F2A7C%02X}', 'ProgramFilesFolder', %d, '%s', 'f%s')", f->name, i, f->component, condition ? "0" : "", f->name);
        run(db, sql);
        sprintf(sql, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('f%s', 'c%s', '%s.txt', %d, 8192, %u)", f->name, f->name, f->name, huge ? 2147000000 : 5, i + 1);
        run(db, sql);
        sprintf(sql, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('%s', 'c%s')", f->name, f->name);
        run(db, sql);
    }
    if (huge) for (i = 0; i < 200; i++)
    {
        sprintf(sql, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('h%u', 'c%s', 'h%u.txt', 2147000000, 8192, %u)", i, list[0].name, i, count + i + 1);
        run(db, sql);
    }
    if (words)
    {
        MsiGetSummaryInformationA(db, NULL, 2, &info);
        MsiSummaryInfoSetPropertyA(info, 15, VT_I4, words, NULL, NULL);
        MsiSummaryInfoPersist(info);
        MsiCloseHandle(info);
    }
    MsiDatabaseCommit(db);
    MsiCloseHandle(db);
    sprintf(path, "%s\\states2.msi", dir);
    if ((r = MsiOpenPackageA(path, &package))) { printf("open package: %u\n", r); return 0; }
    return package;
}

static void measure_more_states(void)
{
    static const struct feature list[] =
    {
        {"pl", "", 0, 0, 1}, {"ps", "", 0, 1, 1}, {"pb", "", 0, 2, 1}, {"p24", "", 24, 2, 1}, {"pe", "", 0, -1, 1},
        {"l_s2", "pl", 2, 1, 1}, {"l_b10", "pl", 10, 2, 1}, {"l_b18", "pl", 18, 2, 1}, {"l_l2", "pl", 2, 0, 1}, {"l_e2", "pl", 2, -1, 1},
        {"s_l2", "ps", 2, 0, 1}, {"s_b2", "ps", 2, 2, 1}, {"b_l2", "pb", 2, 0, 1}, {"b_b2", "pb", 2, 2, 1},
        {"x_b2", "p24", 2, 2, 1}, {"x_l2", "p24", 2, 0, 1}, {"x_b0", "p24", 0, 2, 1}, {"e_l2", "pe", 2, 0, 1}, {"e_b2", "pe", 2, 2, 1},
        {"r_b2", "", 2, 2, 1}, {"g_b2", "l_b18", 2, 2, 1}, {"b36", "", 36, 2, 1}, {"b1", "", 1, 2, 1},
        {"a4", "", 0, 4, 1}, {"a5", "", 0, 5, 1}, {"a8", "", 0, 8, 1}, {"a16", "", 0, 16, 1}, {"a258", "", 0, 258, 1},
    };
    static const char *names[] = {"plain", "compressed", "component disabled", "administrative image", "no elevation"};
    static const int words[] = {0, 2, 0, 4, 8};
    MSIHANDLE package;
    HRESULT (WINAPI *verify)(MSIHANDLE) = (void *)GetProcAddress(msi, "MsiVerifyDiskSpace");
    DWORD states, size;
    char value[16];
    UINT i, j, r;

    printf("\n== more feature states\n");
    for (j = 0; j < 5; j++)
    {
        if (!(package = open_states("{5A0C1D14-3B77-4E0A-9C51-0D8E6F2A7B05}", list, sizeof(list) / sizeof(list[0]), words[j], j == 2, 0))) continue;
        r = MsiDoActionA(package, "CostInitialize"); r |= MsiDoActionA(package, "FileCost"); r |= MsiDoActionA(package, "CostFinalize");
        printf("%s: costing %u\n", names[j], r);
        for (i = 0; i < sizeof(list) / sizeof(list[0]); i++)
        {
            states = 0xdeadbeef;
            r = MsiGetFeatureValidStatesA(package, list[i].name, &states);
            printf(" %s %u %#lx;", list[i].name, r, states);
        }
        printf("\n");
        if (!j) for (i = 0; i < 2; i++)
        {
            r = MsiSetFeatureStateA(package, "b_b2", i ? INSTALLSTATE_SOURCE : INSTALLSTATE_LOCAL);
            r = MsiSetFeatureStateA(package, "pb", i ? INSTALLSTATE_LOCAL : INSTALLSTATE_SOURCE);
            printf("  pb set to %s: %u,", i ? "local" : "source", r);
            r = MsiGetFeatureValidStatesA(package, "b_b2", &states);
            printf(" b_b2 %u %#lx,", r, states);
            r = MsiGetFeatureValidStatesA(package, "b_l2", &states);
            printf(" b_l2 %u %#lx\n", r, states);
        }
        MsiCloseHandle(package);
    }

    printf("\n== disk space\n");
    if ((package = open_states("{5A0C1D14-3B77-4E0A-9C51-0D8E6F2A7B05}", list, 1, 0, 0, 1)))
    {
        if (!wine) printf("before costing: %#lx\n", verify(package));
        r = MsiDoActionA(package, "CostInitialize"); r |= MsiDoActionA(package, "FileCost"); r |= MsiDoActionA(package, "CostFinalize");
        printf("costing 400 GB: %u\n", r);
        size = sizeof(value); value[0] = 0; MsiGetPropertyA(package, "OutOfDiskSpace", value, &size); printf("OutOfDiskSpace '%s'\n", value);
        if (!wine) printf("not selected: %#lx\n", verify(package));
        r = MsiSetInstallLevel(package, 3); printf("install level: %u\n", r);
        size = sizeof(value); value[0] = 0; MsiGetPropertyA(package, "OutOfDiskSpace", value, &size); printf("OutOfDiskSpace '%s'\n", value);
        if (!wine) printf("selected: %#lx\n", verify(package));
        r = MsiDoActionA(package, "InstallValidate"); printf("InstallValidate: %u\n", r);
        size = sizeof(value); value[0] = 0; MsiGetPropertyA(package, "OutOfDiskSpace", value, &size); printf("OutOfDiskSpace '%s'\n", value);
        if (!wine) printf("validated: %#lx\n", verify(package));
        r = MsiSetFeatureStateA(package, "pl", INSTALLSTATE_ABSENT); printf("absent: %u\n", r);
        if (!wine) printf("absent: %#lx\n", verify(package));
        MsiCloseHandle(package);
    }
    DeleteFileA("states2.msi");
}

int MEASURE2_MAIN(int argc, char **argv)
{
    BOOL elevated;

    setvbuf(stdout, NULL, _IONBF, 0);
    GetCurrentDirectoryA(sizeof(dir), dir);
    msi = GetModuleHandleA("msi.dll");
    wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != NULL;
    /* winum-11.23-2 crashes in some calls and does not have others; with MSI_STUBS_ALL set they are tried too */
    if (GetEnvironmentVariableA("MSI_STUBS_ALL", NULL, 0)) wine = FALSE;
    enum_clients_ex = (void *)GetProcAddress(msi, "MsiEnumClientsExA");
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    if (argc > 1 && !strcmp(argv[1], "first")) return measure_main();

    printf("msi measure 2, %u bits\n", (UINT)sizeof(void *) * 8);
    measure_more_queries();
    measure_more_states();
    printf("\n== install\n");
    uninstall(TRUE);
    CreateDirectoryA("files", NULL);
    write_file("files\\shared.txt");
    write_file("files\\own.txt");
    create_product("a.msi", PRODUCT_A, "{5A0C1D30-3B77-4E0A-9C51-0D8E6F2A7B21}", TRUE);
    create_product("b.msi", PRODUCT_B, "{5A0C1D31-3B77-4E0A-9C51-0D8E6F2A7B22}", TRUE);
    create_product("u.msi", PRODUCT_U, "{5A0C1D32-3B77-4E0A-9C51-0D8E6F2A7B23}", FALSE);
    printf("a: %u\n", install("a.msi"));
    printf("b: %u\n", install("b.msi"));
    printf("u: %u\n", install("u.msi"));
    measure_client_order();
    measure_usage();
    measure_source_registry();
    printf("\n== end\n");
    uninstall(FALSE);
    printf("clients after it: %u\n", MsiEnumClientsA(SHARED, 0, (char[39]){0}));
    elevated = MsiIsProductElevatedA(PRODUCT_A, &elevated) == ERROR_UNKNOWN_PRODUCT;
    printf("product unknown again: %d\n", elevated);
    DeleteFileA("a.msi"); DeleteFileA("b.msi"); DeleteFileA("u.msi");
    DeleteFileA("files\\shared.txt"); DeleteFileA("files\\own.txt");
    RemoveDirectoryA("files");
    printf("done\n");
    return 0;
}
