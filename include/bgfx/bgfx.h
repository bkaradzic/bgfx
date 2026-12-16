/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

/*
 *
 * AUTO GENERATED! DO NOT EDIT! ( source : temp.bgfx.hpp )
 *
 */

#ifndef BGFX_H_HEADER_GUARD
#define BGFX_H_HEADER_GUARD

#include <stdarg.h> // va_list
#include <stdint.h> // uint32_t
#include <stdlib.h> // NULL

#include "defines.h"

///
#define BGFX_HANDLE(_name)                                                           \
	struct _name { uint16_t idx; };                                                  \
	inline bool isValid(_name _handle) { return bgfx::kInvalidHandle != _handle.idx; }

#define BGFX_INVALID_HANDLE { bgfx::kInvalidHandle }

namespace bx { struct AllocatorI; }

/// BGFX
namespace bgfx
{
	struct CallbackI;

	/// Fatal error enum.
	///
	/// @attention C99's equivalent binding is `bgfx_fatal_t`.
	///
	struct Fatal
	{
		enum Enum
		{
			DebugCheck,
			InvalidShader,
			UnableToInitialize,
			UnableToCreateTexture,
			DeviceLost,

			Count
		};
	};

	/// Renderer backend type enum.
	///
	/// @attention C99's equivalent binding is `bgfx_renderer_type_t`.
	///
	struct RendererType
	{
		/// Renderer types:
		enum Enum
		{
			Noop,       //!< No rendering.
			Agc,        //!< AGC
			Direct3D11, //!< Direct3D 11.0
			Direct3D12, //!< Direct3D 12.0
			Gnm,        //!< GNM
			Metal,      //!< Metal
			Nvn,        //!< NVN
			OpenGLES,   //!< OpenGL ES 3.0+
			OpenGL,     //!< OpenGL 4.3+
			Vulkan,     //!< Vulkan
			WebGPU,     //!< WebGPU

			Count
		};
	};

	/// Access mode enum.
	///
	/// @attention C99's equivalent binding is `bgfx_access_t`.
	///
	struct Access
	{
		/// Access:
		enum Enum
		{
			Read,      //!< Read.
			Write,     //!< Write.
			ReadWrite, //!< Read and write.

			Count
		};
	};

	/// Vertex attribute enum.
	///
	/// @attention C99's equivalent binding is `bgfx_attrib_t`.
	///
	struct Attrib
	{
		/// Corresponds to vertex shader attribute.
		enum Enum
		{
			Position,   //!< a_position
			Normal,     //!< a_normal
			Tangent,    //!< a_tangent
			Bitangent,  //!< a_bitangent
			Color0,     //!< a_color0
			Color1,     //!< a_color1
			Color2,     //!< a_color2
			Color3,     //!< a_color3
			Indices,    //!< a_indices
			Weight,     //!< a_weight
			TexCoord0,  //!< a_texcoord0
			TexCoord1,  //!< a_texcoord1
			TexCoord2,  //!< a_texcoord2
			TexCoord3,  //!< a_texcoord3
			TexCoord4,  //!< a_texcoord4
			TexCoord5,  //!< a_texcoord5
			TexCoord6,  //!< a_texcoord6
			TexCoord7,  //!< a_texcoord7
			TexCoord8,  //!< a_texcoord8
			TexCoord9,  //!< a_texcoord9
			TexCoord10, //!< a_texcoord10
			TexCoord11, //!< a_texcoord11
			TexCoord12, //!< a_texcoord12
			TexCoord13, //!< a_texcoord13
			TexCoord14, //!< a_texcoord14
			TexCoord15, //!< a_texcoord15

			Count
		};
	};

	/// Vertex attribute type enum.
	///
	/// @attention C99's equivalent binding is `bgfx_attrib_type_t`.
	///
	struct AttribType
	{
		/// Attribute types:
		enum Enum
		{
			Int8,   //!< Int8
			Uint8,  //!< Uint8
			Uint10, //!< Uint10, availability depends on: `BGFX_CAPS_VERTEX_ATTRIB_UINT10`.
			Int16,  //!< Int16
			Uint16, //!< Uint16
			Half,   //!< Half.
			Float,  //!< Float
			Int32,  //!< Int32
			Uint32, //!< Uint32

			Count
		};
	};

	/// Texture format enum.
	///
	/// Notation:
	///
	///       RGBA16S
	///       ^   ^ ^
	///       |   | +-- [ ]Unorm
	///       |   |     [F]loat
	///       |   |     [S]norm
	///       |   |     [I]nt
	///       |   |     [U]int
	///       |   +---- Number of bits per component
	///       +-------- Components
	///
	/// @attention Availability depends on Caps (see: formats).
	///
	/// @attention C99's equivalent binding is `bgfx_texture_format_t`.
	///
	struct TextureFormat
	{
		/// Texture formats:
		enum Enum
		{
			BC1,          //!< Block Compression 1. 5-bit R, 6-bit G, 5-bit B, 1-bit A. 4 BPP.
			BC2,          //!< Block Compression 2. 5-bit R, 6-bit G, 5-bit B, 4-bit explicit A. 8 BPP.
			BC3,          //!< Block Compression 3. 5-bit R, 6-bit G, 5-bit B, 8-bit interpolated A. 8 BPP.
			BC4,          //!< Block Compression 4. Single 8-bit red channel, unsigned normalized. 4 BPP.
			BC4S,         //!< Block Compression 4. Single 8-bit red channel, signed normalized. 4 BPP.
			BC5,          //!< Block Compression 5. Two 8-bit channels (RG), unsigned normalized. 8 BPP.
			BC5S,         //!< Block Compression 5. Two 8-bit channels (RG), signed normalized. 8 BPP.
			BC6H,         //!< Block Compression 6H. Three 16-bit floating-point channels (RGB), HDR. 8 BPP.
			BC6HU,        //!< Block Compression 6H. Three 16-bit unsigned floating-point channels (RGB), HDR. 8 BPP.
			BC7,          //!< RGB 4-7 bits per color channel, 0-8 bits alpha. Block Compression 7. High-quality RGBA, 4-7 bits per color, 0-8 bits alpha. 8 BPP.
			ETC1,         //!< Ericsson Texture Compression 1. 8-bit per channel RGB. 4 BPP.
			ETC2,         //!< Ericsson Texture Compression 2. 8-bit per channel RGB. 4 BPP.
			ETC2A,        //!< Ericsson Texture Compression 2 with full alpha. 8-bit per channel RGBA. 8 BPP.
			ETC2A1,       //!< Ericsson Texture Compression 2 with 1-bit punch-through alpha. 4 BPP.
			EACR11,       //!< ETC2 Alpha Compression, single 11-bit red channel, unsigned normalized. 4 BPP.
			EACR11S,      //!< ETC2 Alpha Compression, single 11-bit red channel, signed normalized. 4 BPP.
			EACRG11,      //!< ETC2 Alpha Compression, two 11-bit channels (RG), unsigned normalized. 8 BPP.
			EACRG11S,     //!< ETC2 Alpha Compression, two 11-bit channels (RG), signed normalized. 8 BPP.
			PTC12,        //!< PowerVR Texture Compression v1. 3-channel RGB. 2 BPP.
			PTC14,        //!< PowerVR Texture Compression v1. 3-channel RGB. 4 BPP.
			PTC12A,       //!< PowerVR Texture Compression v1. 4-channel RGBA. 2 BPP.
			PTC14A,       //!< PowerVR Texture Compression v1. 4-channel RGBA. 4 BPP.
			PTC22,        //!< PowerVR Texture Compression v2. 4-channel RGBA. 2 BPP.
			PTC24,        //!< PowerVR Texture Compression v2. 4-channel RGBA. 4 BPP.
			ATC,          //!< AMD Texture Compression. 3-channel RGB. 4 BPP.
			ATCE,         //!< AMD Texture Compression with explicit alpha. 4-channel RGBA. 8 BPP.
			ATCI,         //!< AMD Texture Compression with interpolated alpha. 4-channel RGBA. 8 BPP.
			ASTC4x4,      //!< Adaptive Scalable Texture Compression, 4x4 block, RGBA. 8.00 BPP.
			ASTC5x4,      //!< Adaptive Scalable Texture Compression, 5x4 block, RGBA. 6.40 BPP.
			ASTC5x5,      //!< Adaptive Scalable Texture Compression, 5x5 block, RGBA. 5.12 BPP.
			ASTC6x5,      //!< Adaptive Scalable Texture Compression, 6x5 block, RGBA. 4.27 BPP.
			ASTC6x6,      //!< Adaptive Scalable Texture Compression, 6x6 block, RGBA. 3.56 BPP.
			ASTC8x5,      //!< Adaptive Scalable Texture Compression, 8x5 block, RGBA. 3.20 BPP.
			ASTC8x6,      //!< Adaptive Scalable Texture Compression, 8x6 block, RGBA. 2.67 BPP.
			ASTC8x8,      //!< Adaptive Scalable Texture Compression, 8x8 block, RGBA. 2.00 BPP.
			ASTC10x5,     //!< Adaptive Scalable Texture Compression, 10x5 block, RGBA. 2.56 BPP.
			ASTC10x6,     //!< Adaptive Scalable Texture Compression, 10x6 block, RGBA. 2.13 BPP.
			ASTC10x8,     //!< Adaptive Scalable Texture Compression, 10x8 block, RGBA. 1.60 BPP.
			ASTC10x10,    //!< Adaptive Scalable Texture Compression, 10x10 block, RGBA. 1.28 BPP.
			ASTC12x10,    //!< Adaptive Scalable Texture Compression, 12x10 block, RGBA. 1.07 BPP.
			ASTC12x12,    //!< Adaptive Scalable Texture Compression, 12x12 block, RGBA. 0.89 BPP.
			Unknown,      //!< Compressed formats above.
			R1,           //!< 1-bit single-channel red. Monochrome, 1-bit per pixel. 1 BPP.
			A8,           //!< 8-bit single-channel alpha, unsigned normalized. 8 BPP.
			R8,           //!< 8-bit single-channel red, unsigned normalized. 8 BPP.
			R8I,          //!< 8-bit single-channel red, signed integer. 8 BPP.
			R8U,          //!< 8-bit single-channel red, unsigned integer. 8 BPP.
			R8S,          //!< 8-bit single-channel red, signed normalized. 8 BPP.
			R16,          //!< 16-bit single-channel red, unsigned normalized. 16 BPP.
			R16I,         //!< 16-bit single-channel red, signed integer. 16 BPP.
			R16U,         //!< 16-bit single-channel red, unsigned integer. 16 BPP.
			R16F,         //!< 16-bit single-channel red, half-precision floating point. 16 BPP.
			R16S,         //!< 16-bit single-channel red, signed normalized. 16 BPP.
			R32I,         //!< 32-bit single-channel red, signed integer. 32 BPP.
			R32U,         //!< 32-bit single-channel red, unsigned integer. 32 BPP.
			R32F,         //!< 32-bit single-channel red, full-precision floating point. 32 BPP.
			RG8,          //!< Two 8-bit channels (red, green), unsigned normalized. 16 BPP.
			RG8I,         //!< Two 8-bit channels (red, green), signed integer. 16 BPP.
			RG8U,         //!< Two 8-bit channels (red, green), unsigned integer. 16 BPP.
			RG8S,         //!< Two 8-bit channels (red, green), signed normalized. 16 BPP.
			RG16,         //!< Two 16-bit channels (red, green), unsigned normalized. 32 BPP.
			RG16I,        //!< Two 16-bit channels (red, green), signed integer. 32 BPP.
			RG16U,        //!< Two 16-bit channels (red, green), unsigned integer. 32 BPP.
			RG16F,        //!< Two 16-bit channels (red, green), half-precision floating point. 32 BPP.
			RG16S,        //!< Two 16-bit channels (red, green), signed normalized. 32 BPP.
			RG32I,        //!< Two 32-bit channels (red, green), signed integer. 64 BPP.
			RG32U,        //!< Two 32-bit channels (red, green), unsigned integer. 64 BPP.
			RG32F,        //!< Two 32-bit channels (red, green), full-precision floating point. 64 BPP.
			RGB8,         //!< Three 8-bit channels (red, green, blue), unsigned normalized. 24 BPP.
			RGB8I,        //!< Three 8-bit channels (red, green, blue), signed integer. 24 BPP.
			RGB8U,        //!< Three 8-bit channels (red, green, blue), unsigned integer. 24 BPP.
			RGB8S,        //!< Three 8-bit channels (red, green, blue), signed normalized. 24 BPP.
			RGB9E5F,      //!< Shared-exponent RGB. 9 bits per RGB channel with a shared 5-bit exponent, floating point. 32 BPP.
			BGRA8,        //!< Four 8-bit channels (blue, green, red, alpha), unsigned normalized. BGRA byte order. 32 BPP.
			RGBA8,        //!< Four 8-bit channels (red, green, blue, alpha), unsigned normalized. 32 BPP.
			RGBA8I,       //!< Four 8-bit channels (red, green, blue, alpha), signed integer. 32 BPP.
			RGBA8U,       //!< Four 8-bit channels (red, green, blue, alpha), unsigned integer. 32 BPP.
			RGBA8S,       //!< Four 8-bit channels (red, green, blue, alpha), signed normalized. 32 BPP.
			RGBA16,       //!< Four 16-bit channels (red, green, blue, alpha), unsigned normalized. 64 BPP.
			RGBA16I,      //!< Four 16-bit channels (red, green, blue, alpha), signed integer. 64 BPP.
			RGBA16U,      //!< Four 16-bit channels (red, green, blue, alpha), unsigned integer. 64 BPP.
			RGBA16F,      //!< Four 16-bit channels (red, green, blue, alpha), half-precision floating point. 64 BPP.
			RGBA16S,      //!< Four 16-bit channels (red, green, blue, alpha), signed normalized. 64 BPP.
			RGBA32I,      //!< Four 32-bit channels (red, green, blue, alpha), signed integer. 128 BPP.
			RGBA32U,      //!< Four 32-bit channels (red, green, blue, alpha), unsigned integer. 128 BPP.
			RGBA32F,      //!< Four 32-bit channels (red, green, blue, alpha), full-precision floating point. 128 BPP.
			B5G6R5,       //!< Packed 16-bit, 5-bit blue, 6-bit green, 5-bit red. BGR byte order, unsigned normalized. 16 BPP.
			R5G6B5,       //!< Packed 16-bit, 5-bit red, 6-bit green, 5-bit blue. RGB byte order, unsigned normalized. 16 BPP.
			BGRA4,        //!< Packed 16-bit, 4-bit per channel (blue, green, red, alpha). BGRA byte order, unsigned normalized. 16 BPP.
			RGBA4,        //!< Packed 16-bit, 4-bit per channel (red, green, blue, alpha), unsigned normalized. 16 BPP.
			BGR5A1,       //!< Packed 16-bit, 5-bit blue, 5-bit green, 5-bit red, 1-bit alpha. BGRA byte order, unsigned normalized. 16 BPP.
			RGB5A1,       //!< Packed 16-bit, 5-bit red, 5-bit green, 5-bit blue, 1-bit alpha, unsigned normalized. 16 BPP.
			RGB10A2,      //!< Packed 32-bit, 10-bit red, 10-bit green, 10-bit blue, 2-bit alpha, unsigned normalized. 32 BPP.
			RGB10A2U,     //!< Packed 32-bit, 10-bit red, 10-bit green, 10-bit blue, 2-bit alpha, unsigned integer. 32 BPP.
			RG11B10F,     //!< Packed 32-bit, 11-bit red, 11-bit green, 10-bit blue, unsigned floating point. No alpha. 32 BPP.
			UnknownDepth, //!< Depth formats below.
			D16,          //!< 16-bit depth, unsigned normalized. 16 BPP.
			D24,          //!< 24-bit depth, unsigned normalized (stored as 32-bit with 8 bits unused). 32 BPP.
			D24S8,        //!< 24-bit depth, unsigned normalized, with 8-bit stencil. 32 BPP.
			D32,          //!< 32-bit depth, unsigned normalized. 32 BPP.
			D16F,         //!< 16-bit depth, floating point. 16 BPP.
			D24F,         //!< 24-bit depth, floating point (stored as 32-bit). 32 BPP.
			D32F,         //!< 32-bit depth, floating point. 32 BPP.
			D32FS8,       //!< 32-bit depth, floating point, with 8-bit stencil (stored as 64-bit). 64 BPP.
			D0S8,         //!< 8-bit stencil only, no depth. 8 BPP.

			Count
		};
	};

	/// Uniform type enum.
	///
	/// @attention C99's equivalent binding is `bgfx_uniform_type_t`.
	///
	struct UniformType
	{
		/// Uniform types:
		enum Enum
		{
			Sampler, //!< Sampler.
			End,     //!< Reserved, do not use.
			Vec4,    //!< 4 floats vector.
			Mat3,    //!< 3x3 matrix.
			Mat4,    //!< 4x4 matrix.

			Count
		};
	};

	/// Uniform frequency enum.
	///
	/// @attention C99's equivalent binding is `bgfx_uniform_freq_t`.
	///
	struct UniformFreq
	{
		/// Uniform frequency:
		enum Enum
		{
			Draw,  //!< Changing per draw call.
			View,  //!< Changing per view.
			Frame, //!< Changing per frame.

			Count
		};
	};

	/// Swap chain color space: the primaries and the transfer function the color
	/// buffer's values are presented as. The compositor takes them from there to the
	/// display. See: `SwapChain::colorSpace`, `Caps::colorSpace`.
	///
	/// @attention C99's equivalent binding is `bgfx_color_space_t`.
	///
	struct ColorSpace
	{
		/// Color spaces:
		enum Enum
		{
			Srgb,      //!< sRGB: BT.709 primaries, sRGB transfer function.
			DisplayP3, //!< Display P3: P3 primaries, D65 white point, sRGB transfer function.
			ScRgb,     //!< scRGB: BT.709 primaries, linear. 1.0 is SDR white, values above it are brighter (HDR), values below 0.0 are colors outside of BT.709 gamut. Needs floating point color format (`TextureFormat::RGBA16F`).
			Bt2100Pq,  //!< HDR10: BT.2020 primaries, SMPTE ST 2084 (PQ) transfer function. 1.0 is 10000 cd/m^2. Needs at least 10-bit color format (`TextureFormat::RGB10A2`).
			Bt2100Hlg, //!< HLG: BT.2020 primaries, ARIB STD-B67 (HLG) transfer function. Needs at least 10-bit color format (`TextureFormat::RGB10A2`).

			Count
		};
	};

	/// Backbuffer ratio enum.
	///
	/// The ratio is always relative to the window bgfx was initialized with, and is
	/// re-resolved by `bgfx::reset`. It is not relative to whichever window a texture
	/// happens to be rendered to, so on a second window a ratio texture is not
	/// meaningfully sized. For that reason a ratio texture cannot be used as
	/// `SwapChain::depth`.
	///
	/// @attention C99's equivalent binding is `bgfx_backbuffer_ratio_t`.
	///
	struct BackbufferRatio
	{
		/// Backbuffer ratios:
		enum Enum
		{
			Equal,     //!< Equal to the main window's backbuffer.
			Half,      //!< One half size of the main window's backbuffer.
			Quarter,   //!< One quarter size of the main window's backbuffer.
			Eighth,    //!< One eighth size of the main window's backbuffer.
			Sixteenth, //!< One sixteenth size of the main window's backbuffer.
			Double,    //!< Double size of the main window's backbuffer.

			Count
		};
	};

	/// Occlusion query result.
	///
	/// @attention C99's equivalent binding is `bgfx_occlusion_query_result_t`.
	///
	struct OcclusionQueryResult
	{
		/// Occlusion query results:
		enum Enum
		{
			Invisible, //!< Query failed test.
			Visible,   //!< Query passed test.
			NoResult,  //!< Query result is not available yet.

			Count
		};
	};

	/// Video codec enum.
	///
	/// @attention C99's equivalent binding is `bgfx_video_codec_t`.
	///
	struct VideoCodec
	{
		/// Video codecs:
		enum Enum
		{
			H264, //!< H.264 / AVC.
			H265, //!< H.265 / HEVC.
			AV1,  //!< AV1.
			VP9,  //!< VP9.

			Count
		};
	};

	/// Primitive topology.
	///
	/// @attention C99's equivalent binding is `bgfx_topology_t`.
	///
	struct Topology
	{
		/// Primitive topology:
		enum Enum
		{
			TriList,   //!< Triangle list.
			TriStrip,  //!< Triangle strip.
			LineList,  //!< Line list.
			LineStrip, //!< Line strip.
			PointList, //!< Point list.

			Count
		};
	};

	/// Topology conversion function.
	///
	/// @attention C99's equivalent binding is `bgfx_topology_convert_t`.
	///
	struct TopologyConvert
	{
		/// Topology conversion functions:
		enum Enum
		{
			TriListFlipWinding,  //!< Flip winding order of triangle list.
			TriStripFlipWinding, //!< Flip winding order of triangle strip.
			TriListToLineList,   //!< Convert triangle list to line list.
			TriStripToTriList,   //!< Convert triangle strip to triangle list.
			LineStripToLineList, //!< Convert line strip to line list.

			Count
		};
	};

	/// Topology sort order.
	///
	/// @attention C99's equivalent binding is `bgfx_topology_sort_t`.
	///
	struct TopologySort
	{
		/// Topology sort order:
		enum Enum
		{
			DirectionFrontToBackMin,
			DirectionFrontToBackAvg,
			DirectionFrontToBackMax,
			DirectionBackToFrontMin,
			DirectionBackToFrontAvg,
			DirectionBackToFrontMax,
			DistanceFrontToBackMin,
			DistanceFrontToBackAvg,
			DistanceFrontToBackMax,
			DistanceBackToFrontMin,
			DistanceBackToFrontAvg,
			DistanceBackToFrontMax,

			Count
		};
	};

	/// View mode sets draw call sort order.
	///
	/// @attention C99's equivalent binding is `bgfx_view_mode_t`.
	///
	struct ViewMode
	{
		/// View modes:
		enum Enum
		{
			Default,         //!< Default sort order.
			Sequential,      //!< Sort in the same order in which submit calls were called.
			DepthAscending,  //!< Sort draw call depth in ascending order.
			DepthDescending, //!< Sort draw call depth in descending order.

			Count
		};
	};

	/// View stats type.
	///
	/// @attention C99's equivalent binding is `bgfx_view_stats_type_t`.
	///
	struct ViewStatsType
	{
		/// View stats types:
		enum Enum
		{
			Blit,    //!< Blits submitted to the view.
			Compute, //!< Compute dispatches submitted to the view.
			Draw,    //!< Draw calls submitted to the view.

			Count
		};
	};

	/// GPU memory types (`Stats::gpuMemoryUsedByType`):
	///
	/// @attention C99's equivalent binding is `bgfx_memory_type_t`.
	///
	struct MemoryType
	{
		/// GPU memory types:
		enum Enum
		{
			Texture,       //!< Textures, not render targets.
			RenderTarget,  //!< Render target and depth stencil textures, their samples and resolved copies.
			Buffer,        //!< Vertex, index, dynamic, compute, indirect and transient buffers.
			UniformBuffer, //!< Uniform (constant) buffers.
			Staging,       //!< Upload and read back memory.
			SwapChain,     //!< Swap chains' back buffers.
			Internal,      //!< Descriptor heaps, query heaps, scratch, allocators' free and cached memory, and other renderer internals.

			Count
		};
	};

	/// Shading Rate.
	///
	/// @attention C99's equivalent binding is `bgfx_shading_rate_t`.
	///
	struct ShadingRate
	{
		/// Shading rate:
		enum Enum
		{
			Rate1x1, //!< 1x1
			Rate1x2, //!< 1x2
			Rate2x1, //!< 2x1
			Rate2x2, //!< 2x2
			Rate2x4, //!< 2x4
			Rate4x2, //!< 4x2
			Rate4x4, //!< 4x4

			Count
		};
	};

	/// Native window handle type.
	///
	/// @attention C99's equivalent binding is `bgfx_native_window_handle_type_t`.
	///
	struct NativeWindowHandleType
	{
		/// Native Window handle type:
		enum Enum
		{
			Default, //!< Platform default handle type (X11 on Linux).
			Wayland, //!< Wayland.

			Count
		};
	};

	/// Render frame enum.
	///
	/// @attention C99's equivalent binding is `bgfx_render_frame_t`.
	///
	struct RenderFrame
	{
		enum Enum
		{
			NoContext, //!< Renderer context is not created yet.
			Render,    //!< Renderer context is created and rendering.
			Timeout,   //!< Renderer context wait for main thread signal timed out without rendering.
			Exiting,   //!< Renderer context is getting destroyed.

			Count
		};
	};

	constexpr uint16_t kInvalidHandle = UINT16_MAX;

	/// View id.
	typedef uint16_t ViewId;

