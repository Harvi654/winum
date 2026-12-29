/* MEASURE: what the functions of msi.dll return that Wine answers without doing
 * the work. Prints facts only, there are no expected values in here.
 *
 * It installs three small packages of its own (two for the machine that share
 * a component, one for the user), and removes them. Run it as administrator in
 * a VM, in an empty folder of its own. The folder is printed as <dir>, and a
 * user SID only as <sid>.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define _WIN32_MSI 500
#include <windows.h>
#include <msi.h>
#include <msiquery.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define PRODUCT_A "{5A0C1D10-3B77-4E0A-9C51-0D8E6F2A7B01}"
#define PRODUCT_B "{5A0C1D11-3B77-4E0A-9C51-0D8E6F2A7B02}"
#define PRODUCT_U "{5A0C1D12-3B77-4E0A-9C51-0D8E6F2A7B03}"
#define UNKNOWN   "{5A0C1D1F-3B77-4E0A-9C51-0D8E6F2A7B0F}"
#define SHARED    "{5A0C1D20-3B77-4E0A-9C51-0D8E6F2A7B11}"
#define OWN       "{5A0C1D21-3B77-4E0A-9C51-0D8E6F2A7B12}"
#define EVERYONE  "s-1-1-0"

static char dir[MAX_PATH];
static HMODULE msi;
static BOOL wine;
/* not in every import library */
static UINT (WINAPI *enum_clients_ex)(const char *, const char *, DWORD, DWORD, char *, MSIINSTALLCONTEXT *, char *, DWORD *);

static const char *mask(const char *text)
{
    static char buffers[4][1024];
    static int next;
    char *out = buffers[next = (next + 1) % 4], *p = out;
    size_t len = strlen(dir);

    while (*text && p < out + 1000)
    {
        if (!_strnicmp(text, dir, len)) { p += sprintf(p, "<dir>"); text += len; }
        else if (!_strnicmp(text, "S-1-5-21-", 9)) { p += sprintf(p, "<sid>"); break; }
        else *p++ = *text++;
    }
    *p = 0;
    return out;
}

static void run(MSIHANDLE db, const char *sql)
{
    MSIHANDLE view;
    UINT r = MsiDatabaseOpenViewA(db, sql, &view);
    if (!r) r = MsiViewExecute(view, 0);
    if (r) printf("! sql %u: %s\n", r, sql);
    MsiCloseHandle(view);
}

struct feature { const char *name, *parent; int attributes, component, level; };

static MSIHANDLE create_package(const char *file, const char *code, const char *package)
{
    static const char *tables[] =
    {
        "CREATE TABLE `Property` (`Property` CHAR(72) NOT NULL, `Value` LONGCHAR NOT NULL LOCALIZABLE PRIMARY KEY `Property`)",
        "CREATE TABLE `Directory` (`Directory` CHAR(72) NOT NULL, `Directory_Parent` CHAR(72), `DefaultDir` CHAR(255) NOT NULL LOCALIZABLE PRIMARY KEY `Directory`)",
        "CREATE TABLE `Component` (`Component` CHAR(72) NOT NULL, `ComponentId` CHAR(38), `Directory_` CHAR(72) NOT NULL, `Attributes` SHORT NOT NULL, `Condition` CHAR(255), `KeyPath` CHAR(72) PRIMARY KEY `Component`)",
        "CREATE TABLE `Feature` (`Feature` CHAR(38) NOT NULL, `Feature_Parent` CHAR(38), `Title` CHAR(64), `Description` CHAR(255), `Display` SHORT, `Level` SHORT NOT NULL, `Directory_` CHAR(72), `Attributes` SHORT NOT NULL PRIMARY KEY `Feature`)",
        "CREATE TABLE `FeatureComponents` (`Feature_` CHAR(38) NOT NULL, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Feature_`, `Component_`)",
        "CREATE TABLE `File` (`File` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `FileName` CHAR(255) NOT NULL LOCALIZABLE, `FileSize` LONG NOT NULL, `Version` CHAR(72), `Language` CHAR(20), `Attributes` SHORT, `Sequence` SHORT NOT NULL PRIMARY KEY `File`)",
        "CREATE TABLE `Media` (`DiskId` SHORT NOT NULL, `LastSequence` LONG NOT NULL, `DiskPrompt` CHAR(64), `Cabinet` CHAR(255), `VolumeLabel` CHAR(32), `Source` CHAR(72) PRIMARY KEY `DiskId`)",
        "CREATE TABLE `InstallExecuteSequence` (`Action` CHAR(72) NOT NULL, `Condition` CHAR(255), `Sequence` SHORT PRIMARY KEY `Action`)",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductName', 'winum msi measure')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductVersion', '1.2.3')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductLanguage', '1033')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('Manufacturer', 'winum')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('INSTALLLEVEL', '3')",
        "INSERT INTO `Property` (`Property`, `Value`) VALUES ('MSIFASTINSTALL', '7')",
        "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('TARGETDIR', '', 'SourceDir')",
        "INSERT INTO `Media` (`DiskId`, `LastSequence`, `VolumeLabel`) VALUES (1, 9, 'DISK1')",
    };
    static const struct { const char *action; int sequence; } actions[] =
    {
        {"CostInitialize", 800}, {"FileCost", 900}, {"CostFinalize", 1000}, {"InstallValidate", 1400},
        {"InstallInitialize", 1500}, {"ProcessComponents", 1600}, {"UnpublishFeatures", 1800}, {"RemoveFiles", 3500},
        {"InstallFiles", 4000}, {"RegisterProduct", 6100}, {"PublishFeatures", 6300}, {"PublishProduct", 6400},
        {"InstallFinalize", 6600},
    };
    MSIHANDLE db, info;
    char sql[512];
    UINT i, r;

    DeleteFileA(file);
    if ((r = MsiOpenDatabaseA(file, MSIDBOPEN_CREATE, &db))) { printf("! create %s: %u\n", file, r); return 0; }
    for (i = 0; i < sizeof(tables) / sizeof(tables[0]); i++) run(db, tables[i]);
    for (i = 0; i < sizeof(actions) / sizeof(actions[0]); i++)
    {
        sprintf(sql, "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('%s', %d)",
                actions[i].action, actions[i].sequence);
        run(db, sql);
    }
    sprintf(sql, "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductCode', '%s')", code);
    run(db, sql);

    MsiGetSummaryInformationA(db, NULL, 10, &info);
    MsiSummaryInfoSetPropertyA(info, 2, VT_LPSTR, 0, NULL, "Installation Database");
    MsiSummaryInfoSetPropertyA(info, 3, VT_LPSTR, 0, NULL, "winum msi measure");
    MsiSummaryInfoSetPropertyA(info, 4, VT_LPSTR, 0, NULL, "winum");
    MsiSummaryInfoSetPropertyA(info, 7, VT_LPSTR, 0, NULL, ";1033");
    MsiSummaryInfoSetPropertyA(info, 9, VT_LPSTR, 0, NULL, package);
    MsiSummaryInfoSetPropertyA(info, 14, VT_I4, 100, NULL, NULL);
    MsiSummaryInfoSetPropertyA(info, 15, VT_I4, 0, NULL, NULL);
    MsiSummaryInfoPersist(info);
    MsiCloseHandle(info);
    return db;
}

