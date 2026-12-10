/*
 * Extended measurement (DBCT round 2) of D3DGetBlobPart with
 * D3D_BLOB_ROOT_SIGNATURE and D3DStripShader with
 * D3DCOMPILER_STRIP_ROOT_SIGNATURE in the system d3dcompiler_47.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * All inputs are embedded: the three fxc fixtures that Windows 10 produced
 * from this reproducer's own HLSL in round 1 (measure.c), DXIL containers
 * compiled from original HLSL with the open-source DXC (dxil-fixtures.h,
 * see make-dxil-fixtures.sh), and containers this program assembles from
 * their sections. Nothing is compiled at run time, so Windows and Wine get
 * byte-identical inputs.
 *
 * Every input is copied to the end of a committed page that is followed by
 * an inaccessible page, so a read past the given size faults instead of
 * reading neighbouring memory.
 *
 *   measure-ext.exe              run every case in its own child process
 *   measure-ext.exe --case ID    run one case in this process
 *   measure-ext.exe --list       list the case identifiers
 *
 * Keep only the lines that start with "MEASURE ".
 */
#define COBJMACROS
#include <windows.h>
#include <d3dcompiler.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dxil-fixtures.h"

typedef HRESULT (WINAPI *get_blob_part_fn)(const void *, SIZE_T, D3D_BLOB_PART, UINT, ID3DBlob **);
typedef HRESULT (WINAPI *strip_shader_fn)(const void *, SIZE_T, UINT, ID3DBlob **);

static get_blob_part_fn get_blob_part;
static strip_shader_fn strip_shader;
static const char *current_case = "-";

/* A pointer value no allocator returns; it is only compared, never used. */
#define SENTINEL ((ID3DBlob *)(uintptr_t)0x5a5a5a50u)

#define PART_INVALID_AFTER_DEBUG_NAME ((D3D_BLOB_PART)(D3D_BLOB_DEBUG_NAME + 1))

/* FXC_FIXTURES_BEGIN (generated from the candidate test; do not edit) */
static const DWORD shader_rts0[] =
{
    0x43425844, 0xf4431557, 0x6cc201f8, 0xcdfcc0c8, 0x740da81c, 0x00000001, 0x000002bc,
    0x00000006, 0x00000038, 0x00000148, 0x00000158, 0x0000018c, 0x000001e8, 0x00000284,
    0x46454452, 0x00000108, 0x00000001, 0x0000006c, 0x00000001, 0x0000003c, 0xffff0501,
    0x00000500, 0x000000e0, 0x25441313, 0x0000003c, 0x00000018, 0x00000028, 0x00000028,
    0x00000024, 0x0000000c, 0x00000000, 0x00000064, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x75706e49,
    0xabab0074, 0x00000064, 0x00000001, 0x00000084, 0x00000010, 0x00000000, 0x00000000,
    0x000000ac, 0x00000000, 0x00000010, 0x00000002, 0x000000bc, 0x00000000, 0xffffffff,
    0x00000000, 0xffffffff, 0x00000000, 0x6f6c6f63, 0x6c660072, 0x3474616f, 0xababab00,
    0x00030001, 0x00040001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x000000b2, 0x7263694d, 0x666f736f, 0x52282074, 0x4c482029, 0x53204c53,
    0x65646168, 0x6f432072, 0x6c69706d, 0x31207265, 0x00312e30, 0x4e475349, 0x00000008,
    0x00000000, 0x00000008, 0x4e47534f, 0x0000002c, 0x00000001, 0x00000008, 0x00000020,
    0x00000000, 0x00000000, 0x00000003, 0x00000000, 0x0000000f, 0x545f5653, 0x65677261,
    0xabab0074, 0x58454853, 0x00000054, 0x00000051, 0x00000015, 0x0100086a, 0x07000059,
    0x00308e46, 0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x03000065,
    0x001020f2, 0x00000000, 0x07000036, 0x001020f2, 0x00000000, 0x00308e46, 0x00000000,
    0x00000000, 0x00000000, 0x0100003e, 0x54415453, 0x00000094, 0x00000002, 0x00000000,
    0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x30535452, 0x00000030, 0x00000002, 0x00000001, 0x00000018, 0x00000000, 0x00000030,
    0x00000000, 0x00000002, 0x00000000, 0x00000024, 0x00000000, 0x00000000, 0x00000000,
};

static const DWORD shader_plain[] =
{
    0x43425844, 0x3b83623a, 0x13e1dccf, 0x32035c05, 0xf664fcc0, 0x00000001, 0x00000280,
    0x00000005, 0x00000034, 0x00000144, 0x00000154, 0x00000188, 0x000001e4, 0x46454452,
    0x00000108, 0x00000001, 0x0000006c, 0x00000001, 0x0000003c, 0xffff0501, 0x00000500,
    0x000000e0, 0x25441313, 0x0000003c, 0x00000018, 0x00000028, 0x00000028, 0x00000024,
    0x0000000c, 0x00000000, 0x00000064, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x75706e49, 0xabab0074,
    0x00000064, 0x00000001, 0x00000084, 0x00000010, 0x00000000, 0x00000000, 0x000000ac,
    0x00000000, 0x00000010, 0x00000002, 0x000000bc, 0x00000000, 0xffffffff, 0x00000000,
    0xffffffff, 0x00000000, 0x6f6c6f63, 0x6c660072, 0x3474616f, 0xababab00, 0x00030001,
    0x00040001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x000000b2, 0x7263694d, 0x666f736f, 0x52282074, 0x4c482029, 0x53204c53, 0x65646168,
    0x6f432072, 0x6c69706d, 0x31207265, 0x00312e30, 0x4e475349, 0x00000008, 0x00000000,
    0x00000008, 0x4e47534f, 0x0000002c, 0x00000001, 0x00000008, 0x00000020, 0x00000000,
    0x00000000, 0x00000003, 0x00000000, 0x0000000f, 0x545f5653, 0x65677261, 0xabab0074,
    0x58454853, 0x00000054, 0x00000051, 0x00000015, 0x0100086a, 0x07000059, 0x00308e46,
    0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x03000065, 0x001020f2,
    0x00000000, 0x07000036, 0x001020f2, 0x00000000, 0x00308e46, 0x00000000, 0x00000000,
    0x00000000, 0x0100003e, 0x54415453, 0x00000094, 0x00000002, 0x00000000, 0x00000000,
    0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
};