	BGFX_HANDLE(DynamicIndexBufferHandle)
	BGFX_HANDLE(DynamicVertexBufferHandle)
	BGFX_HANDLE(FrameBufferHandle)
	BGFX_HANDLE(IndexBufferHandle)
	BGFX_HANDLE(IndirectBufferHandle)
	BGFX_HANDLE(OcclusionQueryHandle)
	BGFX_HANDLE(ProgramHandle)
	BGFX_HANDLE(ShaderHandle)
	BGFX_HANDLE(TextureHandle)
	BGFX_HANDLE(UniformHandle)
	BGFX_HANDLE(VertexBufferHandle)
	BGFX_HANDLE(VertexLayoutHandle)

	struct BufferHandle
	{
		enum Enum
		{
			DynamicIndexBuffer,
			DynamicVertexBuffer,
			IndexBuffer,
			IndirectBuffer,
			VertexBuffer,

			Count
		};

		BufferHandle()
			: idx(kInvalidHandle)
			, type(Count)
		{
		}

		BufferHandle(DynamicIndexBufferHandle _handle)
			: idx(_handle.idx)
			, type(DynamicIndexBuffer)
		{
		}

		BufferHandle(DynamicVertexBufferHandle _handle)
			: idx(_handle.idx)
			, type(DynamicVertexBuffer)
		{
		}

		BufferHandle(IndexBufferHandle _handle)
			: idx(_handle.idx)
			, type(IndexBuffer)
		{
		}

		BufferHandle(IndirectBufferHandle _handle)
			: idx(_handle.idx)
			, type(IndirectBuffer)
		{
		}

		BufferHandle(VertexBufferHandle _handle)
			: idx(_handle.idx)
			, type(VertexBuffer)
		{
		}

		uint16_t idx;
		uint16_t type;
	};

	inline bool isValid(BufferHandle _handle) { return bgfx::kInvalidHandle != _handle.idx; }

	/// Renderer capabilities.
	///
	/// @attention C99's equivalent binding is `bgfx_caps_t`.
	///
	struct Caps
	{
		struct GPU
		{
			uint16_t vendorId; //!< Vendor PCI id. See `BGFX_PCI_ID_*`.
			uint16_t deviceId; //!< Device id.
		};

		struct Limits
		{
			uint32_t maxDrawCalls;            //!< Maximum number of draw calls.
			uint32_t maxBlits;                //!< Maximum number of blit calls.
			uint32_t maxTextureSize;          //!< Maximum texture size.
			uint32_t maxTextureLayers;        //!< Maximum texture layers.
			uint32_t maxViews;                //!< Maximum number of views.
			uint32_t maxFrameBuffers;         //!< Maximum number of frame buffer handles.
			uint32_t maxFBAttachments;        //!< Maximum number of frame buffer attachments.
			uint32_t maxPrograms;             //!< Maximum number of program handles.
			uint32_t maxShaders;              //!< Maximum number of shader handles.
			uint32_t maxTextures;             //!< Maximum number of texture handles.
			uint32_t maxTextureSamplers;      //!< Maximum number of texture samplers.
			uint32_t maxComputeBindings;      //!< Maximum number of compute bindings.
			uint32_t maxVertexLayouts;        //!< Maximum number of vertex format layouts.
			uint32_t maxVertexStreams;        //!< Maximum number of vertex streams.
			uint32_t maxVertexAttributes;     //!< Maximum number of vertex attributes.
			uint32_t maxInstanceData;         //!< Maximum number of instance data slots.
			uint32_t maxIndexBuffers;         //!< Maximum number of index buffer handles.
			uint32_t maxVertexBuffers;        //!< Maximum number of vertex buffer handles.
			uint32_t maxDynamicIndexBuffers;  //!< Maximum number of dynamic index buffer handles.
			uint32_t maxDynamicVertexBuffers; //!< Maximum number of dynamic vertex buffer handles.
			uint32_t maxUniforms;             //!< Maximum number of uniform handles.
			uint32_t maxOcclusionQueries;     //!< Maximum number of occlusion query handles.
			uint32_t maxEncoders;             //!< Maximum number of encoder threads.
			uint32_t minResourceCbSize;       //!< Minimum resource command buffer size.
			uint32_t minTransientVbSize;      //!< Minimum transient vertex buffer size, it grows on demand.
			uint32_t minTransientIbSize;      //!< Minimum transient index buffer size, it grows on demand.
			uint32_t minUniformBufferSize;    //!< Mimimum uniform buffer size.
			uint32_t minUniformCacheSize;     //!< Minimum view and frame uniform cache size.
			uint32_t blitRowPitchAlign;       //!< Row pitch alignment, in bytes, that buffer to texture blit copies
			                                  ///  natively. Any other `BufferRegion::rowPitch` is repacked internally.
			uint32_t blitOffsetAlign;         //!< Offset alignment, in bytes, that buffer to texture blit copies
			                                  ///  natively. Any other `BufferRegion::offset` is repacked internally.
		};

		RendererType::Enum rendererType;        //!< Renderer backend type. See: `bgfx::RendererType`
		uint64_t supported;                     //!< Supported functionality.
		                                        ///    @attention See `BGFX_CAPS_*` flags at https://bkaradzic.github.io/bgfx/bgfx.html#available-caps
		uint16_t vendorId;                      //!< Selected GPU vendor PCI id.
		uint16_t deviceId;                      //!< Selected GPU device id.
		bool homogeneousDepth;                  //!< True when NDC depth is in [-1, 1] range, otherwise its [0, 1].
		bool originBottomLeft;                  //!< True when NDC origin is at bottom left.
		uint8_t numGPUs;                        //!< Number of enumerated GPUs.
		GPU gpu[4];                             //!< Enumerated GPUs.
		Limits limits;                          //!< Renderer runtime limits.
		bool colorSpace[ColorSpace::Count];     //!< Swap chain color spaces the window bgfx was initialized with can be
		                                        ///  presented in: true for each `ColorSpace::Enum` it can. `ColorSpace::Srgb`
		                                        ///  always is. See: `SwapChain::colorSpace`.
		uint32_t formats[TextureFormat::Count]; //!< Supported texture format capabilities flags:
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_NONE` - Texture format is not supported.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_2D` - Texture format is supported.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB` - Texture as sRGB format is supported.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED` - Texture format is emulated.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_3D` - Texture format is supported.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB` - Texture as sRGB format is supported.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED` - Texture format is emulated.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_CUBE` - Texture format is supported.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB` - Texture as sRGB format is supported.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED` - Texture format is emulated.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_VERTEX` - Texture format can be used from vertex shader.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ` - Texture format can be used as image
		                                        ///      and read from.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE` - Texture format can be used as image
		                                        ///      and written to.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER` - Texture format can be used as frame
		                                        ///      buffer.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2`, `_X4`, `_X8`, `_X16` - Texture
		                                        ///      format can be used as MSAA frame buffer with that many samples. A
		                                        ///      `BGFX_TEXTURE_RT_MSAA_X*` request is clamped to the highest one set.
		                                        ///      `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA` is the mask of all of them.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_MSAA` - Texture can be sampled as MSAA.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN` - Texture format supports auto-generated
		                                        ///      mips.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER` - Texture format can be used as back buffer format.
		                                        ///    - `BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST` - Texture format can be used as video
		                                        ///      decode destination.
		uint32_t codecs[VideoCodec::Count];     //!< Supported video codec capabilities flags. A non-zero entry means the codec is
		                                        ///  supported for hardware decode; bits describe sample depths and chroma
		                                        ///  subsamplings:
		                                        ///    - `BGFX_CAPS_VIDEO_CODEC_NONE` - Video codec is not supported.
		                                        ///    - `BGFX_CAPS_VIDEO_CODEC_BIT_8` - 8-bit sample depth is supported.
		                                        ///    - `BGFX_CAPS_VIDEO_CODEC_BIT_10` - 10-bit sample depth is supported.
		                                        ///    - `BGFX_CAPS_VIDEO_CODEC_BIT_12` - 12-bit sample depth is supported.
		                                        ///    - `BGFX_CAPS_VIDEO_CODEC_CHROMA_420` - 4:2:0 chroma subsampling is supported.
		                                        ///    - `BGFX_CAPS_VIDEO_CODEC_CHROMA_422` - 4:2:2 chroma subsampling is supported.
		                                        ///    - `BGFX_CAPS_VIDEO_CODEC_CHROMA_444` - 4:4:4 chroma subsampling is supported.
	};

	/// Internal data.
	///
	/// @attention C99's equivalent binding is `bgfx_internal_data_t`.
	///
	struct InternalData
	{
		const Caps* caps; //!< Renderer capabilities.
		void* context;    //!< GL context, or D3D device.
		void* queue;      //!< D3D12 or Metal command queue.
	};

	/// Platform data.
	///
	/// @attention C99's equivalent binding is `bgfx_platform_data_t`.
	///
	struct PlatformData
	{
		PlatformData();

		void* context;                     //!< GL context, D3D device, or Vulkan device. If `NULL`, bgfx
		                                   ///  will create context/device.
		void* queue;                       //!< D3D12 or Metal command queue. If `NULL` bgfx will create queue.
		NativeWindowHandleType::Enum type; //!< Handle type. Needed for platforms having more than one option.
	};

	/// Swap chain description.
	///
	/// @attention C99's equivalent binding is `bgfx_swap_chain_t`.
	///
	struct SwapChain
	{
		SwapChain();

		void* nwh;                              //!< Native window handle. If `NULL`, bgfx will create a headless
		                                        ///  context/device, provided the rendering API supports it.
		void* ndt;                              //!< Native display type (*nix specific). A window that leaves this
		                                        ///  `NULL` uses the one the main window was initialized with.
		uint32_t width;                         //!< Swap chain width.
		uint32_t height;                        //!< Swap chain height.
		uint32_t flags;                         //!< See: `BGFX_SWAP_CHAIN_*`.
		TextureFormat::Enum formatColor;        //!< Color format.
		ColorSpace::Enum colorSpace;            //!< Color space the color buffer's values are in. `ColorSpace::Count` leaves it
		                                        ///  to `BGFX_SWAP_CHAIN_HDR10` and `formatColor`: with the flag set
		                                        ///  `TextureFormat::RGBA16F` is `ColorSpace::ScRgb` and `TextureFormat::RGB10A2`
		                                        ///  is `ColorSpace::Bt2100Pq`, otherwise it is the platform's default (sRGB; on
		                                        ///  macOS and iOS the display's own, not color managed). A color space
		                                        ///  `Caps::colorSpace` doesn't have, or the window's surface has no `formatColor`
		                                        ///  for, is ignored.
		TextureFormat::Enum formatDepthStencil; //!< Depth/stencil format, or `TextureFormat::Count` for no depth. Ignored
		                                        ///  when `depth` is valid.
		TextureHandle depth;                    //!< Depth attachment. Must be created with `BGFX_TEXTURE_RT`, and match the
		                                        ///  swap chain width, height and sample count. When invalid, bgfx creates and
		                                        ///  owns a depth surface per `formatDepthStencil`. A texture supplied here is
		                                        ///  never destroyed by bgfx, and may be shared by several same-size swap chains.
		uint8_t numBackBuffers;                 //!< Number of back buffers.
		uint8_t maxFrameLatency;                //!< Maximum frame latency.
	};

	/// Initialization parameters used by `bgfx::init`.
	///
	/// @attention C99's equivalent binding is `bgfx_init_t`.
	///
	struct Init
	{
		Init();

		struct Limits
		{
			Limits();

			uint16_t maxEncoders;            //!< Maximum number of encoder threads.
			uint32_t numDrawCalls;           //!< Number of draw calls per frame to reserve storage for. Rounded
			                                 ///  up to a multiple of `BGFX_CONFIG_DRAW_CALL_BLOCK`, which is also
			                                 ///  the minimum. This is a reservation, not a limit: submitting more
			                                 ///  than this grows the storage during the frame, up to
			                                 ///  `BGFX_CONFIG_MAX_DRAW_CALLS`. With
			                                 ///  `BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled nothing grows, and
			                                 ///  this is a hard limit that `Caps::Limits::maxDrawCalls` reports
			                                 ///  back; submissions past it are dropped. See
			                                 ///  `Stats::numDrawCallsPeak` to size it.
			uint32_t numDrawCallPeakFrames;  //!< Number of frames the draw-call peak (high-water mark) is observed
			                                 ///  before unused storage is released. Also used for view storage,
			                                 ///  resource command buffers and uniform buffers. Set to 0 to keep
			                                 ///  whatever has been allocated for the lifetime of the context. With
			                                 ///  `BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled draw/blit/rect storage
			                                 ///  is not resized; unused uniform and resource command buffer space
			                                 ///  is still released.
			uint32_t minViews;               //!< Minimum number of views to keep state for. Rounded up to a
			                                 ///  multiple of 64. This is a reservation, not a limit: a view past it
			                                 ///  gets storage when it is first set, up to
			                                 ///  `Caps::Limits::maxViews`, and that storage is released again once
			                                 ///  the views sharing it are all reset. Per-frame view data is sized
			                                 ///  by the views used in a frame, see `numDrawCallPeakFrames`. With
			                                 ///  `BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled storage for all views
			                                 ///  is allocated up front.
			uint32_t minResourceCbSize;      //!< Minimum resource command buffer size.
			uint32_t minTransientVbSize;     //!< Minimum transient vertex buffer size, it grows on demand.
			uint32_t minTransientIbSize;     //!< Minimum transient index buffer size, it grows on demand.
			uint32_t minUniformBufferSize;   //!< Mimimum uniform buffer size.
			uint32_t minUniformCacheSize;    //!< Minimum view and frame uniform cache size. This is a reservation,
			                                 ///  the cache grows on demand.
			uint32_t numTransientKeepFrames; //!< Number of frames a transient texture or frame buffer
			                                 ///  (`bgfx::allocTransientTexture2D`, `bgfx::allocTransientFrameBuffer`)
			                                 ///  no frame allocates is kept, to be allocated again, before it's
			                                 ///  destroyed. Set to 0 to keep them for the lifetime of the context.
			                                 ///  Other values under `BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES` (16) are
			                                 ///  raised to it.
		};

		RendererType::Enum type;        //!< Select rendering backend. When set to RendererType::Count
		                                ///  a default rendering backend will be selected appropriate to the platform.
		                                ///  See: `bgfx::RendererType`
		RendererType::Enum backendType; //!< Select native API a layered rendering backend (WebGPU) runs on. When
		                                ///  set to RendererType::Count implementation's default will be selected.
		uint16_t vendorId;              //!< Vendor PCI ID. If set to `BGFX_PCI_ID_NONE`, discrete and integrated
		                                ///  GPUs will be prioritised.
		                                ///    - `BGFX_PCI_ID_NONE` - Autoselect adapter.
		                                ///    - `BGFX_PCI_ID_SOFTWARE_RASTERIZER` - Software rasterizer.
		                                ///    - `BGFX_PCI_ID_AMD` - AMD adapter.
		                                ///    - `BGFX_PCI_ID_APPLE` - Apple adapter.
		                                ///    - `BGFX_PCI_ID_INTEL` - Intel adapter.
		                                ///    - `BGFX_PCI_ID_NVIDIA` - NVIDIA adapter.
		                                ///    - `BGFX_PCI_ID_MICROSOFT` - Microsoft adapter.
		uint16_t deviceId;              //!< Device ID. If set to 0 it will select first device, or device with
		                                ///  matching ID.
		uint64_t capabilities;          //!< Capabilities initialization mask (default: UINT64_MAX).
		bool debug;                     //!< Enable device for debugging.
		uint32_t diagnostics;           //!< Diagnostic flags. See: `BGFX_DIAGNOSTIC_*`.
		bool profile;                   //!< Enable device for profiling.
		bool fallback;                  //!< Enable fallback to next available renderer.
		bool videoDecode;               //!< Enable video decoding.
		PlatformData platformData;      //!< Platform data.
		SwapChain swapChain;            //!< Swap chain for the window bgfx creates its device on.
		                                ///  See: `bgfx::SwapChain`.
		uint32_t reset;                 //!< Device and frame global settings. Anything that is a
		                                ///  property of one surface belongs in `swapChain` instead.
		                                ///  See: `BGFX_RESET_*`.
		Limits limits;                  //!< Configurable runtime limits parameters.
		CallbackI* callback;            //!< Provide application specific callback interface.
		                                ///  See: `bgfx::CallbackI`
		bx::AllocatorI* allocator;      //!< Custom allocator. When a custom allocator is not
		                                ///  specified, bgfx uses the CRT allocator. Bgfx assumes
		                                ///  custom allocator is thread safe.
	};

	/// Memory must be obtained by calling `bgfx::alloc`, `bgfx::copy`, or `bgfx::makeRef`.
	///
	/// @attention It is illegal to create this structure on stack and pass it to any bgfx API.
	///
	/// @attention C99's equivalent binding is `bgfx_memory_t`.
	///
	struct Memory
	{
		uint8_t* data; //!< Pointer to data.
		uint32_t size; //!< Data size.
	};

	/// Transient index buffer.
	///
	/// @attention C99's equivalent binding is `bgfx_transient_index_buffer_t`.
	///
	struct TransientIndexBuffer
	{
		uint8_t* data;            //!< Pointer to data.
		uint32_t size;            //!< Data size.
		uint32_t startIndex;      //!< First index.
		IndexBufferHandle handle; //!< Index buffer handle.
		bool isIndex16;           //!< Index buffer format is 16-bits if true, otherwise it is 32-bit.
	};

	/// Transient vertex buffer.
	///
	/// @attention C99's equivalent binding is `bgfx_transient_vertex_buffer_t`.
	///
	struct TransientVertexBuffer
	{
		uint8_t* data;                   //!< Pointer to data.
		uint32_t size;                   //!< Data size.
		uint32_t startVertex;            //!< First vertex.
		uint16_t stride;                 //!< Vertex stride.
		VertexBufferHandle handle;       //!< Vertex buffer handle.
		VertexLayoutHandle layoutHandle; //!< Vertex layout handle.
	};

	/// Instance data buffer info.
	///
	/// @attention C99's equivalent binding is `bgfx_instance_data_buffer_t`.
	///
	struct InstanceDataBuffer
	{
		uint8_t* data;             //!< Pointer to data.
		uint32_t size;             //!< Data size.
		uint32_t offset;           //!< Offset in vertex buffer.
		uint32_t num;              //!< Number of instances.
		uint16_t stride;           //!< Vertex buffer stride.
		VertexBufferHandle handle; //!< Vertex buffer object handle.
	};

	/// Region of a texture, used as the source or destination of a blit, or as
	/// the region handed to `bgfx::read`.
	///
	/// Every field defaults to zero, and zero always means "the natural whole".
	/// `{ .handle = tex }` therefore addresses all of mip 0.
	///
	/// @attention C99's equivalent binding is `bgfx_texture_region_t`.
	///
	struct TextureRegion
	{
		/// Fill in the region of a plain 2D texture. `mip`, `z` and `depth` are left
		/// at zero, which addresses mip 0 of the only slice a 2D texture has.
		///
		/// @param[in] _handle Texture handle.
		/// @param[in] _x X position of the region.
		/// @param[in] _y Y position of the region.
		/// @param[in] _width Width of the region. 0 uses the rest of the mip from `_x`.
		/// @param[in] _height Height of the region. 0 uses the rest of the mip from `_y`.
		///
		/// @attention C99's equivalent binding is `bgfx_texture_region_init`.
		///
		void init(
			  TextureHandle _handle
			, uint16_t _x = 0
			, uint16_t _y = 0
			, uint16_t _width = 0
			, uint16_t _height = 0
			);

		TextureHandle handle = BGFX_INVALID_HANDLE; //!< Texture handle.
		uint8_t mip = 0;                            //!< Mip level.
		uint16_t x = 0;                             //!< X position of the region.
		uint16_t y = 0;                             //!< Y position of the region.
		uint16_t z = 0;                             //!< If texture is 2D this should be 0. If the texture is a cube map
		                                            ///  this is the cube face, for a 2D array it is the layer, and for a
		                                            ///  3D texture it is the Z position.
		uint16_t width = 0;                         //!< Width of the region. 0 uses the rest of the mip from `x`.
		uint16_t height = 0;                        //!< Height of the region. 0 uses the rest of the mip from `y`.
		uint16_t depth = 0;                         //!< Depth of the region for a 3D texture, or the number of layers or
		                                            ///  cube faces otherwise. 0 uses the rest from `z`.
	};

	/// Region of a buffer, used as the source or destination of a blit, or as the
	/// region handed to `bgfx::read`.
	///
	/// `rowPitch` and `slicePitch` describe how texture data is laid out in the
	/// buffer, and are ignored when the other end of the blit is also a buffer.
	/// Both are in bytes, and 0 selects the tightly packed layout: a row pitch of
	/// the region width in blocks multiplied by the block size, and a slice pitch
	/// of that row pitch multiplied by the region height in blocks.
	///
	/// A pitch the backend cannot copy natively is repacked by bgfx, which costs
	/// an extra pass over the data. `Caps::Limits::blitRowPitchAlign` and
	/// `blitOffsetAlign` report what the backend copies directly, and
	/// `BufferRegion::init` fills in a layout that matches them.
	///
	/// @attention C99's equivalent binding is `bgfx_buffer_region_t`.
	///
	struct BufferRegion
	{
		/// Fill `rowPitch`, `slicePitch` and `size` with the layout the backend copies
		/// fastest for `_texture`, and round `offset` up to `Caps::Limits::blitOffsetAlign`.
		/// `handle` is left untouched, so `size` can be used to create the buffer the
		/// region will point at.
		///
		/// @param[in] _texture Texture region the buffer is copied to or from.
		///
		/// @attention C99's equivalent binding is `bgfx_buffer_region_init_texture`.
		///
		void init(const TextureRegion& _texture);

		/// Fill in the region a blit between two buffers copies. `rowPitch` and
		/// `slicePitch` are left at zero, since neither end of such a blit is a
		/// texture.
		///
		/// @param[in] _handle Buffer handle.
		/// @param[in] _offset Byte offset into the buffer.
		/// @param[in] _size Number of bytes. 0 uses the rest of the buffer.
		///
		/// @attention C99's equivalent binding is `bgfx_buffer_region_init_buffer`.
		///
		void init(
			  BufferHandle _handle
			, uint32_t _offset = 0
			, uint32_t _size = 0
			);

		BufferHandle handle = {}; //!< Buffer handle.
		uint32_t offset = 0;      //!< Byte offset into the buffer.
		uint32_t size = 0;        //!< Number of bytes. Only used when both ends of a blit are
		                          ///  buffers, or by `bgfx::read`. 0 uses the rest of the buffer.
		uint32_t rowPitch = 0;    //!< Distance in bytes between the start of two consecutive rows
		                          ///  of blocks. 0 is tightly packed.
		uint32_t slicePitch = 0;  //!< Distance in bytes between the start of two consecutive
		                          ///  slices, layers or cube faces. 0 is tightly packed.
	};

	/// Texture info.
	///
	/// @attention C99's equivalent binding is `bgfx_texture_info_t`.
	///
	struct TextureInfo
	{
		TextureFormat::Enum format; //!< Texture format.
		uint32_t storageSize;       //!< Total amount of bytes required to store texture.
		uint16_t width;             //!< Texture width.
		uint16_t height;            //!< Texture height.
		uint16_t depth;             //!< Texture depth.
		uint16_t numLayers;         //!< Number of layers in texture array.
		uint8_t numMips;            //!< Number of MIP maps.
		uint8_t bitsPerPixel;       //!< Format bits per pixel.
		bool cubeMap;               //!< Texture is cubemap.
	};

	/// Video decoder initialization. Serialized into the Memory passed to
	/// `createTexture2D`. When the memory blob begins with `magic`, bgfx
	/// infers the texture is a video decode destination (the caller need not set
	/// any extra texture flag). Everything else the renderer needs about the
	/// stream (chroma format, bit depth, profile, level, coded dimensions, DPB
	/// layout, color metadata) is parsed out of the codec parameter sets at
	/// create time.
	///
	/// @attention C99's equivalent binding is `bgfx_video_decoder_init_t`.
	///
	struct VideoDecoderInit
	{
		uint32_t magic;               //!< Structure magic. Must be `BX_MAKEFOURCC('V', 'D', 'I', 0x0)`.
		VideoCodec::Enum codec;       //!< Video codec. See: `VideoCodec::Enum`.
		const uint8_t* parameterSets; //!< Codec parameter sets (Annex B for H.264/H.265, OBUs for AV1, a key frame for VP9).
		uint32_t parameterSetsSize;   //!< Parameter sets size in bytes.
		uint32_t cachedAuBytes;       //!< Soft cap (in bytes) on the streaming access-unit FIFO (when
		                              ///  `BGFX_VIDEO_DECODER_INIT_RETAIN` is NOT set). 0 selects the
		                              ///  default. Ignored in RETAIN mode (the retain cache is unbounded).
		uint8_t flags;                //!< Decoder lifetime flags. See: `BGFX_VIDEO_DECODER_INIT_*`.
	};

