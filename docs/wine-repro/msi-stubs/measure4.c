/* MEASURE: the record of the last error, and what the costing says about the
 * space on a disk. Prints facts only, there are no expected values in here.
 *
 * It installs nothing that stays: the packages ask for more space than there
 * is, or for files that do not exist. Run it as administrator in a VM, in an
 * empty folder of its own. The folder is printed as <dir>.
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

#define PRODUCT "{5A0C1D15-3B77-4E0A-9C51-0D8E6F2A7B06}"
#define PACKAGE "{5A0C1D35-3B77-4E0A-9C51-0D8E6F2A7B26}"

static char dir[MAX_PATH];
static HMODULE msi;
static BOOL wine;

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


static void write_file(const char *name, DWORD size)
{
    HANDLE file = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    SetFilePointer(file, size, NULL, FILE_BEGIN);
    SetEndOfFile(file);
    CloseHandle(file);
}

static void write_text(const char *name, const char *text)
{
    FILE *file = fopen(name, "wb");
    fputs(text, file);
    fclose(file);
}

/* -------------------------------------------------------------- last error */

static void print_record(MSIHANDLE record)
{
    char text[600];
    DWORD size, i, count = MsiRecordGetFieldCount(record);

    if (count == (DWORD)-1) { printf("no record"); return; }
    printf("%lu fields", count);
    for (i = 0; i <= count; i++)
    {
        size = sizeof(text);
        if (MsiRecordIsNull(record, i)) printf(" | null");
        else if (!MsiRecordGetStringA(record, i, text, &size)) printf(" | %s", *text ? mask(text) : "''");
        if (MsiRecordGetInteger(record, i) != MSI_NULL_INTEGER) printf(" (int)");
    }
}

static void last_error(const char *what, UINT result)
{
    MSIHANDLE record = MsiGetLastErrorRecord();

    printf(" %s -> %u: ", what, result);
    if (!record) { printf("none\n"); return; }
    print_record(record);
    printf("\n");
    MsiCloseHandle(record);
}

static MSIHANDLE db;

static void query(const char *sql, MSIHANDLE params)
{
    MSIHANDLE view = 0;
    char what[600];
    UINT r;

    MsiGetLastErrorRecord();
    r = MsiDatabaseOpenViewA(db, sql, &view);
    if (r) { sprintf(what, "open    %.500s", sql); last_error(what, r); return; }
    r = MsiViewExecute(view, params);
    sprintf(what, "execute %.500s", sql); last_error(what, r);
    MsiCloseHandle(view);
}

static void set_error(void)
{
    MSIHANDLE view;
    MsiDatabaseOpenViewA(db, "SELECT nonsense", &view);
}

static DWORD WINAPI error_thread(void *arg)
{
    if (arg) set_error();
    else last_error("read in another thread", 0);
    return 0;
}

static void in_thread(void *arg)
{
    HANDLE thread = CreateThread(NULL, 0, error_thread, arg, 0, NULL);
    WaitForSingleObject(thread, 20000);
    CloseHandle(thread);
}

static void measure_queries(void)
{
    static const char *queries[] =
    {
        "", " ", "nonsense", "SELECT", "SELECT `K`", "SELECT `K` FROM", "SELECT `K`, FROM `T`", "SELECT * FROM `T` garbage",
        "SELECT * FROM `T` WHERE", "SELECT * FROM `T` WHERE `K`", "SELECT * FROM `T` WHERE `K` =", "SELECT * FROM `T` WHERE `K` = 5",
        "SELECT * FROM `T` WHERE `N` = 'a'", "SELECT * FROM `T` WHERE `Q` = 5", "SELECT * FROM `T` WHERE `T`.`Q` = 5",
        "SELECT * FROM `T` WHERE `X`.`K` = 'a'", "SELECT * FROM `T` WHERE `K` = 'a", "SELECT * FROM `T` WHERE `O` = 'a'",
        "SELECT * FROM `T` WHERE (`K` = 'a'", "SELECT * FROM `T` ORDER BY `Q`", "SELECT `Q`, `R` FROM `T`", "SELECT `T`.`Q` FROM `T`",
        "SELECT `X`.`K` FROM `T`", "SELECT * FROM `Missing`", "SELECT * FROM `T`, `Missing`", "SELECT * FROM `Missing`, `Missing2`",
        "SELECT * FROM `T`, `T`", "SELECT `K` FROM `T`, `U`", "SELECT * FROM `T`, `U`",
        "SELECT * FROM `T` WHERE `K` = ?",
        "INSERT INTO `Missing` (`K`) VALUES ('a')", "INSERT INTO `T` (`Q`) VALUES ('a')", "INSERT INTO `T` (`K`, `N`) VALUES ('b')",
        "INSERT INTO `T` (`K`) VALUES ('b', 'c')", "INSERT INTO `T` (`K`) VALUES (NULL)", "INSERT INTO `T` (`N`) VALUES (1)",
        "INSERT INTO `T` (`K`) VALUES ('')", "INSERT INTO `T` (`K`) VALUES (5)", "INSERT INTO `T` (`K`, `N`) VALUES ('b', 'c')",
        "INSERT INTO `T` (`K`, `N`) VALUES ('b', 99999)", "INSERT INTO `T` (`K`) VALUES ('a')",
        "INSERT INTO `T` (`K`, `R`) VALUES ('long', '123456789')", "INSERT INTO `T` (`K`, `K`) VALUES ('x', 'y')",
        "INSERT INTO `U` (`K`) VALUES ('a')", "INSERT INTO `T` `K` VALUES ('a')",
        "UPDATE `Missing` SET `K` = 'a'", "UPDATE `T` SET `Q` = 'a'", "UPDATE `T` SET `K` = 'z'", "UPDATE `T` SET `N` = 'z'",
        "UPDATE `T` SET `N` = 1 WHERE `Q` = 1", "UPDATE `T` SET",
        "DELETE FROM `Missing`", "DELETE FROM `T` WHERE `Q` = 1", "DELETE `T`",
        "CREATE TABLE `T` (`K` CHAR(8) NOT NULL PRIMARY KEY `K`)", "CREATE TABLE `N` (`K` CHAR(8) NOT NULL)",
        "CREATE TABLE `N` (`K` CHAR(8) NOT NULL PRIMARY KEY `Q`)", "CREATE TABLE `N` (`K` FOO NOT NULL PRIMARY KEY `K`)",
        "CREATE TABLE `N` (`K` CHAR(8) NOT NULL, `K` SHORT PRIMARY KEY `K`)", "CREATE TABLE `N` (`K` CHAR(8) NOT NULL PRIMARY KEY `K`",
        "CREATE TABLE `N` ()", "CREATE TABLE `N`", "CREATE TABLE `_Tables` (`K` CHAR(8) NOT NULL PRIMARY KEY `K`)",
        "ALTER TABLE `Missing` HOLD", "ALTER TABLE `T` ADD `K` SHORT", "ALTER TABLE `T` ADD `W` FOO", "ALTER TABLE `T` DROP `K`", "ALTER TABLE `T` FREE",
        "DROP TABLE `Missing`", "DROP TABLE `T` garbage", "DROP `T`", "INSERT INTO `_Tables` (`Name`) VALUES ('T')",
        "SELECT * FROM `T`",
    };
    MSIHANDLE record;
    UINT i;

    printf("\n== last error: queries\n");
    for (i = 0; i < sizeof(queries) / sizeof(queries[0]); i++) query(queries[i], 0);
    record = MsiCreateRecord(1);
    MsiRecordSetStringA(record, 1, "text");
    printf(" with a text as parameter:\n");
    query("SELECT * FROM `T` WHERE `N` = ?", record);
    query("SELECT * FROM `T` WHERE `K` = ? AND `N` = ?", record);
    query("INSERT INTO `T` (`N`) VALUES (?)", record);
    query("INSERT INTO `T` (`K`, `N`) VALUES ('p', ?)", record);
    MsiCloseHandle(record);
}

