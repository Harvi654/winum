/* The button handling of winewayland.drv, wayland_pointer.o as it was built, with several processes, a compositor and a server that are played
 * here. Goes through random orders of events, and through failures of the server, that a real compositor can't be made to give.
 *
 *   sequences MODE [COUNT [SEED [-v]]]      see sequences.sh, which builds it
 *
 * MODE is a compositor (kwin, weston, sway, labwc, labwc-told) with one of these behind a comma: "keyboard", a key is pressed at any time;
 * "props", NtUserSetProp() can't make a new one now and then; "send", NtUserSendHardwareInput() does; "wrap", the serials begin just before a border; "between",
 * the processes take turns at each request to the server, and not only after a whole event; "stall", the same, and a process may also stand
 * still at such a request while the user goes on. It always gets to the end of a press before the next thing that the user does.
 * "mutex", the first try to create the mutex is refused. The model has one mutex for all processes.
 *
 * What the compositors do is what was measured with release-lost.exe and drag-release.exe. The events of one thing that the user does reach the
 * processes in any order, but before the next one. The end of a resize is told to the thread of the window, and that may be as late as it likes.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "config.h"
#include <linux/input.h>
#undef SW_MAX
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include "waylanddrv.h"
#include "wine/debug.h"

enum { KWIN, WESTON, SWAY, LABWC, LABWC_TOLD };
static const char *const kinds[] = { "kwin", "weston", "sway", "labwc", "labwc-told" };
#define PROCESSES 3
#define WINDOWS 6           /* two of each process */
#define BUTTONS 2

struct wayland process_wayland;
static struct wayland processes[PROCESSES];
static int current, kind, keyboard, fail_props, fail_send, verbose;
static const struct wl_pointer_listener *listener;
static void use( int process ) { processes[current] = process_wayland; process_wayland = processes[process]; current = process; }

/* ---- the threads, that take turns at the requests to the server. Each process has one for the events and one for the windows */
#define THREADS (2 * PROCESSES)
static struct thread { ucontext_t context; void (*func)(int); int arg, busy, waits, press; char stack[65536]; } threads[THREADS];
static ucontext_t scheduler;
static int between, stall, running = -1;
static int mutex_owner = -1, mutex_count;   /* of the mutex that the processes share */

static void turn( void )
{
    if (running < 0) return;
    swapcontext( &threads[running].context, &scheduler );
}
static void thread_main( int index )
{
    threads[index].func( threads[index].arg );
    threads[index].busy = 0;
}
static void start( int index, void (*func)(int), int arg )
{
    struct thread *thread = &threads[index];
    getcontext( &thread->context );
    thread->context.uc_stack.ss_sp = thread->stack;
    thread->context.uc_stack.ss_size = sizeof(thread->stack);
    thread->context.uc_link = &scheduler;
    thread->func = func; thread->arg = arg; thread->busy = 1; thread->waits = thread->press = 0;
    makecontext( &thread->context, (void (*)(void))thread_main, 1, index );
}
static int can_run( int index ) { return threads[index].busy && !(threads[index].waits && mutex_owner >= 0); }
static void resume( int index )
{
    use( index % PROCESSES );
    running = index;
    swapcontext( &scheduler, &threads[index].context );
    running = -1;
}
static int refuse_mutex;    /* so many times */
NTSTATUS WINAPI NtCreateMutant( HANDLE *handle, ACCESS_MASK access, const OBJECT_ATTRIBUTES *attr, BOOLEAN owned )
{
    if (refuse_mutex) { refuse_mutex--; return STATUS_NO_MEMORY; }
    *handle = (HANDLE)4;
    return 0;
}
NTSTATUS WINAPI NtWaitForSingleObject( HANDLE handle, BOOLEAN alertable, const LARGE_INTEGER *timeout )
{
    turn();
    if (running >= 0 && mutex_owner != running)
    {
        while (mutex_owner >= 0) { threads[running].waits = 1; turn(); }
        threads[running].waits = 0;
        mutex_owner = running;
    }
    mutex_count++;
    return 0;
}
NTSTATUS WINAPI NtReleaseMutant( HANDLE handle, LONG *count )
{
    if (!--mutex_count) mutex_owner = -1;
    turn();
    return 0;
}
TEB * WINAPI NtCurrentTeb(void) { static PEB peb; static TEB teb = { .Peb = &peb }; return &teb; }
PEB * WINAPI RtlGetCurrentPeb(void) { return NtCurrentTeb()->Peb; }
NTSTATUS WINAPI NtClose( HANDLE handle ) { return 0; }
ULONG WINAPI RtlNtStatusToDosError( NTSTATUS status ) { return status; }