	/// One access unit entry inside a `VideoDecoderFrame` batch. The bitstream
	/// for the AU lives at offset `Σ aus[0..ii].size` inside the frame's
	/// `bitstream` buffer (access units are stored back-to-back in decode /
	/// submission order).
	///
	/// @attention C99's equivalent binding is `bgfx_video_decoder_au_t`.
	///
	struct VideoDecoderAu
	{
		uint32_t size; //!< Access unit size in bytes.
		int64_t ptsUs; //!< Presentation timestamp in microseconds for this access unit (container-provided).
	};

	/// Video decoder per-frame submission. Serialized into the Memory passed
	/// to `updateTexture2D` for a video decode destination texture. The
	/// renderer parses the slice / tile-group header out of the bitstream and
	/// translates it to the backend-specific decoder arguments.
	///
	/// A single call may submit a batch of access units: `bitstream` is the
	/// back-to-back concatenation of `numAus` access units, and `aus[ii]`
	/// holds the size and PTS of each. AUs are enqueued in array order
	/// (which is the codec's decode order). Set `numAus == 0` (and
	/// `bitstream == NULL`) for a presentation-only tick that only advances
	/// the playback clock.
	///
	/// The `bitstream` and `aus` pointers must remain valid until bgfx has
	/// consumed the submission (`bgfx::copy` only deep-copies the
	/// `VideoDecoderFrame` struct itself, not the buffers it references).
	///
	/// @attention C99's equivalent binding is `bgfx_video_decoder_frame_t`.
	///
	struct VideoDecoderFrame
	{
		uint32_t magic;             //!< Structure magic. Must be `BX_MAKEFOURCC('V', 'D', 'F', 0x0)`.
		const uint8_t* bitstream;   //!< Concatenated access-unit bitstream (decode order). NULL for presentation-only ticks.
		const VideoDecoderAu* aus;  //!< Per-AU size and PTS array. NULL when `numAus == 0`.
		uint32_t numAus;            //!< Number of access units in this batch. 0 for presentation-only ticks.
		int64_t presentationTimeUs; //!< Current playback wall-clock time. Driver dispatches the picture whose `ptsUs`
		                            ///  best matches. Must be monotonically non-decreasing between non-`SET` calls.
		uint8_t flags;              //!< Per-frame submission flags. See: `BGFX_VIDEO_DECODE_FRAME_*`.
	};

	/// Uniform info.
	///
	/// @attention C99's equivalent binding is `bgfx_uniform_info_t`.
	///
	struct UniformInfo
	{
		char name[256];         //!< Uniform name.
		UniformType::Enum type; //!< Uniform type.
		uint16_t num;           //!< Number of elements in array.
	};

	/// Frame buffer texture attachment info.
	///
	/// @attention C99's equivalent binding is `bgfx_attachment_t`.
	///
	struct Attachment
	{
		/// Init attachment.
		///
		/// @param[in] _handle Render target texture handle.
		/// @param[in] _access Access. See `Access::Enum`.
		/// @param[in] _layer Cubemap side or depth layer/slice to use.
		/// @param[in] _numLayers Number of texture layer/slice(s) in array to use.
		/// @param[in] _mip Mip level.
		/// @param[in] _flags Attachment flags. See: `BGFX_ATTACHMENT_*`
		///
		/// @attention C99's equivalent binding is `bgfx_attachment_init`.
		///
		void init(
			  TextureHandle _handle
			, Access::Enum _access = Access::Write
			, uint16_t _layer = 0
			, uint16_t _numLayers = 1
			, uint16_t _mip = 0
			, uint8_t _flags = BGFX_ATTACHMENT_AUTO_GEN_MIPS
			);

		Access::Enum access;  //!< Attachment access. See `Access::Enum`.
		TextureHandle handle; //!< Render target texture handle.
		uint16_t mip;         //!< Mip level.
		uint16_t layer;       //!< Cubemap side or depth layer/slice to use.
		uint16_t numLayers;   //!< Number of texture layer/slice(s) in array to use.
		uint8_t flags;        //!< Attachment flags. See: `BGFX_ATTACHMENT_*`
	};

	/// Transform data.
	///
	/// @attention C99's equivalent binding is `bgfx_transform_t`.
	///
	struct Transform
	{
		float* data;  //!< Pointer to first 4x4 matrix.
		uint16_t num; //!< Number of matrices.
	};

	/// View stats.
	///
	/// @attention C99's equivalent binding is `bgfx_view_stats_t`.
	///
	struct ViewStats
	{
		char name[256];           //!< View name.
		ViewId view;              //!< View id.
		ViewStatsType::Enum type; //!< View stats type.
		int64_t cpuTimeBegin;     //!< CPU (submit) begin time.
		int64_t cpuTimeEnd;       //!< CPU (submit) end time.
		int64_t gpuTimeBegin;     //!< GPU begin time.
		int64_t gpuTimeEnd;       //!< GPU end time.
		uint32_t gpuFrameNum;     //!< Frame which generated gpuTimeBegin, gpuTimeEnd.
		uint32_t numCalls;        //!< Number of blits, compute dispatches or draw calls submitted to the view, by type.
	};

	/// Encoder stats.
	///
	/// @attention C99's equivalent binding is `bgfx_encoder_stats_t`.
	///
	struct EncoderStats
	{
		int64_t cpuTimeBegin; //!< Encoder thread CPU submit begin time.
		int64_t cpuTimeEnd;   //!< Encoder thread CPU submit end time.
	};

	/// Renderer statistics data.
	///
	/// @remarks All time values are high-resolution timestamps, while
	/// time frequencies define timestamps-per-second for that hardware.
	///
	/// @attention C99's equivalent binding is `bgfx_stats_t`.
	///
	struct Stats
	{
		int64_t cpuTimeFrame;                           //!< CPU time between two `bgfx::frame` calls.
		int64_t cpuTimeBegin;                           //!< Render thread CPU submit begin time.
		int64_t cpuTimeEnd;                             //!< Render thread CPU submit end time.
		int64_t cpuTimerFreq;                           //!< CPU timer frequency. Timestamps-per-second
		int64_t gpuTimeBegin;                           //!< GPU frame begin time.
		int64_t gpuTimeEnd;                             //!< GPU frame end time.
		int64_t gpuTimerFreq;                           //!< GPU timer frequency.
		int64_t waitRender;                             //!< Time spent waiting for render backend thread to finish issuing draw commands to underlying graphics API.
		int64_t waitSubmit;                             //!< Time spent waiting for submit thread to advance to next frame.
		int64_t latencySleep;                           //!< Time `bgfx::frame` slept in low latency mode.
		int64_t latencyTotal;                           //!< Time from simulation start until GPU finished the frame.
		int64_t latencySimulation;                      //!< Simulation, API thread time between `bgfx::frame` calls.
		int64_t latencyRenderSubmit;                    //!< Render thread time issuing the frame to the graphics API.
		int64_t latencyPresent;                         //!< Time spent in present.
		int64_t latencyQueue;                           //!< Time between present and GPU starting the frame.
		int64_t latencyGpu;                             //!< GPU time from start to end of the frame.
		uint32_t numDraw;                               //!< Number of draw calls submitted.
		uint32_t numCompute;                            //!< Number of compute calls submitted.
		uint32_t numBlit;                               //!< Number of blit calls submitted.
		uint32_t numBlitRepack;                         //!< Number of buffer to texture blit calls that had to be repacked,
		                                                ///  because `BufferRegion::rowPitch` or `offset` didn't match
		                                                ///  `Caps::Limits::blitRowPitchAlign` or `blitOffsetAlign`.
		uint32_t numDrawCallsPeak;                      //!< Highest number of draw+compute calls requested in a single
		                                                ///  frame so far (peak demand, before any were dropped). Useful
		                                                ///  to tune `Init::Limits::numDrawCalls`.
		uint32_t maxGpuLatency;                         //!< GPU driver latency.
		uint32_t gpuFrameNum;                           //!< Frame which generated gpuTimeBegin, gpuTimeEnd.
		uint16_t numDynamicIndexBuffers;                //!< Number of used dynamic index buffers.
		uint16_t numDynamicVertexBuffers;               //!< Number of used dynamic vertex buffers.
		uint16_t numFrameBuffers;                       //!< Number of used frame buffers.
		uint16_t numIndexBuffers;                       //!< Number of used index buffers.
		uint16_t numOcclusionQueries;                   //!< Number of used occlusion queries.
		uint16_t numPrograms;                           //!< Number of used programs.
		uint16_t numShaders;                            //!< Number of used shaders.
		uint16_t numTextures;                           //!< Number of used textures.
		uint16_t numUniforms;                           //!< Number of used uniforms.
		uint16_t numVertexBuffers;                      //!< Number of used vertex buffers.
		uint16_t numVertexLayouts;                      //!< Number of used vertex layouts.
		int32_t transientVbUsed;                        //!< Amount of transient vertex buffer used.
		int32_t transientIbUsed;                        //!< Amount of transient index buffer used.
		uint32_t numPrims[Topology::Count];             //!< Number of primitives rendered.
		uint16_t width;                                 //!< Backbuffer width in pixels.
		uint16_t height;                                //!< Backbuffer height in pixels.
		uint16_t textWidth;                             //!< Debug text width in characters.
		uint16_t textHeight;                            //!< Debug text height in characters.
		uint16_t numViewStats;                          //!< Number of view stats. View has one for each type of work
		                                                ///  submitted to it. See: `bgfx::ViewStatsType`
		ViewStats* viewStats;                           //!< Array of View stats.
		uint8_t numEncoders;                            //!< Number of encoders used during frame.
		EncoderStats* encoderStats;                     //!< Array of encoder stats.
		int64_t transientTextureMemoryUsed;             //!< The frame's transient textures' memory
		                                                ///  (`bgfx::allocTransientTexture2D`, 3D, Cube), each its own:
		                                                ///  the renderer's sizes where it aliases them
		                                                ///  (`BGFX_CAPS_TEXTURE_ALIASING`), else an estimate.
		int64_t transientTextureMemoryAliased;          //!< The frame's transient textures' memory placed by their
		                                                ///  lifetimes (their first use to their last, in the views'
		                                                ///  order), sharing it where they don't overlap: the memory
		                                                ///  the renderer needed where it aliases them, else an estimate.
		int64_t gpuMemoryMax;                           //!< Maximum available GPU memory for application.
		int64_t gpuMemoryUsed;                          //!< Amount of GPU memory used by the application.
		int64_t gpuMemoryUsedByType[MemoryType::Count]; //!< GPU memory allocated, by type (`bgfx::MemoryType`): what the
		                                                ///  renderer allocated where it reports it, else an estimate
		                                                ///  (textures and render targets) or -INT64_MAX (not reported).
		int64_t gpuMemoryReusable;                      //!< GPU memory allocated but used by no resource, kept for reuse:
		                                                ///  free space in the renderer's memory pools and freed
		                                                ///  allocations it caches. Part of `gpuMemoryUsed`; new resources
		                                                ///  take it before the renderer allocates more. -INT64_MAX where
		                                                ///  the renderer does not report it.
	};

	/// Vertex layout.
	///
	/// @attention C99's equivalent binding is `bgfx_vertex_layout_t`.
	///
	struct VertexLayout
	{
		VertexLayout();

		/// Start VertexLayout.
		///
		/// @param[in] _rendererType Renderer backend type. See: `bgfx::RendererType`
		///
		/// @returns Returns itself.
		///
		/// @attention C99's equivalent binding is `bgfx_vertex_layout_begin`.
		///
		VertexLayout& begin(RendererType::Enum _rendererType = RendererType::Noop);

		/// Add attribute to VertexLayout.
		///
		/// @param[in] _attrib Attribute semantics. See: `bgfx::Attrib`
		/// @param[in] _num Number of elements 1, 2, 3 or 4.
		/// @param[in] _type Element type.
		/// @param[in] _normalized When using fixed point AttribType (f.e. Uint8)
		///   value will be normalized for vertex shader usage. When normalized
		///   is set to true, AttribType::Uint8 value in range 0-255 will be
		///   in range 0.0-1.0 in vertex shader.
		/// @param[in] _asInt Packaging rule for vertexPack, vertexUnpack, and
		///   vertexConvert for AttribType::Uint8 and AttribType::Int16.
		///   Unpacking code must be implemented inside vertex shader.
		///
		/// @returns Returns itself.
		///
		/// @remarks Must be called between begin/end.
		///
		/// @attention C99's equivalent binding is `bgfx_vertex_layout_add`.
		///
		VertexLayout& add(
			  Attrib::Enum _attrib
			, uint8_t _num
			, AttribType::Enum _type
			, bool _normalized = false
			, bool _asInt = false
			);

		/// Decode attribute.
		///
		/// @param[in] _attrib Attribute semantics. See: `bgfx::Attrib`
		/// @param[out] _num Number of elements.
		/// @param[out] _type Element type.
		/// @param[out] _normalized Attribute is normalized.
		/// @param[out] _asInt Attribute is packed as int.
		///
		/// @attention C99's equivalent binding is `bgfx_vertex_layout_decode`.
		///
		void decode(
			  Attrib::Enum _attrib
			, uint8_t& _num
			, AttribType::Enum& _type
			, bool& _normalized
			, bool& _asInt
			) const;

		/// Returns `true` if VertexLayout contains attribute.
		///
		/// @param[in] _attrib Attribute semantics. See: `bgfx::Attrib`
		///
		/// @returns True if VertexLayout contains attribute.
		///
		bool has(Attrib::Enum _attrib) const { return UINT16_MAX != m_attributes[_attrib]; }

		/// Skip `_num` bytes in vertex stream.
		///
		/// @param[in] _num Number of bytes to skip.
		///
		/// @returns Returns itself.
		///
		/// @attention C99's equivalent binding is `bgfx_vertex_layout_skip`.
		///
		VertexLayout& skip(uint8_t _num);

		/// End VertexLayout.
		///
		/// @attention C99's equivalent binding is `bgfx_vertex_layout_end`.
		///
		void end();

		/// Returns relative attribute offset from the vertex.
		///
		/// @param[in] _attrib Attribute semantics. See: `bgfx::Attrib`
		///
		/// @returns Relative attribute offset from the vertex.
		///
		uint16_t getOffset(Attrib::Enum _attrib) const { return m_offset[_attrib]; }

		/// Returns vertex stride.
		///
		/// @returns Vertex stride.
		///
		uint16_t getStride() const { return m_stride; }

		/// Returns size of vertex buffer for number of vertices.
		///
		/// @param[in] _num Number of vertices.
		///
		/// @returns Size of vertex buffer for number of vertices.
		///
		uint32_t getSize(uint32_t _num) const { return _num*m_stride; }

		uint32_t m_hash;                      //!< Hash.
		uint16_t m_stride;                    //!< Stride.
		uint16_t m_offset[Attrib::Count];     //!< Attribute offsets.
		uint16_t m_attributes[Attrib::Count]; //!< Used attributes.
	};

	/// Encoders are used for submitting draw calls from multiple threads. Only one encoder
	/// per thread should be used. Use `bgfx::begin()` to obtain an encoder for a thread.
	///
	/// @attention C99's equivalent binding is `bgfx_encoder_t`.
	///
	struct Encoder
	{
		/// Sets a debug marker. This allows you to group graphics calls together for easy browsing in
		/// graphics debugging tools.
		///
		/// @param[in] _name Marker name.
		/// @param[in] _len Marker name length (if length is INT32_MAX, it's expected
		///   that _name is zero terminated string.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_marker`.
		///
		void setMarker(
			  const char* _name
			, int32_t _len = INT32_MAX
			);

		/// Set render states for draw primitive.
		///
		/// @param[in] _state State flags. Default state for primitive type is
		///   triangles. See: `BGFX_STATE_DEFAULT`.
		///   - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.
		///   - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.
		///   - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.
		///   - `BGFX_STATE_CULL_*` - Backface culling mode.
		///   - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.
		///   - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.
		///   - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.
		/// @param[in] _rgba Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and
		///   `BGFX_STATE_BLEND_INV_FACTOR` blend modes.
		///
		/// @remarks
		///   1. To set up more complex states use:
		///      `BGFX_STATE_ALPHA_REF(_ref)`,
		///      `BGFX_STATE_POINT_SIZE(_size)`,
		///      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
		///      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
		///      `BGFX_STATE_BLEND_EQUATION(_equation)`,
		///      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
		///   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
		///      equation is specified.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_state`.
		///
		void setState(
			  uint64_t _state
			, uint32_t _rgba = 0
			);

		/// Set condition for rendering.
		///
		/// @param[in] _handle Occlusion query handle.
		/// @param[in] _visible Render if occlusion query is visible.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_condition`.
		///
		void setCondition(
			  OcclusionQueryHandle _handle
			, bool _visible
			);

		/// Set stencil test state.
		///
		/// @param[in] _fstencil Front stencil state.
		/// @param[in] _bstencil Back stencil state. If back is set to `BGFX_STENCIL_NONE`
		///   _fstencil is applied to both front and back facing primitives.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_stencil`.
		///
		void setStencil(
			  uint32_t _fstencil
			, uint32_t _bstencil = BGFX_STENCIL_NONE
			);

		/// Set multisample coverage mask for draw primitive. Samples whose bit is clear
		/// in the mask are never written, regardless of the coverage the rasterizer
		/// computes. Only has an effect when rendering to a multisampled target.
		///
		/// @param[in] _mask Sample coverage mask.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_sample_mask`.
		///
		void setSampleMask(uint32_t _mask = UINT32_MAX);

		/// Set scissor for draw primitive.
		///
		/// @param[in] _x Position x from the left corner of the window.
		/// @param[in] _y Position y from the top corner of the window.
		/// @param[in] _width Width of view scissor region.
		/// @param[in] _height Height of view scissor region.
		///
		/// @returns Scissor cache index.
		///
		/// @remarks
		///   To scissor for all primitives in view see `bgfx::setViewScissor`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_scissor`.
		///
		uint16_t setScissor(
			  uint16_t _x
			, uint16_t _y
			, uint16_t _width
			, uint16_t _height
			);

		/// Set scissor from cache for draw primitive.
		///
		/// @param[in] _cache Index in scissor cache.
		///
		/// @remarks
		///   To scissor for all primitives in view see `bgfx::setViewScissor`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_scissor_cached`.
		///
		void setScissor(uint16_t _cache = UINT16_MAX);

		/// Set depth control (depth bias and depth clip) for draw primitive. Overrides the
		/// view depth bias for this draw.
		///
		/// @param[in] _constant Constant depth bias.
		/// @param[in] _slopeScale Slope-scaled depth bias.
		/// @param[in] _clamp Depth bias clamp.
		/// @param[in] _depthClamp Disable depth clipping and clamp NDC depth to the [0,1] range instead.
		///
		/// @returns Depth control cache index.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_depth_control`.
		///
		uint16_t setDepthControl(
			  int32_t _constant
			, float _slopeScale
			, float _clamp = 0.0f
			, bool _depthClamp = false
			);

		/// Set depth control from depth-control cache for draw primitive.
		///
		/// @param[in] _cache Index in depth control cache.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_depth_control_cached`.
		///
		void setDepthControl(uint16_t _cache = UINT16_MAX);

		/// Set model matrix for draw primitive. If it is not called,
		/// the model will be rendered with an identity model matrix.
		///
		/// @param[in] _mtx Pointer to first matrix in array.
		/// @param[in] _num Number of matrices in array.
		///
		/// @returns Index into matrix cache in case the same model matrix has
		///   to be used for other draw primitive call.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_transform`.
		///
		uint32_t setTransform(
			  const void* _mtx
			, uint16_t _num = 1
			);

		///  Set model matrix from matrix cache for draw primitive.
		///
		/// @param[in] _cache Index in matrix cache.
		/// @param[in] _num Number of matrices from cache.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_transform_cached`.
		///
		void setTransform(
			  uint32_t _cache
			, uint16_t _num = 1
			);

		/// Reserve matrices in internal matrix cache.
		///
		/// @param[out] _transform Pointer to `Transform` structure.
		/// @param[in] _num Number of matrices.
		///
		/// @returns Index in matrix cache.
		///
		/// @attention Pointer returned can be modified until `bgfx::frame` is called.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_alloc_transform`.
		///
		uint32_t allocTransform(
			  Transform* _transform
			, uint16_t _num
			);

		/// Set shader uniform parameter for draw primitive.
		///
		/// @param[in] _handle Uniform.
		/// @param[in] _value Pointer to uniform data.
		/// @param[in] _num Number of elements. Passing `UINT16_MAX` will
		///   use the _num passed on uniform creation.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_uniform`.
		///
		void setUniform(
			  UniformHandle _handle
			, const void* _value
			, uint16_t _num = 1
			);

		/// Set shader uniform parameter by reference. Unlike `Encoder::setUniform`, the data
		/// is not copied immediately; the renderer reads it from `_value` at frame render
		/// time. The pointer must remain valid and unchanged until the frame is rendered
		/// (up to two `bgfx::frame` calls with multithreaded submission).
		///
		/// @param[in] _handle Uniform.
		/// @param[in] _value Pointer to uniform data. Must stay valid until the frame is rendered.
		/// @param[in] _num Number of elements. Passing `UINT16_MAX` will
		///   use the _num passed on uniform creation.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_uniform_ref`.
		///
		void setUniformRef(
			  UniformHandle _handle
			, const void* _value
			, uint16_t _num = UINT16_MAX
			);

		/// Set index buffer for draw primitive.
		///
		/// @param[in] _handle Index buffer.
		///
		void setIndexBuffer(IndexBufferHandle _handle);

		/// Set index buffer for draw primitive.
		///
		/// @param[in] _handle Index buffer.
		/// @param[in] _firstIndex First index to render.
		/// @param[in] _numIndices Number of indices to render.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_index_buffer`.
		///
		void setIndexBuffer(
			  IndexBufferHandle _handle
			, uint32_t _firstIndex
			, uint32_t _numIndices
			);

		/// Set index buffer for draw primitive.
		///
		/// @param[in] _handle Dynamic index buffer.
		///
		void setIndexBuffer(DynamicIndexBufferHandle _handle);

		/// Set index buffer for draw primitive.
		///
		/// @param[in] _handle Dynamic index buffer.
		/// @param[in] _firstIndex First index to render.
		/// @param[in] _numIndices Number of indices to render.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_dynamic_index_buffer`.
		///
		void setIndexBuffer(
			  DynamicIndexBufferHandle _handle
			, uint32_t _firstIndex
			, uint32_t _numIndices
			);

		/// Set index buffer for draw primitive.
		///
		/// @param[in] _tib Transient index buffer.
		///
		void setIndexBuffer(const TransientIndexBuffer* _tib);

		/// Set index buffer for draw primitive.
		///
		/// @param[in] _tib Transient index buffer.
		/// @param[in] _firstIndex First index to render.
		/// @param[in] _numIndices Number of indices to render.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_transient_index_buffer`.
		///
		void setIndexBuffer(
			  const TransientIndexBuffer* _tib
			, uint32_t _firstIndex
			, uint32_t _numIndices
			);

		/// Set vertex buffer for draw primitive.
		///
		/// @param[in] _stream Vertex stream.
		/// @param[in] _handle Vertex buffer.
		///
		void setVertexBuffer(
			  uint8_t _stream
			, VertexBufferHandle _handle
			);

		/// Set vertex buffer for draw primitive.
		///
		/// @param[in] _stream Vertex stream.
		/// @param[in] _handle Vertex buffer.
		/// @param[in] _startVertex First vertex to render.
		/// @param[in] _numVertices Number of vertices to render.
		/// @param[in] _layoutHandle Vertex layout for aliasing vertex buffer. If invalid
		///   handle is used, vertex layout used for creation
		///   of vertex buffer will be used.
		///
		/// @attention C99's equivalent bindings are `bgfx_encoder_set_vertex_buffer_with_layout`, `bgfx_encoder_set_vertex_buffer`.
		///
		void setVertexBuffer(
			  uint8_t _stream
			, VertexBufferHandle _handle
			, uint32_t _startVertex
			, uint32_t _numVertices
			, VertexLayoutHandle _layoutHandle = BGFX_INVALID_HANDLE
			);

		/// Set vertex buffer for draw primitive.
		///
		/// @param[in] _stream Vertex stream.
		/// @param[in] _handle Dynamic vertex buffer.
		///
		void setVertexBuffer(
			  uint8_t _stream
			, DynamicVertexBufferHandle _handle
			);

		/// Set vertex buffer for draw primitive.
		///
		/// @param[in] _stream Vertex stream.
		/// @param[in] _handle Dynamic vertex buffer.
		/// @param[in] _startVertex First vertex to render.
		/// @param[in] _numVertices Number of vertices to render.
		/// @param[in] _layoutHandle Vertex layout for aliasing vertex buffer. If invalid
		///   handle is used, vertex layout used for creation
		///   of vertex buffer will be used.
		///
		/// @attention C99's equivalent bindings are `bgfx_encoder_set_dynamic_vertex_buffer_with_layout`, `bgfx_encoder_set_dynamic_vertex_buffer`.
		///
		void setVertexBuffer(
			  uint8_t _stream
			, DynamicVertexBufferHandle _handle
			, uint32_t _startVertex
			, uint32_t _numVertices
			, VertexLayoutHandle _layoutHandle = BGFX_INVALID_HANDLE
			);

