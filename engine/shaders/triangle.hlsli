#pragma once

// vertex shader output = pixel shader input => one shared definition, locations always match
struct VertexOutput
{
    float4 position : SV_Position;
    float3 color : COLOR0;
};