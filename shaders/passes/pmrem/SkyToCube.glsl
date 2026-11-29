#type compute
#version 460 core

#include <Constants.glsl>
#include <PMREMFuncs.glsl>
#include <SkyProcedural.glsl>

layout(local_size_x = 8, local_size_y = 8, local_size_z = 6) in;

layout(rgba32f, set = SET_MATERIAL, binding = 0) uniform writeonly imageCube imgOutput;

layout(push_constant) uniform BakeParameters
{
	uint u_width;
	uint u_height;
	float uTime;
	int uBake;
	vec3 uSunDir;
	float uOvercast;
	float uDark;
	float uFlash;
} pc;

void main()
{
	uint x = gl_GlobalInvocationID.x;
	uint y = gl_GlobalInvocationID.y;
	uint face = gl_GlobalInvocationID.z;

	if (x >= pc.u_width || y >= pc.u_height || face >= 6u)
		return;

	vec3 direction = CalculateDirection(face, x, y, float(pc.u_width), float(pc.u_height));
	vec3 color = EvaluateProceduralSky(direction, pc.uTime, pc.uSunDir, pc.uOvercast, pc.uDark, pc.uFlash, pc.uBake != 0);
	imageStore(imgOutput, ivec3(x, y, int(face)), vec4(color, 1.0));
}