		/// Set vertex buffer for draw primitive.
		///
		/// @param[in] _stream Vertex stream.
		/// @param[in] _tvb Transient vertex buffer.
		///
		void setVertexBuffer(
			  uint8_t _stream
			, const TransientVertexBuffer* _tvb
			);

		/// Set vertex buffer for draw primitive.
		///
		/// @param[in] _stream Vertex stream.
		/// @param[in] _tvb Transient vertex buffer.
		/// @param[in] _startVertex First vertex to render.
		/// @param[in] _numVertices Number of vertices to render.
		/// @param[in] _layoutHandle Vertex layout for aliasing vertex buffer. If invalid
		///   handle is used, vertex layout used for creation
		///   of vertex buffer will be used.
		///
		/// @attention C99's equivalent bindings are `bgfx_encoder_set_transient_vertex_buffer_with_layout`, `bgfx_encoder_set_transient_vertex_buffer`.
		///
		void setVertexBuffer(
			  uint8_t _stream
			, const TransientVertexBuffer* _tvb
			, uint32_t _startVertex
			, uint32_t _numVertices
			, VertexLayoutHandle _layoutHandle = BGFX_INVALID_HANDLE
			);

		/// Set number of vertices for auto generated vertices use in conjunction
		/// with gl_VertexID.
		///
		/// @param[in] _numVertices Number of vertices.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_vertex_count`.
		///
		void setVertexCount(uint32_t _numVertices);

		/// Set instance data buffer for draw primitive.
		///
		/// @param[in] _idb Transient instance data buffer.
		///
		void setInstanceDataBuffer(const InstanceDataBuffer* _idb);

		/// Set instance data buffer for draw primitive.
		///
		/// @param[in] _idb Transient instance data buffer.
		/// @param[in] _start First instance data.
		/// @param[in] _num Number of data instances.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_instance_data_buffer`.
		///
		void setInstanceDataBuffer(
			  const InstanceDataBuffer* _idb
			, uint32_t _start
			, uint32_t _num
			);

		/// Set instance data buffer for draw primitive.
		///
		/// @param[in] _handle Vertex buffer.
		/// @param[in] _startVertex First instance data.
		/// @param[in] _num Number of data instances.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_instance_data_from_vertex_buffer`.
		///
		void setInstanceDataBuffer(
			  VertexBufferHandle _handle
			, uint32_t _startVertex
			, uint32_t _num
			);

		/// Set instance data buffer for draw primitive.
		///
		/// @param[in] _handle Dynamic vertex buffer.
		/// @param[in] _startVertex First instance data.
		/// @param[in] _num Number of data instances.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_instance_data_from_dynamic_vertex_buffer`.
		///
		void setInstanceDataBuffer(
			  DynamicVertexBufferHandle _handle
			, uint32_t _startVertex
			, uint32_t _num
			);

		/// Set number of instances for auto generated instances use in conjunction
		/// with gl_InstanceID.
		///
		/// @param[in] _numInstances Number of instances.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_instance_count`.
		///
		void setInstanceCount(uint32_t _numInstances);

		/// Set texture stage for draw primitive.
		///
		/// @param[in] _stage Texture unit.
		/// @param[in] _sampler Program sampler.
		/// @param[in] _handle Texture handle.
		/// @param[in] _flags Texture sampling mode. Default value UINT32_MAX uses
		///   texture sampling settings from the texture.
		///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		///   mode.
		///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		///   sampling.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_texture`.
		///
		void setTexture(
			  uint8_t _stage
			, UniformHandle _sampler
			, TextureHandle _handle
			, uint32_t _flags = UINT32_MAX
			);

		/// Set texture stage for draw primitive, selecting a sub-range of the
		/// texture's array layers and mip levels.
		///
		/// @param[in] _stage Texture unit.
		/// @param[in] _sampler Program sampler.
		/// @param[in] _handle Texture handle.
		/// @param[in] _firstLayer First array layer.
		/// @param[in] _numLayers Number of array layers.
		/// @param[in] _firstMip First (most detailed) mip level.
		/// @param[in] _numMips Number of mip levels.
		/// @param[in] _flags Texture sampling mode. Default value UINT32_MAX uses
		///   texture sampling settings from the texture.
		///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		///   mode.
		///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		///   sampling.
		/// @param[in] _lodMin Lowest (most detailed) level of detail the sampler may use, in
		///   quarter-mip steps, relative to `_firstMip`.
		/// @param[in] _lodMax Highest (least detailed) level of detail the sampler may use, in
		///   quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it
		///   unclamped.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_texture_view`.
		///
		void setTexture(
			  uint8_t _stage
			, UniformHandle _sampler
			, TextureHandle _handle
			, uint16_t _firstLayer
			, uint16_t _numLayers
			, uint8_t _firstMip
			, uint8_t _numMips
			, uint32_t _flags = UINT32_MAX
			, uint8_t _lodMin = 0
			, uint8_t _lodMax = UINT8_MAX
			);

		/// Submit an empty primitive for rendering. Uniforms and draw state
		/// will be applied but no geometry will be submitted. Useful in cases
		/// when no other draw/compute primitive is submitted to view, but it's
		/// desired to execute clear view.
		///
		/// @param[in] _id View id.
		///
		/// @remarks
		///   These empty draw calls will sort before ordinary draw calls.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_touch`.
		///
		void touch(ViewId _id);

		/// Submit primitive for rendering.
		///
		/// @param[in] _id View id.
		/// @param[in] _program Program.
		/// @param[in] _depth Depth for sorting.
		/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_submit`.
		///
		void submit(
			  ViewId _id
			, ProgramHandle _program
			, uint32_t _depth = 0
			, uint8_t _flags = BGFX_DISCARD_ALL
			);

		/// Submit primitive with occlusion query for rendering.
		///
		/// @param[in] _id View id.
		/// @param[in] _program Program.
		/// @param[in] _occlusionQuery Occlusion query.
		/// @param[in] _depth Depth for sorting.
		/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_submit_occlusion_query`.
		///
		void submit(
			  ViewId _id
			, ProgramHandle _program
			, OcclusionQueryHandle _occlusionQuery
			, uint32_t _depth = 0
			, uint8_t _flags = BGFX_DISCARD_ALL
			);

		/// Submit primitive for rendering with index and instance data info from
		/// indirect buffer.
		///
		/// @param[in] _id View id.
		/// @param[in] _program Program.
		/// @param[in] _indirectHandle Indirect buffer.
		/// @param[in] _start First element in indirect buffer.
		/// @param[in] _num Number of draws.
		/// @param[in] _depth Depth for sorting.
		/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
		///
		/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_submit_indirect`.
		///
		void submit(
			  ViewId _id
			, ProgramHandle _program
			, IndirectBufferHandle _indirectHandle
			, uint32_t _start = 0
			, uint32_t _num = 1
			, uint32_t _depth = 0
			, uint8_t _flags = BGFX_DISCARD_ALL
			);

		/// Submit primitive for rendering with index and instance data info and
		/// draw count from indirect buffers.
		///
		/// @param[in] _id View id.
		/// @param[in] _program Program.
		/// @param[in] _indirectHandle Indirect buffer.
		/// @param[in] _start First element in indirect buffer.
		/// @param[in] _numHandle Buffer for number of draws. Must be
		///   created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.
		/// @param[in] _numIndex Element in number buffer.
		/// @param[in] _numMax Max number of draws.
		/// @param[in] _depth Depth for sorting.
		/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
		///
		/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_submit_indirect_count`.
		///
		void submit(
			  ViewId _id
			, ProgramHandle _program
			, IndirectBufferHandle _indirectHandle
			, uint32_t _start
			, IndexBufferHandle _numHandle
			, uint32_t _numIndex = 0
			, uint32_t _numMax = UINT32_MAX
			, uint32_t _depth = 0
			, uint8_t _flags = BGFX_DISCARD_ALL
			);

		/// Set compute index buffer.
		///
		/// @param[in] _stage Compute stage.
		/// @param[in] _handle Index buffer handle.
		/// @param[in] _access Buffer access. See `Access::Enum`.
		/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
		///   Must be a multiple of 256 bytes.
		/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_compute_index_buffer`.
		///
		void setBuffer(
			  uint8_t _stage
			, IndexBufferHandle _handle
			, Access::Enum _access
			, uint32_t _offset = 0
			, uint32_t _size = UINT32_MAX
			);

		/// Set compute vertex buffer.
		///
		/// @param[in] _stage Compute stage.
		/// @param[in] _handle Vertex buffer handle.
		/// @param[in] _access Buffer access. See `Access::Enum`.
		/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
		///   Must be a multiple of 256 bytes.
		/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_compute_vertex_buffer`.
		///
		void setBuffer(
			  uint8_t _stage
			, VertexBufferHandle _handle
			, Access::Enum _access
			, uint32_t _offset = 0
			, uint32_t _size = UINT32_MAX
			);

		/// Set compute dynamic index buffer.
		///
		/// @param[in] _stage Compute stage.
		/// @param[in] _handle Dynamic index buffer handle.
		/// @param[in] _access Buffer access. See `Access::Enum`.
		/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
		///   Must be a multiple of 256 bytes.
		/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_compute_dynamic_index_buffer`.
		///
		void setBuffer(
			  uint8_t _stage
			, DynamicIndexBufferHandle _handle
			, Access::Enum _access
			, uint32_t _offset = 0
			, uint32_t _size = UINT32_MAX
			);

		/// Set compute dynamic vertex buffer.
		///
		/// @param[in] _stage Compute stage.
		/// @param[in] _handle Dynamic vertex buffer handle.
		/// @param[in] _access Buffer access. See `Access::Enum`.
		/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
		///   Must be a multiple of 256 bytes.
		/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_compute_dynamic_vertex_buffer`.
		///
		void setBuffer(
			  uint8_t _stage
			, DynamicVertexBufferHandle _handle
			, Access::Enum _access
			, uint32_t _offset = 0
			, uint32_t _size = UINT32_MAX
			);

		/// Set compute indirect buffer.
		///
		/// @param[in] _stage Compute stage.
		/// @param[in] _handle Indirect buffer handle.
		/// @param[in] _access Buffer access. See `Access::Enum`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_compute_indirect_buffer`.
		///
		void setBuffer(
			  uint8_t _stage
			, IndirectBufferHandle _handle
			, Access::Enum _access
			);

		/// Set compute image from texture.
		///
		/// @param[in] _stage Compute stage.
		/// @param[in] _handle Texture handle.
		/// @param[in] _mip Mip level.
		/// @param[in] _access Image access. See `Access::Enum`.
		/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_image`.
		///
		void setImage(
			  uint8_t _stage
			, TextureHandle _handle
			, uint8_t _mip
			, Access::Enum _access
			, TextureFormat::Enum _format = TextureFormat::Count
			);

		/// Set compute image stage for draw primitive, selecting a sub-range of the
		/// texture's array layers and mip levels.
		///
		/// @param[in] _stage Compute stage.
		/// @param[in] _handle Texture handle.
		/// @param[in] _firstLayer First array layer.
		/// @param[in] _numLayers Number of array layers.
		/// @param[in] _mip Mip level.
		/// @param[in] _access Image access. See `Access::Enum`.
		/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_set_image_view`.
		///
		void setImage(
			  uint8_t _stage
			, TextureHandle _handle
			, uint16_t _firstLayer
			, uint16_t _numLayers
			, uint8_t _mip
			, Access::Enum _access
			, TextureFormat::Enum _format = TextureFormat::Count
			);

		/// Dispatch compute.
		///
		/// @param[in] _id View id.
		/// @param[in] _program Compute program.
		/// @param[in] _numX Number of groups X.
		/// @param[in] _numY Number of groups Y.
		/// @param[in] _numZ Number of groups Z.
		/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_dispatch`.
		///
		void dispatch(
			  ViewId _id
			, ProgramHandle _program
			, uint32_t _numX = 1
			, uint32_t _numY = 1
			, uint32_t _numZ = 1
			, uint8_t _flags = BGFX_DISCARD_ALL
			);

		/// Dispatch compute indirect.
		///
		/// @param[in] _id View id.
		/// @param[in] _program Compute program.
		/// @param[in] _indirectHandle Indirect buffer.
		/// @param[in] _start First element in indirect buffer.
		/// @param[in] _num Number of dispatches.
		/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_dispatch_indirect`.
		///
		void dispatch(
			  ViewId _id
			, ProgramHandle _program
			, IndirectBufferHandle _indirectHandle
			, uint32_t _start = 0
			, uint32_t _num = 1
			, uint8_t _flags = BGFX_DISCARD_ALL
			);

		/// Discard previously set state for draw or compute call.
		///
		/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_discard`.
		///
		void discard(uint8_t _flags = BGFX_DISCARD_ALL);

		/// Blit texture region between two textures.
		///
		/// @param[in] _id View id.
		/// @param[in] _dst Destination texture region.
		/// @param[in] _src Source texture region.
		///
		/// @remarks
		///   The copy covers the region the two sides have in common: each side gives
		///   the origin it starts at, and the size is the smaller of the two extents.
		///   A zero `width`, `height` or `depth` extends to the rest of that mip.
		///
		///   Blit is performed on GPU, and it is ordered within the view. In views, all
		///   draw commands are executed after blit and compute commands.
		///
		/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
		///
		/// @attention A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
		///   be blitted whole: both sides start at the origin of mips of the same size, and
		///   the copy covers the whole mip.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_blit`.
		///
		void blit(
			  ViewId _id
			, const TextureRegion& _dst
			, const TextureRegion& _src
			);

		/// Blit buffer region between two buffers.
		///
		/// @param[in] _id View id.
		/// @param[in] _dst Destination buffer region.
		/// @param[in] _src Source buffer region.
		///
		/// @remarks
		///   The source region gives the number of bytes copied, and the destination
		///   region gives only the offset they land at. A zero `size` copies the rest of
		///   the source buffer. `rowPitch` and `slicePitch` are unused.
		///
		///   Buffer blit is performed on GPU, and it is ordered within the view, same as
		///   texture blit. In views, all draw commands are executed after blit and compute
		///   commands.
		///
		/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
		///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
		///
		/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
		///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
		///
		/// @attention Source and destination buffer must be different.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_blit_buffer`.
		///
		void blit(
			  ViewId _id
			, const BufferRegion& _dst
			, const BufferRegion& _src
			);

		/// Blit texture region into buffer.
		///
		/// @param[in] _id View id.
		/// @param[in] _dst Destination buffer region.
		/// @param[in] _src Source texture region.
		///
		/// @remarks
		///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
		///   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
		///   them tightly. `BufferRegion::init` fills in the layout the backend copies
		///   fastest, and bgfx repacks internally for any other layout.
		///
		///   Blit is performed on GPU, and it is ordered within the view, same as texture
		///   blit. In views, all draw commands are executed after blit and compute commands.
		///
		/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
		///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_blit_to_buffer`.
		///
		void blit(
			  ViewId _id
			, const BufferRegion& _dst
			, const TextureRegion& _src
			);

		/// Blit buffer contents into texture region.
		///
		/// @param[in] _id View id.
		/// @param[in] _dst Destination texture region.
		/// @param[in] _src Source buffer region.
		///
		/// @remarks
		///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
		///   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
		///   them tightly packed. `BufferRegion::init` fills in the layout the backend
		///   copies fastest, and bgfx repacks internally for any other layout.
		///
		///   Blit is performed on GPU, and it is ordered within the view, same as texture
		///   blit. In views, all draw commands are executed after blit and compute commands.
		///
		/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
		///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
		///
		/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
		///
		/// @attention C99's equivalent binding is `bgfx_encoder_blit_from_buffer`.
		///
		void blit(
			  ViewId _id
			, const TextureRegion& _dst
			, const BufferRegion& _src
			);
	};

	/// Job function. Processes elements in range [_begin, _end).
	///
	/// @param[in] _begin First element of range.
	/// @param[in] _end One past last element of range.
	/// @param[in] _userData User data passed to `bgfx::CallbackI::parallelFor`.
	///
	/// @attention C99's equivalent binding is `bgfx_job_fn_t`.
	///
	typedef void (*JobFn)(
		  uint32_t _begin
		, uint32_t _end
		, void* _userData
		);

	/// Callback interface to implement application specific behavior.
	/// Cached items are currently used for OpenGL and Direct3D 12 binary
	/// shaders.
	///
	/// @remarks
	///   'fatal' and 'trace' callbacks can be called from any thread. Other
	///   callbacks are called from the render thread.
	///
	///   `fatal`, `traceVargs`, and `screenShot` must be implemented. Other
	///   callbacks have default implementation: profiler, and capture callbacks
	///   do nothing, nothing is cached, and `parallelFor` processes all elements
	///   on calling thread.
	///
	/// @attention C99's equivalent binding is `bgfx_callback_interface_t`.
	///
	struct CallbackI
	{
		virtual ~CallbackI() = 0;

		/// This callback is called on unrecoverable errors.
		/// It's not safe to continue (Excluding _code `Fatal::DebugCheck`),
		/// inform the user and terminate the application.
		///
		/// @param[in] _filePath File path where fatal message was generated.
		/// @param[in] _line Line where fatal message was generated.
		/// @param[in] _code Fatal error code.
		/// @param[in] _str More information about error.
		///
		/// @remarks
		///   Not thread safe and it can be called from any thread.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.fatal`.
		///
		virtual void fatal(
			  const char* _filePath
			, uint16_t _line
			, Fatal::Enum _code
			, const char* _str
			) = 0;

		/// Print debug message.
		///
		/// @param[in] _filePath File path where debug message was generated.
		/// @param[in] _line Line where debug message was generated.
		/// @param[in] _format `printf` style format.
		/// @param[in] _argList Variable arguments list initialized with
		///   `va_start`.
		///
		/// @remarks
		///   Not thread safe and it can be called from any thread.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.trace_vargs`.
		///
		virtual void traceVargs(
			  const char* _filePath
			, uint16_t _line
			, const char* _format
			, va_list _argList
			) = 0;

		/// Profiler region begin.
		///
		/// @param[in] _name Region name, contains dynamic string.
		/// @param[in] _abgr Color of profiler region.
		/// @param[in] _filePath File path where `profilerBegin` was called.
		/// @param[in] _line Line where `profilerBegin` was called.
		///
		/// @remarks
		///   Not thread safe and it can be called from any thread.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.profiler_begin`.
		///
		virtual void profilerBegin(
			  const char* /*_name*/
			, uint32_t /*_abgr*/
			, const char* /*_filePath*/
			, uint16_t /*_line*/
			)
		{
		}

		/// Profiler region begin with string literal name.
		///
		/// @param[in] _name Region name, contains string literal.
		/// @param[in] _abgr Color of profiler region.
		/// @param[in] _filePath File path where `profilerBeginLiteral` was called.
		/// @param[in] _line Line where `profilerBeginLiteral` was called.
		///
		/// @remarks
		///   Not thread safe and it can be called from any thread.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.profiler_begin_literal`.
		///
		virtual void profilerBeginLiteral(
			  const char* /*_name*/
			, uint32_t /*_abgr*/
			, const char* /*_filePath*/
			, uint16_t /*_line*/
			)
		{
		}

		/// Profiler region end.
		///
		/// @remarks
		///   Not thread safe and it can be called from any thread.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.profiler_end`.
		///
		virtual void profilerEnd()
		{
		}

		/// Returns the size of a cached item. Returns 0 if no cached item was
		/// found.
		///
		/// @param[in] _id Cache id.
		/// @returns Number of bytes to read.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.cache_read_size`.
		///
		virtual uint32_t cacheReadSize(uint64_t /*_id*/)
		{
			return 0;
		}

		/// Read cached item.
		///
		/// @param[in] _id Cache id.
		/// @param[in] _data Buffer where to read data.
		/// @param[in] _size Size of data to read.
		///
		/// @returns True if data is read.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.cache_read`.
		///
		virtual bool cacheRead(uint64_t /*_id*/, void* /*_data*/, uint32_t /*_size*/)
		{
			return false;
		}

		/// Write cached item.
		///
		/// @param[in] _id Cache id.
		/// @param[in] _data Data to write.
		/// @param[in] _size Size of data to write.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.cache_write`.
		///
		virtual void cacheWrite(uint64_t /*_id*/, const void* /*_data*/, uint32_t /*_size*/)
		{
		}

		/// Screenshot captured. Screenshot format is always 4-byte BGRA.
		///
		/// @param[in] _filePath File path.
		/// @param[in] _width Image width.
		/// @param[in] _height Image height.
		/// @param[in] _pitch Number of bytes to skip between the start of
		///   each horizontal line of the image.
		/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
		/// @param[in] _data Image data.
		/// @param[in] _size Image size.
		/// @param[in] _yflip If true, image origin is bottom left.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.screen_shot`.
		///
		virtual void screenShot(
			  const char* _filePath
			, uint32_t _width
			, uint32_t _height
			, uint32_t _pitch
			, TextureFormat::Enum _format
			, const void* _data
			, uint32_t _size
			, bool _yflip
			) = 0;

		/// Called when a video capture begins.
		///
		/// @param[in] _width Image width.
		/// @param[in] _height Image height.
		/// @param[in] _pitch Number of bytes to skip between the start of
		///   each horizontal line of the image.
		/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
		/// @param[in] _yflip If true, image origin is bottom left.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.capture_begin`.
		///
		virtual void captureBegin(
			  uint32_t /*_width*/
			, uint32_t /*_height*/
			, uint32_t /*_pitch*/
			, TextureFormat::Enum /*_format*/
			, bool /*_yflip*/
			)
		{
		}

		/// Called when a video capture ends.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.capture_end`.
		///
		virtual void captureEnd()
		{
		}

