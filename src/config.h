/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_CONFIG_H_HEADER_GUARD
#define BGFX_CONFIG_H_HEADER_GUARD

#include <bx/bx.h> // bx::isPowerOf2

// # Configuration options for bgfx.
//
// Any of `BGFX_CONFIG_*` options that's inside `#ifndef` block can be configured externally
// via compiler options.
//
// When selecting rendering backends select all backends you want to include in the build.

#ifndef BX_CONFIG_DEBUG
#	error "BX_CONFIG_DEBUG must be defined in build script!"
#endif // BX_CONFIG_DEBUG

#if !defined(BGFX_CONFIG_RENDERER_AGC)        \
 && !defined(BGFX_CONFIG_RENDERER_DIRECT3D11) \
 && !defined(BGFX_CONFIG_RENDERER_DIRECT3D12) \
 && !defined(BGFX_CONFIG_RENDERER_GNM)        \
 && !defined(BGFX_CONFIG_RENDERER_METAL)      \
 && !defined(BGFX_CONFIG_RENDERER_NVN)        \
 && !defined(BGFX_CONFIG_RENDERER_OPENGL)     \
 && !defined(BGFX_CONFIG_RENDERER_OPENGLES)   \
 && !defined(BGFX_CONFIG_RENDERER_VULKAN)     \
 && !defined(BGFX_CONFIG_RENDERER_WEBGPU)

#	ifndef BGFX_CONFIG_RENDERER_AGC
#		define BGFX_CONFIG_RENDERER_AGC (0 \
					|| BX_PLATFORM_PS5     \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_AGC

#	ifndef BGFX_CONFIG_RENDERER_DIRECT3D11
#		define BGFX_CONFIG_RENDERER_DIRECT3D11 (0 \
					|| BX_PLATFORM_LINUX          \
					|| BX_PLATFORM_WINDOWS        \
					|| BX_PLATFORM_WINRT          \
					|| BX_PLATFORM_XBOXONE        \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_DIRECT3D11

#	ifndef BGFX_CONFIG_RENDERER_DIRECT3D12
#		define BGFX_CONFIG_RENDERER_DIRECT3D12 (0 \
					|| BX_PLATFORM_LINUX          \
					|| BX_PLATFORM_WINDOWS        \
					|| BX_PLATFORM_WINRT          \
					|| BX_PLATFORM_XBOXONE        \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_DIRECT3D12

#	ifndef BGFX_CONFIG_RENDERER_GNM
#		define BGFX_CONFIG_RENDERER_GNM (0 \
					|| BX_PLATFORM_PS4     \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_GNM

#	ifndef BGFX_CONFIG_RENDERER_METAL
#		define BGFX_CONFIG_RENDERER_METAL (0 \
					|| BX_PLATFORM_IOS       \
					|| BX_PLATFORM_OSX       \
					|| BX_PLATFORM_VISIONOS \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_METAL

#	ifndef BGFX_CONFIG_RENDERER_NVN
#		define BGFX_CONFIG_RENDERER_NVN (0 \
					|| BX_PLATFORM_NX      \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_NVN

#	ifndef BGFX_CONFIG_RENDERER_OPENGL_MIN_VERSION
#		define BGFX_CONFIG_RENDERER_OPENGL_MIN_VERSION 43
#	endif // BGFX_CONFIG_RENDERER_OPENGL_MIN_VERSION

#	ifndef BGFX_CONFIG_RENDERER_OPENGL
#		define BGFX_CONFIG_RENDERER_OPENGL (0 \
					|| BX_PLATFORM_LINUX      \
					|| BX_PLATFORM_WINDOWS    \
					? BGFX_CONFIG_RENDERER_OPENGL_MIN_VERSION : 0)
#	endif // BGFX_CONFIG_RENDERER_OPENGL

#	ifndef BGFX_CONFIG_RENDERER_OPENGLES_MIN_VERSION
#		if BX_PLATFORM_EMSCRIPTEN \
		|| BX_PLATFORM_ANDROID    \
		|| BX_PLATFORM_BSD        \
		|| BX_PLATFORM_LINUX      \
		|| BX_PLATFORM_WINDOWS
#			define BGFX_CONFIG_RENDERER_OPENGLES_MIN_VERSION 30
#		else
#			define BGFX_CONFIG_RENDERER_OPENGLES_MIN_VERSION 1
#		endif //
#	endif // BGFX_CONFIG_RENDERER_OPENGLES_MIN_VERSION

#	ifndef BGFX_CONFIG_RENDERER_OPENGLES
#		define BGFX_CONFIG_RENDERER_OPENGLES (0 \
					|| BX_PLATFORM_ANDROID      \
					|| BX_PLATFORM_EMSCRIPTEN   \
					|| BX_PLATFORM_NX           \
					|| BX_PLATFORM_RPI          \
					? BGFX_CONFIG_RENDERER_OPENGLES_MIN_VERSION : 0)
#	endif // BGFX_CONFIG_RENDERER_OPENGLES

#	ifndef BGFX_CONFIG_RENDERER_VULKAN
#		define BGFX_CONFIG_RENDERER_VULKAN (0 \
					|| BX_PLATFORM_ANDROID    \
					|| BX_PLATFORM_LINUX      \
					|| BX_PLATFORM_NX         \
					|| BX_PLATFORM_OSX        \
					|| BX_PLATFORM_WINDOWS    \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_VULKAN

#	ifndef BGFX_CONFIG_RENDERER_WEBGPU
#		define BGFX_CONFIG_RENDERER_WEBGPU (0     \
					/*|| BX_PLATFORM_EMSCRIPTEN*/ \
					|| BX_PLATFORM_LINUX          \
					|| BX_PLATFORM_OSX            \
					|| BX_PLATFORM_WINDOWS        \
					? 1 : 0)
