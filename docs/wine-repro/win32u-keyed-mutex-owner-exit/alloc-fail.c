/* LD_PRELOAD for wineserver: one allocation size fails while the file $WINUM_FAIL exists.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <unistd.h>

void *malloc(size_t size)
{
    static void *(*next)(size_t);
    const char *path;

    if (!next) next = (void *(*)(size_t))dlsym(RTLD_NEXT, "malloc");
    if (size == 54321 && (path = getenv("WINUM_FAIL")) && !access(path, F_OK)) return NULL;
    return next(size);
}
