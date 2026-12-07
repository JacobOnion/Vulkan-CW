#version 450

const vec2 kVertexPositions[3] = vec2[3] (
    vec2 (-1.f, -1.f),
    vec2 (3.f, -1.f),
    vec2 (-1.f, 3.f)
);

layout (location = 0) out vec2 uv;

void main()
{
    const vec2 xy = kVertexPositions[gl_VertexIndex];
    uv = xy * 0.5f + 0.5f;
    gl_Position = vec4(xy, 0.5f, 1.f);
}