#	endif // BGFX_CONFIG_RENDERER_WEBGPU

#else
#	ifndef BGFX_CONFIG_RENDERER_AGC
#		define BGFX_CONFIG_RENDERER_AGC 0
#	endif // BGFX_CONFIG_RENDERER_AGC

#	ifndef BGFX_CONFIG_RENDERER_DIRECT3D11
#		define BGFX_CONFIG_RENDERER_DIRECT3D11 0
#	endif // BGFX_CONFIG_RENDERER_DIRECT3D11

#	ifndef BGFX_CONFIG_RENDERER_DIRECT3D12
#		define BGFX_CONFIG_RENDERER_DIRECT3D12 0
#	endif // BGFX_CONFIG_RENDERER_DIRECT3D12

#	ifndef BGFX_CONFIG_RENDERER_GNM
#		define BGFX_CONFIG_RENDERER_GNM 0
#	endif // BGFX_CONFIG_RENDERER_GNM

#	ifndef BGFX_CONFIG_RENDERER_METAL
#		define BGFX_CONFIG_RENDERER_METAL 0
#	endif // BGFX_CONFIG_RENDERER_METAL

#	ifndef BGFX_CONFIG_RENDERER_NVN
#		define BGFX_CONFIG_RENDERER_NVN 0
#	endif // BGFX_CONFIG_RENDERER_NVN

#	ifndef BGFX_CONFIG_RENDERER_OPENGL
#		define BGFX_CONFIG_RENDERER_OPENGL 0
#	endif // BGFX_CONFIG_RENDERER_OPENGL

#	ifndef BGFX_CONFIG_RENDERER_OPENGLES
#		define BGFX_CONFIG_RENDERER_OPENGLES 0
#	endif // BGFX_CONFIG_RENDERER_OPENGLES

#	ifndef BGFX_CONFIG_RENDERER_VULKAN
#		define BGFX_CONFIG_RENDERER_VULKAN 0
#	endif // BGFX_CONFIG_RENDERER_VULKAN

#	ifndef BGFX_CONFIG_RENDERER_WEBGPU
#		define BGFX_CONFIG_RENDERER_WEBGPU 0
#	endif // BGFX_CONFIG_RENDERER_WEBGPU
#endif // !defined...

#if BGFX_CONFIG_RENDERER_OPENGL && BGFX_CONFIG_RENDERER_OPENGL < 43
#	undef BGFX_CONFIG_RENDERER_OPENGL
#	define BGFX_CONFIG_RENDERER_OPENGL 43
#endif // BGFX_CONFIG_RENDERER_OPENGL && BGFX_CONFIG_RENDERER_OPENGL < 43

#if BGFX_CONFIG_RENDERER_OPENGLES && BGFX_CONFIG_RENDERER_OPENGLES < 30
#	undef BGFX_CONFIG_RENDERER_OPENGLES
#	define BGFX_CONFIG_RENDERER_OPENGLES 30
#endif // BGFX_CONFIG_RENDERER_OPENGLES && BGFX_CONFIG_RENDERER_OPENGLES < 30

#if BGFX_CONFIG_RENDERER_OPENGL && BGFX_CONFIG_RENDERER_OPENGLES
#	error "Can't define both BGFX_CONFIG_RENDERER_OPENGL and BGFX_CONFIG_RENDERER_OPENGLES"
#endif // BGFX_CONFIG_RENDERER_OPENGL && BGFX_CONFIG_RENDERER_OPENGLES

// Hide OpenGL's NDC conventions from shaders and applications.
#ifndef BGFX_CONFIG_GL_NORMALIZE_NDC_CONVENTIONS
#	define BGFX_CONFIG_GL_NORMALIZE_NDC_CONVENTIONS 0
#endif // BGFX_CONFIG_GL_NORMALIZE_NDC_CONVENTIONS

// Create OpenGL ES contexts on Windows with WGL_EXT_create_context_es_profile
// instead of EGL. Desktop drivers expose OpenGL ES this way, which runs the ES
// paths on the vendor driver rather than on an ANGLE translation layer.
#ifndef BGFX_CONFIG_GL_USE_WGL
#	define BGFX_CONFIG_GL_USE_WGL 0
#endif // BGFX_CONFIG_GL_USE_WGL

/// Enable hardware video decoder.
#ifndef BGFX_CONFIG_VIDEO
#	define BGFX_CONFIG_VIDEO 1
#endif // BGFX_CONFIG_VIDEO

#define BGFX_CONFIG_VIDEO_DIRECT3D11 (true \
	&& BGFX_CONFIG_VIDEO                   \
	&& BGFX_CONFIG_RENDERER_DIRECT3D11     \
	&& !BX_PLATFORM_LINUX                  \
	)

#define BGFX_CONFIG_VIDEO_DIRECT3D12 (true \
	&& BGFX_CONFIG_VIDEO                   \
	&& BGFX_CONFIG_RENDERER_DIRECT3D12     \
	&& !BX_PLATFORM_LINUX                  \
	)

#define BGFX_CONFIG_VIDEO_METAL (true \
	&& BGFX_CONFIG_VIDEO              \
	&& BGFX_CONFIG_RENDERER_METAL     \
	)

#define BGFX_CONFIG_VIDEO_VULKAN (true \
	&& BGFX_CONFIG_VIDEO               \
	&& BGFX_CONFIG_RENDERER_VULKAN     \
	&& !BX_PLATFORM_ANDROID            \
	)

