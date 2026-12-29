/* MEASURE: what measure4.c left open about the record of the last error and
 * about the costs. Prints facts only. Uses the helpers of measure4.c.
 *
 * It installs nothing and needs no administrator. Run it in an empty folder of
 * its own.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define COBJMACROS
#define main measure4_main
#include "measure4.c"
#undef main
#include <objbase.h>

static void count_rows(const char *what, const char *sql)
{
    MSIHANDLE view, record;
    UINT rows = 0;

    if (MsiDatabaseOpenViewA(db, sql, &view)) return;
    MsiViewExecute(view, 0);
    while (!MsiViewFetch(view, &record)) { rows++; MsiCloseHandle(record); }
    MsiCloseHandle(view);
    printf(" %s: %u rows\n", what, rows);
}

static void measure_syntax(void)
{
    static const char *queries[] =
    {
        "SELECT FROM `T`", "SELECT DISTINCT", "SELECT DISTINCT `K`", "SELECT `K` `N` FROM `T`", "SELECT `K FROM `T`", "SELECT * FROM `T", "SELECT * FROM 'T'",
        "SELECT * FROM", "SELECT * FROM `T`,", "SELECT * FROM `T` ORDER", "SELECT * FROM `T` ORDER BY", "SELECT * FROM `T` ORDER BY `K`,",
        "SELECT * FROM `T` WHERE = 'a'", "SELECT * FROM `T` WHERE `K` 'a'", "SELECT * FROM `T` WHERE `K` = FROM", "SELECT * FROM `T` WHERE `K` = )",
        "SELECT * FROM `T` WHERE `K` = 'a' AND", "SELECT * FROM `T` WHERE `K` = 'a' OR", "SELECT * FROM `T` WHERE `K` = 'a' `N` = 1",
        "SELECT * FROM `T` WHERE `K` = 'a')", "SELECT * FROM `T` WHERE (`K` = )", "SELECT * FROM `T` WHERE ()", "SELECT * FROM `T` WHERE 'a' = `K`",
        "SELECT * FROM `T` WHERE `K` IS", "SELECT * FROM `T` WHERE `K` IS NOT", "SELECT * FROM `T` WHERE `K` IS 'a'",
        "SELECT * FROM `T` WHERE `K` < 'b'", "SELECT * FROM `T` WHERE `K` = `N`", "SELECT * FROM `T` WHERE `N` = `K`", "SELECT * FROM `T` WHERE `K` = `Q`",
        "SELECT * FROM `T` WHERE `N` = -", "SELECT * FROM `T` WHERE `N` = -5", "SELECT * FROM `T` WHERE `K` = -5", "SELECT * FROM `T` WHERE `N` = 99999",
        "SELECT `T`.`K`, `X`.`N` FROM `T`", "SELECT `K` FROM `Missing` WHERE `Q` = 1", "SELECT * FROM `Missing` garbage",
        "INSERT", "INSERT `T`", "INSERT INTO", "INSERT INTO `T`", "INSERT INTO `T` () VALUES ()", "INSERT INTO `T` (`K`) VALUES ()", "INSERT INTO `T` (`K`)",
        "INSERT INTO `T` (`K`,) VALUES ('q')", "INSERT INTO `T` (`K`) VALUES ('q',)", "INSERT INTO `T` (`K`) VALUES ('q'", "INSERT INTO `T` (`K`) VALUES ('q",
        "INSERT INTO `T` (`K`) VALUES (q)", "INSERT INTO `T` (`K`) VALUES ('q') garbage", "INSERT INTO `T` (`K`) 'q'",
        "UPDATE", "UPDATE `T`", "UPDATE `T` SET `N`", "UPDATE `T` SET `N` =", "UPDATE `T` SET `N` = 1,", "UPDATE `T` SET `N` = 1 WHERE", "UPDATE `T` SET 1",
        "DELETE", "DELETE FROM", "DELETE FROM `T` WHERE", "DELETE FROM `T` garbage",
        "CREATE", "CREATE TABLE", "CREATE TABLE `N` (", "CREATE TABLE `N` (`K`", "CREATE TABLE `N` (`K`)", "CREATE TABLE `N` (`K` CHAR(", "CREATE TABLE `N` (`K` CHAR(8)",
        "CREATE TABLE `N` (`K` CHAR(x) PRIMARY KEY `K`)", "CREATE TABLE `N` (`K` CHAR(8) NOT PRIMARY KEY `K`)", "CREATE TABLE `N` (`K` CHAR(8), PRIMARY KEY `K`)",
        "CREATE TABLE `N` (`K` CHAR(8) PRIMARY KEY)", "CREATE TABLE `N` (`K` CHAR(8) PRIMARY `K`)", "CREATE TABLE `N` (`K` CHAR(8) FOO PRIMARY KEY `K`)",
        "CREATE TABLE `T` (`K` CHAR(8) NOT NULL TEMPORARY PRIMARY KEY `K`) HOLD", "CREATE TABLE `T` (`K` CHAR(8) NOT NULL TEMPORARY PRIMARY KEY `K`)",
        "ALTER", "ALTER TABLE", "ALTER TABLE `T`", "ALTER TABLE `T` ADD", "ALTER TABLE `T` ADD `W`", "ALTER TABLE `T` ADD `W` SHORT garbage",
        "DROP", "DROP TABLE", "DROP TABLE `T",
    };
    static const char *executed[] =
    {
        "CREATE TABLE `M` (`K` CHAR(8) NOT NULL, `N` SHORT NOT NULL, `L` LONG, `S` CHAR(4) NOT NULL PRIMARY KEY `K`)",
        "INSERT INTO `M` (`K`, `N`) VALUES ('a', 1)", "INSERT INTO `M` (`K`, `S`) VALUES ('a', 's')", "INSERT INTO `M` (`N`, `K`, `S`) VALUES (99999, 'a', 's')",
        "INSERT INTO `M` (`S`, `K`, `N`) VALUES ('', 'a', 1)", "INSERT INTO `M` (`K`, `N`, `S`) VALUES ('a', -32768, 's')",
        "INSERT INTO `M` (`K`, `N`, `S`) VALUES ('b', -32767, 's')", "INSERT INTO `M` (`K`, `N`, `S`) VALUES ('c', 32767, 's')",
        "INSERT INTO `M` (`K`, `N`, `S`) VALUES ('d', 32768, 's')", "INSERT INTO `M` (`K`, `N`, `L`, `S`) VALUES ('e', 1, 99999, 5)",
        "INSERT INTO `M` (`K`, `N`, `S`) VALUES ('f', 'x', 's')",
        "UPDATE `M` SET `N` = 99999", "UPDATE `M` SET `S` = ''", "UPDATE `M` SET `N` = ?",
        "SELECT * FROM `M` WHERE `N` = ? AND `K` = ?",
    };
    MSIHANDLE record;
    UINT i;

    printf("\n== more queries\n");
    for (i = 0; i < sizeof(queries) / sizeof(queries[0]); i++) query(queries[i], 0);
    printf("\n== more queries to execute\n");
    for (i = 0; i < sizeof(executed) / sizeof(executed[0]); i++) query(executed[i], 0);
    count_rows("M", "SELECT * FROM `M`");
    count_rows("M, d", "SELECT * FROM `M` WHERE `K` = 'd'");
    record = MsiCreateRecord(1);
    MsiRecordSetInteger(record, 1, 7);
    printf(" one parameter:\n");
    query("SELECT * FROM `M` WHERE `N` = ? AND `K` = ?", record);
    query("INSERT INTO `M` (`K`, `N`, `S`) VALUES (?, ?, 's')", record);
    query("SELECT * FROM `M` WHERE `K` = ?", record);
    MsiCloseHandle(record);
}

static void measure_files(void)
{
    static const WCHAR plain[] = L"plain.msi";
    IStorage *storage;
    MSIHANDLE other, view;
    UINT r;

    printf("\n== databases that are not\n");
    if (!StgCreateDocfile(plain, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &storage)) IStorage_Release(storage);
    r = MsiOpenDatabaseA("plain.msi", MSIDBOPEN_READONLY, &other); last_error("a storage without a database", r); if (!r) MsiCloseHandle(other);
    r = MsiGetSummaryInformationA(0, "plain.msi", 0, &other); last_error("its summary", r); if (!r) MsiCloseHandle(other);
    r = MsiDatabaseApplyTransformA(db, "plain.msi", 0); last_error("as a transform", r);
    r = MsiOpenDatabaseA("plain.msi", MSIDBOPEN_READONLY + MSIDBOPEN_PATCHFILE, &other); last_error("as a patch", r); if (!r) MsiCloseHandle(other);
    r = MsiOpenDatabaseA("no-such.msi", "out.msi", &other); last_error("missing file, with an output file", r); if (!r) MsiCloseHandle(other);
    MsiDatabaseCommit(db);
    CopyFileA("error.msi", "copy.msi", FALSE);
    r = MsiOpenDatabaseA("copy.msi", "no-such-dir\\out.msi", &other); last_error("output file in a missing folder", r); if (!r) MsiCloseHandle(other);
    r = MsiOpenDatabaseA("copy.msi", "out.msi", &other); last_error("output file", r);
    if (!r)
    {
        r = MsiDatabaseOpenViewA(other, "SELECT nonsense", &view); last_error("query in it", r);
        MsiCloseHandle(other);
    }
    r = MsiOpenDatabaseA("", MSIDBOPEN_READONLY, &other); last_error("empty name", r); if (!r) MsiCloseHandle(other);
    r = MsiOpenDatabaseA(NULL, MSIDBOPEN_READONLY, &other); last_error("no name", r); if (!r) MsiCloseHandle(other);
    r = MsiOpenDatabaseA("no-such.msi", (const char *)77, &other); last_error("mode 77", r); if (!r) MsiCloseHandle(other);
    r = MsiDatabaseImportA(db, NULL, "x.idt"); last_error("import, folder null", r);
    r = MsiDatabaseImportA(db, "", "x.idt"); last_error("import, folder empty", r);
    r = MsiDatabaseImportA(db, dir, NULL); last_error("import, file null", r);
    r = MsiDatabaseExportA(db, NULL, dir, "x.idt"); last_error("export, table null", r);
    r = MsiDatabaseExportA(db, "T", dir, NULL); last_error("export, file null", r);
    r = MsiDatabaseExportA(db, "T", dir, "no-such-dir\\x.idt"); last_error("export, a file that cannot be created", r);
    r = MsiRecordSetStreamA(0, 1, "no-such.bin"); last_error("stream, bad handle", r);
    DeleteFileA("plain.msi"); DeleteFileA("copy.msi"); DeleteFileA("out.msi"); DeleteFileA("x.idt");
}

static void measure_merge(void)
{
    MSIHANDLE other;
    char sql[256];
    UINT i, r;

    printf("\n== merge\n");
    MsiOpenDatabaseA("other.msi", MSIDBOPEN_CREATE, &other);
    run(db, "CREATE TABLE `V` (`K` CHAR(8) NOT NULL, `N` SHORT PRIMARY KEY `K`)");
    run(db, "CREATE TABLE `W` (`K` CHAR(8) NOT NULL, `N` SHORT PRIMARY KEY `K`)");
    run(other, "CREATE TABLE `V` (`K` CHAR(8) NOT NULL, `N` SHORT PRIMARY KEY `K`)");
    run(other, "CREATE TABLE `W` (`K` CHAR(8) NOT NULL, `N` SHORT PRIMARY KEY `K`)");
    for (i = 0; i < 3; i++)
    {
        sprintf(sql, "INSERT INTO `V` (`K`, `N`) VALUES ('k%u', 1)", i); run(db, sql);
        sprintf(sql, "INSERT INTO `V` (`K`, `N`) VALUES ('k%u', 2)", i); run(other, sql);
    }
    r = MsiDatabaseMergeA(db, other, NULL); last_error("three rows of one table", r);
    r = MsiDatabaseMergeA(db, other, "Conflicts"); last_error("three rows of one table, with a table for them", r);
    count_rows("Conflicts", "SELECT * FROM `Conflicts`");
    run(db, "INSERT INTO `W` (`K`, `N`) VALUES ('a', 1)");
    run(other, "INSERT INTO `W` (`K`, `N`) VALUES ('a', 2)");
    r = MsiDatabaseMergeA(db, other, NULL); last_error("and one of another", r);
    MsiCloseHandle(other);
    MsiOpenDatabaseA("other2.msi", MSIDBOPEN_CREATE, &other);
    run(other, "CREATE TABLE `V` (`K` CHAR(8) NOT NULL, `M` SHORT PRIMARY KEY `K`)");
    r = MsiDatabaseMergeA(db, other, NULL); last_error("other columns", r);
    MsiCloseHandle(other);
    MsiOpenDatabaseA("other3.msi", MSIDBOPEN_CREATE, &other);
    r = MsiDatabaseMergeA(db, other, NULL); last_error("nothing to merge", r);
    set_error();
    r = MsiDatabaseMergeA(db, other, NULL); last_error("and the older error", r);
    set_error();
    r = MsiDatabaseMergeA(db, 0, NULL); last_error("bad handle", r);
    MsiCloseHandle(other);
    DeleteFileA("other.msi"); DeleteFileA("other2.msi"); DeleteFileA("other3.msi");
}

static void feature_costs(MSIHANDLE package, const char *when)
{
    static const char *features[] = {"top", "one", "two"};
    static const INSTALLSTATE states[] = {INSTALLSTATE_LOCAL, INSTALLSTATE_ABSENT, INSTALLSTATE_SOURCE};
    static const int trees[] = {MSICOSTTREE_SELFONLY, MSICOSTTREE_CHILDREN, MSICOSTTREE_PARENTS};
    UINT i, j, k, r;
    int cost;

    printf(" %s\n", when);
    for (i = 0; i < 3; i++) for (j = 0; j < 3; j++)
    {
        printf("  %s, %s:", features[i], j == 0 ? "self" : j == 1 ? "children" : "parents");
        for (k = 0; k < 3; k++)
        {
            cost = -1;
            r = MsiGetFeatureCostA(package, features[i], trees[j], states[k], &cost);
            printf(" %u %d;", r, cost);
        }
        printf("\n");
    }
}

static void measure_features(void)
{
    static const struct part parts5[] = {{"top",1,5000}, {"one",1,50000}, {"two",1,100000}};
    static const char *more[] = {"UPDATE `Feature` SET `Feature_Parent` = 'top' WHERE `Feature` = 'one'",
        "UPDATE `Feature` SET `Feature_Parent` = 'top' WHERE `Feature` = 'two'", NULL};
    MSIHANDLE package;
    int state5, cost;
    UINT r;

    printf("\n== costs of features: local, absent, source\n");
    CreateDirectoryA("target", NULL);
    create_disk_package("feature.msi", parts5, 3, more);
    if (!(package = open_package("feature.msi", NULL))) return;
    cost_all(package); act(package, "InstallValidate");
    feature_costs(package, "all local");
    MsiSetFeatureStateA(package, "two", INSTALLSTATE_ABSENT);
    feature_costs(package, "two absent");
    MsiSetFeatureStateA(package, "top", INSTALLSTATE_ABSENT);
    feature_costs(package, "all absent");
    for (state5 = -8; state5 < 7; state5++)
    {
        cost = -1;
        r = MsiGetFeatureCostA(package, "one", MSICOSTTREE_SELFONLY, state5, &cost);
        printf(" state %d: %u %d", state5, r, cost);
        costs(package, "c_one", state5);
    }
    r = MsiGetFeatureCostA(package, "one", 5, INSTALLSTATE_LOCAL, &cost); printf(" tree 5: %u\n", r);
    MsiCloseHandle(package);
    DeleteFileA("feature.msi"); RemoveDirectoryA("target");
}

static const struct { void (*measure)(void); BOOL database; } parts_5[] =
{
    {measure_syntax, TRUE}, {measure_files, TRUE}, {measure_merge, TRUE}, {measure_features},
};

int main(int argc, char *argv[])
{
    UINT i;

    setvbuf(stdout, NULL, _IONBF, 0);
    GetCurrentDirectoryA(sizeof(dir), dir);
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    if (argc > 1)
    {
        i = atoi(argv[1]);
        if (parts_5[i].database) new_database();
        parts_5[i].measure();
        if (db) MsiCloseHandle(db);
        return 0;
    }
    printf("msi measure 5, %u bits\n", (UINT)sizeof(void *) * 8);
    for (i = 0; i < sizeof(parts_5) / sizeof(parts_5[0]); i++) run_part(i);
    DeleteFileA("error.msi");
    printf("done\n");
    return 0;
}
