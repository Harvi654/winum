/* The button handling of winewayland.drv, wayland_pointer.o as it was built, with several processes, a compositor and a server that are played
 * here. Goes through random orders of events, and through failures of the server, that a real compositor can't be made to give.
 *
 *   sequences MODE [COUNT [SEED [-v]]]      see sequences.sh, which builds it
 *
 * MODE is a compositor (kwin, weston, sway, labwc, labwc-told) with one of these behind a comma: "keyboard", a key is pressed at any time;
 * "props", NtUserSetProp() fails now and then; "send", NtUserSendHardwareInput() does; "wrap", the serials begin just before a border.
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

/* ---- the server */
static struct { char name[64]; uintptr_t value; } props[64];
static int down[BUTTONS], physical[BUTTONS];
static int twice, again, early;       /* released twice, pressed while it was down, released before the finger went up */

static int chance( int one_in ) { return one_in && !(rand() % one_in); }
static void narrow( char *dst, const WCHAR *src ) { while ((*dst++ = *src++)); }
static int find( const WCHAR *str )
{
    char name[64]; int i;
    narrow( name, str );
    for (i = 0; i < 64; i++) if (props[i].value && !strcmp( props[i].name, name )) return i;
    return -1;
}
BOOL WINAPI NtUserSetProp( HWND hwnd, const WCHAR *str, HANDLE value )
{
    int i = find( str );
    if (chance( fail_props )) return FALSE;
    if (i < 0) for (i = 0; props[i].value; i++) if (i == 63) { printf( "INVALID properties are left behind\n" ); exit( 2 ); }
    narrow( props[i].name, str );
    props[i].value = (uintptr_t)value;
    return TRUE;
}
HANDLE WINAPI NtUserGetProp( HWND hwnd, const WCHAR *str ) { int i = find( str ); return i < 0 ? 0 : (HANDLE)props[i].value; }
HANDLE WINAPI NtUserRemoveProp( HWND hwnd, const WCHAR *str )
{
    int i = find( str ); HANDLE ret = i < 0 ? 0 : (HANDLE)props[i].value;
    if (i >= 0) props[i].value = 0;
    return ret;
}
static void button_event( int button, int is_down )
{
    if (is_down && down[button]) again++;
    if (!is_down && !down[button]) twice++;
    if (!is_down && down[button] && physical[button]) early++;
    down[button] = is_down;
}
ULONG_PTR WINAPI NtUserCallHwndParam( HWND hwnd, DWORD_PTR param, DWORD code )
{
    const struct send_hardware_input_params *params = (void *)param;
    DWORD flags;
    if (code != NtUserCallHwndParam_SendHardwareInput) return 0;
    flags = params->input->mi.dwFlags;
    if (!(flags & (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP | MOUSEEVENTF_RIGHTDOWN | MOUSEEVENTF_RIGHTUP))) return 0;
    if (chance( fail_send )) return 0xc0000022;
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

static void use( int process ) { processes[current] = process_wayland; process_wayland = processes[process]; current = process; }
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
    use( process );
    if (verbose) printf( "   process %d window %d: %s %#x button %d %s\n", process, event.window, names[event.what], event.serial, event.button, event.state ? "pressed" : "" );
    switch (event.what)
    {
    case ENTER: listener->enter( NULL, NULL, event.serial, surface, 0, 0 ); break;
    case LEAVE: listener->leave( NULL, NULL, event.serial, alive[event.window] ? surface : NULL ); break;
    case BUTTON: listener->button( NULL, NULL, event.serial, 0, BTN_LEFT + event.button, event.state ); break;
    }
}
static void deliver( void )
{
    int i;
    while (queued[0] + queued[1] + queued[2]) if (queued[i = rand() % PROCESSES]) deliver_one( i );
}
static void end_resize( void )
{
    int window = late_end;
    if (window < 0) return;
    late_end = -1;
    use( window / 2 );
    if (verbose) printf( "   process %d window %d: the resize is over\n", window / 2, window );
    wayland_pointer_release_grab( hwnd_of( window ) );
}
static int other_event( void ) { if (keyboard && chance( 2 )) { serial += 1 + rand() % 2; return 1; } return 0; }
static int pick( void ) { int i, window = -1; for (i = 0; i < WINDOWS; i++) if (alive[i] && (window < 0 || chance( 3 ))) window = i; return window; }
static void enter( int window ) { focus = window; if (window >= 0) send( ENTER, window, 0, 0, ++serial ); }
/* returns whether something else has got a serial between the two */
static int move( int window )
{
    int between = 0;
    pointed = window;
    if (window == focus) return 0;
    if (focus >= 0) { send( LEAVE, focus, 0, 0, ++serial ); between = other_event(); if (kind == KWIN) serial--; }
    enter( window );
    deliver();
    return between;
}
static void press( int button )
{
    if (verbose) printf( "PRESS %d over %d\n", button, focus );
    physical[button] = 1; send( BUTTON, focus, button, 1, ++serial ); deliver();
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
    use( window / 2 );
    return !wayland_pointer_get_movable( hwnd_of( window ), &(POINT){0} );
}