/* ---- the server */
static struct { char name[64]; uintptr_t value; } props[64];
static int down[BUTTONS], physical[BUTTONS];
static int presses[BUTTONS], pressed_as[BUTTONS];   /* how many there were, and which one the programs know of */
static int excused[BUTTONS];            /* the press that may end too early, see run() */
static int refused_up[BUTTONS];         /* the server refused the release since the last event it took */
static int twice, again, after_refused, early;       /* released twice, pressed while it was down, released before the finger went up */

static int chance( int one_in ) { return one_in && !(rand() % one_in); }
static void narrow( char *dst, const WCHAR *src ) { while ((*dst++ = *src++)); }
static int find( const WCHAR *str )
{
    char name[64]; int i;
    narrow( name, str );
    for (i = 0; i < 64; i++) if (props[i].value && !strcmp( props[i].name, name )) return i;
    return -1;
}
static int backwards;                 /* a serial of the last enter or leave that was replaced by an older one */
BOOL WINAPI NtUserSetProp( HWND hwnd, const WCHAR *str, HANDLE value )
{
    int i;
    turn();
    i = find( str );
    /* set_property() of the server needs memory for a new one only, to replace one always works */
    if (i < 0 && chance( fail_props )) return FALSE;
    if (i < 0) for (i = 0; props[i].value; i++) if (i == 63) { printf( "INVALID properties are left behind\n" ); exit( 2 ); }
    narrow( props[i].name, str );
    if (props[i].value && (strstr( props[i].name, "_entered_" ) || strstr( props[i].name, "_left_" ) || strstr( props[i].name, "_button_" )) &&
        (int)(((uint32_t)(uintptr_t)value - (uint32_t)props[i].value) << 1) < 0)
    {
        backwards++;
        if (verbose) printf( "      process %d puts an older serial into %s\n", current, props[i].name );
    }
    props[i].value = (uintptr_t)value;
    return TRUE;
}
HANDLE WINAPI NtUserGetProp( HWND hwnd, const WCHAR *str ) { int i; turn(); i = find( str ); return i < 0 ? 0 : (HANDLE)props[i].value; }
HANDLE WINAPI NtUserRemoveProp( HWND hwnd, const WCHAR *str )
{
    int i; HANDLE ret;
    turn(); i = find( str ); ret = i < 0 ? 0 : (HANDLE)props[i].value;
    if (i >= 0) props[i].value = 0;
    return ret;
}
static void button_event( int button, int is_down )
{
    if (is_down && down[button]) { if (refused_up[button]) after_refused++; else again++; }
    refused_up[button] = 0;
    if (!is_down && !down[button]) twice++;
    /* the programs may hear late of the end of the press before this one */
    if (!is_down && down[button] && physical[button] && pressed_as[button] == presses[button] && excused[button] != presses[button]) early++;
    if (is_down) pressed_as[button] = presses[button];
    down[button] = is_down;
}
ULONG_PTR WINAPI NtUserCallHwndParam( HWND hwnd, DWORD_PTR param, DWORD code )
{
    const struct send_hardware_input_params *params = (void *)param;
    DWORD flags;
    if (code != NtUserCallHwndParam_SendHardwareInput) return 0;
    flags = params->input->mi.dwFlags;
    if (!(flags & (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP | MOUSEEVENTF_RIGHTDOWN | MOUSEEVENTF_RIGHTUP))) return 0;
    turn();
    if (chance( fail_send ))
    {
        if (flags & MOUSEEVENTF_LEFTUP) refused_up[0] = 1;
        if (flags & MOUSEEVENTF_RIGHTUP) refused_up[1] = 1;
        if (verbose) printf( "      the server refuses what process %d sends, %#x\n", current, (int)flags );
        return 0xc0000022;
    }
    if (verbose) printf( "      process %d sends%s%s%s%s\n", current, flags & MOUSEEVENTF_LEFTDOWN ? " LEFTDOWN" : "", flags & MOUSEEVENTF_LEFTUP ? " LEFTUP" : "",
                         flags & MOUSEEVENTF_RIGHTDOWN ? " RIGHTDOWN" : "", flags & MOUSEEVENTF_RIGHTUP ? " RIGHTUP" : "" );
    if (flags & MOUSEEVENTF_LEFTDOWN) button_event( 0, 1 );
    if (flags & MOUSEEVENTF_LEFTUP) button_event( 0, 0 );
    if (flags & MOUSEEVENTF_RIGHTDOWN) button_event( 1, 1 );
    if (flags & MOUSEEVENTF_RIGHTUP) button_event( 1, 0 );
    return 0;
}