static void create_product(const char *file, const char *code, const char *package, BOOL machine)
{
    MSIHANDLE db = create_package(file, code, package);

    if (machine) run(db, "INSERT INTO `Property` (`Property`, `Value`) VALUES ('ALLUSERS', '1')");
    if (machine) run(db, "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('ProgramFilesFolder', 'TARGETDIR', '.')");
    else run(db, "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('ProgramFilesFolder', 'TARGETDIR', '.:.')");
    run(db, "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('APP', 'ProgramFilesFolder', 'winummsi:files')");
    run(db, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('shared', '" SHARED "', 'APP', 0, 'shared.txt')");
    run(db, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('shared.txt', 'shared', 'shared.txt', 5, 8192, 1)");
    run(db, "INSERT INTO `Feature` (`Feature`, `Title`, `Display`, `Level`, `Attributes`) VALUES ('main', 'main', 1, 1, 0)");
    run(db, "INSERT INTO `Feature` (`Feature`, `Title`, `Display`, `Level`, `Attributes`) VALUES ('absent', 'absent', 2, 100, 0)");
    run(db, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('main', 'shared')");
    if (!strcmp(code, PRODUCT_A))
    {
        run(db, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('own', '" OWN "', 'APP', 0, 'own.txt')");
        run(db, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('own.txt', 'own', 'own.txt', 5, 8192, 2)");
        run(db, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('main', 'own')");
    }
    printf("commit %s: %u\n", file, MsiDatabaseCommit(db));
    MsiCloseHandle(db);
}

static void write_file(const char *name)
{
    HANDLE file = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    DWORD done;
    WriteFile(file, "winum", 5, &done, NULL);
    CloseHandle(file);
}

/* ------------------------------------------------------------------ queries */

static void query(MSIHANDLE db, const char *where, int kind, const char *text, int number)
{
    char sql[256], key[32];
    MSIHANDLE view = 0, params = 0, row;
    UINT open, execute = 0, fetch = 0;
    DWORD size;

    sprintf(sql, "SELECT `K` FROM `T` WHERE %s", where);
    if (kind)
    {
        params = MsiCreateRecord(1);
        if (kind == 1) MsiRecordSetStringA(params, 1, text);
        else if (kind == 2) MsiRecordSetInteger(params, 1, number);
    }
    printf("query %-22s", where);
    if (kind == 1) printf(" ?='%s'", text);
    if (kind == 2) printf(" ?=%d", number);
    if (kind == 3) printf(" ?=null");
    open = MsiDatabaseOpenViewA(db, sql, &view);
    printf(": open %u", open);
    if (!open)
    {
        execute = MsiViewExecute(view, params);
        printf(" execute %u rows", execute);
        while (!execute && !(fetch = MsiViewFetch(view, &row)))
        {
            size = sizeof(key);
            MsiRecordGetStringA(row, 1, key, &size);
            printf(" %s", key);
            MsiCloseHandle(row);
        }
        printf(" end %u", fetch);
        MsiCloseHandle(view);
    }
    printf("\n");
    MsiCloseHandle(params);
}

static void measure_queries(void)
{
    static const char *literals[] =
    {
        "`S` = 1", "`S` = 0", "`S` <> 1", "`S` > 0", "`S` = '1'", "`S` <> '1'", "`S` = ''", "`S` <> ''", "`S` > 'a'",
        "`I` = 1", "`I` = '1'", "`I` = 'x'", "`I` <> 'x'", "`I` = ''", "`I` <> ''", "`I` > ''", "`I` = 0", "`I` <> 1",
        "`L` = '1'", "`L` = ''", "`L` <> ''", "`S` = `I`", "`I` = `S`", "`I` <> `S`", "`I` = `L`", "`S` = `S2`",
        "`I` IS NULL", "`S` IS NULL", "1 = 1", "'a' = 'a'", "1 = '1'", "`S` = 'x' AND `I` = ''", "`S` = 'x' OR `I` = ''",
    };
    static const char *params[] = {"`S` = ?", "`S` <> ?", "`I` = ?", "`I` <> ?", "`L` = ?", "? = `S`", "? = `I`"};
    MSIHANDLE db;
    UINT i;

    printf("\n== queries\n");
    if (MsiOpenDatabaseA("query.msi", MSIDBOPEN_CREATE, &db)) return;
    run(db, "CREATE TABLE `T` (`K` CHAR(8) NOT NULL, `S` CHAR(20), `S2` CHAR(20), `I` SHORT, `L` LONG PRIMARY KEY `K`)");
    run(db, "INSERT INTO `T` (`K`, `S`, `S2`, `I`, `L`) VALUES ('one', '1', '1', 1, 1)");
    run(db, "INSERT INTO `T` (`K`, `S`, `S2`, `I`, `L`) VALUES ('zero', '0', '1', 0, 0)");
    run(db, "INSERT INTO `T` (`K`, `S`, `S2`, `I`, `L`) VALUES ('x', 'x', 'x', 2, 1)");
    run(db, "INSERT INTO `T` (`K`) VALUES ('null')");
    for (i = 0; i < sizeof(literals) / sizeof(literals[0]); i++) query(db, literals[i], 0, NULL, 0);
    for (i = 0; i < sizeof(params) / sizeof(params[0]); i++)
    {
        query(db, params[i], 1, "1", 0);
        query(db, params[i], 1, "x", 0);
        query(db, params[i], 1, "", 0);
        query(db, params[i], 2, NULL, 1);
        query(db, params[i], 2, NULL, 0);
        query(db, params[i], 3, NULL, 0);
        /* winum-11.23-2 crashes here: MSI_RecordGetString() gets no record */
        if (wine) printf("query %-22s: not tried in Wine\n", params[i]);
        else query(db, params[i], 0, NULL, 0);
    }
    MsiCloseHandle(db);
    DeleteFileA("query.msi");
}

/* -------------------------------------------------------------- last error */

static void last_error(const char *what, UINT result)
{
    MSIHANDLE record = MsiGetLastErrorRecord();
    char text[512];
    DWORD size, i, count;

    printf("last error after %s (%u): ", what, result);
    if (!record) { printf("none\n"); return; }
    count = MsiRecordGetFieldCount(record);
    printf("%lu fields", count);
    for (i = 0; i <= count; i++)
    {
        size = sizeof(text);
        if (MsiRecordIsNull(record, i)) printf(" | null");
        else if (!MsiRecordGetStringA(record, i, text, &size)) printf(" | %s", mask(text));
    }
    MsiCloseHandle(record);
    record = MsiGetLastErrorRecord();
    printf(" ; again: %s\n", record ? "a record" : "none");
    if (record) MsiCloseHandle(record);
}

static void measure_last_error(void)
{
    MSIHANDLE db, view, record;
    UINT r;

    printf("\n== last error record\n");
    r = MsiOpenDatabaseA("no-such-file.msi", MSIDBOPEN_READONLY, &db);
    last_error("open missing file", r);
    write_file("broken.msi");
    r = MsiOpenDatabaseA("broken.msi", MSIDBOPEN_READONLY, &db);
    last_error("open broken file", r);
    DeleteFileA("broken.msi");
    r = MsiCloseHandle(0xdead);
    last_error("close bad handle", r);
    r = MsiOpenDatabaseA("error.msi", MSIDBOPEN_CREATE, &db);
    last_error("create database", r);
    r = MsiDatabaseOpenViewA(db, "SELECT nonsense", &view);
    last_error("bad syntax", r);
    r = MsiDatabaseOpenViewA(db, "SELECT `A` FROM `Missing`", &view);
    last_error("missing table", r);
    run(db, "CREATE TABLE `T` (`K` CHAR(8) NOT NULL PRIMARY KEY `K`)");
    r = MsiDatabaseOpenViewA(db, "SELECT `Q` FROM `T`", &view);
    last_error("missing column", r);
    run(db, "INSERT INTO `T` (`K`) VALUES ('a')");
    r = MsiDatabaseOpenViewA(db, "INSERT INTO `T` (`K`) VALUES ('a')", &view);
    if (!r) { r = MsiViewExecute(view, 0); MsiCloseHandle(view); }
    last_error("same key again", r);
    r = MsiDatabaseOpenViewA(db, "SELECT nonsense", &view);
    r = MsiDatabaseOpenViewA(db, "SELECT `K` FROM `T`", &view);
    last_error("success after an error", r);
    MsiCloseHandle(view);
    record = MsiCreateRecord(1);
    r = MsiRecordSetStreamA(record, 1, "no-such-file.bin");
    last_error("missing stream file", r);
    MsiCloseHandle(record);
    r = MsiDatabaseImportA(db, dir, "no-such.idt");
    last_error("import missing file", r);
    MsiCloseHandle(db);
    DeleteFileA("error.msi");
}

/* ------------------------------------------------------------ valid states */

static const struct feature features[] =
{
    {"empty0", "", 0, -1, 1}, {"empty4", "", 4, -1, 1}, {"empty8", "", 8, -1, 1}, {"empty16", "", 16, -1, 1},
    {"local0", "", 0, 0, 1}, {"local1", "", 1, 0, 1}, {"local4", "", 4, 0, 1}, {"local8", "", 8, 0, 1},
    {"local16", "", 16, 0, 1}, {"local24", "", 24, 0, 1}, {"local32", "", 32, 0, 1},
    {"source0", "", 0, 1, 1}, {"source8", "", 8, 1, 1}, {"both0", "", 0, 2, 1}, {"both1", "", 1, 2, 1},
    {"both8", "", 8, 2, 1}, {"both24", "", 24, 2, 1}, {"level0", "", 0, 2, 0}, {"level9", "", 0, 2, 9},
    {"parentl", "", 0, 0, 1}, {"childb2", "parentl", 2, 2, 1}, {"childs0", "parentl", 0, 1, 1},
    {"parente", "", 0, -1, 1}, {"childe0", "parente", 0, 0, 1}, {"mixed", "", 0, 0, 1},
};

static void valid_states(MSIHANDLE package, const char *when)
{
    DWORD states;
    UINT i, r;

    for (i = 0; i < sizeof(features) / sizeof(features[0]); i++)
    {
        states = 0xdeadbeef;
        r = MsiGetFeatureValidStatesA(package, features[i].name, &states);
        printf("valid states %s %-8s: %u %#lx\n", when, features[i].name, r, states);
    }
}

static void measure_package(void)
{
    static const char *costing[] = {"CostInitialize", "FileCost", "CostFinalize"};
    char sql[512], path[MAX_PATH + 32];
    MSIHANDLE db, package;
    HRESULT (WINAPI *verify)(MSIHANDLE) = (void *)GetProcAddress(msi, "MsiVerifyDiskSpace");
    DWORD states;
    UINT i, r;

    printf("\n== a package that is open\n");
    db = create_package("states.msi", "{5A0C1D13-3B77-4E0A-9C51-0D8E6F2A7B04}", "{5A0C1D33-3B77-4E0A-9C51-0D8E6F2A7B24}");
    run(db, "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('ProgramFilesFolder', 'TARGETDIR', '.')");
    for (i = 0; i < sizeof(features) / sizeof(features[0]); i++)
    {
        const struct feature *f = &features[i];
        sprintf(sql, "INSERT INTO `Feature` (`Feature`, `Feature_Parent`, `Display`, `Level`, `Attributes`) VALUES ('%s', '%s', %u, %d, %d)",
                f->name, f->parent, i + 1, f->level, f->attributes);
        run(db, sql);
        if (f->component < 0) continue;
        sprintf(sql, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('c%s', '{5A0C1D40-3B77-4E0A-9C51-0D8E6F2A7C%02X}', 'ProgramFilesFolder', %d, 'f%s')",
                f->name, i, f->component, f->name);
        run(db, sql);
        sprintf(sql, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('f%s', 'c%s', '%s.txt', 5, 8192, %u)",
                f->name, f->name, f->name, i + 1);
        run(db, sql);
        sprintf(sql, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('%s', 'c%s')", f->name, f->name);
        run(db, sql);
    }
    run(db, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('mixed', 'csource0')");
    MsiDatabaseCommit(db);
    states = 0xdeadbeef;
    r = MsiGetFeatureValidStatesA(db, "local0", &states);
    printf("valid states, database handle: %u %#lx\n", r, states);
    MsiCloseHandle(db);

    sprintf(path, "%s\\states.msi", dir);
    r = MsiOpenPackageA(path, &package);
    printf("open package: %u\n", r);
    if (r) return;
    valid_states(package, "before");
    if (!wine && verify) printf("verify disk space before: %#lx\n", verify(package));
    for (i = 0; i < 3; i++)
    {
        r = MsiDoActionA(package, costing[i]);
        printf("%s: %u\n", costing[i], r);
        states = 0xdeadbeef;
        r = MsiGetFeatureValidStatesA(package, "local0", &states);
        printf("valid states after it: %u %#lx\n", r, states);
    }
    valid_states(package, "costed");
    states = 0xdeadbeef;
    r = MsiGetFeatureValidStatesA(package, "nosuch", &states);
    printf("valid states unknown feature: %u %#lx\n", r, states);
    states = 0xdeadbeef;
    r = MsiGetFeatureValidStatesA(package, "", &states);
    printf("valid states empty name: %u %#lx\n", r, states);
    states = 0xdeadbeef;
    r = MsiGetFeatureValidStatesA(package, NULL, &states);
    printf("valid states no name: %u %#lx\n", r, states);
    states = 0xdeadbeef;
    r = MsiGetFeatureValidStatesA(0, "local0", &states);
    printf("valid states no handle: %u %#lx\n", r, states);
    r = MsiSetFeatureStateA(package, "parentl", INSTALLSTATE_ABSENT);
    printf("parentl absent: %u\n", r);
    r = MsiGetFeatureValidStatesA(package, "childb2", &states);
    printf("valid states of its child: %u %#lx\n", r, states);
    if (!wine && verify) printf("verify disk space costed: %#lx, no handle: %#lx\n", verify(package), verify(0));
    MsiCloseHandle(package);
    DeleteFileA("states.msi");
}

/* ------------------------------------------------------- installed products */

static void clients(const char *what, const char *component, const char *sid, DWORD context, DWORD index)
{
    char product[39] = "untouched", user[128] = "untouched";
    MSIINSTALLCONTEXT found = 0xdead;
    DWORD size = sizeof(user);
    UINT r = enum_clients_ex(component, sid, context, index, product, &found, user, &size);

    if (r && r != ERROR_MORE_DATA) printf("clients %s, context %lu, %lu: %u\n", what, context, index, r);
    else printf("clients %s, context %lu, %lu: %u %s context %d sid '%s' %s\n", what, context, index, r, product, found,
                mask(user), size == strlen(user) ? "size fits" : "other size");
}

static void measure_clients(void)
{
    static const DWORD contexts[] = {0, 1, 2, 4, 7, 8, 15};
    char product[39];
    MSIINSTALLCONTEXT context;
    char user[128];
    DWORD i, j, size;
    UINT r;

    printf("\n== clients of a component\n");
    for (i = 0; i < 4; i++)
    {
        strcpy(product, "untouched");
        r = MsiEnumClientsA(SHARED, i, product);
        printf("MsiEnumClients %lu: %u %s\n", i, r, product);
    }
    for (i = 0; i < 7; i++)
    {
        clients("shared", SHARED, NULL, contexts[i], 0);
        clients("shared, everyone", SHARED, EVERYONE, contexts[i], 0);
    }
    for (j = 0; j < 5; j++) clients("shared", SHARED, NULL, 7, j);
    for (j = 0; j < 5; j++) clients("shared, everyone", SHARED, EVERYONE, 7, j);
    for (j = 0; j < 3; j++) clients("own", OWN, NULL, 4, j);
    clients("own from 1", OWN, NULL, 4, 1);
    clients("unknown", UNKNOWN, NULL, 7, 0);
    clients("unknown", UNKNOWN, NULL, 7, 1);
    clients("bad", "garbage", NULL, 7, 0);
    clients("empty", "", NULL, 7, 0);
    clients("none", NULL, NULL, 7, 0);
    clients("system sid", SHARED, "S-1-5-18", 7, 0);
    clients("system sid", SHARED, "S-1-5-18", 4, 0);
    clients("bad sid", SHARED, "garbage", 7, 0);
    clients("empty sid", SHARED, "", 7, 0);
    r = enum_clients_ex(SHARED, NULL, 4, 0, NULL, NULL, NULL, NULL);
    printf("clients, nothing to return: %u\n", r);
    r = enum_clients_ex(SHARED, NULL, 4, 0, product, &context, user, NULL);
    printf("clients, sid without size: %u\n", r);
    size = 0xdead;
    r = enum_clients_ex(SHARED, NULL, 4, 0, product, &context, NULL, &size);
    printf("clients, only the size of the sid: %u %lu\n", r, size);
    size = 0;
    r = enum_clients_ex(SHARED, NULL, 4, 0, product, &context, user, &size);
    printf("clients, machine, size 0: %u %lu\n", r, size);
    size = 5; strcpy(product, "untouched"); context = 0xdead;
    r = enum_clients_ex(SHARED, NULL, 2, 0, product, &context, user, &size);
    printf("clients, user, size 5: %u %s %s\n", r, size > 5 ? "larger" : "not larger", product);
}

static void measure_products(void)
{
    static const struct { const char *name, *code; } products[] =
        {{"machine", PRODUCT_A}, {"user", PRODUCT_U}, {"unknown", UNKNOWN}, {"bad", "garbage"}, {"empty", ""}, {"none", NULL}};
    DWORD count;
    WORD date;
    BOOL elevated;
    UINT i, r;
    SYSTEMTIME now;
    WORD dos, dostime;
    FILETIME ft;

    printf("\n== elevated and usage\n");
    for (i = 0; i < 6; i++)
    {
        elevated = 0xdead;
        r = MsiIsProductElevatedA(products[i].code, &elevated);
        printf("elevated %s: %u %#x\n", products[i].name, r, elevated);
    }
    GetLocalTime(&now);
    SystemTimeToFileTime(&now, &ft);
    FileTimeToDosDateTime(&ft, &dos, &dostime);
#define USAGE(what, product, feature) \
    count = 0xdeadbeef; date = 0xdead; \
    r = MsiGetFeatureUsageA(product, feature, &count, &date); \
    printf("usage %s: %u count %#lx date %s%#x\n", what, r, count, date == dos ? "today " : "", date == dos ? 0 : date)
    USAGE("installed", PRODUCT_A, "main");
    printf("use feature: %d\n", MsiUseFeatureA(PRODUCT_A, "main"));
    USAGE("used", PRODUCT_A, "main");
    printf("use feature: %d\n", MsiUseFeatureExA(PRODUCT_A, "main", 0, 0));
    USAGE("used twice", PRODUCT_A, "main");
    USAGE("user product", PRODUCT_U, "main");
    USAGE("absent feature", PRODUCT_A, "absent");
    USAGE("unknown feature", PRODUCT_A, "nosuch");
    USAGE("empty feature", PRODUCT_A, "");
    USAGE("no feature", PRODUCT_A, NULL);
    USAGE("unknown product", UNKNOWN, "main");
    USAGE("bad product", "garbage", "main");
    USAGE("no product", NULL, "main");
    r = MsiGetFeatureUsageA(PRODUCT_A, "main", NULL, NULL);
    printf("usage, nothing to return: %u\n", r);
}

static void sources(const char *product, MSIINSTALLCONTEXT context)
{
    static const struct { const char *name; DWORD type; } types[] = {{"net", MSISOURCETYPE_NETWORK}, {"url", MSISOURCETYPE_URL}};
    static const char *properties[] = {"LastUsedSource", "LastUsedType", "PackageName", "MediaPackagePath", "DiskPrompt"};
    char value[1024], label[256], prompt[256];
    DWORD size, size2, i, j, disk;
    UINT r;

    for (i = 0; i < 2; i++)
    {
        printf("    %s:", types[i].name);
        for (j = 0;; j++)
        {
            size = sizeof(value);
            r = MsiSourceListEnumSourcesA(product, NULL, context, MSICODE_PRODUCT | types[i].type, j, value, &size);
            if (r) break;
            printf(" [%s]", mask(value));
        }
        printf(" end %u\n", r);
    }
    printf("    media:");
    for (j = 0;; j++)
    {
        size = sizeof(label); size2 = sizeof(prompt);
        r = MsiSourceListEnumMediaDisksA(product, NULL, context, MSICODE_PRODUCT, j, &disk, label, &size, prompt, &size2);
        if (r) break;
        printf(" [%lu %s;%s]", disk, label, prompt);
    }
    printf(" end %u\n", r);
    for (i = 0; i < 5; i++)
    {
        size = sizeof(value);
        r = MsiSourceListGetInfoA(product, NULL, context, MSICODE_PRODUCT, properties[i], value, &size);
        printf("    %s %u", properties[i], r);
        if (!r) printf(" [%s]", mask(value));
        printf(i == 4 ? "\n" : " ;");
    }
}

static void fill_sources(const char *product, MSIINSTALLCONTEXT context)
{
    static const char *net[] = {"C:\\one\\", "C:\\two", "C:\\three\\"}, *url[] = {"http://one.invalid/", "http://two.invalid"};
    UINT i, r = 0;

    for (i = 0; i < 3; i++) r |= MsiSourceListAddSourceExA(product, NULL, context, MSICODE_PRODUCT | MSISOURCETYPE_NETWORK, net[i], 0);
    for (i = 0; i < 2; i++) r |= MsiSourceListAddSourceExA(product, NULL, context, MSICODE_PRODUCT | MSISOURCETYPE_URL, url[i], 0);
    r |= MsiSourceListAddMediaDiskA(product, NULL, context, MSICODE_PRODUCT, 7, "LABEL7", "prompt 7");
    r |= MsiSourceListAddMediaDiskA(product, NULL, context, MSICODE_PRODUCT, 8, "LABEL8", "prompt 8");
    printf("  filled: %u\n", r);
}

static void measure_sources(const char *name, const char *product, MSIINSTALLCONTEXT context)
{
    UINT (WINAPI *clear_disk)(const char *, const char *, MSIINSTALLCONTEXT, DWORD, DWORD) = (void *)GetProcAddress(msi, "MsiSourceListClearMediaDiskA");
    UINT (WINAPI *clear_all_ex)(const char *, const char *, MSIINSTALLCONTEXT, DWORD) = (void *)GetProcAddress(msi, "MsiSourceListClearAllExA");
    UINT (WINAPI *force_ex)(const char *, const char *, MSIINSTALLCONTEXT, DWORD) = (void *)GetProcAddress(msi, "MsiSourceListForceResolutionExA");
    static const DWORD kinds[] = {0, MSISOURCETYPE_NETWORK, MSISOURCETYPE_URL, MSISOURCETYPE_MEDIA,
                                  MSISOURCETYPE_NETWORK | MSISOURCETYPE_URL, 7, 8, MSICODE_PATCH | MSISOURCETYPE_NETWORK};
    MSIINSTALLCONTEXT other = context == MSIINSTALLCONTEXT_MACHINE ? MSIINSTALLCONTEXT_USERUNMANAGED : MSIINSTALLCONTEXT_MACHINE;
    char last[1024];
    const char *text;
    DWORD size;
    UINT i, r;

#define NET (MSICODE_PRODUCT | MSISOURCETYPE_NETWORK)
#define URL (MSICODE_PRODUCT | MSISOURCETYPE_URL)
#define CLEAR(product, sid, context, options, source) \
    r = MsiSourceListClearSourceA(product, sid, context, options, text = source); \
    printf("  clear source %s, sid %s, context %d, options %#x: %u\n", text ? mask(text) : "null", #sid, context, (UINT)(options), r)

    printf("\n== sources, %s product\n  installed\n", name);
    sources(product, context);
    fill_sources(product, context);
    sources(product, context);

    CLEAR(product, NULL, context, NET, "C:\\nosuch\\");
    CLEAR(product, NULL, context, NET, "C:\\TWO\\");
    sources(product, context);
    CLEAR(product, NULL, context, NET, "C:\\one");
    CLEAR(product, NULL, context, URL, "http://two.invalid");
    CLEAR(product, NULL, context, NET, "http://one.invalid/");
    sources(product, context);
    CLEAR(product, NULL, context, MSICODE_PRODUCT, "C:\\three\\");
    CLEAR(product, NULL, context, MSICODE_PRODUCT | MSISOURCETYPE_MEDIA, "7");
    CLEAR(product, NULL, context, NET | MSISOURCETYPE_URL, "C:\\three\\");
    CLEAR(product, NULL, context, NET, NULL);
    CLEAR(product, NULL, context, NET, "");
    CLEAR(product, NULL, other, NET, "C:\\three\\");
    CLEAR(product, "S-1-5-18", context, NET, "C:\\three\\");
    CLEAR(product, EVERYONE, context, NET, "C:\\three\\");
    CLEAR(product, NULL, 0, NET, "C:\\three\\");
    CLEAR(product, NULL, 7, NET, "C:\\three\\");
    CLEAR(UNKNOWN, NULL, context, NET, "C:\\three\\");
    CLEAR("garbage", NULL, context, NET, "C:\\three\\");
    CLEAR(NULL, NULL, context, NET, "C:\\three\\");
    sources(product, context);

    if (!wine && clear_disk)
    {
        printf("  clear disk 7: %u\n", clear_disk(product, NULL, context, MSICODE_PRODUCT, 7));
        printf("  clear disk 7 again: %u\n", clear_disk(product, NULL, context, MSICODE_PRODUCT, 7));
        printf("  clear disk 0: %u\n", clear_disk(product, NULL, context, MSICODE_PRODUCT, 0));
        printf("  clear disk of unknown product: %u\n", clear_disk(UNKNOWN, NULL, context, MSICODE_PRODUCT, 8));
        printf("  clear disk, options 1: %u\n", clear_disk(product, NULL, context, MSISOURCETYPE_NETWORK, 8));
        sources(product, context);
    }

    size = sizeof(last);
    MsiSourceListGetInfoA(product, NULL, context, MSICODE_PRODUCT, "LastUsedSource", last, &size);
    CLEAR(product, NULL, context, NET, last);
    sources(product, context);

    printf("  force resolution: %u\n", MsiSourceListForceResolutionA(product, NULL, 0));
    printf("  force, reserved 1: %u\n", MsiSourceListForceResolutionA(product, NULL, 1));
    printf("  force, unknown product: %u\n", MsiSourceListForceResolutionA(UNKNOWN, NULL, 0));
    printf("  force, bad product: %u\n", MsiSourceListForceResolutionA("garbage", NULL, 0));
    printf("  force, no product: %u\n", MsiSourceListForceResolutionA(NULL, NULL, 0));
    sources(product, context);
    r = MsiSourceListSetInfoA(product, NULL, context, NET, "LastUsedSource", "C:\\three\\");
    printf("  last used source set: %u\n", r);
    if (!wine && force_ex)
    {
        printf("  force ex: %u\n", force_ex(product, NULL, context, MSICODE_PRODUCT));
        printf("  force ex, options 1: %u\n", force_ex(product, NULL, context, MSISOURCETYPE_NETWORK));
        printf("  force ex, other context: %u\n", force_ex(product, NULL, other, MSICODE_PRODUCT));
        printf("  force ex, unknown: %u\n", force_ex(UNKNOWN, NULL, context, MSICODE_PRODUCT));
        sources(product, context);
    }

    if (clear_all_ex) for (i = 0; i < 8; i++)
    {
        fill_sources(product, context);
        r = clear_all_ex(product, NULL, context, kinds[i]);
        printf("  clear all ex, options %#lx: %u\n", kinds[i], r);
        sources(product, context);
    }
    if (clear_all_ex)
    {
        printf("  clear all ex, other context: %u\n", clear_all_ex(product, NULL, other, MSISOURCETYPE_NETWORK));
        printf("  clear all ex, system sid: %u\n", clear_all_ex(product, "S-1-5-18", context, MSISOURCETYPE_NETWORK));
        printf("  clear all ex, unknown: %u\n", clear_all_ex(UNKNOWN, NULL, context, MSISOURCETYPE_NETWORK));
        printf("  clear all ex, bad: %u\n", clear_all_ex("garbage", NULL, context, MSISOURCETYPE_NETWORK));
        printf("  clear all ex, none: %u\n", clear_all_ex(NULL, NULL, context, MSISOURCETYPE_NETWORK));
    }
    fill_sources(product, context);
    printf("  clear all, reserved 1: %u\n", MsiSourceListClearAllA(product, NULL, 1));
    printf("  clear all, user 'nosuchuser': %u\n", MsiSourceListClearAllA(product, "nosuchuser", 0));
    printf("  clear all, unknown: %u\n", MsiSourceListClearAllA(UNKNOWN, NULL, 0));
    printf("  clear all, bad: %u\n", MsiSourceListClearAllA("garbage", NULL, 0));
    printf("  clear all, none: %u\n", MsiSourceListClearAllA(NULL, NULL, 0));
    sources(product, context);
    printf("  clear all: %u\n", MsiSourceListClearAllA(product, NULL, 0));
    sources(product, context);
    printf("  clear all again: %u\n", MsiSourceListClearAllA(product, NULL, 0));
    r = MsiSourceListAddSourceExA(product, NULL, context, NET, "C:\\one\\", 0);
    printf("  add after clear all: %u\n", r);
    sources(product, context);
}

static UINT install(const char *file)
{
    char path[MAX_PATH + 32];
    sprintf(path, "%s\\%s", dir, file);
    return MsiInstallProductA(path, "");
}

static void uninstall(BOOL quiet)
{
    static const char *products[] = {PRODUCT_A, PRODUCT_B, PRODUCT_U};
    UINT i, r;

    for (i = 0; i < 3; i++)
    {
        if (MsiQueryProductStateA(products[i]) == INSTALLSTATE_UNKNOWN) { if (!quiet) printf("not installed: %u\n", i); continue; }
        r = MsiConfigureProductA(products[i], INSTALLLEVEL_DEFAULT, INSTALLSTATE_ABSENT);
        printf("removed %u: %u, state %d\n", i, r, MsiQueryProductStateA(products[i]));
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    GetCurrentDirectoryA(sizeof(dir), dir);
    msi = GetModuleHandleA("msi.dll");
    wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != NULL;
    /* winum-11.23-2 crashes in some calls and does not have others; with MSI_STUBS_ALL set they are tried too */
    if (GetEnvironmentVariableA("MSI_STUBS_ALL", NULL, 0)) wine = FALSE;
    enum_clients_ex = (void *)GetProcAddress(msi, "MsiEnumClientsExA");
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);

    printf("msi measure, %u bits\n", (UINT)sizeof(void *) * 8);
    measure_queries();
    measure_last_error();
    measure_package();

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

    measure_clients();
    measure_products();
    measure_sources("machine", PRODUCT_A, MSIINSTALLCONTEXT_MACHINE);
    measure_sources("user", PRODUCT_U, MSIINSTALLCONTEXT_USERUNMANAGED);

    printf("\n== end\n");
    uninstall(FALSE);
    DeleteFileA("a.msi"); DeleteFileA("b.msi"); DeleteFileA("u.msi");
    DeleteFileA("files\\shared.txt"); DeleteFileA("files\\own.txt");
    RemoveDirectoryA("files");
    printf("done\n");
    return 0;
}
