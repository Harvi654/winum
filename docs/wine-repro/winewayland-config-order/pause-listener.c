/* LD_PRELOAD: after a thread has made a wl_callback, and before that one has a listener, everything is sent to the compositor, as another
 * thread may do at any time, and the thread stops for PAUSE_MS. For R175: libwayland drops an event of an object without a listener, so
 * the answer is lost if another thread handles it in that time.
 * With OTHER_EVENT=1 in place of PAUSE_MS, for R182: before wl_display_dispatch_queue_pending() handles the events of a queue, an event that
 * has nothing to do with it waits in the queue of wl_display itself: the "delete_id" of a callback that is made here. libwayland handles
 * that one in the same call, and counts it too. Only after a thread has given a listener to a wl_callback. The thread that waits for the
 * events of the compositor stands still meanwhile, or it would handle that one first. Each such call is printed, so one sees how often
 * Wine asks.
 *   gcc -shared -fPIC -o pause-listener.so pause-listener.c -Wl,--no-as-needed -lwayland-client -ldl
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <wayland-client.h>

static struct wl_display *display;
static __thread int new_callback;
static volatile int hold;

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
    if (!strcmp( wl_proxy_get_class( proxy ), "wl_callback" )) new_callback = 1;
    if (ms && display && !strcmp( wl_proxy_get_class( proxy ), "wl_callback" ))
    {
        wl_display_flush( display );
        usleep( atoi( ms ) * 1000 );
    }
    return real( proxy, functions, data );
}

static void other_done( void *data, struct wl_callback *callback, uint32_t serial ) { }
static const struct wl_callback_listener other_listener = {other_done};

int wl_display_dispatch_queue_pending( struct wl_display *on, struct wl_event_queue *queue )
{
    static int (*real)( struct wl_display *, struct wl_event_queue * );
    static __thread int inside;
    char text[80];
    int ret, i;

    if (!real) real = dlsym( RTLD_NEXT, "wl_display_dispatch_queue_pending" );
    if (getenv( "OTHER_EVENT" ) && !inside && new_callback)
    {
        struct wl_event_queue *own = wl_display_create_queue( on );
        struct wl_display *wrapper = wl_proxy_create_wrapper( on );
        struct wl_callback *callback;
        struct pollfd fd = {wl_display_get_fd( on ), POLLIN};

        inside = hold = 1;
        new_callback = 0;
        wl_proxy_set_queue( (struct wl_proxy *)wrapper, own );
        callback = wl_display_sync( wrapper );
        /* not by our wl_proxy_add_listener(), that one may wait */
        ((int (*)( struct wl_proxy *, void (**)(void), void * ))dlsym( RTLD_NEXT, "wl_proxy_add_listener" ))
            ( (struct wl_proxy *)callback, (void (**)(void))&other_listener, NULL );
        wl_display_flush( on );
        for (i = 0; i < 100 && !wl_display_prepare_read_queue( on, own ); i++)
        {
            if (poll( &fd, 1, 10 ) > 0) wl_display_read_events( on );
            else wl_display_cancel_read( on );
        }
        ret = real( on, queue );
        hold = 0;
        snprintf( text, sizeof(text), "LIBRARY %d events handled\n", ret );
        if (write( 1, text, strlen( text ) ) < 0) ret = -1;
        real( on, own );
        wl_callback_destroy( callback );
        wl_proxy_wrapper_destroy( wrapper );
        wl_event_queue_destroy( own );
        inside = 0;
        return ret;
    }
    return real( on, queue );
}

/* as the one of libwayland, but it stands still between the two halves if another thread wants that */
int wl_display_dispatch_queue( struct wl_display *on, struct wl_event_queue *queue )
{
    struct pollfd fd = {wl_display_get_fd( on ), POLLIN};
    int (*pending)( struct wl_display *, struct wl_event_queue * ) = dlsym( RTLD_NEXT, "wl_display_dispatch_queue_pending" );

    if (!getenv( "OTHER_EVENT" )) return ((int (*)( struct wl_display *, struct wl_event_queue * ))dlsym( RTLD_NEXT, "wl_display_dispatch_queue" ))( on, queue );
    if (!wl_display_prepare_read_queue( on, queue ))
    {
        wl_display_flush( on );
        if (poll( &fd, 1, -1 ) > 0) wl_display_read_events( on );
        else wl_display_cancel_read( on );
    }
    while (hold) usleep( 100 );
    return pending( on, queue );
}
