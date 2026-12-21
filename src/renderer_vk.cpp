/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_VULKAN
#	include <bx/pixelformat.h>
#	include "renderer_vk.h"
#	include "video_vk.h"

#if BX_PLATFORM_OSX
#	import <Cocoa/Cocoa.h>
#	import <Foundation/Foundation.h>
#	import <QuartzCore/QuartzCore.h>
#	import <Metal/Metal.h>
#endif // BX_PLATFORM_OSX

namespace bgfx { namespace vk
{
	struct PrimInfo
	{
		VkPrimitiveTopology m_topology;
		uint32_t m_min;
		uint32_t m_div;
		uint32_t m_sub;
	};

	static const PrimInfo s_primInfo[] =
	{
		{ VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,  3, 3, 0 },
		{ VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 3, 1, 2 },
		{ VK_PRIMITIVE_TOPOLOGY_LINE_LIST,      2, 2, 0 },
		{ VK_PRIMITIVE_TOPOLOGY_LINE_STRIP,     2, 1, 1 },
		{ VK_PRIMITIVE_TOPOLOGY_POINT_LIST,     1, 1, 0 },
		{ VK_PRIMITIVE_TOPOLOGY_MAX_ENUM,       0, 0, 0 },
	};
	static_assert(Topology::Count == BX_COUNTOF(s_primInfo)-1);

	static MsaaSamplerVK s_msaa[] =
	{
		{  1, VK_SAMPLE_COUNT_1_BIT },
		{  2, VK_SAMPLE_COUNT_2_BIT },
		{  4, VK_SAMPLE_COUNT_4_BIT },
		{  8, VK_SAMPLE_COUNT_8_BIT },
		{ 16, VK_SAMPLE_COUNT_16_BIT },
	};

	struct ShadingRateVk
	{
		VkExtent2D fragmentSize;
		const VkExtent2D initFragmentSize;
	};

	static ShadingRateVk s_shadingRate[] =
	{
		{ { 1, 1 }, { 1, 1 } },
		{ { 1, 2 }, { 1, 2 } },
		{ { 2, 1 }, { 2, 1 } },
		{ { 2, 2 }, { 2, 2 } },
		{ { 2, 4 }, { 2, 4 } },
		{ { 4, 2 }, { 4, 2 } },
		{ { 4, 4 }, { 4, 4 } },
	};
	static_assert(ShadingRate::Count == BX_COUNTOF(s_shadingRate) );

	static const VkBlendFactor s_blendFactor[][2] =
	{
		{ VkBlendFactor(0),                         VkBlendFactor(0)                         }, // ignored
		{ VK_BLEND_FACTOR_ZERO,                     VK_BLEND_FACTOR_ZERO                     }, // ZERO
		{ VK_BLEND_FACTOR_ONE,                      VK_BLEND_FACTOR_ONE                      }, // ONE
		{ VK_BLEND_FACTOR_SRC_COLOR,                VK_BLEND_FACTOR_SRC_ALPHA                }, // SRC_COLOR
		{ VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,      VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA      }, // INV_SRC_COLOR
		{ VK_BLEND_FACTOR_SRC_ALPHA,                VK_BLEND_FACTOR_SRC_ALPHA                }, // SRC_ALPHA
		{ VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,      VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA      }, // INV_SRC_ALPHA
		{ VK_BLEND_FACTOR_DST_ALPHA,                VK_BLEND_FACTOR_DST_ALPHA                }, // DST_ALPHA
		{ VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA,      VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA      }, // INV_DST_ALPHA
		{ VK_BLEND_FACTOR_DST_COLOR,                VK_BLEND_FACTOR_DST_ALPHA                }, // DST_COLOR
		{ VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR,      VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA      }, // INV_DST_COLOR
		{ VK_BLEND_FACTOR_SRC_ALPHA_SATURATE,       VK_BLEND_FACTOR_ONE                      }, // SRC_ALPHA_SAT
		{ VK_BLEND_FACTOR_CONSTANT_COLOR,           VK_BLEND_FACTOR_CONSTANT_COLOR           }, // FACTOR
		{ VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR }, // INV_FACTOR
	};

	static const VkBlendOp s_blendEquation[] =
	{
		VK_BLEND_OP_ADD,
		VK_BLEND_OP_SUBTRACT,
		VK_BLEND_OP_REVERSE_SUBTRACT,
		VK_BLEND_OP_MIN,
		VK_BLEND_OP_MAX,
	};

	static const VkCompareOp s_cmpFunc[] =
	{
		VkCompareOp(0), // ignored
		VK_COMPARE_OP_LESS,
		VK_COMPARE_OP_LESS_OR_EQUAL,
		VK_COMPARE_OP_EQUAL,
		VK_COMPARE_OP_GREATER_OR_EQUAL,
		VK_COMPARE_OP_GREATER,
		VK_COMPARE_OP_NOT_EQUAL,
		VK_COMPARE_OP_NEVER,
		VK_COMPARE_OP_ALWAYS,
	};

	static const VkStencilOp s_stencilOp[] =
	{
		VK_STENCIL_OP_ZERO,
		VK_STENCIL_OP_KEEP,
		VK_STENCIL_OP_REPLACE,
		VK_STENCIL_OP_INCREMENT_AND_WRAP,
		VK_STENCIL_OP_INCREMENT_AND_CLAMP,
		VK_STENCIL_OP_DECREMENT_AND_WRAP,
		VK_STENCIL_OP_DECREMENT_AND_CLAMP,
		VK_STENCIL_OP_INVERT,
	};

	static const VkCullModeFlagBits s_cullMode[] =
	{
		VK_CULL_MODE_NONE,
		VK_CULL_MODE_FRONT_BIT,
		VK_CULL_MODE_BACK_BIT,
	};

	static const VkSamplerAddressMode s_textureAddress[] =
	{
		VK_SAMPLER_ADDRESS_MODE_REPEAT,
		VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT,
		VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
	};

	struct PresentMode
	{
		VkPresentModeKHR mode;
		bool             vsync;
		const char*      name;
	};

	static const PresentMode s_presentMode[] =
	{
		{ VK_PRESENT_MODE_FIFO_KHR,         true,  "VK_PRESENT_MODE_FIFO_KHR"         },
		{ VK_PRESENT_MODE_FIFO_RELAXED_KHR, true,  "VK_PRESENT_MODE_FIFO_RELAXED_KHR" },
		{ VK_PRESENT_MODE_IMMEDIATE_KHR,    false, "VK_PRESENT_MODE_IMMEDIATE_KHR"    },
		{ VK_PRESENT_MODE_MAILBOX_KHR,      false, "VK_PRESENT_MODE_MAILBOX_KHR"      },
	};

	static const VkLatencyMarkerNV s_latencyMarker[] =
	{
		VK_LATENCY_MARKER_SIMULATION_START_NV,
		VK_LATENCY_MARKER_SIMULATION_END_NV,
		VK_LATENCY_MARKER_RENDERSUBMIT_START_NV,
		VK_LATENCY_MARKER_RENDERSUBMIT_END_NV,
		VK_LATENCY_MARKER_PRESENT_START_NV,
		VK_LATENCY_MARKER_PRESENT_END_NV,
	};
	static_assert(LatencyMarker::Count == BX_COUNTOF(s_latencyMarker) );

	static constexpr uint64_t kLowLatencySleepTimeout = UINT64_C(500000000);

#define VK_IMPORT_FUNC(_optional, _func) PFN_##_func _func
#define VK_IMPORT_INSTANCE_FUNC VK_IMPORT_FUNC
#define VK_IMPORT_DEVICE_FUNC   VK_IMPORT_FUNC
VK_IMPORT
VK_IMPORT_INSTANCE
VK_IMPORT_DEVICE
#undef VK_IMPORT_DEVICE_FUNC
#undef VK_IMPORT_INSTANCE_FUNC
#undef VK_IMPORT_FUNC

	struct TextureFormatInfo
	{
		VkFormat m_fmt;
		VkFormat m_fmtSrv;
		VkFormat m_fmtDsv;
		VkFormat m_fmtSrgb;
		VkComponentMapping m_mapping;
	};

	static TextureFormatInfo s_textureFormat[] =
	{
#define $_ VK_COMPONENT_SWIZZLE_IDENTITY
#define $0 VK_COMPONENT_SWIZZLE_ZERO
#define $1 VK_COMPONENT_SWIZZLE_ONE
#define $R VK_COMPONENT_SWIZZLE_R
#define $G VK_COMPONENT_SWIZZLE_G
#define $B VK_COMPONENT_SWIZZLE_B
#define $A VK_COMPONENT_SWIZZLE_A
		{ VK_FORMAT_BC1_RGBA_UNORM_BLOCK,      VK_FORMAT_BC1_RGBA_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_BC1_RGBA_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // BC1
		{ VK_FORMAT_BC2_UNORM_BLOCK,           VK_FORMAT_BC2_UNORM_BLOCK,          VK_FORMAT_UNDEFINED,           VK_FORMAT_BC2_SRGB_BLOCK,           { $_, $_, $_, $_ } }, // BC2
		{ VK_FORMAT_BC3_UNORM_BLOCK,           VK_FORMAT_BC3_UNORM_BLOCK,          VK_FORMAT_UNDEFINED,           VK_FORMAT_BC3_SRGB_BLOCK,           { $_, $_, $_, $_ } }, // BC3
		{ VK_FORMAT_BC4_UNORM_BLOCK,           VK_FORMAT_BC4_UNORM_BLOCK,          VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // BC4
		{ VK_FORMAT_BC4_SNORM_BLOCK,           VK_FORMAT_BC4_SNORM_BLOCK,          VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // BC4S
		{ VK_FORMAT_BC5_UNORM_BLOCK,           VK_FORMAT_BC5_UNORM_BLOCK,          VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // BC5
		{ VK_FORMAT_BC5_SNORM_BLOCK,           VK_FORMAT_BC5_SNORM_BLOCK,          VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // BC5S
		{ VK_FORMAT_BC6H_SFLOAT_BLOCK,         VK_FORMAT_BC6H_SFLOAT_BLOCK,        VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // BC6H
		{ VK_FORMAT_BC6H_UFLOAT_BLOCK,         VK_FORMAT_BC6H_UFLOAT_BLOCK,        VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // BC6HU
		{ VK_FORMAT_BC7_UNORM_BLOCK,           VK_FORMAT_BC7_UNORM_BLOCK,          VK_FORMAT_UNDEFINED,           VK_FORMAT_BC7_SRGB_BLOCK,           { $_, $_, $_, $_ } }, // BC7
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // ETC1
		{ VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK,   VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK,   { $_, $_, $_, $_ } }, // ETC2
		{ VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK, VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK, { $_, $_, $_, $_ } }, // ETC2A
		{ VK_FORMAT_ETC2_R8G8B8A1_UNORM_BLOCK, VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_ETC2_R8G8B8A1_SRGB_BLOCK, { $_, $_, $_, $_ } }, // ETC2A1
		{ VK_FORMAT_EAC_R11_UNORM_BLOCK,       VK_FORMAT_EAC_R11_UNORM_BLOCK,      VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // EACR11
		{ VK_FORMAT_EAC_R11_SNORM_BLOCK,       VK_FORMAT_EAC_R11_SNORM_BLOCK,      VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // EACR11S
		{ VK_FORMAT_EAC_R11G11_UNORM_BLOCK,    VK_FORMAT_EAC_R11G11_UNORM_BLOCK,   VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // EACRG11
		{ VK_FORMAT_EAC_R11G11_SNORM_BLOCK,    VK_FORMAT_EAC_R11G11_SNORM_BLOCK,   VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // EACRG11S
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // PTC12
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // PTC14
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // PTC12A
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // PTC14A
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // PTC22
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // PTC24
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // ATC
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // ATCE
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // ATCI
		{ VK_FORMAT_ASTC_4x4_UNORM_BLOCK,      VK_FORMAT_ASTC_4x4_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_4x4_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC4x4
		{ VK_FORMAT_ASTC_5x4_UNORM_BLOCK,      VK_FORMAT_ASTC_5x4_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_5x4_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC5x4
		{ VK_FORMAT_ASTC_5x5_UNORM_BLOCK,      VK_FORMAT_ASTC_5x5_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_5x5_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC5x5
		{ VK_FORMAT_ASTC_6x5_UNORM_BLOCK,      VK_FORMAT_ASTC_6x5_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_6x5_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC6x5
		{ VK_FORMAT_ASTC_6x6_UNORM_BLOCK,      VK_FORMAT_ASTC_6x6_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_6x6_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC6x6
		{ VK_FORMAT_ASTC_8x5_UNORM_BLOCK,      VK_FORMAT_ASTC_8x5_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_8x5_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC8x5
		{ VK_FORMAT_ASTC_8x6_UNORM_BLOCK,      VK_FORMAT_ASTC_8x6_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_8x6_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC8x6
		{ VK_FORMAT_ASTC_8x8_UNORM_BLOCK,      VK_FORMAT_ASTC_8x8_UNORM_BLOCK,     VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_8x8_SRGB_BLOCK,      { $_, $_, $_, $_ } }, // ASTC8x8
		{ VK_FORMAT_ASTC_10x5_UNORM_BLOCK,     VK_FORMAT_ASTC_10x5_UNORM_BLOCK,    VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_10x5_SRGB_BLOCK,     { $_, $_, $_, $_ } }, // ASTC10x5
		{ VK_FORMAT_ASTC_10x6_UNORM_BLOCK,     VK_FORMAT_ASTC_10x6_UNORM_BLOCK,    VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_10x6_SRGB_BLOCK,     { $_, $_, $_, $_ } }, // ASTC10x6
		{ VK_FORMAT_ASTC_10x8_UNORM_BLOCK,     VK_FORMAT_ASTC_10x8_UNORM_BLOCK,    VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_10x8_SRGB_BLOCK,     { $_, $_, $_, $_ } }, // ASTC10x8
		{ VK_FORMAT_ASTC_10x10_UNORM_BLOCK,    VK_FORMAT_ASTC_10x10_UNORM_BLOCK,   VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_10x10_SRGB_BLOCK,    { $_, $_, $_, $_ } }, // ASTC10x10
		{ VK_FORMAT_ASTC_12x10_UNORM_BLOCK,    VK_FORMAT_ASTC_12x10_UNORM_BLOCK,   VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_12x10_SRGB_BLOCK,    { $_, $_, $_, $_ } }, // ASTC12x10
		{ VK_FORMAT_ASTC_12x12_UNORM_BLOCK,    VK_FORMAT_ASTC_12x12_UNORM_BLOCK,   VK_FORMAT_UNDEFINED,           VK_FORMAT_ASTC_12x12_SRGB_BLOCK,    { $_, $_, $_, $_ } }, // ASTC12x12
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // Unknown
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R1
		{ VK_FORMAT_R8_UNORM,                  VK_FORMAT_R8_UNORM,                 VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $0, $0, $0, $R } }, // A8
		{ VK_FORMAT_R8_UNORM,                  VK_FORMAT_R8_UNORM,                 VK_FORMAT_UNDEFINED,           VK_FORMAT_R8_SRGB,                  { $_, $_, $_, $_ } }, // R8
		{ VK_FORMAT_R8_SINT,                   VK_FORMAT_R8_SINT,                  VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R8I
		{ VK_FORMAT_R8_UINT,                   VK_FORMAT_R8_UINT,                  VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R8U
		{ VK_FORMAT_R8_SNORM,                  VK_FORMAT_R8_SNORM,                 VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R8S
		{ VK_FORMAT_R16_UNORM,                 VK_FORMAT_R16_UNORM,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R16
		{ VK_FORMAT_R16_SINT,                  VK_FORMAT_R16_SINT,                 VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R16I
		{ VK_FORMAT_R16_UINT,                  VK_FORMAT_R16_UINT,                 VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R16U
		{ VK_FORMAT_R16_SFLOAT,                VK_FORMAT_R16_SFLOAT,               VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R16F
		{ VK_FORMAT_R16_SNORM,                 VK_FORMAT_R16_SNORM,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R16S
		{ VK_FORMAT_R32_SINT,                  VK_FORMAT_R32_SINT,                 VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R32I
		{ VK_FORMAT_R32_UINT,                  VK_FORMAT_R32_UINT,                 VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R32U
		{ VK_FORMAT_R32_SFLOAT,                VK_FORMAT_R32_SFLOAT,               VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R32F
		{ VK_FORMAT_R8G8_UNORM,                VK_FORMAT_R8G8_UNORM,               VK_FORMAT_UNDEFINED,           VK_FORMAT_R8G8_SRGB,                { $_, $_, $_, $_ } }, // RG8
		{ VK_FORMAT_R8G8_SINT,                 VK_FORMAT_R8G8_SINT,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG8I
		{ VK_FORMAT_R8G8_UINT,                 VK_FORMAT_R8G8_UINT,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG8U
		{ VK_FORMAT_R8G8_SNORM,                VK_FORMAT_R8G8_SNORM,               VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG8S
		{ VK_FORMAT_R16G16_UNORM,              VK_FORMAT_R16G16_UNORM,             VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG16
		{ VK_FORMAT_R16G16_SINT,               VK_FORMAT_R16G16_SINT,              VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG16I
		{ VK_FORMAT_R16G16_UINT,               VK_FORMAT_R16G16_UINT,              VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG16U
		{ VK_FORMAT_R16G16_SFLOAT,             VK_FORMAT_R16G16_SFLOAT,            VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG16F
		{ VK_FORMAT_R16G16_SNORM,              VK_FORMAT_R16G16_SNORM,             VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG16S
		{ VK_FORMAT_R32G32_SINT,               VK_FORMAT_R32G32_SINT,              VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG32I
		{ VK_FORMAT_R32G32_UINT,               VK_FORMAT_R32G32_UINT,              VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG32U
		{ VK_FORMAT_R32G32_SFLOAT,             VK_FORMAT_R32G32_SFLOAT,            VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG32F
		{ VK_FORMAT_R8G8B8_UNORM,              VK_FORMAT_R8G8B8_UNORM,             VK_FORMAT_UNDEFINED,           VK_FORMAT_R8G8B8_SRGB,              { $_, $_, $_, $_ } }, // RGB8
		{ VK_FORMAT_R8G8B8_SINT,               VK_FORMAT_R8G8B8_SINT,              VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGB8I
		{ VK_FORMAT_R8G8B8_UINT,               VK_FORMAT_R8G8B8_UINT,              VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGB8U
		{ VK_FORMAT_R8G8B8_SNORM,              VK_FORMAT_R8G8B8_SNORM,             VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGB8S
		{ VK_FORMAT_E5B9G9R9_UFLOAT_PACK32,    VK_FORMAT_E5B9G9R9_UFLOAT_PACK32,   VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGB9E5F
		{ VK_FORMAT_B8G8R8A8_UNORM,            VK_FORMAT_B8G8R8A8_UNORM,           VK_FORMAT_UNDEFINED,           VK_FORMAT_B8G8R8A8_SRGB,            { $_, $_, $_, $_ } }, // BGRA8
		{ VK_FORMAT_R8G8B8A8_UNORM,            VK_FORMAT_R8G8B8A8_UNORM,           VK_FORMAT_UNDEFINED,           VK_FORMAT_R8G8B8A8_SRGB,            { $_, $_, $_, $_ } }, // RGBA8
		{ VK_FORMAT_R8G8B8A8_SINT,             VK_FORMAT_R8G8B8A8_SINT,            VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA8I
		{ VK_FORMAT_R8G8B8A8_UINT,             VK_FORMAT_R8G8B8A8_UINT,            VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA8U
		{ VK_FORMAT_R8G8B8A8_SNORM,            VK_FORMAT_R8G8B8A8_SNORM,           VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA8S
		{ VK_FORMAT_R16G16B16A16_UNORM,        VK_FORMAT_R16G16B16A16_UNORM,       VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA16
		{ VK_FORMAT_R16G16B16A16_SINT,         VK_FORMAT_R16G16B16A16_SINT,        VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA16I
		{ VK_FORMAT_R16G16B16A16_UINT,         VK_FORMAT_R16G16B16A16_UINT,        VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA16U
		{ VK_FORMAT_R16G16B16A16_SFLOAT,       VK_FORMAT_R16G16B16A16_SFLOAT,      VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA16F
		{ VK_FORMAT_R16G16B16A16_SNORM,        VK_FORMAT_R16G16B16A16_SNORM,       VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA16S
		{ VK_FORMAT_R32G32B32A32_SINT,         VK_FORMAT_R32G32B32A32_SINT,        VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA32I
		{ VK_FORMAT_R32G32B32A32_UINT,         VK_FORMAT_R32G32B32A32_UINT,        VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA32U
		{ VK_FORMAT_R32G32B32A32_SFLOAT,       VK_FORMAT_R32G32B32A32_SFLOAT,      VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGBA32F
		{ VK_FORMAT_R5G6B5_UNORM_PACK16,       VK_FORMAT_R5G6B5_UNORM_PACK16,      VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // B5G6R5
		{ VK_FORMAT_B5G6R5_UNORM_PACK16,       VK_FORMAT_B5G6R5_UNORM_PACK16,      VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // R5G6B5
		{ VK_FORMAT_B4G4R4A4_UNORM_PACK16,     VK_FORMAT_B4G4R4A4_UNORM_PACK16,    VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $G, $R, $A, $B } }, // BGRA4
		{ VK_FORMAT_R4G4B4A4_UNORM_PACK16,     VK_FORMAT_R4G4B4A4_UNORM_PACK16,    VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $A, $B, $G, $R } }, // RGBA4
		{ VK_FORMAT_A1R5G5B5_UNORM_PACK16,     VK_FORMAT_A1R5G5B5_UNORM_PACK16,    VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // BGR5A1
		{ VK_FORMAT_A1R5G5B5_UNORM_PACK16,     VK_FORMAT_A1R5G5B5_UNORM_PACK16,    VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $B, $G, $R, $A } }, // RGB5A1
		{ VK_FORMAT_A2B10G10R10_UNORM_PACK32,  VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGB10A2
		{ VK_FORMAT_A2B10G10R10_UINT_PACK32,   VK_FORMAT_A2B10G10R10_UINT_PACK32,  VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RGB10A2U
		{ VK_FORMAT_B10G11R11_UFLOAT_PACK32,   VK_FORMAT_B10G11R11_UFLOAT_PACK32,  VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // RG11B10F
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_UNDEFINED,                VK_FORMAT_UNDEFINED,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // UnknownDepth
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R16_UNORM,                VK_FORMAT_D16_UNORM,           VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D16
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R32_SFLOAT,               VK_FORMAT_D32_SFLOAT_S8_UINT,  VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D24
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R32_SFLOAT,               VK_FORMAT_D32_SFLOAT_S8_UINT,  VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D24S8
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R32_SFLOAT,               VK_FORMAT_D32_SFLOAT_S8_UINT,  VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D32
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R32_SFLOAT,               VK_FORMAT_D32_SFLOAT,          VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D16F
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R32_SFLOAT,               VK_FORMAT_D32_SFLOAT,          VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D24F
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R32_SFLOAT,               VK_FORMAT_D32_SFLOAT,          VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D32F
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R32_SFLOAT,               VK_FORMAT_D32_SFLOAT_S8_UINT,  VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D32FS8
		{ VK_FORMAT_UNDEFINED,                 VK_FORMAT_R8_UINT,                  VK_FORMAT_S8_UINT,             VK_FORMAT_UNDEFINED,                { $_, $_, $_, $_ } }, // D0S8
#undef $_
#undef $0
#undef $1
#undef $R
#undef $G
#undef $B
#undef $A
	};
	static_assert(TextureFormat::Count == BX_COUNTOF(s_textureFormat) );

	struct ImageTest
	{
		VkImageType        type;
		VkImageUsageFlags  usage;
		VkImageCreateFlags flags;
		uint32_t           formatCaps[2];
	};

	static const ImageTest s_imageTest[] =
	{
		{ VK_IMAGE_TYPE_2D, VK_IMAGE_USAGE_SAMPLED_BIT,                  0,                                   { BGFX_CAPS_FORMAT_TEXTURE_2D,          BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB   } },
		{ VK_IMAGE_TYPE_3D, VK_IMAGE_USAGE_SAMPLED_BIT,                  0,                                   { BGFX_CAPS_FORMAT_TEXTURE_3D,          BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB   } },
		{ VK_IMAGE_TYPE_2D, VK_IMAGE_USAGE_SAMPLED_BIT,                  VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT, { BGFX_CAPS_FORMAT_TEXTURE_CUBE,        BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB } },
		{ VK_IMAGE_TYPE_2D, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,         0,                                   { BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER, 0                                  } },
		{ VK_IMAGE_TYPE_2D, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 0,                                   { BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER, 0                                  } },
		{ VK_IMAGE_TYPE_2D, VK_IMAGE_USAGE_STORAGE_BIT,                  0,                                   { BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ,  0                                  } },
		{ VK_IMAGE_TYPE_2D, VK_IMAGE_USAGE_STORAGE_BIT,                  0,                                   { BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE, 0                                  } },
	};

	struct LayerInfo
	{
		bool m_supported;
		bool m_initialize;
	};

	struct Layer
	{
		enum Enum
		{
			VK_LAYER_KHRONOS_validation,
			VK_LAYER_LUNARG_standard_validation,

			Count
		};

		const char* m_name;
		uint32_t m_minVersion;
		LayerInfo m_instance;
		LayerInfo m_device;
	};

	// Layer registry
	//
	static Layer s_layer[] =
	{
		{ "VK_LAYER_KHRONOS_validation",         1, { false, false }, { false, false } },
		{ "VK_LAYER_LUNARG_standard_validation", 1, { false, false }, { false, false } },
		{ "",                                    0, { false, false }, { false, false } },
	};
	static_assert(Layer::Count == BX_COUNTOF(s_layer)-1);

	void updateLayer(const char* _name, uint32_t _version, bool _instanceLayer)
	{
		bx::StringView layerName(_name);

		for (uint32_t ii = 0; ii < Layer::Count; ++ii)
		{
			Layer& layer = s_layer[ii];
			LayerInfo& layerInfo = _instanceLayer
				? layer.m_instance
				: layer.m_device
				;

			if (!layerInfo.m_supported && layerInfo.m_initialize)
			{
				if (       0 == bx::strCmp(layerName, layer.m_name)
				&&  _version >= layer.m_minVersion)
				{
					layerInfo.m_supported = true;
					break;
				}
			}
		}
	}

	struct Extension
	{
		enum Enum
		{
			EXT_conservative_rasterization,
			EXT_custom_border_color,
			EXT_debug_report,
			EXT_debug_utils,
			EXT_line_rasterization,
			EXT_memory_budget,
			EXT_shader_viewport_index_layer,
			EXT_surface_maintenance1,
			EXT_swapchain_colorspace,
			EXT_swapchain_maintenance1,
			EXT_validation_features,
			KHR_16bit_storage,
			KHR_create_renderpass2,
			KHR_depth_stencil_resolve,
			KHR_draw_indirect_count,
			KHR_fragment_shading_rate,
			KHR_get_physical_device_properties2,
			KHR_get_surface_capabilities2,
			KHR_present_id,
			KHR_shader_float16_int8,
			KHR_surface_maintenance1,
			KHR_swapchain_maintenance1,
			KHR_video_queue,
			KHR_video_decode_queue,
			KHR_video_decode_h264,
			KHR_video_decode_h265,
			KHR_video_decode_av1,
			KHR_video_decode_vp9,
			NV_low_latency2,

#	if BX_PLATFORM_ANDROID
			ANDROID_external_memory_android_hardware_buffer,
			EXT_queue_family_foreign,
			KHR_android_surface,
#	elif BX_PLATFORM_LINUX
			KHR_wayland_surface,
			KHR_xlib_surface,
			KHR_xcb_surface,
#	elif BX_PLATFORM_WINDOWS
			KHR_win32_surface,
#	elif BX_PLATFORM_OSX
			MVK_macos_surface,
#	elif BX_PLATFORM_NX
			NN_vi_surface,
#	endif

			Count
		};

		const char* m_name;
		uint32_t    m_minVersion;
		bool        m_instanceExt;
		bool        m_supported;
		bool        m_initialize;
		Layer::Enum m_layer;
	};

	// Extension registry
	//
	static Extension s_extension[] =
	{
		{ "VK_EXT_conservative_rasterization",                  1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_custom_border_color",                         1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_debug_report",                                1, false, false, false,                                                         Layer::Count },
		{ "VK_EXT_debug_utils",                                 1, false, false, BGFX_CONFIG_DEBUG_OBJECT_NAME || BGFX_CONFIG_DEBUG_ANNOTATION, Layer::Count },
		{ "VK_EXT_line_rasterization",                          1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_memory_budget",                               1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_shader_viewport_index_layer",                 1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_surface_maintenance1",                        1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_swapchain_colorspace",                        1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_swapchain_maintenance1",                      1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_validation_features",                         1, false, false, false,                                                         Layer::VK_LAYER_KHRONOS_validation },
		{ "VK_KHR_16bit_storage",                               1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_create_renderpass2",                          1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_depth_stencil_resolve",                       1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_draw_indirect_count",                         1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_fragment_shading_rate",                       1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_get_physical_device_properties2",             1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_get_surface_capabilities2",                   1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_present_id",                                  1, false, false, false,                                                         Layer::Count },
		{ "VK_KHR_shader_float16_int8",                         1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_surface_maintenance1",                        1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_swapchain_maintenance1",                      1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_video_queue",                                 1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_video_decode_queue",                          1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_video_decode_h264",                           1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_video_decode_h265",                           1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_video_decode_av1",                            1, false, false, true,                                                          Layer::Count },
		{ "VK_KHR_video_decode_vp9",                            1, false, false, true,                                                          Layer::Count },
		{ "VK_NV_low_latency2",                                 2, false, false, false,                                                         Layer::Count },
#	if BX_PLATFORM_ANDROID
		{ "VK_ANDROID_external_memory_android_hardware_buffer", 1, false, false, true,                                                          Layer::Count },
		{ "VK_EXT_queue_family_foreign",                        1, false, false, true,                                                          Layer::Count },
		{ VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,                1, false, false, true,                                                          Layer::Count },
#	elif BX_PLATFORM_LINUX
		{ VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME,                1, false, false, true,                                                          Layer::Count },
		{ VK_KHR_XLIB_SURFACE_EXTENSION_NAME,                   1, false, false, true,                                                          Layer::Count },
		{ VK_KHR_XCB_SURFACE_EXTENSION_NAME,                    1, false, false, true,                                                          Layer::Count },
#	elif BX_PLATFORM_WINDOWS
		{ VK_KHR_WIN32_SURFACE_EXTENSION_NAME,                  1, false, false, true,                                                          Layer::Count },
#	elif BX_PLATFORM_OSX
		{ VK_MVK_MACOS_SURFACE_EXTENSION_NAME,                  1, false, false, true,                                                          Layer::Count },
#	elif BX_PLATFORM_NX
		{ VK_NN_VI_SURFACE_EXTENSION_NAME,                      1, false, false, true,                                                          Layer::Count },
#	endif
	};
	static_assert(Extension::Count == BX_COUNTOF(s_extension) );

	bool updateExtension(const char* _name, uint32_t _version, bool _instanceExt, Extension _extensions[Extension::Count])
	{
		bool supported = false;
		if constexpr (BX_ENABLED(BGFX_CONFIG_RENDERER_USE_EXTENSIONS) )
		{
			const bx::StringView ext(_name);
			for (uint32_t ii = 0; ii < Extension::Count; ++ii)
			{
				Extension& extension = _extensions[ii];
				const LayerInfo& layerInfo = _instanceExt
					? s_layer[extension.m_layer].m_instance
					: s_layer[extension.m_layer].m_device
					;

				if (!extension.m_supported
				&&   extension.m_initialize
				&&  (extension.m_layer == Layer::Count || layerInfo.m_supported) )
				{
					if (       0 == bx::strCmp(ext, extension.m_name)
					&&  _version >= extension.m_minVersion)
					{
						extension.m_supported   = true;
						extension.m_instanceExt = _instanceExt;
						supported = true;
						break;
					}
				}
			}
		}

		return supported;
	}

	static bool wsiSurfaceSupported()
	{
#if BX_PLATFORM_WINDOWS
		return s_extension[Extension::KHR_win32_surface].m_supported;
#elif BX_PLATFORM_ANDROID
		return s_extension[Extension::KHR_android_surface].m_supported;
#elif BX_PLATFORM_LINUX
		return false
			|| s_extension[Extension::KHR_wayland_surface].m_supported
			|| s_extension[Extension::KHR_xlib_surface   ].m_supported
			|| s_extension[Extension::KHR_xcb_surface    ].m_supported
			;
#elif BX_PLATFORM_OSX
		return s_extension[Extension::MVK_macos_surface].m_supported;
#elif BX_PLATFORM_NX
		return s_extension[Extension::NN_vi_surface].m_supported;
#else
		return false;
#endif // BX_PLATFORM_*
	}

	static const VkFormat s_attribType[][4][2] =
	{
		{ // Int8
			{ VK_FORMAT_R8_SINT,                 VK_FORMAT_R8_SNORM                 },
			{ VK_FORMAT_R8G8_SINT,               VK_FORMAT_R8G8_SNORM               },
			{ VK_FORMAT_R8G8B8A8_SINT,           VK_FORMAT_R8G8B8A8_SNORM           },
			{ VK_FORMAT_R8G8B8A8_SINT,           VK_FORMAT_R8G8B8A8_SNORM           },
		},
		{ // Uint8
			{ VK_FORMAT_R8_UINT,                 VK_FORMAT_R8_UNORM                 },
			{ VK_FORMAT_R8G8_UINT,               VK_FORMAT_R8G8_UNORM               },
			{ VK_FORMAT_R8G8B8A8_UINT,           VK_FORMAT_R8G8B8A8_UNORM           },
			{ VK_FORMAT_R8G8B8A8_UINT,           VK_FORMAT_R8G8B8A8_UNORM           },
		},
		{ // Uint10
			{ VK_FORMAT_A2B10G10R10_UINT_PACK32, VK_FORMAT_A2B10G10R10_UNORM_PACK32 },
			{ VK_FORMAT_A2B10G10R10_UINT_PACK32, VK_FORMAT_A2B10G10R10_UNORM_PACK32 },
			{ VK_FORMAT_A2B10G10R10_UINT_PACK32, VK_FORMAT_A2B10G10R10_UNORM_PACK32 },
			{ VK_FORMAT_A2B10G10R10_UINT_PACK32, VK_FORMAT_A2B10G10R10_UNORM_PACK32 },
		},
		{ // Int16
			{ VK_FORMAT_R16_SINT,                VK_FORMAT_R16_SNORM                },
			{ VK_FORMAT_R16G16_SINT,             VK_FORMAT_R16G16_SNORM             },
			{ VK_FORMAT_R16G16B16_SINT,          VK_FORMAT_R16G16B16_SNORM          },
			{ VK_FORMAT_R16G16B16A16_SINT,       VK_FORMAT_R16G16B16A16_SNORM       },
		},
		{ // Uint16
			{ VK_FORMAT_R16_UINT,                VK_FORMAT_R16_UNORM                },
			{ VK_FORMAT_R16G16_UINT,             VK_FORMAT_R16G16_UNORM             },
			{ VK_FORMAT_R16G16B16_UINT,          VK_FORMAT_R16G16B16_UNORM          },
			{ VK_FORMAT_R16G16B16A16_UINT,       VK_FORMAT_R16G16B16A16_UNORM       },
		},
		{ // Half
			{ VK_FORMAT_R16_SFLOAT,              VK_FORMAT_R16_SFLOAT               },
			{ VK_FORMAT_R16G16_SFLOAT,           VK_FORMAT_R16G16_SFLOAT            },
			{ VK_FORMAT_R16G16B16_SFLOAT,        VK_FORMAT_R16G16B16_SFLOAT         },
			{ VK_FORMAT_R16G16B16A16_SFLOAT,     VK_FORMAT_R16G16B16A16_SFLOAT      },
		},
		{ // Float
			{ VK_FORMAT_R32_SFLOAT,              VK_FORMAT_R32_SFLOAT               },
			{ VK_FORMAT_R32G32_SFLOAT,           VK_FORMAT_R32G32_SFLOAT            },
			{ VK_FORMAT_R32G32B32_SFLOAT,        VK_FORMAT_R32G32B32_SFLOAT         },
			{ VK_FORMAT_R32G32B32A32_SFLOAT,     VK_FORMAT_R32G32B32A32_SFLOAT      },
		},
		{ // Int32 (32-bit integers can't be normalized; both slots are the SINT format)
			{ VK_FORMAT_R32_SINT,                VK_FORMAT_R32_SINT                 },
			{ VK_FORMAT_R32G32_SINT,             VK_FORMAT_R32G32_SINT              },
			{ VK_FORMAT_R32G32B32_SINT,          VK_FORMAT_R32G32B32_SINT           },
			{ VK_FORMAT_R32G32B32A32_SINT,       VK_FORMAT_R32G32B32A32_SINT        },
		},
		{ // Uint32
			{ VK_FORMAT_R32_UINT,                VK_FORMAT_R32_UINT                 },
			{ VK_FORMAT_R32G32_UINT,             VK_FORMAT_R32G32_UINT              },
			{ VK_FORMAT_R32G32B32_UINT,          VK_FORMAT_R32G32B32_UINT           },
			{ VK_FORMAT_R32G32B32A32_UINT,       VK_FORMAT_R32G32B32A32_UINT        },
		},
	};
	static_assert(AttribType::Count == BX_COUNTOF(s_attribType) );

	void fillVertexLayout(const ShaderVK* _vsh, VkPipelineVertexInputStateCreateInfo& _vertexInputState, const VertexLayout& _layout)
	{
		uint32_t numBindings = _vertexInputState.vertexBindingDescriptionCount;
		uint32_t numAttribs  = _vertexInputState.vertexAttributeDescriptionCount;
		VkVertexInputBindingDescription*   inputBinding = const_cast<VkVertexInputBindingDescription*>(_vertexInputState.pVertexBindingDescriptions + numBindings);
		VkVertexInputAttributeDescription* inputAttrib  = const_cast<VkVertexInputAttributeDescription*>(_vertexInputState.pVertexAttributeDescriptions + numAttribs);

		inputBinding->binding   = numBindings;
		inputBinding->stride    = _layout.m_stride;
		inputBinding->inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

		for (uint32_t attr = 0; attr < Attrib::Count; ++attr)
		{
			if (UINT16_MAX != _layout.m_attributes[attr])
			{
				inputAttrib->location = _vsh->m_attrRemap[attr];
				inputAttrib->binding  = numBindings;

				uint8_t num;
				AttribType::Enum type;
				bool normalized;
				bool asInt;
				_layout.decode(Attrib::Enum(attr), num, type, normalized, asInt);
				inputAttrib->format = s_attribType[type][num-1][normalized];
				inputAttrib->offset = _layout.m_offset[attr];

				++inputAttrib;
				++numAttribs;
			}
		}

		_vertexInputState.vertexBindingDescriptionCount   = numBindings + 1;
		_vertexInputState.vertexAttributeDescriptionCount = numAttribs;
	}

	void fillInstanceBinding(const ShaderVK* _vsh, VkPipelineVertexInputStateCreateInfo& _vertexInputState, uint32_t _numInstanceData)
	{
		uint32_t numBindings = _vertexInputState.vertexBindingDescriptionCount;
		uint32_t numAttribs  = _vertexInputState.vertexAttributeDescriptionCount;
		VkVertexInputBindingDescription*   inputBinding = const_cast<VkVertexInputBindingDescription  *>(_vertexInputState.pVertexBindingDescriptions   + numBindings);
		VkVertexInputAttributeDescription* inputAttrib  = const_cast<VkVertexInputAttributeDescription*>(_vertexInputState.pVertexAttributeDescriptions + numAttribs);

		inputBinding->binding   = numBindings;
		inputBinding->stride    = _numInstanceData * 16;
		inputBinding->inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;

		const uint32_t numInstanceData = bx::min<uint32_t>(_numInstanceData, BX_COUNTOF(_vsh->m_instanceLocation) );

		for (uint32_t inst = 0; inst < numInstanceData; ++inst)
		{
			const uint8_t location = _vsh->m_instanceLocation[inst];

			if (UINT8_MAX == location)
			{
				continue;
			}

			inputAttrib->location = location;
			inputAttrib->binding  = numBindings;
			inputAttrib->format   = VK_FORMAT_R32G32B32A32_SFLOAT;
			inputAttrib->offset   = inst * 16;

			++numAttribs;
			++inputAttrib;
		}

		_vertexInputState.vertexBindingDescriptionCount   = numBindings + 1;
		_vertexInputState.vertexAttributeDescriptionCount = numAttribs;
	}

	static const char* s_deviceTypeName[] =
	{
		"Other",
		"Integrated GPU",
		"Discrete GPU",
		"Virtual GPU",
		"CPU",

		"Unknown?!"
	};

	const char* getName(VkPhysicalDeviceType _type)
	{
		return s_deviceTypeName[bx::min<int32_t>(_type, BX_COUNTOF(s_deviceTypeName)-1 )];
	}

	static const char* s_allocScopeName[] =
	{
		"vkCommand",
		"vkObject",
		"vkCache",
		"vkDevice",
		"vkInstance",
	};
	static_assert(VK_SYSTEM_ALLOCATION_SCOPE_INSTANCE == BX_COUNTOF(s_allocScopeName)-1);

	constexpr size_t kMinAlignment = 16;

	static void* VKAPI_PTR allocationFunction(void* _userData, size_t _size, size_t _alignment, VkSystemAllocationScope _allocationScope)
	{
		bx::AllocatorI* allocator = (bx::AllocatorI*)_userData;
		return bx::alignedAlloc(allocator, _size, bx::max(kMinAlignment, _alignment), bx::Location(s_allocScopeName[_allocationScope], 0) );
	}

	static void* VKAPI_PTR reallocationFunction(void* _userData, void* _ptr, size_t _size, size_t _alignment, VkSystemAllocationScope _allocationScope)
	{
		bx::AllocatorI* allocator = (bx::AllocatorI*)_userData;

		BX_UNUSED(_userData);
		if (0 == _size)
		{
			bx::alignedFree(allocator, _ptr, 0);
			return NULL;
		}

		return bx::alignedRealloc(allocator, _ptr, _size, bx::max(kMinAlignment, _alignment), bx::Location(s_allocScopeName[_allocationScope], 0) );
	}

	static void VKAPI_PTR freeFunction(void* _userData, void* _ptr)
	{
		if (NULL == _ptr)
		{
			return;
		}

		bx::AllocatorI* allocator = (bx::AllocatorI*)_userData;
		bx::alignedFree(allocator, _ptr, kMinAlignment);
	}

	static void VKAPI_PTR internalAllocationNotification(void* _userData, size_t _size, VkInternalAllocationType _allocationType, VkSystemAllocationScope _allocationScope)
	{
		BX_UNUSED(_userData, _size, _allocationType, _allocationScope);
	}

	static void VKAPI_PTR internalFreeNotification(void* _userData, size_t _size, VkInternalAllocationType _allocationType, VkSystemAllocationScope _allocationScope)
	{
		BX_UNUSED(_userData, _size, _allocationType, _allocationScope);
	}

	[[maybe_unused]] static VkAllocationCallbacks s_allocationCb =
	{
		NULL,
		allocationFunction,
		reallocationFunction,
		freeFunction,
		internalAllocationNotification,
		internalFreeNotification,
	};

	VkResult VKAPI_PTR stubSetDebugUtilsObjectNameEXT(VkDevice _device, const VkDebugUtilsObjectNameInfoEXT* _nameInfo)
	{
		BX_UNUSED(_device, _nameInfo);
		return VK_SUCCESS;
	}

	void VKAPI_PTR stubCmdInsertDebugUtilsLabelEXT(VkCommandBuffer _commandBuffer, const VkDebugUtilsLabelEXT* _labelInfo)
	{
		BX_UNUSED(_commandBuffer, _labelInfo);
	}

	void VKAPI_PTR stubCmdBeginDebugUtilsLabelEXT(VkCommandBuffer _commandBuffer, const VkDebugUtilsLabelEXT* _labelInfo)
	{
		BX_UNUSED(_commandBuffer, _labelInfo);
	}

	void VKAPI_PTR stubCmdEndDebugUtilsLabelEXT(VkCommandBuffer _commandBuffer)
	{
		BX_UNUSED(_commandBuffer);
	}

	static const char* s_debugReportObjectType[] =
	{
		"Unknown",
		"Instance",
		"PhysicalDevice",
		"Device",
		"Queue",
		"Semaphore",
		"CommandBuffer",
		"Fence",
		"DeviceMemory",
		"Buffer",
		"Image",
		"Event",
		"QueryPool",
		"BufferView",
		"ImageView",
		"ShaderModule",
		"PipelineCache",
		"PipelineLayout",
		"RenderPass",
		"Pipeline",
		"DescriptorSetLayout",
		"Sampler",
		"DescriptorPool",
		"DescriptorSet",
		"Framebuffer",
		"CommandPool",
		"SurfaceKHR",
		"SwapchainKHR",
		"DebugReport",
	};

	VkBool32 VKAPI_PTR debugReportCb(
		  VkDebugReportFlagsEXT _flags
		, VkDebugReportObjectTypeEXT _objectType
		, uint64_t _object
		, size_t _location
		, int32_t _messageCode
		, const char* _layerPrefix
		, const char* _message
		, void* _userData
		)
	{
		BX_UNUSED(_flags, _objectType, _object, _location, _messageCode, _layerPrefix, _message, _userData, s_debugReportObjectType);

		// For more info about 'VUID-VkSwapchainCreateInfoKHR-imageExtent-01274'
		// check https://github.com/KhronosGroup/Vulkan-Docs/issues/1144
		if (!bx::strFind(_message, "PointSizeMissing").isEmpty()
		||  !bx::strFind(_message, "SwapchainTooManyImages").isEmpty()
		||  !bx::strFind(_message, "SwapchainImageNotAcquired").isEmpty()
		||  !bx::strFind(_message, "VUID-VkSwapchainCreateInfoKHR-imageExtent-01274").isEmpty() )
		{
			return VK_FALSE;
		}

		BX_TRACE("%c%c%c%c%c %19s, %s, %d: %s"
			, 0 != (_flags & VK_DEBUG_REPORT_INFORMATION_BIT_EXT        ) ? 'I' : '-'
			, 0 != (_flags & VK_DEBUG_REPORT_WARNING_BIT_EXT            ) ? 'W' : '-'
			, 0 != (_flags & VK_DEBUG_REPORT_PERFORMANCE_WARNING_BIT_EXT) ? 'P' : '-'
			, 0 != (_flags & VK_DEBUG_REPORT_ERROR_BIT_EXT              ) ? 'E' : '-'
			, 0 != (_flags & VK_DEBUG_REPORT_DEBUG_BIT_EXT              ) ? 'D' : '-'
			, s_debugReportObjectType[_objectType]
			, _layerPrefix
			, _messageCode
			, _message
			);

		return VK_FALSE;
	}

	VkResult enumerateLayerProperties(VkPhysicalDevice _physicalDevice, uint32_t* _propertyCount, VkLayerProperties* _properties)
	{
		return (VK_NULL_HANDLE == _physicalDevice)
			? vkEnumerateInstanceLayerProperties(_propertyCount, _properties)
			: vkEnumerateDeviceLayerProperties(_physicalDevice, _propertyCount, _properties)
			;
	}

	VkResult enumerateExtensionProperties(VkPhysicalDevice _physicalDevice, const char* _layerName, uint32_t* _propertyCount, VkExtensionProperties* _properties)
	{
		return (VK_NULL_HANDLE == _physicalDevice)
			? vkEnumerateInstanceExtensionProperties(_layerName, _propertyCount, _properties)
			: vkEnumerateDeviceExtensionProperties(_physicalDevice, _layerName, _propertyCount, _properties)
			;
	}

	void dumpExtensions(VkPhysicalDevice _physicalDevice, Extension _extensions[Extension::Count])
	{
		{ // Global extensions.
			uint32_t numExtensionProperties;
			VkResult result = enumerateExtensionProperties(_physicalDevice
				, NULL
				, &numExtensionProperties
				, NULL
				);

			if (VK_SUCCESS == result
			&&  0 < numExtensionProperties)
			{
				VkExtensionProperties* extensionProperties = (VkExtensionProperties*)bx::allocPtr(g_allocatorBlk, numExtensionProperties * sizeof(VkExtensionProperties) );
				result = enumerateExtensionProperties(_physicalDevice
					, NULL
					, &numExtensionProperties
					, extensionProperties
					);

				BX_TRACE("Global extensions (%d):"
					, numExtensionProperties
					);

				for (uint32_t extension = 0; extension < numExtensionProperties; ++extension)
				{
					bool supported = updateExtension(
						  extensionProperties[extension].extensionName
						, extensionProperties[extension].specVersion
						, VK_NULL_HANDLE == _physicalDevice
						, _extensions
						);

					BX_TRACE("\tv%-3d %s%s"
						, extensionProperties[extension].specVersion
						, extensionProperties[extension].extensionName
						, supported ? " (supported)" : ""
						);

					BX_UNUSED(supported);
				}

				bx::freePtr(extensionProperties);
			}
		}

		// Layer extensions.
		uint32_t numLayerProperties;
		VkResult result = enumerateLayerProperties(_physicalDevice, &numLayerProperties, NULL);

		if (VK_SUCCESS == result
		&&  0 < numLayerProperties)
		{
			VkLayerProperties* layerProperties = (VkLayerProperties*)bx::allocPtr(g_allocatorBlk, numLayerProperties * sizeof(VkLayerProperties) );
			result = enumerateLayerProperties(_physicalDevice, &numLayerProperties, layerProperties);

			char indent = VK_NULL_HANDLE == _physicalDevice ? '\0' : '\t';
			BX_UNUSED(indent);

			BX_TRACE("%cLayer extensions (%d):"
				, indent
				, numLayerProperties
				);
			for (uint32_t layer = 0; layer < numLayerProperties; ++layer)
			{
				updateLayer(
					  layerProperties[layer].layerName
					, layerProperties[layer].implementationVersion
					, VK_NULL_HANDLE == _physicalDevice
					);

				BX_TRACE("%c\t%s (s: 0x%08x, i: 0x%08x), %s"
					, indent
					, layerProperties[layer].layerName
					, layerProperties[layer].specVersion
					, layerProperties[layer].implementationVersion
					, layerProperties[layer].description
					);

				uint32_t numExtensionProperties;
				result = enumerateExtensionProperties(_physicalDevice
					, layerProperties[layer].layerName
					, &numExtensionProperties
					, NULL
					);

				if (VK_SUCCESS == result
				&&  0 < numExtensionProperties)
				{
					VkExtensionProperties* extensionProperties = (VkExtensionProperties*)bx::allocPtr(g_allocatorBlk, numExtensionProperties * sizeof(VkExtensionProperties) );
					result = enumerateExtensionProperties(_physicalDevice
						, layerProperties[layer].layerName
						, &numExtensionProperties
						, extensionProperties
						);

					for (uint32_t extension = 0; extension < numExtensionProperties; ++extension)
					{
						const bool supported = updateExtension(
							  extensionProperties[extension].extensionName
							, extensionProperties[extension].specVersion
							, VK_NULL_HANDLE == _physicalDevice
							, _extensions
							);

						BX_TRACE("%c\t\t%s (s: 0x%08x)"
							, indent
							, extensionProperties[extension].extensionName
							, extensionProperties[extension].specVersion
							, supported ? " (supported)" : ""
							);

						BX_UNUSED(supported);
					}

					bx::freePtr(extensionProperties);
				}
			}

			bx::freePtr(layerProperties);
		}
	}

	const char* getName(VkResult _result)
	{
		switch (_result)
		{
#define VKENUM(_ty) case _ty: return #_ty
			VKENUM(VK_SUCCESS);
			VKENUM(VK_NOT_READY);
			VKENUM(VK_TIMEOUT);
			VKENUM(VK_EVENT_SET);
			VKENUM(VK_EVENT_RESET);
			VKENUM(VK_INCOMPLETE);
			VKENUM(VK_ERROR_OUT_OF_HOST_MEMORY);
			VKENUM(VK_ERROR_OUT_OF_DEVICE_MEMORY);
			VKENUM(VK_ERROR_INITIALIZATION_FAILED);
			VKENUM(VK_ERROR_DEVICE_LOST);
			VKENUM(VK_ERROR_MEMORY_MAP_FAILED);
			VKENUM(VK_ERROR_LAYER_NOT_PRESENT);
			VKENUM(VK_ERROR_EXTENSION_NOT_PRESENT);
			VKENUM(VK_ERROR_FEATURE_NOT_PRESENT);
			VKENUM(VK_ERROR_INCOMPATIBLE_DRIVER);
			VKENUM(VK_ERROR_TOO_MANY_OBJECTS);
			VKENUM(VK_ERROR_FORMAT_NOT_SUPPORTED);
			VKENUM(VK_ERROR_FRAGMENTED_POOL);
			VKENUM(VK_ERROR_UNKNOWN);
			VKENUM(VK_ERROR_VALIDATION_FAILED);
			VKENUM(VK_ERROR_OUT_OF_POOL_MEMORY);
			VKENUM(VK_ERROR_INVALID_EXTERNAL_HANDLE);
			VKENUM(VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS);
			VKENUM(VK_ERROR_FRAGMENTATION);
			VKENUM(VK_PIPELINE_COMPILE_REQUIRED);
			VKENUM(VK_ERROR_NOT_PERMITTED);
			VKENUM(VK_ERROR_SURFACE_LOST_KHR);
			VKENUM(VK_ERROR_NATIVE_WINDOW_IN_USE_KHR);
			VKENUM(VK_SUBOPTIMAL_KHR);
			VKENUM(VK_ERROR_OUT_OF_DATE_KHR);
			VKENUM(VK_ERROR_INCOMPATIBLE_DISPLAY_KHR);
#undef VKENUM
			default: break;
		}

		BX_WARN(false, "Unknown VkResult? %x", _result);
		return "<VkResult?>";
	}

	template<typename Ty>
	constexpr VkObjectType getType();

	template<> constexpr VkObjectType getType<VkBuffer             >() { return VK_OBJECT_TYPE_BUFFER;                }
	template<> constexpr VkObjectType getType<VkCommandPool        >() { return VK_OBJECT_TYPE_COMMAND_POOL;          }
	template<> constexpr VkObjectType getType<VkDescriptorPool     >() { return VK_OBJECT_TYPE_DESCRIPTOR_POOL;       }
	template<> constexpr VkObjectType getType<VkDescriptorSet      >() { return VK_OBJECT_TYPE_DESCRIPTOR_SET;        }
	template<> constexpr VkObjectType getType<VkDescriptorSetLayout>() { return VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT; }
	template<> constexpr VkObjectType getType<VkDeviceMemory       >() { return VK_OBJECT_TYPE_DEVICE_MEMORY;         }
	template<> constexpr VkObjectType getType<VkFence              >() { return VK_OBJECT_TYPE_FENCE;                 }
	template<> constexpr VkObjectType getType<VkFramebuffer        >() { return VK_OBJECT_TYPE_FRAMEBUFFER;           }
	template<> constexpr VkObjectType getType<VkImage              >() { return VK_OBJECT_TYPE_IMAGE;                 }
	template<> constexpr VkObjectType getType<VkImageView          >() { return VK_OBJECT_TYPE_IMAGE_VIEW;            }
	template<> constexpr VkObjectType getType<VkPipeline           >() { return VK_OBJECT_TYPE_PIPELINE;              }
	template<> constexpr VkObjectType getType<VkPipelineCache      >() { return VK_OBJECT_TYPE_PIPELINE_CACHE;        }
	template<> constexpr VkObjectType getType<VkPipelineLayout     >() { return VK_OBJECT_TYPE_PIPELINE_LAYOUT;       }
	template<> constexpr VkObjectType getType<VkQueryPool          >() { return VK_OBJECT_TYPE_QUERY_POOL;            }
	template<> constexpr VkObjectType getType<VkRenderPass         >() { return VK_OBJECT_TYPE_RENDER_PASS;           }
	template<> constexpr VkObjectType getType<VkSampler            >() { return VK_OBJECT_TYPE_SAMPLER;               }
	template<> constexpr VkObjectType getType<VkSemaphore          >() { return VK_OBJECT_TYPE_SEMAPHORE;             }
	template<> constexpr VkObjectType getType<VkShaderModule       >() { return VK_OBJECT_TYPE_SHADER_MODULE;         }
	template<> constexpr VkObjectType getType<VkSurfaceKHR         >() { return VK_OBJECT_TYPE_SURFACE_KHR;           }
	template<> constexpr VkObjectType getType<VkSwapchainKHR       >() { return VK_OBJECT_TYPE_SWAPCHAIN_KHR;         }

	template<typename Ty>
	static BX_NO_INLINE void setDebugObjectName(VkDevice _device, Ty _object, const char* _format, ...)
	{
		if (BX_ENABLED(BGFX_CONFIG_DEBUG_OBJECT_NAME)
		&&  s_extension[Extension::EXT_debug_utils].m_supported)
		{
			char temp[2048];
			va_list argList;
			va_start(argList, _format);
			int32_t size = bx::min<int32_t>(sizeof(temp)-1, bx::vsnprintf(temp, sizeof(temp), _format, argList) );
			va_end(argList);
			temp[size] = '\0';

			VkDebugUtilsObjectNameInfoEXT ni;
			ni.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
			ni.pNext = NULL;
			ni.objectType   = getType<Ty>();
			ni.objectHandle = uint64_t(_object.vk);
			ni.pObjectName  = temp;

			VK_CHECK_W(vkSetDebugUtilsObjectNameEXT(_device, &ni) );
		}
	}

	void setMemoryBarrier(
		  VkCommandBuffer _commandBuffer
		, VkPipelineStageFlags _srcStages
		, VkPipelineStageFlags _dstStages
		)
	{
		VkMemoryBarrier mb;
		mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
		mb.pNext = NULL;
		mb.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
		mb.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;

		vkCmdPipelineBarrier(
			  _commandBuffer
			, _srcStages
			, _dstStages
			, 0
			, 1
			, &mb
			, 0
			, NULL
			, 0
			, NULL
			);
	}

	VkImageLayout getDepthAttachmentLayout(VkImageAspectFlags _aspects, uint8_t _flags)
	{
		const bool hasDepthAspect   = 0 != (_aspects & VK_IMAGE_ASPECT_DEPTH_BIT);
		const bool hasStencilAspect = 0 != (_aspects & VK_IMAGE_ASPECT_STENCIL_BIT);

		const bool readOnlyDepth   = hasDepthAspect   && 0 != (_flags & BGFX_ATTACHMENT_READ_ONLY_DEPTH);
		const bool readOnlyStencil = hasStencilAspect && 0 != (_flags & BGFX_ATTACHMENT_READ_ONLY_STENCIL);

		const bool allReadOnly = true
			&& (!hasDepthAspect   || readOnlyDepth  )
			&& (!hasStencilAspect || readOnlyStencil)
			;

		return allReadOnly
			? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
			: readOnlyDepth
				? VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL
				: readOnlyStencil
					? VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL
					: VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
					;
	}

	bool isReadOnlyDepthStencilLayout(VkImageLayout _layout)
	{
		return false
			|| VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL            == _layout
			|| VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL == _layout
			|| VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL == _layout
			;
	}

	static const VkColorSpaceKHR s_colorSpace[] =
	{
		VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,       // Srgb
		VK_COLOR_SPACE_DISPLAY_P3_NONLINEAR_EXT, // DisplayP3
		VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT, // ScRgb
		VK_COLOR_SPACE_HDR10_ST2084_EXT,         // Bt2100Pq
		VK_COLOR_SPACE_HDR10_HLG_EXT,            // Bt2100Hlg
		VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,       // Count: default
	};
	static_assert(BX_COUNTOF(s_colorSpace) == ColorSpace::Count+1);

	VkColorSpaceKHR getHdr10ColorSpace(TextureFormat::Enum _format)
	{
		return TextureFormat::RGB10A2 == _format ? VK_COLOR_SPACE_HDR10_ST2084_EXT
			:  TextureFormat::RGBA16F == _format ? VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT
			:                                      VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
			;
	}

	void setImageMemoryBarrier(
		  VkCommandBuffer _commandBuffer
		, VkImage _image
		, VkImageAspectFlags _aspectMask
		, VkImageLayout _oldLayout
		, VkImageLayout _newLayout
		, uint32_t _baseMipLevel
		, uint32_t _levelCount
		, uint32_t _baseArrayLayer
		, uint32_t _layerCount
		)
	{
		if (_newLayout == VK_IMAGE_LAYOUT_UNDEFINED
		||  _newLayout == VK_IMAGE_LAYOUT_PREINITIALIZED)
		{
			_newLayout = VK_IMAGE_LAYOUT_GENERAL;
		}

		constexpr VkPipelineStageFlags depthStageMask = 0
			| VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT
			| VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT
			;

		constexpr VkPipelineStageFlags sampledStageMask = 0
			| VK_PIPELINE_STAGE_VERTEX_SHADER_BIT
			| VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
			| VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
			;

		VkPipelineStageFlags srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		VkPipelineStageFlags dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;

		VkAccessFlags srcAccessMask = 0;
		VkAccessFlags dstAccessMask = 0;

		switch (_oldLayout)
		{
		case VK_IMAGE_LAYOUT_UNDEFINED:
			break;

		case VK_IMAGE_LAYOUT_GENERAL:
			srcStageMask  = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
			srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
			break;

		case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
			srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
			break;

		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
			srcStageMask  = depthStageMask;
			srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
			break;

		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
			srcStageMask = depthStageMask | sampledStageMask;
			break;

		case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL:
		case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL:
			srcStageMask  = depthStageMask | sampledStageMask;
			srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
			break;

		case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
			srcStageMask = sampledStageMask;
			break;

		case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
			srcStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
			break;

		case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
			srcStageMask  = VK_PIPELINE_STAGE_TRANSFER_BIT;
			srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			break;

		case VK_IMAGE_LAYOUT_PREINITIALIZED:
			srcStageMask  = VK_PIPELINE_STAGE_HOST_BIT;
			srcAccessMask = VK_ACCESS_HOST_WRITE_BIT;
			break;

		case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
			break;

		default:
			BX_ASSERT(false, "Unknown image layout.");
			break;
		}

		switch (_newLayout)
		{
		case VK_IMAGE_LAYOUT_GENERAL:
			dstStageMask  = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
			dstAccessMask = 0
				| VK_ACCESS_MEMORY_READ_BIT
				| VK_ACCESS_MEMORY_WRITE_BIT
				;
			break;

		case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
			dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			dstAccessMask = 0
				| VK_ACCESS_COLOR_ATTACHMENT_READ_BIT
				| VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
				;
			break;

		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
			dstStageMask  = depthStageMask;
			dstAccessMask = 0
				| VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT
				| VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT
				;
			break;

		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
			dstStageMask  = 0
				| depthStageMask
				| sampledStageMask
				;
			dstAccessMask = 0
				| VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT
				| VK_ACCESS_SHADER_READ_BIT
				| VK_ACCESS_INPUT_ATTACHMENT_READ_BIT
				;
			break;

		case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL:
		case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL:
			dstStageMask  = 0
				| depthStageMask
				| sampledStageMask
				;
			dstAccessMask = 0
				| VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT
				| VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT
				| VK_ACCESS_SHADER_READ_BIT
				| VK_ACCESS_INPUT_ATTACHMENT_READ_BIT
				;
			break;

		case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
			dstStageMask  = sampledStageMask;
			dstAccessMask = 0
				| VK_ACCESS_SHADER_READ_BIT
				| VK_ACCESS_INPUT_ATTACHMENT_READ_BIT
				;
			break;

		case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
			dstStageMask  = VK_PIPELINE_STAGE_TRANSFER_BIT;
			dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
			break;

		case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
			dstStageMask  = VK_PIPELINE_STAGE_TRANSFER_BIT;
			dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			break;

		case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
			// vkQueuePresentKHR performs automatic visibility operations
			break;

		default:
			BX_ASSERT(false, "Unknown image layout.");
			break;
		}

		VkImageMemoryBarrier imb;
		imb.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
		imb.pNext = NULL;
		imb.srcAccessMask = srcAccessMask;
		imb.dstAccessMask = dstAccessMask;
		imb.oldLayout = _oldLayout;
		imb.newLayout = _newLayout;
		imb.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		imb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		imb.image = _image;
		imb.subresourceRange.aspectMask     = _aspectMask;
		imb.subresourceRange.baseMipLevel   = _baseMipLevel;
		imb.subresourceRange.levelCount     = _levelCount;
		imb.subresourceRange.baseArrayLayer = _baseArrayLayer;
		imb.subresourceRange.layerCount     = _layerCount;
		vkCmdPipelineBarrier(
			  _commandBuffer
			, srcStageMask
			, dstStageMask
			, 0
			, 0
			, NULL
			, 0
			, NULL
			, 1
			, &imb
			);
	}

	VkResult createSurface(VkInstance _instance, const VkAllocationCallbacks* _allocatorCb, void* _nwh, void* _ndt, uint32_t _flags, ::VkSurfaceKHR* _surface);

	bool canPresent(VkPhysicalDevice _physicalDevice, VkSurfaceKHR _surface)
	{
		VkQueueFamilyProperties queueFamilyProperties[16];
		uint32_t queueFamilyPropertyCount = BX_COUNTOF(queueFamilyProperties);
		vkGetPhysicalDeviceQueueFamilyProperties(_physicalDevice, &queueFamilyPropertyCount, queueFamilyProperties);

		constexpr VkQueueFlags requiredFlags = 0
			| VK_QUEUE_GRAPHICS_BIT
			| VK_QUEUE_COMPUTE_BIT
			;

		for (uint32_t ii = 0; ii < queueFamilyPropertyCount; ++ii)
		{
			if (requiredFlags == (requiredFlags & queueFamilyProperties[ii].queueFlags) )
			{
				VkBool32 surfaceSupported = VK_FALSE;
				const VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(_physicalDevice, ii, _surface, &surfaceSupported);

				return true
					&& VK_SUCCESS == result
					&& VK_FALSE != surfaceSupported
					;
			}
		}

		return false;
	}

	VkDriverId getDriverId(VkPhysicalDevice _physicalDevice, const VkPhysicalDeviceProperties& _pdp, uint32_t _instanceApiVersion)
	{
		if (true
		&&  NULL != vkGetPhysicalDeviceProperties2KHR
		&&  VK_API_VERSION_1_2 <= _instanceApiVersion
		&&  VK_API_VERSION_1_2 <= _pdp.apiVersion
		   )
		{
			VkPhysicalDeviceDriverProperties driverProperties =
			{
				.sType              = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES,
				.pNext              = NULL,
				.driverID           = VkDriverId(0),
				.driverName         = {},
				.driverInfo         = {},
				.conformanceVersion = {},
			};

			VkPhysicalDeviceProperties2 pdp2 =
			{
				.sType      = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
				.pNext      = &driverProperties,
				.properties = {},
			};

			vkGetPhysicalDeviceProperties2KHR(_physicalDevice, &pdp2);

			return driverProperties.driverID;
		}

		return VkDriverId(0);
	}

	uint32_t getPhysicalDeviceRank(VkPhysicalDevice _physicalDevice, uint32_t _instanceApiVersion, bool _canPresent)
	{
		VkPhysicalDeviceProperties pdp;
		vkGetPhysicalDeviceProperties(_physicalDevice, &pdp);

		const VkDriverId driverId = getDriverId(_physicalDevice, pdp, _instanceApiVersion);

		const bool layered = false
			|| VK_DRIVER_ID_MESA_DOZEN                    == driverId
			|| VK_DRIVER_ID_MESA_VENUS                    == driverId
			|| VK_DRIVER_ID_MESA_GFXSTREAM                == driverId
			|| VK_DRIVER_ID_VULKAN_SC_EMULATION_ON_VULKAN == driverId
			;

		uint32_t rank = 0;

		switch (pdp.deviceType)
		{
		case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:   rank = 0; break;
		case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: rank = 1; break;
		case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:    rank = 2; break;
		case VK_PHYSICAL_DEVICE_TYPE_CPU:            rank = 8; break;
		default:                                     rank = 3; break;
		}

		rank += layered                             ?  4 : 0;
		rank += !_canPresent                        ? 16 : 0;
		rank += VK_API_VERSION_1_1 > pdp.apiVersion ? 32 : 0;

		return rank;
	}

	struct TextureVK;

	struct RendererContextVK : public RendererContextI
	{
		RendererContextVK()
			: m_allocatorCb(NULL)
			, m_memoryLru()
			, m_device(NULL)
			, m_externalDevice(NULL)
			, m_renderDocDll(NULL)
			, m_vulkan1Dll(NULL)
			, m_pipelineMruNum(0)
			, m_pipelineMruNext(0)
			, m_maxAnisotropy(1.0f)
			, m_wireframe(false)
			, m_captureBuffer(VK_NULL_HANDLE)
			, m_captureMemory()
			, m_captureSize(0)
			, m_variableRateShadingSupported(false)
			, m_depthResolveSupported(false)
			, m_lowLatencySupported(false)
		{
			bx::memSet(m_numDescriptorPools, 0, sizeof(m_numDescriptorPools) );
		}

		~RendererContextVK()
		{
		}

		bool init(const Init& _init)
		{
			struct ErrorState
			{
				enum Enum
				{
					Default,
					LoadedVulkan1,
					InstanceCreated,
					DeviceCreated,
					CommandQueueCreated,
					SwapChainCreated,
					DescriptorCreated,
					TimerQueryCreated,
				};
			};

			ErrorState::Enum errorState = ErrorState::Default;

			const bool headless = NULL == _init.swapChain.nwh;

			const void* nextFeatures = NULL;

			VkPhysicalDeviceLineRasterizationFeaturesEXT lineRasterizationFeatures = {};
			VkPhysicalDeviceCustomBorderColorFeaturesEXT customBorderColorFeatures = {};
			VkPhysicalDeviceFragmentShadingRateFeaturesKHR fragmentShadingRate = {};
			VkPhysicalDeviceSwapchainMaintenance1FeaturesEXT swapchainMaintenance1Features = {};
			VkPhysicalDeviceShaderFloat16Int8Features shaderFloat16Int8Features = {};
			VkPhysicalDevice16BitStorageFeatures storage16BitFeatures = {};
			VkPhysicalDeviceTimelineSemaphoreFeatures timelineSemaphoreFeatures = {};
			VkPhysicalDevicePresentIdFeaturesKHR presentIdFeatures = {};
			VkPhysicalDeviceVideoDecodeVP9FeaturesKHR videoDecodeVp9Features = {};
#if BX_PLATFORM_ANDROID
			VkPhysicalDeviceSamplerYcbcrConversionFeatures samplerYcbcrConversionFeatures = {};
#endif // BX_PLATFORM_ANDROID
			VkPhysicalDeviceVulkan12Features vulkan12Features = {};
			bool vulkan12FeaturesChained = false;
			bool shaderOutputLayer       = false;

			m_fbh = BGFX_INVALID_HANDLE;
			m_diagnostics = _init.diagnostics;
			m_readOnlyDepthLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			bx::memSet(&m_mainSwapChain, 0, sizeof(m_mainSwapChain) );

			bool imported = true;
			VkResult result;
			m_globalQueueFamily = UINT32_MAX;
			m_videoDecodeQueueFamily = UINT32_MAX;
			m_videoDecodeQueue = VK_NULL_HANDLE;

			m_lowLatencySupported      = false;
			m_lowLatencyMode           = getLatencyMode(_init.reset);
			m_lowLatencySwapChain      = VK_NULL_HANDLE;
			m_lowLatencySemaphore      = VK_NULL_HANDLE;
			m_lowLatencySemaphoreValue = 0;
			m_lowLatencyPresentId      = 0;

			if (_init.debug
			||  _init.profile)
			{
				m_renderDocDll = loadRenderDoc();
			}

			setGraphicsDebuggerPresent(false
				|| NULL != m_renderDocDll
				|| NULL != findModule("Nvda.Graphics.Interception.dll")
				);

			m_vulkan1Dll = bx::dlopen(
#if BX_PLATFORM_WINDOWS
				"vulkan-1.dll"
#elif BX_PLATFORM_ANDROID
				"libvulkan.so"
#elif BX_PLATFORM_OSX
				"libMoltenVK.dylib"
#else
				"libvulkan.so.1"
#endif // BX_PLATFORM_*
				);

			if (NULL == m_vulkan1Dll)
			{
				BX_TRACE("Init error: Failed to load vulkan dynamic library.");
				goto error;
			}

			errorState = ErrorState::LoadedVulkan1;

			BX_TRACE("Shared library functions:");

#define VK_IMPORT_FUNC(_optional, _func)                                 \
	_func = (PFN_##_func)bx::dlsym(m_vulkan1Dll, #_func);                \
	BX_TRACE("\t%16p %s" #_func, _func, _optional ? "[opt]" : "     ");  \
	imported &= _optional || NULL != _func
VK_IMPORT
#undef VK_IMPORT_FUNC

			if (!imported)
			{
				BX_TRACE("Init error: Failed to load shared library functions.");
				goto error;
			}

			{
				s_layer[Layer::VK_LAYER_LUNARG_standard_validation].m_device.m_initialize   = _init.debug;
				s_layer[Layer::VK_LAYER_LUNARG_standard_validation].m_instance.m_initialize = _init.debug;
				s_layer[Layer::VK_LAYER_KHRONOS_validation        ].m_device.m_initialize   = _init.debug;
				s_layer[Layer::VK_LAYER_KHRONOS_validation        ].m_instance.m_initialize = _init.debug;

				s_extension[Extension::EXT_debug_report].m_initialize = _init.debug;
				s_extension[Extension::EXT_validation_features].m_initialize = true
					&& _init.debug
					&& 0 != (_init.diagnostics & (BGFX_DIAGNOSTIC_GPU_VALIDATION | BGFX_DIAGNOSTIC_SYNC_VALIDATION) )
					;

				s_extension[Extension::EXT_conservative_rasterization ].m_initialize = !!(_init.capabilities & BGFX_CAPS_CONSERVATIVE_RASTER  );
				s_extension[Extension::EXT_shader_viewport_index_layer].m_initialize = !!(_init.capabilities & BGFX_CAPS_VIEWPORT_LAYER_ARRAY );
				s_extension[Extension::KHR_draw_indirect_count        ].m_initialize = !!(_init.capabilities & BGFX_CAPS_DRAW_INDIRECT_COUNT  );
				s_extension[Extension::KHR_fragment_shading_rate      ].m_initialize = !!(_init.capabilities & BGFX_CAPS_VARIABLE_RATE_SHADING);

				// NVIDIA Reflex is Windows only.
				const bool lowLatency = true
					&& BX_ENABLED(BX_PLATFORM_WINDOWS)
					&& 0 != (_init.capabilities & BGFX_CAPS_LOW_LATENCY)
					&& !headless
					&& NULL == g_platformData.context
					;

				s_extension[Extension::KHR_present_id ].m_initialize = lowLatency;
				s_extension[Extension::NV_low_latency2].m_initialize = lowLatency;

				s_extension[Extension::KHR_present_id ].m_supported = false;
				s_extension[Extension::NV_low_latency2].m_supported = false;

				dumpExtensions(VK_NULL_HANDLE, s_extension);

				if (s_layer[Layer::VK_LAYER_KHRONOS_validation].m_device.m_supported
				||  s_layer[Layer::VK_LAYER_KHRONOS_validation].m_instance.m_supported)
				{
					s_layer[Layer::VK_LAYER_LUNARG_standard_validation].m_device.m_supported   = false;
					s_layer[Layer::VK_LAYER_LUNARG_standard_validation].m_instance.m_supported = false;
				}

				uint32_t numEnabledLayers = 0;
				const char* enabledLayer[Layer::Count];

				BX_TRACE("Enabled instance layers:");

				for (uint32_t ii = 0; ii < Layer::Count; ++ii)
				{
					const Layer& layer = s_layer[ii];

					if (layer.m_instance.m_supported
					&&  layer.m_instance.m_initialize)
					{
						enabledLayer[numEnabledLayers++] = layer.m_name;
						BX_TRACE("\t%s", layer.m_name);
					}
				}

				uint32_t numEnabledExtensions = 0;
				const char* enabledExtension[Extension::Count + 1];

				if (!headless
				||  wsiSurfaceSupported() )
				{
					enabledExtension[numEnabledExtensions++] = VK_KHR_SURFACE_EXTENSION_NAME;
				}

				for (uint32_t ii = 0; ii < Extension::Count; ++ii)
				{
					const Extension& extension = s_extension[ii];
					const LayerInfo& layerInfo = s_layer[extension.m_layer].m_instance;

					const bool layerEnabled = false
						|| extension.m_layer == Layer::Count  || (layerInfo.m_supported && layerInfo.m_initialize)
						;

					if (extension.m_supported
					&&  extension.m_initialize
					&&  extension.m_instanceExt
					&&  layerEnabled)
					{
						enabledExtension[numEnabledExtensions++] = extension.m_name;
					}
				}

				BX_TRACE("Enabled instance extensions:");

				for (uint32_t ii = 0; ii < numEnabledExtensions; ++ii)
				{
					BX_TRACE("\t%s", enabledExtension[ii]);
				}

				uint32_t vulkanApiVersionSelector = 0;

				if (NULL != vkEnumerateInstanceVersion)
				{
					result = vkEnumerateInstanceVersion(&vulkanApiVersionSelector);

					if (VK_SUCCESS != result)
					{
						BX_TRACE(
							  "Init error: vkEnumerateInstanceVersion failed %d: %s."
							, result
							, getName(result)
							);
						goto error;
					}
				}

				if (VK_API_VERSION_1_1 > vulkanApiVersionSelector)
				{
					BX_TRACE("Init error: Vulkan 1.1 or newer is required, instance reports %d.%d."
						, VK_API_VERSION_MAJOR(vulkanApiVersionSelector)
						, VK_API_VERSION_MINOR(vulkanApiVersionSelector)
						);
					goto error;
				}

				VkApplicationInfo appInfo;
				appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
				appInfo.pNext = NULL;
				appInfo.pApplicationName   = "bgfx";
				appInfo.applicationVersion = BGFX_API_VERSION;
				appInfo.pEngineName        = "bgfx";
				appInfo.engineVersion      = BGFX_API_VERSION;
				appInfo.apiVersion         = vulkanApiVersionSelector;

				VkInstanceCreateInfo ici;
				ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
				ici.pNext = NULL;
				ici.flags = 0
					| (BX_ENABLED(BX_PLATFORM_OSX) ? VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR : 0)
					;
				ici.pApplicationInfo        = &appInfo;
				ici.enabledLayerCount       = numEnabledLayers;
				ici.ppEnabledLayerNames     = enabledLayer;
				ici.enabledExtensionCount   = numEnabledExtensions;
				ici.ppEnabledExtensionNames = enabledExtension;

				VkValidationFeatureEnableEXT validationFeatureEnable[2];
				uint32_t numValidationFeatureEnable = 0;

				if (0 != (_init.diagnostics & BGFX_DIAGNOSTIC_GPU_VALIDATION) )
				{
					validationFeatureEnable[numValidationFeatureEnable++] = VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT;
				}

				if (0 != (_init.diagnostics & BGFX_DIAGNOSTIC_SYNC_VALIDATION) )
				{
					validationFeatureEnable[numValidationFeatureEnable++] = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
				}

				const VkValidationFeaturesEXT validationFeatures =
				{
					.sType                          = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT,
					.pNext                          = NULL,
					.enabledValidationFeatureCount  = numValidationFeatureEnable,
					.pEnabledValidationFeatures     = validationFeatureEnable,
					.disabledValidationFeatureCount = 0,
					.pDisabledValidationFeatures    = NULL,
				};

				const bool validationFeaturesEnabled = true
					&& s_extension[Extension::EXT_validation_features].m_supported
					&& s_extension[Extension::EXT_validation_features].m_initialize
					&& s_layer[Layer::VK_LAYER_KHRONOS_validation].m_instance.m_supported
					&& s_layer[Layer::VK_LAYER_KHRONOS_validation].m_instance.m_initialize
					;

				BX_WARN(!s_extension[Extension::EXT_validation_features].m_initialize || validationFeaturesEnabled
					, "VK_EXT_validation_features is not available, GPU-assisted and synchronization validation are disabled."
					);

				if (validationFeaturesEnabled)
				{
					ici.pNext = &validationFeatures;
				}

				if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG) )
				{
					// Validation layer is calling freeFunction with pointers that are not allocated
					// via callback mechanism. This is bug in validation layer, and work-around
					// would be to keep track of allocated pointers and ignore those that are not
					// allocated by it.
					//
					// Anyhow we just let VK take care of memory, until they fix the issue...
					//
					// s_allocationCb.pUserData = g_allocator;
					// m_allocatorCb = &s_allocationCb;
					BX_UNUSED(s_allocationCb);
				}

				result = vkCreateInstance(
					  &ici
					, m_allocatorCb
					, &m_instance
					);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Init error: vkCreateInstance failed %d: %s.", result, getName(result) );
					goto error;
				}

				m_instanceApiVersion = vulkanApiVersionSelector;

				BX_TRACE("Instance API version: %d.%d.%d"
					, VK_API_VERSION_MAJOR(m_instanceApiVersion)
					, VK_API_VERSION_MINOR(m_instanceApiVersion)
					, VK_API_VERSION_PATCH(m_instanceApiVersion)
					);
				BX_TRACE("Instance variant: %d", VK_API_VERSION_VARIANT(m_instanceApiVersion) );
			}

			errorState = ErrorState::InstanceCreated;

			BX_TRACE("Instance functions:");

#define VK_IMPORT_INSTANCE_FUNC(_optional, _func)                        \
	_func = (PFN_##_func)vkGetInstanceProcAddr(m_instance, #_func);      \
	BX_TRACE("\t%16p %s " #_func, _func, _optional ? "[opt]" : "     "); \
	imported &= _optional || NULL != _func
VK_IMPORT_INSTANCE
#undef VK_IMPORT_INSTANCE_FUNC

			if (!imported)
			{
				BX_TRACE("Init error: Failed to load instance functions.");
				goto error;
			}

			m_debugReportCallback = VK_NULL_HANDLE;

			if (s_extension[Extension::EXT_debug_report].m_supported)
			{
				VkDebugReportCallbackCreateInfoEXT drcb;
				drcb.sType = VK_STRUCTURE_TYPE_DEBUG_REPORT_CREATE_INFO_EXT;
				drcb.pNext = NULL;
				drcb.pfnCallback = debugReportCb;
				drcb.pUserData   = NULL;
				drcb.flags       = 0
					| VK_DEBUG_REPORT_ERROR_BIT_EXT
					| VK_DEBUG_REPORT_WARNING_BIT_EXT
					| (0 != (m_diagnostics & BGFX_DIAGNOSTIC_VERBOSE) ? VK_DEBUG_REPORT_INFORMATION_BIT_EXT         : 0)
					| (0 != (m_diagnostics & BGFX_DIAGNOSTIC_VERBOSE) ? VK_DEBUG_REPORT_PERFORMANCE_WARNING_BIT_EXT : 0)
					| (0 != (m_diagnostics & BGFX_DIAGNOSTIC_VERBOSE) ? VK_DEBUG_REPORT_DEBUG_BIT_EXT               : 0)
					;
				result = vkCreateDebugReportCallbackEXT(m_instance
					, &drcb
					, m_allocatorCb
					, &m_debugReportCallback
					);
				BX_WARN(VK_SUCCESS == result, "vkCreateDebugReportCallbackEXT failed %d: %s.", result, getName(result) );
			}

			{
				BX_TRACE("---");

				uint32_t numPhysicalDevices;
				result = vkEnumeratePhysicalDevices(m_instance
					, &numPhysicalDevices
					, NULL
					);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Init error: vkEnumeratePhysicalDevices failed %d: %s.", result, getName(result) );
					goto error;
				}

				if (0 == numPhysicalDevices)
				{
					BX_TRACE("Init error: No physical devices.");
					goto error;
				}

				constexpr uint32_t kMaxPhysicalDevices = 16;

				VkPhysicalDevice physicalDevices[kMaxPhysicalDevices];
				numPhysicalDevices = bx::min<uint32_t>(numPhysicalDevices, BX_COUNTOF(physicalDevices) );
				result = vkEnumeratePhysicalDevices(m_instance
					, &numPhysicalDevices
					, physicalDevices
					);

				if (VK_SUCCESS    != result
				&&  VK_INCOMPLETE != result)
				{
					BX_TRACE("Init error: vkEnumeratePhysicalDevices failed %d: %s.", result, getName(result) );
					goto error;
				}

				Extension physicalDeviceExtensions[kMaxPhysicalDevices][Extension::Count];

				uint32_t physicalDeviceIdx = UINT32_MAX;
				bool matchedPhysicalDevice = false;

				VkSurfaceKHR surface = VK_NULL_HANDLE;

				if (!headless
				&&  BX_ENABLED(BX_PLATFORM_WINDOWS || BX_PLATFORM_LINUX) )
				{
					const VkResult surfaceResult = createSurface(m_instance
						, m_allocatorCb
						, _init.swapChain.nwh
						, _init.swapChain.ndt
						, _init.swapChain.flags
						, &surface
						);

					if (VK_SUCCESS != surfaceResult)
					{
						surface = VK_NULL_HANDLE;
					}
				}

				uint32_t physicalDeviceOrder[kMaxPhysicalDevices];
				uint32_t physicalDeviceRank[kMaxPhysicalDevices];
				bool physicalDevicePresent[kMaxPhysicalDevices];

				for (uint32_t ii = 0; ii < numPhysicalDevices; ++ii)
				{
					physicalDevicePresent[ii] = false
						|| VK_NULL_HANDLE == surface
						|| canPresent(physicalDevices[ii], surface)
						;

					const uint32_t rank = getPhysicalDeviceRank(physicalDevices[ii], m_instanceApiVersion, physicalDevicePresent[ii]);

					uint32_t jj = ii;
					for (; 0 < jj && physicalDeviceRank[jj-1] > rank; --jj)
					{
						physicalDeviceRank[jj]  = physicalDeviceRank[jj-1];
						physicalDeviceOrder[jj] = physicalDeviceOrder[jj-1];
					}

					physicalDeviceRank[jj]  = rank;
					physicalDeviceOrder[jj] = ii;
				}

				for (uint32_t order = 0; order < numPhysicalDevices; ++order)
				{
					const uint32_t ii = physicalDeviceOrder[order];

					VkPhysicalDeviceProperties pdp;
					if (vkGetPhysicalDeviceProperties2KHR) {
						VkPhysicalDeviceProperties2KHR pdp2;
						pdp2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
						pdp2.pNext = NULL;
						vkGetPhysicalDeviceProperties2KHR(physicalDevices[ii], &pdp2);
						pdp = pdp2.properties;
					} else
					{
						vkGetPhysicalDeviceProperties(physicalDevices[ii], &pdp);
					}

					BX_TRACE("Physical device %d:", ii);
					BX_TRACE("\t          Name: %s", pdp.deviceName);
					BX_TRACE("\t   API version: %d.%d.%d"
						, VK_API_VERSION_MAJOR(pdp.apiVersion)
						, VK_API_VERSION_MINOR(pdp.apiVersion)
						, VK_API_VERSION_PATCH(pdp.apiVersion)
						);
					BX_TRACE("\t   API variant: %d", VK_API_VERSION_VARIANT(pdp.apiVersion) );
					BX_TRACE("\tDriver version: %x", pdp.driverVersion);
					BX_TRACE("\t      VendorId: %x", pdp.vendorID);
					BX_TRACE("\t      DeviceId: %x", pdp.deviceID);
					BX_TRACE("\t          Type: %d", pdp.deviceType);
					BX_TRACE("\t          Rank: %d", physicalDeviceRank[order]);

					if (VK_PHYSICAL_DEVICE_TYPE_CPU == pdp.deviceType)
					{
						pdp.vendorID = BGFX_PCI_ID_SOFTWARE_RASTERIZER;
					}

					if (g_caps.numGPUs < BX_COUNTOF(g_caps.gpu) )
					{
						g_caps.gpu[g_caps.numGPUs].vendorId = uint16_t(pdp.vendorID);
						g_caps.gpu[g_caps.numGPUs].deviceId = uint16_t(pdp.deviceID);
						++g_caps.numGPUs;
					}

					if (VK_API_VERSION_1_1 > pdp.apiVersion)
					{
						BX_TRACE("\tSkipped: Vulkan 1.1 or newer is required.");
					}
					else if (!physicalDevicePresent[ii])
					{
						BX_TRACE("\tSkipped: Can't present to the window.");
					}
					else if (!matchedPhysicalDevice
					&&   (BGFX_PCI_ID_NONE != g_caps.vendorId ||            0 != g_caps.deviceId)
					&&   (BGFX_PCI_ID_NONE == g_caps.vendorId || pdp.vendorID == g_caps.vendorId)
					&&   (               0 == g_caps.deviceId || pdp.deviceID == g_caps.deviceId) )
					{
						physicalDeviceIdx     = ii;
						matchedPhysicalDevice = true;
					}
					else if (UINT32_MAX == physicalDeviceIdx)
					{
						physicalDeviceIdx = ii;
					}

					VkPhysicalDeviceMemoryProperties pdmp;
					vkGetPhysicalDeviceMemoryProperties(physicalDevices[ii], &pdmp);

					BX_TRACE("\tMemory type count: %d", pdmp.memoryTypeCount);
					for (uint32_t jj = 0; jj < pdmp.memoryTypeCount; ++jj)
					{
						BX_TRACE("\t%3d: flags 0x%08x, index %d"
							, jj
							, pdmp.memoryTypes[jj].propertyFlags
							, pdmp.memoryTypes[jj].heapIndex
							);
					}

					BX_TRACE("\tMemory heap count: %d", pdmp.memoryHeapCount);
					for (uint32_t jj = 0; jj < pdmp.memoryHeapCount; ++jj)
					{
						char size[16];
						bx::prettify(size, BX_COUNTOF(size), pdmp.memoryHeaps[jj].size);
						BX_TRACE("\t%3d: flags 0x%08x, size %10s"
							, jj
							, pdmp.memoryHeaps[jj].flags
							, size
							);
					}

					bx::memCopy(&physicalDeviceExtensions[ii][0], &s_extension[0], sizeof(s_extension) );
					dumpExtensions(physicalDevices[ii], physicalDeviceExtensions[ii]);
				}

				if (VK_NULL_HANDLE != surface)
				{
					vkDestroySurfaceKHR(m_instance, surface, m_allocatorCb);
				}

				if (UINT32_MAX == physicalDeviceIdx)
				{
					physicalDeviceIdx = physicalDeviceOrder[0];
				}

				m_physicalDevice = physicalDevices[physicalDeviceIdx];

				bx::memCopy(&s_extension[0], &physicalDeviceExtensions[physicalDeviceIdx][0], sizeof(s_extension) );

				if (s_extension[Extension::KHR_surface_maintenance1].m_supported)
				{
					s_extension[Extension::EXT_surface_maintenance1].m_supported = false;
				}

				if (s_extension[Extension::KHR_swapchain_maintenance1].m_supported)
				{
					s_extension[Extension::EXT_swapchain_maintenance1].m_supported = false;
				}

				if (!s_extension[Extension::KHR_get_surface_capabilities2].m_supported
				|| (!s_extension[Extension::EXT_surface_maintenance1].m_supported && !s_extension[Extension::KHR_surface_maintenance1].m_supported) )
				{
					s_extension[Extension::EXT_swapchain_maintenance1].m_supported = false;
					s_extension[Extension::KHR_swapchain_maintenance1].m_supported = false;
				}

				m_deviceShadingRateImageProperties = {};
				m_deviceShadingRateImageProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_PROPERTIES_KHR;

				if (NULL != vkGetPhysicalDeviceProperties2KHR)
				{
					VkPhysicalDeviceProperties2KHR pdp2 =
					{
						.sType      = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
						.pNext      = s_extension[Extension::KHR_fragment_shading_rate].m_supported
							? &m_deviceShadingRateImageProperties
							: NULL
							,
						.properties = {},
					};

					vkGetPhysicalDeviceProperties2KHR(m_physicalDevice, &pdp2);
					m_deviceProperties = pdp2.properties;
				}
				else
				{
					vkGetPhysicalDeviceProperties(m_physicalDevice, &m_deviceProperties);
				}

				g_caps.vendorId = uint16_t(m_deviceProperties.vendorID);
				g_caps.deviceId = uint16_t(m_deviceProperties.deviceID);

				BX_TRACE("Using physical device %d: %s", physicalDeviceIdx, m_deviceProperties.deviceName);

				VkPhysicalDeviceFeatures supportedFeatures;

				if (s_extension[Extension::KHR_get_physical_device_properties2].m_supported)
				{
					VkPhysicalDeviceFeatures2KHR deviceFeatures2;
					deviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2_KHR;
					deviceFeatures2.pNext = NULL;

					VkBaseOutStructure* next = (VkBaseOutStructure*)&deviceFeatures2;

					if (s_extension[Extension::EXT_line_rasterization].m_supported)
					{
						next->pNext = (VkBaseOutStructure*)&lineRasterizationFeatures;
						next = (VkBaseOutStructure*)&lineRasterizationFeatures;
						lineRasterizationFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT;
						lineRasterizationFeatures.pNext = NULL;
					}

					if (s_extension[Extension::EXT_custom_border_color].m_supported)
					{
						next->pNext = (VkBaseOutStructure*)&customBorderColorFeatures;
						next = (VkBaseOutStructure*)&customBorderColorFeatures;
						customBorderColorFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT;
						customBorderColorFeatures.pNext = NULL;
					}

					if (s_extension[Extension::EXT_swapchain_maintenance1].m_supported
					||  s_extension[Extension::KHR_swapchain_maintenance1].m_supported)
					{
						next->pNext = (VkBaseOutStructure*)&swapchainMaintenance1Features;
						next = (VkBaseOutStructure*)&swapchainMaintenance1Features;
						swapchainMaintenance1Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_EXT;
						swapchainMaintenance1Features.pNext = NULL;
					}

					next->pNext = (VkBaseOutStructure*)&storage16BitFeatures;
					next = (VkBaseOutStructure*)&storage16BitFeatures;
					storage16BitFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES;
					storage16BitFeatures.pNext = NULL;

					vulkan12FeaturesChained = true
						&& !s_extension[Extension::EXT_shader_viewport_index_layer].m_supported
						&& !!(_init.capabilities & BGFX_CAPS_VIEWPORT_LAYER_ARRAY)
						&& VK_API_VERSION_1_2 <= m_instanceApiVersion
						&& VK_API_VERSION_1_2 <= m_deviceProperties.apiVersion
						;

					if (vulkan12FeaturesChained)
					{
						next->pNext = (VkBaseOutStructure*)&vulkan12Features;
						next = (VkBaseOutStructure*)&vulkan12Features;
						vulkan12Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
						vulkan12Features.pNext = NULL;
					}
					else if (s_extension[Extension::KHR_shader_float16_int8].m_supported)
					{
						next->pNext = (VkBaseOutStructure*)&shaderFloat16Int8Features;
						next = (VkBaseOutStructure*)&shaderFloat16Int8Features;
						shaderFloat16Int8Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES;
						shaderFloat16Int8Features.pNext = NULL;
					}

					nextFeatures = deviceFeatures2.pNext;

					vkGetPhysicalDeviceFeatures2KHR(m_physicalDevice, &deviceFeatures2);
					supportedFeatures = deviceFeatures2.features;

					if (vulkan12FeaturesChained)
					{
						shaderOutputLayer = true
							&& vulkan12Features.shaderOutputLayer
							&& vulkan12Features.shaderOutputViewportIndex
							;

						shaderFloat16Int8Features.shaderFloat16 = vulkan12Features.shaderFloat16;
						shaderFloat16Int8Features.shaderInt8    = vulkan12Features.shaderInt8;

						void* pNext = vulkan12Features.pNext;
						bx::memSet(&vulkan12Features, 0, sizeof(vulkan12Features) );
						vulkan12Features.sType                     = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
						vulkan12Features.pNext                     = pNext;
						vulkan12Features.shaderFloat16             = shaderFloat16Int8Features.shaderFloat16;
						vulkan12Features.shaderInt8                = shaderFloat16Int8Features.shaderInt8;
						vulkan12Features.shaderOutputViewportIndex = shaderOutputLayer;
						vulkan12Features.shaderOutputLayer         = shaderOutputLayer;
						vulkan12Features.drawIndirectCount         = s_extension[Extension::KHR_draw_indirect_count].m_supported;
					}
				}
				else
				{
					vkGetPhysicalDeviceFeatures(m_physicalDevice, &supportedFeatures);
				}

				if (s_extension[Extension::KHR_fragment_shading_rate].m_supported)
				{
					VkPhysicalDeviceFeatures2KHR deviceFeatures2;
					deviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2_KHR;
					deviceFeatures2.pNext = NULL;

					VkBaseOutStructure* next = (VkBaseOutStructure*)&deviceFeatures2;

					next->pNext = (VkBaseOutStructure*)&fragmentShadingRate;
					fragmentShadingRate.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR;
					fragmentShadingRate.pNext = NULL;

					BX_ASSERT(NULL != vkGetPhysicalDeviceFeatures2KHR
						, "vkGetPhysicalDeviceFeatures2KHR should not be NULL when the "
						  "KHR_fragment_shading_rate extension is supported."
						);
					vkGetPhysicalDeviceFeatures2KHR(m_physicalDevice, &deviceFeatures2);

					if (!fragmentShadingRate.pipelineFragmentShadingRate
					||  !fragmentShadingRate.primitiveFragmentShadingRate)
					{
						s_extension[Extension::KHR_fragment_shading_rate].m_supported = false;
					}
					else
					{
						fragmentShadingRate.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR;
						fragmentShadingRate.pNext = (VkBaseOutStructure*)nextFeatures;
						fragmentShadingRate.pipelineFragmentShadingRate   = VK_TRUE;
						fragmentShadingRate.primitiveFragmentShadingRate  = VK_TRUE;
						fragmentShadingRate.attachmentFragmentShadingRate = VK_FALSE;

						nextFeatures = &fragmentShadingRate;
					}
				}

				if (s_extension[Extension::KHR_video_decode_vp9].m_supported)
				{
					videoDecodeVp9Features =
					{
						.sType          = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_DECODE_VP9_FEATURES_KHR,
						.pNext          = NULL,
						.videoDecodeVP9 = VK_FALSE,
					};

					if (NULL != vkGetPhysicalDeviceFeatures2KHR)
					{
						VkPhysicalDeviceFeatures2KHR deviceFeatures2 =
						{
							.sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2_KHR,
							.pNext    = &videoDecodeVp9Features,
							.features = {},
						};

						vkGetPhysicalDeviceFeatures2KHR(m_physicalDevice, &deviceFeatures2);
					}

					if (videoDecodeVp9Features.videoDecodeVP9)
					{
						videoDecodeVp9Features.pNext = (void*)nextFeatures;
						nextFeatures = &videoDecodeVp9Features;
					}
					else
					{
						s_extension[Extension::KHR_video_decode_vp9].m_supported = false;
					}
				}

#if BX_PLATFORM_ANDROID
				if (s_extension[Extension::ANDROID_external_memory_android_hardware_buffer].m_supported)
				{
					samplerYcbcrConversionFeatures =
					{
						.sType                  = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SAMPLER_YCBCR_CONVERSION_FEATURES,
						.pNext                  = NULL,
						.samplerYcbcrConversion = VK_FALSE,
					};

					if (NULL != vkGetPhysicalDeviceFeatures2KHR)
					{
						VkPhysicalDeviceFeatures2KHR deviceFeatures2 =
						{
							.sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2_KHR,
							.pNext    = &samplerYcbcrConversionFeatures,
							.features = {},
						};

						vkGetPhysicalDeviceFeatures2KHR(m_physicalDevice, &deviceFeatures2);
					}

					if (samplerYcbcrConversionFeatures.samplerYcbcrConversion
					&&  s_extension[Extension::EXT_queue_family_foreign].m_supported)
					{
						samplerYcbcrConversionFeatures.pNext = (void*)nextFeatures;
						nextFeatures = &samplerYcbcrConversionFeatures;
					}
					else
					{
						s_extension[Extension::ANDROID_external_memory_android_hardware_buffer].m_supported = false;
					}
				}
#endif // BX_PLATFORM_ANDROID

				{
					bool lowLatencySupported = true
						&& s_extension[Extension::NV_low_latency2].m_supported
						&& s_extension[Extension::KHR_present_id ].m_supported
						&& VK_API_VERSION_1_2 <= m_instanceApiVersion
						&& VK_API_VERSION_1_2 <= m_deviceProperties.apiVersion
						&& NULL != vkGetPhysicalDeviceFeatures2KHR
						;

					if (lowLatencySupported)
					{
						VkPhysicalDeviceFeatures2KHR deviceFeatures2;
						deviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2_KHR;
						deviceFeatures2.pNext = &timelineSemaphoreFeatures;

						timelineSemaphoreFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES;
						timelineSemaphoreFeatures.pNext = &presentIdFeatures;

						presentIdFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR;
						presentIdFeatures.pNext = NULL;

						vkGetPhysicalDeviceFeatures2KHR(m_physicalDevice, &deviceFeatures2);

						lowLatencySupported = true
							&& timelineSemaphoreFeatures.timelineSemaphore
							&& presentIdFeatures.presentId
							;
					}

					if (lowLatencySupported)
					{
						presentIdFeatures.pNext = (VkBaseOutStructure*)nextFeatures;

						if (vulkan12FeaturesChained)
						{
							vulkan12Features.timelineSemaphore = VK_TRUE;
							nextFeatures = &presentIdFeatures;
						}
						else
						{
							nextFeatures = &timelineSemaphoreFeatures;
						}
					}

					s_extension[Extension::KHR_present_id ].m_supported = lowLatencySupported;
					s_extension[Extension::NV_low_latency2].m_supported = lowLatencySupported;
				}

				m_deviceFeatures =
				{
					.robustBufferAccess                      = true
						&& supportedFeatures.robustBufferAccess
						&& BX_ENABLED(BGFX_CONFIG_RENDERER_VULKAN_ROBUST_BUFFER_ACCESS)
						,
					.fullDrawIndexUint32                     = supportedFeatures.fullDrawIndexUint32,
					.imageCubeArray                          = true
						&& supportedFeatures.imageCubeArray
						&& (_init.capabilities & BGFX_CAPS_TEXTURE_CUBE_ARRAY)
						,
					.independentBlend                        = true
						&& supportedFeatures.independentBlend
						&& (_init.capabilities & BGFX_CAPS_BLEND_INDEPENDENT)
						,
					.geometryShader                          = supportedFeatures.geometryShader,
					.tessellationShader                      = VK_FALSE,
					.sampleRateShading                       = VK_FALSE,
					.dualSrcBlend                            = VK_FALSE,
					.logicOp                                 = VK_FALSE,
					.multiDrawIndirect                       = true
						&& supportedFeatures.multiDrawIndirect
						&& (_init.capabilities & BGFX_CAPS_DRAW_INDIRECT)
						,
					.drawIndirectFirstInstance               = true
						&& supportedFeatures.drawIndirectFirstInstance
						&& (_init.capabilities & BGFX_CAPS_DRAW_INDIRECT)
						,
					.depthClamp                              = supportedFeatures.depthClamp,
					.depthBiasClamp                          = VK_FALSE,
					.fillModeNonSolid                        = supportedFeatures.fillModeNonSolid,
					.depthBounds                             = VK_FALSE,
					.wideLines                               = VK_FALSE,
					.largePoints                             = supportedFeatures.largePoints,
					.alphaToOne                              = VK_FALSE,
					.multiViewport                           = VK_FALSE,
					.samplerAnisotropy                       = supportedFeatures.samplerAnisotropy,
					.textureCompressionETC2                  = supportedFeatures.textureCompressionETC2,
					.textureCompressionASTC_LDR              = VK_FALSE,
					.textureCompressionBC                    = supportedFeatures.textureCompressionBC,
					.occlusionQueryPrecise                   = supportedFeatures.occlusionQueryPrecise,
					.pipelineStatisticsQuery                 = VK_FALSE,
					.vertexPipelineStoresAndAtomics          = supportedFeatures.vertexPipelineStoresAndAtomics,
					.fragmentStoresAndAtomics                = supportedFeatures.fragmentStoresAndAtomics,
					.shaderTessellationAndGeometryPointSize  = VK_FALSE,
					.shaderImageGatherExtended               = supportedFeatures.shaderImageGatherExtended,
					.shaderStorageImageExtendedFormats       = supportedFeatures.shaderStorageImageExtendedFormats,
					.shaderStorageImageMultisample           = VK_FALSE,
					.shaderStorageImageReadWithoutFormat     = VK_FALSE,
					.shaderStorageImageWriteWithoutFormat    = VK_FALSE,
					.shaderUniformBufferArrayDynamicIndexing = VK_FALSE,
					.shaderSampledImageArrayDynamicIndexing  = VK_FALSE,
					.shaderStorageBufferArrayDynamicIndexing = VK_FALSE,
					.shaderStorageImageArrayDynamicIndexing  = VK_FALSE,
					.shaderClipDistance                      = supportedFeatures.shaderClipDistance,
					.shaderCullDistance                      = supportedFeatures.shaderCullDistance,
					.shaderFloat64                           = VK_FALSE,
					.shaderInt64                             = VK_FALSE,
					.shaderInt16                             = VK_FALSE,
					.shaderResourceResidency                 = VK_FALSE,
					.shaderResourceMinLod                    = supportedFeatures.shaderResourceMinLod,
					.sparseBinding                           = VK_FALSE,
					.sparseResidencyBuffer                   = VK_FALSE,
					.sparseResidencyImage2D                  = VK_FALSE,
					.sparseResidencyImage3D                  = VK_FALSE,
					.sparseResidency2Samples                 = VK_FALSE,
					.sparseResidency4Samples                 = VK_FALSE,
					.sparseResidency8Samples                 = VK_FALSE,
					.sparseResidency16Samples                = VK_FALSE,
					.sparseResidencyAliased                  = VK_FALSE,
					.variableMultisampleRate                 = VK_FALSE,
					.inheritedQueries                        = VK_FALSE,
				};

				m_lineAASupport = true
					&& s_extension[Extension::EXT_line_rasterization].m_supported
					&& lineRasterizationFeatures.smoothLines
					;

				m_bresenhamLineSupport = true
					&& s_extension[Extension::EXT_line_rasterization].m_supported
					&& lineRasterizationFeatures.bresenhamLines
					;

				m_borderColorSupport = true
					&& s_extension[Extension::EXT_custom_border_color].m_supported
					&& customBorderColorFeatures.customBorderColors
					;

				m_timerQuerySupport = m_deviceProperties.limits.timestampComputeAndGraphics;

				m_swapchainMaintenance1Supported = true
					&& (false
						|| s_extension[Extension::EXT_swapchain_maintenance1].m_supported
						|| s_extension[Extension::KHR_swapchain_maintenance1].m_supported
						)
					&& swapchainMaintenance1Features.swapchainMaintenance1
					;

				const bool indirectDrawSupport = true
					&& m_deviceFeatures.multiDrawIndirect
					&& m_deviceFeatures.drawIndirectFirstInstance
					;

				g_caps.supported |= ( 0
					| (m_deviceFeatures.independentBlend ? BGFX_CAPS_BLEND_INDEPENDENT : 0)
					| BGFX_CAPS_COMPUTE
					| (indirectDrawSupport ? BGFX_CAPS_DRAW_INDIRECT : 0)
					| BGFX_CAPS_IMAGE_RW
					| (m_deviceFeatures.fullDrawIndexUint32 ? BGFX_CAPS_INDEX32 : 0)
					| ( (!headless || wsiSurfaceSupported() ) ? BGFX_CAPS_SWAP_CHAIN : 0)
					| (m_deviceFeatures.imageCubeArray ? BGFX_CAPS_TEXTURE_CUBE_ARRAY : 0)
					| BGFX_CAPS_TEXTURE_EXTERNAL
					| BGFX_CAPS_TRANSPARENT_BACKBUFFER
					| BGFX_CAPS_VERTEX_ATTRIB_UINT10
					| (m_deviceFeatures.geometryShader ? BGFX_CAPS_PRIMITIVE_ID : 0)
					| BGFX_CAPS_TEXTURE_ALIASING
					);

				m_transientAliasing   = true;
				m_transientKeepFrames = _init.limits.numTransientKeepFrames;
				m_transientPlaced.setCount(BGFX_CONFIG_MAX_TEXTURES);
				m_transientPlaced.clear(true);

				g_caps.supported |= 0
					| (s_extension[Extension::EXT_conservative_rasterization ].m_supported ? BGFX_CAPS_CONSERVATIVE_RASTER  : 0)
					| (s_extension[Extension::EXT_shader_viewport_index_layer].m_supported || shaderOutputLayer ? BGFX_CAPS_VIEWPORT_LAYER_ARRAY : 0)
					| (s_extension[Extension::KHR_draw_indirect_count        ].m_supported && indirectDrawSupport ? BGFX_CAPS_DRAW_INDIRECT_COUNT : 0)
					| (s_extension[Extension::KHR_fragment_shading_rate      ].m_supported ? BGFX_CAPS_VARIABLE_RATE_SHADING : 0)
					| (true
						&& shaderFloat16Int8Features.shaderFloat16
						&& storage16BitFeatures.storageBuffer16BitAccess
						&& storage16BitFeatures.uniformAndStorageBuffer16BitAccess
						&& storage16BitFeatures.storageInputOutput16
						? BGFX_CAPS_SHADER_F16
						: 0)
					;

				const uint32_t maxAttachments = bx::min<uint32_t>(
					  m_deviceProperties.limits.maxFragmentOutputAttachments
					, m_deviceProperties.limits.maxColorAttachments
					);

				g_caps.limits.maxTextureSize     = m_deviceProperties.limits.maxImageDimension2D;
				g_caps.limits.maxTextureLayers   = m_deviceProperties.limits.maxImageArrayLayers;
				g_caps.limits.maxFBAttachments   = bx::min<uint32_t>(maxAttachments, BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS);
				g_caps.limits.maxTextureSamplers = bx::min<uint32_t>(m_deviceProperties.limits.maxPerStageResources, BGFX_CONFIG_MAX_TEXTURE_SAMPLERS);
				g_caps.limits.maxComputeBindings = bx::min<uint32_t>(m_deviceProperties.limits.maxPerStageResources, BGFX_MAX_COMPUTE_BINDINGS);
				g_caps.limits.maxVertexStreams   = bx::min<uint32_t>(m_deviceProperties.limits.maxVertexInputBindings, BGFX_CONFIG_MAX_VERTEX_STREAMS);
				g_caps.limits.maxVertexAttributes = m_deviceProperties.limits.maxVertexInputAttributes;
				g_caps.limits.maxInstanceData    = bx::min<uint32_t>(g_caps.limits.maxInstanceData, g_caps.limits.maxVertexAttributes);

				{
					const VkSampleCountFlags sampleMask = ~0
						& m_deviceProperties.limits.framebufferColorSampleCounts
						& m_deviceProperties.limits.framebufferDepthSampleCounts
						;

					for (uint16_t ii = 0, last = 0; ii < BX_COUNTOF(s_msaa); ++ii)
					{
						const VkSampleCountFlags sampleBit = s_msaa[ii].Sample;

						if (sampleBit & sampleMask)
						{
							last = ii;
						}
						else
						{
							uint16_t nearest = last;

							for (uint16_t jj = ii + 1; 0 == last && jj < BX_COUNTOF(s_msaa); ++jj)
							{
								if (s_msaa[jj].Sample & sampleMask)
								{
									nearest = jj;
									break;
								}
							}

							s_msaa[ii] = s_msaa[nearest];
						}
					}
				}

				{
					const VkExtent2D maxFragmentSize = m_deviceShadingRateImageProperties.maxFragmentSize;

					for (uint32_t ii = 0; ii < BX_COUNTOF(s_shadingRate); ++ii)
					{
						ShadingRateVk& shadingRate = s_shadingRate[ii];
						shadingRate.fragmentSize.width  = bx::min(shadingRate.initFragmentSize.width,  maxFragmentSize.width);
						shadingRate.fragmentSize.height = bx::min(shadingRate.initFragmentSize.height, maxFragmentSize.height);
					}
				}

				{
					VkFormatProperties fp;
					vkGetPhysicalDeviceFormatProperties(m_physicalDevice, VK_FORMAT_D24_UNORM_S8_UINT, &fp);

					s_textureFormat[TextureFormat::D24S8].m_fmtDsv =
						0 != (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
						? VK_FORMAT_D24_UNORM_S8_UINT
						: VK_FORMAT_UNDEFINED
						;

					s_textureFormat[TextureFormat::D24 ].m_fmtDsv = VK_FORMAT_UNDEFINED;
					s_textureFormat[TextureFormat::D32 ].m_fmtDsv = VK_FORMAT_UNDEFINED;
					s_textureFormat[TextureFormat::D16F].m_fmtDsv = VK_FORMAT_UNDEFINED;
					s_textureFormat[TextureFormat::D24F].m_fmtDsv = VK_FORMAT_UNDEFINED;
				}

				for (uint32_t ii = 0; ii < TextureFormat::Count; ++ii)
				{
					uint32_t support = BGFX_CAPS_FORMAT_TEXTURE_NONE;

					const bool depth = bimg::isDepth(bimg::TextureFormat::Enum(ii) );
					VkFormat fmt = depth
						? s_textureFormat[ii].m_fmtDsv
						: s_textureFormat[ii].m_fmt
						;

					for (uint32_t jj = 0, num = depth ? 1 : 2; jj < num; ++jj)
					{
						if (VK_FORMAT_UNDEFINED != fmt)
						{
							for (uint32_t test = 0; test < BX_COUNTOF(s_imageTest); ++test)
							{
								const ImageTest& it = s_imageTest[test];

								VkImageFormatProperties ifp;
								result = vkGetPhysicalDeviceImageFormatProperties(
									  m_physicalDevice
									, fmt
									, it.type
									, VK_IMAGE_TILING_OPTIMAL
									, it.usage
									, it.flags
									, &ifp
									);

								if (VK_SUCCESS == result)
								{
									support |= it.formatCaps[jj];

									const bool multisample = VK_SAMPLE_COUNT_1_BIT < ifp.sampleCounts;
									if (it.usage & VK_IMAGE_USAGE_SAMPLED_BIT)
									{
										support |= 0
											| BGFX_CAPS_FORMAT_TEXTURE_VERTEX
											| (multisample ? BGFX_CAPS_FORMAT_TEXTURE_MSAA : 0)
											;
									}

									if (it.usage & (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) )
									{
										support |= BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN;

										for (uint32_t kk = 1; kk < BX_COUNTOF(s_msaa); ++kk)
										{
											support |= 0 != (ifp.sampleCounts & VkSampleCountFlags(1 << kk) )
												? BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2 << (kk - 1)
												: 0
												;
										}
									}
								}
							}
						}

						fmt = s_textureFormat[ii].m_fmtSrgb;
					}

					if (0 != (support & BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN) )
					{
						VkFormatProperties fp;
						vkGetPhysicalDeviceFormatProperties(m_physicalDevice, depth ? s_textureFormat[ii].m_fmtDsv : s_textureFormat[ii].m_fmt, &fp);

						const VkFormatFeatureFlags mipFeatures = 0
							| VK_FORMAT_FEATURE_BLIT_SRC_BIT
							| VK_FORMAT_FEATURE_BLIT_DST_BIT
							| (depth ? 0 : VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)
							;

						if (mipFeatures != (fp.optimalTilingFeatures & mipFeatures) )
						{
							support &= ~BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN;
						}
					}

					g_caps.formats[ii] = support;
				}

				vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &m_memoryProperties);
			}

			{
				BX_TRACE("---");

				uint32_t queueFamilyPropertyCount = 0;
				vkGetPhysicalDeviceQueueFamilyProperties(
					  m_physicalDevice
					, &queueFamilyPropertyCount
					, NULL
					);

				VkQueueFamilyProperties* queueFamilyPropertices = (VkQueueFamilyProperties*)bx::allocPtr(g_allocatorBlk, queueFamilyPropertyCount * sizeof(VkQueueFamilyProperties) );
				vkGetPhysicalDeviceQueueFamilyProperties(
					  m_physicalDevice
					, &queueFamilyPropertyCount
					, queueFamilyPropertices
					);

				for (uint32_t ii = 0; ii < queueFamilyPropertyCount; ++ii)
				{
					const VkQueueFamilyProperties& qfp = queueFamilyPropertices[ii];

					BX_TRACE("Queue family property %d:", ii);
					BX_TRACE("\t  Queue flags: 0x%08x", qfp.queueFlags);
					BX_TRACE("\t  Queue count: %d", qfp.queueCount);
					BX_TRACE("\tTS valid bits: 0x%08x", qfp.timestampValidBits);
					BX_TRACE("\t    Min image: %d x %d x %d"
						, qfp.minImageTransferGranularity.width
						, qfp.minImageTransferGranularity.height
						, qfp.minImageTransferGranularity.depth
						);

					constexpr VkQueueFlags requiredFlags = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;

					if (UINT32_MAX == m_globalQueueFamily
					&&  requiredFlags == (requiredFlags & qfp.queueFlags) )
					{
						m_globalQueueFamily = ii;
					}

					if (UINT32_MAX == m_videoDecodeQueueFamily
					&&  0 != (qfp.queueFlags & VK_QUEUE_VIDEO_DECODE_BIT_KHR) )
					{
						m_videoDecodeQueueFamily = ii;
					}
				}

				bx::freePtr(queueFamilyPropertices);

				if (UINT32_MAX == m_globalQueueFamily)
				{
					BX_TRACE("Init error: Unable to find combined graphics and compute queue.");
					goto error;
				}
			}

			if (UINT32_MAX == m_videoDecodeQueueFamily
			||  NULL != g_platformData.context)
			{
				m_videoDecodeQueueFamily = m_globalQueueFamily;
			}

			if (NULL != g_platformData.context)
			{
				m_device =
					m_externalDevice = (VkDevice)g_platformData.context;
			}
			else
			{
				uint32_t numEnabledExtensions = 0;
				const char* enabledExtension[Extension::Count + 3];

				enabledExtension[numEnabledExtensions++] = VK_KHR_MAINTENANCE1_EXTENSION_NAME;

				if (!headless
				||  wsiSurfaceSupported() )
				{
					enabledExtension[numEnabledExtensions++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
				}

				if constexpr (BX_ENABLED(BX_PLATFORM_OSX) )
				{
					enabledExtension[numEnabledExtensions++] = VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME;
				}

				for (uint32_t ii = 0; ii < Extension::Count; ++ii)
				{
					const Extension& extension = s_extension[ii];

					bool layerEnabled = extension.m_layer == Layer::Count
						|| (s_layer[extension.m_layer].m_device.m_supported	&& s_layer[extension.m_layer].m_device.m_initialize)
						;

					if (extension.m_supported
					&&  extension.m_initialize
					&& !extension.m_instanceExt
					&&  layerEnabled)
					{
						enabledExtension[numEnabledExtensions++] = extension.m_name;
					}
				}

				BX_TRACE("Enabled device extensions:");

				for (uint32_t ii = 0; ii < numEnabledExtensions; ++ii)
				{
					BX_TRACE("\t%s", enabledExtension[ii]);
				}

				const float queuePriorities[] = { 0.0f };
				VkDeviceQueueCreateInfo dcqi[2];
				bx::memSet(dcqi, 0, sizeof(dcqi) );
				dcqi[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
				dcqi[0].pNext = NULL;
				dcqi[0].flags = 0;
				dcqi[0].queueFamilyIndex = m_globalQueueFamily;
				dcqi[0].queueCount       = 1;
				dcqi[0].pQueuePriorities = queuePriorities;

				uint32_t numQueueCreateInfos = 1;
				if (m_videoDecodeQueueFamily != m_globalQueueFamily)
				{
					dcqi[1] = dcqi[0];
					dcqi[1].queueFamilyIndex = m_videoDecodeQueueFamily;
					numQueueCreateInfos = 2;
				}

				VkDeviceCreateInfo dci =
				{
					.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
					.pNext = nextFeatures,
					.flags = 0,
					.queueCreateInfoCount = numQueueCreateInfos,
					.pQueueCreateInfos    = dcqi,
					.enabledLayerCount    = 0,
					.ppEnabledLayerNames  = NULL,
					.enabledExtensionCount   = numEnabledExtensions,
					.ppEnabledExtensionNames = enabledExtension,
					.pEnabledFeatures        = &m_deviceFeatures,
				};

				result = vkCreateDevice(
					  m_physicalDevice
					, &dci
					, m_allocatorCb
					, &m_device
					);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Init error: vkCreateDevice failed %d: %s.", result, getName(result) );
					goto error;
				}
			}

			errorState = ErrorState::DeviceCreated;

			BX_TRACE("Device functions:");
#define VK_IMPORT_DEVICE_FUNC(_optional, _func)                          \
	_func = (PFN_##_func)vkGetDeviceProcAddr(m_device, #_func);          \
	BX_TRACE("\t%16p %s " #_func, _func, _optional ? "[opt]" : "     "); \
	imported &= _optional || NULL != _func
VK_IMPORT_DEVICE
#undef VK_IMPORT_DEVICE_FUNC

			if (!imported)
			{
				BX_TRACE("Init error: Failed to load device functions.");
				goto error;
			}

			vkGetDeviceQueue(m_device, m_globalQueueFamily, 0, &m_globalQueue);
			vkGetDeviceQueue(m_device, m_videoDecodeQueueFamily, 0, &m_videoDecodeQueue);

			m_depthResolveSupported = true
				&& s_extension[Extension::KHR_create_renderpass2   ].m_supported
				&& s_extension[Extension::KHR_depth_stencil_resolve].m_supported
				&& NULL != vkCreateRenderPass2KHR
				;

			m_variableRateShadingSupported = true
				&& s_extension[Extension::KHR_fragment_shading_rate].m_supported
				&& NULL != vkCmdSetFragmentShadingRateKHR
				;

			m_lowLatencySupported = true
				&& s_extension[Extension::NV_low_latency2].m_supported
				&& NULL != vkSetLatencySleepModeNV
				&& NULL != vkLatencySleepNV
				&& NULL != vkSetLatencyMarkerNV
				&& NULL != vkGetLatencyTimingsNV
				&& NULL != vkWaitSemaphores
				;

			if (m_lowLatencySupported)
			{
				VkSemaphoreTypeCreateInfo stci;
				stci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
				stci.pNext = NULL;
				stci.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
				stci.initialValue  = 0;

				VkSemaphoreCreateInfo sci;
				sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
				sci.pNext = &stci;
				sci.flags = 0;

				result = vkCreateSemaphore(m_device, &sci, m_allocatorCb, &m_lowLatencySemaphore);
				BX_WARN(VK_SUCCESS == result, "vkCreateSemaphore failed %d: %s.", result, getName(result) );

				m_lowLatencySupported = VK_SUCCESS == result;
			}

			if (_init.videoDecode)
			{
				initVideoDecoder(this
					, {
						.device                 = m_device,
						.allocCb                = m_allocatorCb,
						.physicalDevice         = m_physicalDevice,
						.videoDecodeQueueFamily = m_videoDecodeQueueFamily,
						.globalQueueFamily      = m_globalQueueFamily,
						.videoDecodeQueue       = m_videoDecodeQueue,
						.globalQueue            = m_globalQueue,
						.vendorId               = uint16_t(m_deviceProperties.vendorID),
						.driverId               = getDriverId(m_physicalDevice, m_deviceProperties, m_instanceApiVersion),
					});
			}

			{
				m_maxFrameLatency = _init.swapChain.maxFrameLatency == 0
					? BGFX_CONFIG_MAX_FRAME_LATENCY
					: _init.swapChain.maxFrameLatency
					;

				result = m_cmd.init(m_globalQueueFamily, m_globalQueue);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Init error: creating command queue failed %d: %s.", result, getName(result) );
					goto error;
				}

				result = m_cmd.alloc(&m_commandBuffer);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Init error: allocating command buffer failed %d: %s.", result, getName(result) );
					goto error;
				}
			}

			errorState = ErrorState::CommandQueueCreated;

			m_presentElapsed = 0;
			m_backBufferPresented = false;

			{
				m_mainSwapChain = _init.swapChain;
				m_reset = _init.reset & ~BGFX_RESET_INTERNAL_FORCE;

				m_numWindows = 0;

				if (!headless)
				{
					m_textVideoMem.resize(false, _init.swapChain.width, _init.swapChain.height);
					m_textVideoMem.clear();

					result = m_backBuffer.create(UINT16_MAX, m_mainSwapChain);

					if (VK_SUCCESS != result)
					{
						BX_TRACE("Init error: creating swap chain failed %d: %s.", result, getName(result) );
						goto error;
					}

					{
						VkSurfaceCapabilitiesKHR surfaceCapabilities;

						if (VK_SUCCESS == vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_backBuffer.m_swapChain.m_surface, &surfaceCapabilities)
						&&  0 == (surfaceCapabilities.supportedCompositeAlpha & ~VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) )
						{
							g_caps.supported &= ~BGFX_CAPS_TRANSPARENT_BACKBUFFER;
						}
					}

					if (m_lowLatencySupported)
					{
						g_caps.supported |= BGFX_CAPS_LOW_LATENCY;
					}

					m_windows[0] = BGFX_INVALID_HANDLE;
					m_numWindows++;

					postReset();

					{
						VkSurfaceKHR surface = m_backBuffer.m_swapChain.m_surface;

						bx::memSet(g_caps.colorSpace, 0, sizeof(g_caps.colorSpace) );
						g_caps.colorSpace[ColorSpace::Srgb] = true;

						uint32_t numSurfaceFormats;
						result = vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, surface, &numSurfaceFormats, NULL);

						if (VK_SUCCESS == result)
						{
							VkSurfaceFormatKHR* surfaceFormats = (VkSurfaceFormatKHR*)BX_STACK_ALLOC(numSurfaceFormats * sizeof(VkSurfaceFormatKHR) );
							result = vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, surface, &numSurfaceFormats, surfaceFormats);

							for (uint32_t sfidx = 0; sfidx < numSurfaceFormats; ++sfidx)
							{
								const VkSurfaceFormatKHR& surfaceFormat = surfaceFormats[sfidx];

								static const TextureFormat::Enum hdr10Formats[] =
								{
									TextureFormat::RGB10A2,
									TextureFormat::RGBA16F,
								};

								for (TextureFormat::Enum format : hdr10Formats)
								{
									if (s_extension[Extension::EXT_swapchain_colorspace].m_supported
									&&  surfaceFormat.format     == s_textureFormat[format].m_fmt
									&&  surfaceFormat.colorSpace == getHdr10ColorSpace(format) )
									{
										g_caps.supported |= BGFX_CAPS_HDR10;
									}
								}

								for (uint32_t cs = 0; cs < ColorSpace::Count; ++cs)
								{
									g_caps.colorSpace[cs] |= true
										&& surfaceFormat.colorSpace == s_colorSpace[cs]
										&& (ColorSpace::Srgb == cs || s_extension[Extension::EXT_swapchain_colorspace].m_supported)
										;
								}

								for (uint32_t ii = TextureFormat::Unknown+1; ii < TextureFormat::UnknownDepth; ++ii)
								{
									if (0 != (g_caps.formats[ii] & BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER) )
									{
										continue;
									}

									if (surfaceFormat.format == s_textureFormat[ii].m_fmt
									||  surfaceFormat.format == s_textureFormat[ii].m_fmtSrgb)
									{
										g_caps.formats[ii] |= BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER;
										break;
									}
								}
							}
						}
					}
				}
				else
				{
					static const TextureFormat::Enum headlessBackbufferFormats[] =
					{
						TextureFormat::BGRA8,
						TextureFormat::RGBA8,
					};

					for (uint32_t ii = 0; ii < BX_COUNTOF(headlessBackbufferFormats); ++ii)
					{
						g_caps.formats[headlessBackbufferFormats[ii] ] |= BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER;
					}
				}
			}

			errorState = ErrorState::SwapChainCreated;

			{
				m_descriptorPoolIdx = 0;
				for (uint32_t ii = 0; ii < m_maxFrameLatency; ++ii)
				{
					m_descriptorPool[ii][0] = createDescriptorPool();
					m_numDescriptorPools[ii] = 1;
				}

				VkPipelineCacheCreateInfo pcci;
				pcci.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
				pcci.pNext = NULL;
				pcci.flags = 0;
				pcci.initialDataSize = 0;
				pcci.pInitialData    = NULL;
				result = vkCreatePipelineCache(m_device, &pcci, m_allocatorCb, &m_pipelineCache);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Init error: vkCreatePipelineCache failed %d: %s.", result, getName(result) );
					goto error;
				}
			}

			{
				m_uniformScratchBuffer.createUniform(2<<20, m_maxFrameLatency*2);

				for (uint32_t ii = 0; ii < m_maxFrameLatency; ++ii)
				{
					BX_TRACE("Create scratch staging buffer %d", ii);
					m_scratchStagingBuffer[ii].createStaging(BGFX_CONFIG_MAX_SCRATCH_STAGING_BUFFER_PER_FRAME_SIZE);
				}
			}

			errorState = ErrorState::DescriptorCreated;

			if (NULL == vkSetDebugUtilsObjectNameEXT)
			{
				vkSetDebugUtilsObjectNameEXT = stubSetDebugUtilsObjectNameEXT;
			}

			if (NULL == vkCmdBeginDebugUtilsLabelEXT
			||  NULL == vkCmdEndDebugUtilsLabelEXT)
			{
				vkCmdBeginDebugUtilsLabelEXT = stubCmdBeginDebugUtilsLabelEXT;
				vkCmdEndDebugUtilsLabelEXT   = stubCmdEndDebugUtilsLabelEXT;
			}

			if (NULL == vkCmdInsertDebugUtilsLabelEXT)
			{
				vkCmdInsertDebugUtilsLabelEXT = stubCmdInsertDebugUtilsLabelEXT;
			}

			if (m_timerQuerySupport)
			{
				result = m_gpuTimer.init();

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Init error: creating GPU timer failed %d: %s.", result, getName(result) );
					goto error;
				}
			}

			errorState = ErrorState::TimerQueryCreated;

			result = m_occlusionQuery.init();

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Init error: creating occlusion query failed %d: %s.", result, getName(result) );
				goto error;
			}

			g_internalData.context = m_device;
			return true;

		error:
			BX_TRACE("errorState %d", errorState);
			switch (errorState)
			{
			case ErrorState::TimerQueryCreated:
				if (m_timerQuerySupport)
				{
					m_gpuTimer.shutdown();
				}
				[[fallthrough]];

			case ErrorState::DescriptorCreated:
				m_uniformScratchBuffer.destroy();

				for (uint32_t ii = 0; ii < m_maxFrameLatency; ++ii)
				{
					m_scratchStagingBuffer[ii].destroy();
					for (uint32_t jj = 0; jj < m_numDescriptorPools[ii]; ++jj)
					{
						vkDestroy(m_descriptorPool[ii][jj]);
					}
				}
				vkDestroy(m_pipelineCache);
				[[fallthrough]];

			case ErrorState::SwapChainCreated:
				m_backBuffer.destroy();
				[[fallthrough]];

			case ErrorState::CommandQueueCreated:
				m_cmd.shutdown();
				[[fallthrough]];

			case ErrorState::DeviceCreated:
				vkDestroy(m_lowLatencySemaphore);
				vkDestroyDevice(m_device, m_allocatorCb);
				[[fallthrough]];

			case ErrorState::InstanceCreated:
				if (VK_NULL_HANDLE != m_debugReportCallback)
				{
					vkDestroyDebugReportCallbackEXT(m_instance, m_debugReportCallback, m_allocatorCb);
				}

				vkDestroyInstance(m_instance, m_allocatorCb);
				[[fallthrough]];

			case ErrorState::LoadedVulkan1:
				bx::dlclose(m_vulkan1Dll);
				m_vulkan1Dll  = NULL;
				m_allocatorCb = NULL;
				unloadRenderDoc(m_renderDocDll);
				[[fallthrough]];

			case ErrorState::Default:
				break;
			};

			return false;
		}


		void shutdown()
		{
			VK_CHECK(vkDeviceWaitIdle(m_device) );

			if (m_timerQuerySupport)
			{
				m_gpuTimer.shutdown();
			}
			m_occlusionQuery.shutdown();

			preReset();

			m_pipelineStateCache.invalidate();
			pipelineMruReset();
			m_pipelineLayoutCache.invalidate();
			m_descriptorSetLayoutCache.invalidate();
			m_renderPassCache.invalidate();
			m_samplerCache.invalidate();
			m_samplerBorderColorCache.invalidate();
			m_imageViewCache.invalidate();

			m_uniformScratchBuffer.destroy();

			for (uint16_t ii = 0; ii < kMaxTransientStaging; ++ii)
			{
				if (NULL != m_transientStaging[ii].m_staging)
				{
					destroyTransientStaging(ii, m_transientStaging[ii].m_staging);
				}
			}

			for (uint32_t ii = 0; ii < m_maxFrameLatency; ++ii)
			{
				m_scratchStagingBuffer[ii].destroy();
			}

			m_frameBuffers.each([](FrameBufferVK& _frameBuffer) { _frameBuffer.destroy(); });

			m_indexBuffers.each([](IndexBufferVK& _indexBuffer) { _indexBuffer.destroy(); });

			m_vertexBuffers.each([](VertexBufferVK& _vertexBuffer) { _vertexBuffer.destroy(); });

			m_shaders.each([](ShaderVK& _shader) { _shader.destroy(); });

			m_textures.each([](TextureVK& _texture) { _texture.destroy(); });

			m_backBuffer.destroy();

			m_cmd.shutdown();

			m_memoryLru.evictAll();
			m_memoryAllocator.shutdown();

			if (VK_NULL_HANDLE != m_transientMemory)
			{
				m_heapAllocated[m_memoryProperties.memoryTypes[m_transientMemoryType].heapIndex] -= int64_t(m_transientMemorySize);
				memoryTrack(MemoryType::RenderTarget, -int64_t(m_transientMemorySize) );
				vkDestroy(m_transientMemory);
			}

			vkDestroy(m_pipelineCache);
			vkDestroy(m_lowLatencySemaphore);

			for (uint32_t ii = 0; ii < m_maxFrameLatency; ++ii)
			{
				for (uint32_t jj = 0; jj < m_numDescriptorPools[ii]; ++jj)
				{
					vkDestroy(m_descriptorPool[ii][jj]);
				}
			}

			if (NULL != m_externalDevice)
			{
				m_externalDevice = NULL;
				m_device         = NULL;
			}
			else
			{
				vkDestroyDevice(m_device, m_allocatorCb);
				m_device = NULL;
			}

			if (VK_NULL_HANDLE != m_debugReportCallback)
			{
				vkDestroyDebugReportCallbackEXT(m_instance, m_debugReportCallback, m_allocatorCb);
			}

			vkDestroyInstance(m_instance, m_allocatorCb);

			bx::dlclose(m_vulkan1Dll);
			m_vulkan1Dll  = NULL;
			m_allocatorCb = NULL;
			unloadRenderDoc(m_renderDocDll);
		}

		RendererType::Enum getRendererType() const override
		{
			return RendererType::Vulkan;
		}

		const char* getRendererName() const override
		{
			return BGFX_RENDERER_VULKAN_NAME;
		}

		bool isDeviceRemoved() override
		{
			return m_lost;
		}

		bool handleDeviceLost(VkResult _result)
		{
			const bool lost = VK_ERROR_DEVICE_LOST == _result;

			if (lost
			&&  !m_lost)
			{
				m_lost = true;
				BGFX_FATAL(false
					, bgfx::Fatal::DeviceLost
					, "Device is lost. VK error 0x%x: %s"
					, _result
					, getName(_result)
					);
			}

			return lost;
		}

		void flip() override
		{
			if (m_lost)
			{
				return;
			}

			int64_t start = bx::getHPCounter();

			m_backBufferPresented = m_backBuffer.m_needPresent;

			for (uint16_t ii = 0; ii < m_numWindows; ++ii)
			{
				getFrameBuffer(m_windows[ii]).present();
			}

			const int64_t now = bx::getHPCounter();

			m_presentElapsed += now - start;
		}

		void createIndexBuffer(IndexBufferHandle _handle, const Memory* _mem, uint16_t _flags) override
		{
			m_indexBuffers.alloc(_handle.idx).create(m_commandBuffer, _mem->size, _mem->data, _flags, false);
		}

		void destroyIndexBuffer(IndexBufferHandle _handle) override
		{
			m_indexBuffers[_handle.idx].destroy();
			m_indexBuffers.release(_handle.idx);
		}

		void createVertexLayout(VertexLayoutHandle _handle, const VertexLayout& _layout) override
		{
			VertexLayout& layout = m_vertexLayouts[_handle.idx];
			bx::memCopy(&layout, &_layout, sizeof(VertexLayout) );
			dump(layout);
		}

		void destroyVertexLayout(VertexLayoutHandle /*_handle*/) override
		{
		}

		void createVertexBuffer(VertexBufferHandle _handle, const Memory* _mem, VertexLayoutHandle _layoutHandle, uint16_t _flags) override
		{
			m_vertexBuffers.alloc(_handle.idx).create(m_commandBuffer, _mem->size, _mem->data, _layoutHandle, _flags);
		}

		void destroyVertexBuffer(VertexBufferHandle _handle) override
		{
			m_vertexBuffers[_handle.idx].destroy();
			m_vertexBuffers.release(_handle.idx);
		}

		void createDynamicIndexBuffer(IndexBufferHandle _handle, uint32_t _size, uint16_t _flags) override
		{
			m_indexBuffers.alloc(_handle.idx).create(m_commandBuffer, _size, NULL, _flags, false);
		}

		void updateDynamicIndexBuffer(IndexBufferHandle _handle, uint32_t _offset, uint32_t _size, const Memory* _mem) override
		{
			m_indexBuffers[_handle.idx].update(m_commandBuffer, _offset, bx::min<uint32_t>(_size, _mem->size), _mem->data);
		}

		void destroyDynamicIndexBuffer(IndexBufferHandle _handle) override
		{
			m_indexBuffers[_handle.idx].destroy();
			m_indexBuffers.release(_handle.idx);
		}

		void createDynamicVertexBuffer(VertexBufferHandle _handle, uint32_t _size, uint16_t _flags) override
		{
			VertexLayoutHandle layoutHandle = BGFX_INVALID_HANDLE;
			m_vertexBuffers.alloc(_handle.idx).create(m_commandBuffer, _size, NULL, layoutHandle, _flags);
		}

		void updateDynamicVertexBuffer(VertexBufferHandle _handle, uint32_t _offset, uint32_t _size, const Memory* _mem) override
		{
			m_vertexBuffers[_handle.idx].update(m_commandBuffer, _offset, bx::min<uint32_t>(_size, _mem->size), _mem->data);
		}

		void destroyDynamicVertexBuffer(VertexBufferHandle _handle) override
		{
			m_vertexBuffers[_handle.idx].destroy();
			m_vertexBuffers.release(_handle.idx);
		}

		void createTransientStaging(uint16_t _idx, TransientStaging* _staging) override
		{
			TransientStagingVK& ts = m_transientStaging[_idx];

			void* data = NULL;

			const bool created = true
				&& m_memoryAllocator.m_persistentMap
				&& VK_SUCCESS == createReadbackBuffer(_staging->m_size, &ts.m_buffer, &ts.m_deviceMem)
				;

			const bool cached = true
				&& created
				&& 0 != (m_memoryProperties.memoryTypes[ts.m_deviceMem.memoryTypeIndex].propertyFlags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT)
				&& VK_SUCCESS == mapMemory(ts.m_deviceMem, _staging->m_size, &data)
				;

			if (!cached)
			{
				if (created)
				{
					release(ts.m_buffer);
					recycleMemory(ts.m_deviceMem);
				}

				bx::atomicStore<int32_t>(&_staging->m_state, TransientStaging::Unsupported);
				return;
			}

			ts.m_staging = _staging;

			_staging->m_data = (uint8_t*)data;
			bx::atomicStore<int32_t>(&_staging->m_state, TransientStaging::Ready);
		}

		void destroyTransientStaging(uint16_t _idx, TransientStaging* _staging) override
		{
			TransientStagingVK& ts = m_transientStaging[_idx];

			unmapMemory(ts.m_deviceMem);
			release(ts.m_buffer);
			recycleMemory(ts.m_deviceMem);

			ts.m_staging = NULL;

			bx::atomicStore<int32_t>(&_staging->m_state, TransientStaging::None);
		}

		void updateTransient(BufferVK& _buffer, const TransientBufferChunk& _chunk)
		{
			if (kInvalidHandle == _chunk.m_staging)
			{
				if (0 < _chunk.m_offset)
				{
					_buffer.update(m_commandBuffer, 0, _chunk.m_offset, _chunk.m_data);
				}

				return;
			}

			TransientStagingVK& ts = m_transientStaging[_chunk.m_staging];

			if (0 < _chunk.m_offset)
			{
				_buffer.copy(m_commandBuffer, ts.m_buffer, 0, 0, _chunk.m_offset);
			}

			m_cmd.releaseTransientStaging(ts.m_staging);
		}

		void createShader(ShaderHandle _handle, const Memory* _mem) override
		{
			m_shaders.alloc(_handle.idx).create(_mem);
		}

		void destroyShader(ShaderHandle _handle) override
		{
			m_shaders[_handle.idx].destroy();
			m_shaders.release(_handle.idx);
		}

		void createProgram(ProgramHandle _handle, ShaderHandle _vsh, ShaderHandle _fsh) override
		{
			m_program.alloc(_handle.idx).create(&m_shaders[_vsh.idx], isValid(_fsh) ? &m_shaders[_fsh.idx] : NULL);
		}

		void destroyProgram(ProgramHandle _handle) override
		{
			m_program[_handle.idx].destroy();
			m_program.release(_handle.idx);
		}

		void* createTexture(TextureHandle _handle, const Memory* _mem, uint64_t _flags, uint8_t _skip, uint64_t _external) override
		{
			return m_textures.alloc(_handle.idx).create(m_commandBuffer, _mem, _flags, _skip, _external);
		}

		void updateTexture(TextureHandle _handle, uint8_t _side, uint8_t _mip, const Rect& _rect, uint16_t _z, uint16_t _depth, uint16_t _pitch, const Memory* _mem) override
		{
			m_textures[_handle.idx].update(m_commandBuffer, _side, _mip, _rect, _z, _depth, _pitch, _mem);
		}

		void clearTexture(TextureHandle _handle, uint8_t _mip, uint8_t _numMips, uint16_t _layer, uint16_t _numLayers) override
		{
			m_textures[_handle.idx].clear(m_commandBuffer, _mip, _numMips, _layer, _numLayers);
		}

		void readTexture(TextureHandle _handle, void* _data, uint16_t _layer, uint8_t _mip) override
		{
			TextureVK& texture = m_textures[_handle.idx];

			const uint32_t size = texture.m_readback.stagingSize(texture.m_aspectFlags, _mip);

			DeviceMemoryAllocationVK stagingMemory;
			VkBuffer stagingBuffer;
			VK_CHECK(createReadbackBuffer(size, &stagingBuffer, &stagingMemory) );

			const bool texture3d = VK_IMAGE_VIEW_TYPE_3D == texture.m_type;

			texture.m_readback.copyImageToBuffer(
				  m_commandBuffer
				, stagingBuffer
				, texture.m_currentImageLayout
				, texture.m_aspectFlags
				, texture3d ? 0 : _layer
				, _mip
				, texture3d ? _layer : 0
				);

			kick(true);

			texture.m_readback.readback(stagingMemory, _data, texture.m_aspectFlags, _mip);

			vkDestroy(stagingBuffer);
			recycleMemory(stagingMemory);
		}

		BufferVK& getBuffer(Handle _handle)
		{
			if (_handle.isIndexBuffer() )
			{
				return m_indexBuffers[_handle.idx];
			}

			return m_vertexBuffers[_handle.idx];
		}

		void readBuffer(Handle _handle, void* _data, uint32_t _offset, uint32_t _size) override
		{
			const BufferVK& buffer = getBuffer(_handle);

			DeviceMemoryAllocationVK stagingMemory;
			VkBuffer stagingBuffer;
			VK_CHECK(createReadbackBuffer(_size, &stagingBuffer, &stagingMemory) );

			setMemoryBarrier(
				  m_commandBuffer
				, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
				, VK_PIPELINE_STAGE_TRANSFER_BIT
				);

			VkBufferCopy region;
			region.srcOffset = _offset;
			region.dstOffset = 0;
			region.size      = _size;
			vkCmdCopyBuffer(m_commandBuffer, buffer.m_buffer, stagingBuffer, 1, &region);

			kick(true);

			void* dst = NULL;
			VK_CHECK(mapMemory(stagingMemory, _size, &dst) );
			bx::memCopy(_data, dst, _size);
			unmapMemory(stagingMemory);

			vkDestroy(stagingBuffer);
			recycleMemory(stagingMemory);
		}

		void resizeTexture(TextureHandle _handle, uint16_t _width, uint16_t _height, uint8_t _numMips, uint16_t _numLayers) override
		{
			const TextureVK& texture = m_textures[_handle.idx];

			const TextureFormat::Enum format = TextureFormat::Enum(texture.m_requestedFormat);
			const uint64_t flags = texture.m_flags;

			const uint32_t size = sizeof(uint32_t) + sizeof(TextureCreate);
			const Memory* mem = alloc(size);

			bx::StaticMemoryBlockWriter writer(mem->data, mem->size);
			bx::write(&writer, kChunkMagicTex, bx::ErrorAssert{});

			TextureCreate tc;
			tc.m_width     = _width;
			tc.m_height    = _height;
			tc.m_depth     = 0;
			tc.m_numLayers = _numLayers;
			tc.m_numMips   = _numMips;
			tc.m_format    = format;
			tc.m_cubeMap   = false;
			tc.m_mem       = NULL;
			bx::write(&writer, tc, bx::ErrorAssert{});

			destroyTexture(_handle);
			createTexture(_handle, mem, flags, 0, 0);

			bgfx::release(mem);
		}

		uintptr_t getInternal(TextureHandle /*_handle*/) override
		{
			return 0;
		}

		void destroyTexture(TextureHandle _handle) override
		{
			m_imageViewCache.invalidateWithParent(_handle.idx);
			m_textures[_handle.idx].destroy();
			m_textures.release(_handle.idx);
		}

		void createFrameBuffer(FrameBufferHandle _handle, uint8_t _num, const Attachment* _attachment) override
		{
			m_frameBuffers.alloc(_handle.idx).create(_num, _attachment);
		}

		void createFrameBuffer(FrameBufferHandle _handle, const SwapChain& _desc) override
		{
			for (uint32_t ii = 0, num = m_numWindows; ii < num; ++ii)
			{
				FrameBufferHandle handle = m_windows[ii];
				if (isValid(handle)
				&&  m_frameBuffers[handle.idx].m_nwh == _desc.nwh)
				{
					destroyFrameBuffer(handle);
				}
			}

			const uint16_t denseIdx = m_numWindows;
			const VkResult result = m_frameBuffers.alloc(_handle.idx).create(denseIdx, _desc);

			if (VK_SUCCESS == result)
			{
				m_windows[denseIdx] = _handle;
				++m_numWindows;
			}
			else
			{
				BX_ASSERT(false, "Failed to create a window frame buffer: VK error %d: %s", result, getName(result) );
			}
		}

		void resizeFrameBuffer(FrameBufferHandle _handle, const SwapChain& _desc) override
		{
			m_frameBuffers[_handle.idx].update(m_commandBuffer, _desc);
		}

		void destroyFrameBuffer(FrameBufferHandle _handle) override
		{
			FrameBufferVK& frameBuffer = m_frameBuffers[_handle.idx];
			if (m_fbh.idx == _handle.idx)
			{
				// Its attachments must not stay in their attachment layout.
				if (!frameBuffer.isSwapChain() )
				{
					leaveFrameBuffer(frameBuffer);
				}

				m_fbh = BGFX_INVALID_HANDLE;
				m_readOnlyDepthLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			}

			uint16_t denseIdx = frameBuffer.destroy();
			m_frameBuffers.release(_handle.idx);
			if (UINT16_MAX != denseIdx)
			{
				--m_numWindows;
				if (m_numWindows != denseIdx)
				{
					FrameBufferHandle handle = m_windows[m_numWindows];
					m_windows[denseIdx] = handle;
					m_frameBuffers[handle.idx].m_denseIdx = denseIdx;
				}

				m_windows[m_numWindows] = {kInvalidHandle};
			}
		}

		void requestScreenShot(FrameBufferHandle _fbh, const char* _filePath) override
		{
			FrameBufferVK& frameBuffer = getFrameBuffer(_fbh);
			const SwapChainVK& swapChain = frameBuffer.m_swapChain;

			if (!isSwapChainReadable(swapChain) )
			{
				BX_TRACE("Unable to capture screenshot %s.", _filePath);
				return;
			}

			frameBuffer.resolve();

			auto callback = [](void* _src, uint32_t _width, uint32_t _height, bgfx::TextureFormat::Enum _format, uint32_t _pitch, const void* _userData)
			{
				const char* filePath = (const char*)_userData;
				g_callback->screenShot(
					  filePath
					, _width
					, _height
					, _pitch
					, _format
					, _src
					, _height * _pitch
					, false
					);
			};

			const uint8_t  bpp  = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(swapChain.m_colorFormat) );
			const uint32_t size = frameBuffer.m_width * frameBuffer.m_height * bpp / 8;

			DeviceMemoryAllocationVK stagingMemory;
			VkBuffer stagingBuffer;
			VK_CHECK(createReadbackBuffer(size, &stagingBuffer, &stagingMemory) );

			readSwapChain(swapChain, stagingBuffer, stagingMemory, callback, _filePath);

			vkDestroy(stagingBuffer);
			recycleMemory(stagingMemory);
		}

		void invalidateOcclusionQuery(OcclusionQueryHandle _handle) override
		{
			m_occlusionQuery.invalidate(_handle);
		}

		void setMarker(const char* _marker, uint16_t _len) override
		{
			if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
			{
				BX_UNUSED(_len);

				const uint32_t abgr = kColorMarker;

				VkDebugUtilsLabelEXT dul;
				dul.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
				dul.pNext = NULL;
				dul.pLabelName = _marker;
				dul.color[0] = ( (abgr >> 24) & 0xff) / 255.0f;
				dul.color[1] = ( (abgr >> 16) & 0xff) / 255.0f;
				dul.color[2] = ( (abgr >> 8)  & 0xff) / 255.0f;
				dul.color[3] = ( (abgr >> 0)  & 0xff) / 255.0f;

				vkCmdInsertDebugUtilsLabelEXT(m_commandBuffer, &dul);
			}
		}

		void latencySleep() override
		{
			uint64_t value;

			{
				bx::MutexScope scope(m_lowLatencyMutex);

				if (VK_NULL_HANDLE == m_lowLatencySwapChain)
				{
					return;
				}

				value = ++m_lowLatencySemaphoreValue;

				VkLatencySleepInfoNV lsi;
				lsi.sType = VK_STRUCTURE_TYPE_LATENCY_SLEEP_INFO_NV;
				lsi.pNext = NULL;
				lsi.signalSemaphore = m_lowLatencySemaphore;
				lsi.value           = value;

				const VkResult result = vkLatencySleepNV(m_device, m_lowLatencySwapChain, &lsi);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("vkLatencySleepNV failed %d: %s.", result, getName(result) );
					return;
				}
			}

			VkSemaphoreWaitInfo swi;
			swi.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
			swi.pNext = NULL;
			swi.flags = 0;
			swi.semaphoreCount = 1;
			swi.pSemaphores    = &m_lowLatencySemaphore;
			swi.pValues        = &value;

			const VkResult result = vkWaitSemaphores(m_device, &swi, kLowLatencySleepTimeout);
			BX_WARN(VK_SUCCESS == result, "vkWaitSemaphores failed %d: %s.", result, getName(result) ); BX_UNUSED(result);
		}

		void setLatencyMarker(LatencyMarker::Enum _marker, uint64_t _frameId) override
		{
			bx::MutexScope scope(m_lowLatencyMutex);

			if (LatencyMarker::PresentStart == _marker)
			{
				m_lowLatencyPresentId = _frameId;
			}

			if (VK_NULL_HANDLE != m_lowLatencySwapChain)
			{
				VkSetLatencyMarkerInfoNV slmi;
				slmi.sType     = VK_STRUCTURE_TYPE_SET_LATENCY_MARKER_INFO_NV;
				slmi.pNext     = NULL;
				slmi.presentID = _frameId;
				slmi.marker    = s_latencyMarker[_marker];

				vkSetLatencyMarkerNV(m_device, m_lowLatencySwapChain, &slmi);
			}
		}

		void setLowLatencySwapChain(VkSwapchainKHR _swapChain)
		{
			bx::MutexScope scope(m_lowLatencyMutex);

			m_lowLatencySwapChain = _swapChain;

			if (VK_NULL_HANDLE != m_lowLatencySwapChain)
			{
				setLowLatencySleepMode();
			}
		}

		void setLowLatencyMode(LatencyMode::Enum _mode)
		{
			bx::MutexScope scope(m_lowLatencyMutex);

			m_lowLatencyMode = _mode;

			if (VK_NULL_HANDLE != m_lowLatencySwapChain)
			{
				setLowLatencySleepMode();
			}
		}

		void setLowLatencySleepMode()
		{
			VkLatencySleepModeInfoNV lsmi;
			lsmi.sType = VK_STRUCTURE_TYPE_LATENCY_SLEEP_MODE_INFO_NV;
			lsmi.pNext = NULL;
			lsmi.lowLatencyMode    = LatencyMode::Off   != m_lowLatencyMode;
			lsmi.lowLatencyBoost   = LatencyMode::Boost == m_lowLatencyMode;
			lsmi.minimumIntervalUs = 0;

			VK_CHECK(vkSetLatencySleepModeNV(m_device, m_lowLatencySwapChain, &lsmi) );
		}

		bool getLatencyReport(LatencyReport& _report)
		{
			bx::MutexScope scope(m_lowLatencyMutex);

			if (VK_NULL_HANDLE == m_lowLatencySwapChain)
			{
				return false;
			}

			VkLatencyTimingsFrameReportNV* timings = m_lowLatencyTimings;

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_lowLatencyTimings); ++ii)
			{
				timings[ii].sType = VK_STRUCTURE_TYPE_LATENCY_TIMINGS_FRAME_REPORT_NV;
				timings[ii].pNext = NULL;
			}

			VkGetLatencyMarkerInfoNV glmi;
			glmi.sType = VK_STRUCTURE_TYPE_GET_LATENCY_MARKER_INFO_NV;
			glmi.pNext = NULL;
			glmi.timingCount = BX_COUNTOF(m_lowLatencyTimings);
			glmi.pTimings    = timings;

			vkGetLatencyTimingsNV(m_device, m_lowLatencySwapChain, &glmi);

			const VkLatencyTimingsFrameReportNV* newest = NULL;

			for (uint32_t ii = 0, num = bx::min<uint32_t>(glmi.timingCount, BX_COUNTOF(m_lowLatencyTimings) ); ii < num; ++ii)
			{
				const VkLatencyTimingsFrameReportNV& timing = timings[ii];

				if (0 != timing.simStartTimeUs
				&&  timing.gpuRenderEndTimeUs > timing.simStartTimeUs
				&& (NULL == newest || timing.presentID > newest->presentID) )
				{
					newest = &timing;
				}
			}

			if (NULL == newest)
			{
				return false;
			}

			_report.simulationStart   = newest->simStartTimeUs;
			_report.simulationEnd     = newest->simEndTimeUs;
			_report.renderSubmitStart = newest->renderSubmitStartTimeUs;
			_report.renderSubmitEnd   = newest->renderSubmitEndTimeUs;
			_report.presentStart      = newest->presentStartTimeUs;
			_report.presentEnd        = newest->presentEndTimeUs;
			_report.gpuRenderStart    = newest->gpuRenderStartTimeUs;
			_report.gpuRenderEnd      = newest->gpuRenderEndTimeUs;
			return true;
		}

		virtual void setName(Handle _handle, const char* _name, uint16_t _len) override
		{
			switch (_handle.type)
			{
			case Handle::IndexBuffer:
				setDebugObjectName(m_device, m_indexBuffers[_handle.idx].m_buffer, "%.*s", _len, _name);
				break;

			case Handle::Shader:
				setDebugObjectName(m_device, m_shaders[_handle.idx].m_module, "%.*s", _len, _name);
				break;

			case Handle::Texture:
				if (NULL != m_textures[_handle.idx].m_transient)
				{
					bx::strCopy(m_textures[_handle.idx].m_transient->name, TransientTextureVK::kMaxName, bx::StringView(_name, _len) );
				}

				setDebugObjectName(m_device, m_textures[_handle.idx].m_textureImage, "%.*s", _len, _name);

				if (VK_NULL_HANDLE != m_textures[_handle.idx].m_singleMsaaImage)
				{
					setDebugObjectName(m_device, m_textures[_handle.idx].m_singleMsaaImage, "%.*s", _len, _name);
				}
				break;

			case Handle::VertexBuffer:
				setDebugObjectName(m_device, m_vertexBuffers[_handle.idx].m_buffer, "%.*s", _len, _name);
				break;

			default:
				BX_ASSERT(false, "Invalid handle type?! %d", _handle.type);
				break;
			}
		}

		template<typename Ty>
		void release(Ty& _object)
		{
			if (VK_NULL_HANDLE != _object)
			{
				m_cmd.release(uint64_t(_object.vk), getType<Ty>() );
				_object = VK_NULL_HANDLE;
			}
		}

		void recycleMemory(DeviceMemoryAllocationVK _alloc)
		{
			if (VK_NULL_HANDLE != _alloc.mem)
			{
				m_cmd.recycleMemory(_alloc);
			}
		}

		void submitBlitBatch(BlitState& _bs, uint16_t _view, uint16_t _limit);
		void submitBlit(BlitState& _bs, uint16_t _view);

		struct TransientPlace
		{
			uint64_t size;
			uint64_t alignment;
			uint64_t offset;
			uint32_t memoryTypeBits;
			uint16_t handle;
			uint16_t first;
			uint16_t last;
		};

		using TextureBits = bx::FixedBitArrayT<BGFX_CONFIG_MAX_TEXTURES>;

		void transientPlace(const Frame* _render);
		void transientMemoryCreate(uint64_t _size, int32_t _memoryType, TextureBits& _changed);
		void transientActivate(uint16_t _pos);

		uint16_t transientNextFirst() const
		{
			return m_transientNext < m_transientPlaces.getCount()
				? m_transientPlaces[m_transientNext].first
				: UINT16_MAX
				;
		}

		bool isTransientDead(const TextureVK& _texture) const
		{
			return true
				&& NULL != _texture.m_transient
				&& (false
					|| _texture.m_transient->activeFrame != m_transientFrame
					|| _texture.m_transient->last        <  m_transientPos
					)
				;
		}

		void submitUniformCache(UniformCacheState& _ucs, uint16_t _view);

		void submit(Frame* _render, const ClearQuad& _clearQuad, const MipGen& _mipGen, TextVideoMemBlitter& _textVideoMemBlitter) override;

		void dbgTextRenderBegin(TextVideoMemBlitter& _blitter, FrameBufferHandle _handle) override
		{
			m_dbgTextFbh = _handle;

			FrameBufferVK& frameBuffer = getFrameBuffer(_handle);
			const uint32_t width  = frameBuffer.m_width;
			const uint32_t height = frameBuffer.m_height;

			setFrameBuffer(_handle);
			frameBuffer.m_resolveArea.set(0, 0, bx::narrowCast<uint16_t>(width), bx::narrowCast<uint16_t>(height) );

			VkViewport vp;
			vp.x        = 0.0f;
			vp.y        =  float(height);
			vp.width    =  float(width);
			vp.height   = -float(height);
			vp.minDepth = 0.0f;
			vp.maxDepth = 1.0f;
			vkCmdSetViewport(m_commandBuffer, 0, 1, &vp);

			VkRect2D rc;
			rc.offset.x      = 0;
			rc.offset.y      = 0;
			rc.extent.width  = width;
			rc.extent.height = height;
			vkCmdSetScissor(m_commandBuffer, 0, 1, &rc);

			const uint64_t state = 0
				| BGFX_STATE_WRITE_RGB
				| BGFX_STATE_WRITE_A
				| BGFX_STATE_DEPTH_TEST_ALWAYS
				| BGFX_STATE_MSAA
				;

			const VertexLayout* layout = &m_vertexLayouts[_blitter.m_vb->layoutHandle.idx];
			VkPipeline pso = getPipeline(state
				, 0
				, packStencil(BGFX_STENCIL_NONE, BGFX_STENCIL_NONE)
				, 1
				, &layout
				, _blitter.m_program
				, 0
				);
			vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pso);

			ProgramVK& program = m_program[_blitter.m_program.idx];
			float proj[16];
			bx::mtxOrtho(proj, 0.0f, (float)width, (float)height, 0.0f, 0.0f, 1000.0f, 0.0f, false);

			PredefinedUniform& predefined = m_program[_blitter.m_program.idx].m_predefined[0];
			uint8_t flags = predefined.m_type;
			setShaderUniform(flags, predefined.m_loc, proj, 4);

			UniformBuffer* vcb = program.m_vsh->m_constantBuffer;

			if (NULL != vcb)
			{
				commit(*vcb);
			}

			ChunkedScratchBufferVK& uniformScratchBuffer = m_uniformScratchBuffer;

			ChunkedScratchBufferOffset sbo;
			uniformScratchBuffer.write(sbo, m_vsScratch, program.m_vsh->m_size);

			const TextureVK& texture = m_textures[_blitter.m_texture.idx];

			RenderBind bind;
			bind.clear();
			bind.m_bind[0].m_type = Binding::Texture;
			bind.m_bind[0].m_idx = _blitter.m_texture.idx;
			bind.m_bind[0].m_samplerFlags = (uint32_t)(texture.m_flags & BGFX_SAMPLER_BITS_MASK);

			const VkDescriptorSet descriptorSet = getDescriptorSet(program, bind, sbo.buffer, NULL);

			vkCmdBindDescriptorSets(
				  m_commandBuffer
				, VK_PIPELINE_BIND_POINT_GRAPHICS
				, program.m_pipelineLayout
				, 0
				, 1
				, &descriptorSet
				, 1
				, sbo.offsets
				);

			const VertexBufferVK& vb  = m_vertexBuffers[_blitter.m_vb->handle.idx];
			const VkDeviceSize offset = 0;
			vkCmdBindVertexBuffers(m_commandBuffer, 0, 1, &vb.m_buffer, &offset);

			const BufferVK& ib = m_indexBuffers[_blitter.m_ib->handle.idx];
			vkCmdBindIndexBuffer(
				  m_commandBuffer
				, ib.m_buffer
				, 0
				, VK_INDEX_TYPE_UINT16
				);
		}

		void dbgTextRender(TextVideoMemBlitter& _blitter, uint32_t _numIndices) override
		{
			const uint32_t numVertices = _numIndices*4/6;

			FrameBufferVK& frameBuffer = getFrameBuffer(m_dbgTextFbh);

			if (0 < numVertices
			&&  frameBuffer.isRenderable() )
			{
				m_indexBuffers[_blitter.m_ib->handle.idx].update(m_commandBuffer, 0, _numIndices*2, _blitter.m_ib->data, true);
				m_vertexBuffers[_blitter.m_vb->handle.idx].update(m_commandBuffer, 0, numVertices*_blitter.m_layout.m_stride, _blitter.m_vb->data, true);

				VkRenderPassBeginInfo rpbi;
				rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
				rpbi.pNext = NULL;
				rpbi.renderPass  = frameBuffer.m_renderPass;
				rpbi.framebuffer = frameBuffer.m_currentFramebuffer;
				rpbi.renderArea.offset.x = 0;
				rpbi.renderArea.offset.y = 0;
				rpbi.renderArea.extent.width  = frameBuffer.m_width;
				rpbi.renderArea.extent.height = frameBuffer.m_height;
				rpbi.clearValueCount = 0;
				rpbi.pClearValues    = NULL;

				vkCmdBeginRenderPass(m_commandBuffer, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
				vkCmdDrawIndexed(m_commandBuffer, _numIndices, 1, 0, 0, 0);
				vkCmdEndRenderPass(m_commandBuffer);
			}
		}

		void dbgTextRenderEnd(TextVideoMemBlitter& /*_blitter*/) override
		{
		}

		void preReset()
		{
			m_frameBuffers.each([](FrameBufferVK& _frameBuffer) { _frameBuffer.preReset(); });

			if (m_captureSize > 0)
			{
				g_callback->captureEnd();

				release(m_captureBuffer);
				recycleMemory(m_captureMemory);
				m_captureMemory = {};
				m_captureSize   = 0;
			}
		}

		void postReset()
		{
			m_frameBuffers.each([](FrameBufferVK& _frameBuffer) { _frameBuffer.postReset(); });

			if (m_reset & BGFX_RESET_CAPTURE)
			{
				const uint8_t  bpp         = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(m_backBuffer.m_swapChain.m_colorFormat) );
				const uint32_t pitch       = m_backBuffer.m_width * bpp / 8;
				const uint32_t captureSize = m_backBuffer.m_height * pitch;

				if (captureSize > m_captureSize)
				{
					release(m_captureBuffer);
					recycleMemory(m_captureMemory);

					m_captureSize = captureSize;
					VK_CHECK(createReadbackBuffer(m_captureSize, &m_captureBuffer, &m_captureMemory) );
				}

				g_callback->captureBegin(m_mainSwapChain.width, m_mainSwapChain.height, pitch, m_backBuffer.m_swapChain.m_colorFormat, false);
			}
		}

		bool updateResolution(const SwapChain& _swapChain, uint32_t _reset)
		{
			const bool suspended = !!(_reset & BGFX_RESET_SUSPEND);

			float maxAnisotropy = 1.0f;
			if (!!(_reset & BGFX_RESET_MAXANISOTROPY) )
			{
				maxAnisotropy = m_deviceProperties.limits.maxSamplerAnisotropy;
			}

			if (m_maxAnisotropy != maxAnisotropy)
			{
				m_maxAnisotropy = maxAnisotropy;
				m_samplerCache.invalidate();
				m_samplerBorderColorCache.invalidate();
			}

			if (!m_backBuffer.isSwapChain() )
			{
				const bool vsyncChanged = !!( (_reset ^ m_reset) & BGFX_RESET_VSYNC);

				m_reset = _reset & ~BGFX_RESET_INTERNAL_FORCE;

				if (vsyncChanged)
				{
					for (uint16_t ii = 0; ii < m_numWindows; ++ii)
					{
						FrameBufferVK& frameBuffer = getFrameBuffer(m_windows[ii]);
						const SwapChain desc = frameBuffer.m_swapChain.m_desc;
						frameBuffer.update(m_commandBuffer, desc);
					}
				}

				if (m_mainSwapChain.width  != _swapChain.width
				||  m_mainSwapChain.height != _swapChain.height)
				{
					m_mainSwapChain.width  = _swapChain.width;
					m_mainSwapChain.height = _swapChain.height;

					m_frameBuffers.each([](FrameBufferVK& _frameBuffer) {
						_frameBuffer.preReset();
						_frameBuffer.postReset();
					});
				}

				return suspended;
			}

			uint32_t maskFlags = ~(0
				| BGFX_RESET_SUSPEND
				| BGFX_RESET_MAXANISOTROPY
				| BGFX_RESET_LOW_LATENCY_MASK
				);

			const LatencyMode::Enum lowLatencyMode = getLatencyMode(_reset);

			if (m_lowLatencySupported
			&&  m_lowLatencyMode != lowLatencyMode)
			{
				setLowLatencyMode(lowLatencyMode);
			}

			bool presentModeSwitch = !!( (_reset ^ m_reset) & BGFX_RESET_VSYNC);

			for (uint16_t ii = 0; ii < m_numWindows && presentModeSwitch; ++ii)
			{
				presentModeSwitch = getFrameBuffer(m_windows[ii]).m_swapChain.m_presentModeSwitch;
			}

			if (presentModeSwitch)
			{
				m_reset = 0
					| (m_reset & ~BGFX_RESET_VSYNC)
					| ( _reset &  BGFX_RESET_VSYNC)
					;

				const bool vsync = !!(m_reset & BGFX_RESET_VSYNC);

				for (uint16_t ii = 0; ii < m_numWindows; ++ii)
				{
					getFrameBuffer(m_windows[ii]).m_swapChain.m_vsync = vsync;
				}

				maskFlags &= ~BGFX_RESET_VSYNC;
			}

			if (false
			||  m_mainSwapChain    != _swapChain
			|| (m_reset&maskFlags) != (_reset&maskFlags)
			||  m_backBuffer.m_swapChain.m_needToRecreateSurface
			||  m_backBuffer.m_swapChain.m_needToRecreateSwapchain
			   )
			{
				uint32_t flags = _reset & (~BGFX_RESET_INTERNAL_FORCE);

				m_backBuffer.m_nwh = _swapChain.nwh;

				m_mainSwapChain = _swapChain;
				m_reset = flags;

				m_textVideoMem.resize(false, _swapChain.width, _swapChain.height);
				m_textVideoMem.clear();

				preReset();

				m_backBuffer.update(m_commandBuffer, m_mainSwapChain);
				// Update the resolution again here, as the actual width and height
				// is now final (as it was potentially clamped by the Vulkan driver).
				m_mainSwapChain.width = m_backBuffer.m_width;
				m_mainSwapChain.height = m_backBuffer.m_height;

				for (uint16_t ii = 0; ii < m_numWindows; ++ii)
				{
					if (!isValid(m_windows[ii]) )
					{
						continue;
					}

					FrameBufferVK& fb = m_frameBuffers[m_windows[ii].idx];
					const SwapChain desc = fb.m_swapChain.m_desc;
					fb.update(m_commandBuffer, desc);
				}

				postReset();
			}

			return suspended;
		}

		void setShaderUniform(uint8_t _flags, uint32_t _regIndex, const void* _val, uint32_t _numRegs)
		{
			if (_flags & kUniformFragmentBit)
			{
				bx::memCopy(&m_fsScratch[_regIndex], _val, _numRegs*16);
			}
			else
			{
				bx::memCopy(&m_vsScratch[_regIndex], _val, _numRegs*16);
			}
		}

		void setShaderUniform4f(uint8_t _flags, uint32_t _regIndex, const void* _val, uint32_t _numRegs)
		{
			setShaderUniform(_flags, _regIndex, _val, _numRegs);
		}

		void setShaderUniform4x4f(uint8_t _flags, uint32_t _regIndex, const void* _val, uint32_t _numRegs)
		{
			setShaderUniform(_flags, _regIndex, _val, _numRegs);
		}

		FrameBufferVK& getFrameBuffer(FrameBufferHandle _fbh)
		{
			return isValid(_fbh)
				? m_frameBuffers[_fbh.idx]
				: m_backBuffer
				;
		}

		const FrameBufferVK& getFrameBuffer(FrameBufferHandle _fbh) const
		{
			return isValid(_fbh)
				? m_frameBuffers[_fbh.idx]
				: m_backBuffer
				;
		}

		bool findPendingResolve(TextureHandle _handle, uint8_t& _flags) const
		{
			if (isValid(m_fbh) )
			{
				const FrameBufferVK& frameBuffer = m_frameBuffers[m_fbh.idx];

				if (!frameBuffer.isSwapChain()
				&&  frameBuffer.m_needResolve)
				{
					for (uint32_t ii = 0; ii < frameBuffer.m_numTh; ++ii)
					{
						if (frameBuffer.m_attachment[ii].handle.idx == _handle.idx
						&&  0 == (frameBuffer.m_resolved & (1<<ii) )
						&&  0 == (m_textures[_handle.idx].m_flags & BGFX_TEXTURE_RT_TRANSIENT) )
						{
							_flags = frameBuffer.m_attachment[ii].flags;
							return true;
						}
					}
				}
			}

			return false;
		}

		void setFrameBuffer(FrameBufferHandle _fbh)
		{
			BGFX_PROFILER_SCOPE("RendererContextVK::setFrameBuffer()", kColorFrame);

			FrameBufferVK& newFrameBuffer = getFrameBuffer(_fbh);
			FrameBufferVK& oldFrameBuffer = getFrameBuffer(m_fbh);

			if (!oldFrameBuffer.isSwapChain()
			&&  m_fbh.idx != _fbh.idx)			{
				leaveFrameBuffer(oldFrameBuffer);
			}

			m_readOnlyDepthLayout = VK_IMAGE_LAYOUT_UNDEFINED;

			if (!newFrameBuffer.isSwapChain() )
			{
				if (0 == newFrameBuffer.m_num
				&& !isValid(newFrameBuffer.m_depth) )
				{
					m_fbh = _fbh;
					return;
				}

				for (uint8_t ii = 0, num = newFrameBuffer.m_num; ii < num; ++ii)
				{
					TextureVK& texture = m_textures[newFrameBuffer.m_texture[ii].idx];
					texture.setState(
						  m_commandBuffer
						, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
						);
				}

				if (isValid(newFrameBuffer.m_depth) )
				{
					TextureVK& texture = m_textures[newFrameBuffer.m_depth.idx];
					const VkImageLayout layout = getDepthAttachmentLayout(
						  texture.m_aspectFlags
						, newFrameBuffer.m_attachment[newFrameBuffer.m_num].flags
						);

					texture.setState(m_commandBuffer, layout);

					if (isReadOnlyDepthStencilLayout(layout) )
					{
						m_readOnlyDepthLayout = layout;
					}
				}
			}
			else
			{
				if (isValid(newFrameBuffer.m_swapChain.m_desc.depth) )
				{
					TextureVK& texture = m_textures[newFrameBuffer.m_swapChain.m_desc.depth.idx];
					texture.setState(
						  m_commandBuffer
						, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
						);
				}

				const bool block = false
					|| !isValid(_fbh)
					|| !m_backBufferPresented
					;

				int64_t start = bx::getHPCounter();
				newFrameBuffer.acquire(m_commandBuffer, block);
				m_presentElapsed += bx::getHPCounter() - start;
			}

			newFrameBuffer.markDirty();
			m_fbh = _fbh;
		}

		void leaveFrameBuffer(FrameBufferVK& oldFrameBuffer)
		{
			oldFrameBuffer.resolve();

			for (uint8_t ii = 0, num = oldFrameBuffer.m_num; ii < num; ++ii)
			{
				TextureVK& texture = m_textures[oldFrameBuffer.m_texture[ii].idx];

				if (isTransientDead(texture) )
				{
					continue;
				}

				texture.setState(m_commandBuffer, texture.m_sampledLayout);
				if (VK_NULL_HANDLE != texture.m_singleMsaaImage)
				{
					texture.setState(m_commandBuffer, texture.m_sampledLayout, true);
				}
			}

			if (isValid(oldFrameBuffer.m_depth) )
			{
				TextureVK& texture = m_textures[oldFrameBuffer.m_depth.idx];
				const bool writeOnly  = 0 != (texture.m_flags&BGFX_TEXTURE_RT_WRITE_ONLY);

				if (!writeOnly
				&&  !isTransientDead(texture) )
				{
					texture.setState(m_commandBuffer, texture.m_sampledLayout);
					if (VK_NULL_HANDLE != texture.m_singleMsaaImage)
					{
						texture.setState(m_commandBuffer, texture.m_sampledLayout, true);
					}
				}
			}
		}

		void setDebugWireframe(bool _wireframe)
		{
			const bool wireframe = m_deviceFeatures.fillModeNonSolid && _wireframe;
			if (m_wireframe != wireframe)
			{
				m_wireframe = wireframe;
				m_pipelineStateCache.invalidate();
				pipelineMruReset();
			}
		}

		void setBlendState(VkPipelineColorBlendStateCreateInfo& _desc, const FrameBufferVK& _frameBuffer, uint64_t _state, uint32_t _rgba = 0)
		{
			VkPipelineColorBlendAttachmentState* bas = const_cast<VkPipelineColorBlendAttachmentState*>(_desc.pAttachments);

			uint8_t writeMask = 0;
			writeMask |= (_state & BGFX_STATE_WRITE_R) ? VK_COLOR_COMPONENT_R_BIT : 0;
			writeMask |= (_state & BGFX_STATE_WRITE_G) ? VK_COLOR_COMPONENT_G_BIT : 0;
			writeMask |= (_state & BGFX_STATE_WRITE_B) ? VK_COLOR_COMPONENT_B_BIT : 0;
			writeMask |= (_state & BGFX_STATE_WRITE_A) ? VK_COLOR_COMPONENT_A_BIT : 0;

			bas->blendEnable = !!(BGFX_STATE_BLEND_MASK & _state);

			{
				const uint32_t blend    = uint32_t( (_state & BGFX_STATE_BLEND_MASK         ) >> BGFX_STATE_BLEND_SHIFT);
				const uint32_t equation = uint32_t( (_state & BGFX_STATE_BLEND_EQUATION_MASK) >> BGFX_STATE_BLEND_EQUATION_SHIFT);

				const uint32_t srcRGB = (blend      ) & 0xf;
				const uint32_t dstRGB = (blend >>  4) & 0xf;
				const uint32_t srcA   = (blend >>  8) & 0xf;
				const uint32_t dstA   = (blend >> 12) & 0xf;

				const uint32_t equRGB = (equation     ) & 0x7;
				const uint32_t equA   = (equation >> 3) & 0x7;

				bas->srcColorBlendFactor = s_blendFactor[srcRGB][0];
				bas->dstColorBlendFactor = s_blendFactor[dstRGB][0];
				bas->colorBlendOp        = s_blendEquation[equRGB];

				bas->srcAlphaBlendFactor = s_blendFactor[srcA][1];
				bas->dstAlphaBlendFactor = s_blendFactor[dstA][1];
				bas->alphaBlendOp        = s_blendEquation[equA];

				bas->colorWriteMask = writeMask;
			}


			const uint32_t numAttachments = NULL == _frameBuffer.m_nwh
				? _frameBuffer.m_num
				: 1
				;

			if (!!(BGFX_STATE_BLEND_INDEPENDENT & _state)
			&&  m_deviceFeatures.independentBlend )
			{
				for (uint32_t ii = 1, rgba = _rgba; ii < numAttachments; ++ii, rgba >>= 11)
				{
					++bas;
					bas->blendEnable =  0 != (rgba & 0x7ff);

					const uint32_t src      = (rgba     ) & 0xf;
					const uint32_t dst      = (rgba >> 4) & 0xf;
					const uint32_t equation = (rgba >> 8) & 0x7;

					bas->srcColorBlendFactor = s_blendFactor[src][0];
					bas->dstColorBlendFactor = s_blendFactor[dst][0];
					bas->colorBlendOp        = s_blendEquation[equation];

					bas->srcAlphaBlendFactor = s_blendFactor[src][1];
					bas->dstAlphaBlendFactor = s_blendFactor[dst][1];
					bas->alphaBlendOp        = s_blendEquation[equation];

					bas->colorWriteMask = writeMask;
				}
			}
			else
			{
				for (uint32_t ii = 1; ii < numAttachments; ++ii)
				{
					bx::memCopy(&bas[ii], bas, sizeof(VkPipelineColorBlendAttachmentState) );
				}
			}

			if (!_frameBuffer.isSwapChain() )
			{
				VkPipelineColorBlendAttachmentState* attachments = const_cast<VkPipelineColorBlendAttachmentState*>(_desc.pAttachments);

				for (uint32_t ii = 0; ii < numAttachments; ++ii)
				{
					if (isIntegerFormat(TextureFormat::Enum(m_textures[_frameBuffer.m_texture[ii].idx].m_textureFormat) ) )
					{
						attachments[ii].blendEnable = VK_FALSE;
					}
				}
			}

			_desc.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
			_desc.pNext = NULL;
			_desc.flags = 0;
			_desc.logicOpEnable = VK_FALSE;
			_desc.logicOp       = VK_LOGIC_OP_CLEAR;
			_desc.attachmentCount = numAttachments;
			_desc.blendConstants[0] = 0.0f;
			_desc.blendConstants[1] = 0.0f;
			_desc.blendConstants[2] = 0.0f;
			_desc.blendConstants[3] = 0.0f;
		}

		void setRasterizerState(VkPipelineRasterizationStateCreateInfo& _desc, uint64_t _state, bool _wireframe = false, bool _depthClamp = false, int32_t _depthBias = 0, float _slopeScale = 0.0f, float _clamp = 0.0f)
		{
			const uint32_t cull = (_state&BGFX_STATE_CULL_MASK) >> BGFX_STATE_CULL_SHIFT;

			_desc.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
			_desc.pNext = NULL;
			_desc.flags = 0;
			_desc.depthClampEnable = m_deviceFeatures.depthClamp && _depthClamp;
			_desc.rasterizerDiscardEnable = VK_FALSE;
			_desc.polygonMode = m_deviceFeatures.fillModeNonSolid && _wireframe
				? VK_POLYGON_MODE_LINE
				: VK_POLYGON_MODE_FILL
				;
			_desc.cullMode  = s_cullMode[cull];
			_desc.frontFace = (_state&BGFX_STATE_FRONT_CCW) ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
			// WebGPU/D3D-style integer depth bias maps directly onto Vulkan's constant
			// factor (both are scaled by the implementation's minimum resolvable depth).
			_desc.depthBiasEnable = (0 != _depthBias || 0.0f != _slopeScale || 0.0f != _clamp) ? VK_TRUE : VK_FALSE;
			_desc.depthBiasConstantFactor = float(_depthBias);
			_desc.depthBiasClamp          = _clamp;
			_desc.depthBiasSlopeFactor    = _slopeScale;
			_desc.lineWidth               = 1.0f;
		}

		void setConservativeRasterizerState(VkPipelineRasterizationConservativeStateCreateInfoEXT& _desc, uint64_t _state)
		{
			_desc.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT;
			_desc.pNext = NULL;
			_desc.flags = 0;
			_desc.conservativeRasterizationMode = (_state&BGFX_STATE_CONSERVATIVE_RASTER)
				? VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT
				: VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT
				;
			_desc.extraPrimitiveOverestimationSize = 0.0f;
		}

		void setLineRasterizerState(VkPipelineRasterizationLineStateCreateInfoEXT& _desc, uint64_t _state)
		{
			_desc.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_LINE_STATE_CREATE_INFO_EXT;
			_desc.pNext = NULL;

			const uint64_t pt = _state & BGFX_STATE_PT_MASK;

			const bool bresenham = true
				&& m_bresenhamLineSupport
				&& 0 == (_state & (BGFX_STATE_MSAA | BGFX_STATE_BLEND_ALPHA_TO_COVERAGE) )
				&& (false
					|| m_wireframe
					|| BGFX_STATE_PT_LINES     == pt
					|| BGFX_STATE_PT_LINESTRIP == pt
					)
				;

			_desc.lineRasterizationMode = (_state & BGFX_STATE_LINEAA)
				? VK_LINE_RASTERIZATION_MODE_RECTANGULAR_SMOOTH_EXT
				: bresenham
				? VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT
				: VK_LINE_RASTERIZATION_MODE_DEFAULT_EXT
				;
			_desc.stippledLineEnable = VK_FALSE;
			_desc.lineStippleFactor = 0;
			_desc.lineStipplePattern = 0;
		}

		void setDepthStencilState(VkPipelineDepthStencilStateCreateInfo& _desc, uint64_t _state, uint64_t _stencil = 0)
		{
			const uint32_t fstencil = unpackStencil(0, _stencil);
			uint32_t func = (_state&BGFX_STATE_DEPTH_TEST_MASK)>>BGFX_STATE_DEPTH_TEST_SHIFT;

			_desc.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
			_desc.pNext = NULL;
			_desc.flags = 0;
			_desc.depthTestEnable  = 0 != func;
			_desc.depthWriteEnable = !!(BGFX_STATE_WRITE_Z & _state);
			_desc.depthCompareOp   = s_cmpFunc[func];
			_desc.depthBoundsTestEnable = VK_FALSE;

			_desc.stencilTestEnable = stencilEnabled(_stencil);

			uint32_t frontAndBack = stencilFrontAndBack(_stencil);
			uint32_t bstencil = frontAndBack ? unpackStencil(1, _stencil) : fstencil;

			_desc.front.failOp      = s_stencilOp[(fstencil & BGFX_STENCIL_OP_FAIL_S_MASK) >> BGFX_STENCIL_OP_FAIL_S_SHIFT];
			_desc.front.passOp      = s_stencilOp[(fstencil & BGFX_STENCIL_OP_PASS_Z_MASK) >> BGFX_STENCIL_OP_PASS_Z_SHIFT];
			_desc.front.depthFailOp = s_stencilOp[(fstencil & BGFX_STENCIL_OP_FAIL_Z_MASK) >> BGFX_STENCIL_OP_FAIL_Z_SHIFT];
			_desc.front.compareOp   = s_cmpFunc[(fstencil & BGFX_STENCIL_TEST_MASK) >> BGFX_STENCIL_TEST_SHIFT];
			_desc.front.compareMask = UINT32_MAX;
			_desc.front.writeMask   = UINT32_MAX;
			_desc.front.reference   = 0;

			_desc.back.failOp       = s_stencilOp[(bstencil & BGFX_STENCIL_OP_FAIL_S_MASK) >> BGFX_STENCIL_OP_FAIL_S_SHIFT];
			_desc.back.passOp       = s_stencilOp[(bstencil & BGFX_STENCIL_OP_PASS_Z_MASK) >> BGFX_STENCIL_OP_PASS_Z_SHIFT];
			_desc.back.depthFailOp  = s_stencilOp[(bstencil & BGFX_STENCIL_OP_FAIL_Z_MASK) >> BGFX_STENCIL_OP_FAIL_Z_SHIFT];
			_desc.back.compareOp    = s_cmpFunc[(bstencil&BGFX_STENCIL_TEST_MASK) >> BGFX_STENCIL_TEST_SHIFT];
			_desc.back.compareMask  = UINT32_MAX;
			_desc.back.writeMask    = UINT32_MAX;
			_desc.back.reference    = 0;

			_desc.minDepthBounds = 0.0f;
			_desc.maxDepthBounds = 1.0f;
		}

		void setInputLayout(VkPipelineVertexInputStateCreateInfo& _vertexInputState, uint8_t _numStream, const VertexLayout** _layout, const ProgramVK& _program, uint8_t _numInstanceData)
		{
			_vertexInputState.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
			_vertexInputState.pNext = NULL;
			_vertexInputState.flags = 0;

			_vertexInputState.vertexBindingDescriptionCount   = 0;
			_vertexInputState.vertexAttributeDescriptionCount = 0;

			uint16_t unsettedAttr[Attrib::Count];
			bx::memCopy(unsettedAttr, _program.m_vsh->m_attrMask, sizeof(uint16_t) * Attrib::Count);

			for (uint8_t stream = 0; stream < _numStream; ++stream)
			{
				VertexLayout layout;
				bx::memCopy(&layout, _layout[stream], sizeof(VertexLayout) );
				const uint16_t* attrMask = _program.m_vsh->m_attrMask;

				for (uint32_t ii = 0; ii < Attrib::Count; ++ii)
				{
					uint16_t mask = attrMask[ii];
					uint16_t attr = (layout.m_attributes[ii] & mask);
					layout.m_attributes[ii] = attr == 0 || attr == UINT16_MAX ? UINT16_MAX : attr;

					if (unsettedAttr[ii] && attr != UINT16_MAX)
					{
						unsettedAttr[ii] = 0;
					}
				}

				fillVertexLayout(_program.m_vsh, _vertexInputState, layout);
			}

			for (uint32_t ii = 0; ii < Attrib::Count; ++ii)
			{
				if (0 < unsettedAttr[ii])
				{
					uint32_t numAttribs  = _vertexInputState.vertexAttributeDescriptionCount;
					VkVertexInputAttributeDescription* inputAttrib = const_cast<VkVertexInputAttributeDescription*>(_vertexInputState.pVertexAttributeDescriptions + numAttribs);
					inputAttrib->location = _program.m_vsh->m_attrRemap[ii];
					inputAttrib->binding  = 0;
					inputAttrib->format = VK_FORMAT_R32G32B32_SFLOAT;
					inputAttrib->offset = 0;
					_vertexInputState.vertexAttributeDescriptionCount++;
				}
			}

			if (0 < _numInstanceData)
			{
				fillInstanceBinding(_program.m_vsh, _vertexInputState, _numInstanceData);
			}

			const uint32_t numFallback = 0 < _numStream ? BX_COUNTOF(_program.m_vsh->m_instanceLocation) : 0;

			for (uint32_t ii = _numInstanceData; ii < numFallback; ++ii)
			{
				const uint8_t location = _program.m_vsh->m_instanceLocation[ii];

				if (UINT8_MAX == location)
				{
					continue;
				}

				VkVertexInputAttributeDescription* inputAttrib = const_cast<VkVertexInputAttributeDescription*>(_vertexInputState.pVertexAttributeDescriptions + _vertexInputState.vertexAttributeDescriptionCount);
				inputAttrib->location = location;
				inputAttrib->binding  = 0;
				inputAttrib->format   = VK_FORMAT_R8G8B8A8_UNORM;
				inputAttrib->offset   = 0;
				_vertexInputState.vertexAttributeDescriptionCount++;
			}
		}

		VkResult getRenderPass(uint8_t _num, const VkFormat* _formats, const VkImageAspectFlags* _aspects, const bool* _resolve, VkSampleCountFlagBits _samples, uint16_t _clearFlags, uint8_t _depthFlags, ::VkRenderPass* _outRenderPass, uint32_t* _outHashKey, const bool* _transient = NULL)
		{
			VkResult result = VK_SUCCESS;

			if (VK_SAMPLE_COUNT_1_BIT == _samples)
			{
				_resolve = NULL;
			}

			bx::HashMurmur2A hash;
			hash.begin();
			hash.add(_samples);
			hash.add(_formats, sizeof(VkFormat) * _num);
			hash.add(_clearFlags);
			hash.add(_depthFlags);
			hash.add(uint8_t(0
				| (NULL != _resolve   ? 1 : 0)
				| (NULL != _transient ? 2 : 0)
				) );
			if (NULL != _resolve)
			{
				hash.add(_resolve, sizeof(bool) * _num);
			}
			if (NULL != _transient)
			{
				hash.add(_transient, sizeof(bool) * _num);
			}
			uint32_t hashKey = hash.end();

			if (NULL != _outHashKey)
			{
				*_outHashKey = hashKey;
			}

			VkRenderPass renderPass = m_renderPassCache.find(hashKey);

			if (VK_NULL_HANDLE != renderPass)
			{
				*_outRenderPass = renderPass;
				return result;
			}

			VkAttachmentDescription ad[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS * 2];

			for (uint8_t ii = 0; ii < (_num * 2); ++ii)
			{
				ad[ii].flags          = 0;
				ad[ii].format         = VK_FORMAT_UNDEFINED;
				ad[ii].samples        = _samples;
				ad[ii].loadOp         = VK_ATTACHMENT_LOAD_OP_LOAD;
				ad[ii].storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
				ad[ii].stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
				ad[ii].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
				ad[ii].initialLayout  = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
				ad[ii].finalLayout    = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			}

			VkAttachmentReference colorAr[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			VkAttachmentReference resolveAr[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			VkAttachmentReference depthAr;
			VkAttachmentReference depthResolveAr;
			VkImageAspectFlags depthResolveAspect = 0;
			uint32_t numColorAr = 0;
			uint32_t numResolveAr = 0;

			colorAr[0].attachment   = VK_ATTACHMENT_UNUSED;
			colorAr[0].layout       = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			resolveAr[0].attachment = VK_ATTACHMENT_UNUSED;
			resolveAr[0].layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			depthAr.attachment      = VK_ATTACHMENT_UNUSED;
			depthAr.layout          = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
			depthResolveAr.attachment = VK_ATTACHMENT_UNUSED;
			depthResolveAr.layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

			for (uint8_t ii = 0; ii < _num; ++ii)
			{
				ad[ii].format = _formats[ii];

				if (_aspects[ii] & VK_IMAGE_ASPECT_COLOR_BIT)
				{
					colorAr[numColorAr].layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
					colorAr[numColorAr].attachment = ii;
					ad[numColorAr].loadOp = 0 != (_clearFlags & BGFX_CLEAR_COLOR) ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;

					const bool transient = NULL != _transient && _transient[ii];

					if (transient
					&&  VK_ATTACHMENT_LOAD_OP_LOAD == ad[numColorAr].loadOp)
					{
						ad[numColorAr].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
					}

					if (transient
					||  BGFX_CLEAR_NONE != (_clearFlags & (BGFX_CLEAR_DISCARD_COLOR_0 << ii) ) )
					{
						ad[numColorAr].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
					}

					resolveAr[numColorAr].layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
					resolveAr[numColorAr].attachment = VK_ATTACHMENT_UNUSED;
					if (NULL != _resolve
					&&  _resolve[ii])
					{
						const uint32_t resolve = _num + numResolveAr;

						ad[resolve].format  = _formats[ii];
						ad[resolve].samples = VK_SAMPLE_COUNT_1_BIT;
						ad[resolve].loadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;

						resolveAr[numColorAr].attachment = resolve;
						numResolveAr++;
					}

					numColorAr++;
				}
				else if (_aspects[ii] & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) )
				{
					const VkImageLayout layout = getDepthAttachmentLayout(_aspects[ii], _depthFlags);

					ad[ii].loadOp         = 0 != (_clearFlags & BGFX_CLEAR_DEPTH)           ? VK_ATTACHMENT_LOAD_OP_CLEAR      : VK_ATTACHMENT_LOAD_OP_LOAD;
					ad[ii].storeOp        = 0 != (_clearFlags & BGFX_CLEAR_DISCARD_DEPTH)   ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
					ad[ii].stencilLoadOp  = 0 != (_clearFlags & BGFX_CLEAR_STENCIL)         ? VK_ATTACHMENT_LOAD_OP_CLEAR      : VK_ATTACHMENT_LOAD_OP_LOAD;
					ad[ii].stencilStoreOp = 0 != (_clearFlags & BGFX_CLEAR_DISCARD_STENCIL) ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
					ad[ii].initialLayout  = layout;
					ad[ii].finalLayout    = layout;

					if (NULL != _transient
					&&  _transient[ii])
					{
						ad[ii].loadOp         = VK_ATTACHMENT_LOAD_OP_LOAD == ad[ii].loadOp        ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : ad[ii].loadOp;
						ad[ii].stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_LOAD == ad[ii].stencilLoadOp ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : ad[ii].stencilLoadOp;
						ad[ii].storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE;
						ad[ii].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
					}

					depthAr.layout     = layout;
					depthAr.attachment = ii;

					if (NULL != _resolve
					&&  _resolve[ii]
					&&  m_depthResolveSupported)
					{
						const uint32_t resolve = _num + numResolveAr;
						const bool hasStencil  = 0 != (_aspects[ii] & VK_IMAGE_ASPECT_STENCIL_BIT);

						ad[resolve].format         = _formats[ii];
						ad[resolve].samples        = VK_SAMPLE_COUNT_1_BIT;
						ad[resolve].loadOp         = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
						ad[resolve].stencilStoreOp = hasStencil ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
						ad[resolve].initialLayout  = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
						ad[resolve].finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

						depthResolveAr.attachment = resolve;
						depthResolveAspect        = _aspects[ii];
						numResolveAr++;
					}
				}
			}

			VkSubpassDescription sd[1];
			sd[0].flags                   = 0;
			sd[0].pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS;
			sd[0].inputAttachmentCount    = 0;
			sd[0].pInputAttachments       = NULL;
			sd[0].colorAttachmentCount    = bx::max<uint32_t>(numColorAr, 1);
			sd[0].pColorAttachments       = colorAr;
			sd[0].pResolveAttachments     = resolveAr;
			sd[0].pDepthStencilAttachment = &depthAr;
			sd[0].preserveAttachmentCount = 0;
			sd[0].pPreserveAttachments    = NULL;

			const VkPipelineStageFlags graphicsStages = 0
				| VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT
				| VK_PIPELINE_STAGE_VERTEX_INPUT_BIT
				| VK_PIPELINE_STAGE_VERTEX_SHADER_BIT
				| VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
				| VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT
				| VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT
				| VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
				;
			const VkPipelineStageFlags outsideStages = 0
				| graphicsStages
				| VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
				| VK_PIPELINE_STAGE_TRANSFER_BIT
				;

			VkSubpassDependency dep[2];

			dep[0].srcSubpass      = VK_SUBPASS_EXTERNAL;
			dep[0].dstSubpass      = 0;
			dep[0].srcStageMask    = outsideStages;
			dep[0].dstStageMask    = graphicsStages;
			dep[0].srcAccessMask   = VK_ACCESS_MEMORY_WRITE_BIT;
			dep[0].dstAccessMask   = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
			dep[0].dependencyFlags = 0;

			dep[1].srcSubpass      = BX_COUNTOF(sd)-1;
			dep[1].dstSubpass      = VK_SUBPASS_EXTERNAL;
			dep[1].srcStageMask    = graphicsStages;
			dep[1].dstStageMask    = outsideStages;
			dep[1].srcAccessMask   = VK_ACCESS_MEMORY_WRITE_BIT;
			dep[1].dstAccessMask   = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
			dep[1].dependencyFlags = 0;

			VkRenderPassCreateInfo rpi;
			rpi.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
			rpi.pNext           = NULL;
			rpi.flags           = 0;
			rpi.attachmentCount = _num + numResolveAr;
			rpi.pAttachments    = ad;
			rpi.subpassCount    = BX_COUNTOF(sd);
			rpi.pSubpasses      = sd;
			rpi.dependencyCount = BX_COUNTOF(dep);
			rpi.pDependencies   = dep;

			if (VK_ATTACHMENT_UNUSED != depthResolveAr.attachment)
			{
				VkAttachmentDescription2 ad2[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS * 2];

				for (uint32_t ii = 0; ii < rpi.attachmentCount; ++ii)
				{
					ad2[ii] =
					{
						.sType          = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2,
						.pNext          = NULL,
						.flags          = ad[ii].flags,
						.format         = ad[ii].format,
						.samples        = ad[ii].samples,
						.loadOp         = ad[ii].loadOp,
						.storeOp        = ad[ii].storeOp,
						.stencilLoadOp  = ad[ii].stencilLoadOp,
						.stencilStoreOp = ad[ii].stencilStoreOp,
						.initialLayout  = ad[ii].initialLayout,
						.finalLayout    = ad[ii].finalLayout,
					};
				}

				auto toReference2 = [](const VkAttachmentReference& _ar, VkImageAspectFlags _aspect)
				{
					return VkAttachmentReference2
					{
						.sType      = VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2,
						.pNext      = NULL,
						.attachment = _ar.attachment,
						.layout     = _ar.layout,
						.aspectMask = _aspect,
					};
				};

				VkAttachmentReference2 colorAr2[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
				VkAttachmentReference2 resolveAr2[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];

				for (uint32_t ii = 0; ii < sd[0].colorAttachmentCount; ++ii)
				{
					colorAr2[ii]   = toReference2(colorAr[ii], VK_IMAGE_ASPECT_COLOR_BIT);
					resolveAr2[ii] = toReference2(ii < numColorAr ? resolveAr[ii] : resolveAr[0], VK_IMAGE_ASPECT_COLOR_BIT);
				}

				const VkAttachmentReference2 depthAr2        = toReference2(depthAr,        depthResolveAspect);
				const VkAttachmentReference2 depthResolveAr2 = toReference2(depthResolveAr, depthResolveAspect);

				const bool resolveStencil = 0 != (depthResolveAspect & VK_IMAGE_ASPECT_STENCIL_BIT);

				const VkSubpassDescriptionDepthStencilResolve dsr =
				{
					.sType                          = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_DEPTH_STENCIL_RESOLVE,
					.pNext                          = NULL,
					.depthResolveMode               = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT,
					.stencilResolveMode             = resolveStencil ? VK_RESOLVE_MODE_SAMPLE_ZERO_BIT : VK_RESOLVE_MODE_NONE,
					.pDepthStencilResolveAttachment = &depthResolveAr2,
				};

				const VkSubpassDescription2 sd2[] =
				{
					{
						.sType                   = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2,
						.pNext                   = &dsr,
						.flags                   = 0,
						.pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS,
						.viewMask                = 0,
						.inputAttachmentCount    = 0,
						.pInputAttachments       = NULL,
						.colorAttachmentCount    = sd[0].colorAttachmentCount,
						.pColorAttachments       = colorAr2,
						.pResolveAttachments     = resolveAr2,
						.pDepthStencilAttachment = &depthAr2,
						.preserveAttachmentCount = 0,
						.pPreserveAttachments    = NULL,
					},
				};

				VkSubpassDependency2 dep2[BX_COUNTOF(dep)];

				for (uint32_t ii = 0; ii < BX_COUNTOF(dep); ++ii)
				{
					dep2[ii] =
					{
						.sType           = VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2,
						.pNext           = NULL,
						.srcSubpass      = dep[ii].srcSubpass,
						.dstSubpass      = dep[ii].dstSubpass,
						.srcStageMask    = dep[ii].srcStageMask,
						.dstStageMask    = dep[ii].dstStageMask,
						.srcAccessMask   = dep[ii].srcAccessMask,
						.dstAccessMask   = dep[ii].dstAccessMask,
						.dependencyFlags = dep[ii].dependencyFlags,
						.viewOffset      = 0,
					};
				}

				const VkRenderPassCreateInfo2 rpi2 =
				{
					.sType                   = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2,
					.pNext                   = NULL,
					.flags                   = 0,
					.attachmentCount         = rpi.attachmentCount,
					.pAttachments            = ad2,
					.subpassCount            = BX_COUNTOF(sd2),
					.pSubpasses              = sd2,
					.dependencyCount         = BX_COUNTOF(dep2),
					.pDependencies           = dep2,
					.correlatedViewMaskCount = 0,
					.pCorrelatedViewMasks    = NULL,
				};

				result = vkCreateRenderPass2KHR(m_device, &rpi2, m_allocatorCb, &renderPass);
			}
			else
			{
				result = vkCreateRenderPass(m_device, &rpi, m_allocatorCb, &renderPass);
			}

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create render pass error: vkCreateRenderPass failed %d: %s.", result, getName(result) );
				return result;
			}

			m_renderPassCache.add(hashKey, renderPass);

			*_outRenderPass = renderPass;

			return result;
		}

		VkResult getRenderPass(uint8_t _num, const Attachment* _attachments, uint16_t _clearFlags, ::VkRenderPass* _outRenderPass, uint32_t* _outHashKey = NULL, uint16_t _resolve = 0)
		{
			VkFormat formats[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			VkImageAspectFlags aspects[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			bool resolve[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			bool transient[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			bool anyTransient = false;
			VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
			uint8_t depthFlags = 0;

			for (uint8_t ii = 0; ii < _num; ++ii)
			{
				const TextureVK& texture = m_textures[_attachments[ii].handle.idx];
				formats[ii] = texture.getViewFormat(_attachments[ii].flags, BGFX_ATTACHMENT_SRGB);
				aspects[ii] = texture.m_aspectFlags;
				resolve[ii] = 0 != (_resolve & (1<<ii) );
				transient[ii] = 0 != (texture.m_flags & BGFX_TEXTURE_RT_TRANSIENT);
				anyTransient |= transient[ii];
				samples = texture.m_sampler.Sample;

				if (0 != (texture.m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) ) )
				{
					depthFlags = _attachments[ii].flags;
				}
			}

			return getRenderPass(_num, formats, aspects, 0 != _resolve ? resolve : NULL, samples, _clearFlags, depthFlags, _outRenderPass, _outHashKey, anyTransient ? transient : NULL);
		}

		uint16_t getResolveMask(const FrameBufferVK& _frameBuffer, const Rect& _renderArea, uint16_t& _clearFlags) const
		{
			uint16_t resolve = 0;

			if (_frameBuffer.isSwapChain() )
			{
				return resolve;
			}

			const bool covered = _renderArea.contains(_frameBuffer.m_resolveArea);

			for (uint8_t ii = 0; ii < _frameBuffer.m_numTh; ++ii)
			{
				const Attachment& at     = _frameBuffer.m_attachment[ii];
				const TextureVK& texture = m_textures[at.handle.idx];

				const bool depthStencil = 0 != (texture.m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) );
				const uint16_t discard  = depthStencil
					? BGFX_CLEAR_DISCARD_DEPTH
					: BGFX_CLEAR_DISCARD_COLOR_0<<ii
					;

				if (0 != (texture.m_flags & BGFX_TEXTURE_RT_TRANSIENT) )
				{
					const bool readOnly = depthStencil
						&& isReadOnlyDepthStencilLayout(getDepthAttachmentLayout(texture.m_aspectFlags, at.flags) )
						;

					resolve |= VK_NULL_HANDLE != texture.m_singleMsaaImage && !readOnly
						? 1<<ii
						: 0
						;
					continue;
				}

				if (0 == (_clearFlags & discard)
				||  VK_NULL_HANDLE == texture.m_singleMsaaImage)
				{
					continue;
				}

				const bx::EncodingType::Enum encoding = bx::EncodingType::Enum(bimg::getBlockInfo(bimg::TextureFormat::Enum(texture.m_requestedFormat) ).encoding);

				const bool inPass = true
					&& covered
					&& bx::EncodingType::Int  != encoding
					&& bx::EncodingType::Uint != encoding
					&& (!depthStencil
					|| (m_depthResolveSupported
					&&  0 != (texture.m_aspectFlags & VK_IMAGE_ASPECT_DEPTH_BIT)
					&&  !isReadOnlyDepthStencilLayout(getDepthAttachmentLayout(texture.m_aspectFlags, at.flags) ) ) )
					;

				if (inPass)
				{
					resolve |= 1<<ii;
				}
				else
				{
					_clearFlags &= ~discard;
				}
			}

			return resolve;
		}

		VkResult getRenderPass(const SwapChainVK& swapChain, uint16_t _clearFlags, ::VkRenderPass* _outRenderPass, uint32_t* _outHashKey = NULL)
		{
			const VkFormat formats[2] =
			{
				swapChain.m_sci.imageFormat,
				swapChain.m_depthStencilFormat
			};

			const VkImageAspectFlags aspects[2] =
			{
				VK_IMAGE_ASPECT_COLOR_BIT,
				swapChain.m_depthStencilAspect
			};

			const bool resolve[2] =
			{
				swapChain.m_supportsManualResolve ? false : true,
				false
			};

			const VkSampleCountFlagBits samples = swapChain.m_sampler.Sample;

			if (swapChain.m_supportsManualResolve
			&&  VK_SAMPLE_COUNT_1_BIT != samples)
			{
				_clearFlags &= ~BGFX_CLEAR_DISCARD_COLOR_0;
			}

			const uint8_t num = swapChain.hasDepthStencil()
				? BX_COUNTOF(formats)
				: 1
				;

			return getRenderPass(num, formats, aspects, resolve, samples, _clearFlags, 0, _outRenderPass, _outHashKey);
		}

		VkSampler getSampler(uint32_t _flags, VkFormat _format, const float _palette[][4], uint8_t _lodMin = 0, uint8_t _lodMax = UINT8_MAX)
		{
			uint32_t index = ( (_flags & BGFX_SAMPLER_BORDER_COLOR_MASK) >> BGFX_SAMPLER_BORDER_COLOR_SHIFT);
			index = bx::min<uint32_t>(BGFX_CONFIG_MAX_COLOR_PALETTE - 1, index);

			const uint32_t lod = (uint32_t(_lodMin) << 8) | _lodMax;

			_flags &= BGFX_SAMPLER_BITS_MASK;
			_flags &= ~(m_deviceFeatures.samplerAnisotropy ? 0 : (BGFX_SAMPLER_MIN_ANISOTROPIC | BGFX_SAMPLER_MAG_ANISOTROPIC) );

			// Force both min+max anisotropic, can't be set individually.
			_flags |= 0 != (_flags & (BGFX_SAMPLER_MIN_ANISOTROPIC|BGFX_SAMPLER_MAG_ANISOTROPIC) )
					? BGFX_SAMPLER_MIN_ANISOTROPIC|BGFX_SAMPLER_MAG_ANISOTROPIC
					: 0
					;

			const float* rgba = NULL == _palette
				? NULL
				: _palette[index]
				;

			const bool needColor = true
				&& needBorderColor(_flags)
				&& NULL != rgba
				&& m_borderColorSupport
				;

			uint32_t hashKey;
			VkSampler sampler = VK_NULL_HANDLE;
			if (!needColor)
			{
				bx::HashMurmur2A hash;
				hash.begin();
				hash.add(_flags);
				hash.add(-1);
				hash.add(VK_FORMAT_UNDEFINED);
				hash.add(lod);
				hashKey = hash.end();

				sampler = m_samplerCache.find(hashKey);
			}
			else
			{
				bx::HashMurmur2A hash;
				hash.begin();
				hash.add(_flags);
				hash.add(index);
				hash.add(_format);
				hash.add(lod);
				hashKey = hash.end();

				const uint32_t colorHashKey = m_samplerBorderColorCache.find(hashKey);
				const uint32_t newColorHashKey = bx::hash<bx::HashMurmur2A>(rgba, sizeof(float) * 4);
				if (newColorHashKey == colorHashKey)
				{
					sampler = m_samplerCache.find(hashKey);
				}
				else
				{
					m_samplerBorderColorCache.add(hashKey, newColorHashKey);
				}
			}

			if (VK_NULL_HANDLE != sampler)
			{
				return sampler;
			}

			const uint32_t cmpFunc = (_flags&BGFX_SAMPLER_COMPARE_MASK)>>BGFX_SAMPLER_COMPARE_SHIFT;

			const float maxLodBias = m_deviceProperties.limits.maxSamplerLodBias;
			const float lodBias = bx::clamp(float(BGFX_CONFIG_MIP_LOD_BIAS), -maxLodBias, maxLodBias);

			VkSamplerCreateInfo sci;
			sci.sType            = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
			sci.pNext            = NULL;
			sci.flags            = 0;
			sci.magFilter        = _flags & BGFX_SAMPLER_MAG_POINT ? VK_FILTER_NEAREST              : VK_FILTER_LINEAR;
			sci.minFilter        = _flags & BGFX_SAMPLER_MIN_POINT ? VK_FILTER_NEAREST              : VK_FILTER_LINEAR;
			sci.mipmapMode       = _flags & BGFX_SAMPLER_MIP_POINT ? VK_SAMPLER_MIPMAP_MODE_NEAREST : VK_SAMPLER_MIPMAP_MODE_LINEAR;
			sci.addressModeU     = s_textureAddress[(_flags&BGFX_SAMPLER_U_MASK)>>BGFX_SAMPLER_U_SHIFT];
			sci.addressModeV     = s_textureAddress[(_flags&BGFX_SAMPLER_V_MASK)>>BGFX_SAMPLER_V_SHIFT];
			sci.addressModeW     = s_textureAddress[(_flags&BGFX_SAMPLER_W_MASK)>>BGFX_SAMPLER_W_SHIFT];
			sci.mipLodBias       = lodBias;
			sci.anisotropyEnable = !!(_flags & (BGFX_SAMPLER_MIN_ANISOTROPIC | BGFX_SAMPLER_MAG_ANISOTROPIC) );
			sci.maxAnisotropy    = m_maxAnisotropy;
			sci.compareEnable    = 0 != cmpFunc;
			sci.compareOp        = s_cmpFunc[cmpFunc];
			sci.minLod           = float(_lodMin) * 0.25f;
			sci.maxLod           = UINT8_MAX == _lodMax ? VK_LOD_CLAMP_NONE : float(_lodMax) * 0.25f;
			sci.borderColor      = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
			sci.unnormalizedCoordinates = VK_FALSE;

			VkSamplerCustomBorderColorCreateInfoEXT cbcci;
			if (needColor)
			{
				cbcci.sType = VK_STRUCTURE_TYPE_SAMPLER_CUSTOM_BORDER_COLOR_CREATE_INFO_EXT;
				cbcci.pNext = NULL;
				cbcci.format = _format;
				bx::memCopy(cbcci.customBorderColor.float32, rgba, sizeof(cbcci.customBorderColor.float32) );

				sci.pNext = &cbcci;
				sci.borderColor = VK_BORDER_COLOR_FLOAT_CUSTOM_EXT;
			}

			VK_CHECK(vkCreateSampler(m_device, &sci, m_allocatorCb, &sampler) );

			m_samplerCache.add(hashKey, sampler);
			return sampler;
		}

		VkImageView getCachedImageView(TextureHandle _handle, uint32_t _mip, uint32_t _numMips, VkImageViewType _type, bool _stencil = false, uint32_t _firstLayer = 0, uint32_t _numLayers = UINT32_MAX, uint32_t _samplerFlags = 0, bool _msaa = false)
		{
			const TextureVK& texture = m_textures[_handle.idx];

			_stencil = _stencil && !!(texture.m_aspectFlags & VK_IMAGE_ASPECT_STENCIL_BIT);

			const uint32_t units = (VK_IMAGE_VIEW_TYPE_CUBE == _type || VK_IMAGE_VIEW_TYPE_CUBE_ARRAY == _type)
				? bx::max<uint32_t>(1, texture.m_numSides / 6)
				: texture.m_numSides
				;
			const uint32_t firstLayer = bx::min<uint32_t>(_firstLayer, units);
			const uint32_t numLayers  = bx::min<uint32_t>(_numLayers,  units - firstLayer);
			const uint32_t firstMip   = bx::min<uint32_t>(_mip,        texture.m_numMips);
			const uint32_t numMips    = bx::min<uint32_t>(_numMips,    texture.m_numMips - firstMip);

			const VkFormat format = texture.getViewFormat(_samplerFlags, BGFX_SAMPLER_SRGB);

			bx::HashMurmur2A hash;
			hash.begin();
			hash.add(_handle.idx);
			hash.add(firstMip);
			hash.add(numMips);
			hash.add(_type);
			hash.add(_stencil);
			hash.add(firstLayer);
			hash.add(numLayers);
			hash.add(format);
			hash.add(_msaa);
			uint32_t hashKey = hash.end();

			VkImageView* viewCached = m_imageViewCache.find(hashKey);

			if (NULL != viewCached)
			{
				return *viewCached;
			}

			const VkImageAspectFlags aspectMask = 0
				| VK_IMAGE_ASPECT_COLOR_BIT
				| ( _stencil ? VK_IMAGE_ASPECT_STENCIL_BIT : VK_IMAGE_ASPECT_DEPTH_BIT)
				;

			VkImageView view;
			VK_CHECK(texture.createView(firstLayer, numLayers, firstMip, numMips, _type, aspectMask, false, &view, format, _msaa) );
			m_imageViewCache.add(hashKey, view, _handle.idx);

			return view;
		}

		VkPipeline getResolveDepthPipeline(VkFormat _format, VkImageAspectFlags _aspect, ::VkRenderPass* _renderPass)
		{
			const ProgramVK& program = m_program[g_depthResolve->m_program[DepthResolve::Texture2DArray].idx];

			const bool resolve = false;
			uint32_t renderPassHashKey = 0;
			VK_CHECK(getRenderPass(1, &_format, &_aspect, &resolve, VK_SAMPLE_COUNT_1_BIT, BGFX_CLEAR_NONE, 0, _renderPass, &renderPassHashKey) );

			bx::HashMurmur2A murmur;
			murmur.begin();
			murmur.add(program.m_vsh->m_hash);
			murmur.add(program.m_fsh->m_hash);
			murmur.add(renderPassHashKey);
			const uint32_t hash = murmur.end();

			VkPipeline pipeline = m_pipelineStateCache.find(hash);

			if (VK_NULL_HANDLE != pipeline)
			{
				return pipeline;
			}

			const VkPipelineShaderStageCreateInfo shaderStages[] =
			{
				{
					.sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
					.pNext               = NULL,
					.flags               = 0,
					.stage               = VK_SHADER_STAGE_VERTEX_BIT,
					.module              = program.m_vsh->m_module,
					.pName               = "main",
					.pSpecializationInfo = NULL,
				},
				{
					.sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
					.pNext               = NULL,
					.flags               = 0,
					.stage               = VK_SHADER_STAGE_FRAGMENT_BIT,
					.module              = program.m_fsh->m_module,
					.pName               = "main",
					.pSpecializationInfo = NULL,
				},
			};

			const VkPipelineVertexInputStateCreateInfo vertexInputState =
			{
				.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
				.pNext                           = NULL,
				.flags                           = 0,
				.vertexBindingDescriptionCount   = 0,
				.pVertexBindingDescriptions      = NULL,
				.vertexAttributeDescriptionCount = 0,
				.pVertexAttributeDescriptions    = NULL,
			};

			const VkPipelineInputAssemblyStateCreateInfo inputAssemblyState =
			{
				.sType                  = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
				.pNext                  = NULL,
				.flags                  = 0,
				.topology               = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
				.primitiveRestartEnable = VK_FALSE,
			};

			const VkPipelineViewportStateCreateInfo viewportState =
			{
				.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
				.pNext         = NULL,
				.flags         = 0,
				.viewportCount = 1,
				.pViewports    = NULL,
				.scissorCount  = 1,
				.pScissors     = NULL,
			};

			VkPipelineRasterizationStateCreateInfo rasterizationState;
			setRasterizerState(rasterizationState, 0);

			const VkPipelineMultisampleStateCreateInfo multisampleState =
			{
				.sType                 = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
				.pNext                 = NULL,
				.flags                 = 0,
				.rasterizationSamples  = VK_SAMPLE_COUNT_1_BIT,
				.sampleShadingEnable   = VK_FALSE,
				.minSampleShading      = 0.0f,
				.pSampleMask           = NULL,
				.alphaToCoverageEnable = VK_FALSE,
				.alphaToOneEnable      = VK_FALSE,
			};

			VkPipelineDepthStencilStateCreateInfo depthStencilState;
			setDepthStencilState(depthStencilState, BGFX_STATE_DEPTH_TEST_ALWAYS|BGFX_STATE_WRITE_Z);

			const VkPipelineColorBlendAttachmentState blendAttachmentState =
			{
				.blendEnable         = VK_FALSE,
				.srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
				.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO,
				.colorBlendOp        = VK_BLEND_OP_ADD,
				.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
				.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
				.alphaBlendOp        = VK_BLEND_OP_ADD,
				.colorWriteMask      = 0,
			};

			const VkPipelineColorBlendStateCreateInfo colorBlendState =
			{
				.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
				.pNext           = NULL,
				.flags           = 0,
				.logicOpEnable   = VK_FALSE,
				.logicOp         = VK_LOGIC_OP_CLEAR,
				.attachmentCount = 1,
				.pAttachments    = &blendAttachmentState,
				.blendConstants  = { 0.0f, 0.0f, 0.0f, 0.0f },
			};

			const VkDynamicState dynamicStates[] =
			{
				VK_DYNAMIC_STATE_VIEWPORT,
				VK_DYNAMIC_STATE_SCISSOR,
			};

			const VkPipelineDynamicStateCreateInfo dynamicState =
			{
				.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
				.pNext             = NULL,
				.flags             = 0,
				.dynamicStateCount = BX_COUNTOF(dynamicStates),
				.pDynamicStates    = dynamicStates,
			};

			const VkGraphicsPipelineCreateInfo graphicsPipeline =
			{
				.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
				.pNext               = NULL,
				.flags               = 0,
				.stageCount          = BX_COUNTOF(shaderStages),
				.pStages             = shaderStages,
				.pVertexInputState   = &vertexInputState,
				.pInputAssemblyState = &inputAssemblyState,
				.pTessellationState  = NULL,
				.pViewportState      = &viewportState,
				.pRasterizationState = &rasterizationState,
				.pMultisampleState   = &multisampleState,
				.pDepthStencilState  = &depthStencilState,
				.pColorBlendState    = &colorBlendState,
				.pDynamicState       = &dynamicState,
				.layout              = program.m_pipelineLayout,
				.renderPass          = *_renderPass,
				.subpass             = 0,
				.basePipelineHandle  = VK_NULL_HANDLE,
				.basePipelineIndex   = 0,
			};

			VK_CHECK(vkCreateGraphicsPipelines(m_device, m_pipelineCache, 1, &graphicsPipeline, m_allocatorCb, &pipeline) );

			m_pipelineStateCache.add(hash, pipeline);

			return pipeline;
		}

		void resolveDepth(VkCommandBuffer _commandBuffer, TextureVK& _texture, uint32_t _layer, uint32_t _numLayers, uint32_t _mip, const Rect& _rect)
		{
			const ProgramVK& program = m_program[g_depthResolve->m_program[DepthResolve::Texture2DArray].idx];

			::VkRenderPass renderPass = VK_NULL_HANDLE;
			const VkPipeline pipeline = getResolveDepthPipeline(_texture.m_format, _texture.m_aspectFlags, &renderPass);

			_texture.setState(_commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			_texture.setState(_commandBuffer, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, true);

			const uint32_t width  = bx::max<uint32_t>(_texture.m_width  >> _mip, 1);
			const uint32_t height = bx::max<uint32_t>(_texture.m_height >> _mip, 1);

			const VkViewport vp =
			{
				.x        = 0.0f,
				.y        = 0.0f,
				.width    = float(width),
				.height   = float(height),
				.minDepth = 0.0f,
				.maxDepth = 1.0f,
			};

			const VkRect2D rc =
			{
				.offset = { .x     = _rect.m_x,     .y      = _rect.m_y      },
				.extent = { .width = _rect.m_width, .height = _rect.m_height },
			};

			for (uint32_t ii = _layer, end = _layer + _numLayers; ii < end; ++ii)
			{
				const VkImageViewCreateInfo ivciMsaa =
				{
					.sType      = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
					.pNext      = NULL,
					.flags      = 0,
					.image      = _texture.m_textureImage,
					.viewType   = VK_IMAGE_VIEW_TYPE_2D_ARRAY,
					.format     = _texture.m_format,
					.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY },
					.subresourceRange =
					{
						.aspectMask     = VK_IMAGE_ASPECT_DEPTH_BIT,
						.baseMipLevel   = 0,
						.levelCount     = 1,
						.baseArrayLayer = ii,
						.layerCount     = 1,
					},
				};

				const VkImageViewCreateInfo ivciResolve =
				{
					.sType      = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
					.pNext      = NULL,
					.flags      = 0,
					.image      = _texture.m_singleMsaaImage,
					.viewType   = VK_IMAGE_VIEW_TYPE_2D,
					.format     = _texture.m_format,
					.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY },
					.subresourceRange =
					{
						.aspectMask     = _texture.m_aspectFlags,
						.baseMipLevel   = _mip,
						.levelCount     = 1,
						.baseArrayLayer = ii,
						.layerCount     = 1,
					},
				};

				VkImageView views[2];
				VK_CHECK(vkCreateImageView(m_device, &ivciMsaa,    m_allocatorCb, &views[0]) );
				VK_CHECK(vkCreateImageView(m_device, &ivciResolve, m_allocatorCb, &views[1]) );

				const VkFramebufferCreateInfo fci =
				{
					.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
					.pNext           = NULL,
					.flags           = 0,
					.renderPass      = renderPass,
					.attachmentCount = 1,
					.pAttachments    = &views[1],
					.width           = width,
					.height          = height,
					.layers          = 1,
				};

				VkFramebuffer framebuffer;
				VK_CHECK(vkCreateFramebuffer(m_device, &fci, m_allocatorCb, &framebuffer) );

				const VkDescriptorSet descriptorSet = allocDescriptorSet(program.m_descriptorSetLayout);

				const VkDescriptorImageInfo imageInfo =
				{
					.sampler     = VK_NULL_HANDLE,
					.imageView   = views[0],
					.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
				};

				const VkWriteDescriptorSet wds =
				{
					.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.pNext            = NULL,
					.dstSet           = descriptorSet,
					.dstBinding       = program.m_bindInfo[0].binding,
					.dstArrayElement  = 0,
					.descriptorCount  = 1,
					.descriptorType   = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
					.pImageInfo       = &imageInfo,
					.pBufferInfo      = NULL,
					.pTexelBufferView = NULL,
				};

				vkUpdateDescriptorSets(m_device, 1, &wds, 0, NULL);

				const VkRenderPassBeginInfo rpbi =
				{
					.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
					.pNext           = NULL,
					.renderPass      = renderPass,
					.framebuffer     = framebuffer,
					.renderArea      = rc,
					.clearValueCount = 0,
					.pClearValues    = NULL,
				};

				vkCmdBeginRenderPass(_commandBuffer, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
				vkCmdBindPipeline(_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
				vkCmdSetViewport(_commandBuffer, 0, 1, &vp);
				vkCmdSetScissor(_commandBuffer, 0, 1, &rc);
				vkCmdBindDescriptorSets(_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, program.m_pipelineLayout, 0, 1, &descriptorSet, 0, NULL);
				vkCmdDraw(_commandBuffer, 3, 1, 0, 0);
				vkCmdEndRenderPass(_commandBuffer);

				release(framebuffer);
				release(views[0]);
				release(views[1]);
			}
		}

		VkPipeline getPipeline(ProgramHandle _program)
		{
			ProgramVK& program = m_program[_program.idx];

			bx::HashMurmur2A murmur;
			murmur.begin();
			murmur.add(program.m_vsh->m_hash);
			const uint32_t hash = murmur.end();

			VkPipeline pipeline = m_pipelineStateCache.find(hash);

			if (VK_NULL_HANDLE != pipeline)
			{
				return pipeline;
			}

			PipelineRequestVK  immediate;
			PipelineRequestVK* request = pipelineRequest(hash, immediate);

			if (NULL == request)
			{
				return VK_NULL_HANDLE;
			}

			*request =
			{
				.m_hash            = hash,
				.m_state           = 0,
				.m_stencil         = 0,
				.m_rgba            = 0,
				.m_sampleMask      = UINT32_MAX,
				.m_depthBias       = 0,
				.m_slopeScale      = 0.0f,
				.m_biasClamp       = 0.0f,
				.m_fbh             = BGFX_INVALID_HANDLE,
				.m_program         = _program,
				.m_numStreams      = 0,
				.m_numInstanceData = 0,
				.m_depthClamp      = false,
				.m_compute         = true,
				.m_layouts         = {},
				.m_cachedData      = NULL,
				.m_cachedSize      = 0,
				.m_cache           = VK_NULL_HANDLE,
				.m_pipeline        = VK_NULL_HANDLE,
				.m_result          = VK_SUCCESS,
			};

			if (m_pipelineRequestsDeferred)
			{
				return VK_NULL_HANDLE;
			}

			createPipeline(*request);

			return finishPipeline(*request);
		}

		VkPipeline getPipeline(uint64_t _state, uint32_t _rgba, uint64_t _stencil, uint8_t _numStreams, const VertexLayout** _layouts, ProgramHandle _program, uint8_t _numInstanceData, bool _depthClamp = false, int32_t _depthBias = 0, float _slopeScale = 0.0f, float _biasClamp = 0.0f, uint32_t _sampleMask = UINT32_MAX)
		{
			ProgramVK& program = m_program[_program.idx];

			_state &= 0
				| BGFX_STATE_WRITE_MASK
				| BGFX_STATE_DEPTH_TEST_MASK
				| BGFX_STATE_BLEND_MASK
				| BGFX_STATE_BLEND_EQUATION_MASK
				| (g_caps.supported & BGFX_CAPS_BLEND_INDEPENDENT ? BGFX_STATE_BLEND_INDEPENDENT : 0)
				| BGFX_STATE_BLEND_ALPHA_TO_COVERAGE
				| BGFX_STATE_CULL_MASK
				| BGFX_STATE_FRONT_CCW
				| BGFX_STATE_MSAA
				| (m_lineAASupport ? BGFX_STATE_LINEAA : 0)
				| (g_caps.supported & BGFX_CAPS_CONSERVATIVE_RASTER ? BGFX_STATE_CONSERVATIVE_RASTER : 0)
				| BGFX_STATE_PT_MASK
				;

			_stencil &= kStencilNoRefAndRwMask;

			const FrameBufferVK& frameBuffer = getFrameBuffer(m_fbh);

			PipelineMru key
			{
				.state           = _state,
				.stencil         = _stencil,
				.rgba            = _rgba,
				.sampleMask      = _sampleMask,
				.vshHash         = program.m_vsh->m_hash,
				.fshHash         = NULL != program.m_fsh ? program.m_fsh->m_hash : 0,
				.renderPassHash  = frameBuffer.m_renderPassHashKey,
				.layoutHash      = {},
				.depthBias       = _depthBias,
				.slopeScale      = _slopeScale,
				.biasClamp       = _biasClamp,
				.pipeline        = VK_NULL_HANDLE,
				.program         = _program.idx,
				.numStreams      = _numStreams,
				.numInstanceData = _numInstanceData,
				.depthClamp      = _depthClamp,
			};

			for (uint32_t ii = 0; ii < _numStreams; ++ii)
			{
				key.layoutHash[ii] = _layouts[ii]->m_hash;
			}

			for (uint32_t ii = 0; ii < m_pipelineMruNum; ++ii)
			{
				if (m_pipelineMru[ii].equals(key) )
				{
					return m_pipelineMru[ii].pipeline;
				}
			}

			VertexLayout layout;
			if (0 < _numStreams)
			{
				bx::memCopy(&layout, _layouts[0], sizeof(VertexLayout) );
				const uint16_t* attrMask = program.m_vsh->m_attrMask;

				for (uint32_t ii = 0; ii < Attrib::Count; ++ii)
				{
					uint16_t mask = attrMask[ii];
					uint16_t attr = (layout.m_attributes[ii] & mask);
					layout.m_attributes[ii] = attr == 0 ? UINT16_MAX : attr == UINT16_MAX ? 0 : attr;
				}
			}

			bx::HashMurmur2A murmur;
			murmur.begin();
			murmur.add(_state);
			murmur.add(!!(BGFX_STATE_BLEND_INDEPENDENT & _state) ? _rgba : 0);
			murmur.add(_sampleMask);
			murmur.add(_stencil);
			murmur.add(program.m_vsh->m_hash);
			murmur.add(program.m_vsh->m_attrMask, sizeof(program.m_vsh->m_attrMask) );

			if (NULL != program.m_fsh)
			{
				murmur.add(program.m_fsh->m_hash);
			}

			for (uint8_t ii = 0; ii < _numStreams; ++ii)
			{
				murmur.add(_layouts[ii]->m_hash);
			}

			murmur.add(layout.m_attributes, sizeof(layout.m_attributes) );
			murmur.add(_numInstanceData);
			murmur.add(_depthClamp);
			murmur.add(_depthBias);
			murmur.add(_slopeScale);
			murmur.add(_biasClamp);
			murmur.add(frameBuffer.m_renderPassHashKey);
			const uint32_t hash = murmur.end();

			VkPipeline pipeline = m_pipelineStateCache.find(hash);

			if (VK_NULL_HANDLE != pipeline)
			{
				pipelineMruAdd(key, pipeline);
				return pipeline;
			}

			PipelineRequestVK  immediate;
			PipelineRequestVK* request = pipelineRequest(hash, immediate);

			if (NULL == request)
			{
				return VK_NULL_HANDLE;
			}

			*request =
			{
				.m_hash            = hash,
				.m_state           = _state,
				.m_stencil         = _stencil,
				.m_rgba            = _rgba,
				.m_sampleMask      = _sampleMask,
				.m_depthBias       = _depthBias,
				.m_slopeScale      = _slopeScale,
				.m_biasClamp       = _biasClamp,
				.m_fbh             = m_fbh,
				.m_program         = _program,
				.m_numStreams      = _numStreams,
				.m_numInstanceData = _numInstanceData,
				.m_depthClamp      = _depthClamp,
				.m_compute         = false,
				.m_layouts         = {},
				.m_cachedData      = NULL,
				.m_cachedSize      = 0,
				.m_cache           = VK_NULL_HANDLE,
				.m_pipeline        = VK_NULL_HANDLE,
				.m_result          = VK_SUCCESS,
			};

			for (uint8_t ii = 0; ii < _numStreams; ++ii)
			{
				request->m_layouts[ii] = _layouts[ii];
			}

			if (m_pipelineRequestsDeferred)
			{
				return VK_NULL_HANDLE;
			}

			readPipelineCache(*request);
			createPipeline(*request);
			pipeline = finishPipeline(*request);
			pipelineMruAdd(key, pipeline);

			return pipeline;
		}

		PipelineRequestVK* pipelineRequest(uint32_t _hash, PipelineRequestVK& _immediate)
		{
			if (!m_pipelineRequestsDeferred)
			{
				return &_immediate;
			}

			for (uint32_t ii = 0; ii < m_numPipelineRequests; ++ii)
			{
				if (_hash == m_pipelineRequests[ii].m_hash)
				{
					return NULL;
				}
			}

			return m_numPipelineRequests < BX_COUNTOF(m_pipelineRequests)
				? &m_pipelineRequests[m_numPipelineRequests++]
				: NULL
				;
		}

		void readPipelineCache(PipelineRequestVK& _request)
		{
			const uint32_t length = g_callback->cacheReadSize(_request.m_hash);

			if (0 == length)
			{
				return;
			}

			_request.m_cachedData = bx::allocPtr(g_allocatorBlk, length);

			if (g_callback->cacheRead(_request.m_hash, _request.m_cachedData, length) )
			{
				BX_TRACE("Loading cached pipeline state (size %d).", length);
				_request.m_cachedSize = length;
			}
		}

		void createPipeline(PipelineRequestVK& _request)
		{
			const ProgramVK& program = m_program[_request.m_program.idx];

			if (_request.m_compute)
			{
				VkComputePipelineCreateInfo cpci;
				cpci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
				cpci.pNext = NULL;
				cpci.flags = 0;

				cpci.stage.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
				cpci.stage.pNext  = NULL;
				cpci.stage.flags  = 0;
				cpci.stage.stage  = VK_SHADER_STAGE_COMPUTE_BIT;
				cpci.stage.module = program.m_vsh->m_module;
				cpci.stage.pName  = "main";
				cpci.stage.pSpecializationInfo = NULL;

				cpci.layout             = program.m_pipelineLayout;
				cpci.basePipelineHandle = VK_NULL_HANDLE;
				cpci.basePipelineIndex  = 0;

				_request.m_result = vkCreateComputePipelines(m_device, m_pipelineCache, 1, &cpci, m_allocatorCb, &_request.m_pipeline);

				return;
			}

			const FrameBufferVK& frameBuffer = getFrameBuffer(_request.m_fbh);

			VkPipelineColorBlendAttachmentState blendAttachmentState[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			VkPipelineColorBlendStateCreateInfo colorBlendState;
			colorBlendState.pAttachments = blendAttachmentState;
			setBlendState(colorBlendState, frameBuffer, _request.m_state, _request.m_rgba);

			VkPipelineInputAssemblyStateCreateInfo inputAssemblyState;
			inputAssemblyState.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
			inputAssemblyState.pNext = NULL;
			inputAssemblyState.flags = 0;
			inputAssemblyState.topology = s_primInfo[(_request.m_state&BGFX_STATE_PT_MASK) >> BGFX_STATE_PT_SHIFT].m_topology;
			inputAssemblyState.primitiveRestartEnable = (false
				|| VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP == inputAssemblyState.topology
				|| VK_PRIMITIVE_TOPOLOGY_LINE_STRIP     == inputAssemblyState.topology
				)
				? VK_TRUE
				: VK_FALSE
				;

			VkPipelineRasterizationStateCreateInfo rasterizationState;
			setRasterizerState(rasterizationState, _request.m_state, m_wireframe, _request.m_depthClamp, _request.m_depthBias, _request.m_slopeScale, _request.m_biasClamp);

			VkBaseInStructure* nextRasterizationState = (VkBaseInStructure*)&rasterizationState;

			VkPipelineRasterizationConservativeStateCreateInfoEXT conservativeRasterizationState;
			if (s_extension[Extension::EXT_conservative_rasterization].m_supported)
			{
				nextRasterizationState->pNext = (VkBaseInStructure*)&conservativeRasterizationState;
				nextRasterizationState = (VkBaseInStructure*)&conservativeRasterizationState;
				setConservativeRasterizerState(conservativeRasterizationState, _request.m_state);
			}

			VkPipelineRasterizationLineStateCreateInfoEXT lineRasterizationState;
			if (m_lineAASupport
			||  m_bresenhamLineSupport)
			{
				nextRasterizationState->pNext = (VkBaseInStructure*)&lineRasterizationState;
				nextRasterizationState = (VkBaseInStructure*)&lineRasterizationState;
				setLineRasterizerState(lineRasterizationState, _request.m_state);
			}

			VkPipelineDepthStencilStateCreateInfo depthStencilState;
			setDepthStencilState(depthStencilState, _request.m_state, _request.m_stencil);

			VkVertexInputBindingDescription  inputBinding[BGFX_CONFIG_MAX_VERTEX_STREAMS + 1];
			VkVertexInputAttributeDescription inputAttrib[Attrib::Count + BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT];

			VkPipelineVertexInputStateCreateInfo vertexInputState;
			vertexInputState.pVertexBindingDescriptions   = inputBinding;
			vertexInputState.pVertexAttributeDescriptions = inputAttrib;
			setInputLayout(vertexInputState, _request.m_numStreams, _request.m_layouts, program, _request.m_numInstanceData);

			const VkDynamicState dynamicStates[] =
			{
				VK_DYNAMIC_STATE_VIEWPORT,
				VK_DYNAMIC_STATE_SCISSOR,
				VK_DYNAMIC_STATE_BLEND_CONSTANTS,
				VK_DYNAMIC_STATE_STENCIL_REFERENCE,
				VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
				VK_DYNAMIC_STATE_STENCIL_WRITE_MASK,
				VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR, // optional
			};

			VkPipelineDynamicStateCreateInfo dynamicState;
			dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
			dynamicState.pNext = NULL;
			dynamicState.flags = 0;
			dynamicState.dynamicStateCount = BX_COUNTOF(dynamicStates) -
				(m_variableRateShadingSupported ? 0 : 1)
				;
			dynamicState.pDynamicStates = dynamicStates;

			VkPipelineShaderStageCreateInfo shaderStages[2];
			shaderStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
			shaderStages[0].pNext = NULL;
			shaderStages[0].flags = 0;
			shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
			shaderStages[0].module = program.m_vsh->m_module;
			shaderStages[0].pName  = "main";
			shaderStages[0].pSpecializationInfo = NULL;

			if (NULL != program.m_fsh)
			{
				shaderStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
				shaderStages[1].pNext = NULL;
				shaderStages[1].flags = 0;
				shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
				shaderStages[1].module = program.m_fsh->m_module;
				shaderStages[1].pName  = "main";
				shaderStages[1].pSpecializationInfo = NULL;
			}

			VkPipelineViewportStateCreateInfo viewportState;
			viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
			viewportState.pNext = NULL;
			viewportState.flags = 0;
			viewportState.viewportCount = 1;
			viewportState.pViewports    = NULL;
			viewportState.scissorCount  = 1;
			viewportState.pScissors     = NULL;

			VkPipelineMultisampleStateCreateInfo multisampleState;
			multisampleState.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
			multisampleState.pNext = NULL;
			multisampleState.flags = 0;
			multisampleState.rasterizationSamples  = frameBuffer.m_sampler.Sample;
			multisampleState.sampleShadingEnable   = VK_FALSE;
			multisampleState.minSampleShading      = 0.0f;
			const VkSampleMask sampleMask          = _request.m_sampleMask;
			multisampleState.pSampleMask           = UINT32_MAX == _request.m_sampleMask ? NULL : &sampleMask;
			multisampleState.alphaToCoverageEnable = !!(BGFX_STATE_BLEND_ALPHA_TO_COVERAGE & _request.m_state);
			multisampleState.alphaToOneEnable      = VK_FALSE;

			VkGraphicsPipelineCreateInfo graphicsPipeline;
			graphicsPipeline.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
			graphicsPipeline.pNext = NULL;
			graphicsPipeline.flags = 0;
			graphicsPipeline.stageCount = NULL == program.m_fsh ? 1 : 2;
			graphicsPipeline.pStages    = shaderStages;
			graphicsPipeline.pVertexInputState   = &vertexInputState;
			graphicsPipeline.pInputAssemblyState = &inputAssemblyState;
			graphicsPipeline.pTessellationState  = NULL;
			graphicsPipeline.pViewportState      = &viewportState;
			graphicsPipeline.pRasterizationState = &rasterizationState;
			graphicsPipeline.pMultisampleState   = &multisampleState;
			graphicsPipeline.pDepthStencilState  = &depthStencilState;
			graphicsPipeline.pColorBlendState    = &colorBlendState;
			graphicsPipeline.pDynamicState       = &dynamicState;
			graphicsPipeline.layout     = program.m_pipelineLayout;
			graphicsPipeline.renderPass = frameBuffer.m_renderPass;
			graphicsPipeline.subpass    = 0;
			graphicsPipeline.basePipelineHandle = VK_NULL_HANDLE;
			graphicsPipeline.basePipelineIndex  = 0;

			const VkPipelineCacheCreateInfo pcci =
			{
				.sType           = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
				.pNext           = NULL,
				.flags           = 0,
				.initialDataSize = _request.m_cachedSize,
				.pInitialData    = _request.m_cachedData,
			};

			_request.m_result = vkCreatePipelineCache(m_device, &pcci, m_allocatorCb, &_request.m_cache);

			if (VK_SUCCESS == _request.m_result)
			{
				_request.m_result = vkCreateGraphicsPipelines(
					  m_device
					, _request.m_cache
					, 1
					, &graphicsPipeline
					, m_allocatorCb
					, &_request.m_pipeline
					);
			}
		}

		VkPipeline finishPipeline(PipelineRequestVK& _request)
		{
			BGFX_FATAL(VK_SUCCESS == _request.m_result && VK_NULL_HANDLE != _request.m_pipeline
				, Fatal::InvalidShader
				, "Failed to create %s PSO! %s failed %d: %s."
				, _request.m_compute ? "compute" : "graphics"
				, _request.m_compute ? "vkCreateComputePipelines" : "vkCreateGraphicsPipelines"
				, _request.m_result
				, getName(_request.m_result)
				);

			m_pipelineStateCache.add(_request.m_hash, _request.m_pipeline);

			if (VK_NULL_HANDLE != _request.m_cache)
			{
				size_t dataSize;
				VK_CHECK(vkGetPipelineCacheData(m_device, _request.m_cache, &dataSize, NULL) );

				if (0 < dataSize)
				{
					_request.m_cachedData = bx::reallocPtr(g_allocatorBlk, _request.m_cachedData, dataSize);

					VK_CHECK(vkGetPipelineCacheData(m_device, _request.m_cache, &dataSize, _request.m_cachedData) );
					g_callback->cacheWrite(_request.m_hash, _request.m_cachedData, (uint32_t)dataSize);
				}

				VK_CHECK(vkMergePipelineCaches(m_device, m_pipelineCache, 1, &_request.m_cache) );
				vkDestroy(_request.m_cache);
			}

			if (NULL != _request.m_cachedData)
			{
				bx::freePtr(_request.m_cachedData);
				_request.m_cachedData = NULL;
			}

			return _request.m_pipeline;
		}

		void requestPipelines(Frame* _render)
		{
			const FrameBufferHandle fbh = m_fbh;
			m_pipelineRequestsDeferred = true;

			SortKey key;
			uint16_t view = UINT16_MAX;
			const View* renderView = NULL;
			uint64_t stateMask   = UINT64_MAX;
			uint64_t stencilMask = UINT64_MAX;

			for (uint32_t item = 0, numItems = _render->m_numRenderItems; item < numItems; ++item)
			{
				const bool isCompute = key.decode(_render->m_sortKeys[item], _render->m_viewRemap);

				if (!isValid(key.m_program) )
				{
					continue;
				}

				if (isCompute)
				{
					getPipeline(key.m_program);
					continue;
				}

				if (view != key.m_view)
				{
					view       = key.m_view;
					renderView = &_render->view(view);
					m_fbh      = renderView->m_fbh;

					stateMask = isValid(m_fbh)
						? getAttachmentStateMask(m_frameBuffers[m_fbh.idx].m_attachment, m_frameBuffers[m_fbh.idx].m_numTh)
						: UINT64_MAX
						;

					stencilMask = isValid(m_fbh)
						? getAttachmentStencilMask(m_frameBuffers[m_fbh.idx].m_attachment, m_frameBuffers[m_fbh.idx].m_numTh)
						: UINT64_MAX
						;
				}

				const RenderDraw& draw = _render->m_renderItem[_render->m_sortValues[item] ].draw;

				const FrameBufferVK& frameBuffer = getFrameBuffer(m_fbh);

				if (0 == draw.m_streamMask
				||  VK_NULL_HANDLE == frameBuffer.m_renderPass
				|| (!frameBuffer.isSwapChain() && !frameBuffer.isRenderable() ) )
				{
					continue;
				}

				const VertexLayout* layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];
				uint8_t numStreams = 0;

				if (UINT32_MAX != draw.m_streamMask)
				{
					for (bx::BitMaskToIndexIteratorT it(draw.m_streamMask)
						; !it.isDone()
						; it.next(), numStreams++
						)
					{
						const uint8_t idx = it.getIndex();
						const VertexBufferVK& vb = m_vertexBuffers[draw.m_stream[idx].m_handle.idx];
						const uint16_t decl = isValid(draw.m_stream[idx].m_layoutHandle)
							? draw.m_stream[idx].m_layoutHandle.idx
							: vb.m_layoutHandle.idx
							;
						layouts[numStreams] = &m_vertexLayouts[decl];
					}
				}

				const DepthControl& depthControl = (UINT16_MAX != draw.m_depthBias)
					? _render->m_frameCache.m_depthBiasCache.m_cache[draw.m_depthBias]
					: renderView->m_depthBias
					;

				getPipeline(
					  draw.m_stateFlags & stateMask
					, draw.m_rgba
					, draw.m_stencil & stencilMask
					, numStreams
					, layouts
					, key.m_program
					, uint8_t(draw.m_instanceDataStride/16)
					, depthControl.m_depthClamp
					, depthControl.m_constant
					, depthControl.m_slopeScale
					, depthControl.m_clamp
					, renderView->m_sampleMask & draw.m_sampleMask
					);
			}

			m_pipelineRequestsDeferred = false;
			m_fbh = fbh;

			if (0 == m_numPipelineRequests)
			{
				return;
			}

			for (uint32_t ii = 0; ii < m_numPipelineRequests; ++ii)
			{
				if (!m_pipelineRequests[ii].m_compute)
				{
					readPipelineCache(m_pipelineRequests[ii]);
				}
			}

			parallelFor(m_numPipelineRequests, 1, createPipelines, this);

			for (uint32_t ii = 0; ii < m_numPipelineRequests; ++ii)
			{
				finishPipeline(m_pipelineRequests[ii]);
			}

			m_numPipelineRequests = 0;
		}

		static void createPipelines(uint32_t _begin, uint32_t _end, void* _userData)
		{
			RendererContextVK& context = *(RendererContextVK*)_userData;

			for (uint32_t ii = _begin; ii < _end; ++ii)
			{
				context.createPipeline(context.m_pipelineRequests[ii]);
			}
		}

		void resetDescriptorPools(uint32_t _frame)
		{
			for (uint32_t ii = 0; ii < m_numDescriptorPools[_frame]; ++ii)
			{
				vkResetDescriptorPool(m_device, m_descriptorPool[_frame][ii], 0);
			}

			m_descriptorPoolIdx = 0;
			m_descriptorSetMap.clear();
		}

		BX_NO_INLINE const VkDescriptorSet* findDescriptorSet(uint32_t _bindHash)
		{
			return m_descriptorSetMap.find(_bindHash);
		}

		BX_NO_INLINE void addDescriptorSet(uint32_t _bindHash, VkDescriptorSet _descriptorSet)
		{
			m_descriptorSetMap.add(_bindHash, _descriptorSet);
		}

		VkDescriptorPool createDescriptorPool()
		{
			const VkDescriptorPoolSize dps[] =
			{
				{ VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,          kDescriptorPoolChunkSize * BGFX_CONFIG_MAX_TEXTURE_SAMPLERS },
				{ VK_DESCRIPTOR_TYPE_SAMPLER,                kDescriptorPoolChunkSize * BGFX_CONFIG_MAX_TEXTURE_SAMPLERS },
				{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, kDescriptorPoolChunkSize * 2                                },
				{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         kDescriptorPoolChunkSize * BGFX_CONFIG_MAX_TEXTURE_SAMPLERS },
				{ VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          kDescriptorPoolChunkSize * BGFX_CONFIG_MAX_TEXTURE_SAMPLERS },
			};

			VkDescriptorPoolCreateInfo dpci;
			dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
			dpci.pNext = NULL;
			dpci.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
			dpci.maxSets       = kDescriptorPoolChunkSize;
			dpci.poolSizeCount = BX_COUNTOF(dps);
			dpci.pPoolSizes    = dps;

			VkDescriptorPool pool = VK_NULL_HANDLE;
			VK_CHECK(vkCreateDescriptorPool(m_device, &dpci, m_allocatorCb, &pool) );
			return pool;
		}

		VkDescriptorSet allocDescriptorSet(const VkDescriptorSetLayout& _layout)
		{
			const uint32_t frame = m_cmd.m_currentFrameInFlight;

			VkDescriptorSetAllocateInfo dsai;
			dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
			dsai.pNext              = NULL;
			dsai.descriptorPool     = m_descriptorPool[frame][m_descriptorPoolIdx];
			dsai.descriptorSetCount = 1;
			dsai.pSetLayouts        = &_layout;

			VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
			VkResult result = vkAllocateDescriptorSets(m_device, &dsai, &descriptorSet);

			if (VK_SUCCESS != result
			&&  uint32_t(m_descriptorPoolIdx + 1) < kMaxDescriptorPoolChunks)
			{
				++m_descriptorPoolIdx;

				if (m_descriptorPoolIdx >= m_numDescriptorPools[frame])
				{
					m_descriptorPool[frame][m_descriptorPoolIdx] = createDescriptorPool();
					m_numDescriptorPools[frame] = uint16_t(m_descriptorPoolIdx + 1);
				}

				dsai.descriptorPool = m_descriptorPool[frame][m_descriptorPoolIdx];
				result = vkAllocateDescriptorSets(m_device, &dsai, &descriptorSet);
			}

			BX_ASSERT(VK_SUCCESS == result
				, "vkAllocateDescriptorSets: VK error %d: %s"
				, result
				, getName(result)
				);

			return descriptorSet;
		}

		VkDescriptorSet getDescriptorSet(const ProgramVK& _program, const RenderBind& _renderBind, VkBuffer _uniformBuffer, const float _palette[][4])
		{
			VkDescriptorSet descriptorSet = allocDescriptorSet(_program.m_descriptorSetLayout);

			VkDescriptorImageInfo  imageInfo[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];
			VkDescriptorBufferInfo bufferInfo[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];

			constexpr uint32_t kMaxDescriptorSets = 2 * BGFX_CONFIG_MAX_TEXTURE_SAMPLERS + 2;
			VkWriteDescriptorSet wds[kMaxDescriptorSets] = {};

			uint32_t wdsCount    = 0;
			uint32_t bufferCount = 0;
			uint32_t imageCount  = 0;

			for (uint32_t stage = 0; stage < BGFX_CONFIG_MAX_TEXTURE_SAMPLERS; ++stage)
			{
				const Binding& bind = _renderBind.m_bind[stage];
				const BindInfo& bindInfo = _program.m_bindInfo[stage];

				if (kInvalidHandle != bind.m_idx
				&&  isValid(bindInfo.uniformHandle) )
				{
					switch (bind.m_type)
					{
					case Binding::Image:
						{
							const bool isImageDescriptor = BindType::Image == bindInfo.type;

							wds[wdsCount].sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
							wds[wdsCount].pNext            = NULL;
							wds[wdsCount].dstSet           = descriptorSet;
							wds[wdsCount].dstBinding       = bindInfo.binding;
							wds[wdsCount].dstArrayElement  = 0;
							wds[wdsCount].descriptorCount  = 1;
							wds[wdsCount].descriptorType   = isImageDescriptor
								? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE
								: VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE
								;
							wds[wdsCount].pImageInfo       = NULL;
							wds[wdsCount].pBufferInfo      = NULL;
							wds[wdsCount].pTexelBufferView = NULL;

							TextureVK& texture = m_textures[bind.m_idx];

							VkImageViewType type = texture.m_type;
							if (UINT32_MAX != bindInfo.index)
							{
								type = _program.m_textures[bindInfo.index].type;
							}
							else if (type == VK_IMAGE_VIEW_TYPE_CUBE
							     ||  type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY)
							{
								type = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
							}

							if (UINT16_MAX != bind.m_numLayers
							&&  VK_IMAGE_VIEW_TYPE_2D == type)
							{
								type = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
							}

							const VkImageLayout layout = isReadOnlyDepthStencilLayout(texture.m_currentImageLayout)
								? texture.m_currentImageLayout
								: texture.m_sampledLayout
								;

							texture.setState(m_commandBuffer, layout);

							imageInfo[imageCount].imageLayout = layout;
							imageInfo[imageCount].sampler     = VK_NULL_HANDLE;
							imageInfo[imageCount].imageView   = getCachedImageView(
								  { bind.m_idx }
								, bind.m_firstMip
								, bind.m_numMips
								, type
								, false
								, bind.m_firstLayer
								, bind.m_numLayers
								);
							wds[wdsCount].pImageInfo = &imageInfo[imageCount];
							++imageCount;

							++wdsCount;
						}
						break;

					case Binding::VertexBuffer:
					case Binding::IndexBuffer:
						{
							wds[wdsCount].sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
							wds[wdsCount].pNext            = NULL;
							wds[wdsCount].dstSet           = descriptorSet;
							wds[wdsCount].dstBinding       = bindInfo.binding;
							wds[wdsCount].dstArrayElement  = 0;
							wds[wdsCount].descriptorCount  = 1;
							wds[wdsCount].descriptorType   = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
							wds[wdsCount].pImageInfo       = NULL;
							wds[wdsCount].pBufferInfo      = NULL;
							wds[wdsCount].pTexelBufferView = NULL;

							const BufferVK& sb = bind.m_type == Binding::VertexBuffer
								? m_vertexBuffers[bind.m_idx]
								: m_indexBuffers[bind.m_idx]
								;

							const uint32_t offset = bx::min(bind.m_offset, sb.m_size);
							const uint32_t range  = UINT32_MAX == bind.m_size
								? sb.m_size - offset
								: bx::min(bind.m_size, sb.m_size - offset)
								;

							bufferInfo[bufferCount].buffer = sb.m_buffer;
							bufferInfo[bufferCount].offset = 0 != range ? offset : 0;
							bufferInfo[bufferCount].range  = 0 != range ? range  : sb.m_size;
							wds[wdsCount].pBufferInfo = &bufferInfo[bufferCount];
							++bufferCount;

							++wdsCount;
						}
						break;

					case Binding::Texture:
						{
							TextureVK& texture = m_textures[bind.m_idx];
							const uint32_t samplerFlags = 0 == (BGFX_SAMPLER_INTERNAL_DEFAULT & bind.m_samplerFlags)
								? bind.m_samplerFlags
								: (uint32_t)texture.m_flags
								;
							const bool sampleStencil = !!(samplerFlags & BGFX_SAMPLER_SAMPLE_STENCIL);
							VkSampler sampler = getSampler(samplerFlags, texture.m_format, _palette, bind.m_lod.min, bind.m_lod.max);

							const VkImageViewType type = UINT32_MAX == bindInfo.index
								? texture.m_type
								: _program.m_textures[bindInfo.index].type
								;

							const bool msaa = true
								&& UINT32_MAX != bindInfo.index
								&& _program.m_textures[bindInfo.index].msaa
								&& 0 != (texture.m_flags & BGFX_TEXTURE_MSAA_SAMPLE)
								;

							const VkImageLayout layout = isReadOnlyDepthStencilLayout(texture.m_currentImageLayout)
								? texture.m_currentImageLayout
								: texture.m_sampledLayout
								;

							texture.setState(m_commandBuffer, layout);

							imageInfo[imageCount].imageLayout = layout;
							imageInfo[imageCount].sampler     = sampler;
							imageInfo[imageCount].imageView   = getCachedImageView(
								  { bind.m_idx }
								, bind.m_firstMip
								, bind.m_numMips
								, type
								, sampleStencil
								, bind.m_firstLayer
								, bind.m_numLayers
								, samplerFlags
								, msaa
								);

							wds[wdsCount].sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
							wds[wdsCount].pNext            = NULL;
							wds[wdsCount].dstSet           = descriptorSet;
							wds[wdsCount].dstBinding       = bindInfo.binding;
							wds[wdsCount].dstArrayElement  = 0;
							wds[wdsCount].descriptorCount  = 1;
							wds[wdsCount].descriptorType   = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
							wds[wdsCount].pImageInfo       = &imageInfo[imageCount];
							wds[wdsCount].pBufferInfo      = NULL;
							wds[wdsCount].pTexelBufferView = NULL;
							++wdsCount;

							wds[wdsCount].sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
							wds[wdsCount].pNext            = NULL;
							wds[wdsCount].dstSet           = descriptorSet;
							wds[wdsCount].dstBinding       = bindInfo.samplerBinding;
							wds[wdsCount].dstArrayElement  = 0;
							wds[wdsCount].descriptorCount  = 1;
							wds[wdsCount].descriptorType   = VK_DESCRIPTOR_TYPE_SAMPLER;
							wds[wdsCount].pImageInfo       = &imageInfo[imageCount];
							wds[wdsCount].pBufferInfo      = NULL;
							wds[wdsCount].pTexelBufferView = NULL;
							++wdsCount;

							++imageCount;
						}
						break;
					}
				}
			}

			const uint32_t vsSize = _program.m_vsh->m_size;
			const uint32_t fsSize = NULL != _program.m_fsh ? _program.m_fsh->m_size : 0;

			if (0 < vsSize)
			{
				bufferInfo[bufferCount].buffer = _uniformBuffer;
				bufferInfo[bufferCount].offset = 0;
				bufferInfo[bufferCount].range  = vsSize;

				wds[wdsCount].sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				wds[wdsCount].pNext            = NULL;
				wds[wdsCount].dstSet           = descriptorSet;
				wds[wdsCount].dstBinding       = _program.m_vsh->m_uniformBinding;
				wds[wdsCount].dstArrayElement  = 0;
				wds[wdsCount].descriptorCount  = 1;
				wds[wdsCount].descriptorType   = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
				wds[wdsCount].pImageInfo       = NULL;
				wds[wdsCount].pBufferInfo      = &bufferInfo[bufferCount];
				wds[wdsCount].pTexelBufferView = NULL;
				++wdsCount;
				++bufferCount;
			}

			if (0 < fsSize)
			{
				bufferInfo[bufferCount].buffer = _uniformBuffer;
				bufferInfo[bufferCount].offset = 0;
				bufferInfo[bufferCount].range  = fsSize;

				wds[wdsCount].sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				wds[wdsCount].pNext            = NULL;
				wds[wdsCount].dstSet           = descriptorSet;
				wds[wdsCount].dstBinding       = _program.m_fsh->m_uniformBinding;
				wds[wdsCount].dstArrayElement  = 0;
				wds[wdsCount].descriptorCount  = 1;
				wds[wdsCount].descriptorType   = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
				wds[wdsCount].pImageInfo       = NULL;
				wds[wdsCount].pBufferInfo      = &bufferInfo[bufferCount];
				wds[wdsCount].pTexelBufferView = NULL;
				++wdsCount;
				++bufferCount;
			}

			vkUpdateDescriptorSets(m_device, wdsCount, wds, 0, NULL);

			VkDescriptorSet temp = descriptorSet;
			release(temp);

			return descriptorSet;
		}

		bool isSwapChainReadable(const SwapChainVK& _swapChain)
		{
			return true
				&& NULL != _swapChain.m_nwh
				&& _swapChain.m_needPresent
				&& _swapChain.m_supportsReadback
				;
		}

		typedef void (*SwapChainReadFn)(void* _src, uint32_t _width, uint32_t _height, bgfx::TextureFormat::Enum _format, uint32_t _pitch, const void* _userData);

		bool readSwapChain(const SwapChainVK& _swapChain, VkBuffer _buffer, DeviceMemoryAllocationVK _memory, SwapChainReadFn _func, const void* _userData = NULL)
		{
			if (isSwapChainReadable(_swapChain) )
			{
				// source for the copy is the last rendered swapchain image
				const VkImage        image = _swapChain.m_backBufferColorImage[_swapChain.m_backBufferColorIdx];
				const VkImageLayout layout = _swapChain.m_backBufferColorImageLayout[_swapChain.m_backBufferColorIdx];

				const uint32_t width  = _swapChain.m_sci.imageExtent.width;
				const uint32_t height = _swapChain.m_sci.imageExtent.height;

				ReadbackVK readback;
				readback.create(image, width, height, _swapChain.m_colorFormat);
				const uint32_t pitch = readback.pitch();

				readback.copyImageToBuffer(m_commandBuffer, _buffer, layout, VK_IMAGE_ASPECT_COLOR_BIT);

				// stall for commandbuffer to finish
				kick(true);

				uint8_t* src;
				VK_CHECK(mapMemory(_memory, _memory.size, (void**)&src) );

				_func(src, width, height, _swapChain.m_colorFormat, pitch, _userData);

				unmapMemory(_memory);

				readback.destroy();

				return true;
			}

			return false;
		}

		void capture()
		{
			if (m_captureSize > 0)
			{
				m_backBuffer.resolve();

				auto callback = [](void* _src, uint32_t /*_width*/, uint32_t _height, TextureFormat::Enum /*_format*/, uint32_t _pitch, const void* /*_userData*/)
				{
					const uint32_t size = _height * _pitch;
					g_callback->captureFrame(_src, size);
				};

				readSwapChain(m_backBuffer.m_swapChain, m_captureBuffer, m_captureMemory, callback);
			}
		}

		bool isVisible(Frame* _render, OcclusionQueryHandle _handle, bool _visible)
		{
			return _visible == (0 != _render->m_occlusion[_handle.idx]);
		}

		void commit(UniformBuffer& _uniformBuffer)
		{
			_uniformBuffer.reset();

			for (;;)
			{
				uint32_t opcode = _uniformBuffer.read();

				if (UniformType::End == opcode)
				{
					break;
				}

				uint8_t type;
				uint16_t loc;
				uint16_t num;
				uint16_t copy;
				UniformBuffer::decodeOpcode(opcode, type, loc, num, copy);

				const char* data;
				if (copy)
				{
					data = _uniformBuffer.read(g_uniformTypeSize[type]*num);
				}
				else
				{
					UniformHandle handle;
					bx::memCopy(&handle, _uniformBuffer.read(sizeof(UniformHandle) ), sizeof(UniformHandle) );
					data = (const char*)m_uniforms[handle.idx];
				}

				switch (type)
				{
				case UniformType::Mat3:
				case UniformType::Mat3|kUniformFragmentBit:
					{
						 float* value = (float*)data;
						 for (uint32_t ii = 0, count = num/3; ii < count; ++ii,  loc += 3*16, value += 9)
						{
							 Matrix4 mtx;
							 mtx.un.val[ 0] = value[0];
							 mtx.un.val[ 1] = value[1];
							 mtx.un.val[ 2] = value[2];
							 mtx.un.val[ 3] = 0.0f;
							 mtx.un.val[ 4] = value[3];
							 mtx.un.val[ 5] = value[4];
							 mtx.un.val[ 6] = value[5];
							 mtx.un.val[ 7] = 0.0f;
							 mtx.un.val[ 8] = value[6];
							 mtx.un.val[ 9] = value[7];
							 mtx.un.val[10] = value[8];
							 mtx.un.val[11] = 0.0f;
							 setShaderUniform(uint8_t(type), loc, &mtx.un.val[0], 3);
						 }
					}
					break;

				case UniformType::Sampler:
				case UniformType::Sampler|kUniformFragmentBit:
					// do nothing, but VkDescriptorSetImageInfo would be set before drawing
					break;

				case UniformType::Vec4:
				case UniformType::Vec4 | kUniformFragmentBit:
				case UniformType::Mat4:
				case UniformType::Mat4 | kUniformFragmentBit:
					{
						setShaderUniform(uint8_t(type), loc, data, num);
					}
					break;

				case UniformType::End:
					break;

				default:
					BX_TRACE("%4d: INVALID 0x%08x, t %d, l %d, n %d, c %d", _uniformBuffer.getPos(), opcode, type, loc, num, copy);
					break;
				}
			}
		}

		void clearQuad(const Rect& _rect, const Clear& _clear, const float _palette[][4])
		{
			const Rect clearRect = _rect;

			VkClearRect rect[1];
			rect[0].rect.offset.x      = clearRect.m_x;
			rect[0].rect.offset.y      = clearRect.m_y;
			rect[0].rect.extent.width  = clearRect.m_width;
			rect[0].rect.extent.height = clearRect.m_height;
			rect[0].baseArrayLayer = 0;
			rect[0].layerCount     = 1;

			uint32_t numMrt;
			bgfx::TextureFormat::Enum mrtFormat[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
			VkImageAspectFlags depthAspectMask;

			const FrameBufferVK& fb = getFrameBuffer(m_fbh);

			if (NULL == fb.m_nwh)
			{
				numMrt = fb.m_num;
				for (uint8_t ii = 0; ii < fb.m_num; ++ii)
				{
					mrtFormat[ii] = bgfx::TextureFormat::Enum(m_textures[fb.m_texture[ii].idx].m_requestedFormat);
				}
				depthAspectMask = isValid(fb.m_depth) ? m_textures[fb.m_depth.idx].m_aspectFlags : 0;
				rect[0].layerCount = fb.m_attachment[0].numLayers;
			}
			else
			{
				numMrt = 1;
				mrtFormat[0]    = fb.m_swapChain.m_colorFormat;
				depthAspectMask = fb.m_swapChain.m_depthStencilAspect;
			}

			VkClearAttachment attachments[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS + 1];
			uint32_t mrt = 0;

			if (BGFX_CLEAR_COLOR & _clear.m_flags)
			{
				const uint8_t colorMask = uint8_t(~_clear.getColorSkipMask(numMrt) & ( (1<<numMrt)-1) );

				for (bx::BitMaskToIndexIteratorT it(colorMask); !it.isDone(); it.next() )
				{
					const uint32_t ii = it.getIndex();

					attachments[mrt].colorAttachment = ii;
					attachments[mrt].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;

					VkClearColorValue& clearValue = attachments[mrt].clearValue.color;

					const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(mrtFormat[ii]) );
					const bx::EncodingType::Enum type = bx::EncodingType::Enum(blockInfo.encoding);

					if (BGFX_CLEAR_COLOR_USE_PALETTE & _clear.m_flags)
					{
						const uint8_t index = bx::min<uint8_t>(BGFX_CONFIG_MAX_COLOR_PALETTE-1, _clear.m_index[ii]);

						switch (type)
						{
						case bx::EncodingType::Int:
						case bx::EncodingType::Uint:
							clearValue.int32[0] = int32_t(_palette[index][0]);
							clearValue.int32[1] = int32_t(_palette[index][1]);
							clearValue.int32[2] = int32_t(_palette[index][2]);
							clearValue.int32[3] = int32_t(_palette[index][3]);
							break;
						default:
							bx::memCopy(&clearValue.float32, _palette[index], sizeof(clearValue.float32) );
							break;
						}
					}
					else
					{
						switch (type)
						{
						case bx::EncodingType::Int:
						case bx::EncodingType::Uint:
							clearValue.uint32[0] = _clear.m_index[0];
							clearValue.uint32[1] = _clear.m_index[1];
							clearValue.uint32[2] = _clear.m_index[2];
							clearValue.uint32[3] = _clear.m_index[3];
							break;
						default:
							bx::unpackRgba8(clearValue.float32, _clear.m_index);
							break;
						}
					}

					++mrt;
				}
			}

			depthAspectMask &= 0
				| (_clear.m_flags & BGFX_CLEAR_DEPTH   ? VK_IMAGE_ASPECT_DEPTH_BIT   : 0)
				| (_clear.m_flags & BGFX_CLEAR_STENCIL ? VK_IMAGE_ASPECT_STENCIL_BIT : 0)
				;

			if (0 != depthAspectMask)
			{
				attachments[mrt].colorAttachment = VK_ATTACHMENT_UNUSED;
				// The above is meaningless and not required by the spec, but Khronos
				// Validation Layer has a conditional jump depending on this, even
				// without VK_IMAGE_ASPECT_COLOR_BIT set. Valgrind found this.
				attachments[mrt].aspectMask = depthAspectMask;
				attachments[mrt].clearValue.depthStencil.stencil = _clear.m_stencil;
				attachments[mrt].clearValue.depthStencil.depth   = _clear.m_depth;
				++mrt;
			}

			if (mrt > 0)
			{
				vkCmdClearAttachments(m_commandBuffer, mrt, attachments, BX_COUNTOF(rect), rect);
			}
		}

		void kick(bool _finishAll = false)
		{
			m_cmd.kick(_finishAll);
			VK_CHECK(m_cmd.alloc(&m_commandBuffer) );
			m_cmd.finish(_finishAll);
		}

		int32_t selectMemoryType(uint32_t _memoryTypeBits, uint32_t _propertyFlags, int32_t _startIndex = 0) const
		{
			for (int32_t ii = _startIndex, num = m_memoryProperties.memoryTypeCount; ii < num; ++ii)
			{
				const VkMemoryType& memType = m_memoryProperties.memoryTypes[ii];
				if ( (0 != ( (1<<ii) & _memoryTypeBits) )
				&& ( (memType.propertyFlags & _propertyFlags) == _propertyFlags) )
				{
					return ii;
				}
			}

			BX_TRACE("Failed to find memory that supports flags 0x%08x.", _propertyFlags);
			return -1;
		}

		void memoryTrack(MemoryType::Enum _type, int64_t _size)
		{
			m_memoryUsed[_type] += _size;
		}

		void memoryRetype(DeviceMemoryAllocationVK& _memory, MemoryType::Enum _type)
		{
			memoryTrack(_memory.memoryType, -int64_t(_memory.size) );
			memoryTrack(_type, int64_t(_memory.size) );
			_memory.memoryType = _type;
		}

		VkResult allocateMemory(const VkMemoryRequirements* requirements, VkMemoryPropertyFlags propertyFlags, DeviceMemoryAllocationVK* memory, bool _forcePrivateDeviceAllocation, MemoryType::Enum _type)
		{
			BGFX_PROFILER_SCOPE("RendererContextVK::allocateMemory", kColorResource);

			// Forcing the use of a private device allocation for a certain memory allocation
			// can be desirable when memory mapping the allocation. A memory allocation
			// can only be mapped once. So handing out multiple subregions of one bigger
			// allocation can lead to problems, when they get mapped multiple times.
			// Right now, with the LRU system, we are still only handing out the full
			// memory allocation, and never subregions of it, so it's impossible right
			// now to map a single allocation multiple times.
			// The argument is there to indicate this, but it's ignored right now, for the above
			// reason: any cached memory is fine, as long as we don't partition it.
			BX_UNUSED(_forcePrivateDeviceAllocation);
			{
				// Check LRU cache.
				int memoryType = selectMemoryType(requirements->memoryTypeBits, propertyFlags, 0);
				bool found = m_memoryLru.find(bx::narrowCast<uint32_t>(requirements->size), memoryType, memory);
				if (found)
				{
					memoryRetype(*memory, _type);
					return VK_SUCCESS;
				}
			}


			VkMemoryAllocateInfo ma;
			ma.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
			ma.pNext = NULL;
			ma.allocationSize = requirements->size;

			VkResult result = VK_ERROR_UNKNOWN;
			int32_t searchIndex = -1;
			do
			{
				searchIndex++;
				searchIndex = selectMemoryType(requirements->memoryTypeBits, propertyFlags, searchIndex);

				if (searchIndex >= 0)
				{
					BGFX_PROFILER_SCOPE("vkAllocateMemory", kColorResource);

					ma.memoryTypeIndex = searchIndex;
					memory->memoryTypeIndex = searchIndex;
					memory->size = bx::narrowCast<uint32_t>(ma.allocationSize);
					memory->offset = 0;
					memory->blockIdx = DeviceMemoryAllocationVK::kDedicated;
					memory->memoryType = _type;
					memory->data = NULL;
					result = vkAllocateMemory(m_device, &ma, m_allocatorCb, &memory->mem);
				}
			}
			while (result != VK_SUCCESS
			   &&  searchIndex >= 0);

			if (VK_SUCCESS == result)
			{
				m_heapAllocated[m_memoryProperties.memoryTypes[memory->memoryTypeIndex].heapIndex] += memory->size;
				memoryTrack(_type, memory->size);
			}
			else
			{
				*memory = DeviceMemoryAllocationVK();
			}

			return result;
		}

		VkResult mapMemory(const DeviceMemoryAllocationVK& _memory, VkDeviceSize _size, void** _data)
		{
			if (NULL != _memory.data)
			{
				*_data = _memory.data;
				return VK_SUCCESS;
			}

			return vkMapMemory(m_device, _memory.mem, _memory.offset, _size, 0, _data);
		}

		void unmapMemory(const DeviceMemoryAllocationVK& _memory)
		{
			if (NULL == _memory.data)
			{
				vkUnmapMemory(m_device, _memory.mem);
			}
		}

		VkResult allocateHostMemory(const VkMemoryRequirements* _requirements, VkMemoryPropertyFlags _flags, DeviceMemoryAllocationVK* _memory, bool _forcePrivateDeviceAllocation, MemoryType::Enum _type)
		{
			if (m_memoryAllocator.m_persistentMap
			&&  _requirements->size <= MemoryAllocatorVK::kMaxBlockSize)
			{
				const int32_t memoryType = selectMemoryType(_requirements->memoryTypeBits, _flags, 0);

				if (0 <= memoryType
				&&  VK_SUCCESS == m_memoryAllocator.alloc(*_requirements, memoryType, MemoryKindVK::Host, _type, _memory) )
				{
					return VK_SUCCESS;
				}
			}

			return allocateMemory(_requirements, _flags, _memory, _forcePrivateDeviceAllocation, _type);
		}

		VkResult allocateDeviceLocalMemory(const VkMemoryRequirements* _requirements, MemoryKindVK::Enum _kind, MemoryType::Enum _type, DeviceMemoryAllocationVK* _memory)
		{
			BGFX_PROFILER_SCOPE("RendererContextVK::allocateDeviceLocalMemory", kColorResource);

			if (_requirements->size <= MemoryAllocatorVK::kMaxBlockSize)
			{
				const int32_t memoryType = selectMemoryType(_requirements->memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0);

				if (0 <= memoryType
				&&  VK_SUCCESS == m_memoryAllocator.alloc(*_requirements, memoryType, _kind, _type, _memory) )
				{
					return VK_SUCCESS;
				}
			}

			return allocateMemory(_requirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, _memory, false, _type);
		}

		VkResult createHostBuffer(uint32_t _size, VkMemoryPropertyFlags _flags, ::VkBuffer* _buffer, DeviceMemoryAllocationVK* _memory, bool _forcePrivateDeviceAllocation, const void* _data = NULL)
		{
			BGFX_PROFILER_SCOPE("RendererContextVK::createHostBuffer", kColorResource);

			VkResult result = VK_SUCCESS;

			VkBufferCreateInfo bci;
			bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
			bci.pNext = NULL;
			bci.flags = 0;
			bci.size = _size;
			bci.queueFamilyIndexCount = 0;
			bci.pQueueFamilyIndices = NULL;
			bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

			result = vkCreateBuffer(m_device, &bci, m_allocatorCb, _buffer);
			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create host buffer error: vkCreateBuffer failed %d: %s.", result, getName(result) );
				return result;
			}

			VkMemoryRequirements mr;
			vkGetBufferMemoryRequirements(m_device, *_buffer, &mr);

			result = allocateHostMemory(&mr, _flags, _memory, _forcePrivateDeviceAllocation, MemoryType::Staging);

			if (VK_SUCCESS != result
			&&  (_flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) )
			{
				result = allocateHostMemory(&mr, _flags & ~VK_MEMORY_PROPERTY_HOST_CACHED_BIT, _memory, _forcePrivateDeviceAllocation, MemoryType::Staging);
			}

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create host buffer error: vkAllocateMemory failed %d: %s.", result, getName(result) );
				return result;
			}

			result = vkBindBufferMemory(m_device, *_buffer, _memory->mem, _memory->offset);
			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create host buffer error: vkBindBufferMemory failed %d: %s.", result, getName(result) );
				return result;
			}

			if (_data != NULL)
			{
				BGFX_PROFILER_SCOPE("map and copy data", kColorResource);

				void* dst;
				result = mapMemory(*_memory, _size, &dst);
				if (VK_SUCCESS != result)
				{
					BX_TRACE("Create host buffer error: vkMapMemory failed %d: %s.", result, getName(result) );
					return result;
				}

				bx::memCopy(dst, _data, _size);
				unmapMemory(*_memory);
			}

			return result;
		}

		VkResult createStagingBuffer(uint32_t _size, ::VkBuffer* _buffer, DeviceMemoryAllocationVK* _memory, const void* _data = NULL)
		{
			const VkMemoryPropertyFlags flags = 0
				| VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
				| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
				;
			return createHostBuffer(_size, flags, _buffer, _memory, false, _data);
		}

		StagingBufferVK allocFromScratchStagingBuffer(uint32_t _size, uint32_t _align, const void* _data = NULL)
		{
			BGFX_PROFILER_SCOPE("RendererContextVK::allocFromScratchStagingBuffer", kColorResource);

			StagingBufferVK result;
			StagingScratchBufferVK& scratch = m_scratchStagingBuffer[m_cmd.m_currentFrameInFlight];

			if (_size <= BGFX_CONFIG_MAX_STAGING_SCRATCH_BUFFER_SIZE)
			{
				const uint32_t scratchOffset = scratch.alloc(_size, _align);

				if (UINT32_MAX != scratchOffset)
				{
					result.m_isFromScratch = true;
					result.m_deviceMem = scratch.m_deviceMem;
					result.m_size   = _size;
					result.m_offset = scratchOffset;
					result.m_buffer = scratch.m_buffer;
					result.m_data   = scratch.m_data + result.m_offset;

					if (_data != NULL)
					{
						BGFX_PROFILER_SCOPE("copy to scratch", kColorResource);

						bx::memCopy(result.m_data, _data, _size);
					}

					return result;
				}
			}

			// Not enough space or too big, we will create a new staging buffer on the spot.
			VK_CHECK(createStagingBuffer(_size, &result.m_buffer, &result.m_deviceMem, _data) );

			result.m_isFromScratch = false;
			result.m_offset        = 0;
			result.m_size          = _size;
			result.m_data          = NULL;

			return result;
		}

		VkResult createReadbackBuffer(uint32_t _size, ::VkBuffer* _buffer, DeviceMemoryAllocationVK* _memory)
		{
			const VkMemoryPropertyFlags flags = 0
				| VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
				| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
				| VK_MEMORY_PROPERTY_HOST_CACHED_BIT
				;

			return createHostBuffer(_size, flags, _buffer, _memory, true, NULL);
		}

		VkAllocationCallbacks*   m_allocatorCb;
		VkDebugReportCallbackEXT m_debugReportCallback;
		uint32_t         m_diagnostics = BGFX_DIAGNOSTIC_NONE;
		VkInstance       m_instance;
		VkPhysicalDevice m_physicalDevice;
		uint32_t         m_instanceApiVersion;

		VkPhysicalDeviceFragmentShadingRatePropertiesKHR m_deviceShadingRateImageProperties;
		VkPhysicalDeviceProperties        m_deviceProperties;
		VkPhysicalDeviceMemoryProperties  m_memoryProperties;
		VkPhysicalDeviceFeatures          m_deviceFeatures;

		bool m_lineAASupport;
		bool m_bresenhamLineSupport = false;
		bool m_borderColorSupport;
		bool m_timerQuerySupport;
		bool m_swapchainMaintenance1Supported = false;
		bool m_lost = false;

		FrameBufferVK m_backBuffer;

		FrameBufferHandle m_dbgTextFbh;

		uint16_t m_numWindows;
		FrameBufferHandle m_windows[BGFX_CONFIG_MAX_FRAME_BUFFERS];
		int64_t m_presentElapsed;
		bool m_backBufferPresented;

		MemoryLruVK m_memoryLru;
		MemoryAllocatorVK m_memoryAllocator;
		TransientStagingVK m_transientStaging[kMaxTransientStaging];
		int64_t m_heapAllocated[VK_MAX_MEMORY_HEAPS] = {};

		bool                       m_transientAliasing    = false;
		VkDeviceMemory             m_transientMemory      = VK_NULL_HANDLE;
		uint64_t                   m_transientMemorySize  = 0;
		int64_t                    m_transientUsed        = 0;
		int64_t                    m_transientNeeded      = 0;
		int32_t                    m_transientMemoryType  = -1;
		uint32_t                   m_transientGeneration  = 0;
		uint32_t                   m_transientOversized   = 0;
		uint32_t                   m_transientKeepFrames  = 0;
		uint32_t                   m_transientFrame       = 0;
		uint32_t                   m_transientNext        = 0;
		uint16_t                   m_transientPos         = UINT16_MAX;
		TextureBits                m_transientPlaced;
		bx::ArrayT<TransientPlace> m_transientPlaces{g_allocatorHandle};
		int64_t m_memoryUsed[MemoryType::Count] = {};

		ChunkedScratchBufferVK m_uniformScratchBuffer;
		StagingScratchBufferVK m_scratchStagingBuffer[BGFX_CONFIG_MAX_FRAME_LATENCY];

		uint32_t        m_maxFrameLatency;
		CommandQueueVK  m_cmd;
		VkCommandBuffer m_commandBuffer;

		VkDevice m_device;
		VkDevice m_externalDevice;
		uint32_t m_globalQueueFamily;
		VkQueue  m_globalQueue;
		uint32_t m_videoDecodeQueueFamily;
		VkQueue  m_videoDecodeQueue;

		static constexpr uint32_t kDescriptorPoolChunkSize = BGFX_CONFIG_RENDERER_VULKAN_DESCRIPTOR_SETS_PER_POOL;
		static constexpr uint32_t kMaxDescriptorPoolChunks = 64;
		VkDescriptorPool m_descriptorPool[BGFX_CONFIG_MAX_FRAME_LATENCY][kMaxDescriptorPoolChunks];
		uint16_t m_numDescriptorPools[BGFX_CONFIG_MAX_FRAME_LATENCY];
		uint16_t m_descriptorPoolIdx;

		using DescriptorSetMap = bx::HashMapT<uint32_t, VkDescriptorSet>;
		DescriptorSetMap m_descriptorSetMap{g_allocatorHandle};

		VkPipelineCache  m_pipelineCache;

		TimerQueryVK m_gpuTimer;
		OcclusionQueryVK m_occlusionQuery;

		void* m_renderDocDll;
		void* m_vulkan1Dll;

		HandleArenaT<IndexBufferVK,  BGFX_CONFIG_MAX_INDEX_BUFFERS>  m_indexBuffers;
		HandleArenaT<VertexBufferVK, BGFX_CONFIG_MAX_VERTEX_BUFFERS> m_vertexBuffers;
		HandleArenaT<ShaderVK,       BGFX_CONFIG_MAX_SHADERS>        m_shaders;
		HandleArenaT<ProgramVK,      BGFX_CONFIG_MAX_PROGRAMS>       m_program;
		HandleArenaT<TextureVK,      BGFX_CONFIG_MAX_TEXTURES>       m_textures;
		VertexLayout   m_vertexLayouts[BGFX_CONFIG_MAX_VERTEX_LAYOUTS];
		HandleArenaT<FrameBufferVK,  BGFX_CONFIG_MAX_FRAME_BUFFERS>  m_frameBuffers;

		Matrix4 m_predefinedUniforms[PredefinedUniform::Count];

		PipelineRequestVK m_pipelineRequests[64];
		uint32_t m_numPipelineRequests      = 0;
		bool     m_pipelineRequestsDeferred = false;

		struct PipelineMru
		{
			uint64_t   state;
			uint64_t   stencil;
			uint32_t   rgba;
			uint32_t   sampleMask;
			uint32_t   vshHash;
			uint32_t   fshHash;
			uint32_t   renderPassHash;
			uint32_t   layoutHash[BGFX_CONFIG_MAX_VERTEX_STREAMS];
			int32_t    depthBias;
			float      slopeScale;
			float      biasClamp;
			VkPipeline pipeline;
			uint16_t   program;
			uint8_t    numStreams;
			uint8_t    numInstanceData;
			bool       depthClamp;

			bool equals(const PipelineMru& _other) const
			{
				if (state           != _other.state
				||  stencil         != _other.stencil
				||  rgba            != _other.rgba
				||  sampleMask      != _other.sampleMask
				||  vshHash         != _other.vshHash
				||  fshHash         != _other.fshHash
				||  renderPassHash  != _other.renderPassHash
				||  depthBias       != _other.depthBias
				||  slopeScale      != _other.slopeScale
				||  biasClamp       != _other.biasClamp
				||  program         != _other.program
				||  numStreams      != _other.numStreams
				||  numInstanceData != _other.numInstanceData
				||  depthClamp      != _other.depthClamp)
				{
					return false;
				}

				for (uint32_t ii = 0; ii < numStreams; ++ii)
				{
					if (layoutHash[ii] != _other.layoutHash[ii])
					{
						return false;
					}
				}

				return true;
			}
		};

		static constexpr uint32_t kPipelineMruSize = 16;
		PipelineMru m_pipelineMru[kPipelineMruSize];
		uint32_t    m_pipelineMruNum;
		uint32_t    m_pipelineMruNext;

		uint32_t m_copyEpoch = 1;

		void pipelineMruReset()
		{
			m_pipelineMruNum  = 0;
			m_pipelineMruNext = 0;
		}

		void pipelineMruAdd(const PipelineMru& _key, VkPipeline _pipeline)
		{
			m_pipelineMru[m_pipelineMruNext]          = _key;
			m_pipelineMru[m_pipelineMruNext].pipeline = _pipeline;
			m_pipelineMruNext = (m_pipelineMruNext + 1) % kPipelineMruSize;
			m_pipelineMruNum  = bx::min(m_pipelineMruNum + 1, kPipelineMruSize);
		}

		StateCacheT<VkPipeline> m_pipelineStateCache;
		StateCacheT<VkDescriptorSetLayout> m_descriptorSetLayoutCache;
		StateCacheT<VkPipelineLayout> m_pipelineLayoutCache;
		StateCacheT<VkRenderPass> m_renderPassCache;
		StateCacheT<VkSampler> m_samplerCache;
		StateCacheT<uint32_t> m_samplerBorderColorCache;
		StateCacheLru<VkImageView, 1024> m_imageViewCache;

		SwapChain m_mainSwapChain;
		uint32_t  m_reset;
		float m_maxAnisotropy;
		bool m_wireframe;

		VkBuffer m_captureBuffer;
		DeviceMemoryAllocationVK m_captureMemory;
		uint32_t m_captureSize;

		bool m_variableRateShadingSupported;
		bool m_depthResolveSupported;

		bool              m_lowLatencySupported;
		LatencyMode::Enum m_lowLatencyMode;
		VkSwapchainKHR    m_lowLatencySwapChain;
		VkSemaphore       m_lowLatencySemaphore;
		uint64_t          m_lowLatencySemaphoreValue;
		uint64_t          m_lowLatencyPresentId;
		bx::Mutex         m_lowLatencyMutex;

		VkLatencyTimingsFrameReportNV m_lowLatencyTimings[64];

		TextVideoMem m_textVideoMem;

		uint8_t m_fsScratch[64<<10];
		uint8_t m_vsScratch[64<<10];

		FrameBufferHandle m_fbh;
		VkImageLayout     m_readOnlyDepthLayout;
	};

	static RendererContextVK* s_renderVK;

	bool videoIsExtensionSupported(RendererContextVK* _renderer, const char* _name)
	{
		BX_UNUSED(_renderer);

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_extension); ++ii)
		{
			const Extension& extension = s_extension[ii];
			if (0 == bx::strCmp(_name, extension.m_name) )
			{
				return extension.m_supported;
			}
		}

		return false;
	}

	int32_t videoSelectMemoryType(RendererContextVK* _renderer, uint32_t _typeBits, uint32_t _flags)
	{
		return _renderer->selectMemoryType(_typeBits, _flags);
	}

	VkPipeline videoGetPipeline(RendererContextVK* _renderer, ProgramHandle _handle)
	{
		return _renderer->getPipeline(_handle);
	}

	const ProgramVK& videoGetProgram(RendererContextVK* _renderer, ProgramHandle _handle)
	{
		return _renderer->m_program[_handle.idx];
	}

	VkCommandBuffer videoGetCommandBuffer(RendererContextVK* _renderer)
	{
		return _renderer->m_commandBuffer;
	}

	VkSampler videoGetSampler(RendererContextVK* _renderer, uint64_t _samplerFlags, VkFormat _format)
	{
		return _renderer->getSampler(uint32_t(_samplerFlags), _format, NULL);
	}

	void videoRelease(RendererContextVK* _renderer, VkImageView& _obj)
	{
		_renderer->release(_obj);
	}

	void videoRelease(RendererContextVK* _renderer, VkImage& _obj)
	{
		_renderer->release(_obj);
	}

	void videoRelease(RendererContextVK* _renderer, VkDeviceMemory& _obj)
	{
		_renderer->release(_obj);
	}

	void videoReleaseCallback(RendererContextVK* _renderer, void (*_fn)(void*), void* _userData)
	{
		_renderer->m_cmd.release(_fn, _userData);
	}

	RendererContextI* rendererCreate(const Init& _init)
	{
		s_renderVK = BX_NEW_PTR(g_allocatorBlk, RendererContextVK);
		if (!s_renderVK->init(_init) )
		{
			bx::deletePtr(s_renderVK);
			s_renderVK = NULL;
		}
		return s_renderVK;
	}

	void rendererDestroy()
	{
		s_renderVK->shutdown();
		bx::deletePtr(s_renderVK);
		s_renderVK = NULL;
	}

#define VK_DESTROY_FUNC(_name)                                                          \
	void vkDestroy(Vk##_name& _obj)                                                     \
	{                                                                                   \
		if (VK_NULL_HANDLE != _obj)                                                     \
		{                                                                               \
			BGFX_PROFILER_SCOPE("vkDestroy" #_name, kColorResource);                    \
			vkDestroy##_name(s_renderVK->m_device, _obj.vk, s_renderVK->m_allocatorCb); \
			_obj = VK_NULL_HANDLE;                                                      \
		}                                                                               \
	}                                                                                   \
	void release(Vk##_name& _obj)                                                       \
	{                                                                                   \
		s_renderVK->release(_obj);                                                      \
	}
VK_DESTROY
#undef VK_DESTROY_FUNC

	void vkDestroy(VkDeviceMemory& _obj)
	{
		if (VK_NULL_HANDLE != _obj)
		{
			BGFX_PROFILER_SCOPE("vkFreeMemory", kColorResource);
			vkFreeMemory(s_renderVK->m_device, _obj.vk, s_renderVK->m_allocatorCb);
			_obj = VK_NULL_HANDLE;
		}
	}

	void vkDestroy(VkSurfaceKHR& _obj)
	{
		if (VK_NULL_HANDLE != _obj)
		{
			BGFX_PROFILER_SCOPE("vkDestroySurfaceKHR", kColorResource);
			vkDestroySurfaceKHR(s_renderVK->m_instance, _obj.vk, s_renderVK->m_allocatorCb);
			_obj = VK_NULL_HANDLE;
		}
	}

	void vkDestroy(VkDescriptorSet& _obj)
	{
		if (VK_NULL_HANDLE != _obj)
		{
			_obj = VK_NULL_HANDLE;
		}
	}

	void release(VkDeviceMemory& _obj)
	{
		s_renderVK->release(_obj);
	}

	void release(VkSurfaceKHR& _obj)
	{
		s_renderVK->release(_obj);
	}

	void release(VkDescriptorSet& _obj)
	{
		s_renderVK->release(_obj);
	}

	static void freeDeviceMemory(DeviceMemoryAllocationVK& _alloc)
	{
		s_renderVK->m_heapAllocated[s_renderVK->m_memoryProperties.memoryTypes[_alloc.memoryTypeIndex].heapIndex] -= _alloc.size;
		s_renderVK->memoryTrack(_alloc.memoryType, -int64_t(_alloc.size) );
		vkDestroy(_alloc.mem);
	}

	void MemoryLruVK::recycle(DeviceMemoryAllocationVK& _alloc)
	{
		s_renderVK->memoryRetype(_alloc, MemoryType::Internal);

		if (kMaxEntries == lru.getNumHandles() )
		{
			// Evict LRU
			uint16_t handle = lru.getBack();
			DeviceMemoryAllocationVK& alloc = entries[handle];
			totalSizeCached -= alloc.size;
			freeDeviceMemory(alloc);

			// Touch slot and overwrite
			lru.touch(handle);
			alloc = _alloc;
		}
		else
		{
			uint16_t handle = lru.alloc();
			entries[handle] = _alloc;
		}

		totalSizeCached += _alloc.size;

		while (totalSizeCached > BGFX_CONFIG_CACHED_DEVICE_MEMORY_ALLOCATIONS_SIZE)
		{
			BX_ASSERT(lru.getNumHandles() > 0, "Memory badly counted.");
			uint16_t handle = lru.getBack();
			DeviceMemoryAllocationVK& alloc = entries[handle];
			totalSizeCached -= alloc.size;
			freeDeviceMemory(alloc);
			lru.free(handle);
		}
	}

	bool MemoryLruVK::find(uint32_t _size, int32_t _memoryTypeIndex, DeviceMemoryAllocationVK *_alloc)
	{
		BGFX_PROFILER_SCOPE("MemoryLruVK::find", kColorResource);
		// Find best fit.
		uint16_t slot;

		{
			int16_t  bestIdx   = kMaxEntries;
			uint32_t bestWaste = 0xffff'ffff;

			slot = lru.getFront();

			while (UINT16_MAX != slot)
			{
				DeviceMemoryAllocationVK& alloc = entries[slot];

				if (alloc.memoryTypeIndex == _memoryTypeIndex)
				{
					// 50% waste allowed, otherwise we'll just allocate a new one.
					// This is to prevent we trash this cache of useful allocations
					// with a handful of tiny allocations.

					if (alloc.size >= _size
					&&  alloc.size <= _size * 2)
					{
						const uint32_t waste = bx::narrowCast<uint32_t>(alloc.size - _size);

						if (waste < bestWaste)
						{
							bestIdx = slot;
							bestWaste = waste;

							if (waste == 0)
							{
								break;
							}
						}
					}
				}

				slot = lru.getNext(slot);
			}

			slot = bestIdx;
		}

		if (kMaxEntries != slot)
		{
			*_alloc = entries[slot];
			lru.free(slot);
			totalSizeCached -= _alloc->size;

			return true;
		}

		return false;
	}

	void MemoryLruVK::evictAll()
	{
		uint16_t slot = lru.getFront();

		while (slot != UINT16_MAX)
		{
			freeDeviceMemory(entries[slot]);
			slot = lru.getNext(slot);
		}

		lru.reset();
		totalSizeCached = 0;
	}

	uint64_t MemoryLruVK::getCached(uint32_t _memoryTypeBits) const
	{
		uint64_t cached = 0;

		for (uint16_t slot = lru.getFront(); UINT16_MAX != slot; slot = lru.getNext(slot) )
		{
			const DeviceMemoryAllocationVK& alloc = entries[slot];

			if (0 != (_memoryTypeBits & (UINT32_C(1) << alloc.memoryTypeIndex) ) )
			{
				cached += alloc.size;
			}
		}

		return cached;
	}

	MemoryAllocatorVK::MemoryAllocatorVK()
	{
		bx::memSet(m_allocator, 0, sizeof(m_allocator) );
		bx::memSet(m_numSlabs, 0, sizeof(m_numSlabs) );
		m_persistentMap = true;
	}

	void MemoryAllocatorVK::shutdown()
	{
		for (uint32_t ii = 0; ii < VK_MAX_MEMORY_TYPES; ++ii)
		{
			for (uint32_t jj = 0; jj < MemoryKindVK::Count; ++jj)
			{
				bx::deletePtr(m_allocator[ii][jj]);
				m_allocator[ii][jj] = NULL;
			}
		}

		while (0 < m_slabHandle.getNumHandles() )
		{
			removeSlab(m_slabHandle.findFirst() );
		}
	}

	VkResult MemoryAllocatorVK::addSlab(Allocator& _allocator, uint32_t _size, int32_t _memoryTypeIndex, MemoryKindVK::Enum _kind)
	{
		const uint16_t slabIdx = m_slabHandle.alloc();

		if (bx::kInvalidHandle == slabIdx)
		{
			return VK_ERROR_OUT_OF_DEVICE_MEMORY;
		}

		VkMemoryAllocateInfo ma;
		ma.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		ma.pNext           = NULL;
		ma.allocationSize  = _size;
		ma.memoryTypeIndex = _memoryTypeIndex;

		Slab& slab = m_slab[slabIdx];

		const VkResult result = vkAllocateMemory(s_renderVK->m_device, &ma, s_renderVK->m_allocatorCb, &slab.mem);

		if (VK_SUCCESS != result)
		{
			m_slabHandle.free(slabIdx);
			return result;
		}

		slab.data = NULL;

		if (MemoryKindVK::Host == _kind
		&&  VK_SUCCESS != vkMapMemory(s_renderVK->m_device, slab.mem, 0, _size, 0, (void**)&slab.data) )
		{
			BX_TRACE("Persistently mapped memory is disabled, vkMapMemory of %d bytes failed.", _size);
			m_persistentMap = false;

			vkDestroy(slab.mem);
			m_slabHandle.free(slabIdx);

			return VK_ERROR_MEMORY_MAP_FAILED;
		}

		slab.size            = _size;
		slab.memoryTypeIndex = _memoryTypeIndex;
		slab.kind            = _kind;

		++m_numSlabs[_memoryTypeIndex][_kind];

		s_renderVK->m_heapAllocated[s_renderVK->m_memoryProperties.memoryTypes[_memoryTypeIndex].heapIndex] += _size;
		s_renderVK->memoryTrack(MemoryType::Internal, _size);

		_allocator.addSlab(bx::Blk(uint64_t(slabIdx + 1) << kSlabShift, _size, 0, false, bx::AllocatorOp::Allocate) );

		return VK_SUCCESS;
	}

	void MemoryAllocatorVK::removeSlab(uint16_t _slabIdx)
	{
		Slab& slab = m_slab[_slabIdx];

		--m_numSlabs[slab.memoryTypeIndex][slab.kind];

		if (NULL != slab.data)
		{
			vkUnmapMemory(s_renderVK->m_device, slab.mem);
			slab.data = NULL;
		}

		s_renderVK->m_heapAllocated[s_renderVK->m_memoryProperties.memoryTypes[slab.memoryTypeIndex].heapIndex] -= slab.size;
		s_renderVK->memoryTrack(MemoryType::Internal, -int64_t(slab.size) );

		vkDestroy(slab.mem);
		m_slabHandle.free(_slabIdx);
	}

	VkResult MemoryAllocatorVK::alloc(const VkMemoryRequirements& _requirements, int32_t _memoryTypeIndex, MemoryKindVK::Enum _kind, MemoryType::Enum _type, DeviceMemoryAllocationVK* _alloc)
	{
		Allocator*& allocator = m_allocator[_memoryTypeIndex][_kind];

		if (NULL == allocator)
		{
			allocator = BX_NEW_PTR(g_allocatorBlk, Allocator)(g_allocatorBlk);
		}

		bx::Blk blk = allocator->alloc(size_t(_requirements.size), size_t(_requirements.alignment) );

		if (!bx::isValid(blk) )
		{
			const uint32_t numSlabs = m_numSlabs[_memoryTypeIndex][_kind];
			const uint32_t slabSize = bx::max(
				  bx::min(kMaxSlabSize, kMinSlabSize << bx::min<uint32_t>(numSlabs, bx::countTrailingZeros(kMaxSlabSize/kMinSlabSize) ) )
				, bx::alignUp(uint32_t(_requirements.size + _requirements.alignment), kMinSlabSize)
				);

			const VkResult result = addSlab(*allocator, slabSize, _memoryTypeIndex, _kind);

			if (VK_SUCCESS != result)
			{
				return result;
			}

			blk = allocator->alloc(size_t(_requirements.size), size_t(_requirements.alignment) );

			if (!bx::isValid(blk) )
			{
				return VK_ERROR_OUT_OF_DEVICE_MEMORY;
			}
		}

		const uint16_t slabIdx = uint16_t( (blk.ptr >> kSlabShift) - 1);

		_alloc->mem             = m_slab[slabIdx].mem;
		_alloc->offset          = uint32_t(blk.ptr);
		_alloc->size            = uint32_t(blk.size);
		_alloc->memoryTypeIndex = _memoryTypeIndex;
		_alloc->blockIdx        = blk.bookKeeping;
		_alloc->slabIdx         = slabIdx;
		_alloc->memoryType      = MemoryType::Internal;
		_alloc->data            = NULL != m_slab[slabIdx].data
			? m_slab[slabIdx].data + _alloc->offset
			: NULL
			;

		blk.invalidate();

		s_renderVK->memoryRetype(*_alloc, _type);

		return VK_SUCCESS;
	}

	void MemoryAllocatorVK::free(const DeviceMemoryAllocationVK& _alloc)
	{
		s_renderVK->memoryTrack(_alloc.memoryType, -int64_t(_alloc.size) );
		s_renderVK->memoryTrack(MemoryType::Internal, int64_t(_alloc.size) );

		const Slab& slab = m_slab[_alloc.slabIdx];
		Allocator& allocator = *m_allocator[slab.memoryTypeIndex][slab.kind];

		bx::Blk blk( (uint64_t(_alloc.slabIdx + 1) << kSlabShift) | _alloc.offset, _alloc.size, 0, false, bx::AllocatorOp::Allocate);
		blk.bookKeeping = _alloc.blockIdx;

		(void)allocator.free(bx::move(blk) );

		const size_t total = allocator.getTotal();

		if (total - allocator.getUsed() <= bx::max<size_t>(total/2, kMinFreeSize) )
		{
			return;
		}

		bx::Blk unused = allocator.removeUnusedSlab();

		if (bx::isValid(unused) )
		{
			removeSlab(uint16_t( (unused.ptr >> kSlabShift) - 1) );
			unused.invalidate();
		}
	}

	uint64_t MemoryAllocatorVK::getFree(uint32_t _memoryTypeBits) const
	{
		uint64_t freeBytes = 0;

		for (uint32_t ii = 0; ii < VK_MAX_MEMORY_TYPES; ++ii)
		{
			if (0 == (_memoryTypeBits & (UINT32_C(1) << ii) ) )
			{
				continue;
			}

			for (uint32_t jj = 0; jj < MemoryKindVK::Count; ++jj)
			{
				const Allocator* allocator = m_allocator[ii][jj];

				if (NULL != allocator)
				{
					freeBytes += allocator->getTotal() - allocator->getUsed();
				}
			}
		}

		return freeBytes;
	}

	void StagingScratchBufferVK::create(uint32_t _size, uint32_t _count, VkBufferUsageFlags usage, uint32_t _align, MemoryType::Enum _type)
	{
		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;
		const VkDevice device = s_renderVK->m_device;

		const uint32_t entrySize = bx::strideAlign(_size, _align);
		const uint32_t chunkSize = entrySize * _count;

		VkBufferCreateInfo bci;
		bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bci.pNext = NULL;
		bci.flags = 0;
		bci.size  = chunkSize;
		bci.usage = usage;
		bci.sharingMode           = VK_SHARING_MODE_EXCLUSIVE;
		bci.queueFamilyIndexCount = 0;
		bci.pQueueFamilyIndices   = NULL;

		VK_CHECK(vkCreateBuffer(
			  device
			, &bci
			, allocatorCb
			, &m_buffer
			) );

		VkMemoryRequirements mr;
		vkGetBufferMemoryRequirements(
			  device
			, m_buffer
			, &mr
			);

		VkMemoryPropertyFlags flags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		VkResult result = s_renderVK->allocateMemory(&mr, flags, &m_deviceMem, true, _type);

		if (VK_SUCCESS != result)
		{
			flags &= ~VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			VK_CHECK(s_renderVK->allocateMemory(&mr, flags, &m_deviceMem, true, _type) );
		}

		m_size = (uint32_t)mr.size;
		m_chunkPos  = 0;
		m_align = _align;

		VK_CHECK(vkBindBufferMemory(device, m_buffer, m_deviceMem.mem, m_deviceMem.offset) );

		VK_CHECK(vkMapMemory(device, m_deviceMem.mem, m_deviceMem.offset, m_size, 0, (void**)&m_data) );
	}

	void StagingScratchBufferVK::createUniform(uint32_t _size, uint32_t _count)
	{
		const VkPhysicalDeviceLimits& deviceLimits = s_renderVK->m_deviceProperties.limits;
		const uint32_t align = uint32_t(deviceLimits.minUniformBufferOffsetAlignment);

		create(_size, _count, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, align, MemoryType::UniformBuffer);
	}

	void StagingScratchBufferVK::createStaging(uint32_t _size)
	{
		const VkPhysicalDeviceLimits& deviceLimits = s_renderVK->m_deviceProperties.limits;
		const uint32_t align = uint32_t(deviceLimits.optimalBufferCopyOffsetAlignment);

		create(_size, 1, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, align, MemoryType::Staging);
	}

	void StagingScratchBufferVK::destroy()
	{
		vkUnmapMemory(s_renderVK->m_device, m_deviceMem.mem);

		s_renderVK->release(m_buffer);
		s_renderVK->recycleMemory(m_deviceMem);
	}

	uint32_t StagingScratchBufferVK::alloc(uint32_t _size, uint32_t _minAlign)
	{
		const uint32_t align = bx::lcm(m_align, _minAlign);
		const uint32_t offset = bx::strideAlign(m_chunkPos, align);

		if (offset + _size <= m_size)
		{
			m_chunkPos = offset + _size;
			return offset;
		}

		return UINT32_MAX;
	}

	uint32_t StagingScratchBufferVK::write(const void* _data, uint32_t _size, uint32_t _minAlign)
	{
		uint32_t offset = alloc(_size, _minAlign);
		BX_ASSERT(offset != UINT32_MAX, "Not enough space on ScratchBuffer left to allocate %u bytes with alignment %u.", _size, _minAlign);

		if (_size > 0)
		{
			bx::memCopy(&m_data[offset], _data, _size);
		}

		return offset;
	}

	void StagingScratchBufferVK::flush(bool _reset)
	{
		const VkPhysicalDeviceLimits& deviceLimits = s_renderVK->m_deviceProperties.limits;
		VkDevice device = s_renderVK->m_device;

		const uint32_t align = uint32_t(deviceLimits.nonCoherentAtomSize);
		const uint32_t size  = bx::min(bx::strideAlign(m_chunkPos, align), m_size);

		VkMappedMemoryRange range;
		range.sType  = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
		range.pNext  = NULL;
		range.memory = m_deviceMem.mem;
		range.offset = m_deviceMem.offset;
		range.size   = size;
		VK_CHECK(vkFlushMappedMemoryRanges(device, 1, &range) );

		if (_reset)
		{
			m_chunkPos = 0;
		}
	}

	void ChunkedScratchBufferVK::createUniform(uint32_t _chunkSize, uint32_t _numChunks)
	{
		const VkPhysicalDeviceLimits& deviceLimits = s_renderVK->m_deviceProperties.limits;
		const uint32_t align = uint32_t(deviceLimits.minUniformBufferOffsetAlignment);

		m_usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
		create(_chunkSize, _numChunks, align);
	}

	void ChunkedScratchBufferVK::createChunk(ChunkVK& _chunk)
	{
		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;
		const VkDevice device = s_renderVK->m_device;

		VkBufferCreateInfo bci =
		{
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.pNext = NULL,
			.flags = 0,
			.size  = m_chunkSize,
			.usage = m_usage,
			.sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
			.queueFamilyIndexCount = 0,
			.pQueueFamilyIndices   = NULL,
		};

		VK_CHECK(vkCreateBuffer(
			  device
			, &bci
			, allocatorCb
			, &_chunk.buffer
			) );

		VkMemoryRequirements mr;
		vkGetBufferMemoryRequirements(
			  device
			, _chunk.buffer
			, &mr
			);

		VkMemoryPropertyFlags flags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		VkResult result = s_renderVK->allocateMemory(&mr, flags, &_chunk.deviceMem, true, MemoryType::UniformBuffer);

		if (VK_SUCCESS != result)
		{
			flags &= ~VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			VK_CHECK(s_renderVK->allocateMemory(&mr, flags, &_chunk.deviceMem, true, MemoryType::UniformBuffer) );
		}

		BX_ASSERT(mr.size >= m_chunkSize, "Memory requirement is smaller than the requested chunk size.");

		VK_CHECK(vkBindBufferMemory(device, _chunk.buffer, _chunk.deviceMem.mem, _chunk.deviceMem.offset) );

		VK_CHECK(vkMapMemory(device, _chunk.deviceMem.mem, _chunk.deviceMem.offset, m_chunkSize, 0, (void**)&_chunk.data) );
	}

	void ChunkedScratchBufferVK::destroyChunk(ChunkVK& _chunk)
	{
		vkUnmapMemory(s_renderVK->m_device, _chunk.deviceMem.mem);

		s_renderVK->release(_chunk.buffer);
		s_renderVK->recycleMemory(_chunk.deviceMem);
	}

	void ChunkedScratchBufferVK::flushChunk(ChunkVK& _chunk, uint32_t _size)
	{
		const VkPhysicalDeviceLimits& deviceLimits = s_renderVK->m_deviceProperties.limits;
		const uint32_t align = uint32_t(deviceLimits.nonCoherentAtomSize);

		VkMappedMemoryRange range;
		range.sType  = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
		range.pNext  = NULL;
		range.memory = _chunk.deviceMem.mem;
		range.offset = _chunk.deviceMem.offset;
		range.size   = bx::alignUp(_size, align);
		VK_CHECK(vkFlushMappedMemoryRanges(s_renderVK->m_device, 1, &range) );
	}

	uint32_t ChunkedScratchBufferVK::currentFrameInFlight() const
	{
		return s_renderVK->m_cmd.m_currentFrameInFlight;
	}

	void BufferVK::create(VkCommandBuffer _commandBuffer, uint32_t _size, void* _data, uint16_t _flags, bool _vertex, uint32_t _stride)
	{
		BX_UNUSED(_stride);

		m_size    = _size;
		m_flags   = _flags;
		m_dynamic = NULL == _data;
		m_copyEpoch = 0;

		const bool storage  = m_flags & BGFX_BUFFER_COMPUTE_READ_WRITE;
		const bool indirect = m_flags & BGFX_BUFFER_DRAW_INDIRECT;

		VkBufferCreateInfo bci;
		bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bci.pNext = NULL;
		bci.flags = 0;
		bci.size  = _size;
		bci.usage = 0
			| (_vertex              ? VK_BUFFER_USAGE_VERTEX_BUFFER_BIT   : VK_BUFFER_USAGE_INDEX_BUFFER_BIT)
			| (storage || indirect  ? VK_BUFFER_USAGE_STORAGE_BUFFER_BIT  : 0)
			| (indirect             ? VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT : 0)
			| (storage || indirect  ? VK_BUFFER_USAGE_TRANSFER_SRC_BIT    : 0)
			| VK_BUFFER_USAGE_TRANSFER_DST_BIT
			;
		bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		bci.queueFamilyIndexCount = 0;
		bci.pQueueFamilyIndices   = NULL;

		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;
		const VkDevice device = s_renderVK->m_device;
		VK_CHECK(vkCreateBuffer(device, &bci, allocatorCb, &m_buffer) );

		VkMemoryRequirements mr;
		vkGetBufferMemoryRequirements(device, m_buffer, &mr);

		VK_CHECK(s_renderVK->allocateDeviceLocalMemory(&mr, MemoryKindVK::Buffer, MemoryType::Buffer, &m_deviceMem) );

		VK_CHECK(vkBindBufferMemory(device, m_buffer, m_deviceMem.mem, m_deviceMem.offset) );

		if (!m_dynamic)
		{
			update(_commandBuffer, 0, _size, _data);
		}
	}

	void BufferVK::update(VkCommandBuffer _commandBuffer, uint32_t _offset, uint32_t _size, void* _data, bool _discard)
	{
		BGFX_PROFILER_SCOPE("BufferVK::update", kColorFrame);
		BX_UNUSED(_discard);

		StagingBufferVK stagingBuffer = s_renderVK->allocFromScratchStagingBuffer(_size, 16, _data);

		copy(_commandBuffer, stagingBuffer.m_buffer, stagingBuffer.m_offset, _offset, _size);

		if (!stagingBuffer.m_isFromScratch)
		{
			s_renderVK->release(stagingBuffer.m_buffer);
			s_renderVK->recycleMemory(stagingBuffer.m_deviceMem);
		}
	}

	void BufferVK::copy(VkCommandBuffer _commandBuffer, VkBuffer _src, uint32_t _srcOffset, uint32_t _offset, uint32_t _size)
	{
		uint32_t& epoch = s_renderVK->m_copyEpoch;

		if (m_copyEpoch == epoch
		&&  _offset < m_copyEnd
		&&  _offset + _size > m_copyBegin)
		{
			setMemoryBarrier(
				  _commandBuffer
				, VK_PIPELINE_STAGE_TRANSFER_BIT
				, VK_PIPELINE_STAGE_TRANSFER_BIT
				);

			++epoch;
		}

		if (m_copyEpoch == epoch)
		{
			m_copyBegin = bx::min(m_copyBegin, _offset);
			m_copyEnd   = bx::max(m_copyEnd, _offset + _size);
		}
		else
		{
			m_copyEpoch = epoch;
			m_copyBegin = _offset;
			m_copyEnd   = _offset + _size;
		}

		VkBufferCopy region;
		region.srcOffset = _srcOffset;
		region.dstOffset = _offset;
		region.size      = _size;
		vkCmdCopyBuffer(_commandBuffer, _src, m_buffer, 1, &region);
	}

	void BufferVK::destroy()
	{
		if (VK_NULL_HANDLE != m_buffer)
		{
			s_renderVK->release(m_buffer);
			s_renderVK->recycleMemory(m_deviceMem);

			m_dynamic = false;
		}
	}

	void VertexBufferVK::create(VkCommandBuffer _commandBuffer, uint32_t _size, void* _data, VertexLayoutHandle _layoutHandle, uint16_t _flags)
	{
		BufferVK::create(_commandBuffer, _size, _data, _flags, true);
		m_layoutHandle = _layoutHandle;
	}

	void ShaderVK::create(const Memory* _mem)
	{
		bx::MemoryReader reader(_mem->data, _mem->size);

		bx::ErrorAssert err;

		uint32_t magic;
		bx::read(&reader, magic, &err);

		VkShaderStageFlagBits shaderStage = VK_SHADER_STAGE_ALL;

		if (isShaderType(magic, 'C') )
		{
			shaderStage = VK_SHADER_STAGE_COMPUTE_BIT;
		}
		else if (isShaderType(magic, 'F') )
		{
			shaderStage = VK_SHADER_STAGE_FRAGMENT_BIT;
		}
		else if (isShaderType(magic, 'V') )
		{
			shaderStage = VK_SHADER_STAGE_VERTEX_BIT;
		}

		const bool fragment = isShaderType(magic, 'F');

		uint32_t hashIn;
		bx::read(&reader, hashIn, &err);

		uint32_t hashOut;

		if (isShaderVerLess(magic, 6) )
		{
			hashOut = hashIn;
		}
		else
		{
			bx::read(&reader, hashOut, &err);
		}

		{
			uint32_t rawSrvMask, rawUavMask;
			readRawBindings(&reader, rawSrvMask, rawUavMask, &err);
			BX_UNUSED(rawSrvMask, rawUavMask);
		}

		uint16_t count;
		bx::read(&reader, count, &err);

		m_numPredefined = 0;
		m_numUniforms   = count;
		m_numTextures   = 0;

		m_oldBindingModel = isShaderVerLess(magic, 11);

		BX_TRACE("%s Shader consts %d"
			, getShaderTypeName(magic)
			, count
			);

		uint8_t fragmentBit = fragment ? kUniformFragmentBit : 0;

		for (uint32_t ii = 0; ii < BGFX_CONFIG_MAX_TEXTURE_SAMPLERS; ++ii)
		{
			m_bindInfo[ii].uniformHandle  = BGFX_INVALID_HANDLE;
			m_bindInfo[ii].type           = BindType::Count;
			m_bindInfo[ii].binding        = 0;
			m_bindInfo[ii].samplerBinding = 0;
			m_bindInfo[ii].index          = UINT32_MAX;
		}

		if (0 < count)
		{
			for (uint32_t ii = 0; ii < count; ++ii)
			{
				uint8_t nameSize = 0;
				bx::read(&reader, nameSize, &err);

				char name[256];
				bx::read(&reader, &name, nameSize, &err);
				name[nameSize] = '\0';

				uint8_t type = 0;
				bx::read(&reader, type, &err);

				const uint16_t num = readUniformNum(&reader, magic, &err);

				uint16_t regIndex;
				bx::read(&reader, regIndex, &err);

				uint16_t regCount;
				bx::read(&reader, regCount, &err);

				const bool hasTexData   = !isShaderVerLess(magic, 8);
				const bool hasTexFormat = !isShaderVerLess(magic, 10);
				uint8_t  texComponent   = 0;
				uint8_t  texDimension   = 0;
				uint16_t texFormat      = 0;

				if (hasTexData)
				{
					bx::read(&reader, texComponent, &err);
					bx::read(&reader, texDimension, &err);
				}

				if (hasTexFormat)
				{
					bx::read(&reader, texFormat, &err);
				}

				const char* kind = "invalid";

				BX_UNUSED(num, texComponent, texFormat);

				auto textureDimensionToViewType = [](TextureDimension::Enum dimension)
				{
					switch (dimension)
					{
					case TextureDimension::Dimension1D:        return VK_IMAGE_VIEW_TYPE_1D;
					case TextureDimension::Dimension2D:        return VK_IMAGE_VIEW_TYPE_2D;
					case TextureDimension::Dimension2DArray:   return VK_IMAGE_VIEW_TYPE_2D_ARRAY;
					case TextureDimension::DimensionCube:      return VK_IMAGE_VIEW_TYPE_CUBE;
					case TextureDimension::DimensionCubeArray: return VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
					case TextureDimension::Dimension3D:        return VK_IMAGE_VIEW_TYPE_3D;
					case TextureDimension::Dimension2DMS:      return VK_IMAGE_VIEW_TYPE_2D;
					case TextureDimension::Dimension2DMSArray: return VK_IMAGE_VIEW_TYPE_2D_ARRAY;
					default:                                   return VK_IMAGE_VIEW_TYPE_MAX_ENUM;
					}
				};

				if (UINT16_MAX != regIndex)
				{
					PredefinedUniform::Enum predefined = nameToPredefinedUniformEnum(name);
					if (PredefinedUniform::Count != predefined)
					{
						kind = "predefined";
						m_predefined[m_numPredefined].m_loc   = regIndex;
						m_predefined[m_numPredefined].m_count = regCount;
						m_predefined[m_numPredefined].m_type  = uint8_t(predefined|fragmentBit);
						m_numPredefined++;
					}
					else if (UniformType::End == (~kUniformMask & type) )
					{
						// regCount is used for descriptor type
						const bool isBuffer = idToDescriptorType(regCount) == DescriptorType::StorageBuffer;
						if (0 == regIndex)
						{
							continue;
						}

						const uint8_t reverseShift = m_oldBindingModel
							? (fragment ? kSpirvOldFragmentShift : 0) + (isBuffer ? kSpirvOldBufferShift : kSpirvOldImageShift)
							: kSpirvBindShift;

						const uint16_t stage = regIndex - reverseShift; // regIndex is used for buffer binding index

						m_bindInfo[stage].type = isBuffer ? BindType::Buffer : BindType::Image;
						m_bindInfo[stage].uniformHandle  = { 0 };
						m_bindInfo[stage].binding        = regIndex;

						if (!isBuffer)
						{
							const VkImageViewType viewType = hasTexData
								? textureDimensionToViewType(idToTextureDimension(texDimension) )
								: VK_IMAGE_VIEW_TYPE_MAX_ENUM
								;

							if (VK_IMAGE_VIEW_TYPE_MAX_ENUM != viewType)
							{
								m_bindInfo[stage].index = m_numTextures;
								m_textures[m_numTextures] =
								{
									.type = viewType,
									.msaa = false,
								};
								m_numTextures++;
							}
						}

						kind = "storage";
					}
					else if (UniformType::Sampler == (~kUniformMask & type) )
					{
						const uint8_t reverseShift = m_oldBindingModel
							? (fragment ? kSpirvOldFragmentShift : 0) + kSpirvOldTextureShift
							: kSpirvBindShift;

						const uint16_t stage = regIndex - reverseShift; // regIndex is used for image/sampler binding index

						const UniformRegInfo* info = s_renderVK->m_uniformReg.find(name);
						BX_ASSERT(NULL != info, "User defined uniform '%s' is not found, it won't be set.", name);

						m_bindInfo[stage].uniformHandle    = info->m_handle;
						m_bindInfo[stage].type             = BindType::Sampler;
						m_bindInfo[stage].binding          = regIndex;
						m_bindInfo[stage].samplerBinding   = regIndex + kSpirvSamplerShift;

						const VkImageViewType viewType = hasTexData
							? textureDimensionToViewType(idToTextureDimension(texDimension) )
							: VK_IMAGE_VIEW_TYPE_MAX_ENUM
							;

						if (VK_IMAGE_VIEW_TYPE_MAX_ENUM != viewType)
						{
							m_bindInfo[stage].index = m_numTextures;
							m_textures[m_numTextures] =
							{
								.type = viewType,
								.msaa = false
									|| isShaderVerLess(magic, 13)
									|| TextureDimension::Dimension2DMS      == idToTextureDimension(texDimension)
									|| TextureDimension::Dimension2DMSArray == idToTextureDimension(texDimension)
									,
							};
							m_numTextures++;
						}

						kind = "sampler";
					}
					else
					{
						const UniformRegInfo* info = s_renderVK->m_uniformReg.find(name);
						BX_ASSERT(NULL != info, "User defined uniform '%s' is not found, it won't be set.", name);

						if (NULL != info)
						{
							if (NULL == m_constantBuffer)
							{
								m_constantBuffer = UniformBuffer::create(1024);
							}

							kind = "user";
							m_constantBuffer->writeUniformHandle(type|fragmentBit, regIndex, info->m_handle, regCount);
						}
					}
				}

				BX_TRACE("\t%s: %s (%s), r.index %3d, r.count %2d, r.texComponent %1d, r.texDimension %1d"
					, kind
					, name
					, getUniformTypeName(UniformType::Enum(type&~kUniformMask) )
					, regIndex
					, regCount
					, texComponent
					, texDimension
					);
				BX_UNUSED(kind);
			}

			if (NULL != m_constantBuffer)
			{
				m_constantBuffer->finish();
			}
		}

		uint32_t shaderSize;
		bx::read(&reader, shaderSize, &err);

		const void* code = reader.getDataPtr();
		bx::skip(&reader, shaderSize+1);

		const Memory* shaderCode = copy(code, shaderSize);

		VkShaderModuleCreateInfo smci;
		smci.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		smci.pNext    = NULL;
		smci.flags    = 0;
		smci.codeSize = shaderCode->size;
		smci.pCode    = (const uint32_t*)shaderCode->data;

		BX_TRACE("%x", bx::hash<bx::HashMurmur3>(code, shaderSize) );
		VK_CHECK(vkCreateShaderModule(
			  s_renderVK->m_device
			, &smci
			, s_renderVK->m_allocatorCb
			, &m_module
			) );

		release(shaderCode);

		bx::memSet(m_attrMask,  0, sizeof(m_attrMask) );
		bx::memSet(m_attrRemap, 0, sizeof(m_attrRemap) );

		bx::read(&reader, m_numAttrs, &err);

		bx::memSet(m_instanceLocation, UINT8_MAX, sizeof(m_instanceLocation) );

		uint8_t numInstanceData = 0;

		for (uint8_t ii = 0; ii < m_numAttrs; ++ii)
		{
			uint16_t id;
			bx::read(&reader, id, &err);

			Attrib::Enum attr = idToAttrib(id);

			if (Attrib::Count != attr)
			{
				m_attrMask[attr]  = UINT16_MAX;
				m_attrRemap[attr] = ii;
			}
			else
			{
				const uint8_t idx  = idToInstanceData(id);
				const uint8_t inst = UINT8_MAX != idx
					? idx
					: numInstanceData
					;

				if (inst < BX_COUNTOF(m_instanceLocation) )
				{
					m_instanceLocation[inst] = ii;
				}

				++numInstanceData;
			}
		}

		bx::HashMurmur2A murmur;
		murmur.begin();
		murmur.add(hashIn);
		murmur.add(hashOut);
		murmur.add(code, shaderSize);
		murmur.add(m_numAttrs);
		murmur.add(m_attrMask,  m_numAttrs);
		murmur.add(m_attrRemap, m_numAttrs);
		murmur.add(m_instanceLocation, sizeof(m_instanceLocation) );
		m_hash = murmur.end();

		bx::read(&reader, m_size, &err);

		// fill binding description with uniform information
		uint16_t bidx = 0;
		if (m_size > 0)
		{
			m_uniformBinding = fragment ? (m_oldBindingModel ? kSpirvOldFragmentBinding : kSpirvFragmentBinding) : 0;

			VkDescriptorSetLayoutBinding& binding = m_bindings[bidx];
			binding.stageFlags = shaderStage;
			binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
			binding.binding = m_uniformBinding;
			binding.pImmutableSamplers = NULL;
			binding.descriptorCount = 1;
			bidx++;
		}

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_bindInfo); ++ii)
		{
			switch (m_bindInfo[ii].type)
			{
				case BindType::Buffer:
				case BindType::Image:
				{
					VkDescriptorSetLayoutBinding& binding = m_bindings[bidx];
					binding.stageFlags = shaderStage;
					binding.descriptorType = BindType::Buffer == m_bindInfo[ii].type
						? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
						: VK_DESCRIPTOR_TYPE_STORAGE_IMAGE
						;
					binding.binding = m_bindInfo[ii].binding;
					binding.pImmutableSamplers = NULL;
					binding.descriptorCount = 1;
					bidx++;
				}
				break;

				case BindType::Sampler:
				{
					VkDescriptorSetLayoutBinding& textureBinding = m_bindings[bidx];
					textureBinding.stageFlags = shaderStage;
					textureBinding.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
					textureBinding.binding = m_bindInfo[ii].binding;
					textureBinding.pImmutableSamplers = NULL;
					textureBinding.descriptorCount = 1;
					bidx++;

					VkDescriptorSetLayoutBinding& samplerBinding = m_bindings[bidx];
					samplerBinding.stageFlags = shaderStage;
					samplerBinding.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
					samplerBinding.binding = m_bindInfo[ii].samplerBinding;
					samplerBinding.pImmutableSamplers = NULL;
					samplerBinding.descriptorCount = 1;
					bidx++;
				}
				break;

				default:
					break;
			}
		}

		m_numBindings = bidx;
	}

	void ShaderVK::destroy()
	{
		if (NULL != m_constantBuffer)
		{
			UniformBuffer::destroy(m_constantBuffer);
			m_constantBuffer = NULL;
		}

		m_numPredefined = 0;
		m_hash = 0;

		if (VK_NULL_HANDLE != m_module)
		{
			vkDestroy(m_module);
		}
	}

	void ProgramVK::create(const ShaderVK* _vsh, const ShaderVK* _fsh)
	{
		BX_ASSERT(VK_NULL_HANDLE != _vsh->m_module, "Vertex shader doesn't exist.");
		m_vsh = _vsh;
		bx::memCopy(
			  &m_predefined[0]
			, _vsh->m_predefined
			, _vsh->m_numPredefined * sizeof(PredefinedUniform)
			);
		m_numPredefined = _vsh->m_numPredefined;

		if (NULL != _fsh)
		{
			BX_ASSERT(VK_NULL_HANDLE != _fsh->m_module, "Fragment shader doesn't exist.");
			m_fsh = _fsh;
			bx::memCopy(
				  &m_predefined[m_numPredefined]
				, _fsh->m_predefined
				, _fsh->m_numPredefined * sizeof(PredefinedUniform)
				);
			m_numPredefined += _fsh->m_numPredefined;
		}

		m_numTextures = 0;
		m_msaaMask    = 0;

		for (uint8_t stage = 0; stage < BX_COUNTOF(m_bindInfo); ++stage)
		{
			m_bindInfo[stage] =
			{
				.uniformHandle  = BGFX_INVALID_HANDLE,
				.type           = BindType::Count,
				.binding        = 0,
				.samplerBinding = 0,
				.index          = UINT32_MAX,
			};

			const ShaderVK* shader = NULL;
			if (isValid(m_vsh->m_bindInfo[stage].uniformHandle) )
			{
				shader = _vsh;

				BX_ASSERT(false
					  || NULL == m_fsh
					  || !isValid(m_fsh->m_bindInfo[stage].uniformHandle)
					  || !(m_vsh->m_oldBindingModel || m_fsh->m_oldBindingModel)
					, "Shared vertex/fragment bindings require shader binary version >= 11."
					);
			}
			else if (NULL != m_fsh
				 &&  isValid(m_fsh->m_bindInfo[stage].uniformHandle) )
			{
				shader = _fsh;
			}

			if (NULL != shader)
			{
				m_bindInfo[stage] = shader->m_bindInfo[stage];
				uint32_t& index = m_bindInfo[stage].index;
				if (UINT32_MAX != index)
				{
					m_textures[m_numTextures] = shader->m_textures[index];
					m_msaaMask |= shader->m_textures[index].msaa ? UINT32_C(1) << stage : 0;
					index = m_numTextures;
					m_numTextures++;
				}
			}
		}

		m_descriptorSetLayout = VK_NULL_HANDLE;

		uint32_t numBindings = m_vsh->m_numBindings + (m_fsh ? m_fsh->m_numBindings : 0);

		bx::HashMurmur2A murmur;
		murmur.begin();
		murmur.add(m_vsh->m_bindings, sizeof(VkDescriptorSetLayoutBinding) * m_vsh->m_numBindings);

		if (NULL != m_fsh)
		{
			murmur.add(m_fsh->m_bindings, sizeof(VkDescriptorSetLayoutBinding) * m_fsh->m_numBindings);
		}

		const uint32_t descriptorSetLayoutHash = murmur.end();

		if (0 < numBindings)
		{
			m_descriptorSetLayout = s_renderVK->m_descriptorSetLayoutCache.find(descriptorSetLayoutHash);

			if (VK_NULL_HANDLE == m_descriptorSetLayout)
			{
				VkDescriptorSetLayoutBinding bindings[2 * BX_COUNTOF(ShaderVK::m_bindings)];

				bx::memCopy(
					  bindings
					, m_vsh->m_bindings
					, sizeof(VkDescriptorSetLayoutBinding) * m_vsh->m_numBindings
					);

				numBindings = m_vsh->m_numBindings;

				if (NULL != m_fsh)
				{
					for (uint16_t ii = 0; ii < m_fsh->m_numBindings; ++ii)
					{
						const VkDescriptorSetLayoutBinding& fsBinding = m_fsh->m_bindings[ii];
						uint16_t vsBindingIdx = UINT16_MAX;
						for (uint16_t jj = 0; jj < m_vsh->m_numBindings; jj++)
						{
							if (fsBinding.binding == bindings[jj].binding)
							{
								vsBindingIdx = jj;
								break;
							}
						}
						if (UINT16_MAX != vsBindingIdx)
						{
							BX_ASSERT(
								  bindings[vsBindingIdx].descriptorType == fsBinding.descriptorType
								, "Mismatching descriptor types. Shaders compiled with different versions of shaderc?"
								);
							bindings[vsBindingIdx].stageFlags |= fsBinding.stageFlags;
						}
						else
						{
							bindings[numBindings] = fsBinding;
							numBindings++;
						}
					}
				}

				VkDescriptorSetLayoutCreateInfo dslci;
				dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
				dslci.pNext = NULL;
				dslci.flags = 0;
				dslci.bindingCount = numBindings;
				dslci.pBindings = bindings;

				VK_CHECK(vkCreateDescriptorSetLayout(
					  s_renderVK->m_device
					, &dslci
					, s_renderVK->m_allocatorCb
					, &m_descriptorSetLayout
					) );

				s_renderVK->m_descriptorSetLayoutCache.add(descriptorSetLayoutHash, m_descriptorSetLayout);
			}
		}

		m_pipelineLayout = s_renderVK->m_pipelineLayoutCache.find(descriptorSetLayoutHash);

		if (VK_NULL_HANDLE == m_pipelineLayout)
		{
			VkPipelineLayoutCreateInfo plci;
			plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			plci.pNext = NULL;
			plci.flags = 0;
			plci.pushConstantRangeCount = 0;
			plci.pPushConstantRanges = NULL;
			plci.setLayoutCount = (m_descriptorSetLayout == VK_NULL_HANDLE ? 0 : 1);
			plci.pSetLayouts = &m_descriptorSetLayout;

			VK_CHECK(vkCreatePipelineLayout(
				  s_renderVK->m_device
				, &plci
				, s_renderVK->m_allocatorCb
				, &m_pipelineLayout
				) );

			s_renderVK->m_pipelineLayoutCache.add(descriptorSetLayoutHash, m_pipelineLayout);
		}
	}

	void ProgramVK::destroy()
	{
		m_pipelineLayout = VK_NULL_HANDLE;
		m_numPredefined = 0;
		m_vsh = NULL;
		m_fsh = NULL;
	}

	VkResult TimerQueryVK::init()
	{
		BGFX_PROFILER_SCOPE("TimerQueryVK::init", kColorFrame);

		m_result.reset();

		return create();
	}

	VkResult TimerQueryVK::create()
	{
		VkResult result = VK_SUCCESS;

		const VkDevice device = s_renderVK->m_device;
		const VkCommandBuffer commandBuffer = s_renderVK->m_commandBuffer;

		const uint32_t count = m_control.m_size * 2;

		VkQueryPoolCreateInfo qpci;
		qpci.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
		qpci.pNext = NULL;
		qpci.flags = 0;
		qpci.queryType = VK_QUERY_TYPE_TIMESTAMP;
		qpci.queryCount = count;
		qpci.pipelineStatistics = 0;

		result = vkCreateQueryPool(device, &qpci, s_renderVK->m_allocatorCb, &m_queryPool);

		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create timer query error: vkCreateQueryPool failed %d: %s.", result, getName(result) );
			return result;
		}

		vkCmdResetQueryPool(commandBuffer, m_queryPool, 0, count);

		const uint32_t size = count * sizeof(uint64_t);
		result = s_renderVK->createReadbackBuffer(size, &m_readback, &m_readbackMemory);

		if (VK_SUCCESS != result)
		{
			return result;
		}

		result = s_renderVK->mapMemory(m_readbackMemory, VK_WHOLE_SIZE, (void**)&m_queryResult);

		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create timer query error: vkMapMemory failed %d: %s.", result, getName(result) );
			return result;
		}

		m_frequency = uint64_t(1000000000.0 / double(s_renderVK->m_deviceProperties.limits.timestampPeriod) );

		m_control.reset();

		return result;
	}

	void TimerQueryVK::shutdown()
	{
		vkDestroy(m_queryPool);
		vkDestroy(m_readback);
		s_renderVK->unmapMemory(m_readbackMemory);
		s_renderVK->recycleMemory(m_readbackMemory);
	}

	void TimerQueryVK::resize(uint32_t _size)
	{
		if (_size == m_control.getSize() )
		{
			return;
		}

		s_renderVK->release(m_queryPool);
		s_renderVK->release(m_readback);
		s_renderVK->unmapMemory(m_readbackMemory);
		s_renderVK->recycleMemory(m_readbackMemory);

		bgfx::resize(m_control, _size);
		m_query.resize(m_control.getSize() );
		VK_CHECK(create() );

		m_result.resetPending();
	}

	uint32_t TimerQueryVK::begin(uint32_t _resultIdx, uint32_t _frameNum)
	{
		BGFX_PROFILER_SCOPE("TimerQueryVK::begin", kColorFrame);

		while (0 == m_control.reserve(1) )
		{
			m_control.consume(1);
		}

		Result& result = m_result[_resultIdx];
		++result.m_pending;

		const uint32_t idx = m_control.m_current;
		Query& query = m_query[idx];
		query.m_resultIdx = _resultIdx;
		query.m_ready     = false;
		query.m_frameNum  = _frameNum;

		const VkCommandBuffer commandBuffer = s_renderVK->m_commandBuffer;
		const uint32_t offset = idx * 2 + 0;

		vkCmdResetQueryPool(commandBuffer, m_queryPool, offset, 2);
		vkCmdWriteTimestamp(commandBuffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, m_queryPool, offset + 0);

		m_control.commit(1);

		return idx;
	}

	void TimerQueryVK::end(uint32_t _idx)
	{
		BGFX_PROFILER_SCOPE("TimerQueryVK::end", kColorFrame);

		Query& query = m_query[_idx];
		query.m_ready = true;
		query.m_completed = s_renderVK->m_cmd.m_submitted + s_renderVK->m_maxFrameLatency;

		const VkCommandBuffer commandBuffer = s_renderVK->m_commandBuffer;
		const uint32_t offset = _idx * 2 + 0;

		vkCmdWriteTimestamp(commandBuffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, m_queryPool, offset + 1);

		vkCmdCopyQueryPoolResults(
			  commandBuffer
			, m_queryPool
			, offset
			, 2
			, m_readback
			, offset * sizeof(uint64_t)
			, sizeof(uint64_t)
			, VK_QUERY_RESULT_WAIT_BIT | VK_QUERY_RESULT_64_BIT
			);

		setMemoryBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT);

		while (update() )
		{
		}
	}

	bool TimerQueryVK::update()
	{
		if (0 != m_control.getNumUsed() )
		{
			uint32_t idx = m_control.m_read;
			Query& query = m_query[idx];

			if (!query.m_ready)
			{
				return false;
			}

			if (query.m_completed > s_renderVK->m_cmd.m_submitted)
			{
				return false;
			}

			m_control.consume(1);

			Result& result = m_result[query.m_resultIdx];
			--result.m_pending;
			result.m_frameNum = query.m_frameNum;

			uint32_t offset = idx * 2;
			result.m_begin  = m_queryResult[offset+0];
			result.m_end    = m_queryResult[offset+1];

			return true;
		}

		return false;
	}

	VkResult OcclusionQueryVK::init()
	{
		BGFX_PROFILER_SCOPE("OcclusionQueryVK::init", kColorFrame);

		VkResult result = VK_SUCCESS;

		const VkDevice device = s_renderVK->m_device;
		const VkCommandBuffer commandBuffer = s_renderVK->m_commandBuffer;

		const uint32_t count = BX_COUNTOF(m_handle);

		VkQueryPoolCreateInfo qpci;
		qpci.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
		qpci.pNext = NULL;
		qpci.flags = 0;
		qpci.queryType = VK_QUERY_TYPE_OCCLUSION;
		qpci.queryCount = count;
		qpci.pipelineStatistics = 0;

		for (uint32_t ii = 0, num = s_renderVK->m_maxFrameLatency; ii < num; ++ii)
		{
			result = vkCreateQueryPool(device, &qpci, s_renderVK->m_allocatorCb, &m_queryPool[ii]);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create occlusion query error: vkCreateQueryPool failed %d: %s.", result, getName(result) );
				return result;
			}

			m_numQueryPools = ii + 1;

			vkCmdResetQueryPool(commandBuffer, m_queryPool[ii], 0, count);
		}

		m_control.reset();

		return result;
	}

	void OcclusionQueryVK::shutdown()
	{
		for (uint32_t ii = 0; ii < m_numQueryPools; ++ii)
		{
			s_renderVK->release(m_queryPool[ii]);
		}

		m_numQueryPools = 0;
	}

	void OcclusionQueryVK::begin(OcclusionQueryHandle _handle)
	{
		BGFX_PROFILER_SCOPE("OcclusionQueryVK::begin", kColorFrame);

		m_control.reserve(1);

		const VkCommandBuffer commandBuffer = s_renderVK->m_commandBuffer;
		const uint32_t frameInFlight = s_renderVK->m_cmd.m_currentFrameInFlight;

		const uint32_t idx = m_control.m_current;
		m_handle[idx]        = _handle;
		m_frameInFlight[idx] = uint8_t(frameInFlight);
		m_ready[idx]         = false;

		vkCmdBeginQuery(commandBuffer, m_queryPool[frameInFlight], _handle.idx, s_renderVK->m_deviceFeatures.occlusionQueryPrecise ? VK_QUERY_CONTROL_PRECISE_BIT : 0);
	}

	void OcclusionQueryVK::end()
	{
		BGFX_PROFILER_SCOPE("OcclusionQueryVK::end", kColorFrame);

		const VkCommandBuffer commandBuffer = s_renderVK->m_commandBuffer;

		const uint32_t idx = m_control.m_current;
		vkCmdEndQuery(commandBuffer, m_queryPool[m_frameInFlight[idx] ], m_handle[idx].idx);

		m_control.commit(1);
	}

	void OcclusionQueryVK::reset(uint32_t _frameInFlight, VkCommandBuffer _commandBuffer)
	{
		if (_frameInFlight >= m_numQueryPools)
		{
			return;
		}

		BGFX_PROFILER_SCOPE("OcclusionQueryVK::reset", kColorFrame);

		const VkDevice device = s_renderVK->m_device;
		const VkQueryPool queryPool = m_queryPool[_frameInFlight];
		const uint32_t size = m_control.m_size;

		for (uint32_t ii = 0, num = m_control.getNumUsed(); ii < num; ++ii)
		{
			const uint32_t idx = (m_control.m_read + ii) % size;

			if (!m_ready[idx]
			&&  _frameInFlight == m_frameInFlight[idx])
			{
				const OcclusionQueryHandle handle = m_handle[idx];

				uint32_t result = 0;

				if (isValid(handle) )
				{
					vkGetQueryPoolResults(device, queryPool, handle.idx, 1, sizeof(result), &result, sizeof(result), 0);
				}

				m_result[idx] = result;
				m_ready[idx]  = true;
			}
		}

		vkCmdResetQueryPool(_commandBuffer, queryPool, 0, BX_COUNTOF(m_handle) );
	}

	void OcclusionQueryVK::flush(Frame* _render)
	{
		BGFX_PROFILER_SCOPE("OcclusionQueryVK::flush", kColorFrame);

		while (0 != m_control.getNumUsed()
		&&     m_ready[m_control.m_read])
		{
			const uint32_t idx = m_control.m_read;
			const OcclusionQueryHandle handle = m_handle[idx];

			if (isValid(handle) )
			{
				_render->m_occlusion[handle.idx] = int32_t(m_result[idx]);
			}

			m_control.consume(1);
		}
	}

	void OcclusionQueryVK::invalidate(OcclusionQueryHandle _handle)
	{
		const uint32_t size = m_control.m_size;

		for (uint32_t ii = 0, num = m_control.getNumUsed(); ii < num; ++ii)
		{
			OcclusionQueryHandle& handle = m_handle[(m_control.m_read + ii) % size];
			if (handle.idx == _handle.idx)
			{
				handle.idx = bgfx::kInvalidHandle;
			}
		}
	}

	void ReadbackVK::create(VkImage _image, uint32_t _width, uint32_t _height, TextureFormat::Enum _format)
	{
		m_image  = _image;
		m_width  = _width;
		m_height = _height;
		m_format = _format;
	}

	void ReadbackVK::destroy()
	{
		m_image = VK_NULL_HANDLE;
	}

	uint32_t ReadbackVK::pitch(uint8_t _mip) const
	{
		const uint32_t mipWidth = bx::max(1, m_width >> _mip);
		const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(m_format) );
		const uint32_t numBlocksX = (mipWidth + blockInfo.blockWidth - 1) / blockInfo.blockWidth;
		return numBlocksX * blockInfo.blockSize;
	}

	static bool isDepthStencilAspect(VkImageAspectFlags _aspect, TextureFormat::Enum _format)
	{
		return true
			&& 0 != (_aspect & VK_IMAGE_ASPECT_DEPTH_BIT)
			&& 0 != (_aspect & VK_IMAGE_ASPECT_STENCIL_BIT)
			&& 0 != bimg::getBlockInfo(bimg::TextureFormat::Enum(_format) ).stencilBits
			;
	}

	uint32_t ReadbackVK::stagingSize(VkImageAspectFlags _aspect, uint8_t _mip) const
	{
		const uint32_t mipHeight = bx::max(1, m_height >> _mip);

		if (isDepthStencilAspect(_aspect, m_format) )
		{
			const uint32_t mipWidth = bx::max(1, m_width >> _mip);
			return mipWidth * mipHeight * (4 /* depth plane */ + 1 /* stencil plane */);
		}

		return mipHeight * pitch(_mip);
	}

	void ReadbackVK::copyImageToBuffer(VkCommandBuffer _commandBuffer, VkBuffer _buffer, VkImageLayout _layout, VkImageAspectFlags _aspect, uint16_t _layer, uint8_t _mip, uint16_t _slice) const
	{
		BGFX_PROFILER_SCOPE("ReadbackVK::copyImageToBuffer", kColorFrame);

		uint32_t mipWidth  = bx::max(1, m_width  >> _mip);
		uint32_t mipHeight = bx::max(1, m_height >> _mip);

		const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(m_format) );
		const uint32_t numBlocksX = (mipWidth  + blockInfo.blockWidth  - 1) / blockInfo.blockWidth;
		const uint32_t numBlocksY = (mipHeight + blockInfo.blockHeight - 1) / blockInfo.blockHeight;

		setImageMemoryBarrier(
			  _commandBuffer
			, m_image
			, _aspect
			, _layout
			, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
			, _mip
			, 1
			, _layer
			, 1
			);

		VkBufferImageCopy bic[2];
		bic[0].bufferOffset = 0;
		bic[0].bufferRowLength   = numBlocksX * blockInfo.blockWidth;
		bic[0].bufferImageHeight = numBlocksY * blockInfo.blockHeight;
		bic[0].imageSubresource.aspectMask     = _aspect;
		bic[0].imageSubresource.mipLevel       = _mip;
		bic[0].imageSubresource.baseArrayLayer = _layer;
		bic[0].imageSubresource.layerCount     = 1;
		bic[0].imageOffset = { 0, 0, int32_t(_slice) };
		bic[0].imageExtent = { mipWidth, mipHeight, 1 };

		uint32_t numRegions = 1;

		if (isDepthStencilAspect(_aspect, m_format) )
		{
			bic[0].imageSubresource.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;

			bx::memCopy(&bic[1], &bic[0], sizeof(bic[0]) );
			bic[1].bufferOffset = mipWidth * mipHeight * 4;
			bic[1].imageSubresource.aspectMask = VK_IMAGE_ASPECT_STENCIL_BIT;

			numRegions = 2;
		}
		else if (0 == blockInfo.stencilBits
		     &&  0 != (_aspect & VK_IMAGE_ASPECT_STENCIL_BIT) )
		{
			bic[0].imageSubresource.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
		}

		vkCmdCopyImageToBuffer(
			  _commandBuffer
			, m_image
			, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
			, _buffer
			, numRegions
			, bic
			);

		// Make changes to the buffer visible to the host
		setMemoryBarrier(
			_commandBuffer
			, VK_PIPELINE_STAGE_TRANSFER_BIT
			, VK_PIPELINE_STAGE_HOST_BIT
			);

		setImageMemoryBarrier(
			  _commandBuffer
			, m_image
			, _aspect
			, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
			, _layout
			, _mip
			, 1
			, _layer
			, 1
			);
	}

	struct ReadDepthVK
	{
		const uint8_t* m_depthPlane;
		const uint8_t* m_stencilPlane;
		uint8_t*       m_data;
		uint32_t       m_width;
		uint32_t       m_texelSize;
		uint32_t       m_dstPitch;
	};

	static void readDepthRows(uint32_t _begin, uint32_t _end, void* _userData)
	{
		const ReadDepthVK& read = *(const ReadDepthVK*)_userData;

		for (uint32_t yy = _begin; yy < _end; ++yy)
		{
			const uint8_t* depthRow   = read.m_depthPlane   + yy * read.m_width * 4;
			const uint8_t* stencilRow = read.m_stencilPlane + yy * read.m_width;
			uint8_t*       dstRow     = read.m_data         + yy * read.m_dstPitch;

			for (uint32_t xx = 0; xx < read.m_width; ++xx)
			{
				uint8_t* texel = dstRow + xx * read.m_texelSize;

				if (4 == read.m_texelSize)
				{
					uint32_t depth;
					bx::memCopy(&depth, depthRow + xx * 4, 4);

					texel[0] = uint8_t(depth      );
					texel[1] = uint8_t(depth >>  8);
					texel[2] = uint8_t(depth >> 16);
					texel[3] = stencilRow[xx];
				}
				else
				{
					bx::memCopy(texel, depthRow + xx * 4, 4);

					texel[4] = stencilRow[xx];
					texel[5] = 0;
					texel[6] = 0;
					texel[7] = 0;
				}
			}
		}
	}

	void ReadbackVK::readback(const DeviceMemoryAllocationVK& _memory, void* _data, VkImageAspectFlags _aspect, uint8_t _mip) const
	{
		BGFX_PROFILER_SCOPE("ReadbackVK::readback", kColorResource);

		if (m_image == VK_NULL_HANDLE)
		{
			return;
		}

		const uint32_t mipHeight = bx::max(1, m_height >> _mip);
		const uint32_t rowPitch = pitch(_mip);

		const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(m_format) );
		const uint32_t numRows = (mipHeight + blockInfo.blockHeight - 1) / blockInfo.blockHeight;

		const uint8_t* src;
		VK_CHECK(s_renderVK->mapMemory(_memory, VK_WHOLE_SIZE, (void**)&src) );

		if (isDepthStencilAspect(_aspect, m_format) )
		{
			const uint32_t mipWidth = bx::max(1, m_width >> _mip);

			ReadDepthVK read =
			{
				.m_depthPlane   = src,
				.m_stencilPlane = src + mipWidth * mipHeight * 4,
				.m_data         = (uint8_t*)_data,
				.m_width        = mipWidth,
				.m_texelSize    = blockInfo.blockSize,
				.m_dstPitch     = rowPitch,
			};

			parallelFor(mipHeight, 64, readDepthRows, &read);
		}
		else
		{
			bx::gather(_data, src, rowPitch, rowPitch, numRows);
		}

		s_renderVK->unmapMemory(_memory);
	}

	VkResult TextureVK::create(VkCommandBuffer _commandBuffer, uint32_t _width, uint32_t _height, uint64_t _flags, VkFormat _format)
	{
		BGFX_PROFILER_SCOPE("TextureVK::create", kColorResource);

		BX_ASSERT(0 != (_flags & BGFX_TEXTURE_RT_MASK), "");
		_flags |= BGFX_TEXTURE_RT_WRITE_ONLY;

		m_flags     = _flags;
		m_width     = _width;
		m_height    = _height;
		m_depth     = 1;
		m_numLayers = 1;
		m_requestedFormat = uint8_t(bimg::TextureFormat::Count);
		m_textureFormat   = uint8_t(bimg::TextureFormat::Count);
		m_format = _format;
		m_components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY };
		m_aspectFlags = getAspectMask(m_format);
		m_sampler = s_msaa[bx::satSub<uint32_t>(uint32_t( (m_flags & BGFX_TEXTURE_RT_MSAA_MASK) >> BGFX_TEXTURE_RT_MSAA_SHIFT ), 1u)];
		m_type = VK_IMAGE_VIEW_TYPE_2D;
		m_numMips = 1;
		m_numSides = 1;

		VkResult result = createImages(_commandBuffer, MemoryType::SwapChain);

		if (VK_SUCCESS == result)
		{
			const VkImageLayout layout = 0 != (m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) )
				? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
				: VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
				;
			setState(_commandBuffer, layout);
		}

		return result;
	}

	VkResult TextureVK::createImages(VkCommandBuffer _commandBuffer, MemoryType::Enum _memoryType, uint64_t _external)
	{
		BGFX_PROFILER_SCOPE("TextureVK::createImages", kColorResource);

		VkResult result = VK_SUCCESS;

		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;
		const VkDevice device = s_renderVK->m_device;

		if (m_sampler.Count > 1)
		{
			BX_ASSERT(VK_IMAGE_VIEW_TYPE_3D != m_type, "Can't create multisample 3D image.");
		}

		const VkImageCreateFlags cubeFlag = false
			|| VK_IMAGE_VIEW_TYPE_CUBE       == m_type
			|| VK_IMAGE_VIEW_TYPE_CUBE_ARRAY == m_type
			? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT
			: 0
			;

		VkImageCreateInfo ici;
		ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		ici.pNext = NULL;
		ici.flags = 0
			| (1 == m_sampler.Count
				? cubeFlag
				: 0
				)
			| (VK_IMAGE_VIEW_TYPE_3D == m_type
				? VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT_KHR
				: 0
				)
			| (0 != (m_flags & BGFX_TEXTURE_SRGB_MUTABLE)
				? VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT
				: 0
				)
			;
		ici.pQueueFamilyIndices   = NULL;
		ici.queueFamilyIndexCount = 0;
		ici.initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED;
		ici.sharingMode           = VK_SHARING_MODE_EXCLUSIVE;
		ici.usage                 = 0
			| VK_IMAGE_USAGE_TRANSFER_SRC_BIT
			| VK_IMAGE_USAGE_TRANSFER_DST_BIT
			| VK_IMAGE_USAGE_SAMPLED_BIT
			| (m_flags & BGFX_TEXTURE_RT_MASK
				? (m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
					? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT
					: VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
					)
				: 0
				)
			| (m_flags & (BGFX_TEXTURE_COMPUTE_WRITE | BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST) ? VK_IMAGE_USAGE_STORAGE_BIT : 0)
			;
		ici.format        = m_format;
		ici.samples       = m_sampler.Sample;
		ici.mipLevels     = m_numMips;
		ici.arrayLayers   = m_numSides;
		ici.extent.width  = m_width;
		ici.extent.height = m_height;
		ici.extent.depth  = m_depth;
		ici.imageType     = VK_IMAGE_VIEW_TYPE_3D == m_type
			? VK_IMAGE_TYPE_3D
			: VK_IMAGE_TYPE_2D
			;
		ici.tiling        = VK_IMAGE_TILING_OPTIMAL;

		const bool needResolve = true
			&& 1  < m_sampler.Count
			&& (false
				|| (0 != (ici.usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) && 0 == (m_flags & BGFX_TEXTURE_MSAA_SAMPLE) )
				||  0 != (ici.usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
				)
			&& 0 == (m_flags & BGFX_TEXTURE_RT_WRITE_ONLY)
			;

		ici.mipLevels = needResolve
			? 1
			: ici.mipLevels
			;

		const VkImageUsageFlags usage = ici.usage;
		const bimg::TextureFormat::Enum requestedFormat = bimg::TextureFormat::Enum(m_requestedFormat);
		const bx::EncodingType::Enum encoding = requestedFormat < bimg::TextureFormat::Count
			? bx::EncodingType::Enum(bimg::getBlockInfo(requestedFormat).encoding)
			: bx::EncodingType::Unorm
			;

		const bool transient = true
			&& 0 != (m_flags & BGFX_TEXTURE_RT_TRANSIENT)
			&& 0 == (m_flags & BGFX_TEXTURE_MSAA_SAMPLE)
			&& 0 == _external
			&& 1  < m_sampler.Count
			&& 0 != (usage & (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) )
			&& (!needResolve
			|| (0 != (usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
			&&  bx::EncodingType::Int  != encoding
			&&  bx::EncodingType::Uint != encoding)
			|| (0 != (usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
			&&  0 != (m_aspectFlags & VK_IMAGE_ASPECT_DEPTH_BIT)
			&&  s_renderVK->m_depthResolveSupported) )
			;

		if (transient)
		{
			ici.usage = 0
				| (usage & (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) )
				| VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT
				;
		}
		else
		{
			m_flags &= ~BGFX_TEXTURE_RT_TRANSIENT;
		}

		const bool aliased = true
			&& 0 != (m_flags & BGFX_TEXTURE_INTERNAL_TRANSIENT)
			&& s_renderVK->m_transientAliasing
			&& !transient
			&& 0 == _external
			;

		BX_ASSERT(1 == m_sampler.Count || ici.mipLevels <= 1
			, "Can't create multisample image with mip chain."
			);

		if (0 != _external)
		{
			static_assert(sizeof(m_textureImage) == sizeof(_external), "Size must match!");
			bx::memCopy(&m_textureImage, &_external, sizeof(VkImage) );
			m_textureDeviceMem = {};
			m_flags |= BGFX_SAMPLER_INTERNAL_SHARED;

			s_renderVK->m_cmd.addExternal({ s_renderVK->m_textures.indexOf(*this) });
		}
		else
		{
			result = vkCreateImage(device, &ici, allocatorCb, &m_textureImage);
			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create texture image error: vkCreateImage failed %d: %s.", result, getName(result) );
				m_textureImage = VK_NULL_HANDLE;
				return result;
			}

			VkMemoryRequirements imageMemReq;
			vkGetImageMemoryRequirements(device, m_textureImage, &imageMemReq);

			if (aliased)
			{
				transientInit(ici, imageMemReq);
			}
			else
			{
				result = transient
					? s_renderVK->allocateMemory(&imageMemReq, VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT, &m_textureDeviceMem, false, _memoryType)
					: VK_ERROR_UNKNOWN
					;

				if (VK_SUCCESS != result)
				{
					result = s_renderVK->allocateDeviceLocalMemory(&imageMemReq, MemoryKindVK::Image, _memoryType, &m_textureDeviceMem);
				}

				if (VK_SUCCESS != result)
				{
					BX_TRACE("Create texture image error: allocateMemory failed %d: %s.", result, getName(result) );
					return result;
				}

				result = vkBindImageMemory(device, m_textureImage, m_textureDeviceMem.mem, m_textureDeviceMem.offset);
				if (VK_SUCCESS != result)
				{
					BX_TRACE("Create texture image error: vkBindImageMemory failed %d: %s.", result, getName(result) );
					return result;
				}
			}
		}

		m_sampledLayout = m_flags & (BGFX_TEXTURE_COMPUTE_WRITE | BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST)
			? VK_IMAGE_LAYOUT_GENERAL
			: VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
			;

		if (needResolve)
		{
			VkImageCreateInfo ici_resolve = ici;
			ici_resolve.usage     = usage;
			ici_resolve.samples   = s_msaa[0].Sample;
			ici_resolve.mipLevels = m_numMips;
			ici_resolve.flags    |= cubeFlag;

			result = vkCreateImage(device, &ici_resolve, allocatorCb, &m_singleMsaaImage);
			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create texture image error: vkCreateImage failed %d: %s.", result, getName(result) );
				m_singleMsaaImage = VK_NULL_HANDLE;
				return result;
			}

			VkMemoryRequirements imageMemReq_resolve;
			vkGetImageMemoryRequirements(device, m_singleMsaaImage, &imageMemReq_resolve);

			if (aliased)
			{
				transientInitResolve(ici_resolve, imageMemReq_resolve);
				return result;
			}

			result = s_renderVK->allocateDeviceLocalMemory(&imageMemReq_resolve, MemoryKindVK::Image, _memoryType, &m_singleMsaaDeviceMem);
			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create texture image error: allocateMemory failed %d: %s.", result, getName(result) );
				return result;
			}

			result = vkBindImageMemory(device, m_singleMsaaImage, m_singleMsaaDeviceMem.mem, m_singleMsaaDeviceMem.offset);
			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create texture image error: vkBindImageMemory failed %d: %s.", result, getName(result) );
				return result;
			}

			setState(_commandBuffer, m_sampledLayout, true);
		}

		return result;
	}

	void* TextureVK::create(VkCommandBuffer _commandBuffer, const Memory* _mem, uint64_t _flags, uint8_t _skip, uint64_t _external)
	{
		BGFX_PROFILER_SCOPE("TextureVK::create", kColorResource);

		bimg::ImageContainer imageContainer;

		if (bimg::imageParse(imageContainer, _mem->data, _mem->size) )
		{
			const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(imageContainer.m_format);
			const uint8_t startLod = bx::min<uint8_t>(_skip, imageContainer.m_numMips - 1);

			bimg::TextureInfo ti;
			bimg::imageGetSize(
				  &ti
				, uint16_t(imageContainer.m_width  >> startLod)
				, uint16_t(imageContainer.m_height >> startLod)
				, uint16_t(imageContainer.m_depth  >> startLod)
				, imageContainer.m_cubeMap
				, 1 < imageContainer.m_numMips
				, imageContainer.m_numLayers
				, imageContainer.m_format
				);

			ti.numMips = bx::min<uint8_t>(imageContainer.m_numMips - startLod, ti.numMips);

			m_flags     = _flags;
			m_width     = ti.width;
			m_height    = ti.height;
			m_depth     = ti.depth;
			m_numLayers = ti.numLayers;
			m_requestedFormat = uint8_t(imageContainer.m_format);
			m_textureFormat   = uint8_t(getViableTextureFormat(imageContainer) );
			m_format = bimg::isDepth(bimg::TextureFormat::Enum(m_textureFormat) )
				? s_textureFormat[m_textureFormat].m_fmtDsv
				: (m_flags & BGFX_TEXTURE_SRGB) ? s_textureFormat[m_textureFormat].m_fmtSrgb : s_textureFormat[m_textureFormat].m_fmt
				;
			m_components = s_textureFormat[m_textureFormat].m_mapping;

			if (TextureFormat::BGRA8 == m_textureFormat
			&&  0 != (m_flags & BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST) )
			{
				m_format = VK_FORMAT_R8G8B8A8_UNORM;
			}

			const bool convert = m_textureFormat != m_requestedFormat;
			const uint8_t bpp = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(m_textureFormat) );

			m_aspectFlags = getAspectMask(m_format);

			const uint8_t numSamples = getTextureMsaaSamples(TextureFormat::Enum(m_textureFormat), m_flags);
			m_sampler = { numSamples, VkSampleCountFlagBits(numSamples) };

			if (imageContainer.m_cubeMap)
			{
				m_type = imageContainer.m_numLayers > 1
					? VK_IMAGE_VIEW_TYPE_CUBE_ARRAY
					: VK_IMAGE_VIEW_TYPE_CUBE
					;
			}
			else if (isVolume(imageContainer) )
			{
				m_type = VK_IMAGE_VIEW_TYPE_3D;
			}
			else if (imageContainer.m_numLayers > 1)
			{
				m_type = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
			}
			else
			{
				m_type = VK_IMAGE_VIEW_TYPE_2D;
			}

			m_numMips = ti.numMips;
			m_numSides = ti.numLayers * (imageContainer.m_cubeMap ? 6 : 1);
			const uint16_t numSides = ti.numLayers * (imageContainer.m_cubeMap ? 6 : 1);
			const uint32_t numSrd = numSides * ti.numMips;

			uint32_t kk = 0;

			const bool compressed = bimg::isCompressed(bimg::TextureFormat::Enum(m_textureFormat) );
			const bool isVideoDecodeDst = 0 != (m_flags & BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST);
			const bool swizzle = TextureFormat::BGRA8 == m_textureFormat && 0 != (m_flags & (BGFX_TEXTURE_COMPUTE_WRITE | BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST) );

			const bool writeOnly      = 0 != (m_flags & BGFX_TEXTURE_RT_WRITE_ONLY);
			const bool computeWrite   = 0 != (m_flags & BGFX_TEXTURE_COMPUTE_WRITE);
			const bool renderTarget   = 0 != (m_flags & BGFX_TEXTURE_RT_MASK);
			const bool blit           = 0 != (m_flags & BGFX_TEXTURE_BLIT_DST);
			const bool externalShared = 0 != (m_flags & BGFX_TEXTURE_EXTERNAL_SHARED);

			BX_UNUSED(swizzle, writeOnly, computeWrite, renderTarget, blit, externalShared);

			BX_TRACE(
				  "Texture %3d: %s (requested: %s), %dx%dx%d%s RT[%c], BO[%c], CW[%c]%s."
				, s_renderVK->m_textures.indexOf(*this)
				, getName( (TextureFormat::Enum)m_textureFormat)
				, getName( (TextureFormat::Enum)m_requestedFormat)
				, ti.width
				, ti.height
				, ti.depth
				, imageContainer.m_cubeMap ? "x6" : ""
				, renderTarget ? 'x' : ' '
				, writeOnly ? 'x' : ' '
				, computeWrite ? 'x' : ' '
				, swizzle ? " (swizzle BGRA8 -> RGBA8)" : ""
				);

			VK_CHECK(createImages(_commandBuffer, 0 != (m_flags & BGFX_TEXTURE_RT_MASK) ? MemoryType::RenderTarget : MemoryType::Texture, _external) );

			if (isVideoDecodeDst)
			{
				BX_ASSERT(imageContainer.m_size >= sizeof(VideoDecoderInit)
					, "VIDEO_DECODE_DST texture: Memory too small for VideoDecoderInit (got %d, want %zu)."
					, imageContainer.m_size
					, sizeof(VideoDecoderInit)
					);
				const VideoDecoderInit* init = (const VideoDecoderInit*)imageContainer.m_data;
				BX_ASSERT(kVideoDecoderInitMagic == init->magic
					, "VIDEO_DECODE_DST texture: bad VideoDecoderInit magic (0x%08x)."
					, init->magic
					);
				m_videoDecoder = videoDecoderCreate(*init, s_renderVK, uint16_t(ti.width), uint16_t(ti.height) );
				if (NULL == m_videoDecoder)
				{
					BX_TRACE("Failed to initialize Vulkan hardware video decoder for texture.");
				}
				m_readback.create(m_textureImage, m_width, m_height, TextureFormat::Enum(m_textureFormat) );
				return m_directAccessPtr;
			}

			// decode images
			struct ImageInfo
			{
				uint8_t* data;
				uint32_t width;
				uint32_t height;
				uint32_t depth;
				uint32_t pitch;
				uint32_t slice;
				uint32_t size;
				uint32_t mipLevel;
				uint32_t layer;
			};

			ImageInfo* imageInfos = (ImageInfo*)bx::allocPtr(g_allocatorBlk, sizeof(ImageInfo) * numSrd);
			bx::memSet(imageInfos, 0, sizeof(ImageInfo) * numSrd);
			uint32_t alignment = 1; // tightly aligned buffer

			for (uint16_t side = 0; side < numSides; ++side)
			{
				for (uint8_t lod = 0; lod < ti.numMips; ++lod)
				{
					bimg::ImageMip mip;

					if (bimg::imageGetRawData(imageContainer, side, lod + startLod, _mem->data, _mem->size, mip) )
					{
						if (convert)
						{
							const uint32_t width  = bx::max<uint32_t>(1, m_width  >> lod);
							const uint32_t height = bx::max<uint32_t>(1, m_height >> lod);
							const uint32_t pitch  = bx::strideAlign(width * bpp / 8, alignment);
							const uint32_t slice  = bx::strideAlign(height * pitch, alignment);
							const uint32_t size   = slice * mip.m_depth;

							uint8_t* temp = (uint8_t*)bx::allocPtr(g_allocatorBlk, size);
							imageDecodeToBgra8(
								  temp
								, mip.m_data
								, width
								, height
								, mip.m_depth
								, pitch
								, slice
								, mip.m_format
								);

							imageInfos[kk].data     = temp;
							imageInfos[kk].width    = width;
							imageInfos[kk].height   = height;
							imageInfos[kk].depth    = mip.m_depth;
							imageInfos[kk].pitch    = pitch;
							imageInfos[kk].slice    = slice;
							imageInfos[kk].size     = size;
							imageInfos[kk].mipLevel = lod;
							imageInfos[kk].layer    = side;
						}
						else if (compressed)
						{
							const uint32_t numBlocksX = (mip.m_width  + blockInfo.blockWidth  - 1) / blockInfo.blockWidth;
							const uint32_t numBlocksY = (mip.m_height + blockInfo.blockHeight - 1) / blockInfo.blockHeight;
							const uint32_t pitch = bx::strideAlign(numBlocksX * mip.m_blockSize, alignment);
							const uint32_t slice = bx::strideAlign(numBlocksY * pitch, alignment);
							const uint32_t size  = slice * mip.m_depth;

							uint8_t* temp = (uint8_t*)bx::allocPtr(g_allocatorBlk, size);
							bimg::imageCopy(
								  temp
								, numBlocksY
								, numBlocksX * mip.m_blockSize
								, mip.m_depth
								, mip.m_data
								, pitch
								);

							imageInfos[kk].data     = temp;
							imageInfos[kk].width    = mip.m_width;
							imageInfos[kk].height   = mip.m_height;
							imageInfos[kk].depth    = mip.m_depth;
							imageInfos[kk].pitch    = pitch;
							imageInfos[kk].slice    = slice;
							imageInfos[kk].size     = size;
							imageInfos[kk].mipLevel = lod;
							imageInfos[kk].layer    = side;
						}
						else
						{
							const uint32_t pitch = bx::strideAlign(mip.m_width * mip.m_bpp / 8, alignment);
							const uint32_t slice = bx::strideAlign(mip.m_height * pitch, alignment);
							const uint32_t size  = slice * mip.m_depth;

							uint8_t* temp = (uint8_t*)bx::allocPtr(g_allocatorBlk, size);
							bimg::imageCopy(
								  temp
								, mip.m_height
								, mip.m_width * mip.m_bpp / 8
								, mip.m_depth
								, mip.m_data
								, pitch
								);

							imageInfos[kk].data     = temp;
							imageInfos[kk].width    = mip.m_width;
							imageInfos[kk].height   = mip.m_height;
							imageInfos[kk].depth    = mip.m_depth;
							imageInfos[kk].pitch    = pitch;
							imageInfos[kk].slice    = slice;
							imageInfos[kk].size     = size;
							imageInfos[kk].mipLevel = lod;
							imageInfos[kk].layer    = side;
						}
					}
					++kk;
				}
			}

			uint32_t totalMemSize = 0;
			VkBufferImageCopy* bufferCopyInfo = (VkBufferImageCopy*)bx::allocPtr(g_allocatorBlk, sizeof(VkBufferImageCopy) * numSrd);

			for (uint32_t ii = 0; ii < numSrd; ++ii)
			{
				const uint32_t idealWidth  = bx::max<uint32_t>(1, m_width  >> imageInfos[ii].mipLevel);
				const uint32_t idealHeight = bx::max<uint32_t>(1, m_height >> imageInfos[ii].mipLevel);
				bufferCopyInfo[ii].bufferOffset      = totalMemSize;
				bufferCopyInfo[ii].bufferRowLength   = 0; // assume that image data are tightly aligned
				bufferCopyInfo[ii].bufferImageHeight = 0; // assume that image data are tightly aligned
				bufferCopyInfo[ii].imageSubresource.aspectMask     = m_aspectFlags;
				bufferCopyInfo[ii].imageSubresource.mipLevel       = imageInfos[ii].mipLevel;
				bufferCopyInfo[ii].imageSubresource.baseArrayLayer = imageInfos[ii].layer;
				bufferCopyInfo[ii].imageSubresource.layerCount     = 1;
				bufferCopyInfo[ii].imageOffset = { 0, 0, 0 };
				bufferCopyInfo[ii].imageExtent = { idealWidth, idealHeight, imageInfos[ii].depth };
				totalMemSize += imageInfos[ii].size;
			}

			if (totalMemSize > 0)
			{
				const bimg::ImageBlockInfo &dstBlockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(m_textureFormat) );

				StagingBufferVK stagingBuffer = s_renderVK->allocFromScratchStagingBuffer(totalMemSize, dstBlockInfo.blockSize);

				uint8_t* mappedMemory;

				if (!stagingBuffer.m_isFromScratch)
				{
					VK_CHECK(s_renderVK->mapMemory(stagingBuffer.m_deviceMem, totalMemSize, (void**)&mappedMemory) );
				}
				else
				{
					mappedMemory = stagingBuffer.m_data;
				}

				// copy image to staging buffer
				for (uint32_t ii = 0; ii < numSrd; ++ii)
				{
					bx::memCopy(mappedMemory, imageInfos[ii].data, imageInfos[ii].size);
					mappedMemory += imageInfos[ii].size;
					bufferCopyInfo[ii].bufferOffset += stagingBuffer.m_offset;
					BX_ASSERT(
						  (bx::narrowCast<uint32_t>(bufferCopyInfo[ii].bufferOffset) % dstBlockInfo.blockSize) == 0
						, "Alignment for subimage %u is not aligned correctly (%u)."
						, ii, bufferCopyInfo[ii].bufferOffset, dstBlockInfo.blockSize
						);
				}

				if (!stagingBuffer.m_isFromScratch)
				{
					s_renderVK->unmapMemory(stagingBuffer.m_deviceMem);
				}

				copyBufferToTexture(_commandBuffer, stagingBuffer.m_buffer, numSrd, bufferCopyInfo);

				if (!stagingBuffer.m_isFromScratch)
				{
					s_renderVK->release(stagingBuffer.m_buffer);
					s_renderVK->recycleMemory(stagingBuffer.m_deviceMem);
				}
			}
			else if (0 == _external
			&&       NULL == m_transient)
			{
				setState(_commandBuffer, m_sampledLayout);
			}

			bx::freePtr(bufferCopyInfo);

			for (uint32_t ii = 0; ii < numSrd; ++ii)
			{
				bx::freePtr(imageInfos[ii].data);
			}

			bx::freePtr(imageInfos);

			m_readback.create(m_textureImage, m_width, m_height, TextureFormat::Enum(m_textureFormat) );
		}

		return m_directAccessPtr;
	}

	void TextureVK::destroy()
	{
		BGFX_PROFILER_SCOPE("TextureVK::destroy", kColorResource);

		videoDecoderDestroy(m_videoDecoder);
		m_videoDecoder = NULL;

		m_readback.destroy();

		const bool external       = 0 != (m_flags & BGFX_SAMPLER_INTERNAL_SHARED);
//		const bool externalShared = 0 != (m_flags & BGFX_TEXTURE_EXTERNAL_SHARED);

		if (external)
		{
			s_renderVK->m_cmd.removeExternal({ s_renderVK->m_textures.indexOf(*this) });
		}
		else
		{
			if (VK_NULL_HANDLE != m_textureImage)
			{
				s_renderVK->release(m_textureImage);
				s_renderVK->recycleMemory(m_textureDeviceMem);
			}
		}

		if (VK_NULL_HANDLE != m_singleMsaaImage)
		{
			s_renderVK->release(m_singleMsaaImage);
			s_renderVK->recycleMemory(m_singleMsaaDeviceMem);
		}

		m_textureDeviceMem    = {};
		m_singleMsaaDeviceMem = {};

		m_aspectFlags = VK_IMAGE_ASPECT_NONE;
		m_currentImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		m_currentSingleMsaaImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		if (NULL != m_transient)
		{
			s_renderVK->m_transientPlaced.set(s_renderVK->m_textures.indexOf(*this), false);
			bx::deletePtr(m_transient);
			m_transient = NULL;
		}
	}

	void TextureVK::transientInit(const VkImageCreateInfo& _ici, const VkMemoryRequirements& _requirements)
	{
		m_transient = BX_NEW_PTR(g_allocatorBlk, TransientTextureVK);

		TransientTextureVK& tt = *m_transient;
		tt.ici            = _ici;
		tt.resolveIci     = _ici;
		tt.size           = _requirements.size;
		tt.alignment      = _requirements.alignment;
		tt.resolveOffset  = 0;
		tt.offset         = UINT64_MAX;
		tt.memoryTypeBits = _requirements.memoryTypeBits;
		tt.heapGeneration = 0;
		tt.activeFrame    = UINT32_MAX;
		tt.last           = 0;
		tt.hasResolve     = false;
		tt.bound          = false;
		tt.name[0]        = '\0';
	}

	void TextureVK::transientInitResolve(const VkImageCreateInfo& _ici, const VkMemoryRequirements& _requirements)
	{
		TransientTextureVK& tt = *m_transient;
		tt.resolveIci      = _ici;
		tt.resolveOffset   = bx::alignUp(tt.size, size_t(_requirements.alignment) );
		tt.size            = tt.resolveOffset + _requirements.size;
		tt.alignment       = bx::max<uint64_t>(tt.alignment, _requirements.alignment);
		tt.memoryTypeBits &= _requirements.memoryTypeBits;
		tt.hasResolve      = true;
	}

	void TextureVK::transientBind(VkDeviceMemory _memory, uint64_t _offset, uint32_t _heapGeneration)
	{
		TransientTextureVK& tt = *m_transient;

		if (tt.bound)
		{
			transientUnbind();
		}

		const VkDevice device = s_renderVK->m_device;

		VK_CHECK(vkBindImageMemory(device, m_textureImage, _memory, _offset) );

		if (tt.hasResolve)
		{
			VK_CHECK(vkBindImageMemory(device, m_singleMsaaImage, _memory, _offset + tt.resolveOffset) );
		}

		m_currentImageLayout           = VK_IMAGE_LAYOUT_UNDEFINED;
		m_currentSingleMsaaImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		m_readback.create(m_textureImage, m_width, m_height, TextureFormat::Enum(m_textureFormat) );

		tt.offset         = _offset;
		tt.heapGeneration = _heapGeneration;
		tt.bound          = true;
	}

	void TextureVK::transientUnbind()
	{
		TransientTextureVK& tt = *m_transient;

		if (!tt.bound)
		{
			return;
		}

		const VkDevice device = s_renderVK->m_device;
		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;

		s_renderVK->m_imageViewCache.invalidateWithParent(s_renderVK->m_textures.indexOf(*this) );

		s_renderVK->release(m_textureImage);
		VK_CHECK(vkCreateImage(device, &tt.ici, allocatorCb, &m_textureImage) );

		if (tt.hasResolve)
		{
			s_renderVK->release(m_singleMsaaImage);
			VK_CHECK(vkCreateImage(device, &tt.resolveIci, allocatorCb, &m_singleMsaaImage) );
		}

		m_currentImageLayout           = VK_IMAGE_LAYOUT_UNDEFINED;
		m_currentSingleMsaaImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		m_readback.create(m_textureImage, m_width, m_height, TextureFormat::Enum(m_textureFormat) );

		if ('\0' != tt.name[0])
		{
			setDebugObjectName(device, m_textureImage, "%s", tt.name);

			if (tt.hasResolve)
			{
				setDebugObjectName(device, m_singleMsaaImage, "%s", tt.name);
			}
		}

		tt.offset = UINT64_MAX;
		tt.bound  = false;
	}

	void TextureVK::transientFallback()
	{
		transientUnbind();

		const VkDevice device = s_renderVK->m_device;
		const MemoryType::Enum memoryType = 0 != (m_flags & BGFX_TEXTURE_RT_MASK)
			? MemoryType::RenderTarget
			: MemoryType::Texture
			;

		VkMemoryRequirements requirements;
		vkGetImageMemoryRequirements(device, m_textureImage, &requirements);
		VK_CHECK(s_renderVK->allocateDeviceLocalMemory(&requirements, MemoryKindVK::Image, memoryType, &m_textureDeviceMem) );
		VK_CHECK(vkBindImageMemory(device, m_textureImage, m_textureDeviceMem.mem, m_textureDeviceMem.offset) );

		if (m_transient->hasResolve)
		{
			vkGetImageMemoryRequirements(device, m_singleMsaaImage, &requirements);
			VK_CHECK(s_renderVK->allocateDeviceLocalMemory(&requirements, MemoryKindVK::Image, memoryType, &m_singleMsaaDeviceMem) );
			VK_CHECK(vkBindImageMemory(device, m_singleMsaaImage, m_singleMsaaDeviceMem.mem, m_singleMsaaDeviceMem.offset) );
		}

		bx::deletePtr(m_transient);
		m_transient = NULL;
	}

	void TextureVK::update(VkCommandBuffer _commandBuffer, uint8_t _side, uint8_t _mip, const Rect& _rect, uint16_t _z, uint16_t _depth, uint16_t _pitch, const Memory* _mem)
	{
		BGFX_PROFILER_SCOPE("TextureVK::update", kColorResource);

		if (0 != (m_flags & BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST) )
		{
			BX_ASSERT(_mem->size >= sizeof(VideoDecoderFrame)
				, "VIDEO_DECODE_DST update: Memory too small for VideoDecoderFrame (got %d, want %zu)."
				, _mem->size
				, sizeof(VideoDecoderFrame)
				);
			const VideoDecoderFrame* frame = (const VideoDecoderFrame*)_mem->data;
			BX_ASSERT(kVideoDecoderFrameMagic == frame->magic
				, "VIDEO_DECODE_DST update: bad VideoDecoderFrame magic (0x%08x)."
				, frame->magic
				);
			if (NULL != m_videoDecoder)
			{
				videoDecoderDecode(m_videoDecoder, *frame, *this);
			}
			return;
		}

		const uint32_t bpp = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(m_textureFormat) );
		const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(m_textureFormat) );
		const bool compressed = bimg::isCompressed(bimg::TextureFormat::Enum(m_textureFormat) );
		const bool convert    = m_textureFormat != m_requestedFormat;

		uint32_t rectPitch  = _rect.m_width * bpp / 8;
		uint32_t slicePitch = rectPitch * _rect.m_height;
		uint32_t numRows    = _rect.m_height;
		uint32_t align      = blockInfo.blockSize;
		if (compressed)
		{
			const uint32_t numBlocksX = (_rect.m_width  + blockInfo.blockWidth  - 1) / blockInfo.blockWidth;
			const uint32_t numBlocksY = (_rect.m_height + blockInfo.blockHeight - 1) / blockInfo.blockHeight;
			rectPitch  = numBlocksX * blockInfo.blockSize;
			slicePitch = numBlocksY * rectPitch;
			numRows    = numBlocksY;
		}

		const bool repackPitch = true
			&& !convert
			&& UINT16_MAX != _pitch
			&& _pitch != rectPitch
			;

		const uint32_t srcPitch = (UINT16_MAX == _pitch || repackPitch) ? rectPitch : _pitch;
		const uint32_t size = convert || UINT16_MAX == _pitch || repackPitch
			? slicePitch * _depth
			: numRows * srcPitch * _depth
			;

		// bufferRowLength is expressed in texels and, for block-compressed
		// formats, must be a multiple of the block width.
		uint32_t bufferRowLength = 0;
		if (!convert
		&&  UINT16_MAX != _pitch
		&&  !repackPitch)
		{
			bufferRowLength = compressed
				? (srcPitch / blockInfo.blockSize) * blockInfo.blockWidth
				: srcPitch * 8 / bpp
				;
		}

		VkBufferImageCopy region =
		{
			.bufferOffset      = 0,
			.bufferRowLength   = bufferRowLength,
			.bufferImageHeight = 0,
			.imageSubresource =
			{
				.aspectMask     = m_aspectFlags,
				.mipLevel       = _mip,
				.baseArrayLayer = 0,
				.layerCount     = 1,
			},
			.imageOffset =
			{
				.x = _rect.m_x,
				.y = _rect.m_y,
				.z = 0,
			},
			.imageExtent =
			{
				.width  = bx::min<uint32_t>(_rect.m_width,  bx::max(1u, m_width  >> _mip) - _rect.m_x),
				.height = bx::min<uint32_t>(_rect.m_height, bx::max(1u, m_height >> _mip) - _rect.m_y),
				.depth  = _depth
			},
		};

		uint8_t* data = _mem->data;
		uint8_t* temp = NULL;

		if (convert)
		{
			temp = (uint8_t*)bx::allocPtr(g_allocatorBlk, slicePitch * _depth);
			imageDecodeToBgra8(temp, data, _rect.m_width, _rect.m_height, _depth, rectPitch, slicePitch, bimg::TextureFormat::Enum(m_requestedFormat) );
			data = temp;
		}
		else if (repackPitch)
		{
			temp = (uint8_t*)bx::allocPtr(g_allocatorBlk, slicePitch * _depth);
			bimg::imageCopy(temp, numRows, _pitch, _depth, data, rectPitch);
			data = temp;
		}

		StagingBufferVK stagingBuffer = s_renderVK->allocFromScratchStagingBuffer(size, align, data);
		region.bufferOffset += stagingBuffer.m_offset;
		BX_ASSERT(region.bufferOffset % align == 0,
				"Alignment for image (mip %u, z %u) is not aligned correctly (%u).",
				_mip, _z, region.bufferOffset, align);

		if (VK_IMAGE_VIEW_TYPE_3D == m_type)
		{
			region.imageOffset.z = _z;
		}
		else if (VK_IMAGE_VIEW_TYPE_CUBE == m_type
		||       VK_IMAGE_VIEW_TYPE_CUBE_ARRAY == m_type)
		{
			region.imageSubresource.baseArrayLayer = _z * 6 + _side;
		}
		else
		{
			region.imageSubresource.baseArrayLayer = _z;
		}

		copyBufferToTexture(_commandBuffer, stagingBuffer.m_buffer, 1, &region);

		if (!stagingBuffer.m_isFromScratch)
		{
			s_renderVK->release(stagingBuffer.m_buffer);
			s_renderVK->recycleMemory(stagingBuffer.m_deviceMem);
		}

		if (NULL != temp)
		{
			bx::freePtr(temp);
		}
	}

	void TextureVK::resolve(VkCommandBuffer _commandBuffer, uint8_t _resolve, uint32_t _layer, uint32_t _numLayers, uint32_t _mip, const Rect& _rect, bool _resolved)
	{
		BGFX_PROFILER_SCOPE("TextureVK::resolve", kColorResource);

		const bool needResolve = VK_NULL_HANDLE != m_singleMsaaImage;

		const bool autoGenMips = true
			&& 0 != (_resolve & BGFX_ATTACHMENT_AUTO_GEN_MIPS)
			&& 0 == (m_flags  & BGFX_TEXTURE_RT_WRITE_ONLY)
			&& (_mip + 1) < m_numMips
			;

		if (_resolved
		&& !autoGenMips)
		{
			return;
		}

		const bool needMipGen = true
			&& !needResolve
			&& 0 != (m_flags & BGFX_TEXTURE_RT_MASK)
			&& autoGenMips
			;

		const VkImageLayout oldLayout = m_currentImageLayout;
		const VkImageLayout oldSingleMsaaLayout = m_currentSingleMsaaImageLayout;

		const bool isCube = false
			|| m_type == VK_IMAGE_VIEW_TYPE_CUBE
			|| m_type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY
			;

		const bool is3D = VK_IMAGE_VIEW_TYPE_3D == m_type;

		const uint32_t layer     = isCube ? 0          : is3D ? 0 : _layer;
		const uint32_t numLayers = isCube ? m_numSides : is3D ? 1 : _numLayers;

		if (needResolve)
		{
			const VkFormat resolveFormat = getViewFormat(_resolve, BGFX_ATTACHMENT_SRGB);

			if (_resolved)
			{
				setState(_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, true);
			}
			else if (0 != (m_aspectFlags & VK_IMAGE_ASPECT_DEPTH_BIT) )
			{
				s_renderVK->resolveDepth(_commandBuffer, *this, layer, numLayers, _mip, _rect);
			}
			else if (resolveFormat != m_format)
			{
				resolveRenderPass(_commandBuffer, resolveFormat, layer, numLayers, _mip, _rect);
				setState(_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, true);
			}
			else
			{
				setState(_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
				setState(_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, true);

				const VkImageResolve resolve =
				{
					.srcSubresource =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.mipLevel       = _mip,
						.baseArrayLayer = layer,
						.layerCount     = numLayers,
					},
					.srcOffset = { .x = _rect.m_x, .y = _rect.m_y, .z = 0 },
					.dstSubresource =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.mipLevel       = _mip,
						.baseArrayLayer = layer,
						.layerCount     = numLayers,
					},
					.dstOffset = { .x = _rect.m_x, .y = _rect.m_y, .z = 0 },
					.extent    = { .width = _rect.m_width, .height = _rect.m_height, .depth = 1 },
				};

				vkCmdResolveImage(
					  _commandBuffer
					, m_textureImage
					, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
					, m_singleMsaaImage
					, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
					, 1
					, &resolve
					);
			}

			if (autoGenMips)
			{
				BGFX_PROFILER_SCOPE("Resolve - Generate Mipmaps (MSAA)", kColorResource);

				int32_t mipWidth  = bx::max<int32_t>(int32_t(m_width)  >> _mip, 1);
				int32_t mipHeight = bx::max<int32_t>(int32_t(m_height) >> _mip, 1);

				const VkFilter filter = bimg::isDepth(bimg::TextureFormat::Enum(m_textureFormat) )
					? VK_FILTER_NEAREST
					: VK_FILTER_LINEAR
					;

				VkImageBlit blit;
				blit.srcOffsets[0] = { 0, 0, 0 };
				blit.srcSubresource.aspectMask     = m_aspectFlags;
				blit.srcSubresource.baseArrayLayer = layer;
				blit.srcSubresource.layerCount     = numLayers;
				blit.dstOffsets[0] = { 0, 0, 0 };
				blit.dstSubresource.aspectMask     = m_aspectFlags;
				blit.dstSubresource.baseArrayLayer = layer;
				blit.dstSubresource.layerCount     = numLayers;

				for (uint32_t i = _mip + 1; i < m_numMips; i++)
				{
					BGFX_PROFILER_SCOPE("Mipmap", kColorResource);

					blit.srcOffsets[1] = { mipWidth, mipHeight, 1 };
					blit.srcSubresource.mipLevel = i - 1;

					mipWidth  = bx::max(mipWidth  >> 1, 1);
					mipHeight = bx::max(mipHeight >> 1, 1);

					blit.dstOffsets[1] = { mipWidth, mipHeight, 1 };
					blit.dstSubresource.mipLevel = i;

					setImageMemoryBarrier(
						  _commandBuffer
						, m_singleMsaaImage
						, m_aspectFlags
						, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
						, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
						, blit.srcSubresource.mipLevel
						, 1
						, layer
						, numLayers
						);

					vkCmdBlitImage(
						  _commandBuffer
						, m_singleMsaaImage
						, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
						, m_singleMsaaImage
						, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
						, 1
						, &blit
						, filter
						);
				}

				setImageMemoryBarrier(
					  _commandBuffer
					, m_singleMsaaImage
					, m_aspectFlags
					, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
					, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
					, _mip
					, m_numMips - _mip - 1
					, layer
					, numLayers
					);
			}
		}

		if (needMipGen)
		{
			BGFX_PROFILER_SCOPE("Resolve - Generate Mipmaps", kColorResource);

			setState(_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

			int32_t mipWidth  = bx::max<int32_t>(int32_t(m_width)  >> _mip, 1);
			int32_t mipHeight = bx::max<int32_t>(int32_t(m_height) >> _mip, 1);
			int32_t mipDepth  = is3D ? bx::max<int32_t>(int32_t(m_depth) >> _mip, 1) : 1;

			const VkFilter filter = bimg::isDepth(bimg::TextureFormat::Enum(m_textureFormat) )
				? VK_FILTER_NEAREST
				: VK_FILTER_LINEAR
				;

			VkImageBlit blit =
			{
				.srcSubresource =
				{
					.aspectMask     = m_aspectFlags,
					.mipLevel       = 0,
					.baseArrayLayer = layer,
					.layerCount     = numLayers,
				},
				.srcOffsets =
				{
					{ .x = 0,        .y = 0,         .z = 0        },
					{ .x = mipWidth, .y = mipHeight, .z = mipDepth },
				},
				.dstSubresource =
				{
					.aspectMask     = m_aspectFlags,
					.mipLevel       = 0,
					.baseArrayLayer = layer,
					.layerCount     = numLayers,
				},
				.dstOffsets =
				{
					{ .x = 0,        .y = 0,         .z = 0        },
					{ .x = mipWidth, .y = mipHeight, .z = mipDepth },
				},
			};

			for (uint32_t i = _mip + 1; i < m_numMips; i++)
			{
				BGFX_PROFILER_SCOPE("Mipmap", kColorResource);

				blit.srcOffsets[1] = { .x = mipWidth, .y = mipHeight, .z = mipDepth };
				blit.srcSubresource.mipLevel = i - 1;

				mipWidth  = bx::max(mipWidth  >> 1, 1);
				mipHeight = bx::max(mipHeight >> 1, 1);
				mipDepth  = bx::max(mipDepth  >> 1, 1);

				blit.dstOffsets[1] = { .x = mipWidth, .y = mipHeight, .z = mipDepth };
				blit.dstSubresource.mipLevel = i;

				setImageMemoryBarrier(
					  _commandBuffer
					, m_textureImage
					, m_aspectFlags
					, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
					, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
					, blit.srcSubresource.mipLevel
					, 1
					, layer
					, numLayers
					);

				vkCmdBlitImage(
					  _commandBuffer
					, m_textureImage
					, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
					, m_textureImage
					, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
					, 1
					, &blit
					, filter
					);
			}

			setImageMemoryBarrier(
				  _commandBuffer
				, m_textureImage
				, m_aspectFlags
				, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
				, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
				, _mip
				, m_numMips - _mip - 1
				, layer
				, numLayers
				);
		}

		setState(_commandBuffer, oldLayout);
		setState(_commandBuffer, oldSingleMsaaLayout, true);
	}

	void TextureVK::resolveRenderPass(VkCommandBuffer _commandBuffer, VkFormat _format, uint32_t _layer, uint32_t _numLayers, uint32_t _mip, const Rect& _rect)
	{
		const VkDevice device = s_renderVK->m_device;
		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;

		setState(_commandBuffer, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
		setState(_commandBuffer, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, true);

		const VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
		const bool resolve = true;

		::VkRenderPass renderPass = VK_NULL_HANDLE;
		VK_CHECK(s_renderVK->getRenderPass(1, &_format, &aspect, &resolve, m_sampler.Sample, BGFX_CLEAR_NONE, 0, &renderPass, NULL) );

		const uint32_t width  = bx::max<uint32_t>(m_width  >> _mip, 1);
		const uint32_t height = bx::max<uint32_t>(m_height >> _mip, 1);

		for (uint32_t ii = _layer, end = _layer + _numLayers; ii < end; ++ii)
		{
			VkImageViewCreateInfo ivci =
			{
				.sType      = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.pNext      = NULL,
				.flags      = 0,
				.image      = m_textureImage,
				.viewType   = VK_IMAGE_VIEW_TYPE_2D,
				.format     = _format,
				.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY },
				.subresourceRange =
				{
					.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
					.baseMipLevel   = _mip,
					.levelCount     = 1,
					.baseArrayLayer = ii,
					.layerCount     = 1,
				},
			};

			VkImageView views[2];
			VK_CHECK(vkCreateImageView(device, &ivci, allocatorCb, &views[0]) );

			ivci.image = m_singleMsaaImage;
			VK_CHECK(vkCreateImageView(device, &ivci, allocatorCb, &views[1]) );

			VkFramebufferCreateInfo fci =
			{
				.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
				.pNext           = NULL,
				.flags           = 0,
				.renderPass      = renderPass,
				.attachmentCount = BX_COUNTOF(views),
				.pAttachments    = &views[0],
				.width           = width,
				.height          = height,
				.layers          = 1,
			};

			VkFramebuffer framebuffer;
			VK_CHECK(vkCreateFramebuffer(device, &fci, allocatorCb, &framebuffer) );

			VkRenderPassBeginInfo rpbi =
			{
				.sType       = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
				.pNext       = NULL,
				.renderPass  = renderPass,
				.framebuffer = framebuffer,
				.renderArea  =
				{
					.offset = { .x     = _rect.m_x,     .y      = _rect.m_y      },
					.extent = { .width = _rect.m_width, .height = _rect.m_height },
				},
				.clearValueCount = 0,
				.pClearValues    = NULL,
			};

			vkCmdBeginRenderPass(_commandBuffer, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
			vkCmdEndRenderPass(_commandBuffer);

			release(framebuffer);
			release(views[0]);
			release(views[1]);
		}
	}

	void TextureVK::copyBufferToTexture(VkCommandBuffer _commandBuffer, VkBuffer _stagingBuffer, uint32_t _bufferImageCopyCount, VkBufferImageCopy* _bufferImageCopy)
	{
		BGFX_PROFILER_SCOPE("TextureVK::copyBufferToTexture", kColorResource);

		const VkImageLayout oldLayout = m_currentImageLayout == VK_IMAGE_LAYOUT_UNDEFINED
			? m_sampledLayout
			: m_currentImageLayout
			;

		setState(_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

		bimg::TextureFormat::Enum format = bimg::TextureFormat::Enum(m_textureFormat);
		const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(format);
		for (uint32_t ii = 0; ii < _bufferImageCopyCount; ++ii)
		{
			BX_ASSERT(
				  (bx::narrowCast<uint32_t>(_bufferImageCopy[ii].bufferOffset) % blockInfo.blockSize) == 0
				, "Misaligned texture of type %s to offset %u, which is not a multiple of %u."
				, bimg::getName(format), _bufferImageCopy[ii].bufferOffset, blockInfo.blockSize
				);
		}
		BX_UNUSED(blockInfo);

		vkCmdCopyBufferToImage(
			  _commandBuffer
			, _stagingBuffer
			, m_textureImage
			, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
			, _bufferImageCopyCount
			, _bufferImageCopy
			);

		setState(_commandBuffer, oldLayout);
	}

	void TextureVK::setState(VkCommandBuffer _commandBuffer, VkImageLayout _newImageLayout, bool _singleMsaaImage)
	{
		if (_singleMsaaImage
		&&  VK_NULL_HANDLE == m_singleMsaaImage)
		{
			return;
		}

		if (!_singleMsaaImage
		&&  0 != (m_flags & BGFX_TEXTURE_RT_TRANSIENT)
		&&  VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL         != _newImageLayout
		&&  VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL != _newImageLayout)
		{
			return;
		}

		VkImageLayout& currentLayout = _singleMsaaImage
			? m_currentSingleMsaaImageLayout
			: m_currentImageLayout
			;

		if (currentLayout != _newImageLayout)
		{
			const VkImage image = _singleMsaaImage
				? m_singleMsaaImage
				: m_textureImage
				;

			setImageMemoryBarrier(
				_commandBuffer
				, image
				, m_aspectFlags
				, currentLayout
				, _newImageLayout
				);

			currentLayout = _newImageLayout;
		}
	}

	void TextureVK::clear(VkCommandBuffer _commandBuffer, uint8_t _mip, uint8_t _numMips, uint16_t _layer, uint16_t _numLayers)
	{
		if (0 != (m_flags & BGFX_TEXTURE_RT_TRANSIENT) )
		{
			return;
		}

		const VkImageLayout saved = m_currentImageLayout;
		setState(_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

		const VkClearColorValue clearColor = { { 0.0f, 0.0f, 0.0f, 0.0f } };

		VkImageSubresourceRange range =
		{
			.aspectMask     = m_aspectFlags,
			.baseMipLevel   = _mip,
			.levelCount     = (UINT8_MAX  == _numMips)
				? VK_REMAINING_MIP_LEVELS
				: _numMips
				,
			.baseArrayLayer = _layer,
			.layerCount     = (UINT16_MAX == _numLayers)
				? VK_REMAINING_ARRAY_LAYERS
				: _numLayers
				,
		};

		vkCmdClearColorImage(
			  _commandBuffer
			, m_textureImage
			, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
			, &clearColor
			, 1
			, &range
			);

		if (VK_IMAGE_LAYOUT_UNDEFINED      != saved
		&&  VK_IMAGE_LAYOUT_PREINITIALIZED != saved)
		{
			setState(_commandBuffer, saved);
		}
	}

	VkFormat TextureVK::getViewFormat(uint32_t _flags, uint32_t _bit) const
	{
		if (0 == (m_flags & BGFX_TEXTURE_SRGB_MUTABLE)
		||  bimg::isDepth(bimg::TextureFormat::Enum(m_textureFormat) ) )
		{
			return m_format;
		}

		const TextureFormatInfo& tfi = s_textureFormat[m_textureFormat];
		const VkFormat format = 0 != (_flags & _bit) ? tfi.m_fmtSrgb : tfi.m_fmt;

		return VK_FORMAT_UNDEFINED != format ? format : m_format;
	}

	VkResult TextureVK::createView(uint32_t _layer, uint32_t _numLayers, uint32_t _mip, uint32_t _numMips, VkImageViewType _type, VkImageAspectFlags _aspectMask, bool _renderTarget, ::VkImageView* _view, VkFormat _format, bool _msaa) const
	{
		VkResult result = VK_SUCCESS;

		if (VK_IMAGE_VIEW_TYPE_3D == m_type)
		{
			BX_ASSERT(false
				|| !_renderTarget
				|| !(m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) )
				, "3D image can't be a depth attachment"
				);
		}

		if (VK_IMAGE_VIEW_TYPE_CUBE       == _type
		||  VK_IMAGE_VIEW_TYPE_CUBE_ARRAY == _type)
		{
			BX_ASSERT(0 < _numLayers, "");
			BX_ASSERT(false
				|| VK_IMAGE_VIEW_TYPE_3D != m_type
				, "3D image can't be aliased as a cube texture"
				);
		}

		VkImageViewCreateInfo viewInfo;
		viewInfo.sType      = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.pNext      = NULL;
		viewInfo.flags      = 0;
		viewInfo.image      = (VK_NULL_HANDLE != m_singleMsaaImage && !_renderTarget && !_msaa)
			? m_singleMsaaImage
			: m_textureImage
			;
		viewInfo.viewType   = _type;
		viewInfo.format     = VK_FORMAT_UNDEFINED != _format ? _format : m_format;
		viewInfo.components = _renderTarget
			? VkComponentMapping{ VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY }
			: m_components
			;
		const bool cubeView = VK_IMAGE_VIEW_TYPE_CUBE       == _type
						   || VK_IMAGE_VIEW_TYPE_CUBE_ARRAY == _type
							;
		viewInfo.subresourceRange.aspectMask     = m_aspectFlags & _aspectMask;
		viewInfo.subresourceRange.baseMipLevel   = _mip;
		viewInfo.subresourceRange.levelCount     = _numMips;
		viewInfo.subresourceRange.baseArrayLayer = cubeView ? _layer * 6 : _layer;
		viewInfo.subresourceRange.layerCount     = 1;

		if (VK_IMAGE_VIEW_TYPE_2D != _type
		&&  VK_IMAGE_VIEW_TYPE_3D != _type)
		{
			viewInfo.subresourceRange.layerCount = VK_IMAGE_VIEW_TYPE_CUBE == _type
				? 6
				: cubeView ? _numLayers * 6 : _numLayers
				;
		}

		VkImageView view = VK_NULL_HANDLE;

		result = vkCreateImageView(
			  s_renderVK->m_device
			, &viewInfo
			, s_renderVK->m_allocatorCb
			, &view
			);

		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create texture view error: vkCreateImageView failed %d: %s.", result, getName(result) );
			return result;
		}

		*_view = view;

		return result;
	}

	VkImageAspectFlags TextureVK::getAspectMask(VkFormat _format)
	{
		switch (_format)
		{
		case VK_FORMAT_S8_UINT:
			return VK_IMAGE_ASPECT_STENCIL_BIT;

		case VK_FORMAT_D16_UNORM:
		case VK_FORMAT_X8_D24_UNORM_PACK32:
		case VK_FORMAT_D32_SFLOAT:
			return VK_IMAGE_ASPECT_DEPTH_BIT;

		case VK_FORMAT_D16_UNORM_S8_UINT:
		case VK_FORMAT_D24_UNORM_S8_UINT:
		case VK_FORMAT_D32_SFLOAT_S8_UINT:
			return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;

		default:
			return VK_IMAGE_ASPECT_COLOR_BIT;
		}
	}

	bool SwapChainVK::isLowLatency() const
	{
		// Reflex paces the main swap chain only.
		return true
			&& s_renderVK->m_lowLatencySupported
			&& this == &s_renderVK->m_backBuffer.m_swapChain
			;
	}

	struct LowLatencyScope
	{
		LowLatencyScope(const SwapChainVK& _swapChain)
			: m_mutex(_swapChain.isLowLatency() ? &s_renderVK->m_lowLatencyMutex : NULL)
		{
			if (NULL != m_mutex)
			{
				m_mutex->lock();
			}
		}

		~LowLatencyScope()
		{
			if (NULL != m_mutex)
			{
				m_mutex->unlock();
			}
		}

		bx::Mutex* m_mutex;
	};

	VkResult SwapChainVK::create(VkCommandBuffer _commandBuffer, void* _nwh, const SwapChain& _desc)
	{
		struct ErrorState
		{
			enum Enum
			{
				Default,
				SurfaceCreated,
				SwapChainCreated,
				AttachmentsCreated
			};
		};

		ErrorState::Enum errorState = ErrorState::Default;

		VkResult result = VK_SUCCESS;

		if (NULL == _nwh)
		{
			return result;
		}

		m_nwh   = _nwh;
		m_desc  = _desc;
		m_vsync = !!(s_renderVK->m_reset & BGFX_RESET_VSYNC);

		m_queue = s_renderVK->m_globalQueue;

		result = createSurface();

		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create swap chain error: creating surface failed %d: %s.", result, getName(result) );
			goto error;
		}

		errorState = ErrorState::SurfaceCreated;

		{
			m_sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
			m_sci.pNext = NULL;
			m_sci.flags = 0;
			m_sci.imageArrayLayers      = 1;
			m_sci.imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE;
			m_sci.queueFamilyIndexCount = 0;
			m_sci.preTransform          = BX_ENABLED(BX_PLATFORM_NX)
				? VK_SURFACE_TRANSFORM_INHERIT_BIT_KHR
				: VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR
				;
			m_sci.oldSwapchain          = VK_NULL_HANDLE;

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_backBufferColorImageView); ++ii)
			{
				m_backBufferColorImage[ii]     = VK_NULL_HANDLE;
				m_backBufferColorImageView[ii] = VK_NULL_HANDLE;
				m_backBufferFrameBuffer[ii]    = VK_NULL_HANDLE;
				m_backBufferFence[ii]          = VK_NULL_HANDLE;
				m_presentDoneSemaphore[ii]     = VK_NULL_HANDLE;
				m_renderDoneSemaphore[ii]      = VK_NULL_HANDLE;
			}

			m_lastImageRenderedSemaphore = VK_NULL_HANDLE;
			m_lastImageAcquiredSemaphore = VK_NULL_HANDLE;

			result = createSwapChain();

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swap chain error: creating swapchain and image views failed %d: %s", result, getName(result) );
				goto error;
			}
		}

		errorState = ErrorState::SwapChainCreated;

		if (m_needToRecreateSwapchain)
		{
			return VK_SUCCESS;
		}

		{
			result = createAttachments(_commandBuffer);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swap chain error: creating MSAA/depth attachments failed %d: %s.", result, getName(result) );
				goto error;
			}
		}

		errorState = ErrorState::AttachmentsCreated;

		{
			result = createFrameBuffer();

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swap chain error: creating frame buffers failed %d: %s.", result, getName(result) );
				goto error;
			}
		}

		return VK_SUCCESS;

	error:
		BX_TRACE("errorState %d", errorState);
		switch (errorState)
		{
		case ErrorState::AttachmentsCreated:
			releaseAttachments();
			[[fallthrough]];

		case ErrorState::SwapChainCreated:
			releaseSwapChain();
			[[fallthrough]];

		case ErrorState::SurfaceCreated:
			releaseSurface();
			[[fallthrough]];

		case ErrorState::Default:
			break;
		};

		return VK_SUCCESS != result
			? result
			: VK_ERROR_INITIALIZATION_FAILED
			;
	}

	void SwapChainVK::destroy()
	{
		if (VK_NULL_HANDLE != m_swapChain
		||  VK_NULL_HANDLE != m_surface)
		{
			releaseFrameBuffer();
			releaseAttachments();
			releaseSwapChain();
			releaseSurface();

			// can't delay-delete the surface, since there can only be one swapchain per surface
			// new framebuffer with the same window would get an error at swapchain creation
			s_renderVK->kick(true);
		}

		m_nwh = NULL;
	}

	void SwapChainVK::update(VkCommandBuffer _commandBuffer, void* _nwh, const SwapChain& _desc)
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::update", kColorFrame);

		const VkPhysicalDevice physicalDevice = s_renderVK->m_physicalDevice;

		const uint64_t recreateSurfaceMask     = BGFX_SWAP_CHAIN_HIDPI;
		const uint64_t recreateSwapchainMask   = BGFX_SWAP_CHAIN_SRGB_BACKBUFFER | BGFX_SWAP_CHAIN_HDR10 | BGFX_SWAP_CHAIN_TRANSPARENT_BACKBUFFER;
		const uint64_t recreateAttachmentsMask = BGFX_SWAP_CHAIN_MSAA_MASK;

		const bool vsync = !!(s_renderVK->m_reset & BGFX_RESET_VSYNC);
		const bool vsyncChanged = false
			|| (m_vsync != vsync && !m_presentModeSwitch)
			;

		const bool recreateSurface = false
			|| m_needToRecreateSurface
			|| m_nwh != _nwh
			|| (m_desc.flags & recreateSurfaceMask) != (_desc.flags & recreateSurfaceMask)
			;

		const bool recreateSwapchain = false
			|| m_needToRecreateSwapchain
			|| m_desc.formatColor      != _desc.formatColor
			|| m_desc.colorSpace       != _desc.colorSpace
			|| m_desc.formatDepthStencil != _desc.formatDepthStencil
			|| m_desc.width       != _desc.width
			|| m_desc.height      != _desc.height
			|| (m_desc.flags & recreateSwapchainMask) != (_desc.flags & recreateSwapchainMask)
			|| vsyncChanged
			|| recreateSurface
			;

		// A different user depth (or none) is a different depth attachment.
		const bool recreateAttachments = false
			|| (m_desc.flags & recreateAttachmentsMask) != (_desc.flags & recreateAttachmentsMask)
			|| m_desc.depth.idx != _desc.depth.idx
			|| recreateSwapchain
			;

		m_nwh   = _nwh;
		m_desc  = _desc;
		m_vsync = vsync;

		if (recreateAttachments)
		{
			releaseFrameBuffer();
			releaseAttachments();

			if (recreateSwapchain)
			{
				m_lastImageRenderedSemaphore = VK_NULL_HANDLE;
				m_lastImageAcquiredSemaphore = VK_NULL_HANDLE;

				releaseSwapChain();

				if (recreateSurface)
				{
					m_sci.oldSwapchain = VK_NULL_HANDLE;
					releaseSurface();
					s_renderVK->kick(true);
					_commandBuffer = s_renderVK->m_commandBuffer;

					VkResult result = createSurface();
					if (VK_SUCCESS != result)
					{
						BX_TRACE("Surface lost.");
						m_needToRecreateSurface   = true;
						m_needToRecreateSwapchain = true;
						return;
					}
				}

				VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
				VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, m_surface, &surfaceCapabilities);

				// During window destruction min/maxImageExtent is populated by garbage/large values. But result is VK_SUCCESS.
				const uint32_t surfaceExtentSanityMax = g_caps.limits.maxTextureSize;
				const bool surfaceCapsSane = true
					&& surfaceCapabilities.maxImageExtent.width  <= surfaceExtentSanityMax
					&& surfaceCapabilities.maxImageExtent.height <= surfaceExtentSanityMax
					;

				VkExtent2D extent =
				{
					.width  = m_desc.width,
					.height = m_desc.height,
				};
				if (!getPresentScaling(surfaceCapabilities, extent, NULL) )
				{
					extent =
					{
						.width  = bx::clamp<uint32_t>(
							  m_desc.width
							, surfaceCapabilities.minImageExtent.width
							, surfaceCapabilities.maxImageExtent.width
							),
						.height = bx::clamp<uint32_t>(
							  m_desc.height
							, surfaceCapabilities.minImageExtent.height
							, surfaceCapabilities.maxImageExtent.height
							),
					};
				}

				if (0 == extent.width
				||  0 == extent.height
				||  VK_SUCCESS != result
				||  !surfaceCapsSane)
				{
					m_sci.oldSwapchain = VK_NULL_HANDLE;
					s_renderVK->kick(true);

					m_needToRecreateSwapchain = true;
					return;
				}

				result = createSwapChain();

				if (VK_SUCCESS != result)
				{
					releaseSwapChain();

					m_sci.oldSwapchain = VK_NULL_HANDLE;
					s_renderVK->kick(true);

					m_needToRecreateSwapchain = true;
					return;
				}
			}

			VkResult result = createAttachments(_commandBuffer);

			if (VK_SUCCESS == result)
			{
				result = createFrameBuffer();
			}

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Swap chain update failed: creating attachments / frame buffers failed %d: %s.", result, getName(result) );

				releaseFrameBuffer();
				releaseAttachments();
				releaseSwapChain();

				m_sci.oldSwapchain = VK_NULL_HANDLE;
				s_renderVK->kick(true);

				m_needToRecreateSwapchain = true;
				return;
			}
		}
	}

	VkResult createSurface(VkInstance _instance, const VkAllocationCallbacks* _allocatorCb, void* _nwh, void* _ndt, uint32_t _flags, ::VkSurfaceKHR* _surface)
	{
		VkResult result = VK_ERROR_EXTENSION_NOT_PRESENT;

		BX_UNUSED(_ndt, _flags);

#if BX_PLATFORM_WINDOWS
		{
			if (NULL != vkCreateWin32SurfaceKHR)
			{
				VkWin32SurfaceCreateInfoKHR sci;
				sci.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
				sci.pNext = NULL;
				sci.flags     = 0;
				sci.hinstance = (HINSTANCE)GetModuleHandle(NULL);
				sci.hwnd      = (HWND)_nwh;
				result = vkCreateWin32SurfaceKHR(_instance, &sci, _allocatorCb, _surface);
				BX_WARN(VK_SUCCESS == result, "vkCreateWin32SurfaceKHR failed %d: %s.", result, getName(result) );
			}
		}
#elif BX_PLATFORM_ANDROID
		{
			if (NULL != vkCreateAndroidSurfaceKHR)
			{
				VkAndroidSurfaceCreateInfoKHR sci;
				sci.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
				sci.pNext = NULL;
				sci.flags = 0;
				sci.window = (ANativeWindow*)_nwh;
				result = vkCreateAndroidSurfaceKHR(_instance, &sci, _allocatorCb, _surface);
				BX_WARN(VK_SUCCESS == result, "vkCreateAndroidSurfaceKHR failed %d: %s.", result, getName(result) );
			}
		}
#elif BX_PLATFORM_LINUX
		{
			if (g_platformData.type == bgfx::NativeWindowHandleType::Wayland)
			{
				if (s_extension[Extension::KHR_wayland_surface].m_supported
				&&  NULL != vkCreateWaylandSurfaceKHR
				   )
				{
					BX_TRACE("Attempting Wayland surface creation.");
					VkWaylandSurfaceCreateInfoKHR sci;
					sci.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
					sci.pNext = NULL;
					sci.flags = 0;
					sci.display = (wl_display*)_ndt;
					sci.surface = (wl_surface*)_nwh;
					result = vkCreateWaylandSurfaceKHR(_instance, &sci, _allocatorCb, _surface);
					BX_WARN(VK_SUCCESS == result, "vkCreateWaylandSurfaceKHR failed %d: %s.", result, getName(result) );
				}
			}
			else
			{
				if (s_extension[Extension::KHR_xlib_surface].m_supported
				&&  NULL != vkCreateXlibSurfaceKHR
				   )
				{
					BX_TRACE("Attempting Xlib surface creation.");
					VkXlibSurfaceCreateInfoKHR sci;
					sci.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
					sci.pNext = NULL;
					sci.flags  = 0;
					sci.dpy    = (Display*)_ndt;
					sci.window = (Window)_nwh;
					result = vkCreateXlibSurfaceKHR(_instance, &sci, _allocatorCb, _surface);
					BX_WARN(VK_SUCCESS == result, "vkCreateXlibSurfaceKHR failed %d: %s.", result, getName(result) );
				}

				if (VK_SUCCESS != result
				&&  s_extension[Extension::KHR_xcb_surface].m_supported
				&&  NULL != vkCreateXcbSurfaceKHR
				)
				{
					void* xcbdll = bx::dlopen("libX11-xcb.so.1");

					if (NULL != xcbdll)
					{
						BX_TRACE("Attempting XCB surface creation.");
						typedef xcb_connection_t* (*PFN_XGETXCBCONNECTION)(Display*);
						PFN_XGETXCBCONNECTION XGetXCBConnection = (PFN_XGETXCBCONNECTION)bx::dlsym(xcbdll, "XGetXCBConnection");

						if (NULL != XGetXCBConnection)
						{
							VkXcbSurfaceCreateInfoKHR sci;
							sci.sType      = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR;
							sci.pNext      = NULL;
							sci.flags      = 0;
							sci.connection = XGetXCBConnection( (Display*)_ndt);
							if (NULL != sci.connection)
							{
								sci.window     = bx::narrowCast<xcb_window_t>(uintptr_t(_nwh) );
								result = vkCreateXcbSurfaceKHR(_instance, &sci, _allocatorCb, _surface);
								BX_WARN(VK_SUCCESS == result, "vkCreateXcbSurfaceKHR failed %d: %s.", result, getName(result) );
							}
						}
						bx::dlclose(xcbdll);
					}
				}
			}
		}

#elif BX_PLATFORM_OSX
		{
			if (NULL != vkCreateMacOSSurfaceMVK)
			{
				NSWindow* window    = (NSWindow*)(_nwh);
				CAMetalLayer* layer = (CAMetalLayer*)(_nwh);

				if ([window isKindOfClass:[NSWindow class]])
				{
					NSView *contentView = (NSView *)window.contentView;
					layer               = [CAMetalLayer layer];

					[contentView setWantsLayer : YES];
					[contentView setLayer : layer];
				}
				else if ([layer isKindOfClass:[CAMetalLayer class]])
				{
					NSView *contentView = (NSView *)layer.delegate;
					window              = contentView.window;
				}
				else
				{
					BX_WARN(0, "Unable to create MoltenVk surface. Please set platform data window to an NSWindow or CAMetalLayer");
					return result;
				}

				if (_flags & BGFX_SWAP_CHAIN_HIDPI)
				{
					layer.contentsScale = [window backingScaleFactor];
				}

				VkMacOSSurfaceCreateInfoMVK sci;
				sci.sType = VK_STRUCTURE_TYPE_MACOS_SURFACE_CREATE_INFO_MVK;
				sci.pNext = NULL;
				sci.flags = 0;
				sci.pView = (__bridge void*)layer;
				result = vkCreateMacOSSurfaceMVK(_instance, &sci, _allocatorCb, _surface);
				BX_WARN(VK_SUCCESS == result, "vkCreateMacOSSurfaceMVK failed %d: %s.", result, getName(result) );
			}
		}
#elif BX_PLATFORM_NX
		if (NULL != vkCreateViSurfaceNN)
		{
			VkViSurfaceCreateInfoNN sci;
			sci.sType  = VK_STRUCTURE_TYPE_VI_SURFACE_CREATE_INFO_NN;
			sci.pNext  = NULL;
			sci.flags  = 0;
			sci.window = _nwh;
			result = vkCreateViSurfaceNN(_instance, &sci, _allocatorCb, _surface);
			BX_WARN(VK_SUCCESS == result, "vkCreateViSurfaceNN failed %d: %s.", result, getName(result) );
		}
#else
#	error "Figure out KHR surface..."
#endif // BX_PLATFORM_

		return result;
	}

	VkResult SwapChainVK::createSurface()
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::createSurface", kColorFrame);

		VkResult result = bgfx::vk::createSurface(
			  s_renderVK->m_instance
			, s_renderVK->m_allocatorCb
			, m_nwh
			, m_desc.ndt
			, m_desc.flags
			, &m_surface
			);

		m_needToRecreateSurface = false;

		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create surface error: vkCreate[Platform]SurfaceKHR failed %d: %s.", result, getName(result) );
			return result;
		}

		const VkPhysicalDevice physicalDevice = s_renderVK->m_physicalDevice;
		const uint32_t queueFamily = s_renderVK->m_globalQueueFamily;

		VkBool32 surfaceSupported;
		result = vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, queueFamily, m_surface, &surfaceSupported);

		if (VK_SUCCESS != result
		||  !surfaceSupported)
		{
			BX_TRACE("Create surface error: Presentation to the given surface not supported.");
			return VK_ERROR_INITIALIZATION_FAILED;
		}

		return result;
	}

	void SwapChainVK::releaseSurface()
	{
		release(m_surface);
	}

	VkResult SwapChainVK::createSwapChain()
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::createSwapchain", kColorFrame);

		VkResult result = VK_SUCCESS;

		const VkPhysicalDevice physicalDevice = s_renderVK->m_physicalDevice;
		const VkDevice device = s_renderVK->m_device;
		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;

		// Waiting for the device to be idle seems to get rid of VK_DEVICE_LOST
		// upon resizing the window quickly. See:
		//  - https://github.com/mpv-player/mpv/issues/8360
		//  - https://github.com/bkaradzic/bgfx/issues/3227
		result = vkDeviceWaitIdle(device);
		BX_WARN(VK_SUCCESS == result, "Create swapchain error: vkDeviceWaitIdle() failed: %d: %s", result, getName(result) );

		VkSurfaceCapabilitiesKHR surfaceCapabilities;
		result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, m_surface, &surfaceCapabilities);

		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create swapchain error: vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed %d: %s.", result, getName(result) );
			return result;
		}

		const uint32_t minSwapBufferCount = bx::max<uint32_t>(surfaceCapabilities.minImageCount, 2);
		const uint32_t maxSwapBufferCount = surfaceCapabilities.maxImageCount == 0
			? kMaxBackBuffers
			: bx::min<uint32_t>(surfaceCapabilities.maxImageCount, kMaxBackBuffers)
			;

		if (minSwapBufferCount > maxSwapBufferCount)
		{
			BX_TRACE("Create swapchain error: Incompatible swapchain image count (min: %d, max: %d, MaxBackBuffers: %d)."
				, minSwapBufferCount
				, maxSwapBufferCount
				, kMaxBackBuffers
				);
			return VK_ERROR_INITIALIZATION_FAILED;
		}

		const uint32_t swapBufferCount = bx::clamp<uint32_t>(m_desc.numBackBuffers, minSwapBufferCount, maxSwapBufferCount);

		const bool srgb = !!(m_desc.flags & BGFX_SWAP_CHAIN_SRGB_BACKBUFFER);

		const ColorSpace::Enum colorSpace = getColorSpace(m_desc);
		const VkColorSpaceKHR wantColorSpace = s_colorSpace[colorSpace];
		const bool hasColorSpace = true
			&& VK_COLOR_SPACE_SRGB_NONLINEAR_KHR != wantColorSpace
			&& s_extension[Extension::EXT_swapchain_colorspace].m_supported
			&& m_desc.formatColor == findSurfaceFormat(m_desc.formatColor, wantColorSpace, srgb)
			;

		BX_WARN(hasColorSpace || VK_COLOR_SPACE_SRGB_NONLINEAR_KHR == wantColorSpace
			, "Create swapchain: Surface has no %s format in %s color space, using sRGB instead."
			, bimg::getName(bimg::TextureFormat::Enum(m_desc.formatColor) )
			, getName(colorSpace)
			);

		const VkColorSpaceKHR surfaceColorSpace = hasColorSpace
			? wantColorSpace
			: VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
			;

		m_colorFormat = findSurfaceFormat(m_desc.formatColor, surfaceColorSpace, srgb);
		m_depthFormat = bgfx::TextureFormat::UnknownDepth;

		if (TextureFormat::Count == m_colorFormat)
		{
			BX_TRACE("Create swapchain error: Unable to find surface format (srgb: %d).", srgb);
			return VK_ERROR_INITIALIZATION_FAILED;
		}

		const VkFormat surfaceFormat = srgb
			? s_textureFormat[m_colorFormat].m_fmtSrgb
			: s_textureFormat[m_colorFormat].m_fmt
			;

		VkSwapchainPresentScalingCreateInfoEXT scalingInfo;
		VkExtent2D extent =
		{
			.width  = m_desc.width,
			.height = m_desc.height,
		};
		const bool presentScaling = getPresentScaling(surfaceCapabilities, extent, &scalingInfo);

		if (!presentScaling)
		{
			extent =
			{
				.width  = bx::clamp<uint32_t>(
					  m_desc.width
					, surfaceCapabilities.minImageExtent.width
					, surfaceCapabilities.maxImageExtent.width
					),
				.height = bx::clamp<uint32_t>(
					  m_desc.height
					, surfaceCapabilities.minImageExtent.height
					, surfaceCapabilities.maxImageExtent.height
					),
			};
		}

		const uint32_t width  = extent.width;
		const uint32_t height = extent.height;

		if (width != m_desc.width || height != m_desc.height)
		{
			BX_TRACE("Clamped swapchain resolution from %dx%d to %dx%d"
					, m_desc.width
					, m_desc.height
					, width
					, height
					);
		}

		static const VkCompositeAlphaFlagBitsKHR s_compositeAlphaOpaque[] =
		{
			VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
			VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
			VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
			VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
		};

		static const VkCompositeAlphaFlagBitsKHR s_compositeAlphaTransparent[] =
		{
			VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
			VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
			VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
			VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		};

		const VkCompositeAlphaFlagBitsKHR* compositeAlphaPreference = (m_desc.flags & BGFX_SWAP_CHAIN_TRANSPARENT_BACKBUFFER)
			? s_compositeAlphaTransparent
			: s_compositeAlphaOpaque
			;

		VkCompositeAlphaFlagBitsKHR compositeAlpha = compositeAlphaPreference[0];

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_compositeAlphaOpaque); ++ii)
		{
			if (surfaceCapabilities.supportedCompositeAlpha & compositeAlphaPreference[ii])
			{
				compositeAlpha = compositeAlphaPreference[ii];
				break;
			}
		}

		BX_WARN(0 != (surfaceCapabilities.supportedCompositeAlpha & compositeAlpha)
			, "Create swapchain: No supported composite alpha mode (supported: 0x%x)."
			, surfaceCapabilities.supportedCompositeAlpha
			);

		const VkImageUsageFlags imageUsageMask = 0
			| VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
			| VK_IMAGE_USAGE_TRANSFER_SRC_BIT
			| VK_IMAGE_USAGE_TRANSFER_DST_BIT
			;
		const VkImageUsageFlags imageUsage = surfaceCapabilities.supportedUsageFlags & imageUsageMask;

		m_supportsReadback      = 0 != (imageUsage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
		m_supportsManualResolve = 0 != (imageUsage & VK_IMAGE_USAGE_TRANSFER_DST_BIT);

		m_presentModeWithVSyncIdx    = findPresentMode(true);
		m_presentModeWithoutVSyncIdx = findPresentMode(false);

		const bool vsync = m_vsync;
		const uint32_t presentModeIdx = vsync
			? m_presentModeWithVSyncIdx
			: m_presentModeWithoutVSyncIdx
			;

		if (UINT32_MAX == presentModeIdx)
		{
			BX_TRACE("Create swapchain error: Unable to find present mode (vsync: %d).", vsync);
			return VK_ERROR_INITIALIZATION_FAILED;
		}

		m_presentModeSwitch = true
			&& s_renderVK->m_swapchainMaintenance1Supported
			&& UINT32_MAX != m_presentModeWithVSyncIdx
			&& UINT32_MAX != m_presentModeWithoutVSyncIdx
			&& isPresentModeCompatible(s_presentMode[m_presentModeWithVSyncIdx].mode, s_presentMode[m_presentModeWithoutVSyncIdx].mode)
			;

		const bool mailbox = true
			&& UINT32_MAX != m_presentModeWithoutVSyncIdx
			&& VK_PRESENT_MODE_MAILBOX_KHR == s_presentMode[m_presentModeWithoutVSyncIdx].mode
			&& (!vsync || m_presentModeSwitch)
			;

		m_sci.pNext              = NULL;
		m_sci.surface            = m_surface;
		m_sci.minImageCount      = mailbox
			? bx::min<uint32_t>(bx::max<uint32_t>(swapBufferCount, 3), maxSwapBufferCount)
			: swapBufferCount
			;
		m_sci.imageFormat        = surfaceFormat;
		m_sci.imageColorSpace    = surfaceColorSpace;
		m_sci.imageExtent.width  = width;
		m_sci.imageExtent.height = height;
		m_sci.imageUsage         = imageUsage;
		m_sci.compositeAlpha     = compositeAlpha;
		m_sci.presentMode        = s_presentMode[presentModeIdx].mode;
		m_sci.clipped            = VK_FALSE;

		if (0 == width
		||  0 == height)
		{
			BX_TRACE("Create swapchain: surface extent is %dx%d, deferred.", width, height);
			m_sampler = s_msaa[(m_desc.flags & BGFX_SWAP_CHAIN_MSAA_MASK) >> BGFX_SWAP_CHAIN_MSAA_SHIFT];
			m_needToRecreateSwapchain = true;
			return VK_SUCCESS;
		}

		VkPresentModeKHR modes[2];
		VkSwapchainPresentModesCreateInfoEXT modesInfo;

		if (m_presentModeSwitch)
		{
			modes[0] = s_presentMode[m_presentModeWithVSyncIdx].mode;
			modes[1] = s_presentMode[m_presentModeWithoutVSyncIdx].mode;
			modesInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODES_CREATE_INFO_EXT;
			modesInfo.presentModeCount = 2;
			modesInfo.pPresentModes = modes;
			modesInfo.pNext = m_sci.pNext;

			m_sci.pNext = &modesInfo;
		}

		if (presentScaling)
		{
			scalingInfo.pNext = m_sci.pNext;
			m_sci.pNext = &scalingInfo;
		}

		const bool lowLatency = isLowLatency();

		VkSwapchainLatencyCreateInfoNV latencyInfo;

		if (lowLatency)
		{
			latencyInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_LATENCY_CREATE_INFO_NV;
			latencyInfo.pNext = m_sci.pNext;
			latencyInfo.latencyModeEnable = VK_TRUE;

			m_sci.pNext = &latencyInfo;
		}

		result = vkCreateSwapchainKHR(device, &m_sci, allocatorCb, &m_swapChain);
		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create swapchain error: vkCreateSwapchainKHR failed %d: %s.", result, getName(result) );
			return result;
		}

		m_sci.oldSwapchain = m_swapChain;

		result = vkGetSwapchainImagesKHR(device, m_swapChain, &m_numSwapChainImages, NULL);
		if (VK_SUCCESS != result)
		{
			BX_TRACE("Create swapchain error: vkGetSwapchainImagesKHR failed %d: %s.", result, getName(result) );
			return result;
		}

		BX_TRACE("Create swapchain numSwapChainImages %d, minImageCount %d, BX_COUNTOF(m_backBufferColorImage) %d"
			, m_numSwapChainImages
			, m_sci.minImageCount
			, BX_COUNTOF(m_backBufferColorImage)
			);

		setDebugObjectName(device, m_swapChain, "m_swapChain");

		if (m_numSwapChainImages < m_sci.minImageCount)
		{
			BX_TRACE("Create swapchain error: vkGetSwapchainImagesKHR: numSwapchainImages %d < minImageCount %d."
				, m_numSwapChainImages
				, m_sci.minImageCount
				);
			return VK_ERROR_INITIALIZATION_FAILED;
		}

		if (m_numSwapChainImages > BX_COUNTOF(m_backBufferColorImage) )
		{
			BX_TRACE("Create swapchain error: vkGetSwapchainImagesKHR: numSwapchainImages %d > countof(m_backBufferColorImage) %d."
				, m_numSwapChainImages
				, BX_COUNTOF(m_backBufferColorImage)
				);
			return VK_ERROR_INITIALIZATION_FAILED;
		}

		result = vkGetSwapchainImagesKHR(device, m_swapChain, &m_numSwapChainImages, &m_backBufferColorImage[0]);
		if (VK_SUCCESS != result && VK_INCOMPLETE != result)
		{
			BX_TRACE("Create swapchain error: vkGetSwapchainImagesKHR failed %d: %s."
				, result
				, getName(result)
				);
			return result;
		}

		m_backBufferMemory = int64_t(m_numSwapChainImages)
			* m_sci.imageExtent.width
			* m_sci.imageExtent.height
			* bimg::getBitsPerPixel(bimg::TextureFormat::Enum(m_colorFormat) )
			/ 8
			;
		s_renderVK->memoryTrack(MemoryType::SwapChain, m_backBufferMemory);

		VkImageViewCreateInfo ivci;
		ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		ivci.pNext = NULL;
		ivci.flags = 0;
		ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
		ivci.format   = m_sci.imageFormat;
		ivci.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		ivci.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		ivci.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		ivci.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		ivci.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
		ivci.subresourceRange.baseMipLevel   = 0;
		ivci.subresourceRange.levelCount     = 1;
		ivci.subresourceRange.baseArrayLayer = 0;
		ivci.subresourceRange.layerCount     = 1;

		for (uint32_t ii = 0; ii < m_numSwapChainImages; ++ii)
		{
			ivci.image = m_backBufferColorImage[ii];

			result = vkCreateImageView(device, &ivci, allocatorCb, &m_backBufferColorImageView[ii]);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swapchain error: vkCreateImageView failed %d: %s.", result, getName(result) );
				return result;
			}

			setDebugObjectName(device, m_backBufferColorImageView[ii], "m_backBufferColorImageView[%d]", ii);

			m_backBufferColorImageLayout[ii] = VK_IMAGE_LAYOUT_UNDEFINED;
		}

		BX_TRACE("Successfully created swapchain (%dx%d) with %d images.", width, height, m_numSwapChainImages);

		VkSemaphoreCreateInfo sci;
		sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		sci.pNext = NULL;
		sci.flags = 0;

		for (uint32_t ii = 0; ii < kMaxBackBuffers; ++ii)
		{
			result = vkCreateSemaphore(device, &sci, allocatorCb, &m_presentDoneSemaphore[ii]);

			if (VK_SUCCESS == result)
			{
				result = vkCreateSemaphore(device, &sci, allocatorCb, &m_renderDoneSemaphore[ii]);
			}

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swapchain error: vkCreateSemaphore failed %d: %s.", result, getName(result) );
				return result;
			}

			setDebugObjectName(device, m_presentDoneSemaphore[ii], "m_presentDoneSemaphore[%d]", ii);
			setDebugObjectName(device, m_renderDoneSemaphore[ii], "m_renderDoneSemaphore[%d]", ii);
		}

		m_backBufferColorIdx = 0;
		m_currentSemaphore = 0;

		m_needPresent = false;
		m_needToRecreateSwapchain = false;

		if (lowLatency)
		{
			s_renderVK->setLowLatencySwapChain(m_swapChain);
		}

		return result;
	}

	void SwapChainVK::releaseSwapChain()
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::releaseSwapChain", kColorFrame);

		if (isLowLatency() )
		{
			s_renderVK->setLowLatencySwapChain(VK_NULL_HANDLE);
		}

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_backBufferColorImageView); ++ii)
		{
			release(m_backBufferColorImageView[ii]);

			m_backBufferFence[ii] = VK_NULL_HANDLE;
		}

		for (uint32_t ii = 0; ii < kMaxBackBuffers; ++ii)
		{
			release(m_presentDoneSemaphore[ii]);
			release(m_renderDoneSemaphore[ii]);
		}

		release(m_swapChain);
		m_numSwapChainImages = 0;

		s_renderVK->memoryTrack(MemoryType::SwapChain, -m_backBufferMemory);
		m_backBufferMemory = 0;
	}

	VkResult SwapChainVK::createAttachments(VkCommandBuffer _commandBuffer)
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::createAttachments", kColorFrame);

		VkResult result = VK_SUCCESS;

		const uint32_t samplerIndex = (m_desc.flags & BGFX_SWAP_CHAIN_MSAA_MASK) >> BGFX_SWAP_CHAIN_MSAA_SHIFT;
		const uint64_t textureFlags = (uint64_t(samplerIndex + 1) << BGFX_TEXTURE_RT_MSAA_SHIFT) | BGFX_TEXTURE_RT_WRITE_ONLY;
		m_sampler = s_msaa[samplerIndex];

		const uint32_t requiredCaps = m_sampler.Count > 1
			? BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA
			: BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER
			;

		if (isValid(m_desc.depth) )
		{
			TextureVK& texture = s_renderVK->m_textures[m_desc.depth.idx];

			result = texture.createView(0, 1, 0, 1
				, VK_IMAGE_VIEW_TYPE_2D
				, texture.m_aspectFlags
				, true
				, &m_backBufferDepthStencilImageView
				);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swapchain error: creating shared depth stencil image view failed %d: %s.", result, getName(result) );
				return result;
			}

			m_depthStencilFormat = texture.m_format;
			m_depthStencilAspect = texture.m_aspectFlags;
		}
		else if (bimg::isDepth(bimg::TextureFormat::Enum(m_desc.formatDepthStencil) ) )
		{
			// the spec guarantees that at least one of D24S8 and D32FS8 is supported
			VkFormat depthFormat = VK_FORMAT_D32_SFLOAT_S8_UINT;

			if (g_caps.formats[m_desc.formatDepthStencil] & requiredCaps)
			{
				depthFormat = s_textureFormat[m_desc.formatDepthStencil].m_fmtDsv;
			}
			else if (g_caps.formats[TextureFormat::D24S8] & requiredCaps)
			{
				depthFormat = s_textureFormat[TextureFormat::D24S8].m_fmtDsv;
			}

			result = m_backBufferDepthStencil.create(
				  _commandBuffer
				, m_sci.imageExtent.width
				, m_sci.imageExtent.height
				, textureFlags
				, depthFormat
				);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swapchain error: creating depth stencil image failed %d: %s.", result, getName(result) );
				return result;
			}

			result = m_backBufferDepthStencil.createView(0, 1, 0, 1
				, VK_IMAGE_VIEW_TYPE_2D
				, m_backBufferDepthStencil.m_aspectFlags
				, true
				, &m_backBufferDepthStencilImageView
			);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swapchain error: creating depth stencil image view failed %d: %s.", result, getName(result) );
				return result;
			}

			m_depthStencilFormat = m_backBufferDepthStencil.m_format;
			m_depthStencilAspect = m_backBufferDepthStencil.m_aspectFlags;
		}

		if (m_sampler.Count > 1)
		{
			result = m_backBufferColorMsaa.create(
				  _commandBuffer
				, m_sci.imageExtent.width
				, m_sci.imageExtent.height
				, textureFlags
				, m_sci.imageFormat
				);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swapchain error: creating MSAA color image failed %d: %s.", result, getName(result) );
				return result;
			}

			result = m_backBufferColorMsaa.createView(0, 1, 0, 1
				, VK_IMAGE_VIEW_TYPE_2D
				, m_backBufferColorMsaa.m_aspectFlags
				, true
				, &m_backBufferColorMsaaImageView
			);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create swapchain error: creating MSAA color image view failed %d: %s.", result, getName(result) );
				return result;
			}
		}

		return result;
	}

	void SwapChainVK::releaseAttachments()
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::releaseAttachments", kColorFrame);

		release(m_backBufferDepthStencilImageView);
		release(m_backBufferColorMsaaImageView);

		m_backBufferDepthStencil.destroy();
		m_backBufferColorMsaa.destroy();

		m_depthStencilFormat = VK_FORMAT_UNDEFINED;
		m_depthStencilAspect = 0;
	}

	VkResult SwapChainVK::createFrameBuffer()
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::createFrameBuffer", kColorFrame);

		VkResult result = VK_SUCCESS;

		const VkDevice device = s_renderVK->m_device;
		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;

		VkRenderPass renderPass;
		result = s_renderVK->getRenderPass(*this, 0, &renderPass);

		if (VK_SUCCESS != result)
		{
			return result;
		}

		for (uint32_t ii = 0; ii < m_numSwapChainImages; ++ii)
		{
			uint32_t numAttachments = 0;
			::VkImageView attachments[3];

			attachments[numAttachments++] = m_sampler.Count > 1
				? m_backBufferColorMsaaImageView
				: m_backBufferColorImageView[ii]
				;

			if (VK_NULL_HANDLE != m_backBufferDepthStencilImageView)
			{
				attachments[numAttachments++] = m_backBufferDepthStencilImageView;
			}

			if (m_sampler.Count > 1 && !m_supportsManualResolve)
			{
				attachments[numAttachments++] = m_backBufferColorImageView[ii];
			}

			VkFramebufferCreateInfo fci;
			fci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			fci.pNext = NULL;
			fci.flags = 0;
			fci.renderPass = renderPass;
			fci.attachmentCount = numAttachments;
			fci.pAttachments = attachments;
			fci.width = m_sci.imageExtent.width;
			fci.height = m_sci.imageExtent.height;
			fci.layers = 1;

			result = vkCreateFramebuffer(device, &fci, allocatorCb, &m_backBufferFrameBuffer[ii]);

			if (VK_SUCCESS != result)
			{
				return result;
			}
		}

		return result;
	}

	void SwapChainVK::releaseFrameBuffer()
	{
		for (uint32_t ii = 0; ii < BX_COUNTOF(m_backBufferColorImageView); ++ii)
		{
			release(m_backBufferFrameBuffer[ii]);
		}
	}

	uint32_t SwapChainVK::findPresentMode(bool _vsync)
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::findPresentMode", kColorFrame);

		VkResult result = VK_SUCCESS;

		const VkPhysicalDevice physicalDevice = s_renderVK->m_physicalDevice;

		uint32_t numPresentModes;
		result = vkGetPhysicalDeviceSurfacePresentModesKHR(
			  physicalDevice
			, m_surface
			, &numPresentModes
			, NULL
			);

		if (VK_SUCCESS != result)
		{
			BX_TRACE("findPresentMode error: vkGetPhysicalDeviceSurfacePresentModesKHR failed %d: %s.", result, getName(result) );
			return UINT32_MAX;
		}

		VkPresentModeKHR presentModes[16];
		numPresentModes = bx::min<uint32_t>(numPresentModes, BX_COUNTOF(presentModes) );
		result = vkGetPhysicalDeviceSurfacePresentModesKHR(
			  physicalDevice
			, m_surface
			, &numPresentModes
			, presentModes
			);

		if (VK_SUCCESS != result)
		{
			BX_TRACE("findPresentMode error: vkGetPhysicalDeviceSurfacePresentModesKHR failed %d: %s.", result, getName(result) );
			return UINT32_MAX;
		}

		uint32_t idx = UINT32_MAX;

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_presentMode) && UINT32_MAX == idx; ++ii)
		{
			for (uint32_t jj = 0; jj < numPresentModes; ++jj)
			{
				const PresentMode& pm = s_presentMode[ii];

				if (pm.mode  == presentModes[jj]
				&&  pm.vsync == _vsync)
				{
					idx = ii;
					break;
				}
			}
		}

		if (UINT32_MAX == idx)
		{
			idx = 0;
			BX_TRACE("Present mode not found! Defaulting to %s.", s_presentMode[idx].name);
		}

		return idx;
	}

	bool SwapChainVK::isPresentModeCompatible(VkPresentModeKHR _presentMode, VkPresentModeKHR _with)
	{
		if (_presentMode == _with)
		{
			return true;
		}

		if (NULL == vkGetPhysicalDeviceSurfaceCapabilities2KHR)
		{
			return false;
		}

		VkPresentModeKHR presentModes[16];

		VkSurfacePresentModeCompatibilityEXT compatibility =
		{
			.sType            = VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_COMPATIBILITY_EXT,
			.pNext            = NULL,
			.presentModeCount = BX_COUNTOF(presentModes),
			.pPresentModes    = presentModes,
		};

		const VkSurfacePresentModeEXT surfacePresentMode =
		{
			.sType       = VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_EXT,
			.pNext       = NULL,
			.presentMode = _presentMode,
		};

		const VkPhysicalDeviceSurfaceInfo2KHR surfaceInfo =
		{
			.sType   = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR,
			.pNext   = &surfacePresentMode,
			.surface = m_surface,
		};

		VkSurfaceCapabilities2KHR surfaceCapabilities2 =
		{
			.sType               = VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR,
			.pNext               = &compatibility,
			.surfaceCapabilities = {},
		};

		const VkResult result = vkGetPhysicalDeviceSurfaceCapabilities2KHR(s_renderVK->m_physicalDevice, &surfaceInfo, &surfaceCapabilities2);

		if (VK_SUCCESS != result
		&&  VK_INCOMPLETE != result)
		{
			return false;
		}

		for (uint32_t ii = 0, num = bx::min<uint32_t>(compatibility.presentModeCount, BX_COUNTOF(presentModes) ); ii < num; ++ii)
		{
			if (_with == presentModes[ii])
			{
				return true;
			}
		}

		BX_TRACE("Present mode %d can't be switched to %d without recreating the swap chain.", _presentMode, _with);

		return false;
	}

	bool SwapChainVK::getPresentScaling(const VkSurfaceCapabilitiesKHR& _surfaceCapabilities, VkExtent2D& _extent, VkSwapchainPresentScalingCreateInfoEXT* _scalingInfo)
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::getPresentScaling", kColorFrame);

		const bool fits = true
			&& _extent.width  >= _surfaceCapabilities.minImageExtent.width
			&& _extent.width  <= _surfaceCapabilities.maxImageExtent.width
			&& _extent.height >= _surfaceCapabilities.minImageExtent.height
			&& _extent.height <= _surfaceCapabilities.maxImageExtent.height
			;

		if (fits
		||  0 == _surfaceCapabilities.maxImageExtent.width
		||  0 == _surfaceCapabilities.maxImageExtent.height
		||  0 == _extent.width
		||  0 == _extent.height
		||  !s_renderVK->m_swapchainMaintenance1Supported
		||  NULL == vkGetPhysicalDeviceSurfaceCapabilities2KHR)
		{
			return false;
		}

		const uint32_t presentModeIdx[] =
		{
			findPresentMode(true),
			findPresentMode(false),
		};

		VkExtent2D minExtent = { .width = 0,          .height = 0          };
		VkExtent2D maxExtent = { .width = UINT32_MAX, .height = UINT32_MAX };
		VkPresentGravityFlagsEXT gravityX = VK_PRESENT_GRAVITY_MIN_BIT_EXT;
		VkPresentGravityFlagsEXT gravityY = VK_PRESENT_GRAVITY_MIN_BIT_EXT;

		for (uint32_t ii = 0; ii < BX_COUNTOF(presentModeIdx); ++ii)
		{
			if (UINT32_MAX == presentModeIdx[ii])
			{
				return false;
			}

			const VkSurfacePresentModeEXT surfacePresentMode =
			{
				.sType       = VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_EXT,
				.pNext       = NULL,
				.presentMode = s_presentMode[presentModeIdx[ii] ].mode,
			};

			const VkPhysicalDeviceSurfaceInfo2KHR surfaceInfo =
			{
				.sType   = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR,
				.pNext   = &surfacePresentMode,
				.surface = m_surface,
			};

			VkSurfacePresentScalingCapabilitiesEXT scalingCapabilities =
			{
				.sType                    = VK_STRUCTURE_TYPE_SURFACE_PRESENT_SCALING_CAPABILITIES_EXT,
				.pNext                    = NULL,
				.supportedPresentScaling  = 0,
				.supportedPresentGravityX = 0,
				.supportedPresentGravityY = 0,
				.minScaledImageExtent     = {},
				.maxScaledImageExtent     = {},
			};

			VkSurfaceCapabilities2KHR surfaceCapabilities2 =
			{
				.sType               = VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR,
				.pNext               = &scalingCapabilities,
				.surfaceCapabilities = {},
			};

			const VkResult result = vkGetPhysicalDeviceSurfaceCapabilities2KHR(s_renderVK->m_physicalDevice, &surfaceInfo, &surfaceCapabilities2);

			if (VK_SUCCESS != result
			||  0 == (scalingCapabilities.supportedPresentScaling & VK_PRESENT_SCALING_STRETCH_BIT_EXT) )
			{
				return false;
			}

			minExtent.width  = bx::max(minExtent.width,  scalingCapabilities.minScaledImageExtent.width);
			minExtent.height = bx::max(minExtent.height, scalingCapabilities.minScaledImageExtent.height);
			maxExtent.width  = bx::min(maxExtent.width,  scalingCapabilities.maxScaledImageExtent.width);
			maxExtent.height = bx::min(maxExtent.height, scalingCapabilities.maxScaledImageExtent.height);

			gravityX &= scalingCapabilities.supportedPresentGravityX;
			gravityY &= scalingCapabilities.supportedPresentGravityY;
		}

		if (minExtent.width  > maxExtent.width
		||  minExtent.height > maxExtent.height)
		{
			return false;
		}

		_extent.width  = bx::clamp(_extent.width,  minExtent.width,  maxExtent.width);
		_extent.height = bx::clamp(_extent.height, minExtent.height, maxExtent.height);

		if (NULL != _scalingInfo)
		{
			const bool gravity = 0 != gravityX && 0 != gravityY;

			*_scalingInfo =
			{
				.sType           = VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_SCALING_CREATE_INFO_EXT,
				.pNext           = NULL,
				.scalingBehavior = VK_PRESENT_SCALING_STRETCH_BIT_EXT,
				.presentGravityX = gravity ? gravityX : 0,
				.presentGravityY = gravity ? gravityY : 0,
			};
		}

		return true;
	}

	TextureFormat::Enum SwapChainVK::findSurfaceFormat(TextureFormat::Enum _format, VkColorSpaceKHR _colorSpace, bool _srgb)
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::findSurfaceFormat", kColorFrame);

		const VkPhysicalDevice physicalDevice = s_renderVK->m_physicalDevice;

		uint32_t numSurfaceFormats;
		VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, m_surface, &numSurfaceFormats, NULL);

		if (VK_SUCCESS != result
		||  0 == numSurfaceFormats)
		{
			BX_TRACE("findSurfaceFormat error: vkGetPhysicalDeviceSurfaceFormatsKHR failed %d: %s.", result, getName(result) );
			return _format;
		}

		VkSurfaceFormatKHR* surfaceFormats = (VkSurfaceFormatKHR*)BX_STACK_ALLOC(numSurfaceFormats * sizeof(VkSurfaceFormatKHR) );
		result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, m_surface, &numSurfaceFormats, surfaceFormats);

		if (VK_SUCCESS != result)
		{
			BX_TRACE("findSurfaceFormat error: vkGetPhysicalDeviceSurfaceFormatsKHR failed %d: %s.", result, getName(result) );
			return _format;
		}

		if (1 == numSurfaceFormats
		&&  VK_FORMAT_UNDEFINED == surfaceFormats[0].format)
		{
			return _format;
		}

		const TextureFormat::Enum preferredFormats[] =
		{
			_format,
			TextureFormat::BGRA8,
			TextureFormat::RGBA8,
		};

		for (uint32_t ii = 0; ii < BX_COUNTOF(preferredFormats); ++ii)
		{
			const TextureFormat::Enum format = preferredFormats[ii];

			if (TextureFormat::Count == format)
			{
				continue;
			}

			const VkFormat vkFormat = _srgb
				? s_textureFormat[format].m_fmtSrgb
				: s_textureFormat[format].m_fmt
				;

			if (VK_FORMAT_UNDEFINED == vkFormat)
			{
				continue;
			}

			for (uint32_t jj = 0; jj < numSurfaceFormats; ++jj)
			{
				if (_colorSpace == surfaceFormats[jj].colorSpace
				&&  vkFormat    == surfaceFormats[jj].format)
				{
					BX_WARN(format == _format
						, "findSurfaceFormat: Surface format %s is not supported, using %s instead."
						, TextureFormat::Count == _format ? "Count" : bimg::getName(bimg::TextureFormat::Enum(_format) )
						, bimg::getName(bimg::TextureFormat::Enum(format) )
						);
					return format;
				}
			}
		}

		for (uint32_t jj = 0; jj < numSurfaceFormats; ++jj)
		{
			if (_colorSpace != surfaceFormats[jj].colorSpace)
			{
				continue;
			}

			for (uint32_t ii = TextureFormat::Unknown+1; ii < TextureFormat::UnknownDepth; ++ii)
			{
				const VkFormat vkFormat = _srgb
					? s_textureFormat[ii].m_fmtSrgb
					: s_textureFormat[ii].m_fmt
					;

				if (VK_FORMAT_UNDEFINED != vkFormat
				&&  vkFormat == surfaceFormats[jj].format)
				{
					BX_TRACE("findSurfaceFormat: Surface format %s is not supported, using %s instead."
						, TextureFormat::Count == _format ? "Count" : bimg::getName(bimg::TextureFormat::Enum(_format) )
						, bimg::getName(bimg::TextureFormat::Enum(ii) )
						);
					return TextureFormat::Enum(ii);
				}
			}
		}

		BX_TRACE("findSurfaceFormat error: No supported surface format found.");
		return TextureFormat::Count;
	}

	bool SwapChainVK::acquire(VkCommandBuffer _commandBuffer, bool _block)
	{
		BGFX_PROFILER_SCOPE("SwapChainVK::acquire", kColorFrame);

		if (VK_NULL_HANDLE == m_swapChain
		|| (m_needToRecreateSwapchain && !m_needPresent) )
		{
			return false;
		}

		if (!m_needPresent)
		{
			const VkDevice device = s_renderVK->m_device;

			m_lastImageAcquiredSemaphore = m_presentDoneSemaphore[m_currentSemaphore];
			m_currentSemaphore = (m_currentSemaphore + 1) % kMaxBackBuffers;

			VkResult result;
			{
				BGFX_PROFILER_SCOPE("vkAcquireNextImageKHR", kColorFrame);
				LowLatencyScope lowLatencyScope(*this);

				result = vkAcquireNextImageKHR(
					  device
					, m_swapChain
					, _block ? UINT64_MAX : 1000000
					, m_lastImageAcquiredSemaphore
					, VK_NULL_HANDLE
					, &m_backBufferColorIdx
					);
			}

			if (!_block
			&& (VK_NOT_READY == result || VK_TIMEOUT == result) )
			{
				m_currentSemaphore = (m_currentSemaphore + kMaxBackBuffers - 1) % kMaxBackBuffers;
				return false;
			}

			if (result != VK_SUCCESS)
			{
				BX_TRACE("vkAcquireNextImageKHR(...): result = %s", getName(result) );
			}

			switch (result)
			{
			case VK_SUCCESS:
				break;

			case VK_ERROR_SURFACE_LOST_KHR:
				m_needToRecreateSurface = true;
				m_needToRecreateSwapchain = true;
				return false;

			case VK_SUBOPTIMAL_KHR:
				m_needToRecreateSwapchain = !BX_ENABLED(BX_PLATFORM_ANDROID);
				break;

			case VK_ERROR_OUT_OF_DATE_KHR:
				m_needToRecreateSwapchain = true;
				return false;

			default:
				s_renderVK->handleDeviceLost(result);
				BX_ASSERT(VK_SUCCESS == result, "vkAcquireNextImageKHR(...); VK error 0x%x: %s", result, getName(result) );
				return false;
			}

			if (VK_NULL_HANDLE != m_backBufferFence[m_backBufferColorIdx])
			{
				BGFX_PROFILER_SCOPE("vkWaitForFences", kColorWait);

				result = vkWaitForFences(
					  device
					, 1
					, &m_backBufferFence[m_backBufferColorIdx]
					, VK_TRUE
					, UINT64_MAX
					);

				if (s_renderVK->handleDeviceLost(result) )
				{
					return false;
				}

				BX_ASSERT(VK_SUCCESS == result, "vkWaitForFences(...); VK error 0x%x: %s", result, getName(result) );
			}

			transitionImage(_commandBuffer);

			m_lastImageRenderedSemaphore = m_renderDoneSemaphore[m_backBufferColorIdx];

			m_needPresent = true;

			s_renderVK->m_cmd.addWaitSemaphore(m_lastImageAcquiredSemaphore, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
			m_lastImageAcquiredSemaphore = VK_NULL_HANDLE;
		}

		return true;
	}

	void SwapChainVK::present()
	{
		BGFX_PROFILER_SCOPE("SwapChainVk::present", kColorFrame);

		if (VK_NULL_HANDLE != m_swapChain
		&&  m_needPresent)
		{
			VkPresentInfoKHR pi;
			pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
			pi.pNext = NULL;
			pi.waitSemaphoreCount = 1;
			pi.pWaitSemaphores    = &m_lastImageRenderedSemaphore;
			pi.swapchainCount     = 1;
			pi.pSwapchains        = &m_swapChain;
			pi.pImageIndices      = &m_backBufferColorIdx;
			pi.pResults           = NULL;

			VkSwapchainPresentModeInfoEXT presentModeInfo;
			if (m_presentModeSwitch)
			{
				const uint32_t presentModeIdx = m_vsync
					? m_presentModeWithVSyncIdx
					: m_presentModeWithoutVSyncIdx;
					;

				presentModeInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODE_INFO_EXT;
				presentModeInfo.swapchainCount = 1;
				presentModeInfo.pPresentModes = &s_presentMode[presentModeIdx].mode;
				presentModeInfo.pNext = pi.pNext;

				pi.pNext = &presentModeInfo;
			}

			VkPresentIdKHR presentId;
			const uint64_t lowLatencyPresentId = s_renderVK->m_lowLatencyPresentId;

			if (isLowLatency()
			&&  0 != lowLatencyPresentId)
			{
				presentId.sType = VK_STRUCTURE_TYPE_PRESENT_ID_KHR;
				presentId.pNext = pi.pNext;
				presentId.swapchainCount = 1;
				presentId.pPresentIds    = &lowLatencyPresentId;

				pi.pNext = &presentId;
				s_renderVK->m_lowLatencyPresentId = 0;
			}

			VkResult result;
			{
				BGFX_PROFILER_SCOPE("vkQueuePresentHKR", kColorFrame);
				LowLatencyScope lowLatencyScope(*this);

				result = vkQueuePresentKHR(m_queue, &pi);
			}

			if (result != VK_SUCCESS)
			{
				BX_TRACE("vkQueuePresentKHR(...): result = %s", getName(result) );
			}

			switch (result)
			{
			case VK_ERROR_SURFACE_LOST_KHR:
				m_needToRecreateSurface = true;
				m_needToRecreateSwapchain = true;
				break;

			case VK_SUBOPTIMAL_KHR:
				m_needToRecreateSwapchain = !BX_ENABLED(BX_PLATFORM_ANDROID);
				break;

			case VK_ERROR_OUT_OF_DATE_KHR:
				m_needToRecreateSwapchain = true;
				break;

			default:
				s_renderVK->handleDeviceLost(result);
				BX_ASSERT(VK_SUCCESS == result, "vkQueuePresentKHR(...); VK error 0x%x: %s", result, getName(result) );
				break;
			}

			m_needPresent = false;
			m_lastImageRenderedSemaphore = VK_NULL_HANDLE;
		}
	}

	void SwapChainVK::transitionImage(VkCommandBuffer _commandBuffer)
	{
		VkImageLayout& layout = m_backBufferColorImageLayout[m_backBufferColorIdx];

		const bool toPresent = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL == layout;

		const VkImageLayout newLayout = toPresent
			? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
			: VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
			;

		layout = toPresent ? layout : VK_IMAGE_LAYOUT_UNDEFINED;

		setImageMemoryBarrier(
			  _commandBuffer
			, m_backBufferColorImage[m_backBufferColorIdx]
			, VK_IMAGE_ASPECT_COLOR_BIT
			, layout
			, newLayout
		);

		layout = newLayout;
	}

	void FrameBufferVK::create(uint8_t _num, const Attachment* _attachment)
	{
		BGFX_PROFILER_SCOPE("FrameBufferVK::create", kColorFrame);

		m_numTh = _num;

		uint8_t num = 0;

		for (uint8_t ii = 0; ii < _num; ++ii)
		{
			const TextureVK& texture = s_renderVK->m_textures[_attachment[ii].handle.idx];

			if (0 == (texture.m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) ) )
			{
				m_attachment[num++] = _attachment[ii];
			}
		}

		for (uint8_t ii = 0; ii < _num; ++ii)
		{
			const TextureVK& texture = s_renderVK->m_textures[_attachment[ii].handle.idx];

			if (0 != (texture.m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) ) )
			{
				m_attachment[num++] = _attachment[ii];
			}
		}

		postReset();
	}

	VkResult FrameBufferVK::create(uint16_t _denseIdx, const SwapChain& _desc)
	{
		BGFX_PROFILER_SCOPE("FrameBufferVK::create", kColorFrame);

		VkResult result = m_swapChain.create(s_renderVK->m_commandBuffer, _desc.nwh, _desc);

		if (VK_SUCCESS != result)
		{
			return result;
		}

		result = s_renderVK->getRenderPass(m_swapChain, 0, &m_renderPass, &m_renderPassHashKey);

		if (VK_SUCCESS != result)
		{
			m_swapChain.destroy();
			return result;
		}

		m_denseIdx = _denseIdx;
		m_nwh      = _desc.nwh;
		m_width    = m_swapChain.m_sci.imageExtent.width;
		m_height   = m_swapChain.m_sci.imageExtent.height;
		m_sampler  = m_swapChain.m_sampler;

		return result;
	}

	VkRenderPass FrameBufferVK::getRenderPass(uint16_t _clearFlags, uint16_t _resolve) const
	{
		VkRenderPass renderPass;

		if (m_numTh > 0)
		{
			VK_CHECK(s_renderVK->getRenderPass(m_numTh, m_attachment, _clearFlags, &renderPass, NULL, _resolve) );
		}
		else
		{
			VK_CHECK(s_renderVK->getRenderPass(m_swapChain, _clearFlags, &renderPass) );
		}

		return renderPass;
	}

	void FrameBufferVK::preReset()
	{
		BGFX_PROFILER_SCOPE("FrameBufferVK::preReset", kColorFrame);

		if (VK_NULL_HANDLE != m_framebuffer)
		{
			s_renderVK->release(m_framebuffer);

			for (uint8_t ii = 0; ii < m_numTh; ++ii)
			{
				s_renderVK->release(m_textureImageViews[ii]);
			}
		}

		for (uint8_t ii = 0; ii < m_numResolveFramebuffers; ++ii)
		{
			s_renderVK->release(m_resolveFramebuffer[ii].m_framebuffer);
		}

		m_numResolveFramebuffers = 0;

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_resolveImageViews); ++ii)
		{
			if (VK_NULL_HANDLE != m_resolveImageViews[ii])
			{
				s_renderVK->release(m_resolveImageViews[ii]);
			}
		}

		m_resolved = 0;
	}

	VkFramebuffer FrameBufferVK::getFramebuffer(uint16_t _resolve)
	{
		if (0 == _resolve
		||  0 == m_numTh)
		{
			return m_currentFramebuffer;
		}

		for (uint8_t ii = 0; ii < m_numResolveFramebuffers; ++ii)
		{
			if (_resolve == m_resolveFramebuffer[ii].m_resolve)
			{
				return m_resolveFramebuffer[ii].m_framebuffer;
			}
		}

		BGFX_PROFILER_SCOPE("FrameBufferVK::getFramebuffer", kColorFrame);

		const VkDevice device = s_renderVK->m_device;
		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;

		VkImageView views[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS * 2];
		uint32_t num = m_numTh;
		bx::memCopy(views, m_textureImageViews, sizeof(VkImageView) * m_numTh);

		for (uint8_t ii = 0; ii < m_numTh; ++ii)
		{
			if (0 == (_resolve & (1<<ii) ) )
			{
				continue;
			}

			if (VK_NULL_HANDLE == m_resolveImageViews[ii])
			{
				const Attachment& at = m_attachment[ii];
				const TextureVK& texture = s_renderVK->m_textures[at.handle.idx];

				const VkImageViewCreateInfo ivci =
				{
					.sType      = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
					.pNext      = NULL,
					.flags      = 0,
					.image      = texture.m_singleMsaaImage,
					.viewType   = at.numLayers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D,
					.format     = texture.getViewFormat(at.flags, BGFX_ATTACHMENT_SRGB),
					.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY },
					.subresourceRange =
					{
						.aspectMask     = texture.m_aspectFlags,
						.baseMipLevel   = at.mip,
						.levelCount     = 1,
						.baseArrayLayer = at.layer,
						.layerCount     = bx::max<uint32_t>(at.numLayers, 1),
					},
				};

				VK_CHECK(vkCreateImageView(device, &ivci, allocatorCb, &m_resolveImageViews[ii]) );
			}

			views[num++] = m_resolveImageViews[ii];
		}

		if (BX_COUNTOF(m_resolveFramebuffer) == m_numResolveFramebuffers)
		{
			s_renderVK->release(m_resolveFramebuffer[0].m_framebuffer);
			--m_numResolveFramebuffers;
			bx::memMove(&m_resolveFramebuffer[0], &m_resolveFramebuffer[1], sizeof(ResolveFramebuffer) * m_numResolveFramebuffers);
		}

		ResolveFramebuffer& resolveFramebuffer = m_resolveFramebuffer[m_numResolveFramebuffers++];
		resolveFramebuffer.m_resolve = _resolve;

		const VkFramebufferCreateInfo fci =
		{
			.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
			.pNext           = NULL,
			.flags           = 0,
			.renderPass      = getRenderPass(0, _resolve),
			.attachmentCount = num,
			.pAttachments    = &views[0],
			.width           = m_width,
			.height          = m_height,
			.layers          = m_attachment[0].numLayers,
		};

		VK_CHECK(vkCreateFramebuffer(device, &fci, allocatorCb, &resolveFramebuffer.m_framebuffer) );

		return resolveFramebuffer.m_framebuffer;
	}

	void FrameBufferVK::postReset()
	{
		BGFX_PROFILER_SCOPE("FrameBufferVK::postReset", kColorFrame);

		for (uint8_t ii = 0; ii < m_numTh; ++ii)
		{
			const TextureVK& texture = s_renderVK->m_textures[m_attachment[ii].handle.idx];

			if (NULL != texture.m_transient
			&&  !texture.m_transient->bound)
			{
				m_depth              = BGFX_INVALID_HANDLE;
				m_num                = 0;
				m_framebuffer        = VK_NULL_HANDLE;
				m_currentFramebuffer = VK_NULL_HANDLE;
				return;
			}
		}

		if (m_numTh > 0)
		{
			const VkDevice device = s_renderVK->m_device;
			const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;

			VK_CHECK(s_renderVK->getRenderPass(m_numTh, m_attachment, 0, &m_renderPass, &m_renderPassHashKey) );

			m_depth = BGFX_INVALID_HANDLE;
			m_num = 0;

			for (uint8_t ii = 0; ii < m_numTh; ++ii)
			{
				const Attachment& at = m_attachment[ii];
				const TextureVK& texture = s_renderVK->m_textures[at.handle.idx];
				VK_CHECK(texture.createView(
					  at.layer
					, at.numLayers
					, at.mip
					, 1
					, at.numLayers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D
					, texture.m_aspectFlags
					, true
					, &m_textureImageViews[ii]
					, texture.getViewFormat(at.flags, BGFX_ATTACHMENT_SRGB)
					) );

				if (texture.m_aspectFlags & VK_IMAGE_ASPECT_COLOR_BIT)
				{
					m_texture[m_num] = at.handle;
					m_num++;
				}
				else if (texture.m_aspectFlags & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) )
				{
					m_depth = at.handle;
				}
			}

			const TextureVK& firstTexture = s_renderVK->m_textures[m_attachment[0].handle.idx];
			m_width  = bx::max(firstTexture.m_width  >> m_attachment[0].mip, 1);
			m_height = bx::max(firstTexture.m_height >> m_attachment[0].mip, 1);
			m_sampler = firstTexture.m_sampler;

			VkFramebufferCreateInfo fci;
			fci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			fci.pNext = NULL;
			fci.flags = 0;
			fci.renderPass      = m_renderPass;
			fci.attachmentCount = m_numTh;
			fci.pAttachments    = &m_textureImageViews[0];
			fci.width  = m_width;
			fci.height = m_height;
			fci.layers = m_attachment[0].numLayers;

			VK_CHECK(vkCreateFramebuffer(device, &fci, allocatorCb, &m_framebuffer) );

			m_currentFramebuffer = m_framebuffer;
		}
	}

	void FrameBufferVK::update(VkCommandBuffer _commandBuffer, const SwapChain& _desc)
	{
		BGFX_PROFILER_SCOPE("FrameBufferVK::update", kColorResource);

		m_swapChain.update(_commandBuffer, m_nwh, _desc);
		VK_CHECK(s_renderVK->getRenderPass(m_swapChain, 0, &m_renderPass, &m_renderPassHashKey) );
		// Don't believe the passed size, as the Vulkan driver might have
		// specified another resolution, which we had to obey.
		m_width   = m_swapChain.m_sci.imageExtent.width;
		m_height  = m_swapChain.m_sci.imageExtent.height;
		m_sampler = m_swapChain.m_sampler;
	}

	void FrameBufferVK::resolve()
	{
		if (!m_needResolve)
		{
			return;
		}

		BGFX_PROFILER_SCOPE("FrameBufferVK::resolve", kColorFrame);

		if (NULL == m_nwh)
		{
			const Rect rect = m_resolveArea.isZeroArea()
				? Rect(0, 0, bx::narrowCast<uint16_t>(m_width), bx::narrowCast<uint16_t>(m_height) )
				: m_resolveArea
				;

			for (uint32_t ii = 0; ii < m_numTh; ++ii)
			{
				const Attachment& at = m_attachment[ii];

				if (isValid(at.handle) )
				{
					TextureVK& texture = s_renderVK->m_textures[at.handle.idx];

					if (s_renderVK->isTransientDead(texture) )
					{
						continue;
					}

					const bool resolved = false
						|| 0 != (m_resolved & (1<<ii) )
						|| 0 != (texture.m_flags & BGFX_TEXTURE_RT_TRANSIENT)
						;

					texture.resolve(s_renderVK->m_commandBuffer, at.flags, at.layer, at.numLayers, at.mip, rect, resolved);
				}
			}

			m_resolved = 0;
		}
		else if (isRenderable()
		&&       m_sampler.Count > 1
		&&       m_swapChain.m_supportsManualResolve)
		{
			m_swapChain.m_backBufferColorMsaa.m_singleMsaaImage = m_swapChain.m_backBufferColorImage[m_swapChain.m_backBufferColorIdx];
			m_swapChain.m_backBufferColorMsaa.m_currentSingleMsaaImageLayout = m_swapChain.m_backBufferColorImageLayout[m_swapChain.m_backBufferColorIdx];

			const TextureVK& msaa = m_swapChain.m_backBufferColorMsaa;
			const Rect rect(0, 0, bx::narrowCast<uint16_t>(msaa.m_width), bx::narrowCast<uint16_t>(msaa.m_height) );

			m_swapChain.m_backBufferColorMsaa.resolve(s_renderVK->m_commandBuffer, 0, 0, 1, 0, rect);

			m_swapChain.m_backBufferColorMsaa.m_singleMsaaImage = VK_NULL_HANDLE;
			m_swapChain.m_backBufferColorMsaa.m_currentSingleMsaaImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		}

		m_needResolve = false;
		m_resolveArea.clear();
	}

	uint16_t FrameBufferVK::destroy()
	{
		BGFX_PROFILER_SCOPE("FrameBufferVK::destroy", kColorFrame);

		preReset();

		if (NULL != m_nwh)
		{
			m_swapChain.destroy();
			m_nwh = NULL;
			m_needPresent = false;
		}

		m_numTh = 0;
		m_num = 0;
		m_depth = BGFX_INVALID_HANDLE;

		m_needResolve = false;
		m_resolveArea.clear();

		uint16_t denseIdx = m_denseIdx;
		m_denseIdx = UINT16_MAX;
		return denseIdx;
	}

	bool FrameBufferVK::acquire(VkCommandBuffer _commandBuffer, bool _block)
	{
		BX_ASSERT(NULL != m_nwh, "FrameBufferVK::acquire is only valid for swap-chain framebuffers.");
		BGFX_PROFILER_SCOPE("FrameBufferVK::acquire", kColorFrame);

		if (    UINT16_MAX != m_denseIdx
		&&  VK_NULL_HANDLE != m_swapChain.m_surface
		&& (m_swapChain.m_needToRecreateSwapchain || m_swapChain.m_needToRecreateSurface) )
		{
			const SwapChain desc = m_swapChain.m_desc;
			update(_commandBuffer, desc);

			// update may kick the queue and rotate the command buffer, refresh the local handle
			_commandBuffer = s_renderVK->m_commandBuffer;
		}

		const bool acquired = m_swapChain.acquire(_commandBuffer, _block);
		m_needPresent = m_swapChain.m_needPresent;
		m_currentFramebuffer = acquired
			? m_swapChain.m_backBufferFrameBuffer[m_swapChain.m_backBufferColorIdx]
			: VkFramebuffer(VK_NULL_HANDLE)
			;

		return acquired;
	}

	void FrameBufferVK::present()
	{
		BGFX_PROFILER_SCOPE("FrameBufferVK::present", kColorFrame);

		m_swapChain.present();
		m_needPresent = false;
	}

	bool FrameBufferVK::isRenderable() const
	{
		return m_currentFramebuffer != VK_NULL_HANDLE
			&& (NULL == m_nwh || m_swapChain.m_needPresent)
			;
	}

	VkResult CommandQueueVK::init(uint32_t _queueFamily, VkQueue _queue)
	{
		m_queueFamily         = _queueFamily;
		m_queue               = _queue;
		m_activeCommandBuffer = VK_NULL_HANDLE;
		m_consumeIndex        = 0;

		return reset();
	}

	VkResult CommandQueueVK::reset()
	{
		shutdown();

		m_currentFrameInFlight = 0;
		m_consumeIndex         = 0;

		m_numSignalSemaphores = 0;
		m_numWaitSemaphores   = 0;

		m_activeCommandBuffer = VK_NULL_HANDLE;
		m_currentFence        = VK_NULL_HANDLE;
		m_completedFence      = VK_NULL_HANDLE;

		m_submitted = 0;

		VkCommandPoolCreateInfo cpci;
		cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		cpci.pNext = NULL;
		cpci.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
		cpci.queueFamilyIndex = m_queueFamily;

		VkCommandBufferAllocateInfo cbai;
		cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		cbai.pNext = NULL;
		cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		cbai.commandBufferCount = 1;

		VkFenceCreateInfo fci;
		fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fci.pNext = NULL;
		fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		VkResult result = VK_SUCCESS;

		const VkAllocationCallbacks* allocatorCb = s_renderVK->m_allocatorCb;
		const VkDevice device = s_renderVK->m_device;

		for (uint32_t ii = 0, maxFrameLatency = s_renderVK->m_maxFrameLatency; ii < maxFrameLatency; ++ii)
		{
			result = vkCreateCommandPool(
				  device
				, &cpci
				, allocatorCb
				, &m_commandList[ii].m_commandPool
				);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create command queue error: vkCreateCommandPool failed %d: %s.", result, getName(result) );
				return result;
			}

			cbai.commandPool = m_commandList[ii].m_commandPool;

			result = vkAllocateCommandBuffers(
				  device
				, &cbai
				, &m_commandList[ii].m_commandBuffer
				);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create command queue error: vkAllocateCommandBuffers failed %d: %s.", result, getName(result) );
				return result;
			}

			result = vkCreateFence(
				  device
				, &fci
				, allocatorCb
				, &m_commandList[ii].m_fence
				);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Create command queue error: vkCreateFence failed %d: %s.", result, getName(result) );
				return result;
			}
		}

		return result;
	}

	void CommandQueueVK::shutdown()
	{
		kick(true);
		finish(true);

		for (uint32_t ii = 0, maxFrameLatency = s_renderVK->m_maxFrameLatency; ii < maxFrameLatency; ++ii)
		{
			vkDestroy(m_commandList[ii].m_fence);
			m_commandList[ii].m_commandBuffer = VK_NULL_HANDLE;
			vkDestroy(m_commandList[ii].m_commandPool);
		}
	}

	VkResult CommandQueueVK::alloc(VkCommandBuffer* _outCommandBuffer)
	{
		BGFX_PROFILER_SCOPE("CommandQueueVK::alloc", kColorResource);

		VkResult result = VK_SUCCESS;

		if (m_activeCommandBuffer == VK_NULL_HANDLE)
		{
			const VkDevice device = s_renderVK->m_device;
			CommandList& commandList = m_commandList[m_currentFrameInFlight];

			{
				BGFX_PROFILER_SCOPE("vkWaitForFences", kColorWait);

				result = vkWaitForFences(device, 1, &commandList.m_fence, VK_TRUE, UINT64_MAX);
			}

			if (VK_SUCCESS != result)
			{
				s_renderVK->handleDeviceLost(result);
				BX_TRACE("Allocate command buffer error: vkWaitForFences failed %d: %s.", result, getName(result) );
				return result;
			}

			result = vkResetCommandPool(device, commandList.m_commandPool, 0);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Allocate command buffer error: vkResetCommandPool failed %d: %s.", result, getName(result) );
				return result;
			}

			s_renderVK->resetDescriptorPools(m_currentFrameInFlight);

			VkCommandBufferBeginInfo cbi;
			cbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
			cbi.pNext = NULL;
			cbi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
			cbi.pInheritanceInfo = NULL;

			result = vkBeginCommandBuffer(commandList.m_commandBuffer, &cbi);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("Allocate command buffer error: vkBeginCommandBuffer failed %d: %s.", result, getName(result) );
				return result;
			}

			m_activeCommandBuffer = commandList.m_commandBuffer;
			m_currentFence = commandList.m_fence;

			s_renderVK->m_occlusionQuery.reset(m_currentFrameInFlight, m_activeCommandBuffer);

			for (TextureHandle th : m_external)
			{
				TextureVK& texture = s_renderVK->m_textures[th.idx];
				texture.setState(m_activeCommandBuffer, texture.m_sampledLayout);
			}
		}

		if (NULL != _outCommandBuffer)
		{
			*_outCommandBuffer = m_activeCommandBuffer;
		}

		return result;
	}

	void CommandQueueVK::addWaitSemaphore(VkSemaphore _semaphore, VkPipelineStageFlags _waitStage)
	{
		BX_ASSERT(m_numWaitSemaphores < BX_COUNTOF(m_waitSemaphores), "Too many wait semaphores.");

		m_waitSemaphores[m_numWaitSemaphores]      = _semaphore;
		m_waitSemaphoreStages[m_numWaitSemaphores] = _waitStage;
		m_numWaitSemaphores++;
	}

	void CommandQueueVK::addSwapChain(SwapChainVK& _swapChain)
	{
		if (VK_NULL_HANDLE != _swapChain.m_lastImageAcquiredSemaphore)
		{
			addWaitSemaphore(_swapChain.m_lastImageAcquiredSemaphore, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);

			_swapChain.m_lastImageAcquiredSemaphore = VK_NULL_HANDLE;
		}

		if (VK_NULL_HANDLE != _swapChain.m_lastImageRenderedSemaphore)
		{
			BX_ASSERT(m_numSignalSemaphores < BX_COUNTOF(m_signalSemaphores), "Too many signal semaphores.");

			m_signalSemaphores[m_numSignalSemaphores] = _swapChain.m_lastImageRenderedSemaphore;
			m_numSignalSemaphores++;
		}

		_swapChain.m_backBufferFence[_swapChain.m_backBufferColorIdx] = m_currentFence;
	}

	void CommandQueueVK::kick(bool _wait)
	{
		BGFX_PROFILER_SCOPE("CommandQueueVK::kick", kColorDraw);

		if (VK_NULL_HANDLE != m_activeCommandBuffer)
		{
			const VkDevice device = s_renderVK->m_device;

			for (TextureHandle th : m_external)
			{
				s_renderVK->m_textures[th.idx].setState(m_activeCommandBuffer, VK_IMAGE_LAYOUT_GENERAL);
			}

			setMemoryBarrier(
				  m_activeCommandBuffer
				, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
				, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
				);

			VK_CHECK(vkEndCommandBuffer(m_activeCommandBuffer) );

			m_completedFence = m_currentFence;
			m_currentFence = VK_NULL_HANDLE;

			VK_CHECK(vkResetFences(device, 1, &m_completedFence) );

			VkSubmitInfo si;
			si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			si.pNext = NULL;
			si.waitSemaphoreCount    = m_numWaitSemaphores;
			si.pWaitSemaphores       = &m_waitSemaphores[0];
			si.pWaitDstStageMask     = m_waitSemaphoreStages;
			si.commandBufferCount    = 1;
			si.pCommandBuffers       = &m_activeCommandBuffer;
			si.signalSemaphoreCount  = m_numSignalSemaphores;
			si.pSignalSemaphores     = &m_signalSemaphores[0];

			m_numWaitSemaphores   = 0;
			m_numSignalSemaphores = 0;

			{
				BGFX_PROFILER_SCOPE("vkQueueSubmit", kColorDraw);

				VkResult result = vkQueueSubmit(m_queue, 1, &si, m_completedFence);

				if (!s_renderVK->handleDeviceLost(result) )
				{
					BX_ASSERT(VK_SUCCESS == result, "vkQueueSubmit(...); VK error 0x%x: %s", result, getName(result) );
				}
			}

			if (false
			||  _wait
			||  0 != (s_renderVK->m_diagnostics & BGFX_DIAGNOSTIC_SERIALIZE) )
			{
				BGFX_PROFILER_SCOPE("vkWaitForFences", kColorWait);

				VkResult result = vkWaitForFences(device, 1, &m_completedFence, VK_TRUE, UINT64_MAX);

				if (!s_renderVK->handleDeviceLost(result) )
				{
					BX_ASSERT(VK_SUCCESS == result, "vkWaitForFences(...); VK error 0x%x: %s", result, getName(result) );
				}
			}

			m_activeCommandBuffer = VK_NULL_HANDLE;

			m_currentFrameInFlight = (m_currentFrameInFlight + 1) % s_renderVK->m_maxFrameLatency;
			m_submitted++;
		}
	}

	void CommandQueueVK::finish(bool _finishAll)
	{
		BGFX_PROFILER_SCOPE("CommandQueueVK::finish", kColorDraw);

		if (_finishAll)
		{
			for (uint32_t ii = 0, maxFrameLatency = s_renderVK->m_maxFrameLatency; ii < maxFrameLatency; ++ii)
			{
				consume();
			}

			m_consumeIndex = m_currentFrameInFlight;
		}
		else
		{
			consume();
		}
	}

	void CommandQueueVK::release(uint64_t _handle, VkObjectType _type)
	{
		Resource resource;
		resource.m_type = _type;
		resource.m_handle = _handle;
		m_release[m_currentFrameInFlight].add(resource);
	}

	void CommandQueueVK::recycleMemory(DeviceMemoryAllocationVK _mem)
	{
		m_recycleAllocs[m_currentFrameInFlight].add(_mem);
	}

	void CommandQueueVK::releaseTransientStaging(TransientStaging* _staging)
	{
		m_transientStaging[m_currentFrameInFlight].add(_staging);
	}

	void CommandQueueVK::release(void (*_fn)(void*), void* _userData)
	{
		m_releaseCallback[m_currentFrameInFlight].add({ .m_fn = _fn, .m_userData = _userData });
	}

	void CommandQueueVK::consume()
	{
		BGFX_PROFILER_SCOPE("CommandQueueVK::consume", kColorResource);

		m_consumeIndex = (m_consumeIndex + 1) % s_renderVK->m_maxFrameLatency;

		for (DeviceMemoryAllocationVK& alloc : m_recycleAllocs[m_consumeIndex])
		{
			if (DeviceMemoryAllocationVK::kDedicated != alloc.blockIdx)
			{
				s_renderVK->m_memoryAllocator.free(alloc);
			}
			else
			{
				s_renderVK->m_memoryLru.recycle(alloc);
			}
		}

		m_recycleAllocs[m_consumeIndex].clear();

		for (TransientStaging* staging : m_transientStaging[m_consumeIndex])
		{
			bx::atomicStore<int32_t>(&staging->m_state, TransientStaging::Ready);
		}

		m_transientStaging[m_consumeIndex].clear();

		for (const Resource& resource : m_release[m_consumeIndex])
		{
			switch (resource.m_type)
			{
			case VK_OBJECT_TYPE_BUFFER:                destroy<VkBuffer             >(resource.m_handle); break;
			case VK_OBJECT_TYPE_IMAGE_VIEW:            destroy<VkImageView          >(resource.m_handle); break;
			case VK_OBJECT_TYPE_IMAGE:                 destroy<VkImage              >(resource.m_handle); break;
			case VK_OBJECT_TYPE_FRAMEBUFFER:           destroy<VkFramebuffer        >(resource.m_handle); break;
			case VK_OBJECT_TYPE_PIPELINE_LAYOUT:       destroy<VkPipelineLayout     >(resource.m_handle); break;
			case VK_OBJECT_TYPE_PIPELINE:              destroy<VkPipeline           >(resource.m_handle); break;
			case VK_OBJECT_TYPE_QUERY_POOL:            destroy<VkQueryPool          >(resource.m_handle); break;
			case VK_OBJECT_TYPE_DESCRIPTOR_SET:        destroy<VkDescriptorSet      >(resource.m_handle); break;
			case VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT: destroy<VkDescriptorSetLayout>(resource.m_handle); break;
			case VK_OBJECT_TYPE_RENDER_PASS:           destroy<VkRenderPass         >(resource.m_handle); break;
			case VK_OBJECT_TYPE_SAMPLER:               destroy<VkSampler            >(resource.m_handle); break;
			case VK_OBJECT_TYPE_SEMAPHORE:             destroy<VkSemaphore          >(resource.m_handle); break;
			case VK_OBJECT_TYPE_SURFACE_KHR:           destroy<VkSurfaceKHR         >(resource.m_handle); break;
			case VK_OBJECT_TYPE_SWAPCHAIN_KHR:         destroy<VkSwapchainKHR       >(resource.m_handle); break;
			case VK_OBJECT_TYPE_DEVICE_MEMORY:         destroy<VkDeviceMemory       >(resource.m_handle); break;
			default:
				BX_ASSERT(false, "Invalid resource type: %d", resource.m_type);
				break;
			}
		}

		m_release[m_consumeIndex].clear();

		for (const Callback& callback : m_releaseCallback[m_consumeIndex])
		{
			callback.m_fn(callback.m_userData);
		}

		m_releaseCallback[m_consumeIndex].clear();
	}

	void CommandQueueVK::addExternal(TextureHandle _handle)
	{
		m_external.add(_handle);
	}

	void CommandQueueVK::removeExternal(TextureHandle _handle)
	{
		for (uint32_t ii = 0, num = m_external.getCount(); ii < num; ++ii)
		{
			if (m_external[ii].idx == _handle.idx)
			{
				m_external.remove(ii, bx::kOrdered);
				return;
			}
		}

		BX_ASSERT(false, "Removing external texture failed!");
	}

	static bool blitReadsSingleMsaa(const TextureVK& _src, const TextureVK& _dst)
	{
		return true
			&& VK_NULL_HANDLE != _src.m_singleMsaaImage
			&& 1 == _dst.m_sampler.Count
			;
	}

	void RendererContextVK::submitBlitBatch(BlitState& _bs, uint16_t _view, uint16_t _limit)
	{
		constexpr uint32_t kMaxItems = 128;
		VkImageLayout srcLayouts[kMaxItems];
		VkImageLayout dstLayouts[kMaxItems];

		uint32_t numItems = 0;

		BlitState bs0 = _bs;

		while (bs0.hasItem(_view)
		&&     bs0.m_key.m_view < _limit
		&&     numItems < kMaxItems)
		{
			const uint32_t item = numItems++;

			const BlitItem& blit = bs0.advance();

			srcLayouts[item] = VK_IMAGE_LAYOUT_UNDEFINED;
			dstLayouts[item] = VK_IMAGE_LAYOUT_UNDEFINED;

			if (blit.m_src.isBuffer()
			&&  blit.m_dst.isBuffer() )
			{
				continue;
			}

			if (blit.m_src.isBuffer() )
			{
				dstLayouts[item] = m_textures[blit.m_dst.idx].m_currentImageLayout;
				continue;
			}

			if (blit.m_dst.isBuffer() )
			{
				srcLayouts[item] = m_textures[blit.m_src.idx].m_currentImageLayout;
				continue;
			}

			TextureVK& src = m_textures[blit.m_src.idx];
			TextureVK& dst = m_textures[blit.m_dst.idx];

			uint8_t resolveFlags = BGFX_ATTACHMENT_NONE;

			if (blitReadsSingleMsaa(src, dst)
			&&  0 == blit.m_srcMip
			&&  findPendingResolve(TextureHandle{blit.m_src.idx}, resolveFlags) )
			{
				const Rect rect(0, 0, bx::narrowCast<uint16_t>(src.m_width), bx::narrowCast<uint16_t>(src.m_height) );
				src.resolve(m_commandBuffer, resolveFlags & BGFX_ATTACHMENT_SRGB, blit.m_srcZ, 1, 0, rect);
			}

			srcLayouts[item] = blitReadsSingleMsaa(src, dst)
				? src.m_currentSingleMsaaImageLayout
				: src.m_currentImageLayout
				;
			dstLayouts[item] = dst.m_currentImageLayout;
		}

		bs0 = _bs;

		for (uint32_t item = 0; item < numItems; ++item)
		{
			const BlitItem& blit = bs0.advance();

			if (blit.m_src.isBuffer()
			&&  blit.m_dst.isBuffer() )
			{
				const BufferVK& srcBuf = getBuffer(blit.m_src);
				const BufferVK& dstBuf = getBuffer(blit.m_dst);

				setMemoryBarrier(
					  m_commandBuffer
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, VK_PIPELINE_STAGE_TRANSFER_BIT
					);

				VkBufferCopy region;
				region.srcOffset = blit.m_srcOffset;
				region.dstOffset = blit.m_dstOffset;
				region.size      = blit.m_size;
				vkCmdCopyBuffer(m_commandBuffer, srcBuf.m_buffer, dstBuf.m_buffer, 1, &region);

				setMemoryBarrier(
					  m_commandBuffer
					, VK_PIPELINE_STAGE_TRANSFER_BIT
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					);

				continue;
			}

			if (blit.m_src.isBuffer()
			||  blit.m_dst.isBuffer() )
			{
				const bool toBuffer = blit.m_dst.isBuffer();

				TextureVK& texture = m_textures[toBuffer ? blit.m_src.idx : blit.m_dst.idx];
				const BufferVK& buffer = getBuffer(toBuffer ? blit.m_dst : blit.m_src);

				BX_ASSERT(1 == texture.m_sampler.Count, "Can't blit between buffer and MSAA texture.");

				texture.setState(
					  m_commandBuffer
					, toBuffer
						? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
						: VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
					);

				setMemoryBarrier(
					  m_commandBuffer
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, VK_PIPELINE_STAGE_TRANSFER_BIT
					);

				const bool is3D = VK_IMAGE_VIEW_TYPE_3D == texture.m_type;
				const uint32_t depth = bx::max<uint32_t>(1, blit.m_depth);
				const uint16_t z = toBuffer ? blit.m_srcZ : blit.m_dstZ;
				const uint8_t  mip = toBuffer ? blit.m_srcMip : blit.m_dstMip;
				const uint16_t x   = toBuffer ? blit.m_srcX   : blit.m_dstX;
				const uint16_t y   = toBuffer ? blit.m_srcY   : blit.m_dstY;
				const uint32_t mipWidth  = bx::max<uint32_t>(1, texture.m_width  >> mip);
				const uint32_t mipHeight = bx::max<uint32_t>(1, texture.m_height >> mip);

				uint32_t rowLength, imageHeight;
				calcTextureRegionTexelPitch(
					  rowLength
					, imageHeight
					, TextureFormat::Enum(texture.m_textureFormat)
					, blit.m_rowPitch
					, blit.m_slicePitch
					);

				const VkBufferImageCopy region =
				{
					.bufferOffset      = toBuffer ? blit.m_dstOffset : blit.m_srcOffset,
					.bufferRowLength   = rowLength,
					.bufferImageHeight = imageHeight,
					.imageSubresource  =
					{
						.aspectMask     = texture.m_aspectFlags,
						.mipLevel       = mip,
						.baseArrayLayer = is3D ? 0u : uint32_t(z),
						.layerCount     = is3D ? 1u : depth,
					},
					.imageOffset =
					{
						.x = x,
						.y = y,
						.z = is3D ? z : 0,
					},
					.imageExtent =
					{
						.width  = bx::min<uint32_t>(blit.m_width,  mipWidth  - x),
						.height = bx::min<uint32_t>(blit.m_height, mipHeight - y),
						.depth  = is3D ? depth : 1,
					},
				};

				if (toBuffer)
				{
					vkCmdCopyImageToBuffer(
						  m_commandBuffer
						, texture.m_textureImage
						, texture.m_currentImageLayout
						, buffer.m_buffer
						, 1
						, &region
						);
				}
				else
				{
					vkCmdCopyBufferToImage(
						  m_commandBuffer
						, buffer.m_buffer
						, texture.m_textureImage
						, texture.m_currentImageLayout
						, 1
						, &region
						);
				}

				setMemoryBarrier(
					  m_commandBuffer
					, VK_PIPELINE_STAGE_TRANSFER_BIT
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					);

				continue;
			}

			TextureVK& src = m_textures[blit.m_src.idx];
			TextureVK& dst = m_textures[blit.m_dst.idx];

			const bool srcSingleMsaa = blitReadsSingleMsaa(src, dst);

			src.setState(
				  m_commandBuffer
				, blit.m_src.idx == blit.m_dst.idx
					? VK_IMAGE_LAYOUT_GENERAL
					: VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
				, srcSingleMsaa
				);

			if (blit.m_src.idx != blit.m_dst.idx)
			{
				dst.setState(m_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
			}

			const uint16_t srcSamples = srcSingleMsaa ? 1 : src.m_sampler.Count;
			const uint16_t dstSamples = dst.m_sampler.Count;

			const bool resolve = true
				&& 1 <  srcSamples
				&& 1 == dstSamples
				&& VK_IMAGE_ASPECT_COLOR_BIT == src.m_aspectFlags
				&& VK_IMAGE_ASPECT_COLOR_BIT == dst.m_aspectFlags
				;

			BX_ASSERT(
				  srcSamples == dstSamples || resolve
				, "Mismatching texture sample count (%d != %d)."
				, srcSamples
				, dstSamples
				);

			const uint32_t srcMipWidth  = bx::max<uint32_t>(1, src.m_width  >> blit.m_srcMip);
			const uint32_t srcMipHeight = bx::max<uint32_t>(1, src.m_height >> blit.m_srcMip);
			const uint32_t dstMipWidth  = bx::max<uint32_t>(1, dst.m_width  >> blit.m_dstMip);
			const uint32_t dstMipHeight = bx::max<uint32_t>(1, dst.m_height >> blit.m_dstMip);
			const uint32_t depth        = bx::max<uint32_t>(1, blit.m_depth);

			const bool isSrc3D = VK_IMAGE_VIEW_TYPE_3D == src.m_type;
			const bool isDst3D = VK_IMAGE_VIEW_TYPE_3D == dst.m_type;

			const VkImageCopy copyInfo =
			{
				.srcSubresource =
				{
					.aspectMask     = src.m_aspectFlags,
					.mipLevel       = blit.m_srcMip,
					.baseArrayLayer = isSrc3D ? 0u : uint32_t(blit.m_srcZ),
					.layerCount     = isSrc3D ? 1u : depth,
				},
				.srcOffset =
				{
					.x = blit.m_srcX,
					.y = blit.m_srcY,
					.z = isSrc3D ? blit.m_srcZ : 0,
				},
				.dstSubresource =
				{
					.aspectMask     = dst.m_aspectFlags,
					.mipLevel       = blit.m_dstMip,
					.baseArrayLayer = isDst3D ? 0u : uint32_t(blit.m_dstZ),
					.layerCount     = isDst3D ? 1u : depth,
				},
				.dstOffset =
				{
					.x = blit.m_dstX,
					.y = blit.m_dstY,
					.z = isDst3D ? blit.m_dstZ : 0,
				},
				.extent =
				{
					.width = bx::min<uint32_t>(
						  blit.m_width
						, srcMipWidth - blit.m_srcX
						, dstMipWidth - blit.m_dstX
						),
					.height = bx::min<uint32_t>(
						  blit.m_height
						, srcMipHeight - blit.m_srcY
						, dstMipHeight - blit.m_dstY
						),
					.depth = isSrc3D || isDst3D ? depth : 1,
				},
			};

			const bimg::ImageBlockInfo& srcBlockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(src.m_textureFormat) );
			const bimg::ImageBlockInfo& dstBlockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(dst.m_textureFormat) );

			const auto isBlockRegion = [&](const bimg::ImageBlockInfo& _blockInfo, const VkOffset3D& _offset, uint32_t _mipWidth, uint32_t _mipHeight)
			{
				return true
					&& (0 == copyInfo.extent.width  % _blockInfo.blockWidth  || uint32_t(_offset.x) + copyInfo.extent.width  == _mipWidth )
					&& (0 == copyInfo.extent.height % _blockInfo.blockHeight || uint32_t(_offset.y) + copyInfo.extent.height == _mipHeight)
					;
			};

			const bool stageCompressed = true
				&& !resolve
				&& !srcSingleMsaa
				&& blit.m_src.idx != blit.m_dst.idx
				&& bimg::isCompressed(bimg::TextureFormat::Enum(src.m_textureFormat) )
				&& ( (isSrc3D && (0 != srcMipWidth % srcBlockInfo.blockWidth || 0 != srcMipHeight % srcBlockInfo.blockHeight) )
				||   (isDst3D && (0 != dstMipWidth % dstBlockInfo.blockWidth || 0 != dstMipHeight % dstBlockInfo.blockHeight) )
				||   !isBlockRegion(srcBlockInfo, copyInfo.srcOffset, srcMipWidth, srcMipHeight)
				||   !isBlockRegion(dstBlockInfo, copyInfo.dstOffset, dstMipWidth, dstMipHeight) )
				;

			if (stageCompressed)
			{
				const uint32_t numBlocksX = (copyInfo.extent.width  + srcBlockInfo.blockWidth  - 1) / srcBlockInfo.blockWidth;
				const uint32_t numBlocksY = (copyInfo.extent.height + srcBlockInfo.blockHeight - 1) / srcBlockInfo.blockHeight;
				const uint32_t size       = numBlocksX * numBlocksY * srcBlockInfo.blockSize * depth;

				StagingBufferVK stagingBuffer = allocFromScratchStagingBuffer(size, srcBlockInfo.blockSize);

				const VkBufferImageCopy toBuffer =
				{
					.bufferOffset      = stagingBuffer.m_offset,
					.bufferRowLength   = 0,
					.bufferImageHeight = 0,
					.imageSubresource  = copyInfo.srcSubresource,
					.imageOffset       = copyInfo.srcOffset,
					.imageExtent       =
					{
						.width  = bx::min<uint32_t>(numBlocksX * srcBlockInfo.blockWidth,  srcMipWidth  - blit.m_srcX),
						.height = bx::min<uint32_t>(numBlocksY * srcBlockInfo.blockHeight, srcMipHeight - blit.m_srcY),
						.depth  = isSrc3D ? depth : 1,
					},
				};

				vkCmdCopyImageToBuffer(
					  m_commandBuffer
					, src.m_textureImage
					, src.m_currentImageLayout
					, stagingBuffer.m_buffer
					, 1
					, &toBuffer
					);

				setMemoryBarrier(
					  m_commandBuffer
					, VK_PIPELINE_STAGE_TRANSFER_BIT
					, VK_PIPELINE_STAGE_TRANSFER_BIT
					);

				const VkBufferImageCopy fromBuffer =
				{
					.bufferOffset      = stagingBuffer.m_offset,
					.bufferRowLength   = numBlocksX * srcBlockInfo.blockWidth,
					.bufferImageHeight = numBlocksY * srcBlockInfo.blockHeight,
					.imageSubresource  = copyInfo.dstSubresource,
					.imageOffset       = copyInfo.dstOffset,
					.imageExtent       =
					{
						.width  = bx::min<uint32_t>(numBlocksX * dstBlockInfo.blockWidth,  dstMipWidth  - blit.m_dstX),
						.height = bx::min<uint32_t>(numBlocksY * dstBlockInfo.blockHeight, dstMipHeight - blit.m_dstY),
						.depth  = isDst3D ? depth : 1,
					},
				};

				vkCmdCopyBufferToImage(
					  m_commandBuffer
					, stagingBuffer.m_buffer
					, dst.m_textureImage
					, dst.m_currentImageLayout
					, 1
					, &fromBuffer
					);

				if (!stagingBuffer.m_isFromScratch)
				{
					release(stagingBuffer.m_buffer);
					recycleMemory(stagingBuffer.m_deviceMem);
				}
			}
			else if (resolve)
			{
				const VkImageResolve resolveInfo =
				{
					.srcSubresource = copyInfo.srcSubresource,
					.srcOffset      = copyInfo.srcOffset,
					.dstSubresource = copyInfo.dstSubresource,
					.dstOffset      = copyInfo.dstOffset,
					.extent         = copyInfo.extent,
				};

				vkCmdResolveImage(
					  m_commandBuffer
					, src.m_textureImage
					, src.m_currentImageLayout
					, dst.m_textureImage
					, dst.m_currentImageLayout
					, 1
					, &resolveInfo
					);
			}
			else
			{
				vkCmdCopyImage(
					  m_commandBuffer
					, srcSingleMsaa ? src.m_singleMsaaImage : src.m_textureImage
					, srcSingleMsaa ? src.m_currentSingleMsaaImageLayout : src.m_currentImageLayout
					, dst.m_textureImage
					, dst.m_currentImageLayout
					, 1
					, &copyInfo
					);
			}

			setMemoryBarrier(
				  m_commandBuffer
				, VK_PIPELINE_STAGE_TRANSFER_BIT
				, VK_PIPELINE_STAGE_TRANSFER_BIT
				);
		}

		for (uint32_t item = 0; item < numItems; ++item)
		{
			const BlitItem& blit = _bs.advance();

			if (blit.m_src.isBuffer()
			&&  blit.m_dst.isBuffer() )
			{
				continue;
			}

			if (blit.m_src.isBuffer() )
			{
				m_textures[blit.m_dst.idx].setState(m_commandBuffer, dstLayouts[item]);
				continue;
			}

			if (blit.m_dst.isBuffer() )
			{
				m_textures[blit.m_src.idx].setState(m_commandBuffer, srcLayouts[item]);
				continue;
			}

			TextureVK& src = m_textures[blit.m_src.idx];
			TextureVK& dst = m_textures[blit.m_dst.idx];

			src.setState(m_commandBuffer, srcLayouts[item], blitReadsSingleMsaa(src, dst) );
			dst.setState(m_commandBuffer, dstLayouts[item]);
		}
	}

	void RendererContextVK::submitBlit(BlitState& _bs, uint16_t _view)
	{
		BGFX_PROFILER_SCOPE("RendererContextVK::submitBlit", kColorFrame);

		while (_bs.hasItem(_view) )
		{
			transientActivate(_bs.m_key.m_view);
			submitBlitBatch(_bs, _view, transientNextFirst() );
		}
	}

	struct TransientFrameBufferResetVK
	{
		void operator()(FrameBufferVK& _frameBuffer) const
		{
			if (_frameBuffer.isSwapChain() )
			{
				return;
			}

			for (uint32_t ii = 0, num = _frameBuffer.m_numTh; ii < num; ++ii)
			{
				const TextureHandle handle = _frameBuffer.m_attachment[ii].handle;

				if (isValid(handle)
				&&  changed->get(handle.idx) )
				{
					_frameBuffer.preReset();
					_frameBuffer.postReset();
					return;
				}
			}
		}

		const RendererContextVK::TextureBits* changed;
	};

	static int32_t transientPlaceSizeCompare(const void* _lhs, const void* _rhs)
	{
		using TransientPlace = RendererContextVK::TransientPlace;
		const TransientPlace& lhs = *(const TransientPlace*)_lhs;
		const TransientPlace& rhs = *(const TransientPlace*)_rhs;

		if (lhs.size != rhs.size)
		{
			return lhs.size > rhs.size ? -1 : 1;
		}

		return int32_t(lhs.handle) - int32_t(rhs.handle);
	}

	static int32_t transientPlaceFirstCompare(const void* _lhs, const void* _rhs)
	{
		using TransientPlace = RendererContextVK::TransientPlace;
		const TransientPlace& lhs = *(const TransientPlace*)_lhs;
		const TransientPlace& rhs = *(const TransientPlace*)_rhs;

		if (lhs.first != rhs.first)
		{
			return int32_t(lhs.first) - int32_t(rhs.first);
		}

		return int32_t(lhs.handle) - int32_t(rhs.handle);
	}

	void RendererContextVK::transientPlace(const Frame* _render)
	{
		m_transientPlaces.clear();
		m_transientNext = 0;
		++m_transientFrame;

		uint32_t memoryTypeBits = UINT32_MAX;

		for (uint32_t ii = 0, num = _render->m_transientLifetimes.getCount(); ii < num; ++ii)
		{
			const TransientLifetime& lifetime = _render->m_transientLifetimes[ii];
			TextureVK& texture = m_textures[lifetime.handle];

			if (NULL == texture.m_transient)
			{
				continue;
			}

			texture.m_transient->last = lifetime.last;
			memoryTypeBits &= texture.m_transient->memoryTypeBits;

			m_transientPlaces.add(
				{
					.size           = texture.m_transient->size,
					.alignment      = texture.m_transient->alignment,
					.offset         = 0,
					.memoryTypeBits = texture.m_transient->memoryTypeBits,
					.handle         = lifetime.handle,
					.first          = lifetime.first,
					.last           = lifetime.last,
				});
		}

		uint32_t numPlaces = m_transientPlaces.getCount();
		bx::quickSort(m_transientPlaces.getPtr(), numPlaces, sizeof(TransientPlace), transientPlaceSizeCompare);

		int32_t memoryType = 0 < numPlaces
			? selectMemoryType(memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
			: m_transientMemoryType
			;

		if (0 < numPlaces
		&&  0 > memoryType)
		{
			memoryType = selectMemoryType(m_transientPlaces[0].memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

			for (uint32_t ii = numPlaces; 0 < ii; --ii)
			{
				const TransientPlace& place = m_transientPlaces[ii - 1];

				if (0 == (place.memoryTypeBits & (1u << memoryType) ) )
				{
					m_transientPlaced.set(place.handle, false);
					m_textures[place.handle].transientFallback();
					m_transientPlaces.remove(ii - 1, bx::kOrdered);
				}
			}

			numPlaces = m_transientPlaces.getCount();
		}

		uint64_t heapSize = 0;
		m_transientUsed   = 0;

		for (uint32_t ii = 0; ii < numPlaces; ++ii)
		{
			TransientPlace& at = m_transientPlaces[ii];

			for (bool moved = true; moved;)
			{
				moved = false;

				for (uint32_t jj = 0; jj < ii; ++jj)
				{
					const TransientPlace& placed = m_transientPlaces[jj];

					if (true
					&&  at.first      <= placed.last
					&&  placed.first  <= at.last
					&&  at.offset     <  placed.offset + placed.size
					&&  placed.offset <  at.offset + at.size)
					{
						at.offset = bx::alignUp(placed.offset + placed.size, size_t(at.alignment) );
						moved     = true;
					}
				}
			}

			heapSize = bx::max(heapSize, uint64_t(bx::alignUp(at.offset + at.size, size_t(at.alignment) ) ) );
			m_transientUsed += int64_t(bx::alignUp(at.size, size_t(at.alignment) ) );
		}

		m_transientNeeded = int64_t(heapSize);

		TextureBits changed;
		changed.setCount(BGFX_CONFIG_MAX_TEXTURES);
		changed.clear(true);

		const bool oversized = true
			&& 0 != m_transientKeepFrames
			&& 2*heapSize < m_transientMemorySize
			;

		m_transientOversized = oversized ? m_transientOversized + 1 : 0;

		if (heapSize > m_transientMemorySize
		||  memoryType != m_transientMemoryType
		||  m_transientOversized > m_transientKeepFrames)
		{
			transientMemoryCreate(heapSize, memoryType, changed);
			m_transientOversized = 0;
		}

		for (uint32_t ii = 0; ii < numPlaces; ++ii)
		{
			const TransientPlace& place = m_transientPlaces[ii];
			TextureVK& texture = m_textures[place.handle];
			const TransientTextureVK& tt = *texture.m_transient;

			if (!tt.bound
			||  tt.heapGeneration != m_transientGeneration
			||  tt.offset         != place.offset)
			{
				texture.transientBind(m_transientMemory, place.offset, m_transientGeneration);
				m_transientPlaced.set(place.handle, true);
				changed.set(place.handle, true);
			}
		}

		if (changed.begin() != changed.end() )
		{
			m_frameBuffers.each(TransientFrameBufferResetVK{ .changed = &changed });
		}

		bx::quickSort(m_transientPlaces.getPtr(), numPlaces, sizeof(TransientPlace), transientPlaceFirstCompare);
	}

	void RendererContextVK::transientMemoryCreate(uint64_t _size, int32_t _memoryType, TextureBits& _changed)
	{
		for (uint32_t handle : m_transientPlaced)
		{
			m_textures[uint16_t(handle)].transientUnbind();
			_changed.set(handle, true);
		}

		m_transientPlaced.clear(true);

		if (VK_NULL_HANDLE != m_transientMemory)
		{
			m_heapAllocated[m_memoryProperties.memoryTypes[m_transientMemoryType].heapIndex] -= int64_t(m_transientMemorySize);
			memoryTrack(MemoryType::RenderTarget, -int64_t(m_transientMemorySize) );
			release(m_transientMemory);
		}

		m_transientMemorySize = 0;
		m_transientMemoryType = _memoryType;
		++m_transientGeneration;

		if (0 == _size)
		{
			return;
		}

		VkMemoryAllocateInfo mai;
		mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		mai.pNext           = NULL;
		mai.allocationSize  = bx::alignUp(_size, size_t(MemoryAllocatorVK::kMinSlabSize) );
		mai.memoryTypeIndex = uint32_t(_memoryType);

		const VkResult result = vkAllocateMemory(m_device, &mai, m_allocatorCb, &m_transientMemory);
		BGFX_FATAL(VK_SUCCESS == result, Fatal::UnableToCreateTexture, "Failed to allocate transient texture memory (%" PRIu64 " bytes): %d.", mai.allocationSize, result);

		m_transientMemorySize = mai.allocationSize;
		m_heapAllocated[m_memoryProperties.memoryTypes[_memoryType].heapIndex] += int64_t(m_transientMemorySize);
		memoryTrack(MemoryType::RenderTarget, int64_t(m_transientMemorySize) );
	}

	void RendererContextVK::transientActivate(uint16_t _pos)
	{
		constexpr uint32_t kMaxBarriers = 32;
		VkImageMemoryBarrier barrier[kMaxBarriers];
		uint32_t numBarriers = 0;

		for (uint32_t num = m_transientPlaces.getCount(); m_transientNext < num && m_transientPlaces[m_transientNext].first <= _pos; ++m_transientNext)
		{
			TextureVK& texture = m_textures[m_transientPlaces[m_transientNext].handle];
			TransientTextureVK& tt = *texture.m_transient;
			tt.activeFrame = m_transientFrame;

			const VkImageLayout layout = 0 != (tt.ici.usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
				? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
				: 0 != (tt.ici.usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
				? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
				: texture.m_sampledLayout
				;

			for (uint32_t ii = 0, numImages = tt.hasResolve ? 2 : 1; ii < numImages; ++ii)
			{
				if (kMaxBarriers == numBarriers)
				{
					vkCmdPipelineBarrier(m_commandBuffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 0, NULL, numBarriers, barrier);
					numBarriers = 0;
				}

				const bool resolve = 1 == ii;

				barrier[numBarriers] =
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = VK_ACCESS_MEMORY_WRITE_BIT,
					.dstAccessMask       = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
					.oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED,
					.newLayout           = resolve ? texture.m_sampledLayout : layout,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = resolve ? texture.m_singleMsaaImage : texture.m_textureImage,
					.subresourceRange    =
					{
						.aspectMask     = texture.m_aspectFlags,
						.baseMipLevel   = 0,
						.levelCount     = VK_REMAINING_MIP_LEVELS,
						.baseArrayLayer = 0,
						.layerCount     = VK_REMAINING_ARRAY_LAYERS,
					},
				};
				++numBarriers;
			}

			texture.m_currentImageLayout           = layout;
			texture.m_currentSingleMsaaImageLayout = tt.hasResolve ? texture.m_sampledLayout : VK_IMAGE_LAYOUT_UNDEFINED;
		}

		if (0 < numBarriers)
		{
			vkCmdPipelineBarrier(m_commandBuffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 0, NULL, numBarriers, barrier);
		}
	}

	void RendererContextVK::submitUniformCache(UniformCacheState& _ucs, uint16_t _view)
	{
		while (_ucs.hasItem(_view) )
		{
			const UniformCacheItem& uci = _ucs.advance();

			bx::memCopy(m_uniforms[uci.m_handle], &_ucs.m_frame->m_uniformCacheFrame.m_data[uci.m_offset], uci.m_size);
		}
	}

	void RendererContextVK::submit(Frame* _render, const ClearQuad& /*_clearQuad*/, const MipGen& /*_mipGen*/, TextVideoMemBlitter& _textVideoMemBlitter)
	{
		m_indexBuffers.freeUnused();
		m_vertexBuffers.freeUnused();
		m_shaders.freeUnused();
		m_program.freeUnused();
		m_textures.freeUnused();
		m_frameBuffers.freeUnused();

		if (m_lost
		||  updateResolution(_render->m_mainSwapChain, _render->m_reset) )
		{
			return;
		}

		if (_render->m_capture)
		{
			renderDocTriggerCapture();
		}

		BGFX_VK_PROFILER_BEGIN_LITERAL("rendererSubmit", kColorFrame);

		int64_t timeBegin = bx::getHPCounter();
		int64_t captureElapsed = 0;

		uint32_t frameQueryIdx = UINT32_MAX;

		if (m_timerQuerySupport)
		{
			m_gpuTimer.resize(getNumTimerQueries(_render, m_gpuTimer.m_control.getSize() ) );
			frameQueryIdx = m_gpuTimer.begin(kTimerResultFrame, _render->m_frameNum);
		}

		{
			BGFX_PROFILER_SCOPE("bgfx/Update transient index buffer", kColorResource);

			for (const TransientBufferChunk& chunk : _render->m_transientIb.m_chunks)
			{
				updateTransient(m_indexBuffers[chunk.m_handle], chunk);
			}
		}

		{
			BGFX_PROFILER_SCOPE("bgfx/Update transient vertex buffer", kColorResource);

			for (const TransientBufferChunk& chunk : _render->m_transientVb.m_chunks)
			{
				updateTransient(m_vertexBuffers[chunk.m_handle], chunk);
			}
		}

		_render->sort();

		RenderDraw currentState;
		currentState.clear();
		currentState.m_stateFlags = BGFX_STATE_NONE;
		currentState.m_stencil    = packStencil(BGFX_STENCIL_NONE, BGFX_STENCIL_NONE);
		uint64_t stateMask   = UINT64_MAX;
		uint64_t stencilMask = UINT64_MAX;

		static ViewState viewState;
		viewState.reset(_render);

		bool wireframe = !!(_render->m_debug&BGFX_DEBUG_WIREFRAME);
		setDebugWireframe(wireframe);

		ProgramHandle currentProgram = BGFX_INVALID_HANDLE;
		bool hasPredefined = false;
		VkPipeline currentPipeline = VK_NULL_HANDLE;
		VkDescriptorSet currentDescriptorSet = VK_NULL_HANDLE;
		uint32_t currentBindHash = 0;
		uint32_t descriptorSetCount = 0;
		ChunkedScratchBufferOffset currentSbo = { .buffer = VK_NULL_HANDLE, .offsets = { 0, 0 } };
		uint32_t currentNumOffsets = 0;

		struct PipelineState
		{
			const VertexLayout* layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];
			VkPipeline          pipeline;
			uint64_t            state;
			uint64_t            stencil;
			uint32_t            rgba;
			uint32_t            sampleMask;
			uint16_t            program;
			uint16_t            fbh;
			DepthControl        depthControl;
			uint8_t             numStreams;
			uint8_t             numInstanceData;
			bool                valid;
		};

		PipelineState pipelineState;
		bx::memSet(&pipelineState, 0, sizeof(PipelineState) );

		VkIndexType currentIndexFormat = VK_INDEX_TYPE_MAX_ENUM;
		uint16_t view = UINT16_MAX;
		const View* renderView = &_render->view(0);
		char viewName[BGFX_CONFIG_MAX_VIEW_NAME] = "";
		FrameBufferHandle fbh = { BGFX_CONFIG_MAX_FRAME_BUFFERS };

		UniformCacheState ucs(_render);
		BlitState bs(_render);
		RenderItemIterator rii(_render);

		uint64_t blendFactor = UINT64_MAX;

		bool isFrameBufferValid = false;

		const uint64_t f0 = BGFX_STATE_BLEND_FACTOR;
		const uint64_t f1 = BGFX_STATE_BLEND_INV_FACTOR;
		const uint64_t f2 = BGFX_STATE_BLEND_FACTOR<<4;
		const uint64_t f3 = BGFX_STATE_BLEND_INV_FACTOR<<4;
		const uint64_t f4 = BGFX_STATE_BLEND_FACTOR<<8;
		const uint64_t f5 = BGFX_STATE_BLEND_INV_FACTOR<<8;
		const uint64_t f6 = BGFX_STATE_BLEND_FACTOR<<12;
		const uint64_t f7 = BGFX_STATE_BLEND_INV_FACTOR<<12;

		ChunkedScratchBufferVK& uniformScratchBuffer = m_uniformScratchBuffer;
		uniformScratchBuffer.begin();

		StagingScratchBufferVK& stagingScratchBuffer = m_scratchStagingBuffer[m_cmd.m_currentFrameInFlight];

		setMemoryBarrier(
			  m_commandBuffer
			, VK_PIPELINE_STAGE_TRANSFER_BIT
			, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT
			);

		VkRenderPassBeginInfo rpbi;
		rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		rpbi.pNext = NULL;
		rpbi.clearValueCount = 0;
		rpbi.pClearValues    = NULL;

		bool beginRenderPass = false;

		Profiler<TimerQueryVK> profiler(
			  _render
			, m_gpuTimer
			, m_timerQuerySupport
			);

		m_occlusionQuery.flush(_render);

		if (0 == (_render->m_debug&(BGFX_DEBUG_IFH|BGFX_DEBUG_WIREFRAME) )
		&&  _render->m_flush)
		{
			requestPipelines(_render);
		}

		if (0 == (_render->m_debug&BGFX_DEBUG_IFH) )
		{
			viewState.m_rect = _render->view(0).m_rect;

			transientPlace(_render);
			m_transientPos = 0;

			while (rii.next() )
			{
				const SortKey&    key         = rii.m_key;
				const bool        isCompute   = rii.m_isCompute;
				const bool        viewChanged = rii.m_viewChanged;
				const RenderItem& renderItem  = *rii.m_renderItem;
				const uint32_t    bindIdx     = rii.m_bindIdx;
				const RenderBind& renderBind  = *rii.m_renderBind;

				if (viewChanged)
				{
					view = key.m_view;
					renderView = &_render->view(view);
					viewState.setView(*renderView);
					currentProgram = BGFX_INVALID_HANDLE;
					hasPredefined = false;
					m_transientPos = _render->m_viewOrder[view];

					if (transientNextFirst() <= m_transientPos)
					{
						if (beginRenderPass)
						{
							vkCmdEndRenderPass(m_commandBuffer);
							beginRenderPass = false;
						}

						transientActivate(m_transientPos);
					}

					if (renderView->m_fbh.idx != fbh.idx)
					{
						if ( beginRenderPass )
						{
							vkCmdEndRenderPass(m_commandBuffer);
							beginRenderPass = false;
						}

						fbh = renderView->m_fbh;
						setFrameBuffer(fbh);

						stateMask = isValid(fbh)
							? getAttachmentStateMask(m_frameBuffers[fbh.idx].m_attachment, m_frameBuffers[fbh.idx].m_numTh)
							: UINT64_MAX
							;

						stencilMask = isValid(fbh)
							? getAttachmentStencilMask(m_frameBuffers[fbh.idx].m_attachment, m_frameBuffers[fbh.idx].m_numTh)
							: UINT64_MAX
							;
					}
				}

				if (!isCompute
				&& (viewChanged || rii.m_wasCompute) )
				{
					if (rii.m_wasCompute)
					{
						rii.m_wasCompute = false;
						currentBindHash = 0;
					}

					if (beginRenderPass && (false
					||  renderView->m_fbh.idx != fbh.idx
					|| !renderView->m_rect.isEqual(viewState.m_rect)
					||  profiler.m_enabled
					   ) )
					{
						vkCmdEndRenderPass(m_commandBuffer);
						beginRenderPass = false;
					}

					if (viewChanged)
					{
						if (0 < rii.m_item)
						{
							profiler.end(rii.m_item);
						}

						profiler.blit(this, bs, view, rii.m_item);
						profiler.begin(view, ViewStatsType::Draw, rii.m_item);
					}
					else
					{
						profiler.setType(ViewStatsType::Draw, rii.m_item);
					}

					if (beginRenderPass && bs.hasItem(view) )
					{
						vkCmdEndRenderPass(m_commandBuffer);
						beginRenderPass = false;
					}

					submitUniformCache(ucs, view);
					submitBlit(bs, view);
					currentPipeline = VK_NULL_HANDLE;

					BGFX_VK_PROFILER_END();
					formatViewName(viewName, _render, view, " ");
					BGFX_VK_PROFILER_BEGIN(view, kColorView);

					const FrameBufferVK& fb = getFrameBuffer(m_fbh);

					isFrameBufferValid = fb.isRenderable();

					if (isFrameBufferValid)
					{
						const Clear& clr = renderView->m_clear;

						const bool partialColorClear = true
							&& 0 != (clr.m_flags & BGFX_CLEAR_COLOR)
							&& 0 != clr.getColorSkipMask(NULL == fb.m_nwh ? fb.m_num : 1)
							;

						viewState.m_rect = renderView->m_rect;
						const Rect& rect = renderView->m_rect;

						const Rect framebufferRect(
							  0
							, 0
							, bx::narrowCast<uint16_t>(fb.m_width)
							, bx::narrowCast<uint16_t>(fb.m_height)
							);

						Rect renderArea;
						renderArea.setIntersect(renderView->m_clippedRect, framebufferRect);

						uint16_t clearFlags = partialColorClear
							? clr.m_flags & ~BGFX_CLEAR_COLOR
							: clr.m_flags
							;
						const uint16_t resolve  = getResolveMask(fb, renderArea, clearFlags);
						VkRenderPass renderPass = fb.getRenderPass(clearFlags, resolve);

						getFrameBuffer(m_fbh).m_resolveArea.expand(renderArea);

						Rect scissorRect = renderView->m_scissor;
						rii.m_viewHasScissor  = !scissorRect.isZero();
						rii.m_viewScissorRect = rii.m_viewHasScissor ? scissorRect : renderArea;
						rii.m_restoreScissor = false;

						rpbi.framebuffer = beginRenderPass
							? fb.m_currentFramebuffer
							: getFrameBuffer(m_fbh).getFramebuffer(resolve)
							;
						rpbi.renderPass  = renderPass;
						rpbi.renderArea.offset.x = renderArea.m_x;
						rpbi.renderArea.offset.y = renderArea.m_y;
						rpbi.renderArea.extent.width  = renderArea.m_width;
						rpbi.renderArea.extent.height = renderArea.m_height;

						VkViewport vp;
						vp.x        =  float(rect.m_x);
						vp.y        =  float(rect.m_y + rect.m_height);
						vp.width    =  float(rect.m_width);
						vp.height   = -float(rect.m_height);
						vp.minDepth = renderView->m_minDepth;
						vp.maxDepth = renderView->m_maxDepth;
						vkCmdSetViewport(m_commandBuffer, 0, 1, &vp);

						VkRect2D rc;
						rc.offset.x      = rii.m_viewScissorRect.m_x;
						rc.offset.y      = rii.m_viewScissorRect.m_y;
						rc.extent.width  = rii.m_viewScissorRect.m_width;
						rc.extent.height = rii.m_viewScissorRect.m_height;
						vkCmdSetScissor(m_commandBuffer, 0, 1, &rc);

						if (!beginRenderPass)
						{
							uint32_t numMrt;
							bgfx::TextureFormat::Enum mrtFormat[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
							VkImageAspectFlags depthAspectMask;

							if (NULL == fb.m_nwh)
							{
								numMrt = fb.m_num;
								for (uint8_t ii = 0; ii < fb.m_num; ++ii)
								{
									mrtFormat[ii] = bgfx::TextureFormat::Enum(m_textures[fb.m_texture[ii].idx].m_requestedFormat);
								}

								depthAspectMask = isValid(fb.m_depth) ? m_textures[fb.m_depth.idx].m_aspectFlags : 0;
							}
							else
							{
								numMrt = 1;
								mrtFormat[0]    = fb.m_swapChain.m_colorFormat;
								depthAspectMask = fb.m_swapChain.m_depthStencilAspect;
							}

							VkClearValue clearValues[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS + 1];
							uint32_t mrt = 0;

							for (uint32_t ii = 0; ii < numMrt; ++ii)
							{
								if (BGFX_CLEAR_COLOR & clr.m_flags)
								{
									VkClearColorValue& clearValue = clearValues[mrt].color;

									const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(mrtFormat[ii]) );
									const bx::EncodingType::Enum type = bx::EncodingType::Enum(blockInfo.encoding);

									if (BGFX_CLEAR_COLOR_USE_PALETTE & clr.m_flags)
									{
										const uint8_t index = bx::min<uint8_t>(BGFX_CONFIG_MAX_COLOR_PALETTE - 1, clr.m_index[ii]);
										const float* rgba = _render->m_colorPalette[index];

										switch (type)
										{
										case bx::EncodingType::Int:
										case bx::EncodingType::Uint:
											clearValue.int32[0] = int32_t(rgba[0]);
											clearValue.int32[1] = int32_t(rgba[1]);
											clearValue.int32[2] = int32_t(rgba[2]);
											clearValue.int32[3] = int32_t(rgba[3]);
											break;
										default:
											bx::memCopy(&clearValue.float32, rgba, sizeof(clearValue.float32) );
											break;
										}
									}
									else
									{
										switch (type)
										{
										case bx::EncodingType::Int:
										case bx::EncodingType::Uint:
											clearValue.uint32[0] = clr.m_index[0];
											clearValue.uint32[1] = clr.m_index[1];
											clearValue.uint32[2] = clr.m_index[2];
											clearValue.uint32[3] = clr.m_index[3];
											break;
										default:
											bx::unpackRgba8(clearValue.float32, clr.m_index);
											break;
										}
									}
								}
								++mrt;
							}

							depthAspectMask &= 0
								| (clr.m_flags & BGFX_CLEAR_DEPTH   ? VK_IMAGE_ASPECT_DEPTH_BIT   : 0)
								| (clr.m_flags & BGFX_CLEAR_STENCIL ? VK_IMAGE_ASPECT_STENCIL_BIT : 0)
								;

							if (0 != depthAspectMask)
							{
								clearValues[mrt].depthStencil.stencil = clr.m_stencil;
								clearValues[mrt].depthStencil.depth = clr.m_depth;
								++mrt;
							}

							rpbi.clearValueCount = mrt;
							rpbi.pClearValues = clearValues;

							if (NULL == fb.m_nwh)
							{
								for (uint8_t ii = 0; ii < fb.m_numTh; ++ii)
								{
									if (0 != (resolve & (1<<ii) ) )
									{
										TextureVK& texture = m_textures[fb.m_attachment[ii].handle.idx];
										texture.setState(
											  m_commandBuffer
											, 0 != (texture.m_aspectFlags & VK_IMAGE_ASPECT_COLOR_BIT)
											? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
											: VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
											, true
											);
									}
								}

								getFrameBuffer(m_fbh).m_resolved = resolve;
							}

							vkCmdBeginRenderPass(m_commandBuffer, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
							beginRenderPass = true;

							if (partialColorClear)
							{
								Clear colorClr = clr;
								colorClr.m_flags &= ~(BGFX_CLEAR_DEPTH|BGFX_CLEAR_STENCIL);
								clearQuad(renderArea, colorClr, _render->m_colorPalette);
							}
						}
						else
						{
							if (BGFX_CLEAR_NONE != clr.m_flags)
							{
								Rect clearRect;
								clearRect.setIntersect(renderArea, rii.m_viewScissorRect);
								clearQuad(clearRect, clr, _render->m_colorPalette);

							}
						}

						if (m_variableRateShadingSupported)
						{
							VkFragmentShadingRateCombinerOpKHR combinerOp[] =
							{
								VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR,
								VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR
							};

							vkCmdSetFragmentShadingRateKHR(
								  m_commandBuffer
								, &s_shadingRate[renderView->m_shadingRate].fragmentSize
								, combinerOp
								);
						}
					}
				}

				if (isCompute)
				{
					if (!rii.m_wasCompute)
					{
						rii.m_wasCompute = true;
						currentBindHash = 0;

						BGFX_VK_PROFILER_END();
						setViewType(viewName, "C");
						BGFX_VK_PROFILER_BEGIN(view, kColorCompute);

						if (beginRenderPass)
						{
							vkCmdEndRenderPass(m_commandBuffer);
							beginRenderPass = false;
						}
					}

					if (viewChanged)
					{
						if (0 < rii.m_item)
						{
							profiler.end(rii.m_item);
						}

						profiler.blit(this, bs, view, rii.m_item);
						profiler.begin(view, ViewStatsType::Compute, rii.m_item);

						submitUniformCache(ucs, view);
						submitBlit(bs, view);
						currentPipeline = VK_NULL_HANDLE;
					}

					// renderpass external subpass dependencies handle graphics -> compute and compute -> graphics
					// but not compute -> compute (possibly also across views if they contain no draw calls)
					setMemoryBarrier(
						  m_commandBuffer
						, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
						, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT
					);

					const RenderCompute& compute = renderItem.compute;

					const VkPipeline pipeline = getPipeline(key.m_program);

					if (currentPipeline != pipeline)
					{
						currentPipeline = pipeline;
						vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
					}

					bool constantsChanged = false;

					if (compute.m_uniformBegin < compute.m_uniformEnd
					||  currentProgram.idx != key.m_program.idx)
					{
						rendererUpdateUniforms(this, _render->m_uniformBuffer[compute.m_uniformIdx], compute.m_uniformBegin, compute.m_uniformEnd);

						currentProgram = key.m_program;
						ProgramVK& program = m_program[currentProgram.idx];

						UniformBuffer* vcb = program.m_vsh->m_constantBuffer;

						if (NULL != vcb)
						{
							commit(*vcb);
						}

						hasPredefined = 0 < program.m_numPredefined;
						constantsChanged = true;
					}

					const ProgramVK& program = m_program[currentProgram.idx];

					if (constantsChanged
					||  hasPredefined)
					{
						viewState.setPredefined<4>(this, view, *renderView, program, _render, compute);
					}

					if (VK_NULL_HANDLE != program.m_descriptorSetLayout)
					{
						const uint32_t vsSize = program.m_vsh->m_size;

						if (constantsChanged
						||  hasPredefined)
						{
							currentSbo.buffer = VK_NULL_HANDLE;
							currentNumOffsets = 0;

							if (vsSize > 0)
							{
								uniformScratchBuffer.write(currentSbo, m_vsScratch, vsSize);
								currentNumOffsets = 1;
							}
						}

						bx::HashMurmur2A hash;
						hash.begin();
						hash.add(program.m_descriptorSetLayout);
						hash.add(program.m_msaaMask);
						hash.add(bindIdx);
						hash.add(currentSbo.buffer);
						hash.add(vsSize);
						hash.add(0);

						if (VK_IMAGE_LAYOUT_UNDEFINED != m_readOnlyDepthLayout)
						{
							hash.add(m_readOnlyDepthLayout);
						}

						const uint32_t bindHash = hash.end();

						if (currentBindHash != bindHash)
						{
							currentBindHash = bindHash;

							const VkDescriptorSet* found = findDescriptorSet(bindHash);
							if (NULL == found)
							{
								VkDescriptorSet descriptorSet = getDescriptorSet(
									  program
									, renderBind
									, currentSbo.buffer
									, _render->m_colorPalette
								);

								addDescriptorSet(bindHash, descriptorSet);
								currentDescriptorSet = descriptorSet;

								descriptorSetCount++;
							}
							else
							{
								currentDescriptorSet = *found;
							}
						}

						vkCmdBindDescriptorSets(
							  m_commandBuffer
							, VK_PIPELINE_BIND_POINT_COMPUTE
							, program.m_pipelineLayout
							, 0
							, 1
							, &currentDescriptorSet
							, currentNumOffsets
							, currentSbo.offsets
							);
					}

					if (isValid(compute.m_indirectBuffer) )
					{
						const VertexBufferVK& vb = m_vertexBuffers[compute.m_indirectBuffer.idx];

						uint32_t numDrawIndirect = UINT32_MAX == compute.m_numIndirect
							? vb.m_size/BGFX_CONFIG_DRAW_INDIRECT_STRIDE
							: compute.m_numIndirect
							;

						uint32_t args = compute.m_startIndirect * BGFX_CONFIG_DRAW_INDIRECT_STRIDE;
						for (uint32_t ii = 0; ii < numDrawIndirect; ++ii)
						{
							vkCmdDispatchIndirect(m_commandBuffer, vb.m_buffer, args);
							args += BGFX_CONFIG_DRAW_INDIRECT_STRIDE;
						}
					}
					else
					{
						vkCmdDispatch(m_commandBuffer, compute.m_numX, compute.m_numY, compute.m_numZ);
					}

					continue;
				}

				const RenderDraw& draw = renderItem.draw;

				rendererUpdateUniforms(this, _render->m_uniformBuffer[draw.m_uniformIdx], draw.m_uniformBegin, draw.m_uniformEnd);

				const bool hasOcclusionQuery = 0 != (draw.m_stateFlags & BGFX_STATE_INTERNAL_OCCLUSION_QUERY);
				{
					const bool occluded = true
						&& isValid(draw.m_occlusionQuery)
						&& !hasOcclusionQuery
						&& !isVisible(_render, draw.m_occlusionQuery, 0 != (draw.m_submitFlags & BGFX_SUBMIT_INTERNAL_OCCLUSION_VISIBLE) )
						;

					if (occluded
					||  !isFrameBufferValid
					||  0 == draw.m_streamMask
					||  _render->m_frameCache.isZeroArea(rii.m_viewScissorRect, draw.m_scissor) )
					{
						continue;
					}
				}

				const uint64_t state = draw.m_stateFlags & stateMask;
				const uint32_t sampleMask = renderView->m_sampleMask & draw.m_sampleMask;
				const uint64_t stencil = draw.m_stencil & stencilMask;
				const uint64_t changedFlags = currentState.m_stateFlags ^ state;
				currentState.m_stateFlags = state;

				if (0 != draw.m_streamMask)
				{
					const bool bindAttribs = hasVertexStreamChanged(currentState, draw);

					currentState.m_streamMask         = draw.m_streamMask;
					currentState.m_instanceDataBuffer = draw.m_instanceDataBuffer;
					currentState.m_instanceDataOffset = draw.m_instanceDataOffset;
					currentState.m_instanceDataStride = draw.m_instanceDataStride;

					const VertexLayout* layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];
					VkBuffer streamBuffers[BGFX_CONFIG_MAX_VERTEX_STREAMS + 1];
					VkDeviceSize streamOffsets[BGFX_CONFIG_MAX_VERTEX_STREAMS + 1];
					uint8_t numStreams = 0;
					uint32_t numVertices = draw.m_numVertices;
					if (UINT32_MAX != draw.m_streamMask)
					{
						for (bx::BitMaskToIndexIteratorT it(draw.m_streamMask)
							; !it.isDone()
							; it.next(), numStreams++
							)
						{
							const uint8_t idx = it.getIndex();

							currentState.m_stream[idx] = draw.m_stream[idx];

							const VertexBufferHandle handle = draw.m_stream[idx].m_handle;
							const VertexBufferVK& vb = m_vertexBuffers[handle.idx];
							const uint16_t decl = isValid(draw.m_stream[idx].m_layoutHandle)
								? draw.m_stream[idx].m_layoutHandle.idx
								: vb.m_layoutHandle.idx
								;
							const VertexLayout& layout = m_vertexLayouts[decl];
							const uint32_t stride = layout.m_stride;

							streamBuffers[numStreams] = m_vertexBuffers[handle.idx].m_buffer;
							streamOffsets[numStreams] = draw.m_stream[idx].m_startVertex * stride;
							layouts[numStreams]       = &layout;

							numVertices = bx::min(UINT32_MAX == draw.m_numVertices
								? vb.m_size/stride
								: draw.m_numVertices
								, numVertices
								);
						}
					}

					if (bindAttribs)
					{
						uint32_t numVertexBuffers = numStreams;

						if (isValid(draw.m_instanceDataBuffer) )
						{
							streamOffsets[numVertexBuffers] = draw.m_instanceDataOffset;
							streamBuffers[numVertexBuffers] = m_vertexBuffers[draw.m_instanceDataBuffer.idx].m_buffer;
							numVertexBuffers++;
						}

						if (0 < numVertexBuffers)
						{
							vkCmdBindVertexBuffers(
								  m_commandBuffer
								, 0
								, numVertexBuffers
								, &streamBuffers[0]
								, streamOffsets
								);
						}
					}

					const uint8_t numInstanceData = uint8_t(draw.m_instanceDataStride/16);

					VkPipeline pipeline;

					const DepthControl& depthControl = (UINT16_MAX != draw.m_depthBias)
						? _render->m_frameCache.m_depthBiasCache.m_cache[draw.m_depthBias]
						: renderView->m_depthBias
						;

					if (pipelineState.valid
					&&  pipelineState.state           == state
					&&  pipelineState.rgba            == draw.m_rgba
					&&  pipelineState.sampleMask      == sampleMask
					&&  pipelineState.stencil         == stencil
					&&  pipelineState.program         == key.m_program.idx
					&&  pipelineState.fbh             == m_fbh.idx
					&&  pipelineState.numStreams      == numStreams
					&&  pipelineState.numInstanceData == numInstanceData
					&&  0 == bx::memCmp(&pipelineState.depthControl, &depthControl, sizeof(depthControl) )
					&&  0 == bx::memCmp(pipelineState.layouts, layouts, numStreams*sizeof(layouts[0]) ) )
					{
						pipeline = pipelineState.pipeline;
					}
					else
					{
						const bool depthClamp = depthControl.m_depthClamp;

						pipeline = getPipeline(state
							, draw.m_rgba
							, stencil
							, numStreams
							, layouts
							, key.m_program
							, numInstanceData
							, depthClamp
							, depthControl.m_constant
							, depthControl.m_slopeScale
							, depthControl.m_clamp
							, sampleMask
							);

						bx::memCopy(pipelineState.layouts, layouts, numStreams*sizeof(layouts[0]) );
						pipelineState.pipeline        = pipeline;
						pipelineState.state           = state;
						pipelineState.stencil         = stencil;
						pipelineState.rgba            = draw.m_rgba;
						pipelineState.sampleMask      = sampleMask;
						pipelineState.program         = key.m_program.idx;
						pipelineState.fbh             = m_fbh.idx;
						pipelineState.numStreams      = numStreams;
						pipelineState.numInstanceData = numInstanceData;
						pipelineState.depthControl    = depthControl;
						pipelineState.valid           = true;
					}

					if (currentPipeline != pipeline)
					{
						currentPipeline = pipeline;
						vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
					}

					const bool hasStencil = stencilEnabled(stencil);

					if (hasStencil
					&&  currentState.m_stencil != stencil)
					{
						currentState.m_stencil = stencil;

						const uint32_t fstencil = unpackStencil(0, stencil);
						const uint32_t ref = (fstencil&BGFX_STENCIL_FUNC_REF_MASK)>>BGFX_STENCIL_FUNC_REF_SHIFT;
						const uint32_t rmask = (fstencil&BGFX_STENCIL_FUNC_RMASK_MASK)>>BGFX_STENCIL_FUNC_RMASK_SHIFT;
						vkCmdSetStencilReference(m_commandBuffer, VK_STENCIL_FRONT_AND_BACK, ref);
						vkCmdSetStencilCompareMask(m_commandBuffer, VK_STENCIL_FRONT_AND_BACK, rmask);
						vkCmdSetStencilWriteMask(m_commandBuffer, VK_STENCIL_FRONT_AND_BACK, unpackStencilWriteMask(stencil) );
					}

					const bool hasFactor = 0
						|| f0 == (draw.m_stateFlags & f0)
						|| f1 == (draw.m_stateFlags & f1)
						|| f2 == (draw.m_stateFlags & f2)
						|| f3 == (draw.m_stateFlags & f3)
						|| f4 == (draw.m_stateFlags & f4)
						|| f5 == (draw.m_stateFlags & f5)
						|| f6 == (draw.m_stateFlags & f6)
						|| f7 == (draw.m_stateFlags & f7)
						;

					if (hasFactor
					&&  blendFactor != draw.m_rgba)
					{
						blendFactor = draw.m_rgba;

						float bf[4];
						bf[0] = ( (draw.m_rgba>>24)     )/255.0f;
						bf[1] = ( (draw.m_rgba>>16)&0xff)/255.0f;
						bf[2] = ( (draw.m_rgba>> 8)&0xff)/255.0f;
						bf[3] = ( (draw.m_rgba    )&0xff)/255.0f;
						vkCmdSetBlendConstants(m_commandBuffer, bf);
					}

					const uint16_t scissor = draw.m_scissor;

					if (currentState.m_scissor != scissor)
					{
						currentState.m_scissor = scissor;

						if (UINT16_MAX == scissor)
						{
							if (rii.m_restoreScissor
							||  rii.m_viewHasScissor)
							{
								rii.m_restoreScissor = false;
								VkRect2D rc;
								rc.offset.x      = rii.m_viewScissorRect.m_x;
								rc.offset.y      = rii.m_viewScissorRect.m_y;
								rc.extent.width  = rii.m_viewScissorRect.m_width;
								rc.extent.height = rii.m_viewScissorRect.m_height;
								vkCmdSetScissor(m_commandBuffer, 0, 1, &rc);
							}
						}
						else
						{
							rii.m_restoreScissor = true;
							Rect scissorRect;
							scissorRect.setIntersect(rii.m_viewScissorRect, _render->m_frameCache.m_rectCache.m_cache[scissor]);

							VkRect2D rc;
							rc.offset.x      = scissorRect.m_x;
							rc.offset.y      = scissorRect.m_y;
							rc.extent.width  = scissorRect.m_width;
							rc.extent.height = scissorRect.m_height;
							vkCmdSetScissor(m_commandBuffer, 0, 1, &rc);
						}
					}

					bool constantsChanged = false;
					if (draw.m_uniformBegin < draw.m_uniformEnd
					||  currentProgram.idx != key.m_program.idx
					||  BGFX_STATE_ALPHA_REF_MASK & changedFlags)
					{
						currentProgram = key.m_program;
						ProgramVK& program = m_program[currentProgram.idx];

						UniformBuffer* vcb = program.m_vsh->m_constantBuffer;
						if (NULL != vcb)
						{
							commit(*vcb);
						}

						if (NULL != program.m_fsh)
						{
							UniformBuffer* fcb = program.m_fsh->m_constantBuffer;
							if (NULL != fcb)
							{
								commit(*fcb);
							}
						}

						hasPredefined = 0 < program.m_numPredefined;
						constantsChanged = true;
					}

					const ProgramVK& program = m_program[currentProgram.idx];

					if (hasPredefined)
					{
						uint32_t ref = (draw.m_stateFlags & BGFX_STATE_ALPHA_REF_MASK) >> BGFX_STATE_ALPHA_REF_SHIFT;
						viewState.m_alphaRef = ref / 255.0f;
						viewState.setPredefined<4>(this, view, *renderView, program, _render, draw);
					}

					if (VK_NULL_HANDLE != program.m_descriptorSetLayout)
					{
						const uint32_t vsSize = program.m_vsh->m_size;
						const uint32_t fsSize = NULL != program.m_fsh ? program.m_fsh->m_size : 0;

						if (constantsChanged
						||  hasPredefined)
						{
							currentSbo.buffer = VK_NULL_HANDLE;
							currentNumOffsets = 0;

							if (0 < vsSize
							||  0 < fsSize)
							{
								uniformScratchBuffer.write(currentSbo, m_vsScratch, vsSize, m_fsScratch, fsSize);
								currentNumOffsets = (0 < vsSize) + (0 < fsSize);
							}
						}

						bx::HashMurmur2A hash;
						hash.begin();
						hash.add(program.m_descriptorSetLayout);
						hash.add(program.m_msaaMask);
						hash.add(bindIdx);
						hash.add(currentSbo.buffer);
						hash.add(vsSize);
						hash.add(fsSize);

						if (VK_IMAGE_LAYOUT_UNDEFINED != m_readOnlyDepthLayout)
						{
							hash.add(m_readOnlyDepthLayout);
						}

						const uint32_t bindHash = hash.end();

						if (currentBindHash != bindHash)
						{
							currentBindHash = bindHash;

							const VkDescriptorSet* found = findDescriptorSet(bindHash);
							if (NULL == found)
							{
								VkDescriptorSet descriptorSet = getDescriptorSet(
									  program
									, renderBind
									, currentSbo.buffer
									, _render->m_colorPalette
									);

								addDescriptorSet(bindHash, descriptorSet);
								currentDescriptorSet = descriptorSet;

								descriptorSetCount++;
							}
							else
							{
								currentDescriptorSet = *found;
							}
						}

						vkCmdBindDescriptorSets(
							  m_commandBuffer
							, VK_PIPELINE_BIND_POINT_GRAPHICS
							, program.m_pipelineLayout
							, 0
							, 1
							, &currentDescriptorSet
							, currentNumOffsets
							, currentSbo.offsets
							);
					}

					VkBuffer bufferIndirect = VK_NULL_HANDLE;
					VkBuffer bufferNumIndirect = VK_NULL_HANDLE;
					uint32_t numDrawIndirect = 0;
					uint32_t bufferOffsetIndirect = 0;
					uint32_t bufferNumOffsetIndirect = 0;
					if (isValid(draw.m_indirectBuffer) )
					{
						const VertexBufferVK& vb = m_vertexBuffers[draw.m_indirectBuffer.idx];
						bufferIndirect = vb.m_buffer;
						numDrawIndirect = UINT32_MAX == draw.m_numIndirect
							? vb.m_size / BGFX_CONFIG_DRAW_INDIRECT_STRIDE
							: draw.m_numIndirect
							;
						bufferOffsetIndirect = draw.m_startIndirect * BGFX_CONFIG_DRAW_INDIRECT_STRIDE;

						if (isValid(draw.m_numIndirectBuffer) )
						{
							bufferNumIndirect = m_indexBuffers[draw.m_numIndirectBuffer.idx].m_buffer;
							bufferNumOffsetIndirect = draw.m_numIndirectIndex * sizeof(uint32_t);
						}
					}

					if (hasOcclusionQuery)
					{
						m_occlusionQuery.begin(draw.m_occlusionQuery);
					}

					const uint8_t primIndex = uint8_t( (draw.m_stateFlags & BGFX_STATE_PT_MASK) >> BGFX_STATE_PT_SHIFT);
					const PrimInfo& prim = s_primInfo[primIndex];

					uint32_t numPrimsSubmitted = 0;
					uint32_t numIndices = 0;

					const bool isIndirect = isValid(draw.m_indirectBuffer);

					if (!isValid(draw.m_indexBuffer) )
					{
						numPrimsSubmitted = isIndirect ? 0 : numVertices / prim.m_div - prim.m_sub;

						if (isIndirect)
						{
							if (isValid(draw.m_numIndirectBuffer) )
							{
								vkCmdDrawIndirectCountKHR(
									  m_commandBuffer
									, bufferIndirect
									, bufferOffsetIndirect
									, bufferNumIndirect
									, bufferNumOffsetIndirect
									, numDrawIndirect
									, BGFX_CONFIG_DRAW_INDIRECT_STRIDE
									);
							}
							else
							{
								vkCmdDrawIndirect(
									  m_commandBuffer
									, bufferIndirect
									, bufferOffsetIndirect
									, numDrawIndirect
									, BGFX_CONFIG_DRAW_INDIRECT_STRIDE
									);
							}
						}
						else
						{
							vkCmdDraw(
								  m_commandBuffer
								, numVertices
								, draw.m_numInstances
								, 0
								, 0
								);
						}
					}
					else
					{
						const bool isIndex16          = draw.isIndex16();
						const uint32_t indexSize      = isIndex16 ? 2 : 4;
						const VkIndexType indexFormat = isIndex16 ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32;
						const BufferVK& ib            = m_indexBuffers[draw.m_indexBuffer.idx];

						numIndices = UINT32_MAX == draw.m_numIndices
							? ib.m_size / indexSize
							: draw.m_numIndices
							;

						numPrimsSubmitted = isIndirect ? 0 : numIndices / prim.m_div - prim.m_sub;

						if (currentState.m_indexBuffer.idx != draw.m_indexBuffer.idx
						||  currentIndexFormat != indexFormat)
						{
							currentState.m_indexBuffer = draw.m_indexBuffer;
							currentIndexFormat = indexFormat;

							vkCmdBindIndexBuffer(
								  m_commandBuffer
								, m_indexBuffers[draw.m_indexBuffer.idx].m_buffer
								, 0
								, indexFormat
								);
						}

						if (isIndirect)
						{
							if (isValid(draw.m_numIndirectBuffer) )
							{
								vkCmdDrawIndexedIndirectCountKHR(
									  m_commandBuffer
									, bufferIndirect
									, bufferOffsetIndirect
									, bufferNumIndirect
									, bufferNumOffsetIndirect
									, numDrawIndirect
									, BGFX_CONFIG_DRAW_INDIRECT_STRIDE
									);
							}
							else
							{
								vkCmdDrawIndexedIndirect(
									  m_commandBuffer
									, bufferIndirect
									, bufferOffsetIndirect
									, numDrawIndirect
									, BGFX_CONFIG_DRAW_INDIRECT_STRIDE
									);
							}
						}
						else
						{
							vkCmdDrawIndexed(
								  m_commandBuffer
								, numIndices
								, draw.m_numInstances
								, draw.m_startIndex
								, 0
								, 0
								);
						}
					}

					uint32_t numPrimsRendered  = numPrimsSubmitted*draw.m_numInstances;

					rii.m_numPrimsSubmitted[primIndex] += numPrimsSubmitted;
					rii.m_numPrimsRendered[primIndex]  += numPrimsRendered;
					rii.m_numInstances[primIndex]      += isIndirect ? 0 : draw.m_numInstances;
					rii.m_numIndices                   += isIndirect ? 0 : numIndices;

					if (hasOcclusionQuery)
					{
						m_occlusionQuery.end();
					}
				}
			}

			if (beginRenderPass)
			{
				vkCmdEndRenderPass(m_commandBuffer);
				beginRenderPass = false;
			}

			if (rii.m_wasCompute)
			{
				setViewType(viewName, "C");
				BGFX_VK_PROFILER_END();
				BGFX_VK_PROFILER_BEGIN(view, kColorCompute);
			}

			profiler.blit(this, bs, BGFX_CONFIG_MAX_VIEWS, _render->m_numRenderItems);
			submitBlit(bs, BGFX_CONFIG_MAX_VIEWS);
			m_transientPos = UINT16_MAX;

			if (0 < _render->m_numRenderItems)
			{
				captureElapsed = -bx::getHPCounter();
				capture();
				captureElapsed += bx::getHPCounter();

				profiler.end(_render->m_numRenderItems);
			}
		}

		BGFX_VK_PROFILER_END();

		int64_t timeEnd = bx::getHPCounter();
		int64_t frameTime = timeEnd - timeBegin;

		static int64_t min = frameTime;
		static int64_t max = frameTime;
		min = bx::min<int64_t>(min, frameTime);
		max = bx::max<int64_t>(max, frameTime);

		static uint32_t maxGpuLatency = 0;
		static double   maxGpuElapsed = 0.0f;
		double elapsedGpuMs = 0.0;

		static int64_t presentMin = m_presentElapsed;
		static int64_t presentMax = m_presentElapsed;
		presentMin = bx::min<int64_t>(presentMin, m_presentElapsed);
		presentMax = bx::max<int64_t>(presentMax, m_presentElapsed);

		if (UINT32_MAX != frameQueryIdx)
		{
			m_gpuTimer.end(frameQueryIdx);

			const TimerQueryVK::Result& result = m_gpuTimer.m_result[kTimerResultFrame];
			double toGpuMs = 1000.0 / double(m_gpuTimer.m_frequency);
			elapsedGpuMs   = (result.m_end - result.m_begin) * toGpuMs;
			maxGpuElapsed  = elapsedGpuMs > maxGpuElapsed ? elapsedGpuMs : maxGpuElapsed;

			maxGpuLatency = bx::max<int32_t>(maxGpuLatency, result.m_pending-1);
		}

		maxGpuLatency = bx::max<int32_t>(maxGpuLatency, m_gpuTimer.m_control.getNumUsed()-1);

		const int64_t timerFreq = bx::getHPFrequency();

		VkPhysicalDeviceMemoryBudgetPropertiesEXT dmbp;
		dmbp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
		dmbp.pNext = NULL;

		if (s_extension[Extension::EXT_memory_budget].m_supported)
		{
			VkPhysicalDeviceMemoryProperties2 pdmp2;
			pdmp2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
			pdmp2.pNext = &dmbp;

			vkGetPhysicalDeviceMemoryProperties2KHR(m_physicalDevice, &pdmp2);
		}
		else
		{
			for (uint32_t ii = 0; ii < m_memoryProperties.memoryHeapCount; ++ii)
			{
				dmbp.heapBudget[ii] = m_memoryProperties.memoryHeaps[ii].size;
				dmbp.heapUsage[ii]  = uint64_t(m_heapAllocated[ii]);
			}
		}

		int64_t gpuMemoryAvailable = 0;
		int64_t gpuMemoryUsed      = 0;

		for (uint32_t ii = 0; ii < m_memoryProperties.memoryHeapCount; ++ii)
		{
			if (!!(m_memoryProperties.memoryHeaps[ii].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) )
			{
				gpuMemoryAvailable += dmbp.heapBudget[ii];
				gpuMemoryUsed += dmbp.heapUsage[ii];
			}
		}

		Stats& perfStats = _render->m_perfStats;
		perfStats.cpuTimeBegin  = timeBegin;
		perfStats.cpuTimeEnd    = timeEnd;
		perfStats.cpuTimerFreq  = timerFreq;
		const TimerQueryVK::Result& result = m_gpuTimer.m_result[kTimerResultFrame];
		perfStats.gpuTimeBegin  = result.m_begin;
		perfStats.gpuTimeEnd    = result.m_end;
		perfStats.gpuTimerFreq  = m_gpuTimer.m_frequency;
		perfStats.numDraw       = rii.m_numKeyType[0];
		perfStats.numCompute    = rii.m_numKeyType[1];
		perfStats.numBlit       = _render->m_numBlitItems;
		perfStats.numBlitRepack = _render->m_numBlitRepack;
		perfStats.maxGpuLatency = maxGpuLatency;
		perfStats.gpuFrameNum   = result.m_frameNum;
		bx::memCopy(perfStats.numPrims, rii.m_numPrimsRendered, sizeof(perfStats.numPrims) );
		perfStats.gpuMemoryMax  = gpuMemoryAvailable;
		perfStats.gpuMemoryUsed = gpuMemoryUsed;
		bx::memCopy(perfStats.gpuMemoryUsedByType, m_memoryUsed, sizeof(perfStats.gpuMemoryUsedByType) );

		uint32_t deviceLocalTypes = 0;

		for (uint32_t ii = 0; ii < m_memoryProperties.memoryTypeCount; ++ii)
		{
			const uint32_t heapIndex = m_memoryProperties.memoryTypes[ii].heapIndex;

			if (!!(m_memoryProperties.memoryHeaps[heapIndex].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) )
			{
				deviceLocalTypes |= UINT32_C(1) << ii;
			}
		}

		perfStats.gpuMemoryReusable = int64_t(m_memoryAllocator.getFree(deviceLocalTypes) + m_memoryLru.getCached(deviceLocalTypes) );

		if (m_transientAliasing)
		{
			perfStats.transientTextureMemoryUsed    = m_transientUsed;
			perfStats.transientTextureMemoryAliased = m_transientNeeded;
		}

		LatencyReport latencyReport;
		if (getLatencyReport(latencyReport) )
		{
			setLatencyStats(perfStats, latencyReport);
		}

		if (_render->m_debug & (BGFX_DEBUG_IFH|BGFX_DEBUG_STATS) )
		{
			BGFX_VK_PROFILER_BEGIN_LITERAL("debugstats", kColorFrame);

			TextVideoMem& tvm = m_textVideoMem;

			static int64_t next = timeEnd;

			if (timeEnd >= next)
			{
				next = timeEnd + timerFreq;

				double freq = double(timerFreq);
				double toMs = 1000.0 / freq;

				tvm.clear();
				uint16_t pos = 0;
				tvm.printf(0, pos++, BGFX_CONFIG_DEBUG ? 0x8c : 0x8f
					, " %s / " BX_COMPILER_NAME
					  " / " BX_CPU_NAME
					  " / " BX_ARCH_NAME
					  " / " BX_PLATFORM_NAME
					  " / Version 1.%d.%d (commit: " BGFX_REV_SHA1 ")"
					, getRendererName()
					, BGFX_API_VERSION
					, BGFX_REV_NUMBER
					);

				const VkPhysicalDeviceProperties& pdp = m_deviceProperties;
				tvm.printf(0, pos++, 0x8f, " Device: %s (%s)"
					, pdp.deviceName
					, getName(pdp.deviceType)
					);

				if (0 <= gpuMemoryAvailable && 0 <= gpuMemoryUsed)
				{
					for (uint32_t ii = 0; ii < m_memoryProperties.memoryHeapCount; ++ii)
					{
						char budget[16];
						bx::prettify(budget, BX_COUNTOF(budget), dmbp.heapBudget[ii]);

						char usage[16];
						bx::prettify(usage, BX_COUNTOF(usage), dmbp.heapUsage[ii]);

						const bool local = (!!(m_memoryProperties.memoryHeaps[ii].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) );

						tvm.printf(0, pos++, 0x8f, " Memory %d %s - Budget: %12s, Usage: %12s"
							, ii
							, local ? "(local)    " : "(non-local)"
							, budget
							, usage
							);
					}
				}

				pos = 10;
				tvm.printf(10, pos++, 0x8b, "       Frame: % 7.3f, % 7.3f \x1f, % 7.3f \x1e [ms] / % 6.2f FPS"
					, double(frameTime)*toMs
					, double(min)*toMs
					, double(max)*toMs
					, freq/frameTime
					);
				tvm.printf(10, pos++, 0x8b, "     Present: % 7.3f, % 7.3f \x1f, % 7.3f \x1e [ms] "
					, double(m_presentElapsed)*toMs
					, double(presentMin)*toMs
					, double(presentMax)*toMs
					);

				const uint32_t msaa = (m_mainSwapChain.flags&BGFX_SWAP_CHAIN_MSAA_MASK)>>BGFX_SWAP_CHAIN_MSAA_SHIFT;
				tvm.printf(10, pos++, 0x8b, " Reset flags: [%c] vsync, [%c] MSAAx%d, [%c] MaxAnisotropy "
					, !!(m_reset&BGFX_RESET_VSYNC) ? '\xfe' : ' '
					, 0 != msaa ? '\xfe' : ' '
					, 1<<msaa
					, !!(m_reset&BGFX_RESET_MAXANISOTROPY) ? '\xfe' : ' '
					);

				double elapsedCpuMs = double(frameTime)*toMs;
				tvm.printf(10, pos++, 0x8b, "   Submitted: %5d (draw %5d, compute %4d) / Binds %d / CPU %7.4f [ms] %c GPU %7.4f [ms] (latency %d) "
					, _render->m_numRenderItems
					, rii.m_numKeyType[0]
					, rii.m_numKeyType[1]
					, _render->m_numRenderBinds
					, elapsedCpuMs
					, elapsedCpuMs > maxGpuElapsed ? '>' : '<'
					, maxGpuElapsed
					, maxGpuLatency
					);

				for (uint32_t ii = 0; ii < Topology::Count; ++ii)
				{
					tvm.printf(10, pos++, 0x8b, "   %9s: %7d (#inst: %5d), submitted: %7d "
						, getName(Topology::Enum(ii) )
						, rii.m_numPrimsRendered[ii]
						, rii.m_numInstances[ii]
						, rii.m_numPrimsSubmitted[ii]
						);
				}

				if (NULL != m_renderDocDll)
				{
					tvm.printf(tvm.m_width-27, 0, 0x4f, " [F11 - RenderDoc capture] ");
				}

				tvm.printf(10, pos++, 0x8b, "      Indices: %7d ", rii.m_numIndices);
				tvm.printf(10, pos++, 0x8b, "     DVB size: %7d ", _render->m_vboffset);
				tvm.printf(10, pos++, 0x8b, "     DIB size: %7d ", _render->m_iboffset);

				pos++;
				tvm.printf(10, pos++, 0x8b, " Occlusion queries: %3d ", m_occlusionQuery.m_control.getNumUsed() );

				pos++;
				tvm.printf(10, pos++, 0x8b, " State cache:             ");
				tvm.printf(10, pos++, 0x8b, " PSO    | DSL    |  DS    ");
				tvm.printf(10, pos++, 0x8b, " %6d | %6d | %6d "
					, m_pipelineStateCache.getCount()
					, m_descriptorSetLayoutCache.getCount()
					, descriptorSetCount
					);
				pos++;

				{
					char strUsed[64];
					bx::prettify(strUsed, sizeof(strUsed), m_uniformScratchBuffer.m_totalUsed);

					char strTotal[64];
					bx::prettify(strTotal, sizeof(strTotal), m_uniformScratchBuffer.m_chunkControl.m_size);

					tvm.printf(10, pos++, 0x8b, "Uniform scratch size: %s / %s.", strUsed, strTotal);
				}

				pos++;
				double captureMs = double(captureElapsed)*toMs;
				tvm.printf(10, pos++, 0x8b, "     Capture: %7.4f [ms] ", captureMs);

				uint8_t attr[2] = { 0x8c, 0x8a };
				uint8_t attrIndex = _render->m_waitSubmit < _render->m_waitRender;

				tvm.printf(10, pos++, attr[attrIndex&1], " Submit wait: %7.4f [ms] ", _render->m_waitSubmit*toMs);
				tvm.printf(10, pos++, attr[(attrIndex+1)&1], " Render wait: %7.4f [ms] ", _render->m_waitRender*toMs);

				min = frameTime;
				max = frameTime;
				presentMin = m_presentElapsed;
				presentMax = m_presentElapsed;
			}

			dbgTextSubmit(this, _textVideoMemBlitter, tvm, _render->m_debugFrameBuffer, _render->m_debugTextScale);

			BGFX_VK_PROFILER_END();
		}
		else if (_render->m_debug & BGFX_DEBUG_TEXT)
		{
			BGFX_VK_PROFILER_BEGIN_LITERAL("debugtext", kColorFrame);

			dbgTextSubmit(this, _textVideoMemBlitter, _render->m_textVideoMem, _render->m_debugFrameBuffer, _render->m_debugTextScale);

			BGFX_VK_PROFILER_END();
		}

		m_presentElapsed = 0;

		uniformScratchBuffer.end();

		{
			BGFX_PROFILER_SCOPE("stagingScratchBuffer::flush", kColorResource);
			stagingScratchBuffer.flush();
		}

		if (!_render->m_flush)
		{
			for (uint16_t ii = 0; ii < m_numWindows; ++ii)
			{
				FrameBufferVK& fb = getFrameBuffer(m_windows[ii]);

				if (fb.m_needPresent)
				{
					fb.resolve();

					fb.m_swapChain.transitionImage(m_commandBuffer);

					m_cmd.addSwapChain(fb.m_swapChain);
				}
			}
		}

		kick();
	}

} /* namespace vk */ } // namespace bgfx

#else

namespace bgfx { namespace vk
{
	RendererContextI* rendererCreate(const Init& _init)
	{
		BX_UNUSED(_init);
		return NULL;
	}

	void rendererDestroy()
	{
	}
} /* namespace vk */ } // namespace bgfx

#endif // BGFX_CONFIG_RENDERER_VULKAN
