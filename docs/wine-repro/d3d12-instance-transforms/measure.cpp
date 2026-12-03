// SPDX-License-Identifier: MIT
// Standalone D3D12 instance transform measurement. No window is required.
#ifdef __MINGW32__
// D3D12 COM struct returns use the Microsoft member-function ABI.
#define WIDL_EXPLICIT_AGGREGATE_RETURNS
#endif
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include "shaders.h"

using Microsoft::WRL::ComPtr;

constexpr unsigned width = 256, height = 128, instances = 26, slots = 32;
constexpr unsigned record_count = 51, shifted_first = 3, shifted_base = 25;
constexpr DXGI_FORMAT color = DXGI_FORMAT_R8G8B8A8_UNORM;

enum Source { control, structured, raw, constant, typed, input_layout };
struct Layout
{
    const char *name;
    unsigned rows, cols;
    bool row_major;

    unsigned stride() const { return (row_major ? rows : cols) * 16; }
};
constexpr Layout layouts[] = {
    {"offset", 1, 4, true}, {"4x3-row", 4, 3, true}, {"4x3-column", 4, 3, false},
    {"3x4-row", 3, 4, true}, {"3x4-column", 3, 4, false}, {"4x4-row", 4, 4, true},
};
constexpr const char *source_name[] = {"control", "structured", "raw", "cbv", "typed"};

struct Case
{
    Source source;
    unsigned layout;
    bool table, base;
    unsigned first;
    bool placed = false;

    DXGI_FORMAT format() const
    {
        return layout ? DXGI_FORMAT_R32G32B32_FLOAT : DXGI_FORMAT_R32G32B32A32_FLOAT;
    }

    unsigned stride() const
    {
        return source == typed ? (layout ? 12 : 16) : layouts[layout].stride();
    }

    bool has_transform_descriptor() const
    {
        return source != control && source != input_layout;
    }

    std::string name() const
    {
        if (source == control)
            return "control";
        if (source == input_layout)
            return layout ? "ia-slot1-unused" : "ia-slot1-matching";
        const char *name = source == typed ? (layout ? "rgb32" : "rgba32") : layouts[layout].name;
        return std::string(source_name[source]) + "-" + name +
               (table ? "-table" : "-root") + (base ? "-base25" : "-id") +
               (first ? "-first3" : "") + (placed ? "-placed" : "");
    }
};

static std::vector<Case> cases()
{
    std::vector<Case> list = {{control, 0, false, false, 0}};
    for (Source source : {structured, raw, constant})
        for (unsigned layout = (source == constant ? 1 : 0); layout < (source == constant ? 6u : 5u); ++layout)
            for (bool table : {false, true})
                for (bool base : {false, true})
                    list.push_back({source, layout, table, base, 0});
    for (unsigned layout : {2u, 3u})
        for (bool base : {false, true})
            list.push_back({structured, layout, true, base, shifted_first});
    for (unsigned format : {0u, 1u})
        for (bool base : {false, true})
            for (bool placed : {false, true})
                list.push_back({typed, format, true, base, 0, placed});
    for (bool base : {false, true})
    {
        for (bool table : {false, true})
        {
            list.push_back({structured, 3, table, base, 0, true});
            list.push_back({raw, 3, table, base, 0, true});
            list.push_back({constant, 5, table, base, 0, true});
        }
        list.push_back({structured, 3, true, base, shifted_first, true});
    }
    list.push_back({input_layout, 0, false, false, 0});
    list.push_back({input_layout, 1, false, false, 0});
    return list;
}

static void check(HRESULT hr, const char *operation)
{
    if (SUCCEEDED(hr))
        return;
    char message[128];
    std::snprintf(message, sizeof(message), "%s HRESULT=0x%08lx", operation,
                  static_cast<unsigned long>(static_cast<DWORD>(hr)));
    throw std::runtime_error(message);
}

static unsigned x(unsigned slot) { return 16 + 32 * (slot % 8); }
static unsigned y(unsigned slot) { return 16 + 32 * (slot / 8); }

