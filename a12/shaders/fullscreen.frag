#version 450

#extension GL_EXT_scalar_block_layout : require

#extension GL_KHR_vulkan_glsl : enable

#define PI 3.14159265359
#define EPS 0.0000001

//layout (set = 0, binding = 0) uniform sampler2D uScene;

//layout (location = 0) in vec2 uv;
//layout (location = 1) in vec3 pos;

layout (push_constant) uniform mosiac { uint enabled; vec2 resolution; } uMosaic;


layout( scalar, set = 0, binding = 0 ) uniform UScene
{
    mat4 camera;
    mat4 projection;
    mat4 projCam;
    vec3 camPos;
    vec3 lightPos;
    vec3 lightCol;
    float ambient;
} uScene;


layout( set = 1, binding = 0 ) uniform sampler2D uAlbedo;

layout( set = 1, binding = 1 ) uniform sampler2D uNormal;

layout( set = 1, binding = 2 ) uniform sampler2D uMatProperties; // r = roughness, g = metalness

layout( set = 1, binding = 3 ) uniform sampler2D uDepth;

layout( location = 0 ) in vec2 v2fUV;


layout (location = 0) out vec4 oColor;


vec2 signNotZero(vec2 v)
{
    return vec2(v.x >= 0.0 ? 1.0 : -1.0, v.y >= 0.0 ? 1.0 : -1.0);
}
// Extract normals from octahedral encoding
vec3 octDecode(vec2 e)
{
    e = e * 2.0 - 1.0;
    vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * signNotZero(n.xy);
    return normalize(n);
}


void main()
{
    //oColor = vec4(texture(uAlbedo, v2fUV).rgb ,1.0);   

    float d = texture(uDepth, v2fUV).r; // maybe change to use fragcoord
    vec4 ndc = vec4(v2fUV * 2.0 - 1.0, d, 1.0);

    vec4 p = inverse(uScene.projCam) * ndc;
    vec3 worldPos = p.xyz / p.w;

    /*float depth = (0.1 * 100.0) / (100.0 - d * (100.0 - 0.1));
    float d01 = (depth - 0.1) / (100 - 0.1);
    vec3 color = vec3(d01, d01, d01);

    oColor = vec4(color, 1.f);*/



    vec3 cmat = texture(uAlbedo, v2fUV).rgb;
    float m = texture(uMatProperties, v2fUV).g;
    float tex = texture(uMatProperties, v2fUV).r;
    //vec3 n = normalize(v2fNormal);
    vec3 n = normalize(octDecode(texture(uNormal, v2fUV).rg)); // might need * 2.0 - 1.0);
    vec3 l = normalize(uScene.lightPos - worldPos);
    vec3 v = normalize(uScene.camPos - worldPos);
    vec3 h = normalize(l + v);

    float a = tex * tex;
        
    vec3 f0 = (1 - m) * vec3(0.04, 0.04, 0.04) + m * cmat;  // base reflectivity

    vec3 F = f0 + (1 - f0) * pow(1 - dot(h, v), 5);  // fresnel term (Schlick approximation)

    vec3 diffuse = (cmat / PI) * (vec3(1.0, 1.0, 1.0) - F) * (1-m);  // Diffuse term

    float NdotH = max(dot(n, h), 0);
    float NdotH2 = NdotH * NdotH;
    float dt = exp((NdotH2 - 1) / (a*a* NdotH2 + EPS));
    float D = dt / (PI * a*a * pow(NdotH, 4) + EPS);  // Beckmann distribution

    float NdotV = max(dot(n, v), 0);
    float NdotL = max(dot(n, l), 0);
    float VdotH = max(dot(v, h), 0);

    float G = min(1, min( 2 * (NdotH * NdotV) / (VdotH + EPS), (NdotH * NdotL) / (VdotH + EPS)));  // masking term

    vec3 spec = (D * G * F) / (4 * NdotV * NdotL + EPS);  // specular component

    vec3 fr = diffuse + spec;
    vec3 ambient = uScene.ambient * cmat;

    vec3 finalLighting = ambient + fr * uScene.lightCol * NdotL;
    
    oColor = vec4(finalLighting, 1.0);
}
