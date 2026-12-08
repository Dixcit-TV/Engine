#include "BaseShaderTypes.hlsl"

cbuffer cbPerObject : register(b0, space0)
{
    row_major float4x4 WorldViewProj;
    row_major float4x4 World;
}

VertexOut main(VertexIn Input)
{
    VertexOut output;
    output.Position = mul(float4(Input.Position, 1.f), WorldViewProj);
    output.WorldNormal = mul(float4(Input.Normal, 0.f), World).xyz;
    output.Color = Input.Color;
    
    return output;
}