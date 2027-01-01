/* How many characters of the names of an icon does GetIconInfoEx() return?
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * Only lengths are printed, no name and no path. The program makes copies of itself in a new folder of the temporary folder, and deletes them.
 * It shows no window. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static const int name_lengths[] = { 1, 64, 126, 127, 128, 129, 130, 131, 132, 133, 200, 254, 255 };
static const int path_lengths[] = { 126, 127, 128, 129, 130, 131, 132, 133, 200, 250, 258 };
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

#pragma pack(push,2)
static struct { WORD reserved, type, count; BYTE width, height, colors, zero; WORD planes, bpp; DWORD size; WORD id; } icon_group = { 0, 1, 1, 32, 32, 2, 0, 1, 1 };
static struct { WORD reserved, type, count; WORD width, height, planes, bpp; DWORD size; WORD id; } cursor_group = { 0, 2, 1, 32, 64, 1, 1 };
static struct { BITMAPINFOHEADER header; RGBQUAD colors[2]; BYTE bits[32 * 8]; } icon = { { sizeof(BITMAPINFOHEADER), 32, 64, 1, 1 }, { { 0 }, { 255, 255, 255 } } };
static struct { WORD x, y; BITMAPINFOHEADER header; RGBQUAD colors[2]; BYTE bits[32 * 8]; } cursor = { 7, 13, { sizeof(BITMAPINFOHEADER), 32, 64, 1, 1 }, { { 0 }, { 255, 255, 255 } } };
#pragma pack(pop)

/* each character of a name is another one than its neighbours, so a wrong part is seen */
static void make_name( WCHAR *name, int len )
{
    int i;
    for (i = 0; i < len; i++) name[i] = 'A' + i % 23;
    name[len] = 0;
}

static void describe( const char *what, const WCHAR *got, const WCHAR *expected )
{
    int len = 0, last;
    while (len < MAX_PATH && got[len]) len++;
    for (last = MAX_PATH; last > 0 && got[last - 1] == 0xcccc; last--) ;
    printf( " %s=%d%s written=%d", what, len, wcsncmp( got, expected, len ) ? " (ANOTHER TEXT)" : "", last );
}

static void describeA( const char *what, const char *got, const WCHAR *expected )
{
    int len = 0, i;
    while (len < MAX_PATH && got[len]) len++;
    for (i = 0; i < len && (WCHAR)(BYTE)got[i] == expected[i]; i++) ;
    printf( " %s=%d%s", what, len, i < len ? " (ANOTHER TEXT)" : "" );
}

static void show( const char *how, HICON handle, const WCHAR *name, const WCHAR *path )
{
    ICONINFOEXW info;
    ICONINFOEXA infoA;

    if (!handle) { printf( "  %-22s no handle, error %lu\n", how, GetLastError() ); return; }
    memset( &info, 0xcc, sizeof(info) );
    info.cbSize = sizeof(info);
    SetLastError( 0xdeadbeef );
    if (!GetIconInfoExW( handle, &info )) { printf( "  %-22s GetIconInfoExW failed, error %lu\n", how, GetLastError() ); return; }
    printf( "  %-22s W: id=%u", how, info.wResID );
    describe( "name", info.szResName, name );
    describe( "module", info.szModName, path );
    DeleteObject( info.hbmMask );
    if (info.hbmColor) DeleteObject( info.hbmColor );
    memset( &infoA, 0xcc, sizeof(infoA) );
    infoA.cbSize = sizeof(infoA);
    if (GetIconInfoExA( handle, &infoA ))
    {
        printf( "  A:" );
        describeA( "name", infoA.szResName, name );
        describeA( "module", infoA.szModName, path );
        DeleteObject( infoA.hbmMask );
        if (infoA.hbmColor) DeleteObject( infoA.hbmColor );
    }
    else printf( "  A: failed, error %lu", GetLastError() );
    printf( "\n" );
}

static void show_all( HMODULE module, const WCHAR *name, const WCHAR *path )
{
    HICON handle, copy;

    handle = LoadImageW( module, name, IMAGE_CURSOR, 0, 0, 0 );
    show( "cursor", handle, name, path );
    if (handle && (copy = CopyIcon( handle ))) { show( "cursor, CopyIcon", copy, name, path ); DestroyIcon( copy ); }
    if (handle) DestroyCursor( handle );
    show( "cursor, LoadCursor", LoadCursorW( module, name ), name, path );
    handle = LoadImageW( module, name, IMAGE_ICON, 0, 0, 0 );
    show( "icon", handle, name, path );
    if (handle) DestroyIcon( handle );
}

