/* foreign.c - OpenGL in a window of another process. AI-assisted (Claude), LGPL-2.1-or-later.
 *
 *   foreign.exe [own]
 *
 * The first process owns a window and changes it. A child process draws into that window, as the graphics process of a browser
 * does. own: the child draws into a window that it made itself, inside of the window of the first process.
 *
 * size:    the owner makes the window larger or smaller, then the child draws a whole frame of the new size and swaps.
 * switch:  the child draws a frame, makes another window (or nothing) current, comes back, and swaps without drawing again.
 * thread:  the same, but the frame is swapped by another thread with the same context.
 * nocontext: the child draws, releases the context, and calls SwapBuffers() without one.
 *
 * Every frame has four colors. Prints how many of the four places have the right color in the front buffer and on the screen.
 */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>

static const COLORREF colors[4] = { RGB(255, 0, 0), RGB(0, 255, 0), RGB(0, 0, 255), RGB(255, 255, 0) };
static HWND top, win;
static HANDLE request, done;
static HDC dc, other_dc;
static HGLRC ctx;
static int shift;

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    } while ((int)(end - GetTickCount()) > 0);
}

/* another order of the colors for each frame, so an old frame does not count as right */
static COLORREF color( int i ) { return colors[(i + shift) % 4]; }

static void draw( int w, int h )
{
    int i;
    shift++;
    glViewport( 0, 0, w, h );
    glEnable( GL_SCISSOR_TEST );
    for (i = 0; i < 4; i++)
    {
        COLORREF c = color( i );
        glScissor( i % 2 * (w / 2), i / 2 ? 0 : h - h / 2, w / 2, h / 2 );
        glClearColor( GetRValue(c) / 255.f, GetGValue(c) / 255.f, GetBValue(c) / 255.f, 1 );
        glClear( GL_COLOR_BUFFER_BIT );
    }
    glDisable( GL_SCISSOR_TEST );
}