#define BGFX_CONFIG_VIDEO_MEDIACODEC (true \
	&& BGFX_CONFIG_VIDEO                   \
	&& BGFX_CONFIG_RENDERER_VULKAN         \
	&& BX_PLATFORM_ANDROID                 \
	)

/// Enable use of renderer-specific API extensions (e.g. OpenGL extensions,
/// Vulkan extensions). Default is 1 (enabled).
#ifndef BGFX_CONFIG_RENDERER_USE_EXTENSIONS
#	define BGFX_CONFIG_RENDERER_USE_EXTENSIONS 1
#endif // BGFX_CONFIG_RENDERER_USE_EXTENSIONS

/// Enable use of staging buffers in the Direct3D 11 renderer for texture and
/// buffer updates. Default is 0 (disabled). When enabled, updates go through
/// a staging buffer instead of using Map/Unmap directly.
#ifndef BGFX_CONFIG_RENDERER_DIRECT3D11_USE_STAGING_BUFFER
#	define BGFX_CONFIG_RENDERER_DIRECT3D11_USE_STAGING_BUFFER 0
#endif // BGFX_CONFIG_RENDERER_DIRECT3D11_USE_STAGING_BUFFER

/// Number of descriptor sets per descriptor-pool chunk. The per-frame
/// descriptor pool is a chain of chunks of this size, grown on demand and reset/
/// reused each frame.
#ifndef BGFX_CONFIG_RENDERER_VULKAN_DESCRIPTOR_SETS_PER_POOL
#	define BGFX_CONFIG_RENDERER_VULKAN_DESCRIPTOR_SETS_PER_POOL 1024
#endif // BGFX_CONFIG_RENDERER_VULKAN_DESCRIPTOR_SETS_PER_POOL

/// Enable Vulkan robustBufferAccess. Without it, an out of bounds buffer access
/// from a shader is undefined behavior, and in practice faults the device. But it's generally
/// slower than not having it set.
#ifndef BGFX_CONFIG_RENDERER_VULKAN_ROBUST_BUFFER_ACCESS
#	define BGFX_CONFIG_RENDERER_VULKAN_ROBUST_BUFFER_ACCESS 0
#endif // BGFX_CONFIG_RENDERER_VULKAN_ROBUST_BUFFER_ACCESS

/// Enable debug text.
#ifndef BGFX_CONFIG_DEBUG_TEXT
#	define BGFX_CONFIG_DEBUG_TEXT 1
#endif // BGFX_CONFIG_DEBUG_TEXT

/// Debug text maximum scale factor.
#ifndef BGFX_CONFIG_DEBUG_TEXT_MAX_SCALE
#	define BGFX_CONFIG_DEBUG_TEXT_MAX_SCALE 4
#endif // BGFX_CONFIG_DEBUG_TEXT_MAX_SCALE

/// Enable NVIDIA PerfHUD integration.
#ifndef BGFX_CONFIG_DEBUG_PERFHUD
#	define BGFX_CONFIG_DEBUG_PERFHUD 0
#endif // BGFX_CONFIG_DEBUG_NVPERFHUD

/// Enable annotation for graphics debuggers.
#ifndef BGFX_CONFIG_DEBUG_ANNOTATION
#	define BGFX_CONFIG_DEBUG_ANNOTATION BGFX_CONFIG_DEBUG
#endif // BGFX_CONFIG_DEBUG_ANNOTATION

/// Enable DX11 object names.
#ifndef BGFX_CONFIG_DEBUG_OBJECT_NAME
#	define BGFX_CONFIG_DEBUG_OBJECT_NAME BGFX_CONFIG_DEBUG_ANNOTATION
#endif // BGFX_CONFIG_DEBUG_OBJECT_NAME

/// Enable uniform debug checks.
#ifndef BGFX_CONFIG_DEBUG_UNIFORM
#	define BGFX_CONFIG_DEBUG_UNIFORM BGFX_CONFIG_DEBUG
#endif // BGFX_CONFIG_DEBUG_UNIFORM

/// Enable occlusion debug checks.
#ifndef BGFX_CONFIG_DEBUG_OCCLUSION
#	define BGFX_CONFIG_DEBUG_OCCLUSION BGFX_CONFIG_DEBUG
#endif // BGFX_CONFIG_DEBUG_OCCLUSION

/// Enable/disable multithreaded rendering. When enabled, bgfx can use a
/// separate render thread for GPU submission. Default is 1 on all platforms
/// that support threading (0 on Emscripten).
#ifndef BGFX_CONFIG_MULTITHREADED
#	define BGFX_CONFIG_MULTITHREADED ( (0 == BX_PLATFORM_EMSCRIPTEN) ? 1 : 0)
#endif // BGFX_CONFIG_MULTITHREADED

/// Maximum number of draw/compute calls per frame. Default is 65535 (64K - 1).
#ifndef BGFX_CONFIG_MAX_DRAW_CALLS
#	define BGFX_CONFIG_MAX_DRAW_CALLS ( (64<<10)-1)
#endif // BGFX_CONFIG_MAX_DRAW_CALLS

/// Enable dynamic per frame storage. When enabled, storage for render items,
/// binds, blit items, scissor rectangles, and transform matrices are allocated
/// in blocks, on first touch, and grows during the frame instead of dropping
/// submissions. Only what is actually used is allocated, so
/// `Init::Limits::numDrawCalls` becomes the amount that is reserved up front
/// rather than a hard limit.
///
/// When disabled, all of the above is allocated once, up front, at exactly the
/// requested size, and submissions past it are dropped. Nothing is allocated in
/// blocks, nothing is resized after init, and indexing has no indirection.
/// Default is 1.
#ifndef BGFX_CONFIG_DYNAMIC_FRAME_STORAGE
#	define BGFX_CONFIG_DYNAMIC_FRAME_STORAGE 1
#endif // BGFX_CONFIG_DYNAMIC_FRAME_STORAGE

