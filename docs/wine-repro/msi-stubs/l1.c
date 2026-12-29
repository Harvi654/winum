/* Runs the tests of the msi-* candidates that came out of this folder on their
 * own, for Windows. test-body.h has them unchanged from the patched
 * dlls/msi/tests, see make-test-body.py.
 *
 * The test of the disk space needs a disk with less than 800 GB free. It asks
 * for more than there is, nothing is written.
 *
 * It installs two small packages of its own and removes them. Run it as
 * administrator in a VM, in an empty folder of its own.
 *
 * Original, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define _WIN32_MSI 500
#include <windows.h>
#include <msi.h>
#include <msiquery.h>
#include <msidefs.h>
#include <objbase.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif

/* only Wine's headers have it */
#ifndef INSTALLPROPERTY_LASTUSEDSOURCEA
#define INSTALLPROPERTY_LASTUSEDSOURCEA "LastUsedSource"
#endif

static char where[256];
static unsigned int checks, failures, skipped;
static BOOL verbose; /* any argument: print the line of every check */

static void check(int condition, unsigned int line, const char *format, ...)
{
    va_list args;

    checks++;
    if (verbose) printf("line %u\n", line);
    if (condition) return;
    failures++;
    printf("FAIL line %u %s: ", line, where);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}
static unsigned int ok_line;

static void ok_check(int condition, const char *format, ...)
{
    char text[2048];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    check(condition, ok_line, "%s", text);
}
#define ok(condition, ...) check(!!(condition), __LINE__, __VA_ARGS__)
#define ok_(file, line) ok_line = line, ok_check
#define skip(...) (skipped++, printf(__VA_ARGS__))
#define win_skip skip
/* what an earlier Windows does, or what Wine does not copy on purpose */
#define broken(condition) (!is_wine() && (condition))
#define trace(...) (printf("  "), printf(__VA_ARGS__))
/* Windows has to pass these too, Wine does not yet */
#define todo_wine if (!is_wine())
#define winetest_push_context(...) snprintf(where, sizeof(where), __VA_ARGS__)
#define winetest_pop_context() (where[0] = 0)

static BOOL is_wine(void)
{
    return !!GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version");
}

static BOOL is_process_elevated(void)
{
    TOKEN_ELEVATION elevation = {0};
    HANDLE token;
    DWORD size;

    /* a program is not elevated there, but the installation works */
    if (is_wine()) return TRUE;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return FALSE;
    GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
    CloseHandle(token);
    return elevation.TokenIsElevated;
}

/* these two are in Wine's tests already */
static UINT run_query(MSIHANDLE db, MSIHANDLE record, const char *query)
{
    MSIHANDLE view = 0;
    UINT r;

    if ((r = MsiDatabaseOpenViewA(db, query, &view))) return r;
    r = MsiViewExecute(view, record);
    MsiViewClose(view);
    MsiCloseHandle(view);
    return r;
}

static void write_file(const char *name, const char *data, int size)
{
    HANDLE file = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    DWORD written;

    WriteFile(file, data, size, &written, NULL);
    CloseHandle(file);
}

/* Two builds that must fail, to show that the test of the last error sees it: the record that nobody gets
 * (-DCONTROL=1), and the record that both threads get (-DCONTROL=2). */
#ifdef CONTROL
static DWORD main_thread;
static BOOL other_has_read;

static MSIHANDLE control_last_error(void)
{
    MSIHANDLE record = MsiGetLastErrorRecord();
    static int given;

    if (GetCurrentThreadId() == main_thread)
    {
        if (!other_has_read) return record;
        other_has_read = FALSE;
    }
    else
    {
        if (other_has_read) return record;
        other_has_read = TRUE;
        given = 0;
    }
    if (CONTROL == 1) { MsiCloseHandle(record); return 0; }
    if (record || given++ > 1) return record;
    record = MsiCreateRecord(4);
    MsiRecordSetInteger(record, 1, 2238);
    MsiRecordSetStringA(record, 2, "error.msi");
    MsiRecordSetStringA(record, 3, "SELECT nonsense");
    MsiRecordSetStringA(record, 4, "");
    return record;
}
#define MsiGetLastErrorRecord control_last_error
#endif

#include "test-body.h"

int main(int argc, char *argv[])
{
    static const struct { const char *name; void (*test)(void); } tests[] =
    {
        {"msi-where-types", test_where_types},
        {"msi-database-arguments", test_database_arguments},
        {"msi-last-error-record, queries", test_last_error_queries},
        {"msi-last-error-record, files", test_last_error_files},
        {"msi-feature-valid-states", test_MsiGetFeatureValidStates},
        {"msi-verify-disk-space", test_MsiVerifyDiskSpace},
        {"msi-file-costs", test_file_costs},
        {"msi-out-of-disk-space", test_out_of_disk_space},
        {"msi-enum-clients, msi-product-elevated, msi-feature-usage, msi-provide-component, msi-source-list, "
         "msi-removed-feature-state, msi-rollback-installed, msi-configure-feature", test_product_use},
    };
    unsigned int i, before, before_checks;

#ifdef CONTROL
    main_thread = GetCurrentThreadId();
    printf("control %u, a failure is expected in msi-last-error-record, queries\n", CONTROL);
#endif
    verbose = argc > 1;
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("msi tests, %u bits\n", (unsigned int)sizeof(void *) * 8);
    for (i = 0; i < ARRAY_SIZE(tests); i++)
    {
        before = failures;
        before_checks = checks;
        tests[i].test();
        printf("%s: %u checks, %u failures\n", tests[i].name, checks - before_checks, failures - before);
    }
    printf("all: %u checks, %u failures, %u skipped\n", checks, failures, skipped);
    return failures != 0;
}