		/// Captured frame.
		///
		/// @param[in] _data Image data.
		/// @param[in] _size Image size.
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.capture_frame`.
		///
		virtual void captureFrame(const void* /*_data*/, uint32_t /*_size*/)
		{
		}

		/// Process `_num` elements of work bgfx can do in parallel. Range
		/// [0, _num) is split into pieces of at most `_grain` elements, and `_fn`
		/// is called once for each piece, from any thread, in any order. Every
		/// element must be processed exactly once, and all calls of `_fn` must
		/// be completed before function returns.
		///
		/// bgfx doesn't create threads for this work. Implement this callback to
		/// run it on application's threads, or job system. Default
		/// implementation processes all elements on calling thread.
		///
		/// @param[in] _num Number of elements.
		/// @param[in] _grain Maximum number of elements per call of `_fn`.
		/// @param[in] _fn Job function.
		/// @param[in] _userData User data passed to `_fn`.
		///
		/// @remarks
		///   `_fn` doesn't call bgfx API. It might call graphics driver to compile
		///   shaders, and pipelines, which can take long time, and which needs
		///   stack of regular thread (not small stack of fiber).
		///
		/// @attention C99's equivalent binding is `bgfx_callback_vtbl.parallel_for`.
		///
		virtual void parallelFor(
			  uint32_t _num
			, uint32_t /*_grain*/
			, JobFn _fn
			, void* _userData
			)
		{
			_fn(0, _num, _userData);
		}
	};

	inline CallbackI::~CallbackI()
	{
	}

	/// Memory release callback.
	///
	/// @param[in] _ptr Pointer to allocated data.
	/// @param[in] _userData User defined data if needed.
	///
	/// @attention C99's equivalent binding is `bgfx_release_fn_t`.
	///
	typedef void (*ReleaseFn)(
		  void* _ptr
		, void* _userData
		);

	/// Pack vertex attribute into vertex stream format.
	///
	/// @param[in] _input Value to be packed into vertex stream.
	/// @param[in] _inputNormalized `true` if input value is already normalized.
	/// @param[in] _attr Attribute to pack.
	/// @param[in] _layout Vertex stream layout.
	/// @param[in] _data Destination vertex stream where data will be packed.
	/// @param[in] _index Vertex index that will be modified.
	///
	/// @attention C99's equivalent binding is `bgfx_vertex_pack`.
	///
	void vertexPack(
		  const float _input[4]
		, bool _inputNormalized
		, Attrib::Enum _attr
		, const VertexLayout& _layout
		, void* _data
		, uint32_t _index = 0
		);

	/// Unpack vertex attribute from vertex stream format.
	///
	/// @param[out] _output Result of unpacking.
	/// @param[in] _attr Attribute to unpack.
	/// @param[in] _layout Vertex stream layout.
	/// @param[in] _data Source vertex stream from where data will be unpacked.
	/// @param[in] _index Vertex index that will be unpacked.
	///
	/// @attention C99's equivalent binding is `bgfx_vertex_unpack`.
	///
	void vertexUnpack(
		  float _output[4]
		, Attrib::Enum _attr
		, const VertexLayout& _layout
		, const void* _data
		, uint32_t _index = 0
		);

	/// Converts vertex stream data from one vertex stream format to another.
	///
	/// @param[in] _dstLayout Destination vertex stream layout.
	/// @param[in] _dstData Destination vertex stream.
	/// @param[in] _srcLayout Source vertex stream layout.
	/// @param[in] _srcData Source vertex stream data.
	/// @param[in] _num Number of vertices to convert from source to destination.
	///
	/// @attention C99's equivalent binding is `bgfx_vertex_convert`.
	///
	void vertexConvert(
		  const VertexLayout& _dstLayout
		, void* _dstData
		, const VertexLayout& _srcLayout
		, const void* _srcData
		, uint32_t _num = 1
		);

	/// Convert index buffer for use with different primitive topologies.
	///
	/// @param[in] _conversion Conversion type, see `TopologyConvert::Enum`.
	/// @param[out] _dst Destination index buffer. If this argument is NULL
	///   function will return number of indices after conversion.
	/// @param[in] _dstSize Destination index buffer in bytes. It must be
	///   large enough to contain output indices. If destination size is
	///   insufficient index buffer will be truncated.
	/// @param[in] _indices Source indices.
	/// @param[in] _numIndices Number of input indices.
	/// @param[in] _index32 Set to `true` if input indices are 32-bit.
	///
	/// @returns Number of output indices after conversion.
	///
	/// @attention C99's equivalent binding is `bgfx_topology_convert`.
	///
	uint32_t topologyConvert(
		  TopologyConvert::Enum _conversion
		, void* _dst
		, uint32_t _dstSize
		, const void* _indices
		, uint32_t _numIndices
		, bool _index32
		);

	/// Sort indices.
	///
	/// @param[in] _sort Sort order, see `TopologySort::Enum`.
	/// @param[out] _dst Destination index buffer.
	/// @param[in] _dstSize Destination index buffer in bytes. It must be
	///   large enough to contain output indices. If destination size is
	///   insufficient index buffer will be truncated.
	/// @param[in] _dir Direction (vector must be normalized).
	/// @param[in] _pos Position.
	/// @param[in] _vertices Pointer to first vertex represented as
	///   float x, y, z. Must contain at least number of vertices
	///   referencende by index buffer.
	/// @param[in] _stride Vertex stride.
	/// @param[in] _indices Source indices.
	/// @param[in] _numIndices Number of input indices.
	/// @param[in] _index32 Set to `true` if input indices are 32-bit.
	///
	/// @attention C99's equivalent binding is `bgfx_topology_sort_tri_list`.
	///
	void topologySortTriList(
		  TopologySort::Enum _sort
		, void* _dst
		, uint32_t _dstSize
		, const float _dir[3]
		, const float _pos[3]
		, const void* _vertices
		, uint32_t _stride
		, const void* _indices
		, uint32_t _numIndices
		, bool _index32
		);

	/// Returns supported backend API renderers.
	///
	/// @param[in] _max Maximum number of elements in _enum array.
	/// @param[in,out] _enum Array where supported renderers will be written.
	///
	/// @returns Number of supported renderers.
	///
	/// @attention C99's equivalent binding is `bgfx_get_supported_renderers`.
	///
	uint8_t getSupportedRenderers(
		  uint8_t _max = 0
		, RendererType::Enum* _enum = NULL
		);

	/// Returns name of renderer.
	///
	/// @param[in] _type Renderer backend type. See: `bgfx::RendererType`
	///
	/// @returns Name of renderer.
	///
	/// @attention C99's equivalent binding is `bgfx_get_renderer_name`.
	///
	const char* getRendererName(RendererType::Enum _type);

	/// Fill bgfx::Init struct with default values, before using it to initialize the library.
	///
	/// @param[in] _init Pointer to structure to be initialized. See: `bgfx::Init` for more info.
	///
	/// @attention C99's equivalent binding is `bgfx_init_ctor`.
	///
	void initCtor(Init* _init);

	/// Initialize the bgfx library.
	///
	/// @param[in] _init Initialization parameters. See: `bgfx::Init` for more info.
	///
	/// @returns `true` if initialization was successful.
	///
	/// @attention C99's equivalent binding is `bgfx_init`.
	///
	bool init(const Init& _init);

	/// Shutdown bgfx library.
	///
	/// @attention C99's equivalent binding is `bgfx_shutdown`.
	///
	void shutdown();

	/// Reset graphic settings and back-buffer size.
	///
	/// @param[in] _flags See: `BGFX_RESET_*` for more info.
	///   - `BGFX_RESET_NONE` - No reset flags.
	///   - `BGFX_RESET_VSYNC` - Enable V-Sync.
	///   - `BGFX_RESET_MAXANISOTROPY` - Turn on/off max anisotropy.
	///   - `BGFX_RESET_CAPTURE` - Begin screen capture.
	///   - `BGFX_RESET_FLUSH_AFTER_RENDER` - Flush rendering after submitting to GPU.
	///   - `BGFX_RESET_FLIP_AFTER_RENDER` - This flag  specifies where flip
	///   occurs. Default behaviour is that flip occurs before rendering new
	///   frame. This flag only has effect when `BGFX_CONFIG_MULTITHREADED=0`.
	///   - `BGFX_RESET_LOW_LATENCY_ON` - Enable low latency mode (NVIDIA Reflex).
	///   Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
	///   - `BGFX_RESET_LOW_LATENCY_BOOST` - Enable low latency mode, and keep GPU
	///   clocks high even when GPU is mostly idle. Availability depends on:
	///   `BGFX_CAPS_LOW_LATENCY`. Set either `BGFX_RESET_LOW_LATENCY_ON` or
	///   `BGFX_RESET_LOW_LATENCY_BOOST`, not both.
	///   Per-surface settings are not here. `BGFX_SWAP_CHAIN_*` flags belong
	///   on `SwapChain::flags`, and are ignored if passed here.
	/// @param[in] _swapChain Main window swap chain. When `NULL` the main window is left
	///   untouched and only the device and frame globals above are
	///   applied, which is what an application driving its own swap
	///   chains wants. Otherwise the main window takes on this
	///   description: resize it, change its format, or change its
	///   per-surface flags. Fields left neutral keep their current
	///   value. A new `nwh` moves the main window to another native
	///   window: the renderer recreates the main swap chain for it and
	///   keeps the device, context and every GPU resource. `ndt` must
	///   stay what `bgfx::init` received.
	///   Must be `NULL` when `bgfx::init` created no main window.
	///
	/// @attention This call doesn’t change the window size, it just resizes
	///   the back-buffer. Your windowing code controls the window size.
	///
	/// @attention C99's equivalent binding is `bgfx_reset`.
	///
	void reset(
		  uint32_t _flags = BGFX_RESET_NONE
		, const SwapChain* _swapChain = NULL
		);

	/// Advance to next frame. This is the main frame-advancement call on the
	/// API thread (the thread from which `bgfx::init` was called).
	///
	/// **Multithreaded renderer** (`BGFX_CONFIG_MULTITHREADED=1`, default):
	/// This call waits for the render thread to finish processing the previous
	/// frame, then swaps internal submit/render buffers, signals the render
	/// thread to begin processing the new frame via `bgfx::renderFrame`, and
	/// returns immediately. The render thread and API thread then run in
	/// parallel: the API thread builds the next frame while the render thread
	/// executes GPU commands for the current frame.
	///
	/// **Single-threaded renderer** (`BGFX_CONFIG_MULTITHREADED=0`, or when
	/// `bgfx::renderFrame` and `bgfx::init` are called from the same thread):
	/// This call swaps internal buffers and performs frame rendering inline
	/// (internally calls `bgfx::renderFrame`), then returns.
	///
	/// @param[in] _flags Frame flags. See: `BGFX_FRAME_*` for more info.
	///   - `BGFX_FRAME_NONE` - No frame flag.
	///   - `BGFX_FRAME_DEBUG_CAPTURE` - Capture frame with graphics debugger.
	///   - `BGFX_FRAME_DISCARD` - Discard all draw calls.
	///   - `BGFX_FRAME_FLUSH` - Execute all rendering commands
	///   without presenting the backbuffer.
	///
	/// @returns Current frame number. This might be used in conjunction with
	///   double/multi buffering data outside the library and passing it to
	///   library via `bgfx::makeRef` calls.
	///
	/// @remarks
	///   Must be called from the API thread (the thread that called
	///   `bgfx::init`). In multithreaded mode, this call synchronizes with
	///   `bgfx::renderFrame` running on the render thread via semaphores:
	///   `bgfx::frame` waits for the render thread to finish, then posts a
	///   signal that `bgfx::renderFrame` waits on to begin the next frame.
	///   See also: `bgfx::renderFrame`.
	///
	/// @attention C99's equivalent binding is `bgfx_frame`.
	///
	uint32_t frame(uint8_t _flags = BGFX_FRAME_NONE);

	/// Returns current renderer backend API type.
	///
	/// @returns Renderer backend type. See: `bgfx::RendererType`
	///
	/// @remarks
	///   Library must be initialized.
	///
	/// @attention C99's equivalent binding is `bgfx_get_renderer_type`.
	///
	RendererType::Enum getRendererType();

	/// Returns renderer capabilities.
	///
	/// @returns Pointer to static `bgfx::Caps` structure.
	///
	/// @remarks
	///   Library must be initialized.
	///
	/// @attention C99's equivalent binding is `bgfx_get_caps`.
	///
	const Caps* getCaps();

	/// Returns performance counters.
	///
	/// @returns Performance counters.
	///
	/// @attention Pointer returned is valid until `bgfx::frame` is called.
	///
	/// @attention C99's equivalent binding is `bgfx_get_stats`.
	///
	const Stats* getStats();

	/// Allocate buffer to pass to bgfx calls. Data will be freed inside bgfx.
	///
	/// @param[in] _size Size to allocate.
	///
	/// @returns Allocated memory.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc`.
	///
	const Memory* alloc(uint32_t _size);

	/// Allocate buffer and copy data into it. Data will be freed inside bgfx.
	///
	/// @param[in] _data Pointer to data to be copied.
	/// @param[in] _size Size of data to be copied.
	///
	/// @returns Allocated memory.
	///
	/// @attention C99's equivalent binding is `bgfx_copy`.
	///
	const Memory* copy(
		  const void* _data
		, uint32_t _size
		);

	/// Make reference to data to pass to bgfx. Unlike `bgfx::alloc`, this call
	/// doesn't allocate memory for data. It just copies the _data pointer. You
	/// can pass `ReleaseFn` function pointer to release this memory after it's
	/// consumed, otherwise you must make sure _data is available for at least 2
	/// `bgfx::frame` calls. `ReleaseFn` function must be able to be called
	/// from any thread.
	///
	/// @param[in] _data Pointer to data.
	/// @param[in] _size Size of data.
	/// @param[in] _releaseFn Callback function to release memory after use.
	/// @param[in] _userData User data to be passed to callback function.
	///
	/// @returns Referenced memory.
	///
	/// @attention Data passed must be available for at least 2 `bgfx::frame` calls.
	///
	/// @attention C99's equivalent bindings are `bgfx_make_ref_release`, `bgfx_make_ref`.
	///
	const Memory* makeRef(
		  const void* _data
		, uint32_t _size
		, ReleaseFn _releaseFn = NULL
		, void* _userData = NULL
		);

	/// Set debug flags.
	///
	/// @param[in] _debug Available flags:
	///   - `BGFX_DEBUG_IFH` - Infinitely fast hardware. When this flag is set
	///   all rendering calls will be skipped. This is useful when profiling
	///   to quickly assess potential bottlenecks between CPU and GPU.
	///   - `BGFX_DEBUG_PROFILER` - Enable profiler.
	///   - `BGFX_DEBUG_STATS` - Display internal statistics.
	///   - `BGFX_DEBUG_TEXT` - Display debug text.
	///   - `BGFX_DEBUG_WIREFRAME` - Wireframe rendering. All rendering
	///   primitives will be rendered as lines.
	/// @param[in] _handle Frame buffer the debug text and statistics are drawn on.
	///   Invalid handle selects the window bgfx was initialized with.
	/// @param[in] _scale Debug text scale factor. 0 is the same as 1.
	///
	/// @attention C99's equivalent binding is `bgfx_set_debug`.
	///
	void setDebug(
		  uint32_t _debug
		, FrameBufferHandle _handle = BGFX_INVALID_HANDLE
		, uint8_t _scale = 0
		);

	/// Clear internal debug text buffer.
	///
	/// @param[in] _attr Background color.
	/// @param[in] _small Default 8x16 or 8x8 font.
	///
	/// @attention C99's equivalent binding is `bgfx_dbg_text_clear`.
	///
	void dbgTextClear(
		  uint8_t _attr = 0
		, bool _small = false
		);

	/// Print formatted data to internal debug text character-buffer (VGA-compatible text mode).
	///
	/// @param[in] _x Position x from the left corner of the window.
	/// @param[in] _y Position y from the top corner of the window.
	/// @param[in] _attr Color palette. Where top 4-bits represent index of background, and bottom
	///   4-bits represent foreground color from standard VGA text palette (ANSI escape codes).
	/// @param[in] _format `printf` style format.
	/// @param[in]
	///
	/// @attention C99's equivalent binding is `bgfx_dbg_text_printf`.
	///
	void dbgTextPrintf(
		  uint16_t _x
		, uint16_t _y
		, uint8_t _attr
		, const char* _format
		, ...
		);

	/// Print formatted data from variable argument list to internal debug text character-buffer (VGA-compatible text mode).
	///
	/// @param[in] _x Position x from the left corner of the window.
	/// @param[in] _y Position y from the top corner of the window.
	/// @param[in] _attr Color palette. Where top 4-bits represent index of background, and bottom
	///   4-bits represent foreground color from standard VGA text palette (ANSI escape codes).
	/// @param[in] _format `printf` style format.
	/// @param[in] _argList Variable arguments list for format string.
	///
	/// @attention C99's equivalent binding is `bgfx_dbg_text_vprintf`.
	///
	void dbgTextPrintfVargs(
		  uint16_t _x
		, uint16_t _y
		, uint8_t _attr
		, const char* _format
		, va_list _argList
		);

	/// Draw image into internal debug text buffer.
	///
	/// @param[in] _x Position x from the left corner of the window.
	/// @param[in] _y Position y from the top corner of the window.
	/// @param[in] _width Image width.
	/// @param[in] _height Image height.
	/// @param[in] _data Raw image data (character/attribute raw encoding).
	/// @param[in] _pitch Image pitch in bytes.
	///
	/// @attention C99's equivalent binding is `bgfx_dbg_text_image`.
	///
	void dbgTextImage(
		  uint16_t _x
		, uint16_t _y
		, uint16_t _width
		, uint16_t _height
		, const void* _data
		, uint16_t _pitch
		);

	/// Create static index buffer.
	///
	/// @param[in] _mem Index buffer data.
	/// @param[in] _flags Buffer creation flags.
	///   - `BGFX_BUFFER_NONE` - No flags.
	///   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
	///   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
	///   is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
	///   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
	///   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
	///   data is passed. If this flag is not specified, and more data is passed on update, the buffer
	///   will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
	///   buffers.
	///   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
	///   index buffers.
	///
	/// @attention C99's equivalent binding is `bgfx_create_index_buffer`.
	///
	IndexBufferHandle createIndexBuffer(
		  const Memory* _mem
		, uint16_t _flags = BGFX_BUFFER_NONE
		);

	/// Read back contents of buffer.
	///
	/// @param[in] _src Source buffer region.
	/// @param[in] _data Destination buffer.
	///
	/// @returns Frame number when the result will be available. See: `bgfx::frame`.
	///   If the device is lost before then, `bgfx::CallbackI::fatal` reports
	///   `Fatal::DeviceLost` in that frame, and `_data` is left untouched.
	///
	/// @remarks
	///   Read back is asynchronous, and the result is available at the returned frame.
	///   A zero `size` reads the rest of the buffer. `rowPitch` and `slicePitch` are
	///   unused.
	///
	///   Read back is intended for reading GPU written (compute, or draw indirect) buffers
	///   back to the CPU. It's not intended to be used in the main render loop, since it
	///   stalls the GPU.
	///
	/// @attention Buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
	///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
	///
	/// @attention C99's equivalent binding is `bgfx_read_buffer`.
	///
	uint32_t read(
		  const BufferRegion& _src
		, void* _data
		);

	/// Set static index buffer debug name.
	///
	/// @param[in] _handle Static index buffer handle.
	/// @param[in] _name Static index buffer name.
	/// @param[in] _len Static index buffer name length (if length is INT32_MAX, it's expected
	///   that _name is zero terminated string.
	///
	/// @attention C99's equivalent binding is `bgfx_set_index_buffer_name`.
	///
	void setName(
		  IndexBufferHandle _handle
		, const char* _name
		, int32_t _len = INT32_MAX
		);

	/// Destroy static index buffer.
	///
	/// @param[in] _handle Static index buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_index_buffer`.
	///
	void destroy(IndexBufferHandle _handle);

	/// Create vertex layout. Vertex layouts are used to describe the format of vertex data.
	///
	/// @param[in] _layout Vertex layout.
	///
	/// @attention C99's equivalent binding is `bgfx_create_vertex_layout`.
	///
	VertexLayoutHandle createVertexLayout(const VertexLayout& _layout);

	/// Destroy vertex layout.
	///
	/// @param[in] _layoutHandle Vertex layout handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_vertex_layout`.
	///
	void destroy(VertexLayoutHandle _layoutHandle);

	/// Create static vertex buffer.
	///
	/// @param[in] _mem Vertex buffer data.
	/// @param[in] _layout Vertex layout.
	/// @param[in] _flags Buffer creation flags.
	///   - `BGFX_BUFFER_NONE` - No flags.
	///   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
	///   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
	///   is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
	///   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
	///   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
	///   data is passed. If this flag is not specified, and more data is passed on update, the buffer
	///   will be trimmed to fit the existing buffer size. This flag has effect only on dynamic buffers.
	///   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on index buffers.
	///
	/// @returns Static vertex buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_vertex_buffer`.
	///
	VertexBufferHandle createVertexBuffer(
		  const Memory* _mem
		, const VertexLayout& _layout
		, uint16_t _flags = BGFX_BUFFER_NONE
		);

	/// Set static vertex buffer debug name.
	///
	/// @param[in] _handle Static vertex buffer handle.
	/// @param[in] _name Static vertex buffer name.
	/// @param[in] _len Static vertex buffer name length (if length is INT32_MAX, it's expected
	///   that _name is zero terminated string.
	///
	/// @attention C99's equivalent binding is `bgfx_set_vertex_buffer_name`.
	///
	void setName(
		  VertexBufferHandle _handle
		, const char* _name
		, int32_t _len = INT32_MAX
		);

	/// Destroy static vertex buffer.
	///
	/// @param[in] _handle Static vertex buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_vertex_buffer`.
	///
	void destroy(VertexBufferHandle _handle);

	/// Create empty dynamic index buffer.
	///
	/// @param[in] _num Number of indices.
	/// @param[in] _flags Buffer creation flags.
	///   - `BGFX_BUFFER_NONE` - No flags.
	///   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
	///   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
	///   is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
	///   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
	///   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
	///   data is passed. If this flag is not specified, and more data is passed on update, the buffer
	///   will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
	///   buffers.
	///   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
	///   index buffers.
	///
	/// @returns Dynamic index buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_dynamic_index_buffer`.
	///
	DynamicIndexBufferHandle createDynamicIndexBuffer(
		  uint32_t _num
		, uint16_t _flags = BGFX_BUFFER_NONE
		);

	/// Create a dynamic index buffer and initialize it.
	///
	/// @param[in] _mem Index buffer data.
	/// @param[in] _flags Buffer creation flags.
	///   - `BGFX_BUFFER_NONE` - No flags.
	///   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
	///   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
	///   is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
	///   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
	///   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
	///   data is passed. If this flag is not specified, and more data is passed on update, the buffer
	///   will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
	///   buffers.
	///   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
	///   index buffers.
	///
	/// @returns Dynamic index buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_dynamic_index_buffer_mem`.
	///
	DynamicIndexBufferHandle createDynamicIndexBuffer(
		  const Memory* _mem
		, uint16_t _flags = BGFX_BUFFER_NONE
		);

	/// Update dynamic index buffer.
	///
	/// @param[in] _handle Dynamic index buffer handle.
	/// @param[in] _startIndex Start index.
	/// @param[in] _mem Index buffer data.
	///
	/// @attention C99's equivalent binding is `bgfx_update_dynamic_index_buffer`.
	///
	void update(
		  DynamicIndexBufferHandle _handle
		, uint32_t _startIndex
		, const Memory* _mem
		);

	/// Destroy dynamic index buffer.
	///
	/// @param[in] _handle Dynamic index buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_dynamic_index_buffer`.
	///
	void destroy(DynamicIndexBufferHandle _handle);

	/// Create empty dynamic vertex buffer.
	///
	/// @param[in] _num Number of vertices.
	/// @param[in] _layout Vertex layout.
	/// @param[in] _flags Buffer creation flags.
	///   - `BGFX_BUFFER_NONE` - No flags.
	///   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
	///   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
	///   is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
	///   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
	///   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
	///   data is passed. If this flag is not specified, and more data is passed on update, the buffer
	///   will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
	///   buffers.
	///   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
	///   index buffers.
	///
	/// @returns Dynamic vertex buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_dynamic_vertex_buffer`.
	///
	DynamicVertexBufferHandle createDynamicVertexBuffer(
		  uint32_t _num
		, const VertexLayout& _layout
		, uint16_t _flags = BGFX_BUFFER_NONE
		);

	/// Create dynamic vertex buffer and initialize it.
	///
	/// @param[in] _mem Vertex buffer data.
	/// @param[in] _layout Vertex layout.
	/// @param[in] _flags Buffer creation flags.
	///   - `BGFX_BUFFER_NONE` - No flags.
	///   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
	///   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
	///   is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
	///   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
	///   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
	///   data is passed. If this flag is not specified, and more data is passed on update, the buffer
	///   will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
	///   buffers.
	///   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
	///   index buffers.
	///
	/// @returns Dynamic vertex buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_dynamic_vertex_buffer_mem`.
	///
	DynamicVertexBufferHandle createDynamicVertexBuffer(
		  const Memory* _mem
		, const VertexLayout& _layout
		, uint16_t _flags = BGFX_BUFFER_NONE
		);

	/// Update dynamic vertex buffer.
	///
	/// @param[in] _handle Dynamic vertex buffer handle.
	/// @param[in] _startVertex Start vertex.
	/// @param[in] _mem Vertex buffer data.
	///
	/// @attention C99's equivalent binding is `bgfx_update_dynamic_vertex_buffer`.
	///
	void update(
		  DynamicVertexBufferHandle _handle
		, uint32_t _startVertex
		, const Memory* _mem
		);

	/// Destroy dynamic vertex buffer.
	///
	/// @param[in] _handle Dynamic vertex buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_dynamic_vertex_buffer`.
	///
	void destroy(DynamicVertexBufferHandle _handle);

	/// Returns number of requested or maximum available indices.
	///
	/// @param[in] _num Number of required indices.
	/// @param[in] _index32 Set to `true` if input indices will be 32-bit.
	///
	/// @returns Number of requested or maximum available indices.
	///
	/// @attention C99's equivalent binding is `bgfx_get_avail_transient_index_buffer`.
	///
	uint32_t getAvailTransientIndexBuffer(
		  uint32_t _num
		, bool _index32 = false
		);

	/// Returns number of requested or maximum available vertices.
	///
	/// @param[in] _num Number of required vertices.
	/// @param[in] _layout Vertex layout.
	///
	/// @returns Number of requested or maximum available vertices.
	///
	/// @attention C99's equivalent binding is `bgfx_get_avail_transient_vertex_buffer`.
	///
	uint32_t getAvailTransientVertexBuffer(
		  uint32_t _num
		, const VertexLayout& _layout
		);

	/// Returns number of requested or maximum available instance buffer slots.
	///
	/// @param[in] _num Number of required instances.
	/// @param[in] _stride Stride per instance.
	///
	/// @returns Number of requested or maximum available instance buffer slots.
	///
	/// @attention C99's equivalent binding is `bgfx_get_avail_instance_data_buffer`.
	///
	uint32_t getAvailInstanceDataBuffer(
		  uint32_t _num
		, uint16_t _stride
		);

	/// Allocate transient index buffer.
	///
	/// @param[out] _tib TransientIndexBuffer structure will be filled, and will be valid
	///   for the duration of frame, and can be reused for multiple draw
	///   calls.
	/// @param[in] _num Number of indices to allocate.
	/// @param[in] _index32 Set to `true` if input indices will be 32-bit.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_index_buffer`.
	///
	void allocTransientIndexBuffer(
		  TransientIndexBuffer* _tib
		, uint32_t _num
		, bool _index32 = false
		);

	/// Allocate transient vertex buffer.
	///
	/// @param[out] _tvb TransientVertexBuffer structure will be filled, and will be valid
	///   for the duration of frame, and can be reused for multiple draw
	///   calls.
	/// @param[in] _num Number of vertices to allocate.
	/// @param[in] _layout Vertex layout.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_vertex_buffer`.
	///
	void allocTransientVertexBuffer(
		  TransientVertexBuffer* _tvb
		, uint32_t _num
		, const VertexLayout& _layout
		);

