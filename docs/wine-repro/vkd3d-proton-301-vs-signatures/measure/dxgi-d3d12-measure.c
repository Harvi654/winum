/*
 * MEASURE: what DXGI and Direct3D 12 report about each adapter.
 * Written for Inventor #59 (winum docs/wine-repro/vkd3d-proton-301-vs-signatures):
 * Inventor's DirectX 12 renderer merges identical parts into one draw on
 * Windows but uses instancing under Wine; this prints the inputs such a
 * choice can depend on, as key=value lines, so the Windows and Wine
 * outputs can be compared with diff.
 *
 * Original code, AI-assisted (Claude); LGPL-2.1-or-later.
 * Build: x86_64-w64-mingw32-gcc -O1 -o dxgi-d3d12-measure.exe dxgi-d3d12-measure.c -ldxgi -ld3d12 -lole32
 */
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <initguid.h>
#include <stdio.h>
#include <dxgi1_6.h>
#include <d3d12.h>

DEFINE_GUID(measure_IID_IDXCoreAdapter, 0xf0db4c7f, 0xfe5a, 0x42a2, 0xbd, 0x62, 0xf2, 0xa6, 0xcf, 0x6f, 0xc8, 0x3e);

static void print_wide(const char *key, const WCHAR *s)
{
    char buf[512];
    WideCharToMultiByte(CP_UTF8, 0, s, -1, buf, sizeof(buf), NULL, NULL);
    printf("%s=%s\n", key, buf);
}

static void print_words(const char *prefix, const char *name, HRESULT hr, const void *data, size_t size)
{
    const unsigned int *w = data;
    size_t i;
    printf("%s.%s.hr=0x%08lx", prefix, name, (unsigned long)hr);
    if (SUCCEEDED(hr))
    {
        printf(" words=");
        for (i = 0; i < size / 4; i++) printf("%s%08x", i ? " " : "", w[i]);
    }
    printf("\n");
}

