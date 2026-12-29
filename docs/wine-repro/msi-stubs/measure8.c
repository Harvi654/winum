/* MEASURE: with which level of the user interface a feature is installed on demand, and what is left of a product when
 * that fails. Prints facts only. Uses the packages and helpers of measure6.c.
 *
 * It installs a small package of its own and removes it. Run it as administrator in a VM, in an empty folder.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define MEASURE6_MAIN measure6_main
#include "measure6.c"

#define KEY "Software\\winum-msi-measure"

/* the package writes the level it sees */
static void create_level_package(void)
{
    MSIHANDLE db;

    create_product("a.msi", PRODUCT_A, "{5A0C1D30-3B77-4E0A-9C51-0D8E6F2A7B21}", TRUE);
    MsiOpenDatabaseA("a.msi", MSIDBOPEN_TRANSACT, &db);
    run(db, "INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`) VALUES ('extra', '" EXTRA "', 'APP', 0, 'extra.txt')");
    run(db, "INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`) VALUES ('extra.txt', 'extra', 'extra.txt', 5, 8192, 3)");
    run(db, "INSERT INTO `Feature` (`Feature`, `Title`, `Display`, `Level`, `Attributes`) VALUES ('extra', 'extra', 3, 100, 0)");
    run(db, "INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('extra', 'extra')");
    run(db, "CREATE TABLE `Registry` (`Registry` CHAR(72) NOT NULL, `Root` SHORT NOT NULL, `Key` CHAR(255) NOT NULL LOCALIZABLE, `Name` CHAR(255) LOCALIZABLE, `Value` LONGCHAR LOCALIZABLE, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Registry`)");
    run(db, "INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) VALUES ('r1', 2, '" KEY "', 'extra', '[UILevel]', 'extra')");
    run(db, "INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) VALUES ('r2', 2, '" KEY "', 'own', '[UILevel]', 'own')");
    run(db, "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('WriteRegistryValues', 5000)");
    run(db, "INSERT INTO `InstallExecuteSequence` (`Action`, `Sequence`) VALUES ('RemoveRegistryValues', 2600)");
    MsiDatabaseCommit(db);
    MsiCloseHandle(db);
}

static void seen_level(const char *what, UINT result, const char *name)
{
    REGSAM views[] = {KEY_WOW64_32KEY, KEY_WOW64_64KEY};
    char value[16] = "nothing";
    DWORD size = sizeof(value);
    HKEY key;
    UINT i;

    for (i = 0; i < 2; i++)
    {
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, KEY, 0, KEY_READ | KEY_WRITE | views[i], &key)) continue;
        if (!RegQueryValueExA(key, name, NULL, NULL, (BYTE *)value, &size)) RegDeleteValueA(key, name);
        RegCloseKey(key);
    }
    printf("  %-40s %u: installed with level %s, level is now %d\n", what, result, value, MsiSetInternalUI(INSTALLUILEVEL_NOCHANGE, NULL));
}

/* each level in a process of its own, 0 is one that never sets it */
static void measure_level(int level)
{
    char own[MAX_PATH];
    DWORD size = sizeof(own);
    UINT r;

    own[0] = 0; MsiGetComponentPathA(PRODUCT_A, OWN, own, &size);
    printf("\n== level %d\n", level);
    if (level) MsiSetInternalUI(level, NULL);
    r = provide_one("extra", EXTRA, 0); seen_level("provide, feature is not installed", r, "extra");
    r = MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_ABSENT); seen_level("configure feature, absent", r, "extra");
    r = MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_LOCAL); seen_level("configure feature, local", r, "extra");
    DeleteFileA(own);
    r = provide_one("main", OWN, 0); seen_level("provide, file is gone", r, "own");
    r = MsiReinstallFeatureA(PRODUCT_A, "main", REINSTALLMODE_MACHINEDATA | REINSTALLMODE_FILEMISSING); seen_level("reinstall feature", r, "own");
    r = MsiReinstallProductA(PRODUCT_A, REINSTALLMODE_MACHINEDATA | REINSTALLMODE_FILEMISSING); seen_level("reinstall product", r, "own");
    MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_ABSENT);
}

