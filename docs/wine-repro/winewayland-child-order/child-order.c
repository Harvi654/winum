/* Which of several overlapping child windows can be seen: OpenGL, GDI, of this and of another process, and an owned popup.
 *
 *   child-order.exe            on Windows and X11, looks at the screen itself
 *   child-order.exe external   for child-order.py: prints the points and waits
 *
 * Each point has one color that the order of the windows asks for, after all of them have drawn. In which order they drew must
 * not matter. Prints the points that differ. INVALID and exit code 2 if a step fails.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <GL/gl.h>

#define CHECK(x) do { if (!(x)) { printf( "INVALID line %d: %s, error %lu\n", __LINE__, #x, GetLastError() ); fflush( stdout ); exit( 2 ); } } while (0)

enum { BLUE, GREEN, RED, CYAN, YELLOW, PINK, ORANGE, MARK };
static const char *names[] = { "blue", "green", "red", "cyan", "yellow", "pink", "orange", "mark" };
static const COLORREF colors[] = { RGB(0,0,200), RGB(0,200,0), RGB(200,0,0), RGB(0,200,200), RGB(200,200,0), RGB(200,0,200), RGB(250,120,0), RGB(120,60,200) };

struct gl { HWND hwnd; HDC dc; HGLRC context; };

static HWND main_window;
static BOOL external;
static HANDLE helper_go, helper_done;
static int bad, points, cases;

static void pump( DWORD time )
{
    DWORD end = GetTickCount() + time;
    MSG msg;

    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    } while ((int)(end - GetTickCount()) > 0);
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    int color = GetWindowLongPtrA( hwnd, GWLP_USERDATA );

    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        HBRUSH brush = CreateSolidBrush( colors[color & 15] ), mark = CreateSolidBrush( colors[MARK] );
        RECT rect, corner = { 0, 0, 12, 12 };
        HDC dc = BeginPaint( hwnd, &ps );

        GetClientRect( hwnd, &rect );
        if (!(color & 16)) FillRect( dc, &rect, brush );
        if (hwnd == main_window) FillRect( dc, &corner, mark );
        EndPaint( hwnd, &ps );
        DeleteObject( brush );
        DeleteObject( mark );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

/* color 16 and up: drawn with OpenGL */
static HWND create( HWND parent, DWORD style, int color, int x, int y, int cx, int cy )
{
    HWND hwnd = CreateWindowExA( style & WS_POPUP ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, "child_order", "child-order", style, x, y, cx, cy, parent, 0, 0, 0 );
    CHECK( hwnd );
    SetWindowLongPtrA( hwnd, GWLP_USERDATA, color );
    return hwnd;
}

static struct gl create_gl( HWND parent, int color, int x, int y, int cx, int cy )
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    struct gl gl;

    gl.hwnd = create( parent, WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, color | 16, x, y, cx, cy );
    CHECK( gl.dc = GetDC( gl.hwnd ) );
    CHECK( SetPixelFormat( gl.dc, ChoosePixelFormat( gl.dc, &pfd ), &pfd ) );
    CHECK( gl.context = wglCreateContext( gl.dc ) );
    return gl;
}

static void draw( struct gl *gl )
{
    COLORREF color = colors[GetWindowLongPtrA( gl->hwnd, GWLP_USERDATA ) & 15];
    RECT rect;

    CHECK( wglMakeCurrent( gl->dc, gl->context ) );
    GetClientRect( gl->hwnd, &rect );
    glViewport( 0, 0, rect.right, rect.bottom );
    glClearColor( GetRValue( color ) / 255.f, GetGValue( color ) / 255.f, GetBValue( color ) / 255.f, 1 );
    glClear( GL_COLOR_BUFFER_BIT );
    CHECK( SwapBuffers( gl->dc ) );
    CHECK( !glGetError() );
    pump( 40 );
}

static void helper( const char *arg )
{
    HWND parent = (HWND)(ULONG_PTR)strtoul( arg, NULL, 16 );
    struct gl gl = create_gl( parent, CYAN, 40, 100, 100, 150 );
    DWORD ret;
    MSG msg;

    CHECK( SetEvent( helper_done ) );
    for (;;)
    {
        ret = MsgWaitForMultipleObjects( 1, &helper_go, FALSE, 30000, QS_ALLINPUT );
        if (ret == WAIT_TIMEOUT || !IsWindow( gl.hwnd )) return;
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        if (ret) continue;
        draw( &gl );
        SetEvent( helper_done );
    }
}

static void remote_draw(void)
{
    DWORD ret, end = GetTickCount() + 5000;
    MSG msg;

    SetEvent( helper_go );
    while ((ret = MsgWaitForMultipleObjects( 1, &helper_done, FALSE, 1000, QS_ALLINPUT )) && (int)(end - GetTickCount()) > 0)
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
    CHECK( !ret );
    pump( 80 );
}

