/* MEASURE: questions of the review of 2026-12-29 about disks: which volume is checked when folders of a drive are
 * on other volumes, costs that do not fit in an int, files larger than 4 GB, the properties of the primary volume,
 * and the record of the last error in two threads. Prints facts only. Uses the helpers of measure4.c.
 *
 *   measure7.exe                          what needs no volume
 *   measure7.exe volumes <a> <b> <v> <m>  <a>, <b>: folders of this drive that are volumes of their own, both small
 *                                         and of the same size; <v>: the root of a small drive; <m>: a folder of that
 *                                         drive that is a larger volume
 *   measure7.exe large <folder>           a folder on a volume with more than 2 TB of free space
 *
 * Nothing is installed: it ends with InstallValidate. disks.cmd makes the volumes on Windows, disks.sh for Wine.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define main measure4_main
#include "measure4.c"
#undef main

#ifndef MEASURE7_MAIN
#define MEASURE7_MAIN main
#endif

#define MB (1024 * 1024)

/* A component of 'count' files of 'size' bytes in a folder of its own. */
struct place { const char *dir; int count, size; };

static void create_places(const struct place *places, UINT count, const char *primary)
{
    MSIHANDLE db = create_package("place.msi", PRODUCT, PACKAGE);
    char sql[600];
    UINT i, seq = 1;
    int j;

    if (primary)
    {
        sprintf(sql, "INSERT INTO `Property` (`Property`, `Value`) VALUES ('PRIMARYFOLDER', '%s')", primary);
        run(db, sql);
    }
    for (i = 0; i < count; i++)
    {
        sprintf(sql, "INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('D%u', 'TARGETDIR', 'd%u')", i, i);
        run(db, sql);
        sprintf(sql, "INSERT INTO `Feature` (`Feature`, `Display`, `Level`, `Attributes`) VALUES ('f%u', %u, 1, 0)", i, i + 1);
        run(db, sql);
        sprintf(sql, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('c%u', '{5A0C1D43-3B77-4E0A-9C51-0D8E6F2A7D%02X}', 'D%u', 0, 'x%u_0')", i, i, i, i);
        run(db, sql);
        sprintf(sql, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('f%u', 'c%u')", i, i);
        run(db, sql);
        for (j = 0; j < places[i].count; j++, seq++)
        {
            sprintf(sql, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('x%u_%d', 'c%u', 'x%u_%d', %d, 8192, %u)", i, j, i, i, j, places[i].size, seq);
            run(db, sql);
        }
    }
    MsiDatabaseCommit(db);
    MsiCloseHandle(db);
}

static MSIHANDLE open_places(const struct place *places, UINT count)
{
    MSIHANDLE package = open_package("place.msi", NULL);
    char name[16];
    UINT i;

    if (package) for (i = 0; i < count; i++)
    {
        sprintf(name, "D%u", i);
        MsiSetPropertyA(package, name, places[i].dir);
    }
    return package;
}

static const char *property(MSIHANDLE package, const char *name)
{
    static char values[4][300];
    static int next;
    char *value = values[next = (next + 1) % 4];
    DWORD size = 300;

    *value = 0;
    MsiGetPropertyA(package, name, value, &size);
    return value;
}

static ULONGLONG free_of(const char *path)
{
    ULARGE_INTEGER value;
    if (!GetDiskFreeSpaceExA(path, &value, NULL, NULL)) return 0;
    return value.QuadPart;
}

/* the free space of a disk that is in use changes by itself */
static void near_number(const char *name, const char *text, LONGLONG expect)
{
    LONGLONG diff = _atoi64(text) - expect;
    if (!*text) printf(" %s ''", name);
    else if (!diff) printf(" %s free space", name);
    else if (diff > -400000 && diff < 400000) printf(" %s about the free space", name);
    else printf(" %s '%s'", name, text);
}

static void result(MSIHANDLE package, const char *when)
{
    const char *path = property(package, "PrimaryVolumePath");
    char root[8] = "";

    printf(" %s: OutOfDiskSpace '%s'; primary '%s'", when, property(package, "OutOfDiskSpace"), mask(path));
    if (*path) sprintf(root, "%c:\\", *path);
    printf(" required '%s'", property(package, "PrimaryVolumeSpaceRequired"));
    near_number("available", property(package, "PrimaryVolumeSpaceAvailable"), *path ? free_of(root) / 512 : 0);
    near_number("remaining", property(package, "PrimaryVolumeSpaceRemaining"), *path ? free_of(root) / 512 : 0);
    printf("\n");
}

static void check(const char *title, const struct place *places, UINT count, const char *primary)
{
    MSIHANDLE package;
    char name[16];
    UINT i;

    printf("\n== %s\n", title);
    for (i = 0; i < count; i++) printf("  %s: %d files of %d\n", mask(places[i].dir), places[i].count, places[i].size);
    create_places(places, count, primary);
    if (!(package = open_places(places, count))) return;
    cost_all(package);
    asked = 0;
    act(package, "InstallValidate");
    result(package, "validated");
    for (i = 0; i < count && i < 3; i++) { sprintf(name, "c%u", i); costs(package, name, INSTALLSTATE_LOCAL); }
    costs(package, "", INSTALLSTATE_LOCAL);
    MsiCloseHandle(package);
    DeleteFileA("place.msi");
}

/* --------------------------------------------------------------- volumes */

static void describe(const char *path)
{
    BY_HANDLE_FILE_INFORMATION info = {0};
    ULARGE_INTEGER avail, size;
    char volume[MAX_PATH] = "", name[MAX_PATH] = "";
    HANDLE file;
    BOOL ret;

    printf(" %s:", mask(path));
    ret = GetDiskFreeSpaceExA(path, &avail, &size, NULL);
    if (path == dir) printf(" the folder of the program;");
    else if (ret) printf(" %lu MB, %lu MB free;", (DWORD)(size.QuadPart / MB), (DWORD)(avail.QuadPart / MB));
    else printf(" no size, error %lu;", GetLastError());
    file = CreateFileA(path, 0, 7, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (file != INVALID_HANDLE_VALUE)
    {
        GetFileInformationByHandle(file, &info);
        CloseHandle(file);
    }
    GetVolumePathNameA(path, volume, sizeof(volume));
    ret = GetVolumeNameForVolumeMountPointA(volume, name, sizeof(name));
    printf(" serial %s; volume path %s, %s\n", info.dwVolumeSerialNumber ? "known" : "0", mask(volume), ret ? "named" : "no name");
}

static void measure_volumes(char *argv[])
{
    const char *a = argv[0], *b = argv[1], *v = argv[2], *m = argv[3];
    int a_free = free_of(a) / MB, v_free = free_of(v) / MB, m_free = free_of(m) / MB;
    char deep[MAX_PATH];
    UINT i;

    printf("\n== the volumes\n");
    for (i = 0; i < 4; i++) describe(argv[i]);
    describe(dir);
    {
        struct place p[] = {{a, 1, (a_free + 9) * MB}};
        check("a is too small, its drive is not", p, 1, NULL);
    }
    {
        struct place p[] = {{a, 1, (a_free + 9) * MB}, {b, 1, MB}};
        check("a is too small, b has enough", p, 2, NULL);
    }
    {
        struct place p[] = {{b, 1, MB}, {a, 1, (a_free + 9) * MB}};
        check("the same in the other order", p, 2, NULL);
    }
    {
        struct place p[] = {{a, 1, a_free / 3 * 2 * MB}, {b, 1, a_free / 3 * 2 * MB}};
        check("a and b have enough each, not together", p, 2, NULL);
    }
    {
        sprintf(deep, "%s\\not\\there", a);
        struct place p[] = {{a, 1, a_free / 3 * 2 * MB}, {deep, 1, a_free / 3 * 2 * MB}};
        check("two folders of a, too much together", p, 2, NULL);
    }
    {
        struct place p[] = {{m, 1, (v_free + 9) * MB}};
        check("the drive is too small, the volume in its folder is not", p, 1, "D0");
    }
    {
        struct place p[] = {{m, 1, (m_free + 9) * MB}};
        check("the volume in the folder is too small", p, 1, "D0");
    }
    {
        struct place p[] = {{v, 1, (v_free + 9) * MB}, {a, 1, MB}};
        check("two drives, the first is too small", p, 2, "D0");
        check("two drives, the first is too small, the second is primary", p, 2, "D1");
    }
    {
        struct place p[] = {{v, 1, MB}, {a, 1, MB}};
        check("two drives with enough space", p, 2, "D0");
    }
    {
        struct place p[] = {{v, 1, (v_free + 9) * MB}, {a, 1, (a_free + 9) * MB}, {b, 1, (a_free + 9) * MB}};
        reply = IDIGNORE;
        check("three volumes that are too small, the answer is ignore", p, 3, NULL);
    }
    {
        struct place p[] = {{b, 1, (a_free + 9) * MB}, {a, 1, (a_free + 9) * MB}, {v, 1, (v_free + 9) * MB}};
        reply = IDIGNORE;
        check("the same in the other order", p, 3, NULL);
        reply = 0;
    }
    {
        /* what is removed on one volume does not help the other */
        struct place p[] = {{b, 1, 1}, {a, 1, (a_free + 9) * MB}};
        MSIHANDLE package;

        printf("\n== the first folder has a file that gets smaller\n");
        sprintf(deep, "%s\\x0_0", b);
        write_file(deep, (a_free - 2) * MB);
        create_places(p, 2, NULL);
        if ((package = open_places(p, 2)))
        {
            cost_all(package);
            asked = 0; act(package, "InstallValidate"); result(package, "validated");
            costs(package, "c0", INSTALLSTATE_LOCAL); costs(package, "c1", INSTALLSTATE_LOCAL);
            MsiCloseHandle(package);
        }
        DeleteFileA(deep);
        DeleteFileA("place.msi");
    }
}

/* ----------------------------------------------------------------- moves */

static void measure_primary(char *argv[])
{
    const char *v = argv[2];
    int v_free = free_of(v) / MB;
    struct place p[] = {{v, 1, (v_free + 9) * MB}, {dir, 1, MB}};
    MSIHANDLE package;
    char other[MAX_PATH + 32];
    UINT r;

    printf("\n== the primary folder moves\n");
    sprintf(other, "%s\\moved", dir);
    create_places(p, 2, "D0");
    if (!(package = open_places(p, 2))) return;
    result(package, "opened");
    cost_all(package);
    result(package, "costed");
    asked = 0; act(package, "InstallValidate"); result(package, "validated");
    r = MsiSetTargetPathA(package, "D0", other); printf(" target path: %u\n", r);
    result(package, "moved to this drive");
    asked = 0; act(package, "InstallValidate"); result(package, "validated");
    r = MsiSetTargetPathA(package, "D0", v); printf(" target path: %u\n", r);
    result(package, "moved back");
    r = MsiSetFeatureStateA(package, "f0", INSTALLSTATE_ABSENT); printf(" absent: %u\n", r);
    result(package, "without the feature");
    MsiCloseHandle(package);
    DeleteFileA("place.msi");
}

/* --------------------------------------------------------- large numbers */

static void feature_cost(MSIHANDLE package, const char *feature, INSTALLSTATE wanted)
{
    int self = 0xdead, tree = 0xdead;
    UINT r = MsiGetFeatureCostA(package, feature, MSICOSTTREE_SELFONLY, wanted, &self);
    UINT r2 = MsiGetFeatureCostA(package, feature, MSICOSTTREE_CHILDREN, wanted, &tree);
    printf("  feature %s, state %d: %u %d, with children %u %d\n", feature, wanted, r, self, r2, tree);
}

static void measure_large(void)
{
    static const int counts[] = {512, 513, 1024, 1025, 1100};
    char target[MAX_PATH + 32], title[64];
    MSIHANDLE package, db;
    UINT i;

    sprintf(target, "%s\\target", dir);
    for (i = 0; i < 5; i++)
    {
        struct place p[] = {{target, counts[i], 2147000000}};
        sprintf(title, "one component, %d files", counts[i]);
        check(title, p, 1, "D0");
    }
    printf("\n== many components, a tree of features\n");
    {
        struct place p[] = {{target, 300, 2147000000}, {target, 300, 2147000000}, {target, 500, 2147000000}, {target, 500, 2147000000}, {target, 3, 2147000000}};

        create_places(p, 5, "D0");
        MsiOpenDatabaseA("place.msi", MSIDBOPEN_TRANSACT, &db);
        run(db, "UPDATE `Feature` SET `Feature_Parent` = 'f0' WHERE `Feature` = 'f1'");
        run(db, "UPDATE `Feature` SET `Feature_Parent` = 'f0' WHERE `Feature` = 'f2'");
        run(db, "UPDATE `Feature` SET `Feature_Parent` = 'f2' WHERE `Feature` = 'f3'");
        run(db, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('f4', 'c0')");
        run(db, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('f4', 'c1')");
        MsiDatabaseCommit(db); MsiCloseHandle(db);
        if ((package = open_places(p, 5)))
        {
            cost_all(package);
            asked = 0; act(package, "InstallValidate"); result(package, "validated");
            for (i = 0; i < 5; i++) { char name[4]; sprintf(name, "f%u", i); feature_cost(package, name, INSTALLSTATE_LOCAL); }
            costs(package, "c0", INSTALLSTATE_LOCAL);
            MsiCloseHandle(package);
        }
        DeleteFileA("place.msi");
    }
}

static void measure_existing(void)
{
    static const struct { const char *name; ULONGLONG size; int wanted; } files[] =
    {
        {"small", 10000, 5}, {"2 GB", 0x7fffffff, 5}, {"4 GB - 1", 0xffffffff, 5}, {"4 GB + 100", 0x100000064ull, 5}, {"5 GB", 0x140000000ull, 5},
        {"5 GB, new one has 2 GB", 0x140000000ull, 2147000000},
    };
    char target[MAX_PATH + 32], path[MAX_PATH + 64];
    LARGE_INTEGER size;
    MSIHANDLE package;
    HANDLE file;
    DWORD done;
    UINT i;

    sprintf(target, "%s\\target", dir);
    sprintf(path, "%s\\x0_0", target);
    CreateDirectoryA(target, NULL);
    for (i = 0; i < sizeof(files) / sizeof(files[0]); i++)
    {
        struct place p[] = {{target, 1, files[i].wanted}};

        printf("\n== a file that exists, %s\n", files[i].name);
        file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        DeviceIoControl(file, 0x900c4 /* FSCTL_SET_SPARSE */, NULL, 0, NULL, 0, &done, NULL);
        size.QuadPart = files[i].size;
        SetFilePointerEx(file, size, NULL, FILE_BEGIN);
        if (!SetEndOfFile(file)) printf("! size: %lu\n", GetLastError());
        CloseHandle(file);
        create_places(p, 1, NULL);
        if ((package = open_places(p, 1)))
        {
            cost_all(package);
            act(package, "InstallValidate");
            costs(package, "c0", INSTALLSTATE_LOCAL); costs(package, "c0", INSTALLSTATE_ABSENT);
            feature_cost(package, "f0", INSTALLSTATE_LOCAL); feature_cost(package, "f0", INSTALLSTATE_ABSENT);
            MsiCloseHandle(package);
        }
        DeleteFileA(path);
    }
    DeleteFileA("place.msi");
    RemoveDirectoryA(target);
}

static void measure_no_drive(void)
{
    struct place p[] = {{NULL, 1, 5}, {dir, 1, 5}};
    char path[MAX_PATH], c;
    MSIHANDLE package;

    for (c = 'Q'; c <= 'Z' && (GetLogicalDrives() & (1 << (c - 'A'))); c++) ;
    sprintf(path, "%c:\\winum", c);
    p[0].dir = path;
    check("the primary folder is on a drive that does not exist", p, 2, "D0");
    p[0].dir = dir;
    check("no primary folder", p, 2, NULL);
    check("a primary folder that is no folder", p, 2, "Nothing");
    /* the same as measure2.c: 400 GB */
    p[0].count = 187; p[0].size = 2147000000;
    create_places(p, 1, NULL);
    printf("\n== 400 GB, %s\n", free_of(dir) < 187 * 2147000000ull ? "more than there is" : "there is enough");
    if ((package = open_places(p, 1)))
    {
        cost_all(package); asked = 0; act(package, "InstallValidate");
        printf(" OutOfDiskSpace '%s'\n", property(package, "OutOfDiskSpace"));
        MsiCloseHandle(package);
    }
    DeleteFileA("place.msi");
}

/* ------------------------------------------------------ errors in threads */

static HANDLE ready[2], go;
static const char *const statements[2] = {"SELECT nonsense", "SELECT * FROM `Missing`"};
static char seen[2][2][300];

static DWORD WINAPI two_threads(void *arg)
{
    UINT i = (UINT)(UINT_PTR)arg, j, k;
    MSIHANDLE view, record;
    DWORD size;

    MsiDatabaseOpenViewA(db, statements[i], &view);
    SetEvent(ready[i]);
    WaitForSingleObject(go, 10000);
    for (j = 0; j < 2; j++)
    {
        record = MsiGetLastErrorRecord();
        if (!record) { strcpy(seen[i][j], "none"); continue; }
        k = MsiRecordGetInteger(record, 1);
        size = 200;
        MsiRecordGetStringA(record, 3, seen[i][j] + sprintf(seen[i][j], "%u ", k), &size);
        MsiCloseHandle(record);
    }
    return 0;
}

static void measure_two_threads(void)
{
    HANDLE threads[2];
    UINT i, j;

    printf("\n== errors in two threads\n");
    new_database();
    go = CreateEventA(NULL, TRUE, FALSE, NULL);
    for (i = 0; i < 2; i++)
    {
        ready[i] = CreateEventA(NULL, TRUE, FALSE, NULL);
        threads[i] = CreateThread(NULL, 0, two_threads, (void *)(UINT_PTR)i, 0, NULL);
        WaitForSingleObject(ready[i], 10000);
    }
    set_error();
    SetEvent(go);
    WaitForMultipleObjects(2, threads, TRUE, 10000);
    for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) printf(" thread %u, read %u: %s\n", i, j, seen[i][j]);
    last_error("this thread", 0);
    set_error(); in_thread(NULL); last_error("here, after another thread has read", 0);
    in_thread((void *)1); last_error("here, after another thread had an error", 0);
    MsiCloseHandle(db);
    DeleteFileA("error.msi");
}

int MEASURE7_MAIN(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    GetCurrentDirectoryA(sizeof(dir), dir);
    msi = GetModuleHandleA("msi.dll");
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    MsiSetExternalUIRecord(handler, INSTALLLOGMODE_OUTOFDISKSPACE | INSTALLLOGMODE_ERROR | INSTALLLOGMODE_FATALEXIT, NULL, NULL);

    printf("msi measure 7, %u bits %s\n", (UINT)sizeof(void *) * 8, argc > 1 ? argv[1] : "");
    if (argc == 6 && !strcmp(argv[1], "volumes")) { measure_volumes(argv + 2); measure_primary(argv + 2); }
    else if (argc == 3 && !strcmp(argv[1], "large"))
    {
        struct place p[] = {{argv[2], 1, MB}};
        printf(" %s: more than 2 TB free: %s\n", mask(argv[2]), free_of(argv[2]) > 0x20000000000ull ? "yes" : "no");
        check("a large disk", p, 1, "D0");
        p[0].count = 1100; p[0].size = 2147000000;
        check("a large disk, 2.3 TB", p, 1, "D0");
    }
    else { measure_large(); measure_existing(); measure_no_drive(); measure_two_threads(); }
    printf("done\n");
    return 0;
}
