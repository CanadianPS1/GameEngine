
#version 450
layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Push{
    mat4 inverseViewProjection;
    vec4 cameraPositionTime;
} push;

const vec3 skyTop = vec3(0.12, 0.075, 0.17);
const vec3 skyMiddle = vec3(0.38, 0.12, 0.20);
const vec3 skyHorizon = vec3(1.0, 0.34, 0.12);
const vec3 cloudColor = vec3(0.85, 0.12, 0.10);
const vec3 sunColor = vec3(1.0, 0.78, 0.35);

float hash(vec3 p){
    p = fract(p * 0.3183099 + 0.1);
    p *= 17.0;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float noise(vec3 p){
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(
        mix(
            mix(hash(i), hash(i + vec3(1,0,0)), f.x),
            mix(hash(i + vec3(0,1,0)), hash(i + vec3(1,1,0)), f.x), f.y
        ),
        mix(
            mix(hash(i + vec3(0,0,1)), hash(i + vec3(1,0,1)), f.x),
            mix(hash(i + vec3(0,1,1)), hash(i + vec3(1,1,1)), f.x), f.y
        ),
        f.z
    );
}

void main(){
    vec2 ndc = fragUV * 2.0 - 1.0;
    vec4 world = push.inverseViewProjection * vec4(ndc, 0.5, 1.0);
    world /= world.w;

    vec3 direction = normalize(world.xyz - push.cameraPositionTime.xyz);
    float height = direction.y;

    float horizon = smoothstep(-0.25, 0.45, height);
    float middle = smoothstep(-0.1, 0.5, height);

    vec3 sky = mix(skyHorizon, skyMiddle, middle);
    sky = mix(sky, skyTop, horizon);

    // Sun
    vec3 sunDirection = normalize(vec3(-0.4, 0.12, -0.3));
    float sun = dot(direction, sunDirection);
    float sunDisc = smoothstep(0.9995, 0.99985, sun);
    float sunGlow = pow(max(sun, 0.0), 24.0) * 0.8;
    sky += sunColor * (sunDisc + sunGlow);

    // Horizontal cloud coordinates
    float cloudHeight = max(height, 0.02);
    vec2 cloudUV = direction.xz / cloudHeight;
    float time = push.cameraPositionTime.w;

    vec3 cloudPosition = vec3(cloudUV.x * 0.55, cloudUV.y * 0.12, 0.0);
    cloudPosition.x += time * 0.025;

    // Layered noise creates elongated horizontal formations
    float n1 = noise(cloudPosition * vec3(1.0, 5.0, 1.0));
    float n2 = noise(cloudPosition * vec3(2.5, 11.0, 1.0));
    float n3 = noise(cloudPosition * vec3(5.0, 20.0, 1.0));

    float cloudNoise = n1 * 0.55 + n2 * 0.3 + n3 * 0.15;
    float bands = sin(cloudUV.y * 5.0 + n1 * 3.0) * 0.5 + 0.5;
    float clouds = smoothstep(0.48, 0.72, cloudNoise * 0.75 + bands * 0.25);

    clouds *= smoothstep(-0.15, 0.05, height);
    clouds *= 1.0 - smoothstep(0.45, 0.8, height);

    vec3 sunsetCloud = mix(cloudColor, vec3(1.0, 0.38, 0.16), max(height, 0.0) * 1.5);
    sky = mix(sky, sunsetCloud, clouds * 0.85);

    // Warm horizon glow
    float glow = exp(-abs(height) * 8.0);
    sky += vec3(1.0, 0.22, 0.06) * glow * 0.2;

    outColor = vec4(sky, 1.0);
}
