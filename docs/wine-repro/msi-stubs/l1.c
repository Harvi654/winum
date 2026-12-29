/* Runs the tests of the msi-* candidates that came out of this folder on their
 * own, for Windows. test-body.h has them unchanged from the patched
 * dlls/msi/tests, see make-test-body.py.
 *
 * It installs two small packages of its own and removes them, and makes and
 * removes the source list of a product that does not exist. Run it as
 * administrator in a VM, in an empty folder of its own.
 *
 * Original, AI-assisted (Claude). LGPL-2.1-or-later.
 */
#define _WIN32_MSI 500
#include <windows.h>
#include <msi.h>
#include <msiquery.h>
#include <msidefs.h>
#include <sddl.h>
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

static void check(int condition, unsigned int line, const char *format, ...)
{
    va_list args;

    checks++;
    if (condition) return;
    failures++;
    printf("FAIL line %u %s: ", line, where);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}
#define ok(condition, ...) check(!!(condition), __LINE__, __VA_ARGS__)
#define skip(...) (skipped++, printf(__VA_ARGS__))
#define win_skip skip
#define winetest_push_context(...) snprintf(where, sizeof(where), __VA_ARGS__)
#define winetest_pop_context() (where[0] = 0)

static BOOL is_process_elevated(void)
{
    TOKEN_ELEVATION elevation = {0};
    HANDLE token;
    DWORD size;

    /* a program is not elevated there, but the installation works */
    if (GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version")) return TRUE;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return FALSE;
    GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
    CloseHandle(token);
    return elevation.TokenIsElevated;
}

#include "test-body.h"

int main(void)
{
    static const struct { const char *name; void (*test)(void); } tests[] =
    {
        {"msi-where-types", test_where_types},
        {"msi-source-list", test_change_source_list},
        {"msi-feature-valid-states", test_MsiGetFeatureValidStates},
        {"msi-verify-disk-space", test_MsiVerifyDiskSpace},
        {"msi-enum-clients, msi-product-elevated, msi-feature-usage, msi-provide-component", test_product_use},
    };
    unsigned int i, before, before_checks;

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