static const DWORD root_only[] =
{
    0x43425844, 0x6f01a202, 0xb6622d71, 0xb8391689, 0x7f3c29b0, 0x00000001, 0x00000058,
    0x00000001, 0x00000024, 0x30535452, 0x0000002c, 0x00000001, 0x00000001, 0x00000018,
    0x00000000, 0x0000002c, 0x00000000, 0x00000002, 0x00000000, 0x00000024, 0x00000000,
    0x00000000,
};
/* FXC_FIXTURES_END */

/* ------------------------------------------------------------------------ */
/* Byte helpers                                                             */

static uint32_t get_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put_u32(unsigned char *p, uint32_t v)
{
    p[0] = v & 0xff;
    p[1] = (v >> 8) & 0xff;
    p[2] = (v >> 16) & 0xff;
    p[3] = (v >> 24) & 0xff;
}

static uint32_t fnv1a(const void *data, size_t size)
{
    const unsigned char *p = data;
    uint32_t hash = UINT32_C(2166136261);
    size_t i;

    for (i = 0; i < size; ++i)
        hash = (hash ^ p[i]) * UINT32_C(16777619);
    return hash;
}

static void print_hex(const void *data, size_t size)
{
    const unsigned char *p = data;
    size_t i;

    for (i = 0; i < size; ++i)
        printf("%02x", (unsigned int)p[i]);
}

/* ------------------------------------------------------------------------ */
/* Container checksum: MD5 rounds over the bytes after the checksum field,  */
/* with the bit count placed at the start of the final block and a second   */
/* length word at its end. Written for this program; checked below against  */
/* the checksums Windows wrote into the fxc fixtures.                       */

static uint32_t md5_k[64];
static const unsigned char md5_r[64] =
{
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21,
};

static void md5_init_table(void)
{
    unsigned int i;

    for (i = 0; i < 64; ++i)
        md5_k[i] = (uint32_t)(fabs(sin((double)(i + 1))) * 4294967296.0);
}

static uint32_t rotl32(uint32_t v, unsigned int n)
{
    return (v << n) | (v >> (32 - n));
}

