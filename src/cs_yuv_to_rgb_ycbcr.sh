/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_compute.sh"

Texture2D    bgfx_texYCbCrTexture : REGISTER(t, 1);
SamplerState bgfx_texYCbCrSampler : REGISTER(s, 1);

IMAGE2D_WO(bgfx_imgRgba, BGFX_YUV_TO_RGB_FORMAT, 0);

[[vk::push_constant]] cbuffer Constants
{
	vec4 bgfx_yuvToRgb[3];
	vec4 bgfx_uvRect;
};

NUM_THREADS(8, 8, 1)
void main()
{
	ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
	ivec2 size  = imageSize(bgfx_imgRgba);

	if (coord.x >= size.x
	||  coord.y >= size.y)
	{
		return;
	}

	vec2 uv  = (vec2(coord) + vec2(0.5, 0.5) ) / vec2(size);
	vec4 src = bgfx_texYCbCrTexture.SampleLevel(bgfx_texYCbCrSampler, uv*bgfx_uvRect.xy + bgfx_uvRect.zw, 0.0);
	vec4 yuv = vec4(src.g, src.b, src.r, 1.0);

	vec3 rgb;
	rgb.r = dot(bgfx_yuvToRgb[0], yuv);
	rgb.g = dot(bgfx_yuvToRgb[1], yuv);
	rgb.b = dot(bgfx_yuvToRgb[2], yuv);

	imageStore(bgfx_imgRgba, coord, vec4(clamp(rgb, 0.0, 1.0), 1.0) );
}
