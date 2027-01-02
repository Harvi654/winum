/* A Wayland compositor that shows nothing and answers as it is told. For the order of requests and configs in winewayland.drv.
 *   order-compositor SOCKET-NAME [PROGRAM ARGUMENTS...]     ends with the program
 * A window tells it what to do with its title:
 *   !answer yes|no MS     a request for maximized, fullscreen or their end is granted or refused, MS later (0: at once). A late answer has
 *                         the state of the moment when it is sent, as the compositors do it that we know
 *   !answer old MS        granted, but a late answer has the state of the moment of the request
 *   !limits MS|off        a commit that changes the limits of the size gets a config of its own, MS later
 *   !send STATES W H      send a config now. STATES: m maximized, f fullscreen, a activated, - none
 * It never answers set_minimized, which xdg-shell allows. Each request for a state, config and ack is printed.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _GNU_SOURCE
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wayland-server.h>
#include "xdg-shell-server.h"
#include "viewporter-server.h"
#include "alpha-modifier-v1-server.h"

enum { MAXIMIZED = 1, FULLSCREEN = 2, ACTIVATED = 4 };
enum { WIDTH = 1280, HEIGHT = 800 };

struct surface { struct wl_resource *resource; struct toplevel *toplevel; unsigned int alpha, committed_alpha; };
struct toplevel
{
    struct wl_resource *resource, *xdg_surface;
    struct surface *surface;
    int state, limits, committed_limits, started;
};
struct later { struct toplevel *toplevel; struct wl_event_source *source; int states, sized, width, height; struct wl_list link; };

static struct wl_display *display;
static struct wl_list laters;
static int answer_yes = 1, answer_old, answer_ms, limits_ms = -1;

static const char *names( int states )
{
    static char text[4];
    char *p = text;
    if (states & MAXIMIZED) *p++ = 'm';
    if (states & FULLSCREEN) *p++ = 'f';
    if (states & ACTIVATED) *p++ = 'a';
    if (p == text) *p++ = '-';
    *p = 0;
    return text;
}

static void say( struct toplevel *toplevel, const char *what, const char *text, int number )
{
    printf( "COMPOSITOR %u %s %s %d\n", wl_resource_get_id( toplevel->resource ), what, text, number );
    fflush( stdout );
}

static void send_config( struct toplevel *toplevel, int states, int width, int height )
{
    struct wl_array array;
    uint32_t serial = wl_display_next_serial( display );

    wl_array_init( &array );
    if (states & MAXIMIZED) *(uint32_t *)wl_array_add( &array, 4 ) = XDG_TOPLEVEL_STATE_MAXIMIZED;
    if (states & FULLSCREEN) *(uint32_t *)wl_array_add( &array, 4 ) = XDG_TOPLEVEL_STATE_FULLSCREEN;
    if (states & ACTIVATED) *(uint32_t *)wl_array_add( &array, 4 ) = XDG_TOPLEVEL_STATE_ACTIVATED;
    xdg_toplevel_send_configure( toplevel->resource, width, height, &array );
    xdg_surface_send_configure( toplevel->xdg_surface, serial );
    wl_array_release( &array );
    say( toplevel, "config", names( states ), serial );
}

/* an ordinary one, with the size of the screen or the choice left to the program. states < 0: those of now */
static void config_now( struct toplevel *toplevel, int states )
{
    int full;
    if (states < 0) states = toplevel->state | ACTIVATED;
    full = states & (MAXIMIZED | FULLSCREEN);
    send_config( toplevel, states, full ? WIDTH : 0, full ? HEIGHT : 0 );
}

static int later_fires( void *data )
{
    struct later *later = data;
    if (later->sized)
    {
        later->toplevel->state = later->states & ~ACTIVATED;
        send_config( later->toplevel, later->states, later->width, later->height );
    }
    else config_now( later->toplevel, later->states );
    wl_list_remove( &later->link );
    wl_event_source_remove( later->source );
    free( later );
    return 0;
}

static struct later *config_later( struct toplevel *toplevel, int states, int ms )
{
    struct later *later;

    if (!ms)
    {
        config_now( toplevel, states );
        return NULL;
    }
    later = calloc( 1, sizeof(*later) );
    *later = (struct later){.toplevel = toplevel, .states = states};
    wl_list_insert( &laters, &later->link );
    later->source = wl_event_loop_add_timer( wl_display_get_event_loop( display ), later_fires, later );
    wl_event_source_timer_update( later->source, ms );
    return later;
}