static void md5_block(uint32_t state[4], const unsigned char block[64])
{
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3], m[16], f, t;
    unsigned int i, g;

    for (i = 0; i < 16; ++i)
        m[i] = get_u32(block + 4 * i);
    for (i = 0; i < 64; ++i)
    {
        switch (i / 16)
        {
            case 0: f = (b & c) | (~b & d); g = i; break;
            case 1: f = (d & b) | (~d & c); g = (5 * i + 1) % 16; break;
            case 2: f = b ^ c ^ d; g = (3 * i + 5) % 16; break;
            default: f = c ^ (b | ~d); g = (7 * i) % 16; break;
        }
        t = d;
        d = c;
        c = b;
        b = b + rotl32(a + f + md5_k[i] + m[g], md5_r[i]);
        a = t;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

static void dxbc_checksum(const unsigned char *data, size_t size, uint32_t out[4])
{
    uint32_t state[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    const unsigned char *p = data + 20;
    size_t len = size - 20, done, rest;
    uint32_t bits = (uint32_t)(len * 8);
    unsigned char block[64];

    for (done = 0; len - done >= 64; done += 64)
        md5_block(state, p + done);
    rest = len - done;
    memset(block, 0, sizeof(block));
    if (rest >= 56)
    {
        memcpy(block, p + done, rest);
        block[rest] = 0x80;
        md5_block(state, block);
        memset(block, 0, sizeof(block));
        put_u32(block, bits);
    }
    else
    {
        put_u32(block, bits);
        memcpy(block + 4, p + done, rest);
        block[4 + rest] = 0x80;
    }
    put_u32(block + 60, (bits >> 2) | 1);
    md5_block(state, block);
    memcpy(out, state, sizeof(state));
}

static void set_checksum(unsigned char *data, size_t size)
{
    uint32_t sum[4];
    unsigned int i;

    dxbc_checksum(data, size, sum);
    for (i = 0; i < 4; ++i)
        put_u32(data + 4 + 4 * i, sum[i]);
}

/* "valid", "zero" or "other", judged over the first total_size bytes. */
static const char *checksum_state(const unsigned char *data, size_t size)
{
    uint32_t sum[4];
    unsigned int i;
    int zero = 1;

    if (size < 32)
        return "short";
    for (i = 0; i < 4; ++i)
        if (get_u32(data + 4 + 4 * i))
            zero = 0;
    dxbc_checksum(data, size, sum);
    for (i = 0; i < 4; ++i)
        if (get_u32(data + 4 + 4 * i) != sum[i])
            return zero ? "zero" : "other";
    return "valid";
}

/* ------------------------------------------------------------------------ */
/* Section list and container builder                                       */

#define MAX_SECTIONS 16

struct section
{
    uint32_t tag;
    uint32_t size;
    const unsigned char *data;
};

struct container
{
    unsigned char *data;
    size_t size;
};

static uint32_t tag_of(const char *s)
{
    return get_u32((const unsigned char *)s);
}

/* Lists the sections of a well-formed container; returns -1 otherwise. */
static int list_sections(const unsigned char *data, size_t size, struct section *out, unsigned int max)
{
    uint32_t count, i, offset;

    if (size < 32 || memcmp(data, "DXBC", 4))
        return -1;
    count = get_u32(data + 28);
    if (count > max || count > (size - 32) / 4)
        return -1;
    for (i = 0; i < count; ++i)
    {
        offset = get_u32(data + 32 + 4 * i);
        if (offset > size - 8 || get_u32(data + offset + 4) > size - offset - 8)
            return -1;
        out[i].tag = get_u32(data + offset);
        out[i].size = get_u32(data + offset + 4);
        out[i].data = data + offset + 8;
    }
    return (int)count;
}

static const struct section *find_section(const struct section *s, int count, const char *tag)
{
    int i;

    for (i = 0; i < count; ++i)
        if (s[i].tag == tag_of(tag))
            return &s[i];
    return NULL;
}

/* Lays the sections out like the fxc fixtures: header, offset table, then
 * each section (tag, size, payload) at a 4-byte aligned offset. The
 * checksum is valid unless the caller changes the result afterwards. */
static struct container build(const struct section *s, unsigned int count)
{
    struct container c;
    size_t size = 32 + 4 * count, pos;
    unsigned int i;

    for (i = 0; i < count; ++i)
        size += 8 + ((s[i].size + 3) & ~3u);
    c.data = calloc(1, size);
    c.size = size;
    if (!c.data)
    {
        printf("MEASURE case=%s error=out_of_memory\n", current_case);
        exit(3);
    }
    memcpy(c.data, "DXBC", 4);
    put_u32(c.data + 20, 1);
    put_u32(c.data + 24, (uint32_t)size);
    put_u32(c.data + 28, count);
    pos = 32 + 4 * count;
    for (i = 0; i < count; ++i)
    {
        put_u32(c.data + 32 + 4 * i, (uint32_t)pos);
        put_u32(c.data + pos, s[i].tag);
        put_u32(c.data + pos + 4, s[i].size);
        if (s[i].size)
            memcpy(c.data + pos + 8, s[i].data, s[i].size);
        pos += 8 + ((s[i].size + 3) & ~3u);
    }
    set_checksum(c.data, c.size);
    return c;
}

static struct container copy_of(const void *data, size_t size, size_t extra)
{
    struct container c;

    c.size = size + extra;
    c.data = calloc(1, c.size ? c.size : 1);
    if (!c.data)
    {
        printf("MEASURE case=%s error=out_of_memory\n", current_case);
        exit(3);
    }
    memcpy(c.data, data, size);
    return c;
}

/* ------------------------------------------------------------------------ */
/* Inputs at the end of an accessible region, followed by a no-access page  */

struct guarded
{
    void *base;
    unsigned char *data;
};

static struct guarded guard(const void *data, size_t size)
{
    SYSTEM_INFO info;
    struct guarded g = {NULL, NULL};
    size_t page, span;
    DWORD old;

    GetSystemInfo(&info);
    page = info.dwPageSize;
    span = (size + page - 1) / page * page;
    if (!span)
        span = page;
    g.base = VirtualAlloc(NULL, span + page, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!g.base || !VirtualProtect((unsigned char *)g.base + span, page, PAGE_NOACCESS, &old))
    {
        printf("MEASURE case=%s error=guard_alloc %lu\n", current_case, GetLastError());
        exit(3);
    }
    g.data = (unsigned char *)g.base + span - size;
    if (size)
        memcpy(g.data, data, size);
    return g;
}

static void unguard(struct guarded *g)
{
    VirtualFree(g->base, 0, MEM_RELEASE);
}

/* ------------------------------------------------------------------------ */
/* Reporting                                                                */

static void describe_container(const unsigned char *data, size_t size)
{
    struct section s[MAX_SECTIONS];
    int count, i;

    if (size < 32 || memcmp(data, "DXBC", 4))
    {
        printf(" dxbc=0");
        return;
    }
    printf(" dxbc=1 total=%lu count=%lu ck=%s", (unsigned long)get_u32(data + 24),
            (unsigned long)get_u32(data + 28), checksum_state(data, size));
    count = list_sections(data, size, s, MAX_SECTIONS);
    if (count < 0)
    {
        printf(" sections=unparsed");
        return;
    }
    printf(" sections=");
    for (i = 0; i < count; ++i)
        printf("%s%.4s:%lu:%08lx", i ? "," : "", (const char *)&s[i].tag, (unsigned long)s[i].size,
                (unsigned long)fnv1a(s[i].data, s[i].size));
    if (!count)
        printf("none");
}

/* Prints what came back in *out and returns the blob (or NULL). */
static ID3DBlob *report_out(ID3DBlob *out, const void *input, size_t input_size)
{
    const unsigned char *data;
    size_t size;

    if (out == SENTINEL)
    {
        printf(" out=unchanged\n");
        return NULL;
    }
    if (!out)
    {
        printf(" out=null\n");
        return NULL;
    }
    data = ID3D10Blob_GetBufferPointer(out);
    size = ID3D10Blob_GetBufferSize(out);
    printf(" out=blob size=%lu fnv1a=%08lx same_as_input=%d", (unsigned long)size, (unsigned long)fnv1a(data, size),
            input && size == input_size && !memcmp(data, input, size));
    describe_container(data, size);
    if (size <= 256)
    {
        printf(" hex=");
        print_hex(data, size);
    }
    printf("\n");
    return out;
}

static const char *part_name(D3D_BLOB_PART part)
{
    static char buf[16];

    switch (part)
    {
        case D3D_BLOB_INPUT_SIGNATURE_BLOB: return "input_sig";
        case D3D_BLOB_OUTPUT_SIGNATURE_BLOB: return "output_sig";
        case D3D_BLOB_INPUT_AND_OUTPUT_SIGNATURE_BLOB: return "io_sig";
        case D3D_BLOB_PATCH_CONSTANT_SIGNATURE_BLOB: return "pc_sig";
        case D3D_BLOB_ALL_SIGNATURE_BLOB: return "all_sig";
        case D3D_BLOB_DEBUG_INFO: return "debug_info";
        case D3D_BLOB_LEGACY_SHADER: return "legacy";
        case D3D_BLOB_XNA_PREPASS_SHADER: return "xna_prepass";
        case D3D_BLOB_XNA_SHADER: return "xna";
        case D3D_BLOB_PDB: return "pdb";
        case D3D_BLOB_PRIVATE_DATA: return "private";
        case D3D_BLOB_ROOT_SIGNATURE: return "root";
        case D3D_BLOB_DEBUG_NAME: return "debug_name";
        default:
            snprintf(buf, sizeof(buf), "0x%x", (unsigned int)part);
            return buf;
    }
}

/* One D3DGetBlobPart call on a guarded copy; returns the blob or NULL. */
static ID3DBlob *call_part_ex(const char *input_name, const void *data, size_t copy_size, size_t pass_size,
        D3D_BLOB_PART part, UINT flags, int null_data, int null_out)
{
    struct guarded g = guard(data, pass_size < copy_size ? pass_size : copy_size);
    ID3DBlob *out = SENTINEL, *ret;
    HRESULT hr;

    printf("MEASURE case=%s api=getpart input=%s size=%lu part=%s flags=0x%x%s%s", current_case, input_name,
            (unsigned long)pass_size, part_name(part), flags, null_data ? " data=null" : "", null_out ? " out_arg=null" : "");
    fflush(stdout);
    hr = get_blob_part(null_data ? NULL : g.data, pass_size, part, flags, null_out ? NULL : &out);
    printf(" hr=0x%08lx", (unsigned long)hr);
    if (null_out)
    {
        printf("\n");
        ret = NULL;
    }
    else
        ret = report_out(out, data, copy_size);
    unguard(&g);
    return ret;
}

static ID3DBlob *call_part(const char *input_name, const void *data, size_t size, D3D_BLOB_PART part, UINT flags)
{
    return call_part_ex(input_name, data, size, size, part, flags, 0, 0);
}

static ID3DBlob *call_strip_ex(const char *input_name, const void *data, size_t size, UINT flags, int null_out)
{
    struct guarded g = guard(data, size);
    ID3DBlob *out = SENTINEL, *ret;
    HRESULT hr;

    printf("MEASURE case=%s api=strip input=%s size=%lu flags=0x%x%s", current_case, input_name,
            (unsigned long)size, flags, null_out ? " out_arg=null" : "");
    fflush(stdout);
    hr = strip_shader(g.data, size, flags, null_out ? NULL : &out);
    printf(" hr=0x%08lx", (unsigned long)hr);
    if (null_out)
    {
        printf("\n");
        ret = NULL;
    }
    else
        ret = report_out(out, data, size);
    unguard(&g);
    return ret;
}

static void release(ID3DBlob *blob)
{
    if (blob)
        ID3D10Blob_Release(blob);
}

/* Root part of the given input, then a release. */
static void root_of(const char *name, const void *data, size_t size)
{
    release(call_part(name, data, size, D3D_BLOB_ROOT_SIGNATURE, 0));
}

static void root_of_container(const char *name, struct container c)
{
    root_of(name, c.data, c.size);
    free(c.data);
}

/* ------------------------------------------------------------------------ */
/* Fixture access                                                           */

struct fixture
{
    const char *name;
    const unsigned char *data;
    size_t size;
};

static struct fixture fxc_rts0, fxc_plain, fxc_root;
static struct section rts0_s[MAX_SECTIONS], plain_s[MAX_SECTIONS], root_s[MAX_SECTIONS];
static int rts0_n, plain_n, root_n;

static void load_fixtures(void)
{
    fxc_rts0.name = "fxc_rts0";
    fxc_rts0.data = (const unsigned char *)shader_rts0;
    fxc_rts0.size = sizeof(shader_rts0);
    fxc_plain.name = "fxc_plain";
    fxc_plain.data = (const unsigned char *)shader_plain;
    fxc_plain.size = sizeof(shader_plain);
    fxc_root.name = "fxc_root10";
    fxc_root.data = (const unsigned char *)root_only;
    fxc_root.size = sizeof(root_only);
    rts0_n = list_sections(fxc_rts0.data, fxc_rts0.size, rts0_s, MAX_SECTIONS);
    plain_n = list_sections(fxc_plain.data, fxc_plain.size, plain_s, MAX_SECTIONS);
    root_n = list_sections(fxc_root.data, fxc_root.size, root_s, MAX_SECTIONS);
    if (rts0_n != 6 || plain_n != 5 || root_n != 1)
    {
        printf("MEASURE case=%s error=fixture_layout %d %d %d\n", current_case, rts0_n, plain_n, root_n);
        exit(3);
    }
}

/* RTS0 payloads: version 1.1 (embedded by ps_5_1) and 1.0 (rootsig_1_0). */
static const struct section *rts0_v11(void)
{
    return find_section(rts0_s, rts0_n, "RTS0");
}

static const struct section *rts0_v10(void)
{
    return find_section(root_s, root_n, "RTS0");
}

/* The plain shader's sections plus extra ones at the end. */
static struct container plain_plus(const struct section *extra, unsigned int extra_count)
{
    struct section s[MAX_SECTIONS];
    unsigned int i;

    for (i = 0; i < (unsigned int)plain_n; ++i)
        s[i] = plain_s[i];
    for (i = 0; i < extra_count; ++i)
        s[plain_n + i] = extra[i];
    return build(s, plain_n + extra_count);
}

static struct section make_section(const char *tag, const void *data, uint32_t size)
{
    struct section s;

    s.tag = tag_of(tag);
    s.size = size;
    s.data = data;
    return s;
}

/* ------------------------------------------------------------------------ */
/* Cases                                                                    */

/* Harness self-checks: the container builder and checksum reproduce what
 * Windows wrote, and the guarded copies reproduce round 1. */
static void case_selfcheck(void)
{
    struct container c;
    const struct fixture *f[3] = {&fxc_rts0, &fxc_plain, &fxc_root};
    unsigned int i;

    for (i = 0; i < 3; ++i)
    {
        c = build(i == 0 ? rts0_s : i == 1 ? plain_s : root_s, i == 0 ? rts0_n : i == 1 ? plain_n : root_n);
        printf("MEASURE case=%s fixture=%s size=%lu fnv1a=%08lx ck=%s rebuilt_identical=%d\n", current_case,
                f[i]->name, (unsigned long)f[i]->size, (unsigned long)fnv1a(f[i]->data, f[i]->size),
                checksum_state(f[i]->data, f[i]->size), c.size == f[i]->size && !memcmp(c.data, f[i]->data, c.size));
        free(c.data);
    }
#ifdef HAVE_DXIL_FIXTURES
    printf("MEASURE case=%s fixture=dxil_rts0 size=%lu fnv1a=%08lx ck=%s\n", current_case,
            (unsigned long)sizeof(dxil_rts0), (unsigned long)fnv1a(dxil_rts0, sizeof(dxil_rts0)),
            checksum_state(dxil_rts0, sizeof(dxil_rts0)));
    printf("MEASURE case=%s fixture=dxil_plain size=%lu fnv1a=%08lx ck=%s\n", current_case,
            (unsigned long)sizeof(dxil_plain), (unsigned long)fnv1a(dxil_plain, sizeof(dxil_plain)),
            checksum_state(dxil_plain, sizeof(dxil_plain)));
    printf("MEASURE case=%s fixture=dxc_root11 size=%lu fnv1a=%08lx ck=%s\n", current_case,
            (unsigned long)sizeof(dxc_root11), (unsigned long)fnv1a(dxc_root11, sizeof(dxc_root11)),
            checksum_state(dxc_root11, sizeof(dxc_root11)));
#else
    printf("MEASURE case=%s dxil_fixtures=absent\n", current_case);
#endif
}

/* Round 1 anchors, now through guarded copies. */
static void case_anchor(void)
{
    root_of(fxc_rts0.name, fxc_rts0.data, fxc_rts0.size);
    root_of(fxc_plain.name, fxc_plain.data, fxc_plain.size);
    root_of(fxc_root.name, fxc_root.data, fxc_root.size);
}

/* Two RTS0 sections with different payloads, in both orders. */
static void case_two_rts0(void)
{
    struct section extra[2];

    extra[0] = *rts0_v11();
    extra[1] = *rts0_v10();
    root_of_container("plain+rts0v11+rts0v10", plain_plus(extra, 2));
    extra[0] = *rts0_v10();
    extra[1] = *rts0_v11();
    root_of_container("plain+rts0v10+rts0v11", plain_plus(extra, 2));
}

/* The same RTS0 twice: as two copies, and as two directory entries that
 * point at one section. */
static void case_dup_rts0(void)
{
    struct section extra[2], s[MAX_SECTIONS];
    struct container c;
    int i;

    extra[0] = *rts0_v11();
    extra[1] = *rts0_v11();
    root_of_container("plain+rts0v11x2", plain_plus(extra, 2));

    /* fxc_rts0 plus one directory entry that points at its RTS0 section:
     * build with an empty dummy section, then aim the dummy's entry at the
     * RTS0 section (the dummy's bytes stay, unreferenced). */
    for (i = 0; i < rts0_n; ++i)
        s[i] = rts0_s[i];
    s[rts0_n] = make_section("ZZZZ", "", 0);
    c = build(s, rts0_n + 1);
    for (i = 0; i < rts0_n; ++i)
        if (rts0_s[i].tag == tag_of("RTS0"))
            put_u32(c.data + 32 + 4 * rts0_n, get_u32(c.data + 32 + 4 * i));
    set_checksum(c.data, c.size);
    root_of_container("fxc_rts0+alias_entry", c);
}

/* RTS0 moved first, and every section in reverse order. */
static void case_order(void)
{
    struct section s[MAX_SECTIONS];
    int i, n = 0;

    s[n++] = *rts0_v11();
    for (i = 0; i < rts0_n; ++i)
        if (rts0_s[i].tag != tag_of("RTS0"))
            s[n++] = rts0_s[i];
    root_of_container("rts0_first", build(s, n));
    for (i = 0; i < rts0_n; ++i)
        s[i] = rts0_s[rts0_n - 1 - i];
    root_of_container("reversed", build(s, rts0_n));
}

/* RTS0 payloads that are not root signatures. */
static void case_payload(void)
{
    static const unsigned char garbage[4] = {0xff, 0xff, 0xff, 0xff};
    static const unsigned char odd[3] = {0x01, 0x00, 0x00};
    struct section extra[1];
    unsigned char v3[48];

    extra[0] = make_section("RTS0", "", 0);
    root_of_container("plain+rts0_empty", plain_plus(extra, 1));
    root_of_container("rts0_empty_only", build(extra, 1));
    extra[0] = make_section("RTS0", garbage, sizeof(garbage));
    root_of_container("plain+rts0_ffffffff", plain_plus(extra, 1));
    extra[0] = make_section("RTS0", odd, sizeof(odd));
    root_of_container("plain+rts0_3bytes", plain_plus(extra, 1));
    memcpy(v3, rts0_v11()->data, sizeof(v3));
    put_u32(v3, 3);
    extra[0] = make_section("RTS0", v3, sizeof(v3));
    root_of_container("plain+rts0_version3", plain_plus(extra, 1));
}

/* Root signature versions 1.0 and 1.1, embedded and standalone. */
static void case_versions(void)
{
    struct section extra[1];

    extra[0] = *rts0_v10();
    root_of_container("plain+rts0v10", plain_plus(extra, 1));
    extra[0] = *rts0_v11();
    root_of_container("rts0v11_only", build(extra, 1));
}

/* Containers without the section, and without any section. */
static void case_absent(void)
{
    root_of_container("no_sections", build(NULL, 0));
    root_of_container("plain_rebuilt", build(plain_s, plain_n));
}

/* Checksums: zero and one flipped bit, on a shader and a root signature. */
static void checksum_variants(const char *name, const unsigned char *data, size_t size)
{
    struct container c;
    char label[64];

    c = copy_of(data, size, 0);
    memset(c.data + 4, 0, 16);
    snprintf(label, sizeof(label), "%s.ck_zero", name);
    root_of_container(label, c);
    c = copy_of(data, size, 0);
    c.data[4] ^= 1;
    snprintf(label, sizeof(label), "%s.ck_flip", name);
    root_of_container(label, c);
}

static void case_checksum(void)
{
    struct section extra[2];
    struct container c;

    checksum_variants(fxc_rts0.name, fxc_rts0.data, fxc_rts0.size);
    checksum_variants(fxc_root.name, fxc_root.data, fxc_root.size);
    checksum_variants(fxc_plain.name, fxc_plain.data, fxc_plain.size);
    extra[0] = *rts0_v11();
    extra[1] = *rts0_v10();
    c = plain_plus(extra, 2);
    checksum_variants("plain+rts0v11+rts0v10", c.data, c.size);
    free(c.data);
    /* Payload changed after the checksum was computed. */
    c = copy_of(fxc_root.data, fxc_root.size, 0);
    c.data[fxc_root.size - 1] ^= 0x80;
    root_of_container("fxc_root10.payload_changed", c);
    /* Output signature control on a container whose checksum is zero. */
    c = copy_of(fxc_rts0.data, fxc_rts0.size, 0);
    memset(c.data + 4, 0, 16);
    release(call_part("fxc_rts0.ck_zero", c.data, c.size, D3D_BLOB_OUTPUT_SIGNATURE_BLOB, 0));
    free(c.data);
}

/* Header and size boundaries on the standalone root signature. */
static void case_bounds(void)
{
    const unsigned char *root = fxc_root.data;
    size_t size = fxc_root.size;
    struct container c;

    /* Caller passes more bytes than the container holds. */
    c = copy_of(root, size, 16);
    root_of_container("fxc_root10+16_zero_bytes", c);
    c = copy_of(root, size, 16);
    put_u32(c.data + 24, (uint32_t)c.size);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10+16.total_and_ck_updated", c);
    /* Caller passes fewer bytes. */
    release(call_part_ex(fxc_root.name, root, size - 1, size - 1, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 0));
    release(call_part_ex(fxc_root.name, root, size - 4, size - 4, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 0));
    release(call_part_ex(fxc_root.name, root, 36, 36, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 0));
    release(call_part_ex(fxc_root.name, root, 32, 32, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 0));
    /* Header fields, each with a recomputed checksum. */
    c = copy_of(root, size, 0);
    put_u32(c.data + 24, (uint32_t)size + 4);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.total_plus4", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 24, (uint32_t)size - 4);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.total_minus4", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 24, 0);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.total_zero", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 20, 2);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.version2", c);
    c = copy_of(root, size, 0);
    c.data[3] = 'D';
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.magic_DXBD", c);
    /* Section directory. */
    c = copy_of(root, size, 0);
    put_u32(c.data + 32, (uint32_t)size);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.offset_at_end", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 32, (uint32_t)size - 4);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.offset_last_dword", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 40, get_u32(c.data + 40) + 4);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.size_plus4", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 40, 0x7ffffff0);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.size_huge", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 40, get_u32(c.data + 40) - 4);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.size_minus4", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 32, 0);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.offset_zero", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 32, 34);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.offset_unaligned", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 28, 0);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.count_zero", c);
    c = copy_of(root, size, 0);
    put_u32(c.data + 28, 2);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.count_2", c);
}

