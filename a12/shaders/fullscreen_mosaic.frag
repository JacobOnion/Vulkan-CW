#version 450

layout (set = 0, binding = 0) uniform sampler2D uScene;

layout (location = 0) in vec2 uv;
layout (location = 1) in vec3 pos;

layout (push_constant) uniform mosiac { uint enabled; vec2 resolution; } uMosaic;

//layout (push_constant) uniform res { vec2 resolution; } uRes;

layout (location = 0) out vec4 oColor;


void main()
{
    if (uMosaic.enabled == 1)
    {
        vec2 pixelCoord = vec2(gl_FragCoord.x - mod(gl_FragCoord.x, 5.0), gl_FragCoord.y - mod(gl_FragCoord.y, 3.0));
        vec2 linUV = pixelCoord / uMosaic.resolution;
        oColor = texture(uScene, linUV);
    }
    else
        oColor = texture(uScene, uv);
    //oColor = vec4(1.f, 0.f, 0.f, 1.f);
}
