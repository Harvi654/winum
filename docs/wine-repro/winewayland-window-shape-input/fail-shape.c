/* Every second time the Wayland driver finds no memory for the parts of a shape. For hit-paths.c in Wine: a shape that could not be made the first time has to be made
 * with the next flush, although it didn't change (R70). AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *   gcc -shared -fPIC -O2 -o fail-shape.so fail-shape.c && LD_PRELOAD=./fail-shape.so ... */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void *malloc( size_t size )
{
    static void *(*next)( size_t );
    static int calls;
    Dl_info info;

    if (!next) next = dlsym( RTLD_NEXT, "malloc" );
    if (size == 2048 * 16 && dladdr( __builtin_return_address( 0 ), &info ) && info.dli_fname && strstr( info.dli_fname, "winewayland.so" ) && !(calls++ % 2))
    {
        if (write( 2, "no memory for the shape\n", 24 ) < 0) return NULL;
        return NULL;
    }
    return next( size );
}
