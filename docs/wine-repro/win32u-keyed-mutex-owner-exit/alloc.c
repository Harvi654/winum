/* Does a failed acquire leave the keyed mutex locked? Needs alloc-fail.c in wineserver, so this
 * runs in Wine only, see alloc.sh. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

#define SIZE 54321 /* the size that alloc-fail.c refuses while the file exists */
static BYTE buffer[SIZE], waiter_buffer[SIZE];

static void fail(BOOL on)
{
    if (on) CloseHandle(CreateFileW(L"C:\\fail", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL));
    else DeleteFileW(L"C:\\fail");
}

static LONG acquire(kmt_handle local, void *data, DWORD ms)
{
    LARGE_INTEGER timeout;
    struct acquire2 args = {0};
    timeout.QuadPart = ms * (LONGLONG)-10000;
    args.local = local;
    args.timeout = &timeout;
    args.data = data;
    args.size = SIZE;
    return p_acquire(&args);
}

static LONG release(kmt_handle local)
{
    struct release2 args = {local, 0, 7, NULL, 0};
    return p_release(&args);
}

static DWORD WINAPI thread(void *arg)
{
    return acquire(*(kmt_handle *)arg, waiter_buffer, 5000);
}

int main(void)
{
    struct create2 create = {0};
    struct open2 open = {0};
    kmt_handle h1, h2;
    HANDLE waiter;
    DWORD code = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    memset(buffer, 0x5a, sizeof(buffer));
    create.data = buffer;
    create.size = SIZE;
    if (p_create(&create)) return 3;
    h1 = create.local;
    open.global = create.global;
    open.data = buffer;
    open.size = SIZE;
    if (p_open(&open)) return 3;
    h2 = open.local;

    fail(TRUE);
    printf("case=free failed=0x%lx", acquire(h2, buffer, 300));
    fail(FALSE);
    printf(" fresh=0x%lx\n", acquire(h1, buffer, 300));

    fail(TRUE);
    printf("case=held failed=0x%lx", acquire(h2, buffer, 300));
    fail(FALSE);
    printf(" release=0x%lx", release(h1));
    printf(" fresh=0x%lx\n", acquire(h1, buffer, 300));

    /* the waiter has allocated all it needs before the release */
    waiter = CreateThread(NULL, 0, thread, &h2, 0, NULL);
    printf("case=collected pending=%d", WaitForSingleObject(waiter, 300) == WAIT_TIMEOUT);
    fail(TRUE);
    printf(" release=0x%lx", release(h1));
    WaitForSingleObject(waiter, 8000);
    GetExitCodeThread(waiter, &code);
    fail(FALSE);
    printf(" waiter=0x%lx data=%x/%x fresh=0x%lx\n", code, waiter_buffer[0], waiter_buffer[SIZE - 1], acquire(h1, buffer, 300));
    printf("measurement=COMPLETE\n");
    return 0;
}
