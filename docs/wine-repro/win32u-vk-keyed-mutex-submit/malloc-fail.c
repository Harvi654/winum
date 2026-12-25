/* Lets one allocation of win32u.so fail inside a queue submission (finding R23). Load it with LD_PRELOAD.
 * shim.c arms it when the program asks for the status of a fence, and disarms it when the submission
 * reaches the driver. Only for alloc.c, in the container.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>

extern void *__libc_malloc(size_t size);
static __thread int armed;

__attribute__((visibility("default"))) void malloc_fail_arm(int on)
{
    armed = on;
}

__attribute__((visibility("default"))) void *malloc(size_t size)
{
    Dl_info info;
    if (armed)
    {
        int on = armed;
        armed = 0; /* dladdr must not come back here */
        if (dladdr(__builtin_return_address(0), &info) && info.dli_fname && strstr(info.dli_fname, "/win32u.so"))
        {
            errno = ENOMEM;
            return NULL;
        }
        armed = on;
    }
    return __libc_malloc(size);
}