#define FEATURE(dev, prefix, f, type, init) do { \
        type d_; HRESULT hr_; memset(&d_, 0, sizeof(d_)); init; \
        hr_ = ID3D12Device_CheckFeatureSupport(dev, f, &d_, sizeof(d_)); \
        print_words(prefix, #f, hr_, &d_, sizeof(d_)); } while (0)

#define DEVICE_QI(dev, prefix, iid) do { \
        IUnknown *u_ = NULL; HRESULT hr_ = ID3D12Device_QueryInterface(dev, &iid, (void **)&u_); \
        printf("%s.qi.%s=0x%08lx\n", prefix, #iid, (unsigned long)hr_); \
        if (u_) IUnknown_Release(u_); } while (0)

static void measure_device(IDXGIAdapter1 *adapter, const char *prefix)
{
    ID3D12Device *dev = NULL;
    char p[64];
    HRESULT hr = D3D12CreateDevice((IUnknown *)adapter, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&dev);
    printf("%s.d3d12.create=0x%08lx\n", prefix, (unsigned long)hr);
    if (FAILED(hr)) return;
    snprintf(p, sizeof(p), "%s.d3d12", prefix);
    printf("%s.nodes=%u\n", p, ID3D12Device_GetNodeCount(dev));

    {
        D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_11_1,
                D3D_FEATURE_LEVEL_12_0, D3D_FEATURE_LEVEL_12_1, (D3D_FEATURE_LEVEL)0xc200 /* 12_2 */};
        D3D12_FEATURE_DATA_FEATURE_LEVELS fl = {5, levels, 0};
        hr = ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_FEATURE_LEVELS, &fl, sizeof(fl));
        printf("%s.D3D12_FEATURE_FEATURE_LEVELS.hr=0x%08lx max=0x%x\n", p, (unsigned long)hr, fl.MaxSupportedFeatureLevel);
    }
    FEATURE(dev, p, D3D12_FEATURE_SHADER_MODEL, D3D12_FEATURE_DATA_SHADER_MODEL, d_.HighestShaderModel = (D3D_SHADER_MODEL)0x60);
    FEATURE(dev, p, D3D12_FEATURE_D3D12_OPTIONS, D3D12_FEATURE_DATA_D3D12_OPTIONS, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_D3D12_OPTIONS1, D3D12_FEATURE_DATA_D3D12_OPTIONS1, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_D3D12_OPTIONS2, D3D12_FEATURE_DATA_D3D12_OPTIONS2, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_D3D12_OPTIONS3, D3D12_FEATURE_DATA_D3D12_OPTIONS3, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_D3D12_OPTIONS4, D3D12_FEATURE_DATA_D3D12_OPTIONS4, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_D3D12_OPTIONS5, D3D12_FEATURE_DATA_D3D12_OPTIONS5, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_ARCHITECTURE, D3D12_FEATURE_DATA_ARCHITECTURE, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_ARCHITECTURE1, D3D12_FEATURE_DATA_ARCHITECTURE1, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_GPU_VIRTUAL_ADDRESS_SUPPORT, D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT, (void)0);
    FEATURE(dev, p, D3D12_FEATURE_ROOT_SIGNATURE, D3D12_FEATURE_DATA_ROOT_SIGNATURE, d_.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_1);

    /* The format queries Inventor made in the VS signature run, in its order */
    {
        static const unsigned int formats[] = {0x29, 0x10, 0x02, 0x36, 0x22, 0x0a, 0x41, 0x1c, 0x1d,
                0x57, 0x23, 0x18, 0x58, 0x00, 0x0b, 0x2d};
        static const unsigned int msaa[] = {0x1c, 0x18, 0x2d};
        unsigned int j;
        for (j = 0; j < sizeof(formats) / sizeof(formats[0]); j++)
        {
            D3D12_FEATURE_DATA_FORMAT_SUPPORT fs;
            memset(&fs, 0, sizeof(fs));
            fs.Format = formats[j];
            hr = ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_FORMAT_SUPPORT, &fs, sizeof(fs));
            printf("%s.FORMAT_SUPPORT.0x%02x.hr=0x%08lx support1=0x%08x support2=0x%08x\n", p, formats[j],
                    (unsigned long)hr, fs.Support1, fs.Support2);
        }
        for (j = 0; j < sizeof(msaa) / sizeof(msaa[0]); j++)
        {
            D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS ql;
            memset(&ql, 0, sizeof(ql));
            ql.Format = msaa[j];
            ql.SampleCount = 1;
            hr = ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &ql, sizeof(ql));
            printf("%s.MULTISAMPLE_QUALITY_LEVELS.0x%02x.1.hr=0x%08lx flags=0x%x levels=%u\n", p, msaa[j],
                    (unsigned long)hr, ql.Flags, ql.NumQualityLevels);
        }
        {
            D3D12_FEATURE_DATA_FORMAT_INFO fi;
            memset(&fi, 0, sizeof(fi));
            fi.Format = 0x2c;
            hr = ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_FORMAT_INFO, &fi, sizeof(fi));
            printf("%s.FORMAT_INFO.0x2c.hr=0x%08lx planes=%u\n", p, (unsigned long)hr, fi.PlaneCount);
        }
    }

    DEVICE_QI(dev, p, IID_ID3D12Device1);
    DEVICE_QI(dev, p, IID_ID3D12Device2);
    DEVICE_QI(dev, p, IID_ID3D12Device3);
    DEVICE_QI(dev, p, IID_ID3D12Device4);
    DEVICE_QI(dev, p, IID_ID3D12Device5);
    ID3D12Device_Release(dev);
}

