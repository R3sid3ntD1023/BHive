#include <Noise.glsl>

vec3 NormalizeSkySunDirection(vec3 sunDirection)
{
	float lengthSquared = dot(sunDirection, sunDirection);
	if (lengthSquared > 1e-8)
		return sunDirection * inversesqrt(lengthSquared);

	return vec3(0.70710678, -0.70710678, 0.0);
}

float LightningHash(float value)
{
	return fract(sin(value * 127.1) * 43758.5453);
}

float LightningGlow(vec3 direction, float time, float flash, float overcast)
{
	float storm = smoothstep(0.05, 0.35, overcast);
	if (flash <= 0.0 || storm <= 0.0)
		return 0.0;

	float cycle = mod(time, 6.0);
	float pulse = exp(-cycle * 28.0)
		+ 0.65 * exp(-pow((cycle - 0.12) / 0.045, 2.0))
		+ 0.3 * exp(-pow((cycle - 0.28) / 0.08, 2.0));
	float eventIndex = floor(time / 6.0);

	float azimuth = (LightningHash(eventIndex + 17.3) * 2.0 - 1.0) * 3.14159265;
	float elevation = mix(0.08, 0.65, LightningHash(eventIndex + 29.7));
	vec3 centerDirection = vec3(cos(elevation) * cos(azimuth), sin(elevation), cos(elevation) * sin(azimuth));
	float angularDistance = 1.0 - clamp(dot(direction, centerDirection), -1.0, 1.0);
	float glow = exp(-angularDistance * 9.0);

	return glow * pulse * storm * max(flash, 0.0);
}

vec3 SkyGradient(vec3 d, float daylight, float twilight, vec3 sunDirection)
{
	vec3 zenith = mix(vec3(0.004, 0.007, 0.018), vec3(0.08, 0.22, 0.62), daylight);
	vec3 horizon = mix(vec3(0.020, 0.028, 0.045), vec3(0.55, 0.70, 0.92), daylight);

	vec2 sunXZ = sunDirection.xz;
	float sunXZLengthSquared = dot(sunXZ, sunXZ);
	vec2 sunHeading = sunXZLengthSquared > 1e-8
		? sunXZ * inversesqrt(sunXZLengthSquared)
		: vec2(1.0, 0.0);
	float directionLengthSquared = dot(d.xz, d.xz);
	vec2 directionHeading = directionLengthSquared > 1e-8
		? d.xz * inversesqrt(directionLengthSquared)
		: vec2(1.0, 0.0);
	float toward = max(dot(directionHeading, sunHeading), 0.0);
	vec3 glow = vec3(1.0, 0.42, 0.18) * twilight * pow(toward, 3.0);

	float h = clamp(d.y, 0.0, 1.0);
	vec3 sky = mix(horizon, zenith, pow(h, 0.45));
	sky += glow * pow(1.0 - h, 4.0) * 1.4;

	vec3 ground = mix(vec3(0.002, 0.003, 0.005), vec3(0.10, 0.095, 0.085), daylight) + glow * 0.1;
	return mix(sky, ground, 1.0 - smoothstep(-0.08, 0.0, d.y));
}

vec3 EvaluateProceduralSky(vec3 direction, float time, vec3 sunDirection, float overcast, float dark, float flash, bool bake)
{
	vec3 d = normalize(direction);
	sunDirection = NormalizeSkySunDirection(sunDirection);
	float sunElevation = sunDirection.y;
	float daylight = smoothstep(-0.12, 0.28, sunElevation);
	float twilight = exp(-pow(sunElevation / 0.16, 2.0));
	vec3 color = SkyGradient(d, daylight, twilight, sunDirection);

	float lum = dot(color, vec3(0.3, 0.55, 0.15));
	vec3 grey = vec3(lum) * mix(0.9, 0.4, dark);
	color = mix(color, grey, overcast * 0.85);
	float lightning = LightningGlow(d, time, flash, overcast);
	float cloudDensity = 0.0;

	if (!bake)
	{
		float aboveHorizon = smoothstep(-0.01, 0.02, d.y);
		float clear = 1.0 - overcast;

		float sunDot = dot(d, sunDirection);
		vec3 sunColor = mix(vec3(1.0, 0.55, 0.25), vec3(1.0, 0.95, 0.8), smoothstep(0.0, 0.4, sunElevation));
		color += sunColor * (40.0 * smoothstep(0.99985, 0.99995, sunDot) + 0.6 * pow(max(sunDot, 0.0), 220.0)) * aboveHorizon * clear * clear;

		float moonVisibility = (1.0 - daylight) * aboveHorizon * clear * clear;
		float moonDot = max(dot(d, -sunDirection), 0.0);
		color += vec3(6.0, 6.5, 8.0) * smoothstep(0.9988, 0.9992, moonDot) * moonVisibility;
		color += vec3(0.5, 0.6, 0.9) * 0.12 * pow(moonDot, 120.0) * moonVisibility;
	}

	if (d.y > 0.0 && overcast > 0.01)
	{
		vec2 cuv = d.xz / (d.y + 0.2) * 0.9 + vec2(time * 0.012, time * 0.005);
		float n = Fbm(cuv) * 0.65 + 0.35 * Fbm(cuv * 3.1 + 5.0);
		float edge = mix(0.72, 0.18, overcast);
		float density = smoothstep(edge, edge + 0.22, n) * smoothstep(0.0, 0.12, d.y);
		cloudDensity = density;
		float lit = mix(0.25, 1.0, smoothstep(0.1, 0.7, n));
		vec3 cloudColor = vec3(mix(0.05, 0.75, daylight)) * mix(1.0, 0.3, dark) * mix(1.0, 0.65, (1.0 - lit) * 0.6);
		cloudColor += vec3(1.0, 0.45, 0.2) * twilight * 0.25 * (1.0 - dark);
		cloudColor += vec3(0.78, 0.86, 1.0) * lightning * 0.6 * (0.4 + 0.6 * lit);
		color = mix(color, cloudColor, density);
	}

	color += vec3(0.42, 0.55, 0.78) * lightning * (0.04 + 0.08 * cloudDensity);

	return color;
}
