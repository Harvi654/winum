/* Enumerates components of the machine, of a user without components and of two more users, for
 * msi-enum-components-speed.patch. The keys are made here, so it is for Wine only (Windows wants real products): run
 * it with and without the patch and compare. Use a prefix made for tests.
 *
 * Original code, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define _WIN32_MSI 500
#include <windows.h>
#include <msi.h>
#include <stdio.h>
#include <string.h>

/* not in every import library */
static UINT (WINAPI *pMsiEnumComponentsExA)(const char *, DWORD, DWORD, char *, MSIINSTALLCONTEXT *, char *, DWORD *);

#define ROOT "Software\\Microsoft\\Windows\\CurrentVersion\\Installer\\UserData\\"
static const struct { const char *sid; int first, count; } users[] =
{
    {"S-1-5-18", 0, 40},
    {"S-1-5-21-1-2-3-1001", 20, 30},  /* shares 20 with the machine */
    {"S-1-5-21-1-2-3-1002", 0, 0},
    {"S-1-5-21-1-2-3-1003", 45, 10},  /* shares 5 with the first user */
};

static void component_key(char *key, int user, int i)
{
    sprintf(key, ROOT "%s\\Components\\%08X000000000000000000000000", users[user].sid, 0x5A0C0000 + i * 7919 % 4096);
}

static void enumerate(const char *what, const char *sid, DWORD context)
{
    static char seen[400][120];
    DWORD index, count = 0, machine = 0, twice = 0, hash = 0, i, size;
    MSIINSTALLCONTEXT found;
    char guid[39], user[80];
    UINT r;

    for (index = 0; index < 400; index++)
    {
        const char *p;
        guid[0] = user[0] = 0; found = 0; size = sizeof(user);
        r = pMsiEnumComponentsExA(sid, context, index, guid, &found, user, &size);
        if (r) break;
        sprintf(seen[index], "%s %d %s %lu", guid, found, user, size);
        for (p = seen[index]; *p; p++) hash = hash * 31 + *p;
        for (i = 0; i < index; i++) if (!strcmp(seen[i], seen[index])) twice++;
        if (found == MSIINSTALLCONTEXT_MACHINE) machine++;
        count++;
    }
    printf("%-34s %lu, of the machine %lu, twice %lu, end %u, hash %08lx\n", what, count, machine, twice, r, hash);
    if (count) printf("   first %s\n   last  %s\n", seen[0], seen[count - 1]);
    r = pMsiEnumComponentsExA(sid, context, count + 1, guid, NULL, NULL, NULL); printf("   one further: %u\n", r);
    if (count > 3)
    {
        size = 80; r = pMsiEnumComponentsExA(sid, context, 0, guid, &found, user, &size);
        printf("   again from 0: %u, %s\n", r, strncmp(guid, seen[0], 38) ? "another one" : "the same");
    }
}

int main(void)
{
    char key[300];
    int u, i;
    HKEY hkey;

    pMsiEnumComponentsExA = (void *)GetProcAddress(LoadLibraryA("msi.dll"), "MsiEnumComponentsExA");
    for (u = 0; u < 4; u++)
    {
        sprintf(key, ROOT "%s\\Components", users[u].sid);
        if (!RegCreateKeyExA(HKEY_LOCAL_MACHINE, key, 0, NULL, 0, KEY_ALL_ACCESS | KEY_WOW64_64KEY, NULL, &hkey, NULL)) RegCloseKey(hkey);
        for (i = 0; i < users[u].count; i++)
        {
            component_key(key, u, users[u].first + i);
            if (!RegCreateKeyExA(HKEY_LOCAL_MACHINE, key, 0, NULL, 0, KEY_ALL_ACCESS | KEY_WOW64_64KEY, NULL, &hkey, NULL)) RegCloseKey(hkey);
        }
    }
    enumerate("everyone, all contexts", "S-1-1-0", MSIINSTALLCONTEXT_ALL);
    enumerate("everyone, users only", "S-1-1-0", MSIINSTALLCONTEXT_USERUNMANAGED);
    enumerate("everyone, machine only", "S-1-1-0", MSIINSTALLCONTEXT_MACHINE);
    enumerate("current user, all contexts", NULL, MSIINSTALLCONTEXT_ALL);
    enumerate("first user, all contexts", users[1].sid, MSIINSTALLCONTEXT_ALL);
    enumerate("first user, no machine", users[1].sid, MSIINSTALLCONTEXT_USERUNMANAGED);
    enumerate("user without components", users[2].sid, MSIINSTALLCONTEXT_USERUNMANAGED);
    enumerate("unknown user", "S-1-5-21-9-9-9-9", MSIINSTALLCONTEXT_USERUNMANAGED);
    return 0;
}