/// Granularity dynamic per frame storage grows by, in items. Reserving a
/// multiple of it up front keeps growing off the common path. Must be power of
/// two, at least 64. Default is 1024.
#ifndef BGFX_CONFIG_DRAW_CALL_BLOCK
#	define BGFX_CONFIG_DRAW_CALL_BLOCK 1024
#endif // BGFX_CONFIG_DRAW_CALL_BLOCK
static_assert(bx::isPowerOf2(BGFX_CONFIG_DRAW_CALL_BLOCK) && 64 <= BGFX_CONFIG_DRAW_CALL_BLOCK, "BGFX_CONFIG_DRAW_CALL_BLOCK must be power of two, at least 64.");

/// Granularity per frame blit item storage grows by. Must be power of two, at
/// least 64. Default is 64.
#ifndef BGFX_CONFIG_BLIT_BLOCK
#	define BGFX_CONFIG_BLIT_BLOCK 64
#endif // BGFX_CONFIG_BLIT_BLOCK
static_assert(bx::isPowerOf2(BGFX_CONFIG_BLIT_BLOCK) && 64 <= BGFX_CONFIG_BLIT_BLOCK, "BGFX_CONFIG_BLIT_BLOCK must be power of two, at least 64.");

/// Granularity per frame depth control cache grows by. Must be power of two,
/// at least 64. Default is 64.
#ifndef BGFX_CONFIG_DEPTH_CONTROL_BLOCK
#	define BGFX_CONFIG_DEPTH_CONTROL_BLOCK 64
#endif // BGFX_CONFIG_DEPTH_CONTROL_BLOCK
static_assert(bx::isPowerOf2(BGFX_CONFIG_DEPTH_CONTROL_BLOCK) && 64 <= BGFX_CONFIG_DEPTH_CONTROL_BLOCK, "BGFX_CONFIG_DEPTH_CONTROL_BLOCK must be power of two, at least 64.");

/// Granularity per frame transform matrix cache grows by. Must be power of
/// two, at least 64. Default is 64.
#ifndef BGFX_CONFIG_MATRIX_BLOCK
#	define BGFX_CONFIG_MATRIX_BLOCK 64
#endif // BGFX_CONFIG_MATRIX_BLOCK
static_assert(bx::isPowerOf2(BGFX_CONFIG_MATRIX_BLOCK) && 64 <= BGFX_CONFIG_MATRIX_BLOCK, "BGFX_CONFIG_MATRIX_BLOCK must be power of two, at least 64.");

/// Granularity per frame scissor rectangle cache grows by. Must be power of
/// two, at least 64. Default is 64.
#ifndef BGFX_CONFIG_RECT_BLOCK
#	define BGFX_CONFIG_RECT_BLOCK 64
#endif // BGFX_CONFIG_RECT_BLOCK
static_assert(bx::isPowerOf2(BGFX_CONFIG_RECT_BLOCK) && 64 <= BGFX_CONFIG_RECT_BLOCK, "BGFX_CONFIG_RECT_BLOCK must be power of two, at least 64.");

/// Granularity view storage grows by, in views. Must be power of two, at least
/// 64. Default is 64.
#ifndef BGFX_CONFIG_VIEW_BLOCK
#	define BGFX_CONFIG_VIEW_BLOCK 64
#endif // BGFX_CONFIG_VIEW_BLOCK
static_assert(bx::isPowerOf2(BGFX_CONFIG_VIEW_BLOCK) && 64 <= BGFX_CONFIG_VIEW_BLOCK, "BGFX_CONFIG_VIEW_BLOCK must be power of two, at least 64.");

/// Maximum number of blit items per frame.
///
/// With BGFX_CONFIG_DYNAMIC_FRAME_STORAGE enabled nothing is reserved for blit
/// items and blocks are allocated as they're used, so this is only a ceiling
/// and costs a block pointer table. It's set to what the blit sort key can
/// address. When disabled, all of it is allocated up front, so the default
/// stays at 1024.
#ifndef BGFX_CONFIG_MAX_BLIT_ITEMS
#	if BGFX_CONFIG_DYNAMIC_FRAME_STORAGE
#		define BGFX_CONFIG_MAX_BLIT_ITEMS (64<<10)
#	else
#		define BGFX_CONFIG_MAX_BLIT_ITEMS (1<<10)
#	endif // BGFX_CONFIG_DYNAMIC_FRAME_STORAGE
#endif // BGFX_CONFIG_MAX_BLIT_ITEMS

/// Maximum number of cached transform matrices. Default is BGFX_CONFIG_MAX_DRAW_CALLS + 1.
/// Each draw call may reference a transform matrix; this cache stores them for the frame.
///
/// A matrix cache index is handed out as a pointer that the caller writes
/// through, so unlike the rest of the per frame storage this can't be sliced
/// into blocks and has to stay one contiguous run. It is still only a ceiling
/// with BGFX_CONFIG_DYNAMIC_FRAME_STORAGE enabled, but growing into it costs a
/// reallocation and one frame of dropped transforms. When disabled, the whole
/// thing is allocated up front and never resizes.
#ifndef BGFX_CONFIG_MAX_MATRIX_CACHE
#	define BGFX_CONFIG_MAX_MATRIX_CACHE (BGFX_CONFIG_MAX_DRAW_CALLS+1)
#endif // BGFX_CONFIG_MAX_MATRIX_CACHE

