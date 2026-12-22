#version 450

#extension GL_KHR_vulkan_glsl : enable

#extension GL_EXT_scalar_block_layout : require

const vec2 kVertexPositions[3] = vec2[3] (
    vec2 (-1.f, -1.f),
    vec2 (3.f, -1.f),
    vec2 (-1.f, 3.f)
);

//layout (set = 1, binding = 3) uniform sampler2D uDepth;


layout( location = 0 ) out vec2 v2fUV;


void main()
{
    const vec2 xy = kVertexPositions[gl_VertexIndex];
    vec2 uv = xy * 0.5f + 0.5f;
    v2fUV = uv;

    gl_Position = vec4(xy, 0.5f, 1.f);
}