static void measure_views(void)
{
    MSIHANDLE view, record, other;
    UINT r;

    printf("\n== last error: views\n");
    MsiGetLastErrorRecord();
    MsiDatabaseOpenViewA(db, "SELECT * FROM `T`", &view);
    r = MsiViewFetch(view, &record); last_error("fetch before execute", r);
    r = MsiViewGetColumnInfo(view, 7, &record); last_error("column info 7", r);
    MsiViewExecute(view, 0);
    r = MsiViewFetch(view, &record); last_error("fetch", r);
    r = MsiViewModify(view, 99, record); last_error("modify 99", r);
    r = MsiViewModify(view, MSIMODIFY_INSERT, 0); last_error("modify without a record", r);
    r = MsiViewModify(view, MSIMODIFY_INSERT, record); last_error("insert the same again", r);
    r = MsiViewModify(view, MSIMODIFY_VALIDATE_NEW, record); last_error("validate new", r);
    MsiRecordSetStringA(record, 1, "nokey");
    r = MsiViewModify(view, MSIMODIFY_UPDATE, record); last_error("update with another key", r);
    r = MsiViewModify(view, MSIMODIFY_REFRESH, record); last_error("refresh with another key", r);
    MsiRecordSetStringA(record, 1, NULL);
    r = MsiViewModify(view, MSIMODIFY_INSERT, record); last_error("insert a null key", r);
    MsiCloseHandle(record);
    r = MsiViewFetch(view, &record); last_error("fetch at the end", r);
    MsiCloseHandle(view);
    r = MsiViewExecute(view, 0); last_error("execute a closed view", r);
    MsiDatabaseOpenViewA(db, "SELECT * FROM `T`", &view);
    r = MsiDatabaseOpenViewA(db, NULL, &other); last_error("open null", r);
    r = MsiDatabaseOpenViewA(0xdead, "SELECT * FROM `T`", &other); last_error("open, bad database", r);
    MsiCloseHandle(view);

}

static void measure_databases(void)
{
    MSIHANDLE record, other, info;
    UINT r;

    printf("\n== last error: databases\n");
    r = MsiDatabaseImportA(db, "no-such-dir", "x.idt"); last_error("import, no folder", r);
    r = MsiDatabaseImportA(db, dir, "x.idt"); last_error("import, no file", r);
    r = MsiDatabaseExportA(db, "Missing", dir, "x.idt"); last_error("export, no table", r);
    r = MsiDatabaseExportA(db, "T", "no-such-dir", "x.idt"); last_error("export, no folder", r);
    r = MsiDatabaseGetPrimaryKeysA(db, "Missing", &record); last_error("primary keys, no table", r);
    r = MsiDatabaseIsTablePersistentA(db, "Missing"); last_error("persistent, no table", r);
    r = MsiDatabaseApplyTransformA(db, "no-such.mst", 0); last_error("transform, no file", r);
    write_text("bad.mst", "garbage"); r = MsiDatabaseApplyTransformA(db, "bad.mst", 0); last_error("transform, garbage", r);
    r = MsiGetSummaryInformationA(db, NULL, 2, &info); last_error("summary", r);
    r = MsiSummaryInfoSetPropertyA(info, 15, VT_LPSTR, 0, NULL, "x"); last_error("summary, wrong type", r);
    r = MsiSummaryInfoSetPropertyA(info, 99, VT_I4, 0, NULL, NULL); last_error("summary, property 99", r);
    MsiCloseHandle(info);
    r = MsiGetSummaryInformationA(0, "no-such.msi", 0, &info); last_error("summary, no file", r);
    r = MsiOpenDatabaseA("no-such.msi", MSIDBOPEN_READONLY, &other); last_error("database, no file", r);
    r = MsiOpenDatabaseA("no-such.msi", MSIDBOPEN_TRANSACT, &other); last_error("database, no file, transact", r);
    r = MsiOpenDatabaseA("bad.mst", MSIDBOPEN_READONLY, &other); last_error("database, garbage", r);
    r = MsiOpenDatabaseA("no-such-dir\\x.msi", MSIDBOPEN_CREATE, &other); last_error("database, no folder", r);
    r = MsiDatabaseCommit(db); last_error("commit", r);
    if (!MsiOpenDatabaseA("error.msi", MSIDBOPEN_READONLY, &other))
    {
        r = MsiDatabaseCommit(other); last_error("commit read only", r);
        r = MsiGetSummaryInformationA(other, NULL, 2, &info); last_error("summary of read only", r);
        MsiCloseHandle(info);
        r = MsiDatabaseMergeA(db, other, NULL); last_error("merge the same", r);
        r = MsiDatabaseMergeA(db, db, NULL); last_error("merge itself", r);
        MsiCloseHandle(other);
    }

}