/// Maximum number of cached scissor rectangles per frame.
///
/// With BGFX_CONFIG_DYNAMIC_FRAME_STORAGE enabled nothing is reserved for
/// scissor rectangles and blocks are allocated as they're used, so this is only
/// a ceiling. It's set to what a draw call can address, one short of UINT16_MAX
/// because that's reserved to mean no scissor. When disabled, all of it is
/// allocated up front, so the default stays at 4096.
#ifndef BGFX_CONFIG_MAX_RECT_CACHE
#	if BGFX_CONFIG_DYNAMIC_FRAME_STORAGE
#		define BGFX_CONFIG_MAX_RECT_CACHE ( (64<<10)-1)
#	else
#		define BGFX_CONFIG_MAX_RECT_CACHE (4<<10)
#	endif // BGFX_CONFIG_DYNAMIC_FRAME_STORAGE
#endif //  BGFX_CONFIG_MAX_RECT_CACHE

#ifndef BGFX_CONFIG_MAX_DEPTH_BIAS_CACHE
#	define BGFX_CONFIG_MAX_DEPTH_BIAS_CACHE (4<<10)
#endif //  BGFX_CONFIG_MAX_DEPTH_BIAS_CACHE

/// Number of bits used for depth in the sort key. Default is 32.
/// Reducing this allows more bits for other sort key fields.
#ifndef BGFX_CONFIG_SORT_KEY_NUM_BITS_DEPTH
#	define BGFX_CONFIG_SORT_KEY_NUM_BITS_DEPTH 32
#endif // BGFX_CONFIG_SORT_KEY_NUM_BITS_DEPTH

/// Number of bits used for sequence number in the sort key. Default is 20.
/// Determines maximum BGFX_CONFIG_MAX_DRAW_CALLS (2^20 = ~1M).
#ifndef BGFX_CONFIG_SORT_KEY_NUM_BITS_SEQ
#	define BGFX_CONFIG_SORT_KEY_NUM_BITS_SEQ 20
#endif // BGFX_CONFIG_SORT_KEY_NUM_BITS_SEQ

/// Number of bits used for program index in the sort key. Default is 9.
/// Determines BGFX_CONFIG_MAX_PROGRAMS (2^9 = 512).
#ifndef BGFX_CONFIG_SORT_KEY_NUM_BITS_PROGRAM
#	define BGFX_CONFIG_SORT_KEY_NUM_BITS_PROGRAM 9
#endif // BGFX_CONFIG_SORT_KEY_NUM_BITS_PROGRAM

// Cannot be configured via compiler options.
#define BGFX_CONFIG_MAX_PROGRAMS (1<<BGFX_CONFIG_SORT_KEY_NUM_BITS_PROGRAM)
static_assert(bx::isPowerOf2(BGFX_CONFIG_MAX_PROGRAMS), "BGFX_CONFIG_MAX_PROGRAMS must be power of 2.");

/// Maximum number of views. Views are referenced by ViewId (uint16_t). Storage
/// for views is allocated as they are used, so this is only the id range.
// Cannot be configured via compiler options.
#define BGFX_CONFIG_MAX_VIEWS 4096

/// Minimum number of views storage is kept for. Default is 256. Views past it
/// get storage when first set or used, up to BGFX_CONFIG_MAX_VIEWS, and give
/// it back once they are reset and unused. Must be at least BGFX_CONFIG_VIEW_BLOCK.
#ifndef BGFX_CONFIG_MIN_VIEWS
#	define BGFX_CONFIG_MIN_VIEWS 256
#endif // BGFX_CONFIG_MIN_VIEWS
static_assert(BGFX_CONFIG_VIEW_BLOCK <= BGFX_CONFIG_MIN_VIEWS && BGFX_CONFIG_MIN_VIEWS <= BGFX_CONFIG_MAX_VIEWS, "BGFX_CONFIG_MIN_VIEWS must be between BGFX_CONFIG_VIEW_BLOCK and BGFX_CONFIG_MAX_VIEWS.");

#define BGFX_CONFIG_MAX_VIEW_NAME_RESERVED 7

/// Maximum length of a view name string. Default is 256.
#ifndef BGFX_CONFIG_MAX_VIEW_NAME
#	define BGFX_CONFIG_MAX_VIEW_NAME 256
#endif // BGFX_CONFIG_MAX_VIEW_NAME

/// Maximum number of vertex layout declarations. Default is 64.
#ifndef BGFX_CONFIG_MAX_VERTEX_LAYOUTS
#	define BGFX_CONFIG_MAX_VERTEX_LAYOUTS 64
#endif // BGFX_CONFIG_MAX_VERTEX_LAYOUTS

/// Maximum number of static index buffer handles. Default is 4096.
#ifndef BGFX_CONFIG_MAX_INDEX_BUFFERS
#	define BGFX_CONFIG_MAX_INDEX_BUFFERS (4<<10)
#endif // BGFX_CONFIG_MAX_INDEX_BUFFERS

/// Maximum number of static vertex buffer handles. Default is 4096.
#ifndef BGFX_CONFIG_MAX_VERTEX_BUFFERS
#	define BGFX_CONFIG_MAX_VERTEX_BUFFERS (4<<10)
#endif // BGFX_CONFIG_MAX_VERTEX_BUFFERS

/// Maximum number of vertex streams per draw call. Default is 4.
#ifndef BGFX_CONFIG_MAX_VERTEX_STREAMS
#	define BGFX_CONFIG_MAX_VERTEX_STREAMS 4
#endif // BGFX_CONFIG_MAX_VERTEX_STREAMS
static_assert(BGFX_CONFIG_MAX_VERTEX_STREAMS < 32, "Must be less than 32!");