enum { TWICE, EARLY, STUCK, UNKNOWN_DRAG, SWALLOWED, AGAIN, FAULTS };
static const char *const faults[] = { "released twice", "released before the finger went up", "still down after a move into a window", "a drag isn't known in the window it came to",
                                      "the compositor told of the release, and it is still down", "pressed again without a release" };
static int counts[FAULTS], failing;

static void reset( int wrap )
{
    int i;
    memset( props, 0, sizeof(props) ); memset( queued, 0, sizeof(queued) ); memset( down, 0, sizeof(down) ); memset( physical, 0, sizeof(physical) );
    twice = again = early = 0; pointed = focus = late_end = -1;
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
    int before[FAULTS], step, steps = 1 + rand() % 6, excused = 0, i, left, sending = fail_send, keeping = fail_props;

    memcpy( before, counts, sizeof(before) );
    reset( wrap );
    move( pick() );
    for (step = 0; step < steps && !twice && !(early && !excused); step++)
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
            if (keeping && down[b]) counts[SWALLOWED]++;
            break;
        case 1:                                             /* the window is closed by the press */
            /* the enter comes at once, nothing tells it from the one after a release */
            if (kind == LABWC || kind == LABWC_TOLD) excused = 1;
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
                if (move( pick() )) excused = 1;            /* what the serials say then is a guess, see the README */
                if (!failing && !excused && !thinks_held( focus )) counts[UNKNOWN_DRAG]++;
            }
            release( b, 1 );
            break;
        }
    }
    if (chance( 2 )) end_resize();
    for (i = pick(); i == focus; i = (i + 1) % WINDOWS) if (!alive[i]) i = pick();
    if (alive[i]) move( i );
    if (!failing)
    {
        counts[TWICE] += twice; if (!excused) counts[EARLY] += early;
        counts[STUCK] += down[0] || down[1]; counts[AGAIN] += again;
    }
    /* whatever has failed before, the next click is right, and what was down is released before it */
    fail_send = fail_props = 0; again = 0;
    for (i = 0; i < BUTTONS; i++) { press( i ); release( i, 1 ); counts[STUCK] += down[i]; }
    if (!keeping) counts[AGAIN] += again;
    fail_send = sending; fail_props = keeping;
    return memcmp( before, counts, sizeof(before) );
}

int main( int argc, char **argv )
{
    int i, count = argc > 2 ? atoi( argv[2] ) : 100000, first = argc > 3 ? atoi( argv[3] ) : 1, bad = 0, example = 0, wrap;
    char *with = argc > 1 ? strchr( argv[1], ',' ) : NULL;

    if (argc < 2) { printf( "INVALID which compositor?\n" ); return 2; }
    for (kind = 0; kind < 5; kind++) if (strlen( kinds[kind] ) == (with ? with - argv[1] : strlen( argv[1] )) && !strncmp( kinds[kind], argv[1], strlen( kinds[kind] ) )) break;
    if (kind == 5) { printf( "INVALID %s isn't one\n", argv[1] ); return 2; }
    keyboard = with && !strcmp( with, ",keyboard" ); wrap = with && !strcmp( with, ",wrap" );
    fail_props = with && !strcmp( with, ",props" ) ? 4 : 0; fail_send = with && !strcmp( with, ",send" ) ? 4 : 0;
    failing = fail_props || fail_send;
    if (with && !keyboard && !wrap && !failing) { printf( "INVALID %s isn't one\n", with ); return 2; }
    verbose = argc > 4;
    wayland_pointer_init( NULL );
    if (!listener) { printf( "INVALID the driver doesn't listen\n" ); return 2; }
    for (i = first; i < first + count; i++) { srand( i ); if (run( wrap )) { bad++; if (!example) example = i; } }
    printf( "%s %-18s %d orders, %d wrong", bad ? "FAIL" : "PASS", argv[1], count, bad );
    if (bad) printf( ", the first is %d:", example );
    for (i = 0; i < FAULTS; i++) if (counts[i]) printf( " %s %d;", faults[i], counts[i] );
    printf( "\n" );
    return !!bad;
}
