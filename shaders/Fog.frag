#version 450
layout(location=0) in vec2 fragUV;
layout(location=0) out vec4 outColor;
layout(set=0,binding=0) uniform sampler2D sceneColor;
layout(set=0,binding=1) uniform sampler2D sceneDepth;
layout(set=0,binding=2) uniform sampler3D fogVolume;
layout(push_constant) uniform FogPush{
	mat4 inverseViewProjection;
	vec4 cameraPositionTime;
	vec4 viewportMaxDistance;
} pc;
const int MAX_STEPS=48;
const vec3 FOG_MIN=vec3(-32.0,-16.0,-32.0);
const vec3 FOG_MAX=vec3(32.0,16.0,32.0);
float sampleFog(vec3 p){
	vec3 uvw=(p-FOG_MIN)/(FOG_MAX-FOG_MIN);
	if(any(lessThan(uvw,vec3(0.0)))||any(greaterThan(uvw,vec3(1.0)))) return 0.0;
	return texture(fogVolume,uvw).r;
}
void main(){
	vec2 uv=fragUV;
	vec4 clip=vec4(uv*2.0-1.0,1.0,1.0);
	vec4 world=pc.inverseViewProjection*clip;
	world/=world.w;
	vec3 ray=normalize(world.xyz-pc.cameraPositionTime.xyz);
	float depth=texture(sceneDepth,uv).r;
	vec4 depthClip=vec4(uv*2.0-1.0,depth,1.0);
	vec4 depthWorld=pc.inverseViewProjection*depthClip;
	depthWorld/=depthWorld.w;
	float sceneDistance=depth>=0.999999?pc.viewportMaxDistance.z:length(depthWorld.xyz-pc.cameraPositionTime.xyz);
	float maxDistance=min(sceneDistance,pc.viewportMaxDistance.z);
	float stepSize=maxDistance/float(MAX_STEPS);
	float transmittance=1.0;
	vec3 accumulated=vec3(0.0);
	for(int i=0;i<MAX_STEPS;i++){
		float distance=(float(i)+0.5)*stepSize;
		vec3 position=pc.cameraPositionTime.xyz+ray*distance;
		float density=sampleFog(position);
		float absorption=1.0-exp(-density*stepSize*0.75);
		vec3 fogColor=mix(
			vec3(0.30,0.075,0.055),
			vec3(0.95,0.32,0.12),
			clamp(position.y*0.035+0.5,0.0,1.0)
		);
		accumulated+=transmittance*absorption*fogColor;
		transmittance*=1.0-absorption;
		if(transmittance<0.01) break;
	}
	vec3 original=texture(sceneColor,uv).rgb;
	outColor=vec4(original*transmittance+accumulated,1.0);
}