/* ---- the windows */
static struct wayland_win_data datas[WINDOWS];
static struct wayland_surface surfaces[WINDOWS];
static int alive[WINDOWS];
static HWND hwnd_of( int window ) { return (HWND)(uintptr_t)(0x10000 + 2 * window); }
struct wayland_win_data *wayland_win_data_get( HWND hwnd )
{
    int i = ((uintptr_t)hwnd - 0x10000) / 2;
    return hwnd && i < WINDOWS ? &datas[i] : NULL;
}
void wayland_win_data_release( struct wayland_win_data *data ) {}
void *wl_proxy_get_user_data( struct wl_proxy *proxy ) { return hwnd_of( (struct wayland_surface *)proxy - surfaces ); }
int wl_proxy_add_listener( struct wl_proxy *proxy, void (**table)(void), void *data ) { if (!listener) listener = (void *)table; return 0; }
POINT map_point_from_surface( struct wayland_surface *surface, POINT pt ) { return pt; }
ULONG_PTR WINAPI NtUserCallNoParam( ULONG code ) { return 0x10; /* the desktop window */ }
BOOL WINAPI NtUserPostMessage( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp ) { return TRUE; }
/* no clipping */
ULONG_PTR WINAPI NtUserCallOneParam( ULONG_PTR arg, ULONG code ) { return 0; }
BOOL WINAPI NtUserGetClipCursor( RECT *rect ) { return FALSE; }
/* a screen for the pointer, and requests to the compositor that nobody reads */
ULONG_PTR WINAPI NtUserCallTwoParam( ULONG_PTR arg1, ULONG_PTR arg2, ULONG code )
{
    if (code == NtUserCallTwoParam_GetVirtualScreenRect) SetRect( (RECT *)arg1, 0, 0, 1920, 1080 );
    return 0;
}
uint32_t wl_proxy_get_version( struct wl_proxy *proxy ) { return 1; }
struct wl_proxy *wl_proxy_marshal_flags( struct wl_proxy *proxy, uint32_t opcode, const struct wl_interface *interface, uint32_t version, uint32_t flags, ... ) { return NULL; }
/* the driver says nothing here, -v shows the events instead */
int __cdecl __wine_dbg_header( enum __wine_debug_class class, struct __wine_debug_channel *channel, const char *function ) { return -1; }
int wl_display_flush( struct wl_display *display ) { return 0; }
/* the others that wayland_pointer.o wants aren't reached by these events. A call of one ends the program */

/* ---- the compositor */
enum { ENTER, LEAVE, BUTTON };
static struct event { int what, window, button, state; uint32_t serial; } queue[PROCESSES][64];
static int queued[PROCESSES];
static uint32_t serial;
static int pointed;         /* the window that is under the mouse, -1 without one */
static int focus;           /* the one that the compositor sends events to, -1 without one */
static int late_end;        /* window that hasn't been told about the end of the resize yet, -1 without one */

