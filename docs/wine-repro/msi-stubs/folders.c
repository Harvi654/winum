/* Volumes behind the folders of a drive whose root is too small. Windows reports the drive in all these cases, see
 * measure7.c. Wine looks at the volumes, because Z: and other folders of a prefix are often other disks, and must not
 * miss one that is too small, whatever the order, the number and the size of the volumes are.
 *
 * For Wine only, folders.sh makes the volumes: V:\\ 16 MB; e1, e2 64 MB each, e2 with 45 MB in use; f1, f2 48 MB each,
 * both empty; n0 to n8 20 to 28 MB.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define MEASURE7_MAIN measure7_main
#include "measure7.c"

static int wrong;

/* in the order given and in the other one */
static void expect(const char *title, const struct place *places, UINT count, BOOL full)
{
    struct place order[16];
    MSIHANDLE package;
    UINT i, turn, r;

    for (turn = 0; turn < 2; turn++)
    {
        for (i = 0; i < count; i++) order[i] = places[turn ? count - 1 - i : i];
        create_places(order, count, NULL);
        if (!(package = open_places(order, count))) { wrong++; return; }
        MsiDoActionA(package, "CostInitialize"); MsiDoActionA(package, "FileCost"); MsiDoActionA(package, "CostFinalize");
        r = MsiDoActionA(package, "InstallValidate");
        printf("%-62s %s%s\n", turn ? "  the other order" : title, r ? "reported" : "fits",
               (!r) == full ? ", WRONG" : "");
        if ((!r) == full) wrong++;
        MsiCloseHandle(package);
        DeleteFileA("place.msi");
    }
}

int main(void)
{
    static const char *n[] = {"V:\\n0", "V:\\n1", "V:\\n2", "V:\\n3", "V:\\n4", "V:\\n5", "V:\\n6", "V:\\n7", "V:\\n8"};
    struct place many[9];
    int i;

    setvbuf(stdout, NULL, _IONBF, 0);
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    GetCurrentDirectoryA(sizeof(dir), dir);
    printf("free, in MB:");
    for (i = 0; i < 9; i++) printf(" %d", (int)(free_of(n[i]) / MB));
    printf("; e1 %d, e2 %d, f1 %d, f2 %d, V: %d\n", (int)(free_of("V:\\e1") / MB), (int)(free_of("V:\\e2") / MB),
           (int)(free_of("V:\\f1") / MB), (int)(free_of("V:\\f2") / MB), (int)(free_of("V:\\") / MB));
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
    printf("%d wrong\n", wrong);
    return wrong;
}
