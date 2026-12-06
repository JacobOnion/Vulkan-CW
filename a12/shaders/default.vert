#version 450

#extension GL_EXT_scalar_block_layout : require

layout( location = 0 ) in vec3 iPosition;
layout( location = 1) in vec3 iNormal;
layout( location = 2 ) in vec2 iTexCoord;

layout( scalar, set = 0, binding = 0 ) uniform UScene
{
    mat4 camera;
    mat4 projection;
    mat4 projCam;
    vec3 camPos;
} uScene;

layout (location = 0) out vec3 v2fWorldPos;
layout( location = 1 ) out vec2 v2fTexCoord;
layout( location = 2 ) out vec3 v2fNormal;

void main()
{
    v2fWorldPos = iPosition;
    v2fTexCoord = iTexCoord;
    v2fNormal = iNormal;

    gl_Position = uScene.projCam * vec4( iPosition, 1.f );
}