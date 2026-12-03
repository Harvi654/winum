// SPDX-License-Identifier: MIT
// Original shaders for the D3D12 instance transform test.

#define MATRIX (SOURCE != 4 && LAYOUT != 0)
#define ROW_MAJOR (LAYOUT == 1 || LAYOUT == 3 || LAYOUT == 5)
#define ROWS ((LAYOUT == 3 || LAYOUT == 4) ? 3 : 4)
#define COLS ((LAYOUT == 1 || LAYOUT == 2) ? 3 : 4)
#define MAJOR_COUNT (ROW_MAJOR ? ROWS : COLS)
#define STRIDE (MATRIX ? MAJOR_COUNT * 16 : 16)

#if MATRIX
#if ROW_MAJOR
typedef row_major matrix<float, ROWS, COLS> Transform;
#else
typedef column_major matrix<float, ROWS, COLS> Transform;
#endif
#else
typedef float4 Transform;
#endif

#if SOURCE == 1
struct Record
{
    Transform transform;
#if LAYOUT == 1 || LAYOUT == 4
    float4 padding;
#endif
};
StructuredBuffer<Record> transforms : register(t0);
#elif SOURCE == 2
ByteAddressBuffer transforms : register(t0);
#elif SOURCE == 4
Buffer<float4> transforms : register(t0);
#elif SOURCE == 3
cbuffer Transforms : register(b0)
{
    Transform transforms[51];
};
#endif

#if USE_BASE
cbuffer IndexConstants : register(b1)
{
    uint base;
};
#endif

#if SOURCE == 2 && MATRIX
Transform loadRawMatrix(uint index)
{
    Transform result;
    [unroll]
    for (uint row = 0; row < ROWS; ++row)
    {
        [unroll]
        for (uint column = 0; column < COLS; ++column)
        {
            uint element = ROW_MAJOR ? row * 4 + column : column * 4 + row;
            result[row][column] = asfloat(transforms.Load(index * STRIDE + element * 4));
        }
    }
    return result;
}
#endif

#if SOURCE == 5
float4 VSMain(float3 position : POSITION0, float3 normal : NORMAL0
#if LAYOUT == 0
        , float4 row0 : TEXCOORD12, float4 row1 : TEXCOORD13,
        float4 row2 : TEXCOORD14, float4 row3 : TEXCOORD15
#endif
        ) : SV_Position
{
    float4 transformed = float4(position + normal, 1);
#if LAYOUT == 0
    transformed = mul(transformed, float4x4(row0, row1, row2, row3));
#else
    transformed.xy += float2(16, 16);
#endif
    transformed.xy = transformed.xy * float2(2.0 / 256, -2.0 / 128) - transformed.w * float2(1, -1);
    return transformed;
}
#else
float4 VSMain(uint vertex : SV_VertexID, uint instance : SV_InstanceID) : SV_Position
{
    const float2 corners[3] = { float2(-5, -5), float2(5, -5), float2(0, 5) };
    float2 position = corners[vertex];
#if USE_BASE
    instance += base;
#endif

#if SOURCE == 0
    position += float2(16 + 32 * (instance % 8), 16 + 32 * (instance / 8));
#else
#if SOURCE == 1
    Transform transform = transforms[instance].transform;
#elif SOURCE == 2 && MATRIX
    Transform transform = loadRawMatrix(instance);
#elif SOURCE == 2
    Transform transform = asfloat(transforms.Load4(instance * STRIDE));
#else
    Transform transform = transforms[instance];
#endif

#if MATRIX && (LAYOUT == 1 || LAYOUT == 2 || LAYOUT == 5)
    position = mul(float4(position, 0, 1), transform).xy;
#elif LAYOUT == 3 || LAYOUT == 4
    position = mul(transform, float4(position, 0, 1)).xy;
#else
    position += transform.xy;
#endif
#endif
    return float4(position * float2(2.0 / 256, -2.0 / 128) + float2(-1, 1), 0.5, 1);
}

#endif

float4 PSMain() : SV_Target
{
    return float4(1, 1, 1, 1);
}
