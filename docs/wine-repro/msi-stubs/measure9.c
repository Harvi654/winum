/* MEASURE: a full drive with two equal volumes behind its folders, a question of the second review of 2026-12-29. One
 * volume needs more than it has, a file on the other one gets smaller. Prints facts only. Uses the helpers of
 * measure7.c.
 *
 *   measure9.exe <v> <p> <q>   <v>: the root of a small drive; <p>, <q>: folders of it that are volumes of the same size
 *
 * Nothing is installed: it ends with InstallValidate. equal.cmd makes the volumes on Windows, disks.sh for Wine.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define MEASURE7_MAIN measure7_main
#include "measure7.c"

/* with data, and stops when the volume is full */
static void fill(const char *folder, const char *name, int size)
{
    static char data[65536];
    char path[MAX_PATH];
    HANDLE file;
    DWORD done;

    sprintf(path, "%s%s%s", folder, folder[strlen(folder) - 1] == '\\' ? "" : "\\", name);
    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) { printf(" cannot make %s: %lu\n", name, GetLastError()); return; }
    for (; size > 0; size -= sizeof(data)) if (!WriteFile(file, data, sizeof(data), &done, NULL)) { printf(" %s: full\n", name); break; }
    CloseHandle(file);
}

static void shrink(const char *title, const char *grows, int size, const char *shrinks, int from, BOOL swap)
{
    struct place a = {grows, 1, size}, b = {shrinks, 1, 1}, places[2];
    char name[MAX_PATH];
    DWORD len = 8;
    char value[8] = "";
    MSIHANDLE package;
    UINT r[4];

    places[swap] = a;
    places[!swap] = b;
    sprintf(name, "x%d_0", !swap);
    fill(shrinks, name, from);
    printf("\n== %s%s\n", title, swap ? ", the other order" : "");
    printf(" free, in KB: root %d, %s %d, %s %d\n", (int)(free_of("V:\\") / 1024), grows, (int)(free_of(grows) / 1024),
           shrinks, (int)(free_of(shrinks) / 1024));
    printf(" %s needs %d KB, a file of %d KB in %s gets smaller\n", grows, size / 1024, from / 1024, shrinks);
    create_places(places, 2, NULL);
    if ((package = open_places(places, 2)))
    {
        r[0] = MsiDoActionA(package, "CostInitialize");
        r[1] = MsiDoActionA(package, "FileCost");
        r[2] = MsiDoActionA(package, "CostFinalize");
        r[3] = MsiDoActionA(package, "InstallValidate");
        MsiGetPropertyA(package, "OutOfDiskSpace", value, &len);
        printf(" costing %u %u %u, InstallValidate %u, OutOfDiskSpace '%s', MsiVerifyDiskSpace %u\n", r[0], r[1], r[2], r[3],
               value, MsiVerifyDiskSpace(package));
        costs(package, "c0", INSTALLSTATE_LOCAL); costs(package, "c1", INSTALLSTATE_LOCAL);
        MsiCloseHandle(package);
    }
    sprintf(value, "x%d_0", !swap);
    sprintf(name, "%s\\%s", shrinks, value);
    DeleteFileA(name);
    DeleteFileA("place.msi");
}

int main(int argc, char *argv[])
{
    char sub[2][MAX_PATH];
    int i, volume;

    setvbuf(stdout, NULL, _IONBF, 0);
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);
    GetCurrentDirectoryA(sizeof(dir), dir);
    printf("msi measure 9, %u bits\n", (UINT)sizeof(void *) * 8);
    if (argc != 4) { printf("measure9.exe <v> <p> <q>\n"); return 1; }
    volume = free_of(argv[2]) / MB;
    if (volume < 12 || free_of(argv[2]) != free_of(argv[3])) { printf("%s and %s are not equal\n", argv[2], argv[3]); return 1; }

    /* the root keeps about 1 MB, and the first volume loses what the file on the other one takes */
    fill(argv[1], "root", free_of(argv[1]) - MB);
    fill(argv[2], "same", 6 * MB);
    volume = volume - 6;
    for (i = 0; i < 2; i++)
    {
        shrink("equal volumes, one gets space, the other is too small", argv[2], (volume + 4) * MB, argv[3], 6 * MB, i);
        shrink("equal volumes, one gets space, the other has enough", argv[2], (volume - 2) * MB, argv[3], 2 * MB, i);
    }
    DeleteFileA("V:\\p\\same");
    for (i = 0; i < 2; i++) { sprintf(sub[i], "%s\\%c", argv[2], 'x' + i); CreateDirectoryA(sub[i], NULL); }
    for (i = 0; i < 2; i++)
        shrink("one volume, two folders, enough only with the freed space", sub[0], (volume + 4) * MB, sub[1], 6 * MB, i);
    shrink("the drive itself has enough with the freed space", argv[2], 4 * MB, argv[3], 6 * MB, 0);
    for (i = 0; i < 2; i++) RemoveDirectoryA(sub[i]);
    sprintf(sub[0], "%s%sroot", argv[1], argv[1][strlen(argv[1]) - 1] == '\\' ? "" : "\\");
    DeleteFileA(sub[0]);
    printf("done\n");
    return 0;
}