/* pairs of a point and its color */
static void look( const char *name, int count, const int (*list)[3] )
{
    char line[32], seen[256] = "";
    int i, j, wrong = 0;

    pump( 200 );
    GdiFlush();
    cases++;
    points += count;
    if (external)
    {
        printf( "LOOK %s", name );
        for (i = 0; i < count; i++) printf( "|%d,%d,%s", list[i][0], list[i][1], names[list[i][2]] );
        printf( "\n" );
        fflush( stdout );
        CHECK( fgets( line, sizeof(line), stdin ) );
        bad += atoi( line );
        return;
    }
    for (i = 0; i < count; i++)
    {
        POINT pt = { list[i][0], list[i][1] };
        HDC dc = GetDC( 0 );
        COLORREF color;

        ClientToScreen( main_window, &pt );
        color = GetPixel( dc, pt.x, pt.y );
        ReleaseDC( 0, dc );
        for (j = 0; j < ARRAYSIZE(colors); j++) if (color == colors[j]) break;
        if (j == list[i][2]) continue;
        wrong++;
        if (j < ARRAYSIZE(colors)) sprintf( seen + strlen( seen ), " %d,%d:%s-not-%s", list[i][0], list[i][1], names[j], names[list[i][2]] );
        else sprintf( seen + strlen( seen ), " %d,%d:%06lx-not-%s", list[i][0], list[i][1], color, names[list[i][2]] );
    }
    bad += wrong;
    printf( "%-46s %s%s\n", name, wrong ? "DIFFERS" : "ok", seen );
    fflush( stdout );
}
#define LOOK(name, ...) do { static const int list[][3] = { __VA_ARGS__ }; look( name, ARRAYSIZE(list), list ); } while (0)

static void place( HWND hwnd, HWND after )
{
    CHECK( SetWindowPos( hwnd, after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ) );
    pump( 40 );
}

static void show( HWND hwnd, int cmd )
{
    ShowWindow( hwnd, cmd );
    pump( 40 );
}