static void measure_records(void)
{
    MSIHANDLE record, other;
    char text[64];
    DWORD size;
    UINT r;

    printf("\n== last error: records\n");
    write_text("bad.mst", "garbage");
    record = MsiCreateRecord(2);
    r = MsiRecordSetStreamA(record, 1, "no-such.bin"); last_error("stream, no file", r);
    r = MsiRecordSetStreamA(record, 9, "bad.mst"); last_error("stream, field 9", r);
    r = MsiRecordSetStreamA(record, 1, "no-such-dir\\x.bin"); last_error("stream, no folder", r);
    r = MsiRecordSetStringA(record, 9, "x"); last_error("string, field 9", r);
    size = sizeof(text); r = MsiRecordReadStream(record, 2, text, &size); last_error("read, no stream", r);
    r = MsiRecordSetInteger(record, 9, 1); last_error("integer, field 9", r);
    size = 1; MsiRecordSetStringA(record, 2, "long"); r = MsiRecordGetStringA(record, 2, text, &size); last_error("string, more data", r);
    MsiCloseHandle(record);
    r = MsiQueryProductStateA("x"); last_error("product state of x", r);
    r = MsiInstallProductA("no-such.msi", NULL); last_error("install, no file", r);
    r = MsiInstallProductA("bad.mst", NULL); last_error("install garbage", r);
    r = MsiOpenPackageA("no-such.msi", &other); last_error("open package, no file", r);
    DeleteFileA("bad.mst");
}

static void measure_imports(void)
{
    UINT r;

    printf("\n== last error: files to import\n");
    write_text("bad1.idt", "garbage"); r = MsiDatabaseImportA(db, dir, "bad1.idt"); last_error("import garbage", r);
    write_text("bad2.idt", ""); r = MsiDatabaseImportA(db, dir, "bad2.idt"); last_error("import empty", r);
    write_text("bad3.idt", "A\tB\r\ns72\tz9\r\nI\tA\r\nx\ty\r\n"); r = MsiDatabaseImportA(db, dir, "bad3.idt"); last_error("import a bad type", r);
    write_text("bad4.idt", "A\tB\r\ns72\ti2\r\nI\tA\r\nx\ty\r\n"); r = MsiDatabaseImportA(db, dir, "bad4.idt"); last_error("import text for a number", r);
    write_text("bad5.idt", "A\tB\r\ns72\ti2\r\nJ\tA\r\nx\t1\r\nx\t2\r\n"); r = MsiDatabaseImportA(db, dir, "bad5.idt"); last_error("import a key twice", r);
    write_text("bad6.idt", "A\tB\r\ns72\ti2\r\nL\tA\r\nx\r\n"); r = MsiDatabaseImportA(db, dir, "bad6.idt"); last_error("import a short row", r);
    write_text("bad7.idt", "A\tB\r\ns72\ti2\r\nM\tQ\r\nx\t1\r\n"); r = MsiDatabaseImportA(db, dir, "bad7.idt"); last_error("import, unknown key", r);
    DeleteFileA("bad1.idt"); DeleteFileA("bad2.idt"); DeleteFileA("bad3.idt"); DeleteFileA("bad4.idt");
    DeleteFileA("bad5.idt"); DeleteFileA("bad6.idt"); DeleteFileA("bad7.idt");
}

static void measure_keeping(void)
{
    MSIHANDLE record, view, other;
    char text[600];
    DWORD size;
    UINT r;

    printf("\n== what keeps the error\n");
#define AFTER(name, call) set_error(); r = call; last_error("after " name, r)
    AFTER("nothing", 0);
    AFTER("MsiCreateRecord", !(record = MsiCreateRecord(1)));
    AFTER("MsiRecordSetInteger", MsiRecordSetInteger(record, 1, 1));
    AFTER("MsiRecordGetInteger", MsiRecordGetInteger(record, 1));
    AFTER("MsiRecordSetString", MsiRecordSetStringA(record, 1, "a"));
    AFTER("MsiRecordGetFieldCount", MsiRecordGetFieldCount(record));
    AFTER("MsiRecordIsNull", MsiRecordIsNull(record, 1));
    AFTER("MsiRecordSetStream that fails", MsiRecordSetStreamA(record, 1, "no-such.bin"));
    AFTER("MsiCloseHandle", MsiCloseHandle(record));
    AFTER("MsiCloseHandle of a bad handle", MsiCloseHandle(0xdead));
    AFTER("MsiQueryProductState", MsiQueryProductStateA(PRODUCT));
    AFTER("MsiSetInternalUI", MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL));
    AFTER("MsiDatabaseIsTablePersistent", MsiDatabaseIsTablePersistentA(db, "T"));
    AFTER("MsiDatabaseGetPrimaryKeys", MsiDatabaseGetPrimaryKeysA(db, "T", &record));
    MsiCloseHandle(record);
    AFTER("MsiDatabaseCommit", MsiDatabaseCommit(db));
    AFTER("MsiGetDatabaseState", MsiGetDatabaseState(db));
    AFTER("MsiGetSummaryInformation", MsiGetSummaryInformationA(db, NULL, 0, &other));
    AFTER("MsiSummaryInfoGetPropertyCount", MsiSummaryInfoGetPropertyCount(other, (UINT *)&size));
    MsiCloseHandle(other);
    AFTER("MsiOpenDatabase", MsiOpenDatabaseA("other.msi", MSIDBOPEN_CREATE, &other));
    AFTER("MsiDatabaseOpenView of another database", MsiDatabaseOpenViewA(other, "SELECT * FROM `_Tables`", &view));
    MsiCloseHandle(view); MsiCloseHandle(other);
    MsiDatabaseOpenViewA(db, "SELECT * FROM `T`", &view);
    AFTER("MsiViewGetError", MsiViewGetErrorA(view, text, NULL));
    AFTER("MsiViewExecute", MsiViewExecute(view, 0));
    AFTER("MsiViewGetColumnInfo", MsiViewGetColumnInfo(view, MSICOLINFO_NAMES, &record));
    MsiCloseHandle(record);
    AFTER("MsiViewFetch", MsiViewFetch(view, &record));
    MsiCloseHandle(record);
    AFTER("MsiViewFetch at the end", MsiViewFetch(view, &record));
    AFTER("MsiViewClose", MsiViewClose(view));
    MsiCloseHandle(view);

}

