/*
 * Measure D3DGetBlobPart on shaders compiled from the HLSL below.
 * Run on Windows 10 and retain only the MEASURE and FIXTURE text lines.
 */
#define COBJMACROS
#include <windows.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef HRESULT (WINAPI *compile_fn)(const void *, SIZE_T, const char *,
        const D3D_SHADER_MACRO *, ID3DInclude *, const char *, const char *,
        UINT, UINT, ID3DBlob **, ID3DBlob **);
typedef HRESULT (WINAPI *get_blob_part_fn)(const void *, SIZE_T, D3D_BLOB_PART, UINT, ID3DBlob **);

static const char hlsl[] =
    "#define ROOT_SIG \"CBV(b0)\"\n"
    "cbuffer Input : register(b0) { float4 color; };\n"
    "#ifdef EMBED_ROOT\n"
    "[RootSignature(ROOT_SIG)]\n"
    "#endif\n"
    "float4 main() : SV_Target { return color; }\n";
static const D3D_SHADER_MACRO embed_root[] = {{"EMBED_ROOT", "1"}, {NULL, NULL}};

struct fixture
{
    const char *name;
    ID3DBlob *blob;
};

static uint32_t read_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static const unsigned char *find_rts0(const unsigned char *data, size_t size, size_t *chunk_size)
{
    uint32_t count, i, offset, length;

    if (size < 32 || memcmp(data, "DXBC", 4))
        return NULL;
    count = read_u32(data + 28);
    if (count > (size - 32) / 4)
        return NULL;
    for (i = 0; i < count; ++i)
    {
        offset = read_u32(data + 32 + 4 * i);
        if (offset > size - 8 || memcmp(data + offset, "RTS0", 4))
            continue;
        length = read_u32(data + offset + 4);
        if (length <= size - offset - 8)
        {
            *chunk_size = length;
            return data + offset + 8;
        }
    }
    return NULL;
}

static void print_hex(const unsigned char *data, size_t size)
{
    size_t i;

    for (i = 0; i < size; ++i)
        printf("%02x", (unsigned int)data[i]);
}

static ID3DBlob *make_fixture(compile_fn compile, const char *name, const D3D_SHADER_MACRO *defines,
        const char *entry, const char *profile, int needs_rts0)
{
    ID3DBlob *blob = NULL, *diagnostics = NULL;
    const unsigned char *data;
    size_t size, rts0_size = 0, i;
    uint32_t hash = UINT32_C(2166136261);
    int has_rts0;
    HRESULT hr;

    hr = compile(hlsl, sizeof(hlsl) - 1, "measure.hlsl", defines, NULL, entry, profile, 0, 0, &blob, &diagnostics);
    printf("MEASURE compile=%s profile=%s hr=0x%08lx\n", name, profile, (unsigned long)hr);
    if (diagnostics)
    {
        if (FAILED(hr))
            printf("MEASURE compile=%s diagnostic=%.160s\n", name,
                    (const char *)ID3D10Blob_GetBufferPointer(diagnostics));
        ID3D10Blob_Release(diagnostics);
    }
    if (FAILED(hr) || !blob)
    {
        if (blob)
            ID3D10Blob_Release(blob);
        return NULL;
    }

    data = ID3D10Blob_GetBufferPointer(blob);
    size = ID3D10Blob_GetBufferSize(blob);
    has_rts0 = find_rts0(data, size, &rts0_size) != NULL;
    for (i = 0; i < size; ++i)
        hash = (hash ^ data[i]) * UINT32_C(16777619);
    printf("MEASURE fixture=%s size=%lu fnv1a=%08lx rts0=%d rts0_size=%lu\n",
            name, (unsigned long)size, (unsigned long)hash, has_rts0, (unsigned long)rts0_size);
    printf("FIXTURE %s hex=", name);
    print_hex(data, size);
    puts("");
    if (size < 32 || memcmp(data, "DXBC", 4) || has_rts0 != needs_rts0)
    {
        printf("MEASURE fixture=%s unexpected_chunk_layout\n", name);
        ID3D10Blob_Release(blob);
        return NULL;
    }
    return blob;
}

