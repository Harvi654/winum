/* Every rectangle of a small bitmap with one bit for each pixel, set_surface_shape_rect() of Wine 11.23 (dlls/win32u/dce.c,
   LGPL-2.1-or-later) against a reference that goes pixel by pixel. With -DFIXED as in win32u-narrow-shape.
   AI-assisted (Claude), LGPL-2.1-or-later. gcc -fsanitize=address,undefined -o shape-rect shape-rect.c */
#include <stdio.h>
#include <string.h>
typedef unsigned char BYTE; typedef unsigned int UINT; typedef struct { int left, top, right, bottom; } RECT;
#ifdef FIXED
#define NARROW(mask) (~(mask))
#else
#define NARROW(mask) (mask)
#endif

static void set_surface_shape_rect( BYTE *bits, UINT stride, const RECT *rect )
{
    BYTE *begin = bits + rect->top * stride, *end = bits + rect->bottom * stride;
    UINT l = rect->left / 8, l_mask, r = rect->right / 8, r_mask;

    /* 1bpp bitmaps use MSB for lowest X */
    l_mask = (1 << (8 - (rect->left & 7))) - 1;
    r_mask = (1 << (8 - (rect->right & 7))) - 1;
    if (r_mask == 0xff) { r--; r_mask = 0; } /* avoid writing to the next byte */

    if (rect->right - rect->left == 8 * stride) memset( begin, 0xff, end - begin );
    else if (l == r) for (bits = begin; bits < end; bits += stride) bits[l] |= l_mask & NARROW( r_mask );
    else if (l < r)
    {
        for (bits = begin; bits < end; bits += stride)
        {
            bits[l] |= l_mask;
            memset( bits + l + 1, 0xff, r - l - 1 );
            bits[r] |= ~r_mask;
        }
    }
}

int main(void)
{
    enum { STRIDE = 4, HEIGHT = 3 };
    int l, r, t, b, x, y, n = 0, bad = 0, bad_inside = 0, narrow = 0;

    for (l = 0; l < 8 * STRIDE; l++) for (r = l + 1; r <= 8 * STRIDE; r++)
        for (t = 0; t < HEIGHT; t++) for (b = t + 1; b <= HEIGHT; b++)
        {
            BYTE bits[STRIDE * HEIGHT + 8] = {0}, want[STRIDE * HEIGHT + 8] = {0};
            RECT rect = { l, t, r, b };

            for (y = t; y < b; y++) for (x = l; x < r; x++) want[y * STRIDE + x / 8] |= 0x80 >> (x & 7);
            set_surface_shape_rect( bits, STRIDE, &rect );
            n++;
            narrow += l / 8 == (r - 1) / 8;
            if (memcmp( bits, want, sizeof(bits) )) { bad++; bad_inside += l / 8 == (r - 1) / 8; }
        }
    printf( "%d rectangles, %d inside of one byte: %d wrong, %d of them inside of one byte\n", n, narrow, bad, bad_inside );
    return !!bad;
}