static void change( struct toplevel *toplevel, const char *what, int set, int clear )
{
    say( toplevel, "request", what, 0 );
    if (answer_yes) toplevel->state = (toplevel->state | set) & ~clear;
    config_later( toplevel, answer_old ? toplevel->state | ACTIVATED : -1, answer_ms );
}

static void destroy( struct wl_client *client, struct wl_resource *resource ) { wl_resource_destroy( resource ); }
static void ignore() { }

/* xdg_toplevel */
static void set_title( struct wl_client *client, struct wl_resource *resource, const char *title )
{
    struct toplevel *toplevel = wl_resource_get_user_data( resource );
    char word[20], states[8];
    int ms, width, height, count;

    if (title[0] != '!') return;
    say( toplevel, "told", title, 0 );
    if (sscanf( title, "!answer %19s %d", word, &ms ) == 2) answer_yes = strcmp( word, "no" ), answer_old = !strcmp( word, "old" ), answer_ms = ms;
    else if (!strcmp( title, "!limits off" )) limits_ms = -1;
    else if (sscanf( title, "!limits %d", &ms ) == 1) limits_ms = ms;
    else if ((count = sscanf( title, "!send %7s %d %d %d", states, &width, &height, &ms )) >= 3)
    {
        int flags = (strchr( states, 'm' ) ? MAXIMIZED : 0) | (strchr( states, 'f' ) ? FULLSCREEN : 0) | (strchr( states, 'a' ) ? ACTIVATED : 0);
        if (count == 4)
        {
            struct later *later = config_later( toplevel, flags, ms );
            later->sized = 1;
            later->width = width;
            later->height = height;
            return;
        }
        toplevel->state = flags & ~ACTIVATED;
        send_config( toplevel, flags, width, height );
    }
}
static void set_maximized( struct wl_client *c, struct wl_resource *r ) { change( wl_resource_get_user_data( r ), "maximized", MAXIMIZED, 0 ); }
static void unset_maximized( struct wl_client *c, struct wl_resource *r ) { change( wl_resource_get_user_data( r ), "unmaximized", 0, MAXIMIZED ); }
static void set_fullscreen( struct wl_client *c, struct wl_resource *r, struct wl_resource *o ) { change( wl_resource_get_user_data( r ), "fullscreen", FULLSCREEN, 0 ); }
static void unset_fullscreen( struct wl_client *c, struct wl_resource *r ) { change( wl_resource_get_user_data( r ), "unfullscreen", 0, FULLSCREEN ); }
static void set_minimized( struct wl_client *c, struct wl_resource *r ) { say( wl_resource_get_user_data( r ), "request", "minimized", 0 ); }
static void set_limits( struct wl_client *c, struct wl_resource *r, int32_t width, int32_t height )
{
    struct toplevel *toplevel = wl_resource_get_user_data( r );
    toplevel->limits = width | height << 16;
}
static const struct xdg_toplevel_interface toplevel_functions =
{
    .destroy = destroy, .set_parent = ignore, .set_title = set_title, .set_app_id = ignore, .show_window_menu = ignore, .move = ignore, .resize = ignore,
    .set_max_size = set_limits, .set_min_size = ignore, .set_maximized = set_maximized, .unset_maximized = unset_maximized,
    .set_fullscreen = set_fullscreen, .unset_fullscreen = unset_fullscreen, .set_minimized = set_minimized,
};
static void toplevel_gone( struct wl_resource *resource )
{
    struct toplevel *toplevel = wl_resource_get_user_data( resource );
    struct later *later, *next;

    wl_list_for_each_safe( later, next, &laters, link ) if (later->toplevel == toplevel)
    {
        wl_list_remove( &later->link );
        wl_event_source_remove( later->source );
        free( later );
    }
    if (toplevel->surface) toplevel->surface->toplevel = NULL;
    if (toplevel->xdg_surface) wl_resource_set_user_data( toplevel->xdg_surface, NULL );
    free( toplevel );
}

