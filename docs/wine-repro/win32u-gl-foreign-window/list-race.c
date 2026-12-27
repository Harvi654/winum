/* The list of windows of other processes, used by many threads. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * list-race.sh WINE_SOURCE takes the three functions out of the patched source and builds them with ThreadSanitizer, so no Wine is needed. Each thread adds the first window,
 * looks for ones that are gone, and takes its drawable away again: the list goes from empty to one and back all the time. Every drawable has to be freed once. */
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "windef.h"
#include "wine/list.h"

struct opengl_drawable { atomic_int ref; };
struct foreign_window { struct list entry; HWND hwnd; struct opengl_drawable *current_drawable, *unused_drawable; };

static atomic_int living, made;
static atomic_int alive[64];
static BOOL is_window( HWND hwnd ) { return alive[(ULONG_PTR)hwnd]; }
static void opengl_drawable_add_ref( struct opengl_drawable *drawable ) { drawable->ref++; }
static void opengl_drawable_release( struct opengl_drawable *drawable ) { if (!--drawable->ref) { free( drawable ); living--; } }
#define TRACE(...) do { } while (0)
#include "function.h"

static void *work( void *arg )
{
    ULONG_PTR n = (ULONG_PTR)arg;
    int i;
    for (i = 0; i < 4000; i++)
    {
        HWND hwnd = (HWND)(n + 1);
        struct opengl_drawable *drawable = calloc( 1, sizeof(*drawable) ), *old;
        drawable->ref = 1;
        living++; made++;
        alive[n + 1] = 1;
        pthread_mutex_lock( &foreign_windows_lock );
        old = exchange_foreign_drawable( hwnd, drawable, i % 2 );
        pthread_mutex_unlock( &foreign_windows_lock );
        if (old) opengl_drawable_release( old );
        opengl_drawable_release( drawable );
        release_destroyed_foreign_windows();
        alive[n + 1] = 0;
        release_destroyed_foreign_windows();
    }
    return NULL;
}

int main(void)
{
    pthread_t threads[4];
    int i;
    for (i = 0; i < 4; i++) pthread_create( &threads[i], NULL, work, (void *)(ULONG_PTR)i );
    for (i = 0; i < 4; i++) pthread_join( threads[i], NULL );
    release_destroyed_foreign_windows();
    printf( "drawables made=%d left=%d list=%s\n", made, living, list_empty( &foreign_windows ) ? "empty" : "NOT EMPTY" );
    return living || !list_empty( &foreign_windows );
}
