/* Checks get_shape_rects() of the Wayland driver on random and on difficult shapes. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * shape-rects.sh WINE_SOURCE takes the function out of the patched source, so it is the real code. No Wine is needed to run it.
 * For each shape: no visible pixel may be lost, no two rects may overlap, and a transparent pixel may be inside only if the shape has too many parts, and then only in a
 * gap that is as narrow as the function says. After that the same rects at the scales of real monitors, rounded as the driver does it: how far from the edge of
 * the shape, in pixels of the window, is the farthest pixel that goes to the wrong window? */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned int UINT;
typedef struct { int left, top, right, bottom; } RECT;
typedef struct { struct { int biWidth, biHeight; UINT biSizeImage; } bmiHeader; } BITMAPINFO;
#define TRUE 1
#define FALSE 0
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#define SetRect(r, a, b, c, d) (*(r) = (RECT){ a, b, c, d })
static int reported;    /* the gap of the warning */
static void WARN( const char *format, UINT size, int gap ) { (void)format; (void)size; reported = gap; }

#include "function.h"

static BYTE bits[1100 * 160];
static int width, height, stride, bad;
static signed char *got;

static BOOL seen( int x, int y ) { return x >= 0 && y >= 0 && x < width && y < height && shape_has_pixel( bits + y * stride, x ); }
static void set( int x, int y ) { bits[y * stride + x / 8] |= 1 << (7 - (x & 7)); }

/* the farthest wrong pixel from a pixel that has the other value */
static int error( int x, int y )
{
    BOOL value = seen( x, y );
    int d, i;
    for (d = 1; d < 64; d++)
        for (i = -d; i <= d; i++)
            if (seen( x + i, y - d ) != value || seen( x + i, y + d ) != value || seen( x - d, y + i ) != value || seen( x + d, y + i ) != value) return d;
    return 64;
}

static void check( const char *name, int print )
{
    static const double scales[] = { 1, 1.25, 1.5, 1.75, 2 };
    BITMAPINFO info = { { width, -height, stride * height } };
    RECT rect = { 0, 0, width, height }, *rects;
    int x, y, k, wrong = 0, wide = 0;
    UINT count, i;

    reported = 0;
    if (!(rects = get_shape_rects( &rect, &info, bits, &count ))) { bad++; return; }
    memset( got, 0, width * height );
    for (i = 0; i < count; i++)
        for (y = rects[i].top; y < rects[i].bottom; y++)
            for (x = rects[i].left; x < rects[i].right; x++) if (got[y * width + x]++) wrong++;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++)
        {
            int left = x, right = x;
            if (got[y * width + x] == seen( x, y )) continue;
            if (seen( x, y )) { wrong++; continue; }    /* lost */
            while (left > 0 && !seen( left - 1, y )) left--;
            while (right < width - 1 && !seen( right + 1, y )) right++;
            wide = max( wide, right - left + 1 );
        }
    if (wide > reported) wrong++;
    if (wrong) { printf( "BAD %s %dx%d: %d\n", name, width, height, wrong ); bad++; }
    if (print)
    {
        printf( "%-34s %4dx%-4d %5u parts, gaps up to %3d filled. Wrong pixels, distance from an edge:", name, width, height, count, wide );
        for (k = 0; k < 5; k++)
        {
            double scale = scales[k];
            int w = ceil( width / scale ) + 2, h = ceil( height / scale ) + 2, far = 0;
            BYTE *unit = calloc( w, h );
            for (i = 0; i < count; i++)
            {
                int l = round( rects[i].left / scale ), t = round( rects[i].top / scale );
                int r = l + max( (int)round( rects[i].right / scale ) - l, 1 ), b = t + max( (int)round( rects[i].bottom / scale ) - t, 1 );
                for (y = t; y < b; y++) for (x = l; x < r; x++) unit[y * w + x] = 1;
            }
            /* the middle of each pixel of the window */
            for (y = 0; y < height; y++)
                for (x = 0; x < width; x++)
                    if (unit[(int)((y + .5) / scale) * w + (int)((x + .5) / scale)] != seen( x, y )) far = max( far, error( x, y ) );
            free( unit );
            printf( "  %g: %d", scale, far );
        }
        printf( "\n" );
    }
    free( rects );
}

static void start( int w, int h ) { width = w; height = h; stride = (w + 31) / 32 * 4; memset( bits, 0, sizeof(bits) ); }

int main(void)
{
    int n, i, x, y;

    got = malloc( 1100 * 1100 );
    srand( 1 );
    for (n = 0; n < 6000; n++)
    {
        start( 1 + rand() % 200, 1 + rand() % 120 );
        if (n % 3) for (i = rand() % 8; i >= 0; i--)
        {
            int l = rand() % width, t = rand() % height, r = l + rand() % (width - l), b = t + rand() % (height - t), step = 1 + rand() % 4 * (rand() % 2);
            for (y = t; y <= b; y++) for (x = l; x <= r; x += step) set( x, y );
        }
        else for (i = 1 + rand() % 97, y = 0; y < height; y++) for (x = 0; x < width; x++) if (rand() % 97 < i) set( x, y );
        check( "random", 0 );
    }
    start( 128, 32 ); for (y = 0; y < 32; y++) for (x = 0; x < 128; x++) if ((x + y) % 2) set( x, y );
    check( "checkerboard, 2048 parts", 1 );
    start( 128, 33 ); for (y = 0; y < 33; y++) for (x = 0; x < 128; x++) if ((x + y) % 2) set( x, y );
    check( "checkerboard, 2112 parts", 1 );
    start( 640, 100 ); for (y = 0; y < 100; y++) for (x = 0; x < 640; x++) if ((x + y) % 2) set( x, y );
    check( "checkerboard, 32000 parts", 1 );
    start( 400, 400 ); for (y = 0; y < 400; y++) for (x = 0; x < 400; x++) { int d = (x - 200) * (x - 200) + (y - 200) * (y - 200); if (d < 190 * 190 && d > 120 * 120) set( x, y ); }
    check( "ring", 1 );
    start( 400, 400 ); for (y = 0; y < 400; y++) for (x = 0; x < 400; x++) if (!(x > 100 && x < 300 && y > 100 && y < 300) && (x + y) % 2) set( x, y );
    check( "big hole, dithered around it", 1 );
    start( 400, 300 ); for (y = 0; y < 300; y++) for (x = 0; x < 400; x++) if (x / 5 % 2 && y / 7 % 2 && (x * 7 + y * 3) % 11 > 3) set( x, y );
    check( "like small text", 1 );
    start( 301, 200 ); for (y = 0; y < 200; y++) for (x = 0; x < 301; x++) if (x < 100 || x > 100) set( x, y );
    check( "a cut of one pixel", 1 );
    start( 300, 200 ); for (y = 0; y < 200; y++) set( 100, y );
    check( "a line of one pixel", 1 );
    start( 200, 200 ); check( "nothing", 1 );
    printf( "%d random shapes and the ones above, bad=%d\n", n, bad );
    return bad ? 1 : 0;
}