/* Section counts that point the directory past the end of the input. */
static void case_count_huge(void)
{
    struct container c;

    c = copy_of(fxc_root.data, fxc_root.size, 0);
    put_u32(c.data + 28, 0x10000);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.count_0x10000", c);
}

static void case_count_max(void)
{
    struct container c;

    c = copy_of(fxc_root.data, fxc_root.size, 0);
    put_u32(c.data + 28, 0xffffffff);
    set_checksum(c.data, c.size);
    root_of_container("fxc_root10.count_ffffffff", c);
}

/* A directory whose entries all point at a one-byte section inside the
 * header (offset 16: tag = last checksum word, size = the version field,
 * 1), so each entry is acceptable on its own, and a count one larger than
 * the entries that fit: reading the last entry reads past the input. */
static void case_count_overrun(void)
{
    unsigned char data[48];
    unsigned int i;

    memset(data, 0, sizeof(data));
    memcpy(data, "DXBC", 4);
    put_u32(data + 20, 1);
    put_u32(data + 24, sizeof(data));
    put_u32(data + 28, 5);
    for (i = 0; i < 4; ++i)
        put_u32(data + 32 + 4 * i, 16);
    set_checksum(data, sizeof(data));
    root_of("directory_overrun", data, sizeof(data));
}

/* The same layout with a count that fits: four one-byte sections. */
static void case_count_fits(void)
{
    unsigned char data[48];
    unsigned int i;

    memset(data, 0, sizeof(data));
    memcpy(data, "DXBC", 4);
    put_u32(data + 20, 1);
    put_u32(data + 24, sizeof(data));
    put_u32(data + 28, 4);
    for (i = 0; i < 4; ++i)
        put_u32(data + 32 + 4 * i, 16);
    set_checksum(data, sizeof(data));
    root_of("directory_in_header", data, sizeof(data));
}

