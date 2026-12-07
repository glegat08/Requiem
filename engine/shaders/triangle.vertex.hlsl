#include "triangle.hlsli"

// clip space, y down: top, botton left, bottom right => counter clockwise on screen
static const float2 POSITIONS[3] =
{
    float2(0.0, -0.5),
    float2(-0.5, 0.5),
    float2(0.5, 0.5)
};

// linear colors => interpolated across the triangle, converted to srgb on write
static const  float3 COLORS[3] =
{
    float3(1.0, 0.0, 0.0),
    float3(0.0, 1.0, 0.0),
    float3(0.0, 0.0, 1.0)
};

// no vertex buffer => position picked from the vertex index
VertexOutput main(uint vertex_index : SV_VertexID)
{
    VertexOutput output;
    output.position = float4(POSITIONS[vertex_index], 0.0, 1.0);
    output.color = COLORS[vertex_index];

    return output;
}