static void send( int what, int window, int button, int state, uint32_t value )
{
    int process = window / 2;
    struct event event = { what, window, button, state, value };
    queue[process][queued[process]++] = event;
}
static void deliver_one( int process )
{
    static const char *const names[] = { "enter", "leave", "button" };
    struct event event = queue[process][0];
    struct wl_surface *surface = (struct wl_surface *)&surfaces[event.window];
    memmove( queue[process], queue[process] + 1, --queued[process] * sizeof(event) );
    if (running < 0) use( process );
    else threads[running].press = event.what == BUTTON && event.state;
    if (verbose) printf( "   process %d window %d: %s %#x button %d %s\n", process, event.window, names[event.what], event.serial, event.button, event.state ? "pressed" : "" );
    switch (event.what)
    {
    case ENTER: listener->enter( NULL, NULL, event.serial, surface, 0, 0 ); break;
    case LEAVE: listener->leave( NULL, NULL, event.serial, alive[event.window] ? surface : NULL ); break;
    case BUTTON: listener->button( NULL, NULL, event.serial, 0, BTN_LEFT + event.button, event.state ); break;
    }
}
/* Without "stall" until all is done. With it until the presses are, what is left goes on together with the next thing. */
static void deliver_all( int finish )
{
    int i, j, left;

    if (!between)
    {
        while (queued[0] + queued[1] + queued[2]) if (queued[i = rand() % PROCESSES]) deliver_one( i );
        return;
    }
    for (;;)
    {
        for (i = left = 0; i < THREADS; i++) left |= threads[i].busy && (finish || threads[i].press);
        for (i = 0; i < PROCESSES; i++) for (j = 0; j < queued[i]; j++) left |= finish || (queue[i][j].what == BUTTON && queue[i][j].state);
        if (!left && (finish || chance( 8 ))) return;
        for (i = left = 0; i < THREADS; i++) left |= can_run( i ) || (i < PROCESSES && queued[i] && !threads[i].busy);
        if (!left) return;
        i = rand() % THREADS;
        if (can_run( i )) resume( i );
        else if (i < PROCESSES && queued[i] && !threads[i].busy) { start( i, deliver_one, i ); resume( i ); }
    }
}
static void deliver( void ) { deliver_all( !stall ); }
static void finish( void ) { deliver_all( 1 ); }
static void release_grab( int window ) { wayland_pointer_release_grab( hwnd_of( window ) ); }
static void end_resize( void )
{
    int window = late_end;
    if (window < 0) return;
    if (between)
    {
        int thread = PROCESSES + window / 2;
        if (threads[thread].busy) finish();
        late_end = -1;
        if (verbose) printf( "   process %d window %d: the resize is over, among the next events\n", window / 2, window );
        start( thread, release_grab, window );
        return;
    }
    late_end = -1;
    use( window / 2 );
    if (verbose) printf( "   process %d window %d: the resize is over\n", window / 2, window );
    wayland_pointer_release_grab( hwnd_of( window ) );
}
static int other_event( void ) { if (keyboard && chance( 2 )) { serial += 1 + rand() % 2; return 1; } return 0; }
static int pick( void ) { int i, window = -1; for (i = 0; i < WINDOWS; i++) if (alive[i] && (window < 0 || chance( 3 ))) window = i; return window; }
static void enter( int window ) { focus = window; if (window >= 0) send( ENTER, window, 0, 0, ++serial ); }
/* Something else may get a serial between the two. What the serials say then is a guess, see the README. */
static void move( int window )
{
    int i;
    pointed = window;
    if (window == focus) return;
    if (focus >= 0)
    {
        send( LEAVE, focus, 0, 0, ++serial );
        if (other_event()) for (i = 0; i < BUTTONS; i++) if (physical[i]) excused[i] = presses[i];
        if (kind == KWIN) serial--;
    }
    enter( window );
    deliver();
}
static void press( int button )
{
    if (verbose) printf( "PRESS %d over %d\n", button, focus );
    physical[button] = 1; presses[button]++; send( BUTTON, focus, button, 1, ++serial ); deliver();
}
static void release( int button, int told )
{
    if (verbose) printf( "RELEASE %d over %d%s\n", button, pointed, told ? "" : ", nobody is told" );
    physical[button] = 0;
    if (kind != SWAY || told) serial++; /* sway gives the release no serial that shows */
    if (told) send( BUTTON, focus, button, 0, serial );
    if (focus < 0) enter( pointed );
    deliver();
}
static void destroy( int window )
{
    if (between && late_end == window) finish();
    if (verbose) printf( "DESTROY %d\n", window );
    alive[window] = 0; datas[window].wayland_surface = NULL;
    if (late_end == window) late_end = -1;
    send( LEAVE, window, 0, 0, ++serial );
    focus = -1; pointed = pick();
    if (kind == LABWC || kind == LABWC_TOLD) enter( pointed );
    deliver();
}
/* what WAYLAND_SysCommand() does, and the compositor then */
static void start_resize( int button )
{
    finish();
    if (verbose) printf( "RESIZE %d with button %d\n", focus, button );
    use( focus / 2 );
    process_wayland.pointer.grab_hwnd = hwnd_of( focus );
    process_wayland.pointer.grab_button = BTN_LEFT + button;
#ifdef SERIAL_VALID
    process_wayland.pointer.grab_press = process_wayland.pointer.button_serial | SERIAL_VALID;
#endif
    late_end = focus;
    send( LEAVE, focus, 0, 0, ++serial ); focus = -1;
    deliver();
}
static int thinks_held( int window )
{
    finish();
    use( window / 2 );
    return !wayland_pointer_get_movable( hwnd_of( window ), &(POINT){0} );
}

