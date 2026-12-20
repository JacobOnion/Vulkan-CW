#version 450

#extension GL_KHR_vulkan_glsl : enable

#extension GL_EXT_scalar_block_layout : require

const vec2 kVertexPositions[3] = vec2[3] (
    vec2 (-1.f, -1.f),
    vec2 (3.f, -1.f),
    vec2 (-1.f, 3.f)
);

layout( scalar, set = 0, binding = 0 ) uniform UScene
{
    mat4 camera;
    mat4 projection;
    mat4 projCam;
    vec3 camPos;
} uScene;

layout (set = 1, binding = 0) uniform sampler2D uDepth;


layout( location = 0 ) out vec3 v2fWorldPos;
layout( location = 1 ) out vec2 v2fUV;


void main()
{
    const vec2 xy = kVertexPositions[gl_VertexIndex];
    vec2 uv = xy * 0.5f + 0.5f;
    float d = texture(uDepth, uv).r;
    vec4 ndc = vec4(uv * 2.0 - 1.0, d, 1.0);

    vec4 worldPos = inverse(uScene.projCam) * ndc;
    v2fWorldPos = worldPos.xyz / worldPos.w;
    v2fUV = uv;

    gl_Position = vec4(xy, 0.5f, 1.f);
}
