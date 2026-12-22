#version 450

layout( location = 0 ) in vec3 v2fWorldPos;

layout( location = 1 ) in vec2 v2fTexCoord;

layout( location = 2 ) in vec3 v2fNormal;

layout( set = 1, binding = 0 ) uniform sampler2D uTexColor;

layout( set = 1, binding = 1 ) uniform sampler2D uRoughness;

layout( set = 1, binding = 2 ) uniform sampler2D uMetalness;

layout (push_constant) uniform DebugView { uint mode; } uDebugView;

layout( location = 0 ) out vec4 oColor;


const vec3 kMipColors[8] = vec3[8](
    vec3(1.0, 0.0, 0.0),   // 0 red
    vec3(1.0, 0.5, 0.0),   // 1 orange
    vec3(1.0, 1.0, 0.0),   // 2 yellow
    vec3(0.0, 1.0, 0.0),   // 3 green
    vec3(0.0, 1.0, 1.0),   // 4 cyan
    vec3(0.0, 0.0, 1.0),   // 5 blue
    vec3(0.6, 0.0, 1.0),   // 6 purple
    vec3(1.0, 1.0, 1.0)    // 7 white
);

const vec3 darkGreen = vec3(0.0, 0.25, 0.0);
const vec3 white = vec3(1.0, 1.0, 1.0);

const float depthScale = 500.0;

void main()
{
    vec3 color = texture( uTexColor, v2fTexCoord ).rgb;
    switch (uDebugView.mode) {
        case 1: // mipmap levels
            vec2 lod = textureQueryLod(uTexColor, v2fTexCoord);
            int maxId = 7;
            int low = clamp(int(floor(lod.x)), 0, maxId);
            int high = clamp(low + 1, 0, maxId);
            color = kMipColors[low]; break;
            break;
        case 2: // linearized depth
            float depth = (0.1 * 100.0) / (100.0 - gl_FragCoord.z * (100.0 - 0.1));
            float d01 = (depth - 0.1) / (100 - 0.1);
            color = vec3(d01, d01, d01); break;
        case 3: // partial derivative of depth
            float dzdx = dFdx(gl_FragCoord.z);
            float dzdy = dFdy(gl_FragCoord.z);
            color = vec3(abs(dzdx), abs(dzdy), 0.0) * depthScale;
        //case 4: // overdraw
        //    color = vec3(1.0, 0.0, 1.0); break;
        //case 5: // overshading
        //    color = vec3(1.0, 1.0, 0.0); break;
    }
    oColor = vec4(color, 1.0);
    //oColor = vec4(1.0, 0.0, 0.0, 1.0);
}