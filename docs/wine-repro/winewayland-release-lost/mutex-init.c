/* How does the driver get the mutex that its processes share, if the server refuses it or two threads ask at the same time?
 * sequences.c refuses it once in its whole run. Here each case is a process of its own, so the mutex is always new (R171, R172).
 * Built with the driver's own wayland_pointer.c, see mutex-init.sh. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "wayland_pointer.c"
#undef printf
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <semaphore.h>

/* Each handle is another one, all are for the same object. */
static int creates, refused, handles, closed_count, refuse, by_thread;
static HANDLE closed[16];
static __thread int thread_number;
static __thread sem_t *at_create, *go_on;    /* stop this thread when it asks the server */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

NTSTATUS WINAPI NtCreateMutant( HANDLE *handle, ACCESS_MASK access, const OBJECT_ATTRIBUTES *attr, BOOLEAN owned )
{
    NTSTATUS status = 0;
    if (at_create) { sem_post( at_create ); sem_wait( go_on ); }
    pthread_mutex_lock( &lock );
    creates++;
    if (!(attr->Attributes & OBJ_OPENIF)) { printf( "INVALID two processes wouldn't get the same mutex\n" ); exit( 2 ); }
    if (refuse && (!by_thread || by_thread == thread_number)) { refuse--; refused++; status = STATUS_NO_MEMORY; }
    else *handle = (HANDLE)(UINT_PTR)(4 * ++handles);
    pthread_mutex_unlock( &lock );
    return status;
}
NTSTATUS WINAPI NtClose( HANDLE handle )
{
    pthread_mutex_lock( &lock );
    closed[closed_count++] = handle;
    pthread_mutex_unlock( &lock );
    return 0;
}
TEB * WINAPI NtCurrentTeb(void) { static PEB peb; static TEB teb = { .Peb = &peb }; return &teb; }
PEB * WINAPI RtlGetCurrentPeb(void) { return NtCurrentTeb()->Peb; }
int __cdecl __wine_dbg_header( enum __wine_debug_class class, struct __wine_debug_channel *channel, const char *function ) { return -1; }

struct caller { int number; sem_t at, go; HANDLE result; pthread_t thread; };
static void *call( void *arg )
{
    struct caller *caller = arg;
    thread_number = caller->number; at_create = &caller->at; go_on = &caller->go;
    caller->result = get_shared_mutex();
    return NULL;
}
/* both have seen that there is no mutex yet */
static void start_two( struct caller *two )
{
    int i;
    for (i = 0; i < 2; i++)
    {
        two[i].number = i + 1;
        sem_init( &two[i].at, 0, 0 ); sem_init( &two[i].go, 0, 0 );
        pthread_create( &two[i].thread, NULL, call, &two[i] );
    }
    for (i = 0; i < 2; i++) sem_wait( &two[i].at );
}
static void finish( struct caller *caller ) { sem_post( &caller->go ); pthread_join( caller->thread, NULL ); }

static int is_open( HANDLE handle )
{
    int i;
    for (i = 0; i < closed_count; i++) if (closed[i] == handle) return 0;
    return handle && (UINT_PTR)handle <= 4 * handles;
}

static int run( int number )
{
    static const char *const names[] = { "nothing is refused", "refused once", "refused five times", "two threads, both get one",
                                         "two threads, the first to ask is refused after the other got it", "two threads, both are refused" };
    struct caller two[2] = {{0}};
    HANDLE first, second, last;
    int good;

    if (number == 1) refuse = 1;
    if (number == 2) refuse = 5;
    if (number < 3)
    {
        int i, empty = 0;
        for (i = 0; i < 5; i++) empty += !get_shared_mutex();
        first = get_shared_mutex(); second = get_shared_mutex();
        good = empty == refused && first && first == second && closed_count == 0 && handles == 1;
    }
    else
    {
        if (number == 4) { refuse = 1; by_thread = 1; }
        if (number == 5) refuse = 2;
        start_two( two );
        finish( &two[1] );
        finish( &two[0] );
        first = two[0].result; second = two[1].result;
        if (number == 5) good = !first && !second && !handles;
        else good = first && first == second && closed_count == (number == 3) && handles == (number == 3 ? 2 : 1);
    }
    last = get_shared_mutex();
    /* whatever happened, the next event has one that is open, and all others are closed */
    good = good && last && is_open( last ) && handles - closed_count == 1 && last == get_shared_mutex();
    printf( "%s %-66s asked %d, refused %d, got %d, closed %d, results %p %p, then %p\n", good ? "PASS" : "FAIL", names[number],
            creates, refused, handles, closed_count, first, second, last );
    fflush( stdout );
    return !good;
}

int main(void)
{
    int i, bad = 0, status;
    for (i = 0; i < 6; i++)
    {
        if (!fork()) _exit( run( i ) );
        if (wait( &status ) < 0 || status) bad++;
    }
    printf( "expected=6 failed=%d\n", bad );
    return !!bad;
}
