/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef IMGUI_OUTPUT_SH_HEADER_GUARD
#define IMGUI_OUTPUT_SH_HEADER_GUARD

uniform vec4 u_imguiOutput;

#define u_imguiOutputMode  u_imguiOutput.x
#define u_imguiOutputWhite u_imguiOutput.y

vec3 imguiOutput(vec3 _rgb)
{
	if (u_imguiOutputMode < 0.5)
	{
		return _rgb;
	}

	vec3 lo  = _rgb / 12.92;
	vec3 hi  = pow( (_rgb + 0.055) / 1.055, vec3_splat(2.4) );
	vec3 rgb = mix(hi, lo, vec3(lessThanEqual(_rgb, vec3_splat(0.04045) ) ) ) * u_imguiOutputWhite;

	if (u_imguiOutputMode < 1.5)
	{
		return rgb;
	}

	if (u_imguiOutputMode > 3.5)
	{
		vec3 p3 = clamp(vec3(
			  dot(vec3(0.8225, 0.1775, 0.0000), rgb)
			, dot(vec3(0.0332, 0.9668, 0.0000), rgb)
			, dot(vec3(0.0171, 0.0724, 0.9105), rgb)
			), 0.0, 1.0);

		vec3 p3Lo = p3 * 12.92;
		vec3 p3Hi = 1.055 * pow(p3, vec3_splat(1.0/2.4) ) - 0.055;
		return mix(p3Hi, p3Lo, vec3(lessThanEqual(p3, vec3_splat(0.0031308) ) ) );
	}

	vec3 bt2020 = vec3(
		  dot(vec3(0.6274, 0.3293, 0.0433), rgb)
		, dot(vec3(0.0691, 0.9195, 0.0114), rgb)
		, dot(vec3(0.0164, 0.0880, 0.8956), rgb)
		);

	if (u_imguiOutputMode > 2.5)
	{
		float luma  = max(dot(bt2020, vec3(0.2627, 0.6780, 0.0593) ), 1e-6);
		vec3  scene = clamp(bt2020*pow(luma, (1.0 - 1.2)/1.2), 0.0, 1.0);

		const float a = 0.17883277;
		const float b = 0.28466892;
		const float c = 0.55991073;

		vec3 lo = sqrt(3.0*scene);
		vec3 hi = a*log(max(12.0*scene - b, vec3_splat(1e-6) ) ) + c;
		return mix(hi, lo, vec3(lessThanEqual(scene, vec3_splat(1.0/12.0) ) ) );
	}

	const float m1 = 2610.0/16384.0;
	const float m2 = 2523.0/4096.0*128.0;
	const float c1 = 3424.0/4096.0;
	const float c2 = 2413.0/4096.0*32.0;
	const float c3 = 2392.0/4096.0*32.0;

	vec3 yy = pow(clamp(bt2020, 0.0, 1.0), vec3_splat(m1) );
	return pow( (c1 + c2*yy) / (1.0 + c3*yy), vec3_splat(m2) );
}

#endif // IMGUI_OUTPUT_SH_HEADER_GUARD