static void measure_threads(void)
{
    MSIHANDLE error, view;
    char text[600];
    DWORD size;
    UINT r;

    printf("\n== threads and handles\n");
    set_error(); in_thread(NULL); last_error("then here", 0);
    in_thread((void *)1); last_error("error of another thread", 0);
    set_error(); error = MsiGetLastErrorRecord();
    r = MsiFormatRecordA(0, error, NULL, NULL); printf(" format without buffer: %u\n", r);
    size = sizeof(text); r = MsiFormatRecordA(0, error, text, &size); printf(" format: %u [%s]\n", r, mask(text));
    r = MsiRecordSetStringA(error, 3, "changed"); printf(" change it: %u\n", r);
    set_error(); MsiCloseHandle(error); last_error("after closing the older record", 0);
    MsiDatabaseOpenViewA(db, "SELECT nonsense", &view); set_error();
    MsiDatabaseOpenViewA(db, "SELECT * FROM `Missing`", &view); last_error("two errors", 0); last_error("second read", 0);
}

/* -------------------------------------------------------------- disk space */

struct part { const char *name; int count, size, attributes; };

static ULONGLONG free_space(void)
{
    ULARGE_INTEGER value;
    GetDiskFreeSpaceExA(dir, &value, NULL, NULL);
    return value.QuadPart;
}