/// Maximum number of dynamic index buffer handles. Default is 4096.
#ifndef BGFX_CONFIG_MAX_DYNAMIC_INDEX_BUFFERS
#	define BGFX_CONFIG_MAX_DYNAMIC_INDEX_BUFFERS (4<<10)
#endif // BGFX_CONFIG_MAX_DYNAMIC_INDEX_BUFFERS

/// Maximum number of dynamic vertex buffer handles. Default is 4096.
#ifndef BGFX_CONFIG_MAX_DYNAMIC_VERTEX_BUFFERS
#	define BGFX_CONFIG_MAX_DYNAMIC_VERTEX_BUFFERS (4<<10)
#endif // BGFX_CONFIG_MAX_DYNAMIC_VERTEX_BUFFERS

/// Initial size in bytes of the dynamic index buffer backing store. Default is 1 MB.
/// The backing store grows as needed via sub-allocation.
#ifndef BGFX_CONFIG_DYNAMIC_INDEX_BUFFER_SIZE
#	define BGFX_CONFIG_DYNAMIC_INDEX_BUFFER_SIZE (1<<20)
#endif // BGFX_CONFIG_DYNAMIC_INDEX_BUFFER_SIZE

/// Initial size in bytes of the dynamic vertex buffer backing store. Default is 3 MB.
/// The backing store grows as needed via sub-allocation.
#ifndef BGFX_CONFIG_DYNAMIC_VERTEX_BUFFER_SIZE
#	define BGFX_CONFIG_DYNAMIC_VERTEX_BUFFER_SIZE (3<<20)
#endif // BGFX_CONFIG_DYNAMIC_VERTEX_BUFFER_SIZE

/// Maximum number of shader handles (vertex + fragment + compute). Default is 512.
#ifndef BGFX_CONFIG_MAX_SHADERS
#	define BGFX_CONFIG_MAX_SHADERS 512
#endif // BGFX_CONFIG_MAX_FRAGMENT_SHADERS

/// Maximum number of texture handles. Default is 4096.
#ifndef BGFX_CONFIG_MAX_TEXTURES
#	define BGFX_CONFIG_MAX_TEXTURES (4<<10)
#endif // BGFX_CONFIG_MAX_TEXTURES

/// Maximum number of texture samplers per draw call. Default is 16.
#ifndef BGFX_CONFIG_MAX_TEXTURE_SAMPLERS
#	define BGFX_CONFIG_MAX_TEXTURE_SAMPLERS 16
#endif // BGFX_CONFIG_MAX_TEXTURE_SAMPLERS

/// Maximum number of frame buffer handles. Default is 128.
#ifndef BGFX_CONFIG_MAX_FRAME_BUFFERS
#	define BGFX_CONFIG_MAX_FRAME_BUFFERS 128
#endif // BGFX_CONFIG_MAX_FRAME_BUFFERS

/// Number of frames unused transient texture or frame buffer is kept. Default is 60.
#ifndef BGFX_CONFIG_TRANSIENT_KEEP_FRAMES
#	define BGFX_CONFIG_TRANSIENT_KEEP_FRAMES 60
#endif // BGFX_CONFIG_TRANSIENT_KEEP_FRAMES

/// Minimum number of frames unused transient texture or frame buffer is kept. Default is 16.
#ifndef BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES
#	define BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES 16
#endif // BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES

static_assert(BGFX_CONFIG_TRANSIENT_KEEP_FRAMES >= BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES, "Must be at least BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES!");

/// Maximum number of attachments (color + depth/stencil) per frame buffer.
/// Default is 8.
#ifndef BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS
#	define BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS 8
#endif // BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS

/// Maximum number of uniform handles. Default is 512.
#ifndef BGFX_CONFIG_MAX_UNIFORMS
#	define BGFX_CONFIG_MAX_UNIFORMS 512
#endif // BGFX_CONFIG_MAX_UNIFORMS

/// Maximum number of occlusion query handles. Default is 256.
#ifndef BGFX_CONFIG_MAX_OCCLUSION_QUERIES
#	define BGFX_CONFIG_MAX_OCCLUSION_QUERIES 256
#endif // BGFX_CONFIG_MAX_OCCLUSION_QUERIES

/// Minimum initial size in bytes of the resource command buffer (pre/post
/// render commands for resource creation and updates). Default is 64 KB.
/// The buffer grows as needed. After `Init::Limits::numDrawCallPeakFrames`
/// of observing the high-water mark it shrinks toward that peak, but not
/// below this minimum. Set `numDrawCallPeakFrames` to 0 to keep the largest
/// size for the lifetime of the context.
#ifndef BGFX_CONFIG_MIN_RESOURCE_COMMAND_BUFFER_SIZE
#	define BGFX_CONFIG_MIN_RESOURCE_COMMAND_BUFFER_SIZE (64<<10)
#endif // BGFX_CONFIG_MIN_RESOURCE_COMMAND_BUFFER_SIZE

#ifndef BGFX_CONFIG_MIN_TRANSIENT_VERTEX_BUFFER_SIZE
/// Minimum transient vertex buffer size. Buffer starts at this size, grows on
/// demand, and shrinks back when it isn't used.
#	define BGFX_CONFIG_MIN_TRANSIENT_VERTEX_BUFFER_SIZE (6<<20)
#endif // BGFX_CONFIG_MIN_TRANSIENT_VERTEX_BUFFER_SIZE