int main(void)
{
    IDXGIFactory1 *factory;
    IDXGIAdapter1 *adapter;
    UINT i;
    HRESULT hr = CreateDXGIFactory1(&IID_IDXGIFactory1, (void **)&factory);

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("factory.create=0x%08lx\n", (unsigned long)hr);
    if (FAILED(hr)) return 1;

    for (i = 0; IDXGIFactory1_EnumAdapters1(factory, i, &adapter) == S_OK; i++)
    {
        DXGI_ADAPTER_DESC1 d;
        IDXGIAdapter3 *a3;
        IDXGIAdapter4 *a4;
        IUnknown *u = NULL;
        LARGE_INTEGER umd;
        char p[32];

        snprintf(p, sizeof(p), "adapter%u", i);
        hr = IDXGIAdapter1_GetDesc1(adapter, &d);
        printf("%s.desc1.hr=0x%08lx\n", p, (unsigned long)hr);
        print_wide("description", d.Description);
        printf("%s.vendor=0x%04x device=0x%04x subsys=0x%08x revision=0x%x flags=0x%x\n", p,
                d.VendorId, d.DeviceId, d.SubSysId, d.Revision, d.Flags);
        printf("%s.dedicated_video=%llu dedicated_system=%llu shared_system=%llu\n", p,
                (unsigned long long)d.DedicatedVideoMemory, (unsigned long long)d.DedicatedSystemMemory,
                (unsigned long long)d.SharedSystemMemory);

        hr = IDXGIAdapter1_CheckInterfaceSupport(adapter, &IID_IDXGIDevice, &umd);
        printf("%s.umd_version.hr=0x%08lx", p, (unsigned long)hr);
        if (SUCCEEDED(hr))
            printf(" version=%u.%u.%u.%u", HIWORD(umd.HighPart), LOWORD(umd.HighPart), HIWORD(umd.LowPart), LOWORD(umd.LowPart));
        printf("\n");

        hr = IDXGIAdapter1_QueryInterface(adapter, &measure_IID_IDXCoreAdapter, (void **)&u);
        printf("%s.qi.IDXCoreAdapter=0x%08lx\n", p, (unsigned long)hr);
        if (u) IUnknown_Release(u);

        if (SUCCEEDED(IDXGIAdapter1_QueryInterface(adapter, &IID_IDXGIAdapter3, (void **)&a3)))
        {
            DXGI_QUERY_VIDEO_MEMORY_INFO m;
            int g;
            for (g = 0; g < 2; g++)
            {
                memset(&m, 0, sizeof(m));
                hr = IDXGIAdapter3_QueryVideoMemoryInfo(a3, 0, g ? DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL
                        : DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &m);
                printf("%s.memory.%s.hr=0x%08lx budget=%llu usage=%llu available_reservation=%llu reservation=%llu\n",
                        p, g ? "non_local" : "local", (unsigned long)hr, (unsigned long long)m.Budget,
                        (unsigned long long)m.CurrentUsage, (unsigned long long)m.AvailableForReservation,
                        (unsigned long long)m.CurrentReservation);
            }
            IDXGIAdapter3_Release(a3);
        }
        else printf("%s.qi.IDXGIAdapter3=failed\n", p);

        if (SUCCEEDED(IDXGIAdapter1_QueryInterface(adapter, &IID_IDXGIAdapter4, (void **)&a4)))
        {
            DXGI_ADAPTER_DESC3 d3;
            hr = IDXGIAdapter4_GetDesc3(a4, &d3);
            printf("%s.desc3.hr=0x%08lx flags=0x%x graphics_preemption=%u compute_preemption=%u\n", p,
                    (unsigned long)hr, d3.Flags, d3.GraphicsPreemptionGranularity, d3.ComputePreemptionGranularity);
            IDXGIAdapter4_Release(a4);
        }
        else printf("%s.qi.IDXGIAdapter4=failed\n", p);

        measure_device(adapter, p);
        IDXGIAdapter1_Release(adapter);
    }
    printf("adapters=%u\n", i);
    IDXGIFactory1_Release(factory);
    return 0;
}