static void create_disk_package(const char *name, const struct part *parts, UINT count, const char *extra[])
{
    char sql[512];
    MSIHANDLE db = create_package(name, PRODUCT, PACKAGE);
    UINT i, seq = 1;
    int j;

    if (!db) return;
    run(db, "INSERT INTO `Property` (`Property`, `Value`) VALUES ('PRIMARYFOLDER', 'TARGETDIR')");
    for (i = 0; i < count; i++)
    {
        const struct part *p = &parts[i];
        sprintf(sql, "INSERT INTO `Feature` (`Feature`, `Display`, `Level`, `Attributes`) VALUES ('%s', %u, 1, 0)", p->name, i + 1);
        run(db, sql);
        sprintf(sql, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('c_%s', '{5A0C1D42-3B77-4E0A-9C51-0D8E6F2A7D%02X}', 'TARGETDIR', %d, '%s0')", p->name, i, p->attributes, p->name);
        run(db, sql);
        sprintf(sql, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('%s', 'c_%s')", p->name, p->name);
        run(db, sql);
        for (j = 0; j < p->count; j++, seq++)
        {
            sprintf(sql, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('%s%d', 'c_%s', '%s%d', %d, 8192, %u)", p->name, j, p->name, p->name, j, p->size, seq);
            run(db, sql);
        }
    }
    while (extra && *extra) run(db, *extra++);
    MsiDatabaseCommit(db);
    MsiCloseHandle(db);
}

static MSIHANDLE open_package(const char *name, const char *target)
{
    char path[MAX_PATH + 32];
    MSIHANDLE package = 0;
    UINT r;

    sprintf(path, "%s\\%s", dir, name);
    if ((r = MsiOpenPackageA(path, &package))) { printf(" open package: %u\n", r); return 0; }
    if (!target) { sprintf(path, "%s\\target", dir); target = path; }
    r = MsiSetPropertyA(package, "TARGETDIR", target);
    return package;
}

static void state(MSIHANDLE package, const char *when)
{
    static const char *names[] = {"OutOfDiskSpace", "OutOfNoRbDiskSpace", "CostingComplete", "PrimaryVolumePath",
        "PrimaryVolumeSpaceRequired", "PrimaryVolumeSpaceAvailable", "PrimaryVolumeSpaceRemaining"};
    HRESULT (WINAPI *verify)(MSIHANDLE) = (void *)GetProcAddress(msi, "MsiVerifyDiskSpace");
    LONGLONG number, expect;
    char value[64];
    DWORD size;
    UINT i;

    printf(" %s: ", when);
    if (!wine && verify) printf("verify %#lx;", verify(package));
    for (i = 0; i < 7; i++)
    {
        size = sizeof(value); value[0] = 0;
        MsiGetPropertyA(package, names[i], value, &size);
        if (i < 5) { printf(" %s '%s'", names[i], value); continue; }
        if (!*value) { printf(" %s ''", names[i]); continue; }
        /* the free space is not the same twice */
        number = _atoi64(value);
        expect = free_space() / 512;
        if (i == 6)
        {
            size = sizeof(value); value[0] = 0;
            MsiGetPropertyA(package, "PrimaryVolumeSpaceRequired", value, &size);
            expect -= _atoi64(value);
        }
        expect -= number;
        printf(" %s %s", names[i], expect > -200000 && expect < 200000 ? "as expected" : number < 0 ? "other, negative" : "other");
    }
    printf("\n");
}

static void costs(MSIHANDLE package, const char *component, INSTALLSTATE wanted)
{
    char drive[16];
    int cost, temp;
    DWORD i, size;
    UINT r;

    printf("  cost of %s, state %d:", component ? component : "(null)", wanted);
    for (i = 0; i < 4; i++)
    {
        size = sizeof(drive); drive[0] = 0; cost = temp = -1;
        r = MsiEnumComponentCostsA(package, component, i, wanted, drive, &size, &cost, &temp);
        if (r) { printf(" end %u", r); break; }
        /* the installer's own part is not the same on each computer */
        if (component && *component) printf(" [%s %d %d]", drive, cost, temp);
        else printf(" [%s %s %s]", drive, cost ? "some" : "0", temp ? "some" : "0");
    }
    printf("\n");
}

static UINT act(MSIHANDLE package, const char *action)
{
    UINT r = MsiDoActionA(package, action);
    printf(" %s: %u\n", action, r);
    return r;
}

static void cost_all(MSIHANDLE package)
{
    act(package, "CostInitialize"); act(package, "FileCost"); act(package, "CostFinalize");
}

static int reply, asked;

static INT CALLBACK handler(void *context, UINT type, MSIHANDLE record)
{
    UINT kind = type & 0xff000000;

    if (kind == INSTALLMESSAGE_PROGRESS || kind == INSTALLMESSAGE_ACTIONSTART || kind == INSTALLMESSAGE_ACTIONDATA ||
        kind == INSTALLMESSAGE_COMMONDATA || kind == INSTALLMESSAGE_INFO || kind == 0x1a000000 || kind == 0x1b000000) return 0;
    printf("   message %#x ", type);
    if (record) print_record(record);
    if (kind == INSTALLMESSAGE_OUTOFDISKSPACE && asked++ < 3) { printf(" -> %d\n", reply); return reply; }
    printf("\n");
    return kind == INSTALLMESSAGE_OUTOFDISKSPACE ? IDCANCEL : 0;
}

static void measure_disk(void)
{
    static const struct part sizes[] = {{"s0",1,0}, {"s1",1,1}, {"s511",1,511}, {"s512",1,512}, {"s513",1,513}, {"s4096",1,4096},
        {"s4097",1,4097}, {"three",3,100}, {"source",1,5000,1}, {"both",1,5000,2}, {"max",1,2147483647}, {"max2",2,2147483647}};
    static const struct part existing[] = {{"same",1,5000}, {"grow",1,50000}, {"shrink",1,100}};
    static const char *reserve[] = {
        "CREATE TABLE `ReserveCost` (`ReserveKey` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `ReserveFolder` CHAR(72), `ReserveLocal` LONG NOT NULL, `ReserveSource` LONG NOT NULL PRIMARY KEY `ReserveKey`)",
        "INSERT INTO `ReserveCost` (`ReserveKey`, `Component_`, `ReserveFolder`, `ReserveLocal`, `ReserveSource`) VALUES ('r', 'c_a', 'TARGETDIR', 5000, 9000)", NULL};
    struct part both[] = {{"a",1,100,2}};
    MSIHANDLE package;
    char path[MAX_PATH + 32];
    UINT i, r;
    int cost;

    CreateDirectoryA("target", NULL);
    printf("\n== costs of files\n");
    create_disk_package("disk.msi", sizes, sizeof(sizes) / sizeof(sizes[0]), NULL);
    if ((package = open_package("disk.msi", NULL)))
    {
        state(package, "opened");
        act(package, "InstallValidate");
        cost_all(package);
        for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
        {
            sprintf(path, "c_%s", sizes[i].name);
            costs(package, path, INSTALLSTATE_LOCAL);
            r = MsiGetFeatureCostA(package, sizes[i].name, MSICOSTTREE_SELFONLY, INSTALLSTATE_LOCAL, &cost);
            printf("  feature %s: %u %d\n", sizes[i].name, r, cost);
        }
        costs(package, "c_both", INSTALLSTATE_SOURCE); costs(package, "c_both", INSTALLSTATE_ABSENT); costs(package, "c_s1", INSTALLSTATE_ABSENT);
        costs(package, "", INSTALLSTATE_LOCAL); costs(package, NULL, INSTALLSTATE_LOCAL);
        MsiCloseHandle(package);
    }

    printf("\n== files that exist\n");
    write_file("target\\same0", 5000); write_file("target\\grow0", 5000); write_file("target\\shrink0", 50000);
    create_disk_package("disk.msi", existing, 3, NULL);
    if ((package = open_package("disk.msi", NULL)))
    {
        cost_all(package);
        costs(package, "c_same", INSTALLSTATE_LOCAL); costs(package, "c_grow", INSTALLSTATE_LOCAL); costs(package, "c_shrink", INSTALLSTATE_LOCAL);
        state(package, "costed");
        MsiCloseHandle(package);
    }
    DeleteFileA("target\\same0"); DeleteFileA("target\\grow0"); DeleteFileA("target\\shrink0");

    printf("\n== reserved\n");
    create_disk_package("disk.msi", both, 1, reserve);
    if ((package = open_package("disk.msi", NULL)))
    {
        cost_all(package);
        costs(package, "c_a", INSTALLSTATE_LOCAL); costs(package, "c_a", INSTALLSTATE_SOURCE);
        MsiCloseHandle(package);
    }

    DeleteFileA("disk.msi"); RemoveDirectoryA("target");
}

static struct part big[] = {{"huge",400,2147000000}, {"small",1,5}};

static void measure_space(void)
{
    static const char *modes[] = {NULL, "P", "D", "F"};
    MSIHANDLE package;
    char path[MAX_PATH + 32];
    DWORD size = 16;
    UINT i, r;

    CreateDirectoryA("target", NULL);
    big[0].count = (int)((free_space() - 3000000000u) / big[0].size);
    printf("\n== nearly all of the free space\n");
    create_disk_package("disk.msi", big, 2, NULL);
    if ((package = open_package("disk.msi", NULL)))
    {
        cost_all(package);
        act(package, "InstallValidate");
        printf(" OutOfDiskSpace after it: "); path[0] = 0; MsiGetPropertyA(package, "OutOfDiskSpace", path, &size); printf("'%s'\n", path);
        MsiCloseHandle(package);
    }

    big[0].count = 400;
    printf("\n== too much, 800 GB\n");
    create_disk_package("disk.msi", big, 2, NULL);
    for (i = 0; i < 4; i++)
    {
        if (!(package = open_package("disk.msi", NULL))) continue;
        if (modes[i]) MsiSetPropertyA(package, "PROMPTROLLBACKCOST", modes[i]);
        printf(" PROMPTROLLBACKCOST %s\n", modes[i] ? modes[i] : "not set");
        cost_all(package);
        state(package, "costed");
        act(package, "InstallValidate");
        state(package, "validated");
        last_error("InstallValidate", 0);
        if (!i)
        {
            costs(package, "c_huge", INSTALLSTATE_LOCAL);
            r = MsiSetFeatureStateA(package, "huge", INSTALLSTATE_ABSENT); printf(" absent: %u\n", r);
            state(package, "absent");
            act(package, "InstallValidate");
            state(package, "validated");
            r = MsiSetFeatureStateA(package, "huge", INSTALLSTATE_LOCAL); printf(" local: %u\n", r);
            state(package, "local again");
            sprintf(path, "%s\\target\\sub", dir);
            r = MsiSetTargetPathA(package, "TARGETDIR", path); printf(" target path: %u\n", r);
            state(package, "moved");
            r = MsiSetFeatureStateA(package, "huge", INSTALLSTATE_ADVERTISED); printf(" advertised: %u\n", r);
            act(package, "InstallValidate");
            act(package, "CostFinalize");
            state(package, "costed again");
        }
        MsiCloseHandle(package);
    }

    printf("\n== a drive that does not exist\n");
    for (i = 'Q'; i <= 'Z' && (GetLogicalDrives() & (1 << (i - 'A'))); i++) ;
    sprintf(path, "%c:\\winum", i);
    if ((package = open_package("disk.msi", path)))
    {
        cost_all(package);
        act(package, "InstallValidate");
        MsiCloseHandle(package);
    }

    DeleteFileA("disk.msi"); RemoveDirectoryA("target\\sub"); RemoveDirectoryA("target");
}

static void measure_messages(void)
{
    static const int replies[] = {0, IDOK, IDCANCEL, IDABORT, IDRETRY, IDIGNORE, -1};
    INSTALLUI_HANDLER_RECORD old;
    char path[MAX_PATH + 32];
    UINT i, r;

    CreateDirectoryA("target", NULL);
    create_disk_package("disk.msi", big, 2, NULL);
    printf("\n== messages\n");
    MsiSetExternalUIRecord(handler, 0x7fffffff, NULL, &old);
    sprintf(path, "TARGETDIR=\"%s\\target\"", dir);
    for (i = 0; i < sizeof(replies) / sizeof(replies[0]); i++)
    {
        reply = replies[i]; asked = 0;
        printf(" answer %d\n", reply);
        r = MsiInstallProductA("disk.msi", path);
        printf(" install: %u, asked %d times\n", r, asked);
        if (MsiQueryProductStateA(PRODUCT) != INSTALLSTATE_UNKNOWN) { printf("! installed\n"); MsiConfigureProductA(PRODUCT, 0, INSTALLSTATE_ABSENT); }
    }
    MsiSetExternalUIRecord(old, 0, NULL, NULL);
    sprintf(path, "TARGETDIR=\"%s\\target\" ADDLOCAL=small", dir);
    r = MsiInstallProductA("disk.msi", path); printf(" only the small feature, whose file is missing: %u\n", r);
    if (MsiQueryProductStateA(PRODUCT) != INSTALLSTATE_UNKNOWN) { printf("! installed\n"); MsiConfigureProductA(PRODUCT, 0, INSTALLSTATE_ABSENT); }
    DeleteFileA("disk.msi");
    RemoveDirectoryA("target\\sub"); RemoveDirectoryA("target");
}

static void new_database(void)
{
    if (db) MsiCloseHandle(db);
    MsiOpenDatabaseA("error.msi", MSIDBOPEN_CREATE, &db);
    run(db, "CREATE TABLE `T` (`K` CHAR(8) NOT NULL, `N` SHORT, `R` CHAR(4), `O` OBJECT PRIMARY KEY `K`)");
    run(db, "CREATE TABLE `U` (`K` CHAR(8) NOT NULL, `M` LONG PRIMARY KEY `K`)");
    run(db, "INSERT INTO `T` (`K`, `N`) VALUES ('a', 1)");
    run(db, "INSERT INTO `U` (`K`, `M`) VALUES ('a', 1)");
}

/* InstallValidate makes Windows look at the files */
static void measure_costs(void)
{
    static const struct part sizes[] = {{"s0",1,0}, {"s1",1,1}, {"s4096",1,4096}, {"s4097",1,4097}, {"three",3,100},
        {"source",1,5000,1}, {"both",1,5000,2}, {"max",1,2147483647}, {"max2",2,2147483647},
        {"same",1,5000}, {"grow",1,50000}, {"shrink",1,100}, {"a",1,100,2}, {"off",1,5000}};
    static const char *reserve[] = {
        "CREATE TABLE `ReserveCost` (`ReserveKey` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `ReserveFolder` CHAR(72), `ReserveLocal` LONG NOT NULL, `ReserveSource` LONG NOT NULL PRIMARY KEY `ReserveKey`)",
        "INSERT INTO `ReserveCost` (`ReserveKey`, `Component_`, `ReserveFolder`, `ReserveLocal`, `ReserveSource`) VALUES ('r', 'c_a', 'TARGETDIR', 5000, 9000)",
        "UPDATE `Component` SET `Condition` = '0' WHERE `Component` = 'c_off'", NULL};
    static const INSTALLSTATE states[] = {INSTALLSTATE_LOCAL, INSTALLSTATE_SOURCE, INSTALLSTATE_ABSENT, INSTALLSTATE_ADVERTISED};
    MSIHANDLE package;
    char name[64];
    UINT i, j, r;
    int cost;

    printf("\n== costs after InstallValidate\n");
    CreateDirectoryA("target", NULL);
    write_file("target\\same0", 5000); write_file("target\\grow0", 5000); write_file("target\\shrink0", 50000);
    create_disk_package("disk.msi", sizes, sizeof(sizes) / sizeof(sizes[0]), reserve);
    if ((package = open_package("disk.msi", NULL)))
    {
        cost_all(package);
        act(package, "InstallValidate");
        for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
        {
            sprintf(name, "c_%s", sizes[i].name);
            for (j = 0; j < 3; j++) costs(package, name, states[j]);
            printf("  feature %s:", sizes[i].name);
            for (j = 0; j < 4; j++)
            {
                cost = -1;
                r = MsiGetFeatureCostA(package, sizes[i].name, MSICOSTTREE_SELFONLY, states[j], &cost);
                printf(" %u %d;", r, cost);
            }
            printf("\n");
        }
        costs(package, "", INSTALLSTATE_LOCAL);
        state(package, "validated");
        act(package, "CostInitialize"); act(package, "FileCost"); act(package, "CostFinalize"); act(package, "InstallValidate");
        costs(package, "c_grow", INSTALLSTATE_LOCAL);
        state(package, "a second time");
        MsiCloseHandle(package);
    }
    DeleteFileA("target\\same0"); DeleteFileA("target\\grow0"); DeleteFileA("target\\shrink0");

    DeleteFileA("disk.msi"); RemoveDirectoryA("target");
}

static void measure_details(void)
{
    MSIHANDLE package;
    char value[64];
    DWORD size;
    UINT r;

    CreateDirectoryA("target", NULL);
    printf("\n== too much, details\n");
    create_disk_package("big.msi", big, 2, NULL);
    if ((package = open_package("big.msi", NULL)))
    {
        cost_all(package); act(package, "InstallValidate");
        size = sizeof(value); value[0] = 0; MsiGetPropertyA(package, "PrimaryVolumeSpaceRemaining", value, &size);
        printf(" remaining: %s\n", !strcmp(value, "0") ? "0" : value[0] == '-' ? "negative" : "positive");
        r = MsiSetFeatureStateA(package, "small", INSTALLSTATE_ABSENT); state(package, "small absent");
        r = MsiSetFeatureStateA(package, "huge", INSTALLSTATE_ABSENT); state(package, "both absent");
        r = MsiSetFeatureStateA(package, "small", INSTALLSTATE_LOCAL); state(package, "small local");
        r = MsiSetFeatureStateA(package, "huge", INSTALLSTATE_LOCAL); state(package, "both local");
        act(package, "InstallValidate"); state(package, "validated");
        r = MsiSetInstallLevel(package, 0); printf(" level 0: %u\n", r); state(package, "level 0");
        MsiCloseHandle(package);
    }
    DeleteFileA("big.msi"); RemoveDirectoryA("target");
}

static INT CALLBACK text_handler(void *context, UINT type, const char *message)
{
    if ((type & 0xff000000) != INSTALLMESSAGE_OUTOFDISKSPACE) return 0;
    printf("   message %#x %s\n", type, message);
    return IDCANCEL;
}

static void measure_text(void)
{
    char path[MAX_PATH + 32];
    UINT r;

    printf("\n== the message as text\n");
    CreateDirectoryA("target", NULL);
    create_disk_package("big2.msi", big, 2, NULL);
    MsiSetExternalUIA(text_handler, 0x7fffffff, NULL);
    sprintf(path, "TARGETDIR=\"%s\\target\"", dir);
    r = MsiInstallProductA("big2.msi", path); printf(" install: %u\n", r);
    MsiSetExternalUIA(NULL, 0, NULL);
    DeleteFileA("big2.msi"); RemoveDirectoryA("target");
}

static void measure_more_errors(void)
{
    MSIHANDLE view, record, other, info;
    char path[MAX_PATH + 32];
    UINT r;

    printf("\n== last error: more\n");
    record = MsiCreateRecord(4);
    write_text("ok.bin", "x");
    AFTER("MsiRecordSetStream that works", MsiRecordSetStreamA(record, 1, "ok.bin"));
    AFTER("MsiRecordSetString that fails", MsiRecordSetStringA(record, 9, "x"));
    AFTER("MsiCreateRecord that fails", !MsiCreateRecord(70000));
    MsiRecordClearData(record);
    MsiRecordSetStringA(record, 1, "new");
    MsiDatabaseOpenViewA(db, "SELECT * FROM `T`", &view); MsiViewExecute(view, 0);
    AFTER("MsiViewModify that works", MsiViewModify(view, MSIMODIFY_INSERT, record));
    AFTER("MsiViewModify with 99", MsiViewModify(view, 99, record));
    AFTER("MsiViewGetColumnInfo that fails", MsiViewGetColumnInfo(view, 7, &other));
    MsiCloseHandle(view);
    write_text("ok.idt", "A\tB\r\ns72\ti2\r\nI\tA\r\nx\t1\r\n");
    AFTER("MsiDatabaseImport", MsiDatabaseImportA(db, dir, "ok.idt"));
    AFTER("MsiDatabaseExport", MsiDatabaseExportA(db, "I", dir, "ok2.idt"));
    AFTER("MsiDatabaseGetPrimaryKeys that fails", MsiDatabaseGetPrimaryKeysA(db, "Missing", &other));
    AFTER("MsiDatabaseIsTablePersistent that fails", MsiDatabaseIsTablePersistentA(db, "Missing"));
    AFTER("MsiInstallProduct that fails", MsiInstallProductA("no-such.msi", NULL));
    AFTER("MsiEvaluateCondition", MsiEvaluateConditionA(0, "1"));
    AFTER("MsiDatabaseOpenView, bad handle", MsiDatabaseOpenViewA(0xdead, "x", &other));
    AFTER("MsiViewExecute, bad handle", MsiViewExecute(0xdead, 0));
    AFTER("MsiViewClose, bad handle", MsiViewClose(0xdead));
    AFTER("MsiDatabaseCommit, bad handle", MsiDatabaseCommit(0xdead));
    MsiCloseHandle(record);

    printf("\n== the name of the database\n");
    sprintf(path, "%s\\name.msi", dir);
    r = MsiOpenDatabaseA(path, MSIDBOPEN_CREATE, &other); printf(" create: %u\n", r);
    r = MsiDatabaseOpenViewA(other, "SELECT nonsense", &view); last_error("full path", r);
    MsiDatabaseCommit(other); MsiCloseHandle(other);
    r = MsiOpenDatabaseA(path, MSIDBOPEN_READONLY, &other); printf(" open: %u\n", r);
    r = MsiDatabaseOpenViewA(other, "SELECT nonsense", &view); last_error("read only", r);
    r = MsiDatabaseOpenViewA(other, "CREATE TABLE `N` (`K` SHORT PRIMARY KEY `K`)", &view); if (!r) { r = MsiViewExecute(view, 0); MsiCloseHandle(view); }
    last_error("create a table, read only", r);
    r = MsiDatabaseCommit(other); last_error("commit, read only", r);
    r = MsiGetSummaryInformationA(other, NULL, 2, &info); last_error("summary, read only", r); MsiCloseHandle(info);
    MsiCloseHandle(other);
    CreateDirectoryA("folder", NULL);
    r = MsiOpenDatabaseA("folder", MSIDBOPEN_READONLY, &other); last_error("open a folder", r);
    r = MsiOpenDatabaseA("folder\\..\\name.msi", MSIDBOPEN_DIRECT, &other); last_error("open direct", r);
    r = MsiDatabaseOpenViewA(other, "SELECT nonsense", &view); last_error("relative path", r);
    MsiCloseHandle(other);
    RemoveDirectoryA("folder");
    DeleteFileA("name.msi"); DeleteFileA("ok.bin"); DeleteFileA("ok.idt"); DeleteFileA("ok2.idt");

    printf("\n== merge\n");
    MsiOpenDatabaseA("other.msi", MSIDBOPEN_CREATE, &other);
    run(other, "CREATE TABLE `T` (`K` CHAR(8) NOT NULL, `N` SHORT, `R` CHAR(4), `O` OBJECT PRIMARY KEY `K`)");
    run(other, "INSERT INTO `T` (`K`, `N`) VALUES ('a', 2)");
    r = MsiDatabaseMergeA(db, other, NULL); last_error("conflict, no table for it", r);
    r = MsiDatabaseMergeA(db, other, "Conflicts"); last_error("conflict", r);
    MsiCloseHandle(other);
    DeleteFileA("other.msi");
}

static const struct { void (*measure)(void); BOOL database; } parts[] =
{
    {measure_queries, TRUE}, {measure_views, TRUE}, {measure_databases, TRUE}, {measure_records, TRUE}, {measure_imports, TRUE},
    {measure_keeping, TRUE}, {measure_threads, TRUE}, {measure_disk}, {measure_space}, {measure_messages},
    {measure_costs}, {measure_details}, {measure_text}, {measure_more_errors, TRUE},
};

/* a part that crashes must not take the others with it */
static void run_part(UINT i)
{
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION process;
    char name[MAX_PATH], command[MAX_PATH + 16];
    DWORD code = 0;

    GetModuleFileNameA(NULL, name, sizeof(name));
    sprintf(command, "\"%s\" %u", name, i);
    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) { printf("! part %u: %lu\n", i, GetLastError()); return; }
    if (WaitForSingleObject(process.hProcess, 60000)) TerminateProcess(process.hProcess, 99);
    GetExitCodeProcess(process.hProcess, &code);
    if (code) printf("! part %u ended with %#lx\n", i, code);
    CloseHandle(process.hThread); CloseHandle(process.hProcess);
}

int main(int argc, char *argv[])
{
    UINT i;

    setvbuf(stdout, NULL, _IONBF, 0);
    GetCurrentDirectoryA(sizeof(dir), dir);
    msi = GetModuleHandleA("msi.dll");
    wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != NULL;
    /* winum-11.23-2 does not have MsiVerifyDiskSpace; with MSI_STUBS_ALL set it is called too */
    if (GetEnvironmentVariableA("MSI_STUBS_ALL", NULL, 0)) wine = FALSE;
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);

    if (argc > 1)
    {
        i = atoi(argv[1]);
        if (parts[i].database) new_database();
        parts[i].measure();
        if (db) MsiCloseHandle(db);
        return 0;
    }
    printf("msi measure 4, %u bits\n", (UINT)sizeof(void *) * 8);
    for (i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) run_part(i);
    DeleteFileA("error.msi"); DeleteFileA("other.msi"); DeleteFileA("bad.mst"); DeleteFileA("x.idt");
    printf("done\n");
    return 0;
}
