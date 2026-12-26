/* resize.c - what is shown of a frame that was drawn before its window changed. AI-assisted (Claude), LGPL-2.1-or-later.
 *
 *   resize.exe [local|samples|race]
 *
 * A child process draws into a window inside of a window of the first process (local: into its own window; samples: with four samples a pixel). Each case draws
 * a frame of four colors, changes the window, and only then swaps. Prints the colors that are in the front buffer and on
 * the screen, at the places where the frame had them, seen from the top left corner.
 *
 * race: the first process changes the size all the time while the child draws, with a small scissor box set at the swap.
 * Counts the frames whose front buffer has not the color of the frame in the middle of the part that both sizes have.
 */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>

static const COLORREF colors[4] = { RGB(255, 0, 0), RGB(0, 255, 0), RGB(0, 0, 255), RGB(255, 255, 0) };
static HWND top, win;
static HDC dc;
static BOOL samples, race;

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

static void draw( int w, int h )
{
    int i;
    glDrawBuffer( GL_BACK );
    glViewport( 0, 0, w, h );
    glEnable( GL_SCISSOR_TEST );
    for (i = 0; i < 4; i++)
    {
        glScissor( i % 2 * (w / 2), i / 2 ? 0 : h - h / 2, w / 2, h / 2 );
        glClearColor( GetRValue(colors[i]) / 255.f, GetGValue(colors[i]) / 255.f, GetBValue(colors[i]) / 255.f, 1 );
        glClear( GL_COLOR_BUFFER_BIT );
    }
    glDisable( GL_SCISSOR_TEST );
}

