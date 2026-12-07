#version 450

layout (set = 0, binding = 0) uniform sampler2D uScene;
layout (location = 0) in vec2 uv;


layout (location = 0) out vec4 oColor;


void main()
{
    oColor = texture(uScene, uv);
    //oColor = vec4(1.f, 0.f, 0.f, 1.f);
}