static void fill_record(const Case &test, float *data, unsigned slot)
{
    const Layout &layout = layouts[test.layout];
    if (!test.layout || test.source == typed)
    {
        data[0] = static_cast<float>(x(slot));
        data[1] = static_cast<float>(y(slot));
        return;
    }

    // StructuredBuffer follows the compiler's packed matrix layout. Its
    // record tail padding (where needed) brings the record to 48 or 64 bytes.
    // CBV and raw variants put each major vector in a separate 16-byte lane.
    const unsigned minor = layout.row_major ? layout.cols : layout.rows;
    const unsigned major_stride = test.source == structured ? minor : 4;
    for (unsigned row = 0; row < layout.rows; ++row)
        for (unsigned col = 0; col < layout.cols; ++col)
        {
            float value = row == col ? 1.0f : 0.0f;
            if (layout.rows == 3 && col == 3 && row < 2)
                value = static_cast<float>(row == 0 ? x(slot) : y(slot));
            if (layout.rows == 4 && row == 3 && col < 2)
                value = static_cast<float>(col == 0 ? x(slot) : y(slot));
            const unsigned element = layout.row_major ? row * major_stride + col :
                                                                        col * major_stride + row;
            data[element] = value;
        }
}

static D3D12_RESOURCE_DESC buffer_desc(UINT64 size)
{
    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = size;
    desc.Height = desc.DepthOrArraySize = desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    return desc;
}

static ComPtr<ID3D12Resource> buffer(ID3D12Device *device, UINT64 size, D3D12_HEAP_TYPE type,
                                    D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = type;
    heap.CreationNodeMask = heap.VisibleNodeMask = 1;
    const auto desc = buffer_desc(size);
    ComPtr<ID3D12Resource> result;
    check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr,
                                         IID_PPV_ARGS(result.GetAddressOf())), "create buffer");
    return result;
}

static ComPtr<ID3D12Resource> placed_upload(ID3D12Device *device, UINT64 size,
                                           ComPtr<ID3D12Heap> &heap, UINT64 &offset)
{
    const auto resource = buffer_desc(size);
    const auto allocation = device->GetResourceAllocationInfo(0, 1, &resource);
    if (!allocation.Alignment || !allocation.SizeInBytes ||
        allocation.SizeInBytes == UINT64_MAX)
        throw std::runtime_error("invalid buffer allocation info");
    offset = allocation.Alignment;
    D3D12_HEAP_DESC desc = {};
    desc.SizeInBytes = offset + allocation.SizeInBytes;
    desc.Alignment = allocation.Alignment;
    desc.Properties.Type = D3D12_HEAP_TYPE_UPLOAD;
    desc.Properties.CreationNodeMask = desc.Properties.VisibleNodeMask = 1;
    desc.Flags = D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS;
    check(device->CreateHeap(&desc, IID_PPV_ARGS(heap.GetAddressOf())), "create upload heap");

    ComPtr<ID3D12Resource> result;
    check(device->CreatePlacedResource(heap.Get(), offset, &resource,
                                       D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                       IID_PPV_ARGS(result.GetAddressOf())), "create placed buffer");
    return result;
}

static ComPtr<ID3D12DescriptorHeap> descriptor_heap(ID3D12Device *device,
                                                    D3D12_DESCRIPTOR_HEAP_TYPE type, bool shader_visible)
{
    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.Type = type;
    desc.NumDescriptors = 1;
    desc.Flags = shader_visible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE :
                                  D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    ComPtr<ID3D12DescriptorHeap> result;
    check(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(result.GetAddressOf())), "create descriptor heap");
    return result;
}

static ComPtr<ID3D12RootSignature> root_signature(ID3D12Device *device, const Case &test)
{
    D3D12_ROOT_PARAMETER parameters[2] = {};
    D3D12_DESCRIPTOR_RANGE range = {};
    if (test.has_transform_descriptor())
    {
        parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
        if (test.table)
        {
            range.RangeType = test.source == constant ? D3D12_DESCRIPTOR_RANGE_TYPE_CBV :
                                                         D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
            range.NumDescriptors = 1;
            parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
            parameters[0].DescriptorTable = {1, &range};
        }
        else
        {
            parameters[0].ParameterType = test.source == constant ? D3D12_ROOT_PARAMETER_TYPE_CBV :
                                                                     D3D12_ROOT_PARAMETER_TYPE_SRV;
        }
    }
    parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    parameters[1].Constants.ShaderRegister = 1;
    parameters[1].Constants.Num32BitValues = 1;
    D3D12_ROOT_SIGNATURE_DESC desc = {};
    desc.NumParameters = test.has_transform_descriptor() ? (test.base ? 2 : 1) : 0;
    desc.pParameters = parameters;
    desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ComPtr<ID3DBlob> blob, errors;
    const HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1,
                                                  blob.GetAddressOf(), errors.GetAddressOf());
    if (FAILED(hr) && errors)
        std::fprintf(stderr, "%s\n", static_cast<const char *>(errors->GetBufferPointer()));
    check(hr, "serialize root signature");

    ComPtr<ID3D12RootSignature> result;
    check(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                     IID_PPV_ARGS(result.GetAddressOf())), "create root signature");
    return result;
}