/* xdg_surface: its data is the surface */
static void get_toplevel( struct wl_client *client, struct wl_resource *resource, uint32_t id )
{
    struct surface *surface = wl_resource_get_user_data( resource );
    struct toplevel *toplevel = calloc( 1, sizeof(*toplevel) );

    toplevel->surface = surface;
    toplevel->xdg_surface = resource;
    toplevel->resource = wl_resource_create( client, &xdg_toplevel_interface, wl_resource_get_version( resource ), id );
    wl_resource_set_implementation( toplevel->resource, &toplevel_functions, toplevel, toplevel_gone );
    surface->toplevel = toplevel;
}
static void ack( struct wl_client *client, struct wl_resource *resource, uint32_t serial )
{
    struct surface *surface = wl_resource_get_user_data( resource );
    if (surface && surface->toplevel) say( surface->toplevel, "ack", "", serial );
}
static void xdg_surface_gone( struct wl_resource *resource )
{
    struct surface *surface = wl_resource_get_user_data( resource );
    if (surface && surface->toplevel) surface->toplevel->xdg_surface = NULL;
}
static const struct xdg_surface_interface xdg_surface_functions =
{
    .destroy = destroy, .get_toplevel = get_toplevel, .get_popup = ignore, .set_window_geometry = ignore, .ack_configure = ack,
};
static void get_xdg_surface( struct wl_client *client, struct wl_resource *resource, uint32_t id, struct wl_resource *surface )
{
    struct wl_resource *new = wl_resource_create( client, &xdg_surface_interface, wl_resource_get_version( resource ), id );
    wl_resource_set_implementation( new, &xdg_surface_functions, wl_resource_get_user_data( surface ), xdg_surface_gone );
}
static const struct xdg_wm_base_interface wm_base_functions = {.destroy = destroy, .create_positioner = ignore, .get_xdg_surface = get_xdg_surface, .pong = ignore};

/* wl_surface */
static void attach( struct wl_client *client, struct wl_resource *resource, struct wl_resource *buffer, int32_t x, int32_t y )
{
    /* nothing is shown, so it is given back at once */
    if (buffer) wl_buffer_send_release( buffer );
}
static void frame( struct wl_client *client, struct wl_resource *resource, uint32_t id )
{
    struct wl_resource *callback = wl_resource_create( client, &wl_callback_interface, 1, id );
    wl_callback_send_done( callback, 0 );
    wl_resource_destroy( callback );
}
static void commit( struct wl_client *client, struct wl_resource *resource )
{
    struct surface *surface = wl_resource_get_user_data( resource );
    struct toplevel *toplevel = surface->toplevel;

    if (surface->alpha != surface->committed_alpha)
        printf( "COMPOSITOR surface %u has the transparency %u\n", wl_resource_get_id( resource ), surface->alpha / (UINT32_MAX / 255) );
    surface->committed_alpha = surface->alpha;
    fflush( stdout );
    if (!toplevel || !toplevel->xdg_surface) return;
    if (!toplevel->started)
    {
        toplevel->started = 1;
        config_now( toplevel, -1 );
    }
    else if (toplevel->limits != toplevel->committed_limits && limits_ms >= 0) config_later( toplevel, -1, limits_ms );
    toplevel->committed_limits = toplevel->limits;
}
static void surface_gone( struct wl_resource *resource )
{
    struct surface *surface = wl_resource_get_user_data( resource );
    if (surface->toplevel) surface->toplevel->surface = NULL;
    free( surface );
}
static const struct wl_surface_interface surface_functions =
{
    .destroy = destroy, .attach = attach, .damage = ignore, .frame = frame, .set_opaque_region = ignore, .set_input_region = ignore, .commit = commit,
    .set_buffer_transform = ignore, .set_buffer_scale = ignore, .damage_buffer = ignore,
};
static const struct wl_region_interface region_functions = {destroy, ignore, ignore};
static void create_surface( struct wl_client *client, struct wl_resource *resource, uint32_t id )
{
    struct surface *surface = calloc( 1, sizeof(*surface) );
    surface->alpha = surface->committed_alpha = UINT32_MAX;
    surface->resource = wl_resource_create( client, &wl_surface_interface, wl_resource_get_version( resource ), id );
    wl_resource_set_implementation( surface->resource, &surface_functions, surface, surface_gone );
}
static void create_region( struct wl_client *client, struct wl_resource *resource, uint32_t id )
{
    wl_resource_set_implementation( wl_resource_create( client, &wl_region_interface, 1, id ), &region_functions, NULL, NULL );
}
static const struct wl_compositor_interface compositor_functions = {create_surface, create_region};

