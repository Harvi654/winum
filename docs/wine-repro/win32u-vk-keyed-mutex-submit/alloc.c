/* Finding R23. What does a queue submission report when memory runs out after it took a keyed mutex?
 * One call has COUNT batches, each acquires and releases the same mutex. The more batches, the more
 * memory win32u needs, so each COUNT fails at another place. Needs shim.c and malloc-fail.c.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define main submit_main
#include "submit.c"
#undef main

#define FIRST(path) (path == 1 ? 8 : 18) /* vkQueueSubmit2 needs less memory */
#define LAST 29
#define STEPS 12

static int run_alloc(uint32_t count)
{
    VkWin32KeyedMutexAcquireReleaseInfoKHR infos[LAST];
    VkSubmitInfo submits[LAST];
    VkSubmitInfo2 submits2[LAST];
    uint64_t from[LAST], to[LAST];
    uint32_t timeout = 500, i;
    struct shared a = {0};
    VkFence fence;
    VkResult vr;

    if (!load_kmt() || !load_vulkan() || !create_shared(&a)) return 3;
    fence = create_fence();
    memset(infos, 0, sizeof(infos));
    memset(submits, 0, sizeof(submits));
    memset(submits2, 0, sizeof(submits2));
    for (i = 0; i < count; ++i)
    {
        from[i] = i;
        to[i] = i + 1;
        infos[i].sType = VK_STRUCTURE_TYPE_WIN32_KEYED_MUTEX_ACQUIRE_RELEASE_INFO_KHR;
        infos[i].acquireCount = infos[i].releaseCount = 1;
        infos[i].pAcquireSyncs = infos[i].pReleaseSyncs = &a.memory;
        infos[i].pAcquireKeys = &from[i];
        infos[i].pAcquireTimeouts = &timeout;
        infos[i].pReleaseKeys = &to[i];
        submits[i].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submits2[i].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
        submits[i].pNext = submits2[i].pNext = &infos[i];
    }
    p_vkGetFenceStatus(device, fence); /* the next allocation of win32u fails */
    vr = path == 1 ? p_vkQueueSubmit(queue, count, submits, fence) : p_vkQueueSubmit2(queue, count, submits2, fence);
    printf("path=%d count=%u submit=%d gpu=%s", path, count, vr, done(fence));
    for (i = 0; i <= count; ++i)
        if (!other_acquire(&a, i)) break;
    if (i > count) printf(" mutex=LOCKED");
    else printf(" mutex=key%u,fence%u", i, (unsigned int)a.fence);
    printf(" %s\n", !vr && strcmp(done(fence), "done") ? "FALSE_SUCCESS" : vr && i ? "CHANGED_BUT_FAILED" : "ok");
    return 0;
}

int main(int argc, char **argv)
{
    uint32_t count;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc == 3)
    {
        path = atoi(argv[2]);
        TerminateProcess(GetCurrentProcess(), run_alloc(atoi(argv[1])));
    }
    for (path = 1; path <= 2; ++path)
        for (count = FIRST(path); count < (uint32_t)FIRST(path) + STEPS; ++count)
        {
            STARTUPINFOA startup = {.cb = sizeof(startup)};
            PROCESS_INFORMATION info;
            char line[MAX_PATH + 32];
            DWORD code = 0;
            snprintf(line, sizeof(line), "\"%s\" %u %d", argv[0], count, path);
            if (!CreateProcessA(NULL, line, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &info)) return 2;
            if (WaitForSingleObject(info.hProcess, CASE_MS)) TerminateProcess(info.hProcess, 99);
            WaitForSingleObject(info.hProcess, 5000);
            GetExitCodeProcess(info.hProcess, &code);
            if (code) printf("path=%d count=%u exit=%lu\n", path, count, code);
            CloseHandle(info.hThread);
            CloseHandle(info.hProcess);
        }
    printf("finished\n");
    return 0;
}