static const D3D12_INPUT_ELEMENT_DESC measured_input_layout[] = {
    {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"TEXCOORD", 12, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
    {"TEXCOORD", 13, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
    {"TEXCOORD", 14, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
    {"TEXCOORD", 15, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
};

static ComPtr<ID3D12PipelineState> pipeline(ID3D12Device *device, ID3D12RootSignature *signature,
                                           const Case &test)
{
    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
    desc.pRootSignature = signature;
    desc.VS = vertex[test.source][test.layout][test.base];
    desc.PS = {pixel, sizeof(pixel)};
    if (test.source == input_layout)
        desc.InputLayout = {measured_input_layout, sizeof(measured_input_layout) / sizeof(*measured_input_layout)};
    auto &blend = desc.BlendState.RenderTarget[0];
    blend.SrcBlend = blend.SrcBlendAlpha = D3D12_BLEND_ONE;
    blend.DestBlend = blend.DestBlendAlpha = D3D12_BLEND_ZERO;
    blend.BlendOp = blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
    blend.LogicOp = D3D12_LOGIC_OP_NOOP;
    blend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    desc.RasterizerState.DepthClipEnable = TRUE;
    desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    auto &stencil = desc.DepthStencilState.FrontFace;
    stencil.StencilFailOp = stencil.StencilDepthFailOp = stencil.StencilPassOp = D3D12_STENCIL_OP_KEEP;
    stencil.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    desc.DepthStencilState.BackFace = stencil;
    desc.SampleMask = UINT_MAX;
    desc.SampleDesc.Count = 1;
    desc.NumRenderTargets = 1;
    desc.RTVFormats[0] = color;
    desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    ComPtr<ID3D12PipelineState> result;
    check(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(result.GetAddressOf())),
          "create graphics pipeline");
    return result;
}

static void bind_transforms(ID3D12Device *device, ID3D12GraphicsCommandList *list, const Case &test,
                            ID3D12Resource *data, ID3D12DescriptorHeap *heap, unsigned bytes)
{
    const UINT64 address = data->GetGPUVirtualAddress();
    if (test.table)
    {
        const auto handle = heap->GetCPUDescriptorHandleForHeapStart();
        if (test.source == constant)
        {
            D3D12_CONSTANT_BUFFER_VIEW_DESC view = {address, bytes};
            device->CreateConstantBufferView(&view, handle);
        }
        else
        {
            D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
            view.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
            view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            view.Buffer.FirstElement = test.first;
            view.Buffer.NumElements = record_count;
            if (test.source == raw)
            {
                view.Format = DXGI_FORMAT_R32_TYPELESS;
                view.Buffer.NumElements *= layouts[test.layout].stride() / sizeof(uint32_t);
                view.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
            }
            else if (test.source == typed)
                view.Format = test.format();
            else
                view.Buffer.StructureByteStride = test.stride();
            device->CreateShaderResourceView(data, &view, handle);
        }

        list->SetDescriptorHeaps(1, &heap);
        list->SetGraphicsRootDescriptorTable(0, heap->GetGPUDescriptorHandleForHeapStart());
    }
    else if (test.source == constant)
        list->SetGraphicsRootConstantBufferView(0, address);
    else
        list->SetGraphicsRootShaderResourceView(0, address);
    if (test.base)
        list->SetGraphicsRoot32BitConstant(1, shifted_base, 0);
}

static bool read_pixels(ID3D12Resource *readback, const D3D12_PLACED_SUBRESOURCE_FOOTPRINT &footprint,
                        UINT64 total, const std::string &name, UINT64 heap_offset, unsigned expected)
{
    D3D12_RANGE read = {0, static_cast<SIZE_T>(total)};
    void *mapped;
    check(readback->Map(0, &read, &mapped), "map pixels");
    const auto *pixels = static_cast<const unsigned char *>(mapped) + footprint.Offset;
    unsigned found = 0;
    uint32_t missing = 0, unexpected = 0;
    for (unsigned slot = 0; slot < slots; ++slot)
    {
        const unsigned char *p = pixels + y(slot) * footprint.Footprint.RowPitch + x(slot) * 4;
        const bool drawn = p[0] == 255 && p[1] == 255 && p[2] == 255 && p[3] == 255;
        const bool clear = p[0] == 0 && p[1] == 0 && p[2] == 0 && p[3] == 255;
        if (slot < expected && !drawn)
            missing |= uint32_t{1} << slot;
        if (slot >= expected && !clear)
            unexpected |= uint32_t{1} << slot;
        found += drawn;
    }
    D3D12_RANGE written = {};
    readback->Unmap(0, &written);
    const bool pass = !missing && !unexpected;
    std::printf("%s %s expected=%u observed=%u missing_mask=0x%08x unexpected_mask=0x%08x",
                pass ? "PASS" : "FAIL", name.c_str(), expected, found, missing, unexpected);
    if (heap_offset)
        std::printf(" heap_offset=%llu", static_cast<unsigned long long>(heap_offset));
    if (missing)
    {
        std::printf(" missing_slots=");
        const char *separator = "";
        for (unsigned slot = 0; slot < expected; ++slot)
            if (missing & (uint32_t{1} << slot))
            {
                std::printf("%s%u", separator, slot);
                separator = ",";
            }
    }
    std::puts("");
    return pass;
}

static bool measure(ID3D12Device *device, ID3D12CommandQueue *queue, ID3D12Fence *fence,
                    UINT64 fence_value, const Case &test)
{
    const auto signature = root_signature(device, test);
    const auto state = pipeline(device, signature.Get(), test);
    ComPtr<ID3D12CommandAllocator> allocator;
    check(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                         IID_PPV_ARGS(allocator.GetAddressOf())), "create allocator");
    ComPtr<ID3D12GraphicsCommandList> list;
    check(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), state.Get(),
                                    IID_PPV_ARGS(list.GetAddressOf())), "create command list");
    list->SetGraphicsRootSignature(signature.Get());

    auto index = buffer(device, 3 * sizeof(uint16_t), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
    const D3D12_RANGE no_read = {};
    void *mapped;
    check(index->Map(0, &no_read, &mapped), "map index buffer");
    const uint16_t indices[] = {0, 1, 2};
    std::memcpy(mapped, indices, sizeof(indices));
    index->Unmap(0, nullptr);
    const D3D12_INDEX_BUFFER_VIEW index_view = {index->GetGPUVirtualAddress(), sizeof(indices), DXGI_FORMAT_R16_UINT};
    list->IASetIndexBuffer(&index_view);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    ComPtr<ID3D12Resource> vertices, transforms;
    if (test.source == input_layout)
    {
        // Slot 0 has a 32-byte stride, including an unused TEXCOORD0.
        const float local[3][8] = {
            {-5, -5, 0.5f}, {5, -5, 0.5f}, {0, 5, 0.5f},
        };
        vertices = buffer(device, sizeof(local), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
        check(vertices->Map(0, &no_read, &mapped), "map vertex inputs");
        std::memcpy(mapped, local, sizeof(local));
        vertices->Unmap(0, nullptr);

        // Slot 1 has one 64-byte matrix per instance.
        float matrices[instances][16] = {};
        for (unsigned slot = 0; slot < instances; ++slot)
        {
            matrices[slot][0] = matrices[slot][5] = matrices[slot][10] = matrices[slot][15] = 1;
            matrices[slot][12] = static_cast<float>(x(slot));
            matrices[slot][13] = static_cast<float>(y(slot));
        }
        transforms = buffer(device, sizeof(matrices), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
        check(transforms->Map(0, &no_read, &mapped), "map instance inputs");
        std::memcpy(mapped, matrices, sizeof(matrices));
        transforms->Unmap(0, nullptr);

        const D3D12_VERTEX_BUFFER_VIEW views[] = {
            {vertices->GetGPUVirtualAddress(), sizeof(local), sizeof(local[0])},
            {transforms->GetGPUVirtualAddress(), sizeof(matrices), sizeof(matrices[0])},
        };
        list->IASetVertexBuffers(0, 2, views);
    }

    ComPtr<ID3D12Heap> upload_heap;
    UINT64 heap_offset = 0;
    ComPtr<ID3D12Resource> data;
    ComPtr<ID3D12DescriptorHeap> descriptors;
    if (test.has_transform_descriptor())
    {
        const unsigned stride = test.stride();
        const unsigned records = record_count + test.first;
        const unsigned bytes = (records * stride + 255) & ~255u;
        data = test.placed ? placed_upload(device, bytes, upload_heap, heap_offset) :
                             buffer(device, bytes, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
        check(data->Map(0, &no_read, &mapped), "map transform buffer");
        std::memset(mapped, 0, bytes);
        const unsigned start = test.first + (test.base ? shifted_base : 0);
        auto *values = static_cast<float *>(mapped);
        for (unsigned record = 0; record < records; ++record)
        {
            const unsigned slot = record >= start && record < start + instances ? record - start : slots - 1;
            fill_record(test, values + record * (stride / sizeof(float)), slot);
        }
        if (!test.placed)
            data->Unmap(0, nullptr);
        if (test.table)
            descriptors = descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, true);
        bind_transforms(device, list.Get(), test, data.Get(), descriptors.Get(), bytes);
    }

    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    heap.CreationNodeMask = heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC texture = {};
    texture.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    texture.Width = width;
    texture.Height = height;
    texture.DepthOrArraySize = texture.MipLevels = texture.SampleDesc.Count = 1;
    texture.Format = color;
    texture.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    const FLOAT clear[] = {0, 0, 0, 1};
    D3D12_CLEAR_VALUE clear_value = {};
    clear_value.Format = color;
    std::memcpy(clear_value.Color, clear, sizeof(clear));
    ComPtr<ID3D12Resource> target;
    check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &texture,
                                         D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value,
                                         IID_PPV_ARGS(target.GetAddressOf())), "create render target");
    const auto rtv = descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, false);
    const auto handle = rtv->GetCPUDescriptorHandleForHeapStart();
    device->CreateRenderTargetView(target.Get(), nullptr, handle);
    list->OMSetRenderTargets(1, &handle, FALSE, nullptr);
    list->ClearRenderTargetView(handle, clear, 0, nullptr);
    const D3D12_VIEWPORT viewport = {0, 0, width, height, 0, 1};
    const D3D12_RECT rect = {0, 0, width, height};
    list->RSSetViewports(1, &viewport);
    list->RSSetScissorRects(1, &rect);
    list->DrawIndexedInstanced(3, instances, 0, 0, 0);

    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition = {target.Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                           D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE};
    list->ResourceBarrier(1, &barrier);
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint;
    UINT64 total;
    device->GetCopyableFootprints(&texture, 0, 1, 0, &footprint, nullptr, nullptr, &total);
    auto readback = buffer(device, total, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION src = {}, dst = {};
    src.pResource = target.Get();
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dst.pResource = readback.Get();
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint = footprint;
    list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    check(list->Close(), "close command list");

    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!event)
        check(HRESULT_FROM_WIN32(GetLastError()), "create fence event");
    ID3D12CommandList *cmd = list.Get();
    queue->ExecuteCommandLists(1, &cmd);
    HRESULT hr = queue->Signal(fence, fence_value);
    if (SUCCEEDED(hr))
        hr = fence->SetEventOnCompletion(fence_value, event);
    const DWORD wait = SUCCEEDED(hr) ? WaitForSingleObject(event, 30000) : WAIT_FAILED;
    CloseHandle(event);
    check(hr, "signal or wait on fence");
    if (wait != WAIT_OBJECT_0)
    {
        std::fprintf(stderr, "ERROR %s: GPU fence wait failed or timed out (%lu)\n",
                     test.name().c_str(), static_cast<unsigned long>(wait));
        std::exit(2);
    }
    check(device->GetDeviceRemovedReason(), "device status after draw");
    if (test.placed)
        data->Unmap(0, nullptr);
    const unsigned expected = test.source == input_layout && test.layout ? 1 : instances;
    return read_pixels(readback.Get(), footprint, total, test.name(), heap_offset, expected);
}

