#version 450
layout(set = 1, binding = 0) uniform sampler2D baseColorTexture;
layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragUV;
layout(location = 2) in vec3 fragPos;
layout(location = 0) out vec4 outColor;
const vec3 FOG_COLOR = vec3(0.75,0.78,0.85);
const vec3 CAMERA_POSITION = vec3(0.0,0.0,0.0);
const float FOG_START = 2.0;
const float FOG_END = 20.0;
const float FOG_DENSITY = 0.15;
void main(){
	vec4 textureColor = texture(baseColorTexture,fragUV)*vec4(fragColor,1.0);
	float distanceFromCamera = distance(CAMERA_POSITION,fragPos);
	float fogFactor = clamp((distanceFromCamera-FOG_START)/(FOG_END-FOG_START),0.0,1.0);
	fogFactor = 1.0-exp(-fogFactor*FOG_DENSITY*10.0);
	outColor = vec4(mix(textureColor.rgb,FOG_COLOR,fogFactor),textureColor.a);
}