/* MEASURE: questions of the review of 2026-12-29 about products: the source that was used last, the level of the
 * user interface after an installation on demand, and the count of uses from several threads and processes.
 * Prints facts only. Uses the packages and helpers of measure.c and measure2.c.
 *
 * It installs two small packages of its own and removes them. Run it as administrator in a VM, in an empty folder.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define MEASURE2_MAIN measure2_main
#include "measure2.c"

#ifndef MEASURE6_MAIN
#define MEASURE6_MAIN main
#endif

#define EXTRA "{5A0C1D22-3B77-4E0A-9C51-0D8E6F2A7B13}"

/* ------------------------------------------------------- the last source */

static void last_source(const char *what, UINT result, DWORD options)
{
    static const char *names[] = {"LastUsedSource", "LastUsedType"};
    char path[256], code[33], value[1024];
    DWORD size, type, i, j;
    HKEY key;
    UINT r;

    printf(" %-34s %u:", what, result);
    for (i = 0; i < 2; i++)
    {
        size = sizeof(value);
        r = MsiSourceListGetInfoA(PRODUCT_A, NULL, M, options, names[i], value, &size);
        if (r) printf(" %s %u", names[i], r);
        else printf(" %s [%s]", i ? "type" : "last", mask(value));
    }
    squash(PRODUCT_A, code);
    sprintf(path, "Software\\Classes\\Installer\\Products\\%s\\SourceList", code);
    if (!RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_READ | KEY_WOW64_64KEY, &key))
    {
        size = sizeof(value) - 1; memset(value, 0, sizeof(value));
        r = RegQueryValueExA(key, "LastUsedSource", NULL, &type, (BYTE *)value, &size);
        if (r) printf("; registry %u;", r);
        else printf("; registry type %lu [%s];", type, mask(value));
        RegCloseKey(key);
    }
    for (j = 0;; j++)
    {
        size = sizeof(value);
        if (MsiSourceListEnumSourcesA(PRODUCT_A, NULL, M, options, j, value, &size)) break;
        printf(" %s", mask(value));
    }
    printf("\n");
}

static UINT put(const char *source, DWORD options, DWORD index)
{
    return MsiSourceListAddSourceExA(PRODUCT_A, NULL, M, options, source, index);
}

static UINT take(const char *source, DWORD options)
{
    return MsiSourceListClearSourceA(PRODUCT_A, NULL, M, options, source);
}

static UINT use_last(const char *source, DWORD options)
{
    return MsiSourceListSetInfoA(PRODUCT_A, NULL, M, options, "LastUsedSource", source);
}

static void measure_last_source(void)
{
    static const struct { const char *name; DWORD options; const char *one, *two, *two_sep, *TWO, *three, *four; } kinds[] =
    {
        {"network", NET, "C:\\one", "C:\\two", "C:\\two\\", "C:\\TWO", "C:\\three\\", "C:\\four\\"},
        {"url", URL, "http://one.invalid", "http://two.invalid", "http://two.invalid/", "http://TWO.invalid", "http://three.invalid/", "http://four.invalid/"},
    };
    UINT (WINAPI *clear)(const char *, const char *, MSIINSTALLCONTEXT, DWORD) = (void *)GetProcAddress(msi, "MsiSourceListClearAllExA");
    UINT i, sep;

    for (i = 0; i < 2; i++) for (sep = 0; sep < 2; sep++)
    {
        const char *two = sep ? kinds[i].two_sep : kinds[i].two, *other = sep ? kinds[i].two : kinds[i].two_sep;
        DWORD o = kinds[i].options;

        printf("\n== last source, %s, %s\n", kinds[i].name, sep ? "with a separator" : "without a separator");
        clear(PRODUCT_A, NULL, M, MSISOURCETYPE_NETWORK); clear(PRODUCT_A, NULL, M, MSISOURCETYPE_URL);
        put(kinds[i].one, o, 0); put(two, o, 0); put(kinds[i].three, o, 0); put(kinds[i].four, o, 0);
        last_source("filled", 0, o);
        last_source("used two", use_last(two, o), o);
        last_source("two to 4", put(two, o, 4), o);
        last_source("two to 1", put(two, o, 1), o);
        last_source("two to 3, other spelling", put(other, o, 3), o);
        last_source("three to 1", put(kinds[i].three, o, 1), o);
        last_source("one removed", take(kinds[i].one, o), o);
        last_source("used two, other spelling", use_last(other, o), o);
        last_source("two to 1", put(two, o, 1), o);
        last_source("used TWO", use_last(kinds[i].TWO, o), o);
        last_source("four to 1", put(kinds[i].four, o, 1), o);
        last_source("two removed, other spelling", take(other, o), o);
        last_source("used a new one", use_last(i ? "http://new.invalid" : "C:\\new", o), o);
        last_source("four removed", take(kinds[i].four, o), o);
    }
}

/* --------------------------------------------------- the user interface */