int main( int argc, char **argv )
{
    WNDCLASSA class = { 0, proc, 0, 0, 0, 0, 0, 0, 0, "child_order" };
    STARTUPINFOA startup = { sizeof(startup) };
    PROCESS_INFORMATION process;
    char path[MAX_PATH], command[MAX_PATH + 64];
    struct gl a, b, nested;
    HWND panel, popup, remote;
    POINT pt = { 60, 60 };
    int i;

    class.hCursor = LoadCursorA( 0, (char *)IDC_ARROW );
    CHECK( RegisterClassA( &class ) );
    CHECK( helper_go = CreateEventA( NULL, FALSE, FALSE, "child_order_go" ) );
    CHECK( helper_done = CreateEventA( NULL, FALSE, FALSE, "child_order_done" ) );
    if (argc > 2 && !strcmp( argv[1], "helper" ))
    {
        helper( argv[2] );
        return 0;
    }
    external = argc > 1 && !strcmp( argv[1], "external" );

    main_window = create( 0, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, BLUE, 100, 100, 560, 420 );
    show( main_window, SW_SHOW );
    SetForegroundWindow( main_window );
    pump( 300 );

    /* green 20,20 to 220,170. red 120,70 to 320,220. Both: 120,70 to 220,170 */
    a = create_gl( main_window, GREEN, 20, 20, 200, 150 );
    b = create_gl( main_window, RED, 120, 70, 200, 150 );
    place( b.hwnd, HWND_TOP );
    show( a.hwnd, SW_SHOWNA );
    show( b.hwnd, SW_SHOWNA );

    draw( &a ); draw( &b );
    LOOK( "two, the upper draws last", {60,60,GREEN}, {170,120,RED}, {280,190,RED}, {400,300,BLUE} );
    draw( &b ); draw( &a );
    LOOK( "two, the lower draws last", {60,60,GREEN}, {170,120,RED}, {280,190,RED} );
    for (i = 0; i < 10; i++) { draw( &b ); draw( &a ); }
    LOOK( "ten times in turns, lower last", {60,60,GREEN}, {170,120,RED}, {280,190,RED} );
    for (i = 0; i < 10; i++) { draw( &a ); draw( &b ); }
    LOOK( "ten times in turns, upper last", {60,60,GREEN}, {170,120,RED}, {280,190,RED} );
    place( a.hwnd, HWND_TOP );
    draw( &a ); draw( &b );
    LOOK( "the lower is raised, the other draws last", {60,60,GREEN}, {170,120,GREEN}, {280,190,RED} );
    draw( &b ); draw( &a );
    LOOK( "the lower is raised, it draws last", {60,60,GREEN}, {170,120,GREEN}, {280,190,RED} );
    show( a.hwnd, SW_HIDE );
    draw( &b );
    LOOK( "the upper is hidden", {60,60,BLUE}, {170,120,RED}, {280,190,RED} );
    show( a.hwnd, SW_SHOWNA );
    draw( &a ); draw( &b );
    LOOK( "and shown again", {60,60,GREEN}, {170,120,GREEN}, {280,190,RED} );
    CHECK( SetWindowPos( b.hwnd, 0, 150, 90, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE ) );
    draw( &b ); draw( &a );
    LOOK( "the lower is moved", {60,60,GREEN}, {135,120,GREEN}, {170,120,GREEN}, {335,190,RED}, {280,80,BLUE} );
    CHECK( SetWindowPos( b.hwnd, HWND_TOP, 120, 70, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE ) );
    draw( &b ); draw( &a );
    LOOK( "moved back and raised in one step", {60,60,GREEN}, {170,120,RED}, {280,190,RED} );

    /* yellow, GDI, 240,30 to 400,100. With red: 240,70 to 320,100 */
    panel = create( main_window, WS_CHILD | WS_CLIPSIBLINGS, YELLOW, 240, 30, 160, 70 );
    place( panel, HWND_TOP );
    show( panel, SW_SHOWNA );
    draw( &a ); draw( &b );
    LOOK( "a GDI panel covers a part", {360,50,YELLOW}, {280,85,YELLOW}, {280,190,RED}, {170,120,RED} );
    place( panel, HWND_BOTTOM );
    draw( &b );
    LOOK( "the GDI panel is below", {360,50,YELLOW}, {280,85,RED}, {280,190,RED} );
    CHECK( SetWindowPos( panel, HWND_TOP, 100, 60, 240, 180, SWP_NOACTIVATE ) );
    draw( &b ); draw( &a );
    LOOK( "the GDI panel covers red as a whole", {60,40,GREEN}, {280,190,YELLOW}, {170,120,YELLOW} );
    show( panel, SW_HIDE );
    draw( &b ); draw( &a );
    LOOK( "the GDI panel is hidden", {60,40,GREEN}, {170,120,RED}, {280,190,RED} );

    /* pink inside of green, 30,30 to 80,80 */
    nested = create_gl( a.hwnd, PINK, 10, 10, 50, 50 );
    show( nested.hwnd, SW_SHOWNA );
    draw( &a ); draw( &nested );
    LOOK( "a child of the child, it draws last", {45,45,PINK}, {100,40,GREEN}, {170,120,RED} );
    draw( &nested ); draw( &a );
    LOOK( "a child of the child, its parent draws last", {45,45,PINK}, {100,40,GREEN}, {170,120,RED} );
    show( nested.hwnd, SW_HIDE );

    /* orange, owned popup, 150,30 to 210,150 */
    ClientToScreen( main_window, &pt );
    popup = create( main_window, WS_POPUP, ORANGE, pt.x + 90, pt.y - 30, 60, 120 );
    show( popup, SW_SHOWNA );
    UpdateWindow( popup );
    LOOK( "an owned popup", {180,50,ORANGE}, {180,120,ORANGE}, {60,60,GREEN}, {280,190,RED} );
    draw( &a ); draw( &b );
    LOOK( "an owned popup, both draw after it", {180,50,ORANGE}, {180,120,ORANGE}, {60,60,GREEN}, {280,190,RED} );
    show( popup, SW_HIDE );
    draw( &a ); draw( &b );
    LOOK( "the popup is hidden", {180,50,GREEN}, {180,120,RED}, {60,60,GREEN} );

    /* cyan, another process, 40,100 to 140,250. With green: 40,100 to 140,170 */
    GetModuleFileNameA( 0, path, sizeof(path) );
    sprintf( command, "\"%s\" helper %lx", path, (unsigned long)(ULONG_PTR)main_window );
    CHECK( CreateProcessA( NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process ) );
    for (i = 0; i < 100 && WaitForSingleObject( helper_done, 0 ); i++) pump( 50 );
    CHECK( i < 100 );
    for (remote = GetWindow( main_window, GW_CHILD ); remote; remote = GetWindow( remote, GW_HWNDNEXT ))
        if (GetWindowThreadProcessId( remote, NULL ) != GetCurrentThreadId()) break;
    CHECK( remote );
    place( remote, HWND_TOP );
    show( remote, SW_SHOWNA );
    draw( &a ); remote_draw();
    LOOK( "another process above, it draws last", {80,140,CYAN}, {80,220,CYAN}, {80,60,GREEN}, {170,120,RED} );
    remote_draw(); draw( &a );
    LOOK( "another process above, the lower draws last", {80,140,CYAN}, {80,220,CYAN}, {80,60,GREEN}, {170,120,RED} );
    place( remote, HWND_BOTTOM );
    remote_draw(); draw( &a );
    LOOK( "another process below, the upper draws last", {80,140,GREEN}, {80,220,CYAN}, {170,120,RED} );
    draw( &a ); remote_draw();
    LOOK( "another process below, it draws last", {80,140,GREEN}, {80,220,CYAN}, {170,120,RED} );
    CHECK( SetWindowPos( panel, HWND_TOP, 50, 180, 60, 100, SWP_NOACTIVATE | SWP_SHOWWINDOW ) );
    remote_draw();
    LOOK( "a GDI panel covers a part of another process", {80,220,YELLOW}, {125,220,CYAN}, {80,140,GREEN} );

    printf( "%d cases measured, %d of %d points differ\n", cases, bad, points );
    DestroyWindow( main_window );
    TerminateProcess( process.hProcess, 0 );
    return 0;
}
