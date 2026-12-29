/* Volumes behind the folders of a drive whose root is too small. Windows reports the drive in all these cases, see
 * measure7.c and measure9.c. Wine looks at the volumes, because Z: and other folders of a prefix are often other
 * disks, and must not miss one that is too small, whatever the order, the number and the size of the volumes are.
 * Nothing is installed, "fits" means that InstallValidate lets the installation go on.
 *
 * For Wine only, folders.sh makes the volumes: V:\\ 16 MB; e1, e2 64 MB each, e2 with 45 MB in use; f1, f2 48 MB each,
 * both empty; n0 to n8 20 to 28 MB.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define MEASURE7_MAIN measure7_main
#include "measure7.c"

enum verdict { FITS, REPORTED, OTHER };

struct outcome { UINT initialize, cost, finalize, validate, verify; char property[8]; };

static int wrong;

/* A full disk is only the disk's fault when all three say so. */
static enum verdict judge(const struct outcome *o)
{
    if (o->initialize || o->cost || o->finalize) return OTHER;
    if (!o->validate && !strcmp(o->property, "0") && !o->verify) return FITS;
    if (o->validate == ERROR_INSTALL_FAILURE && !strcmp(o->property, "1") && o->verify == ERROR_DISK_FULL) return REPORTED;
    return OTHER;
}

static void print(const char *title, const struct outcome *o, enum verdict expected)
{
    static const char *names[] = {"fits", "reported", "another reason"};
    enum verdict got = judge(o);

    printf("%-64s costing %u %u %u, InstallValidate %u, OutOfDiskSpace '%s', MsiVerifyDiskSpace %u: %s%s\n", title,
           o->initialize, o->cost, o->finalize, o->validate, o->property, o->verify, names[got],
           got == expected ? "" : ", WRONG");
    if (got != expected) wrong++;
}

static BOOL validate(const struct place *places, UINT count, BOOL costing, struct outcome *o)
{
    DWORD size = sizeof(o->property);
    MSIHANDLE package;

    memset(o, 0, sizeof(*o));
    create_places(places, count, NULL);
    if (!(package = open_places(places, count))) { printf("no package\n"); wrong++; return FALSE; }
    if (costing)
    {
        o->initialize = MsiDoActionA(package, "CostInitialize");
        o->cost = MsiDoActionA(package, "FileCost");
        o->finalize = MsiDoActionA(package, "CostFinalize");
    }
    o->validate = MsiDoActionA(package, "InstallValidate");
    MsiGetPropertyA(package, "OutOfDiskSpace", o->property, &size);
    o->verify = MsiVerifyDiskSpace(package);
    MsiCloseHandle(package);
    DeleteFileA("place.msi");
    return TRUE;
}

/* with data, write_file makes files that take no space */
static void fill_file(const char *name, int size)
{
    static char data[MB];
    HANDLE file = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    DWORD done;

    for (; size > 0; size -= MB) if (!WriteFile(file, data, MB, &done, NULL) || done != MB) { printf("disk full\n"); wrong++; break; }
    CloseHandle(file);
}

/* in the order given and in the other one */
static void expect(const char *title, const struct place *places, UINT count, BOOL full)
{
    struct place order[16];
    struct outcome o;
    UINT i, turn;

    for (turn = 0; turn < 2; turn++)
    {
        for (i = 0; i < count; i++) order[i] = places[turn ? count - 1 - i : i];
        if (validate(order, count, TRUE, &o)) print(turn ? "  the other order" : title, &o, full ? REPORTED : FITS);
    }
}

/* The second place has a file that gets smaller. In both orders, so the name of the file is another one. */
static void expect_shrink(const char *title, const char *grows, int size, const char *shrinks, int from, BOOL full)
{
    char name[MAX_PATH];
    struct outcome o;
    UINT turn;

    for (turn = 0; turn < 2; turn++)
    {
        struct place places[2] = {{grows, 1, size}, {shrinks, 1, 1}}, order[2];

        order[0] = places[turn];
        order[1] = places[!turn];
        sprintf(name, "%s\\x%u_0", shrinks, !turn);
        fill_file(name, from);
        if (!turn) printf("  free now, in MB: %s %d, %s %d\n", grows, (int)(free_of(grows) / MB), shrinks, (int)(free_of(shrinks) / MB));
        if (validate(order, 2, TRUE, &o)) print(turn ? "  the other order" : title, &o, full ? REPORTED : FITS);
        DeleteFileA(name);
    }
}

static int CALLBACK cancel(void *context, UINT type, const char *message)
{
    return (type & 0xff000000) == INSTALLMESSAGE_OUTOFDISKSPACE ? IDCANCEL : 0;
}

