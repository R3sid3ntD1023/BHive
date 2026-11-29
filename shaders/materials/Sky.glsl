#type vertex
#version 460 core

#include <Core.glsl>
#include <Constants.glsl>

layout(std140, set = SET_GLOBAL, binding = 0) uniform CameraBuffer
{
	mat4 ViewProjection;
	mat4 View;
	vec4 NearFar;
	vec4 Position;
	Frustum Frustum;
	float Time;
} uCam;

layout(location = 0 ) out vec3 vDir;
layout(location = 1 ) out float vTime;

void main() {
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    vec2 ndc = p * 2.0 - 1.0;
    vec4 worldFar = inverse(uCam.ViewProjection) * vec4(ndc, 1.0, 1.0);
    vDir = worldFar.xyz / worldFar.w - uCam.Position.xyz;
    gl_Position = vec4(ndc, 1.0, 1.0);

    vTime = uCam.Time;
}


#type fragment
#version 460 core

#include <Core.glsl>
#include <Constants.glsl>
#include <SkyProcedural.glsl>
#include <Lighting.glsl>

layout(location = 0 ) in vec3 vDir;
layout(location = 1 ) in float uTime;

layout(set = SET_IMAGE_BASED_LIGHTING, binding = 3) uniform samplerCube uEnvMap;

layout(push_constant) uniform MaterialInfo
{
    int uProcedural; // 0 = sample uEnvMap (HDR), 1 = analytic day/night sky
    int uBake;       // 1 = rendering the IBL source cube: no stars or discs
    vec3 uSunDir;    // unit vector towards the sun; the moon sits opposite
    float uOvercast; // 0 clear .. 1 fully clouded
    float uDark;     // 0 light grey clouds .. 1 storm clouds
    float uFlash;    // lightning brightness, lights the clouds from within
};


const float STAR_CELLS = 70.0;    // cells per cube-face half width
const float STAR_DENSITY = 0.07;  // fraction of cells holding a star
const float STAR_RADIUS_PX = 0.7; // star radius in pixels (kept sub-2px so they stay tiny)

uvec3 Pcg3d(uvec3 v) {
    v = v * 1664525u + 1013904223u;
    v.x += v.y * v.z;
    v.y += v.z * v.x;
    v.z += v.x * v.y;
    v ^= v >> 16u;
    v.x += v.y * v.z;
    v.y += v.z * v.x;
    v.z += v.x * v.y;
    return v;
}

float Unit(uint h) {
    return float(h & 0xFFFFu) / 65535.0;
}

// One jittered point per cube-face grid cell; its size follows the pixel footprint so it stays ~1px at any resolution.
vec3 Stars(vec3 d, float pixelAngle) {
    vec3 a = abs(d);
    vec2 uv;
    uint face;
    float dom;
    if (a.x >= a.y && a.x >= a.z) {
        uv = d.zy / a.x;
        face = d.x > 0.0 ? 0u : 1u;
        dom = a.x;
    } else if (a.y >= a.z) {
        uv = d.xz / a.y;
        face = d.y > 0.0 ? 2u : 3u;
        dom = a.y;
    } else {
        uv = d.xy / a.z;
        face = d.z > 0.0 ? 4u : 5u;
        dom = a.z;
    }

    vec2 g = uv * STAR_CELLS;
    vec2 cell = floor(g);
    vec2 f = g - cell;

    uvec3 h = Pcg3d(uvec3(uint(int(cell.x)), uint(int(cell.y)), face));
    if (Unit(h.x) > STAR_DENSITY)
        return vec3(0.0);

    vec2 center = 0.25 + 0.5 * vec2(Unit(h.y), Unit(h.z));
    float pixelInCells = STAR_CELLS * pixelAngle / dom;
    float radius = clamp(pixelInCells * STAR_RADIUS_PX, 1e-4, 0.2);
    float core = 1.0 - smoothstep(0.0, radius, length(f - center));

    float mag = float((h.x >> 16u) & 0xFFu) / 255.0;
    float brightness = mix(0.35, 1.8, mag * mag * mag);
    float warm = float((h.z >> 16u) & 0xFFu) / 255.0;
    vec3 tint = mix(vec3(0.75, 0.85, 1.0), vec3(1.0, 0.88, 0.7), warm);
    return tint * brightness * core;
}

layout(location = 0) out vec4 fs_out;

void main()
{
    vec3 d = normalize(vDir);
    float pixelAngle = max(length(dFdx(d)), length(dFdy(d)));

    if (uProcedural == 0) {
        fs_out = vec4(textureLod(uEnvMap, d, 0.0).rgb, 1.0);
        return;
    }

    vec3 sunDirection = NormalizeSkySunDirection(uSunDir);
    vec3 color = EvaluateProceduralSky(d, uTime, sunDirection, uOvercast, uDark, uFlash, uBake != 0);

    if (uBake == 0) {
        float sunElev = sunDirection.y;
        float clear = 1.0 - uOvercast;
        float night = 1.0 - smoothstep(-0.2, 0.02, sunElev);
        color += Stars(d, pixelAngle) * night * smoothstep(0.0, 0.08, d.y) * clear * clear;
    }

    fs_out = vec4(color, 1.0);
}
