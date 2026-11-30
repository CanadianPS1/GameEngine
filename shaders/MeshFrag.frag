#version 450
layout(set = 1, binding = 0) uniform sampler2D baseColorTexture;
layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragUV;
layout(location = 2) in vec3 fragPos;
layout(location = 3) in vec3 etPos;
layout(location = 0) out vec4 outColor;
layout(push_constant) uniform Push{
    mat4 modelMatrix;
    mat4 normalMatrix;
} push;
const vec3 fogColor = vec3(1.0);
const float fogStart = 20.0;
const float fogEnd = 60.0;
void main(){
    vec4 textureColor = texture(baseColorTexture, fragUV) * vec4(fragColor, 1.0);
    float distance = length(fragPos - etPos);
    float fogFactor = clamp((fogEnd - distance) / (fogEnd - fogStart), 0.0, 1.0);
    vec3 finalColor = mix(fogColor, textureColor.rgb, fogFactor);
    outColor = vec4(finalColor, textureColor.a);
}