#ifndef BGFX_CONFIG_MIN_TRANSIENT_INDEX_BUFFER_SIZE
/// Minimum transient index buffer size. Buffer starts at this size, grows on
/// demand, and shrinks back when it isn't used.
#	define BGFX_CONFIG_MIN_TRANSIENT_INDEX_BUFFER_SIZE (2<<20)
#endif // BGFX_CONFIG_MIN_TRANSIENT_INDEX_BUFFER_SIZE

#ifndef BGFX_CONFIG_MIN_UNIFORM_BUFFER_SIZE
/// Mimumum uniform buffer size. This buffer will resize on demand. It's
/// allocated per encoder, so this is the price of an encoder that submits
/// only a handful of uniforms. Must be larger than
/// BGFX_CONFIG_UNIFORM_BUFFER_RESIZE_THRESHOLD_SIZE, otherwise the buffer
/// resizes on first use.
#	define BGFX_CONFIG_MIN_UNIFORM_BUFFER_SIZE (128<<10)
#endif // BGFX_CONFIG_MIN_UNIFORM_BUFFER_SIZE

#ifndef BGFX_CONFIG_MIN_UNIFORM_CACHE_SIZE
/// Minimum view and frame uniform cache size. The cache grows on demand.
#	define BGFX_CONFIG_MIN_UNIFORM_CACHE_SIZE (64<<10)
#endif // BGFX_CONFIG_MIN_UNIFORM_CACHE_SIZE

#ifndef BGFX_CONFIG_UNIFORM_BUFFER_RESIZE_THRESHOLD_SIZE
/// Max amount of unused uniform buffer space before uniform buffer resize.
/// Must be at least as large as the largest single uniform record, since
/// UniformBuffer::update reserves this much head room before every write. A
/// record is at most 4 + 1023*sizeof(Mat4) = 65476 bytes.
#	define BGFX_CONFIG_UNIFORM_BUFFER_RESIZE_THRESHOLD_SIZE (64<<10)
#endif // BGFX_CONFIG_UNIFORM_BUFFER_RESIZE_THRESHOLD_SIZE

#ifndef BGFX_CONFIG_UNIFORM_BUFFER_RESIZE_INCREMENT_SIZE
/// Increment of uniform buffer resize.
#	define BGFX_CONFIG_UNIFORM_BUFFER_RESIZE_INCREMENT_SIZE (64<<10)
#endif // BGFX_CONFIG_UNIFORM_BUFFER_RESIZE_INCREMENT_SIZE

#ifndef BGFX_CONFIG_CACHED_DEVICE_MEMORY_ALLOCATIONS_SIZE
/// Amount of allowed memory allocations left on device to use for recycling during
/// later allocations. This can be beneficial in case the driver is slow allocating memory
/// on the device.
/// Note: Currently only used by the Vulkan backend.
#	define BGFX_CONFIG_CACHED_DEVICE_MEMORY_ALLOCATIONS_SIZE (128 << 20)
#endif // BGFX_CONFIG_CACHED_DEVICE_MEMORY_ALLOCATIONS_SIZE

#ifndef BGFX_CONFIG_MAX_STAGING_SCRATCH_BUFFER_SIZE
/// The threshold of data size above which the staging scratch buffer will
/// not be used, but instead a separate device memory allocation will take
/// place to stage the data for copying to device.
#   define BGFX_CONFIG_MAX_STAGING_SCRATCH_BUFFER_SIZE (16 << 20)
#endif // BGFX_CONFIG_MAX_STAGING_SCRATCH_BUFFER_SIZE

#ifndef BGFX_CONFIG_MAX_SCRATCH_STAGING_BUFFER_PER_FRAME_SIZE
/// Amount of scratch buffer size (per in-flight frame) that will be reserved
/// for staging data for copying to the device (such as vertex buffer data,
/// texture data, etc). This buffer will be used instead of allocating memory
/// on device separately for every data copy.
/// Note: Currently only used by the Vulkan backend.
#   define BGFX_CONFIG_MAX_SCRATCH_STAGING_BUFFER_PER_FRAME_SIZE (32<<20)
#endif // BGFX_CONFIG_MAX_SCRATCH_STAGING_BUFFER_PER_FRAME_SIZE

/// First TEXCOORD<N> representing instanced data. N is decreasing.
#ifndef BGFX_CONFIG_INSTANCE_DATA_FIRST_TEXCOORD
#	define BGFX_CONFIG_INSTANCE_DATA_FIRST_TEXCOORD 31
#endif // BGFX_CONFIG_INSTANCE_DATA_FIRST_TEXCOORD

/// Maximum number of instance data vec4 attributes per draw call. Default is 5.
/// Each instance data element is a vec4 (16 bytes). Total instance stride is
/// BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT * 16 bytes.
#ifndef BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT
#	define BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT 16
#endif // BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT

/// Maximum number of color palette entries. Default is 16.
/// Color palettes are used with clear color indexing.
#ifndef BGFX_CONFIG_MAX_COLOR_PALETTE
#	define BGFX_CONFIG_MAX_COLOR_PALETTE 16
#endif // BGFX_CONFIG_MAX_COLOR_PALETTE

/// Stride in bytes of each draw indirect command. Fixed at 32 bytes.
#define BGFX_CONFIG_DRAW_INDIRECT_STRIDE 32

/// Enable internal profiler instrumentation. When enabled, bgfx will emit
/// profiler scopes for frame, submit, resource, and view operations.
/// Default is 0 (disabled).
#ifndef BGFX_CONFIG_PROFILER
#	define BGFX_CONFIG_PROFILER 0
#endif // BGFX_CONFIG_PROFILER

