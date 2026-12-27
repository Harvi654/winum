/* What does an input region of many parts cost the compositor? A checkerboard, the worst case. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *   gcc -O2 -o region-cost region-cost.c -lwayland-client && ./region-cost
 * It opens no window. The time is until the compositor has answered, so it has worked through all parts by then. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <wayland-client.h>

static struct wl_compositor *compositor;

static void found( void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version )
{
    (void)data; (void)version;
    if (!strcmp( interface, "wl_compositor" )) compositor = wl_registry_bind( registry, name, &wl_compositor_interface, 1 );
}
static void gone( void *data, struct wl_registry *registry, uint32_t name ) { (void)data; (void)registry; (void)name; }
static const struct wl_registry_listener listener = { found, gone };

static double now(void) { struct timespec t; clock_gettime( CLOCK_MONOTONIC, &t ); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }

int main(void)
{
    static const int sizes[] = { 1, 1024, 2048, 4096, 8192, 16384, 32768 };
    struct wl_display *display = wl_display_connect( NULL );
    struct wl_surface *surface;
    unsigned int i;

    if (!display) { printf( "INVALID no Wayland\n" ); return 2; }
    wl_registry_add_listener( wl_display_get_registry( display ), &listener, NULL );
    wl_display_roundtrip( display );
    if (!compositor) { printf( "INVALID no wl_compositor\n" ); return 2; }
    surface = wl_compositor_create_surface( compositor );
    for (i = 0; i < sizeof(sizes) / sizeof(*sizes); i++)
    {
        double best = 1e9;
        int n, try;
        for (try = 0; try < 5; try++)
        {
            struct wl_region *region = wl_compositor_create_region( compositor );
            double start = now();
            for (n = 0; n < sizes[i]; n++) wl_region_add( region, n % 64 * 2 + n / 64 % 2, n / 64, 1, 1 );
            wl_surface_set_input_region( surface, region );
            wl_region_destroy( region );
            wl_surface_commit( surface );
            if (wl_display_roundtrip( display ) < 0) { printf( "INVALID the compositor closed the connection at %d parts\n", sizes[i] ); return 2; }
            if (now() - start < best) best = now() - start;
        }
        printf( "%6d parts: %8.2f ms\n", sizes[i], best );
        fflush( stdout );
        if (best > 2000) break;
    }
    wl_display_disconnect( display );
    return 0;
}
