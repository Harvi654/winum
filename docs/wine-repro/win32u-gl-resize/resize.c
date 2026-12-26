/* resize.c - what is shown of a frame that was drawn before its window changed. AI-assisted (Claude), LGPL-2.1-or-later.
 *
 *   resize.exe [local|samples|race|formats|edges|local formats|local edges]
 *
 * A child process draws into a window inside of a window of the first process (local: into its own window; samples: with four samples a pixel). Each case draws
 * a frame of four colors, changes the window, and only then swaps. Prints the colors that are in the front buffer and on
 * the screen, at the places where the frame had them, seen from the top left corner.
 *
 * formats: one window for each kind of double buffered pixel format, with and without GL_FRAMEBUFFER_SRGB. Compares the colors
 * and the alpha after a change of the size with those of the same frame without one, so it needs no expected values.
 *
 * edges: each side of the frame has another color and width. Prints the colors along a row and a column that are inside of the
 * frame wherever it is placed, so it shows which side keeps its place, or that the frame is stretched.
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
static BOOL samples, race, formats, edges;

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

/* half intensities show a wrong sRGB conversion, colors that differ show wrong places */
static void draw_shades( int w, int h )
{
    int i;
    glEnable( GL_SCISSOR_TEST );
    for (i = 0; i < 4; i++)
    {
        glScissor( i % 2 * (w / 2), i / 2 ? 0 : h - h / 2, w / 2, h / 2 );
        glClearColor( .2f + .1f * i, .5f, .9f - .2f * i, .25f + .15f * i );
        glClear( GL_COLOR_BUFFER_BIT );
    }
    glDisable( GL_SCISSOR_TEST );
}

static void draw_edges( int w, int h )
{
    /* left 10 red, right 20 green, bottom 30 blue, top 40 yellow, the rest is gray */
    const struct { int x, y, w, h; float r, g, b; } parts[5] =
        { { 0, 0, w, h, .5f, .5f, .5f }, { 0, 0, w, 30, 0, 0, 1 }, { 0, h - 40, w, 40, 1, 1, 0 }, { 0, 0, 10, h, 1, 0, 0 }, { w - 20, 0, 20, h, 0, 1, 0 } };
    int i;
    glDrawBuffer( GL_BACK );
    glViewport( 0, 0, w, h );
    glEnable( GL_SCISSOR_TEST );
    for (i = 0; i < 5; i++)
    {
        glScissor( parts[i].x, parts[i].y, parts[i].w, parts[i].h );
        glClearColor( parts[i].r, parts[i].g, parts[i].b, 1 );
        glClear( GL_COLOR_BUFFER_BIT );
    }
    glDisable( GL_SCISSOR_TEST );
}