static void report( const char *name, BOOL swapped )
{
    int i, front = 0, screen = 0;
    COLORREF seen[8];
    BYTE rgba[4];
    RECT rect;
    HDC hdc;

    /* close to the corners, so a part that is missing at a side is noticed */
    GetClientRect( win, &rect );
    glReadBuffer( GL_FRONT );
    for (i = 0; i < 4; i++)
    {
        int x = i % 2 ? rect.right - 10 : 9, y = i / 2 ? rect.bottom - 10 : 9;
        glReadPixels( x, rect.bottom - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
        seen[i] = RGB( rgba[0], rgba[1], rgba[2] );
        front += seen[i] == color( i );
    }
    glReadBuffer( GL_BACK );
    pump( 200 );
    hdc = GetDC( 0 );
    for (i = 0; i < 4; i++)
    {
        POINT pt = { i % 2 ? rect.right - 10 : 9, i / 2 ? rect.bottom - 10 : 9 };
        ClientToScreen( win, &pt );
        seen[4 + i] = GetPixel( hdc, pt.x, pt.y );
        screen += seen[4 + i] == color( i );
    }
    ReleaseDC( 0, hdc );
    printf( "%-14s %ldx%ld swap=%d front=%d", name, rect.right, rect.bottom, swapped, front );
    for (i = 0; i < 4; i++) printf( " %06lx", seen[i] );
    printf( "  screen=%d", screen );
    for (i = 4; i < 8; i++) printf( " %06lx", seen[i] );
    printf( "\n" );
    fflush( stdout );
}

static void resize( int w, int h )
{
    if (GetWindowThreadProcessId( win, 0 ) == GetCurrentThreadId())
    {
        SetWindowPos( win, 0, 0, 0, w, h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        return;
    }
    /* the owner does it, this process gets no message */
    SetPropA( top, "w", (HANDLE)(INT_PTR)w );
    SetPropA( top, "h", (HANDLE)(INT_PTR)h );
    SetEvent( request );
    WaitForSingleObject( done, 5000 );
}

static DWORD WINAPI swap_thread( void *arg )
{
    BOOL ret = wglMakeCurrent( dc, ctx );
    ret = ret && SwapBuffers( dc );
    wglMakeCurrent( 0, 0 );
    return ret;
}

static int run( int child )
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    HWND other = CreateWindowA( "foreign_test", "", WS_POPUP, 0, 0, 60, 60, 0, 0, 0, 0 );
    HANDLE thread;
    DWORD ret;
    BOOL ok;
    int i;

    dc = GetDC( win );
    other_dc = GetDC( other );
    i = ChoosePixelFormat( dc, &pfd );
    if (!SetPixelFormat( dc, i, &pfd ) || !SetPixelFormat( other_dc, i, &pfd )) { printf( "no pixel format %lu\n", GetLastError() ); return 1; }
    if (!(ctx = wglCreateContext( dc )) || !wglMakeCurrent( dc, ctx )) { printf( "no context %lu\n", GetLastError() ); return 1; }
    printf( "renderer %s, the window belongs to %s process\n", (const char *)glGetString( GL_RENDERER ), child ? "this" : "another" );

    for (i = 0; i < 3; i++) { draw( 400, 300 ); ok = SwapBuffers( dc ); }
    report( "same", ok );
    resize( 500, 380 ); draw( 500, 380 ); ok = SwapBuffers( dc ); report( "size larger", ok );
    draw( 500, 380 ); ok = SwapBuffers( dc ); report( "next frame", ok );
    resize( 400, 300 ); draw( 400, 300 ); ok = SwapBuffers( dc ); report( "size smaller", ok );

    draw( 400, 300 ); wglMakeCurrent( other_dc, ctx ); wglMakeCurrent( dc, ctx );
    ok = SwapBuffers( dc ); report( "switch window", ok );
    draw( 400, 300 ); wglMakeCurrent( 0, 0 ); wglMakeCurrent( dc, ctx );
    ok = SwapBuffers( dc ); report( "switch nothing", ok );
    draw( 400, 300 ); wglMakeCurrent( other_dc, ctx ); resize( 500, 380 ); wglMakeCurrent( dc, ctx );
    draw( 500, 380 ); ok = SwapBuffers( dc ); report( "switch size", ok );
    resize( 400, 300 ); draw( 400, 300 ); SwapBuffers( dc );

    draw( 400, 300 ); wglMakeCurrent( 0, 0 );
    thread = CreateThread( 0, 0, swap_thread, 0, 0, 0 );
    WaitForSingleObject( thread, 5000 ); GetExitCodeThread( thread, &ret );
    wglMakeCurrent( dc, ctx ); report( "thread", ret );
    draw( 400, 300 ); wglMakeCurrent( 0, 0 ); ok = SwapBuffers( dc );
    wglMakeCurrent( dc, ctx ); report( "nocontext", ok );
    wglMakeCurrent( 0, 0 );
    wglDeleteContext( ctx );
    return 0;
}

int main( int argc, char **argv )
{
    WNDCLASSA cls = { CS_OWNDC, DefWindowProcA, 0, 0, GetModuleHandleA( 0 ), 0, 0, 0, 0, "foreign_test" };
    BOOL own = argc > 1 && !strcmp( argv[1], "own" );
    char command[MAX_PATH + 60], path[MAX_PATH];
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;

    RegisterClassA( &cls );
    if (argc > 3)
    {
        top = (HWND)(ULONG_PTR)strtoul( argv[2], 0, 16 );
        request = OpenEventA( EVENT_ALL_ACCESS, 0, "foreign_request" );
        done = OpenEventA( EVENT_ALL_ACCESS, 0, "foreign_done" );
        if (!strcmp( argv[3], "own" )) win = CreateWindowA( "foreign_test", "", WS_CHILD | WS_VISIBLE, 10, 10, 400, 300, top, 0, 0, 0 );
        else win = GetWindow( top, GW_CHILD );
        pump( 200 );
        return run( !strcmp( argv[3], "own" ) );
    }
    request = CreateEventA( 0, 0, 0, "foreign_request" );
    done = CreateEventA( 0, 0, 0, "foreign_done" );
    top = CreateWindowA( "foreign_test", "foreign", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 60, 60, 700, 560, 0, 0, 0, 0 );
    if (!own) win = CreateWindowA( "foreign_test", "", WS_CHILD | WS_VISIBLE, 10, 10, 400, 300, top, 0, 0, 0 );
    pump( 500 );
    GetModuleFileNameA( 0, path, MAX_PATH );
    sprintf( command, "\"%s\" child %lx %s", path, (ULONG)(ULONG_PTR)top, own ? "own" : "foreign" );
    if (!CreateProcessA( 0, command, 0, 0, TRUE, 0, 0, 0, &si, &pi )) return 1;
    while (WaitForSingleObject( pi.hProcess, 0 ))
    {
        if (!WaitForSingleObject( request, 0 ))
        {
            SetWindowPos( win, 0, 0, 0, (int)(INT_PTR)GetPropA( top, "w" ), (int)(INT_PTR)GetPropA( top, "h" ), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
            SetEvent( done );
        }
        pump( 5 );
    }
    return 0;
}
