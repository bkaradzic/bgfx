/*
 * Copyright 2011-2025 Attila Kocsis. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_METAL

#define CA_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#define NS_PRIVATE_IMPLEMENTATION
#include <metal-cpp/metal.hpp>

#include "renderer_mtl.h"
#include "video_mtl.h"
#include "renderer.h"
#include <bx/macros.h>
#include <bx/pixelformat.h>

#if BX_PLATFORM_OSX
#	include <IOKit/IOKitLib.h>
#endif // BX_PLATFORM_OSX

namespace bgfx { namespace mtl
{
	struct PrimInfo
	{
		MTL::PrimitiveType m_type;
		uint32_t m_min;
		uint32_t m_div;
		uint32_t m_sub;
	};

	static const PrimInfo s_primInfo[] =
	{
		{ MTL::PrimitiveTypeTriangle,      3, 3, 0 },
		{ MTL::PrimitiveTypeTriangleStrip, 3, 1, 2 },
		{ MTL::PrimitiveTypeLine,          2, 2, 0 },
		{ MTL::PrimitiveTypeLineStrip,     2, 1, 1 },
		{ MTL::PrimitiveTypePoint,         1, 1, 0 },
	};
	static_assert(Topology::Count == BX_COUNTOF(s_primInfo) );

	static const char* s_attribName[] =
	{
		"a_position",
		"a_normal",
		"a_tangent",
		"a_bitangent",
		"a_color0",
		"a_color1",
		"a_color2",
		"a_color3",
		"a_indices",
		"a_weight",
		"a_texcoord0",
		"a_texcoord1",
		"a_texcoord2",
		"a_texcoord3",
		"a_texcoord4",
		"a_texcoord5",
		"a_texcoord6",
		"a_texcoord7",
		"a_texcoord8",
		"a_texcoord9",
		"a_texcoord10",
		"a_texcoord11",
		"a_texcoord12",
		"a_texcoord13",
		"a_texcoord14",
		"a_texcoord15",
	};
	static_assert(Attrib::Count == BX_COUNTOF(s_attribName) );

	static const char* s_instanceDataName[] =
	{
		"i_data0",
		"i_data1",
		"i_data2",
		"i_data3",
		"i_data4",
		"i_data5",
		"i_data6",
		"i_data7",
		"i_data8",
		"i_data9",
		"i_data10",
		"i_data11",
		"i_data12",
		"i_data13",
		"i_data14",
		"i_data15",
	};
	static_assert(BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT == BX_COUNTOF(s_instanceDataName) );

	static const MTL::VertexFormat s_attribType[][4][2] = //type, count, normalized
	{
		{ // Int8
			{ MTL::VertexFormatChar,                  MTL::VertexFormatCharNormalized        },
			{ MTL::VertexFormatChar2,                 MTL::VertexFormatChar2Normalized       },
			{ MTL::VertexFormatChar3,                 MTL::VertexFormatChar3Normalized       },
			{ MTL::VertexFormatChar4,                 MTL::VertexFormatChar4Normalized       },
		},
		{ // Uint8
			{ MTL::VertexFormatUChar,                 MTL::VertexFormatUCharNormalized       },
			{ MTL::VertexFormatUChar2,                MTL::VertexFormatUChar2Normalized      },
			{ MTL::VertexFormatUChar3,                MTL::VertexFormatUChar3Normalized      },
			{ MTL::VertexFormatUChar4,                MTL::VertexFormatUChar4Normalized      },
		},
		{ // Uint10
			{ MTL::VertexFormatUInt1010102Normalized, MTL::VertexFormatUInt1010102Normalized },
			{ MTL::VertexFormatUInt1010102Normalized, MTL::VertexFormatUInt1010102Normalized },
			{ MTL::VertexFormatUInt1010102Normalized, MTL::VertexFormatUInt1010102Normalized },
			{ MTL::VertexFormatUInt1010102Normalized, MTL::VertexFormatUInt1010102Normalized },
		},
		{ // Int16
			{ MTL::VertexFormatShort,                 MTL::VertexFormatShortNormalized       },
			{ MTL::VertexFormatShort2,                MTL::VertexFormatShort2Normalized      },
			{ MTL::VertexFormatShort3,                MTL::VertexFormatShort3Normalized      },
			{ MTL::VertexFormatShort4,                MTL::VertexFormatShort4Normalized      },
		},
		{ // Uint16
			{ MTL::VertexFormatUShort,                MTL::VertexFormatUShortNormalized      },
			{ MTL::VertexFormatUShort2,               MTL::VertexFormatUShort2Normalized     },
			{ MTL::VertexFormatUShort3,               MTL::VertexFormatUShort3Normalized     },
			{ MTL::VertexFormatUShort4,               MTL::VertexFormatUShort4Normalized     },
		},
		{ // Half
			{ MTL::VertexFormatHalf,                  MTL::VertexFormatHalf                  },
			{ MTL::VertexFormatHalf2,                 MTL::VertexFormatHalf2                 },
			{ MTL::VertexFormatHalf3,                 MTL::VertexFormatHalf3                 },
			{ MTL::VertexFormatHalf4,                 MTL::VertexFormatHalf4                 },
		},
		{ // Float
			{ MTL::VertexFormatFloat,                 MTL::VertexFormatFloat                 },
			{ MTL::VertexFormatFloat2,                MTL::VertexFormatFloat2                },
			{ MTL::VertexFormatFloat3,                MTL::VertexFormatFloat3                },
			{ MTL::VertexFormatFloat4,                MTL::VertexFormatFloat4                },
		},
		{ // Int32 (32-bit integers can't be normalized; both slots are the SINT format)
			{ MTL::VertexFormatInt,                   MTL::VertexFormatInt                   },
			{ MTL::VertexFormatInt2,                  MTL::VertexFormatInt2                  },
			{ MTL::VertexFormatInt3,                  MTL::VertexFormatInt3                  },
			{ MTL::VertexFormatInt4,                  MTL::VertexFormatInt4                  },
		},
		{ // Uint32
			{ MTL::VertexFormatUInt,                  MTL::VertexFormatUInt                  },
			{ MTL::VertexFormatUInt2,                 MTL::VertexFormatUInt2                 },
			{ MTL::VertexFormatUInt3,                 MTL::VertexFormatUInt3                 },
			{ MTL::VertexFormatUInt4,                 MTL::VertexFormatUInt4                 },
		},
	};
	static_assert(AttribType::Count == BX_COUNTOF(s_attribType) );

	static const MTL::CullMode s_cullMode[] =
	{
		MTL::CullModeNone,
		MTL::CullModeFront,
		MTL::CullModeBack,
		MTL::CullModeNone
	};

	static const MTL::BlendFactor s_blendFactor[][2] =
	{
		{ MTL::BlendFactor(0),                      MTL::BlendFactor(0)                      }, // ignored
		{ MTL::BlendFactorZero,                     MTL::BlendFactorZero                     }, // ZERO
		{ MTL::BlendFactorOne,                      MTL::BlendFactorOne                      }, // ONE
		{ MTL::BlendFactorSourceColor,              MTL::BlendFactorSourceAlpha              }, // SRC_COLOR
		{ MTL::BlendFactorOneMinusSourceColor,      MTL::BlendFactorOneMinusSourceAlpha      }, // INV_SRC_COLOR
		{ MTL::BlendFactorSourceAlpha,              MTL::BlendFactorSourceAlpha              }, // SRC_ALPHA
		{ MTL::BlendFactorOneMinusSourceAlpha,      MTL::BlendFactorOneMinusSourceAlpha      }, // INV_SRC_ALPHA
		{ MTL::BlendFactorDestinationAlpha,         MTL::BlendFactorDestinationAlpha         }, // DST_ALPHA
		{ MTL::BlendFactorOneMinusDestinationAlpha, MTL::BlendFactorOneMinusDestinationAlpha }, // INV_DST_ALPHA
		{ MTL::BlendFactorDestinationColor,         MTL::BlendFactorDestinationAlpha         }, // DST_COLOR
		{ MTL::BlendFactorOneMinusDestinationColor, MTL::BlendFactorOneMinusDestinationAlpha }, // INV_DST_COLOR
		{ MTL::BlendFactorSourceAlphaSaturated,     MTL::BlendFactorOne                      }, // SRC_ALPHA_SAT
		{ MTL::BlendFactorBlendColor,               MTL::BlendFactorBlendColor               }, // FACTOR
		{ MTL::BlendFactorOneMinusBlendColor,       MTL::BlendFactorOneMinusBlendColor       }, // INV_FACTOR
	};

	static const MTL::BlendOperation s_blendEquation[] =
	{
		MTL::BlendOperationAdd,
		MTL::BlendOperationSubtract,
		MTL::BlendOperationReverseSubtract,
		MTL::BlendOperationMin,
		MTL::BlendOperationMax,
	};

	static const MTL::CompareFunction s_cmpFunc[] =
	{
		MTL::CompareFunctionAlways,
		MTL::CompareFunctionLess,
		MTL::CompareFunctionLessEqual,
		MTL::CompareFunctionEqual,
		MTL::CompareFunctionGreaterEqual,
		MTL::CompareFunctionGreater,
		MTL::CompareFunctionNotEqual,
		MTL::CompareFunctionNever,
		MTL::CompareFunctionAlways,
	};

	static const MTL::StencilOperation s_stencilOp[] =
	{
		MTL::StencilOperationZero,
		MTL::StencilOperationKeep,
		MTL::StencilOperationReplace,
		MTL::StencilOperationIncrementWrap,
		MTL::StencilOperationIncrementClamp,
		MTL::StencilOperationDecrementWrap,
		MTL::StencilOperationDecrementClamp,
		MTL::StencilOperationInvert,
	};

	static const MTL::SamplerAddressMode s_textureAddress[] =
	{
		MTL::SamplerAddressModeRepeat,
		MTL::SamplerAddressModeMirrorRepeat,
		MTL::SamplerAddressModeClampToEdge,
		MTL::SamplerAddressModeClampToBorderColor,
	};

	static const MTL::SamplerMinMagFilter s_textureFilterMinMag[] =
	{
		MTL::SamplerMinMagFilterLinear,
		MTL::SamplerMinMagFilterNearest,
		MTL::SamplerMinMagFilterLinear,
	};

	static const MTL::SamplerMipFilter s_textureFilterMip[] =
	{
		MTL::SamplerMipFilterLinear,
		MTL::SamplerMipFilterNearest,
	};

	struct TextureFormatInfo
	{
		MTL::PixelFormat            fmt;
		MTL::PixelFormat            fmtSrgb;
		MTL::ReadWriteTextureTier   rwTier;
		MTL::TextureSwizzleChannels mapping;
		bool                        autoGetMipmap;
	};

BX_PRAGMA_DIAGNOSTIC_PUSH();
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG("-Wunguarded-availability-new");

	static TextureFormatInfo s_textureFormat[] =
	{
#define $0 MTL::TextureSwizzleZero
#define $1 MTL::TextureSwizzleOne
#define $R MTL::TextureSwizzleRed
#define $G MTL::TextureSwizzleGreen
#define $B MTL::TextureSwizzleBlue
#define $A MTL::TextureSwizzleAlpha
		{ MTL::PixelFormatBC1_RGBA,              MTL::PixelFormatBC1_RGBA_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC1
		{ MTL::PixelFormatBC2_RGBA,              MTL::PixelFormatBC2_RGBA_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC2
		{ MTL::PixelFormatBC3_RGBA,              MTL::PixelFormatBC3_RGBA_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC3
		{ MTL::PixelFormatBC4_RUnorm,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC4
		{ MTL::PixelFormatBC4_RSnorm,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC4S
		{ MTL::PixelFormatBC5_RGUnorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC5
		{ MTL::PixelFormatBC5_RGSnorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC5S
		{ MTL::PixelFormatBC6H_RGBFloat,         MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC6H
		{ MTL::PixelFormatBC6H_RGBUfloat,        MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC6HU
		{ MTL::PixelFormatBC7_RGBAUnorm,         MTL::PixelFormatBC7_RGBAUnorm_sRGB,   MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // BC7
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ETC1
		{ MTL::PixelFormatETC2_RGB8,             MTL::PixelFormatETC2_RGB8_sRGB,       MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ETC2
		{ MTL::PixelFormatEAC_RGBA8,             MTL::PixelFormatEAC_RGBA8_sRGB,       MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ETC2A
		{ MTL::PixelFormatETC2_RGB8A1,           MTL::PixelFormatETC2_RGB8A1_sRGB,     MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ETC2A1
		{ MTL::PixelFormatEAC_R11Unorm,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // EACR11 UNORM
		{ MTL::PixelFormatEAC_R11Snorm,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // EACR11 SNORM
		{ MTL::PixelFormatEAC_RG11Unorm,         MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // EACRG11 UNORM
		{ MTL::PixelFormatEAC_RG11Snorm,         MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // EACRG11 SNORM
		{ MTL::PixelFormatPVRTC_RGB_2BPP,        MTL::PixelFormatPVRTC_RGB_2BPP_sRGB,  MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // PTC12
		{ MTL::PixelFormatPVRTC_RGB_4BPP,        MTL::PixelFormatPVRTC_RGB_4BPP_sRGB,  MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // PTC14
		{ MTL::PixelFormatPVRTC_RGBA_2BPP,       MTL::PixelFormatPVRTC_RGBA_2BPP_sRGB, MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // PTC12A
		{ MTL::PixelFormatPVRTC_RGBA_4BPP,       MTL::PixelFormatPVRTC_RGBA_4BPP_sRGB, MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // PTC14A
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // PTC22
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // PTC24
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ATC
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ATCE
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ATCI
		{ MTL::PixelFormatASTC_4x4_LDR,          MTL::PixelFormatASTC_4x4_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC4x4
		{ MTL::PixelFormatASTC_5x4_LDR,          MTL::PixelFormatASTC_5x4_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC5x4
		{ MTL::PixelFormatASTC_5x5_LDR,          MTL::PixelFormatASTC_5x5_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC5x5
		{ MTL::PixelFormatASTC_6x5_LDR,          MTL::PixelFormatASTC_6x5_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC6x5
		{ MTL::PixelFormatASTC_6x6_LDR,          MTL::PixelFormatASTC_6x6_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC6x6
		{ MTL::PixelFormatASTC_8x5_LDR,          MTL::PixelFormatASTC_8x5_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC8x5
		{ MTL::PixelFormatASTC_8x6_LDR,          MTL::PixelFormatASTC_8x6_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC8x6
		{ MTL::PixelFormatASTC_8x8_LDR,          MTL::PixelFormatASTC_8x8_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC8x8
		{ MTL::PixelFormatASTC_10x5_LDR,         MTL::PixelFormatASTC_10x5_sRGB,       MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC10x5
		{ MTL::PixelFormatASTC_10x6_LDR,         MTL::PixelFormatASTC_10x6_sRGB,       MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC10x6
		{ MTL::PixelFormatASTC_10x8_LDR,         MTL::PixelFormatASTC_10x8_sRGB,       MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC10x8
		{ MTL::PixelFormatASTC_10x10_LDR,        MTL::PixelFormatASTC_10x10_sRGB,      MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC10x10
		{ MTL::PixelFormatASTC_12x10_LDR,        MTL::PixelFormatASTC_12x10_sRGB,      MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC12x10
		{ MTL::PixelFormatASTC_12x12_LDR,        MTL::PixelFormatASTC_12x12_sRGB,      MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // ASTC12x12
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // Unknown
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // R1
		{ MTL::PixelFormatA8Unorm,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // A8
		{ MTL::PixelFormatR8Unorm,               MTL::PixelFormatR8Unorm_sRGB,         MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, true  }, // R8
		{ MTL::PixelFormatR8Sint,                MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // R8I
		{ MTL::PixelFormatR8Uint,                MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // R8U
		{ MTL::PixelFormatR8Snorm,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, true  }, // R8S
		{ MTL::PixelFormatR16Unorm,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // R16
		{ MTL::PixelFormatR16Sint,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // R16I
		{ MTL::PixelFormatR16Uint,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // R16U
		{ MTL::PixelFormatR16Float,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, true  }, // R16F
		{ MTL::PixelFormatR16Snorm,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // R16S
		{ MTL::PixelFormatR32Sint,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier1,    { $R, $G, $B, $A }, false }, // R32I
		{ MTL::PixelFormatR32Uint,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier1,    { $R, $G, $B, $A }, false }, // R32U
		{ MTL::PixelFormatR32Float,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier1,    { $R, $G, $B, $A }, false }, // R32F
		{ MTL::PixelFormatRG8Unorm,              MTL::PixelFormatRG8Unorm_sRGB,        MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RG8
		{ MTL::PixelFormatRG8Sint,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RG8I
		{ MTL::PixelFormatRG8Uint,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RG8U
		{ MTL::PixelFormatRG8Snorm,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RG8S
		{ MTL::PixelFormatRG16Unorm,             MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RG16
		{ MTL::PixelFormatRG16Sint,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RG16I
		{ MTL::PixelFormatRG16Uint,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RG16U
		{ MTL::PixelFormatRG16Float,             MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RG16F
		{ MTL::PixelFormatRG16Snorm,             MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RG16S
		{ MTL::PixelFormatRG32Sint,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RG32I
		{ MTL::PixelFormatRG32Uint,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RG32U
		{ MTL::PixelFormatRG32Float,             MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RG32F
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RGB8
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RGB8I
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RGB8U
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RGB8S
		{ MTL::PixelFormatRGB9E5Float,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RGB9E5F
		{ MTL::PixelFormatBGRA8Unorm,            MTL::PixelFormatBGRA8Unorm_sRGB,      MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // BGRA8
		{ MTL::PixelFormatRGBA8Unorm,            MTL::PixelFormatRGBA8Unorm_sRGB,      MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, true  }, // RGBA8
		{ MTL::PixelFormatRGBA8Sint,             MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // RGBA8I
		{ MTL::PixelFormatRGBA8Uint,             MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // RGBA8U
		{ MTL::PixelFormatRGBA8Snorm,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RGBA8S
		{ MTL::PixelFormatRGBA16Unorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RGBA16
		{ MTL::PixelFormatRGBA16Sint,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // RGBA16I
		{ MTL::PixelFormatRGBA16Uint,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // RGBA16U
		{ MTL::PixelFormatRGBA16Float,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, true  }, // RGBA16F
		{ MTL::PixelFormatRGBA16Snorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RGBA16S
		{ MTL::PixelFormatRGBA32Sint,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // RGBA32I
		{ MTL::PixelFormatRGBA32Uint,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, false }, // RGBA32U
		{ MTL::PixelFormatRGBA32Float,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTier2,    { $R, $G, $B, $A }, true  }, // RGBA32F
		{ MTL::PixelFormatB5G6R5Unorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // B5G6R5
		{ MTL::PixelFormatB5G6R5Unorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $B, $G, $R, $A }, true  }, // R5G6B5
		{ MTL::PixelFormatABGR4Unorm,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $G, $B, $A, $R }, true  }, // BGRA4
		{ MTL::PixelFormatABGR4Unorm,            MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $A, $B, $G, $R }, true  }, // RGBA4
		{ MTL::PixelFormatBGR5A1Unorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // BGR5A1
		{ MTL::PixelFormatBGR5A1Unorm,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $B, $G, $R, $A }, true  }, // RGB5A1
		{ MTL::PixelFormatRGB10A2Unorm,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RGB10A2
		{ MTL::PixelFormatRGB10A2Uint,           MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // RGB10A2U
		{ MTL::PixelFormatRG11B10Float,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, true  }, // RG11B10F
		{ MTL::PixelFormatInvalid,               MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // UnknownDepth
		{ MTL::PixelFormatDepth16Unorm,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D16
		{ MTL::PixelFormatDepth32Float,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D24
		{ MTL::PixelFormatDepth24Unorm_Stencil8, MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D24S8
		{ MTL::PixelFormatDepth32Float,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D32
		{ MTL::PixelFormatDepth32Float,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D16F
		{ MTL::PixelFormatDepth32Float,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D24F
		{ MTL::PixelFormatDepth32Float,          MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D32F
		{ MTL::PixelFormatDepth32Float_Stencil8, MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D32FS8
		{ MTL::PixelFormatStencil8,              MTL::PixelFormatInvalid,              MTL::ReadWriteTextureTierNone, { $R, $G, $B, $A }, false }, // D0S8
#undef $0
#undef $1
#undef $R
#undef $G
#undef $B
#undef $A
	};
	static_assert(TextureFormat::Count == BX_COUNTOF(s_textureFormat) );

BX_PRAGMA_DIAGNOSTIC_POP();

	static bool isIdentitySwizzle(const MTL::TextureSwizzleChannels& _mapping)
	{
		return true
			&& MTL::TextureSwizzleRed   == _mapping.red
			&& MTL::TextureSwizzleGreen == _mapping.green
			&& MTL::TextureSwizzleBlue  == _mapping.blue
			&& MTL::TextureSwizzleAlpha == _mapping.alpha
			;
	}

	// Reference(s):
	//
	// - Metal feature set tables
	//   https://web.archive.org/web/20230330111145/https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf
	//
	// - MTLPixelFormat pixel format capabilities
	//   https://developer.apple.com/documentation/metal/mtlpixelformat
	//
	struct TextureFormatCaps
	{
		TextureFormatCaps(MTL::Device* _device, bool _hasPacked16Formats, bool _hasDepth32FloatStencil8)
		{
			m_ios      = BX_ENABLED(BX_PLATFORM_IOS) || BX_ENABLED(BX_PLATFORM_VISIONOS);
			m_osx      = BX_ENABLED(BX_PLATFORM_OSX);
			m_apple    = _device->supportsFamily(MTL::GPUFamilyApple1);
			m_apple3   = _device->supportsFamily(MTL::GPUFamilyApple3);
			m_apple7   = _device->supportsFamily(MTL::GPUFamilyApple7);
			m_mac2     = _device->supportsFamily(MTL::GPUFamilyMac2);
			m_bc       = _device->supportsBCTextureCompression();
			m_filter32 = _device->supports32BitFloatFiltering();
			m_packed16 = _hasPacked16Formats;
			m_d32fs8   = _hasDepth32FloatStencil8;
			m_rwTier   = _device->readWriteTextureSupport();
		}

		uint32_t getCaps(TextureFormat::Enum _fmt) const
		{
			const TextureFormatInfo& tfi = s_textureFormat[_fmt];

			if (MTL::PixelFormatInvalid == tfi.fmt)
			{
				return BGFX_CAPS_FORMAT_TEXTURE_NONE;
			}

			bool supported   = false;
			bool framebuffer = false;
			bool multisample = false;
			bool storage     = false;
			bool supports3D  = false;
			bool autoMipmap  = tfi.autoGetMipmap;

			switch (_fmt)
			{
			case TextureFormat::BC1:
			case TextureFormat::BC2:
			case TextureFormat::BC3:
			case TextureFormat::BC4:
			case TextureFormat::BC4S:
			case TextureFormat::BC5:
			case TextureFormat::BC5S:
			case TextureFormat::BC6H:
			case TextureFormat::BC6HU:
			case TextureFormat::BC7:
				supported = m_bc;
				break;

			case TextureFormat::ETC2:
			case TextureFormat::ETC2A:
			case TextureFormat::ETC2A1:
			case TextureFormat::EACR11:
			case TextureFormat::EACR11S:
			case TextureFormat::EACRG11:
			case TextureFormat::EACRG11S:
				supported = m_apple;
				break;

			case TextureFormat::PTC12:
			case TextureFormat::PTC14:
			case TextureFormat::PTC12A:
			case TextureFormat::PTC14A:
				// PVRTC is only available on iOS/tvOS/visionOS Apple GPUs.
				supported = m_apple && m_ios;
				break;

			case TextureFormat::ASTC4x4:
			case TextureFormat::ASTC5x4:
			case TextureFormat::ASTC5x5:
			case TextureFormat::ASTC6x5:
			case TextureFormat::ASTC6x6:
			case TextureFormat::ASTC8x5:
			case TextureFormat::ASTC8x6:
			case TextureFormat::ASTC8x8:
			case TextureFormat::ASTC10x5:
			case TextureFormat::ASTC10x6:
			case TextureFormat::ASTC10x8:
			case TextureFormat::ASTC10x10:
			case TextureFormat::ASTC12x10:
			case TextureFormat::ASTC12x12:
				supported = m_apple;
				break;

			case TextureFormat::A8:
				// A8Unorm is not color-renderable on any Metal GPU.
				supported  = true;
				supports3D = true;
				break;

			case TextureFormat::R8:
			case TextureFormat::RG8:
			case TextureFormat::RGBA8:
			case TextureFormat::BGRA8:
			case TextureFormat::R8S:
			case TextureFormat::RG8S:
			case TextureFormat::RGBA8S:
			case TextureFormat::R8I:
			case TextureFormat::R8U:
			case TextureFormat::RG8I:
			case TextureFormat::RG8U:
			case TextureFormat::RGBA8I:
			case TextureFormat::RGBA8U:
				supported   = true;
				framebuffer = true;
				multisample = true;
				storage     = true;
				supports3D  = true;
				break;

			case TextureFormat::R16:
			case TextureFormat::R16S:
			case TextureFormat::RG16:
			case TextureFormat::RG16S:
			case TextureFormat::RGBA16:
			case TextureFormat::RGBA16S:
				// Unorm/Snorm 16-bit formats: Apple GPUs and Mac2 only.
				supported   = m_apple || m_mac2;
				framebuffer = true;
				multisample = true;
				supports3D  = true;
				break;

			case TextureFormat::R16F:
			case TextureFormat::RG16F:
			case TextureFormat::RGBA16F:
			case TextureFormat::R16I:
			case TextureFormat::R16U:
			case TextureFormat::RG16I:
			case TextureFormat::RG16U:
			case TextureFormat::RGBA16I:
			case TextureFormat::RGBA16U:
				supported   = true;
				framebuffer = true;
				multisample = true;
				storage     = true;
				supports3D  = true;
				break;

			case TextureFormat::R32F:
			case TextureFormat::RG32F:
				// 32-bit float MSAA requires Mac2 or Apple7+ GPU family.
				supported   = true;
				framebuffer = true;
				multisample = m_mac2 || m_apple7;
				storage     = true;
				supports3D  = true;
				autoMipmap  = m_filter32;
				break;

			case TextureFormat::RGBA32F:
				// RGBA32Float MSAA requires Mac2.
				supported   = true;
				framebuffer = true;
				multisample = m_mac2;
				storage     = true;
				supports3D  = true;
				autoMipmap  = m_filter32;
				break;

			case TextureFormat::R32I:
			case TextureFormat::R32U:
			case TextureFormat::RG32I:
			case TextureFormat::RG32U:
			case TextureFormat::RGBA32I:
			case TextureFormat::RGBA32U:
				// Integer 32-bit formats do not support MSAA.
				supported   = true;
				framebuffer = true;
				storage     = true;
				supports3D  = true;
				break;

			case TextureFormat::RGB10A2:
			case TextureFormat::RG11B10F:
				supported   = true;
				framebuffer = true;
				multisample = true;
				supports3D  = true;
				break;

			case TextureFormat::RGB10A2U:
				supported   = true;
				framebuffer = true;
				multisample = true;
				supports3D  = true;
				break;

			case TextureFormat::RGB9E5F:
				// Not color-renderable on Mac (non-Apple) GPUs.
				supported   = true;
				framebuffer = m_apple;
				multisample = m_apple;
				supports3D  = true;
				autoMipmap  = m_apple;
				break;

			case TextureFormat::B5G6R5:
			case TextureFormat::R5G6B5:
			case TextureFormat::BGRA4:
			case TextureFormat::RGBA4:
			case TextureFormat::BGR5A1:
			case TextureFormat::RGB5A1:
				// Packed 16-bit formats require macOS 11.0+ / iOS 8.0+.
				supported   = m_packed16;
				framebuffer = true;
				multisample = true;
				supports3D  = true;
				break;

			case TextureFormat::D16:
			case TextureFormat::D24:
			case TextureFormat::D24S8:
			case TextureFormat::D32:
			case TextureFormat::D16F:
			case TextureFormat::D24F:
			case TextureFormat::D32F:
			case TextureFormat::D0S8:
				supported   = true;
				framebuffer = true;
				multisample = true;
				break;

			case TextureFormat::D32FS8:
				supported   = m_d32fs8;
				framebuffer = true;
				multisample = true;
				break;

			default:
				break;
			}

			if (!supported)
			{
				return BGFX_CAPS_FORMAT_TEXTURE_NONE;
			}

			if (!isIdentitySwizzle(tfi.mapping) )
			{
				framebuffer = false;
				multisample = false;
			}

			uint32_t caps = 0
				| BGFX_CAPS_FORMAT_TEXTURE_2D
				| BGFX_CAPS_FORMAT_TEXTURE_CUBE
				| BGFX_CAPS_FORMAT_TEXTURE_VERTEX
				| (supports3D ? BGFX_CAPS_FORMAT_TEXTURE_3D : 0)
				;

			if (MTL::PixelFormatInvalid != tfi.fmtSrgb)
			{
				caps |= 0
					| BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB
					| BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB
					| (supports3D ? BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB : 0)
					;
			}

			if (framebuffer)
			{
				caps |= BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER;
			}

			if (multisample)
			{
				caps |= 0
					| BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA
					| BGFX_CAPS_FORMAT_TEXTURE_MSAA
					;
			}

			if (storage)
			{
				caps |= BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE;

				if (true
				&&  MTL::ReadWriteTextureTierNone != tfi.rwTier
				&&  tfi.rwTier <= m_rwTier
				   )
				{
					caps |= BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ;
				}
			}
			else if (TextureFormat::RG11B10F == _fmt)
			{
				caps |= BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE;
			}

			if (autoMipmap)
			{
				caps |= BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN;
			}

			if (false
			||  TextureFormat::BGRA8   == _fmt
			||  TextureFormat::RGB10A2 == _fmt
			||  TextureFormat::RGBA16F == _fmt
			   )
			{
				// CAMetalLayer accepts BGRA8Unorm(_sRGB), RGB10A2Unorm and RGBA16Float as drawable pixel formats.
				caps |= BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER;
			}

			return caps;
		}

		bool m_ios;
		bool m_osx;
		bool m_apple;
		bool m_apple3;
		bool m_apple7;
		bool m_mac2;
		bool m_bc;
		bool m_filter32;
		bool m_packed16;
		bool m_d32fs8;
		MTL::ReadWriteTextureTier m_rwTier;
	};

	int32_t s_msaa[] =
	{
		 1,
		 2,
		 4,
		 8,
		16,
	};

	static float s_shadingRate[] =
	{
		1.0f,
		0.75f,
		0.75f,
		0.5f,
		0.5f,
		0.5f,
		0.25f,
	};
	static_assert(ShadingRate::Count == BX_COUNTOF(s_shadingRate) );

	static UniformType::Enum convertMtlType(MTL::DataType _type)
	{
		switch (_type)
		{
		case MTL::DataTypeUInt:
		case MTL::DataTypeInt:
			return UniformType::Sampler;

		case MTL::DataTypeFloat:
		case MTL::DataTypeFloat2:
		case MTL::DataTypeFloat3:
		case MTL::DataTypeFloat4:
			return UniformType::Vec4;

		case MTL::DataTypeFloat3x3:
			return UniformType::Mat3;

		case MTL::DataTypeFloat4x4:
			return UniformType::Mat4;

		default:
			break;
		};

		BX_ASSERT(false, "Unrecognized Mtl Data type 0x%04x.", _type);
		return UniformType::End;
	}

#if BX_PLATFORM_OSX
	static uint32_t getEntryProperty(io_registry_entry_t _entry, CFStringRef _propertyName)
	{
		uint32_t result = 0;

		CFTypeRef typeRef = IORegistryEntrySearchCFProperty(
			  _entry
			, kIOServicePlane
			, _propertyName
			, kCFAllocatorDefault
			, kIORegistryIterateRecursively | kIORegistryIterateParents
			);

		if (NULL != typeRef)
		{
			const uint32_t* value = (const uint32_t*)(CFDataGetBytePtr( (CFDataRef)typeRef) );
			if (NULL != value)
			{
				result = *value;
			}

			CFRelease(typeRef);
		}

		return result;
	}
#endif // BX_PLATFORM_OSX

static const char* s_accessNames[] = {
	"Access::Read",
	"Access::Write",
	"Access::ReadWrite",
};
static_assert(BX_COUNTOF(s_accessNames) == Access::Count, "Invalid s_accessNames count");

#ifndef __IPHONE_OS_VERSION_MAX_ALLOWED
#	define __IPHONE_OS_VERSION_MAX_ALLOWED 0
#endif // __IPHONE_OS_VERSION_MAX_ALLOWED

#ifndef __MAC_OS_X_VERSION_MAX_ALLOWED
#	define __MAC_OS_X_VERSION_MAX_ALLOWED 0
#endif // __IPHONE_OS_VERSION_MAX_ALLOWED

#ifndef __VISION_OS_VERSION_MAX_ALLOWED
#	define __VISION_OS_VERSION_MAX_ALLOWED 0
#endif // __VISION_OS_VERSION_MAX_ALLOWED

#ifndef BX_XCODE_15
#	define BX_XCODE_15 (0                          \
	|| (__MAC_OS_X_VERSION_MAX_ALLOWED  >= 140000) \
	|| (__IPHONE_OS_VERSION_MAX_ALLOWED >= 170000) \
	)
#endif // BX_XCODE_15

#ifndef BX_XCODE_14
#   define BX_XCODE_14 (0                          \
	|| (__MAC_OS_X_VERSION_MAX_ALLOWED  >= 130000) \
	|| (__IPHONE_OS_VERSION_MAX_ALLOWED >= 160000) \
	)
#endif // BX_XCODE_14

#ifndef BX_XCODE_13
#	define BX_XCODE_13 (0                          \
	|| (__MAC_OS_X_VERSION_MAX_ALLOWED  >= 120000) \
	|| (__IPHONE_OS_VERSION_MAX_ALLOWED >= 150000) \
	)
#endif // BX_XCODE_13

#ifndef BX_XCODE_12
#	define BX_XCODE_12 (0 \
	|| (__MAC_OS_X_VERSION_MAX_ALLOWED  >= 110000) \
	|| (__IPHONE_OS_VERSION_MAX_ALLOWED >= 140000) \
	)
#endif // BX_XCODE_12

#if __VISION_OS_VERSION_MAX_ALLOWED >= 10000
#	define VISION_OS_MINIMUM visionOS 1.0,
#else
#	define VISION_OS_MINIMUM
#endif // __VISION_OS_VERSION_MAX_ALLOWED >= 10000

#define SHADER_FUNCTION_NAME "xlatMtlMain"
#define SHADER_UNIFORM_NAME  "_mtl_u"

	struct ChunkedScratchBufferOffset
	{
		MTL::Buffer* buffer;
		uint32_t offsets[2];
	};

	struct ChunkMtl
	{
		MTL::Buffer* buffer;
		uint8_t* data;
	};

	struct ChunkedScratchBufferMtl : ChunkedScratchBufferT<ChunkedScratchBufferMtl, MTL::Buffer*, ChunkMtl>
	{
		void createUniform(uint32_t _chunkSize, uint32_t _numChunks);

		void createChunk(ChunkMtl& _chunk);
		void destroyChunk(ChunkMtl& _chunk);
		void flushChunk(ChunkMtl& _chunk, uint32_t _size);
		uint32_t currentFrameInFlight() const;
	};

	struct RendererContextMtl;
	static RendererContextMtl* s_renderMtl;

	static uint32_t getBufferBindOffset(const Binding& _bind, uint32_t _size)
	{
		const uint32_t offset = bx::min(_bind.m_offset, _size);
		const uint32_t range  = UINT32_MAX == _bind.m_size
			? _size - offset
			: bx::min(_bind.m_size, _size - offset)
			;

		return 0 != range ? offset : 0;
	}

	struct RendererContextMtl : public RendererContextI
	{
		RendererContextMtl()
			: m_device(NULL)
			, m_bufferIndex(0)
			, m_numWindows(0)
			, m_rtMsaa(false)
			, m_capture(NULL)
			, m_captureSize(0)
			, m_variableRateShadingSupported(false)
			, m_supportsDepthClipMode(false)
			, m_borderColorSupport(false)
			, m_colorPalette(NULL)
			, m_screenshotBlitRenderPipelineState(NULL)
			, m_screenshotBlitPixelFormat(MTL::PixelFormatInvalid)
			, m_commandBuffer(NULL)
			, m_blitCommandEncoder(NULL)
			, m_renderCommandEncoder(NULL)
			, m_computeCommandEncoder(NULL)
			, m_renderCommandEncoderFbh(BGFX_INVALID_HANDLE)
			, m_storeDiscard(BGFX_CLEAR_NONE)
			, m_storeTransient(BGFX_CLEAR_NONE)
			, m_storeColor(0)
			, m_storeColorResolve(0)
			, m_storeDepthStencil(0)
			, m_renderTargetWidth(0)
			, m_renderTargetHeight(0)
			, m_maxAnisotropy(1)
		{
			bx::memSet(&m_windows, 0xff, sizeof(m_windows) );
		}

		~RendererContextMtl()
		{
		}

		bool init(const Init& _init)
		{
			BX_TRACE("Init.");

#define CHECK_FEATURE_AVAILABLE(feature, ...)                                                \
	BX_MACRO_BLOCK_BEGIN                                                                     \
		if (__builtin_available(__VA_ARGS__) ) { feature = true; } else { feature = false; } \
		BX_TRACE("[MTL] OS feature %s: %d", (#feature) + 2, feature);                        \
	BX_MACRO_BLOCK_END

			CHECK_FEATURE_AVAILABLE(m_usesMTLBindings, macOS 13.0, iOS 17.0, tvOS 16.0, macCatalyst 16.0, VISION_OS_MINIMUM *);
			CHECK_FEATURE_AVAILABLE(m_hasCPUCacheModesAndStorageModes, iOS 9.0, macOS 10.11, macCatalyst 13.1, tvOS 9.0, VISION_OS_MINIMUM *);
			CHECK_FEATURE_AVAILABLE(m_hasSynchronizeResource, macOS 10.11, macCatalyst 13.0, *);
			CHECK_FEATURE_AVAILABLE(m_hasVSync, macOS 10.13, macCatalyst 13.1, *);
			CHECK_FEATURE_AVAILABLE(m_hasMaximumDrawableCount, iOS 11.2, macOS 10.13.2, macCatalyst 13.1, tvOS 11.2, VISION_OS_MINIMUM *);
			CHECK_FEATURE_AVAILABLE(m_hasCurrentAllocatedSize, iOS 11.0, macOS 10.13, macCatalyst 13.1, tvOS 11.0, VISION_OS_MINIMUM *);
			CHECK_FEATURE_AVAILABLE(m_hasRecommendedMaxWorkingSetSize, iOS 16.0, macOS 10.12, macCatalyst 13.1, tvOS 16.0, VISION_OS_MINIMUM *);
			CHECK_FEATURE_AVAILABLE(m_transientAliasing, iOS 13.0, macOS 10.15, macCatalyst 13.1, tvOS 13.0, VISION_OS_MINIMUM *);

			m_transientAliasing   = m_transientAliasing && m_hasCPUCacheModesAndStorageModes;
			m_transientKeepFrames = _init.limits.numTransientKeepFrames;
			m_transientPlaced.setCount(BGFX_CONFIG_MAX_TEXTURES);
			m_transientPlaced.clear(true);

			m_fbh = BGFX_INVALID_HANDLE;
			m_mainSwapChain = _init.swapChain;
			m_reset         = _init.reset & (~BGFX_RESET_INTERNAL_FORCE);

			m_device = (MTL::Device*)g_platformData.context;

			if (NULL == m_device)
			{
				m_device = MTL::CreateSystemDefaultDevice();
			}
			else
			{
				retain(m_device);
			}

			if (NULL == m_device)
			{
				BX_WARN(NULL != m_device, "Unable to create Metal device.");
				return false;
			}

			if (m_device->supportsFamily(MTL::GPUFamilyApple4) )
			{
				g_caps.vendorId = BGFX_PCI_ID_APPLE;
				g_caps.deviceId = MTL::GPUFamilyApple4;

				static const MTL::GPUFamily s_appleFamily[] =
				{
					MTL::GPUFamilyApple10,
					MTL::GPUFamilyApple9,
					MTL::GPUFamilyApple8,
					MTL::GPUFamilyApple7,
					MTL::GPUFamilyApple6,
					MTL::GPUFamilyApple5,
				};

				for (uint32_t ii = 0; ii < BX_COUNTOF(s_appleFamily); ++ii)
				{
					if (m_device->supportsFamily(s_appleFamily[ii]) )
					{
						g_caps.deviceId = s_appleFamily[ii];
						break;
					}
				}
			}

#if BX_PLATFORM_OSX
			if (0 == g_caps.vendorId)
			{
				io_registry_entry_t entry;

				uint64_t registryId = m_device->registryID();

				if (0 != registryId)
				{
					entry = IOServiceGetMatchingService(mach_port_t(NULL), IORegistryEntryIDMatching(registryId) );

					if (0 != entry)
					{
						io_registry_entry_t parent;

						if (kIOReturnSuccess == IORegistryEntryGetParentEntry(entry, kIOServicePlane, &parent) )
						{
							g_caps.vendorId = getEntryProperty(parent, CFSTR("vendor-id") );
							g_caps.deviceId = getEntryProperty(parent, CFSTR("device-id") );

							IOObjectRelease(parent);
						}

						IOObjectRelease(entry);
					}
				}
			}
#endif // BX_PLATFORM_OSX

			m_variableRateShadingSupported = false; //m_device.supportsVariableRasterizationRate();

			m_supportsDepthClipMode = false
				|| m_device->supportsFamily(MTL::GPUFamilyMac2)
				|| m_device->supportsFamily(MTL::GPUFamilyApple4);

			m_borderColorSupport = false
				|| m_device->supportsFamily(MTL::GPUFamilyMac2)
				|| m_device->supportsFamily(MTL::GPUFamilyApple7)
				;

			g_caps.numGPUs = 1;
			g_caps.gpu[0].vendorId = g_caps.vendorId;
			g_caps.gpu[0].deviceId = g_caps.deviceId;

			g_caps.supported |= (0
				| BGFX_CAPS_BLEND_INDEPENDENT
				| BGFX_CAPS_COMPUTE
				| BGFX_CAPS_INDEX32
				| BGFX_CAPS_SHADER_F16
				| BGFX_CAPS_SWAP_CHAIN
				| BGFX_CAPS_TEXTURE_EXTERNAL
				| BGFX_CAPS_TRANSPARENT_BACKBUFFER
				| BGFX_CAPS_VERTEX_ATTRIB_UINT10
				);

			bx::memSet(g_caps.colorSpace, 0, sizeof(g_caps.colorSpace) );
			g_caps.colorSpace[ColorSpace::Srgb] = true;

			if (__builtin_available(macOS 11.0, iOS 16.0, tvOS 16.0, macCatalyst 16.0, VISION_OS_MINIMUM *) )
			{
				g_caps.colorSpace[ColorSpace::DisplayP3] = true;
			}

#if BX_PLATFORM_OSX
			if (__builtin_available(macOS 11.0, *) )
			{
				void* screen = MtlObjAccess::send<void*>(objc_lookUpClass("NSScreen"), sel_registerName("mainScreen") );

				if (NULL != screen
				&&  1.0 < MtlObjAccess::send<double>(screen, sel_registerName("maximumPotentialExtendedDynamicRangeColorComponentValue") ) )
				{
					g_caps.supported |= BGFX_CAPS_HDR10;
					g_caps.colorSpace[ColorSpace::ScRgb]     = true;
					g_caps.colorSpace[ColorSpace::Bt2100Pq]  = true;
					g_caps.colorSpace[ColorSpace::Bt2100Hlg] = true;
				}
			}
#endif // BX_PLATFORM_OSX

			g_caps.supported |= (m_device->supportsFamily(MTL::GPUFamilyApple7) || m_device->supportsFamily(MTL::GPUFamilyMac2) )
				? BGFX_CAPS_PRIMITIVE_ID
				: 0
				;

			g_caps.supported |= (m_device->supportsFamily(MTL::GPUFamilyApple5) || m_device->supportsFamily(MTL::GPUFamilyMac2) )
				? BGFX_CAPS_VIEWPORT_LAYER_ARRAY
				: 0
				;

			// Reference(s):
			// - Metal feature set tables
			//   https://web.archive.org/web/20230330111145/https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf
			g_caps.limits.maxTextureSize = (m_device->supportsFamily(MTL::GPUFamilyApple3) || m_device->supportsFamily(MTL::GPUFamilyMac2) ) ? 16384 : 8192;
			g_caps.limits.maxFBAttachments = 8;
			g_caps.supported |= (m_device->supportsFamily(MTL::GPUFamilyApple3) || m_device->supportsFamily(MTL::GPUFamilyMac2) )
				? BGFX_CAPS_DRAW_INDIRECT
				| BGFX_CAPS_TEXTURE_CUBE_ARRAY
				: 0
				;

			g_caps.supported |= m_transientAliasing ? BGFX_CAPS_TEXTURE_ALIASING : 0;

			g_caps.limits.maxTextureLayers = 2048;
			g_caps.limits.maxVertexStreams = BGFX_CONFIG_MAX_VERTEX_STREAMS;
			g_caps.limits.maxVertexAttributes = 31;
			g_caps.limits.maxInstanceData = bx::min<uint32_t>(g_caps.limits.maxInstanceData, g_caps.limits.maxVertexAttributes);
			// Maximum number of entries in the buffer argument table, per graphics or compute function are 31.
			// It is decremented by 1 because 1 entry is used for uniforms.
			g_caps.limits.maxComputeBindings = bx::min(30, BGFX_MAX_COMPUTE_BINDINGS);

			g_caps.supported |= m_variableRateShadingSupported
				? BGFX_CAPS_VARIABLE_RATE_SHADING
				: 0
				;

			bool hasPixelFormatDepth32Float_Stencil8;
			CHECK_FEATURE_AVAILABLE(
				  hasPixelFormatDepth32Float_Stencil8
				, iOS 9.0
				, macOS 10.11
				, macCatalyst 13.1
				, tvOS 9.0
				, VISION_OS_MINIMUM *
				);
			CHECK_FEATURE_AVAILABLE(
				  m_hasStoreActionStoreAndMultisampleResolve
				, iOS 10.0
				, macOS 10.12
				, macCatalyst 13.1
				, tvOS 10.0
				, VISION_OS_MINIMUM *
				);

			// R8Unorm_sRGB / RG8Unorm_sRGB are unsupported on Mac (non-Apple) GPUs and in Simulator.
			if (!m_device->supportsFamily(MTL::GPUFamilyApple1)
			||  BX_ENABLED(TARGET_OS_SIMULATOR) )
			{
				s_textureFormat[TextureFormat::R8 ].fmtSrgb = MTL::PixelFormatInvalid;
				s_textureFormat[TextureFormat::RG8].fmtSrgb = MTL::PixelFormatInvalid;
			}

			bool hasPacked16Formats;
			CHECK_FEATURE_AVAILABLE(
				  hasPacked16Formats
				, iOS 8.0
				, macOS 11.0
				, macCatalyst 14.0
				, tvOS 9.0
				, VISION_OS_MINIMUM *
				);

			if (g_caps.vendorId == BGFX_PCI_ID_AMD
			||  BX_ENABLED(TARGET_OS_SIMULATOR) )
			{
				hasPacked16Formats = false;
			}

			if (!hasPacked16Formats)
			{
				s_textureFormat[bgfx::TextureFormat::R5G6B5].fmt = MTL::PixelFormatInvalid;
				s_textureFormat[bgfx::TextureFormat::B5G6R5].fmt = MTL::PixelFormatInvalid;
				s_textureFormat[bgfx::TextureFormat::BGRA4 ].fmt = MTL::PixelFormatInvalid;
				s_textureFormat[bgfx::TextureFormat::RGBA4 ].fmt = MTL::PixelFormatInvalid;
			}

			const MTL::ReadWriteTextureTier rwTier = m_device->readWriteTextureSupport();
			g_caps.supported |= rwTier != MTL::ReadWriteTextureTierNone
				? BGFX_CAPS_IMAGE_RW
				: 0
				;

			bool hasD16Format;
			CHECK_FEATURE_AVAILABLE(
				  hasD16Format
				, iOS 13.0
				, macOS 10.12
				, macCatalyst 13.1
				, tvOS 13.0
				, VISION_OS_MINIMUM *
				);

			if (!hasD16Format)
			{
				s_textureFormat[TextureFormat::D16].fmt = MTL::PixelFormatDepth32Float;
			}

			s_textureFormat[TextureFormat::D24S8].fmt = BX_ENABLED(BX_PLATFORM_OSX) && m_device->isDepth24Stencil8PixelFormatSupported()
				? MTL::PixelFormatDepth24Unorm_Stencil8
				: MTL::PixelFormatDepth32Float_Stencil8
				;

			TextureFormatCaps textureFormatCaps(m_device, hasPacked16Formats, hasPixelFormatDepth32Float_Stencil8);

			uint32_t msaaCaps = 0;

			for (uint32_t ii = 1; ii < BX_COUNTOF(s_msaa); ++ii)
			{
				msaaCaps |= m_device->supportsTextureSampleCount(1<<ii)
					? BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2 << (ii - 1)
					: 0
					;
			}

			for (uint32_t ii = 0; ii < TextureFormat::Count; ++ii)
			{
				uint32_t formatCaps = textureFormatCaps.getCaps(TextureFormat::Enum(ii) );

				if (0 != (formatCaps & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA) )
				{
					formatCaps &= ~BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA;
					formatCaps |= msaaCaps;
				}

				g_caps.formats[ii] = formatCaps;
			}

			for (uint32_t ii = 0; ii < TextureFormat::Count; ++ii)
			{
				if (BGFX_CAPS_FORMAT_TEXTURE_NONE == g_caps.formats[ii])
				{
					s_textureFormat[ii].fmt     = MTL::PixelFormatInvalid;
					s_textureFormat[ii].fmtSrgb = MTL::PixelFormatInvalid;
				}
			}

			if (_init.videoDecode)
			{
				initVideoDecoder();
			}

			for (uint32_t ii = 1, last = 0; ii < BX_COUNTOF(s_msaa); ++ii)
			{
				const int32_t sampleCount = 1<<ii;
				if (m_device->supportsTextureSampleCount(sampleCount) )
				{
					s_msaa[ii] = sampleCount;
					last = ii;
				}
				else
				{
					s_msaa[ii] = s_msaa[last];
				}
			}

			m_renderPipelineDescriptor   = newRenderPipelineDescriptor();
			m_depthStencilDescriptor     = newDepthStencilDescriptor();
			m_frontFaceStencilDescriptor = newStencilDescriptor();
			m_backFaceStencilDescriptor  = newStencilDescriptor();
			m_vertexDescriptor           = newVertexDescriptor();
			m_samplerDescriptor          = newSamplerDescriptor();

			if (NULL == _init.swapChain.nwh)
			{
				BX_TRACE("Headless.");
			}
			else
			{
				m_mainFrameBuffer.create(0, m_mainSwapChain);
				m_textVideoMem.resize(false, m_mainSwapChain.width, m_mainSwapChain.height);
				m_textVideoMem.clear();

				m_numWindows = 1;
				m_windows[0] = BGFX_INVALID_HANDLE;

				if (NULL == m_mainFrameBuffer.m_swapChain->m_metalLayer)
				{
					MTL_RELEASE_I(m_device);
					return false;
				}
			}

			m_cmd.init(m_device, _init.swapChain.maxFrameLatency);
			BGFX_FATAL(NULL != m_cmd.m_commandQueue, Fatal::UnableToInitialize, "Unable to create Metal device.");

			m_uniformScratchBuffer.createUniform(2<<20, BGFX_CONFIG_MAX_FRAME_LATENCY);

			m_occlusionQuery.preReset();
			m_gpuTimer.init();

			g_internalData.context = m_device;
			g_internalData.queue   = m_cmd.m_commandQueue;

			return true;
		}


		void shutdown()
		{
			{
				NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

				endEncoding();
				m_gpuTimer.shutdown();
				m_cmd.kick(false, true);

				pool->release();
			}

			{
				NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

				m_pipelineStateCache.invalidate();
				m_pipelineProgram.clear();
				m_lastPso = NULL;

				m_depthStencilStateCache.invalidate();
				m_samplerStateCache.invalidate();

				m_shaders.each([](ShaderMtl& _shader) { _shader.destroy(); });

				m_textures.each([](TextureMtl& _texture) { _texture.destroy(); });

				m_indexBuffers.each([](IndexBufferMtl& _ib) { _ib.destroy(); });

				m_vertexBuffers.each([](VertexBufferMtl& _vb) { _vb.destroy(); });

				m_screenshotBlitProgramVsh.destroy();
				m_screenshotBlitProgramFsh.destroy();
				m_screenshotBlitProgram.destroy();
				MTL_RELEASE(m_screenshotBlitRenderPipelineState, 0);

				captureFinish();

				MTL_RELEASE(m_depthStencilDescriptor, 0);
				MTL_RELEASE(m_frontFaceStencilDescriptor, 0);
				MTL_RELEASE(m_backFaceStencilDescriptor, 0);
				MTL_RELEASE(m_renderPipelineDescriptor, 0);
				MTL_RELEASE(m_vertexDescriptor, 0);
				MTL_RELEASE(m_samplerDescriptor, 0);

				m_occlusionQuery.postReset();
				m_mainFrameBuffer.destroy();

				m_cmd.shutdown();

				if (NULL != m_transientHeap)
				{
					m_memoryUsed[MemoryType::RenderTarget] -= int64_t(m_transientHeapSize);
					MTL_RELEASE_I(m_transientHeap);
				}

				m_uniformScratchBuffer.destroy();

				MTL_RELEASE_I(m_device);

				pool->release();
			}
		}

		RendererType::Enum getRendererType() const override
		{
			return RendererType::Metal;
		}

		const char* getRendererName() const override
		{
			return BGFX_RENDERER_METAL_NAME;
		}

		void createIndexBuffer(IndexBufferHandle _handle, const Memory* _mem, uint16_t _flags) override
		{
			m_indexBuffers.alloc(_handle.idx).create(_mem->size, _mem->data, _flags);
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
			m_vertexBuffers.alloc(_handle.idx).create(_mem->size, _mem->data, _layoutHandle, _flags);
		}

		void destroyVertexBuffer(VertexBufferHandle _handle) override
		{
			m_vertexBuffers[_handle.idx].destroy();
			m_vertexBuffers.release(_handle.idx);
		}

		void createDynamicIndexBuffer(IndexBufferHandle _handle, uint32_t _size, uint16_t _flags) override
		{
			m_indexBuffers.alloc(_handle.idx).create(_size, NULL, _flags);
		}

		void updateDynamicIndexBuffer(IndexBufferHandle _handle, uint32_t _offset, uint32_t _size, const Memory* _mem) override
		{
			m_indexBuffers[_handle.idx].update(_offset, bx::min(_size, _mem->size), _mem->data);
		}

		void destroyDynamicIndexBuffer(IndexBufferHandle _handle) override
		{
			m_indexBuffers[_handle.idx].destroy();
			m_indexBuffers.release(_handle.idx);
		}

		void createDynamicVertexBuffer(VertexBufferHandle _handle, uint32_t _size, uint16_t _flags) override
		{
			VertexLayoutHandle layoutHandle = BGFX_INVALID_HANDLE;
			m_vertexBuffers.alloc(_handle.idx).create(_size, NULL, layoutHandle, _flags);
		}

		void updateDynamicVertexBuffer(VertexBufferHandle _handle, uint32_t _offset, uint32_t _size, const Memory* _mem) override
		{
			m_vertexBuffers[_handle.idx].update(_offset, bx::min(_size, _mem->size), _mem->data);
		}

		void destroyDynamicVertexBuffer(VertexBufferHandle _handle) override
		{
			m_vertexBuffers[_handle.idx].destroy();
			m_vertexBuffers.release(_handle.idx);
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
			for (uint32_t ii = 0, num = m_pipelineProgram.getCount(); ii < num;)
			{
				const PipelineProgram& pipelineProgram = m_pipelineProgram[ii];

				if (pipelineProgram.program.idx == _handle.idx)
				{
					m_pipelineStateCache.invalidate(pipelineProgram.key);
					m_pipelineProgram.remove(ii, bx::kOrdered);
					--num;
				}
				else
				{
					++ii;
				}
			}

			m_lastPso = NULL;
			m_program[_handle.idx].destroy();
			m_program.release(_handle.idx);
		}

		void* createTexture(TextureHandle _handle, const Memory* _mem, uint64_t _flags, uint8_t _skip, uint64_t _external) override
		{
			m_textures.alloc(_handle.idx).create(_mem, _flags, _skip, _external);
			return NULL;
		}

		void updateTexture(TextureHandle _handle, uint8_t _side, uint8_t _mip, const Rect& _rect, uint16_t _z, uint16_t _depth, uint16_t _pitch, const Memory* _mem) override
		{
			m_textures[_handle.idx].update(_side, _mip, _rect, _z, _depth, _pitch, _mem);
		}

		void clearTexture(TextureHandle _handle, uint8_t _mip, uint8_t _numMips, uint16_t _layer, uint16_t _numLayers) override
		{
			m_textures[_handle.idx].clear(_mip, _numMips, _layer, _numLayers);
		}

		static MTL::PixelFormat getSwapChainPixelFormat(SwapChainMtl* _swapChain)
		{
			return NULL != _swapChain
				? _swapChain->m_metalLayer->pixelFormat()
				: MTL::PixelFormatInvalid
				;
		}

		static bool hasStencilAspect(TextureFormat::Enum _format)
		{
			return false
				|| TextureFormat::D24S8  == _format
				|| TextureFormat::D32FS8 == _format
				|| TextureFormat::D0S8   == _format
				;
		}

		static bool hasDepthAspect(TextureFormat::Enum _format)
		{
			return TextureFormat::D0S8 != _format;
		}

		static uint32_t stencilOffset(TextureFormat::Enum _format)
		{
			return TextureFormat::D24S8  == _format ? 3
				:  TextureFormat::D32FS8 == _format ? 4
				:  0
				;
		}

		static void encodeDepth(uint8_t* _texel, float _depth, TextureFormat::Enum _format)
		{
			switch (_format)
			{
			case TextureFormat::D16:
				{
					const uint16_t value = uint16_t(bx::toUnorm(_depth, 65535.0f) );
					bx::memCopy(_texel, &value, sizeof(value) );
				}
				break;

			case TextureFormat::D16F:
				{
					const uint16_t value = bx::halfFromFloat(_depth);
					bx::memCopy(_texel, &value, sizeof(value) );
				}
				break;

			case TextureFormat::D24:
			case TextureFormat::D24F:
			case TextureFormat::D24S8:
				{
					const uint32_t value = bx::toUnorm(_depth, 16777215.0f);

					_texel[0] = uint8_t(value      );
					_texel[1] = uint8_t(value >>  8);
					_texel[2] = uint8_t(value >> 16);
				}
				break;

			case TextureFormat::D32:
				{
					const double scaled = bx::clamp(double(_depth), 0.0, 1.0)*4294967295.0;
					const uint32_t value = uint32_t(uint64_t(scaled + 0.5) );
					bx::memCopy(_texel, &value, sizeof(value) );
				}
				break;

			default: // D32F, D32FS8
				bx::memCopy(_texel, &_depth, sizeof(_depth) );
				break;
			}
		}

		struct ReadDepthMtl
		{
			const uint8_t*      m_depthPlane;
			const uint8_t*      m_stencilPlane;
			uint8_t*            m_data;
			MTL::PixelFormat    m_depthFormat;
			TextureFormat::Enum m_format;
			uint32_t            m_width;
			uint32_t            m_depthBytes;
			uint32_t            m_depthPitch;
			uint32_t            m_stencilPitch;
			uint32_t            m_texelSize;
			uint32_t            m_dstPitch;
			bool                m_depth;
			bool                m_stencil;
		};

		static void readDepthRows(uint32_t _begin, uint32_t _end, void* _userData)
		{
			const ReadDepthMtl& read = *(const ReadDepthMtl*)_userData;

			for (uint32_t yy = _begin; yy < _end; ++yy)
			{
				const uint8_t* depthRow   = read.m_depthPlane   + yy*read.m_depthPitch;
				const uint8_t* stencilRow = read.m_stencilPlane + yy*read.m_stencilPitch;
				uint8_t*       dstRow     = read.m_data         + yy*read.m_dstPitch;

				for (uint32_t xx = 0; xx < read.m_width; ++xx)
				{
					uint8_t* texel = dstRow + xx*read.m_texelSize;

					if (read.m_depth)
					{
						float value;

						if (MTL::PixelFormatDepth16Unorm == read.m_depthFormat)
						{
							uint16_t unorm;
							bx::memCopy(&unorm, depthRow + xx*read.m_depthBytes, sizeof(unorm) );

							value = bx::fromUnorm(unorm, 65535.0f);
						}
						else if (MTL::PixelFormatDepth24Unorm_Stencil8 == read.m_depthFormat)
						{
							uint32_t packed;
							bx::memCopy(&packed, depthRow + xx*read.m_depthBytes, sizeof(packed) );

							value = bx::fromUnorm(packed & UINT32_C(0x00ffffff), 16777215.0f);
						}
						else
						{
							bx::memCopy(&value, depthRow + xx*read.m_depthBytes, sizeof(value) );
						}

						encodeDepth(texel, value, read.m_format);
					}

					if (read.m_stencil)
					{
						const uint32_t offset = stencilOffset(read.m_format);

						texel[offset] = stencilRow[xx];

						for (uint32_t ii = offset + 1; ii < read.m_texelSize; ++ii)
						{
							texel[ii] = 0;
						}
					}
				}
			}
		}

		void readTextureDepth(const TextureMtl& _texture, void* _data, uint16_t _layer, uint8_t _mip)
		{
			const TextureFormat::Enum format = TextureFormat::Enum(_texture.m_textureFormat);

			const uint32_t srcWidth  = bx::max(1, _texture.m_ptr->width()  >> _mip);
			const uint32_t srcHeight = bx::max(1, _texture.m_ptr->height() >> _mip);

			const MTL::PixelFormat depthFormat = _texture.m_ptr->pixelFormat();

			const bool combined = MTL::PixelFormatDepth24Unorm_Stencil8 == depthFormat
				||                MTL::PixelFormatDepth32Float_Stencil8 == depthFormat
				;

			const bool stencil = hasStencilAspect(format);
			const bool depth   = hasDepthAspect(format);

			MTL::Texture* stencilPtr = NULL != _texture.m_ptrStencil
				? _texture.m_ptrStencil
				: _texture.m_ptr
				;

			const uint32_t depthBytes = MTL::PixelFormatDepth16Unorm == depthFormat ? 2 : 4;

			const uint32_t depthPitch   = depth   ? bx::strideAlign(srcWidth*depthBytes, 4) : 0;
			const uint32_t stencilPitch = stencil ? bx::strideAlign(srcWidth, 4)            : 0;
			const uint32_t depthSize    = depthPitch*srcHeight;
			const uint32_t stencilSize  = stencilPitch*srcHeight;

			MTL::Buffer* staging = m_device->newBuffer(depthSize + stencilSize, MTL::ResourceStorageModeShared);

			MTL::BlitCommandEncoder* bce = getBlitCommandEncoder();

			const MTL::Origin origin(0, 0, 0);
			const MTL::Size   size(srcWidth, srcHeight, 1);

			if (depth)
			{
				bce->copyFromTexture(
					  _texture.m_ptr
					, _layer
					, _mip
					, origin
					, size
					, staging
					, 0
					, depthPitch
					, depthSize
					, combined ? MTL::BlitOptionDepthFromDepthStencil : MTL::BlitOptionNone
					);
			}

			if (stencil)
			{
				bce->copyFromTexture(
					  stencilPtr
					, _layer
					, _mip
					, origin
					, size
					, staging
					, depthSize
					, stencilPitch
					, stencilSize
					, combined ? MTL::BlitOptionStencilFromDepthStencil : MTL::BlitOptionNone
					);
			}

			endEncoding();

			m_cmd.kick(false, true);
			m_commandBuffer = NULL;

			const uint8_t* depthPlane   = (const uint8_t*)staging->contents();
			const uint8_t* stencilPlane = depthPlane + depthSize;

			const uint32_t texelSize = bimg::getBlockInfo(bimg::TextureFormat::Enum(format) ).blockSize;

			ReadDepthMtl read =
			{
				.m_depthPlane   = depthPlane,
				.m_stencilPlane = stencilPlane,
				.m_data         = (uint8_t*)_data,
				.m_depthFormat  = depthFormat,
				.m_format       = format,
				.m_width        = srcWidth,
				.m_depthBytes   = depthBytes,
				.m_depthPitch   = depthPitch,
				.m_stencilPitch = stencilPitch,
				.m_texelSize    = texelSize,
				.m_dstPitch     = srcWidth*texelSize,
				.m_depth        = depth,
				.m_stencil      = stencil,
			};

			parallelFor(srcHeight, 64, readDepthRows, &read);

			staging->release();
		}

		void readTexture(TextureHandle _handle, void* _data, uint16_t _layer, uint8_t _mip) override
		{
			const TextureMtl& texture = m_textures[_handle.idx];

			BX_ASSERT(_mip<texture.m_numMips,"Invalid mip: %d num mips:",_mip,texture.m_numMips);

			const TextureFormat::Enum format = TextureFormat::Enum(texture.m_textureFormat);

			if (bimg::isDepth(bimg::TextureFormat::Enum(format) ) )
			{
				readTextureDepth(texture, _data, _layer, _mip);
				return;
			}

			const bool     texture3d = TextureMtl::Texture3D == texture.m_type;
			const uint16_t slice     = texture3d ? 0 : _layer;
			const uint16_t zz        = texture3d ? _layer : 0;

			MTL::BlitCommandEncoder* bce = s_renderMtl->getBlitCommandEncoder();
#if BX_PLATFORM_OSX
			bce->synchronizeTexture(texture.m_ptr, slice, _mip);
#endif  // BX_PLATFORM_OSX
			BX_UNUSED(bce);
			endEncoding();

			m_cmd.kick(false, true);
			m_commandBuffer = NULL;

			const uint32_t srcWidth  = bx::max(1, texture.m_ptr->width()  >> _mip);
			const uint32_t srcHeight = bx::max(1, texture.m_ptr->height() >> _mip);
			const uint8_t  bpp       = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(texture.m_textureFormat) );

			const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(texture.m_textureFormat) );
			const uint32_t numBlocksX = (srcWidth + blockInfo.blockWidth - 1) / blockInfo.blockWidth;
			const uint32_t bytesPerRow = bimg::isCompressed(bimg::TextureFormat::Enum(texture.m_textureFormat) )
				? numBlocksX * blockInfo.blockSize
				: srcWidth * bpp / 8
				;
			BX_UNUSED(bpp);

			const uint32_t numBlocksY    = (srcHeight + blockInfo.blockHeight - 1) / blockInfo.blockHeight;
			const uint32_t bytesPerImage = texture3d ? bytesPerRow*numBlocksY : 0;

			MTL::Region region(0, 0, zz, srcWidth, srcHeight, 1);

			texture.m_ptr->getBytes(_data, bytesPerRow, bytesPerImage, region, _mip, slice);
		}

		BufferMtl& getBuffer(Handle _handle)
		{
			if (_handle.isIndexBuffer() )
			{
				return m_indexBuffers[_handle.idx];
			}

			return m_vertexBuffers[_handle.idx];
		}

		void readBuffer(Handle _handle, void* _data, uint32_t _offset, uint32_t _size) override
		{
			BufferMtl& buffer = getBuffer(_handle);

			MTL::BlitCommandEncoder* bce = s_renderMtl->getBlitCommandEncoder();
#if BX_PLATFORM_OSX
			if (m_hasSynchronizeResource
			&&  MTL::StorageModeManaged == buffer.m_ptr->storageMode() )
			{
				bce->synchronizeResource(buffer.m_ptr);
			}
#endif // BX_PLATFORM_OSX
			BX_UNUSED(bce);
			endEncoding();

			m_cmd.kick(false, true);
			m_commandBuffer = NULL;

			bx::memCopy(_data, (const uint8_t*)buffer.m_ptr->contents() + _offset, _size);
		}

		void resizeTexture(TextureHandle _handle, uint16_t _width, uint16_t _height, uint8_t _numMips, uint16_t _numLayers) override
		{
			TextureMtl& texture = m_textures[_handle.idx];

			uint32_t size = sizeof(uint32_t) + sizeof(TextureCreate);
			const Memory* mem = alloc(size);

			bx::StaticMemoryBlockWriter writer(mem->data, mem->size);
			bx::write(&writer, kChunkMagicTex, bx::ErrorAssert{});

			TextureCreate tc;
			tc.m_width     = _width;
			tc.m_height    = _height;
			tc.m_depth     = 0;
			tc.m_numLayers = _numLayers;
			tc.m_numMips   = _numMips;
			tc.m_format    = TextureFormat::Enum(texture.m_requestedFormat);
			tc.m_cubeMap   = false;
			tc.m_mem       = NULL;
			bx::write(&writer, tc, bx::ErrorAssert{});

			texture.destroy();
			texture.create(mem, texture.m_flags, 0, 0);

			release(mem);
		}

		uintptr_t getInternal(TextureHandle _handle) override
		{
			return uintptr_t(m_textures[_handle.idx].m_ptr);
		}

		void destroyTexture(TextureHandle _handle) override
		{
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

			uint16_t denseIdx   = m_numWindows++;
			m_windows[denseIdx] = _handle;

			FrameBufferMtl& fb = m_frameBuffers.alloc(_handle.idx);
			fb.create(denseIdx, _desc);
		}

		void resizeFrameBuffer(FrameBufferHandle _handle, const SwapChain& _desc) override
		{
			FrameBufferMtl& fb = m_frameBuffers[_handle.idx];

			fb.m_width  = _desc.width;
			fb.m_height = _desc.height;
			fb.resizeSwapChain(_desc);
		}

		void destroyFrameBuffer(FrameBufferHandle _handle) override
		{
			if (m_fbh.idx == _handle.idx)
			{
				m_fbh = BGFX_INVALID_HANDLE;
			}

			uint16_t denseIdx = m_frameBuffers[_handle.idx].destroy();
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

		FrameBufferMtl& getFrameBuffer(FrameBufferHandle _fbh)
		{
			return isValid(_fbh)
				? m_frameBuffers[_fbh.idx]
				: m_mainFrameBuffer
				;
		}

		const FrameBufferMtl& getFrameBuffer(FrameBufferHandle _fbh) const
		{
			return isValid(_fbh)
				? m_frameBuffers[_fbh.idx]
				: m_mainFrameBuffer
				;
		}

		void requestScreenShot(FrameBufferHandle _handle, const char* _filePath) override
		{
			SwapChainMtl* swapChain = getFrameBuffer(_handle).m_swapChain;

			if (NULL == swapChain
			||  NULL == swapChain->m_screenshotTarget)
			{
				return;
			}

			m_blitCommandEncoder = getBlitCommandEncoder();
#if BX_PLATFORM_OSX
			m_blitCommandEncoder->synchronizeResource(swapChain->m_screenshotTarget);
#endif  // BX_PLATFORM_OSX
			endBlitEncoding();

			m_cmd.kick(false, true);
			m_commandBuffer = 0;

			const uint32_t width  = swapChain->m_screenshotTarget->width();
			const uint32_t height = swapChain->m_screenshotTarget->height();
			const TextureFormat::Enum format = swapChain->m_colorFormat;
			const uint8_t  bpp    = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(format) );
			const uint32_t pitch  = width * bpp / 8;
			const uint32_t size   = height*pitch;
			uint8_t* data   = (uint8_t*)bx::allocPtr(g_allocatorBlk, size);

			MTL::Region region(0, 0, 0, width, height, 1);

			swapChain->m_screenshotTarget->getBytes(data, pitch, 0, region, 0, 0);

			g_callback->screenShot(
				  _filePath
				, width
				, height
				, pitch
				, format
				, data
				, size
				, false
				);

			bx::freePtr(data);
		}

		void invalidateOcclusionQuery(OcclusionQueryHandle _handle) override
		{
			m_occlusionQuery.invalidate(_handle);
		}

		void setMarker(const char* _marker, uint16_t _len) override
		{
			BX_UNUSED(_len);

			if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
			{
				m_renderCommandEncoder->insertDebugSignpost(nsstr(_marker) );
			}
		}

		virtual void setName(Handle _handle, const char* _name, uint16_t _len) override
		{
			BX_UNUSED(_len);

			switch (_handle.type)
			{
			case Handle::IndexBuffer:
				m_indexBuffers[_handle.idx].m_ptr->setLabel(nsstr(_name) );
				break;

			case Handle::Shader:
				m_shaders[_handle.idx].setLabel(_name);
				break;

			case Handle::Texture:
				if (NULL != m_textures[_handle.idx].m_transient)
				{
					bx::strCopy(m_textures[_handle.idx].m_transient->name, TransientTextureMtl::kMaxName, bx::StringView(_name, _len) );
				}

				if (NULL != m_textures[_handle.idx].m_ptr)
				{
					m_textures[_handle.idx].m_ptr->setLabel(nsstr(_name) );
				}
				break;

			case Handle::VertexBuffer:
				m_vertexBuffers[_handle.idx].m_ptr->setLabel(nsstr(_name) );
				break;

			default:
				BX_ASSERT(false, "Invalid handle type?! %d", _handle.type);
				break;
			}
		}

		void submitBlit(BlitState& _bs, uint16_t _view);

		void submitUniformCache(UniformCacheState& _ucs, uint16_t _view);

		void submit(Frame* _render, const ClearQuad& _clearQuad, const MipGen& _mipGen, TextVideoMemBlitter& _textVideoMemBlitter) override;

		void dbgTextRenderBegin(TextVideoMemBlitter& /*_blitter*/, FrameBufferHandle _handle) override
		{
			m_dbgTextFbh = _handle;
		}

		void dbgTextRender(TextVideoMemBlitter& _blitter, uint32_t _numIndices) override
		{
			const uint32_t numVertices = _numIndices*4/6;
			if (0 < numVertices)
			{
				m_indexBuffers[_blitter.m_ib->handle.idx].update(
					  0
					, bx::strideAlign(_numIndices*2, 4)
					, _blitter.m_ib->data
					, true
					);
				m_vertexBuffers[_blitter.m_vb->handle.idx].update(
					  0
					, numVertices*_blitter.m_layout.m_stride
					, _blitter.m_vb->data
					, true
					);

				endEncoding();

				const FrameBufferHandle fbh = m_dbgTextFbh;
				const FrameBufferMtl& frameBuffer = getFrameBuffer(fbh);

				const uint32_t width  = frameBuffer.m_width;
				const uint32_t height = frameBuffer.m_height;

				MTL::RenderPassDescriptor* renderPassDescriptor = newRenderPassDescriptor();

				setFrameBuffer(renderPassDescriptor, fbh);

				renderPassDescriptor->colorAttachments()->object(0)->setLoadAction(MTL::LoadActionLoad);
				renderPassDescriptor->colorAttachments()->object(0)->setStoreAction(
					NULL != renderPassDescriptor->colorAttachments()->object(0)->resolveTexture()
					? MTL::StoreActionMultisampleResolve
					: MTL::StoreActionStore
					);

				MTL::RenderCommandEncoder* rce = m_commandBuffer->renderCommandEncoder(renderPassDescriptor);
				setRenderCommandEncoder(rce);
				m_renderCommandEncoderFbh = fbh;
				m_renderTargetWidth  = 0;
				m_renderTargetHeight = 0;
				MTL_RELEASE(renderPassDescriptor, 0);

				{
					MTL::Viewport viewport = { 0.0f, 0.0f, (float)width, (float)height, 0.0f, 1.0f };
					rce->setViewport(viewport);

					MTL::ScissorRect rc = { 0, 0, width, height };
					rce->setScissorRect(rc);
				}

				rce->setCullMode( (MTL::CullMode)MTL::CullModeNone);

				uint64_t state = 0
					| BGFX_STATE_WRITE_RGB
					| BGFX_STATE_WRITE_A
					| BGFX_STATE_DEPTH_TEST_ALWAYS
					;

				setDepthStencilState(state);

				PipelineStateMtl* pso = getPipelineState(
					  state
					, 0
					, fbh
					, _blitter.m_vb->layoutHandle
					, _blitter.m_program
					, 0
					);
				setRenderPipelineState(pso->m_rps);

				const uint32_t vertexUniformBufferSize   = pso->m_vshConstantBufferSize;
				const uint32_t fragmentUniformBufferSize = pso->m_fshConstantBufferSize;

				float proj[16];
				bx::mtxOrtho(proj, 0.0f, (float)width, (float)height, 0.0f, 0.0f, 1000.0f, 0.0f, false);

				PredefinedUniform& predefined = pso->m_predefined[0];
				uint8_t flags = predefined.m_type;
				setShaderUniform(flags, predefined.m_loc, proj, 4);

				ChunkedScratchBufferOffset sbo;
				m_uniformScratchBuffer.write(sbo, m_vsScratch, vertexUniformBufferSize, m_fsScratch, fragmentUniformBufferSize);

				if (vertexUniformBufferSize)
				{
					setVertexUniformBuffer(sbo.buffer, sbo.offsets[0]);
				}

				if (0 != fragmentUniformBufferSize)
				{
					setFragmentUniformBuffer(sbo.buffer, sbo.offsets[1]);
				}

				m_textures[_blitter.m_texture.idx].commit(0, false, true);

				VertexBufferMtl& vb = m_vertexBuffers[_blitter.m_vb->handle.idx];
				m_renderCommandEncoder->setVertexBuffer(vb.m_ptr, 0, 1);

				m_renderCommandEncoder->drawIndexedPrimitives(
					  MTL::PrimitiveTypeTriangle
					, _numIndices
					, (MTL::IndexType)MTL::IndexTypeUInt16
					, m_indexBuffers[_blitter.m_ib->handle.idx].m_ptr
					, 0
					, 1
					);
			}
		}

		void dbgTextRenderEnd(TextVideoMemBlitter& /*_blitter*/) override
		{
		}

		bool isDeviceRemoved() override
		{
			return false;
		}

		void flip() override
		{
			bool needPresent = false;
			for (uint32_t ii = 0, num = m_numWindows; ii < num; ++ii)
			{
				FrameBufferMtl& frameBuffer = getFrameBuffer(m_windows[ii]);
				if (NULL != frameBuffer.m_swapChain
				&&  frameBuffer.m_swapChain->m_drawableTexture)
				{
					needPresent = true;
					break;
				}
			}

			if (!needPresent)
			{
				return;
			}

			MTL::CommandBuffer* presentCommandBuffer = m_cmd.alloc();

			for (uint32_t ii = 0, num = m_numWindows; ii < num; ++ii)
			{
				FrameBufferMtl& frameBuffer = getFrameBuffer(m_windows[ii]);

				if (NULL != frameBuffer.m_swapChain
				&&  frameBuffer.m_swapChain->m_drawableTexture)
				{
					MTL_RELEASE_DEFERRED(frameBuffer.m_swapChain->m_drawableTexture);

					if (NULL != frameBuffer.m_swapChain->m_drawable)
					{
						presentCommandBuffer->presentDrawable( (MTL::Drawable*)frameBuffer.m_swapChain->m_drawable);
						MTL_RELEASE_DEFERRED(frameBuffer.m_swapChain->m_drawable);
					}
				}
			}

			m_cmd.kick(false, false);
		}

		void updateResolution(const SwapChain& _swapChain, uint32_t _reset)
		{
			SwapChainMtl* swapChain = m_mainFrameBuffer.m_swapChain;

			const uint32_t maxAnisotropy = !!(_reset & BGFX_RESET_MAXANISOTROPY)
				? 16
				: 1
				;

			if (m_maxAnisotropy != maxAnisotropy)
			{
				m_maxAnisotropy = maxAnisotropy;
				m_samplerStateCache.invalidate();
			}

			uint32_t maskFlags = ~(0
				| BGFX_RESET_MAXANISOTROPY
				| BGFX_RESET_SUSPEND
				);

#if BX_PLATFORM_OSX
#	if __MAC_OS_X_VERSION_MAX_ALLOWED >= 101300
			if (m_hasVSync
			&& !!((_reset ^ m_reset) & BGFX_RESET_VSYNC) )
			{
				m_reset = 0
					| (m_reset & ~BGFX_RESET_VSYNC)
					| ( _reset &  BGFX_RESET_VSYNC)
					;

				const bool displaySync = !!(m_reset & BGFX_RESET_VSYNC);

				for (uint32_t ii = 0, num = m_numWindows; ii < num; ++ii)
				{
					FrameBufferMtl& fb = getFrameBuffer(m_windows[ii]);

					if (NULL != fb.m_swapChain
					&&  NULL != fb.m_swapChain->m_metalLayer)
					{
						fb.m_swapChain->m_metalLayer->setDisplaySyncEnabled(displaySync);
					}
				}

				maskFlags &= ~BGFX_RESET_VSYNC;
			}
#	endif // __MAC_OS_X_VERSION_MAX_ALLOWED >= 101300
#endif // BX_PLATFORM_OSX

			if (false
			||  m_mainSwapChain    != _swapChain
			|| (m_reset&maskFlags) != (_reset&maskFlags)
			   )
			{
				m_mainSwapChain = _swapChain;
				m_reset         = _reset;

				if (NULL != swapChain)
				{
					if (m_reset & BGFX_RESET_INTERNAL_FORCE
					&&  swapChain->m_nwh != m_mainSwapChain.nwh)
					{
						swapChain->init(m_mainSwapChain.nwh);
					}

					m_mainFrameBuffer.resizeSwapChain(_swapChain);
				}

				m_reset &= ~BGFX_RESET_INTERNAL_FORCE;

				m_frameBuffers.each([](FrameBufferMtl& _frameBuffer) { _frameBuffer.postReset(); });

				updateCapture();

				m_textVideoMem.resize(false, _swapChain.width, _swapChain.height);
				m_textVideoMem.clear();
			}
		}

		MTL::RenderPipelineState* getScreenshotBlitRenderPipelineState(MTL::PixelFormat _pixelFormat)
		{
			if (NULL == m_screenshotBlitProgram.m_vsh)
			{
				const char* vshSource =
					"using namespace metal;\n"
					"struct xlatMtlShaderOutput { float4 gl_Position [[position]]; float2 v_texcoord0; }; \n"
					"vertex xlatMtlShaderOutput xlatMtlMain (uint v_id [[ vertex_id ]]) \n"
					"{\n"
					"   xlatMtlShaderOutput _mtl_o;\n"
					"   if (v_id==0) { _mtl_o.gl_Position = float4(-1.0,-1.0,0.0,1.0); _mtl_o.v_texcoord0 = float2(0.0,1.0); } \n"
					"   else if (v_id==1) { _mtl_o.gl_Position = float4(3.0,-1.0,0.0,1.0); _mtl_o.v_texcoord0 = float2(2.0,1.0); } \n"
					"   else { _mtl_o.gl_Position = float4(-1.0,3.0,0.0,1.0); _mtl_o.v_texcoord0 = float2(0.0,-1.0); }\n"
					"   return _mtl_o;\n"
					"}\n"
					;

				 const char* fshSource =
					"using namespace metal;\n"
					"struct xlatMtlShaderInput { float2 v_texcoord0; };\n"
					"fragment half4 xlatMtlMain (xlatMtlShaderInput _mtl_i[[stage_in]], texture2d<float> s_texColor [[texture(0)]], sampler _mtlsmp_s_texColor [[sampler(0)]] )\n"
					"{\n"
					"   return half4(s_texColor.sample(_mtlsmp_s_texColor, _mtl_i.v_texcoord0) );\n"
					"}\n"
					;

				MTL::Library* lib = newLibraryWithSource(m_device, vshSource);
				if (NULL != lib)
				{
					m_screenshotBlitProgramVsh.m_function = lib->newFunction(nsstr(SHADER_FUNCTION_NAME) );
					MTL_RELEASE_W(lib, 0);
				}

				lib = newLibraryWithSource(m_device, fshSource);
				if (NULL != lib)
				{
					m_screenshotBlitProgramFsh.m_function = lib->newFunction(nsstr(SHADER_FUNCTION_NAME) );
					MTL_RELEASE_W(lib, 0);
				}

				m_screenshotBlitProgram.create(&m_screenshotBlitProgramVsh, &m_screenshotBlitProgramFsh);
			}

			if (NULL == m_screenshotBlitRenderPipelineState
			||  m_screenshotBlitPixelFormat != _pixelFormat)
			{
				MTL_RELEASE_DEFERRED(m_screenshotBlitRenderPipelineState);
				reset(m_renderPipelineDescriptor);

				m_renderPipelineDescriptor->colorAttachments()->object(0)->setPixelFormat(_pixelFormat);
				m_renderPipelineDescriptor->setVertexFunction(m_screenshotBlitProgram.m_vsh->m_function);
				m_renderPipelineDescriptor->setFragmentFunction(m_screenshotBlitProgram.m_fsh->m_function);
				m_screenshotBlitRenderPipelineState = newRenderPipelineStateWithDescriptor(m_device, m_renderPipelineDescriptor);
				m_screenshotBlitPixelFormat = _pixelFormat;
			}

			return m_screenshotBlitRenderPipelineState;
		}

		void invalidateCompute()
		{
			if (m_computeCommandEncoder)
			{
				m_computeCommandEncoder->endEncoding();
				m_computeCommandEncoder = NULL;
			}
		}

		void updateCapture()
		{
			if (m_reset&BGFX_RESET_CAPTURE)
			{
				m_captureSize = m_mainSwapChain.width*m_mainSwapChain.height*4;
				m_capture = bx::reallocPtr(g_allocatorBlk, m_capture, m_captureSize);
				g_callback->captureBegin(m_mainSwapChain.width, m_mainSwapChain.height, m_mainSwapChain.width*4, TextureFormat::BGRA8, false);
			}
			else
			{
				captureFinish();
			}
		}

		void capture()
		{
			if (NULL != m_capture)
			{
				SwapChainMtl* swapChain = m_mainFrameBuffer.m_swapChain;

				if (NULL == swapChain
				||  NULL == swapChain->m_screenshotTarget)
				{
					return;
				}

				setStoreActions();
				m_renderCommandEncoder->endEncoding();

				m_cmd.kick(false, true);
				m_commandBuffer = 0;

				MTL::Region region(0, 0, 0, m_mainSwapChain.width, m_mainSwapChain.height, 1);

				const uint8_t  bpp   = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(m_mainSwapChain.formatColor) );
				const uint32_t pitch = m_mainSwapChain.width * bpp / 8;

				swapChain->m_screenshotTarget->getBytes(m_capture, pitch, 0, region, 0, 0);

				m_commandBuffer = m_cmd.alloc();

				g_callback->captureFrame(m_capture, m_captureSize);

				MTL::RenderPassDescriptor* renderPassDescriptor = newRenderPassDescriptor();
				setFrameBuffer(renderPassDescriptor, m_renderCommandEncoderFbh);
				setRenderTargetArea(renderPassDescriptor);

				for (uint32_t ii = 0; ii < g_caps.limits.maxFBAttachments; ++ii)
				{
					MTL::RenderPassColorAttachmentDescriptor* desc = renderPassDescriptor->colorAttachments()->object(ii);

					if (NULL != desc->texture() )
					{
						desc->setLoadAction(MTL::LoadActionLoad);
						desc->setStoreAction(desc->resolveTexture() == NULL
							? MTL::StoreActionStore
							: MTL::StoreActionMultisampleResolve)
							;
					}
				}

				MTL::RenderPassDepthAttachmentDescriptor* depthAttachment = renderPassDescriptor->depthAttachment();

				if (NULL != depthAttachment->texture() )
				{
					depthAttachment->setLoadAction(MTL::LoadActionLoad);
					depthAttachment->setStoreAction(depthAttachment->resolveTexture() == NULL
						? MTL::StoreActionStore
						: MTL::StoreActionMultisampleResolve)
						;
				}

				MTL::RenderPassStencilAttachmentDescriptor* stencilAttachment = renderPassDescriptor->stencilAttachment();

				if (NULL != stencilAttachment->texture() )
				{
					stencilAttachment->setLoadAction(MTL::LoadActionLoad);
					stencilAttachment->setStoreAction(stencilAttachment->resolveTexture() == NULL
						? MTL::StoreActionStore
						: MTL::StoreActionMultisampleResolve)
						;
				}

				setRenderCommandEncoder(m_commandBuffer->renderCommandEncoder(renderPassDescriptor) );
				MTL_RELEASE(renderPassDescriptor, 0);
			}
		}

		void captureFinish()
		{
			if (NULL != m_capture)
			{
				g_callback->captureEnd();
				bx::freePtr(m_capture);
				m_capture     = NULL;
				m_captureSize = 0;
			}
		}


		void setShaderUniform(uint8_t _flags, uint32_t _loc, const void* _val, uint32_t _numRegs)
		{
			uint8_t* dst = 0 != (_flags&kUniformFragmentBit)
				? m_fsScratch
				: m_vsScratch
				;
			bx::memCopy(&dst[_loc], _val, _numRegs*16);
		}

		void setShaderUniform4f(uint8_t _flags, uint32_t _loc, const void* _val, uint32_t _numRegs)
		{
			setShaderUniform(_flags, _loc, _val, _numRegs);
		}

		void setShaderUniform4x4f(uint8_t _flags, uint32_t _loc, const void* _val, uint32_t _numRegs)
		{
			setShaderUniform(_flags, _loc, _val, _numRegs);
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
				case UniformType::Sampler | kUniformFragmentBit:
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

		uint8_t getIntegerColorAttachmentMask(FrameBufferHandle _fbh) const
		{
			if (!isValid(_fbh)
			||  NULL != m_frameBuffers[_fbh.idx].m_swapChain)
			{
				return 0;
			}

			const FrameBufferMtl& fb = m_frameBuffers[_fbh.idx];
			uint8_t mask = 0;

			for (uint32_t ii = 0; ii < fb.m_num; ++ii)
			{
				if (isIntegerFormat(TextureFormat::Enum(m_textures[fb.m_colorHandle[ii].idx].m_textureFormat) ) )
				{
					mask |= uint8_t(1<<ii);
				}
			}

			return mask;
		}

		bool hasIntegerColorAttachment(FrameBufferHandle _fbh) const
		{
			return 0 != getIntegerColorAttachmentMask(_fbh);
		}

		bool clearIntegerColor(FrameBufferHandle _fbh, const Rect& _rect, const Clear& _clear, const float _palette[][4])
		{
			if (!isValid(_fbh)
			||  0 == (_clear.m_flags & BGFX_CLEAR_COLOR) )
			{
				return false;
			}

			const FrameBufferMtl& fb = m_frameBuffers[_fbh.idx];

			bool integer = false;

			for (uint32_t ii = 0; ii < fb.m_num; ++ii)
			{
				const TextureMtl& texture = m_textures[fb.m_colorHandle[ii].idx];
				integer |= NULL == texture.m_ptrMsaa
					&& isIntegerFormat(TextureFormat::Enum(texture.m_textureFormat) )
					;
			}

			if (!integer)
			{
				return false;
			}

			const uint8_t skipMask = _clear.getColorSkipMask(fb.m_num);

			for (uint32_t ii = 0; ii < fb.m_num; ++ii)
			{
				if (0 != (skipMask & (1<<ii) ) )
				{
					continue;
				}

				const TextureMtl& texture = m_textures[fb.m_colorHandle[ii].idx];
				const TextureFormat::Enum format = TextureFormat::Enum(texture.m_textureFormat);

				if (NULL != texture.m_ptrMsaa
				||  !isIntegerFormat(format) )
				{
					continue;
				}

				float rgba[4];
				getClearColor(rgba, _clear, _palette, ii, true);

				uint8_t texel[16];
				const uint32_t texelSize = packIntegerTexel(texel, format, rgba);
				const uint32_t pitch     = _rect.m_width*texelSize;
				const uint32_t size      = pitch*_rect.m_height;

				MTL::Buffer* buffer = m_device->newBuffer(size, MTL::ResourceStorageModeShared);
				memoryTrack(buffer, MemoryType::Staging);
				uint8_t* data = (uint8_t*)buffer->contents();

				for (uint32_t xx = 0; xx < _rect.m_width; ++xx)
				{
					bx::memCopy(data + xx*texelSize, texel, texelSize);
				}

				for (uint32_t yy = 1; yy < _rect.m_height; ++yy)
				{
					bx::memCopy(data + yy*pitch, data, pitch);
				}

				MTL::BlitCommandEncoder* bce = getBlitCommandEncoder();
				bce->copyFromBuffer(
					  buffer
					, 0
					, pitch
					, size
					, MTL::Size::Make(_rect.m_width, _rect.m_height, 1)
					, texture.m_ptr
					, 0
					, 0
					, MTL::Origin::Make(_rect.m_x, _rect.m_y, 0)
					);

				MTL_RELEASE_DEFERRED_MEMORY(buffer, MemoryType::Staging);
			}

			endBlitEncoding();

			return true;
		}

		void clearQuad(const ClearQuad& _clearQuad, const Rect& /*_rect*/, const Clear& _clear, const float _palette[][4], uint8_t _mrtFormatMask = UINT8_MAX)
		{
			const uint64_t state = 0
				| (_clear.m_flags & BGFX_CLEAR_COLOR ? BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A         : 0)
				| (_clear.m_flags & BGFX_CLEAR_DEPTH ? BGFX_STATE_DEPTH_TEST_ALWAYS|BGFX_STATE_WRITE_Z : 0)
				;

			const uint64_t stencil = _clear.m_flags & BGFX_CLEAR_STENCIL
				? packStencil(0
					| BGFX_STENCIL_TEST_ALWAYS
					| BGFX_STENCIL_FUNC_REF(_clear.m_stencil)
					| BGFX_STENCIL_FUNC_RMASK(0xff)
					| BGFX_STENCIL_OP_FAIL_S_REPLACE
					| BGFX_STENCIL_OP_FAIL_Z_REPLACE
					| BGFX_STENCIL_OP_PASS_Z_REPLACE
					, BGFX_STENCIL_NONE)
				: 0
				;

			setDepthStencilState(state, stencil);

			uint32_t numMrt = 1;
			FrameBufferHandle fbh = m_fbh;
			if (isValid(fbh)
			&&  NULL == m_frameBuffers[fbh.idx].m_swapChain)
			{
				const FrameBufferMtl& fb = m_frameBuffers[fbh.idx];
				numMrt = bx::max(1, fb.m_num);
			}

			const VertexLayout* layout  = &m_vertexLayouts[_clearQuad.m_layout.idx];
			const PipelineStateMtl* pso = getPipelineState(
				  state
				, 0
				, fbh
				, 1
				, &layout
				, _clearQuad.m_program[numMrt-1]
				, 0
				, UINT32_MAX
				, uint8_t(~_clear.getColorSkipMask(numMrt) )
				, _mrtFormatMask
				);
			setRenderPipelineState(pso->m_rps);

			const uint32_t vertexUniformBufferSize   = pso->m_vshConstantBufferSize;
			const uint32_t fragmentUniformBufferSize = pso->m_fshConstantBufferSize;

			const float mrtClearDepth[4] = { _clear.m_depth };
			float mrtClearColor[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS][4];

			if (BGFX_CLEAR_COLOR_USE_PALETTE & _clear.m_flags)
			{
				for (uint32_t ii = 0; ii < numMrt; ++ii)
				{
					uint8_t index = (uint8_t)bx::min(BGFX_CONFIG_MAX_COLOR_PALETTE-1, _clear.m_index[ii]);
					bx::memCopy(mrtClearColor[ii], _palette[index], 16);
				}
			}
			else
			{
				float rgba[4] =
				{
					_clear.m_index[0]*1.0f/255.0f,
					_clear.m_index[1]*1.0f/255.0f,
					_clear.m_index[2]*1.0f/255.0f,
					_clear.m_index[3]*1.0f/255.0f,
				};

				for (uint32_t ii = 0; ii < numMrt; ++ii)
				{
					bx::memCopy(mrtClearColor[ii], rgba, 16);
				}
			}

			bx::memCopy(
				  m_vsScratch
				, mrtClearDepth
				, bx::min<uint32_t>(vertexUniformBufferSize, sizeof(mrtClearDepth) )
				);

			bx::memCopy(
				  m_fsScratch
				, mrtClearColor
				, bx::min<uint32_t>(fragmentUniformBufferSize, sizeof(mrtClearColor) )
				);

			ChunkedScratchBufferOffset sbo;
			m_uniformScratchBuffer.write(sbo, m_vsScratch, vertexUniformBufferSize, m_fsScratch, fragmentUniformBufferSize);

			if (0 != vertexUniformBufferSize)
			{
				setVertexUniformBuffer(sbo.buffer, sbo.offsets[0]);
			}

			if (fragmentUniformBufferSize)
			{
				setFragmentUniformBuffer(sbo.buffer, sbo.offsets[1]);
			}

			const VertexBufferMtl& vb = m_vertexBuffers[_clearQuad.m_vb.idx];

			m_renderCommandEncoder->setCullMode( (MTL::CullMode)MTL::CullModeNone);
			m_renderCommandEncoder->setVertexBuffer(vb.m_ptr, 0, 1);
			m_renderCommandEncoder->drawPrimitives(MTL::PrimitiveTypeTriangleStrip, 0, 4, 1);
		}

		void setAttachment(MTL::RenderPassAttachmentDescriptor* _attachmentDescriptor, const Attachment& _at, uint8_t _textureType, bool _resolve)
		{
			_attachmentDescriptor->setLevel(_at.mip);

			if (TextureMtl::Texture3D == _textureType)
			{
				_attachmentDescriptor->setDepthPlane(_at.layer);
			}
			else
			{
				_attachmentDescriptor->setSlice(_at.layer);
			}

			if (_resolve)
			{
				_attachmentDescriptor->setResolveLevel(_at.mip);

				if (TextureMtl::Texture3D == _textureType)
				{
					_attachmentDescriptor->setResolveDepthPlane(_at.layer);
				}
				else
				{
					_attachmentDescriptor->setResolveSlice(_at.layer);
				}
			}
		}

		void resolveFrameBuffer()
		{
			if (isValid(m_fbh) )
			{
				m_frameBuffers[m_fbh.idx].resolve();
				m_fbh = BGFX_INVALID_HANDLE;
			}
		}

		void setRenderTargetArea(MTL::RenderPassDescriptor* _renderPassDescriptor)
		{
			if (0 != m_renderTargetWidth)
			{
				_renderPassDescriptor->setRenderTargetWidth(m_renderTargetWidth);
				_renderPassDescriptor->setRenderTargetHeight(m_renderTargetHeight);
			}
		}

		void setFrameBuffer(MTL::RenderPassDescriptor* _renderPassDescriptor, FrameBufferHandle _fbh, bool _msaa = true)
		{
			// resolve framebuffer
			if (isValid(m_fbh) && m_fbh.idx != _fbh.idx)
			{
				resolveFrameBuffer();
			}

			if (!isValid(_fbh)
			||  m_frameBuffers[_fbh.idx].m_swapChain)
			{
				SwapChainMtl* swapChain = getFrameBuffer(_fbh).m_swapChain;

				if (NULL != swapChain)
				{
					if (NULL != swapChain->m_backBufferColorMsaa)
					{
						_renderPassDescriptor->colorAttachments()->object(0)->setTexture(swapChain->m_backBufferColorMsaa);
						_renderPassDescriptor->colorAttachments()->object(0)->setResolveTexture(NULL != swapChain->m_screenshotTarget
							? swapChain->m_screenshotTarget
							: swapChain->currentDrawableTexture()
							);
					}
					else
					{
						_renderPassDescriptor->colorAttachments()->object(0)->setTexture(NULL != swapChain->m_screenshotTarget
							? swapChain->m_screenshotTarget
							: swapChain->currentDrawableTexture()
							);
					}

					{
						_renderPassDescriptor->depthAttachment()->setTexture(swapChain->m_backBufferDepth);
						_renderPassDescriptor->stencilAttachment()->setTexture(swapChain->m_backBufferStencil);
					}
				}
				else
				{
					_renderPassDescriptor->setRenderTargetWidth( bx::max<uint32_t>(1, m_mainSwapChain.width) );
					_renderPassDescriptor->setRenderTargetHeight(bx::max<uint32_t>(1, m_mainSwapChain.height) );
					_renderPassDescriptor->setDefaultRasterSampleCount(1);
				}
			}
			else
			{
				FrameBufferMtl& frameBuffer = m_frameBuffers[_fbh.idx];

				uint16_t numLayers = 65535;
				for (uint32_t ii = 0; ii < frameBuffer.m_num; ++ii)
				{
					numLayers = bx::min(numLayers, frameBuffer.m_colorAttachment[ii].numLayers);
				}
				if (isValid(frameBuffer.m_depthHandle) )
				{
					numLayers = bx::min(numLayers, frameBuffer.m_depthAttachment.numLayers);
				}

				if (numLayers > 1)
				{
					_renderPassDescriptor->setRenderTargetArrayLength(numLayers);
				}

				for (uint32_t ii = 0; ii < frameBuffer.m_num; ++ii)
				{
					const TextureMtl& texture = m_textures[frameBuffer.m_colorHandle[ii].idx];
					const bool alt = texture.useAltFormat(frameBuffer.m_colorAttachment[ii].flags, BGFX_ATTACHMENT_SRGB);

					MTL::Texture* ptr     = alt ? texture.m_ptrAlt     : texture.m_ptr;
					MTL::Texture* ptrMsaa = alt ? texture.m_ptrMsaaAlt : texture.m_ptrMsaa;

					const bx::EncodingType::Enum encoding = bx::EncodingType::Enum(bimg::getBlockInfo(bimg::TextureFormat::Enum(texture.m_textureFormat) ).encoding);
					const bool resolve = true
						&& NULL != ptrMsaa
						&& bx::EncodingType::Int  != encoding
						&& bx::EncodingType::Uint != encoding
						;

					_renderPassDescriptor->colorAttachments()->object(ii)->setTexture(ptrMsaa
						? ptrMsaa
						: ptr
						);
					_renderPassDescriptor->colorAttachments()->object(ii)->setResolveTexture(resolve
						? ptr
						: NULL
						);

					setAttachment( (MTL::RenderPassAttachmentDescriptor*)_renderPassDescriptor->colorAttachments()->object(ii), frameBuffer.m_colorAttachment[ii], texture.m_type, resolve);
				}

				if (isValid(frameBuffer.m_depthHandle) )
				{
					const TextureMtl& texture = m_textures[frameBuffer.m_depthHandle.idx];

					const MTL::PixelFormat depthFormat = texture.m_ptr->pixelFormat();
					const bool stencilOnly = MTL::PixelFormatStencil8 == depthFormat;

					MTL::Texture* ptr = NULL != texture.m_ptrMsaa
						? texture.m_ptrMsaa
						: texture.m_ptr
						;

					if (!stencilOnly)
					{
						const bool resolve = true
							&& NULL != texture.m_ptrMsaa
							&& 0 == (texture.m_flags & BGFX_TEXTURE_RT_WRITE_ONLY)
							;

						_renderPassDescriptor->depthAttachment()->setTexture(ptr);
						_renderPassDescriptor->depthAttachment()->setResolveTexture(resolve
							? texture.m_ptr
							: NULL
							);
						_renderPassDescriptor->depthAttachment()->setDepthResolveFilter(MTL::MultisampleDepthResolveFilterSample0);

						setAttachment( (MTL::RenderPassAttachmentDescriptor*)_renderPassDescriptor->depthAttachment(), frameBuffer.m_depthAttachment, texture.m_type, NULL != texture.m_ptrMsaa);
					}

					_renderPassDescriptor->stencilAttachment()->setTexture(texture.m_ptrStencil);

					setAttachment( (MTL::RenderPassAttachmentDescriptor*)_renderPassDescriptor->stencilAttachment(), frameBuffer.m_depthAttachment, texture.m_type, NULL != texture.m_ptrMsaa);

					if (stencilOnly
					||  MTL::PixelFormatDepth24Unorm_Stencil8 == depthFormat
					||  MTL::PixelFormatDepth32Float_Stencil8 == depthFormat)
					{
						_renderPassDescriptor->stencilAttachment()->setTexture(ptr);
					}
					else if (NULL != texture.m_ptrStencil)
					{
						_renderPassDescriptor->stencilAttachment()->setTexture(texture.m_ptrMsaa
							? texture.m_ptrMsaa
							: texture.m_ptrStencil
							);
					}
				}
			}

			m_fbh    = _fbh;
			m_rtMsaa = _msaa;
		}

		bool hasDepth(FrameBufferHandle _fbh)
		{
			if (!isValid(_fbh) )
			{
				return NULL != m_mainFrameBuffer.m_swapChain
					&& NULL != m_mainFrameBuffer.m_swapChain->m_backBufferDepth
					;
			}

			const FrameBufferMtl& fb = m_frameBuffers[_fbh.idx];
			if (NULL != fb.m_swapChain)
			{
				return NULL != fb.m_swapChain->m_backBufferDepth;
			}

			if (!isValid(fb.m_depthHandle) )
			{
				return false;
			}

			const TextureMtl& depthTexture = m_textures[fb.m_depthHandle.idx];
			return 0 < bimg::getBlockInfo(bimg::TextureFormat::Enum(depthTexture.m_textureFormat) ).depthBits;
		}

		bool hasStencil(FrameBufferHandle _fbh)
		{
			if (!isValid(_fbh) )
			{
				return NULL != m_mainFrameBuffer.m_swapChain
					&& NULL != m_mainFrameBuffer.m_swapChain->m_backBufferStencil
					;
			}

			const FrameBufferMtl& fb = m_frameBuffers[_fbh.idx];
			if (NULL != fb.m_swapChain)
			{
				return NULL != fb.m_swapChain->m_backBufferStencil;
			}

			if (!isValid(fb.m_depthHandle) )
			{
				return false;
			}

			const TextureMtl& depthTexture = m_textures[fb.m_depthHandle.idx];
			return 0 < bimg::getBlockInfo(bimg::TextureFormat::Enum(depthTexture.m_textureFormat) ).stencilBits;
		}

		void setDepthStencilState(uint64_t _state, uint64_t _stencil = 0)
		{
			_state &= BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_MASK;

			if (!hasDepth(m_fbh) )
			{
				_state &= ~(BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_MASK);
			}

			if (!hasStencil(m_fbh) )
			{
				_stencil = 0;
			}

			uint32_t fstencil = unpackStencil(0, _stencil);
			uint32_t ref      = (fstencil&BGFX_STENCIL_FUNC_REF_MASK)>>BGFX_STENCIL_FUNC_REF_SHIFT;

			_stencil = stencilEnabled(_stencil)
				? (_stencil & kStencilNoRefMask)
				: 0
				;

			bx::HashMurmur3 murmur;
			murmur.begin();
			murmur.add(_state);
			murmur.add(_stencil);
			uint32_t hash = murmur.end();

			MTL::DepthStencilState* dss = m_depthStencilStateCache.find(hash);

			if (NULL == dss)
			{
				MTL::DepthStencilDescriptor* desc = m_depthStencilDescriptor;
				uint32_t func = (_state&BGFX_STATE_DEPTH_TEST_MASK)>>BGFX_STATE_DEPTH_TEST_SHIFT;
				desc->setDepthWriteEnabled(!!(BGFX_STATE_WRITE_Z & _state) );
				desc->setDepthCompareFunction( (MTL::CompareFunction)s_cmpFunc[func]);

				uint32_t frontAndBack = stencilFrontAndBack(_stencil);
				uint32_t bstencil = frontAndBack ? unpackStencil(1, _stencil) : fstencil;

				if (stencilEnabled(_stencil) )
				{
					MTL::StencilDescriptor* frontFaceDesc = m_frontFaceStencilDescriptor;
					MTL::StencilDescriptor* backfaceDesc  = m_backFaceStencilDescriptor;

					uint32_t readMask  = (fstencil&BGFX_STENCIL_FUNC_RMASK_MASK)>>BGFX_STENCIL_FUNC_RMASK_SHIFT;
					uint32_t writeMask = unpackStencilWriteMask(_stencil);

					frontFaceDesc->setStencilFailureOperation(   (MTL::StencilOperation)s_stencilOp[(fstencil&BGFX_STENCIL_OP_FAIL_S_MASK)>>BGFX_STENCIL_OP_FAIL_S_SHIFT]);
					frontFaceDesc->setDepthFailureOperation(     (MTL::StencilOperation)s_stencilOp[(fstencil&BGFX_STENCIL_OP_FAIL_Z_MASK)>>BGFX_STENCIL_OP_FAIL_Z_SHIFT]);
					frontFaceDesc->setDepthStencilPassOperation( (MTL::StencilOperation)s_stencilOp[(fstencil&BGFX_STENCIL_OP_PASS_Z_MASK)>>BGFX_STENCIL_OP_PASS_Z_SHIFT]);
					frontFaceDesc->setStencilCompareFunction(    (MTL::CompareFunction)s_cmpFunc[(fstencil&BGFX_STENCIL_TEST_MASK)>>BGFX_STENCIL_TEST_SHIFT]);
					frontFaceDesc->setReadMask(readMask);
					frontFaceDesc->setWriteMask(writeMask);

					backfaceDesc->setStencilFailureOperation(   (MTL::StencilOperation)s_stencilOp[(bstencil&BGFX_STENCIL_OP_FAIL_S_MASK)>>BGFX_STENCIL_OP_FAIL_S_SHIFT]);
					backfaceDesc->setDepthFailureOperation(     (MTL::StencilOperation)s_stencilOp[(bstencil&BGFX_STENCIL_OP_FAIL_Z_MASK)>>BGFX_STENCIL_OP_FAIL_Z_SHIFT]);
					backfaceDesc->setDepthStencilPassOperation( (MTL::StencilOperation)s_stencilOp[(bstencil&BGFX_STENCIL_OP_PASS_Z_MASK)>>BGFX_STENCIL_OP_PASS_Z_SHIFT]);
					backfaceDesc->setStencilCompareFunction(    (MTL::CompareFunction)s_cmpFunc[(bstencil&BGFX_STENCIL_TEST_MASK)>>BGFX_STENCIL_TEST_SHIFT]);
					backfaceDesc->setReadMask(readMask);
					backfaceDesc->setWriteMask(writeMask);

					desc->setFrontFaceStencil(frontFaceDesc);
					desc->setBackFaceStencil(backfaceDesc);
				}
				else
				{
					desc->setBackFaceStencil(NULL);
					desc->setFrontFaceStencil(NULL);
				}

				dss = m_device->newDepthStencilState(desc);

				m_depthStencilStateCache.add(hash, dss);
			}

			m_renderCommandEncoder->setDepthStencilState(dss);
			m_renderCommandEncoder->setStencilReferenceValue(ref);
		}

		void processArguments(
			  PipelineStateMtl* ps
			, const ShaderMtl* _vsh
			, const ShaderMtl* _fsh
			, NS::Array* _vertexArgs
			, NS::Array* _fragmentArgs
			)
		{
			ps->m_numPredefined = 0;

			for (uint32_t shaderType = 0; shaderType < 2; ++shaderType)
			{
				UniformBuffer*& constantBuffer = shaderType == 0
					? ps->m_vshConstantBuffer
					: ps->m_fshConstantBuffer
					;
				const int8_t fragmentBit = (1 == shaderType ? kUniformFragmentBit : 0);
				const ShaderMtl* shader = shaderType == 0 ? _vsh : _fsh;

				NS::Array* args = shaderType == 0 ? _vertexArgs : _fragmentArgs;
				if (NULL == args)
				{
					continue;
				}

				for (NS::UInteger argIdx = 0, argCount = args->count(); argIdx < argCount; ++argIdx)
				{
					// Both MTL::Binding and MTL::Argument respond to the same selectors
					// for name, type, index, and buffer properties.
					MTL::Argument* arg = (MTL::Argument*)args->object(argIdx);

					BX_TRACE("arg: %s type:%d", utf8String(arg->name() ), arg->type() );

					const bool isArgActive = m_usesMTLBindings
						? ( (MTL::Binding*)arg)->isUsed()
						: arg->isActive()
						;

					if (isArgActive)
					{
						if ( (NS::UInteger)arg->type() == MTL::BindingTypeBuffer)
						{
							if (0 == bx::strCmp(utf8String(arg->name() ), SHADER_UNIFORM_NAME) )
							{
								BX_ASSERT(arg->index() == 0, "Uniform buffer must be in the buffer slot 0.");

								BX_ASSERT(
									  MTL::DataTypeStruct == arg->bufferDataType()
									, SHADER_UNIFORM_NAME "'s type must be a struct"
									);

								if (MTL::DataTypeStruct == arg->bufferDataType() )
								{
									if (shaderType == 0)
									{
										ps->m_vshConstantBufferSize      = uint32_t(arg->bufferDataSize() );
										ps->m_vshConstantBufferAlignment = uint32_t(arg->bufferAlignment() );
									}
									else
									{
										ps->m_fshConstantBufferSize      = uint32_t(arg->bufferDataSize() );
										ps->m_fshConstantBufferAlignment = uint32_t(arg->bufferAlignment() );
									}

									NS::Array* members = NULL != arg->bufferStructType()
										? arg->bufferStructType()->members()
										: NULL
										;

									for (NS::UInteger mi = 0, mc = NULL != members ? members->count() : 0; mi < mc; ++mi)
									{
										MTL::StructMember* uniform = (MTL::StructMember*)members->object(mi);
										const char* name = utf8String(uniform->name() );
										BX_TRACE("uniform: %s type:%d", name, uniform->dataType() );

										MTL::DataType dataType = uniform->dataType();
										uint32_t num = 1;

										if (dataType == MTL::DataTypeArray)
										{
											dataType = uniform->arrayType()->elementType();
											num = (uint32_t)uniform->arrayType()->arrayLength();
										}

										switch (dataType)
										{
										case MTL::DataTypeFloat4:   num *= 1; break;
										case MTL::DataTypeFloat4x4: num *= 4; break;
										case MTL::DataTypeFloat3x3: num *= 3; break;

										default:
											BX_WARN(0, "Unsupported uniform MTL::DataType: %d", uniform->dataType() );
											break;
										}

										const PredefinedUniform::Enum predefined = nameToPredefinedUniformEnum(name);

										if (PredefinedUniform::Count != predefined)
										{
											ps->m_predefined[ps->m_numPredefined].m_loc   = uint32_t(uniform->offset() );
											ps->m_predefined[ps->m_numPredefined].m_count = uint16_t(num);
											ps->m_predefined[ps->m_numPredefined].m_type  = uint8_t(predefined|fragmentBit);
											++ps->m_numPredefined;
										}
										else
										{
											UniformHandle handle = BGFX_INVALID_HANDLE;

											if (NULL != shader)
											{
												handle = shader->findUniform(name);
											}

											if (!isValid(handle) )
											{
												const UniformRegInfo* info = s_renderMtl->m_uniformReg.find(name);

												if (NULL != info)
												{
													handle = info->m_handle;
												}
											}

											BX_WARN(isValid(handle), "User defined uniform '%s' is not found, it won't be set.", name);

											if (isValid(handle) )
											{
												if (NULL == constantBuffer)
												{
													constantBuffer = UniformBuffer::create(1024);
												}

												UniformType::Enum type = convertMtlType(dataType);
												constantBuffer->writeUniformHandle(type|fragmentBit, uint32_t(uniform->offset() ), handle, uint16_t(num) );
												BX_TRACE("store %s %d offset:%d", name, handle.idx, uint32_t(uniform->offset() ) );
											}
										}
									}
								}
							}
							else if (arg->index() > 0
								 &&  NULL != arg->bufferStructType() )
							{
								const char* name = utf8String(arg->name() );
								BX_UNUSED(name);

								if (arg->index() - 1 >= BGFX_CONFIG_MAX_TEXTURE_SAMPLERS)
								{
									BX_TRACE(
										"Binding index is too large %d max is %d. "
										"User defined uniform '%s' won't be set."
										, int32_t(arg->index() - 1)
										, BGFX_CONFIG_MAX_TEXTURE_SAMPLERS - 1
										, name
										);
								}
								else
								{
									ps->m_bindingTypes[arg->index()-1] |= fragmentBit
										? PipelineStateMtl::BindToFragmentShader
										: PipelineStateMtl::BindToVertexShader
										;
									BX_TRACE("Buffer %s index: %d", name, int32_t(arg->index()-1) );
								}
							}
						}
						else if ( (NS::UInteger)arg->type() == MTL::BindingTypeTexture)
						{
							const char* name = utf8String(arg->name() );

							if (arg->index() >= BGFX_CONFIG_MAX_TEXTURE_SAMPLERS)
							{
								BX_WARN(false, "Binding index is too large %d max is %d. User defined uniform '%s' won't be set.", int(arg->index() ), BGFX_CONFIG_MAX_TEXTURE_SAMPLERS - 1, name);
							}
							else
							{
								ps->m_bindingTypes[arg->index()] |= fragmentBit
									? PipelineStateMtl::BindToFragmentShader
									: PipelineStateMtl::BindToVertexShader
									;

								ps->m_textureTypes[arg->index()] = uint8_t(arg->textureType() );

								const UniformRegInfo* info = s_renderMtl->m_uniformReg.find(name);

								if (info)
								{
									BX_TRACE("texture %s %d index:%d", name, info->m_handle, uint32_t(arg->index() ) );
								}
								else
								{
									BX_TRACE("image %s index:%d", name, uint32_t(arg->index() ) );
								}
							}
						}
						else if ( (NS::UInteger)arg->type() == MTL::BindingTypeSampler)
						{
							BX_TRACE("sampler: %s index:%d", utf8String(arg->name() ), arg->index() );
						}
					}
				}

				if (NULL != constantBuffer)
				{
					constantBuffer->finish();
				}
			}
		}

		PipelineStateMtl* getPipelineState(
			  uint64_t _state
			, uint32_t _rgba
			, FrameBufferHandle _fbh
			, uint8_t _numStreams
			, const VertexLayout** _layouts
			, ProgramHandle _program
			, uint8_t _numInstanceData
			, uint32_t _sampleMask = UINT32_MAX
			, uint8_t _mrtMask = UINT8_MAX
			, uint8_t _mrtFormatMask = UINT8_MAX
			)
		{
			_state &= (0
				| BGFX_STATE_BLEND_MASK
				| BGFX_STATE_BLEND_EQUATION_MASK
				| BGFX_STATE_WRITE_RGB
				| BGFX_STATE_WRITE_A
				| BGFX_STATE_BLEND_INDEPENDENT
				| BGFX_STATE_MSAA
				| BGFX_STATE_BLEND_ALPHA_TO_COVERAGE
				| BGFX_STATE_PT_MASK
				);

			const bool independentBlendEnable = !!(BGFX_STATE_BLEND_INDEPENDENT & _state);
			const uint32_t rgba = independentBlendEnable ? _rgba : 0;

			if (NULL != m_lastPso
			&&  m_lastPsoState.m_state           == _state
			&&  m_lastPsoState.m_rgba            == rgba
			&&  m_lastPsoState.m_program         == _program.idx
			&&  m_lastPsoState.m_fbh             == _fbh.idx
			&&  m_lastPsoState.m_numStreams      == _numStreams
			&&  m_lastPsoState.m_numInstanceData == _numInstanceData
			&&  m_lastPsoState.m_sampleMask      == _sampleMask
			&&  m_lastPsoState.m_mrtMask         == _mrtMask
			&&  m_lastPsoState.m_mrtFormatMask   == _mrtFormatMask)
			{
				bool match = true;
				for (uint8_t ii = 0; ii < _numStreams && match; ++ii)
				{
					match = _layouts[ii] == m_lastPsoState.m_layouts[ii];
				}

				if (match)
				{
					return m_lastPso;
				}
			}

			m_lastPsoState.m_state           = _state;
			m_lastPsoState.m_rgba            = rgba;
			m_lastPsoState.m_program         = _program.idx;
			m_lastPsoState.m_fbh             = _fbh.idx;
			m_lastPsoState.m_numStreams      = _numStreams;
			m_lastPsoState.m_numInstanceData = _numInstanceData;
			m_lastPsoState.m_sampleMask      = _sampleMask;
			m_lastPsoState.m_mrtMask         = _mrtMask;
			m_lastPsoState.m_mrtFormatMask   = _mrtFormatMask;
			for (uint8_t ii = 0; ii < _numStreams; ++ii)
			{
				m_lastPsoState.m_layouts[ii] = _layouts[ii];
			}

			const ProgramMtl& program = m_program[_program.idx];

			bx::HashMurmur3 murmur;
			murmur.begin();
			murmur.add(_state);
			murmur.add(rgba);
			murmur.add(_numInstanceData);
			murmur.add(_sampleMask);
			murmur.add(_mrtMask);
			murmur.add(_mrtFormatMask);

			if (!isValid(_fbh) )
			{
				murmur.add(m_mainFrameBuffer.m_pixelFormatHash);
			}
			else
			{
				FrameBufferMtl& frameBuffer = m_frameBuffers[_fbh.idx];
				murmur.add(frameBuffer.m_pixelFormatHash);
			}

			murmur.add(_program.idx);
			murmur.add(program.m_vsh->m_hash);
			if (NULL != program.m_fsh)
			{
				murmur.add(program.m_fsh->m_hash);
			}

			for (uint8_t ii = 0; ii < _numStreams; ++ii)
			{
				murmur.add(_layouts[ii]->m_hash);
			}

			uint32_t hash = murmur.end();

			PipelineStateMtl* pso = m_pipelineStateCache.find(hash);

			if (NULL == pso)
			{
				program.resolve();

				pso = BX_NEW_PTR(g_allocatorBlk, PipelineStateMtl);

				MTL::RenderPipelineDescriptor* pd = m_renderPipelineDescriptor;
				reset(pd);

				pd->setAlphaToCoverageEnabled(!!(BGFX_STATE_BLEND_ALPHA_TO_COVERAGE & _state) );

				uint32_t frameBufferAttachment = 1;
				uint8_t integerAttachmentMask = 0;

				if (!isValid(_fbh)
				||  s_renderMtl->m_frameBuffers[_fbh.idx].m_swapChain)
				{
					SwapChainMtl* swapChain = s_renderMtl->getFrameBuffer(_fbh).m_swapChain;

					if (NULL != swapChain)
					{
						pd->setRasterSampleCount(NULL != swapChain->m_backBufferColorMsaa
							? swapChain->m_backBufferColorMsaa->sampleCount()
							: 1
							);
						pd->colorAttachments()->object(0)->setPixelFormat(swapChain->currentDrawableTexture()->pixelFormat() );
						{
							pd->setDepthAttachmentPixelFormat(NULL != swapChain->m_backBufferDepth
								? swapChain->m_backBufferDepth->pixelFormat()
								: MTL::PixelFormatInvalid)
								;
						}

						pd->setStencilAttachmentPixelFormat(NULL != swapChain->m_backBufferStencil
							? swapChain->m_backBufferStencil->pixelFormat()
							: MTL::PixelFormatInvalid)
							;
					}
				}
				else
				{
					const FrameBufferMtl& frameBuffer = m_frameBuffers[_fbh.idx];
					frameBufferAttachment = frameBuffer.m_num;

					for (uint32_t ii = 0; ii < frameBuffer.m_num; ++ii)
					{
						const TextureMtl& texture = m_textures[frameBuffer.m_colorHandle[ii].idx];
						pd->setRasterSampleCount(NULL != texture.m_ptrMsaa
							? texture.m_ptrMsaa->sampleCount()
							: 1
							);
						pd->colorAttachments()->object(ii)->setPixelFormat(0 != (_mrtFormatMask & (1<<ii) )
							? texture.getAttachmentPixelFormat(frameBuffer.m_colorAttachment[ii].flags)
							: MTL::PixelFormatInvalid
							);

						if (isIntegerFormat(TextureFormat::Enum(texture.m_textureFormat) ) )
						{
							integerAttachmentMask |= uint8_t(1<<ii);
						}
					}

					if (isValid(frameBuffer.m_depthHandle) )
					{
						const TextureMtl& depthStencilTexture = m_textures[frameBuffer.m_depthHandle.idx];

						const MTL::PixelFormat depthFormat = depthStencilTexture.m_ptr->pixelFormat();
						const bool stencilOnly = MTL::PixelFormatStencil8 == depthFormat;

						pd->setDepthAttachmentPixelFormat(stencilOnly
							? MTL::PixelFormatInvalid
							: depthFormat
							);
						pd->setRasterSampleCount(NULL != depthStencilTexture.m_ptrMsaa
							? depthStencilTexture.m_ptrMsaa->sampleCount()
							: 1
							);

						if (NULL != depthStencilTexture.m_ptrStencil)
						{
							pd->setStencilAttachmentPixelFormat(depthStencilTexture.m_ptrStencil->pixelFormat() );
						}
						else if (stencilOnly
							 ||  MTL::PixelFormatDepth24Unorm_Stencil8 == depthFormat
							 ||  MTL::PixelFormatDepth32Float_Stencil8 == depthFormat)
						{
							pd->setStencilAttachmentPixelFormat(depthFormat);
						}
					}
				}

				const uint32_t blend    = uint32_t( (_state&BGFX_STATE_BLEND_MASK         )>>BGFX_STATE_BLEND_SHIFT);
				const uint32_t equation = uint32_t( (_state&BGFX_STATE_BLEND_EQUATION_MASK)>>BGFX_STATE_BLEND_EQUATION_SHIFT);

				const uint32_t srcRGB = (blend    )&0xf;
				const uint32_t dstRGB = (blend>> 4)&0xf;
				const uint32_t srcA   = (blend>> 8)&0xf;
				const uint32_t dstA   = (blend>>12)&0xf;

				const uint32_t equRGB = (equation   )&0x7;
				const uint32_t equA   = (equation>>3)&0x7;

				uint8_t writeMask = 0;
				writeMask |= (_state&BGFX_STATE_WRITE_R) ? MTL::ColorWriteMaskRed   : 0;
				writeMask |= (_state&BGFX_STATE_WRITE_G) ? MTL::ColorWriteMaskGreen : 0;
				writeMask |= (_state&BGFX_STATE_WRITE_B) ? MTL::ColorWriteMaskBlue  : 0;
				writeMask |= (_state&BGFX_STATE_WRITE_A) ? MTL::ColorWriteMaskAlpha : 0;

				for (uint32_t ii = 0; ii < (independentBlendEnable ? 1 : frameBufferAttachment); ++ii)
				{
					MTL::RenderPipelineColorAttachmentDescriptor* drt = pd->colorAttachments()->object(ii);

					drt->setBlendingEnabled(!!(BGFX_STATE_BLEND_MASK & _state) );

					drt->setSourceRGBBlendFactor(      (MTL::BlendFactor)s_blendFactor[srcRGB][0]);
					drt->setDestinationRGBBlendFactor(  (MTL::BlendFactor)s_blendFactor[dstRGB][0]);
					drt->setRgbBlendOperation(          (MTL::BlendOperation)s_blendEquation[equRGB]);

					drt->setSourceAlphaBlendFactor(     (MTL::BlendFactor)s_blendFactor[srcA][1]);
					drt->setDestinationAlphaBlendFactor( (MTL::BlendFactor)s_blendFactor[dstA][1]);
					drt->setAlphaBlendOperation(        (MTL::BlendOperation)s_blendEquation[equA]);

					drt->setWriteMask(writeMask);
				}

				if (independentBlendEnable)
				{
					for (uint32_t ii = 1, rgba = _rgba; ii < frameBufferAttachment; ++ii, rgba >>= 11)
					{
						MTL::RenderPipelineColorAttachmentDescriptor* drt = pd->colorAttachments()->object(ii);

						drt->setBlendingEnabled(0 != (rgba&0x7ff) );

						const uint32_t src           = (rgba   )&0xf;
						const uint32_t dst           = (rgba>>4)&0xf;
						const uint32_t equationIndex = (rgba>>8)&0x7;

						drt->setSourceRGBBlendFactor(     (MTL::BlendFactor)s_blendFactor[src][0]);
						drt->setDestinationRGBBlendFactor( (MTL::BlendFactor)s_blendFactor[dst][0]);
						drt->setRgbBlendOperation(        (MTL::BlendOperation)s_blendEquation[equationIndex]);

						drt->setSourceAlphaBlendFactor(     (MTL::BlendFactor)s_blendFactor[src][1]);
						drt->setDestinationAlphaBlendFactor( (MTL::BlendFactor)s_blendFactor[dst][1]);
						drt->setAlphaBlendOperation(        (MTL::BlendOperation)s_blendEquation[equationIndex]);

						drt->setWriteMask(writeMask);
					}
				}

				for (uint32_t ii = 0; ii < frameBufferAttachment; ++ii)
				{
					if (0 != (integerAttachmentMask & (1<<ii) ) )
					{
						pd->colorAttachments()->object(ii)->setBlendingEnabled(false);
					}
				}

				if (UINT8_MAX != _mrtMask)
				{
					for (uint32_t ii = 0; ii < frameBufferAttachment; ++ii)
					{
						if (0 == (_mrtMask & (1<<ii) ) )
						{
							pd->colorAttachments()->object(ii)->setWriteMask(MTL::ColorWriteMaskNone);
						}
					}
				}

				pd->setVertexFunction(program.m_vsh->getFunction() );
				pd->setFragmentFunction(program.m_fsh != NULL
					? program.m_fsh->getFunction(_sampleMask)
					: NULL
					);

				bool layeredTarget = false;
				if (isValid(_fbh) )
				{
					const FrameBufferMtl& frameBuffer = m_frameBuffers[_fbh.idx];
					for (uint32_t ii = 0; ii < frameBuffer.m_num; ++ii)
					{
						layeredTarget |= frameBuffer.m_colorAttachment[ii].numLayers > 1;
					}
					if (isValid(frameBuffer.m_depthHandle) )
					{
						layeredTarget |= frameBuffer.m_depthAttachment.numLayers > 1;
					}
				}

				const uint64_t pt = _state & BGFX_STATE_PT_MASK;
				pd->setInputPrimitiveTopology(
					  BGFX_STATE_PT_POINTS == pt ? MTL::PrimitiveTopologyClassPoint
					: !layeredTarget            ? MTL::PrimitiveTopologyClassUnspecified
					: BGFX_STATE_PT_LINES     == pt
					||BGFX_STATE_PT_LINESTRIP == pt ? MTL::PrimitiveTopologyClassLine
					:                            MTL::PrimitiveTopologyClassTriangle
					);

				MTL::VertexDescriptor* vertexDesc = m_vertexDescriptor;
				reset(vertexDesc);

				bool attrSet[Attrib::Count] = {};

				uint8_t stream = 0;
				for (; stream < _numStreams; ++stream)
				{
					const VertexLayout& layout = *_layouts[stream];
					bool streamUsed = false;
					for (uint32_t ii = 0; Attrib::Count != program.m_used[ii]; ++ii)
					{
						Attrib::Enum attr = Attrib::Enum(program.m_used[ii]);

						if (attrSet[attr])
						{
							continue;
						}

						const uint32_t loc = program.m_attributes[attr];

						uint8_t num;
						AttribType::Enum type;
						bool normalized;
						bool asInt;
						layout.decode(attr, num, type, normalized, asInt);
						BX_ASSERT(num <= 4, "num must be <= 4");

						if (UINT16_MAX != layout.m_attributes[attr])
						{
							vertexDesc->attributes()->object(loc)->setFormat( (MTL::VertexFormat)s_attribType[type][num-1][normalized?1:0]);
							vertexDesc->attributes()->object(loc)->setBufferIndex(stream+1);
							vertexDesc->attributes()->object(loc)->setOffset(layout.m_offset[attr]);

							BX_TRACE("attrib: %s format: %d offset: %d", s_attribName[attr], (int)vertexDesc->attributes()->object(loc)->format(), (int)vertexDesc->attributes()->object(loc)->offset() );

							attrSet[attr] = true;
							streamUsed = true;
						}
					}

					if (streamUsed)
					{
						vertexDesc->layouts()->object(stream+1)->setStride(layout.getStride() );
						vertexDesc->layouts()->object(stream+1)->setStepFunction(MTL::VertexStepFunctionPerVertex);
					}
				}

				bool usedFallbackAttrib = false;
				for (uint32_t ii = 0; Attrib::Count != program.m_used[ii]; ++ii)
				{
					const Attrib::Enum attr = Attrib::Enum(program.m_used[ii]);
					const uint32_t loc = program.m_attributes[attr];

					if (!attrSet[attr])
					{
						vertexDesc->attributes()->object(loc)->setFormat(MTL::VertexFormatUChar2);
						vertexDesc->attributes()->object(loc)->setBufferIndex(1);
						vertexDesc->attributes()->object(loc)->setOffset(0);
						usedFallbackAttrib = true;
					}
				}

				uint32_t numInstanceAttribs = 0;

				for (uint32_t ii = 0; ii < BX_COUNTOF(s_instanceDataName); ++ii)
				{
					const uint32_t loc = program.m_instanceData[ii];

					if (UINT32_MAX == loc)
					{
						continue;
					}

					if (ii < _numInstanceData)
					{
						vertexDesc->attributes()->object(loc)->setFormat(MTL::VertexFormatFloat4);
						vertexDesc->attributes()->object(loc)->setBufferIndex(stream+1);
						vertexDesc->attributes()->object(loc)->setOffset(ii*16);
						++numInstanceAttribs;
					}
					else
					{
						vertexDesc->attributes()->object(loc)->setFormat(MTL::VertexFormatUChar4);
						vertexDesc->attributes()->object(loc)->setBufferIndex(1);
						vertexDesc->attributes()->object(loc)->setOffset(0);
						usedFallbackAttrib = true;
					}
				}

				if (0 < numInstanceAttribs)
				{
					vertexDesc->layouts()->object(stream+1)->setStride(_numInstanceData * 16);
					vertexDesc->layouts()->object(stream+1)->setStepFunction(MTL::VertexStepFunctionPerInstance);
					vertexDesc->layouts()->object(stream+1)->setStepRate(1);
				}

				MTL::VertexBufferLayoutDescriptor* vbld = vertexDesc->layouts()->object(1);

				if (usedFallbackAttrib
				&&  0 == vbld->stride() )
				{
					vbld->setStride(4);
					vbld->setStepFunction(MTL::VertexStepFunctionConstant);
					vbld->setStepRate(0);
				}

				pd->setVertexDescriptor(vertexDesc);

				{
					PipelineRequestMtl* request = NULL;

					for (uint32_t ii = 0; ii < m_numPipelineRequests && NULL == request; ++ii)
					{
						request = hash == m_pipelineRequests[ii].m_hash
							? &m_pipelineRequests[ii]
							: NULL
							;
					}

					if (m_pipelineRequestsDeferred)
					{
						if (NULL == request
						&&  m_numPipelineRequests < BX_COUNTOF(m_pipelineRequests) )
						{
							PipelineRequestMtl& added = m_pipelineRequests[m_numPipelineRequests++];
							added =
							{
								.m_hash              = hash,
								.m_descriptor        = pd->copy(),
								.m_rps               = NULL,
								.m_reflection        = NULL,
								.m_function          = NULL,
								.m_cps               = NULL,
								.m_computeReflection = NULL,
								.m_state             = _state,
								.m_rgba              = _rgba,
								.m_fbh               = _fbh,
								.m_program           = _program,
								.m_sampleMask        = _sampleMask,
								.m_numInstanceData   = _numInstanceData,
								.m_numStreams        = _numStreams,
								.m_mrtMask           = _mrtMask,
								.m_mrtFormatMask     = _mrtFormatMask,
								.m_layouts           = {},
							};

							for (uint8_t ii = 0; ii < _numStreams; ++ii)
							{
								added.m_layouts[ii] = _layouts[ii];
							}
						}

						bx::deletePtr(pso);
						m_lastPso = NULL;
						return NULL;
					}

					MTL::RenderPipelineReflection* reflection = NULL;

					if (NULL != request
					&&  NULL != request->m_rps)
					{
						pso->m_rps     = request->m_rps;
						reflection     = request->m_reflection;
						request->m_rps = NULL;
					}
					else
					{
						pso->m_rps = newRenderPipelineStateWithDescriptor(m_device, pd, MTL::PipelineOptionBufferTypeInfo, &reflection);
					}

					BGFX_FATAL(NULL != pso->m_rps, Fatal::InvalidShader, "Failed to create graphics PSO: %s", s_lastPipelineError);

					if (NULL != reflection)
					{
						if (m_usesMTLBindings)
						{
							processArguments(pso, program.m_vsh, program.m_fsh, reflection->vertexBindings(), reflection->fragmentBindings() );
						}
						else
						{
							processArguments(pso, program.m_vsh, program.m_fsh, reflection->vertexArguments(), reflection->fragmentArguments() );
						}
					}
				}

				m_pipelineStateCache.add(hash, pso);
				m_pipelineProgram.add({hash, _program});
			}

			m_lastPso = pso;
			return pso;
		}

		PipelineStateMtl* getPipelineState(
			  uint64_t _state
			, uint32_t _rgba
			, FrameBufferHandle _fbh
			, VertexLayoutHandle _layoutHandle
			, ProgramHandle _program
			, uint16_t _numInstanceData
			)
		{
			const VertexLayout* layout = &m_vertexLayouts[_layoutHandle.idx];
			return getPipelineState(
				  _state
				, _rgba
				, _fbh
				, 1
				, &layout
				, _program
				, _numInstanceData
				);
		}

		void requestPipelineStates(Frame* _render)
		{
			m_pipelineRequestsDeferred = true;

			SortKey key;

			for (uint32_t item = 0, numItems = _render->m_numRenderItems; item < numItems; ++item)
			{
				if (key.decode(_render->m_sortKeys[item], _render->m_viewRemap) )
				{
					requestComputePipelineState(key.m_program);
					continue;
				}

				const RenderDraw& draw = _render->m_renderItem[_render->m_sortValues[item] ].draw;
				const View& view = _render->view(key.m_view);
				const FrameBufferHandle fbh = view.m_fbh;

				if (!isValid(key.m_program)
				||  !isValid(fbh)
				||  NULL != m_frameBuffers[fbh.idx].m_swapChain
				||  0 == draw.m_streamMask)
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
						const VertexBufferMtl& vb = m_vertexBuffers[draw.m_stream[idx].m_handle.idx];
						const uint16_t decl = isValid(draw.m_stream[idx].m_layoutHandle)
							? draw.m_stream[idx].m_layoutHandle.idx
							: vb.m_layoutHandle.idx
							;
						layouts[numStreams] = &m_vertexLayouts[decl];
					}
				}

				getPipelineState(
					  draw.m_stateFlags
					, draw.m_rgba
					, fbh
					, numStreams
					, layouts
					, key.m_program
					, draw.m_instanceDataStride/16
					, view.m_sampleMask & draw.m_sampleMask
					);
			}

			m_pipelineRequestsDeferred = false;
			m_lastPso = NULL;

			if (0 == m_numPipelineRequests)
			{
				return;
			}

			parallelFor(m_numPipelineRequests, 1, createPipelineStates, this);

			for (uint32_t ii = 0; ii < m_numPipelineRequests; ++ii)
			{
				PipelineRequestMtl& request = m_pipelineRequests[ii];

				if (NULL != request.m_function)
				{
					getComputePipelineState(request.m_program, &request);

					MTL_RELEASE_I(request.m_cps);
					MTL_RELEASE_I(request.m_computeReflection);

					continue;
				}

				getPipelineState(
					  request.m_state
					, request.m_rgba
					, request.m_fbh
					, request.m_numStreams
					, request.m_layouts
					, request.m_program
					, request.m_numInstanceData
					, request.m_sampleMask
					, request.m_mrtMask
					, request.m_mrtFormatMask
					);

				MTL_RELEASE_I(request.m_descriptor);
				MTL_RELEASE_I(request.m_rps);
				MTL_RELEASE_I(request.m_reflection);
			}

			m_numPipelineRequests = 0;
			m_lastPso = NULL;
		}

		static void createPipelineStates(uint32_t _begin, uint32_t _end, void* _userData)
		{
			RendererContextMtl& context = *(RendererContextMtl*)_userData;

			NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

			for (uint32_t ii = _begin; ii < _end; ++ii)
			{
				PipelineRequestMtl& request = context.m_pipelineRequests[ii];

				if (NULL != request.m_function)
				{
					MTL::ComputePipelineReflection* computeReflection = NULL;
					request.m_cps = context.m_device->newComputePipelineState(request.m_function, MTL::PipelineOptionBufferTypeInfo, &computeReflection, NULL);

					if (NULL != computeReflection)
					{
						retain(computeReflection);
					}

					request.m_computeReflection = computeReflection;

					continue;
				}

				MTL::RenderPipelineReflection* reflection = NULL;
				request.m_rps = context.m_device->newRenderPipelineState(request.m_descriptor, MTL::PipelineOptionBufferTypeInfo, &reflection, NULL);

				if (NULL != reflection)
				{
					retain(reflection);
				}

				request.m_reflection = reflection;
			}

			pool->release();
		}

		void compileShaders()
		{
			if (0 == m_numShaderRequests)
			{
				return;
			}

			ShaderRequestMtl* requests[BGFX_CONFIG_MAX_SHADERS];
			uint32_t num = 0;

			m_shaders.each([&](ShaderMtl& _shader)
			{
				if (NULL != _shader.m_request)
				{
					requests[num++] = _shader.m_request;
				}
			});

			parallelFor(num, 1, compileShaders, requests);

			m_shaders.each([](ShaderMtl& _shader) { _shader.resolve(); });
		}

		static void compileShaders(uint32_t _begin, uint32_t _end, void* _userData)
		{
			ShaderRequestMtl** requests = (ShaderRequestMtl**)_userData;

			NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

			for (uint32_t ii = _begin; ii < _end; ++ii)
			{
				requests[ii]->compile(s_renderMtl->m_device);
			}

			pool->release();
		}

		void requestComputePipelineState(ProgramHandle _program)
		{
			if (!isValid(_program)
			||  NULL != m_program[_program.idx].m_computePS
			||  BX_COUNTOF(m_pipelineRequests) == m_numPipelineRequests)
			{
				return;
			}

			for (uint32_t ii = 0; ii < m_numPipelineRequests; ++ii)
			{
				if (NULL != m_pipelineRequests[ii].m_function
				&&  _program.idx == m_pipelineRequests[ii].m_program.idx)
				{
					return;
				}
			}

			m_pipelineRequests[m_numPipelineRequests++] =
			{
				.m_hash              = 0,
				.m_descriptor        = NULL,
				.m_rps               = NULL,
				.m_reflection        = NULL,
				.m_function          = m_program[_program.idx].m_vsh->getFunction(),
				.m_cps               = NULL,
				.m_computeReflection = NULL,
				.m_state             = 0,
				.m_rgba              = 0,
				.m_fbh               = BGFX_INVALID_HANDLE,
				.m_program           = _program,
				.m_sampleMask        = UINT32_MAX,
				.m_numInstanceData   = 0,
				.m_numStreams        = 0,
				.m_mrtMask           = 0,
				.m_mrtFormatMask     = 0,
				.m_layouts           = {},
			};
		}

		PipelineStateMtl* getComputePipelineState(ProgramHandle _program, PipelineRequestMtl* _request = NULL)
		{
			ProgramMtl& program = m_program[_program.idx];

			if (NULL == program.m_computePS)
			{
				PipelineStateMtl* pso = BX_NEW_PTR(g_allocatorBlk, PipelineStateMtl);
				program.m_computePS = pso;

				MTL::ComputePipelineReflection* reflection = NULL;

				if (NULL != _request
				&&  NULL != _request->m_cps)
				{
					pso->m_cps      = _request->m_cps;
					reflection      = _request->m_computeReflection;
					_request->m_cps = NULL;
				}
				else
				{
					pso->m_cps = newComputePipelineStateWithFunction(m_device,
						  program.m_vsh->getFunction()
						, MTL::PipelineOptionBufferTypeInfo
						, &reflection
						);
				}

				BGFX_FATAL(NULL != pso->m_cps, Fatal::InvalidShader, "Failed to create compute PSO!");

				if (m_usesMTLBindings)
				{
					processArguments(pso, program.m_vsh, NULL, reflection->bindings(), NULL);
				}
				else
				{
					processArguments(pso, program.m_vsh, NULL, reflection->arguments(), NULL);
				}

				for (uint32_t ii = 0; ii < 3; ++ii)
				{
					pso->m_numThreads[ii] = program.m_vsh->m_numThreads[ii];
				}
			}

			return program.m_computePS;
		}

		MTL::SamplerAddressMode getAddressMode(uint32_t _mode) const
		{
			return MTL::SamplerAddressModeClampToBorderColor == s_textureAddress[_mode] && !m_borderColorSupport
				? MTL::SamplerAddressModeClampToZero
				: s_textureAddress[_mode]
				;
		}

		MTL::SamplerBorderColor getBorderColor(uint32_t _index) const
		{
			if (NULL == m_colorPalette)
			{
				return MTL::SamplerBorderColorOpaqueBlack;
			}

			static const float s_borderColor[][4] =
			{
				{ 0.0f, 0.0f, 0.0f, 0.0f },
				{ 0.0f, 0.0f, 0.0f, 1.0f },
				{ 1.0f, 1.0f, 1.0f, 1.0f },
			};

			const float* rgba = m_colorPalette[_index];

			MTL::SamplerBorderColor result = MTL::SamplerBorderColorOpaqueBlack;
			float nearest = bx::kFloatLargest;

			for (uint32_t ii = 0; ii < BX_COUNTOF(s_borderColor); ++ii)
			{
				float distSq = 0.0f;
				for (uint32_t jj = 0; jj < 4; ++jj)
				{
					const float diff = rgba[jj] - s_borderColor[ii][jj];
					distSq += diff*diff;
				}

				if (distSq < nearest)
				{
					nearest = distSq;
					result  = MTL::SamplerBorderColor(ii);
				}
			}

			return result;
		}

		MTL::SamplerState* getSamplerState(uint32_t _flags, uint8_t _lodMin = 0, uint8_t _lodMax = UINT8_MAX)
		{
			const uint32_t index = bx::min<uint32_t>(
				  BGFX_CONFIG_MAX_COLOR_PALETTE-1
				, (_flags & BGFX_SAMPLER_BORDER_COLOR_MASK) >> BGFX_SAMPLER_BORDER_COLOR_SHIFT
				);

			_flags &= BGFX_SAMPLER_BITS_MASK;

			const bool needBorderColor = false
				|| BGFX_SAMPLER_U_BORDER == (_flags & BGFX_SAMPLER_U_MASK)
				|| BGFX_SAMPLER_V_BORDER == (_flags & BGFX_SAMPLER_V_MASK)
				|| BGFX_SAMPLER_W_BORDER == (_flags & BGFX_SAMPLER_W_MASK)
				;

			const MTL::SamplerBorderColor borderColor = needBorderColor
				? getBorderColor(index)
				: MTL::SamplerBorderColorTransparentBlack
				;

			_flags |= uint32_t(borderColor) << BGFX_SAMPLER_BORDER_COLOR_SHIFT;

			const uint64_t key = 0
				| uint64_t(_flags)
				| (uint64_t(_lodMin) << 40)
				| (uint64_t(_lodMax) << 32)
				;

			MTL::SamplerState* sampler = m_samplerStateCache.find(key);

			if (NULL == sampler)
			{
				MTL::SamplerDescriptor* desc = m_samplerDescriptor;

				desc->setSAddressMode( getAddressMode( (_flags & BGFX_SAMPLER_U_MASK  ) >> BGFX_SAMPLER_U_SHIFT  ) );
				desc->setTAddressMode( getAddressMode( (_flags & BGFX_SAMPLER_V_MASK  ) >> BGFX_SAMPLER_V_SHIFT  ) );
				desc->setRAddressMode( getAddressMode( (_flags & BGFX_SAMPLER_W_MASK  ) >> BGFX_SAMPLER_W_SHIFT  ) );
				desc->setMinFilter(s_textureFilterMinMag[(_flags & BGFX_SAMPLER_MIN_MASK) >> BGFX_SAMPLER_MIN_SHIFT]);
				desc->setMagFilter(s_textureFilterMinMag[(_flags & BGFX_SAMPLER_MAG_MASK) >> BGFX_SAMPLER_MAG_SHIFT]);
				desc->setMipFilter(   s_textureFilterMip[(_flags & BGFX_SAMPLER_MIP_MASK) >> BGFX_SAMPLER_MIP_SHIFT]);
				desc->setLodMinClamp(float(_lodMin) * 0.25f);
				desc->setLodMaxClamp(UINT8_MAX == _lodMax ? FLT_MAX : float(_lodMax) * 0.25f);
				desc->setNormalizedCoordinates(TRUE);
				desc->setBorderColor(borderColor);
				desc->setMaxAnisotropy(0 != (_flags & (BGFX_SAMPLER_MIN_ANISOTROPIC|BGFX_SAMPLER_MAG_ANISOTROPIC) )
					? m_maxAnisotropy
					: 1
					);

				const uint32_t cmpFunc = (_flags&BGFX_SAMPLER_COMPARE_MASK)>>BGFX_SAMPLER_COMPARE_SHIFT;
				desc->setCompareFunction(0 == cmpFunc
					? MTL::CompareFunctionNever
					: (MTL::CompareFunction)s_cmpFunc[cmpFunc])
					;

				sampler = m_device->newSamplerState(desc);
				m_samplerStateCache.add(key, sampler);
			}

			return sampler;
		}

		bool isVisible(Frame* _render, OcclusionQueryHandle _handle, bool _visible)
		{
			m_occlusionQuery.resolve(_render);
			return _visible == (0 != _render->m_occlusion[_handle.idx]);
		}

		MTL::BlitCommandEncoder* getBlitCommandEncoder(bool _profile = false)
		{
			if (NULL == m_blitCommandEncoder)
			{
				endEncoding();

				if (NULL == m_commandBuffer)
				{
					m_commandBuffer = m_cmd.alloc();
				}

				if (_profile)
				{
					MTL::BlitPassDescriptor* blitPassDescriptor = newBlitPassDescriptor();
					m_gpuTimer.attach(blitPassDescriptor);
					m_blitCommandEncoder = m_commandBuffer->blitCommandEncoder(blitPassDescriptor);
					MTL_RELEASE(blitPassDescriptor, 0);
				}
				else
				{
					m_blitCommandEncoder = m_commandBuffer->blitCommandEncoder();
				}

				// Retained, since it can stay open past the end of renderFrame's autorelease pool
				// when submit is skipped (e.g. resource updates pending at shutdown).
				retain(m_blitCommandEncoder);
			}

			return m_blitCommandEncoder;
		}

		void setRenderCommandEncoder(MTL::RenderCommandEncoder* _rce)
		{
			m_renderCommandEncoder = _rce;
			m_rps      = NULL;
			m_vsBuffer = NULL;
			m_fsBuffer = NULL;

			m_storeDiscard      = BGFX_CLEAR_NONE;
			m_storeTransient    = BGFX_CLEAR_NONE;
			m_storeColor        = 0;
			m_storeColorResolve = 0;
			m_storeDepthStencil = 0;
		}

		uint16_t getTransientDiscard(FrameBufferHandle _fbh) const
		{
			uint16_t discard = BGFX_CLEAR_NONE;

			if (isValid(_fbh) )
			{
				const FrameBufferMtl& frameBuffer = m_frameBuffers[_fbh.idx];

				if (NULL == frameBuffer.m_swapChain)
				{
					for (uint32_t ii = 0; ii < frameBuffer.m_num; ++ii)
					{
						const TextureMtl& texture = m_textures[frameBuffer.m_colorHandle[ii].idx];
						discard |= 0 != (texture.m_flags & BGFX_TEXTURE_RT_TRANSIENT)
							? BGFX_CLEAR_DISCARD_COLOR_0<<ii
							: BGFX_CLEAR_NONE
							;
					}

					if (isValid(frameBuffer.m_depthHandle) )
					{
						const TextureMtl& texture = m_textures[frameBuffer.m_depthHandle.idx];
						discard |= 0 != (texture.m_flags & BGFX_TEXTURE_RT_TRANSIENT)
							? BGFX_CLEAR_DISCARD_DEPTH|BGFX_CLEAR_DISCARD_STENCIL
							: BGFX_CLEAR_NONE
							;
					}
				}
			}

			return discard;
		}

		void setTransientActions(MTL::RenderPassDescriptor* _renderPassDescriptor, uint16_t _transient, bool _store)
		{
			for (uint32_t ii = 0; ii < g_caps.limits.maxFBAttachments; ++ii)
			{
				MTL::RenderPassColorAttachmentDescriptor* desc = _renderPassDescriptor->colorAttachments()->object(ii);

				if (NULL != desc->texture()
				&&  0 != (_transient & (BGFX_CLEAR_DISCARD_COLOR_0<<ii) ) )
				{
					if (MTL::LoadActionLoad == desc->loadAction() )
					{
						desc->setLoadAction(MTL::LoadActionDontCare);
					}

					if (_store)
					{
						desc->setStoreAction(NULL != desc->resolveTexture()
							? MTL::StoreActionMultisampleResolve
							: MTL::StoreActionDontCare
							);
					}
				}
			}

			if (0 != (_transient & BGFX_CLEAR_DISCARD_DEPTH) )
			{
				MTL::RenderPassDepthAttachmentDescriptor* depthAttachment = _renderPassDescriptor->depthAttachment();

				if (NULL != depthAttachment->texture() )
				{
					if (MTL::LoadActionLoad == depthAttachment->loadAction() )
					{
						depthAttachment->setLoadAction(MTL::LoadActionDontCare);
					}

					if (_store)
					{
						depthAttachment->setStoreAction(NULL != depthAttachment->resolveTexture()
							? MTL::StoreActionMultisampleResolve
							: MTL::StoreActionDontCare
							);
					}
				}

				MTL::RenderPassStencilAttachmentDescriptor* stencilAttachment = _renderPassDescriptor->stencilAttachment();

				if (NULL != stencilAttachment->texture() )
				{
					if (MTL::LoadActionLoad == stencilAttachment->loadAction() )
					{
						stencilAttachment->setLoadAction(MTL::LoadActionDontCare);
					}

					if (_store)
					{
						stencilAttachment->setStoreAction(MTL::StoreActionDontCare);
					}
				}
			}
		}

		void deferStoreActions(MTL::RenderPassDescriptor* _renderPassDescriptor, uint8_t& _color, uint8_t& _colorResolve, uint8_t& _depthStencil)
		{
			_color        = 0;
			_colorResolve = 0;
			_depthStencil = 0;

			if (!m_hasStoreActionStoreAndMultisampleResolve)
			{
				return;
			}

			for (uint32_t ii = 0; ii < g_caps.limits.maxFBAttachments; ++ii)
			{
				MTL::RenderPassColorAttachmentDescriptor* desc = _renderPassDescriptor->colorAttachments()->object(ii);

				if (NULL != desc->texture() )
				{
					_color        |= 1<<ii;
					_colorResolve |= NULL != desc->resolveTexture() ? 1<<ii : 0;
					desc->setStoreAction(MTL::StoreActionUnknown);
				}
			}

			MTL::RenderPassDepthAttachmentDescriptor* depthAttachment = _renderPassDescriptor->depthAttachment();

			if (NULL != depthAttachment->texture() )
			{
				_depthStencil |= 1 | (NULL != depthAttachment->resolveTexture() ? 2 : 0);
				depthAttachment->setStoreAction(MTL::StoreActionUnknown);
			}

			MTL::RenderPassStencilAttachmentDescriptor* stencilAttachment = _renderPassDescriptor->stencilAttachment();

			if (NULL != stencilAttachment->texture() )
			{
				_depthStencil |= 4;
				stencilAttachment->setStoreAction(MTL::StoreActionUnknown);
			}
		}

		void setStoreActions()
		{
			if (NULL == m_renderCommandEncoder)
			{
				return;
			}

			for (uint32_t ii = 0; 0 != (m_storeColor>>ii); ++ii)
			{
				if (0 != (m_storeColor & (1<<ii) ) )
				{
					const bool discard = 0 != (m_storeDiscard & (BGFX_CLEAR_DISCARD_COLOR_0<<ii) );
					const bool resolve = 0 != (m_storeColorResolve & (1<<ii) );

					m_renderCommandEncoder->setColorStoreAction(
						  resolve
						? (discard ? MTL::StoreActionMultisampleResolve : MTL::StoreActionStoreAndMultisampleResolve)
						: (discard ? MTL::StoreActionDontCare           : MTL::StoreActionStore)
						, ii
						);
				}
			}

			if (0 != (m_storeDepthStencil & 1) )
			{
				const bool discard = 0 != (m_storeDiscard & BGFX_CLEAR_DISCARD_DEPTH);
				const bool resolve = 0 != (m_storeDepthStencil & 2);

				m_renderCommandEncoder->setDepthStoreAction(
					  resolve
					? (discard ? MTL::StoreActionMultisampleResolve : MTL::StoreActionStoreAndMultisampleResolve)
					: (discard ? MTL::StoreActionDontCare           : MTL::StoreActionStore)
					);
			}

			if (0 != (m_storeDepthStencil & 4) )
			{
				m_renderCommandEncoder->setStencilStoreAction(0 != (m_storeDiscard & BGFX_CLEAR_DISCARD_STENCIL)
					? MTL::StoreActionDontCare
					: MTL::StoreActionStore
					);
			}

			m_storeColor        = 0;
			m_storeColorResolve = 0;
			m_storeDepthStencil = 0;
		}

		void setRenderPipelineState(MTL::RenderPipelineState* _rps)
		{
			if (m_rps != _rps)
			{
				m_rps = _rps;
				m_renderCommandEncoder->setRenderPipelineState(_rps);
			}
		}

		void setVertexUniformBuffer(MTL::Buffer* _buffer, uint32_t _offset)
		{
			if (m_vsBuffer != _buffer)
			{
				m_vsBuffer = _buffer;
				m_renderCommandEncoder->setVertexBuffer(_buffer, _offset, 0);
			}
			else
			{
				m_renderCommandEncoder->setVertexBufferOffset(_offset, 0);
			}
		}

		void setFragmentUniformBuffer(MTL::Buffer* _buffer, uint32_t _offset)
		{
			if (m_fsBuffer != _buffer)
			{
				m_fsBuffer = _buffer;
				m_renderCommandEncoder->setFragmentBuffer(_buffer, _offset, 0);
			}
			else
			{
				m_renderCommandEncoder->setFragmentBufferOffset(_offset, 0);
			}
		}

		MTL::RenderCommandEncoder* getRenderCommandEncoder()
		{
			if (NULL == m_renderCommandEncoder)
			{
				MTL::RenderPassDescriptor* renderPassDescriptor = newRenderPassDescriptor();

				setFrameBuffer(renderPassDescriptor, m_renderCommandEncoderFbh);
				setRenderTargetArea(renderPassDescriptor);

				renderPassDescriptor->colorAttachments()->object(0)->setLoadAction(MTL::LoadActionLoad);
				renderPassDescriptor->colorAttachments()->object(0)->setStoreAction(
					  NULL != renderPassDescriptor->colorAttachments()->object(0)->resolveTexture()
					? MTL::StoreActionMultisampleResolve
					: MTL::StoreActionStore
					);

				m_gpuTimer.attach(renderPassDescriptor);

				setRenderCommandEncoder(m_commandBuffer->renderCommandEncoder(renderPassDescriptor) );
				MTL_RELEASE(renderPassDescriptor, 0);
			}

			return m_renderCommandEncoder;
		}

		void endEncoding()
		{
			if (NULL != m_renderCommandEncoder)
			{
				setStoreActions();
				m_renderCommandEncoder->endEncoding();
				setRenderCommandEncoder(NULL);
			}

			if (NULL != m_computeCommandEncoder)
			{
				m_computeCommandEncoder->endEncoding();
				m_computeCommandEncoder = NULL;
			}

			endBlitEncoding();
		}

		void endBlitEncoding()
		{
			if (NULL != m_blitCommandEncoder)
			{
				m_blitCommandEncoder->endEncoding();
				MTL_RELEASE_I(m_blitCommandEncoder);
			}
		}

		MTL::Device*      m_device;
		OcclusionQueryMTL m_occlusionQuery;
		TimerQueryMtl     m_gpuTimer;
		CommandQueueMtl   m_cmd;

		bool m_hasStoreActionStoreAndMultisampleResolve;
		bool m_hasCPUCacheModesAndStorageModes;
		bool m_hasSynchronizeResource;
		bool m_usesMTLBindings;
		bool m_hasVSync;
		bool m_hasMaximumDrawableCount;
		bool m_hasCurrentAllocatedSize;
		bool m_hasRecommendedMaxWorkingSetSize;

		int64_t m_memoryUsed[MemoryType::Count] = {};

		struct TransientPlace
		{
			uint64_t size;
			uint64_t alignment;
			uint64_t offset;
			uint16_t handle;
			uint16_t first;
			uint16_t last;
		};

		using TextureBits = bx::FixedBitArrayT<BGFX_CONFIG_MAX_TEXTURES>;

		void transientPlace(const Frame* _render);
		void transientHeapCreate(uint64_t _size);

		bool                       m_transientAliasing   = false;
		MTL::Heap*                 m_transientHeap       = NULL;
		uint64_t                   m_transientHeapSize   = 0;
		uint32_t                   m_transientGeneration = 0;
		uint32_t                   m_transientOversized  = 0;
		uint32_t                   m_transientKeepFrames = 0;
		TextureBits                m_transientPlaced;
		bx::ArrayT<TransientPlace> m_transientPlaces{g_allocatorHandle};
		int64_t                    m_transientUsed   = 0;
		int64_t                    m_transientNeeded = 0;

		ChunkedScratchBufferMtl m_uniformScratchBuffer;

		uint8_t  m_vsScratch[64<<10];
		uint8_t  m_fsScratch[64<<10];

		uint8_t  m_bufferIndex;

		uint16_t          m_numWindows;
		FrameBufferHandle m_windows[BGFX_CONFIG_MAX_FRAME_BUFFERS];

		HandleArenaT<IndexBufferMtl,  BGFX_CONFIG_MAX_INDEX_BUFFERS>  m_indexBuffers;
		HandleArenaT<VertexBufferMtl, BGFX_CONFIG_MAX_VERTEX_BUFFERS> m_vertexBuffers;
		HandleArenaT<ShaderMtl,       BGFX_CONFIG_MAX_SHADERS>        m_shaders;
		HandleArenaT<ProgramMtl,      BGFX_CONFIG_MAX_PROGRAMS>       m_program;
		HandleArenaT<TextureMtl,      BGFX_CONFIG_MAX_TEXTURES>       m_textures;
		FrameBufferMtl  m_mainFrameBuffer;
		HandleArenaT<FrameBufferMtl,  BGFX_CONFIG_MAX_FRAME_BUFFERS>  m_frameBuffers;
		VertexLayout    m_vertexLayouts[BGFX_CONFIG_MAX_VERTEX_LAYOUTS];

		struct PipelineProgram
		{
			uint64_t      key;
			ProgramHandle program;
		};

		using PipelineProgramArray = bx::ArrayT<PipelineProgram>;

		PipelineProgramArray m_pipelineProgram{g_allocatorHandle};

		PipelineRequestMtl m_pipelineRequests[64];
		uint32_t m_numPipelineRequests      = 0;
		uint32_t m_numShaderRequests        = 0;
		bool     m_pipelineRequestsDeferred = false;

		StateCacheT<PipelineStateMtl*>       m_pipelineStateCache;
		StateCacheT<MTL::DepthStencilState*> m_depthStencilStateCache;
		StateCacheT<MTL::SamplerState*>      m_samplerStateCache;

		struct PipelineState
		{
			const VertexLayout* m_layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];
			uint64_t            m_state;
			uint32_t            m_rgba;
			uint32_t            m_sampleMask;
			uint16_t            m_program;
			uint16_t            m_fbh;
			uint8_t             m_numStreams;
			uint8_t             m_numInstanceData;
			uint8_t             m_mrtMask;
			uint8_t             m_mrtFormatMask;
		};

		PipelineState m_lastPsoState;
		PipelineStateMtl* m_lastPso = NULL;

		MTL::RenderPipelineState* m_rps = NULL;
		MTL::Buffer* m_vsBuffer = NULL;
		MTL::Buffer* m_fsBuffer = NULL;

		TextVideoMem m_textVideoMem;

		FrameBufferHandle m_fbh;
		bool m_rtMsaa;

		SwapChain m_mainSwapChain;
		uint32_t  m_reset;
		void* m_capture;
		uint32_t m_captureSize;

		bool m_variableRateShadingSupported;
		bool m_supportsDepthClipMode;
		bool m_borderColorSupport;

		const float (*m_colorPalette)[4];

		MTL::RenderPipelineDescriptor* m_renderPipelineDescriptor;
		MTL::DepthStencilDescriptor*   m_depthStencilDescriptor;
		MTL::StencilDescriptor*        m_frontFaceStencilDescriptor;
		MTL::StencilDescriptor*        m_backFaceStencilDescriptor;
		MTL::VertexDescriptor*         m_vertexDescriptor;
		MTL::SamplerDescriptor*        m_samplerDescriptor;

		ShaderMtl                 m_screenshotBlitProgramVsh;
		ShaderMtl                 m_screenshotBlitProgramFsh;
		ProgramMtl                m_screenshotBlitProgram;
		MTL::RenderPipelineState* m_screenshotBlitRenderPipelineState;
		MTL::PixelFormat          m_screenshotBlitPixelFormat;

		MTL::CommandBuffer*         m_commandBuffer;
		MTL::BlitCommandEncoder*    m_blitCommandEncoder;
		MTL::RenderCommandEncoder*  m_renderCommandEncoder;
		MTL::ComputeCommandEncoder* m_computeCommandEncoder;
		FrameBufferHandle           m_renderCommandEncoderFbh;
		uint16_t                    m_storeDiscard;
		uint16_t                    m_storeTransient;
		uint8_t                     m_storeColor;
		uint8_t                     m_storeColorResolve;
		uint8_t                     m_storeDepthStencil;
		uint16_t                    m_renderTargetWidth;
		uint16_t                    m_renderTargetHeight;
		uint32_t                    m_maxAnisotropy;
		FrameBufferHandle           m_dbgTextFbh;
	};

	PipelineStateMtl* videoGetComputePipelineState(RendererContextMtl* _renderer, ProgramHandle _handle)
	{
		return _renderer->getComputePipelineState(_handle);
	}

	void videoEndEncoding(RendererContextMtl* _renderer)
	{
		_renderer->endEncoding();
	}

	MTL::CommandBuffer* videoEnsureCommandBuffer(RendererContextMtl* _renderer)
	{
		MTL::CommandBuffer* commandBuffer = _renderer->m_commandBuffer;
		if (NULL == commandBuffer)
		{
			commandBuffer = _renderer->m_cmd.alloc();
			_renderer->m_commandBuffer = commandBuffer;
		}
		return commandBuffer;
	}

	MTL::SamplerState* videoGetSamplerState(RendererContextMtl* _renderer, uint64_t _samplerFlags)
	{
		return _renderer->getSamplerState(_samplerFlags);
	}

	void ChunkedScratchBufferMtl::createUniform(uint32_t _chunkSize, uint32_t _numChunks)
	{
		create(_chunkSize, _numChunks, 256);
	}

	void ChunkedScratchBufferMtl::createChunk(ChunkMtl& _chunk)
	{
		_chunk.buffer = s_renderMtl->m_device->newBuffer(m_chunkSize, MTL::ResourceCPUCacheModeDefaultCache);
		_chunk.data   = (uint8_t*)_chunk.buffer->contents();
		memoryTrack(_chunk.buffer, MemoryType::UniformBuffer);
	}

	void ChunkedScratchBufferMtl::destroyChunk(ChunkMtl& _chunk)
	{
		MTL_RELEASE_DEFERRED_MEMORY(_chunk.buffer, MemoryType::UniformBuffer);
	}

	void ChunkedScratchBufferMtl::flushChunk(ChunkMtl& _chunk, uint32_t _size)
	{
		// Buffers use shared/managed storage and are persistently mapped; nothing to flush.
		BX_UNUSED(_chunk, _size);
	}

	uint32_t ChunkedScratchBufferMtl::currentFrameInFlight() const
	{
		return s_renderMtl->m_bufferIndex;
	}

	RendererContextI* rendererCreate(const Init& _init)
	{
		s_renderMtl = BX_NEW_PTR(g_allocatorBlk, RendererContextMtl);
		if (!s_renderMtl->init(_init) )
		{
			bx::deletePtr(s_renderMtl);
			s_renderMtl = NULL;
		}
		return s_renderMtl;
	}

	void rendererDestroy()
	{
		s_renderMtl->shutdown();
		bx::deletePtr(s_renderMtl);
		s_renderMtl = NULL;
	}

	void writeString(bx::WriterI* _writer, const char* _str)
	{
		bx::write(_writer, _str, (int32_t)bx::strLen(_str), bx::ErrorAssert{});
	}

	static MTL::Function* newFunction(MTL::Library* _lib, uint32_t _sampleMask)
	{
		MTL::FunctionConstantValues* constantValues = MTL::FunctionConstantValues::alloc()->init();

		if (UINT32_MAX != _sampleMask)
		{
			constantValues->setConstantValue(&_sampleMask, MTL::DataTypeUInt, NS::UInteger(0) );
		}

		NS::Error* error = NULL;
		MTL::Function* function = _lib->newFunction(nsstr(SHADER_FUNCTION_NAME), constantValues, &error);
		MTL_RELEASE_W(constantValues, 0);

		return function;
	}

	UniformHandle ShaderMtl::findUniform(const char* _name) const
	{
		UniformHandle handle = BGFX_INVALID_HANDLE;

		const UniformHandle* found = m_uniforms.find(bx::hash<bx::HashMurmur2A>(_name) );
		if (NULL != found)
		{
			handle = *found;
		}

		return handle;
	}

	void ShaderMtl::create(const Memory* _mem)
	{
		bx::MemoryReader reader(_mem->data, _mem->size);

		bx::ErrorAssert err;

		uint32_t magic;
		bx::read(&reader, magic, &err);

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

		BX_TRACE("%s Shader consts %d"
			, getShaderTypeName(magic)
			, count
			);

		for (uint32_t ii = 0; ii < count; ++ii)
		{
			uint8_t nameSize;
			bx::read(&reader, nameSize, &err);

			char name[256];
			bx::read(&reader, &name, nameSize, &err);
			name[nameSize] = '\0';

			uint8_t type;
			bx::read(&reader, type, &err);

			readUniformNum(&reader, magic, &err);

			uint16_t regIndex;
			bx::read(&reader, regIndex, &err);

			uint16_t regCount;
			bx::read(&reader, regCount, &err);

			if (PredefinedUniform::Count == nameToPredefinedUniformEnum(name) )
			{
				const UniformRegInfo* info = s_renderMtl->m_uniformReg.find(name);

				if (NULL != info)
				{
					m_uniforms.add(bx::hash<bx::HashMurmur2A>(bx::StringView(name) ), info->m_handle, true);
				}
			}

			if (!isShaderVerLess(magic, 8) )
			{
				uint16_t texInfo = 0;
				bx::read(&reader, texInfo, &err);
			}

			if (!isShaderVerLess(magic, 10) )
			{
				uint16_t texFormat = 0;
				bx::read(&reader, texFormat, &err);
			}
		}

		if (isShaderType(magic, 'C') )
		{
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				bx::read(&reader, m_numThreads[ii], &err);
			}
		}

		uint32_t shaderSize;
		bx::read(&reader, shaderSize, &err);

		const char* code = (const char*)reader.getDataPtr();
		bx::skip(&reader, shaderSize+1);

		m_magic = magic;

		MTL::Device*   device   = s_renderMtl->m_device;
		MTL::Library*  lib      = NULL;
		MTL::Function* function = NULL;
		NS::String*    source   = NULL;

		if (shaderSize >= 4
		&&  0 == bx::memCmp(code, "MTLB", 4) )
		{
			lib = newLibraryWithData(device, code, shaderSize);

			if (NULL != lib)
			{
				function = lib->newFunction(nsstr(SHADER_FUNCTION_NAME) );
			}
		}
		else
		{
			source = NS::String::string(code, NS::ASCIIStringEncoding);
			retain(source);
		}

		if (NULL != function
		&&  0 == function->functionConstantsDictionary()->count() )
		{
			m_lib      = lib;
			m_function = function;
			m_functions.add(UINT32_MAX, function);
		}
		else if (NULL != lib
			 ||  NULL != source)
		{
			MTL_RELEASE_I(function);

			m_request = BX_NEW_PTR(g_allocatorBlk, ShaderRequestMtl)
			{
				.m_lib      = lib,
				.m_function = NULL,
				.m_source   = source,
				.m_compiled = false,
			};
			++s_renderMtl->m_numShaderRequests;
		}
		else
		{
			BGFX_FATAL(false
				, bgfx::Fatal::InvalidShader
				, "Failed to create %s shader."
				, getShaderTypeName(magic)
				);
		}

		bx::HashMurmur3 murmur;
		murmur.begin();
		murmur.add(hashIn);
		murmur.add(hashOut);
		murmur.add(code, shaderSize);
		m_hash = murmur.end();
	}

	void ShaderRequestMtl::compile(MTL::Device* _device)
	{
		if (m_compiled)
		{
			return;
		}

		if (NULL != m_source)
		{
			m_lib = newLibraryWithSource(_device, m_source);
			release(m_source);
			m_source = NULL;
		}

		m_function = NULL != m_lib
			? newFunction(m_lib, UINT32_MAX)
			: NULL
			;
		m_compiled = true;
	}

	void ShaderMtl::resolve() const
	{
		if (NULL == m_request)
		{
			return;
		}

		m_request->compile(s_renderMtl->m_device);

		m_lib      = m_request->m_lib;
		m_function = m_request->m_function;

		bx::deletePtr(m_request);
		m_request = NULL;
		--s_renderMtl->m_numShaderRequests;

		BGFX_FATAL(NULL != m_function
			, bgfx::Fatal::InvalidShader
			, "Failed to create %s shader."
			, getShaderTypeName(m_magic)
			);

		m_functions.add(UINT32_MAX, m_function);

		if (NULL != m_label)
		{
			m_function->setLabel(m_label);
		}
	}

	void ShaderMtl::setLabel(const char* _name)
	{
		MTL_RELEASE_DEFERRED(m_label);

		m_label = nsstr(_name);
		retain(m_label);

		if (NULL == m_request
		&&  NULL != m_function)
		{
			m_function->setLabel(m_label);
		}
	}

	MTL::Function* ShaderMtl::getFunction(uint32_t _sampleMask) const
	{
		resolve();

		if (NULL == m_lib)
		{
			return m_function;
		}

		MTL::Function* const* found = m_functions.find(_sampleMask);

		if (NULL != found)
		{
			return *found;
		}

		MTL::Function* function = newFunction(m_lib, _sampleMask);

		if (NULL == function)
		{
			return m_function;
		}

		m_functions.add(_sampleMask, function);

		return function;
	}

	void ProgramMtl::create(const ShaderMtl* _vsh, const ShaderMtl* _fsh)
	{
		m_vsh = _vsh;
		m_fsh = _fsh;
		m_resolved = false;
	}

	void ProgramMtl::resolve() const
	{
		if (m_resolved)
		{
			return;
		}

		m_resolved = true;

		MTL::Function* function = m_vsh->getFunction();
		BX_ASSERT(NULL != function, "Vertex shader doesn't exist.");

		// get attributes
		bx::memSet(m_attributes,   0xff, sizeof(m_attributes) );
		bx::memSet(m_instanceData, 0xff, sizeof(m_instanceData) );

		uint32_t used     = 0;
		uint32_t instUsed = 0;

		if (NULL != function)
		{
			NS::Array* vertexAttribs = function->vertexAttributes();

			for (NS::UInteger ai = 0, ac = NULL != vertexAttribs ? vertexAttribs->count() : 0; ai < ac; ++ai)
			{
				MTL::VertexAttribute* attrib = (MTL::VertexAttribute*)vertexAttribs->object(ai);

				if (attrib->isActive() )
				{
					const char* name = utf8String(attrib->name() );
					uint32_t loc = (uint32_t)attrib->attributeIndex();
					BX_TRACE("attr %s: %d", name, loc);

					for (uint8_t ii = 0; ii < Attrib::Count; ++ii)
					{
						if (0 == bx::strCmp(s_attribName[ii],name) )
						{
							m_attributes[ii] = loc;
							m_used[used++] = ii;
							break;
						}
					}

					for (uint32_t ii = 0; ii < BX_COUNTOF(s_instanceDataName); ++ii)
					{
						if (0 == bx::strCmp(s_instanceDataName[ii], name) )
						{
							m_instanceData[ii] = loc;
							instUsed = bx::max(instUsed, ii + 1);
							break;
						}
					}

				}
			}
		}

		m_used[used] = Attrib::Count;
		m_instanceData[instUsed] = UINT32_MAX;
	}

	void ProgramMtl::destroy()
	{
		m_vsh = NULL;
		m_fsh = NULL;
		if (NULL != m_computePS)
		{
			bx::deletePtr(m_computePS);
			m_computePS = NULL;
		}
	}

	void BufferMtl::create(uint32_t _size, void* _data, uint16_t _flags, uint16_t _stride, bool _vertex)
	{
		BX_UNUSED(_stride);

		m_size   = _size;
		m_flags  = _flags;
		m_vertex = _vertex;

		const uint32_t size = _vertex ? _size : bx::strideAlign(_size, 4);

		if (NULL == _data)
		{
			m_ptr = s_renderMtl->m_device->newBuffer(size, MTL::ResourceCPUCacheModeDefaultCache);
		}
		else if (size == _size)
		{
			m_ptr = s_renderMtl->m_device->newBuffer(_data, _size, MTL::ResourceCPUCacheModeDefaultCache);
		}
		else
		{
			m_ptr = s_renderMtl->m_device->newBuffer(size, MTL::ResourceCPUCacheModeDefaultCache);
			bx::memCopy(m_ptr->contents(), _data, _size);
		}

		memoryTrack(m_ptr, MemoryType::Buffer);
	}

	void BufferMtl::update(uint32_t _offset, uint32_t _size, void* _data, bool _discard)
	{
		MTL::BlitCommandEncoder* bce = s_renderMtl->getBlitCommandEncoder();

		if (!m_vertex
		&&  !_discard)
		{
			if (NULL == m_dynamic)
			{
				const uint32_t size = bx::strideAlign(m_size, 4);
				m_dynamic = (uint8_t*)bx::allocPtr(g_allocatorBlk, size);
				bx::memSet(m_dynamic + m_size, 0, size - m_size);
			}

			bx::memCopy(m_dynamic + _offset, _data, _size);

			const uint32_t start = _offset & ~3;
			const uint32_t end   = bx::strideAlign(_offset + _size, 4);

			MTL::Buffer* temp = s_renderMtl->m_device->newBuffer(
				  m_dynamic + start
				, end - start
				, MTL::ResourceCPUCacheModeDefaultCache
				);
			memoryTrack(temp, MemoryType::Staging);

			bce->copyFromBuffer(temp, 0, m_ptr, start, end - start);

			deferredRelease(temp, MemoryType::Staging);
		}
		else
		{
			MTL::Buffer* temp = s_renderMtl->m_device->newBuffer(_data, _size, MTL::ResourceCPUCacheModeDefaultCache);
			memoryTrack(temp, MemoryType::Staging);
			bce->copyFromBuffer(temp, 0, m_ptr, _offset, _size);
			deferredRelease(temp, MemoryType::Staging);
		}
	}

	void VertexBufferMtl::create(uint32_t _size, void* _data, VertexLayoutHandle _layoutHandle, uint16_t _flags)
	{
		m_layoutHandle = _layoutHandle;
		uint16_t stride = isValid(_layoutHandle)
			? s_renderMtl->m_vertexLayouts[_layoutHandle.idx].m_stride
			: 0
			;

		BufferMtl::create(_size, _data, _flags, stride, true);
	}

	void TextureMtl::clear(uint8_t _baseMip, uint8_t _numMipsArg, uint16_t _baseLayer, uint16_t _numLayersArg)
	{
		if (NULL == m_ptr)
		{
			return;
		}

		const bimg::TextureFormat::Enum tf = bimg::TextureFormat::Enum(m_textureFormat);

		const uint32_t bpp      = bimg::getBitsPerPixel(tf);
		const bool     is3D     = MTL::TextureType3D == m_ptr->textureType();
		const bool     isCube   = TextureMtl::TextureCube == m_type;
		const uint32_t numMips  = m_numMips;
		const uint32_t numSides = uint32_t(m_ptr->arrayLength() ) * (isCube ? 6 : 1);

		const uint32_t mipBeg  = bx::min<uint32_t>(_baseMip, numMips);
		const uint32_t mipEnd  = (UINT8_MAX  == _numMipsArg)   ? numMips  : bx::min<uint32_t>(numMips,  uint32_t(_baseMip)   + _numMipsArg);
		const uint32_t sideBeg = is3D ? 0 : bx::min<uint32_t>(_baseLayer, numSides);
		const uint32_t sideEnd = is3D ? 1 : ( (UINT16_MAX == _numLayersArg) ? numSides : bx::min<uint32_t>(numSides, uint32_t(_baseLayer) + _numLayersArg) );

		if (mipBeg  >= mipEnd
		||  sideBeg >= sideEnd)
		{
			return;
		}

		const uint32_t tile      = textureZeroInitTileDim(bpp);
		const uint32_t zeroPitch = tile * bpp / 8;

		MTL::Buffer* zeros = s_renderMtl->m_device->newBuffer(zeroPitch*tile, MTL::ResourceCPUCacheModeDefaultCache);
		memoryTrack(zeros, MemoryType::Staging);
		bx::memSet(zeros->contents(), 0, zeroPitch*tile);

		MTL::BlitCommandEncoder* bce = s_renderMtl->getBlitCommandEncoder();

		for (uint32_t side = sideBeg; side < sideEnd; ++side)
		{
			for (uint32_t lod = mipBeg; lod < mipEnd; ++lod)
			{
				const uint32_t mipW = bx::max<uint32_t>(1, m_width  >> lod);
				const uint32_t mipH = bx::max<uint32_t>(1, m_height >> lod);
				const uint32_t mipD = is3D ? bx::max<uint32_t>(1, m_depth >> lod) : 1;

				for (uint32_t zz = 0; zz < mipD; ++zz)
				{
					for (uint32_t yy = 0; yy < mipH; yy += tile)
					{
						const uint32_t th = bx::min<uint32_t>(tile, mipH - yy);

						for (uint32_t xx = 0; xx < mipW; xx += tile)
						{
							const uint32_t tw    = bx::min<uint32_t>(tile, mipW - xx);
							const uint32_t pitch = tw * bpp / 8;

							bce->copyFromBuffer(
								  zeros
								, 0
								, pitch
								, is3D ? pitch*th : 0
								, MTL::Size::Make(tw, th, 1)
								, m_ptr
								, side
								, lod
								, MTL::Origin::Make(xx, yy, zz)
								);
						}
					}
				}
			}
		}

		deferredRelease(zeros, MemoryType::Staging);
	}

	static MemoryType::Enum getMemoryType(uint64_t _flags)
	{
		return 0 != (_flags & BGFX_TEXTURE_RT_MASK)
			? MemoryType::RenderTarget
			: MemoryType::Texture
			;
	}

	void TextureMtl::create(const Memory* _mem, uint64_t _flags, uint8_t _skip, uint64_t _external)
	{
		bimg::ImageContainer imageContainer;

		if (bimg::imageParse(imageContainer, _mem->data, _mem->size) )
		{
			const bimg::ImageBlockInfo& blockInfo = getBlockInfo(bimg::TextureFormat::Enum(imageContainer.m_format) );
			const uint8_t startLod = bx::min<uint8_t>(_skip, imageContainer.m_numMips-1);

			bimg::TextureInfo ti;
			bimg::imageGetSize(
				  &ti
				, uint16_t(imageContainer.m_width >>startLod)
				, uint16_t(imageContainer.m_height>>startLod)
				, uint16_t(imageContainer.m_depth >>startLod)
				, imageContainer.m_cubeMap
				, 1 < imageContainer.m_numMips
				, imageContainer.m_numLayers
				, imageContainer.m_format
				);
			ti.numMips = bx::min<uint8_t>(imageContainer.m_numMips-startLod, ti.numMips);

			m_flags  = _flags;
			m_width  = ti.width;
			m_height = ti.height;
			m_depth  = ti.depth;
			m_requestedFormat  = uint8_t(imageContainer.m_format);
			m_textureFormat    = uint8_t(getViableTextureFormat(imageContainer) );
			const bool convert = m_textureFormat != m_requestedFormat;
			const uint8_t bpp  = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(m_textureFormat) );

			MTL::TextureDescriptor* desc = newTextureDescriptor();

			if (1 < ti.numLayers)
			{
				if (imageContainer.m_cubeMap)
				{
					desc->setTextureType(MTL::TextureTypeCubeArray);
					m_type = TextureCube;
				}
				else
				{
					desc->setTextureType(MTL::TextureType2DArray);
					m_type = Texture2D;
				}
			}
			else if (imageContainer.m_cubeMap)
			{
				desc->setTextureType(MTL::TextureTypeCube);
				m_type = TextureCube;
			}
			else if (isVolume(imageContainer) )
			{
				desc->setTextureType(MTL::TextureType3D);
				m_type = Texture3D;
			}
			else
			{
				desc->setTextureType(MTL::TextureType2D);
				m_type = Texture2D;
			}

			m_numMips = ti.numMips;
			const uint16_t numSides = ti.numLayers * (imageContainer.m_cubeMap ? 6 : 1);
			const bool compressed   = bimg::isCompressed(bimg::TextureFormat::Enum(m_textureFormat) );
			const bool writeOnly    = 0 != (_flags&BGFX_TEXTURE_RT_WRITE_ONLY);
			const bool computeWrite = 0 != (_flags&BGFX_TEXTURE_COMPUTE_WRITE);
			const bool renderTarget = 0 != (_flags&BGFX_TEXTURE_RT_MASK);
			const bool srgb         = 0 != (_flags&BGFX_TEXTURE_SRGB);

			BX_TRACE("Texture %3d: %s (requested: %s), layers %d, %dx%d%s RT[%c], WO[%c], CW[%c], sRGB[%c]"
				, s_renderMtl->m_textures.indexOf(*this)
				, getName( (TextureFormat::Enum)m_textureFormat)
				, getName( (TextureFormat::Enum)m_requestedFormat)
				, ti.numLayers
				, ti.width
				, ti.height
				, imageContainer.m_cubeMap ? "x6" : ""
				, renderTarget ? 'x' : ' '
				, writeOnly    ? 'x' : ' '
				, computeWrite ? 'x' : ' '
				, srgb         ? 'x' : ' '
				);

			const int32_t sampleCount = getTextureMsaaSamples(TextureFormat::Enum(m_textureFormat), _flags);

			const bool isVideoDecodeDst = 0 != (_flags & BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST);

			const TextureFormatInfo& tfi = s_textureFormat[m_textureFormat];

			MTL::PixelFormat format = MTL::PixelFormatInvalid;
			if (srgb)
			{
				format = tfi.fmtSrgb;
				BX_WARN(format != MTL::PixelFormatInvalid
					, "sRGB not supported for texture format %d"
					, m_textureFormat
					);
			}

			if (format == MTL::PixelFormatInvalid)
			{
				// not swizzled and not sRGB, or sRGB unsupported
				format = tfi.fmt;
			}

			const bool srgbMutable = true
				&& 0 != (_flags & BGFX_TEXTURE_SRGB_MUTABLE)
				&& MTL::PixelFormatInvalid != tfi.fmt
				&& MTL::PixelFormatInvalid != tfi.fmtSrgb
				;

			if (0 != (_flags & BGFX_TEXTURE_SRGB_MUTABLE)
			&&  !srgbMutable)
			{
				BX_WARN(false, "BGFX_TEXTURE_SRGB_MUTABLE is not supported for texture format %d", m_textureFormat);
				m_flags &= ~BGFX_TEXTURE_SRGB_MUTABLE;
			}

			const MTL::PixelFormat altFormat = format == tfi.fmtSrgb
				? tfi.fmt
				: tfi.fmtSrgb
				;

			desc->setPixelFormat(format);
			desc->setWidth(ti.width);
			desc->setHeight(ti.height);
			desc->setDepth(bx::max(1,imageContainer.m_depth) );
			desc->setMipmapLevelCount(ti.numMips);
			desc->setSampleCount(1);
			desc->setArrayLength(ti.numLayers);
			desc->setSwizzle(*(MTL::TextureSwizzleChannels*)&tfi.mapping);

			if (s_renderMtl->m_hasCPUCacheModesAndStorageModes)
			{
				desc->setCpuCacheMode(MTL::CPUCacheModeDefaultCache);

				desc->setStorageMode(false
					|| writeOnly
					|| bimg::isDepth(bimg::TextureFormat::Enum(m_textureFormat) )
					?     MTL::StorageModePrivate
					: (BX_ENABLED(BX_PLATFORM_IOS) || BX_ENABLED(BX_PLATFORM_VISIONOS)
						? MTL::StorageModeShared
						: MTL::StorageModeManaged
					) );

				const bool packedDepthStencil = false
					|| TextureFormat::D24S8  == TextureFormat::Enum(m_textureFormat)
					|| TextureFormat::D32FS8 == TextureFormat::Enum(m_textureFormat)
					;

				MTL::TextureUsage usage = 0
					|                 MTL::TextureUsageShaderRead
					| (computeWrite    ? MTL::TextureUsageShaderWrite     : 0)
					| (isVideoDecodeDst? MTL::TextureUsageShaderWrite     : 0)
					| (renderTarget    ? MTL::TextureUsageRenderTarget    : 0)
					| (packedDepthStencil || srgbMutable ? MTL::TextureUsagePixelFormatView : 0)
					;

				desc->setUsage(usage);
			}

			const bool aliased = true
				&& 0 != (m_flags & BGFX_TEXTURE_INTERNAL_TRANSIENT)
				&& s_renderMtl->m_transientAliasing
				&& 0 == _external
				&& !isVideoDecodeDst
				;

			if (0 != _external)
			{
				m_ptr    = (MTL::Texture*)(void*)_external;
				m_flags |= BGFX_SAMPLER_INTERNAL_SHARED;
			}
			else if (aliased)
			{
				transientInit(desc, 0);
				m_transient->altFormat   = altFormat;
				m_transient->srgbMutable = srgbMutable;
			}
			else
			{
				m_ptr = s_renderMtl->m_device->newTexture(desc);
				memoryTrack(m_ptr, getMemoryType(m_flags) );
			}

			if (srgbMutable
			&&  NULL != m_ptr)
			{
				m_ptrAlt = m_ptr->newTextureView(altFormat);
			}

			if (sampleCount > 1)
			{
				const uint32_t numSides = ti.numLayers * (imageContainer.m_cubeMap ? 6 : 1);

				desc->setTextureType(numSides > 1
					? MTL::TextureType2DMultisampleArray
					: MTL::TextureType2DMultisample
					);
				desc->setArrayLength(numSides);
				desc->setSampleCount(sampleCount);
				desc->setMipmapLevelCount(1);

				const bool transient = true
					&& 0 != (m_flags & BGFX_TEXTURE_RT_TRANSIENT)
					&& 0 == (m_flags & BGFX_TEXTURE_MSAA_SAMPLE)
					&& s_renderMtl->m_hasCPUCacheModesAndStorageModes
					&& s_renderMtl->m_hasStoreActionStoreAndMultisampleResolve
					&& s_renderMtl->m_device->supportsFamily(MTL::GPUFamilyApple1)
					;

				if (!transient)
				{
					m_flags &= ~BGFX_TEXTURE_RT_TRANSIENT;
				}

				if (s_renderMtl->m_hasCPUCacheModesAndStorageModes)
				{
					desc->setStorageMode(transient
						? MTL::StorageModeMemoryless
						: MTL::StorageModePrivate
						);
				}

				if (transient)
				{
					desc->setUsage(0
						| MTL::TextureUsageRenderTarget
						| (srgbMutable ? MTL::TextureUsagePixelFormatView : 0)
						);
				}

				if (aliased
				&&  !transient)
				{
					transientInit(desc, 1);
				}
				else
				{
					m_ptrMsaa = s_renderMtl->m_device->newTexture(desc);
					memoryTrack(m_ptrMsaa, getMemoryType(m_flags) );

					if (srgbMutable
					&&  NULL != m_ptrMsaa)
					{
						m_ptrMsaaAlt = m_ptrMsaa->newTextureView(altFormat);
					}
				}
			}

			if (sampleCount <= 1)
			{
				m_flags &= ~BGFX_TEXTURE_RT_TRANSIENT;
			}

			if (m_requestedFormat == TextureFormat::D24S8
			&&  desc->pixelFormat() == MTL::PixelFormatDepth32Float)
			{
				desc->setPixelFormat(MTL::PixelFormatStencil8);

				if (aliased)
				{
					transientInit(desc, 2);
				}
				else
				{
					m_ptrStencil = s_renderMtl->m_device->newTexture(desc);
					memoryTrack(m_ptrStencil, getMemoryType(m_flags) );
				}
			}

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

				m_videoDecoder = videoDecoderCreate(*init, s_renderMtl, s_renderMtl->m_device, uint16_t(ti.width), uint16_t(ti.height) );
				if (NULL == m_videoDecoder)
				{
					BX_TRACE("Failed to initialize hardware video decoder.");
				}

				MTL_RELEASE(desc, 0);
				return;
			}

			uint8_t* temp = NULL;
			if (convert)
			{
				temp = (uint8_t*)bx::allocPtr(g_allocatorBlk, ti.width*ti.height*ti.depth*4);
			}

			for (uint16_t side = 0; side < numSides; ++side)
			{
				uint32_t width  = ti.width;
				uint32_t height = ti.height;
				uint32_t depth  = ti.depth;

				for (uint8_t lod = 0, num = ti.numMips; lod < num; ++lod)
				{
					width  = bx::max(1u, width);
					height = bx::max(1u, height);
					depth  = bx::max(1u, depth);

					bimg::ImageMip mip;
					if (bimg::imageGetRawData(imageContainer, side, lod+startLod, _mem->data, _mem->size, mip) )
					{
						const uint8_t* data = mip.m_data;

						if (convert)
						{
							imageDecodeToBgra8(
								  temp
								, mip.m_data
								, width
								, height
								, mip.m_depth
								, width*4
								, width*4*height
								, mip.m_format
								);
							data = temp;
						}

						MTL::Region region(0, 0, 0, width, height, depth);

						uint32_t bytesPerRow   = 0;
						uint32_t bytesPerImage = 0;

						if (compressed && !convert)
						{
							if (format >= MTL::PixelFormatPVRTC_RGB_2BPP
							&&  format <= MTL::PixelFormatPVRTC_RGBA_4BPP_sRGB)
							{
								bytesPerRow   = 0;
								bytesPerImage = 0;
							}
							else
							{
								const uint32_t numBlocksX = (mip.m_width  + blockInfo.blockWidth  - 1) / blockInfo.blockWidth;
								const uint32_t numBlocksY = (mip.m_height + blockInfo.blockHeight - 1) / blockInfo.blockHeight;
								bytesPerRow   = numBlocksX * mip.m_blockSize;
								bytesPerImage = desc->textureType() == MTL::TextureType3D
									? numBlocksY * bytesPerRow
									: 0
									;
							}
						}
						else
						{
							bytesPerRow   = width * bpp / 8;
							bytesPerImage = desc->textureType() == MTL::TextureType3D
								? bytesPerRow * height
								: 0
								;
						}

						if (MTL::StorageModePrivate == m_ptr->storageMode() )
						{
							const uint32_t size = convert
								? width*height*depth*4
								: mip.m_size
								;

							MTL::Buffer* staging = s_renderMtl->m_device->newBuffer(data, size, MTL::ResourceCPUCacheModeDefaultCache);
							memoryTrack(staging, MemoryType::Staging);

							s_renderMtl->getBlitCommandEncoder()->copyFromBuffer(
								  staging
								, 0
								, bytesPerRow
								, bytesPerImage
								, MTL::Size::Make(width, height, depth)
								, m_ptr
								, side
								, lod
								, MTL::Origin::Make(0, 0, 0)
								);

							deferredRelease(staging, MemoryType::Staging);
						}
						else
						{
							m_ptr->replaceRegion(region, lod, side, data, bytesPerRow, bytesPerImage);
						}
					}

					width  >>= 1;
					height >>= 1;
					depth  >>= 1;
				}
			}

			MTL_RELEASE(desc, 0);

			if (NULL != temp)
			{
				bx::freePtr(temp);
			}
		}
	}

	void TextureMtl::destroy()
	{
		videoDecoderDestroy(m_videoDecoder);
		m_videoDecoder = NULL;

		if (NULL != m_transient)
		{
			transientRelease();

			for (uint32_t ii = 0; ii < TransientTextureMtl::kNumTextures; ++ii)
			{
				MTL_RELEASE_I(m_transient->desc[ii]);
			}

			s_renderMtl->m_transientPlaced.set(s_renderMtl->m_textures.indexOf(*this), false);
			bx::deletePtr(m_transient);
			m_transient = NULL;
		}

		if (0 == (m_flags & BGFX_SAMPLER_INTERNAL_SHARED) )
		{
			MTL_RELEASE_DEFERRED_MEMORY(m_ptr, getMemoryType(m_flags) );
		}

		MTL_RELEASE_DEFERRED_MEMORY(m_ptrMsaa, getMemoryType(m_flags) );
		MTL_RELEASE_DEFERRED_MEMORY(m_ptrStencil, getMemoryType(m_flags) );
		MTL_RELEASE_DEFERRED(m_ptrMsaaStencil);
		MTL_RELEASE_DEFERRED(m_ptrAlt);
		MTL_RELEASE_DEFERRED(m_ptrMsaaAlt);

		for (bx::HashMapT<uint64_t, MTL::Texture*>::Iterator it = m_ptrViews.begin(), itEnd = m_ptrViews.end(); it != itEnd; ++it)
		{
			MTL::Texture* view = it.getValue();
			MTL_RELEASE_DEFERRED(view);
		}
		m_ptrViews.clear();
	}

	void TextureMtl::update(uint8_t _side, uint8_t _mip, const Rect& _rect, uint16_t _z, uint16_t _depth, uint16_t _pitch, const Memory* _mem)
	{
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
				videoDecoderDecode(m_videoDecoder, *frame, m_ptr);
			}
			return;
		}

		const uint32_t bpp       = bimg::getBitsPerPixel(bimg::TextureFormat::Enum(m_textureFormat) );
		uint32_t rectpitch  = _rect.m_width*bpp/8;
		if (bimg::isCompressed(bimg::TextureFormat::Enum(m_textureFormat) ) )
		{
			if (m_ptr->pixelFormat() >= MTL::PixelFormatPVRTC_RGB_2BPP
			&&  m_ptr->pixelFormat() <= MTL::PixelFormatPVRTC_RGBA_4BPP_sRGB)
			{
				rectpitch   = 0;
			}
			else
			{
				const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(m_textureFormat) );
				const uint32_t blockW     = blockInfo.blockWidth;
				const uint32_t numBlocksX = bx::max<uint32_t>(1, (_rect.m_width + blockW - 1) / blockW);
				rectpitch = numBlocksX*blockInfo.blockSize;
			}
		}
		const bool convert = m_textureFormat != m_requestedFormat;

		const uint32_t srcpitch  = (UINT16_MAX == _pitch || convert) ? rectpitch : _pitch;
		const uint32_t slice     = ( (m_type == Texture3D) ? 0 : _side + _z * (m_type == TextureCube ? 6 : 1) );
		const uint16_t zz        = (m_type == Texture3D) ? _z : 0 ;

		const uint32_t mipWidth  = bx::max(1u, uint32_t(m_width)  >> _mip);
		const uint32_t mipHeight = bx::max(1u, uint32_t(m_height) >> _mip);
		const uint32_t width     = bx::min<uint32_t>(_rect.m_width,  mipWidth);
		const uint32_t height    = bx::min<uint32_t>(_rect.m_height, mipHeight);

		uint8_t* data = _mem->data;
		uint8_t* temp = NULL;

		if (convert)
		{
			temp = (uint8_t*)bx::allocPtr(g_allocatorBlk, rectpitch*_rect.m_height*_depth);
			imageDecodeToBgra8(
				  temp
				, data
				, _rect.m_width
				, _rect.m_height
				, _depth
				, srcpitch
				, srcpitch*_rect.m_height
				, bimg::TextureFormat::Enum(m_requestedFormat)
				);
			data = temp;
		}

		if (NULL != s_renderMtl->m_renderCommandEncoder)
		{
			s_renderMtl->m_cmd.finish(true);

			MTL::Region region(_rect.m_x, _rect.m_y, zz, width, height, _depth);

			m_ptr->replaceRegion(region, _mip, slice, data, srcpitch, srcpitch * _rect.m_height);
		}
		else
		{
			MTL::BlitCommandEncoder* bce = s_renderMtl->getBlitCommandEncoder();

			MTL::TextureDescriptor* desc = newTextureDescriptor();
			desc->setTextureType(_depth > 1 ? MTL::TextureType3D : MTL::TextureType2D);
			desc->setPixelFormat(m_ptr->pixelFormat() );
			desc->setWidth(width);
			desc->setHeight(height);
			desc->setDepth(_depth);
			desc->setMipmapLevelCount(1);
			desc->setSampleCount(1);
			desc->setArrayLength(1);

			if (s_renderMtl->m_hasCPUCacheModesAndStorageModes)
			{
				desc->setCpuCacheMode(MTL::CPUCacheModeDefaultCache);
				desc->setStorageMode(BX_ENABLED(BX_PLATFORM_IOS) || BX_ENABLED(BX_PLATFORM_VISIONOS)
					? MTL::StorageModeShared
					: MTL::StorageModeManaged)
					;
				desc->setUsage(MTL::TextureUsage(0) );
			}

			MTL::Texture* tempTexture = s_renderMtl->m_device->newTexture(desc);
			memoryTrack(tempTexture, MemoryType::Staging);

			MTL::Region region(0, 0, 0, width, height, _depth);

			tempTexture->replaceRegion(region, 0, 0, data, srcpitch, srcpitch * _rect.m_height);

			bce->copyFromTexture(
				  tempTexture
				, 0
				, 0
				, MTL::Origin::Make(0,0,0)
				, MTL::Size::Make(width, height, _depth)
				, m_ptr
				, slice
				, _mip
				, MTL::Origin::Make(_rect.m_x, _rect.m_y, zz)
				);

			MTL_RELEASE(desc, 0);
			MTL_RELEASE_DEFERRED_MEMORY(tempTexture, MemoryType::Staging);
		}

		if (NULL != temp)
		{
			bx::freePtr(temp);
		}
	}

	MTL::Texture* TextureMtl::getMultisampleView(uint32_t _flags) const
	{
		if (NULL == m_ptrMsaa
		||  0 == (m_flags & BGFX_TEXTURE_MSAA_SAMPLE) )
		{
			return NULL;
		}

		return useAltFormat(_flags, BGFX_SAMPLER_SRGB) && NULL != m_ptrMsaaAlt
			? m_ptrMsaaAlt
			: m_ptrMsaa
			;
	}

	MTL::Texture* TextureMtl::getMultisampleStencilView()
	{
		if (NULL == m_ptrMsaa
		||  0 == (m_flags & BGFX_TEXTURE_MSAA_SAMPLE) )
		{
			return NULL;
		}

		if (NULL != m_ptrMsaaStencil)
		{
			return m_ptrMsaaStencil;
		}

		MTL::PixelFormat format;
		switch (m_ptrMsaa->pixelFormat() )
		{
		case MTL::PixelFormatDepth32Float_Stencil8: format = MTL::PixelFormatX32_Stencil8; break;
		case MTL::PixelFormatDepth24Unorm_Stencil8: format = MTL::PixelFormatX24_Stencil8; break;
		case MTL::PixelFormatStencil8:              return m_ptrMsaa;
		default:                                    return NULL;
		}

		m_ptrMsaaStencil = m_ptrMsaa->newTextureView(format);
		return m_ptrMsaaStencil;
	}

	MTL::Texture* TextureMtl::getSampledView(uint8_t _textureType, uint32_t _flags, uint16_t _firstLayer, uint16_t _numLayers, uint8_t _firstMip, uint8_t _numMips, bool _stencil)
	{
		if (MTL::TextureType2DMultisample      == _textureType
		||  MTL::TextureType2DMultisampleArray == _textureType)
		{
			MTL::Texture* ptr = _stencil
				? getMultisampleStencilView()
				: getMultisampleView(_flags)
				;

			if (NULL != ptr)
			{
				return ptr;
			}
		}

		return getTextureView(_firstLayer, _numLayers, _firstMip, _numMips, _stencil, useAltFormat(_flags, BGFX_SAMPLER_SRGB), _textureType);
	}

	void TextureMtl::commit(uint8_t _stage, bool _vertex, bool _fragment, uint32_t _flags, uint8_t _mip, uint16_t _firstLayer, uint16_t _numLayers, uint8_t _firstMip, uint8_t _numMips, uint8_t _lodMin, uint8_t _lodMax, uint8_t _textureType)
	{
		if (!_vertex
		&&  !_fragment)
		{
			return;
		}

		const uint32_t flags = 0 == (BGFX_SAMPLER_INTERNAL_DEFAULT & _flags)
			? _flags
			: uint32_t(m_flags)
			;
		const bool sampleStencil = 0 != (flags & BGFX_SAMPLER_SAMPLE_STENCIL);

		MTL::Texture* ptr = _mip != UINT8_MAX
			? getTextureImage(_mip, _firstLayer, _numLayers)
			: getSampledView(_textureType, flags, _firstLayer, _numLayers, _firstMip, _numMips, sampleStencil)
			;

		if (_vertex)
		{
			s_renderMtl->m_renderCommandEncoder->setVertexTexture(ptr, _stage);
			s_renderMtl->m_renderCommandEncoder->setVertexSamplerState(
				  s_renderMtl->getSamplerState(flags, _lodMin, _lodMax)
				, _stage
				);
		}

		if (_fragment)
		{
			s_renderMtl->m_renderCommandEncoder->setFragmentTexture(ptr, _stage);
			s_renderMtl->m_renderCommandEncoder->setFragmentSamplerState(
				  s_renderMtl->getSamplerState(flags, _lodMin, _lodMax)
				, _stage
				);
		}
	}

	bool TextureMtl::useAltFormat(uint32_t _flags, uint32_t _bit) const
	{
		const bool hasAlt = NULL != m_transient
			? m_transient->srgbMutable
			: NULL != m_ptrAlt
			;

		if (!hasAlt)
		{
			return false;
		}

		const bool srgb = getPixelFormat() == s_textureFormat[m_textureFormat].fmtSrgb;
		return srgb != (0 != (_flags & _bit) );
	}

	MTL::PixelFormat TextureMtl::getPixelFormat() const
	{
		return NULL != m_transient
			? m_transient->desc[0]->pixelFormat()
			: m_ptr->pixelFormat()
			;
	}

	MTL::PixelFormat TextureMtl::getStencilPixelFormat() const
	{
		if (NULL != m_transient)
		{
			return NULL != m_transient->desc[2]
				? m_transient->desc[2]->pixelFormat()
				: MTL::PixelFormatInvalid
				;
		}

		return NULL != m_ptrStencil
			? m_ptrStencil->pixelFormat()
			: MTL::PixelFormatInvalid
			;
	}

	MTL::PixelFormat TextureMtl::getAttachmentPixelFormat(uint8_t _flags) const
	{
		if (!useAltFormat(_flags, BGFX_ATTACHMENT_SRGB) )
		{
			return getPixelFormat();
		}

		return NULL != m_transient
			? m_transient->altFormat
			: m_ptrAlt->pixelFormat()
			;
	}

	MTL::Texture* TextureMtl::getTextureView(uint16_t _firstLayer, uint16_t _numLayers, uint8_t _firstMip, uint8_t _numMips, bool _stencil, bool _alt, uint8_t _textureType)
	{
		MTL::Texture* ptr = _stencil && NULL != m_ptrStencil
			? m_ptrStencil
			: m_ptr
			;

		if (NULL == ptr)
		{
			return NULL;
		}

		const bool alt = _alt
			&& !_stencil
			&& NULL != m_ptrAlt
			;

		MTL::PixelFormat format = alt
			? m_ptrAlt->pixelFormat()
			: ptr->pixelFormat()
			;

		const bool swizzleDepth = !_stencil
			&& (false
				|| MTL::PixelFormatDepth16Unorm          == format
				|| MTL::PixelFormatDepth32Float          == format
				|| MTL::PixelFormatDepth24Unorm_Stencil8 == format
				|| MTL::PixelFormatDepth32Float_Stencil8 == format
				)
			;

		if (_stencil
		&&  ptr == m_ptr)
		{
			if (MTL::PixelFormatDepth32Float_Stencil8 == format)
			{
				format = (MTL::PixelFormat)MTL::PixelFormatX32_Stencil8;
			}
			else if (MTL::PixelFormatDepth24Unorm_Stencil8 == format)
			{
				format = (MTL::PixelFormat)MTL::PixelFormatX24_Stencil8;
			}
		}

		const bool     isCube      = TextureCube == m_type;
		const bool     wants2D     = MTL::TextureType2D   == _textureType || MTL::TextureType2DArray   == _textureType;
		const bool     wantsCube   = MTL::TextureTypeCube == _textureType || MTL::TextureTypeCubeArray == _textureType;

		const bool     facesAsLayers = isCube && wants2D;
		const uint32_t rangeScale  = isCube && !facesAsLayers ? 6 : 1;
		const uint32_t totalUnits  = uint32_t(ptr->arrayLength() ) * (facesAsLayers ? 6 : 1);
		const uint32_t totalLayers = totalUnits * rangeScale;

		const uint8_t  firstMip   = bx::min<uint8_t>(_firstMip, uint8_t(m_numMips - 1) );
		const uint8_t  numMips    = bx::min<uint8_t>(_numMips,  uint8_t(m_numMips - firstMip) );
		const uint32_t firstUnit  = bx::min<uint32_t>(_firstLayer, totalUnits - 1);
		const uint32_t numUnits   = bx::min<uint32_t>(_numLayers,  totalUnits - firstUnit);
		const uint32_t firstLayer = firstUnit * rangeScale;
		const uint32_t numLayers  = numUnits  * rangeScale;

		MTL::TextureType type = ptr->textureType();

		if (facesAsLayers)
		{
			type = 1 == numLayers && MTL::TextureType2D == _textureType
				? (MTL::TextureType)MTL::TextureType2D
				: (MTL::TextureType)MTL::TextureType2DArray
				;
		}
		else if (isCube)
		{
			type = 1 == numUnits
				? (MTL::TextureType)MTL::TextureTypeCube
				: (MTL::TextureType)MTL::TextureTypeCubeArray
				;
		}
		else if (MTL::TextureType2DArray == type
		     &&  1 == numLayers)
		{
			type = (MTL::TextureType)MTL::TextureType2D;
		}

		const bool arrayOf2D   = MTL::TextureType2D   == type || MTL::TextureType2DArray   == type;
		const bool arrayOfCube = MTL::TextureTypeCube == type || MTL::TextureTypeCubeArray == type;

		if ( (arrayOf2D   && wants2D   && (MTL::TextureType2DArray   == _textureType || 1 == numLayers) )
		||   (arrayOfCube && wantsCube && (MTL::TextureTypeCubeArray == _textureType || 1 == numUnits ) ) )
		{
			type = MTL::TextureType(_textureType);
		}

		const bool fullRange = 0 == firstMip
			&& 0 == firstLayer
			&& numMips   >= m_numMips
			&& numLayers >= totalLayers
			&& type == ptr->textureType()
			;

		if (fullRange
		&&  !swizzleDepth
		&&  format == ptr->pixelFormat() )
		{
			return ptr;
		}

		if (fullRange
		&&  alt)
		{
			return m_ptrAlt;
		}

		const uint64_t key = 0
			| uint64_t(firstMip)
			| (uint64_t(numMips)    <<  8)
			| (uint64_t(firstLayer) << 16)
			| (uint64_t(numLayers)  << 32)
			| (uint64_t(type)       << 48)
			| (uint64_t(alt)        << 62)
			| (uint64_t(_stencil)   << 63)
			;

		MTL::Texture* const* found = m_ptrViews.find(key);
		if (NULL != found)
		{
			return *found;
		}

		MTL::Texture* view = swizzleDepth
			? ptr->newTextureView(
				  format
				, type
				, NS::Range::Make(firstMip, numMips)
				, NS::Range::Make(firstLayer, numLayers)
				, MTL::TextureSwizzleChannels(MTL::TextureSwizzleRed, MTL::TextureSwizzleZero, MTL::TextureSwizzleZero, MTL::TextureSwizzleOne)
				)
			: ptr->newTextureView(
				  format
				, type
				, NS::Range::Make(firstMip, numMips)
				, NS::Range::Make(firstLayer, numLayers)
				)
			;
		m_ptrViews.add(key, view);

		return view;
	}

	MTL::Texture* TextureMtl::getTextureImage(uint8_t _mip, uint16_t _firstLayer, uint16_t _numLayers)
	{
		if (NULL == m_ptr)
		{
			return NULL;
		}

		const bool     isCube      = TextureCube == m_type;
		const bool     is3D        = MTL::TextureType3D == m_ptr->textureType();
		const uint32_t totalLayers = uint32_t(m_ptr->arrayLength() ) * (isCube ? 6 : 1);

		const uint32_t firstMip   = bx::min<uint32_t>(_mip, bx::max<uint8_t>(m_numMips, 1) - 1);
		const uint32_t firstLayer = bx::min<uint32_t>(_firstLayer, totalLayers - 1);
		const uint32_t numLayers  = UINT16_MAX == _numLayers
			? totalLayers - firstLayer
			: bx::min<uint32_t>(_numLayers, totalLayers - firstLayer)
			;

		const MTL::TextureType type = is3D
			? (MTL::TextureType)MTL::TextureType3D
			: isCube || 1 < totalLayers || UINT16_MAX != _numLayers
			? (MTL::TextureType)MTL::TextureType2DArray
			: (MTL::TextureType)MTL::TextureType2D
			;

		const uint64_t key = 0
			| uint64_t(firstMip)
			| (uint64_t(1)          <<  8) // numMips
			| (uint64_t(firstLayer) << 16)
			| (uint64_t(numLayers)  << 32)
			| (uint64_t(1)          << 62) // image, so it can't collide with a sampled view
			;

		MTL::Texture* const* found = m_ptrViews.find(key);
		if (NULL != found)
		{
			return *found;
		}

		MTL::Texture* view = m_ptr->newTextureView(
			  m_ptr->pixelFormat()
			, type
			, NS::Range::Make(firstMip, 1)
			, NS::Range::Make(firstLayer, numLayers)
			);
		m_ptrViews.add(key, view);

		return view;
	}

	SwapChainMtl::~SwapChainMtl()
	{
		releaseTransparent();
		releaseColorSpace();

		MTL_RELEASE(m_metalLayer, 2);
		MTL_RELEASE_DEFERRED(m_drawable);

		MTL_RELEASE_DEFERRED(m_drawableTexture);
		MTL_RELEASE_DEFERRED_MEMORY(m_screenshotTarget, MemoryType::Staging);

		releaseBackBuffer();
	}

	static bool isWindowOccluded(void* _nwh)
	{
#if BX_PLATFORM_OSX
		if (NULL == _nwh)
		{
			return false;
		}

		Class nsWindowClass = objc_lookUpClass("NSWindow");
		Class nsViewClass   = objc_lookUpClass("NSView");

		void* nsWindow = NULL;

		if (NULL != nsWindowClass
		&&  MtlObjAccess::send<bool>(_nwh, sel_registerName("isKindOfClass:"), nsWindowClass) )
		{
			nsWindow = _nwh;
		}
		else if (NULL != nsViewClass
		     &&  MtlObjAccess::send<bool>(_nwh, sel_registerName("isKindOfClass:"), nsViewClass) )
		{
			nsWindow = MtlObjAccess::send<void*>(_nwh, sel_registerName("window") );
		}

		if (NULL == nsWindow)
		{
			return false;
		}

		const uintptr_t occlusionState = MtlObjAccess::send<uintptr_t>(nsWindow, sel_registerName("occlusionState") );

		return 0 == (occlusionState & (uintptr_t(1) << 1) );
#else
		return false;
#endif // BX_PLATFORM_OSX
	}

#if BX_PLATFORM_OSX
	static void setWindowTransparent(void* _nwh, bool _transparent)
	{
		if (NULL == _nwh
		||  !MtlObjAccess::send<bool>(_nwh, sel_registerName("isKindOfClass:"), objc_lookUpClass("NSWindow") ) )
		{
			return;
		}

		if (_transparent)
		{
			retain( (NS::Object*)_nwh);
		}

		void (^setTransparent)(void) =
		^{
			Class nsColorClass = objc_lookUpClass("NSColor");

			MtlObjAccess::send<void>(_nwh, sel_registerName("setOpaque:"), !_transparent);
			MtlObjAccess::send<void>(_nwh, sel_registerName("setBackgroundColor:"), MtlObjAccess::send<void*>(
				  nsColorClass
				, sel_registerName(_transparent ? "clearColor" : "windowBackgroundColor")
				) );

			if (!_transparent)
			{
				release( (NS::Object*)_nwh);
			}
		};

		if (MtlObjAccess::send<bool>(objc_lookUpClass("NSThread"), sel_registerName("isMainThread") ) )
		{
			setTransparent();
		}
		else
		{
			CFRunLoopRef mainRunLoop = CFRunLoopGetMain();
			CFRunLoopPerformBlock(mainRunLoop, kCFRunLoopCommonModes, setTransparent);
			CFRunLoopWakeUp(mainRunLoop);
		}
	}
#endif // BX_PLATFORM_OSX

	void SwapChainMtl::releaseTransparent()
	{
		if (!m_transparent)
		{
			return;
		}

		m_transparent = false;

		if (NULL != m_metalLayer)
		{
			MtlObjAccess::send<void>(m_metalLayer, sel_registerName("setOpaque:"), true);
		}

#if BX_PLATFORM_OSX
		setWindowTransparent(m_nwh, false);
#endif // BX_PLATFORM_OSX
	}

	void SwapChainMtl::releaseColorSpace()
	{
		if (ColorSpace::Count == m_colorSpace)
		{
			return;
		}

		m_colorSpace = ColorSpace::Count;

		if (NULL != m_metalLayer)
		{
			if (__builtin_available(macOS 11.0, iOS 16.0, tvOS 16.0, macCatalyst 16.0, VISION_OS_MINIMUM *) )
			{
				MtlObjAccess::send<void>(m_metalLayer, sel_registerName("setColorspace:"), (CGColorSpaceRef)NULL);
				MtlObjAccess::send<void>(m_metalLayer, sel_registerName("setWantsExtendedDynamicRangeContent:"), false);
			}
		}
	}

	void SwapChainMtl::init(void* _nwh)
	{
		releaseTransparent();
		releaseColorSpace();

		{
			MTL_RELEASE(m_metalLayer, 2);

			Class mtkViewClass = objc_lookUpClass("MTKView");
			if (NULL != mtkViewClass)
			{
				if (NULL != _nwh
				&&  MtlObjAccess::send<bool>(_nwh, sel_registerName("isKindOfClass:"), mtkViewClass) )
				{
					m_metalLayer = (CA::MetalLayer*)MtlObjAccess::send<void*>(_nwh, sel_registerName("layer") );
				}
			}

			Class caMetalLayerClass = objc_lookUpClass("CAMetalLayer");
			if (NULL != caMetalLayerClass)
			{
				if (NULL == m_metalLayer)
#	if BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS
				{
					CA::MetalLayer* metalLayer = (CA::MetalLayer*)_nwh;

					if (NULL == metalLayer
					||  !MtlObjAccess::send<bool>(metalLayer, sel_registerName("isKindOfClass:"), caMetalLayerClass) )
					{
						BX_WARN(false, "Unable to create Metal device. Please set platform data window to a CAMetalLayer");
						return;
					}

					m_metalLayer = metalLayer;
				}
#	elif BX_PLATFORM_OSX
				{
					if (MtlObjAccess::send<bool>(_nwh, sel_registerName("isKindOfClass:"), caMetalLayerClass) )
					{
						m_metalLayer = (CA::MetalLayer*)_nwh;
					}
					else
					{
						void* contentView = NULL;

						Class nsViewClass   = objc_lookUpClass("NSView");
						Class nsWindowClass = objc_lookUpClass("NSWindow");

						if (MtlObjAccess::send<bool>(_nwh, sel_registerName("isKindOfClass:"), nsViewClass) )
						{
							contentView = _nwh;
						}
						else if (MtlObjAccess::send<bool>(_nwh, sel_registerName("isKindOfClass:"), nsWindowClass) )
						{
							contentView = MtlObjAccess::send<void*>(_nwh, sel_registerName("contentView") );
						}
						else
						{
							BX_WARN(0, "Unable to create Metal device. Please set platform data window to an NSWindow, NSView, or CAMetalLayer");
							return;
						}

						void (^setLayer)(void) =
						^{
							void* layer = MtlObjAccess::send<void*>(contentView, sel_registerName("layer") );

							if(NULL != layer && MtlObjAccess::send<bool>(layer, sel_registerName("isKindOfClass:"), caMetalLayerClass) )
							{
								m_metalLayer = (CA::MetalLayer*)layer;
							}
							else
							{
								MtlObjAccess::send<void>(contentView, sel_registerName("setWantsLayer:"), true);
								m_metalLayer = CA::MetalLayer::layer();
								MtlObjAccess::send<void>(contentView, sel_registerName("setLayer:"), m_metalLayer);
							}
						};

						Class nsThreadClass = objc_lookUpClass("NSThread");
						if (MtlObjAccess::send<bool>(nsThreadClass, sel_registerName("isMainThread") ) )
						{
							setLayer();
						}
						else
						{
							bx::Semaphore semaphore;
							bx::Semaphore* psemaphore = &semaphore;

							Class nsRunLoopClass = objc_lookUpClass("NSRunLoop");
							void* mainRunLoop = MtlObjAccess::send<void*>(nsRunLoopClass, sel_registerName("mainRunLoop") );
							CFRunLoopRef cfRunLoop = MtlObjAccess::send<CFRunLoopRef>(mainRunLoop, sel_registerName("getCFRunLoop") );

							CFRunLoopPerformBlock(cfRunLoop, kCFRunLoopCommonModes,
							^{
								setLayer();
								psemaphore->post();
							});

							semaphore.wait();
						}
					}
				}
#	endif // BX_PLATFORM_*
			}

			if (NULL == m_metalLayer)
			{
				BX_WARN(NULL != s_renderMtl->m_device, "Unable to create Metal device.");
				return;
			}

			m_metalLayer->setDevice(s_renderMtl->m_device);
			MtlObjAccess::send<void>(m_metalLayer, sel_registerName("setMagnificationFilter:"), nsstr("nearest") );

			retain(m_metalLayer);
		}

		m_nwh = _nwh;
	}

	void SwapChainMtl::releaseBackBuffer()
	{
		if (m_borrowedDepth)
		{
			m_backBufferDepth   = NULL;
			m_backBufferStencil = NULL;
			m_borrowedDepth     = false;
		}
		else
		{
			if (m_backBufferStencil == m_backBufferDepth)
			{
				MTL_RELEASE_DEFERRED(m_backBufferStencil);
			}
			else
			{
				MTL_RELEASE_DEFERRED_MEMORY(m_backBufferStencil, MemoryType::SwapChain);
			}

			MTL_RELEASE_DEFERRED_MEMORY(m_backBufferDepth, MemoryType::SwapChain);
		}

		MTL_RELEASE_DEFERRED_MEMORY(m_backBufferColorMsaa, MemoryType::SwapChain);

		if (0 != m_backBufferMemory)
		{
			s_renderMtl->m_memoryUsed[MemoryType::SwapChain] -= m_backBufferMemory;
			m_backBufferMemory = 0;
		}
	}

	uint32_t SwapChainMtl::resize(const SwapChain& _desc)
	{
		releaseBackBuffer();

		const uint32_t maxFrameLatency = _desc.maxFrameLatency;
		const TextureFormat::Enum formatColor        = _desc.formatColor;
		const TextureFormat::Enum formatDepthStencil = _desc.formatDepthStencil;

		m_colorFormat = formatColor;

		const int32_t sampleCount = s_msaa[(_desc.flags & BGFX_SWAP_CHAIN_MSAA_MASK)>>BGFX_SWAP_CHAIN_MSAA_SHIFT];

#if BX_PLATFORM_OSX
#	if __MAC_OS_X_VERSION_MAX_ALLOWED >= 101300
		if (s_renderMtl->m_hasVSync)
		{
			m_metalLayer->setDisplaySyncEnabled(!!(s_renderMtl->m_reset & BGFX_RESET_VSYNC) );
		}

		if (s_renderMtl->m_hasMaximumDrawableCount)
		{
			m_metalLayer->setMaximumDrawableCount(bx::clamp<uint32_t>(
				  maxFrameLatency != 0 ? maxFrameLatency : BGFX_CONFIG_MAX_FRAME_LATENCY
				, 2
				, 3
				) );
		}
#	endif // __MAC_OS_X_VERSION_MAX_ALLOWED >= 101300
#endif // BX_PLATFORM_OSX

		{
			m_metalLayer->setDrawableSize(CGSizeMake(_desc.width, _desc.height) );
			m_metalLayer->setPixelFormat( (MTL::PixelFormat)( (_desc.flags & BGFX_SWAP_CHAIN_SRGB_BACKBUFFER)
				? s_textureFormat[formatColor].fmtSrgb
				: s_textureFormat[formatColor].fmt) )
				;

			const ColorSpace::Enum colorSpace = getColorSpace(_desc);

			if (colorSpace != m_colorSpace)
			{
				if (__builtin_available(macOS 11.0, iOS 16.0, tvOS 16.0, macCatalyst 16.0, VISION_OS_MINIMUM *) )
				{
					CFStringRef colorSpaceName = NULL;

					switch (colorSpace)
					{
					case ColorSpace::Srgb:      colorSpaceName = kCGColorSpaceSRGB;               break;
					case ColorSpace::DisplayP3: colorSpaceName = kCGColorSpaceDisplayP3;          break;
					case ColorSpace::ScRgb:     colorSpaceName = kCGColorSpaceExtendedLinearSRGB; break;
					case ColorSpace::Bt2100Pq:  colorSpaceName = kCGColorSpaceITUR_2100_PQ;       break;
					case ColorSpace::Bt2100Hlg: colorSpaceName = kCGColorSpaceITUR_2100_HLG;      break;
					default:                                                                      break;
					}

					CGColorSpaceRef cgColorSpace = NULL != colorSpaceName
						? CGColorSpaceCreateWithName(colorSpaceName)
						: NULL
						;

					MtlObjAccess::send<void>(m_metalLayer, sel_registerName("setColorspace:"), cgColorSpace);
					MtlObjAccess::send<void>(m_metalLayer, sel_registerName("setWantsExtendedDynamicRangeContent:"), isHdr(colorSpace) );

					CGColorSpaceRelease(cgColorSpace);
				}

				m_colorSpace = colorSpace;
			}

			const bool transparent = 0 != (_desc.flags & BGFX_SWAP_CHAIN_TRANSPARENT_BACKBUFFER);

			MtlObjAccess::send<void>(m_metalLayer, sel_registerName("setOpaque:"), !transparent);

			if (transparent != m_transparent)
			{
				m_transparent = transparent;

#if BX_PLATFORM_OSX
				setWindowTransparent(m_nwh, transparent);
#endif // BX_PLATFORM_OSX
			}

			const CGSize actualSize = m_metalLayer->drawableSize();
			BX_WARN(true
				&& uint32_t(actualSize.width)  == _desc.width
				&& uint32_t(actualSize.height) == _desc.height
				, "CAMetalLayer drawableSize is %ux%u after requesting %ux%u. "
				  "The host layer (MTKView? with autoReizeDrawable=YES) "
				  "is overriding the size requested via bgfx::init/reset. "
				  "Either disable host auto-resizable, or pass the post-layout "
				  "drawable size to bgfx."
				, uint32_t(actualSize.width)
				, uint32_t(actualSize.height)
				, _desc.width
				, _desc.height
				);

			if (s_renderMtl->m_hasMaximumDrawableCount
			&&  s_renderMtl->m_hasCurrentAllocatedSize)
			{
				m_backBufferMemory = int64_t(m_metalLayer->maximumDrawableCount() )
					* int64_t(actualSize.width)
					* int64_t(actualSize.height)
					* bimg::getBitsPerPixel(bimg::TextureFormat::Enum(formatColor) )
					/ 8
					;
				s_renderMtl->m_memoryUsed[MemoryType::SwapChain] += m_backBufferMemory;
			}
		}

		MTL::TextureDescriptor* desc = newTextureDescriptor();

		desc->setTextureType(sampleCount > 1
			? MTL::TextureType2DMultisample
			: MTL::TextureType2D)
			;

		desc->setWidth(_desc.width);
		desc->setHeight(_desc.height);
		desc->setDepth(1);
		desc->setMipmapLevelCount(1);
		desc->setSampleCount(sampleCount);
		desc->setArrayLength(1);
		MTL::TextureSwizzleChannels defaultSwizzle(MTL::TextureSwizzleRed, MTL::TextureSwizzleGreen, MTL::TextureSwizzleBlue, MTL::TextureSwizzleAlpha);
		desc->setSwizzle(defaultSwizzle);

		if (s_renderMtl->m_hasCPUCacheModesAndStorageModes)
		{
			desc->setCpuCacheMode(MTL::CPUCacheModeDefaultCache);
			desc->setStorageMode(MTL::StorageModePrivate);
			desc->setUsage(MTL::TextureUsageRenderTarget);
		}

		if (isValid(_desc.depth) )
		{
			const TextureMtl& depth = s_renderMtl->m_textures[_desc.depth.idx];

			m_backBufferDepth   = depth.m_ptr;
			m_backBufferStencil = NULL != depth.m_ptrStencil
				? depth.m_ptrStencil
				: depth.m_ptr
				;
			m_borrowedDepth = true;
		}
		else if (bimg::isDepth(bimg::TextureFormat::Enum(formatDepthStencil) ) )
		{
			const MTL::PixelFormat depthFormat = s_textureFormat[formatDepthStencil].fmt;

			{
				desc->setPixelFormat(depthFormat);
				m_backBufferDepth = s_renderMtl->m_device->newTexture(desc);
				memoryTrack(m_backBufferDepth, MemoryType::SwapChain);
			}

			if (MTL::PixelFormatDepth24Unorm_Stencil8 == depthFormat
			||  MTL::PixelFormatDepth32Float_Stencil8 == depthFormat)
			{
				m_backBufferDepth->setLabel(nsstr("SwapChain BackBuffer Depth/Stencil") );

				m_backBufferStencil = m_backBufferDepth;
				retain(m_backBufferStencil);
			}
			else
			{
				m_backBufferDepth->setLabel(nsstr("SwapChain BackBuffer Depth") );

				desc->setPixelFormat(MTL::PixelFormatStencil8);

				m_backBufferStencil = s_renderMtl->m_device->newTexture(desc);
				memoryTrack(m_backBufferStencil, MemoryType::SwapChain);
				m_backBufferStencil->setLabel(nsstr("SwapChain BackBuffer Stencil") );
			}
		}

		if (sampleCount > 1)
		{
			desc->setPixelFormat(m_metalLayer->pixelFormat() );
			m_backBufferColorMsaa = s_renderMtl->m_device->newTexture(desc);
			memoryTrack(m_backBufferColorMsaa, MemoryType::SwapChain);
			m_backBufferColorMsaa->setLabel(nsstr("SwapChain BackBuffer Color MSAA") );
		}

		MTL_RELEASE(desc, 0);

		bx::HashMurmur3 murmur;
		murmur.begin();
		murmur.add(1);
		murmur.add(m_metalLayer->pixelFormat() );
		murmur.add(formatColor);
		murmur.add(formatDepthStencil);
		murmur.add(NULL != m_backBufferDepth   ? m_backBufferDepth->pixelFormat()   : MTL::PixelFormatInvalid);
		murmur.add(NULL != m_backBufferStencil ? m_backBufferStencil->pixelFormat() : MTL::PixelFormatInvalid);
		murmur.add(sampleCount);

		return murmur.end();
	}

	MTL::Texture* SwapChainMtl::currentDrawableTexture()
	{
		if (NULL == m_drawableTexture)
		{
			const bool occluded = isWindowOccluded(m_nwh);

			m_drawable = occluded ? NULL : m_metalLayer->nextDrawable();

			if (m_drawable != NULL)
			{
				m_drawableTexture = m_drawable->texture();
				retain(m_drawable); // keep alive to be usable at 'flip'
				retain(m_drawableTexture);
			}
			else
			{
				MTL::TextureDescriptor* desc = newTextureDescriptor();
				desc->setTextureType(MTL::TextureType2D);

				desc->setPixelFormat(m_metalLayer->pixelFormat() );
				desc->setWidth(m_metalLayer->drawableSize().width);
				desc->setHeight(m_metalLayer->drawableSize().height);

				desc->setDepth(1);
				desc->setMipmapLevelCount(1);
				desc->setSampleCount(1);
				desc->setArrayLength(1);

				if (s_renderMtl->m_hasCPUCacheModesAndStorageModes)
				{
					desc->setCpuCacheMode(MTL::CPUCacheModeDefaultCache);
					desc->setStorageMode(BX_ENABLED(BX_PLATFORM_IOS) || BX_ENABLED(BX_PLATFORM_VISIONOS)
						? MTL::StorageModeShared
						: MTL::StorageModeManaged)
						;

					desc->setUsage(MTL::TextureUsageRenderTarget);
				}

				m_drawableTexture = s_renderMtl->m_device->newTexture(desc);
				MTL_CHECK_REFCOUNT(m_drawableTexture, 1);
				MTL_RELEASE(desc, 0);
			}
		}

		return m_drawableTexture;
	}

	void FrameBufferMtl::create(uint8_t _num, const Attachment* _attachment)
	{
		m_swapChain = NULL;
		m_denseIdx  = UINT16_MAX;
		m_num       = 0;
		m_width     = 0;
		m_height    = 0;

		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			const Attachment& at = _attachment[ii];
			TextureHandle handle = at.handle;

			if (isValid(handle) )
			{
				const TextureMtl& texture = s_renderMtl->m_textures[handle.idx];

				if (0 == m_width)
				{
					m_width  = bx::max<uint32_t>(texture.m_width  >> at.mip, 1);
					m_height = bx::max<uint32_t>(texture.m_height >> at.mip, 1);
				}

				if (bimg::isDepth(bimg::TextureFormat::Enum(texture.m_textureFormat) ) )
				{
					m_depthHandle = handle;
					m_depthAttachment = at;
				}
				else
				{
					m_colorHandle[m_num] = handle;
					m_colorAttachment[m_num] = at;
					m_num++;
				}
			}
		}

		bx::HashMurmur3 murmur;
		murmur.begin();
		murmur.add(m_num);

		for (uint32_t ii = 0; ii < m_num; ++ii)
		{
			const TextureMtl& texture = s_renderMtl->m_textures[m_colorHandle[ii].idx];
			murmur.add(uint32_t(texture.getAttachmentPixelFormat(m_colorAttachment[ii].flags) ) );
		}

		if (!isValid(m_depthHandle) )
		{
			murmur.add(uint32_t(MTL::PixelFormatInvalid) );
			murmur.add(uint32_t(MTL::PixelFormatInvalid) );
		}
		else
		{
			const TextureMtl& depthTexture = s_renderMtl->m_textures[m_depthHandle.idx];
			murmur.add(uint32_t(depthTexture.getPixelFormat() ) );
			murmur.add(uint32_t(depthTexture.getStencilPixelFormat() ) );
		}

		const TextureMtl &firstTexture = s_renderMtl->m_textures[_attachment[0].handle.idx];
		const int32_t sampleCount = getTextureMsaaSamples(TextureFormat::Enum(firstTexture.m_textureFormat), firstTexture.m_flags);
		murmur.add(sampleCount);

		m_pixelFormatHash = murmur.end();
	}

	void FrameBufferMtl::create(uint16_t _denseIdx, const SwapChain& _desc)
	{
		m_swapChain = BX_NEW_PTR(g_allocatorBlk, SwapChainMtl);
		m_num       = 0;
		m_width     = _desc.width;
		m_height    = _desc.height;
		m_nwh       = _desc.nwh;
		m_denseIdx  = _denseIdx;

		m_swapChain->init(_desc.nwh);
		resizeSwapChain(_desc);
	}

	void FrameBufferMtl::postReset()
	{
		if (NULL != m_swapChain)
		{
			return;
		}

		m_width  = 0;
		m_height = 0;

		for (uint32_t ii = 0; ii < m_num; ++ii)
		{
			const Attachment& at = m_colorAttachment[ii];

			if (isValid(at.handle) )
			{
				const TextureMtl& texture = s_renderMtl->m_textures[at.handle.idx];

				if (0 == m_width)
				{
					m_width  = bx::max<uint32_t>(1, texture.m_width  >> at.mip);
					m_height = bx::max<uint32_t>(1, texture.m_height >> at.mip);
				}
			}
		}

		if (0 == m_width
		&&  isValid(m_depthHandle) )
		{
			const Attachment& at = m_depthAttachment;
			const TextureMtl& texture = s_renderMtl->m_textures[at.handle.idx];
			m_width  = bx::max<uint32_t>(1, texture.m_width  >> at.mip);
			m_height = bx::max<uint32_t>(1, texture.m_height >> at.mip);
		}
	}

	uint16_t FrameBufferMtl::destroy()
	{
		if (NULL != m_swapChain)
		{
			bx::deletePtr(m_swapChain);
			m_swapChain = NULL;
		}

		m_num = 0;
		m_nwh = NULL;
		m_depthHandle = BGFX_INVALID_HANDLE;

		uint16_t denseIdx = m_denseIdx;
		m_denseIdx = UINT16_MAX;

		return denseIdx;
	}

	void FrameBufferMtl::resolve()
	{
		for (uint32_t ii = 0; ii < m_num; ++ii)
		{
			if (0 != (m_colorAttachment[ii].flags & BGFX_ATTACHMENT_AUTO_GEN_MIPS) )
			{
				const TextureMtl& texture = s_renderMtl->m_textures[m_colorHandle[ii].idx];
				const bool isRenderTarget = !!(texture.m_flags & BGFX_TEXTURE_RT_MASK);
				const bool hasMips        = 1 < texture.m_numMips;
				const bool fmtSupport     = 0 != (g_caps.formats[texture.m_textureFormat] & BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN);

				if (isRenderTarget
				&&  fmtSupport
				&&  hasMips)
				{
					MTL::BlitCommandEncoder* bce = s_renderMtl->getBlitCommandEncoder();
					bce->generateMipmaps(texture.m_ptr);
				}
			}
		}

		s_renderMtl->endEncoding();
	}

	void FrameBufferMtl::resizeSwapChain(const SwapChain& _desc)
	{
		m_pixelFormatHash = m_swapChain->resize(_desc);
	}

	void CommandQueueMtl::init(MTL::Device* _device, uint32_t _maxFrameLatency)
	{
		m_externalQueue = NULL != g_platformData.queue;

		if (m_externalQueue)
		{
			m_commandQueue = (MTL::CommandQueue*)g_platformData.queue;
			BX_ASSERT(m_commandQueue->device() == _device, "PlatformData::queue must be created by the device used by bgfx.");
			m_commandQueue->retain();
		}
		else
		{
			m_commandQueue = _device->newCommandQueue();
		}

		m_maxFrameLatency = bx::min<uint32_t>(
			  _maxFrameLatency != 0 ? _maxFrameLatency : BGFX_CONFIG_MAX_FRAME_LATENCY
			, BGFX_CONFIG_MAX_FRAME_LATENCY
			);
		m_framesSemaphore.post(m_maxFrameLatency);
	}

	static int64_t memorySize(MTL::Resource* _resource)
	{
		return true
			&& NULL != s_renderMtl
			&& s_renderMtl->m_hasCurrentAllocatedSize
			? int64_t(_resource->allocatedSize() )
			: 0
			;
	}

	static void memoryUntrack(MemoryType::Enum _type, int64_t _size)
	{
		if (0 != _size)
		{
			s_renderMtl->m_memoryUsed[_type] -= _size;
		}
	}

	void memoryTrack(MTL::Resource* _resource, MemoryType::Enum _type)
	{
		const int64_t size = NULL != _resource
			? memorySize(_resource)
			: 0
			;

		if (0 != size)
		{
			s_renderMtl->m_memoryUsed[_type] += size;
		}
	}

	void CommandQueueMtl::shutdown()
	{
		finish(true);

		{
			NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

			for (Release& release : m_release)
			{
				memoryUntrack(release.type, release.size);
				MTL_RELEASE_I(release.ptr);
			}

			m_release.clear();

			if (m_externalQueue)
			{
				MTL_RELEASE_I(m_commandQueue);
			}
			else
			{
				MTL_RELEASE(m_commandQueue, 0);
			}

			pool->release();
		}
	}

	void deferredRelease(NS::Object* _obj)
	{
		if (NULL != s_renderMtl
		&&  NULL != s_renderMtl->m_cmd.m_commandQueue)
		{
			s_renderMtl->m_cmd.release(_obj);
		}
		else
		{
			_obj->release();
		}
	}

	void deferredRelease(MTL::Resource* _resource, MemoryType::Enum _type)
	{
		const int64_t size = memorySize(_resource);

		if (NULL != s_renderMtl
		&&  NULL != s_renderMtl->m_cmd.m_commandQueue)
		{
			s_renderMtl->m_cmd.release(_resource, _type, size);
		}
		else
		{
			memoryUntrack(_type, size);
			_resource->release();
		}
	}

	MTL::CommandBuffer* CommandQueueMtl::alloc()
	{
		{
			NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

			m_activeCommandBuffer = m_commandQueue->commandBufferWithUnretainedReferences();
			retain(m_activeCommandBuffer);

			pool->release();
		}
		return m_activeCommandBuffer;
	}

	inline void commandBufferFinishedCallback(void* _data)
	{
		CommandQueueMtl* queue = (CommandQueueMtl*)_data;

		if (queue)
		{
			bx::atomicFetchAndAdd<uint32_t>(&queue->m_completedFrames, 1);
			queue->m_framesSemaphore.post();
		}
	}

	void CommandQueueMtl::kick(bool _endFrame, bool _waitForFinish)
	{
		if (m_activeCommandBuffer)
		{
			if (_endFrame)
			{
				++m_submittedFrames;
				m_activeCommandBuffer->addCompletedHandler(
					MTL::HandlerFunction([this](MTL::CommandBuffer*) { commandBufferFinishedCallback(this); })
					);
			}

			m_activeCommandBuffer->commit();

			if (_waitForFinish)
			{
				m_activeCommandBuffer->waitUntilCompleted();
			}

			{
				NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

				MTL_RELEASE_I(m_activeCommandBuffer);

				pool->release();
			}
		}
	}

	void CommandQueueMtl::finish(bool _finishAll)
	{
		if (_finishAll)
		{
			const uint32_t count = m_activeCommandBuffer != NULL
				? m_maxFrameLatency - 1
				: m_maxFrameLatency
				;

			for (uint32_t ii = 0; ii < count; ++ii)
			{
				consume();
			}

			m_framesSemaphore.post(count);
		}
		else
		{
			consume();
		}
	}

	void CommandQueueMtl::release(NS::Object* _ptr, MemoryType::Enum _type, int64_t _size)
	{
		m_release.add({
			.ptr   = _ptr,
			.frame = m_submittedFrames,
			.size  = _size,
			.type  = _type,
		});
	}

	void CommandQueueMtl::consume()
	{
		m_framesSemaphore.wait();

		const uint32_t completedFrames = bx::atomicLoad(&m_completedFrames);

		uint32_t numReleased = 0;

		for (uint32_t num = m_release.getCount(); numReleased < num && 0 < int32_t(completedFrames - m_release[numReleased].frame); ++numReleased)
		{
			memoryUntrack(m_release[numReleased].type, m_release[numReleased].size);
			MTL_RELEASE_I(m_release[numReleased].ptr);
		}

		if (0 < numReleased)
		{
			m_release.remove(0, bx::kOrdered, numReleased);
		}
	}

	static constexpr uint64_t kNanosecondsPerSecond = UINT64_C(1000000000);
	static constexpr uint32_t kMaxTimestampSamples  = 512;

	void TimerQueryMtl::init()
	{
		m_frequency = kNanosecondsPerSecond;
		m_frameNum  = 0;

		m_result.reset();

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_frameResult); ++ii)
		{
			m_frameResult[ii].reset();
		}

		bx::memSet(m_sampling, 0, sizeof(m_sampling) );

		MTL::Device* device = s_renderMtl->m_device;

		if (!device->supportsCounterSampling(MTL::CounterSamplingPointAtStageBoundary) )
		{
			return;
		}

		MTL::CounterSet* timestampCounterSet = NULL;

		NS::Array* counterSets = device->counterSets();

		for (uint32_t ii = 0, num = uint32_t(counterSets->count() ); ii < num; ++ii)
		{
			MTL::CounterSet* counterSet = counterSets->object<MTL::CounterSet>(ii);

			if (counterSet->name()->isEqualToString(MTL::CommonCounterSetTimestamp) )
			{
				timestampCounterSet = counterSet;
				break;
			}
		}

		if (NULL == timestampCounterSet)
		{
			return;
		}

		MTL::CounterSampleBufferDescriptor* desc = MTL::CounterSampleBufferDescriptor::alloc()->init();
		desc->setCounterSet(timestampCounterSet);
		desc->setStorageMode(MTL::StorageModeShared);
		desc->setSampleCount(kMaxTimestampSamples);
		desc->setLabel(nsstr("bgfx-gpu-timer") );

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_sampling); ++ii)
		{
			NS::Error* error = NULL;
			m_sampling[ii].m_sampleBuffer = device->newCounterSampleBuffer(desc, &error);

			if (NULL == m_sampling[ii].m_sampleBuffer)
			{
				BX_TRACE("Unable to create counter sample buffer, per view GPU timings are unavailable.");

				for (uint32_t jj = 0; jj < ii; ++jj)
				{
					MTL_RELEASE_W(m_sampling[jj].m_sampleBuffer, 0);
				}

				break;
			}
		}

		desc->release();
	}

	void TimerQueryMtl::shutdown()
	{
		for (uint32_t ii = 0; ii < BX_COUNTOF(m_sampling); ++ii)
		{
			MTL_RELEASE_DEFERRED(m_sampling[ii].m_sampleBuffer);
		}
	}

	void TimerQueryMtl::beginFrame(uint32_t _frameNum)
	{
		BX_UNUSED(_frameNum);

		m_samplingIdx = (m_samplingIdx + 1) % BX_COUNTOF(m_sampling);

		Sampling& sampling = m_sampling[m_samplingIdx];
		sampling.m_numQueries  = 0;
		sampling.m_numSamples  = 0;
		sampling.m_activeQuery = UINT32_MAX;

		if (NULL != sampling.m_sampleBuffer)
		{
			MTL::Timestamp cpuTimestamp = 0;
			MTL::Timestamp gpuTimestamp = 0;
			s_renderMtl->m_device->sampleTimestamps(&cpuTimestamp, &gpuTimestamp);

			sampling.m_cpuTimestamp = cpuTimestamp;
			sampling.m_gpuTimestamp = gpuTimestamp;
		}
	}

	uint32_t TimerQueryMtl::begin(uint32_t _resultIdx, uint32_t _frameNum)
	{
		if (!isViewTimingSupported() )
		{
			return UINT32_MAX;
		}

		Sampling& sampling = m_sampling[m_samplingIdx];

		if (sampling.m_numQueries >= BX_COUNTOF(sampling.m_query) )
		{
			return UINT32_MAX;
		}

		const uint32_t idx = sampling.m_numQueries++;

		Query& query = sampling.m_query[idx];
		query.m_resultIdx = _resultIdx;
		query.m_frameNum  = _frameNum;
		query.m_first     = sampling.m_numSamples;
		query.m_num       = 0;

		sampling.m_activeQuery = idx;

		return idx;
	}

	void TimerQueryMtl::end(uint32_t _idx)
	{
		if (UINT32_MAX != _idx)
		{
			m_sampling[m_samplingIdx].m_activeQuery = UINT32_MAX;
		}
	}

	void TimerQueryMtl::attach(MTL::RenderPassDescriptor* _renderPassDescriptor)
	{
		if (!isViewTimingSupported() )
		{
			return;
		}

		Sampling& sampling = m_sampling[m_samplingIdx];

		if (UINT32_MAX == sampling.m_activeQuery
		||  sampling.m_numSamples + 2 > kMaxTimestampSamples)
		{
			return;
		}

		MTL::RenderPassSampleBufferAttachmentDescriptor* desc = _renderPassDescriptor->sampleBufferAttachments()->object(0);
		desc->setSampleBuffer(sampling.m_sampleBuffer);
		desc->setStartOfVertexSampleIndex(sampling.m_numSamples);
		desc->setEndOfFragmentSampleIndex(sampling.m_numSamples + 1);

		sampling.m_query[sampling.m_activeQuery].m_num += 2;
		sampling.m_numSamples += 2;
	}

	void TimerQueryMtl::attach(MTL::ComputePassDescriptor* _computePassDescriptor)
	{
		if (!isViewTimingSupported() )
		{
			return;
		}

		Sampling& sampling = m_sampling[m_samplingIdx];

		if (UINT32_MAX == sampling.m_activeQuery
		||  sampling.m_numSamples + 2 > kMaxTimestampSamples)
		{
			return;
		}

		MTL::ComputePassSampleBufferAttachmentDescriptor* desc = _computePassDescriptor->sampleBufferAttachments()->object(0);
		desc->setSampleBuffer(sampling.m_sampleBuffer);
		desc->setStartOfEncoderSampleIndex(sampling.m_numSamples);
		desc->setEndOfEncoderSampleIndex(sampling.m_numSamples + 1);

		sampling.m_query[sampling.m_activeQuery].m_num += 2;
		sampling.m_numSamples += 2;
	}

	void TimerQueryMtl::attach(MTL::BlitPassDescriptor* _blitPassDescriptor)
	{
		if (!isViewTimingSupported() )
		{
			return;
		}

		Sampling& sampling = m_sampling[m_samplingIdx];

		if (UINT32_MAX == sampling.m_activeQuery
		||  sampling.m_numSamples + 2 > kMaxTimestampSamples)
		{
			return;
		}

		MTL::BlitPassSampleBufferAttachmentDescriptor* desc = _blitPassDescriptor->sampleBufferAttachments()->object(0);
		desc->setSampleBuffer(sampling.m_sampleBuffer);
		desc->setStartOfEncoderSampleIndex(sampling.m_numSamples);
		desc->setEndOfEncoderSampleIndex(sampling.m_numSamples + 1);

		sampling.m_query[sampling.m_activeQuery].m_num += 2;
		sampling.m_numSamples += 2;
	}

	void TimerQueryMtl::resolve(uint32_t _samplingIdx)
	{
		Sampling& sampling = m_sampling[_samplingIdx];

		if (NULL == sampling.m_sampleBuffer
		||  0    == sampling.m_numSamples)
		{
			return;
		}

		NS::Data* data = sampling.m_sampleBuffer->resolveCounterRange(NS::Range::Make(0, sampling.m_numSamples) );

		if (NULL == data)
		{
			return;
		}

		MTL::Timestamp cpuTimestamp = 0;
		MTL::Timestamp gpuTimestamp = 0;
		s_renderMtl->m_device->sampleTimestamps(&cpuTimestamp, &gpuTimestamp);

		const double gpuSpan = double(gpuTimestamp - sampling.m_gpuTimestamp);
		const double cpuSpan = double(cpuTimestamp - sampling.m_cpuTimestamp);
		const double scale   = 0.0 < gpuSpan ? cpuSpan/gpuSpan : 1.0;

		const MTL::CounterResultTimestamp* timestamp = (const MTL::CounterResultTimestamp*)data->bytes();

		const uint32_t numResolved = bx::min<uint32_t>(
			  sampling.m_numSamples
			, uint32_t(data->length()/sizeof(MTL::CounterResultTimestamp) )
			);

		for (uint32_t ii = 0; ii < sampling.m_numQueries; ++ii)
		{
			const Query& query = sampling.m_query[ii];

			// A pass that never ran leaves its samples at the error value, so
			// the widest pair that did is what the view took.
			uint64_t begin = UINT64_MAX;
			uint64_t end   = 0;

			for (uint32_t jj = query.m_first, num = bx::min(query.m_first + query.m_num, numResolved); jj < num; ++jj)
			{
				const uint64_t value = timestamp[jj].timestamp;

				if (0                     == value
				||  MTL::CounterErrorValue == value)
				{
					continue;
				}

				begin = bx::min(begin, value);
				end   = bx::max(end,   value);
			}

			Result& result = m_result[query.m_resultIdx];
			result.m_frameNum = query.m_frameNum;

			if (UINT64_MAX != begin)
			{
				result.m_begin = sampling.m_cpuTimestamp + uint64_t(double(begin - sampling.m_gpuTimestamp)*scale);
				result.m_end   = sampling.m_cpuTimestamp + uint64_t(double(end   - sampling.m_gpuTimestamp)*scale);
			}
			else
			{
				result.m_begin = 0;
				result.m_end   = 0;
			}
		}
	}

	void TimerQueryMtl::addHandlers(MTL::CommandBuffer*& _commandBuffer, uint32_t _frameNum)
	{
		while (0 == m_control.reserve(1) )
		{
			m_control.consume(1);
		}

		const uint32_t offset      = m_control.m_current;
		const uint32_t samplingIdx = m_samplingIdx;

		_commandBuffer->addCompletedHandler(
			MTL::HandlerFunction([this, offset, samplingIdx, _frameNum](MTL::CommandBuffer* _cmdBuf)
			{
				const double gpuBegin = _cmdBuf->GPUStartTime();
				const double gpuEnd   = _cmdBuf->GPUEndTime();
				m_frameResult[offset].m_begin    = uint64_t(gpuBegin * double(kNanosecondsPerSecond) );
				m_frameResult[offset].m_end      = uint64_t(gpuEnd   * double(kNanosecondsPerSecond) );
				m_frameResult[offset].m_frameNum = _frameNum;

				resolve(samplingIdx);
			})
			);

		m_control.commit(1);
	}

	bool TimerQueryMtl::get()
	{
		if (0 != m_control.getNumUsed() )
		{
			uint32_t offset = m_control.m_read;
			m_begin    = m_frameResult[offset].m_begin;
			m_end      = m_frameResult[offset].m_end;
			m_elapsed  = m_end - m_begin;
			m_frameNum = m_frameResult[offset].m_frameNum;

			m_control.consume(1);

			return true;
		}

		return false;
	}

	void OcclusionQueryMTL::postReset()
	{
		MTL_RELEASE_DEFERRED_MEMORY(m_buffer, MemoryType::Internal);
	}

	void OcclusionQueryMTL::preReset()
	{
		m_buffer = s_renderMtl->m_device->newBuffer(BX_COUNTOF(m_query) * 8, MTL::ResourceCPUCacheModeDefaultCache);
		memoryTrack(m_buffer, MemoryType::Internal);
	}

	void OcclusionQueryMTL::begin(MTL::RenderCommandEncoder*& _rce, Frame* _render, OcclusionQueryHandle _handle)
	{
		while (0 == m_control.reserve(1) )
		{
			resolve(_render, true);
		}

		Query& query = m_query[m_control.m_current];
		query.m_handle  = _handle;
		query.m_frame   = s_renderMtl->m_cmd.m_submittedFrames;
		uint32_t offset = _handle.idx * 8;
		_rce->setVisibilityResultMode( (MTL::VisibilityResultMode)MTL::VisibilityResultModeCounting, offset);
	}

	void OcclusionQueryMTL::end(MTL::RenderCommandEncoder*& _rce)
	{
		Query& query = m_query[m_control.m_current];
		uint32_t offset = query.m_handle.idx * 8;
		_rce->setVisibilityResultMode( (MTL::VisibilityResultMode)MTL::VisibilityResultModeDisabled, offset);
		m_control.commit(1);
	}

	void OcclusionQueryMTL::resolve(Frame* _render, bool _wait)
	{
		const uint32_t completedFrames = bx::atomicLoad(&s_renderMtl->m_cmd.m_completedFrames);

		while (0 != m_control.getNumUsed() )
		{
			Query& query = m_query[m_control.m_read];

			if (!_wait
			&&  isValid(query.m_handle)
			&&  int32_t(completedFrames - query.m_frame) <= 0)
			{
				break;
			}

			if (isValid(query.m_handle) )
			{
				uint64_t result = ( (uint64_t*)m_buffer->contents() )[query.m_handle.idx];
				_render->m_occlusion[query.m_handle.idx] = int32_t(result);
			}

			m_control.consume(1);
		}
	}

	void OcclusionQueryMTL::invalidate(OcclusionQueryHandle _handle)
	{
		const uint32_t size = m_control.m_size;

		for (uint32_t ii = 0, num = m_control.getNumUsed(); ii < num; ++ii)
		{
			Query& query = m_query[(m_control.m_read + ii) % size];
			if (query.m_handle.idx == _handle.idx)
			{
				query.m_handle.idx = bgfx::kInvalidHandle;
			}
		}
	}

	void TextureMtl::transientInit(const MTL::TextureDescriptor* _desc, uint32_t _idx)
	{
		if (NULL == m_transient)
		{
			m_transient = BX_NEW_PTR(g_allocatorBlk, TransientTextureMtl);
			bx::memSet(m_transient, 0, sizeof(TransientTextureMtl) );
			m_transient->heapOffset = UINT64_MAX;
		}

		TransientTextureMtl& tt = *m_transient;

		MTL::TextureDescriptor* desc = _desc->copy();
		desc->setStorageMode(MTL::StorageModePrivate);
		desc->setCpuCacheMode(MTL::CPUCacheModeDefaultCache);

		const MTL::SizeAndAlign sizeAndAlign = s_renderMtl->m_device->heapTextureSizeAndAlign(desc);

		tt.desc[_idx]   = desc;
		tt.offset[_idx] = bx::alignUp(tt.size, size_t(sizeAndAlign.align) );
		tt.size         = tt.offset[_idx] + sizeAndAlign.size;
		tt.alignment    = bx::max<uint64_t>(tt.alignment, sizeAndAlign.align);
	}

	void TextureMtl::transientCreate(MTL::Heap* _heap, uint64_t _offset, uint32_t _heapGeneration)
	{
		transientRelease();

		TransientTextureMtl& tt = *m_transient;
		MTL::Texture** ptr[TransientTextureMtl::kNumTextures] = { &m_ptr, &m_ptrMsaa, &m_ptrStencil };

		for (uint32_t ii = 0; ii < TransientTextureMtl::kNumTextures; ++ii)
		{
			if (NULL != tt.desc[ii])
			{
				*ptr[ii] = _heap->newTexture(tt.desc[ii], _offset + tt.offset[ii]);
			}
		}

		if (tt.srgbMutable)
		{
			m_ptrAlt = m_ptr->newTextureView(tt.altFormat);

			if (NULL != tt.desc[1])
			{
				m_ptrMsaaAlt = m_ptrMsaa->newTextureView(tt.altFormat);
			}
		}

		tt.heapOffset     = _offset;
		tt.heapGeneration = _heapGeneration;

		if ('\0' != tt.name[0])
		{
			m_ptr->setLabel(nsstr(tt.name) );
		}
	}

	void TextureMtl::transientRelease()
	{
		TransientTextureMtl& tt = *m_transient;

		if (UINT64_MAX == tt.heapOffset)
		{
			return;
		}

		for (bx::HashMapT<uint64_t, MTL::Texture*>::Iterator it = m_ptrViews.begin(), itEnd = m_ptrViews.end(); it != itEnd; ++it)
		{
			MTL::Texture* view = it.getValue();
			MTL_RELEASE_DEFERRED(view);
		}

		m_ptrViews.clear();

		MTL_RELEASE_DEFERRED(m_ptrAlt);
		MTL_RELEASE_DEFERRED(m_ptr);

		if (NULL != tt.desc[1])
		{
			MTL_RELEASE_DEFERRED(m_ptrMsaaAlt);
			MTL_RELEASE_DEFERRED(m_ptrMsaaStencil);
			MTL_RELEASE_DEFERRED(m_ptrMsaa);
		}

		if (NULL != tt.desc[2])
		{
			MTL_RELEASE_DEFERRED(m_ptrStencil);
		}

		tt.heapOffset = UINT64_MAX;
	}

	static int32_t transientPlaceSizeCompare(const void* _lhs, const void* _rhs)
	{
		using TransientPlace = RendererContextMtl::TransientPlace;
		const TransientPlace& lhs = *(const TransientPlace*)_lhs;
		const TransientPlace& rhs = *(const TransientPlace*)_rhs;

		if (lhs.size != rhs.size)
		{
			return lhs.size > rhs.size ? -1 : 1;
		}

		return int32_t(lhs.handle) - int32_t(rhs.handle);
	}

	void RendererContextMtl::transientPlace(const Frame* _render)
	{
		m_transientPlaces.clear();

		for (uint32_t ii = 0, num = _render->m_transientLifetimes.getCount(); ii < num; ++ii)
		{
			const TransientLifetime& lifetime = _render->m_transientLifetimes[ii];
			const TextureMtl& texture = m_textures[lifetime.handle];

			if (NULL == texture.m_transient)
			{
				continue;
			}

			m_transientPlaces.add(
				{
					.size      = texture.m_transient->size,
					.alignment = texture.m_transient->alignment,
					.offset    = 0,
					.handle    = lifetime.handle,
					.first     = lifetime.first,
					.last      = lifetime.last,
				});
		}

		const uint32_t numPlaces = m_transientPlaces.getCount();
		bx::quickSort(m_transientPlaces.getPtr(), numPlaces, sizeof(TransientPlace), transientPlaceSizeCompare);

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

		const bool oversized = true
			&& 0 != m_transientKeepFrames
			&& 2*heapSize < m_transientHeapSize
			;

		m_transientOversized = oversized ? m_transientOversized + 1 : 0;

		if (heapSize > m_transientHeapSize
		||  m_transientOversized > m_transientKeepFrames)
		{
			transientHeapCreate(heapSize);
			m_transientOversized = 0;
		}

		for (uint32_t ii = 0; ii < numPlaces; ++ii)
		{
			const TransientPlace& place = m_transientPlaces[ii];
			TextureMtl& texture = m_textures[place.handle];
			const TransientTextureMtl& tt = *texture.m_transient;

			if (tt.heapGeneration != m_transientGeneration
			||  tt.heapOffset     != place.offset)
			{
				texture.transientCreate(m_transientHeap, place.offset, m_transientGeneration);
				m_transientPlaced.set(place.handle, true);
			}
		}
	}

	void RendererContextMtl::transientHeapCreate(uint64_t _size)
	{
		for (uint32_t handle : m_transientPlaced)
		{
			m_textures[uint16_t(handle)].transientRelease();
		}

		m_transientPlaced.clear(true);

		if (NULL != m_transientHeap)
		{
			m_memoryUsed[MemoryType::RenderTarget] -= int64_t(m_transientHeapSize);
			MTL_RELEASE_DEFERRED(m_transientHeap);
		}

		m_transientHeapSize = 0;
		++m_transientGeneration;

		if (0 == _size)
		{
			return;
		}

		MTL::HeapDescriptor* desc = MTL::HeapDescriptor::alloc()->init();
		desc->setType(MTL::HeapTypePlacement);
		desc->setStorageMode(MTL::StorageModePrivate);
		desc->setCpuCacheMode(MTL::CPUCacheModeDefaultCache);
		desc->setHazardTrackingMode(MTL::HazardTrackingModeTracked);
		desc->setSize(bx::alignUp(_size, size_t(1<<20) ) );

		m_transientHeap = m_device->newHeap(desc);
		BGFX_FATAL(NULL != m_transientHeap, Fatal::UnableToCreateTexture, "Failed to create the transient texture heap (%" PRIu64 " bytes).", uint64_t(desc->size() ) );

		m_transientHeapSize = desc->size();
		m_memoryUsed[MemoryType::RenderTarget] += int64_t(m_transientHeapSize);

		MTL_RELEASE(desc, 0);
	}

	void RendererContextMtl::submitBlit(BlitState& _bs, uint16_t _view)
	{
		if (!_bs.hasItem(_view) )
		{
			return;
		}

		endEncoding();

		const bool profileViews = m_gpuTimer.isViewTimingSupported()
			&& 0 != (_bs.m_frame->m_debug & BGFX_DEBUG_PROFILER)
			;

		m_blitCommandEncoder = getBlitCommandEncoder(profileViews);

		while (_bs.hasItem(_view) )
		{
			const BlitItem& blit = _bs.advance();

			if (blit.m_src.isBuffer()
			&&  blit.m_dst.isBuffer() )
			{
				const BufferMtl& srcBuf = getBuffer(blit.m_src);
				const BufferMtl& dstBuf = getBuffer(blit.m_dst);
				m_blitCommandEncoder->copyFromBuffer(srcBuf.m_ptr, blit.m_srcOffset, dstBuf.m_ptr, blit.m_dstOffset, blit.m_size);

				continue;
			}

			if (blit.m_src.isBuffer() )
			{
				const BufferMtl&  srcBuf = getBuffer(blit.m_src);
				const TextureMtl& dstTex = m_textures[blit.m_dst.idx];

				const uint32_t depth    = bx::max<uint32_t>(blit.m_depth, 1);
				const bool     is3D     = MTL::TextureType3D == dstTex.m_ptr->textureType();

				const uint32_t dstMipWidth  = bx::max<uint32_t>(1, dstTex.m_ptr->width()  >> blit.m_dstMip);
				const uint32_t dstMipHeight = bx::max<uint32_t>(1, dstTex.m_ptr->height() >> blit.m_dstMip);
				const uint32_t width  = bx::min<uint32_t>(blit.m_width,  dstMipWidth  - blit.m_dstX);
				const uint32_t height = bx::min<uint32_t>(blit.m_height, dstMipHeight - blit.m_dstY);

				for (uint32_t ii = 0, num = is3D ? 1 : depth; ii < num; ++ii)
				{
					m_blitCommandEncoder->copyFromBuffer(
						  srcBuf.m_ptr
						, blit.m_srcOffset + ii * blit.m_slicePitch
						, blit.m_rowPitch
						, blit.m_slicePitch
						, MTL::Size::Make(width, height, is3D ? depth : 1)
						, dstTex.m_ptr
						, is3D ? 0 : blit.m_dstZ + ii
						, blit.m_dstMip
						, MTL::Origin::Make(blit.m_dstX, blit.m_dstY, is3D ? blit.m_dstZ : 0)
						);
				}

				continue;
			}

			if (blit.m_dst.isBuffer() )
			{
				const TextureMtl& srcTex = m_textures[blit.m_src.idx];
				const BufferMtl&  dstBuf = getBuffer(blit.m_dst);

				if (NULL != srcTex.m_ptrMsaa)
				{
					BX_ASSERT(false, "Can't blit between buffer and MSAA texture.");

					continue;
				}

				const uint32_t depth    = bx::max<uint32_t>(blit.m_depth, 1);
				const bool     is3D     = MTL::TextureType3D == srcTex.m_ptr->textureType();

				for (uint32_t ii = 0, num = is3D ? 1 : depth; ii < num; ++ii)
				{
					m_blitCommandEncoder->copyFromTexture(
						  srcTex.m_ptr
						, is3D ? 0 : blit.m_srcZ + ii
						, blit.m_srcMip
						, MTL::Origin::Make(blit.m_srcX, blit.m_srcY, is3D ? blit.m_srcZ : 0)
						, MTL::Size::Make(blit.m_width, blit.m_height, is3D ? depth : 1)
						, dstBuf.m_ptr
						, blit.m_dstOffset + ii * blit.m_slicePitch
						, blit.m_rowPitch
						, blit.m_slicePitch
						);
				}

#if BX_PLATFORM_OSX
				if (m_hasSynchronizeResource
				&&  MTL::StorageModeManaged == dstBuf.m_ptr->storageMode() )
				{
					m_blitCommandEncoder->synchronizeResource(dstBuf.m_ptr);
				}
#endif  // BX_PLATFORM_OSX

				continue;
			}

			const TextureMtl& src = m_textures[blit.m_src.idx];
			const TextureMtl& dst = m_textures[blit.m_dst.idx];

#if BX_PLATFORM_OSX
			const bool readBack = !!(dst.m_flags & BGFX_TEXTURE_READ_BACK);
#endif  // BX_PLATFORM_OSX

			if (MTL::TextureType3D == src.m_ptr->textureType() )
			{
				m_blitCommandEncoder->copyFromTexture(
					  src.m_ptr
					, 0
					, blit.m_srcMip
					, MTL::Origin::Make(blit.m_srcX, blit.m_srcY, blit.m_srcZ)
					, MTL::Size::Make(blit.m_width, blit.m_height, bx::max<int32_t>(blit.m_depth, 1) )
					, dst.m_ptr
					, 0
					, blit.m_dstMip
					, MTL::Origin::Make(blit.m_dstX, blit.m_dstY, blit.m_dstZ)
					);
#if BX_PLATFORM_OSX
				if (m_hasSynchronizeResource && readBack
				&&  MTL::StorageModeManaged == dst.m_ptr->storageMode() )
				{
					m_blitCommandEncoder->synchronizeResource(dst.m_ptr);
				}
#endif  // BX_PLATFORM_OSX
			}
			else
			{
				const bimg::TextureFormat::Enum format = bimg::TextureFormat::Enum(src.m_textureFormat);
				const bimg::ImageBlockInfo& blockInfo  = bimg::getBlockInfo(format);
				const uint32_t srcMipWidth  = bx::max<uint32_t>(1, src.m_ptr->width()  >> blit.m_srcMip);
				const uint32_t srcMipHeight = bx::max<uint32_t>(1, src.m_ptr->height() >> blit.m_srcMip);
				const bool subBlock = bimg::isCompressed(format)
					&& (srcMipWidth  < blockInfo.blockWidth
					||  srcMipHeight < blockInfo.blockHeight)
					;

				if (subBlock)
				{
					const uint32_t numBlocksX = (blit.m_width  + blockInfo.blockWidth  - 1) / blockInfo.blockWidth;
					const uint32_t numBlocksY = (blit.m_height + blockInfo.blockHeight - 1) / blockInfo.blockHeight;
					const uint32_t rowPitch   = numBlocksX * blockInfo.blockSize;
					const uint32_t size       = rowPitch * numBlocksY;

					MTL::Buffer* staging = m_device->newBuffer(size, MTL::ResourceStorageModePrivate);
					memoryTrack(staging, MemoryType::Staging);

					m_blitCommandEncoder->copyFromTexture(
						  src.m_ptr
						, blit.m_srcZ
						, blit.m_srcMip
						, MTL::Origin::Make(blit.m_srcX, blit.m_srcY, 0)
						, MTL::Size::Make(blit.m_width, blit.m_height, 1)
						, staging
						, 0
						, rowPitch
						, size
						);

					const uint32_t dstMipWidth  = bx::max<uint32_t>(1, dst.m_ptr->width()  >> blit.m_dstMip);
					const uint32_t dstMipHeight = bx::max<uint32_t>(1, dst.m_ptr->height() >> blit.m_dstMip);
					const uint32_t width  = bx::min<uint32_t>(blit.m_width,  dstMipWidth  - blit.m_dstX);
					const uint32_t height = bx::min<uint32_t>(blit.m_height, dstMipHeight - blit.m_dstY);

					m_blitCommandEncoder->copyFromBuffer(
						  staging
						, 0
						, rowPitch
						, size
						, MTL::Size::Make(width, height, 1)
						, dst.m_ptr
						, blit.m_dstZ
						, blit.m_dstMip
						, MTL::Origin::Make(blit.m_dstX, blit.m_dstY, 0)
						);

					MTL_RELEASE_DEFERRED_MEMORY(staging, MemoryType::Staging);
				}
				else
				{
					m_blitCommandEncoder->copyFromTexture(
						  src.m_ptr
						, blit.m_srcZ
						, blit.m_srcMip
						, MTL::Origin::Make(blit.m_srcX, blit.m_srcY, 0)
						, MTL::Size::Make(blit.m_width, blit.m_height, 1)
						, dst.m_ptr
						, blit.m_dstZ
						, blit.m_dstMip
						, MTL::Origin::Make(blit.m_dstX, blit.m_dstY, 0)
						);

					if (NULL != src.m_ptrMsaa
					&&  NULL != dst.m_ptrMsaa
					&&  src.m_ptrMsaa->sampleCount() == dst.m_ptrMsaa->sampleCount() )
					{
						m_blitCommandEncoder->copyFromTexture(
							  src.m_ptrMsaa
							, blit.m_srcZ
							, blit.m_srcMip
							, MTL::Origin::Make(blit.m_srcX, blit.m_srcY, 0)
							, MTL::Size::Make(blit.m_width, blit.m_height, 1)
							, dst.m_ptrMsaa
							, blit.m_dstZ
							, blit.m_dstMip
							, MTL::Origin::Make(blit.m_dstX, blit.m_dstY, 0)
							);
					}
				}
#if BX_PLATFORM_OSX
				if (m_hasSynchronizeResource && readBack
				&&  MTL::StorageModeManaged == dst.m_ptr->storageMode() )
				{
					m_blitCommandEncoder->synchronizeTexture(dst.m_ptr, 0, blit.m_dstMip);
				}
#endif  // BX_PLATFORM_OSX
			}
		}

		endBlitEncoding();
	}

	void RendererContextMtl::submitUniformCache(UniformCacheState& _ucs, uint16_t _view)
	{
		while (_ucs.hasItem(_view) )
		{
			const UniformCacheItem& uci = _ucs.advance();

			bx::memCopy(m_uniforms[uci.m_handle], &_ucs.m_frame->m_uniformCacheFrame.m_data[uci.m_offset], uci.m_size);
		}
	}

	void RendererContextMtl::submit(Frame* _render, const ClearQuad& _clearQuad, const MipGen& /*_mipGen*/, TextVideoMemBlitter& _textVideoMemBlitter)
	{
		m_indexBuffers.freeUnused();
		m_vertexBuffers.freeUnused();
		m_shaders.freeUnused();
		m_program.freeUnused();
		m_textures.freeUnused();
		m_frameBuffers.freeUnused();

		m_cmd.finish(false);

		m_colorPalette = _render->m_colorPalette;

		if (_render->m_capture)
		{
			if (NULL != m_commandBuffer)
			{
				endBlitEncoding();
				m_cmd.kick(false, true);
				m_commandBuffer = NULL;
			}

			MTL::CaptureManager* captureMgr = getSharedCaptureManager();
			MTL::CaptureDescriptor* captureDesc = newCaptureDescriptor();
			captureDesc->setCaptureObject( (MTL::Device*)m_device);

			if (captureMgr->supportsDestination(MTL::CaptureDestinationDeveloperTools) )
			{
				captureDesc->setDestination(MTL::CaptureDestinationDeveloperTools);
			}
			else if (captureMgr->supportsDestination(MTL::CaptureDestinationGPUTraceDocument) )
			{
				char filePath[64];
				bx::snprintf(filePath, sizeof(filePath), "bgfx-frame-%u.gputrace", _render->m_frameNum);

				captureDesc->setDestination(MTL::CaptureDestinationGPUTraceDocument);
				captureDesc->setOutputURL(NS::URL::fileURLWithPath(nsstr(filePath) ) );

				BX_TRACE("Capturing frame to %s.", filePath);
			}
			else
			{
				BX_TRACE("Frame capture isn't supported: set MTL_CAPTURE_ENABLED=1 to capture to a file.");
			}

			NS::Error* err = NULL;
			captureMgr->startCapture(captureDesc, &err);

			if (NULL != err)
			{
				BX_TRACE("Failed to start capture. Error %ld: %s", (long)err->code(), err->localizedDescription()->utf8String() );
			}

			MTL_RELEASE_I(captureDesc);
		}

		if (NULL == m_commandBuffer)
		{
			m_commandBuffer = m_cmd.alloc();
		}

		BGFX_MTL_PROFILER_BEGIN_LITERAL("rendererSubmit", kColorFrame);

		int64_t timeBegin = bx::getHPCounter();
		int64_t captureElapsed = 0;

		endBlitEncoding();

		updateResolution(_render->m_mainSwapChain, _render->m_reset);

		for (uint32_t ii = 0, num = m_numWindows; ii < num; ++ii)
		{
			FrameBufferMtl& frameBuffer = getFrameBuffer(m_windows[ii]);

			SwapChainMtl* swapChain = frameBuffer.m_swapChain;

			if (NULL == swapChain)
			{
				continue;
			}

			const bool     isMainWindow = !isValid(m_windows[ii]);
			const uint16_t fbhIdx = isMainWindow ? kInvalidHandle : m_windows[ii].idx;

			bool needScreenshot = isMainWindow && NULL != m_capture;

			for (uint8_t jj = 0, numShots = _render->m_numScreenShots; jj < numShots && !needScreenshot; ++jj)
			{
				needScreenshot = _render->m_screenShot[jj].handle.idx == fbhIdx;
			}

			const uint32_t width  = isMainWindow ? m_mainSwapChain.width  : frameBuffer.m_width;
			const uint32_t height = isMainWindow ? m_mainSwapChain.height : frameBuffer.m_height;

			if (needScreenshot)
			{
				if (NULL != swapChain->m_screenshotTarget
				&& (swapChain->m_screenshotTarget->width()  != width
				||  swapChain->m_screenshotTarget->height() != height) )
				{
					MTL_RELEASE_DEFERRED_MEMORY(swapChain->m_screenshotTarget, MemoryType::Staging);
				}

				if (NULL == swapChain->m_screenshotTarget)
				{
					MTL::TextureDescriptor* desc = newTextureDescriptor();

					desc->setTextureType(MTL::TextureType2D);
					desc->setPixelFormat(getSwapChainPixelFormat(swapChain) );
					desc->setWidth(width);
					desc->setHeight(height);
					desc->setDepth(1);
					desc->setMipmapLevelCount(1);
					desc->setSampleCount(1);
					desc->setArrayLength(1);

					if (s_renderMtl->m_hasCPUCacheModesAndStorageModes)
					{
						desc->setCpuCacheMode(MTL::CPUCacheModeDefaultCache);
						desc->setStorageMode(BX_ENABLED(BX_PLATFORM_IOS) || BX_ENABLED(BX_PLATFORM_VISIONOS)
							? MTL::StorageModeShared
							: MTL::StorageModeManaged)
							;

						desc->setUsage(MTL::TextureUsage(0
							| MTL::TextureUsageRenderTarget
							| MTL::TextureUsageShaderRead
							) );
					}

					swapChain->m_screenshotTarget = m_device->newTexture(desc);
					memoryTrack(swapChain->m_screenshotTarget, MemoryType::Staging);
					MTL_RELEASE(desc, 0);
				}
			}
			else
			{
				MTL_RELEASE_DEFERRED_MEMORY(swapChain->m_screenshotTarget, MemoryType::Staging);
			}
		}

		m_uniformScratchBuffer.begin();

		if (0 < _render->m_iboffset)
		{
			BGFX_PROFILER_SCOPE("bgfx/Update transient index buffer", kColorResource);

			for (const TransientBufferChunk& chunk : _render->m_transientIb.m_chunks)
			{
				if (0 < chunk.m_offset)
				{
					m_indexBuffers[chunk.m_handle].update(0, bx::strideAlign(chunk.m_offset,4), chunk.m_data, true);
				}
			}
		}

		if (0 < _render->m_vboffset)
		{
			BGFX_PROFILER_SCOPE("bgfx/Update transient vertex buffer", kColorResource);

			for (const TransientBufferChunk& chunk : _render->m_transientVb.m_chunks)
			{
				if (0 < chunk.m_offset)
				{
					m_vertexBuffers[chunk.m_handle].update(0, bx::strideAlign(chunk.m_offset,4), chunk.m_data, true);
				}
			}
		}

		_render->sort();

		RenderDraw currentState;
		currentState.clear();
		currentState.m_stateFlags = BGFX_STATE_NONE;
		currentState.m_stencil    = packStencil(BGFX_STENCIL_NONE, BGFX_STENCIL_NONE);

		RenderBind currentBind;
		currentBind.clear();

		static ViewState viewState;
		viewState.reset(_render);
		uint32_t blendFactor = 0;

		bool wireframe = !!(_render->m_debug&BGFX_DEBUG_WIREFRAME);

		ProgramHandle currentProgram = BGFX_INVALID_HANDLE;
		SortKey key;
		uint16_t view = UINT16_MAX;
		const View* renderView = &_render->view(0);
		char viewName[BGFX_CONFIG_MAX_VIEW_NAME] = "";
		FrameBufferHandle fbh = { BGFX_CONFIG_MAX_FRAME_BUFFERS };

		UniformCacheState ucs(_render);
		BlitState bs(_render);

		const uint64_t primType = 0;
		uint8_t primIndex = uint8_t(primType>>BGFX_STATE_PT_SHIFT);
		PrimInfo prim = s_primInfo[primIndex];
		const uint8_t maxComputeBindings = bx::narrowCast<uint8_t>(g_caps.limits.maxComputeBindings);
		const uint8_t maxTextureSamplers = bx::narrowCast<uint8_t>(g_caps.limits.maxTextureSamplers);

		MTL::RenderCommandEncoder* rce = NULL;

		DepthControl currentDepthControl = {};
		bool currentDepthControlValid = false;
		PipelineStateMtl* currentPso = NULL;
		m_lastPso = NULL;

		bool wasCompute     = false;
		bool viewHasScissor = false;
		Rect viewScissorRect;
		viewScissorRect.clear();

		uint64_t stateMask   = UINT64_MAX;
		uint64_t stencilMask = UINT64_MAX;

		uint32_t statsNumPrimsSubmitted[BX_COUNTOF(s_primInfo)] = {};
		uint32_t statsNumPrimsRendered[BX_COUNTOF(s_primInfo)]  = {};
		uint32_t statsNumInstances[BX_COUNTOF(s_primInfo)]      = {};
		uint32_t statsNumDrawIndirect[BX_COUNTOF(s_primInfo)]   = {};
		uint32_t statsNumIndices = 0;
		uint32_t statsKeyType[2] = {};

		m_gpuTimer.beginFrame(_render->m_frameNum);

		const bool profileViews = m_gpuTimer.isViewTimingSupported()
			&& 0 != (_render->m_debug & BGFX_DEBUG_PROFILER)
			;

		Profiler<TimerQueryMtl> profiler(
			  _render
			, m_gpuTimer
			);

		m_occlusionQuery.resolve(_render);

		compileShaders();

		if (0 == (_render->m_debug&BGFX_DEBUG_IFH) )
		{
			transientPlace(_render);
		}

		if (0 == (_render->m_debug&(BGFX_DEBUG_IFH|BGFX_DEBUG_WIREFRAME) )
		&&  _render->m_flush)
		{
			requestPipelineStates(_render);
		}

		if (0 == (_render->m_debug&BGFX_DEBUG_IFH) )
		{
			viewState.m_rect = _render->view(0).m_rect;
			int32_t numItems = _render->m_numRenderItems;

			for (int32_t item = 0; item < numItems;)
			{
				const uint64_t encodedKey = _render->m_sortKeys[item];
				const bool isCompute = key.decode(encodedKey, _render->m_viewRemap);
				statsKeyType[isCompute]++;

				const bool viewChanged = 0
					|| key.m_view != view
					|| item == numItems
					;

				const uint32_t itemIdx       = _render->m_sortValues[item];
				const RenderItem& renderItem = _render->m_renderItem[itemIdx];
				const RenderBind& renderBind = _render->m_renderBind[isCompute ? renderItem.compute.m_bindIdx : renderItem.draw.m_bindIdx];
				++item;

				if (viewChanged
				|| (!isCompute && wasCompute) )
				{
					view = key.m_view;
					renderView = &_render->view(view);
					viewState.setView(*renderView);
					currentProgram = BGFX_INVALID_HANDLE;

					if (isValid(m_fbh)
					&&  m_fbh.idx != renderView->m_fbh.idx)
					{
						resolveFrameBuffer();
					}

					if (viewChanged
					&&  item > 1)
					{
						profiler.end();
					}

					BGFX_MTL_PROFILER_END();
					formatViewName(viewName, _render, view, "  ");
					BGFX_MTL_PROFILER_BEGIN(view, kColorView);

					if (viewChanged)
					{
						profiler.blit(this, bs, view);
						profiler.begin(view, isCompute ? ViewStatsType::Compute : ViewStatsType::Draw);
					}
					else
					{
						profiler.setType(ViewStatsType::Draw);
					}

					viewState.m_rect = renderView->m_rect;

					submitUniformCache(ucs, view);
					submitBlit(bs, view);

					if (!isCompute)
					{
						const FrameBufferHandle viewFbh = renderView->m_fbh;

						uint32_t width  = m_mainSwapChain.width;
						uint32_t height = m_mainSwapChain.height;

						if (isValid(viewFbh) )
						{
							const FrameBufferMtl& frameBuffer = m_frameBuffers[viewFbh.idx];
							width  = frameBuffer.m_width;
							height = frameBuffer.m_height;
						}

						const Rect framebufferRect(
							  0
							, 0
							, bx::narrowCast<uint16_t>(width)
							, bx::narrowCast<uint16_t>(height)
							);

						Rect clippedRect;
						clippedRect.setIntersect(renderView->m_clippedRect, framebufferRect);

						Rect scissorRect;
						scissorRect.setIntersect(renderView->m_scissor, framebufferRect);

						viewHasScissor = !renderView->m_scissor.isZero();
						viewScissorRect = viewHasScissor ? scissorRect : clippedRect;
						const Clear& clr = renderView->m_clear;

						const Rect viewRect = viewState.m_rect;
						bool clearWithRenderPass = false;
						bool integerCleared      = false;

						uint16_t areaWidth  = 0;
						uint16_t areaHeight = 0;

						if (isValid(viewFbh)
						&&  NULL == m_frameBuffers[viewFbh.idx].m_swapChain)
						{
							const uint32_t right  = bx::min<uint32_t>(width,  viewRect.m_x + viewRect.m_width);
							const uint32_t bottom = bx::min<uint32_t>(height, viewRect.m_y + viewRect.m_height);

							if (right  < width
							||  bottom < height)
							{
								areaWidth  = bx::narrowCast<uint16_t>(bx::max<uint32_t>(right,  1) );
								areaHeight = bx::narrowCast<uint16_t>(bx::max<uint32_t>(bottom, 1) );
							}
						}

						const bool outsideArea = 0 != m_renderTargetWidth
							&& (0 == areaWidth
							||  areaWidth  > m_renderTargetWidth
							||  areaHeight > m_renderTargetHeight)
							;

						if (NULL == m_renderCommandEncoder
						||  fbh.idx != renderView->m_fbh.idx
						||  profileViews
						||  outsideArea
						||  (BGFX_CLEAR_NONE != (clr.m_flags & BGFX_CLEAR_MASK) && hasIntegerColorAttachment(renderView->m_fbh) ) )
						{
							endEncoding();

							m_renderTargetWidth  = areaWidth;
							m_renderTargetHeight = areaHeight;

							MTL::RenderPassDescriptor* renderPassDescriptor = newRenderPassDescriptor();
							renderPassDescriptor->setVisibilityResultBuffer(m_occlusionQuery.m_buffer);

							m_gpuTimer.attach(renderPassDescriptor);

							fbh = renderView->m_fbh;

							const bool hasDepthAttachment = true
								&& isValid(fbh)
								&& isValid(m_frameBuffers[fbh.idx].m_depthHandle)
								;

							stateMask = hasDepthAttachment
								? getAttachmentStateMask(&m_frameBuffers[fbh.idx].m_depthAttachment, 1)
								: UINT64_MAX
								;

							stencilMask = hasDepthAttachment
								? getAttachmentStencilMask(&m_frameBuffers[fbh.idx].m_depthAttachment, 1)
								: UINT64_MAX
								;

							clearWithRenderPass = viewRect.contains(Rect(0, 0, bx::narrowCast<uint16_t>(width), bx::narrowCast<uint16_t>(height) ) );

							const uint8_t integerAttachmentMask = getIntegerColorAttachmentMask(fbh);
							integerCleared = !clearWithRenderPass
								&& 0 != integerAttachmentMask
								;
							if (integerCleared)
							{
								clearIntegerColor(fbh, clippedRect, clr, _render->m_colorPalette);
							}

							const uint8_t colorClearMask = uint8_t(~clr.getColorSkipMask(g_caps.limits.maxFBAttachments) );
							const uint8_t colorAttachmentMask = isValid(fbh)
								? uint8_t( (1<<m_frameBuffers[fbh.idx].m_num)-1)
								: 0
								;
							const bool clearNonInteger = 0 != (clr.m_flags & BGFX_CLEAR_COLOR)
								&& 0 != (colorClearMask & colorAttachmentMask & ~integerAttachmentMask)
								;
							const bool clearDepthStencil = hasDepthAttachment
								&& 0 != (clr.m_flags & (BGFX_CLEAR_DEPTH|BGFX_CLEAR_STENCIL) )
								;

							if (integerCleared
							&&  (clearNonInteger || clearDepthStencil) )
							{
								MTL::RenderPassDescriptor* clearRenderPassDescriptor = newRenderPassDescriptor();
								setFrameBuffer(clearRenderPassDescriptor, fbh);
								setRenderTargetArea(clearRenderPassDescriptor);

								for (uint32_t ii = 0; ii < g_caps.limits.maxFBAttachments; ++ii)
								{
									MTL::RenderPassColorAttachmentDescriptor* desc = clearRenderPassDescriptor->colorAttachments()->object(ii);

									if (0 != (integerAttachmentMask & (1<<ii) ) )
									{
										desc->setTexture(NULL);
										desc->setResolveTexture(NULL);
									}
									else if (NULL != desc->texture() )
									{
										desc->setLoadAction(MTL::LoadActionLoad);
										desc->setStoreAction(NULL != desc->resolveTexture()
											? (m_hasStoreActionStoreAndMultisampleResolve ? MTL::StoreActionStoreAndMultisampleResolve : MTL::StoreActionMultisampleResolve)
											: MTL::StoreActionStore
											);
									}
								}

								MTL::RenderPassDepthAttachmentDescriptor* depthAttachment = clearRenderPassDescriptor->depthAttachment();
								if (NULL != depthAttachment->texture() )
								{
									depthAttachment->setLoadAction(MTL::LoadActionLoad);
									depthAttachment->setStoreAction(NULL != depthAttachment->resolveTexture()
										? (m_hasStoreActionStoreAndMultisampleResolve ? MTL::StoreActionStoreAndMultisampleResolve : MTL::StoreActionMultisampleResolve)
										: MTL::StoreActionStore
										);
								}

								MTL::RenderPassStencilAttachmentDescriptor* stencilAttachment = clearRenderPassDescriptor->stencilAttachment();
								if (NULL != stencilAttachment->texture() )
								{
									stencilAttachment->setLoadAction(MTL::LoadActionLoad);
									stencilAttachment->setStoreAction(MTL::StoreActionStore);
								}

								setTransientActions(clearRenderPassDescriptor, getTransientDiscard(fbh), true);

								rce = m_commandBuffer->renderCommandEncoder(clearRenderPassDescriptor);
								setRenderCommandEncoder(rce);
								m_renderCommandEncoderFbh = fbh;
								MTL_RELEASE(clearRenderPassDescriptor, 0);

								const MTL::Viewport clearViewport =
								{
									.originX = double(viewState.m_rect.m_x),
									.originY = double(viewState.m_rect.m_y),
									.width   = double(viewState.m_rect.m_width),
									.height  = double(viewState.m_rect.m_height),
									.znear   = 0.0,
									.zfar    = 1.0,
								};
								rce->setViewport(clearViewport);

								const MTL::ScissorRect clearScissorRect =
								{
									.x      = NS::UInteger(clippedRect.m_x),
									.y      = NS::UInteger(clippedRect.m_y),
									.width  = NS::UInteger(clippedRect.m_width),
									.height = NS::UInteger(clippedRect.m_height),
								};
								rce->setScissorRect(clearScissorRect);

								clearQuad(_clearQuad, clippedRect, clr, _render->m_colorPalette, uint8_t(~integerAttachmentMask) );
								endEncoding();
								rce = NULL;
							}

							setFrameBuffer(renderPassDescriptor, fbh);
							setRenderTargetArea(renderPassDescriptor);

							if (clearWithRenderPass)
							{
								const uint8_t colorSkipMask = clr.getColorSkipMask(g_caps.limits.maxFBAttachments);

								for (uint32_t ii = 0; ii < g_caps.limits.maxFBAttachments; ++ii)
								{
									MTL::RenderPassColorAttachmentDescriptor* desc = renderPassDescriptor->colorAttachments()->object(ii);

									if (desc->texture() != NULL)
									{
										if (0 != (BGFX_CLEAR_COLOR & clr.m_flags)
										&&  0 == (colorSkipMask & (1<<ii) ) )
										{
											float rgba[4];
											getClearColor(rgba, clr, _render->m_colorPalette, ii, 0 != (integerAttachmentMask & (1<<ii) ) );

											desc->setClearColor(MTL::ClearColor::Make(rgba[0], rgba[1], rgba[2], rgba[3]) );
											desc->setLoadAction(MTL::LoadActionClear);
										}
										else
										{
											desc->setLoadAction(MTL::LoadActionLoad);
										}

										const MTL::StoreAction multisampleStoreAction = m_hasStoreActionStoreAndMultisampleResolve
											? MTL::StoreActionStoreAndMultisampleResolve
											: MTL::StoreActionMultisampleResolve
											;

										desc->setStoreAction(NULL != desc->resolveTexture()
											? multisampleStoreAction
											: MTL::StoreActionStore
											);
									}
								}

								MTL::RenderPassDepthAttachmentDescriptor* depthAttachment = renderPassDescriptor->depthAttachment();

								if (NULL != depthAttachment->texture() )
								{
									depthAttachment->setClearDepth(clr.m_depth);
									depthAttachment->setLoadAction(0 != (BGFX_CLEAR_DEPTH & clr.m_flags)
										? MTL::LoadActionClear
										: MTL::LoadActionLoad)
										;
									depthAttachment->setStoreAction(NULL != depthAttachment->resolveTexture()
										? (m_hasStoreActionStoreAndMultisampleResolve ? MTL::StoreActionStoreAndMultisampleResolve : MTL::StoreActionMultisampleResolve)
										: MTL::StoreActionStore
										);
								}

								MTL::RenderPassStencilAttachmentDescriptor* stencilAttachment = renderPassDescriptor->stencilAttachment();

								if (NULL != stencilAttachment->texture() )
								{
									stencilAttachment->setClearStencil(clr.m_stencil);
									stencilAttachment->setLoadAction(0 != (BGFX_CLEAR_STENCIL & clr.m_flags)
										? MTL::LoadActionClear
										: MTL::LoadActionLoad)
										;
									stencilAttachment->setStoreAction(MTL::StoreActionStore);
								}
							}
							else
							{
								for (uint32_t ii = 0; ii < g_caps.limits.maxFBAttachments; ++ii)
								{
									MTL::RenderPassColorAttachmentDescriptor* desc = renderPassDescriptor->colorAttachments()->object(ii);
									if (desc->texture() != NULL)
									{
										desc->setLoadAction(MTL::LoadActionLoad);

										const MTL::StoreAction multisampleStoreAction = m_hasStoreActionStoreAndMultisampleResolve
											? MTL::StoreActionStoreAndMultisampleResolve
											: MTL::StoreActionMultisampleResolve
											;

										desc->setStoreAction(NULL != desc->resolveTexture()
											? multisampleStoreAction
											: MTL::StoreActionStore
											);
									}
								}

								MTL::RenderPassDepthAttachmentDescriptor* depthAttachment = renderPassDescriptor->depthAttachment();

								if (NULL != depthAttachment->texture() )
								{
									depthAttachment->setLoadAction(MTL::LoadActionLoad);
									depthAttachment->setStoreAction(NULL != depthAttachment->resolveTexture()
										? (m_hasStoreActionStoreAndMultisampleResolve ? MTL::StoreActionStoreAndMultisampleResolve : MTL::StoreActionMultisampleResolve)
										: MTL::StoreActionStore
										);
								}

								MTL::RenderPassStencilAttachmentDescriptor* stencilAttachment = renderPassDescriptor->stencilAttachment();

								if (NULL != stencilAttachment->texture() )
								{
									stencilAttachment->setLoadAction(MTL::LoadActionLoad);
									stencilAttachment->setStoreAction(MTL::StoreActionStore);
								}
							}

							if (m_variableRateShadingSupported)
							{
								MTL::RasterizationRateLayerDescriptor* rrld = newRasterizationRateLayerDescriptor(s_shadingRate[renderView->m_shadingRate]);
								MTL::RasterizationRateMapDescriptor*   rrmd = newRasterizationRateMapDescriptor();
								rrmd->setScreenSize(MTL::Size::Make(viewRect.m_width, viewRect.m_height, 0) );
								rrmd->setLayer(rrld, 0);

								renderPassDescriptor->setRasterizationRateMap(m_device->newRasterizationRateMap(rrmd) );
							}

							const uint16_t storeTransient = getTransientDiscard(fbh);
							setTransientActions(renderPassDescriptor, storeTransient, false);

							uint8_t storeColor;
							uint8_t storeColorResolve;
							uint8_t storeDepthStencil;
							deferStoreActions(renderPassDescriptor, storeColor, storeColorResolve, storeDepthStencil);

							rce = m_commandBuffer->renderCommandEncoder(renderPassDescriptor);
							setRenderCommandEncoder(rce);
							m_renderCommandEncoderFbh = fbh;
							m_storeTransient    = storeTransient;
							m_storeColor        = storeColor;
							m_storeColorResolve = storeColorResolve;
							m_storeDepthStencil = storeDepthStencil;
							blendFactor = 0;

							MTL_RELEASE(renderPassDescriptor, 0);
						}
						else if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
						{
							rce->popDebugGroup();
						}

						m_storeDiscard = (clr.m_flags & BGFX_CLEAR_DISCARD_MASK) | m_storeTransient;

						if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
						{
							rce->pushDebugGroup(nsstr(viewName) );
						}

						rce->setTriangleFillMode( (MTL::TriangleFillMode)wireframe ? MTL::TriangleFillModeLines : MTL::TriangleFillModeFill);

						MTL::Viewport vp;
						vp.originX = viewState.m_rect.m_x;
						vp.originY = viewState.m_rect.m_y;
						vp.width   = viewState.m_rect.m_width;
						vp.height  = viewState.m_rect.m_height;
						vp.znear   = 0.0f;
						vp.zfar    = 1.0f;
						rce->setViewport(vp);

						MTL::ScissorRect sciRect = {
							NS::UInteger(clippedRect.m_x),
							NS::UInteger(clippedRect.m_y),
							NS::UInteger(clippedRect.m_width),
							NS::UInteger(clippedRect.m_height)
						};
						rce->setScissorRect(sciRect);

						if (BGFX_CLEAR_NONE != (clr.m_flags & BGFX_CLEAR_MASK)
							&& !clearWithRenderPass
							&& !integerCleared)
						{
							clearQuad(_clearQuad, clippedRect, clr, _render->m_colorPalette);
						}

						vp.znear = renderView->m_minDepth;
						vp.zfar  = renderView->m_maxDepth;
						rce->setViewport(vp);
					}
				}

				if (isCompute)
				{
					if (!wasCompute
					||  NULL == m_computeCommandEncoder
					|| (profileViews && viewChanged) )
					{
						wasCompute = true;

						endEncoding();
						rce = NULL;

						setViewType(viewName, "C");
						BGFX_MTL_PROFILER_END();
						BGFX_MTL_PROFILER_BEGIN(view, kColorCompute);

						if (profileViews)
						{
							MTL::ComputePassDescriptor* computePassDescriptor = newComputePassDescriptor();
							m_gpuTimer.attach(computePassDescriptor);
							m_computeCommandEncoder = m_commandBuffer->computeCommandEncoder(computePassDescriptor);
							MTL_RELEASE(computePassDescriptor, 0);
						}
						else
						{
							m_computeCommandEncoder = m_commandBuffer->computeCommandEncoder();
						}
					}
					else if (viewChanged && BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
					{
						m_computeCommandEncoder->popDebugGroup();
					}

					if (viewChanged
					&&  BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
					{
						viewName[4] = 'C';
						m_computeCommandEncoder->pushDebugGroup(nsstr(viewName) );
						viewName[4] = ' ';
					}

					const RenderCompute& compute = renderItem.compute;

					rendererUpdateUniforms(this, _render->m_uniformBuffer[compute.m_uniformIdx], compute.m_uniformBegin, compute.m_uniformEnd);

					if (key.m_program.idx != currentProgram.idx)
					{
						currentProgram = key.m_program;

						currentPso = getComputePipelineState(currentProgram);

						if (NULL == currentPso)
						{
							currentProgram = BGFX_INVALID_HANDLE;
							continue;
						}

						m_computeCommandEncoder->setComputePipelineState(currentPso->m_cps);
					}

					if (isValid(currentProgram)
					&&  NULL != currentPso)
					{
						uint32_t vertexUniformBufferSize = currentPso->m_vshConstantBufferSize;

						UniformBuffer* vcb = currentPso->m_vshConstantBuffer;
						if (NULL != vcb)
						{
							commit(*vcb);
						}

						viewState.setPredefined<4>(this, view, *renderView, *currentPso, _render, compute);

						if (0 != vertexUniformBufferSize)
						{
							ChunkedScratchBufferOffset sbo;
							m_uniformScratchBuffer.write(sbo, m_vsScratch, vertexUniformBufferSize);
							m_computeCommandEncoder->setBuffer(sbo.buffer, sbo.offsets[0], 0);
						}
					}

					for (uint8_t stage = 0; stage < maxComputeBindings; ++stage)
					{
						const Binding& bind = renderBind.m_bind[stage];
						if (kInvalidHandle != bind.m_idx)
						{
							switch (bind.m_type)
							{
								case Binding::Image:
								{
									TextureMtl& texture = m_textures[bind.m_idx];
									m_computeCommandEncoder->setTexture(texture.getTextureImage(bind.m_firstMip, bind.m_firstLayer, bind.m_numLayers), stage);
								}
								break;

								case Binding::Texture:
								{
									TextureMtl& texture = m_textures[bind.m_idx];
									uint32_t flags = bind.m_samplerFlags;

									const uint32_t resolvedFlags = 0 == (BGFX_SAMPLER_INTERNAL_DEFAULT & flags)
										? flags
										: uint32_t(texture.m_flags)
										;

									m_computeCommandEncoder->setTexture(
										  texture.getSampledView(currentPso->m_textureTypes[stage], resolvedFlags, bind.m_firstLayer, bind.m_numLayers, bind.m_firstMip, bind.m_numMips, 0 != (resolvedFlags & BGFX_SAMPLER_SAMPLE_STENCIL) )
										, stage
										);
									m_computeCommandEncoder->setSamplerState(
										  getSamplerState(resolvedFlags, bind.m_lod.min, bind.m_lod.max)
										, stage
										);
								}
								break;

								case Binding::IndexBuffer:
								case Binding::VertexBuffer:
								{
									const BufferMtl& buffer = Binding::IndexBuffer == bind.m_type
									? m_indexBuffers[bind.m_idx]
									: m_vertexBuffers[bind.m_idx]
									;
									m_computeCommandEncoder->setBuffer(buffer.m_ptr, getBufferBindOffset(bind, buffer.m_size), stage + 1);
								}
								break;
							}
						}
					}

					MTL::Size threadsPerGroup = MTL::Size::Make(
						  currentPso->m_numThreads[0]
						, currentPso->m_numThreads[1]
						, currentPso->m_numThreads[2]
						);

					if (isValid(compute.m_indirectBuffer) )
					{
						const VertexBufferMtl& vb = m_vertexBuffers[compute.m_indirectBuffer.idx];

						uint32_t numDrawIndirect = UINT32_MAX == compute.m_numIndirect
						? vb.m_size/BGFX_CONFIG_DRAW_INDIRECT_STRIDE
						: compute.m_numIndirect
						;

						uint32_t args = compute.m_startIndirect * BGFX_CONFIG_DRAW_INDIRECT_STRIDE;
						for (uint32_t ii = 0; ii < numDrawIndirect; ++ii)
						{
							m_computeCommandEncoder->dispatchThreadgroups(
								  vb.m_ptr
								, args
								, threadsPerGroup
								);
							args += BGFX_CONFIG_DRAW_INDIRECT_STRIDE;
						}
					}
					else
					{
						m_computeCommandEncoder->dispatchThreadgroups(
							  MTL::Size::Make(compute.m_numX, compute.m_numY, compute.m_numZ)
							, threadsPerGroup
							);
					}
					continue;
				}


				bool resetState = viewChanged || wasCompute;

				if (wasCompute)
				{
					wasCompute = false;
					currentProgram = BGFX_INVALID_HANDLE;

					setViewType(viewName, " ");
					BGFX_MTL_PROFILER_END();
					BGFX_MTL_PROFILER_BEGIN(view, kColorDraw);
				}

				const RenderDraw& draw = renderItem.draw;

				const bool hasOcclusionQuery = 0 != (draw.m_stateFlags & BGFX_STATE_INTERNAL_OCCLUSION_QUERY);
				{
					const bool occluded = true
						&& isValid(draw.m_occlusionQuery)
						&& !hasOcclusionQuery
						&& !isVisible(_render, draw.m_occlusionQuery, 0 != (draw.m_submitFlags&BGFX_SUBMIT_INTERNAL_OCCLUSION_VISIBLE) )
						;

					if (occluded
					||  _render->m_frameCache.isZeroArea(viewScissorRect, draw.m_scissor) )
					{
						if (resetState)
						{
							currentState.clear();
							currentState.m_scissor = !draw.m_scissor;
							currentBind.clear();
							currentDepthControlValid = false;
						}

						continue;
					}
				}

				const uint64_t newFlags   = draw.m_stateFlags & stateMask;
				uint64_t changedFlags     = currentState.m_stateFlags ^ newFlags;
				currentState.m_stateFlags = newFlags;

				const uint64_t newStencil = draw.m_stencil & stencilMask;
				uint64_t changedStencil   = currentState.m_stencil ^ newStencil;
				currentState.m_stencil    = newStencil;

				if (resetState)
				{
					currentState.clear();
					currentState.m_scissor = !draw.m_scissor;
					changedFlags = BGFX_STATE_MASK;
					changedStencil = packStencil(BGFX_STENCIL_MASK, BGFX_STENCIL_MASK);
					currentState.m_stateFlags = newFlags;
					currentState.m_stencil    = newStencil;

					currentBind.clear();
					currentDepthControlValid = false;

					currentProgram = BGFX_INVALID_HANDLE;
					setDepthStencilState(newFlags, packStencil(BGFX_STENCIL_NONE, BGFX_STENCIL_NONE) );

					const uint64_t pt = newFlags&BGFX_STATE_PT_MASK;
					primIndex = uint8_t(pt>>BGFX_STATE_PT_SHIFT);
				}

				if (prim.m_type != s_primInfo[primIndex].m_type)
				{
					prim = s_primInfo[primIndex];
				}

				uint16_t scissor = draw.m_scissor;
				if (currentState.m_scissor != scissor)
				{
					currentState.m_scissor = scissor;

					MTL::ScissorRect rc;
					if (UINT16_MAX == scissor)
					{
						// Can't disable scissor, so it's set to view scissor rect.
						rc.x      = NS::UInteger(viewScissorRect.m_x);
						rc.y      = NS::UInteger(viewScissorRect.m_y);
						rc.width  = NS::UInteger(viewScissorRect.m_width);
						rc.height = NS::UInteger(viewScissorRect.m_height);
					}
					else
					{
						Rect scissorRect;
						scissorRect.setIntersect(viewScissorRect, _render->m_frameCache.m_rectCache.m_cache[scissor]);

						rc.x      = NS::UInteger(scissorRect.m_x);
						rc.y      = NS::UInteger(scissorRect.m_y);
						rc.width  = NS::UInteger(scissorRect.m_width);
						rc.height = NS::UInteger(scissorRect.m_height);
					}

					rce->setScissorRect(rc);
				}

				if ( (0
					 | BGFX_STATE_WRITE_Z
					 | BGFX_STATE_DEPTH_TEST_MASK
					 ) & changedFlags
				|| 0 != changedStencil)
				{
					setDepthStencilState(newFlags, newStencil);
				}

				{
					const DepthControl& depthControl = (UINT16_MAX != draw.m_depthBias)
						? _render->m_frameCache.m_depthBiasCache.m_cache[draw.m_depthBias]
						: renderView->m_depthBias
						;

					if (!currentDepthControlValid
					||  currentDepthControl.m_depthClamp != depthControl.m_depthClamp)
					{
						if (m_supportsDepthClipMode)
						{
							rce->setDepthClipMode(depthControl.m_depthClamp ? MTL::DepthClipModeClamp : MTL::DepthClipModeClip);
						}
					}

					if (!currentDepthControlValid
					||  currentDepthControl.m_constant   != depthControl.m_constant
					||  currentDepthControl.m_slopeScale != depthControl.m_slopeScale
					||  currentDepthControl.m_clamp      != depthControl.m_clamp)
					{
						rce->setDepthBias(float(depthControl.m_constant), depthControl.m_slopeScale, depthControl.m_clamp);
					}

					currentDepthControl      = depthControl;
					currentDepthControlValid = true;
				}

				if ( (0
					 | BGFX_STATE_CULL_MASK
					 | BGFX_STATE_FRONT_CCW
					 | BGFX_STATE_ALPHA_REF_MASK
					 | BGFX_STATE_PT_MASK
					 ) & changedFlags)
				{
					if (BGFX_STATE_FRONT_CCW & changedFlags)
					{
						rce->setFrontFacingWinding( (newFlags&BGFX_STATE_FRONT_CCW)
							? MTL::WindingCounterClockwise
							: MTL::WindingClockwise
							);
					}

					if (BGFX_STATE_CULL_MASK & changedFlags)
					{
						const uint64_t pt = newFlags&BGFX_STATE_CULL_MASK;
						const uint8_t cullIndex = uint8_t(pt>>BGFX_STATE_CULL_SHIFT);
						rce->setCullMode( (MTL::CullMode)s_cullMode[cullIndex]);
					}

					if (BGFX_STATE_ALPHA_REF_MASK & changedFlags)
					{
						uint32_t ref = (newFlags&BGFX_STATE_ALPHA_REF_MASK)>>BGFX_STATE_ALPHA_REF_SHIFT;
						viewState.m_alphaRef = ref/255.0f;
					}

					const uint64_t pt = newFlags&BGFX_STATE_PT_MASK;
					primIndex = uint8_t(pt>>BGFX_STATE_PT_SHIFT);
					if (prim.m_type != s_primInfo[primIndex].m_type)
					{
						prim = s_primInfo[primIndex];
					}
				}

				if (blendFactor != draw.m_rgba
				&& !(newFlags & BGFX_STATE_BLEND_INDEPENDENT) )
				{
					const uint32_t rgba = draw.m_rgba;
					float rr = ( (rgba>>24)     )/255.0f;
					float gg = ( (rgba>>16)&0xff)/255.0f;
					float bb = ( (rgba>> 8)&0xff)/255.0f;
					float aa = ( (rgba    )&0xff)/255.0f;
					rce->setBlendColor(rr,gg,bb,aa);

					blendFactor = draw.m_rgba;
				}

				bool programChanged = false;
				rendererUpdateUniforms(this, _render->m_uniformBuffer[draw.m_uniformIdx], draw.m_uniformBegin, draw.m_uniformEnd);

				bool vertexStreamChanged = hasVertexStreamChanged(currentState, draw);

				const uint32_t sampleMask = renderView->m_sampleMask & draw.m_sampleMask;

				if (key.m_program.idx != currentProgram.idx
				||  vertexStreamChanged
				||  currentState.m_sampleMask != sampleMask
				|| (0
				   | BGFX_STATE_BLEND_MASK
				   | BGFX_STATE_BLEND_EQUATION_MASK
				   | BGFX_STATE_WRITE_RGB
				   | BGFX_STATE_WRITE_A
				   | BGFX_STATE_BLEND_INDEPENDENT
				   | BGFX_STATE_MSAA
				   | BGFX_STATE_BLEND_ALPHA_TO_COVERAGE
				   | BGFX_STATE_PT_MASK
				   ) & changedFlags
				|| ( (blendFactor != draw.m_rgba) && !!(newFlags & BGFX_STATE_BLEND_INDEPENDENT) ) )
				{
					currentProgram = key.m_program;

					currentState.m_sampleMask             = sampleMask;
					currentState.m_streamMask             = draw.m_streamMask;
					currentState.m_instanceDataBuffer.idx = draw.m_instanceDataBuffer.idx;
					currentState.m_instanceDataOffset     = draw.m_instanceDataOffset;
					currentState.m_instanceDataStride     = draw.m_instanceDataStride;

					const VertexLayout* layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];

					uint32_t numVertices = draw.m_numVertices;
					uint8_t  numStreams  = 0;

					if (UINT32_MAX != draw.m_streamMask)
					{
						for (bx::BitMaskToIndexIteratorT it(draw.m_streamMask)
							; !it.isDone()
							; it.next(), numStreams++
							)
						{
							const uint8_t idx = it.getIndex();

							currentState.m_stream[idx].m_layoutHandle   = draw.m_stream[idx].m_layoutHandle;
							currentState.m_stream[idx].m_handle         = draw.m_stream[idx].m_handle;
							currentState.m_stream[idx].m_startVertex    = draw.m_stream[idx].m_startVertex;

							const uint16_t handle = draw.m_stream[idx].m_handle.idx;
							const VertexBufferMtl& vb = m_vertexBuffers[handle];
							const uint16_t decl = isValid(draw.m_stream[idx].m_layoutHandle)
								? draw.m_stream[idx].m_layoutHandle.idx
								: vb.m_layoutHandle.idx;
							const VertexLayout& layout = m_vertexLayouts[decl];
							const uint32_t stride = layout.m_stride;

							layouts[numStreams] = &layout;

							numVertices = bx::min(UINT32_MAX == draw.m_numVertices
								? vb.m_size/stride
								: draw.m_numVertices
								, numVertices
								);
							const uint32_t offset = draw.m_stream[idx].m_startVertex * stride;

							rce->setVertexBuffer(vb.m_ptr, offset, numStreams+1);
						}
					}

					if (!isValid(currentProgram) )
					{
						continue;
					}

					currentPso = NULL;

					if (0 != draw.m_streamMask)
					{
						currentPso = getPipelineState(
								newFlags
							, draw.m_rgba
							, fbh
							, numStreams
							, layouts
							, currentProgram
							, draw.m_instanceDataStride/16
							, sampleMask
							);
					}

					if (NULL == currentPso
					||  NULL == currentPso->m_rps)
					{
						currentProgram = BGFX_INVALID_HANDLE;
						continue;
					}

					setRenderPipelineState(currentPso->m_rps);

					if (isValid(draw.m_instanceDataBuffer) )
					{
						const VertexBufferMtl& inst = m_vertexBuffers[draw.m_instanceDataBuffer.idx];
						rce->setVertexBuffer(inst.m_ptr, draw.m_instanceDataOffset, numStreams+1);
					}

					programChanged = true;
				}

				if (isValid(currentProgram) )
				{
					const uint32_t vertexUniformBufferSize   = currentPso->m_vshConstantBufferSize;
					const uint32_t fragmentUniformBufferSize = currentPso->m_fshConstantBufferSize;

					UniformBuffer* vcb = currentPso->m_vshConstantBuffer;
					if (NULL != vcb)
					{
						commit(*vcb);
					}

					UniformBuffer* fcb = currentPso->m_fshConstantBuffer;
					if (NULL != fcb)
					{
						commit(*fcb);
					}

					viewState.setPredefined<4>(this, view, *renderView, *currentPso, _render, draw);

					if (0 != vertexUniformBufferSize
					||  0 != fragmentUniformBufferSize)
					{
						ChunkedScratchBufferOffset sbo;
						m_uniformScratchBuffer.write(sbo, m_vsScratch, vertexUniformBufferSize, m_fsScratch, fragmentUniformBufferSize);

						if (0 != vertexUniformBufferSize)
						{
							setVertexUniformBuffer(sbo.buffer, sbo.offsets[0]);
						}

						if (0 != fragmentUniformBufferSize)
						{
							setFragmentUniformBuffer(sbo.buffer, sbo.offsets[1]);
						}
					}
				}

				if (isValid(currentProgram) )
				{
					uint8_t* bindingTypes = currentPso->m_bindingTypes;
					for (uint8_t stage = 0; stage < maxTextureSamplers; ++stage)
					{
						const Binding& bind = renderBind.m_bind[stage];
						Binding& current = currentBind.m_bind[stage];
						if (current.m_idx          != bind.m_idx
						||  current.m_type         != bind.m_type
						||  current.m_samplerFlags != bind.m_samplerFlags
						||  programChanged)
						{
							if (kInvalidHandle != bind.m_idx)
							{
								switch (bind.m_type)
								{
								case Binding::Image:
									{
										if (bind.m_access == Access::ReadWrite && 0 == (g_caps.supported & BGFX_CAPS_IMAGE_RW) )
										{
											BGFX_FATAL(
												false
												, Fatal::DebugCheck
												, "Failed to set image with access: Access::ReadWrite, device is not support image read&write"
												);
										}

										if ( (bind.m_access == Access::Read      && (0 == (g_caps.formats[bind.m_format] &  BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ) ) )
										||   (bind.m_access == Access::Write     && (0 == (g_caps.formats[bind.m_format] &  BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE) ) )
										||   (bind.m_access == Access::ReadWrite && (0 == (g_caps.formats[bind.m_format] & (BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ|BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE) ) ) )
										)
										{
											BGFX_FATAL(
												false
												, Fatal::DebugCheck
												, "Failed to set image with access: %s, format:%s is not supported"
												, s_accessNames[bind.m_access]
												, bimg::getName(bimg::TextureFormat::Enum(bind.m_format) )
												);
										}

										TextureMtl& texture = m_textures[bind.m_idx];
										texture.commit(
											stage
											, 0 != (bindingTypes[stage] & PipelineStateMtl::BindToVertexShader)
											, 0 != (bindingTypes[stage] & PipelineStateMtl::BindToFragmentShader)
											, bind.m_samplerFlags
											, bind.m_firstMip
											, bind.m_firstLayer
											, bind.m_numLayers
											);
									}
									break;

								case Binding::Texture:
									{
										TextureMtl& texture = m_textures[bind.m_idx];
										texture.commit(
											stage
											, 0 != (bindingTypes[stage] & PipelineStateMtl::BindToVertexShader)
											, 0 != (bindingTypes[stage] & PipelineStateMtl::BindToFragmentShader)
											, bind.m_samplerFlags
											, UINT8_MAX
											, bind.m_firstLayer
											, bind.m_numLayers
											, bind.m_firstMip
											, bind.m_numMips
											, bind.m_lod.min
											, bind.m_lod.max
											, currentPso->m_textureTypes[stage]
											);
									}
									break;

								case Binding::IndexBuffer:
								case Binding::VertexBuffer:
									{
										const BufferMtl& buffer = Binding::IndexBuffer == bind.m_type
											? m_indexBuffers[bind.m_idx]
											: m_vertexBuffers[bind.m_idx]
											;

										const uint32_t offset = getBufferBindOffset(bind, buffer.m_size);

										if (0 != (bindingTypes[stage] & PipelineStateMtl::BindToVertexShader) )
										{
											rce->setVertexBuffer(buffer.m_ptr, offset, stage + 1);
										}

										if (0 != (bindingTypes[stage] & PipelineStateMtl::BindToFragmentShader) )
										{
											rce->setFragmentBuffer(buffer.m_ptr, offset, stage + 1);
										}
									}
									break;
								}
							}
						}

						current = bind;
					}
				}

				if (0 != currentState.m_streamMask)
				{
					uint32_t numVertices = draw.m_numVertices;

					if (UINT32_MAX == numVertices)
					{
						for (bx::BitMaskToIndexIteratorT it(currentState.m_streamMask); !it.isDone(); it.next() )
						{
							const uint8_t idx = it.getIndex();
							const VertexBufferMtl& vb = m_vertexBuffers[currentState.m_stream[idx].m_handle.idx];
							const uint16_t decl = isValid(draw.m_stream[idx].m_layoutHandle) ? draw.m_stream[idx].m_layoutHandle.idx : vb.m_layoutHandle.idx;
							const VertexLayout& layout = m_vertexLayouts[decl];
							numVertices = bx::min(numVertices, vb.m_size/layout.m_stride);
						}
					}

					uint32_t numIndices        = 0;
					uint32_t numPrimsSubmitted = 0;
					uint32_t numInstances      = 0;
					uint32_t numPrimsRendered  = 0;
					uint32_t numDrawIndirect   = 0;

					if (hasOcclusionQuery)
					{
						m_occlusionQuery.begin(rce, _render, draw.m_occlusionQuery);
					}

					if (isValid(draw.m_indirectBuffer) )
					{
						const VertexBufferMtl& vb = m_vertexBuffers[draw.m_indirectBuffer.idx];

						if (isValid(draw.m_indexBuffer) )
						{
							const bool isIndex16           = draw.isIndex16();
							const MTL::IndexType indexFormat = isIndex16 ? (MTL::IndexType)MTL::IndexTypeUInt16 : (MTL::IndexType)MTL::IndexTypeUInt32;
							const IndexBufferMtl& ib       = m_indexBuffers[draw.m_indexBuffer.idx];

							numDrawIndirect = UINT32_MAX == draw.m_numIndirect
								? vb.m_size/BGFX_CONFIG_DRAW_INDIRECT_STRIDE
								: draw.m_numIndirect
								;

							for (uint32_t ii = 0; ii < numDrawIndirect; ++ii)
							{
								rce->drawIndexedPrimitives(prim.m_type, indexFormat, ib.m_ptr, 0, vb.m_ptr, (draw.m_startIndirect + ii )* BGFX_CONFIG_DRAW_INDIRECT_STRIDE);
							}
						}
						else
						{
							numDrawIndirect = UINT32_MAX == draw.m_numIndirect
								? vb.m_size/BGFX_CONFIG_DRAW_INDIRECT_STRIDE
								: draw.m_numIndirect
								;

							for (uint32_t ii = 0; ii < numDrawIndirect; ++ii)
							{
								rce->drawPrimitives(prim.m_type, vb.m_ptr, (draw.m_startIndirect + ii) * BGFX_CONFIG_DRAW_INDIRECT_STRIDE);
							}
						}
					}
					else
					{
						if (isValid(draw.m_indexBuffer) )
						{
							const bool isIndex16           = draw.isIndex16();
							const uint32_t indexSize       = isIndex16 ? 2 : 4;
							const MTL::IndexType indexFormat = isIndex16 ? (MTL::IndexType)MTL::IndexTypeUInt16 : (MTL::IndexType)MTL::IndexTypeUInt32;
							const IndexBufferMtl& ib       = m_indexBuffers[draw.m_indexBuffer.idx];

							if (UINT32_MAX == draw.m_numIndices)
							{
								numIndices        = ib.m_size/indexSize;
								numPrimsSubmitted = numIndices/prim.m_div - prim.m_sub;
								numInstances      = draw.m_numInstances;
								numPrimsRendered  = numPrimsSubmitted*draw.m_numInstances;

								rce->drawIndexedPrimitives(prim.m_type, numIndices, indexFormat, ib.m_ptr, 0, draw.m_numInstances);
							}
							else if (prim.m_min <= draw.m_numIndices)
							{
								numIndices        = draw.m_numIndices;
								numPrimsSubmitted = numIndices/prim.m_div - prim.m_sub;
								numInstances      = draw.m_numInstances;
								numPrimsRendered  = numPrimsSubmitted*draw.m_numInstances;

								rce->drawIndexedPrimitives(prim.m_type, numIndices, indexFormat, ib.m_ptr, draw.m_startIndex * indexSize,numInstances);
							}
						}
						else
						{
							numPrimsSubmitted = numVertices/prim.m_div - prim.m_sub;
							numInstances      = draw.m_numInstances;
							numPrimsRendered  = numPrimsSubmitted*draw.m_numInstances;

							rce->drawPrimitives(prim.m_type, 0, numVertices, draw.m_numInstances);
						}
					}

					if (hasOcclusionQuery)
					{
						m_occlusionQuery.end(rce);
					}

					statsNumPrimsSubmitted[primIndex] += numPrimsSubmitted;
					statsNumPrimsRendered[primIndex]  += numPrimsRendered;
					statsNumInstances[primIndex]      += numInstances;
					statsNumDrawIndirect[primIndex]   += numDrawIndirect;
					statsNumIndices                   += numIndices;
				}
			}

			if (wasCompute)
			{
				invalidateCompute();

				setViewType(viewName, "C");
				BGFX_MTL_PROFILER_END();
				BGFX_MTL_PROFILER_BEGIN(view, kColorCompute);
			}

			profiler.blit(this, bs, BGFX_CONFIG_MAX_VIEWS);
			submitBlit(bs, BGFX_CONFIG_MAX_VIEWS);

			if (0 < _render->m_numRenderItems)
			{
				captureElapsed = -bx::getHPCounter();
				capture();
				rce = m_renderCommandEncoder;
				captureElapsed += bx::getHPCounter();

				profiler.end();
			}
		}

		if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
		{
			if (0 < _render->m_numRenderItems)
			{
				rce->popDebugGroup();
			}
		}

		BGFX_MTL_PROFILER_END();

		int64_t timeEnd = bx::getHPCounter();
		int64_t frameTime = timeEnd - timeBegin;

		static int64_t min = frameTime;
		static int64_t max = frameTime;
		min = bx::min<int64_t>(min, frameTime);
		max = bx::max<int64_t>(max, frameTime);

		static uint32_t maxGpuLatency = 0;
		static double   maxGpuElapsed = 0.0f;
		double elapsedGpuMs = 0.0;

		do
		{
			double toGpuMs = 1000.0 / double(m_gpuTimer.m_frequency);
			elapsedGpuMs   = m_gpuTimer.m_elapsed * toGpuMs;
			maxGpuElapsed  = elapsedGpuMs > maxGpuElapsed ? elapsedGpuMs : maxGpuElapsed;
		}
		while (m_gpuTimer.get() );

		maxGpuLatency = bx::max<int32_t>(maxGpuLatency, m_gpuTimer.m_control.getNumUsed()-1);

		const int64_t timerFreq = bx::getHPFrequency();

		Stats& perfStats = _render->m_perfStats;
		perfStats.cpuTimeBegin  = timeBegin;
		perfStats.cpuTimeEnd    = timeEnd;
		perfStats.cpuTimerFreq  = timerFreq;
		perfStats.gpuTimeBegin  = m_gpuTimer.m_begin;
		perfStats.gpuTimeEnd    = m_gpuTimer.m_end;
		perfStats.gpuTimerFreq  = m_gpuTimer.m_frequency;
		perfStats.numDraw       = statsKeyType[0];
		perfStats.numCompute    = statsKeyType[1];
		perfStats.numBlit       = _render->m_numBlitItems;
		perfStats.numBlitRepack = _render->m_numBlitRepack;
		perfStats.maxGpuLatency = maxGpuLatency;
		perfStats.gpuFrameNum   = m_gpuTimer.m_frameNum;
		bx::memCopy(perfStats.numPrims, statsNumPrimsRendered, sizeof(perfStats.numPrims) );
		perfStats.gpuMemoryMax  = m_hasRecommendedMaxWorkingSetSize
			? int64_t(m_device->recommendedMaxWorkingSetSize() )
			: -INT64_MAX
			;
		perfStats.gpuMemoryUsed = m_hasCurrentAllocatedSize
			? int64_t(m_device->currentAllocatedSize() )
			: -INT64_MAX
			;

		if (m_hasCurrentAllocatedSize)
		{
			bx::memCopy(perfStats.memoryUsed, m_memoryUsed, sizeof(perfStats.memoryUsed) );
		}

		if (m_transientAliasing)
		{
			perfStats.transientTextureMemoryUsed    = m_transientUsed;
			perfStats.transientTextureMemoryAliased = m_transientNeeded;
		}

		const bool backbufferInUse = false
			||  NULL != m_renderCommandEncoder
			|| (NULL != m_mainFrameBuffer.m_swapChain && NULL != m_mainFrameBuffer.m_swapChain->m_drawableTexture)
			;

		if (backbufferInUse)
		{
			rce = getRenderCommandEncoder();
			rce->setTriangleFillMode(MTL::TriangleFillModeFill);
		}

		if (backbufferInUse
		&&  0 != (_render->m_debug & (BGFX_DEBUG_IFH|BGFX_DEBUG_STATS) ) )
		{
			rce->pushDebugGroup(nsstr("debugstats") );

			TextVideoMem& tvm = m_textVideoMem;

			static int64_t next = timeEnd;

			if (timeEnd >= next)
			{
				next = timeEnd + timerFreq;

				double freq = double(timerFreq);
				double toMs = 1000.0/freq;

				tvm.clear();
				uint16_t pos = 0;
				tvm.printf(0, pos++, BGFX_CONFIG_DEBUG ? 0x8c : 0x8f
					, " %s ("
					  BX_STRINGIZE(METALCPP_VERSION_MAJOR) "."
					  BX_STRINGIZE(METALCPP_VERSION_MINOR) "."
					  BX_STRINGIZE(METALCPP_VERSION_PATCH)
					  ")"
					  " / " BX_COMPILER_NAME
					  " / " BX_CPU_NAME
					  " / " BX_ARCH_NAME
					  " / " BX_PLATFORM_NAME
					  " / Version 1.%d.%d (commit: " BGFX_REV_SHA1 ")"
					, getRendererName()
					, BGFX_API_VERSION
					, BGFX_REV_NUMBER
					);

				tvm.printf(0, pos++, 0x8f, " Device: %s (%s memory)"
					, m_device->name()->utf8String()
					, m_device->hasUnifiedMemory() ? "unified" : "discrete"
					);

				if (0 <= perfStats.gpuMemoryMax
				&&  0 <= perfStats.gpuMemoryUsed)
				{
					char workingSet[16];
					bx::prettify(workingSet, BX_COUNTOF(workingSet), perfStats.gpuMemoryMax);

					char allocated[16];
					bx::prettify(allocated, BX_COUNTOF(allocated), perfStats.gpuMemoryUsed);

					tvm.printf(0, pos++, 0x8f, " Memory: %s, Allocated: %s "
						, workingSet
						, allocated
						);
				}

				pos = 10;
				tvm.printf(10, pos++, 0x8b, "        Frame: %7.3f, % 7.3f \x1f, % 7.3f \x1e [ms] / % 6.2f FPS "
					, double(frameTime)*toMs
					, double(min)*toMs
					, double(max)*toMs
					, freq/frameTime
					);

				const uint32_t msaa = (m_mainSwapChain.flags&BGFX_SWAP_CHAIN_MSAA_MASK)>>BGFX_SWAP_CHAIN_MSAA_SHIFT;
				tvm.printf(10, pos++, 0x8b, "  Reset flags: [%c] vsync, [%c] MSAAx%d, [%c] MaxAnisotropy "
					, !!(m_reset&BGFX_RESET_VSYNC) ? '\xfe' : ' '
					, 0 != msaa ? '\xfe' : ' '
					, 1<<msaa
					, !!(m_reset&BGFX_RESET_MAXANISOTROPY) ? '\xfe' : ' '
					);

				double elapsedCpuMs = double(frameTime)*toMs;
				tvm.printf(10, pos++, 0x8b, "    Submitted: %5d (draw %5d, compute %4d) / Binds: %4d / CPU %3.4f [ms] %c GPU %3.4f [ms] (latency %d)"
					, _render->m_numRenderItems
					, statsKeyType[0]
					, statsKeyType[1]
					, _render->m_numRenderBinds
					, elapsedCpuMs
					, elapsedCpuMs > maxGpuElapsed ? '>' : '<'
					, maxGpuElapsed
					, maxGpuLatency
					);
				maxGpuLatency = 0;
				maxGpuElapsed = 0.0;

				for (uint32_t ii = 0; ii < Topology::Count; ++ii)
				{
					tvm.printf(10, pos++, 0x8b, "   %10s: %7d (#inst: %5d), submitted: %7d"
						, getName(Topology::Enum(ii) )
						, statsNumPrimsRendered[ii]
						, statsNumInstances[ii]
						, statsNumPrimsSubmitted[ii]
						);
				}

				tvm.printf(10, pos++, 0x8b, "      Indices: %7d ", statsNumIndices);
				tvm.printf(10, pos++, 0x8b, "     DVB size: %7d ", _render->m_vboffset);
				tvm.printf(10, pos++, 0x8b, "     DIB size: %7d ", _render->m_iboffset);

				pos++;
				double captureMs = double(captureElapsed)*toMs;
				tvm.printf(10, pos++, 0x8b, "     Capture: %3.4f [ms]", captureMs);

				uint8_t attr[2] = { 0x8c, 0x8a };
				uint8_t attrIndex = _render->m_waitSubmit < _render->m_waitRender;

				tvm.printf(10, pos++, attr[attrIndex    &1], " Submit wait: %3.4f [ms]", _render->m_waitSubmit*toMs);
				tvm.printf(10, pos++, attr[(attrIndex+1)&1], " Render wait: %3.4f [ms]", _render->m_waitRender*toMs);

				min = frameTime;
				max = frameTime;
			}

			dbgTextSubmit(this, _textVideoMemBlitter, tvm, _render->m_debugFrameBuffer, _render->m_debugTextScale);
			rce = m_renderCommandEncoder;

			rce->popDebugGroup();
		}
		else if (backbufferInUse
		     &&  0 != (_render->m_debug & BGFX_DEBUG_TEXT) )
		{
			rce->pushDebugGroup(nsstr("debugtext") );

			dbgTextSubmit(this, _textVideoMemBlitter, _render->m_textVideoMem, _render->m_debugFrameBuffer, _render->m_debugTextScale);
			rce = m_renderCommandEncoder;

			rce->popDebugGroup();
		}

		endEncoding();

		m_renderCommandEncoderFbh = BGFX_INVALID_HANDLE;
		m_renderTargetWidth  = 0;
		m_renderTargetHeight = 0;

		for (uint32_t ii = 0, num = m_numWindows; ii < num; ++ii)
		{
			FrameBufferMtl& frameBuffer = getFrameBuffer(m_windows[ii]);

			SwapChainMtl* swapChain = frameBuffer.m_swapChain;

			if (NULL == swapChain
			||  NULL == swapChain->m_screenshotTarget)
			{
				continue;
			}

			MTL::RenderPassDescriptor* renderPassDescriptor = newRenderPassDescriptor();
			renderPassDescriptor->colorAttachments()->object(0)->setTexture(swapChain->currentDrawableTexture() );
			renderPassDescriptor->colorAttachments()->object(0)->setStoreAction(MTL::StoreActionStore);

			rce = m_commandBuffer->renderCommandEncoder(renderPassDescriptor);

			MTL_RELEASE(renderPassDescriptor, 0);

			rce->setCullMode( (MTL::CullMode)MTL::CullModeNone);

			rce->setRenderPipelineState(getScreenshotBlitRenderPipelineState(getSwapChainPixelFormat(swapChain) ) );

			const MTL::SamplerState* samplerState = getSamplerState(0
				| BGFX_SAMPLER_U_CLAMP
				| BGFX_SAMPLER_V_CLAMP
				| BGFX_SAMPLER_MIN_POINT
				| BGFX_SAMPLER_MAG_POINT
				| BGFX_SAMPLER_MIP_POINT
				);

			rce->setFragmentSamplerState(samplerState, 0);
			rce->setFragmentTexture(swapChain->m_screenshotTarget, 0);

			rce->drawPrimitives(MTL::PrimitiveTypeTriangle, 0, 3, 1);

			rce->endEncoding();
		}

		m_uniformScratchBuffer.end();
		m_bufferIndex = (m_bufferIndex + 1) % BGFX_CONFIG_MAX_FRAME_LATENCY;

		if (NULL != m_commandBuffer)
		{
			m_gpuTimer.addHandlers(m_commandBuffer, _render->m_frameNum);

			m_cmd.kick(true, false);
			m_commandBuffer = NULL;
		}

		if (_render->m_capture)
		{
			MTL::CaptureManager* captureMgr = getSharedCaptureManager();

			if (captureMgr->isCapturing() )
			{
				captureMgr->stopCapture();
			}
		}
	}

} /* namespace mtl */ } // namespace bgfx

#else

namespace bgfx { namespace mtl
	{
		RendererContextI* rendererCreate(const Init& _init)
		{
			BX_UNUSED(_init);
			return NULL;
		}

		void rendererDestroy()
		{
		}
	} /* namespace mtl */ } // namespace bgfx

#endif // BGFX_CONFIG_RENDERER_METAL
