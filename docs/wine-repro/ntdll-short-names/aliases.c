/* Two files whose short names collide in Wine: the short name that Wine made for the first one before
 * ntdll-short-name-extension.patch is the one that the patch makes for the second one. Every way to a file is
 * followed to its contents. With an argument it only looks at a folder that is there, for a prefix from before the
 * update: aliases.exe <folder>. The names are for Wine; on Windows only the first part has a meaning.
 *
 *   aliases.exe same           two files that had the same short name before the patch, in both orders of creation
 *   aliases.exe same <folder>  only looks at such a folder. Run it with the Wine from before and with the patched one:
 *                              the former name has to lead to the same file.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static const struct { const char *name, *text, *former, *present; } files[] =
{
    {"test-library-182.dll", "A", "TEST~ASU.DLL", "TEST~XGF.DLL"},
    {"test-library-211.dll", "B", "TEST~PV3.DLL", "TEST~ASU.DLL"},
};
static char dir[MAX_PATH];
static int failures;

static const char *contents(const char *name)
{
    static char text[2][8];
    static int next;
    char path[MAX_PATH], *buffer = text[next ^= 1];
    DWORD size = 0;
    HANDLE file;

    sprintf(path, "%s\\%s", dir, name);
    file = CreateFileA(path, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return "none";
    ReadFile(file, buffer, 7, &size, NULL);
    CloseHandle(file);
    buffer[size] = 0;
    return buffer;
}

static const char *long_name(const char *name)
{
    static char buffer[MAX_PATH];
    char path[MAX_PATH];

    sprintf(path, "%s\\%s", dir, name);
    if (!GetLongPathNameA(path, buffer, sizeof(buffer))) return "none";
    return strrchr(buffer, '\\') + 1;
}

static const char *found_name(const char *name)
{
    static WIN32_FIND_DATAA data;
    char path[MAX_PATH];
    HANDLE find;

    sprintf(path, "%s\\%s", dir, name);
    if ((find = FindFirstFileA(path, &data)) == INVALID_HANDLE_VALUE) return "none";
    FindClose(find);
    return data.cFileName;
}

static void check(const char *what, const char *got, const char *expected)
{
    BOOL good = !strcmp(got, expected);
    if (!good) failures++;
    printf("  %-44s %s%s%s\n", what, got, good ? "" : ", expected ", good ? "" : expected);
}

static void look(BOOL first, BOOL second)
{
    char path[MAX_PATH], name[MAX_PATH], text[100];
    const BOOL there[] = {first, second};
    int i;

    for (i = 0; i < 2; i++)
    {
        if (!there[i]) continue;
        check(files[i].name, contents(files[i].name), files[i].text);
        sprintf(path, "%s\\%s", dir, files[i].name);
        GetShortPathNameA(path, name, sizeof(name));
        sprintf(text, "its short name %s", strrchr(name, '\\') + 1);
        check(text, contents(strrchr(name, '\\') + 1), files[i].text);
        check("  long name of that", long_name(strrchr(name, '\\') + 1), files[i].name);
    }
    if (!GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version")) return;
    for (i = 0; i < 2; i++)
    {
        int owner = !i ? (second ? 1 : 0) : 1; /* the present name of the second file wins */

        if (!there[i]) continue;
        sprintf(text, "former short name %s", files[i].former);
        check(text, contents(files[i].former), files[owner].text);
        check("  found by it", found_name(files[i].former), files[owner].name);
        check("  long name of it", long_name(files[i].former), files[owner].name);
    }
}

static void create(int i)
{
    char path[MAX_PATH];
    HANDLE file;
    DWORD size;

    sprintf(path, "%s\\%s", dir, files[i].name);
    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    WriteFile(file, files[i].text, 1, &size, NULL);
    CloseHandle(file);
}

static void clean(void)
{
    char path[MAX_PATH];
    int i;
    for (i = 0; i < 2; i++) { sprintf(path, "%s\\%s", dir, files[i].name); DeleteFileA(path); }
}

/* No present name is meant, so nothing says which file it was. Earlier versions opened the first one in the order of
 * the folder, and every function has to agree on it. */
static const char *const same[] = {"test-library-95.dll", "test-library-10260.dll"};

static void look_same(void)
{
    static const char former[] = "TEST~ZOE.DLL";
    char path[MAX_PATH], name[MAX_PATH], text[100], opened[8];
    int i;

    for (i = 0; i < 2; i++)
    {
        sprintf(path, "%s\\%s", dir, same[i]);
        GetShortPathNameA(path, name, sizeof(name));
        sprintf(text, "%s, short name %s", same[i], strrchr(name, '\\') + 1);
        check(text, contents(strrchr(name, '\\') + 1), i ? "D" : "C");
    }
    if (!GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version")) return;
    strcpy(opened, contents(former));
    printf("  former short name %s opens              %s\n", former, opened);
    if (*opened != 'C' && *opened != 'D') { failures++; return; }
    check("  found by it", found_name(former), same[*opened == 'D']);
    check("  long name of it", long_name(former), same[*opened == 'D']);
}

static void create_file(const char *name, const char *text)
{
    char path[MAX_PATH];
    HANDLE file;
    DWORD size;

    sprintf(path, "%s\\%s", dir, name);
    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    WriteFile(file, text, 1, &size, NULL);
    CloseHandle(file);
}

static void test_same(void)
{
    char path[MAX_PATH];
    int i, turn;

    for (turn = 0; turn < 2; turn++)
    {
        printf("two files with one former name, %s first\n", same[turn]);
        create_file(same[turn], turn ? "D" : "C");
        create_file(same[!turn], turn ? "C" : "D");
        look_same();
        for (i = 0; i < 2; i++) { sprintf(path, "%s\\%s", dir, same[i]); DeleteFileA(path); }
    }
}

int main(int argc, char *argv[])
{
    if (argc > 2 && !strcmp(argv[1], "same"))
    {
        strcpy(dir, argv[2]);
        printf("a folder from before, two files with one former name\n");
        look_same();
        printf("%d failures\n", failures);
        return failures;
    }
    if (argc > 1 && !strcmp(argv[1], "same"))
    {
        GetCurrentDirectoryA(sizeof(dir), dir);
        strcat(dir, "\\same");
        CreateDirectoryA(dir, NULL);
        test_same();
        RemoveDirectoryA(dir);
        printf("%d failures\n", failures);
        return failures;
    }
    if (argc > 1)
    {
        strcpy(dir, argv[1]);
        printf("a folder from before\n");
        look(TRUE, TRUE);
        printf("%d failures\n", failures);
        return failures;
    }
    GetCurrentDirectoryA(sizeof(dir), dir);
    strcat(dir, "\\aliases");
    CreateDirectoryA(dir, NULL);
    printf("both files, the first one first\n"); create(0); create(1); look(TRUE, TRUE); clean();
    printf("both files, the second one first\n"); create(1); create(0); look(TRUE, TRUE); clean();
    printf("only the first file\n"); create(0); look(TRUE, FALSE); clean();
    printf("only the second file\n"); create(1); look(FALSE, TRUE); clean();
    RemoveDirectoryA(dir);
    printf("%d failures\n", failures);
    return failures;
}
