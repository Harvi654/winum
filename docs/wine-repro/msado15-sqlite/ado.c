/* What a program does that keeps its data in SQLite through ADO: the text goes to ConnectionString first,
 * Open gets an empty one. Prints what each call returned. AI-assisted (Claude), original code, LGPL-2.1-or-later. */
#define COBJMACROS
#define CINTERFACE
#include <stdio.h>
#include <initguid.h>
#include <windows.h>
#include <msado15_backcompat.h>

static _Connection *con;
static VARIANT missing;
static int bad;

static HRESULT say( const char *what, HRESULT hr )
{
    if (FAILED(hr)) bad++;
    printf( "%-34s %08lx\n", what, hr );
    fflush( stdout );
    return hr;
}

static HRESULT text( const WCHAR *sql )
{
    _Recordset *rs = NULL;
    VARIANT n;
    HRESULT hr;
    BSTR str = SysAllocString( sql );
    char name[64];

    VariantInit( &n );
    hr = _Connection_Execute( con, str, &n, adCmdText, &rs );
    snprintf( name, sizeof(name), "Execute %.24ls", sql );
    say( name, hr );
    if (rs) _Recordset_Release( rs );
    SysFreeString( str );
    return hr;
}

static void rows( const WCHAR *sql, CursorLocationEnum where, CursorTypeEnum type )
{
    _Recordset *rs;
    Fields *fields;
    VARIANT source, active, index, value;
    VARIANT_BOOL eof;
    LONG count = -9, i, row = 0;
    HRESULT hr;

    printf( "-- %ls, location %d, cursor %d\n", sql, where, type );
    if (say( "create Recordset", CoCreateInstance( &CLSID_Recordset, NULL, CLSCTX_INPROC_SERVER, &IID__Recordset, (void **)&rs ) )) return;
    say( "put_CursorLocation", _Recordset_put_CursorLocation( rs, where ) );
    V_VT(&source) = VT_BSTR; V_BSTR(&source) = SysAllocString( sql );
    V_VT(&active) = VT_DISPATCH; V_DISPATCH(&active) = (IDispatch *)con;
    if (say( "Recordset Open", _Recordset_Open( rs, source, active, type, adLockReadOnly, adCmdText ) )) goto done;
    hr = _Recordset_get_RecordCount( rs, (void *)&count );
    say( "RecordCount", hr );
    printf( "   count %ld\n", count );
    if (say( "get_Fields", _Recordset_get_Fields( rs, &fields ) )) goto done;
    count = 0;
    Fields_get_Count( fields, &count );
    printf( "   fields %ld\n", count );
    for (;;)
    {
        eof = 99;
        if (FAILED(hr = _Recordset_get_EOF( rs, &eof )) || eof || row > 10) { say( "EOF", hr ); printf( "   eof %d after %ld\n", eof, row ); break; }
        for (i = 0; i < count; i++)
        {
            Field *field;
            BSTR name = NULL;
            DataTypeEnum t = 0;
            V_VT(&index) = VT_I4; V_I4(&index) = i;
            if (FAILED(hr = Fields_get_Item( fields, index, &field ))) { say( "Item", hr ); continue; }
            Field_get_Name( field, &name );
            Field_get_Type( field, &t );
            VariantInit( &value );
            hr = Field_get_Value( field, &value );
            printf( "   [%ld] %ls type %d hr %08lx vt %d ", row, name, t, hr, V_VT(&value) );
            if (FAILED(hr)) bad++;
            if (V_VT(&value) != VT_NULL && SUCCEEDED(VariantChangeType( &value, &value, 0, VT_BSTR ))) printf( "\"%ls\"", V_BSTR(&value) );
            printf( "\n" );
            VariantClear( &value );
            SysFreeString( name );
            Field_Release( field );
        }
        row++;
        if (FAILED(hr = _Recordset_MoveNext( rs ))) { say( "MoveNext", hr ); break; }
    }
    Fields_Release( fields );
    say( "Close", _Recordset_Close( rs ) );
done:
    SysFreeString( V_BSTR(&source) );
    _Recordset_Release( rs );
}

int wmain( int argc, WCHAR **argv )
{
    BSTR str = SysAllocString( argv[1] ), empty = SysAllocString( L"" ), out = NULL;
    LONG state = -1;
    BOOL direct = argc > 2;

    CoInitialize( NULL );
    V_VT(&missing) = VT_ERROR; V_ERROR(&missing) = DISP_E_PARAMNOTFOUND;
    if (say( "create Connection", CoCreateInstance( &CLSID_Connection, NULL, CLSCTX_INPROC_SERVER, &IID__Connection, (void **)&con ) )) return 1;
    if (!direct) say( "put_ConnectionString", _Connection_put_ConnectionString( con, str ) );
    say( "put_Mode", _Connection_put_Mode( con, adModeUnknown ) );
    if (say( "Open", _Connection_Open( con, direct ? str : empty, empty, empty, adConnectUnspecified ) )) return 2;
    _Connection_get_State( con, &state );
    _Connection_get_ConnectionString( con, &out );
    printf( "   state %ld, string %ls\n", state, out );
    text( L"DROP TABLE IF EXISTS t" );
    text( L"CREATE TABLE t (id INTEGER PRIMARY KEY, name VARCHAR(40), size DOUBLE, big BIGINT, note TEXT, yes BOOLEAN)" );
    text( L"INSERT INTO t VALUES (1, 'one', 1.5, 5000000000, 'long text', 1)" );
    text( L"INSERT INTO t VALUES (2, 'd\x00e9jà', NULL, -1, NULL, 0)" );
    text( L"BEGIN TRANSACTION" );
    text( L"UPDATE t SET size = 2.25 WHERE id = 2" );
    text( L"COMMIT" );
    rows( L"SELECT * FROM t ORDER BY id", adUseServer, adOpenForwardOnly );
    rows( L"SELECT * FROM t ORDER BY id", adUseClient, adOpenStatic );
    rows( L"SELECT COUNT(*) FROM t", adUseServer, adOpenStatic );
    rows( L"SELECT name FROM t WHERE id = 99", adUseClient, adOpenStatic );
    say( "Close", _Connection_Close( con ) );
    printf( "failed calls %d\n", bad );
    return 0;
}