	/// Check for required space and allocate transient vertex and index
	/// buffers. If both space requirements are satisfied function returns
	/// true.
	///
	/// @param[out] _tvb TransientVertexBuffer structure will be filled, and will be valid
	///   for the duration of frame, and can be reused for multiple draw
	///   calls.
	/// @param[in] _layout Vertex layout.
	/// @param[in] _numVertices Number of vertices to allocate.
	/// @param[out] _tib TransientIndexBuffer structure will be filled, and will be valid
	///   for the duration of frame, and can be reused for multiple draw
	///   calls.
	/// @param[in] _numIndices Number of indices to allocate.
	/// @param[in] _index32 Set to `true` if input indices will be 32-bit.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_buffers`.
	///
	bool allocTransientBuffers(
		  TransientVertexBuffer* _tvb
		, const VertexLayout& _layout
		, uint32_t _numVertices
		, TransientIndexBuffer* _tib
		, uint32_t _numIndices
		, bool _index32 = false
		);

	/// Allocate instance data buffer.
	///
	/// @param[out] _idb InstanceDataBuffer structure will be filled, and will be valid
	///   for duration of frame, and can be reused for multiple draw
	///   calls.
	/// @param[in] _num Number of instances.
	/// @param[in] _stride Instance stride. Must be multiple of 16.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_instance_data_buffer`.
	///
	void allocInstanceDataBuffer(
		  InstanceDataBuffer* _idb
		, uint32_t _num
		, uint16_t _stride
		);

	/// Create draw indirect buffer.
	///
	/// @param[in] _num Number of indirect calls.
	///
	/// @returns Indirect buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_indirect_buffer`.
	///
	IndirectBufferHandle createIndirectBuffer(uint32_t _num);

	/// Destroy draw indirect buffer.
	///
	/// @param[in] _handle Indirect buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_indirect_buffer`.
	///
	void destroy(IndirectBufferHandle _handle);

	/// Create shader from memory buffer.
	///
	/// @param[in] _mem Shader binary.
	///
	/// @returns Shader handle.
	///
	/// @remarks
	///   Shader binary is obtained by compiling shader offline with shaderc command line tool.
	///
	/// @attention C99's equivalent binding is `bgfx_create_shader`.
	///
	ShaderHandle createShader(const Memory* _mem);

	/// Returns the number of uniforms and uniform handles used inside a shader.
	///
	/// @param[in] _handle Shader handle.
	/// @param[out] _uniforms UniformHandle array where data will be stored.
	/// @param[in] _max Maximum capacity of array.
	///
	/// @returns Number of uniforms used by shader.
	///
	/// @remarks
	///   Only non-predefined uniforms are returned.
	///
	/// @attention C99's equivalent binding is `bgfx_get_shader_uniforms`.
	///
	uint16_t getShaderUniforms(
		  ShaderHandle _handle
		, UniformHandle* _uniforms = NULL
		, uint16_t _max = 0
		);

	/// Set shader debug name.
	///
	/// @param[in] _handle Shader handle.
	/// @param[in] _name Shader name.
	/// @param[in] _len Shader name length (if length is INT32_MAX, it's expected
	///   that _name is zero terminated string).
	///
	/// @attention C99's equivalent binding is `bgfx_set_shader_name`.
	///
	void setName(
		  ShaderHandle _handle
		, const char* _name
		, int32_t _len = INT32_MAX
		);

	/// Destroy shader.
	///
	/// @param[in] _handle Shader handle.
	///
	/// @remarks Once a shader program is created with _handle,
	///   it is safe to destroy that shader.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_shader`.
	///
	void destroy(ShaderHandle _handle);

	/// Create program with vertex and fragment shaders.
	///
	/// @param[in] _vsh Vertex shader.
	/// @param[in] _fsh Fragment shader.
	/// @param[in] _destroyShaders If true, shaders will be destroyed when program is destroyed.
	///
	/// @returns Program handle if vertex shader output and fragment shader
	///   input are matching, otherwise returns invalid program handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_program`.
	///
	ProgramHandle createProgram(
		  ShaderHandle _vsh
		, ShaderHandle _fsh
		, bool _destroyShaders = false
		);

	/// Create program with compute shader.
	///
	/// @param[in] _csh Compute shader.
	/// @param[in] _destroyShaders If true, shaders will be destroyed when program is destroyed.
	///
	/// @returns Program handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_compute_program`.
	///
	ProgramHandle createProgram(
		  ShaderHandle _csh
		, bool _destroyShaders = false
		);

	/// Destroy program.
	///
	/// @param[in] _handle Program handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_program`.
	///
	void destroy(ProgramHandle _handle);

	/// Validate texture parameters.
	///
	/// @param[in] _depth Depth dimension of volume texture.
	/// @param[in] _cubeMap Indicates that texture contains cubemap.
	/// @param[in] _numLayers Number of layers in texture array.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture flags. See `BGFX_TEXTURE_*`.
	///
	/// @returns True if a texture with the same parameters can be created.
	///
	/// @attention C99's equivalent binding is `bgfx_is_texture_valid`.
	///
	bool isTextureValid(
		  uint16_t _depth
		, bool _cubeMap
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		, uint64_t _flags
		);

	/// Validate video codec parameters. Use to check whether the requested
	/// combination of codec / bit depth / chroma / dimensions / DPB layout can
	/// be hardware decoded on the current device. Coarse capability discovery
	/// is `Caps::supported & BGFX_CAPS_VIDEO_DECODE` and `Caps::codecs[]`.
	///
	/// @param[in] _codec Video codec. See: `VideoCodec::Enum`.
	/// @param[in] _chroma Chroma subsampling. 0 = 4:2:0, 2 = 4:2:2, 4 = 4:4:4.
	/// @param[in] _bitDepth Bit depth per component. 8, 10 or 12.
	/// @param[in] _codedWidth Coded picture width (macroblock / CTU / superblock aligned).
	/// @param[in] _codedHeight Coded picture height.
	/// @param[in] _maxDpbSlots Maximum decoded picture buffer slot count.
	/// @param[in] _maxActiveReferences Maximum number of reference frames active at once.
	///
	/// @returns True if a video decoder with the same parameters can be created.
	///
	/// @attention C99's equivalent binding is `bgfx_is_video_codec_valid`.
	///
	bool isVideoCodecValid(
		  VideoCodec::Enum _codec
		, uint8_t _chroma
		, uint8_t _bitDepth
		, uint16_t _codedWidth
		, uint16_t _codedHeight
		, uint8_t _maxDpbSlots
		, uint8_t _maxActiveReferences
		);

	/// Validate frame buffer parameters.
	///
	/// @param[in] _num Number of attachments.
	/// @param[in] _attachment Attachment texture info. See: `bgfx::Attachment`.
	///
	/// @returns True if a frame buffer with the same parameters can be created.
	///
	/// @attention C99's equivalent binding is `bgfx_is_frame_buffer_valid`.
	///
	bool isFrameBufferValid(
		  uint8_t _num
		, const Attachment* _attachment
		);

	/// Calculate amount of memory required for texture.
	///
	/// @param[out] _info Resulting texture info structure. See: `TextureInfo`.
	/// @param[in] _width Width.
	/// @param[in] _height Height.
	/// @param[in] _depth Depth dimension of volume texture.
	/// @param[in] _cubeMap Indicates that texture contains cubemap.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	/// @param[in] _numLayers Number of layers in texture array.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	///
	/// @attention C99's equivalent binding is `bgfx_calc_texture_size`.
	///
	void calcTextureSize(
		  TextureInfo& _info
		, uint16_t _width
		, uint16_t _height
		, uint16_t _depth
		, bool _cubeMap
		, bool _hasMips
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		);

	/// Create texture from memory buffer.
	///
	/// @param[in] _mem DDS, KTX or PVR texture binary data.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. Default texture sampling mode is linear, and wrap mode is repeat.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	/// @param[in] _skip Skip top level mips when parsing texture.
	/// @param[out] _info When non-`NULL` is specified it returns parsed texture information.
	///
	/// @returns Texture handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_texture`.
	///
	TextureHandle createTexture(
		  const Memory* _mem
		, uint64_t _flags = BGFX_TEXTURE_NONE|BGFX_SAMPLER_NONE
		, uint8_t _skip = 0
		, TextureInfo* _info = NULL
		);

	/// Create 2D texture.
	///
	/// @param[in] _width Width.
	/// @param[in] _height Height.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	///   Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
	/// @param[in] _numLayers Number of layers in texture array.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. Default texture sampling mode is linear, and wrap mode is repeat.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	/// @param[in] _mem Texture data. If `_mem` is non-NULL, created texture will be immutable. If
	///   `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than
	///   1, expected memory layout is texture and all mips together for each array element.
	/// @param[in] _external Native API pointer to texture.
	///
	/// @returns Texture handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_texture_2d`.
	///
	TextureHandle createTexture2D(
		  uint16_t _width
		, uint16_t _height
		, bool _hasMips
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		, uint64_t _flags = BGFX_TEXTURE_NONE|BGFX_SAMPLER_NONE
		, const Memory* _mem = NULL
		, uint64_t _external = 0
		);

	/// Create texture with size based on back-buffer ratio. Texture will maintain ratio
	/// if back buffer resolution changes.
	///
	/// @param[in] _ratio Texture size in respect to back-buffer size. See: `BackbufferRatio::Enum`.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	///   Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
	/// @param[in] _numLayers Number of layers in texture array.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. Default texture sampling mode is linear, and wrap mode is repeat.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	///
	/// @returns Texture handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_texture_2d_scaled`.
	///
	TextureHandle createTexture2D(
		  BackbufferRatio::Enum _ratio
		, bool _hasMips
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		, uint64_t _flags = BGFX_TEXTURE_NONE|BGFX_SAMPLER_NONE
		);

	/// Allocate transient 2D texture. It's valid until `bgfx::frame` is called, and freed by
	/// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
	/// of it (clear, blit, compute write).
	///
	/// @param[in] _width Width.
	/// @param[in] _height Height.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	/// @param[in] _numLayers Number of layers in texture array.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST`
	///   is required, `BGFX_TEXTURE_READ_BACK` is not allowed.
	///
	/// @returns Texture handle, or invalid handle when no texture handle is available.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_texture_2d`.
	///
	TextureHandle allocTransientTexture2D(
		  uint16_t _width
		, uint16_t _height
		, bool _hasMips
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		, uint64_t _flags
		);

	/// Create 3D texture.
	///
	/// @param[in] _width Width.
	/// @param[in] _height Height.
	/// @param[in] _depth Depth.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	///   Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. Default texture sampling mode is linear, and wrap mode is repeat.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	/// @param[in] _mem Texture data. If `_mem` is non-NULL, created texture will be immutable. If
	///   `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than
	///   1, expected memory layout is texture and all mips together for each array element.
	/// @param[in] _external Native API pointer to texture.
	///
	/// @returns Texture handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_texture_3d`.
	///
	TextureHandle createTexture3D(
		  uint16_t _width
		, uint16_t _height
		, uint16_t _depth
		, bool _hasMips
		, TextureFormat::Enum _format
		, uint64_t _flags = BGFX_TEXTURE_NONE|BGFX_SAMPLER_NONE
		, const Memory* _mem = NULL
		, uint64_t _external = 0
		);

	/// Allocate transient 3D texture. It's valid until `bgfx::frame` is called, and freed by
	/// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
	/// of it (clear, blit, compute write).
	///
	/// @param[in] _width Width.
	/// @param[in] _height Height.
	/// @param[in] _depth Depth.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST`
	///   is required, `BGFX_TEXTURE_READ_BACK` is not allowed.
	///
	/// @returns Texture handle, or invalid handle when no texture handle is available.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_texture_3d`.
	///
	TextureHandle allocTransientTexture3D(
		  uint16_t _width
		, uint16_t _height
		, uint16_t _depth
		, bool _hasMips
		, TextureFormat::Enum _format
		, uint64_t _flags
		);

	/// Create Cube texture.
	///
	/// @param[in] _size Cube side size.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	///   Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
	/// @param[in] _numLayers Number of layers in texture array.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. Default texture sampling mode is linear, and wrap mode is repeat.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	/// @param[in] _mem Texture data. If `_mem` is non-NULL, created texture will be immutable. If
	///   `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than
	/// @param[in] _external Native API pointer to texture.
	///
	/// @returns Texture handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_texture_cube`.
	///
	TextureHandle createTextureCube(
		  uint16_t _size
		, bool _hasMips
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		, uint64_t _flags = BGFX_TEXTURE_NONE|BGFX_SAMPLER_NONE
		, const Memory* _mem = NULL
		, uint64_t _external = 0
		);

	/// Allocate transient cube texture. It's valid until `bgfx::frame` is called, and freed by
	/// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
	/// of it (clear, blit, compute write).
	///
	/// @param[in] _size Cube side size.
	/// @param[in] _hasMips Indicates that texture contains full mip-map chain.
	/// @param[in] _numLayers Number of layers in texture array.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _flags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST`
	///   is required, `BGFX_TEXTURE_READ_BACK` is not allowed.
	///
	/// @returns Texture handle, or invalid handle when no texture handle is available.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_texture_cube`.
	///
	TextureHandle allocTransientTextureCube(
		  uint16_t _size
		, bool _hasMips
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		, uint64_t _flags
		);

	/// Update 2D texture.
	///
	/// @param[in] _handle Texture handle.
	/// @param[in] _layer Layer in texture array.
	/// @param[in] _mip Mip level.
	/// @param[in] _x X offset in texture.
	/// @param[in] _y Y offset in texture.
	/// @param[in] _width Width of texture block.
	/// @param[in] _height Height of texture block.
	/// @param[in] _mem Texture update data.
	/// @param[in] _pitch Pitch of input image (bytes). When _pitch is set to
	///   UINT16_MAX, it will be calculated internally based on _width.
	///
	/// @attention It's valid to update only mutable texture. See `bgfx::createTexture2D` for more info.
	///
	/// @attention C99's equivalent binding is `bgfx_update_texture_2d`.
	///
	void updateTexture2D(
		  TextureHandle _handle
		, uint16_t _layer
		, uint8_t _mip
		, uint16_t _x
		, uint16_t _y
		, uint16_t _width
		, uint16_t _height
		, const Memory* _mem
		, uint16_t _pitch = UINT16_MAX
		);

	/// Update 3D texture.
	///
	/// @param[in] _handle Texture handle.
	/// @param[in] _mip Mip level.
	/// @param[in] _x X offset in texture.
	/// @param[in] _y Y offset in texture.
	/// @param[in] _z Z offset in texture.
	/// @param[in] _width Width of texture block.
	/// @param[in] _height Height of texture block.
	/// @param[in] _depth Depth of texture block.
	/// @param[in] _mem Texture update data.
	///
	/// @attention It's valid to update only mutable texture. See `bgfx::createTexture3D` for more info.
	///
	/// @attention C99's equivalent binding is `bgfx_update_texture_3d`.
	///
	void updateTexture3D(
		  TextureHandle _handle
		, uint8_t _mip
		, uint16_t _x
		, uint16_t _y
		, uint16_t _z
		, uint16_t _width
		, uint16_t _height
		, uint16_t _depth
		, const Memory* _mem
		);

	/// Update Cube texture.
	///
	/// @param[in] _handle Texture handle.
	/// @param[in] _layer Layer in texture array.
	/// @param[in] _side Cubemap side `BGFX_CUBE_MAP_<POSITIVE or NEGATIVE>_<X, Y or Z>`,
	///   where 0 is +X, 1 is -X, 2 is +Y, 3 is -Y, 4 is +Z, and 5 is -Z.
	///   +----------+
	///   |-z       2|
	///   | ^  +y    |
	///   | |        |    Unfolded cube:
	///   | +---->+x |
	///   +----------+----------+----------+----------+
	///   |+y       1|+y       4|+y       0|+y       5|
	///   | ^  -x    | ^  +z    | ^  +x    | ^  -z    |
	///   | |        | |        | |        | |        |
	///   | +---->+z | +---->+x | +---->-z | +---->-x |
	///   +----------+----------+----------+----------+
	///   |+z       3|
	///   | ^  -y    |
	///   | |        |
	///   | +---->+x |
	///   +----------+
	/// @param[in] _mip Mip level.
	/// @param[in] _x X offset in texture.
	/// @param[in] _y Y offset in texture.
	/// @param[in] _width Width of texture block.
	/// @param[in] _height Height of texture block.
	/// @param[in] _mem Texture update data.
	/// @param[in] _pitch Pitch of input image (bytes). When _pitch is set to
	///   UINT16_MAX, it will be calculated internally based on _width.
	///
	/// @attention It's valid to update only mutable texture. See `bgfx::createTextureCube` for more info.
	///
	/// @attention C99's equivalent binding is `bgfx_update_texture_cube`.
	///
	void updateTextureCube(
		  TextureHandle _handle
		, uint16_t _layer
		, uint8_t _side
		, uint8_t _mip
		, uint16_t _x
		, uint16_t _y
		, uint16_t _width
		, uint16_t _height
		, const Memory* _mem
		, uint16_t _pitch = UINT16_MAX
		);

	/// Clear a texture subresource range to zero.
	///
	/// @param[in] _handle Texture handle.
	/// @param[in] _mip First mip level.
	/// @param[in] _numMips Number of mip levels.
	/// @param[in] _layer First array layer (or 3D depth slice base).
	/// @param[in] _numLayers Number of layers.
	///
	/// @attention C99's equivalent binding is `bgfx_clear_texture`.
	///
	void clear(
		  TextureHandle _handle
		, uint8_t _mip = 0
		, uint8_t _numMips = UINT8_MAX
		, uint16_t _layer = 0
		, uint16_t _numLayers = UINT16_MAX
		);

	/// Read back texture content.
	///
	/// @param[in] _src Source texture region.
	/// @param[in] _data Destination buffer.
	///
	/// @returns Frame number when the result will be available. See: `bgfx::frame`.
	///   If the device is lost before then, `bgfx::CallbackI::fatal` reports
	///   `Fatal::DeviceLost` in that frame, and `_data` is left untouched.
	///
	/// @remarks
	///   Read back is asynchronous, and the result is available at the returned frame.
	///   `TextureRegion::z` selects cube face, 3D slice, or array layer. The region must
	///   cover the whole mip.
	///
	///   Read back is not intended to be used in the main render loop, since it stalls
	///   the GPU.
	///
	/// @attention Texture must be created with `BGFX_TEXTURE_READ_BACK` flag.
	///            It's a texture for CPU readback, and can't be a GPU resource
	///            at the same time. See `examples/30-picking`.
	///
	/// @attention C99's equivalent binding is `bgfx_read_texture`.
	///
	uint32_t read(
		  const TextureRegion& _src
		, void* _data
		);

	/// Set texture debug name.
	///
	/// @param[in] _handle Texture handle.
	/// @param[in] _name Texture name.
	/// @param[in] _len Texture name length (if length is INT32_MAX, it's expected
	///   that _name is zero terminated string.
	///
	/// @attention C99's equivalent binding is `bgfx_set_texture_name`.
	///
	void setName(
		  TextureHandle _handle
		, const char* _name
		, int32_t _len = INT32_MAX
		);

	/// Returns texture direct access pointer.
	///
	/// @param[in] _handle Texture handle.
	///
	/// @returns Pointer to texture memory. If returned pointer is `NULL` direct access
	///   is not available for this texture. If pointer is `UINTPTR_MAX` sentinel value
	///   it means texture is pending creation. Pointer returned can be cached and it
	///   will be valid until texture is destroyed.
	///
	/// @attention Availability depends on: `BGFX_CAPS_TEXTURE_DIRECT_ACCESS`. This feature
	///   is available on GPUs that have unified memory architecture (UMA) support.
	///
	/// @attention C99's equivalent binding is `bgfx_get_direct_access_ptr`.
	///
	void* getDirectAccessPtr(TextureHandle _handle);

	/// Destroy texture.
	///
	/// @param[in] _handle Texture handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_texture`.
	///
	void destroy(TextureHandle _handle);

	/// Create frame buffer (simple).
	///
	/// @param[in] _width Texture width.
	/// @param[in] _height Texture height.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _textureFlags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. Default texture sampling mode is linear, and wrap mode is repeat.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	///
	/// @returns Frame buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_frame_buffer`.
	///
	FrameBufferHandle createFrameBuffer(
		  uint16_t _width
		, uint16_t _height
		, TextureFormat::Enum _format
		, uint64_t _textureFlags = BGFX_SAMPLER_U_CLAMP|BGFX_SAMPLER_V_CLAMP
		);

	/// Create frame buffer with size based on back-buffer ratio. Frame buffer will maintain ratio
	/// if back buffer resolution changes.
	///
	/// @param[in] _ratio Frame buffer size in respect to back-buffer size. See:
	///   `BackbufferRatio::Enum`.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	/// @param[in] _textureFlags Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
	///   flags. Default texture sampling mode is linear, and wrap mode is repeat.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	///
	/// @returns Frame buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_frame_buffer_scaled`.
	///
	FrameBufferHandle createFrameBuffer(
		  BackbufferRatio::Enum _ratio
		, TextureFormat::Enum _format
		, uint64_t _textureFlags = BGFX_SAMPLER_U_CLAMP|BGFX_SAMPLER_V_CLAMP
		);

	/// Create MRT frame buffer from texture handles (simple).
	///
	/// @param[in] _num Number of texture handles.
	/// @param[in] _handles Texture attachments.
	/// @param[in] _destroyTexture If true, textures will be destroyed when
	///   frame buffer is destroyed.
	///
	/// @returns Frame buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_frame_buffer_from_handles`.
	///
	FrameBufferHandle createFrameBuffer(
		  uint8_t _num
		, const TextureHandle* _handles
		, bool _destroyTexture = false
		);

	/// Create MRT frame buffer from texture handles with specific layer and
	/// mip level.
	///
	/// @param[in] _num Number of attachments.
	/// @param[in] _attachment Attachment texture info. See: `bgfx::Attachment`.
	/// @param[in] _destroyTexture If true, textures will be destroyed when
	///   frame buffer is destroyed.
	///
	/// @returns Frame buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_create_frame_buffer_from_attachment`.
	///
	FrameBufferHandle createFrameBuffer(
		  uint8_t _num
		, const Attachment* _attachment
		, bool _destroyTexture = false
		);

	/// Allocate transient MRT frame buffer from texture handles (simple). It's valid until
	/// `bgfx::frame` is called, and freed by bgfx (never destroyed). Attachments can be
	/// transient textures (`bgfx::allocTransientTexture2D`) allocated this frame, or textures;
	/// textures are never destroyed with it.
	///
	/// @param[in] _num Number of texture handles.
	/// @param[in] _handles Texture attachments.
	///
	/// @returns Frame buffer handle, or invalid handle when no frame buffer handle is available.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_frame_buffer_from_handles`.
	///
	FrameBufferHandle allocTransientFrameBuffer(
		  uint8_t _num
		, const TextureHandle* _handles
		);

	/// Allocate transient MRT frame buffer from texture handles with specific layer and mip
	/// level. It's valid until `bgfx::frame` is called, and freed by bgfx (never destroyed).
	/// Attachments can be transient textures (`bgfx::allocTransientTexture2D`) allocated this
	/// frame, or textures; textures are never destroyed with it.
	///
	/// @param[in] _num Number of attachments.
	/// @param[in] _attachment Attachment texture info. See: `bgfx::Attachment`.
	///
	/// @returns Frame buffer handle, or invalid handle when no frame buffer handle is available.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transient_frame_buffer_from_attachment`.
	///
	FrameBufferHandle allocTransientFrameBuffer(
		  uint8_t _num
		, const Attachment* _attachment
		);

	/// Create a frame buffer for a window, from a full swap chain description.
	///
	/// @param[in] _desc Swap chain description. See: `bgfx::SwapChain`.
	///
	/// @returns Frame buffer handle.
	///
	/// @remarks
	///   Frame buffer cannot be used for sampling.
	///
	/// @attention Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
	///
	/// @attention C99's equivalent binding is `bgfx_create_frame_buffer_from_swap_chain`.
	///
	FrameBufferHandle createFrameBuffer(const SwapChain& _desc);

	/// Change a swap chain's size, format or per-surface flags, in place.
	///
	/// The frame buffer handle stays valid, so nothing that refers to it has to be
	/// rebuilt. Pass `BGFX_INVALID_HANDLE` to address the window bgfx was
	/// initialized with.
	///
	/// @param[in] _handle Window frame buffer handle. The window bgfx was initialized
	///   with is not addressed here; it is `bgfx::reset`'s swap chain.
	/// @param[in] _desc Swap chain description. See: `bgfx::SwapChain`.
	///
	/// @attention Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
	///
	/// @attention C99's equivalent binding is `bgfx_update_swap_chain`.
	///
	void updateSwapChain(
		  FrameBufferHandle _handle
		, const SwapChain& _desc
		);

	/// Set frame buffer debug name.
	///
	/// @param[in] _handle Frame buffer handle.
	/// @param[in] _name Frame buffer name.
	/// @param[in] _len Frame buffer name length (if length is INT32_MAX, it's expected
	///   that _name is zero terminated string.
	///
	/// @attention C99's equivalent binding is `bgfx_set_frame_buffer_name`.
	///
	void setName(
		  FrameBufferHandle _handle
		, const char* _name
		, int32_t _len = INT32_MAX
		);

