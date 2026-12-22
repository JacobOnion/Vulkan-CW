#version 450


#extension GL_KHR_vulkan_glsl : enable

layout( location = 0 ) in vec2 v2fUV;


layout( set = 0, binding = 0 ) uniform sampler2D uDrawCount;

layout (location = 0) out vec4 oColor;


vec3 countToColor(float count)
{
    // 0 = nothing drawn, kept distinct from the ramp
    if (count < 0.5) return vec3(0.0);

    const vec3  darkGreen = vec3(0.0, 0.25, 0.0);   // 1 sample
    const vec3  white     = vec3(1.0);              // 50+ samples
    const float maxCount  = 50.0;

    float t = clamp((count - 1.0) / (maxCount - 1.0), 0.0, 1.0);
    return mix(darkGreen, white, t);
}


void main()
{
    // might work lowk
    oColor = vec4(countToColor(texture(uDrawCount, v2fUV).r), 1.f);
}
