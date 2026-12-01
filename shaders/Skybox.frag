#version 450
layout(location=0) in vec2 fragUV;
layout(location=0) out vec4 outColor;
layout(push_constant) uniform Push{
	mat4 inverseViewProjection;
	vec4 cameraPositionTime;
} push;
const vec3 fogColor=vec3(0.48,0.48,0.52);
const vec3 fogLight=vec3(0.68,0.67,0.70);
float hash(vec3 p){
	p=fract(p*0.3183099+0.1);
	p*=17.0;
	return fract(p.x*p.y*p.z*(p.x+p.y+p.z));
}
float noise(vec3 p){
	vec3 i=floor(p);
	vec3 f=fract(p);
	f=f*f*(3.0-2.0*f);
	return mix(
		mix(
			mix(hash(i),hash(i+vec3(1,0,0)),f.x),
			mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),f.x),f.y
		),
		mix(
			mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),f.x),
			mix(hash(i+vec3(0,1,1)),hash(i+vec3(1,1,1)),f.x),f.y
		),
		f.z
	);
}
void main(){
	vec2 ndc=fragUV*2.0-1.0;
	vec4 world=push.inverseViewProjection*vec4(ndc,0.5,1.0);
	world/=world.w;
	vec3 direction=normalize(world.xyz-push.cameraPositionTime.xyz);
	float time=push.cameraPositionTime.w;
	vec3 p=direction*3.0;
	p.x+=time*0.025;
	p.z+=time*0.012;
	float n1=noise(p);
	float n2=noise(p*2.5+vec3(4.0,2.0,1.0));
	float n3=noise(p*5.0+vec3(8.0,3.0,2.0));
	float density=n1*0.55+n2*0.30+n3*0.15;
	density=smoothstep(0.25,0.75,density);
	float horizon=1.0-smoothstep(0.05,0.8,abs(direction.y));
	float heightFog=1.0-smoothstep(-0.2,0.6,direction.y);
	float fog=clamp(0.55+density*0.35+horizon*0.2+heightFog*0.15,0.0,1.0);
	vec3 color=mix(fogColor,fogLight,density*0.65+horizon*0.25);
	outColor=vec4(color*fog,1.0);
}