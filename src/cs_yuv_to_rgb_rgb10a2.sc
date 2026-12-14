/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#if BX_PLATFORM_ANDROID
#	define BGFX_YUV_TO_RGB_FORMAT rgba8
#else
#	define BGFX_YUV_TO_RGB_FORMAT rgb10_a2
#endif // BX_PLATFORM_ANDROID

#include "cs_yuv_to_rgb.sh"