/* Argument checks and their order, for the root signature part. */
static void case_precedence(void)
{
    const unsigned char *rts0 = fxc_rts0.data;
    size_t size = fxc_rts0.size;
    struct container bad;

    bad = copy_of(rts0, size, 0);
    memset(bad.data + 4, 0, 16);
    release(call_part_ex(fxc_rts0.name, rts0, size, size, D3D_BLOB_ROOT_SIGNATURE, 0, 1, 0));
    release(call_part_ex(fxc_rts0.name, rts0, size, size, D3D_BLOB_ROOT_SIGNATURE, 1, 1, 0));
    release(call_part_ex(fxc_rts0.name, rts0, size, 0, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 0));
    release(call_part_ex(fxc_rts0.name, rts0, size, 31, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 0));
    release(call_part_ex(fxc_rts0.name, rts0, size, 31, D3D_BLOB_ROOT_SIGNATURE, 1, 0, 0));
    release(call_part(fxc_rts0.name, rts0, size, D3D_BLOB_ROOT_SIGNATURE, 2));
    release(call_part(fxc_rts0.name, rts0, size, D3D_BLOB_ROOT_SIGNATURE, 0x80000000u));
    release(call_part("fxc_rts0.ck_zero", bad.data, bad.size, D3D_BLOB_ROOT_SIGNATURE, 1));
    release(call_part(fxc_rts0.name, rts0, size, D3D_BLOB_DEBUG_NAME, 0));
    release(call_part(fxc_rts0.name, rts0, size, PART_INVALID_AFTER_DEBUG_NAME, 0));
    release(call_part("fxc_rts0.ck_zero", bad.data, bad.size, PART_INVALID_AFTER_DEBUG_NAME, 0));
    release(call_part(fxc_rts0.name, rts0, size, PART_INVALID_AFTER_DEBUG_NAME, 1));
    release(call_part(fxc_plain.name, fxc_plain.data, fxc_plain.size, PART_INVALID_AFTER_DEBUG_NAME, 0));
    free(bad.data);
}

