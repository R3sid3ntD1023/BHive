#type vertex

#version 460 core

#include <Constants.glsl>

struct Frustum
{
    vec4 planes[6];
	vec4 points[8];
};

uint indices[24] = uint[](

    //near rect
    0, 1,
    1, 2,
    2, 3,
    3, 0,

    //far rect
    4, 5,
    5, 6,
    6, 7,
    7, 4,

    //connecting edges
    0, 4,
    1, 5,
    2, 6,
    3, 7
);

layout(std140, set = SET_GLOBAL, binding = 0) uniform Camera
{
    mat4 ViewProjection;
    mat4 View;
    vec4 NearFar;
	vec4 CameraPosition;
    Frustum Frustum;
    float Time;
} uCam;


layout(location = 0) out vec3 v_Color;

void main()
{
    uint index = indices[gl_VertexIndex];
    vec3 worldPos = uCam.Frustum.points[index].xyz;
    gl_Position = uCam.ViewProjection * vec4(worldPos, 1.0);

    if(index <= 3)
        v_Color = vec3(0.0, 1.0, 0.0f); //near
    else
        v_Color = vec3(1.0, 0.0, 0.0);//far
}

#type fragment

#version 460 core

layout(location = 0) in vec3 v_Color;
layout(location = 0) out vec4 o_Color;

void main()
{
    o_Color = vec4(v_Color, 1.0);
}