/// File path for RenderDoc capture log output. Default is "temp/bgfx".
#ifndef BGFX_CONFIG_RENDERDOC_LOG_FILEPATH
#	define BGFX_CONFIG_RENDERDOC_LOG_FILEPATH "temp/bgfx"
#endif // BGFX_CONFIG_RENDERDOC_LOG_FILEPATH

/// Key(s) to trigger a RenderDoc capture. Default is F11.
#ifndef BGFX_CONFIG_RENDERDOC_CAPTURE_KEYS
#	define BGFX_CONFIG_RENDERDOC_CAPTURE_KEYS { eRENDERDOC_Key_F11 }
#endif // BGFX_CONFIG_RENDERDOC_CAPTURE_KEYS

/// Timeout in milliseconds for the API/render thread semaphore wait.
/// Default is 5000 ms. If the wait times out, it typically indicates a
/// deadlock or the other thread has stalled.
#ifndef BGFX_CONFIG_API_SEMAPHORE_TIMEOUT
#	define BGFX_CONFIG_API_SEMAPHORE_TIMEOUT (5000)
#endif // BGFX_CONFIG_API_SEMAPHORE_TIMEOUT

/// Global MIP level-of-detail bias applied to all texture sampling.
/// Default is 0 (no bias). Positive values select coarser MIP levels,
/// negative values select finer MIP levels.
#ifndef BGFX_CONFIG_MIP_LOD_BIAS
#	define BGFX_CONFIG_MIP_LOD_BIAS 0
#endif // BGFX_CONFIG_MIP_LOD_BIAS

/// Default maximum number of simultaneous encoders for multithreaded
/// draw call submission. Default is 8 when multithreaded, 1 otherwise.
/// Can be overridden at runtime via Limits.maxEncoders in bgfx::Init.
#ifndef BGFX_CONFIG_DEFAULT_MAX_ENCODERS
#	define BGFX_CONFIG_DEFAULT_MAX_ENCODERS ( (0 != BGFX_CONFIG_MULTITHREADED) ? 8 : 1)
#endif // BGFX_CONFIG_DEFAULT_MAX_ENCODERS

/// Maximum number of back buffers for swap chain. Default is 4.
/// The actual number used is specified via bgfx::SwapChain::numBackBuffers.
#ifndef BGFX_CONFIG_MAX_BACK_BUFFERS
#	define BGFX_CONFIG_MAX_BACK_BUFFERS 4
#endif // BGFX_CONFIG_MAX_BACK_BUFFERS

/// Maximum frame latency (number of frames that can be queued ahead).
/// Default is 3. The actual value is specified via
/// bgfx::SwapChain::maxFrameLatency.
#ifndef BGFX_CONFIG_MAX_FRAME_LATENCY
#	define BGFX_CONFIG_MAX_FRAME_LATENCY 3
#endif // BGFX_CONFIG_MAX_FRAME_LATENCY

/// On laptops with integrated and discrete GPU, prefer selection of the
/// discrete GPU. Applies to NVIDIA and AMD on Windows only.
/// Default is 1 on Windows, 0 elsewhere.
#ifndef BGFX_CONFIG_PREFER_DISCRETE_GPU
#	define BGFX_CONFIG_PREFER_DISCRETE_GPU BX_PLATFORM_WINDOWS
#endif // BGFX_CONFIG_PREFER_DISCRETE_GPU

/// Maximum number of screenshot requests that can be queued per frame.
/// Default is 4.
#ifndef BGFX_CONFIG_MAX_SCREENSHOTS
#	define BGFX_CONFIG_MAX_SCREENSHOTS 4
#endif // BGFX_CONFIG_MAX_SCREENSHOTS

/// When set to 1, disable the legacy non-encoder API (bgfx::setState,
/// bgfx::submit, etc.) and require all submissions to go through the
/// Encoder API (bgfx::begin / bgfx::end). Default is 0.
#ifndef BGFX_CONFIG_ENCODER_API_ONLY
#	define BGFX_CONFIG_ENCODER_API_ONLY 0
#endif // BGFX_CONFIG_ENCODER_API_ONLY

/// C99 API is used for shared library and language bindings.
#ifndef BGFX_CONFIG_C99_API
#	define BGFX_CONFIG_C99_API 1
#endif // BGFX_CONFIG_C99_API

#ifndef BGFX_CONFIG_MIP_GEN_FALLBACK
#	define BGFX_CONFIG_MIP_GEN_FALLBACK (0 \
		| BGFX_CONFIG_RENDERER_DIRECT3D12  \
		| BGFX_CONFIG_RENDERER_WEBGPU      \
		)
#endif // BGFX_CONFIG_MIP_GEN_FALLBACK

#ifndef BGFX_CONFIG_BLIT_FALLBACK
#	define BGFX_CONFIG_BLIT_FALLBACK (0 \
		| BGFX_CONFIG_RENDERER_DIRECT3D11 \
		| BGFX_CONFIG_RENDERER_DIRECT3D12 \
		)
#endif // BGFX_CONFIG_BLIT_FALLBACK

#ifndef BGFX_CONFIG_COLOR_RESOLVE_FALLBACK
#	define BGFX_CONFIG_COLOR_RESOLVE_FALLBACK (0 \
		| BGFX_CONFIG_RENDERER_WEBGPU         \
		)
#endif // BGFX_CONFIG_COLOR_RESOLVE_FALLBACK

#ifndef BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK
#	define BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK (0 \
		| BGFX_CONFIG_RENDERER_WEBGPU        \
		)
#endif // BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK

#endif // BGFX_CONFIG_H_HEADER_GUARD