/* A NULL output pointer may be written to; each runs in its own process. */
static void case_null_out_ok(void)
{
    call_part_ex(fxc_rts0.name, fxc_rts0.data, fxc_rts0.size, fxc_rts0.size, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 1);
}

static void case_null_out_missing(void)
{
    call_part_ex(fxc_plain.name, fxc_plain.data, fxc_plain.size, fxc_plain.size, D3D_BLOB_ROOT_SIGNATURE, 0, 0, 1);
}

static void case_null_out_flags(void)
{
    call_part_ex(fxc_rts0.name, fxc_rts0.data, fxc_rts0.size, fxc_rts0.size, D3D_BLOB_ROOT_SIGNATURE, 1, 0, 1);
}

/* The other parts on inputs with RTS0: what the patch must leave alone. */
static void parts_of(const char *name, const void *data, size_t size)
{
    static const D3D_BLOB_PART parts[] =
    {
        D3D_BLOB_INPUT_SIGNATURE_BLOB, D3D_BLOB_OUTPUT_SIGNATURE_BLOB, D3D_BLOB_INPUT_AND_OUTPUT_SIGNATURE_BLOB,
        D3D_BLOB_PATCH_CONSTANT_SIGNATURE_BLOB, D3D_BLOB_ALL_SIGNATURE_BLOB, D3D_BLOB_DEBUG_INFO,
        D3D_BLOB_LEGACY_SHADER, D3D_BLOB_XNA_PREPASS_SHADER, D3D_BLOB_XNA_SHADER, D3D_BLOB_PDB,
        D3D_BLOB_PRIVATE_DATA, D3D_BLOB_DEBUG_NAME,
    };
    unsigned int i;

    for (i = 0; i < sizeof(parts) / sizeof(*parts); ++i)
        release(call_part(name, data, size, parts[i], 0));
}

