/* vptr: a virtual pointer that stays connected (zwlr_virtual_pointer_v1).
 * Commands on stdin, one per line, coordinates in layout (logical) pixels:
 *   move X Y      absolute motion
 *   click         left button press and release
 * Extent W H is the layout size (argv[1] argv[2]). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <linux/input-event-codes.h>
#include <wayland-client.h>
#include "wlr-virtual-pointer-unstable-v1-client-protocol.h"

static struct zwlr_virtual_pointer_manager_v1 *manager;
static struct wl_seat *seat;

static void global( void *data, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t ver )
{
    if (!strcmp( iface, zwlr_virtual_pointer_manager_v1_interface.name ))
        manager = wl_registry_bind( reg, name, &zwlr_virtual_pointer_manager_v1_interface, 1 );
    else if (!strcmp( iface, wl_seat_interface.name ) && !seat)
        seat = wl_registry_bind( reg, name, &wl_seat_interface, 1 );
}
static void global_remove( void *data, struct wl_registry *reg, uint32_t name ) {}
static const struct wl_registry_listener listener = { global, global_remove };

static unsigned int now_ms(void) { struct timespec ts; clock_gettime( CLOCK_MONOTONIC, &ts ); return ts.tv_sec * 1000 + ts.tv_nsec / 1000000; }

int main( int argc, char **argv )
{
    unsigned int w = argc > 2 ? atoi( argv[1] ) : 3072, h = argc > 2 ? atoi( argv[2] ) : 1728;
    struct wl_display *dpy = wl_display_connect( NULL );
    struct zwlr_virtual_pointer_v1 *ptr;
    char line[256];
    if (!dpy) { fprintf( stderr, "no display\n" ); return 1; }
    wl_registry_add_listener( wl_display_get_registry( dpy ), &listener, NULL );
    wl_display_roundtrip( dpy );
    if (!manager) { fprintf( stderr, "no virtual pointer manager\n" ); return 1; }
    ptr = zwlr_virtual_pointer_manager_v1_create_virtual_pointer( manager, seat );
    wl_display_roundtrip( dpy );
    printf( "ready\n" ); fflush( stdout );
    while (fgets( line, sizeof(line), stdin ))
    {
        int x, y;
        if (sscanf( line, "move %d %d", &x, &y ) == 2)
        {
            zwlr_virtual_pointer_v1_motion_absolute( ptr, now_ms(), x, y, w, h );
            zwlr_virtual_pointer_v1_frame( ptr );
        }
        else if (!strncmp( line, "click", 5 ))
        {
            zwlr_virtual_pointer_v1_button( ptr, now_ms(), BTN_LEFT, WL_POINTER_BUTTON_STATE_PRESSED );
            zwlr_virtual_pointer_v1_frame( ptr );
            zwlr_virtual_pointer_v1_button( ptr, now_ms(), BTN_LEFT, WL_POINTER_BUTTON_STATE_RELEASED );
            zwlr_virtual_pointer_v1_frame( ptr );
        }
        wl_display_flush( dpy );
        wl_display_roundtrip( dpy );
        printf( "ok\n" ); fflush( stdout );
    }
    zwlr_virtual_pointer_v1_destroy( ptr );
    wl_display_roundtrip( dpy );
    return 0;
}