enum { TWICE, EARLY, STUCK, UNKNOWN_DRAG, SWALLOWED, AGAIN, BACKWARDS, NOT_HEALED, FAULTS };
static const char *const faults[] = { "released twice", "released before the finger went up", "still down after a move into a window", "a drag isn't known in the window it came to",
                                      "the compositor told of the release, and it is still down", "pressed again without a release", "an older serial took the place of a newer one",
                                      "a refused release isn't made up for when the mouse moves on" };
static int counts[FAULTS], failing;
static int pressed_twice;               /* orders with a second press after a refused release. Not a fault, there is nothing better to send */

static void reset( int wrap )
{
    int i;
    memset( props, 0, sizeof(props) ); memset( queued, 0, sizeof(queued) ); memset( down, 0, sizeof(down) ); memset( physical, 0, sizeof(physical) );
    memset( presses, 0, sizeof(presses) ); memset( excused, 0, sizeof(excused) ); mutex_owner = -1; mutex_count = 0;
    memset( refused_up, 0, sizeof(refused_up) ); twice = again = after_refused = early = backwards = 0; pointed = focus = late_end = -1;
    use( 0 );
    for (i = 0; i < PROCESSES; i++)
    {
        memset( &processes[i].pointer, 0, sizeof(processes[i].pointer) );
        pthread_mutex_init( &processes[i].pointer.mutex, NULL );
    }
    process_wayland = processes[0];
    for (i = 0; i < WINDOWS; i++)
    {
        alive[i] = 1;
        memset( &surfaces[i], 0, sizeof(surfaces[i]) );
        surfaces[i].hwnd = datas[i].hwnd = hwnd_of( i );
        surfaces[i].wl_surface = (struct wl_surface *)&surfaces[i];
        surfaces[i].role = WAYLAND_SURFACE_ROLE_TOPLEVEL;
        surfaces[i].xdg_surface = (void *)1; surfaces[i].xdg_toplevel = (void *)1;
        surfaces[i].window.scale = 1.0;
        datas[i].wayland_surface = &surfaces[i];
    }
    serial = wrap ? (rand() & 1 ? 0x7fffffffu : 0xffffffffu) - rand() % 24 : 1000 + rand() % 1000;
}