static void level(const char *what, UINT result, INSTALLUILEVEL before)
{
    INSTALLUILEVEL now = MsiSetInternalUI(INSTALLUILEVEL_NOCHANGE, NULL);
    printf(" %-44s %u: level %d -> %d\n", what, result, before, now);
}

#define LEVEL(what, call) do { MsiSetInternalUI(before, NULL); r = call; level(what, r, before); } while (0)

static UINT provide_one(const char *feature, const char *component, DWORD mode)
{
    char path[MAX_PATH];
    DWORD size = sizeof(path);
    return MsiProvideComponentA(PRODUCT_A, feature, component, mode, path, &size);
}

/* a failed installation can take the product with it */
static void still_there(void)
{
    INSTALLSTATE state = MsiQueryProductStateA(PRODUCT_A);
    printf("   product is now %d, main %d, extra %d\n", state, MsiQueryFeatureStateA(PRODUCT_A, "main"), MsiQueryFeatureStateA(PRODUCT_A, "extra"));
    if (state != INSTALLSTATE_DEFAULT)
    {
        MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
        printf("   installed again: %u\n", install("a.msi"));
    }
}

static void measure_levels(void)
{
    static const INSTALLUILEVEL levels[] = {INSTALLUILEVEL_NONE, INSTALLUILEVEL_BASIC | INSTALLUILEVEL_PROGRESSONLY, INSTALLUILEVEL_NONE | INSTALLUILEVEL_SOURCERESONLY};
    char own[MAX_PATH], extra[MAX_PATH], package[MAX_PATH + 32];
    DWORD size, i;
    UINT r;

    printf("\n== level of the user interface\n");
    size = sizeof(own); own[0] = 0; MsiGetComponentPathA(PRODUCT_A, OWN, own, &size);
    strcpy(extra, own); strcpy(strrchr(extra, '\\') + 1, "extra.txt");
    sprintf(package, "%s\\a.msi", dir);
    for (i = 0; i < 3; i++)
    {
        INSTALLUILEVEL before = levels[i];

        LEVEL("provide, installed", provide_one("main", OWN, 0));
        LEVEL("provide, feature is not installed", provide_one("extra", EXTRA, 0));
        printf("   feature is now %d, file %s\n", MsiQueryFeatureStateA(PRODUCT_A, "extra"), GetFileAttributesA(extra) == INVALID_FILE_ATTRIBUTES ? "missing" : "there");
        LEVEL("configure feature, absent", MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_ABSENT));
        LEVEL("configure feature, local", MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_LOCAL));
        MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_ABSENT);
        MoveFileA("files", "moved");
        LEVEL("provide, not installed, source gone", provide_one("extra", EXTRA, 0));
        MoveFileA("moved", "files");
        still_there();
        MoveFileA("files", "moved");
        LEVEL("configure feature, source gone", MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_LOCAL));
        DeleteFileA(own);
        LEVEL("provide, file and source are gone", provide_one("main", OWN, 0));
        MoveFileA("moved", "files");
        still_there();
        DeleteFileA(own);
        LEVEL("provide, file is gone", provide_one("main", OWN, 0));
        printf("   file %s\n", GetFileAttributesA(own) == INVALID_FILE_ATTRIBUTES ? "missing" : "there");
        LEVEL("configure unknown feature", MsiConfigureFeatureA(PRODUCT_A, "nosuch", INSTALLSTATE_LOCAL));
        LEVEL("configure feature of an unknown product", MsiConfigureFeatureA(UNKNOWN, "main", INSTALLSTATE_LOCAL));
        LEVEL("configure feature, bad state", MsiConfigureFeatureA(PRODUCT_A, "main", INSTALLSTATE_BROKEN));
        LEVEL("reinstall feature", MsiReinstallFeatureA(PRODUCT_A, "main", REINSTALLMODE_FILEMISSING));
        LEVEL("reinstall product", MsiReinstallProductA(PRODUCT_A, REINSTALLMODE_FILEMISSING));
        LEVEL("configure product", MsiConfigureProductA(PRODUCT_A, INSTALLLEVEL_DEFAULT, INSTALLSTATE_LOCAL));
        LEVEL("install product again", MsiInstallProductA(package, ""));
        MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_ABSENT);
    }
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
}

/* ------------------------------------------------------- count of uses */

#define USES 200

static DWORD count_uses(void)
{
    DWORD count = 0xdead;
    MsiGetFeatureUsageA(PRODUCT_A, "main", &count, NULL);
    return count;
}

static DWORD WINAPI use_thread(void *arg)
{
    DWORD i, good = 0;
    WaitForSingleObject(arg, 20000);
    for (i = 0; i < USES; i++) if (MsiUseFeatureA(PRODUCT_A, "main") == INSTALLSTATE_LOCAL) good++;
    return good;
}