/* the runs of one color along a row or a column of the client area */
static void scan( HDC hdc, const char *name, int x, int y, BOOL column, int count, int height )
{
    COLORREF color = 0, last = 0;
    int i, start = 0;

    printf( "  %-6s %-6s", hdc ? "screen" : "front", name );
    for (i = 0; i <= count; i++)
    {
        POINT pt = { column ? x : i, column ? i : y };
        BYTE rgba[4] = { 0 };
        if (i < count && !hdc)
        {
            glReadPixels( pt.x, height - 1 - pt.y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
            color = RGB( rgba[0], rgba[1], rgba[2] );
        }
        else if (i < count)
        {
            ClientToScreen( win, &pt );
            color = GetPixel( hdc, pt.x, pt.y );
        }
        if (i && (i == count || color != last)) { printf( " %06lx:%d-%d", last, start, i - 1 ); start = i; }
        last = color;
    }
    printf( "\n" );
}

static void run_edges(void)
{
    static const struct { const char *name; int w, h, new_w, new_h; } steps[] =
        { { "same", 400, 300, 400, 300 }, { "larger", 400, 300, 500, 380 }, { "smaller", 500, 380, 400, 300 },
          { "wider", 400, 300, 500, 300 }, { "narrower", 500, 300, 400, 300 }, { "higher", 400, 300, 400, 380 }, { "lower", 400, 380, 400, 300 } };
    int i;

    for (i = 0; i < (int)(sizeof(steps) / sizeof(steps[0])); i++)
    {
        const int w = steps[i].w, h = steps[i].h, new_w = steps[i].new_w, new_h = steps[i].new_h;
        HDC hdc;

        /* the window has settled with this size before the frame that counts */
        draw_edges( w, h ); SwapBuffers( dc ); pump( 100 );
        draw_edges( w, h ); SwapBuffers( dc ); pump( 100 );
        draw_edges( w, h );
        if (w != new_w || h != new_h) SetWindowPos( win, 0, 0, 0, new_w, new_h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        SwapBuffers( dc );
        glReadBuffer( GL_FRONT );
        printf( "%s %dx%d -> %dx%d\n", steps[i].name, w, h, new_w, new_h );
        scan( 0, "row", 0, new_h / 2, FALSE, new_w, new_h );
        scan( 0, "column", new_w / 2, 0, TRUE, new_h, new_h );
        pump( 300 );
        hdc = GetDC( 0 );
        scan( hdc, "row", 0, new_h / 2, FALSE, new_w, new_h );
        scan( hdc, "column", new_w / 2, 0, TRUE, new_h, new_h );
        ReleaseDC( 0, hdc );
        fflush( stdout );
    }
}

struct pixels { float front[4][4]; COLORREF screen[4]; };

static void get_pixels( int w, int h, int new_h, GLenum buffer, struct pixels *ret )
{
    HDC hdc;
    int i;

    memset( ret, 0, sizeof(*ret) );
    glReadBuffer( buffer );
    for (i = 0; i < 4; i++)
        glReadPixels( w / 4 + i % 2 * (w / 2), new_h - 1 - (h / 4 + i / 2 * (h / 2)), 1, 1, GL_RGBA, GL_FLOAT, ret->front[i] );
    pump( 150 );
    hdc = GetDC( 0 );
    for (i = 0; i < 4; i++)
    {
        POINT pt = { w / 4 + i % 2 * (w / 2), h / 4 + i / 2 * (h / 2) };
        ClientToScreen( win, &pt );
        ret->screen[i] = GetPixel( hdc, pt.x, pt.y );
    }
    ReleaseDC( 0, hdc );
}

/* returns the number of equal places in the front buffer and on the screen */
static int compare( const struct pixels *a, const struct pixels *b )
{
    int i, j, front = 0, screen = 0;
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 4; j++) if (a->front[i][j] - b->front[i][j] > .003f || b->front[i][j] - a->front[i][j] > .003f) break;
        front += j == 4;
        screen += a->screen[i] == b->screen[i] && a->screen[i] != CLR_INVALID;
    }
    return front * 10 + screen;
}

