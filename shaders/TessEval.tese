#version 450
layout(triangles,equal_spacing,ccw) in;
layout(location=0) in vec3 inColor[];
layout(location=1) in vec2 inUV[];
layout(location=0) out vec3 outColor;
layout(location=1) out vec2 outUV;
layout(push_constant) uniform Push{
	mat4 modelMatrix;
	mat4 normalMatrix;
	uint firstVertex;
	uint firstIndex;
	uint vertexCount;
	uint indexCount;
	uint trianglesPerTask;
	uint firstBatch;
	float time;
} push;
void main(){
	vec3 bary=gl_TessCoord;
	vec4 position=
		gl_in[0].gl_Position*bary.x+
		gl_in[1].gl_Position*bary.y+
		gl_in[2].gl_Position*bary.z;
	outColor=inColor[0]*bary.x+inColor[1]*bary.y+inColor[2]*bary.z;
	outUV=inUV[0]*bary.x+inUV[1]*bary.y+inUV[2]*bary.z;
	position.y+=0.5*sin(position.z*2.0-push.time*1);
	gl_Position=position;
}