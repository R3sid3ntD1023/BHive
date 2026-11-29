#type vertex
#version 460 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec2 aUV;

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

layout(location = 0) out float vSlope;
layout(location = 1) out vec2 vWorldXZ;

void main() {
    vSlope = aUV.x;
    vWorldXZ = aPosition.xz;
    gl_Position = uCam.ViewProjection * vec4(aPosition, 1.0);
}

#type fragment
#version 460 core

layout(location = 0) in float vSlope;
layout(location = 1) in vec2 vWorldXZ;

layout(push_constant) uniform MaterialInfo
{
    float uAlpha;
    int uMode;       // 0 = walkable (green with dark outline), 1 = slope heat map
    vec2 uOrigin;    // world XZ of cell (0,0)
    float uCellSize;
};

layout(location = 0) out vec4 fs_out;

void main() {
    if (uMode == 1) {
        // flat -> green, moderate -> yellow, steep -> red
        vec3 c = vSlope < 0.5 ? mix(vec3(0.1, 0.8, 0.2), vec3(1.0, 0.9, 0.1), vSlope * 2.0)
                              : mix(vec3(1.0, 0.9, 0.1), vec3(1.0, 0.1, 0.05), (vSlope - 0.5) * 2.0);
        fs_out = vec4(c, uAlpha);
        return;
    }

    // Distance to the nearest cell edge; fwidth keeps the outline ~1.5px wide at any range.
    vec2 g = (vWorldXZ - uOrigin) / uCellSize;
    vec2 d = abs(fract(g + 0.5) - 0.5);
    vec2 w = max(fwidth(g) * 1.5, vec2(1e-5));
    float edge = 1.0 - smoothstep(0.0, 1.0, min(d.x / w.x, d.y / w.y));

    vec3 fill = vec3(0.15, 0.85, 0.25);
    vec3 outline = vec3(0.0, 0.3, 0.05);
    fs_out = vec4(mix(fill, outline, edge), mix(uAlpha, 0.9, edge));
}
