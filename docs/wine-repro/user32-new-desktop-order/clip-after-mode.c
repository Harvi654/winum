/* The clip rectangle of the cursor after a change to 640x480. Original AI-assisted (Claude), LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
static void show( const char *t ) { RECT r; GetClipCursor( &r ); printf( "%s: screen %dx%d, clip %ld,%ld to %ld,%ld\n", t, GetSystemMetrics( SM_CXVIRTUALSCREEN ), GetSystemMetrics( SM_CYVIRTUALSCREEN ), r.left, r.top, r.right, r.bottom ); }
int main(void)
{
    DEVMODEA m = {.dmSize = sizeof(m), .dmFields = DM_PELSWIDTH | DM_PELSHEIGHT, .dmPelsWidth = 640, .dmPelsHeight = 480};
    ClipCursor( NULL ); show( "start" );
    printf( "change %ld\n", ChangeDisplaySettingsExA( NULL, &m, 0, CDS_FULLSCREEN, 0 ) ); show( "changed" );
    ClipCursor( NULL ); show( "ClipCursor(NULL)" );
    return 0;
}