int main(void)
{
    static const char *n[] = {"V:\\n0", "V:\\n1", "V:\\n2", "V:\\n3", "V:\\n4", "V:\\n5", "V:\\n6", "V:\\n7", "V:\\n8"};
    struct place many[9];
    struct outcome o;
    int i;

    setvbuf(stdout, NULL, _IONBF, 0);
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    GetCurrentDirectoryA(sizeof(dir), dir);
    printf("free, in MB:");
    for (i = 0; i < 9; i++) printf(" %d", (int)(free_of(n[i]) / MB));
    printf("; e1 %d, e2 %d, f1 %d, f2 %d, V: %d\n", (int)(free_of("V:\\e1") / MB), (int)(free_of("V:\\e2") / MB),
           (int)(free_of("V:\\f1") / MB), (int)(free_of("V:\\f2") / MB), (int)(free_of("V:\\") / MB));
    if (!free_of("V:\\e2") || free_of("V:\\e2") >= 30 * MB || free_of("V:\\") >= 17 * MB)
    {
        printf("these are not the volumes of folders.sh\n");
        return 1;
    }
    {
        struct place p[] = {{"V:\\e1", 1, 40 * MB}, {"V:\\e2", 1, MB}};
        expect("same size, both have enough", p, 2, FALSE);
    }
    {
        struct place p[] = {{"V:\\e2", 1, 30 * MB}, {"V:\\e1", 1, MB}};
        expect("same size, the fuller one is too small", p, 2, TRUE);
    }
    {
        struct place p[] = {{"V:\\e1\\x", 1, 20 * MB}, {"V:\\e1\\y", 1, 20 * MB}};
        expect("two folders of one volume, enough together", p, 2, FALSE);
    }
    {
        struct place p[] = {{"V:\\e1\\x", 1, 40 * MB}, {"V:\\e1\\y", 1, 40 * MB}};
        expect("two folders of one volume, too much together", p, 2, TRUE);
    }
    {
        struct place p[] = {{"V:\\e1\\x", 1, 40 * MB}, {"V:\\e2", 1, MB}, {"V:\\e1\\y", 1, 40 * MB}};
        expect("the same with another volume between them", p, 3, TRUE);
    }
    {
        struct place p[] = {{"V:\\f1", 1, 18 * MB}, {"V:\\f2", 1, 18 * MB}};
        expect("same size and free space, enough on one", p, 2, FALSE);
    }
    {
        struct place p[] = {{"V:\\f1", 1, 30 * MB}, {"V:\\f2", 1, 30 * MB}};
        expect("same size and free space, enough on each only (as Windows)", p, 2, TRUE);
    }
    for (i = 0; i < 9; i++) { many[i].dir = n[i]; many[i].count = 1; many[i].size = 10 * MB; }
    expect("nine volumes with enough space", many, 9, FALSE);
    many[8].size = 40 * MB;
    expect("nine volumes, the last one is too small", many, 9, TRUE);

    /* what gets free on one volume does not help another one that has the same size and free space */
    fill_file("V:\\f1\\filled", 8 * MB);
    i = free_of("V:\\f1") / MB;
    expect_shrink("equal volumes, one gets space, the other is too small", "V:\\f1", (i + 5) * MB, "V:\\f2", 8 * MB, TRUE);
    DeleteFileA("V:\\f1\\filled");
    CreateDirectoryA("V:\\f1\\x", NULL);
    CreateDirectoryA("V:\\f1\\y", NULL);
    expect_shrink("one volume, two folders, enough only with that space (as Windows)", "V:\\f1\\x", (i + 5) * MB, "V:\\f1\\y", 8 * MB, TRUE);
    expect_shrink("one volume, two folders, enough without the freed space", "V:\\f1\\x", (i - 2) * MB, "V:\\f1\\y", 8 * MB, FALSE);
    expect_shrink("one folder, enough only with the freed space", "V:\\f1", (i + 5) * MB, "V:\\f1", 8 * MB, FALSE);
    expect_shrink("one folder, too small also with the freed space", "V:\\f1", (i + 20) * MB, "V:\\f1", 8 * MB, TRUE);
    RemoveDirectoryA("V:\\f1\\x");
    RemoveDirectoryA("V:\\f1\\y");

    /* controls: a failure that is not a full disk must not pass as one, and success needs the costing */
    {
        struct place p[] = {{"V:\\e2", 1, 30 * MB}};
        INSTALLUILEVEL level = MsiSetInternalUI(INSTALLUILEVEL_BASIC, NULL);

        MsiSetExternalUIA(cancel, INSTALLLOGMODE_OUTOFDISKSPACE, NULL);
        if (validate(p, 1, TRUE, &o)) print("control: cancelled by the user", &o, OTHER);
        MsiSetExternalUIA(NULL, 0, NULL);
        MsiSetInternalUI(level, NULL);
        if (validate(p, 1, FALSE, &o)) print("control: without costing", &o, OTHER);
    }
    printf("%d wrong\n", wrong);
    return wrong;
}