	/// Obtain texture handle of frame buffer attachment.
	///
	/// @param[in] _handle Frame buffer handle.
	/// @param[in] _attachment
	///
	/// @attention C99's equivalent binding is `bgfx_get_texture`.
	///
	TextureHandle getTexture(
		  FrameBufferHandle _handle
		, uint8_t _attachment = 0
		);

	/// Destroy frame buffer.
	///
	/// @param[in] _handle Frame buffer handle.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_frame_buffer`.
	///
	void destroy(FrameBufferHandle _handle);

	/// Create shader uniform parameter.
	///
	/// @param[in] _name Uniform name in shader.
	/// @param[in] _type Type of uniform (See: `bgfx::UniformType`).
	/// @param[in] _num Number of elements in array.
	///
	/// @returns Handle to uniform object.
	///
	/// @remarks
	///   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
	///      multiple times with the same uniform name. The library will always
	///      return the same handle, but the handle reference count will be
	///      incremented. This means that the same number of `bgfx::destroyUniform`
	///      must be called to properly destroy the uniform.
	///
	///   2. Predefined uniforms (declared in `bgfx_shader.sh`):
	///      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
	///        view, in pixels.
	///      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
	///        width and height
	///      - `u_view mat4` - view matrix
	///      - `u_invView mat4` - inverted view matrix
	///      - `u_proj mat4` - projection matrix
	///      - `u_invProj mat4` - inverted projection matrix
	///      - `u_viewProj mat4` - concatenated view projection matrix
	///      - `u_invViewProj mat4` - concatenated inverted view projection matrix
	///      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
	///      - `u_modelView mat4` - concatenated model view matrix, only first
	///        model matrix from array is used.
	///      - `u_invModelView mat4` - inverted concatenated model view matrix.
	///      - `u_modelViewProj mat4` - concatenated model view projection matrix.
	///      - `u_alphaRef float` - alpha reference value for alpha test.
	///
	/// @attention C99's equivalent binding is `bgfx_create_uniform`.
	///
	UniformHandle createUniform(
		  const char* _name
		, UniformType::Enum _type
		, uint16_t _num = 1
		);

	/// Create shader uniform parameter.
	///
	/// @param[in] _name Uniform name in shader.
	/// @param[in] _freq Uniform change frequency (See: `bgfx::UniformFreq`).
	/// @param[in] _type Type of uniform (See: `bgfx::UniformType`).
	/// @param[in] _num Number of elements in array.
	///
	/// @returns Handle to uniform object.
	///
	/// @remarks
	///   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
	///      multiple times with the same uniform name. The library will always
	///      return the same handle, but the handle reference count will be
	///      incremented. This means that the same number of `bgfx::destroyUniform`
	///      must be called to properly destroy the uniform.
	///
	///   2. Predefined uniforms (declared in `bgfx_shader.sh`):
	///      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
	///        view, in pixels.
	///      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
	///        width and height
	///      - `u_view mat4` - view matrix
	///      - `u_invView mat4` - inverted view matrix
	///      - `u_proj mat4` - projection matrix
	///      - `u_invProj mat4` - inverted projection matrix
	///      - `u_viewProj mat4` - concatenated view projection matrix
	///      - `u_invViewProj mat4` - concatenated inverted view projection matrix
	///      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
	///      - `u_modelView mat4` - concatenated model view matrix, only first
	///        model matrix from array is used.
	///      - `u_invModelView mat4` - inverted concatenated model view matrix.
	///      - `u_modelViewProj mat4` - concatenated model view projection matrix.
	///      - `u_alphaRef float` - alpha reference value for alpha test.
	///
	/// @attention C99's equivalent binding is `bgfx_create_uniform_with_freq`.
	///
	UniformHandle createUniform(
		  const char* _name
		, UniformFreq::Enum _freq
		, UniformType::Enum _type
		, uint16_t _num = 1
		);

	/// Retrieve uniform info.
	///
	/// @param[in] _handle Handle to uniform object.
	/// @param[out] _info Uniform info.
	///
	/// @attention C99's equivalent binding is `bgfx_get_uniform_info`.
	///
	void getUniformInfo(
		  UniformHandle _handle
		, UniformInfo& _info
		);

	/// Destroy shader uniform parameter.
	///
	/// @param[in] _handle Handle to uniform object.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_uniform`.
	///
	void destroy(UniformHandle _handle);

	/// Create occlusion query. Occlusion queries allow the GPU to determine
	/// if any pixels passed the depth test.
	///
	/// @returns Handle to occlusion query object.
	///
	/// @attention C99's equivalent binding is `bgfx_create_occlusion_query`.
	///
	OcclusionQueryHandle createOcclusionQuery();

	/// Retrieve occlusion query result from previous frame.
	///
	/// @param[in] _handle Handle to occlusion query object.
	/// @param[out] _result Number of pixels that passed test. This argument
	///   can be `NULL` if result of occlusion query is not needed.
	///
	/// @returns Occlusion query result.
	///
	/// @attention C99's equivalent binding is `bgfx_get_result`.
	///
	OcclusionQueryResult::Enum getResult(
		  OcclusionQueryHandle _handle
		, int32_t* _result = NULL
		);

	/// Destroy occlusion query.
	///
	/// @param[in] _handle Handle to occlusion query object.
	///
	/// @attention C99's equivalent binding is `bgfx_destroy_occlusion_query`.
	///
	void destroy(OcclusionQueryHandle _handle);

	/// Set palette color value.
	///
	/// @param[in] _index Index into palette.
	/// @param[in] _rgba RGBA floating point values.
	///
	/// @attention C99's equivalent binding is `bgfx_set_palette_color`.
	///
	void setPaletteColor(
		  uint8_t _index
		, const float _rgba[4]
		);

	/// Set palette color value.
	///
	/// @param[in] _index Index into palette.
	/// @param[in] _r Red value (RGBA floating point values)
	/// @param[in] _g Green value (RGBA floating point values)
	/// @param[in] _b Blue value (RGBA floating point values)
	/// @param[in] _a Alpha value (RGBA floating point values)
	///
	/// @attention C99's equivalent binding is `bgfx_set_palette_color_rgba32f`.
	///
	void setPaletteColor(
		  uint8_t _index
		, float _r
		, float _g
		, float _b
		, float _a
		);

	/// Set palette color value.
	///
	/// @param[in] _index Index into palette.
	/// @param[in] _rgba Packed 32-bit RGBA value.
	///
	/// @attention C99's equivalent binding is `bgfx_set_palette_color_rgba8`.
	///
	void setPaletteColor(
		  uint8_t _index
		, uint32_t _rgba
		);

	/// Set view name.
	///
	/// @param[in] _id View id.
	/// @param[in] _name View name.
	/// @param[in] _len View name length (if length is INT32_MAX, it's expected
	///   that _name is zero terminated string.
	///
	/// @remarks
	///   This is debug only feature.
	///
	///   In graphics debugger view name will appear as:
	///
	///       "nnnnc <view name>"
	///        ^   ^ ^
	///        |   +--- compute (C)
	///        +------- view id
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_name`.
	///
	void setViewName(
		  ViewId _id
		, const char* _name
		, int32_t _len = INT32_MAX
		);

	/// Set view rectangle. Draw primitive outside view will be clipped.
	///
	/// @param[in] _id View id.
	/// @param[in] _x Position x from the left corner of the window. Can be
	///   negative to place view origin outside of the window.
	/// @param[in] _y Position y from the top corner of the window. Can be
	///   negative to place view origin outside of the window.
	/// @param[in] _width Width of view port region.
	/// @param[in] _height Height of view port region.
	/// @param[in] _minDepth Viewport minimum depth (maps clip-space z=0).
	/// @param[in] _maxDepth Viewport maximum depth (maps clip-space z=1).
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_rect`.
	///
	void setViewRect(
		  ViewId _id
		, int16_t _x
		, int16_t _y
		, uint16_t _width
		, uint16_t _height
		, float _minDepth = 0.0f
		, float _maxDepth = 1.0f
		);

	/// Set view rectangle. Draw primitive outside view will be clipped.
	///
	/// @param[in] _id View id.
	/// @param[in] _x Position x from the left corner of the window. Can be
	///   negative to place view origin outside of the window.
	/// @param[in] _y Position y from the top corner of the window. Can be
	///   negative to place view origin outside of the window.
	/// @param[in] _ratio Width and height will be set in respect to back-buffer size.
	///   See: `BackbufferRatio::Enum`.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_rect_ratio`.
	///
	void setViewRect(
		  ViewId _id
		, int16_t _x
		, int16_t _y
		, BackbufferRatio::Enum _ratio
		);

	/// Set view scissor. Draw primitive outside view will be clipped. When
	/// _x, _y, _width and _height are set to 0, scissor will be disabled.
	///
	/// @param[in] _id View id.
	/// @param[in] _x Position x from the left corner of the window.
	/// @param[in] _y Position y from the top corner of the window.
	/// @param[in] _width Width of view scissor region.
	/// @param[in] _height Height of view scissor region.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_scissor`.
	///
	void setViewScissor(
		  ViewId _id
		, uint16_t _x = 0
		, uint16_t _y = 0
		, uint16_t _width = 0
		, uint16_t _height = 0
		);

	/// Set view depth bias. Applies to all draws in the view unless overridden per-draw
	/// with `bgfx::setDepthControl`.
	///
	/// @param[in] _id View id.
	/// @param[in] _constant Constant depth bias.
	/// @param[in] _slopeScale Slope-scaled depth bias.
	/// @param[in] _clamp Depth bias clamp.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_depth_bias`.
	///
	void setViewDepthBias(
		  ViewId _id
		, int32_t _constant = 0
		, float _slopeScale = 0.0f
		, float _clamp = 0.0f
		);

	/// Set view multisample coverage mask. Combined with the per-draw mask set by
	/// `bgfx::setSampleMask`, so a draw can narrow the view's mask but not widen it.
	///
	/// @param[in] _id View id.
	/// @param[in] _mask Sample coverage mask.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_sample_mask`.
	///
	void setViewSampleMask(
		  ViewId _id
		, uint32_t _mask = UINT32_MAX
		);

	/// Set view clear flags.
	///
	/// @param[in] _id View id.
	/// @param[in] _flags Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear
	///   operation. See: `BGFX_CLEAR_*`.
	/// @param[in] _rgba Color clear value.
	/// @param[in] _depth Depth clear value.
	/// @param[in] _stencil Stencil clear value.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_clear`.
	///
	void setViewClear(
		  ViewId _id
		, uint16_t _flags
		, uint32_t _rgba = 0x000000ff
		, float _depth = 1.0f
		, uint8_t _stencil = 0
		);

	/// Set view clear flags with different clear color for each
	/// frame buffer texture. `bgfx::setPaletteColor` must be used to set up a
	/// clear color palette. Frame buffer attachment with palette index set to
	/// `UINT8_MAX` is not cleared.
	///
	/// @param[in] _id View id.
	/// @param[in] _flags Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear
	///   operation. See: `BGFX_CLEAR_*`.
	/// @param[in] _depth Depth clear value.
	/// @param[in] _stencil Stencil clear value.
	/// @param[in] _c0 Palette index for frame buffer attachment 0.
	/// @param[in] _c1 Palette index for frame buffer attachment 1.
	/// @param[in] _c2 Palette index for frame buffer attachment 2.
	/// @param[in] _c3 Palette index for frame buffer attachment 3.
	/// @param[in] _c4 Palette index for frame buffer attachment 4.
	/// @param[in] _c5 Palette index for frame buffer attachment 5.
	/// @param[in] _c6 Palette index for frame buffer attachment 6.
	/// @param[in] _c7 Palette index for frame buffer attachment 7.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_clear_mrt`.
	///
	void setViewClear(
		  ViewId _id
		, uint16_t _flags
		, float _depth
		, uint8_t _stencil
		, uint8_t _c0 = UINT8_MAX
		, uint8_t _c1 = UINT8_MAX
		, uint8_t _c2 = UINT8_MAX
		, uint8_t _c3 = UINT8_MAX
		, uint8_t _c4 = UINT8_MAX
		, uint8_t _c5 = UINT8_MAX
		, uint8_t _c6 = UINT8_MAX
		, uint8_t _c7 = UINT8_MAX
		);

	/// Set view sorting mode.
	///
	/// @param[in] _id View id.
	/// @param[in] _mode View sort mode. See `ViewMode::Enum`.
	///
	/// @remarks
	///   View mode must be set prior calling `bgfx::submit` for the view.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_mode`.
	///
	void setViewMode(
		  ViewId _id
		, ViewMode::Enum _mode = ViewMode::Default
		);

	/// Set view frame buffer.
	///
	/// @param[in] _id View id.
	/// @param[in] _handle Frame buffer handle. Passing `BGFX_INVALID_HANDLE` as
	///   frame buffer handle will draw primitives from this view into
	///   default back buffer.
	///
	/// @remarks
	///   Not persistent after `bgfx::reset` call.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_frame_buffer`.
	///
	void setViewFrameBuffer(
		  ViewId _id
		, FrameBufferHandle _handle
		);

	/// Set view's view matrix and projection matrix,
	/// all draw primitives in this view will use these two matrices.
	///
	/// @param[in] _id View id.
	/// @param[in] _view View matrix.
	/// @param[in] _proj Projection matrix.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_transform`.
	///
	void setViewTransform(
		  ViewId _id
		, const void* _view
		, const void* _proj
		);

	/// Post submit view reordering. A view in `_order` that currently renders
	/// outside the remapped range swaps places with the view it displaces, so the
	/// order stays a permutation of all view ids.
	///
	/// @param[in] _id First view id.
	/// @param[in] _num Number of views to remap.
	/// @param[in] _order View remap id table. Passing `NULL` will reset view ids
	///   to default state.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_order`.
	///
	void setViewOrder(
		  ViewId _id = 0
		, uint16_t _num = UINT16_MAX
		, const ViewId* _order = NULL
		);

	/// Set view shading rate.
	///
	/// @param[in] _id View id.
	/// @param[in] _shadingRate Shading rate.
	///
	/// @attention Availability depends on: `BGFX_CAPS_VARIABLE_RATE_SHADING`.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_shading_rate`.
	///
	void setViewShadingRate(
		  ViewId _id
		, ShadingRate::Enum _shadingRate = ShadingRate::Rate1x1
		);

	/// Reset all view settings to default, including the view name.
	///
	/// @param[in] _id _id View id.
	///
	/// @attention C99's equivalent binding is `bgfx_reset_view`.
	///
	void resetView(ViewId _id);

	/// Begin submitting draw calls from thread. Obtains an encoder that can be
	/// used to submit draw calls, compute dispatches, and state changes.
	///
	/// In multithreaded mode (`BGFX_CONFIG_MULTITHREADED=1`), multiple threads
	/// can each obtain their own encoder and submit draw calls in parallel.
	/// Each encoder writes into its own uniform buffer, so there is no
	/// contention between threads. The maximum number of simultaneous encoders
	/// is configured via `Limits.maxEncoders` in `bgfx::Init` (default: 8).
	///
	/// When called from the API thread (the thread that called `bgfx::init`)
	/// with `_forceNewEncoder` set to `false`, the default internal encoder
	/// (encoder 0) is returned. This is the same encoder used by the legacy
	/// non-encoder API (`bgfx::setState`, `bgfx::submit`, etc.). When called
	/// from a worker thread (or with `_forceNewEncoder` set to `true`), a new
	/// encoder is allocated from the encoder pool.
	///
	/// @param[in] _forceNewEncoder Force allocation of a new encoder from the pool,
	///   even when called from the API thread.
	///
	/// @returns Encoder.
	///
	/// @remarks
	///   The returned `Encoder` pointer is valid until `bgfx::end` is called
	///   with it. All encoders must be ended before `bgfx::frame` is called.
	///   If `bgfx::frame` is called while encoders are still active, it will
	///   wait for them to finish. Returns `NULL` if no encoder slots are
	///   available (all `maxEncoders` slots are in use).
	///   See also: `bgfx::end`, `bgfx::frame`.
	///
	/// @attention C99's equivalent binding is `bgfx_encoder_begin`.
	///
	Encoder* begin(bool _forceNewEncoder = false);

	/// End submitting draw calls from thread. Returns the encoder obtained from
	/// `bgfx::begin` back to the encoder pool.
	///
	/// After this call the `Encoder` pointer is no longer valid and must not
	/// be used. The encoder's recorded draw calls and state changes are finalized
	/// and will be included in the next frame when `bgfx::frame` is called.
	///
	/// @param[in] _encoder Encoder.
	///
	/// @remarks
	///   Must be called from the same thread that called `bgfx::begin` for
	///   this encoder. All encoders must be ended before `bgfx::frame` is
	///   called. The default encoder (encoder 0, used by the legacy API) is
	///   managed internally and does not need to be passed to `bgfx::end`;
	///   passing it is harmless but has no effect.
	///   See also: `bgfx::begin`, `bgfx::frame`.
	///
	/// @attention C99's equivalent binding is `bgfx_encoder_end`.
	///
	void end(Encoder* _encoder);

	/// Set shader uniform parameter for view.
	///
	/// @param[in] _id View id.
	/// @param[in] _handle Uniform.
	/// @param[in] _value Pointer to uniform data.
	/// @param[in] _num Number of elements. Passing `UINT16_MAX` will
	///   use the _num passed on uniform creation.
	///
	/// @attention Uniform must be created with `bgfx::UniformFreq::View` argument.
	///
	/// @attention C99's equivalent binding is `bgfx_set_view_uniform`.
	///
	void setViewUniform(
		  ViewId _id
		, UniformHandle _handle
		, const void* _value
		, uint16_t _num = 1
		);

	/// Set shader uniform parameter for frame.
	///
	/// @param[in] _handle Uniform.
	/// @param[in] _value Pointer to uniform data.
	/// @param[in] _num Number of elements. Passing `UINT16_MAX` will
	///   use the _num passed on uniform creation.
	///
	/// @attention Uniform must be created with `bgfx::UniformFreq::Frame` argument.
	///
	/// @attention C99's equivalent binding is `bgfx_set_frame_uniform`.
	///
	void setFrameUniform(
		  UniformHandle _handle
		, const void* _value
		, uint16_t _num = 1
		);

	/// Request screen shot of window back buffer.
	///
	/// @param[in] _handle Frame buffer handle. If handle is `BGFX_INVALID_HANDLE` request will be
	///   made for main window back buffer.
	/// @param[in] _filePath Will be passed to `bgfx::CallbackI::screenShot` callback.
	///   If the device is lost before the screenshot is taken,
	///   `bgfx::CallbackI::fatal` reports `Fatal::DeviceLost` in that frame
	///   and `screenShot` is not called for this request.
	///
	/// @remarks
	///   `bgfx::CallbackI::screenShot` must be implemented.
	///
	/// @attention Frame buffer handle must be created with OS' target native window handle.
	///
	/// @attention C99's equivalent binding is `bgfx_request_screen_shot`.
	///
	void requestScreenShot(
		  FrameBufferHandle _handle
		, const char* _filePath
		);

	/// Render frame. Executes the actual GPU rendering work for one frame.
	///
	/// In the default **multithreaded** configuration, `bgfx::renderFrame` runs
	/// on the **render thread** while `bgfx::frame` runs on the **API thread**.
	/// Their interaction is as follows:
	///
	///   1. The render thread calls `bgfx::renderFrame`, which blocks waiting
	///      for the API thread to signal that a new frame is ready.
	///   2. On the API thread, `bgfx::frame` finishes building the frame,
	///      swaps internal submit/render buffers, and signals the render thread.
	///   3. `bgfx::renderFrame` wakes up, executes pre-render commands,
	///      submits GPU draw calls, executes post-render commands, flips the
	///      back buffer, then signals back to the API thread that rendering
	///      is complete.
	///   4. The API thread's next `bgfx::frame` call waits for this completion
	///      signal before swapping buffers again.
	///
	/// This double-buffered semaphore handshake allows the API thread and
	/// render thread to run in parallel, overlapping CPU frame building with
	/// GPU rendering.
	///
	/// @param[in] _msecs Timeout in milliseconds.
	///
	/// @returns Current renderer context state. See: `bgfx::RenderFrame`.
	///
	/// @attention `bgfx::renderFrame` is a blocking call. It waits for
	///   `bgfx::frame` to be called from the API thread to process the frame.
	///   If a timeout value is passed, the call will return
	///   `RenderFrame::Timeout` even if `bgfx::frame` has not been called.
	///   A value of -1 (default) means wait indefinitely (up to
	///   `BGFX_CONFIG_API_SEMAPHORE_TIMEOUT`).
	///
	/// @warning This call should only be used on platforms that don't allow
	///   creating a separate rendering thread. If it is called before
	///   `bgfx::init`, the internal render thread won't be created by the
	///   `bgfx::init` call, and the user is responsible for calling
	///   `bgfx::renderFrame` on the render thread each frame. If both
	///   `bgfx::renderFrame` and `bgfx::init` are called from the same
	///   thread, bgfx operates in single-threaded mode and `bgfx::frame`
	///   will internally invoke `bgfx::renderFrame` automatically.
	///   See also: `bgfx::frame`.
	///
	/// @attention C99's equivalent binding is `bgfx_render_frame`.
	///
	RenderFrame::Enum renderFrame(int32_t _msecs = -1);

	/// Get internal data for interop.
	///
	/// @returns Internal data.
	///
	/// @attention It's expected you understand some bgfx internals before you
	///   use this call.
	///
	/// @warning Must be called only on render thread.
	///
	/// @attention C99's equivalent binding is `bgfx_get_internal_data`.
	///
	const InternalData* getInternalData();

	/// Sets a debug marker. This allows you to group graphics calls together for easy browsing in
	/// graphics debugging tools.
	///
	/// @param[in] _name Marker name.
	/// @param[in] _len Marker name length (if length is INT32_MAX, it's expected
	///   that _name is zero terminated string.
	///
	/// @attention C99's equivalent binding is `bgfx_set_marker`.
	///
	void setMarker(
		  const char* _name
		, int32_t _len = INT32_MAX
		);

	/// Set render states for draw primitive.
	///
	/// @param[in] _state State flags. Default state for primitive type is
	///   triangles. See: `BGFX_STATE_DEFAULT`.
	///   - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.
	///   - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.
	///   - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.
	///   - `BGFX_STATE_CULL_*` - Backface culling mode.
	///   - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.
	///   - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.
	///   - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.
	/// @param[in] _rgba Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and
	///   `BGFX_STATE_BLEND_INV_FACTOR` blend modes.
	///
	/// @remarks
	///   1. To set up more complex states use:
	///      `BGFX_STATE_ALPHA_REF(_ref)`,
	///      `BGFX_STATE_POINT_SIZE(_size)`,
	///      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
	///      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
	///      `BGFX_STATE_BLEND_EQUATION(_equation)`,
	///      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
	///   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
	///      equation is specified.
	///
	/// @attention C99's equivalent binding is `bgfx_set_state`.
	///
	void setState(
		  uint64_t _state
		, uint32_t _rgba = 0
		);

	/// Set condition for rendering.
	///
	/// @param[in] _handle Occlusion query handle.
	/// @param[in] _visible Render if occlusion query is visible.
	///
	/// @attention C99's equivalent binding is `bgfx_set_condition`.
	///
	void setCondition(
		  OcclusionQueryHandle _handle
		, bool _visible
		);

	/// Set stencil test state.
	///
	/// @param[in] _fstencil Front stencil state.
	/// @param[in] _bstencil Back stencil state. If back is set to `BGFX_STENCIL_NONE`
	///   _fstencil is applied to both front and back facing primitives.
	///
	/// @attention C99's equivalent binding is `bgfx_set_stencil`.
	///
	void setStencil(
		  uint32_t _fstencil
		, uint32_t _bstencil = BGFX_STENCIL_NONE
		);

	/// Set multisample coverage mask for draw primitive. Samples whose bit is clear
	/// in the mask are never written, regardless of the coverage the rasterizer
	/// computes. Only has an effect when rendering to a multisampled target.
	///
	/// @param[in] _mask Sample coverage mask.
	///
	/// @attention C99's equivalent binding is `bgfx_set_sample_mask`.
	///
	void setSampleMask(uint32_t _mask = UINT32_MAX);

	/// Set scissor for draw primitive.
	///
	/// @param[in] _x Position x from the left corner of the window.
	/// @param[in] _y Position y from the top corner of the window.
	/// @param[in] _width Width of view scissor region.
	/// @param[in] _height Height of view scissor region.
	///
	/// @returns Scissor cache index.
	///
	/// @remarks
	///   To scissor for all primitives in view see `bgfx::setViewScissor`.
	///
	/// @attention C99's equivalent binding is `bgfx_set_scissor`.
	///
	uint16_t setScissor(
		  uint16_t _x
		, uint16_t _y
		, uint16_t _width
		, uint16_t _height
		);