static void case_neighbours(void)
{
    struct section extra[2];
    struct container c;

    parts_of(fxc_rts0.name, fxc_rts0.data, fxc_rts0.size);
    parts_of(fxc_root.name, fxc_root.data, fxc_root.size);
    extra[0] = *rts0_v11();
    extra[1] = *rts0_v10();
    c = plain_plus(extra, 2);
    parts_of("plain+rts0v11+rts0v10", c.data, c.size);
    free(c.data);
}

/* D3DStripShader, then the root part of what it returned. */
static void strip_then_root(const char *name, const void *data, size_t size, UINT flags)
{
    ID3DBlob *out = call_strip_ex(name, data, size, flags, 0);
    char label[96];

    if (out)
    {
        snprintf(label, sizeof(label), "%s.stripped_0x%x", name, flags);
        root_of(label, ID3D10Blob_GetBufferPointer(out), ID3D10Blob_GetBufferSize(out));
        ID3D10Blob_Release(out);
    }
}

static void case_strip(void)
{
    static const UINT flags[] = {0, D3DCOMPILER_STRIP_ROOT_SIGNATURE, D3DCOMPILER_STRIP_REFLECTION_DATA,
            D3DCOMPILER_STRIP_DEBUG_INFO, D3DCOMPILER_STRIP_PRIVATE_DATA, 0x1f, 0xffffffff};
    unsigned int i;

    for (i = 0; i < sizeof(flags) / sizeof(*flags); ++i)
        strip_then_root(fxc_rts0.name, fxc_rts0.data, fxc_rts0.size, flags[i]);
}

static void case_strip_inputs(void)
{
    struct section extra[2];
    struct container c;

    strip_then_root(fxc_root.name, fxc_root.data, fxc_root.size, 0);
    strip_then_root(fxc_root.name, fxc_root.data, fxc_root.size, D3DCOMPILER_STRIP_ROOT_SIGNATURE);
    strip_then_root(fxc_plain.name, fxc_plain.data, fxc_plain.size, D3DCOMPILER_STRIP_ROOT_SIGNATURE);
    extra[0] = *rts0_v11();
    extra[1] = *rts0_v10();
    c = plain_plus(extra, 2);
    strip_then_root("plain+rts0v11+rts0v10", c.data, c.size, D3DCOMPILER_STRIP_ROOT_SIGNATURE);
    free(c.data);
    c = copy_of(fxc_rts0.data, fxc_rts0.size, 0);
    memset(c.data + 4, 0, 16);
    strip_then_root("fxc_rts0.ck_zero", c.data, c.size, D3DCOMPILER_STRIP_ROOT_SIGNATURE);
    free(c.data);
}

static void case_strip_null_out(void)
{
    call_strip_ex(fxc_rts0.name, fxc_rts0.data, fxc_rts0.size, D3DCOMPILER_STRIP_ROOT_SIGNATURE, 1);
}

#ifdef HAVE_DXIL_FIXTURES
static void case_dxil(void)
{
    struct container c;

    root_of("dxil_rts0", dxil_rts0, sizeof(dxil_rts0));
    root_of("dxil_plain", dxil_plain, sizeof(dxil_plain));
    root_of("dxc_root11", dxc_root11, sizeof(dxc_root11));
    /* The same containers with a computed checksum (or zeroed). */
    c = copy_of(dxil_rts0, sizeof(dxil_rts0), 0);
    set_checksum(c.data, c.size);
    root_of_container("dxil_rts0.ck_computed", c);
    c = copy_of(dxil_rts0, sizeof(dxil_rts0), 0);
    memset(c.data + 4, 0, 16);
    root_of_container("dxil_rts0.ck_zero", c);
    c = copy_of(dxc_root11, sizeof(dxc_root11), 0);
    set_checksum(c.data, c.size);
    root_of_container("dxc_root11.ck_computed", c);
    c = copy_of(dxc_root11, sizeof(dxc_root11), 0);
    memset(c.data + 4, 0, 16);
    root_of_container("dxc_root11.ck_zero", c);
}

static void case_dxil_parts(void)
{
    struct container c;

    c = copy_of(dxil_rts0, sizeof(dxil_rts0), 0);
    set_checksum(c.data, c.size);
    parts_of("dxil_rts0.ck_computed", c.data, c.size);
    free(c.data);
}

static void case_dxil_strip(void)
{
    struct container c;

    c = copy_of(dxil_rts0, sizeof(dxil_rts0), 0);
    set_checksum(c.data, c.size);
    strip_then_root("dxil_rts0.ck_computed", c.data, c.size, D3DCOMPILER_STRIP_ROOT_SIGNATURE);
    strip_then_root("dxil_rts0.ck_computed", c.data, c.size, 0);
    free(c.data);
}
#endif

/* Ownership: the blob is a copy, has its own reference count, and a
 * second extraction gives an equal, separate blob. */
