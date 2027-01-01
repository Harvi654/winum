/* A process draws into the window of another one, and the shared image can't be imported. What stays on the screen?
 *   import-failed.exe FILE [twice]      started by present-failed.py
 * FILE gets the word "producer", "host" or "none". A test build that looks there lets the import of that side fail.
 * With "twice" the image can't be given back either, FILE gets "producer-twice" and ../wayland-k1/fault.c is needed.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *file_name;
static HDC dc;
static int number;
static DWORD longest;

static void fail( const char *what )
{
    printf( "INVALID %s failed, error %lu\n", what, GetLastError() );
    fflush( stdout );
    ExitProcess( 2 );
}

static void who_fails( const char *side )
{
    FILE *file = fopen( file_name, "w" );
    if (!file) fail( "the file" );
    fputs( side, file );
    fclose( file );
}

static void frames( int count, BOOL blue )
{
    while (count--)
    {
        DWORD start = GetTickCount();
        glClearColor( 0, blue ? 0 : 200 / 255., blue ? 220 / 255. : 0, 1 );
        glClear( GL_COLOR_BUFFER_BIT );
        if (!SwapBuffers( dc )) fail( "SwapBuffers" );
        if (GetTickCount() - start > longest) longest = GetTickCount() - start;
        if (GetTickCount() - start > 2000) printf( "a frame took %lu ms\n", GetTickCount() - start );
        Sleep( 50 );
    }
}

static void look( const char *color, const char *what )
{
    char line[16];
    Sleep( 400 );
    printf( "LOOK %d %s %s\n", ++number, color, what );
    fflush( stdout );
    if (!fgets( line, sizeof(line), stdin )) ExitProcess( 2 );
}

static int produce( HWND window, BOOL twice )
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    const char *sides[] = {twice ? "producer-twice" : "producer", "host"};
    char text[80];
    HGLRC ctx;
    int i, j;

    dc = GetDC( window );
    if (!dc || !SetPixelFormat( dc, ChoosePixelFormat( dc, &pfd ), &pfd )) fail( "SetPixelFormat" );
    if (!(ctx = wglCreateContext( dc )) || !wglMakeCurrent( dc, ctx )) fail( "wglMakeCurrent" );

    printf( "CASES %d\n", twice ? 5 : 8 );
    for (i = 0; i < 2 - twice; i++)
    {
        who_fails( "none" );
        frames( 3, FALSE );
        sprintf( text, "%s: three frames are right", sides[i] );
        look( "green", text );
        who_fails( sides[i] );
        frames( 1, TRUE );
        sprintf( text, "%s: one fails, the last right one stays", sides[i] );
        look( "green", text );
        for (j = 1; twice && j < 8; j++)
        {
            /* there are three images. If all are lost there is a new swapchain, and that has no picture yet: not judged */
            frames( 1, TRUE );
            sprintf( text, "%s: %d have failed", sides[i], j + 1 );
            if (j < 3) { look( "green", text ); continue; }
            printf( "LOOK 0 green %s\n", text );
            fflush( stdout );
            Sleep( 300 );
            fgets( text, sizeof(text), stdin );
        }
        if (!twice)
        {
            frames( 7, TRUE );  /* more than there are images */
            sprintf( text, "%s: seven more fail", sides[i] );
            look( "green", text );
        }
        who_fails( "none" );
        frames( 1, TRUE );
        sprintf( text, "%s: the next one is right", sides[i] );
        look( "blue", text );
    }
    printf( "the longest SwapBuffers took %lu ms\n", longest );
    printf( "DONE\n" );
    fflush( stdout );
    return 0;
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT && !(GetWindowLongA( hwnd, GWL_STYLE ) & WS_CHILD))
    {
        static const RECT marker = {0, 0, 16, 16};
        PAINTSTRUCT ps;
        HBRUSH brush = CreateSolidBrush( RGB( 250, 250, 0 ) );
        FillRect( BeginPaint( hwnd, &ps ), &marker, brush );
        EndPaint( hwnd, &ps );
        DeleteObject( brush );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

int main( int argc, char **argv )
{
    WNDCLASSA cls = { .lpfnWndProc = proc, .lpszClassName = "import-failed", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1) };
    PROCESS_INFORMATION pi;
    STARTUPINFOA si = {sizeof(si)};
    char cmd[600], self[MAX_PATH];
    HWND window, child;
    DWORD code = 2;
    MSG msg;

    if (argc >= 4 && !strcmp( argv[1], "produce" ))
    {
        file_name = argv[3];
        return produce( (HWND)(UINT_PTR)strtoul( argv[2], NULL, 16 ), argc == 5 );
    }
    if (argc != 2 && (argc != 3 || strcmp( argv[2], "twice" ))) fail( "the argument" );
    RegisterClassA( &cls );
    window = CreateWindowA( "import-failed", "import-failed", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 60, 40, 700, 520, 0, 0, 0, 0 );
    child = CreateWindowA( "import-failed", "", WS_CHILD | WS_VISIBLE, 40, 40, 300, 250, window, 0, 0, 0 );
    GetModuleFileNameA( NULL, self, sizeof(self) );
    snprintf( cmd, sizeof(cmd), "\"%s\" produce %lx %s%s", self, (unsigned long)(UINT_PTR)child, argv[1], argc == 3 ? " twice" : "" );
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle( STD_INPUT_HANDLE );
    si.hStdOutput = GetStdHandle( STD_OUTPUT_HANDLE );
    si.hStdError = GetStdHandle( STD_ERROR_HANDLE );
    if (!CreateProcessA( NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi )) fail( "CreateProcess" );
    while (MsgWaitForMultipleObjects( 1, &pi.hProcess, FALSE, INFINITE, QS_ALLINPUT ) == 1)
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
    GetExitCodeProcess( pi.hProcess, &code );
    return code;
}