static BOOL add_names( const WCHAR *path )
{
    WCHAR name[256];
    HANDLE update = BeginUpdateResourceW( path, TRUE );
    BOOL ret = update != NULL;
    int i;

    icon_group.size = sizeof(icon);
    cursor_group.size = sizeof(cursor);
    for (i = 0; ret && i < COUNT(name_lengths); i++)
    {
        make_name( name, name_lengths[i] );
        /* an image for each, as LoadCursor() may find a shared one by its image */
        icon_group.id = i + 1;
        cursor_group.id = i + 101;
        ret = UpdateResourceW( update, (LPCWSTR)RT_ICON, MAKEINTRESOURCEW(i + 1), 0, &icon, sizeof(icon) ) &&
              UpdateResourceW( update, (LPCWSTR)RT_CURSOR, MAKEINTRESOURCEW(i + 101), 0, &cursor, sizeof(cursor) ) &&
              UpdateResourceW( update, (LPCWSTR)RT_GROUP_ICON, name, 0, &icon_group, sizeof(icon_group) ) &&
              UpdateResourceW( update, (LPCWSTR)RT_GROUP_CURSOR, name, 0, &cursor_group, sizeof(cursor_group) );
    }
    return ret && EndUpdateResourceW( update, FALSE );
}

int main(void)
{
    WCHAR temp[MAX_PATH], program[MAX_PATH], folder[MAX_PATH], source[MAX_PATH], path[MAX_PATH + 1], found[MAX_PATH + 1], name[256];
    HMODULE module;
    int i, j, len;

    setvbuf( stdout, NULL, _IONBF, 0 );
    GetTempPathW( MAX_PATH, temp );
    if (!GetLongPathNameW( temp, folder, MAX_PATH )) { printf( "no temporary folder\n" ); return 1; }
    swprintf( folder + wcslen( folder ), 40, L"name-length-%lu", GetCurrentProcessId() );
    GetModuleFileNameW( NULL, program, MAX_PATH );
    swprintf( source, MAX_PATH, L"%ls\\s.dll", folder );
    if (wcslen( folder ) > 100 || !CreateDirectoryW( folder, NULL ) || !CopyFileW( program, source, FALSE ) || !add_names( source ))
    {
        printf( "can't prepare, error %lu\n", GetLastError() );
        DeleteFileW( source );
        RemoveDirectoryW( folder );
        return 1;
    }

    module = LoadLibraryExW( source, NULL, DONT_RESOLVE_DLL_REFERENCES );
    GetModuleFileNameW( module, found, MAX_PATH );
    for (i = 0; i < COUNT(name_lengths); i++)
    {
        make_name( name, name_lengths[i] );
        printf( "a name of %d characters, a path of %d\n", name_lengths[i], (int)wcslen( found ) );
        show_all( module, name, found );
    }
    FreeLibrary( module );

    for (i = 0; i < COUNT(path_lengths); i++)
    {
        /* the file name takes up what is missing */
        len = swprintf( path, MAX_PATH, L"%ls\\", folder );
        for (j = len; j < path_lengths[i] - 4; j++) path[j] = 'a' + j % 23;
        wcscpy( path + j, L".dll" );
        printf( "a name of 64 characters, a path of %d\n", (int)wcslen( path ) );
        if (!CopyFileW( source, path, FALSE ) || !(module = LoadLibraryExW( path, NULL, DONT_RESOLVE_DLL_REFERENCES )))
            printf( "  not loaded, error %lu\n", GetLastError() );
        else
        {
            GetModuleFileNameW( module, found, MAX_PATH );
            found[MAX_PATH] = 0;
            if (wcslen( found ) != wcslen( path )) printf( "  the module says a path of %d\n", (int)wcslen( found ) );
            make_name( name, 64 );
            show_all( module, name, found );
            FreeLibrary( module );
        }
        DeleteFileW( path );
    }
    DeleteFileW( source );
    printf( "folder %s\nDONE\n", RemoveDirectoryW( folder ) ? "removed" : "not removed" );
    return 0;
}
