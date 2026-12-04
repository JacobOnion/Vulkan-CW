#version 450

layout( location = 0 ) in vec2 v2fTexCoord;

layout( location = 1 ) in vec3 v2fNormal;

layout( set = 1, binding = 0 ) uniform sampler2D uTexColor;

layout( set = 1, binding = 1 ) uniform sampler2D uRoughness;

layout( set = 1, binding = 2 ) uniform sampler2D uMetalness;

layout( location = 0 ) out vec4 oColor;

void main()
{
    vec4 color = vec4( texture( uTexColor, v2fTexCoord ).rgb, 1.f );
    oColor = color;
    //oColor = vec4(1.0, 0.0, 0.0, 1.0);
}