static void run_formats(void)
{
    enum { WINDOW, DOUBLE, GL, TYPE, RED, GREEN, BLUE, ALPHA, STEREO, SAMPLES, SRGB, FLOAT, COUNT };
    static const int names[COUNT] = { 0x2001, 0x2011, 0x2010, 0x2013, 0x2015, 0x2017, 0x2019, 0x201b, 0x2012, 0x2042, 0x20a9 };
    static int seen[256][COUNT];
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 };
    BOOL (WINAPI *get)( HDC, int, int, UINT, const int *, int * );
    int format, i, count, kinds = 0, bad = 0, all = 0x2000;
    HWND help = CreateWindowA( "resize_test", "", WS_POPUP, 0, 0, 10, 10, 0, 0, 0, 0 );
    HDC hdc = GetDC( help );
    HGLRC first, ctx;

    SetPixelFormat( hdc, ChoosePixelFormat( hdc, &pfd ), &pfd );
    first = wglCreateContext( hdc );
    if (!wglMakeCurrent( hdc, first ) || !(get = (void *)wglGetProcAddress( "wglGetPixelFormatAttribivARB" ))) { printf( "no formats\n" ); return; }
    printf( "renderer %s\n", (const char *)glGetString( GL_RENDERER ) );
    if (!get( hdc, 1, 0, 1, &all, &count )) count = 0;
    for (format = 1; format <= count && kinds < 256; format++)
    {
        int *values = seen[kinds];
        memset( values, 0, sizeof(seen[0]) );
        wglMakeCurrent( hdc, first );
        for (i = 0; i < FLOAT; i++) if (!get( hdc, format, 0, 1, names + i, values + i )) values[i] = 0;
        if (!values[WINDOW] || !values[DOUBLE] || !values[GL] || (values[TYPE] != 0x202b && values[TYPE] != 0x21a0)) continue;
        for (i = 0; i < kinds; i++) if (!memcmp( seen[i], values, sizeof(seen[0]) )) break;
        if (i < kinds) continue;
        kinds++;

        win = CreateWindowA( "resize_test", "", WS_CHILD | WS_VISIBLE, 10, 10, 240, 160, top, 0, 0, 0 );
        dc = GetDC( win );
        if (!DescribePixelFormat( dc, format, sizeof(pfd), &pfd ) || !SetPixelFormat( dc, format, &pfd ) ||
            !(ctx = wglCreateContext( dc )) || !wglMakeCurrent( dc, ctx ))
        {
            printf( "format %d rgba %d %d %d %d%s samples %d stereo %d srgb %d can't be used\n", format, values[RED], values[GREEN], values[BLUE],
                    values[ALPHA], values[TYPE] == 0x21a0 ? " float" : "", values[SAMPLES], values[STEREO], values[SRGB] );
            DestroyWindow( win );
            continue;
        }
        for (i = 0; i < (values[SRGB] ? 2 : 1); i++)
        {
            static const SIZE sizes[2] = { { 340, 250 }, { 240, 160 } };
            int buffer, step, results[2][2] = { { 0 } }, w = 240, h = 160, ok = 1;
            struct pixels before, after;

            if (i) glEnable( 0x8db9 /* GL_FRAMEBUFFER_SRGB */ );
            for (step = 0; step < 2; step++)
            {
                for (buffer = 0; buffer < (values[STEREO] ? 2 : 1); buffer++)
                {
                    const GLenum back = buffer ? GL_BACK_RIGHT : GL_BACK, front = buffer ? GL_FRONT_RIGHT : GL_FRONT;
                    RECT rect;
                    glDrawBuffer( back );
                    glViewport( 0, 0, w, h );
                    draw_shades( w, h ); SwapBuffers( dc ); draw_shades( w, h ); SwapBuffers( dc );
                    get_pixels( min( w, 240 ), min( h, 160 ), h, front, &before );
                    draw_shades( w, h );
                    SetWindowPos( win, 0, 0, 0, sizes[step].cx, sizes[step].cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
                    SwapBuffers( dc );
                    GetClientRect( win, &rect );
                    get_pixels( min( w, 240 ), min( h, 160 ), rect.bottom, front, &after );
                    results[step][buffer] = compare( &before, &after );
                    /* if nothing could be drawn or read at all, equal places say nothing */
                    if (before.front[0][1] < .3f) results[step][buffer] %= 10;
                    ok &= results[step][buffer] / 10 == 4;
                    if (!buffer && values[STEREO]) SetWindowPos( win, 0, 0, 0, w, h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
                }
                w = sizes[step].cx;
                h = sizes[step].cy;
            }
            printf( "%-3s format %-3d rgba %d %d %d %d%s samples %d stereo %d srgb %d/%d  front/screen larger %02d smaller %02d", ok ? "ok" : "BAD", format,
                    values[RED], values[GREEN], values[BLUE], values[ALPHA], values[TYPE] == 0x21a0 ? " float" : "",
                    values[SAMPLES], values[STEREO], values[SRGB], i, results[0][0], results[1][0] );
            if (values[STEREO]) printf( " right %02d %02d", results[0][1], results[1][1] );
            printf( " gl %x\n", glGetError() );
            fflush( stdout );
            bad += !ok;
        }
        wglMakeCurrent( 0, 0 );
        wglDeleteContext( ctx );
        DestroyWindow( win );
        pump( 20 );
    }
    printf( "formats=%d kinds=%d bad=%d\n", count, kinds, bad );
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
    if (edges) { run_edges(); return; }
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
    formats = argc > 1 && !strcmp( argv[argc - 1], "formats" );
    edges = argc > 1 && !strcmp( argv[argc - 1], "edges" );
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
            sprintf( command, "\"%s\" child %lx%s", path, (ULONG)(ULONG_PTR)top, samples ? " samples" : race ? " race" : formats ? " formats" : edges ? " edges" : "" );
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
    if (formats) { DestroyWindow( win ); run_formats(); return 0; }
    run();
    return 0;
}
