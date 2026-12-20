#version 450

#extension GL_EXT_scalar_block_layout : require

#extension GL_KHR_vulkan_glsl : enable

layout (set = 0, binding = 0) uniform sampler2D uScene;

//layout (location = 0) in vec2 uv;
//layout (location = 1) in vec3 pos;

layout (push_constant) uniform mosiac { uint enabled; vec2 resolution; } uMosaic;


layout( set = 1, binding = 0 ) uniform sampler2D uAlbedo;

layout( set = 1, binding = 1 ) uniform sampler2D uNormal;

layout( set = 1, binding = 2 ) uniform sampler2D uMatProperties; // r = roughness, g = metalness



layout( location = 0 ) in vec3 v2fWorldPos;
layout( location = 1 ) in vec2 v2fUV;


layout (location = 0) out vec4 oColor;


void main()
{
    //oColor = vec4(texture(uAlbedo, v2fUV).rgb ,1.0);   
    oColor = vec4(1.f, 0.f, 0.f, 1.f);
}
