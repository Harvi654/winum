/* Is the 64-bit key of a keyed mutex compared in full?
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

#define HIGH (((UINT64)1 << 32) | 5)

int main(void)
{
    struct create2 args = {0};
    kmt_handle local, global;
    struct waiter w;
    UINT data = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    if (!(local = kmt_create(&global)) || kmt_acquire(local, 0, 300)) return 3;
    printf("case=released_high release=0x%08lx", kmt_release(local, HIGH));
    printf(" acquire_low=0x%08lx", kmt_acquire(local, 5, 300));
    kmt_release(local, HIGH); /* only succeeds when the low key matched */
    printf(" acquire_high=0x%08lx\n", kmt_acquire(local, HIGH, 300));
    kmt_destroy(local);

    if (!(local = kmt_create(&global)) || kmt_acquire(local, 0, 300)) return 3;
    printf("case=released_low release=0x%08lx", kmt_release(local, 5));
    printf(" acquire_high=0x%08lx", kmt_acquire(local, HIGH, 300));
    kmt_release(local, 5);
    printf(" acquire_low=0x%08lx\n", kmt_acquire(local, 5, 300));
    kmt_destroy(local);

    args.key = HIGH;
    args.data = &data;
    args.size = sizeof(data);
    printf("case=created_high create=0x%08lx", p_create(&args));
    printf(" acquire_low=0x%08lx", kmt_acquire(args.local, 5, 300));
    kmt_release(args.local, HIGH);
    printf(" acquire_high=0x%08lx\n", kmt_acquire(args.local, HIGH, 300));
    kmt_destroy(args.local);

    /* A pending request for the low key while the high one is released. */
    if (!(local = kmt_create(&global)) || kmt_acquire(local, 0, 300)) return 3;
    wait_start(&w, kmt_open(global), 5, 1000);
    if (!wait_pending(&w, 150)) return 3;
    printf("case=pending_low release_high=0x%08lx", kmt_release(local, HIGH));
    WaitForSingleObject(w.thread, 3000);
    printf(" waiter=0x%08lx\n", w.status);
    printf("measurement=COMPLETE\n");
    return 0;
}