static void product_state(const char *when)
{
    static const char *files[] = {"shared.txt", "own.txt", "extra.txt"};
    char path[MAX_PATH], code[33], key[256], name[MAX_PATH];
    DWORD size, i, value;
    HKEY hkey;

    printf(" %s: product %d, main %d, extra %d;", when, MsiQueryProductStateA(PRODUCT_A), MsiQueryFeatureStateA(PRODUCT_A, "main"), MsiQueryFeatureStateA(PRODUCT_A, "extra"));
    GetEnvironmentVariableA("ProgramFiles(x86)", path, sizeof(path));
    for (i = 0; i < 3; i++)
    {
        sprintf(name, "%s\\winummsi\\%s", path, files[i]);
        if (GetFileAttributesA(name) == INVALID_FILE_ATTRIBUTES) sprintf(name, "%s\\winummsi\\%s", getenv("ProgramFiles"), files[i]);
        printf(" %s %s,", files[i], GetFileAttributesA(name) == INVALID_FILE_ATTRIBUTES ? "missing" : "there");
    }
    size = sizeof(path); path[0] = 0;
    printf(" name %u,", MsiGetProductInfoA(PRODUCT_A, "InstalledProductName", path, &size));
    size = sizeof(path); path[0] = 0;
    MsiGetProductInfoA(PRODUCT_A, "LocalPackage", path, &size);
    printf(" local package %s,", GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES ? "missing" : "there");
    size = sizeof(path);
    printf(" own component %d,", MsiGetComponentPathA(PRODUCT_A, OWN, path, &size));
    size = sizeof(path);
    printf(" extra component %d,", MsiGetComponentPathA(PRODUCT_A, EXTRA, path, &size));
    squash(PRODUCT_A, code);
    sprintf(key, "Software\\Classes\\Installer\\Features\\%s", code);
    size = sizeof(path); path[0] = 0; value = 1;
    if (!RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ | KEY_WOW64_64KEY, &hkey))
    {
        value = RegQueryValueExA(hkey, "extra", NULL, NULL, (BYTE *)path, &size);
        RegCloseKey(hkey);
    }
    printf(" key of extra %s", value ? "missing" : *path == 6 ? "absent" : "there");
    sprintf(key, "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" PRODUCT_A);
    value = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ | KEY_WOW64_64KEY, &hkey);
    if (value) value = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ | KEY_WOW64_32KEY, &hkey);
    if (!value) RegCloseKey(hkey);
    printf(", uninstall key %s\n", value ? "missing" : "there");
}

static void measure_failure(void)
{
    char own[MAX_PATH], package[MAX_PATH + 32];
    DWORD size = sizeof(own);
    UINT r;

    printf("\n== an installation that fails\n");
    own[0] = 0; MsiGetComponentPathA(PRODUCT_A, OWN, own, &size);
    product_state("before");
    MoveFileA("files", "moved");
    r = MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_LOCAL); printf(" add the feature, source gone: %u\n", r);
    product_state("after");
    r = provide_one("extra", EXTRA, 0); printf(" provide, source gone: %u\n", r);
    product_state("after");
    sprintf(package, "%s\\a.msi", dir);
    r = MsiInstallProductA(package, "ADDLOCAL=extra"); printf(" install with ADDLOCAL, source gone: %u\n", r);
    product_state("after");
    DeleteFileA(own);
    r = MsiReinstallFeatureA(PRODUCT_A, "main", REINSTALLMODE_FILEMISSING); printf(" repair, source gone: %u\n", r);
    product_state("after");
    MoveFileA("moved", "files");
    r = MsiReinstallFeatureA(PRODUCT_A, "main", REINSTALLMODE_FILEMISSING); printf(" repair: %u\n", r);
    product_state("after");
    r = MsiConfigureFeatureA(PRODUCT_A, "extra", INSTALLSTATE_LOCAL); printf(" add the feature: %u\n", r);
    product_state("after");
    uninstall(FALSE);
    MoveFileA("files", "moved");
    r = install("a.msi"); printf(" first installation, source gone: %u\n", r);
    product_state("after");
    MoveFileA("moved", "files");
}

int main(int argc, char *argv[])
{
    static const int levels[] = {0, INSTALLUILEVEL_NONE, INSTALLUILEVEL_BASIC, INSTALLUILEVEL_REDUCED, INSTALLUILEVEL_BASIC | INSTALLUILEVEL_PROGRESSONLY};
    char name[MAX_PATH], command[MAX_PATH + 16];
    UINT i;

    setvbuf(stdout, NULL, _IONBF, 0);
    GetCurrentDirectoryA(sizeof(dir), dir);
    msi = GetModuleHandleA("msi.dll");
    if (argc > 1) { measure_level(atoi(argv[1])); return 0; }
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);

    printf("msi measure 8, %u bits\n", (UINT)sizeof(void *) * 8);
    uninstall(TRUE);
    CreateDirectoryA("files", NULL);
    write_file("files\\shared.txt"); write_file("files\\own.txt"); write_file("files\\extra.txt");
    create_level_package();
    printf("a: %u\n", install("a.msi"));
    GetModuleFileNameA(NULL, name, sizeof(name));
    for (i = 0; i < 5; i++)
    {
        STARTUPINFOA startup = {sizeof(startup)};
        PROCESS_INFORMATION process;

        sprintf(command, "\"%s\" %d", name, levels[i]);
        if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process)) continue;
        if (WaitForSingleObject(process.hProcess, 60000)) { printf("! does not end\n"); TerminateProcess(process.hProcess, 1); }
        CloseHandle(process.hThread); CloseHandle(process.hProcess);
    }
    measure_failure();

    printf("\n== end\n");
    uninstall(FALSE);
    RegDeleteKeyExA(HKEY_LOCAL_MACHINE, KEY, KEY_WOW64_32KEY, 0);
    RegDeleteKeyExA(HKEY_LOCAL_MACHINE, KEY, KEY_WOW64_64KEY, 0);
    DeleteFileA("a.msi");
    DeleteFileA("files\\shared.txt"); DeleteFileA("files\\own.txt"); DeleteFileA("files\\extra.txt");
    RemoveDirectoryA("files");
    printf("done\n");
    return 0;
}
