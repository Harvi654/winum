/* MEASURE, third round: states of features that follow their parent (the second
 * round had a root feature with that attribute, and costing failed), the size
 * MsiEnumClientsEx returns, and MsiProvideComponent with a missing file.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define MEASURE2_MAIN measure2_main
#include "measure2.c"

static void measure_parents(void)
{
    static const struct feature list[] =
    {
        {"pl", "", 0, 0, 1}, {"ps", "", 0, 1, 1}, {"pb", "", 0, 2, 1}, {"p8", "", 8, 2, 1}, {"p16", "", 16, 2, 1}, {"pe", "", 0, -1, 1},
        {"l_l2", "pl", 2, 0, 1}, {"l_s2", "pl", 2, 1, 1}, {"l_b2", "pl", 2, 2, 1}, {"l_b10", "pl", 10, 2, 1}, {"l_b18", "pl", 18, 2, 1},
        {"l_e2", "pl", 2, -1, 1}, {"l_e10", "pl", 10, -1, 1}, {"s_l2", "ps", 2, 0, 1}, {"s_b2", "ps", 2, 2, 1}, {"s_e2", "ps", 2, -1, 1},
        {"b_l2", "pb", 2, 0, 1}, {"b_s2", "pb", 2, 1, 1}, {"b_b2", "pb", 2, 2, 1}, {"8_b2", "p8", 2, 2, 1}, {"8_l2", "p8", 2, 0, 1}, {"8_b0", "p8", 0, 2, 1},
        {"16_b2", "p16", 2, 2, 1}, {"16_l2", "p16", 2, 0, 1}, {"e_l2", "pe", 2, 0, 1}, {"e_b2", "pe", 2, 2, 1}, {"g_b2", "l_b2", 2, 2, 1}, {"g_b0", "l_b2", 0, 2, 1},
        {"b36", "", 36, 2, 1}, {"b63", "", 61, 2, 1}, {"b5", "", 5, 2, 1},
    };
    static const char *actions[] = {"CostInitialize", "FileCost", "CostFinalize"};
    static const struct { const char *feature; INSTALLSTATE state; } sets[] =
        {{"pb", INSTALLSTATE_SOURCE}, {"pb", INSTALLSTATE_ABSENT}, {"pb", INSTALLSTATE_ADVERTISED}, {"pb", INSTALLSTATE_LOCAL}};
    static const char *checked[] = {"pb", "b_l2", "b_s2", "b_b2"};
    MSIHANDLE package;
    DWORD states;
    UINT i, j, r;

    printf("\n== states and parents\n");
    for (j = 0; j < 3; j++)
    {
        static const int words[] = {0, 2, 0};
        if (!(package = open_states("{5A0C1D14-3B77-4E0A-9C51-0D8E6F2A7B05}", list, sizeof(list) / sizeof(list[0]), words[j], j == 2, 0))) continue;
        for (i = 0; i < 3; i++)
        {
            r = MsiDoActionA(package, actions[i]);
            if (j && i < 2) continue;
            printf("%s, %s %u:\n", j ? j == 1 ? "compressed" : "disabled" : "plain", actions[i], r);
            for (r = 0; r < sizeof(list) / sizeof(list[0]); r++)
            {
                states = 0xdeadbeef;
                printf(" %s %u", list[r].name, MsiGetFeatureValidStatesA(package, list[r].name, &states));
                printf(" %#lx;", states);
            }
            printf("\n");
        }
        if (!j) for (i = 0; i < 4; i++)
        {
            printf("%s to %d: %u;", sets[i].feature, sets[i].state, MsiSetFeatureStateA(package, sets[i].feature, sets[i].state));
            for (r = 0; r < 4; r++)
            {
                INSTALLSTATE installed = 99, action = 99;
                MsiGetFeatureStateA(package, checked[r], &installed, &action);
                printf(" %s action %d", checked[r], action);
                printf(" %u", MsiGetFeatureValidStatesA(package, checked[r], &states));
                printf(" %#lx;", states);
            }
            printf("\n");
        }
        MsiCloseHandle(package);
    }
    DeleteFileA("states2.msi");
}

static void measure_sid_size(void)
{
    UINT (WINAPI *enumW)(const WCHAR *, const WCHAR *, DWORD, DWORD, WCHAR *, MSIINSTALLCONTEXT *, WCHAR *, DWORD *) = (void *)GetProcAddress(msi, "MsiEnumClientsExW");
    static const WCHAR shared[] = L"" SHARED;
    static const DWORD sizes[] = {0, 1, 5, 0xffff};
    WCHAR sidW[256], productW[39];
    char sid[256], product[39];
    DWORD size, length, i;
    UINT r;

    printf("\n== size of the sid\n");
    fresh();
    size = 256; r = enum_clients_ex(SHARED, NULL, 2, 0, product, NULL, sid, &size); length = strlen(sid);
    printf("A: %u, returned size is the length: %d\n", r, size == length);
    fresh();
    size = 256; r = enumW(shared, NULL, 2, 0, productW, NULL, sidW, &size);
    printf("W: %u, returned size is the length: %d\n", r, size == length);
#define SHOW(what) printf("%s size %lu buffer %lu: %u, size - length %ld, size - 2 * length %ld%s\n", what, sizes[i / 2], i & 1, r, \
                          (long)(size - length), (long)(size - 2 * length), size == sizes[i / 2] ? ", not changed" : "")
    for (i = 0; i < 7; i++)
    {
        fresh();
        size = sizes[i / 2]; r = enum_clients_ex(SHARED, NULL, 2, 0, product, NULL, i & 1 ? sid : NULL, &size); SHOW("A");
        fresh();
        size = sizes[i / 2]; r = enumW(shared, NULL, 2, 0, productW, NULL, i & 1 ? sidW : NULL, &size); SHOW("W");
    }
    fresh(); size = length; r = enum_clients_ex(SHARED, NULL, 2, 0, product, NULL, sid, &size); printf("A, length: %u %ld\n", r, (long)(size - length));
    fresh(); size = length + 1; r = enum_clients_ex(SHARED, NULL, 2, 0, product, NULL, sid, &size); printf("A, length + 1: %u %ld\n", r, (long)(size - length));
    fresh(); size = length; r = enumW(shared, NULL, 2, 0, productW, NULL, sidW, &size); printf("W, length: %u %ld\n", r, (long)(size - length));
    fresh(); size = length + 1; r = enumW(shared, NULL, 2, 0, productW, NULL, sidW, &size); printf("W, length + 1: %u %ld\n", r, (long)(size - length));
}

static void provide(const char *what, const char *product, const char *feature, const char *component, DWORD mode)
{
    char path[MAX_PATH] = "untouched";
    DWORD size = sizeof(path), count = 0xdead;
    WORD date;
    UINT r = MsiProvideComponentA(product, feature, component, mode, path, &size);
    const char *name = strrchr(path, '\\');

    printf("provide %s, mode %ld: %u '%s'", what, (long)mode, r, name ? name : path);
    MsiGetFeatureUsageA(PRODUCT_A, "main", &count, &date);
    printf(" count %lu\n", count);
}

static void measure_provide(void)
{
    static const DWORD modes[] = {(DWORD)-2, (DWORD)-1, (DWORD)-4, (DWORD)-3, 0, 1, 2, REINSTALLMODE_FILEMISSING, REINSTALLMODE_FILEMISSING | REINSTALLMODE_MACHINEDATA, 0x10000};
    char own[MAX_PATH], shared[MAX_PATH];
    DWORD size, i;
    UINT r;

    printf("\n== provide a component\n");
    size = sizeof(own); own[0] = 0; MsiGetComponentPathA(PRODUCT_A, OWN, own, &size);
    size = sizeof(shared); shared[0] = 0; MsiGetComponentPathA(PRODUCT_A, SHARED, shared, &size);
    for (i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) provide("own", PRODUCT_A, "main", OWN, modes[i]);
    provide("unknown component", PRODUCT_A, "main", UNKNOWN, 0);
    provide("unknown component", PRODUCT_A, "main", UNKNOWN, (DWORD)-1);
    provide("unknown feature", PRODUCT_A, "nosuch", OWN, 0);
    provide("unknown feature", PRODUCT_A, "nosuch", OWN, (DWORD)-1);
    provide("absent feature", PRODUCT_A, "absent", OWN, (DWORD)-1);
    provide("unknown product", UNKNOWN, "main", OWN, 0);
    provide("unknown product", UNKNOWN, "main", OWN, (DWORD)-1);
    provide("bad product", "garbage", "main", OWN, (DWORD)-1);
    provide("no feature", PRODUCT_A, NULL, OWN, (DWORD)-1);
    provide("no component", PRODUCT_A, "main", NULL, (DWORD)-1);
    provide("user", PRODUCT_U, "main", SHARED, 0);
    r = MsiProvideComponentA(PRODUCT_A, "main", OWN, 0, NULL, NULL); printf("no buffer: %u\n", r);
    size = 3; r = MsiProvideComponentA(PRODUCT_A, "main", OWN, 0, own, &size); printf("small buffer: %u %s\n", r, size > 3 ? "larger" : "not larger");
    size = sizeof(own); MsiGetComponentPathA(PRODUCT_A, OWN, own, &size);

    printf("the file of the component is gone: %d\n", DeleteFileA(own));
    printf("state %d, component %d\n", MsiQueryFeatureStateA(PRODUCT_A, "main"), MsiGetComponentPathA(PRODUCT_A, OWN, NULL, NULL));
    provide("own", PRODUCT_A, "main", OWN, (DWORD)-2);
    provide("own", PRODUCT_A, "main", OWN, (DWORD)-1);
    printf("use, no detection %d,", MsiUseFeatureExA(PRODUCT_A, "main", (DWORD)-2, 0));
    printf(" use, existing %d,", MsiUseFeatureExA(PRODUCT_A, "main", (DWORD)-1, 0));
    printf(" use %d\n", MsiUseFeatureA(PRODUCT_A, "main"));
    provide("shared, in the same feature", PRODUCT_A, "main", SHARED, (DWORD)-1);
    provide("own", PRODUCT_A, "main", OWN, 0);
    printf("file is back: %d\n", GetFileAttributesA(own) != INVALID_FILE_ATTRIBUTES);
    DeleteFileA(own);
    provide("own, reinstall missing", PRODUCT_A, "main", OWN, REINSTALLMODE_FILEMISSING);
    printf("file is back: %d\n", GetFileAttributesA(own) != INVALID_FILE_ATTRIBUTES);
    DeleteFileA(own);
    provide("shared, in the same feature", PRODUCT_A, "main", SHARED, 0);
    printf("file is back: %d\n", GetFileAttributesA(own) != INVALID_FILE_ATTRIBUTES);
    DeleteFileA(own);
    provide("own, source resolution off", PRODUCT_A, "main", OWN, (DWORD)-3);
    printf("file is back: %d\n", GetFileAttributesA(own) != INVALID_FILE_ATTRIBUTES);
    MoveFileA("files", "moved");
    DeleteFileA(own);
    provide("own, source gone", PRODUCT_A, "main", OWN, 0);
    printf("file is back: %d\n", GetFileAttributesA(own) != INVALID_FILE_ATTRIBUTES);
    provide("own, source gone", PRODUCT_A, "main", OWN, (DWORD)-1);
    MoveFileA("moved", "files");
    provide("absent feature", PRODUCT_A, "absent", OWN, 0);
    printf("absent feature is now %d\n", MsiQueryFeatureStateA(PRODUCT_A, "absent"));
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

    printf("msi measure 3, %u bits\n", (UINT)sizeof(void *) * 8);
    measure_parents();
    printf("\n== install\n");
    uninstall(TRUE);
    CreateDirectoryA("files", NULL);
    write_file("files\\shared.txt");
    write_file("files\\own.txt");
    create_product("a.msi", PRODUCT_A, "{5A0C1D30-3B77-4E0A-9C51-0D8E6F2A7B21}", TRUE);
    create_product("u.msi", PRODUCT_U, "{5A0C1D32-3B77-4E0A-9C51-0D8E6F2A7B23}", FALSE);
    printf("a: %u\n", install("a.msi"));
    printf("u: %u\n", install("u.msi"));
    measure_sid_size();
    measure_provide();
    printf("\n== end\n");
    uninstall(FALSE);
    DeleteFileA("a.msi"); DeleteFileA("u.msi");
    DeleteFileA("files\\shared.txt"); DeleteFileA("files\\own.txt");
    RemoveDirectoryA("files");
    /* last, because it may not come back */
    if (!wine) printf("elevated, nothing to return: %u\n", MsiIsProductElevatedA(UNKNOWN, NULL));
    printf("done\n");
    return 0;
}