static void case_lifetime(void)
{
    ID3DBlob *a, *b, *c;
    unsigned char *copy, saved[256];
    size_t size;
    ULONG ref;
    HRESULT hr;

    copy = malloc(fxc_rts0.size);
    if (!copy)
        return;
    memcpy(copy, fxc_rts0.data, fxc_rts0.size);
    a = NULL;
    hr = get_blob_part(copy, fxc_rts0.size, D3D_BLOB_ROOT_SIGNATURE, 0, &a);
    printf("MEASURE case=%s step=first hr=0x%08lx blob=%d\n", current_case, (unsigned long)hr, !!a);
    if (FAILED(hr) || !a)
    {
        free(copy);
        return;
    }
    size = ID3D10Blob_GetBufferSize(a);
    if (size > sizeof(saved))
        size = sizeof(saved);
    memcpy(saved, ID3D10Blob_GetBufferPointer(a), size);
    printf("MEASURE case=%s step=points_into_input=%d\n", current_case,
            (unsigned char *)ID3D10Blob_GetBufferPointer(a) >= copy
            && (unsigned char *)ID3D10Blob_GetBufferPointer(a) < copy + fxc_rts0.size);
    memset(copy, 0xcc, fxc_rts0.size);
    printf("MEASURE case=%s step=input_overwritten unchanged=%d\n", current_case,
            !memcmp(saved, ID3D10Blob_GetBufferPointer(a), size));
    free(copy);

    b = NULL;
    hr = get_blob_part(fxc_rts0.data, fxc_rts0.size, D3D_BLOB_ROOT_SIGNATURE, 0, &b);
    printf("MEASURE case=%s step=second hr=0x%08lx distinct=%d equal=%d\n", current_case, (unsigned long)hr,
            b && b != a && ID3D10Blob_GetBufferPointer(b) != ID3D10Blob_GetBufferPointer(a),
            b && ID3D10Blob_GetBufferSize(b) == ID3D10Blob_GetBufferSize(a)
            && !memcmp(ID3D10Blob_GetBufferPointer(b), saved, size));

    c = NULL;
    hr = get_blob_part(ID3D10Blob_GetBufferPointer(a), ID3D10Blob_GetBufferSize(a), D3D_BLOB_ROOT_SIGNATURE, 0, &c);
    printf("MEASURE case=%s step=extract_of_extract hr=0x%08lx same=%d\n", current_case, (unsigned long)hr,
            c && ID3D10Blob_GetBufferSize(c) == ID3D10Blob_GetBufferSize(a)
            && !memcmp(ID3D10Blob_GetBufferPointer(c), saved, size));

    ref = ID3D10Blob_AddRef(a);
    printf("MEASURE case=%s step=addref ref=%lu", current_case, ref);
    ref = ID3D10Blob_Release(a);
    printf(" release=%lu", ref);
    ref = ID3D10Blob_Release(a);
    printf(" final_release=%lu\n", ref);
    if (b)
        printf("MEASURE case=%s step=second_final_release ref=%lu\n", current_case, ID3D10Blob_Release(b));
    if (c)
        printf("MEASURE case=%s step=third_final_release ref=%lu\n", current_case, ID3D10Blob_Release(c));
}

struct test_case
{
    const char *id;
    void (*run)(void);
};

static const struct test_case cases[] =
{
    {"selfcheck", case_selfcheck},
    {"anchor", case_anchor},
    {"two_rts0", case_two_rts0},
    {"dup_rts0", case_dup_rts0},
    {"order", case_order},
    {"payload", case_payload},
    {"versions", case_versions},
    {"absent", case_absent},
    {"checksum", case_checksum},
    {"bounds", case_bounds},
    {"count_huge", case_count_huge},
    {"count_max", case_count_max},
    {"count_fits", case_count_fits},
    {"count_overrun", case_count_overrun},
    {"precedence", case_precedence},
    {"null_out_ok", case_null_out_ok},
    {"null_out_missing", case_null_out_missing},
    {"null_out_flags", case_null_out_flags},
    {"neighbours", case_neighbours},
    {"strip", case_strip},
    {"strip_inputs", case_strip_inputs},
    {"strip_null_out", case_strip_null_out},
#ifdef HAVE_DXIL_FIXTURES
    {"dxil", case_dxil},
    {"dxil_parts", case_dxil_parts},
    {"dxil_strip", case_dxil_strip},
#endif
    {"lifetime", case_lifetime},
};

/* ------------------------------------------------------------------------ */
/* Driver                                                                   */

static LONG WINAPI on_exception(EXCEPTION_POINTERS *info)
{
    printf("\nMEASURE case=%s exception=0x%08lx\n", current_case, (unsigned long)info->ExceptionRecord->ExceptionCode);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), info->ExceptionRecord->ExceptionCode);
    return EXCEPTION_EXECUTE_HANDLER;
}

static int load_compiler(void)
{
    HMODULE module = LoadLibraryExA("d3dcompiler_47.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);

    if (!module)
    {
        printf("MEASURE dll=d3dcompiler_47.dll load=failed error=%lu\n", GetLastError());
        return 0;
    }
    get_blob_part = (get_blob_part_fn)(void *)GetProcAddress(module, "D3DGetBlobPart");
    strip_shader = (strip_shader_fn)(void *)GetProcAddress(module, "D3DStripShader");
    if (!get_blob_part || !strip_shader)
    {
        printf("MEASURE dll=d3dcompiler_47.dll exports=missing\n");
        return 0;
    }
    return 1;
}

static int run_one(const char *id)
{
    unsigned int i;

    for (i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        if (strcmp(cases[i].id, id))
            continue;
        current_case = cases[i].id;
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        SetUnhandledExceptionFilter(on_exception);
        if (!load_compiler())
            return 2;
        md5_init_table();
        load_fixtures();
        cases[i].run();
        printf("MEASURE case=%s done\n", current_case);
        return 0;
    }
    printf("MEASURE case=%s unknown\n", id);
    return 2;
}

static int run_all(void)
{
    char path[MAX_PATH], command[MAX_PATH + 64];
    unsigned int i, abnormal = 0;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD code, wait;

    if (!GetModuleFileNameA(NULL, path, sizeof(path)))
        return 2;
    SetHandleInformation(out, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    for (i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        snprintf(command, sizeof(command), "\"%s\" --case %s", path, cases[i].id);
        memset(&si, 0, sizeof(si));
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = out;
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
        {
            printf("MEASURE case=%s child=not_started error=%lu\n", cases[i].id, GetLastError());
            ++abnormal;
            continue;
        }
        wait = WaitForSingleObject(pi.hProcess, 60000);
        if (wait != WAIT_OBJECT_0)
        {
            TerminateProcess(pi.hProcess, 0xdead);
            WaitForSingleObject(pi.hProcess, 5000);
            printf("MEASURE case=%s child=timeout\n", cases[i].id);
            ++abnormal;
        }
        else if (GetExitCodeProcess(pi.hProcess, &code))
        {
            printf("MEASURE case=%s child_exit=0x%08lx\n", cases[i].id, (unsigned long)code);
            if (code)
                ++abnormal;
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    printf("MEASURE summary cases=%u abnormal=%u\n", (unsigned int)(sizeof(cases) / sizeof(*cases)), abnormal);
    return 0;
}

int main(int argc, char **argv)
{
    unsigned int i;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc == 3 && !strcmp(argv[1], "--case"))
        return run_one(argv[2]);
    if (argc == 2 && !strcmp(argv[1], "--list"))
    {
        for (i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
            printf("%s\n", cases[i].id);
        return 0;
    }
    printf("MEASURE program=d3dcompiler-blob-part-root-signature-ext revision=2 pointer_bits=%u dxil=%d\n",
            (unsigned int)(8 * sizeof(void *)),
#ifdef HAVE_DXIL_FIXTURES
            1
#else
            0
#endif
            );
    return run_all();
}
