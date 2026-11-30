#version 450

layout(triangles,equal_spacing,ccw) in;

layout(location=0) in vec3 inColor[];
layout(location=1) in vec2 inUV[];

layout(location=0) out vec3 outColor;
layout(location=1) out vec2 outUV;
layout(location=2) out vec3 outNormal;

layout(set=0,binding=0) uniform GlobalUbo{
	mat4 projectionViewMatrix;
	vec3 directionToLight;
	float defultLight;
} globalUbo;

layout(push_constant) uniform WavePush{
	float time;
} push;

const float AMPLITUDE=0.75;
const float FREQUENCY=0.8;
const float SPEED=1.5;

void main(){
	vec3 bary=gl_TessCoord;
	vec3 position=
		gl_in[0].gl_Position.xyz*bary.x+
		gl_in[1].gl_Position.xyz*bary.y+
		gl_in[2].gl_Position.xyz*bary.z;

	outColor=
		inColor[0]*bary.x+
		inColor[1]*bary.y+
		inColor[2]*bary.z;

	outUV=
		inUV[0]*bary.x+
		inUV[1]*bary.y+
		inUV[2]*bary.z;

	float phaseX=position.x*FREQUENCY+push.time*SPEED;
	float phaseZ=position.z*FREQUENCY-push.time*SPEED*0.7;

	float height=AMPLITUDE*sin(phaseX)*cos(phaseZ);
	float dx=AMPLITUDE*FREQUENCY*cos(phaseX)*cos(phaseZ);
	float dz=-AMPLITUDE*FREQUENCY*sin(phaseX)*sin(phaseZ);

	position.y+=height;
	outNormal=normalize(vec3(-dx,1.0,-dz));

	gl_Position=globalUbo.projectionViewMatrix*vec4(position,1.0);
}