	/// Set scissor from cache for draw primitive.
	///
	/// @param[in] _cache Index in scissor cache.
	///
	/// @remarks
	///   To scissor for all primitives in view see `bgfx::setViewScissor`.
	///
	/// @attention C99's equivalent binding is `bgfx_set_scissor_cached`.
	///
	void setScissor(uint16_t _cache = UINT16_MAX);

	/// Set depth control (depth bias and depth clip) for draw primitive. Overrides the
	/// view depth bias for this draw.
	///
	/// @param[in] _constant Constant depth bias.
	/// @param[in] _slopeScale Slope-scaled depth bias.
	/// @param[in] _clamp Depth bias clamp.
	/// @param[in] _depthClamp Disable depth clipping and clamp NDC depth to the [0,1] range instead.
	///
	/// @returns Depth control cache index.
	///
	/// @attention C99's equivalent binding is `bgfx_set_depth_control`.
	///
	uint16_t setDepthControl(
		  int32_t _constant
		, float _slopeScale
		, float _clamp = 0.0f
		, bool _depthClamp = false
		);

	/// Set depth control from depth-control cache for draw primitive.
	///
	/// @param[in] _cache Index in depth control cache.
	///
	/// @attention C99's equivalent binding is `bgfx_set_depth_control_cached`.
	///
	void setDepthControl(uint16_t _cache = UINT16_MAX);

	/// Set model matrix for draw primitive. If it is not called,
	/// the model will be rendered with an identity model matrix.
	///
	/// @param[in] _mtx Pointer to first matrix in array.
	/// @param[in] _num Number of matrices in array.
	///
	/// @returns Index into matrix cache in case the same model matrix has
	///   to be used for other draw primitive call.
	///
	/// @attention C99's equivalent binding is `bgfx_set_transform`.
	///
	uint32_t setTransform(
		  const void* _mtx
		, uint16_t _num = 1
		);

	///  Set model matrix from matrix cache for draw primitive.
	///
	/// @param[in] _cache Index in matrix cache.
	/// @param[in] _num Number of matrices from cache.
	///
	/// @attention C99's equivalent binding is `bgfx_set_transform_cached`.
	///
	void setTransform(
		  uint32_t _cache
		, uint16_t _num = 1
		);

	/// Reserve matrices in internal matrix cache.
	///
	/// @param[out] _transform Pointer to `Transform` structure.
	/// @param[in] _num Number of matrices.
	///
	/// @returns Index in matrix cache.
	///
	/// @attention Pointer returned can be modified until `bgfx::frame` is called.
	///
	/// @attention C99's equivalent binding is `bgfx_alloc_transform`.
	///
	uint32_t allocTransform(
		  Transform* _transform
		, uint16_t _num
		);

	/// Set shader uniform parameter for draw primitive.
	///
	/// @param[in] _handle Uniform.
	/// @param[in] _value Pointer to uniform data.
	/// @param[in] _num Number of elements. Passing `UINT16_MAX` will
	///   use the _num passed on uniform creation.
	///
	/// @attention C99's equivalent binding is `bgfx_set_uniform`.
	///
	void setUniform(
		  UniformHandle _handle
		, const void* _value
		, uint16_t _num = 1
		);

	/// Set shader uniform parameter by reference. Unlike `bgfx::setUniform`, the data
	/// is not copied immediately; the renderer reads it from `_value` at frame render
	/// time. The pointer must remain valid and unchanged until the frame is rendered
	/// (up to two `bgfx::frame` calls with multithreaded submission).
	///
	/// @param[in] _handle Uniform.
	/// @param[in] _value Pointer to uniform data. Must stay valid until the frame is rendered.
	/// @param[in] _num Number of elements. Passing `UINT16_MAX` will
	///   use the _num passed on uniform creation.
	///
	/// @attention C99's equivalent binding is `bgfx_set_uniform_ref`.
	///
	void setUniformRef(
		  UniformHandle _handle
		, const void* _value
		, uint16_t _num = UINT16_MAX
		);

	/// Set index buffer for draw primitive.
	///
	/// @param[in] _handle Index buffer.
	///
	void setIndexBuffer(IndexBufferHandle _handle);

	/// Set index buffer for draw primitive.
	///
	/// @param[in] _handle Index buffer.
	/// @param[in] _firstIndex First index to render.
	/// @param[in] _numIndices Number of indices to render.
	///
	/// @attention C99's equivalent binding is `bgfx_set_index_buffer`.
	///
	void setIndexBuffer(
		  IndexBufferHandle _handle
		, uint32_t _firstIndex
		, uint32_t _numIndices
		);

	/// Set index buffer for draw primitive.
	///
	/// @param[in] _handle Dynamic index buffer.
	///
	void setIndexBuffer(DynamicIndexBufferHandle _handle);

	/// Set index buffer for draw primitive.
	///
	/// @param[in] _handle Dynamic index buffer.
	/// @param[in] _firstIndex First index to render.
	/// @param[in] _numIndices Number of indices to render.
	///
	/// @attention C99's equivalent binding is `bgfx_set_dynamic_index_buffer`.
	///
	void setIndexBuffer(
		  DynamicIndexBufferHandle _handle
		, uint32_t _firstIndex
		, uint32_t _numIndices
		);

	/// Set index buffer for draw primitive.
	///
	/// @param[in] _tib Transient index buffer.
	///
	void setIndexBuffer(const TransientIndexBuffer* _tib);

	/// Set index buffer for draw primitive.
	///
	/// @param[in] _tib Transient index buffer.
	/// @param[in] _firstIndex First index to render.
	/// @param[in] _numIndices Number of indices to render.
	///
	/// @attention C99's equivalent binding is `bgfx_set_transient_index_buffer`.
	///
	void setIndexBuffer(
		  const TransientIndexBuffer* _tib
		, uint32_t _firstIndex
		, uint32_t _numIndices
		);

	/// Set vertex buffer for draw primitive.
	///
	/// @param[in] _stream Vertex stream.
	/// @param[in] _handle Vertex buffer.
	///
	void setVertexBuffer(
		  uint8_t _stream
		, VertexBufferHandle _handle
		);

	/// Set vertex buffer for draw primitive.
	///
	/// @param[in] _stream Vertex stream.
	/// @param[in] _handle Vertex buffer.
	/// @param[in] _startVertex First vertex to render.
	/// @param[in] _numVertices Number of vertices to render.
	/// @param[in] _layoutHandle Vertex layout for aliasing vertex buffer. If invalid
	///   handle is used, vertex layout used for creation
	///   of vertex buffer will be used.
	///
	/// @attention C99's equivalent bindings are `bgfx_set_vertex_buffer_with_layout`, `bgfx_set_vertex_buffer`.
	///
	void setVertexBuffer(
		  uint8_t _stream
		, VertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle = BGFX_INVALID_HANDLE
		);

	/// Set vertex buffer for draw primitive.
	///
	/// @param[in] _stream Vertex stream.
	/// @param[in] _handle Dynamic vertex buffer.
	///
	void setVertexBuffer(
		  uint8_t _stream
		, DynamicVertexBufferHandle _handle
		);

	/// Set vertex buffer for draw primitive.
	///
	/// @param[in] _stream Vertex stream.
	/// @param[in] _handle Dynamic vertex buffer.
	/// @param[in] _startVertex First vertex to render.
	/// @param[in] _numVertices Number of vertices to render.
	/// @param[in] _layoutHandle Vertex layout for aliasing vertex buffer. If invalid
	///   handle is used, vertex layout used for creation
	///   of vertex buffer will be used.
	///
	/// @attention C99's equivalent bindings are `bgfx_set_dynamic_vertex_buffer_with_layout`, `bgfx_set_dynamic_vertex_buffer`.
	///
	void setVertexBuffer(
		  uint8_t _stream
		, DynamicVertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle = BGFX_INVALID_HANDLE
		);

	/// Set vertex buffer for draw primitive.
	///
	/// @param[in] _stream Vertex stream.
	/// @param[in] _tvb Transient vertex buffer.
	///
	void setVertexBuffer(
		  uint8_t _stream
		, const TransientVertexBuffer* _tvb
		);

	/// Set vertex buffer for draw primitive.
	///
	/// @param[in] _stream Vertex stream.
	/// @param[in] _tvb Transient vertex buffer.
	/// @param[in] _startVertex First vertex to render.
	/// @param[in] _numVertices Number of vertices to render.
	/// @param[in] _layoutHandle Vertex layout for aliasing vertex buffer. If invalid
	///   handle is used, vertex layout used for creation
	///   of vertex buffer will be used.
	///
	/// @attention C99's equivalent bindings are `bgfx_set_transient_vertex_buffer_with_layout`, `bgfx_set_transient_vertex_buffer`.
	///
	void setVertexBuffer(
		  uint8_t _stream
		, const TransientVertexBuffer* _tvb
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle = BGFX_INVALID_HANDLE
		);

	/// Set number of vertices for auto generated vertices use in conjunction
	/// with gl_VertexID.
	///
	/// @param[in] _numVertices Number of vertices.
	///
	/// @attention C99's equivalent binding is `bgfx_set_vertex_count`.
	///
	void setVertexCount(uint32_t _numVertices);

	/// Set instance data buffer for draw primitive.
	///
	/// @param[in] _idb Transient instance data buffer.
	///
	void setInstanceDataBuffer(const InstanceDataBuffer* _idb);

	/// Set instance data buffer for draw primitive.
	///
	/// @param[in] _idb Transient instance data buffer.
	/// @param[in] _start First instance data.
	/// @param[in] _num Number of data instances.
	///
	/// @attention C99's equivalent binding is `bgfx_set_instance_data_buffer`.
	///
	void setInstanceDataBuffer(
		  const InstanceDataBuffer* _idb
		, uint32_t _start
		, uint32_t _num
		);

	/// Set instance data buffer for draw primitive.
	///
	/// @param[in] _handle Vertex buffer.
	/// @param[in] _startVertex First instance data.
	/// @param[in] _num Number of data instances.
	///
	/// @attention C99's equivalent binding is `bgfx_set_instance_data_from_vertex_buffer`.
	///
	void setInstanceDataBuffer(
		  VertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _num
		);

	/// Set instance data buffer for draw primitive.
	///
	/// @param[in] _handle Dynamic vertex buffer.
	/// @param[in] _startVertex First instance data.
	/// @param[in] _num Number of data instances.
	///
	/// @attention C99's equivalent binding is `bgfx_set_instance_data_from_dynamic_vertex_buffer`.
	///
	void setInstanceDataBuffer(
		  DynamicVertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _num
		);

	/// Set number of instances for auto generated instances use in conjunction
	/// with gl_InstanceID.
	///
	/// @param[in] _numInstances Number of instances.
	///
	/// @attention C99's equivalent binding is `bgfx_set_instance_count`.
	///
	void setInstanceCount(uint32_t _numInstances);

	/// Set texture stage for draw primitive.
	///
	/// @param[in] _stage Texture unit.
	/// @param[in] _sampler Program sampler.
	/// @param[in] _handle Texture handle.
	/// @param[in] _flags Texture sampling mode. Default value UINT32_MAX uses
	///   texture sampling settings from the texture.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	///
	/// @attention C99's equivalent binding is `bgfx_set_texture`.
	///
	void setTexture(
		  uint8_t _stage
		, UniformHandle _sampler
		, TextureHandle _handle
		, uint32_t _flags = UINT32_MAX
		);

	/// Set texture stage for draw primitive, selecting a sub-range of the
	/// texture's array layers and mip levels.
	///
	/// @param[in] _stage Texture unit.
	/// @param[in] _sampler Program sampler.
	/// @param[in] _handle Texture handle.
	/// @param[in] _firstLayer First array layer.
	/// @param[in] _numLayers Number of array layers.
	/// @param[in] _firstMip First (most detailed) mip level.
	/// @param[in] _numMips Number of mip levels.
	/// @param[in] _flags Texture sampling mode. Default value UINT32_MAX uses
	///   texture sampling settings from the texture.
	///   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
	///   mode.
	///   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
	///   sampling.
	/// @param[in] _lodMin Lowest (most detailed) level of detail the sampler may use, in
	///   quarter-mip steps, relative to `_firstMip`.
	/// @param[in] _lodMax Highest (least detailed) level of detail the sampler may use, in
	///   quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it
	///   unclamped.
	///
	/// @attention C99's equivalent binding is `bgfx_set_texture_view`.
	///
	void setTexture(
		  uint8_t _stage
		, UniformHandle _sampler
		, TextureHandle _handle
		, uint16_t _firstLayer
		, uint16_t _numLayers
		, uint8_t _firstMip
		, uint8_t _numMips
		, uint32_t _flags = UINT32_MAX
		, uint8_t _lodMin = 0
		, uint8_t _lodMax = UINT8_MAX
		);

	/// Submit an empty primitive for rendering. Uniforms and draw state
	/// will be applied but no geometry will be submitted.
	///
	/// @param[in] _id View id.
	///
	/// @remarks
	///   These empty draw calls will sort before ordinary draw calls.
	///
	/// @attention C99's equivalent binding is `bgfx_touch`.
	///
	void touch(ViewId _id);

	/// Submit primitive for rendering.
	///
	/// @param[in] _id View id.
	/// @param[in] _program Program.
	/// @param[in] _depth Depth for sorting.
	/// @param[in] _flags Which states to discard for next draw. See `BGFX_DISCARD_*`.
	///
	/// @attention C99's equivalent binding is `bgfx_submit`.
	///
	void submit(
		  ViewId _id
		, ProgramHandle _program
		, uint32_t _depth = 0
		, uint8_t _flags = BGFX_DISCARD_ALL
		);

	/// Submit primitive with occlusion query for rendering.
	///
	/// @param[in] _id View id.
	/// @param[in] _program Program.
	/// @param[in] _occlusionQuery Occlusion query.
	/// @param[in] _depth Depth for sorting.
	/// @param[in] _flags Which states to discard for next draw. See `BGFX_DISCARD_*`.
	///
	/// @attention C99's equivalent binding is `bgfx_submit_occlusion_query`.
	///
	void submit(
		  ViewId _id
		, ProgramHandle _program
		, OcclusionQueryHandle _occlusionQuery
		, uint32_t _depth = 0
		, uint8_t _flags = BGFX_DISCARD_ALL
		);

	/// Submit primitive for rendering with index and instance data info from
	/// indirect buffer.
	///
	/// @param[in] _id View id.
	/// @param[in] _program Program.
	/// @param[in] _indirectHandle Indirect buffer.
	/// @param[in] _start First element in indirect buffer.
	/// @param[in] _num Number of draws.
	/// @param[in] _depth Depth for sorting.
	/// @param[in] _flags Which states to discard for next draw. See `BGFX_DISCARD_*`.
	///
	/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
	///
	/// @attention C99's equivalent binding is `bgfx_submit_indirect`.
	///
	void submit(
		  ViewId _id
		, ProgramHandle _program
		, IndirectBufferHandle _indirectHandle
		, uint32_t _start = 0
		, uint32_t _num = 1
		, uint32_t _depth = 0
		, uint8_t _flags = BGFX_DISCARD_ALL
		);

	/// Submit primitive for rendering with index and instance data info and
	/// draw count from indirect buffers.
	///
	/// @param[in] _id View id.
	/// @param[in] _program Program.
	/// @param[in] _indirectHandle Indirect buffer.
	/// @param[in] _start First element in indirect buffer.
	/// @param[in] _numHandle Buffer for number of draws. Must be
	///   created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.
	/// @param[in] _numIndex Element in number buffer.
	/// @param[in] _numMax Max number of draws.
	/// @param[in] _depth Depth for sorting.
	/// @param[in] _flags Which states to discard for next draw. See `BGFX_DISCARD_*`.
	///
	/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
	///
	/// @attention C99's equivalent binding is `bgfx_submit_indirect_count`.
	///
	void submit(
		  ViewId _id
		, ProgramHandle _program
		, IndirectBufferHandle _indirectHandle
		, uint32_t _start
		, IndexBufferHandle _numHandle
		, uint32_t _numIndex = 0
		, uint32_t _numMax = UINT32_MAX
		, uint32_t _depth = 0
		, uint8_t _flags = BGFX_DISCARD_ALL
		);

	/// Set compute index buffer.
	///
	/// @param[in] _stage Compute stage.
	/// @param[in] _handle Index buffer handle.
	/// @param[in] _access Buffer access. See `Access::Enum`.
	/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
	///   Must be a multiple of 256 bytes.
	/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
	///
	/// @attention C99's equivalent binding is `bgfx_set_compute_index_buffer`.
	///
	void setBuffer(
		  uint8_t _stage
		, IndexBufferHandle _handle
		, Access::Enum _access
		, uint32_t _offset = 0
		, uint32_t _size = UINT32_MAX
		);

	/// Set compute vertex buffer.
	///
	/// @param[in] _stage Compute stage.
	/// @param[in] _handle Vertex buffer handle.
	/// @param[in] _access Buffer access. See `Access::Enum`.
	/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
	///   Must be a multiple of 256 bytes.
	/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
	///
	/// @attention C99's equivalent binding is `bgfx_set_compute_vertex_buffer`.
	///
	void setBuffer(
		  uint8_t _stage
		, VertexBufferHandle _handle
		, Access::Enum _access
		, uint32_t _offset = 0
		, uint32_t _size = UINT32_MAX
		);

	/// Set compute dynamic index buffer.
	///
	/// @param[in] _stage Compute stage.
	/// @param[in] _handle Dynamic index buffer handle.
	/// @param[in] _access Buffer access. See `Access::Enum`.
	/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
	///   Must be a multiple of 256 bytes.
	/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
	///
	/// @attention C99's equivalent binding is `bgfx_set_compute_dynamic_index_buffer`.
	///
	void setBuffer(
		  uint8_t _stage
		, DynamicIndexBufferHandle _handle
		, Access::Enum _access
		, uint32_t _offset = 0
		, uint32_t _size = UINT32_MAX
		);

	/// Set compute dynamic vertex buffer.
	///
	/// @param[in] _stage Compute stage.
	/// @param[in] _handle Dynamic vertex buffer handle.
	/// @param[in] _access Buffer access. See `Access::Enum`.
	/// @param[in] _offset Byte offset the shader's view of the buffer starts at.
	///   Must be a multiple of 256 bytes.
	/// @param[in] _size Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
	///
	/// @attention C99's equivalent binding is `bgfx_set_compute_dynamic_vertex_buffer`.
	///
	void setBuffer(
		  uint8_t _stage
		, DynamicVertexBufferHandle _handle
		, Access::Enum _access
		, uint32_t _offset = 0
		, uint32_t _size = UINT32_MAX
		);

	/// Set compute indirect buffer.
	///
	/// @param[in] _stage Compute stage.
	/// @param[in] _handle Indirect buffer handle.
	/// @param[in] _access Buffer access. See `Access::Enum`.
	///
	/// @attention C99's equivalent binding is `bgfx_set_compute_indirect_buffer`.
	///
	void setBuffer(
		  uint8_t _stage
		, IndirectBufferHandle _handle
		, Access::Enum _access
		);

	/// Set compute image from texture.
	///
	/// @param[in] _stage Compute stage.
	/// @param[in] _handle Texture handle.
	/// @param[in] _mip Mip level.
	/// @param[in] _access Image access. See `Access::Enum`.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	///
	/// @attention C99's equivalent binding is `bgfx_set_image`.
	///
	void setImage(
		  uint8_t _stage
		, TextureHandle _handle
		, uint8_t _mip
		, Access::Enum _access
		, TextureFormat::Enum _format = TextureFormat::Count
		);

	/// Set compute image stage for draw primitive, selecting a sub-range of the
	/// texture's array layers and mip levels.
	///
	/// @param[in] _stage Compute stage.
	/// @param[in] _handle Texture handle.
	/// @param[in] _firstLayer First array layer.
	/// @param[in] _numLayers Number of array layers.
	/// @param[in] _mip Mip level.
	/// @param[in] _access Image access. See `Access::Enum`.
	/// @param[in] _format Texture format. See: `TextureFormat::Enum`.
	///
	/// @attention C99's equivalent binding is `bgfx_set_image_view`.
	///
	void setImage(
		  uint8_t _stage
		, TextureHandle _handle
		, uint16_t _firstLayer
		, uint16_t _numLayers
		, uint8_t _mip
		, Access::Enum _access
		, TextureFormat::Enum _format = TextureFormat::Count
		);

	/// Dispatch compute.
	///
	/// @param[in] _id View id.
	/// @param[in] _program Compute program.
	/// @param[in] _numX Number of groups X.
	/// @param[in] _numY Number of groups Y.
	/// @param[in] _numZ Number of groups Z.
	/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
	///
	/// @attention C99's equivalent binding is `bgfx_dispatch`.
	///
	void dispatch(
		  ViewId _id
		, ProgramHandle _program
		, uint32_t _numX = 1
		, uint32_t _numY = 1
		, uint32_t _numZ = 1
		, uint8_t _flags = BGFX_DISCARD_ALL
		);

	/// Dispatch compute indirect.
	///
	/// @param[in] _id View id.
	/// @param[in] _program Compute program.
	/// @param[in] _indirectHandle Indirect buffer.
	/// @param[in] _start First element in indirect buffer.
	/// @param[in] _num Number of dispatches.
	/// @param[in] _flags Discard or preserve states. See `BGFX_DISCARD_*`.
	///
	/// @attention C99's equivalent binding is `bgfx_dispatch_indirect`.
	///
	void dispatch(
		  ViewId _id
		, ProgramHandle _program
		, IndirectBufferHandle _indirectHandle
		, uint32_t _start = 0
		, uint32_t _num = 1
		, uint8_t _flags = BGFX_DISCARD_ALL
		);

	/// Discard previously set state for draw or compute call.
	///
	/// @param[in] _flags Draw/compute states to discard.
	///
	/// @attention C99's equivalent binding is `bgfx_discard`.
	///
	void discard(uint8_t _flags = BGFX_DISCARD_ALL);

	/// Blit texture region between two textures.
	///
	/// @param[in] _id View id.
	/// @param[in] _dst Destination texture region.
	/// @param[in] _src Source texture region.
	///
	/// @remarks
	///   The copy covers the region the two sides have in common: each side gives
	///   the origin it starts at, and the size is the smaller of the two extents.
	///   A zero `width`, `height` or `depth` extends to the rest of that mip.
	///
	///   Blit is performed on GPU, and it is ordered within the view. In views, all
	///   draw commands are executed after blit and compute commands.
	///
	/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
	///
	/// @attention A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
	///   be blitted whole: both sides start at the origin of mips of the same size, and
	///   the copy covers the whole mip.
	///
	/// @attention C99's equivalent binding is `bgfx_blit`.
	///
	void blit(
		  ViewId _id
		, const TextureRegion& _dst
		, const TextureRegion& _src
		);

	/// Blit buffer region between two buffers.
	///
	/// @param[in] _id View id.
	/// @param[in] _dst Destination buffer region.
	/// @param[in] _src Source buffer region.
	///
	/// @remarks
	///   The source region gives the number of bytes copied, and the destination
	///   region gives only the offset they land at. A zero `size` copies the rest of
	///   the source buffer. `rowPitch` and `slicePitch` are unused.
	///
	///   Buffer blit is performed on GPU, and it is ordered within the view, same as
	///   texture blit. In views, all draw commands are executed after blit and compute
	///   commands.
	///
	/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
	///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
	///
	/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
	///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
	///
	/// @attention Source and destination buffer must be different.
	///
	/// @attention C99's equivalent binding is `bgfx_blit_buffer`.
	///
	void blit(
		  ViewId _id
		, const BufferRegion& _dst
		, const BufferRegion& _src
		);

	/// Blit texture region into buffer.
	///
	/// @param[in] _id View id.
	/// @param[in] _dst Destination buffer region.
	/// @param[in] _src Source texture region.
	///
	/// @remarks
	///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
	///   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
	///   them tightly. `BufferRegion::init` fills in the layout the backend copies
	///   fastest, and bgfx repacks internally for any other layout.
	///
	///   Blit is performed on GPU, and it is ordered within the view, same as texture
	///   blit. In views, all draw commands are executed after blit and compute commands.
	///
	/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
	///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
	///
	/// @attention C99's equivalent binding is `bgfx_blit_to_buffer`.
	///
	void blit(
		  ViewId _id
		, const BufferRegion& _dst
		, const TextureRegion& _src
		);

	/// Blit buffer contents into texture region.
	///
	/// @param[in] _id View id.
	/// @param[in] _dst Destination texture region.
	/// @param[in] _src Source buffer region.
	///
	/// @remarks
	///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
	///   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
	///   them tightly packed. `BufferRegion::init` fills in the layout the backend
	///   copies fastest, and bgfx repacks internally for any other layout.
	///
	///   Blit is performed on GPU, and it is ordered within the view, same as texture
	///   blit. In views, all draw commands are executed after blit and compute commands.
	///
	/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
	///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
	///
	/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
	///
	/// @attention C99's equivalent binding is `bgfx_blit_from_buffer`.
	///
	void blit(
		  ViewId _id
		, const TextureRegion& _dst
		, const BufferRegion& _src
		);

} // namespace bgfx

#endif // BGFX_H_HEADER_GUARD