static void measure_part(const char *dll, get_blob_part_fn get_blob_part,
        const struct fixture *fixture, D3D_BLOB_PART part, const char *part_name, UINT flags)
{
    ID3DBlob *out = NULL;
    const unsigned char *input = ID3D10Blob_GetBufferPointer(fixture->blob);
    const unsigned char *data, *rts0;
    size_t input_size = ID3D10Blob_GetBufferSize(fixture->blob), size, rts0_size = 0;
    HRESULT hr;

    hr = get_blob_part(input, input_size, part, flags, &out);
    printf("MEASURE dll=%s fixture=%s part=%s flags=%u hr=0x%08lx",
            dll, fixture->name, part_name, flags, (unsigned long)hr);
    if (out)
    {
        data = ID3D10Blob_GetBufferPointer(out);
        size = ID3D10Blob_GetBufferSize(out);
        rts0 = find_rts0(input, input_size, &rts0_size);
        printf(" blob=present size=%lu dxbc=%d same_as_rts0=%d hex=", (unsigned long)size,
                size >= 4 && !memcmp(data, "DXBC", 4), rts0 && size == rts0_size && !memcmp(data, rts0, size));
        print_hex(data, size);
        ID3D10Blob_Release(out);
    }
    else
        printf(" blob=null");
    puts("");
}

static void measure_dll(HMODULE module, const char *name, const struct fixture *fixtures, size_t count)
{
    get_blob_part_fn get_blob_part;
    size_t i;

    get_blob_part = (get_blob_part_fn)(void *)GetProcAddress(module, "D3DGetBlobPart");
    if (!get_blob_part)
    {
        printf("MEASURE dll=%s D3DGetBlobPart=unavailable error=%lu\n", name, GetLastError());
        return;
    }
    for (i = 0; i < count; ++i)
    {
        if (!fixtures[i].blob)
            continue;
        measure_part(name, get_blob_part, &fixtures[i], D3D_BLOB_ROOT_SIGNATURE, "root_signature", 0);
        measure_part(name, get_blob_part, &fixtures[i], D3D_BLOB_ROOT_SIGNATURE, "root_signature", 1);
        if (i < 2)
            measure_part(name, get_blob_part, &fixtures[i], D3D_BLOB_OUTPUT_SIGNATURE_BLOB, "output_signature", 0);
    }
}

int main(void)
{
    struct fixture fixtures[] = {{"shader_rts0", NULL}, {"shader_plain", NULL}, {"root_only", NULL}};
    size_t count = sizeof(fixtures) / sizeof(*fixtures), i;
    HMODULE compiler47, compiler43;
    compile_fn compile;
    int incomplete = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("MEASURE program=d3dcompiler-blob-part-root-signature pointer_bits=%u\n", (unsigned int)(8 * sizeof(void *)));
    compiler47 = LoadLibraryExA("d3dcompiler_47.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!compiler47)
    {
        printf("MEASURE dll=d3dcompiler_47.dll load=failed error=%lu\n", GetLastError());
        return 1;
    }
    compile = (compile_fn)(void *)GetProcAddress(compiler47, "D3DCompile");
    if (!compile)
    {
        printf("MEASURE dll=d3dcompiler_47.dll D3DCompile=unavailable error=%lu\n", GetLastError());
        FreeLibrary(compiler47);
        return 1;
    }
    fixtures[0].blob = make_fixture(compile, fixtures[0].name, embed_root, "main", "ps_5_1", 1);
    fixtures[1].blob = make_fixture(compile, fixtures[1].name, NULL, "main", "ps_5_1", 0);
    fixtures[2].blob = make_fixture(compile, fixtures[2].name, NULL, "ROOT_SIG", "rootsig_1_0", 1);
    measure_dll(compiler47, "d3dcompiler_47.dll", fixtures, count);
    compiler43 = LoadLibraryExA("d3dcompiler_43.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (compiler43)
    {
        measure_dll(compiler43, "d3dcompiler_43.dll", fixtures, count);
        FreeLibrary(compiler43);
    }
    else
        printf("MEASURE dll=d3dcompiler_43.dll load=failed error=%lu\n", GetLastError());

    for (i = 0; i < count; ++i)
    {
        if (fixtures[i].blob)
            ID3D10Blob_Release(fixtures[i].blob);
        else
            incomplete = 1;
    }
    FreeLibrary(compiler47);
    return incomplete;
}
