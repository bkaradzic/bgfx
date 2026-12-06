/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

/*
 *
 * AUTO GENERATED! DO NOT EDIT! ( source : $source )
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

$enums
	constexpr uint16_t kInvalidHandle = UINT16_MAX;

	/// View id.
	typedef uint16_t ViewId;

$handles

$structs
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

$funcptrs

$cppdecl
} // namespace bgfx

#endif // BGFX_H_HEADER_GUARD