static void use_together(const char *what, BOOL processes, UINT count)
{
    HANDLE event = CreateEventA(NULL, TRUE, FALSE, "winum-msi-uses"), workers[8];
    char name[MAX_PATH], command[MAX_PATH + 16];
    DWORD before = count_uses(), code, good = 0;
    UINT i;

    GetModuleFileNameA(NULL, name, sizeof(name));
    sprintf(command, "\"%s\" use", name);
    for (i = 0; i < count; i++)
    {
        STARTUPINFOA startup = {sizeof(startup)};
        PROCESS_INFORMATION process;

        if (!processes) { workers[i] = CreateThread(NULL, 0, use_thread, event, 0, NULL); continue; }
        if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) { printf("! process %lu\n", GetLastError()); return; }
        CloseHandle(process.hThread);
        workers[i] = process.hProcess;
    }
    Sleep(1000);
    SetEvent(event);
    WaitForMultipleObjects(count, workers, TRUE, 60000);
    for (i = 0; i < count; i++)
    {
        code = 0;
        if (processes) GetExitCodeProcess(workers[i], &code); else GetExitCodeThread(workers[i], &code);
        good += code;
        CloseHandle(workers[i]);
    }
    CloseHandle(event);
    code = count_uses();
    printf(" %s: before %lu, good calls %lu, after %lu, lost %ld\n", what, before, good, code, (long)(before + good - code));
}

static void set_uses(DWORD count)
{
    char path[256], code[33];
    DWORD value, size = sizeof(value);
    HKEY key;
    UINT r;

    squash(PRODUCT_A, code);
    sprintf(path, "Software\\Microsoft\\Windows\\CurrentVersion\\Installer\\UserData\\S-1-5-18\\Products\\%s\\FeatureUsage", code);
    r = RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_READ | KEY_WRITE | KEY_WOW64_64KEY, &key);
    if (r)
    {
        sprintf(path, "Software\\Microsoft\\Windows\\CurrentVersion\\Installer\\UserData\\S-1-5-18\\Products\\%s\\Usage", code);
        r = RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_READ | KEY_WRITE | KEY_WOW64_64KEY, &key);
    }
    if (r) { printf(" cannot open the key: %u\n", r); return; }
    r = RegQueryValueExA(key, "main", NULL, NULL, (BYTE *)&value, &size);
    if (!r)
    {
        value = (value & 0xffff0000) | count;
        r = RegSetValueExA(key, "main", 0, REG_DWORD, (BYTE *)&value, sizeof(value));
    }
    printf(" count set to %lu: %u\n", count, r);
    RegCloseKey(key);
}

static void measure_uses(void)
{
    UINT i;

    printf("\n== uses at the same time\n");
    use_together("one thread", FALSE, 1);
    for (i = 0; i < 3; i++) use_together("two threads", FALSE, 2);
    use_together("eight threads", FALSE, 8);
    for (i = 0; i < 3; i++) use_together("two processes", TRUE, 2);
    use_together("four processes", TRUE, 4);
    set_uses(65530);
    printf(" near the end:");
    for (i = 0; i < 8; i++) { int state = MsiUseFeatureA(PRODUCT_A, "main"); printf(" %d/%lu", state, count_uses()); }
    printf("\n");
}

int MEASURE6_MAIN(int argc, char *argv[])
{
    MSIHANDLE db;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc > 1 && !strcmp(argv[1], "use")) return use_thread(OpenEventA(SYNCHRONIZE, FALSE, "winum-msi-uses"));
    GetCurrentDirectoryA(sizeof(dir), dir);
    msi = GetModuleHandleA("msi.dll");
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);

    printf("msi measure 6, %u bits\n", (UINT)sizeof(void *) * 8);
    uninstall(TRUE);
    CreateDirectoryA("files", NULL);
    write_file("files\\shared.txt"); write_file("files\\own.txt"); write_file("files\\extra.txt");
    create_product("a.msi", PRODUCT_A, "{5A0C1D30-3B77-4E0A-9C51-0D8E6F2A7B21}", TRUE);
    MsiOpenDatabaseA("a.msi", MSIDBOPEN_TRANSACT, &db);
    run(db, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('extra', '" EXTRA "', 'APP', 0, 'extra.txt')");
    run(db, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('extra.txt', 'extra', 'extra.txt', 5, 8192, 3)");
    run(db, "INSERT INTO `Feature` (`Feature`, `Title`, `Display`, `Level`, `Attributes`) VALUES ('extra', 'extra', 3, 100, 0)");
    run(db, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('extra', 'extra')");
    MsiDatabaseCommit(db);
    MsiCloseHandle(db);
    printf("a: %u\n", install("a.msi"));

    measure_levels();
    measure_uses();
    measure_last_source();

    printf("\n== end\n");
    uninstall(FALSE);
    DeleteFileA("a.msi");
    DeleteFileA("files\\shared.txt"); DeleteFileA("files\\own.txt"); DeleteFileA("files\\extra.txt");
    RemoveDirectoryA("files");
    printf("done\n");
    return 0;
}
