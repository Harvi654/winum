/* A keyed mutex is released or closed after its waiting processes were killed, but before the
 * server knows it. nested.sh does the killing. Wine only.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

int main(int argc, char **argv)
{
    kmt_handle local, global;
    int i, count;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    if (argc == 3 && !strcmp(argv[1], "nested-waiter"))
    {
        if (!(local = kmt_open(strtoul(argv[2], NULL, 16)))) return 3;
        printf("waiter=0x%lx\n", kmt_acquire(local, 0, 60000));
        return 0;
    }
    if (argc != 3) return 2;
    count = atoi(argv[2]);
    if (!(local = kmt_create(&global)) || kmt_acquire(local, 0, 500)) return 3;
    for (i = 0; i < count; ++i)
    {
        STARTUPINFOA startup = {.cb = sizeof(startup)};
        PROCESS_INFORMATION info;
        char line[2 * MAX_PATH];
        snprintf(line, sizeof(line), "\"%s\" nested-waiter %x", argv[0], global);
        if (!CreateProcessA(NULL, line, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &info)) return 3;
        CloseHandle(info.hThread);
        CloseHandle(info.hProcess);
    }
    Sleep(3000);
    printf("ready\n");
    Sleep(2000);
    if (!strcmp(argv[1], "release")) printf("release=0x%lx\n", kmt_release(local, 0));
    else printf("close=0x%lx\n", kmt_destroy(local));
    Sleep(500);
    printf("alive\n");
    return 0;
}