/* returns whether one of the faults was seen */
static int run( int wrap )
{
    int before[FAULTS], step, steps = 1 + rand() % 6, i, left, sending = fail_send, keeping = fail_props;

    memcpy( before, counts, sizeof(before) );
    reset( wrap );
    move( pick() );
    for (step = 0; step < steps && !twice && !early; step++)
    {
        int b = rand() % BUTTONS, what = rand() % 4;

        for (left = i = 0; i < WINDOWS; i++) left += alive[i];
        if (what == 1 && left < 3) what = 0;
        if (what == 3 && kind != KWIN) what = 0;            /* only KWin was seen to do that */
        if (chance( 3 )) end_resize();
        if (chance( 2 )) move( pick() );
        press( b );
        other_event();
        if (chance( 3 )) end_resize();
        switch (what)
        {
        case 0:                                             /* a click, or one with the other button in it */
            if (chance( 3 )) { press( !b ); release( !b, 1 ); }
            release( b, 1 );
            if (keeping) finish();
            if (keeping && down[b]) counts[SWALLOWED]++;
            break;
        case 1:                                             /* the window is closed by the press */
            /* the enter comes at once, nothing tells it from the one after a release */
            if (kind == LABWC || kind == LABWC_TOLD) excused[b] = presses[b];
            destroy( focus );
            if (chance( 3 )) end_resize();
            release( b, kind == LABWC_TOLD );
            break;
        case 2:
            end_resize();
            start_resize( b );
            other_event();
            pointed = pick();
            release( b, 0 );
            break;
        case 3:                                             /* the drag goes over other surfaces, all are there */
            for (i = rand() % 3; i >= 0; i--)
            {
                move( pick() );
                if (!failing && excused[b] != presses[b] && !thinks_held( focus )) counts[UNKNOWN_DRAG]++;
            }
            release( b, 1 );
            break;
        }
    }
    if (chance( 2 )) end_resize();
    for (i = pick(); i == focus; i = (i + 1) % WINDOWS) if (!alive[i]) i = pick();
    if (alive[i]) move( i );
    finish();
    counts[BACKWARDS] += backwards;
    /* also while the server refuses something */
    counts[TWICE] += twice; counts[EARLY] += early;
    if (!failing || sending) counts[AGAIN] += again;
    pressed_twice += !!after_refused;
    if (!failing) counts[STUCK] += down[0] || down[1];
    else if (sending)
    {
        /* the server takes everything again, and the user doesn't click, only moves the mouse to two windows */
        fail_send = 0;
        for (i = 0; i < 2 * WINDOWS; i++) if (alive[i % WINDOWS] && i % WINDOWS != focus) move( i % WINDOWS );
        finish();
        counts[NOT_HEALED] += down[0] || down[1];
    }
    /* whatever has failed before, the next click is right, and what was down is released before it */
    fail_send = fail_props = 0; again = 0;
    for (i = 0; i < BUTTONS; i++) { press( i ); release( i, 1 ); finish(); counts[STUCK] += down[i]; }
    if (!keeping) counts[AGAIN] += again;
    fail_send = sending; fail_props = keeping;
    return memcmp( before, counts, sizeof(before) );
}

int main( int argc, char **argv )
{
    int i, wrap, count = argc > 2 ? atoi( argv[2] ) : 100000, first = argc > 3 ? atoi( argv[3] ) : 1, bad = 0, example = 0;
    char *with = argc > 1 ? strchr( argv[1], ',' ) : NULL;

    if (argc < 2) { printf( "INVALID which compositor?\n" ); return 2; }
    for (kind = 0; kind < 5; kind++) if (strlen( kinds[kind] ) == (with ? with - argv[1] : strlen( argv[1] )) && !strncmp( kinds[kind], argv[1], strlen( kinds[kind] ) )) break;
    if (kind == 5) { printf( "INVALID %s isn't one\n", argv[1] ); return 2; }
    keyboard = with && strstr( with, ",keyboard" ); wrap = with && strstr( with, ",wrap" );
    fail_props = with && strstr( with, ",props" ) ? 4 : 0; fail_send = with && strstr( with, ",send" ) ? 4 : 0;
    stall = with && strstr( with, ",stall" ); between = stall || (with && strstr( with, ",between" ));
    failing = fail_props || fail_send;
    refuse_mutex = with && strstr( with, ",mutex" ) ? 1 : 0;
    if (with && !keyboard && !wrap && !failing && !between && !refuse_mutex) { printf( "INVALID %s isn't one\n", with ); return 2; }
    verbose = argc > 4;
    wayland_pointer_init( NULL );
    if (!listener) { printf( "INVALID the driver doesn't listen\n" ); return 2; }
    for (i = first; i < first + count; i++) { srand( i ); if (run( wrap )) { bad++; if (!example) example = i; } }
    printf( "%s %-24s %d orders, %d wrong", bad ? "FAIL" : "PASS", argv[1], count, bad );
    if (bad) printf( ", the first is %d:", example );
    for (i = 0; i < FAULTS; i++) if (counts[i]) printf( " %s %d;", faults[i], counts[i] );
    if (pressed_twice) printf( " (pressed again after a refused release, %d)", pressed_twice );
    printf( "\n" );
    return !!bad;
}