static void print_module(const wchar_t *module, const char *label)
{
    wchar_t path[MAX_PATH];
    const HMODULE handle = GetModuleHandleW(module);
    const DWORD length = handle ? GetModuleFileNameW(handle, path, MAX_PATH) : 0;
    if (!length || length == MAX_PATH)
    {
        std::printf("%s=not-loaded\n", label);
        return;
    }
    const DWORD bytes = GetFileVersionInfoSizeW(path, nullptr);
    std::vector<unsigned char> data(bytes);
    void *info;
    UINT size;
    if (bytes && GetFileVersionInfoW(path, 0, bytes, data.data()) &&
        VerQueryValueW(data.data(), L"\\", &info, &size) && size >= sizeof(VS_FIXEDFILEINFO))
    {
        const auto *version = static_cast<const VS_FIXEDFILEINFO *>(info);
        std::printf("%s=%ls version=%u.%u.%u.%u\n", label, path,
                    HIWORD(version->dwFileVersionMS), LOWORD(version->dwFileVersionMS),
                    HIWORD(version->dwFileVersionLS), LOWORD(version->dwFileVersionLS));
    }
    else
        std::printf("%s=%ls version=unreported\n", label, path);
}

static unsigned shader_model(ID3D12Device *device)
{
    // Probe downwards because older runtimes reject newer enum values.
    for (unsigned model = 0x69; model >= 0x60; --model)
    {
        D3D12_FEATURE_DATA_SHADER_MODEL feature = {static_cast<D3D_SHADER_MODEL>(model)};
        if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &feature, sizeof(feature))))
            return feature.HighestShaderModel;
    }
    return 0;
}