static void report( const char *name, int w, int h, int new_w, int new_h )
{
    COLORREF front[4], screen[4];
    int i, x, y, good_front = 0, good_screen = 0;
    BYTE rgba[4];
    POINT pt;
    HDC hdc;

    glReadBuffer( GL_FRONT );
    for (i = 0; i < 4; i++)
    {
        x = w / 4 + i % 2 * (w / 2);
        y = h / 4 + i / 2 * (h / 2);
        glReadPixels( x, new_h - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
        front[i] = RGB( rgba[0], rgba[1], rgba[2] );
    }
    pump( 300 );
    hdc = GetDC( 0 );
    for (i = 0; i < 4; i++)
    {
        pt.x = w / 4 + i % 2 * (w / 2);
        pt.y = h / 4 + i / 2 * (h / 2);
        ClientToScreen( win, &pt );
        screen[i] = GetPixel( hdc, pt.x, pt.y );
    }
    ReleaseDC( 0, hdc );
    for (i = 0; i < 4; i++)
    {
        if (w / 4 + i % 2 * (w / 2) >= new_w || h / 4 + i / 2 * (h / 2) >= new_h) { front[i] = screen[i] = CLR_INVALID; continue; }
        good_front += front[i] == colors[i];
        good_screen += screen[i] == colors[i];
    }
    printf( "%-10s front=%d", name, good_front );
    for (i = 0; i < 4; i++) printf( " %06lx", front[i] );
    printf( "  screen=%d", good_screen );
    for (i = 0; i < 4; i++) printf( " %06lx", screen[i] );
    printf( "\n" );
    fflush( stdout );
}

static void run_race(void)
{
    int frame, bad = 0;
    DWORD end = GetTickCount() + 8000;
    BYTE rgba[4];

    for (frame = 0; (int)(end - GetTickCount()) > 0; frame++)
    {
        COLORREF color = colors[frame % 4];
        glDisable( GL_SCISSOR_TEST );
        glClearColor( GetRValue(color) / 255.f, GetGValue(color) / 255.f, GetBValue(color) / 255.f, 1 );
        glClear( GL_COLOR_BUFFER_BIT );
        glEnable( GL_SCISSOR_TEST );
        glScissor( 0, 0, 8, 8 );
        SwapBuffers( dc );
        glReadBuffer( GL_FRONT );
        glReadPixels( 200, 150, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
        bad += RGB( rgba[0], rgba[1], rgba[2] ) != color;
        pump( 1 );
    }
    printf( "frames=%d bad=%d\n", frame, bad );
    fflush( stdout );
}

static void run(void)
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    static const int attribs[] = { 0x2001, 1, 0x2010, 1, 0x2011, 1, 0x2013, 0x202b, 0x2014, 24, 0x2022, 24, 0x2041, 1, 0x2042, 4, 0 };
    BOOL (WINAPI *choose)( HDC, const int *, const FLOAT *, UINT, int *, UINT * );
    int format;
    UINT count = 0;
    HGLRC ctx;
    HWND help;

    dc = GetDC( win );
    pfd.cDepthBits = 24;
    format = ChoosePixelFormat( dc, &pfd );
    if (samples)
    {
        HDC hdc = GetDC( (help = CreateWindowA( "resize_test", "", WS_POPUP, 0, 0, 10, 10, 0, 0, 0, 0 )) );
        SetPixelFormat( hdc, format, &pfd );
        wglMakeCurrent( hdc, (ctx = wglCreateContext( hdc )) );
        choose = (void *)wglGetProcAddress( "wglChoosePixelFormatARB" );
        if (!choose || !choose( dc, attribs, 0, 1, &format, &count ) || !count) { printf( "no samples\n" ); return; }
        wglMakeCurrent( 0, 0 );
        wglDeleteContext( ctx );
        DestroyWindow( help );
    }
    if (!SetPixelFormat( dc, format, &pfd )) { printf( "no pixel format\n" ); return; }
    ctx = wglCreateContext( dc );
    if (!wglMakeCurrent( dc, ctx )) { printf( "no context\n" ); return; }
    printf( "renderer %s\n", (const char *)glGetString( GL_RENDERER ) );

    if (race) { run_race(); return; }
    draw( 400, 300 ); SwapBuffers( dc ); pump( 100 );
    draw( 400, 300 ); SwapBuffers( dc ); report( "same", 400, 300, 400, 300 );
    draw( 400, 300 ); SetWindowPos( win, 0, 20, 10, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE );
    SwapBuffers( dc ); report( "move", 400, 300, 400, 300 );
    draw( 400, 300 ); ShowWindow( win, SW_HIDE ); ShowWindow( win, SW_SHOWNA );
    SwapBuffers( dc ); report( "show", 400, 300, 400, 300 );
    draw( 400, 300 ); SetWindowPos( win, 0, 0, 0, 500, 380, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
    SwapBuffers( dc ); report( "larger", 400, 300, 500, 380 );
    draw( 500, 380 ); SetWindowPos( win, 0, 0, 0, 400, 300, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
    SwapBuffers( dc ); report( "smaller", 500, 380, 400, 300 );
    draw( 400, 300 ); SwapBuffers( dc ); report( "after", 400, 300, 400, 300 );
    wglMakeCurrent( 0, 0 );
    wglDeleteContext( ctx );
}

int main( int argc, char **argv )
{
    WNDCLASSA cls = { CS_OWNDC, DefWindowProcA, 0, 0, GetModuleHandleA( 0 ), 0, 0, 0, 0, "resize_test" };
    BOOL local = argc > 1 && !strcmp( argv[1], "local" );

    char command[MAX_PATH + 40], path[MAX_PATH];
    PROCESS_INFORMATION pi;
    STARTUPINFOA si = { sizeof(si) };

    samples = argc > 1 && !strcmp( argv[argc - 1], "samples" );
    race = argc > 1 && !strcmp( argv[argc - 1], "race" );
    RegisterClassA( &cls );
    if (argc > 2 && !strcmp( argv[1], "child" )) top = (HWND)(ULONG_PTR)strtoul( argv[2], 0, 16 );
    else
    {
        top = CreateWindowA( "resize_test", "resize", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 60, 60, 700, 560, 0, 0, 0, 0 );
        pump( 500 );
        if (!local)
        {
            GetModuleFileNameA( 0, path, MAX_PATH );
            sprintf( command, "\"%s\" child %lx%s", path, (ULONG)(ULONG_PTR)top, samples ? " samples" : race ? " race" : "" );
            if (!CreateProcessA( 0, command, 0, 0, TRUE, 0, 0, 0, &si, &pi )) return 1;
            while (WaitForSingleObject( pi.hProcess, 0 ))
            {
                static int i;
                int extra = i++ % 8 * 10;
                HWND hwnd = GetWindow( top, GW_CHILD );

                if (race && hwnd) SetWindowPos( hwnd, 0, 0, 0, 400 + extra, 300 + extra,
                                                SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS );
                pump( race ? 3 : 20 );
            }
            return 0;
        }
    }
    win = CreateWindowA( "resize_test", "", WS_CHILD | WS_VISIBLE, 10, 10, 400, 300, top, 0, 0, 0 );
    pump( 200 );
    run();
    return 0;
}