/* what winewayland wants to have, and that does nothing here */
static const struct wl_subsurface_interface subsurface_functions = {destroy, ignore, ignore, ignore, ignore, ignore};
static void get_subsurface( struct wl_client *client, struct wl_resource *resource, uint32_t id, struct wl_resource *surface, struct wl_resource *parent )
{
    wl_resource_set_implementation( wl_resource_create( client, &wl_subsurface_interface, 1, id ), &subsurface_functions, NULL, NULL );
}
static const struct wl_subcompositor_interface subcompositor_functions = {destroy, get_subsurface};
static const struct wp_viewport_interface viewport_functions = {destroy, ignore, ignore};
static void get_viewport( struct wl_client *client, struct wl_resource *resource, uint32_t id, struct wl_resource *surface )
{
    wl_resource_set_implementation( wl_resource_create( client, &wp_viewport_interface, 1, id ), &viewport_functions, NULL, NULL );
}
static const struct wp_viewporter_interface viewporter_functions = {destroy, get_viewport};
static void set_multiplier( struct wl_client *client, struct wl_resource *resource, uint32_t factor )
{
    struct surface *surface = wl_resource_get_user_data( resource );
    surface->alpha = factor;
}
static const struct wp_alpha_modifier_surface_v1_interface alpha_surface_functions = {destroy, set_multiplier};
static void get_alpha_surface( struct wl_client *client, struct wl_resource *resource, uint32_t id, struct wl_resource *surface )
{
    wl_resource_set_implementation( wl_resource_create( client, &wp_alpha_modifier_surface_v1_interface, 1, id ), &alpha_surface_functions,
                                    wl_resource_get_user_data( surface ), NULL );
}
static const struct wp_alpha_modifier_v1_interface alpha_functions = {destroy, get_alpha_surface};
static const struct wl_output_interface output_functions = {destroy};

static void bind( struct wl_client *client, void *data, uint32_t version, uint32_t id )
{
    const struct wl_interface *interface = data;
    struct wl_resource *resource = wl_resource_create( client, interface, version, id );
    const void *functions = interface == &wl_compositor_interface ? (const void *)&compositor_functions :
                            interface == &wl_subcompositor_interface ? (const void *)&subcompositor_functions :
                            interface == &xdg_wm_base_interface ? (const void *)&wm_base_functions :
                            interface == &wp_alpha_modifier_v1_interface ? (const void *)&alpha_functions :
                            interface == &wl_output_interface ? (const void *)&output_functions : &viewporter_functions;

    wl_resource_set_implementation( resource, functions, NULL, NULL );
    if (interface != &wl_output_interface) return;
    wl_output_send_geometry( resource, 0, 0, 300, 200, 0, "none", "none", 0 );
    wl_output_send_mode( resource, WL_OUTPUT_MODE_CURRENT | WL_OUTPUT_MODE_PREFERRED, WIDTH, HEIGHT, 60000 );
    wl_output_send_scale( resource, 1 );
    if (version >= 4) wl_output_send_name( resource, "order-1" );
    wl_output_send_done( resource );
}

static int child_ends( int signal, void *data )
{
    while (waitpid( -1, NULL, WNOHANG ) > 0) if (data) wl_display_terminate( display );
    return 0;
}

int main( int argc, char **argv )
{
    static const struct { const struct wl_interface *interface; int version; } globals[] =
    {
        {&wl_compositor_interface, 4}, {&wl_subcompositor_interface, 1}, {&xdg_wm_base_interface, 2}, {&wl_output_interface, 4}, {&wp_viewporter_interface, 1},
        {&wp_alpha_modifier_v1_interface, 1},
    };
    unsigned int i;

    if (argc < 2) return 2;
    wl_list_init( &laters );
    display = wl_display_create();
    wl_display_init_shm( display );
    for (i = 0; i < sizeof(globals) / sizeof(globals[0]); i++)
        wl_global_create( display, globals[i].interface, globals[i].version, (void *)globals[i].interface, bind );
    if (wl_display_add_socket( display, argv[1] )) { perror( argv[1] ); return 1; }
    if (argc > 2)
    {
        wl_event_loop_add_signal( wl_display_get_event_loop( display ), SIGCHLD, child_ends, display );
        if (!fork())
        {
            sigset_t none;
            sigemptyset( &none );
            sigprocmask( SIG_SETMASK, &none, NULL );
            setenv( "WAYLAND_DISPLAY", argv[1], 1 );
            execvp( argv[2], argv + 2 );
            _exit( 127 );
        }
    }
    wl_display_run( display );
    wl_display_destroy( display );
    return 0;
}