static HRESULT select_device(IDXGIFactory4 *factory, bool warp, ComPtr<ID3D12Device> &device,
                             DXGI_ADAPTER_DESC1 &desc)
{
    if (warp)
    {
        ComPtr<IDXGIAdapter1> adapter;
        HRESULT hr = factory->EnumWarpAdapter(IID_PPV_ARGS(adapter.GetAddressOf()));
        if (SUCCEEDED(hr))
            hr = adapter->GetDesc1(&desc);
        if (SUCCEEDED(hr))
            hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(device.GetAddressOf()));
        return hr;
    }

    HRESULT hr = DXGI_ERROR_NOT_FOUND;
    for (UINT index = 0; ; ++index)
    {
        ComPtr<IDXGIAdapter1> adapter;
        const HRESULT enumerated = factory->EnumAdapters1(index, adapter.GetAddressOf());
        if (enumerated == DXGI_ERROR_NOT_FOUND)
            return hr;
        check(enumerated, "enumerate adapters");
        check(adapter->GetDesc1(&desc), "get adapter description");
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            continue;
        hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(device.ReleaseAndGetAddressOf()));
        if (SUCCEEDED(hr))
            return hr;
    }
}

static int run(bool warp, const std::vector<Case> &selected)
{
    const auto wine_version = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version");
    // FARPROC and this function pointer have the same representation on x64.
    using WineVersion = const char *(*)();
    WineVersion query_wine_version = nullptr;
    static_assert(sizeof(query_wine_version) == sizeof(wine_version));
    std::memcpy(&query_wine_version, &wine_version, sizeof(query_wine_version));
    if (query_wine_version)
        std::printf("runtime=Wine %s\n", query_wine_version());
    else
        std::puts("runtime=native-Windows");
    std::printf("requested_adapter=%s\n", warp ? "WARP" : "hardware");
    print_module(L"d3d12.dll", "d3d12");

    ComPtr<IDXGIFactory4> factory;
    check(CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf())), "create DXGI factory");
    ComPtr<ID3D12Device> device;
    DXGI_ADAPTER_DESC1 adapter = {};
    const HRESULT hr = select_device(factory.Get(), warp, device, adapter);
    if (adapter.Description[0])
        std::printf("adapter=%ls vendor=0x%04x device=0x%04x software=%u\n", adapter.Description,
                    adapter.VendorId, adapter.DeviceId, !!(adapter.Flags & DXGI_ADAPTER_FLAG_SOFTWARE));
    else
        std::puts("adapter=unavailable");
    if (FAILED(hr))
    {
        check((hr == DXGI_ERROR_NOT_FOUND || hr == DXGI_ERROR_UNSUPPORTED || hr == E_NOINTERFACE ||
               hr == DXGI_ERROR_SDK_COMPONENT_MISSING) ? S_OK : hr, "create D3D12 device");
        std::puts("shader_model_max=unavailable ResourceBindingTier=unavailable");
        for (const auto &test : selected)
            std::printf("SKIP %s reason=no D3D12 device HRESULT=0x%08lx\n", test.name().c_str(),
                        static_cast<unsigned long>(static_cast<DWORD>(hr)));
        std::printf("SUMMARY pass=0 fail=0 skip=%zu\n", selected.size());
        return 2;
    }

    print_module(L"d3d12core.dll", "d3d12core");
    const unsigned model = shader_model(device.Get());
    if (model)
        std::printf("shader_model_max=%u.%u\n", model >> 4, model & 15);
    else
        std::puts("shader_model_max=unreported");
    D3D12_FEATURE_DATA_D3D12_OPTIONS options = {};
    if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options))))
        std::printf("ResourceBindingTier=%u\n", static_cast<unsigned>(options.ResourceBindingTier));
    else
        std::puts("ResourceBindingTier=unreported");

    if (model < 0x60)
    {
        for (const auto &test : selected)
            std::printf("SKIP %s reason=Shader Model 6.0 unavailable\n", test.name().c_str());
        std::printf("SUMMARY pass=0 fail=0 skip=%zu\n", selected.size());
        return 2;
    }

    D3D12_COMMAND_QUEUE_DESC desc = {};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    ComPtr<ID3D12CommandQueue> queue;
    check(device->CreateCommandQueue(&desc, IID_PPV_ARGS(queue.GetAddressOf())), "create queue");
    ComPtr<ID3D12Fence> fence;
    check(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf())), "create fence");

    unsigned passes = 0, fails = 0, skips = 0;
    UINT64 fence_value = 0;
    for (const auto &test : selected)
    {
        try
        {
            if (test.source == typed)
            {
                D3D12_FEATURE_DATA_FORMAT_SUPPORT format = {
                    test.format(), D3D12_FORMAT_SUPPORT1_NONE, D3D12_FORMAT_SUPPORT2_NONE,
                };
                check(device->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &format, sizeof(format)),
                      "check typed SRV format");
                constexpr unsigned required = static_cast<unsigned>(D3D12_FORMAT_SUPPORT1_BUFFER) |
                                              static_cast<unsigned>(D3D12_FORMAT_SUPPORT1_SHADER_LOAD);
                if ((format.Support1 & required) != required)
                {
                    std::printf("SKIP %s reason=typed buffer shader load unsupported format=%u support=0x%x\n",
                                test.name().c_str(), static_cast<unsigned>(test.format()),
                                static_cast<unsigned>(format.Support1));
                    ++skips;
                    continue;
                }
            }
            if (measure(device.Get(), queue.Get(), fence.Get(), ++fence_value, test))
                ++passes;
            else
                ++fails;
        }
        catch (const std::exception &error)
        {
            std::printf("FAIL %s reason=%s\n", test.name().c_str(), error.what());
            ++fails;
            check(device->GetDeviceRemovedReason(), "device status after failure");
        }
    }
    std::printf("SUMMARY pass=%u fail=%u skip=%u\n", passes, fails, skips);
    return fails ? 1 : (passes ? 0 : 2);
}

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const auto all = cases();
    if (argc == 2 && !std::strcmp(argv[1], "--list"))
    {
        for (const auto &test : all)
            std::puts(test.name().c_str());
        return 0;
    }

    if ((argc == 4 || argc == 5) && !std::strcmp(argv[1], "--adapter") &&
            (!std::strcmp(argv[2], "warp") || !std::strcmp(argv[2], "hardware")))
    {
        std::vector<Case> selected;
        if (argc == 4 && !std::strcmp(argv[3], "--all"))
            selected = all;
        if (argc == 5 && !std::strcmp(argv[3], "--case"))
            for (const auto &test : all)
                if (test.name() == argv[4])
                    selected.push_back(test);
        if (!selected.empty())
        {
            try
            {
                return run(!std::strcmp(argv[2], "warp"), selected);
            }
            catch (const std::exception &error)
            {
                std::fprintf(stderr, "ERROR %s\n", error.what());
                return 2;
            }
        }
    }
    std::fprintf(stderr, "usage: %s --list | --adapter warp|hardware --all|--case NAME\n", argv[0]);
    return 2;
}
