/* What does GetIconInfoEx() tell about the cursor of another process? AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   cursor-names.exe        ends by itself, needs no mouse and shows no window
 *
 * This process makes cursors, a second one asks for them with the same handle. Of a module only the file name is printed. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/watchdog.h"
static const struct { const char *name; WORD id; } cursors[] =
{
    { "IDC_ARROW", 32512 }, { "IDC_IBEAM", 32513 }, { "IDC_WAIT", 32514 }, { "IDC_HAND", 32649 }, { "IDC_APPSTARTING", 32650 }, { "IDC_SIZEWE", 32644 },
};
static void show( const char *who, HCURSOR cursor )
{
    ICONINFOEXA info; char *file; BOOL ret;
    memset( &info, 0xcc, sizeof(info) ); info.cbSize = sizeof(info);
    SetLastError( 0xdeadbeef );
    ret = GetIconInfoExA( cursor, &info );
    if (!ret) { printf( "    %s: FALSE, error %lx\n", who, GetLastError() ); return; }
    file = strrchr( info.szModName, '\\' );
    printf( "    %s: icon %d, hotspot %lu,%lu, mask %d, color %d, id %u, module \"%s\"%s, resource \"%s\"\n", who, info.fIcon, info.xHotspot, info.yHotspot,
            info.hbmMask != 0, info.hbmColor != 0, info.wResID, file ? file + 1 : info.szModName, file ? " with a path" : "", info.szResName );
    if (info.hbmMask) DeleteObject( info.hbmMask );
    if (info.hbmColor) DeleteObject( info.hbmColor );
}
static BOOL CALLBACK first_name( HMODULE module, LPCSTR type, LPSTR name, LONG_PTR arg )
{
    if (IS_INTRESOURCE( name )) *(WORD *)arg = LOWORD( name );
    return !IS_INTRESOURCE( name );
}
static void ask_other( const char *name, HCURSOR cursor, WORD id )
{
    char path[MAX_PATH], command[MAX_PATH + 32]; STARTUPINFOA si = { sizeof(si) }; PROCESS_INFORMATION pi;
    printf( "%s\n", name );
    show( "own process", cursor );
    fflush( stdout );
    GetModuleFileNameA( NULL, path, MAX_PATH );
    sprintf( command, "\"%s\" %lx %x", path, HandleToUlong( cursor ), id );
    if (!CreateProcessA( NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi )) { printf( "INVALID, no process\n" ); return; }
    WaitForSingleObject( pi.hProcess, 10000 );
    CloseHandle( pi.hProcess ); CloseHandle( pi.hThread );
}
int main( int argc, char **argv )
{
    static const char *modules[] = { "ole32.dll", "comctl32.dll" };
    BYTE and[128], xor[128]; HCURSOR cursor; unsigned int i;
    if (argc > 2)
    {
        HCURSOR other = ULongToHandle( strtoul( argv[1], NULL, 16 ) ); WORD id = strtoul( argv[2], NULL, 16 );
        show( "other process", other );
        if (id) printf( "    LoadCursor in the other process returns %s handle\n", LoadCursorA( NULL, MAKEINTRESOURCEA( id ) ) == other ? "the same" : "another" );
        return 0;
    }
    start_watchdog( 60 );
    for (i = 0; i < ARRAYSIZE(cursors); ++i)
        ask_other( cursors[i].name, LoadCursorA( NULL, MAKEINTRESOURCEA( cursors[i].id ) ), cursors[i].id );
    for (i = 0; i < ARRAYSIZE(modules); ++i)
    {
        HMODULE module = LoadLibraryA( modules[i] ); WORD id = 0; char name[80];
        EnumResourceNamesA( module, (LPCSTR)RT_GROUP_CURSOR, first_name, (LONG_PTR)&id );
        sprintf( name, "the first cursor of %s, id %u, shared", modules[i], id );
        if (!id) { printf( "%s has none\n", modules[i] ); continue; }
        ask_other( name, LoadCursorA( module, MAKEINTRESOURCEA( id ) ), 0 );
        sprintf( name, "the same, not shared" );
        ask_other( name, LoadImageA( module, MAKEINTRESOURCEA( id ), IMAGE_CURSOR, 0, 0, 0 ), 0 );
    }
    memset( and, 0, sizeof(and) ); memset( xor, 0xff, sizeof(xor) );
    cursor = CreateCursor( 0, 7, 13, 32, 32, and, xor );
    ask_other( "CreateCursor", cursor, 0 );
    ask_other( "CopyCursor of IDC_ARROW", CopyCursor( LoadCursorA( NULL, (LPCSTR)IDC_ARROW ) ), 0 );
    DestroyCursor( cursor );
    printf( "END\n" );
    return 0;
}
