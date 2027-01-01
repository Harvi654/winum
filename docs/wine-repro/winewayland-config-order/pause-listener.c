/* LD_PRELOAD: after a thread has made a wl_callback, and before that one has a listener, everything is sent to the compositor, as another
 * thread may do at any time, and the thread stops for PAUSE_MS. For R175: libwayland drops an event of an object without a listener, so
 * the answer is lost if another thread handles it in that time.
 *   gcc -shared -fPIC -o pause-listener.so pause-listener.c -Wl,--no-as-needed -lwayland-client -ldl
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct wl_proxy;
struct wl_display;
extern const char *wl_proxy_get_class( struct wl_proxy *proxy );
extern int wl_display_flush( struct wl_display *display );

static struct wl_display *display;

struct wl_display *wl_display_connect( const char *name )
{
    struct wl_display *(*real)( const char * ) = dlsym( RTLD_NEXT, "wl_display_connect" );
    return display = real( name );
}

int wl_proxy_add_listener( struct wl_proxy *proxy, void (**functions)(void), void *data )
{
    static int (*real)( struct wl_proxy *, void (**)(void), void * );
    const char *ms = getenv( "PAUSE_MS" );

    if (!real) real = dlsym( RTLD_NEXT, "wl_proxy_add_listener" );
    if (ms && display && !strcmp( wl_proxy_get_class( proxy ), "wl_callback" ))
    {
        wl_display_flush( display );
        usleep( atoi( ms ) * 1000 );
    }
    return real( proxy, functions, data );
}
