/* Original AI-assisted measurement (Codex), LGPL-2.1-or-later. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define CURSOR_SIZE 32
#define MASK_STRIDE (CURSOR_SIZE / 8)

static HCURSOR create_private_cursor(void)
{
    BYTE and_bits[CURSOR_SIZE * MASK_STRIDE], xor_bits[sizeof(and_bits)];

    memset(and_bits, 0xff, sizeof(and_bits));
    memset(xor_bits, 0, sizeof(xor_bits));
    and_bits[3 * MASK_STRIDE] = 0x7f;
    and_bits[11 * MASK_STRIDE + 2] = 0xf3;
    xor_bits[3 * MASK_STRIDE] = 0x80;
    xor_bits[19 * MASK_STRIDE + 3] = 0x04;

    return CreateCursor(GetModuleHandleW(NULL), 7, 13, CURSOR_SIZE, CURSOR_SIZE, and_bits, xor_bits);
}

static uint32_t mask_hash(const BYTE *bits, int width, int height, size_t stride)
{
    uint32_t hash = UINT32_C(2166136261);
    int x, y;

    for (y = 0; y < height; ++y)
        for (x = 0; x < width; ++x)
        {
            unsigned int bit = (bits[y * stride + x / 8] >> (7 - x % 8)) & 1;
            hash = (hash ^ bit) * UINT32_C(16777619);
        }
    return hash;
}

static BOOL print_masks(const char *label, HBITMAP mask)
{
    struct
    {
        BITMAPINFOHEADER header;
        RGBQUAD palette[2];
    } info = {0};
    BITMAP bitmap;
    HDC dc;
    BYTE *bits;
    size_t stride;
    int rows;

    if (!GetObjectW(mask, sizeof(bitmap), &bitmap) || bitmap.bmWidth <= 0 ||
        bitmap.bmWidth > 4096 || bitmap.bmHeight <= 0 || bitmap.bmHeight > 8192 ||
        bitmap.bmHeight % 2)
        return FALSE;

    stride = ((size_t)bitmap.bmWidth + 31) / 32 * 4;
    if (!(bits = calloc(bitmap.bmHeight, stride))) return FALSE;
    if (!(dc = CreateCompatibleDC(NULL)))
    {
        free(bits);
        return FALSE;
    }

    info.header.biSize = sizeof(info.header);
    info.header.biWidth = bitmap.bmWidth;
    info.header.biHeight = -bitmap.bmHeight;
    info.header.biPlanes = 1;
    info.header.biBitCount = 1;
    info.header.biCompression = BI_RGB;
    rows = GetDIBits(dc, mask, 0, bitmap.bmHeight, bits, (BITMAPINFO *)&info, DIB_RGB_COLORS);
    if (rows == bitmap.bmHeight)
    {
        int half = rows / 2;
        printf("%s mask_width=%ld mask_height=%ld and=%08lx xor=%08lx\n", label,
               (long)bitmap.bmWidth, (long)bitmap.bmHeight,
               (unsigned long)mask_hash(bits, bitmap.bmWidth, half, stride),
               (unsigned long)mask_hash(bits + half * stride, bitmap.bmWidth, half, stride));
    }

    DeleteDC(dc);
    free(bits);
    return rows == bitmap.bmHeight;
}

/* Return 1 for a recorded API failure, 2 for an incomplete measurement. */
static int measure(const char *label, HCURSOR cursor)
{
    ICONINFO info = {0};
    BOOL have_masks;

    SetLastError(0);
    if (!GetIconInfo(cursor, &info))
    {
        DWORD error = GetLastError();
        printf("%s GetIconInfo=0 error=%lu\n", label, (unsigned long)error);
        return 1;
    }

    printf("%s GetIconInfo=1 icon=%d hotspot=%lu,%lu color=%d\n", label,
           !!info.fIcon, (unsigned long)info.xHotspot, (unsigned long)info.yHotspot, !!info.hbmColor);
    have_masks = !info.hbmColor && print_masks(label, info.hbmMask);
    if (!have_masks) printf("%s mask_read=incomplete\n", label);
    if (info.hbmColor) DeleteObject(info.hbmColor);
    if (info.hbmMask) DeleteObject(info.hbmMask);
    return have_masks ? 0 : 2;
}

static int helper(HCURSOR foreign)
{
    HCURSOR local;
    int observed = measure("B-foreign", foreign);
    int control;

    if (!(local = create_private_cursor()))
    {
        printf("B CreateCursor failed error=%lu\n", (unsigned long)GetLastError());
        return 2;
    }
    control = measure("B-local", local);
    DestroyCursor(local);
    return observed == 2 || control ? 2 : 0;
}

static int run_helper(HCURSOR cursor)
{
    WCHAR path[MAX_PATH], command[MAX_PATH + 64];
    STARTUPINFOW startup = { sizeof(startup) };
    PROCESS_INFORMATION process;
    SECURITY_ATTRIBUTES security = { sizeof(security), NULL, TRUE };
    DWORD length, result, exit_code = 2;
    HANDLE output, input;

    length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path)) return 2;
    if (_snwprintf(command, ARRAYSIZE(command), L"\"%ls\" helper %llx", path,
                   (unsigned long long)(UINT_PTR)cursor) < 0)
        return 2;

    if (!DuplicateHandle(GetCurrentProcess(), GetStdHandle(STD_OUTPUT_HANDLE),
                         GetCurrentProcess(), &output, 0, TRUE, DUPLICATE_SAME_ACCESS))
        return 2;
    input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (input == INVALID_HANDLE_VALUE)
    {
        CloseHandle(output);
        return 2;
    }

    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = input;
    startup.hStdOutput = output;
    startup.hStdError = output;
    if (CreateProcessW(path, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process))
    {
        CloseHandle(process.hThread);
        result = WaitForSingleObject(process.hProcess, 15000);
        if (result == WAIT_OBJECT_0)
            GetExitCodeProcess(process.hProcess, &exit_code);
        else if (TerminateProcess(process.hProcess, 2))
            WaitForSingleObject(process.hProcess, 5000);
        CloseHandle(process.hProcess);
    }
    CloseHandle(input);
    CloseHandle(output);
    return exit_code == 0 ? 0 : 2;
}

int main(int argc, char **argv)
{
    HCURSOR cursor;
    int result;

    if (argc == 3 && !strcmp(argv[1], "helper"))
        return helper((HCURSOR)(UINT_PTR)strtoull(argv[2], NULL, 16));
    if (argc != 1) return 2;

    printf("pointer_bits=%u\n", (unsigned int)(sizeof(void *) * 8));
    if (!(cursor = create_private_cursor()))
    {
        printf("A CreateCursor failed error=%lu\n", (unsigned long)GetLastError());
        return 2;
    }
    result = measure("A-local", cursor);
    fflush(stdout);
    if (!result) result = run_helper(cursor);
    DestroyCursor(cursor);
    printf("measurement=%s\n", result ? "incomplete" : "complete");
    return result ? 2 : 0;
}
