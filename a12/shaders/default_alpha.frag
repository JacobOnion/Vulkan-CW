#version 450

#extension GL_EXT_scalar_block_layout : require

#extension GL_KHR_vulkan_glsl : enable

#define PI 3.14159265359
#define EPS 0.0000001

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


layout( location = 0 ) in vec3 v2fWorldPos;

layout( location = 1 ) in vec2 v2fTexCoord;

layout( location = 2 ) in vec3 v2fNormal;

layout( set = 1, binding = 0 ) uniform sampler2D uTexColor;

layout( set = 1, binding = 1 ) uniform sampler2D uRoughness;

layout( set = 1, binding = 2 ) uniform sampler2D uMetalness;

layout( location = 0 ) out vec4 oColor;

layout ( location = 1 ) out vec2 oNormal;

layout ( location = 2 ) out vec2 oMaterial;


// Functions for ocahedral encoding of normals
vec2 signNotZero(vec2 v)
{
    return vec2(v.x >= 0.0 ? 1.0 : -1.0, v.y >= 0.0 ? 1.0 : -1.0);
}

vec2 octEncode(vec3 n)
{
    n /= abs(n.x) + abs(n.y) + abs(n.z);
    vec2 e = n.z >= 0.0 ? n.xy : (1.0 - abs(n.yx)) * signNotZero(n.xy);
    return e * 0.5 + 0.5;
}


void main()
{
    vec4 baseColor = texture(uTexColor, v2fTexCoord);
    if (baseColor.a < 0.5)
        discard;

    oColor = vec4(texture(uTexColor, v2fTexCoord).rgb, 1.0);
    //oNormal = v2fNormal.xy;
    oNormal = octEncode(normalize(v2fNormal));
    oMaterial = vec2(texture(uRoughness, v2fTexCoord).r, texture(uMetalness, v2fTexCoord).r);


    /*vec3 cmat = baseColor.rgb;
    float m = texture(uMetalness, v2fTexCoord).r;
    float tex = texture(uRoughness, v2fTexCoord).r;
    vec3 n = normalize(v2fNormal);
    vec3 l = normalize(uScene.lightPos - v2fWorldPos);
    vec3 v = normalize(uScene.camPos - v2fWorldPos);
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
    
    oColor = vec4(finalLighting, 1.0);*/
}