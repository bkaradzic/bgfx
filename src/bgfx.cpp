/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <bx/platform.h>

#include "bgfx_p.h"
#include <bgfx/embedded_shader.h>
#include <bx/file.h>
#include <bx/mutex.h>
#include <bx/pixelformat.h>
#include <bx/superluminal.h>

#include "topology.h"

#if BGFX_CONFIG_VIDEO
#	include "video.h"
#endif // BGFX_CONFIG_VIDEO

#if BX_PLATFORM_OSX || BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS
#	include <objc/message.h>
#elif BX_PLATFORM_WINDOWS
#	ifndef WIN32_LEAN_AND_MEAN
#		define WIN32_LEAN_AND_MEAN
#	endif // WIN32_LEAN_AND_MEAN
#	include <windows.h>
#	include <psapi.h>
#elif BX_PLATFORM_LINUX
#	include <link.h> // dl_iterate_phdr
#endif // BX_PLATFORM_*

BX_ERROR_RESULT(BGFX_ERROR_TEXTURE_VALIDATION,      BX_MAKEFOURCC('b', 'g', 0, 1) );
BX_ERROR_RESULT(BGFX_ERROR_FRAME_BUFFER_VALIDATION, BX_MAKEFOURCC('b', 'g', 0, 2) );
BX_ERROR_RESULT(BGFX_ERROR_IDENTIFIER_VALIDATION,   BX_MAKEFOURCC('b', 'g', 0, 3) );
BX_ERROR_RESULT(BGFX_ERROR_VIDEO_CODEC_VALIDATION,  BX_MAKEFOURCC('b', 'g', 0, 4) );

namespace bgfx
{
#define BGFX_API_THREAD_MAGIC UINT32_C(0x78666762)

#if BGFX_CONFIG_MULTITHREADED

#	define BGFX_CHECK_API_THREAD()                                   \
		BX_ASSERT(NULL != s_ctx, "Library is not initialized yet."); \
		BX_ASSERT(BGFX_API_THREAD_MAGIC == s_threadIndex, "Must be called from main thread.")

#	define BGFX_CHECK_RENDER_THREAD()                         \
		BX_ASSERT( (NULL != s_ctx && s_ctx->m_singleThreaded) \
			|| ~BGFX_API_THREAD_MAGIC == s_threadIndex        \
			, "Must be called from render thread."            \
			)

#else
#	define BGFX_CHECK_API_THREAD()
#	define BGFX_CHECK_RENDER_THREAD()
#endif // BGFX_CONFIG_MULTITHREADED

#define BGFX_CHECK_CAPS(_caps, _msg)                                                   \
	BX_ASSERT(0 != (g_caps.supported & (_caps) )                                       \
		, _msg " Use bgfx::getCaps to check " #_caps " backend renderer capabilities." \
		);

	struct CallbackStub : public CallbackI
	{
		bx::Superluminal m_superluminal;

		CallbackStub()
		{
			if constexpr (BX_ENABLED(BGFX_CONFIG_PROFILER) )
			{
				m_superluminal.load();
			}
		}

		virtual void fatal(const char* _filePath, uint16_t _line, Fatal::Enum _code, const char* _str) override
		{
			bgfx::trace(_filePath, _line, "BGFX FATAL 0x%08x: %s\n", _code, _str);

			if (Fatal::DebugCheck == _code)
			{
				bx::debugBreak();
			}
			else
			{
				abort();
			}
		}

		virtual void traceVargs(const char* _filePath, uint16_t _line, const char* _format, va_list _argList) override
		{
			char temp[2048];
			char* out = temp;
			va_list argListCopy;
			va_copy(argListCopy, _argList);
			int32_t len   = bx::snprintf(out, sizeof(temp), "%s (%d): ", _filePath, _line);
			int32_t total = len + bx::vsnprintf(out + len, sizeof(temp)-len, _format, argListCopy);
			va_end(argListCopy);
			if ( (int32_t)sizeof(temp) <= total)
			{
				out = (char*)BX_STACK_ALLOC(total+1);
				bx::memCopy(out, temp, len);
				bx::vsnprintf(out + len, total-len+1, _format, _argList);
			}
			out[total] = '\0';
			bx::debugOutput(out);
		}

		virtual void profilerBegin(const char* _name, uint32_t _abgr, const char* /*_filePath*/, uint16_t /*_line*/) override
		{
			m_superluminal.beginEvent(" ", _name, _abgr);
		}

		virtual void profilerBeginLiteral(const char* _name, uint32_t _abgr, const char* /*_filePath*/, uint16_t /*_line*/) override
		{
			m_superluminal.beginEvent(_name, NULL, _abgr);
		}

		virtual void profilerEnd() override
		{
			m_superluminal.endEvent();
		}

		virtual void screenShot(const char* _filePath, uint32_t _width, uint32_t _height, uint32_t _pitch, TextureFormat::Enum _format, const void* _data, uint32_t _size, bool _yflip) override
		{
			BX_UNUSED(_filePath, _width, _height, _pitch, _data, _size, _yflip);

			const int32_t len = bx::strLen(_filePath)+5;
			char* filePath = (char*)BX_STACK_ALLOC(len);
			bx::strCopy(filePath, len, _filePath);
			bx::strCat(filePath, len, ".tga");

			bx::FileWriter writer;
			if (bx::open(&writer, filePath) )
			{
				if (TextureFormat::RGBA8 == _format)
				{
					bimg::imageSwizzleBgra8(const_cast<void*>(_data), _pitch, _width, _height, _data, _pitch);
					bimg::imageWriteTga(&writer, _width, _height, _pitch, _data, false, _yflip);
				}
				else if (TextureFormat::BGRA8 == _format)
				{
					bimg::imageWriteTga(&writer, _width, _height, _pitch, _data, false, _yflip);
				}
				else
				{
					const uint8_t  dstBpp   = bimg::getBitsPerPixel(bimg::TextureFormat::BGRA8);
					const uint32_t dstPitch = _width  * dstBpp / 8;
					const uint32_t dstSize  = _height * dstPitch;

					void* dst = bx::allocPtr(g_allocatorBlk, dstSize);

					bimg::imageConvert(
						  g_allocator
						, dst
						, bimg::TextureFormat::BGRA8
						, _data
						, bimg::TextureFormat::Enum(_format)
						, _width
						, _height
						, 1
						);

					bimg::imageWriteTga(&writer, _width, _height, dstPitch, dst, false, _yflip);

					bx::freePtr(dst);
				}

				bx::close(&writer);
			}
		}

		virtual void captureBegin(uint32_t /*_width*/, uint32_t /*_height*/, uint32_t /*_pitch*/, TextureFormat::Enum /*_format*/, bool /*_yflip*/) override
		{
			BX_TRACE("Warning: using capture without callback (a.k.a. pointless).");
		}
	};

#ifndef BGFX_CONFIG_MEMORY_TRACKING
#	define BGFX_CONFIG_MEMORY_TRACKING (BGFX_CONFIG_DEBUG && BX_CONFIG_SUPPORTS_THREADING)
#endif // BGFX_CONFIG_MEMORY_TRACKING

	const size_t kNaturalAlignment = 8;

	class AllocatorStub : public bx::AllocatorI
	{
	public:
		AllocatorStub()
#if BGFX_CONFIG_MEMORY_TRACKING
			: m_numBlocks(0)
			, m_maxBlocks(0)
#endif // BGFX_CONFIG_MEMORY_TRACKING
		{
		}

		virtual void* realloc(void* _ptr, size_t _size, size_t _align, const char* _file, uint32_t _line) override
		{
			if (0 == _size)
			{
				if (NULL != _ptr)
				{
					if (kNaturalAlignment >= _align)
					{
#if BGFX_CONFIG_MEMORY_TRACKING
						{
							bx::MutexScope scope(m_mutex);
							BX_ASSERT(m_numBlocks > 0, "Number of blocks is 0. Possible alloc/free mismatch?");
							--m_numBlocks;
						}
#endif // BGFX_CONFIG_MEMORY_TRACKING

						::free(_ptr);
					}
					else
					{
						bx::alignedFree(this, _ptr, _align, bx::Location(_file, _line) );
					}
				}

				return NULL;
			}
			else if (NULL == _ptr)
			{
				if (kNaturalAlignment >= _align)
				{
#if BGFX_CONFIG_MEMORY_TRACKING
					{
						bx::MutexScope scope(m_mutex);
						++m_numBlocks;
						m_maxBlocks = bx::max(m_maxBlocks, m_numBlocks);
					}
#endif // BGFX_CONFIG_MEMORY_TRACKING

					void* ptr = ::malloc(_size);
					BX_ASSERT(NULL != ptr, "Out of memory!");

					return ptr;
				}

				void* ptr = bx::alignedAlloc(this, _size, _align, bx::Location(_file, _line) );
				BX_ASSERT(NULL != ptr, "Out of memory!");

				return ptr;
			}

			if (kNaturalAlignment >= _align)
			{
				void* ptr = ::realloc(_ptr, _size);
				BX_ASSERT(NULL != ptr, "Out of memory!");

				return ptr;
			}

			void* ptr = bx::alignedRealloc(this, _ptr, _size, _align, bx::Location(_file, _line) );
			BX_ASSERT(NULL != ptr, "Out of memory!");

			return ptr;
		}

		void checkLeaks();

	protected:
#if BGFX_CONFIG_MEMORY_TRACKING
		bx::Mutex m_mutex;
		uint32_t m_numBlocks;
		uint32_t m_maxBlocks;
#endif // BGFX_CONFIG_MEMORY_TRACKING
	};

	static CallbackStub*  s_callbackStub  = NULL;
	static AllocatorStub* s_allocatorStub = NULL;
	static bx::PointerAllocator* s_allocatorBlk = NULL;
	static bool s_graphicsDebuggerPresent = false;

	CallbackI* g_callback = NULL;
	bx::AllocatorI* g_allocator = NULL;
	bx::AllocatorBlkI* g_allocatorBlk = NULL;
	bx::AllocatorHandle g_allocatorHandle = { bx::kAllocatorHandleDefault };

	Caps g_caps;

#if BGFX_CONFIG_MULTITHREADED
	static BX_THREAD_LOCAL uint32_t s_threadIndex(0);
#else
	static uint32_t s_threadIndex(0);
#endif // BGFX_CONFIG_MULTITHREADED

	static Context* s_ctx = NULL;

	const char* getViewName(const Frame* _frame, ViewId _view)
	{
		return s_ctx->m_viewNames.get(_frame->view(_view).m_nameIdx);
	}

	void formatViewName(char* _out, const Frame* _frame, ViewId _view, const bx::StringView& _type)
	{
		_out[0] = _view >= 1000 ? char('0' + (_view/1000)%10) : ' ';
		_out[1] = _view >=  100 ? char('0' + (_view/ 100)%10) : ' ';
		_out[2] = _view >=   10 ? char('0' + (_view/  10)%10) : ' ';
		_out[3] = char('0' + _view%10);
		_out[4] = ' ';
		_out[5] = ' ';
		_out[6] = ' ';

		bx::strCopy(&_out[BGFX_CONFIG_MAX_VIEW_NAME_RESERVED]
			, BGFX_CONFIG_MAX_VIEW_NAME-BGFX_CONFIG_MAX_VIEW_NAME_RESERVED
			, getViewName(_frame, _view)
			);

		bx::memCopy(&_out[4], _type.getPtr(), _type.getLength() );
	}

	const View& Frame::view(ViewId _id) const
	{
		const uint32_t word = _id >> kViewUsedWordShift;
		const uint64_t bit  = UINT64_C(1) << (_id & kViewUsedWordMask);
		const uint64_t used = m_viewUsed[word];

		if (0 == (used & bit) )
		{
			return s_ctx->m_view.unset();
		}

		return m_view[m_viewUsedOffset[word] + bx::countBits(used & (bit - 1) )];
	}
	static bool s_renderFrameCalled = false;
	InternalData g_internalData;
	PlatformData g_platformData;

	static Handle::TypeName s_typeName[] =
	{
		{ "DIB",  "DynamicIndexBuffer"  },
		{ "DVB",  "DynamicVertexBuffer" },
		{ "FB",   "FrameBuffer"         },
		{ "IB",   "IndexBuffer"         },
		{ "IndB", "IndirectBuffer"      },
		{ "OQ",   "OcclusionQuery"      },
		{ "P",    "Program"             },
		{ "S",    "Shader"              },
		{ "T",    "Texture"             },
		{ "U",    "Uniform"             },
		{ "VB",   "VertexBuffer"        },
		{ "VL",   "VertexLayout"        },
		{ "?",    "?"                   },
	};
	static_assert(BX_COUNTOF(s_typeName) == Handle::Count+1, "");

	const Handle::TypeName& Handle::getTypeName(Handle::Enum _enum)
	{
		BX_ASSERT(_enum < Handle::Count, "Invalid Handle::Enum %d!", _enum);
		return s_typeName[bx::min(_enum, Handle::Count)];
	}

	void AllocatorStub::checkLeaks()
	{
#if BGFX_CONFIG_MEMORY_TRACKING
		// BK - CallbackStub will be deleted after printing this info, so there is always one
		// leak if CallbackStub is used.
		BX_WARN(uint32_t(NULL != s_callbackStub ? 1 : 0) == m_numBlocks
			, "\n\n"
			  "\n########################################################"
			  "\n"
			  "\nMEMORY LEAK: Number of leaked blocks %d (Max blocks: %d)"
			  "\n"
			  "\n########################################################"
			  "\n\n"
			, m_numBlocks
			, m_maxBlocks
			);
#endif // BGFX_CONFIG_MEMORY_TRACKING
	}

	const InternalData* getInternalData()
	{
		return &g_internalData;
	}

	void setGraphicsDebuggerPresent(bool _present)
	{
		BX_TRACE("Graphics debugger is %spresent.", _present ? "" : "not ");
		s_graphicsDebuggerPresent = _present;
	}

	bool isGraphicsDebuggerPresent()
	{
		return s_graphicsDebuggerPresent;
	}

	void fatal(const char* _filePath, uint16_t _line, Fatal::Enum _code, const char* _format, ...)
	{
		va_list argList;
		va_start(argList, _format);

		char temp[8192];
		char* out = temp;
		int32_t len = bx::vsnprintf(out, sizeof(temp), _format, argList);
		if ( (int32_t)sizeof(temp) < len)
		{
			out = (char*)BX_STACK_ALLOC(len+1);
			len = bx::vsnprintf(out, len, _format, argList);
		}
		out[len] = '\0';

		if (NULL == g_callback) [[unlikely]]
		{
			bx::debugPrintf("%s(%d): BGFX FATAL 0x%08x: %s", _filePath, _line, _code, out);
			abort();
		}
		else
		{
			g_callback->fatal(_filePath, _line, _code, out);
		}

		va_end(argList);
	}

	void trace(const char* _filePath, uint16_t _line, const char* _format, ...)
	{
		va_list argList;
		va_start(argList, _format);

		if (NULL == g_callback) [[unlikely]]
		{
			bx::debugPrintfVargs(_format, argList);
		}
		else
		{
			g_callback->traceVargs(_filePath, _line, _format, argList);
		}

		va_end(argList);
	}

#if BGFX_CONFIG_DEBUG_TEXT
#include "vs_debugfont.bin.h"
#include "fs_debugfont.bin.h"
#endif // BGFX_CONFIG_DEBUG_TEXT
#include "vs_clear.bin.h"
#include "fs_clear0.bin.h"
#include "fs_clear1.bin.h"
#include "fs_clear2.bin.h"
#include "fs_clear3.bin.h"
#include "fs_clear4.bin.h"
#include "fs_clear5.bin.h"
#include "fs_clear6.bin.h"
#include "fs_clear7.bin.h"
#include "vs_resolve_depth.bin.h"
#include "fs_resolve_depth.bin.h"
#include "fs_resolve_depth_array.bin.h"

#if BGFX_CONFIG_MIP_GEN_FALLBACK
#	include "cs_mipgen_pow2.bin.h"
#	include "cs_mipgen_oddx.bin.h"
#	include "cs_mipgen_oddy.bin.h"
#	include "cs_mipgen_oddxy.bin.h"
#endif // BGFX_CONFIG_MIP_GEN_FALLBACK

#if BGFX_CONFIG_VIDEO
#	include "cs_yuv_to_rgb.bin.h"
#	include "cs_yuv_to_rgb_float.bin.h"
#	include "cs_yuv_to_rgb_rgb10a2.bin.h"
#endif // BGFX_CONFIG_VIDEO

#if BGFX_CONFIG_BLIT_FALLBACK
#	include "cs_blit_texture_to_buffer.bin.h"
#	include "cs_blit_buffer_to_texture.bin.h"
#	include "cs_blit_texture_to_buffer_uint.bin.h"
#	include "cs_blit_buffer_to_texture_uint.bin.h"
#endif // BGFX_CONFIG_BLIT_FALLBACK

#if BGFX_CONFIG_COLOR_RESOLVE_FALLBACK
#	include "fs_resolve_color.bin.h"
#endif // BGFX_CONFIG_COLOR_RESOLVE_FALLBACK

#if BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK
#	include "fs_upload_depth.bin.h"
#endif // BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK

	static const EmbeddedShader s_embeddedShaders[] =
	{
#if BGFX_CONFIG_DEBUG_TEXT
		BGFX_EMBEDDED_SHADER(vs_debugfont),
		BGFX_EMBEDDED_SHADER(fs_debugfont),
#endif // BGFX_CONFIG_DEBUG_TEXT
		BGFX_EMBEDDED_SHADER(vs_clear),
		BGFX_EMBEDDED_SHADER(fs_clear0),
		BGFX_EMBEDDED_SHADER(fs_clear1),
		BGFX_EMBEDDED_SHADER(fs_clear2),
		BGFX_EMBEDDED_SHADER(fs_clear3),
		BGFX_EMBEDDED_SHADER(fs_clear4),
		BGFX_EMBEDDED_SHADER(fs_clear5),
		BGFX_EMBEDDED_SHADER(fs_clear6),
		BGFX_EMBEDDED_SHADER(fs_clear7),
		BGFX_EMBEDDED_SHADER(vs_resolve_depth),
		BGFX_EMBEDDED_SHADER(fs_resolve_depth),
		BGFX_EMBEDDED_SHADER(fs_resolve_depth_array),

#if BGFX_CONFIG_MIP_GEN_FALLBACK
		BGFX_EMBEDDED_SHADER(cs_mipgen_pow2),
		BGFX_EMBEDDED_SHADER(cs_mipgen_oddx),
		BGFX_EMBEDDED_SHADER(cs_mipgen_oddy),
		BGFX_EMBEDDED_SHADER(cs_mipgen_oddxy),
#endif // BGFX_CONFIG_MIP_GEN_FALLBACK

#if BGFX_CONFIG_VIDEO
		BGFX_EMBEDDED_SHADER(cs_yuv_to_rgb),
		BGFX_EMBEDDED_SHADER(cs_yuv_to_rgb_float),
		BGFX_EMBEDDED_SHADER(cs_yuv_to_rgb_rgb10a2),
#endif // BGFX_CONFIG_VIDEO

#if BGFX_CONFIG_BLIT_FALLBACK
		BGFX_EMBEDDED_SHADER(cs_blit_texture_to_buffer),
		BGFX_EMBEDDED_SHADER(cs_blit_buffer_to_texture),
		BGFX_EMBEDDED_SHADER(cs_blit_texture_to_buffer_uint),
		BGFX_EMBEDDED_SHADER(cs_blit_buffer_to_texture_uint),
#endif // BGFX_CONFIG_BLIT_FALLBACK

#if BGFX_CONFIG_COLOR_RESOLVE_FALLBACK
		BGFX_EMBEDDED_SHADER(fs_resolve_color),
#endif // BGFX_CONFIG_COLOR_RESOLVE_FALLBACK

#if BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK
		BGFX_EMBEDDED_SHADER(fs_upload_depth),
#endif // BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK

		BGFX_EMBEDDED_SHADER_END()
	};

	ShaderHandle createEmbeddedShader(const EmbeddedShader* _es, RendererType::Enum _type, const char* _name)
	{
		for (const EmbeddedShader* es = _es; NULL != es->name; ++es)
		{
			if (0 == bx::strCmp(_name, es->name) )
			{
				for (const EmbeddedShader::Data* esd = es->data; RendererType::Count != esd->type; ++esd)
				{
					if (_type == esd->type
					&&  1 < esd->size)
					{
						ShaderHandle handle = createShader(makeRef(esd->data, esd->size) );
						if (isValid(handle) )
						{
							setName(handle, _name);
						}

						return handle;
					}
				}
			}
		}

		ShaderHandle handle = BGFX_INVALID_HANDLE;
		return handle;
	}

	void dump(const VertexLayout& _layout)
	{
		if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG) )
		{
			BX_TRACE("VertexLayout %08x (%08x), stride %d"
				, _layout.m_hash
				, bx::hash<bx::HashMurmur2A>(_layout.m_attributes)
				, _layout.m_stride
				);

			for (uint32_t attr = 0; attr < Attrib::Count; ++attr)
			{
				if (UINT16_MAX != _layout.m_attributes[attr])
				{
					uint8_t num;
					AttribType::Enum type;
					bool normalized;
					bool asInt;
					_layout.decode(Attrib::Enum(attr), num, type, normalized, asInt);

					BX_TRACE("\tattr %2d: %-20s num %d, type %d, norm [%c], asint [%c], offset %2d"
						, attr
						, getAttribName(Attrib::Enum(attr) )
						, num
						, type
						, normalized ? 'x' : ' '
						, asInt      ? 'x' : ' '
						, _layout.m_offset[attr]
						);
				}
			}
		}
	}

#if BGFX_CONFIG_DEBUG_TEXT
#include "charset.h"

	void charsetFillTexture(const uint8_t* _charset, uint8_t* _rgba, uint32_t _height, uint32_t _pitch, uint32_t _bpp)
	{
		for (uint32_t ii = 0; ii < 256; ++ii)
		{
			uint8_t* pix = &_rgba[ii*8*_bpp];
			for (uint32_t yy = 0; yy < _height; ++yy)
			{
				for (uint32_t xx = 0; xx < 8; ++xx)
				{
					uint8_t bit = 1<<(7-xx);
					bx::memSet(&pix[xx*_bpp], _charset[ii*_height+yy]&bit ? 255 : 0, _bpp);
				}

				pix += _pitch;
			}
		}
	}
#endif // BGFX_CONFIG_DEBUG_TEXT

	static uint8_t parseAttrTo(char*& _ptr, char _to, uint8_t _default)
	{
		const bx::StringView str = bx::strFind(_ptr, _to);
		if (!str.isEmpty()
		&&  3 > str.getPtr()-_ptr)
		{
			char tmp[4];

			int32_t len = int32_t(str.getPtr()-_ptr);
			bx::strCopy(tmp, sizeof(tmp), _ptr, len);

			uint32_t attr;
			bx::fromString(&attr, tmp);

			_ptr += len+1;
			return uint8_t(attr);
		}

		return _default;
	}

	static uint8_t parseAttr(char*& _ptr, uint8_t _default)
	{
		char* ptr = _ptr;
		if (*ptr++ != '[')
		{
			return _default;
		}

		if (0 == bx::strCmp(ptr, "0m", 2) )
		{
			_ptr = ptr + 2;
			return _default;
		}

		uint8_t fg = parseAttrTo(ptr, ';', _default & 0xf);
		uint8_t bg = parseAttrTo(ptr, 'm', _default >> 4);

		uint8_t attr = (bg<<4) | fg;
		_ptr = ptr;
		return attr;
	}

	void TextVideoMem::printfVargs(uint16_t _x, uint16_t _y, uint8_t _attr, const char* _format, va_list _argList)
	{
		if (_x < m_width && _y < m_height)
		{
			va_list argListCopy;
			va_copy(argListCopy, _argList);
			uint32_t num = bx::vsnprintf(NULL, 0, _format, argListCopy) + 1;
			char* temp = (char*)BX_STACK_ALLOC(num);
			va_copy(argListCopy, _argList);
			num = bx::vsnprintf(temp, num, _format, argListCopy);

			uint8_t attr = _attr;
			MemSlot* mem = &m_mem[_y*m_width+_x];
			for (uint32_t ii = 0, xx = _x; ii < num && xx < m_width; ++ii)
			{
				char ch = temp[ii];
				if (ch == '\x1b') [[unlikely]]
				{
					char* ptr = &temp[ii+1];
					attr = parseAttr(ptr, _attr);
					ii += uint32_t(ptr - &temp[ii+1]);
				}
				else
				{
					mem->character = ch;
					mem->attribute = attr;
					++mem;
					++xx;
				}
			}
		}
	}

#if BGFX_CONFIG_DEBUG_TEXT
	static constexpr uint32_t kNumCharsPerBatch = 1024;
	static constexpr uint32_t kNumBatchVertices = kNumCharsPerBatch*4;
	static constexpr uint32_t kNumBatchIndices  = kNumCharsPerBatch*6;

	void TextVideoMemBlitter::init()
	{
		BGFX_CHECK_API_THREAD();
		m_layout
			.begin()
			.add(Attrib::Position,  3, AttribType::Float)
			.add(Attrib::Color0,    4, AttribType::Uint8, true)
			.add(Attrib::Color1,    4, AttribType::Uint8, true)
			.add(Attrib::TexCoord0, 2, AttribType::Float)
			.end();

		const uint16_t width  = 2048;
		const uint16_t height = 24;
		const uint8_t  bpp    = 1;
		const uint32_t pitch  = width*bpp;

		const Memory* mem;

		mem = alloc(pitch*height);
		uint8_t* rgba = mem->data;
		charsetFillTexture(vga8x8, rgba, 8, pitch, bpp);
		charsetFillTexture(vga8x16, &rgba[8*pitch], 16, pitch, bpp);
		m_texture = createTexture2D(width, height, false, 1, TextureFormat::R8
			, BGFX_SAMPLER_MIN_POINT
			| BGFX_SAMPLER_MAG_POINT
			| BGFX_SAMPLER_MIP_POINT
			| BGFX_SAMPLER_U_CLAMP
			| BGFX_SAMPLER_V_CLAMP
			, mem
			);

		ShaderHandle vsh = createEmbeddedShader(s_embeddedShaders, g_caps.rendererType, "vs_debugfont");
		ShaderHandle fsh = createEmbeddedShader(s_embeddedShaders, g_caps.rendererType, "fs_debugfont");

		BX_ASSERT(isValid(vsh) && isValid(fsh), "Failed to create embedded debug font shaders");

		m_program = createProgram(vsh, fsh, true);

		m_vb = s_ctx->createTransientVertexBuffer(kNumBatchVertices*m_layout.m_stride, &m_layout);
		m_ib = s_ctx->createTransientIndexBuffer(kNumBatchIndices*2);
		m_usedData = 0;
	}

	void TextVideoMemBlitter::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		if (isValid(m_program) )
		{
			destroy(m_program);
			m_program = BGFX_INVALID_HANDLE;
		}

		destroy(m_texture);
		m_texture = BGFX_INVALID_HANDLE;

		s_ctx->destroyTransientVertexBuffer(m_vb);
		s_ctx->destroyTransientIndexBuffer(m_ib);
	}

	static const uint32_t s_paletteSrgb[] =
	{
		0x0,        // Black
		0xffa46534, // Blue
		0xff069a4e, // Green
		0xff9a9806, // Cyan
		0xff0000cc, // Red
		0xff7b5075, // Magenta
		0xff00a0c4, // Brown
		0xffcfd7d3, // Light Gray
		0xff535755, // Dark Gray
		0xffcf9f72, // Light Blue
		0xff34e28a, // Light Green
		0xffe2e234, // Light Cyan
		0xff2929ef, // Light Red
		0xffa87fad, // Light Magenta
		0xff4fe9fc, // Yellow
		0xffeceeee, // White
	};
	static_assert(BX_COUNTOF(s_paletteSrgb) == 16);

	static const uint32_t s_paletteLinear[] =
	{
		0x0,        // Black
		0xff5e2108, // Blue
		0xff005213, // Green
		0xff525000, // Cyan
		0xff000099, // Red
		0xff32142d, // Magenta
		0xff00598c, // Brown
		0xff9fada6, // Light Gray
		0xff161817, // Dark Gray
		0xff9f582a, // Light Blue
		0xff08c140, // Light Green
		0xffc1c108, // Light Cyan
		0xff0505dc, // Light Red
		0xff63366a, // Light Magenta
		0xff13cff8, // Yellow
		0xffd5dada  // White
	};
	static_assert(BX_COUNTOF(s_paletteLinear) == 16);

	void dbgTextSubmit(RendererContextI* _renderCtx, TextVideoMemBlitter& _blitter, const TextVideoMem& _mem, FrameBufferHandle _handle, uint8_t _scale)
	{
		struct Vertex
		{
			float m_x;
			float m_y;
			float m_z;
			uint32_t m_fg;
			uint32_t m_bg;
			float m_u;
			float m_v;
		};

		uint32_t yy = 0;
		uint32_t xx = 0;

		const float texelWidth  = 1.0f/2048.0f;
		const float texelHeight = 1.0f/24.0f;
		const float utop        = (_mem.m_small ? 0.0f :  8.0f)*texelHeight;
		const float ubottom     = (_mem.m_small ? 8.0f : 24.0f)*texelHeight;
		const uint8_t scale     = bx::max<uint8_t>(_scale, 1);
		const float fontHeight  = (_mem.m_small ? 8.0f : 16.0f)*scale;
		const float fontWidth   = 8.0f * scale;

		_renderCtx->dbgTextRenderBegin(_blitter, _handle);

		const uint32_t surfaceFlags = isValid(_handle)
			? s_ctx->m_frameBufferRef[_handle.idx].m_swapChain.flags
			: s_ctx->m_init.reset
			;

		const uint32_t* palette = 0 != (surfaceFlags & BGFX_SWAP_CHAIN_SRGB_BACKBUFFER)
			? s_paletteLinear
			: s_paletteSrgb
			;

		for (;yy < _mem.m_height;)
		{
			Vertex*   vertex  = (Vertex  *)_blitter.m_vb->data;
			uint16_t* indices = (uint16_t*)_blitter.m_ib->data;
			uint32_t startVertex = 0;
			uint32_t numIndices  = 0;

			for (; yy < _mem.m_height && numIndices < kNumBatchIndices; ++yy)
			{
				xx = xx < _mem.m_width ? xx : 0;
				const TextVideoMem::MemSlot* line = &_mem.m_mem[yy*_mem.m_width+xx];

				for (; xx < _mem.m_width && numIndices < kNumBatchIndices; ++xx)
				{
					uint32_t ch = line->character;
					const uint8_t attr = line->attribute;

					if (ch > 0xff)
					{
						ch = 0;
					}

					if (0 != (ch|attr)
					&& (' ' != ch || 0 != (attr&0xf0) ) )
					{
						const uint32_t fg = palette[attr&0xf];
						const uint32_t bg = palette[(attr>>4)&0xf];

						const Vertex vert[4] =
						{
							{ (xx  )*fontWidth, (yy  )*fontHeight, 0.0f, fg, bg, (ch  )*8.0f*texelWidth, utop },
							{ (xx+1)*fontWidth, (yy  )*fontHeight, 0.0f, fg, bg, (ch+1)*8.0f*texelWidth, utop },
							{ (xx+1)*fontWidth, (yy+1)*fontHeight, 0.0f, fg, bg, (ch+1)*8.0f*texelWidth, ubottom },
							{ (xx  )*fontWidth, (yy+1)*fontHeight, 0.0f, fg, bg, (ch  )*8.0f*texelWidth, ubottom },
						};

						bx::memCopy(vertex, vert, sizeof(vert) );
						vertex += 4;

						indices[0] = uint16_t(startVertex+0);
						indices[1] = uint16_t(startVertex+1);
						indices[2] = uint16_t(startVertex+2);
						indices[3] = uint16_t(startVertex+2);
						indices[4] = uint16_t(startVertex+3);
						indices[5] = uint16_t(startVertex+0);

						startVertex += 4;
						indices += 6;

						numIndices += 6;
					}

					line++;
				}

				if (numIndices >= kNumBatchIndices)
				{
					break;
				}
			}

			_renderCtx->dbgTextRender(_blitter, numIndices);
		}

		_renderCtx->dbgTextRenderEnd(_blitter);
	}
#else
	void TextVideoMemBlitter::init(uint8_t /*_scale*/)
	{
	}

	void TextVideoMemBlitter::shutdown()
	{
	}

	void dbgTextSubmit(RendererContextI* /*_renderCtx*/, TextVideoMemBlitter& /*_blitter*/, const TextVideoMem& /*_mem*/)
	{
	}
#endif // BGFX_CONFIG_DEBUG_TEXT

	void ClearQuad::init()
	{
		BGFX_CHECK_API_THREAD();

		const RendererType::Enum rendererType = g_caps.rendererType;

		if (false
		||  RendererType::Direct3D11 == rendererType
		||  RendererType::OpenGL     == rendererType
		||  RendererType::OpenGLES   == rendererType
		||  RendererType::Metal      == rendererType
		||  RendererType::WebGPU     == rendererType
		   )
		{
			VertexLayout layout;
			layout
				.begin()
				.add(Attrib::Position, 2, AttribType::Float)
				.end();

			ShaderHandle vsh = createEmbeddedShader(s_embeddedShaders, g_caps.rendererType, "vs_clear");
			BX_ASSERT(isValid(vsh), "Failed to create clear quad embedded vertex shader \"vs_clear\"");

			for (uint32_t ii = 0, num = g_caps.limits.maxFBAttachments; ii < num; ++ii)
			{
				char name[32];
				bx::snprintf(name, BX_COUNTOF(name), "fs_clear%d", ii);
				ShaderHandle fsh = createEmbeddedShader(s_embeddedShaders, g_caps.rendererType, name);
				BX_ASSERT(isValid(fsh), "Failed to create clear quad embedded fragment shader \"%s\"", name);

				m_program[ii] = createProgram(vsh, fsh);
				BX_ASSERT(isValid(m_program[ii]), "Failed to create clear quad program.");
				destroy(fsh);
			}

			destroy(vsh);

			struct Vertex
			{
				float m_x;
				float m_y;
			};

			const uint16_t stride = layout.m_stride;
			const bgfx::Memory* mem = bgfx::alloc(4 * stride);
			Vertex* vertex = (Vertex*)mem->data;
			BX_ASSERT(stride == sizeof(Vertex), "Stride/Vertex mismatch (stride %d, sizeof(Vertex) %d)", stride, sizeof(Vertex));

			vertex->m_x = -1.0f;
			vertex->m_y = -1.0f;
			vertex++;
			vertex->m_x = 1.0f;
			vertex->m_y = -1.0f;
			vertex++;
			vertex->m_x = -1.0f;
			vertex->m_y = 1.0f;
			vertex++;
			vertex->m_x = 1.0f;
			vertex->m_y = 1.0f;

			m_layout = s_ctx->createVertexLayout(layout);
			m_vb     = s_ctx->createVertexBuffer(mem, layout, 0);
		}
	}

	void ClearQuad::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		for (uint32_t ii = 0, num = g_caps.limits.maxFBAttachments; ii < num; ++ii)
		{
			if (isValid(m_program[ii]) )
			{
				destroy(m_program[ii]);
				m_program[ii] = BGFX_INVALID_HANDLE;
			}
		}

		if (isValid(m_vb) )
		{
			s_ctx->destroyVertexBuffer(m_vb);
			m_vb = BGFX_INVALID_HANDLE;
		}

		if (isValid(m_layout) )
		{
			s_ctx->destroyVertexLayout(m_layout);
			m_layout = BGFX_INVALID_HANDLE;
		}
	}

#if BGFX_CONFIG_MIP_GEN_FALLBACK
	void MipGen::init()
	{
		BGFX_CHECK_API_THREAD();

		const RendererType::Enum rendererType = g_caps.rendererType;

		if (false
		||  RendererType::Direct3D12 == rendererType
		||  RendererType::WebGPU     == rendererType
		   )
		{
			static const char* cs_mipgen[] =
			{
				"cs_mipgen_pow2",
				"cs_mipgen_oddx",
				"cs_mipgen_oddy",
				"cs_mipgen_oddxy",
			};

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
			{
				ShaderHandle csh = createEmbeddedShader(s_embeddedShaders, g_caps.rendererType, cs_mipgen[ii]);
				BX_ASSERT(isValid(csh), "Failed to create mip generate embedded compute shader \"%s\"", cs_mipgen[ii]);

				if (isValid(csh) )
				{
					m_program[ii] = createProgram(csh, true);
					BX_ASSERT(isValid(m_program[ii]), "Failed to create mip generate program.");
				}
			}

			u_mipGen    = createUniform("bgfx_mipGen",    bgfx::UniformType::Vec4);
			s_texMipSrc = createUniform("bgfx_texMipSrc", bgfx::UniformType::Sampler);
		}
	}

	void MipGen::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
		{
			if (isValid(m_program[ii]) )
			{
				destroy(m_program[ii]);
				m_program[ii] = BGFX_INVALID_HANDLE;
			}
		}

		if (isValid(u_mipGen) )
		{
			destroy(u_mipGen);
			u_mipGen = BGFX_INVALID_HANDLE;
		}

		if (isValid(s_texMipSrc) )
		{
			destroy(s_texMipSrc);
			s_texMipSrc = BGFX_INVALID_HANDLE;
		}
	}
#else
	void MipGen::init()
	{
	}

	void MipGen::shutdown()
	{
	}
#endif // BGFX_CONFIG_MIP_GEN_FALLBACK

	BlitFallback* g_blitFallback = NULL;

#if BGFX_CONFIG_BLIT_FALLBACK
	void BlitFallback::init()
	{
		BGFX_CHECK_API_THREAD();

		const RendererType::Enum rendererType = g_caps.rendererType;

		if (false
		||  RendererType::Direct3D11 == rendererType
		||  RendererType::Direct3D12 == rendererType
		   )
		{
			static const char* cs_blit[] =
			{
				"cs_blit_texture_to_buffer",
				"cs_blit_buffer_to_texture",
				"cs_blit_texture_to_buffer_uint",
				"cs_blit_buffer_to_texture_uint",
			};

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
			{
				ShaderHandle csh = createEmbeddedShader(s_embeddedShaders, rendererType, cs_blit[ii]);
				BX_ASSERT(isValid(csh), "Failed to create blit embedded compute shader \"%s\"", cs_blit[ii]);

				if (isValid(csh) )
				{
					m_program[ii] = createProgram(csh, true);
					BX_ASSERT(isValid(m_program[ii]), "Failed to create blit program.");
				}
			}

			g_blitFallback = this;
		}
	}

	void BlitFallback::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		g_blitFallback = NULL;

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
		{
			if (isValid(m_program[ii]) )
			{
				destroy(m_program[ii]);
				m_program[ii] = BGFX_INVALID_HANDLE;
			}
		}
	}
#else
	void BlitFallback::init()
	{
	}

	void BlitFallback::shutdown()
	{
	}
#endif // BGFX_CONFIG_BLIT_FALLBACK

	DepthResolve* g_depthResolve = NULL;

	void DepthResolve::init()
	{
		BGFX_CHECK_API_THREAD();

		const RendererType::Enum rendererType = g_caps.rendererType;

		if (false
		||  RendererType::Direct3D11 == rendererType
		||  RendererType::Direct3D12 == rendererType
		||  RendererType::Vulkan     == rendererType
		||  RendererType::WebGPU     == rendererType
		   )
		{
			static const char* fs_resolve_depth[] =
			{
				"fs_resolve_depth",
				"fs_resolve_depth_array",
			};

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
			{
				ShaderHandle vsh = createEmbeddedShader(s_embeddedShaders, rendererType, "vs_resolve_depth");
				ShaderHandle fsh = createEmbeddedShader(s_embeddedShaders, rendererType, fs_resolve_depth[ii]);
				BX_ASSERT(isValid(vsh) && isValid(fsh), "Failed to create depth resolve embedded shader \"%s\"", fs_resolve_depth[ii]);

				m_program[ii] = createProgram(vsh, fsh, true);
				BX_ASSERT(isValid(m_program[ii]), "Failed to create depth resolve program.");
			}

			g_depthResolve = this;
		}
	}

	void DepthResolve::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		g_depthResolve = NULL;

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
		{
			if (isValid(m_program[ii]) )
			{
				destroy(m_program[ii]);
				m_program[ii] = BGFX_INVALID_HANDLE;
			}
		}
	}

	ColorResolve* g_colorResolve = NULL;

#if BGFX_CONFIG_COLOR_RESOLVE_FALLBACK
	void ColorResolve::init()
	{
		BGFX_CHECK_API_THREAD();

		const RendererType::Enum rendererType = g_caps.rendererType;

		if (RendererType::WebGPU == rendererType)
		{
			ShaderHandle vsh = createEmbeddedShader(s_embeddedShaders, rendererType, "vs_resolve_depth");
			ShaderHandle fsh = createEmbeddedShader(s_embeddedShaders, rendererType, "fs_resolve_color");
			BX_ASSERT(isValid(vsh) && isValid(fsh), "Failed to create color resolve embedded shader.");

			m_program = createProgram(vsh, fsh, true);
			BX_ASSERT(isValid(m_program), "Failed to create color resolve program.");

			g_colorResolve = this;
		}
	}

	void ColorResolve::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		g_colorResolve = NULL;

		if (isValid(m_program) )
		{
			destroy(m_program);
			m_program = BGFX_INVALID_HANDLE;
		}
	}
#else
	void ColorResolve::init()
	{
	}

	void ColorResolve::shutdown()
	{
	}
#endif // BGFX_CONFIG_COLOR_RESOLVE_FALLBACK

	DepthUpload* g_depthUpload = NULL;

#if BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK
	void DepthUpload::init()
	{
		BGFX_CHECK_API_THREAD();

		const RendererType::Enum rendererType = g_caps.rendererType;

		if (RendererType::WebGPU == rendererType)
		{
			ShaderHandle vsh = createEmbeddedShader(s_embeddedShaders, rendererType, "vs_resolve_depth");
			ShaderHandle fsh = createEmbeddedShader(s_embeddedShaders, rendererType, "fs_upload_depth");
			BX_ASSERT(isValid(vsh) && isValid(fsh), "Failed to create depth upload embedded shader.");

			m_program = createProgram(vsh, fsh, true);
			BX_ASSERT(isValid(m_program), "Failed to create depth upload program.");

			g_depthUpload = this;
		}
	}

	void DepthUpload::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		g_depthUpload = NULL;

		if (isValid(m_program) )
		{
			destroy(m_program);
			m_program = BGFX_INVALID_HANDLE;
		}
	}
#else
	void DepthUpload::init()
	{
	}

	void DepthUpload::shutdown()
	{
	}
#endif // BGFX_CONFIG_DEPTH_UPLOAD_FALLBACK

#if BGFX_CONFIG_VIDEO
	VideoDecode* g_videoDecode = NULL;

	void VideoDecode::init()
	{
		BGFX_CHECK_API_THREAD();

		switch (g_caps.rendererType)
		{
		case RendererType::Metal:
		case RendererType::Direct3D11:
		case RendererType::Direct3D12:
		case RendererType::Vulkan:
			break;

		default:
			return;
		}

		static const char* cs_yuv_to_rgb[] =
		{
			"cs_yuv_to_rgb",
			"cs_yuv_to_rgb_float",
			"cs_yuv_to_rgb_rgb10a2",
		};

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
		{
			ShaderHandle csh = createEmbeddedShader(s_embeddedShaders, g_caps.rendererType, cs_yuv_to_rgb[ii]);
			BX_ASSERT(isValid(csh), "Failed to create video decode embedded compute shader \"%s\".", cs_yuv_to_rgb[ii]);

			if (isValid(csh) )
			{
				m_program[ii] = createProgram(csh, true);
				BX_ASSERT(isValid(m_program[ii]), "Failed to create video decode program.");
			}
		}

		s_texY      = createUniform("bgfx_texY",      bgfx::UniformType::Sampler);
		s_texCbCr   = createUniform("bgfx_texCbCr",   bgfx::UniformType::Sampler);

		g_videoDecode = this;
	}

	void VideoDecode::shutdown()
	{
		BGFX_CHECK_API_THREAD();

		g_videoDecode = NULL;

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_program); ++ii)
		{
			if (isValid(m_program[ii]) )
			{
				destroy(m_program[ii]);
				m_program[ii] = BGFX_INVALID_HANDLE;
			}
		}

		if (isValid(s_texY) )
		{
			destroy(s_texY);
			s_texY = BGFX_INVALID_HANDLE;
		}

		if (isValid(s_texCbCr) )
		{
			destroy(s_texCbCr);
			s_texCbCr = BGFX_INVALID_HANDLE;
		}
	}
#else
	void VideoDecode::init()
	{
	}

	void VideoDecode::shutdown()
	{
	}
#endif // BGFX_CONFIG_VIDEO

	const char* s_uniformTypeName[] =
	{
		"sampler1",
		NULL,
		"vec4",
		"mat3",
		"mat4",
	};
	static_assert(UniformType::Count == BX_COUNTOF(s_uniformTypeName) );

	const char* getUniformTypeName(UniformType::Enum _enum)
	{
		BX_ASSERT(_enum < UniformType::Count, "%d < UniformType::Count %d", _enum, UniformType::Count);
		return s_uniformTypeName[_enum];
	}

	UniformType::Enum nameToUniformTypeEnum(const char* _name)
	{
		for (uint32_t ii = 0; ii < UniformType::Count; ++ii)
		{
			if (NULL != s_uniformTypeName[ii]
			&&  0 == bx::strCmp(_name, s_uniformTypeName[ii]) )
			{
				return UniformType::Enum(ii);
			}
		}

		return UniformType::Count;
	}

	static const char* s_predefinedName[PredefinedUniform::Count] =
	{
		"u_viewRect",
		"u_viewTexel",
		"u_view",
		"u_invView",
		"u_proj",
		"u_invProj",
		"u_viewProj",
		"u_invViewProj",
		"u_model",
		"u_modelView",
		"u_invModelView",
		"u_modelViewProj",
		"u_alphaRef4",
		"bgfx_indirectArgBase",
		"bgfx_numWorkGroups",
	};

	const char* getPredefinedUniformName(PredefinedUniform::Enum _enum)
	{
		return s_predefinedName[_enum];
	}

	PredefinedUniform::Enum nameToPredefinedUniformEnum(const bx::StringView& _name)
	{
		for (uint32_t ii = 0; ii < PredefinedUniform::Count; ++ii)
		{
			if (0 == bx::strCmp(_name, s_predefinedName[ii]) )
			{
				return PredefinedUniform::Enum(ii);
			}
		}

		return PredefinedUniform::Count;
	}

	void srtToMatrix4_x1(void* _dst, const void* _src)
	{
		      Matrix4* mtx = reinterpret_cast<  Matrix4*>(_dst);
		const     Srt* srt = reinterpret_cast<const Srt*>(_src);

		const float rx = srt->rotate[0];
		const float ry = srt->rotate[1];
		const float rz = srt->rotate[2];
		const float rw = srt->rotate[3];

		const float xx2 = 2.0f * rx * rx;
		const float yy2 = 2.0f * ry * ry;
		const float zz2 = 2.0f * rz * rz;
		const float yx2 = 2.0f * ry * rx;
		const float yz2 = 2.0f * ry * rz;
		const float yw2 = 2.0f * ry * rw;
		const float wz2 = 2.0f * rw * rz;
		const float wx2 = 2.0f * rw * rx;
		const float xz2 = 2.0f * rx * rz;

		const float sx = srt->scale[0];
		const float sy = srt->scale[1];
		const float sz = srt->scale[2];

		mtx->un.val[ 0] = (1.0f - yy2 - zz2)*sx;
		mtx->un.val[ 1] = (       yx2 + wz2)*sx;
		mtx->un.val[ 2] = (       xz2 - yw2)*sx;
		mtx->un.val[ 3] = 0.0f;

		mtx->un.val[ 4] = (       yx2 - wz2)*sy;
		mtx->un.val[ 5] = (1.0f - xx2 - zz2)*sy;
		mtx->un.val[ 6] = (       yz2 + wx2)*sy;
		mtx->un.val[ 7] = 0.0f;

		mtx->un.val[ 8] = (       xz2 + yw2)*sz;
		mtx->un.val[ 9] = (       yz2 - wx2)*sz;
		mtx->un.val[10] = (1.0f - xx2 - yy2)*sz;
		mtx->un.val[11] = 0.0f;

		const float tx = srt->translate[0];
		const float ty = srt->translate[1];
		const float tz = srt->translate[2];

		mtx->un.val[12] = tx;
		mtx->un.val[13] = ty;
		mtx->un.val[14] = tz;
		mtx->un.val[15] = 1.0f;
	}

	void transpose(void* _dst, uint32_t _dstStride, const void* _src, uint32_t _srcStride = sizeof(bx::simd128_t) )
	{
		      uint8_t* dst = reinterpret_cast<      uint8_t *>(_dst);
		const uint8_t* src = reinterpret_cast<const uint8_t *>(_src);

		using namespace bx;

		const simd128_t r0 = simd_ld<simd128_t>(src);
		src += _srcStride;

		const simd128_t r1 = simd_ld<simd128_t>(src);
		src += _srcStride;

		const simd128_t r2 = simd_ld<simd128_t>(src);
		src += _srcStride;

		const simd128_t r3 = simd_ld<simd128_t>(src);

		const simd128_t aibj = simd128_x32_shuf_xAyB(r0,   r2);   // aibj
		const simd128_t emfn = simd128_x32_shuf_xAyB(r1,   r3);   // emfn
		const simd128_t ckdl = simd128_x32_shuf_zCwD(r0,   r2);   // ckdl
		const simd128_t gohp = simd128_x32_shuf_zCwD(r1,   r3);   // gohp
		const simd128_t aeim = simd128_x32_shuf_xAyB(aibj, emfn); // aeim
		const simd128_t bfjn = simd128_x32_shuf_zCwD(aibj, emfn); // bfjn
		const simd128_t cgko = simd128_x32_shuf_xAyB(ckdl, gohp); // cgko
		const simd128_t dhlp = simd128_x32_shuf_zCwD(ckdl, gohp); // dhlp

		simd_st(dst, aeim);
		dst += _dstStride;

		simd_st(dst, bfjn);
		dst += _dstStride;

		simd_st(dst, cgko);
		dst += _dstStride;

		simd_st(dst, dhlp);
	}

	void srtToMatrix4_x4_Ref(void* _dst, const void* _src)
	{
		      uint8_t* dst = reinterpret_cast<      uint8_t*>(_dst);
		const uint8_t* src = reinterpret_cast<const uint8_t*>(_src);

		srtToMatrix4_x1(dst + 0*sizeof(Matrix4), src + 0*sizeof(Srt) );
		srtToMatrix4_x1(dst + 1*sizeof(Matrix4), src + 1*sizeof(Srt) );
		srtToMatrix4_x1(dst + 2*sizeof(Matrix4), src + 2*sizeof(Srt) );
		srtToMatrix4_x1(dst + 3*sizeof(Matrix4), src + 3*sizeof(Srt) );
	}

	void srtToMatrix4_x4_Simd(void* _dst, const void* _src)
	{
		using namespace bx;

		      simd128_t* dst = reinterpret_cast<      simd128_t*>(_dst);
		const simd128_t* src = reinterpret_cast<const simd128_t*>(_src);

		simd128_t rotate[4];
		simd128_t translate[4];
		simd128_t scale[4];

		transpose(rotate,    sizeof(simd128_t), src + 0, sizeof(Srt) );
		transpose(translate, sizeof(simd128_t), src + 1, sizeof(Srt) );
		transpose(scale,     sizeof(simd128_t), src + 2, sizeof(Srt) );

		const simd128_t rx    = simd_ld<simd128_t>(rotate + 0);
		const simd128_t ry    = simd_ld<simd128_t>(rotate + 1);
		const simd128_t rz    = simd_ld<simd128_t>(rotate + 2);
		const simd128_t rw    = simd_ld<simd128_t>(rotate + 3);

		const simd128_t tx    = simd_ld<simd128_t>(translate + 0);
		const simd128_t ty    = simd_ld<simd128_t>(translate + 1);
		const simd128_t tz    = simd_ld<simd128_t>(translate + 2);

		const simd128_t sx    = simd_ld<simd128_t>(scale + 0);
		const simd128_t sy    = simd_ld<simd128_t>(scale + 1);
		const simd128_t sz    = simd_ld<simd128_t>(scale + 2);

		const simd128_t zero  = simd_splat<simd128_t>(0.0f);
		const simd128_t one   = simd_splat<simd128_t>(1.0f);
		const simd128_t two   = simd_splat<simd128_t>(2.0f);

		const simd128_t xx    = simd_f32_mul(rx,    rx);
		const simd128_t xx2   = simd_f32_mul(two,   xx);
		const simd128_t yy    = simd_f32_mul(ry,    ry);
		const simd128_t yy2   = simd_f32_mul(two,   yy);
		const simd128_t zz    = simd_f32_mul(rz,    rz);
		const simd128_t zz2   = simd_f32_mul(two,   zz);
		const simd128_t yx    = simd_f32_mul(ry,    rx);
		const simd128_t yx2   = simd_f32_mul(two,   yx);
		const simd128_t yz    = simd_f32_mul(ry,    rz);
		const simd128_t yz2   = simd_f32_mul(two,   yz);
		const simd128_t yw    = simd_f32_mul(ry,    rw);
		const simd128_t yw2   = simd_f32_mul(two,   yw);
		const simd128_t wz    = simd_f32_mul(rw,    rz);
		const simd128_t wz2   = simd_f32_mul(two,   wz);
		const simd128_t wx    = simd_f32_mul(rw,    rx);
		const simd128_t wx2   = simd_f32_mul(two,   wx);
		const simd128_t xz    = simd_f32_mul(rx,    rz);
		const simd128_t xz2   = simd_f32_mul(two,   xz);
		const simd128_t t0x   = simd_f32_sub(one,   yy2);
		const simd128_t r0x   = simd_f32_sub(t0x,   zz2);
		const simd128_t r0y   = simd_f32_add(yx2,   wz2);
		const simd128_t r0z   = simd_f32_sub(xz2,   yw2);
		const simd128_t r1x   = simd_f32_sub(yx2,   wz2);
		const simd128_t omxx2 = simd_f32_sub(one,   xx2);
		const simd128_t r1y   = simd_f32_sub(omxx2, zz2);
		const simd128_t r1z   = simd_f32_add(yz2,   wx2);
		const simd128_t r2x   = simd_f32_add(xz2,   yw2);
		const simd128_t r2y   = simd_f32_sub(yz2,   wx2);
		const simd128_t r2z   = simd_f32_sub(omxx2, yy2);

		simd128_t tmp[4];
		tmp[0] = simd_f32_mul(r0x, sx);
		tmp[1] = simd_f32_mul(r0y, sx);
		tmp[2] = simd_f32_mul(r0z, sx);
		tmp[3] = zero;
		transpose(dst + 0, sizeof(Matrix4), tmp);

		tmp[0] = simd_f32_mul(r1x, sy);
		tmp[1] = simd_f32_mul(r1y, sy);
		tmp[2] = simd_f32_mul(r1z, sy);
		tmp[3] = zero;
		transpose(dst + 1, sizeof(Matrix4), tmp);

		tmp[0] = simd_f32_mul(r2x, sz);
		tmp[1] = simd_f32_mul(r2y, sz);
		tmp[2] = simd_f32_mul(r2z, sz);
		tmp[3] = zero;
		transpose(dst + 2, sizeof(Matrix4), tmp);

		tmp[0] = tx;
		tmp[1] = ty;
		tmp[2] = tz;
		tmp[3] = one;
		transpose(dst + 3, sizeof(Matrix4), tmp);
	}

	void srtToMatrix4(void* _dst, const void* _src, uint32_t _num)
	{
		      uint8_t* dst = reinterpret_cast<      uint8_t*>(_dst);
		const uint8_t* src = reinterpret_cast<const uint8_t*>(_src);

		if (!bx::isAligned(src, 16) )
		{
			for (uint32_t ii = 0, num = _num / 4; ii < num; ++ii)
			{
				srtToMatrix4_x4_Ref(dst, src);
				src += 4*sizeof(Srt);
				dst += 4*sizeof(Matrix4);
			}
		}
		else
		{
			for (uint32_t ii = 0, num = _num / 4; ii < num; ++ii)
			{
				srtToMatrix4_x4_Simd(dst, src);
				src += 4*sizeof(Srt);
				dst += 4*sizeof(Matrix4);
			}
		}

		for (uint32_t ii = 0, num = _num & 3; ii < num; ++ii)
		{
			srtToMatrix4_x1(dst, src);
			src += sizeof(Srt);
			dst += sizeof(Matrix4);
		}
	}

	void EncoderImpl::submit(ViewId _id, ProgramHandle _program, OcclusionQueryHandle _occlusionQuery, uint32_t _depth, uint8_t _flags)
	{
		if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_UNIFORM) )
		{
			m_uniformSet.clear();
		}

		if (BX_ENABLED(BGFX_CONFIG_DEBUG_OCCLUSION)
		&&  isValid(_occlusionQuery) )
		{
			BX_ASSERT(!m_occlusionQuerySet.contains(_occlusionQuery.idx)
				, "OcclusionQuery %d was already used for this frame."
				, _occlusionQuery.idx
				);
			m_occlusionQuerySet.tryAdd(_occlusionQuery.idx);
		}

		BX_ASSERT(m_draw.m_startMatrix + m_draw.m_numMatrices <= m_frame->m_frameCache.m_matrixCache.m_max+1
			, "Draw names %d matrices from %d, but the matrix cache only holds %d."
			, m_draw.m_numMatrices
			, m_draw.m_startMatrix
			, m_frame->m_frameCache.m_matrixCache.m_max+1
			);

		if (m_discard)
		{
			discard(_flags);
			return;
		}

		if (0 == m_draw.m_numVertices
		&&  0 == m_draw.m_numIndices
		&&  0 == m_dynamicMask)
		{
			discard(_flags);
			++m_numDropped;
			return;
		}

		const uint32_t renderItemIdx = bx::atomicFetchAndAddsat<uint32_t>(&m_frame->m_numRenderItems, 1, m_frame->m_maxDrawCalls);
		if (m_frame->m_maxDrawCalls <= renderItemIdx)
		{
			discard(_flags);
			++m_numDropped;
			return;
		}

		++m_numSubmitted;
		markViewUsed(_id, ViewStatsType::Draw);

		UniformBuffer* uniformBuffer = m_frame->m_uniformBuffer[m_uniformIdx];
		m_uniformEnd = uniformBuffer->getPos();

		m_key.m_program = isValid(_program)
			? _program
			: ProgramHandle{0}
			;

		m_key.m_view = _id;

		SortKey::Enum type;
		switch (s_ctx->m_view.get(_id).m_mode)
		{
		case ViewMode::Sequential:      m_key.m_seq   =     renderItemIdx; type = SortKey::SortSequence; break;
		case ViewMode::DepthAscending:  m_key.m_depth =            _depth; type = SortKey::SortDepth;    break;
		case ViewMode::DepthDescending: m_key.m_depth = UINT32_MAX-_depth; type = SortKey::SortDepth;    break;
		default:                        m_key.m_depth =            _depth; type = SortKey::SortProgram;  break;
		}

		uint64_t key = m_key.encodeDraw(type);

		m_frame->m_submitKeys[renderItemIdx] = key;

		m_draw.m_uniformIdx   = m_uniformIdx;
		m_draw.m_uniformBegin = m_uniformBegin;
		m_draw.m_uniformEnd   = m_uniformEnd;

		if (UINT32_MAX != m_draw.m_streamMask)
		{
			uint32_t numVertices = UINT32_MAX;
			for (bx::BitMaskToIndexIteratorT it(m_draw.m_streamMask); !it.isDone(); it.next() )
			{
				numVertices = bx::min(numVertices, m_numVertices[it.getIndex()]);
			}

			m_draw.m_numVertices = numVertices;
		}
		else
		{
			m_draw.m_numVertices = m_numVertices[0];
		}

		if (isValid(_occlusionQuery) )
		{
			m_draw.m_stateFlags |= BGFX_STATE_INTERNAL_OCCLUSION_QUERY;
			m_draw.m_occlusionQuery = _occlusionQuery;
		}

		m_draw.m_bindIdx = bindStateIndexCached();
		m_frame->m_renderItem[renderItemIdx].draw = m_draw;

		if (0 != m_bindTransient)
		{
			transientUse(_id);
		}

		if (0 != m_dynamicMask)
		{
			uint32_t numVertices = m_draw.m_numVertices;
			if (0 != (m_dynamicMask & kDynamicStreamMask) )
			{
				numVertices = UINT32_MAX;
				for (bx::BitMaskToIndexIteratorT it(m_draw.m_streamMask); !it.isDone(); it.next() )
				{
					const uint8_t   idx = it.getIndex();
					const uint32_t tmp0 = 0 != (m_dynamicMask & (UINT32_C(1)<<idx) )
						? m_dynamicNumVertices[idx]
						: m_numVertices[idx]
						;
					numVertices = bx::min(numVertices, tmp0);
				}
			}

			m_dynamicRef.item        = renderItemIdx;
			m_dynamicRef.mask        = m_dynamicMask;
			m_dynamicRef.numVertices = numVertices;
			m_dynamicBufferRefs.add(m_dynamicRef);
		}

		m_draw.clear(_flags);
		clearDynamic(_flags);
		clearBind(_flags);
		if (_flags & BGFX_DISCARD_STATE)
		{
			m_uniformBegin = m_uniformEnd;
		}
	}

	void EncoderImpl::dispatch(ViewId _id, ProgramHandle _handle, uint32_t _numX, uint32_t _numY, uint32_t _numZ, uint8_t _flags)
	{
		if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_UNIFORM) )
		{
			m_uniformSet.clear();
		}

		if (m_discard)
		{
			discard(_flags);
			return;
		}

		const uint32_t renderItemIdx = bx::atomicFetchAndAddsat<uint32_t>(&m_frame->m_numRenderItems, 1, m_frame->m_maxDrawCalls);
		if (m_frame->m_maxDrawCalls <= renderItemIdx)
		{
			discard(_flags);
			++m_numDropped;
			return;
		}

		++m_numSubmitted;
		markViewUsed(_id, ViewStatsType::Compute);

		UniformBuffer* uniformBuffer = m_frame->m_uniformBuffer[m_uniformIdx];
		m_uniformEnd = uniformBuffer->getPos();

		m_compute.m_startMatrix = m_draw.m_startMatrix;
		m_compute.m_numMatrices = m_draw.m_numMatrices;
		m_compute.m_startIndex  = m_draw.m_startIndex;
		m_compute.m_numX   = bx::max(_numX, 1u);
		m_compute.m_numY   = bx::max(_numY, 1u);
		m_compute.m_numZ   = bx::max(_numZ, 1u);

		m_key.m_program = _handle;
		m_key.m_depth   = 0;
		m_key.m_view    = _id;
		m_key.m_seq     = renderItemIdx;

		uint64_t key = m_key.encodeCompute();
		m_frame->m_submitKeys[renderItemIdx] = key;

		m_compute.m_uniformIdx   = m_uniformIdx;
		m_compute.m_uniformBegin = m_uniformBegin;
		m_compute.m_uniformEnd   = m_uniformEnd;
		m_compute.m_bindIdx = bindStateIndexCached();
		m_frame->m_renderItem[renderItemIdx].compute = m_compute;

		if (0 != m_bindTransient)
		{
			transientUse(_id);
		}

		if (0 != (m_dynamicMask & kDynamicIndexBit) )
		{
			DynamicBufferRef ref = m_dynamicRef;
			ref.item = renderItemIdx;
			ref.mask = kDynamicComputeBit;
			m_dynamicBufferRefs.add(ref);
		}

		m_compute.clear(_flags);
		clearBind(_flags);
		m_uniformBegin = m_uniformEnd;
	}

	void EncoderImpl::blit(ViewId _id, const BlitItem& _blit)
	{
		const uint32_t blitItemIdx = bx::atomicFetchAndAddsat<uint32_t>(&m_frame->m_numBlitItems, 1, BGFX_CONFIG_MAX_BLIT_ITEMS);

		BX_WARN(blitItemIdx < BGFX_CONFIG_MAX_BLIT_ITEMS
			, "Exceeded number of available blit items per frame. BGFX_CONFIG_MAX_BLIT_ITEMS is %d. Skipping blit."
			, BGFX_CONFIG_MAX_BLIT_ITEMS
			);

		if (blitItemIdx >= BGFX_CONFIG_MAX_BLIT_ITEMS)
		{
			return;
		}

		markViewUsed(_id, ViewStatsType::Blit);

		BlitItem& bi = m_frame->m_blitItem[blitItemIdx];
		bi = _blit;
		bi.m_view = _id;
	}

	static void remapSortKeys(uint32_t _begin, uint32_t _end, void* _userData)
	{
		Frame& frame = *(Frame*)_userData;
		const FrameArenaT<uint64_t, kDrawCallBlock>& submitKeys = frame.m_submitKeys;

		for (uint32_t ii = _begin; ii < _end; ++ii)
		{
			frame.m_sortKeys[ii]   = SortKey::remapView(submitKeys[ii], frame.m_viewOrder);
			frame.m_sortValues[ii] = RenderItemCount(ii);
		}
	}

	void Frame::sort()
	{
		BGFX_PROFILER_SCOPE("bgfx/Sort", kColorSubmit);

		for (uint32_t ii = 0, num = m_numUsedViews; ii < num; ++ii)
		{
			View& view = m_view[ii];
			Rect rect(0, 0, uint16_t(m_mainSwapChain.width), uint16_t(m_mainSwapChain.height) );

			if (isValid(view.m_fbh) )
			{
				const FrameBufferRef& fbr = s_ctx->m_frameBufferRef[view.m_fbh.idx];
				const BackbufferRatio::Enum bbRatio = fbr.m_window
					? BackbufferRatio::Count
					: BackbufferRatio::Enum(s_ctx->m_textureRef[fbr.un.m_th[0].idx].m_bbRatio)
					;

				if (BackbufferRatio::Count != bbRatio)
				{
					getTextureSizeFromRatio(bbRatio, rect.m_width, rect.m_height);
				}
				else
				{
					rect.m_width  = fbr.m_width;
					rect.m_height = fbr.m_height;
				}
			}

			view.m_clippedRect = view.m_rect;
			view.m_clippedRect.intersect(rect);

			if (!view.m_scissor.isZero() )
			{
				view.m_scissor.intersect(rect);
			}
		}

		m_viewOrder[BGFX_CONFIG_MAX_VIEWS] = UINT16_MAX;

		reserveSortKeys(m_numRenderItems);

		parallelFor(m_numRenderItems, 16384, remapSortKeys, this);

		s_ctx->reserveTemp(bx::max(
			  m_numRenderItems
			, m_numRenderBinds
			, m_numBlitItems
			, m_uniformCacheFrame.m_numItems
			) );

		bx::radixSort(m_sortKeys, s_ctx->m_tempKeys, m_sortValues, s_ctx->m_tempValues, m_numRenderItems);

		reserveBlitKeys(m_numBlitItems);

		for (uint32_t ii = 0, num = m_numBlitItems; ii < num; ++ii)
		{
			BlitKey key;
			key.m_view = m_viewOrder[m_blitItem[ii].m_view];
			key.m_item = bx::narrowCast<uint16_t>(ii);
			m_blitKeys[ii] = key.encode();
		}

		bx::radixSort(m_blitKeys, (uint32_t*)s_ctx->m_tempKeys, m_numBlitItems);

		m_uniformCacheFrame.sort(m_viewOrder, s_ctx->m_tempKeys);

		dedupBind();
	}

	void Frame::dedupBind()
	{
		if (!m_needBindDedup)
		{
			return;
		}

		BGFX_PROFILER_SCOPE("bgfx/DedupBind", kColorSubmit);

		Context::BindHashMap& bindHashMap = s_ctx->m_renderBindHashMap;
		bindHashMap.clear();

		RenderItemCount* remap = s_ctx->m_tempValues;

		uint32_t numUnique = 0;
		for (uint32_t ii = 0, num = m_numRenderBinds; ii < num; ++ii)
		{
			const RenderBind& renderBind = m_renderBind[ii];
			const uint32_t hash = hashBindings(renderBind.m_bind);

			const uint32_t* found = bindHashMap.find(hash);

			if (NULL != found
			&&   0 == bx::memCmp(renderBind.m_bind, m_renderBind[*found].m_bind, sizeof(renderBind.m_bind) ) )
			{
				remap[ii] = RenderItemCount(*found);
			}
			else
			{
				if (numUnique != ii)
				{
					m_renderBind[numUnique] = renderBind;
				}

				bindHashMap.tryAdd(hash, numUnique);
				remap[ii] = RenderItemCount(numUnique);
				++numUnique;
			}
		}

		m_numRenderBinds = numUnique;

		for (uint32_t ii = 0, num = m_numRenderItems; ii < num; ++ii)
		{
			const bool  isCompute = 0 == (m_sortKeys[ii] & kSortKeyDrawBit);
			RenderItem& item      = m_renderItem[m_sortValues[ii] ];

			if (isCompute)
			{
				item.compute.m_bindIdx = remap[item.compute.m_bindIdx];
			}
			else
			{
				item.draw.m_bindIdx = remap[item.draw.m_bindIdx];
			}
		}
	}

	RenderFrame::Enum renderFrame(int32_t _msecs)
	{
		if constexpr (BX_ENABLED(BGFX_CONFIG_MULTITHREADED) )
		{
			if (s_renderFrameCalled)
			{
				BGFX_CHECK_RENDER_THREAD();
			}

			if (NULL == s_ctx)
			{
				s_renderFrameCalled = true;
				s_threadIndex = ~BGFX_API_THREAD_MAGIC;
				return RenderFrame::NoContext;
			}

			int32_t msecs = -1 == _msecs
				? BGFX_CONFIG_API_SEMAPHORE_TIMEOUT
				: _msecs
				;
			RenderFrame::Enum result = s_ctx->renderFrame(msecs);
			if (RenderFrame::Exiting == result)
			{
				Context* ctx = s_ctx;
				ctx->apiSemWait();
				s_ctx = NULL;
				ctx->renderSemPost();
			}

			return result;
		}
		else
		{
			BX_ASSERT(false, "This call only makes sense if used with multi-threaded renderer.");
			return RenderFrame::NoContext;
		}
	}

	const uint32_t g_uniformTypeSize[] =
	{
		sizeof(int32_t),
		0,
		4*sizeof(float),
		3*3*sizeof(float),
		4*4*sizeof(float),
		1,
	};
	static_assert(UniformType::Count+1 == BX_COUNTOF(g_uniformTypeSize), "Must match UniformType::Enum!");

	void UniformBuffer::writeUniform(UniformType::Enum _type, uint16_t _loc, const void* _value, uint16_t _num)
	{
		const uint32_t opcode = encodeOpcode(uint8_t(_type), _loc, _num, true);
		write(opcode);
		write(_value, g_uniformTypeSize[_type]*_num);
	}

	void UniformBuffer::writeUniformRef(UniformType::Enum _type, uint16_t _loc, const void* _ptr, uint16_t _num)
	{
		const uint32_t opcode = encodeOpcode(uint8_t(_type) | kUniformRefBit, _loc, _num, true);
		write(opcode);
		write(&_ptr, sizeof(_ptr) );
	}

	void UniformBuffer::writeUniformHandle(uint8_t _type, uint16_t _loc, UniformHandle _handle, uint16_t _num)
	{
		const uint32_t opcode = encodeOpcode(_type, _loc, _num, false);
		write(opcode);
		write(&_handle, sizeof(UniformHandle) );
	}

	void UniformBuffer::writeMarker(const bx::StringView& _name)
	{
		const uint16_t num = bx::narrowCast<uint16_t>(_name.getLength()+1);
		const uint32_t opcode = encodeOpcode(bgfx::UniformType::Count, 0, num, true);
		write(opcode);
		write(_name.getPtr(), num-1);
		const char zero = '\0';
		write(&zero, 1);
	}

	struct CapsFlags
	{
		uint64_t m_flag;
		const char* m_str;
	};

	static const CapsFlags s_capsFlags[] =
	{
#define CAPS_FLAGS(_x) { _x, #_x }
		CAPS_FLAGS(BGFX_CAPS_BLEND_INDEPENDENT),
		CAPS_FLAGS(BGFX_CAPS_COMPUTE),
		CAPS_FLAGS(BGFX_CAPS_CONSERVATIVE_RASTER),
		CAPS_FLAGS(BGFX_CAPS_DRAW_INDIRECT),
		CAPS_FLAGS(BGFX_CAPS_FRAGMENT_ORDERING),
		CAPS_FLAGS(BGFX_CAPS_GRAPHICS_DEBUGGER),
		CAPS_FLAGS(BGFX_CAPS_HDR10),
		CAPS_FLAGS(BGFX_CAPS_IMAGE_RW),
		CAPS_FLAGS(BGFX_CAPS_INDEX32),
		CAPS_FLAGS(BGFX_CAPS_LOW_LATENCY),
		CAPS_FLAGS(BGFX_CAPS_PRIMITIVE_ID),
		CAPS_FLAGS(BGFX_CAPS_RENDERER_MULTITHREADED),
		CAPS_FLAGS(BGFX_CAPS_SHADER_F16),
		CAPS_FLAGS(BGFX_CAPS_SWAP_CHAIN),
		CAPS_FLAGS(BGFX_CAPS_TEXTURE_ALIASING),
		CAPS_FLAGS(BGFX_CAPS_TEXTURE_CUBE_ARRAY),
		CAPS_FLAGS(BGFX_CAPS_TEXTURE_DIRECT_ACCESS),
		CAPS_FLAGS(BGFX_CAPS_TEXTURE_EXTERNAL),
		CAPS_FLAGS(BGFX_CAPS_TEXTURE_EXTERNAL_SHARED),
		CAPS_FLAGS(BGFX_CAPS_TRANSPARENT_BACKBUFFER),
		CAPS_FLAGS(BGFX_CAPS_VARIABLE_RATE_SHADING),
		CAPS_FLAGS(BGFX_CAPS_VERTEX_ATTRIB_UINT10),
		CAPS_FLAGS(BGFX_CAPS_VIDEO_DECODE),
		CAPS_FLAGS(BGFX_CAPS_VIEWPORT_LAYER_ARRAY),
#undef CAPS_FLAGS
	};

	static void dumpCaps()
	{
		BX_TRACE("");

		if (0 < g_caps.numGPUs)
		{
			BX_TRACE("Detected GPUs (%d):", g_caps.numGPUs);
			BX_TRACE("\t +----------------   Index");
			BX_TRACE("\t |  +-------------   Device ID");
			BX_TRACE("\t |  |    +--------   Vendor ID");
			for (uint32_t ii = 0; ii < g_caps.numGPUs; ++ii)
			{
				const Caps::GPU& gpu = g_caps.gpu[ii];
				BX_UNUSED(gpu);

				BX_TRACE("\t %d: %04x %04x"
					, ii
					, gpu.deviceId
					, gpu.vendorId
					);
			}

			BX_TRACE("");
		}

		BX_TRACE("GPU device, Device ID: %04x, Vendor ID: %04x", g_caps.deviceId, g_caps.vendorId);
		BX_TRACE("");

		RendererType::Enum renderers[RendererType::Count];
		uint8_t num = getSupportedRenderers(BX_COUNTOF(renderers), renderers);

		BX_TRACE("Supported renderer backends (%d):", num);
		for (uint32_t ii = 0; ii < num; ++ii)
		{
			BX_TRACE("\t - %s", getRendererName(renderers[ii]) );
		}

		BX_TRACE("");
		BX_TRACE("Sort key masks:");
		BX_TRACE("\t   View     %016" PRIx64, kSortKeyViewMask);
		BX_TRACE("\t   Draw bit %016" PRIx64, kSortKeyDrawBit);

		BX_TRACE("");
		BX_TRACE("\tD  Type     %016" PRIx64, kSortKeyDrawTypeMask);

		BX_TRACE("");
		BX_TRACE("\tD0 Blend    %016" PRIx64, kSortKeyDraw0BlendMask);
		BX_TRACE("\tD0 Program  %016" PRIx64, kSortKeyDraw0ProgramMask);
		BX_TRACE("\tD0 Depth    %016" PRIx64, kSortKeyDraw0DepthMask);

		BX_TRACE("");
		BX_TRACE("\tD1 Depth    %016" PRIx64, kSortKeyDraw1DepthMask);
		BX_TRACE("\tD1 Blend    %016" PRIx64, kSortKeyDraw1BlendMask);
		BX_TRACE("\tD1 Program  %016" PRIx64, kSortKeyDraw1ProgramMask);

		BX_TRACE("");
		BX_TRACE("\tD2 Seq      %016" PRIx64, kSortKeyDraw2SeqMask);
		BX_TRACE("\tD2 Blend    %016" PRIx64, kSortKeyDraw2BlendMask);
		BX_TRACE("\tD2 Program  %016" PRIx64, kSortKeyDraw2ProgramMask);

		BX_TRACE("");
		BX_TRACE("\t C Seq      %016" PRIx64, kSortKeyComputeSeqMask);
		BX_TRACE("\t C Program  %016" PRIx64, kSortKeyComputeProgramMask);

		BX_TRACE("");
		BX_TRACE("Blit key masks:");
		BX_TRACE("\tView   %08" PRIx32, BlitKey::kViewMask);
		BX_TRACE("\tItem   %08" PRIx32, BlitKey::kItemMask);

		BX_TRACE("");
		BX_TRACE("Uniform cache key masks:");
		BX_TRACE("\tView   %016" PRIx64, UniformCacheKey::kViewMask);
		BX_TRACE("\tHandle %016" PRIx64, UniformCacheKey::kHandleMask);
		BX_TRACE("\tOffset %016" PRIx64, UniformCacheKey::kOffsetMask);
		BX_TRACE("\tSize   %016" PRIx64, UniformCacheKey::kSizeMask);

		BX_TRACE("");
		BX_TRACE("Capabilities (renderer %s, vendor 0x%04x, device 0x%04x):"
				, s_ctx->m_renderCtx->getRendererName()
				, g_caps.vendorId
				, g_caps.deviceId
				);
		for (uint32_t ii = 0; ii < BX_COUNTOF(s_capsFlags); ++ii)
		{
			BX_TRACE("\t[%c] %s"
				, 0 != (g_caps.supported & s_capsFlags[ii].m_flag) ? 'x' : ' '
				, s_capsFlags[ii].m_str
				);
		}
		BX_UNUSED(s_capsFlags);

		BX_TRACE("");
		BX_TRACE("Limits:");
#define LIMITS(_x) BX_TRACE("\t%-24s%10d", #_x, g_caps.limits._x)
		LIMITS(maxDrawCalls);
		LIMITS(maxBlits);
		LIMITS(maxTextureSize);
		LIMITS(maxTextureLayers);
		LIMITS(maxViews);
		LIMITS(maxFrameBuffers);
		LIMITS(maxFBAttachments);
		LIMITS(maxPrograms);
		LIMITS(maxShaders);
		LIMITS(maxTextures);
		LIMITS(maxTextureSamplers);
		LIMITS(maxComputeBindings);
		LIMITS(maxVertexLayouts);
		LIMITS(maxVertexStreams);
		LIMITS(maxVertexAttributes);
		LIMITS(maxInstanceData);
		LIMITS(maxIndexBuffers);
		LIMITS(maxVertexBuffers);
		LIMITS(maxDynamicIndexBuffers);
		LIMITS(maxDynamicVertexBuffers);
		LIMITS(maxUniforms);
		LIMITS(maxOcclusionQueries);
		LIMITS(maxEncoders);
		LIMITS(minResourceCbSize);
		LIMITS(minTransientVbSize);
		LIMITS(minTransientIbSize);
		LIMITS(minUniformBufferSize);
		LIMITS(minUniformCacheSize);
		LIMITS(blitRowPitchAlign);
		LIMITS(blitOffsetAlign);
#undef LIMITS

		BX_TRACE("");
		BX_TRACE("Supported texture formats:");
		BX_TRACE("\t +--------------------   2D: x = supported / * = emulated");
		BX_TRACE("\t |+-------------------   2D: sRGB format");
		BX_TRACE("\t ||+------------------   3D: x = supported / * = emulated");
		BX_TRACE("\t |||+-----------------   3D: sRGB format");
		BX_TRACE("\t ||||+---------------- Cube: x = supported / * = emulated");
		BX_TRACE("\t |||||+--------------- Cube: sRGB format");
		BX_TRACE("\t ||||||+-------------- Vertex format");
		BX_TRACE("\t |||||||+------------- Image: i = read-write / r = read / w = write");
		BX_TRACE("\t ||||||||+------------ Framebuffer");
		BX_TRACE("\t |||||||||+----------- MSAA framebuffer: 2 = 2x samples");
		BX_TRACE("\t ||||||||||+---------- MSAA framebuffer: 4 = 4x samples");
		BX_TRACE("\t |||||||||||+--------- MSAA framebuffer: 8 = 8x samples");
		BX_TRACE("\t ||||||||||||+-------- MSAA framebuffer: G = 16x samples");
		BX_TRACE("\t |||||||||||||+------- MSAA texture");
		BX_TRACE("\t ||||||||||||||+------ Auto-generated mips");
		BX_TRACE("\t |||||||||||||||+----- Back-buffer");
		BX_TRACE("\t ||||||||||||||||  +-- name");
		for (uint32_t ii = 0; ii < TextureFormat::Count; ++ii)
		{
			if (TextureFormat::Unknown != ii
			&&  TextureFormat::UnknownDepth != ii)
			{
				uint32_t flags = g_caps.formats[ii];
				BX_TRACE("\t[%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c] %s"
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_2D                   ? 'x'
					:  flags & BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED          ? '*' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB              ? 'l' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_3D                   ? 'x'
					:  flags & BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED          ? '*' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB              ? 'l' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_CUBE                 ? 'x'
					:  flags & BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED        ? '*' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB            ? 'l' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_VERTEX               ? 'v' : ' '
					, (flags & BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ) &&
					  (flags & BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE)         ? 'i'
					:  flags & BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ           ? 'r'
					:  flags & BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE          ? 'w' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER          ? 'f' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2  ? '2' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X4  ? '4' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X8  ? '8' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X16 ? 'G' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_MSAA                 ? 'm' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN          ? 'M' : ' '
					,  flags & BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER           ? 'b' : ' '
					, getName(TextureFormat::Enum(ii) )
					);
				BX_UNUSED(flags);
			}
		}

		BX_TRACE("");
		BX_TRACE("Supported video decode codecs:");
		BX_TRACE("\t +----- 8-bit sample depth");
		BX_TRACE("\t |+---- 10-bit sample depth");
		BX_TRACE("\t ||+--- 12-bit sample depth");
		BX_TRACE("\t |||+-- 4:2:0 chroma subsampling");
		BX_TRACE("\t ||||+- 4:2:2 chroma subsampling");
		BX_TRACE("\t |||||+ 4:4:4 chroma subsampling");
		BX_TRACE("\t ||||||  +-- name");
		static const char* s_videoCodecName[] =
		{
			"H264",
			"H265",
			"AV1",
			"VP9",
		};
		static_assert(BX_COUNTOF(s_videoCodecName) == VideoCodec::Count);
		for (uint32_t ii = 0; ii < VideoCodec::Count; ++ii)
		{
			uint32_t flags = g_caps.codecs[ii];
			BX_TRACE("\t[%c%c%c%c%c%c] %s"
				, flags & BGFX_CAPS_VIDEO_CODEC_BIT_8      ? '8' : ' '
				, flags & BGFX_CAPS_VIDEO_CODEC_BIT_10     ? 'a' : ' '
				, flags & BGFX_CAPS_VIDEO_CODEC_BIT_12     ? 'c' : ' '
				, flags & BGFX_CAPS_VIDEO_CODEC_CHROMA_420 ? '0' : ' '
				, flags & BGFX_CAPS_VIDEO_CODEC_CHROMA_422 ? '2' : ' '
				, flags & BGFX_CAPS_VIDEO_CODEC_CHROMA_444 ? '4' : ' '
				, s_videoCodecName[ii]
				);
			BX_UNUSED(flags);
		}

		BX_TRACE("");
		BX_TRACE("Supported swap chain color spaces:");
		for (uint32_t ii = 0; ii < ColorSpace::Count; ++ii)
		{
			BX_TRACE("\t[%c] %s"
				, g_caps.colorSpace[ii] ? 'x' : ' '
				, getName(ColorSpace::Enum(ii) )
				);
		}

		BX_TRACE("");
		BX_TRACE("NDC depth [%d, 1], origin %s left."
			, g_caps.homogeneousDepth ? -1 : 0
			, g_caps.originBottomLeft ? "bottom" : "top"
			);

		BX_TRACE("");
	}

	void dump(const SwapChain& _swapChain, uint32_t _reset)
	{
		const uint32_t reset = _reset;
		const uint32_t flags = _swapChain.flags;
		const uint32_t msaa  = (flags&BGFX_SWAP_CHAIN_MSAA_MASK)>>BGFX_SWAP_CHAIN_MSAA_SHIFT;
		BX_UNUSED(reset, flags, msaa);

		BX_TRACE("Reset back-buffer swap chain:");
		BX_TRACE("\t%dx%d, formatColor: %s, colorSpace: %s, formatDepthStencil: %s, numBackBuffers: %d, maxFrameLatency: %d"
			, _swapChain.width
			, _swapChain.height
			, TextureFormat::Count == _swapChain.formatColor
				? "*default*"
				: bimg::getName(bimg::TextureFormat::Enum(_swapChain.formatColor) )
			, getName(_swapChain.colorSpace)
			, TextureFormat::Count == _swapChain.formatDepthStencil
				? "*default*"
				: bimg::getName(bimg::TextureFormat::Enum(_swapChain.formatDepthStencil) )
			, _swapChain.numBackBuffers
			, _swapChain.maxFrameLatency
			);

		BX_TRACE("\t[%c] MSAAx%d",                 0 != msaa                                             ? 'x' : ' ', 1<<msaa);
		BX_TRACE("\t[%c] Fullscreen",              0 != (flags & BGFX_SWAP_CHAIN_FULLSCREEN)             ? 'x' : ' ');
		BX_TRACE("\t[%c] sRGB Back Buffer",        0 != (flags & BGFX_SWAP_CHAIN_SRGB_BACKBUFFER)        ? 'x' : ' ');
		BX_TRACE("\t[%c] Transparent Back Buffer", 0 != (flags & BGFX_SWAP_CHAIN_TRANSPARENT_BACKBUFFER) ? 'x' : ' ');
		BX_TRACE("\t[%c] HDR10",                   0 != (flags & BGFX_SWAP_CHAIN_HDR10)                  ? 'x' : ' ');
		BX_TRACE("\t[%c] Hi-DPI",                  0 != (flags & BGFX_SWAP_CHAIN_HIDPI)                  ? 'x' : ' ');

		BX_TRACE("\t[%c] V-sync",                  0 != (reset & BGFX_RESET_VSYNC)                       ? 'x' : ' ');
		BX_TRACE("\t[%c] Max Anisotropy",          0 != (reset & BGFX_RESET_MAXANISOTROPY)               ? 'x' : ' ');
		BX_TRACE("\t[%c] Capture",                 0 != (reset & BGFX_RESET_CAPTURE)                     ? 'x' : ' ');
		BX_TRACE("\t[%c] Flush After Render",      0 != (reset & BGFX_RESET_FLUSH_AFTER_RENDER)          ? 'x' : ' ');
		BX_TRACE("\t[%c] Flip After Render",       0 != (reset & BGFX_RESET_FLIP_AFTER_RENDER)           ? 'x' : ' ');
		BX_TRACE("\t[%c] Suspend",                 0 != (reset & BGFX_RESET_SUSPEND)                     ? 'x' : ' ');
		BX_TRACE("\t[%c] Low Latency",             0 != (reset & BGFX_RESET_LOW_LATENCY_MASK)            ? 'x' : ' ');
		BX_TRACE("\t[%c] Low Latency Boost",       0 != (reset & BGFX_RESET_LOW_LATENCY_BOOST)           ? 'x' : ' ');
	}

	TextureFormat::Enum getViableTextureFormat(const bimg::ImageContainer& _imageContainer)
	{
		const uint32_t formatCaps = g_caps.formats[_imageContainer.m_format];
		bool convert = 0 == formatCaps;

		if (_imageContainer.m_cubeMap)
		{
			convert |= 0 == (formatCaps & BGFX_CAPS_FORMAT_TEXTURE_CUBE)
					&& 0 != (formatCaps & BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED)
					;
		}
		else if (isVolume(_imageContainer) )
		{
			convert |= 0 == (formatCaps & BGFX_CAPS_FORMAT_TEXTURE_3D)
					&& 0 != (formatCaps & BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED)
					;
		}
		else
		{
			convert |= 0 == (formatCaps & BGFX_CAPS_FORMAT_TEXTURE_2D)
					&& 0 != (formatCaps & BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED)
					;
		}

		if (convert)
		{
			if (bimg::isDepth(bimg::TextureFormat::Enum(_imageContainer.m_format) ) )
			{
				const bool stencil = 0 != bimg::getBlockInfo(bimg::TextureFormat::Enum(_imageContainer.m_format) ).stencilBits;

				const TextureFormat::Enum preferred[] =
				{
					stencil ? TextureFormat::D32FS8 : TextureFormat::D32F,
					stencil ? TextureFormat::D24S8  : TextureFormat::D16,
				};

				for (uint32_t ii = 0; ii < BX_COUNTOF(preferred); ++ii)
				{
					if (0 != g_caps.formats[preferred[ii]])
					{
						return preferred[ii];
					}
				}
			}

			return TextureFormat::BGRA8;
		}

		return TextureFormat::Enum(_imageContainer.m_format);
	}

	typedef void (*ImageDecodeFn)(bx::AllocatorI*, void*, const void*, uint32_t, uint32_t, uint32_t, bimg::TextureFormat::Enum);

	static void imageDecodeSlices(ImageDecodeFn _fn, void* _dst, const void* _src, uint32_t _width, uint32_t _height, uint32_t _depth, uint32_t _dstPitch, uint32_t _dstSlicePitch, bimg::TextureFormat::Enum _srcFormat)
	{
		const uint32_t srcSlicePitch = uint32_t(bimg::imageGetSize(NULL, _width, _height, 1, false, false, 1, _srcFormat) );

		uint8_t*       dst = (uint8_t*)_dst;
		const uint8_t* src = (const uint8_t*)_src;

		for (uint32_t zz = 0; zz < _depth; ++zz)
		{
			_fn(g_allocator, dst, src, _width, _height, _dstPitch, _srcFormat);

			dst += _dstSlicePitch;
			src += srcSlicePitch;
		}
	}

	void imageDecodeToBgra8(void* _dst, const void* _src, uint32_t _width, uint32_t _height, uint32_t _depth, uint32_t _dstPitch, uint32_t _dstSlicePitch, bimg::TextureFormat::Enum _srcFormat)
	{
		imageDecodeSlices(bimg::imageDecodeToBgra8, _dst, _src, _width, _height, _depth, _dstPitch, _dstSlicePitch, _srcFormat);
	}

	void imageDecodeToRgba8(void* _dst, const void* _src, uint32_t _width, uint32_t _height, uint32_t _depth, uint32_t _dstPitch, uint32_t _dstSlicePitch, bimg::TextureFormat::Enum _srcFormat)
	{
		imageDecodeSlices(bimg::imageDecodeToRgba8, _dst, _src, _width, _height, _depth, _dstPitch, _dstSlicePitch, _srcFormat);
	}

	const char* getName(TextureFormat::Enum _fmt)
	{
		return bimg::getName(bimg::TextureFormat::Enum(_fmt));
	}

	static const char* s_colorSpaceName[] =
	{
		"sRGB",
		"Display P3",
		"scRGB",
		"BT.2100 PQ",
		"BT.2100 HLG",
		"*default*",
	};
	static_assert(BX_COUNTOF(s_colorSpaceName) == ColorSpace::Count+1);

	const char* getName(ColorSpace::Enum _colorSpace)
	{
		return s_colorSpaceName[bx::min<uint32_t>(_colorSpace, ColorSpace::Count)];
	}

	const char* getName(UniformHandle _handle)
	{
		return getUniformRef(_handle).m_name.getCPtr();
	}

	const UniformRef& getUniformRef(UniformHandle _handle)
	{
		return s_ctx->m_uniformRef[_handle.idx];
	}

	const char* getName(ShaderHandle _handle)
	{
		return s_ctx->m_shaderRef[_handle.idx].m_name.getCPtr();
	}

	static const char* s_topologyName[] =
	{
		"Triangles",
		"TriStrip",
		"Lines",
		"LineStrip",
		"Points",
	};
	static_assert(Topology::Count == BX_COUNTOF(s_topologyName) );

	const char* getName(Topology::Enum _topology)
	{
		return s_topologyName[bx::min(_topology, Topology::PointList)];
	}

	const char* getShaderTypeName(uint32_t _magic)
	{
		if (isShaderType(_magic, 'C') )
		{
			return "Compute";
		}
		else if (isShaderType(_magic, 'F') )
		{
			return "Fragment";
		}
		else if (isShaderType(_magic, 'V') )
		{
			return "Vertex";
		}

		BX_ASSERT(false, "Invalid shader type!");

		return NULL;
	}

	static TextureFormat::Enum s_emulatedFormats[] =
	{
		TextureFormat::BC1,
		TextureFormat::BC2,
		TextureFormat::BC3,
		TextureFormat::BC4,
		TextureFormat::BC5,
		TextureFormat::ETC1,
		TextureFormat::ETC2,
		TextureFormat::ETC2A,
		TextureFormat::ETC2A1,
		TextureFormat::PTC12,
		TextureFormat::PTC14,
		TextureFormat::PTC12A,
		TextureFormat::PTC14A,
		TextureFormat::PTC22,
		TextureFormat::PTC24,
		TextureFormat::ATC,
		TextureFormat::ATCE,
		TextureFormat::ATCI,
		TextureFormat::ASTC4x4,
		TextureFormat::ASTC5x4,
		TextureFormat::ASTC5x5,
		TextureFormat::ASTC6x5,
		TextureFormat::ASTC6x6,
		TextureFormat::ASTC8x5,
		TextureFormat::ASTC8x6,
		TextureFormat::ASTC8x8,
		TextureFormat::ASTC10x5,
		TextureFormat::ASTC10x6,
		TextureFormat::ASTC10x8,
		TextureFormat::ASTC10x10,
		TextureFormat::ASTC12x10,
		TextureFormat::ASTC12x12,
		TextureFormat::BGRA8, // GL doesn't support BGRA8 without extensions.
		TextureFormat::RGBA8, // D3D9 doesn't support RGBA8
	};

	static TextureFormat::Enum findBackBufferFormat(TextureFormat::Enum _format)
	{
		const TextureFormat::Enum preferred[] =
		{
			_format,
			TextureFormat::BGRA8,
			TextureFormat::RGBA8,
		};

		for (uint32_t ii = 0; ii < BX_COUNTOF(preferred); ++ii)
		{
			const TextureFormat::Enum format = preferred[ii];

			if (TextureFormat::Count != format
			&&  0 != (g_caps.formats[format] & BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER) )
			{
				return format;
			}
		}

		for (uint32_t ii = 0; ii < TextureFormat::Count; ++ii)
		{
			if (0 != (g_caps.formats[ii] & BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER) )
			{
				return TextureFormat::Enum(ii);
			}
		}

		return _format;
	}

	bool Context::init(const Init& _init)
	{
		if (m_rendererInitialized)
		{
			BX_TRACE("Already initialized!");
			return false;
		}

		m_headless = true
			&&  RendererType::Noop != _init.type
			&&  NULL == _init.swapChain.ndt
			&&  NULL == _init.swapChain.nwh
			&&  NULL == _init.platformData.context
			;
		BX_WARN(!m_headless, "bgfx platform data like window handle or backbuffer is not set, creating headless device.");

		if (m_headless
		&&  0 != _init.swapChain.width
		&&  0 != _init.swapChain.height)
		{
			BX_TRACE("Initializing headless mode, resolution of non-existing backbuffer can't be larger than 0x0!");
			return false;
		}

		BX_ASSERT(BGFX_RESET_LOW_LATENCY_MASK != (_init.reset&BGFX_RESET_LOW_LATENCY_MASK), "Set either `BGFX_RESET_LOW_LATENCY_ON` or `BGFX_RESET_LOW_LATENCY_BOOST`, not both!");

		m_init = _init;

		m_uniformCache.reserve(m_init.limits.minUniformCacheSize);

		m_init.swapChain.flags |= _init.reset & kSwapChainFlagMask;
		m_init.reset           &= ~kSwapChainFlagMask;
		m_init.reset &= ~BGFX_RESET_INTERNAL_FORCE;
		m_init.swapChain.numBackBuffers  = bx::clamp<uint8_t>(_init.swapChain.numBackBuffers, 2, BGFX_CONFIG_MAX_BACK_BUFFERS);
		m_init.swapChain.maxFrameLatency =   bx::min<uint8_t>(_init.swapChain.maxFrameLatency,   BGFX_CONFIG_MAX_FRAME_LATENCY);
		dump(m_init.swapChain, m_init.reset);

		bx::memCopy(&g_platformData, &m_init.platformData, sizeof(PlatformData) );

		m_exit    = false;
		m_flipped = true;
		m_debug   = BGFX_DEBUG_NONE;
		m_debugFrameBuffer = BGFX_INVALID_HANDLE;
		m_debugTextScale   = 1;
		m_frameTimeLast = bx::getHPCounter();
		m_flipAfterRender = !!(m_init.reset & BGFX_RESET_FLIP_AFTER_RENDER);

		m_submit->create(_init.limits.minResourceCbSize, _init.limits.numDrawCalls, g_caps.limits.maxDrawCalls, _init.limits.numDrawCallPeakFrames);

#if BGFX_CONFIG_MULTITHREADED
		m_render->create(_init.limits.minResourceCbSize, _init.limits.numDrawCalls, g_caps.limits.maxDrawCalls, _init.limits.numDrawCallPeakFrames);

		if (s_renderFrameCalled)
		{
			// When bgfx::renderFrame is called before init render thread
			// should not be created.
			BX_TRACE("Application called bgfx::renderFrame directly, not creating render thread.");
			m_singleThreaded = true
				&& ~BGFX_API_THREAD_MAGIC == s_threadIndex
				;
		}
		else
		{
			BX_TRACE("Creating rendering thread.");
			m_singleThreaded = false;
			m_thread.init(renderThread, this, 0, "bgfx - renderer backend thread");
		}
#else
		BX_TRACE("Multithreaded renderer is disabled.");
		m_singleThreaded = true;
#endif // BGFX_CONFIG_MULTITHREADED

		BX_TRACE("Running in %s-threaded mode", m_singleThreaded ? "single" : "multi");

		s_threadIndex = BGFX_API_THREAD_MAGIC;

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_viewRemap); ++ii)
		{
			m_viewRemap[ii] = ViewId(ii);
			m_viewOrder[ii] = ViewId(ii);
		}

		m_view.create(_init.limits.minViews);
		m_viewNames.create();
		m_viewObserve = 0;

		for (uint32_t ii = 0; ii < BX_COUNTOF(m_clearColor); ++ii)
		{
			m_clearColor[ii][0] = 0.0f;
			m_clearColor[ii][1] = 0.0f;
			m_clearColor[ii][2] = 0.0f;
			m_clearColor[ii][3] = 1.0f;
		}

		m_vertexLayoutRef.init();

		CommandBuffer& cmdbuf = getCommandBuffer(CommandBuffer::RendererInit);
		cmdbuf.write(_init);

		m_encoderHandle = BX_NEW_PTR(g_allocatorBlk, bx::DynamicHandleAlloc)(g_allocatorHandle, _init.limits.maxEncoders);
		m_encoder       = (EncoderImpl*)bx::allocPtr(g_allocatorBlk, sizeof(EncoderImpl)*_init.limits.maxEncoders, BX_ALIGNOF(EncoderImpl) );
		m_encoderStats  = (EncoderStats*)bx::allocPtr(g_allocatorBlk, sizeof(EncoderStats)*_init.limits.maxEncoders);
		bx::StorageTraits::constructDefault(m_encoder, _init.limits.maxEncoders);

		m_transientTextureBits.setCount(BGFX_CONFIG_MAX_TEXTURES);
		bx::memSet(m_transientFirst, 0xff, sizeof(m_transientFirst) );
		bx::memSet(m_transientLast,  0,    sizeof(m_transientLast) );

		for (uint32_t ii = 0, num = _init.limits.maxEncoders; ii < num; ++ii)
		{
			m_encoder[ii].m_transientTextures = &m_transientTextureBits;
		}

		frameNoRenderWait();

		uint16_t idx = m_encoderHandle->alloc();
		BX_ASSERT(0 == idx, "Internal encoder handle is not 0 (idx %d).", idx); BX_UNUSED(idx);
		m_encoder[0].begin(m_submit, 0);
		m_encoder0 = BX_ENABLED(BGFX_CONFIG_ENCODER_API_ONLY)
			? NULL
			: reinterpret_cast<Encoder*>(&m_encoder[0])
			;

		// Make sure renderer init is called from render thread.
		// g_caps is initialized and available after this point.
		frame();

		if (!m_rendererInitialized)
		{
			getCommandBuffer(CommandBuffer::RendererShutdownEnd);
			frame();
			frame();

			m_encoder[0].end(true);
			m_encoderHandle->free(0);
			bx::deletePtr(m_encoderHandle);
			m_encoderHandle = NULL;

			bx::StorageTraits::destruct(m_encoder, g_caps.limits.maxEncoders);

			bx::freePtr(m_encoder);
			bx::freePtr(m_encoderStats);

			m_vertexLayoutRef.shutdown(m_layoutHandle);
			m_viewNames.destroy();
			m_submit->destroy();
#if BGFX_CONFIG_MULTITHREADED
			if (m_thread.isRunning() )
			{
				m_thread.shutdown();
				s_renderFrameCalled = false;
			}
			else if (m_singleThreaded)
			{
				s_renderFrameCalled = false;
			}

			m_render->destroy();
#endif // BGFX_CONFIG_MULTITHREADED
			return false;
		}

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_emulatedFormats); ++ii)
		{
			const uint32_t fmt = s_emulatedFormats[ii];
			g_caps.formats[fmt] |= 0 == (g_caps.formats[fmt] & BGFX_CAPS_FORMAT_TEXTURE_2D  ) ? BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED   : 0;
			g_caps.formats[fmt] |= 0 == (g_caps.formats[fmt] & BGFX_CAPS_FORMAT_TEXTURE_3D  ) ? BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED   : 0;
			g_caps.formats[fmt] |= 0 == (g_caps.formats[fmt] & BGFX_CAPS_FORMAT_TEXTURE_CUBE) ? BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED : 0;
		}

		for (uint32_t ii = 0; ii < TextureFormat::UnknownDepth; ++ii)
		{
			bool convertable = bimg::imageConvert(bimg::TextureFormat::BGRA8, bimg::TextureFormat::Enum(ii) );
			g_caps.formats[ii] |= 0 == (g_caps.formats[ii] & BGFX_CAPS_FORMAT_TEXTURE_2D  ) && convertable ? BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED   : 0;
			g_caps.formats[ii] |= 0 == (g_caps.formats[ii] & BGFX_CAPS_FORMAT_TEXTURE_3D  ) && convertable ? BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED   : 0;
			g_caps.formats[ii] |= 0 == (g_caps.formats[ii] & BGFX_CAPS_FORMAT_TEXTURE_CUBE) && convertable ? BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED : 0;
		}

		g_caps.rendererType = m_renderCtx->getRendererType();
		initAttribTypeSizeTable(g_caps.rendererType);

		g_caps.supported &= _init.capabilities;
		g_caps.supported |= 0
			| (BX_ENABLED(BGFX_CONFIG_MULTITHREADED) && !m_singleThreaded ? BGFX_CAPS_RENDERER_MULTITHREADED : 0)
			| (isGraphicsDebuggerPresent() ? BGFX_CAPS_GRAPHICS_DEBUGGER : 0)
			;

		m_init.reset = checkResetFlags(m_init.reset);

		const TextureFormat::Enum formatColor = findBackBufferFormat(m_init.swapChain.formatColor);

		BX_WARN(formatColor == m_init.swapChain.formatColor
			, "Back buffer format %s is not supported, using %s instead."
			, TextureFormat::Count == m_init.swapChain.formatColor ? "Count" : getName(m_init.swapChain.formatColor)
			, getName(formatColor)
			);

		m_init.swapChain.formatColor = formatColor;
		m_init.swapChain.colorSpace  = checkSwapChainColorSpace(m_init.swapChain.colorSpace);

		dumpCaps();

		m_textVideoMemBlitter.init();
		m_clearQuad.init();
		m_mipGen.init();
		m_blitFallback.init();
		m_depthResolve.init();
		m_colorResolve.init();
		m_depthUpload.init();
		m_videoDecode.init();

		transientAddChunk(m_submit->m_transientVb, _init.limits.minTransientVbSize, false);
		transientAddChunk(m_submit->m_transientIb, _init.limits.minTransientIbSize, true);
		m_transientEnabled = true;
		frame();

		if constexpr (BX_ENABLED(BGFX_CONFIG_MULTITHREADED) )
		{
			frame();
		}

		g_internalData.caps = getCaps();

		{
			BGFX_MUTEX_SCOPE(m_latencyLock);
			m_lowLatency = 0 != (g_caps.supported & BGFX_CAPS_LOW_LATENCY);
		}

		return true;
	}

	void Context::shutdown()
	{
		{
			BGFX_MUTEX_SCOPE(m_latencyLock);
			m_lowLatency = false;
		}

		getCommandBuffer(CommandBuffer::RendererShutdownBegin);
		frame();

		m_transientEnabled = false;
		transientDestroy(m_submit->m_transientVb, false);
		transientDestroy(m_submit->m_transientIb, true);

		{
			BGFX_MUTEX_SCOPE(m_resourceApiLock);
			transientEvict(true);
		}

		m_textVideoMemBlitter.shutdown();
		m_clearQuad.shutdown();
		m_mipGen.shutdown();
		m_depthResolve.shutdown();
		m_colorResolve.shutdown();
		m_depthUpload.shutdown();
		m_blitFallback.shutdown();
		m_videoDecode.shutdown();
		frame();

		if constexpr (BX_ENABLED(BGFX_CONFIG_MULTITHREADED) )
		{
			transientDestroy(m_submit->m_transientVb, false);
			transientDestroy(m_submit->m_transientIb, true);
			frame();
		}

		frame(); // If any VertexLayouts needs to be destroyed.

		getCommandBuffer(CommandBuffer::RendererShutdownEnd);
		frame();

		m_encoder[0].end(true);
		m_encoderHandle->free(0);
		bx::deletePtr(m_encoderHandle);
		m_encoderHandle = NULL;

		bx::StorageTraits::destruct(m_encoder, g_caps.limits.maxEncoders);

		bx::freePtr(m_encoder);
		bx::freePtr(m_encoderStats);

		BX_ASSERT(
			  m_layoutHandle.getNumHandles() == m_vertexLayoutRef.m_vertexLayoutMap.getNumElements()
			, "VertexLayoutRef mismatch, num handles %d, handles in hash map %d."
			, m_layoutHandle.getNumHandles()
			, m_vertexLayoutRef.m_vertexLayoutMap.getNumElements()
			);

		m_vertexLayoutRef.shutdown(m_layoutHandle);

#if BGFX_CONFIG_MULTITHREADED
		// Render thread shutdown sequence.
		renderSemWait(); // Wait for previous frame.
		apiSemPost();    // OK to set context to NULL.
		// s_ctx is NULL here.
		renderSemWait(); // In RenderFrame::Exiting state.

		if (m_thread.isRunning() )
		{
			m_thread.shutdown();

			// Internal render thread was created it owns the latch, clear it as the thread exits.
			s_renderFrameCalled = false;
		}
		else if (m_singleThreaded)
		{
			// bgfx::renderFrame() was latched on API thread.
			s_renderFrameCalled = false;
		}
		else
		{
			// Otherwise bgfx::renderFrame() was called manually, and latched on different thread.
			// So we don't control it...
		}

		m_render->destroy();
#endif // BGFX_CONFIG_MULTITHREADED

		bx::memSet(&g_internalData, 0, sizeof(InternalData) );
		s_ctx = NULL;

		m_viewNames.destroy();
		m_submit->destroy();

		if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG) )
		{
#define CHECK_HANDLE_LEAK(_name, _handleAlloc)           \
	BX_MACRO_BLOCK_BEGIN                                 \
		if (0 != _handleAlloc.getNumHandles() )          \
		{                                                \
			BX_TRACE("LEAK: %s %d (max: %d)"             \
				, _name                                  \
				, _handleAlloc.getNumHandles()           \
				, _handleAlloc.getMaxHandles()           \
				);                                       \
			uint16_t ii = 0; BX_UNUSED(ii);              \
			for (uint16_t idx = _handleAlloc.findFirst() \
				; bx::kInvalidHandle != idx              \
				; idx = _handleAlloc.findNext(idx), ++ii \
				)                                        \
			{                                            \
				BX_TRACE("\t%3d: %4d", ii, idx);         \
			}                                            \
		}                                                \
	BX_MACRO_BLOCK_END

#define CHECK_HANDLE_LEAK_NAME(_name, _handleAlloc, _type, _ref) \
	BX_MACRO_BLOCK_BEGIN                                         \
		if (0 != _handleAlloc.getNumHandles() )                  \
		{                                                        \
			BX_TRACE("LEAK: %s %d (max: %d)"                     \
				, _name                                          \
				, _handleAlloc.getNumHandles()                   \
				, _handleAlloc.getMaxHandles()                   \
				);                                               \
			uint16_t ii = 0; BX_UNUSED(ii);                      \
			for (uint16_t idx = _handleAlloc.findFirst()         \
				; bx::kInvalidHandle != idx                      \
				; idx = _handleAlloc.findNext(idx), ++ii         \
				)                                                \
			{                                                    \
				const _type& ref = _ref[idx]; BX_UNUSED(ref);    \
				BX_TRACE("\t%3d: %4d %s"                         \
					, ii                                         \
					, idx                                        \
					, ref.m_name.getCPtr()                       \
					);                                           \
			}                                                    \
		}                                                        \
	BX_MACRO_BLOCK_END

#define CHECK_HANDLE_LEAK_RC_NAME(_name, _handleAlloc, _type, _ref) \
	BX_MACRO_BLOCK_BEGIN                                            \
		if (0 != _handleAlloc.getNumHandles() )                     \
		{                                                           \
			BX_TRACE("LEAK: %s %d (max: %d)"                        \
				, _name                                             \
				, _handleAlloc.getNumHandles()                      \
				, _handleAlloc.getMaxHandles()                      \
				);                                                  \
			uint16_t ii = 0; BX_UNUSED(ii);                         \
			for (uint16_t idx = _handleAlloc.findFirst()            \
				; bx::kInvalidHandle != idx                         \
				; idx = _handleAlloc.findNext(idx), ++ii            \
				)                                                   \
			{                                                       \
				const _type& ref = _ref[idx]; BX_UNUSED(ref);       \
				BX_TRACE("\t%3d: %4d %s (count %d)"                 \
					, ii                                            \
					, idx                                           \
					, ref.m_name.getCPtr()                          \
					, ref.m_refCount                                \
					);                                              \
			}                                                       \
		}                                                           \
	BX_MACRO_BLOCK_END

			CHECK_HANDLE_LEAK        ("DynamicIndexBufferHandle",  m_dynamicIndexBufferHandle                                  );
			CHECK_HANDLE_LEAK        ("DynamicVertexBufferHandle", m_dynamicVertexBufferHandle                                 );
			CHECK_HANDLE_LEAK_NAME   ("IndexBufferHandle",         m_indexBufferHandle,        IndexBuffer,    m_indexBuffers  );
			CHECK_HANDLE_LEAK        ("VertexLayoutHandle",        m_layoutHandle                                              );
			CHECK_HANDLE_LEAK_NAME   ("VertexBufferHandle",        m_vertexBufferHandle,       VertexBuffer,   m_vertexBuffers );
			CHECK_HANDLE_LEAK_RC_NAME("ShaderHandle",              m_shaderHandle,             ShaderRef,      m_shaderRef     );
			CHECK_HANDLE_LEAK        ("ProgramHandle",             m_programHandle                                             );
			CHECK_HANDLE_LEAK_RC_NAME("TextureHandle",             m_textureHandle,            TextureRef,     m_textureRef    );
			CHECK_HANDLE_LEAK_NAME   ("FrameBufferHandle",         m_frameBufferHandle,        FrameBufferRef, m_frameBufferRef);
			CHECK_HANDLE_LEAK_RC_NAME("UniformHandle",             m_uniformHandle,            UniformRef,     m_uniformRef    );
			CHECK_HANDLE_LEAK        ("OcclusionQueryHandle",      m_occlusionQueryHandle                                      );
#undef CHECK_HANDLE_LEAK
#undef CHECK_HANDLE_LEAK_NAME
		}

		for (uint16_t idx = m_shaderHandle.findFirst(); bx::kInvalidHandle != idx; idx = m_shaderHandle.findNext(idx) )
		{
			ShaderRef& sr = m_shaderRef[idx];
			bx::freePtr(sr.m_uniforms);
			sr.m_uniforms = NULL;
			sr.m_num = 0;
		}
	}

	void Context::freeDynamicBuffers()
	{
		for (uint16_t ii = 0, num = m_freeDynamicIndexBuffer.getNumQueued(); ii < num; ++ii)
		{
			destroyDynamicIndexBufferInternal(m_freeDynamicIndexBuffer.get(ii) );
		}
		m_freeDynamicIndexBuffer.reset();

		for (uint16_t ii = 0, num = m_freeDynamicVertexBuffer.getNumQueued(); ii < num; ++ii)
		{
			destroyDynamicVertexBufferInternal(m_freeDynamicVertexBuffer.get(ii) );
		}
		m_freeDynamicVertexBuffer.reset();

		for (uint16_t ii = 0, num = m_numFreeOcclusionQueryHandles; ii < num; ++ii)
		{
			m_occlusionQueryHandle.free(m_freeOcclusionQueryHandle[ii].idx);
		}
		m_numFreeOcclusionQueryHandles = 0;
	}

	void Context::freeAllHandles(Frame* _frame)
	{
		for (uint16_t ii = 0, num = _frame->m_freeIndexBuffer.getNumQueued(); ii < num; ++ii)
		{
			m_indexBuffers.release(_frame->m_freeIndexBuffer.get(ii).idx);
			m_indexBufferHandle.free(_frame->m_freeIndexBuffer.get(ii).idx);
		}

		for (uint16_t ii = 0, num = _frame->m_freeVertexBuffer.getNumQueued(); ii < num; ++ii)
		{
			destroyVertexBufferInternal(_frame->m_freeVertexBuffer.get(ii));
		}

		for (uint16_t ii = 0, num = _frame->m_freeVertexLayout.getNumQueued(); ii < num; ++ii)
		{
			m_layoutHandle.free(_frame->m_freeVertexLayout.get(ii).idx);
		}

		for (uint16_t ii = 0, num = _frame->m_freeShader.getNumQueued(); ii < num; ++ii)
		{
			m_shaderRef.release(_frame->m_freeShader.get(ii).idx);
			m_shaderHandle.free(_frame->m_freeShader.get(ii).idx);
		}

		for (uint16_t ii = 0, num = _frame->m_freeProgram.getNumQueued(); ii < num; ++ii)
		{
			m_programHandle.free(_frame->m_freeProgram.get(ii).idx);
		}

		for (uint16_t ii = 0, num = _frame->m_freeTexture.getNumQueued(); ii < num; ++ii)
		{
			m_textureRef.release(_frame->m_freeTexture.get(ii).idx);
			m_textureHandle.free(_frame->m_freeTexture.get(ii).idx);
		}

		for (uint16_t ii = 0, num = _frame->m_freeFrameBuffer.getNumQueued(); ii < num; ++ii)
		{
			m_frameBufferRef.release(_frame->m_freeFrameBuffer.get(ii).idx);
			m_frameBufferHandle.free(_frame->m_freeFrameBuffer.get(ii).idx);
		}

		for (uint16_t ii = 0, num = _frame->m_freeUniform.getNumQueued(); ii < num; ++ii)
		{
			UniformHandle handle = _frame->m_freeUniform.get(ii);
			m_uniformCache.invalidate(handle);
			m_uniformRef.release(handle.idx);
			m_uniformHandle.free(handle.idx);
		}
	}

	Encoder* Context::begin(bool _forceNewEncoder)
	{
		EncoderImpl* encoder = &m_encoder[0];

#if BGFX_CONFIG_MULTITHREADED
		if (_forceNewEncoder
		||  BGFX_API_THREAD_MAGIC != s_threadIndex)
		{
			bx::MutexScope beginLockScope(m_encoderBeginLock);
			bx::MutexScope encoderApiScope(m_encoderApiLock);

			uint16_t idx = m_encoderHandle->alloc();
			if (kInvalidHandle == idx)
			{
				return NULL;
			}

			encoder = &m_encoder[idx];
			encoder->begin(m_submit, uint8_t(idx) );
		}
#else
		BX_UNUSED(_forceNewEncoder);
#endif // BGFX_CONFIG_MULTITHREADED

		return reinterpret_cast<Encoder*>(encoder);
	}

	void Context::end(Encoder* _encoder)
	{
#if BGFX_CONFIG_MULTITHREADED
		EncoderImpl* encoder = reinterpret_cast<EncoderImpl*>(_encoder);
		if (encoder != &m_encoder[0])
		{
			encoder->end(true);
			m_encoderEndSem.post();
		}
#else
		BX_UNUSED(_encoder);
#endif // BGFX_CONFIG_MULTITHREADED
	}

	uint32_t Context::frame(uint8_t _flags)
	{
		m_encoder[0].end(true);

#if BGFX_CONFIG_MULTITHREADED
		m_encoderBeginLock.lock(); // don't let any bgfx::begin calls...
		encoderApiWait();          // wait for all started encoders to return...
		bx::MutexScope encoderApiScope(m_encoderApiLock);
		m_encoderBeginLock.unlock();

		bx::MutexScope resourceApiScope(m_resourceApiLock);
#else
		encoderApiWait();
#endif // BGFX_CONFIG_MULTITHREADED

		transientCollect();

		m_encoderHandle->reset();
		const uint16_t idx = m_encoderHandle->alloc();
		BX_ASSERT(0 == idx, "Internal encoder handle is not 0 (idx %d).", idx); BX_UNUSED(idx);

		if (0 != (_flags & BGFX_FRAME_DISCARD) )
		{
			m_submit->m_numRenderItems = 0;
			m_submit->resetUsedViews();
		}

		m_submit->m_capture = 0 != (_flags & BGFX_FRAME_DEBUG_CAPTURE);
		m_submit->m_flush   = 0 != (_flags & BGFX_FRAME_FLUSH);

		const bool present = !m_submit->m_flush;

		if (present)
		{
			latencySimulationEnd();
		}

		transientEvict(false);

		uint32_t frameNum = m_submit->m_frameNum;

		BGFX_PROFILER_SCOPE("bgfx/API thread frame", kColorSubmit);
		// wait for render thread to finish
		renderSemWait();
		frameNoRenderWait();

		if (present)
		{
			latencySimulationStart();
		}

		m_encoder[0].begin(m_submit, 0);

		return frameNum;
	}

	void Context::latencySimulationEnd()
	{
		BGFX_MUTEX_SCOPE(m_latencyLock);

		if (m_lowLatency
		&&  0 != m_latencyFrameId)
		{
			m_renderCtx->setLatencyMarker(LatencyMarker::SimulationEnd, m_latencyFrameId);
			m_submit->m_latencyFrameId = m_latencyFrameId;
		}
	}

	void Context::latencySimulationStart()
	{
		BGFX_MUTEX_SCOPE(m_latencyLock);

		if (m_lowLatency)
		{
			BGFX_PROFILER_SCOPE("bgfx/Low latency sleep", kColorWait);

			const int64_t sleepBegin = bx::getHPCounter();
			m_renderCtx->latencySleep();
			m_latencySleep = bx::getHPCounter() - sleepBegin;

			++m_latencyFrameId;
			m_renderCtx->setLatencyMarker(LatencyMarker::SimulationStart, m_latencyFrameId);
		}
	}

	void Context::frameNoRenderWait()
	{
		swap();

		// release render thread
		apiSemPost();
	}

	void Context::transientCollect()
	{
		m_transientFrameUses.clear();

#if BGFX_CONFIG_MULTITHREADED
		for (uint16_t idx = m_encoderHandle->findFirst(); bx::kInvalidHandle != idx; idx = m_encoderHandle->findNext(idx) )
		{
			m_transientFrameUses.add(m_encoder[idx].m_transientUses);
		}
#else
		m_transientFrameUses.add(m_encoder[0].m_transientUses);
#endif // BGFX_CONFIG_MULTITHREADED
	}

	void Context::transientUseFrameBuffer(ViewId _id, FrameBufferHandle _handle)
	{
		if (!isValid(_handle)
		||  !m_frameBufferRef[_handle.idx].m_transient)
		{
			return;
		}

		const FrameBufferRef& fbr = m_frameBufferRef[_handle.idx];

		for (uint32_t ii = 0; ii < BX_COUNTOF(fbr.un.m_th); ++ii)
		{
			const TextureHandle th = fbr.un.m_th[ii];

			if (isValid(th)
			&&  m_transientTextureBits.get(th.idx) )
			{
				m_transientFrameUses.add({ .handle = th.idx, .view = _id });
			}
		}
	}

	static int32_t transientIntervalCompare(const void* _lhs, const void* _rhs)
	{
		const int64_t lhs = ( (const Context::TransientInterval*)_lhs)->size;
		const int64_t rhs = ( (const Context::TransientInterval*)_rhs)->size;
		return lhs > rhs ? -1 : lhs < rhs ? 1 : 0;
	}

	void Context::transientPlan()
	{
		m_transientTouched.clear();

		for (uint32_t ii = 0, num = m_transientFrameUses.getCount(); ii < num; ++ii)
		{
			const TransientUse& use = m_transientFrameUses[ii];
			const uint16_t pos = m_viewOrder[use.view];

			if (UINT16_MAX == m_transientFirst[use.handle])
			{
				m_transientTouched.add(use.handle);
			}

			m_transientFirst[use.handle] = bx::min(m_transientFirst[use.handle], pos);
			m_transientLast[use.handle]  = bx::max(m_transientLast[use.handle],  pos);
		}

		m_transientIntervals.clear();
		m_submit->m_transientLifetimes.clear();
		int64_t used = 0;

		for (uint32_t ii = 0, num = m_transientTouched.getCount(); ii < num; ++ii)
		{
			const uint16_t handle = m_transientTouched[ii];
			const int64_t  size   = int64_t(m_textureRef[handle].m_storageSize);
			used += size;

			m_transientIntervals.add(
				{
					.size   = size,
					.offset = 0,
					.first  = m_transientFirst[handle],
					.last   = m_transientLast[handle],
				});

			m_submit->m_transientLifetimes.add(
				{
					.handle = handle,
					.first  = m_transientFirst[handle],
					.last   = m_transientLast[handle],
				});

			m_transientFirst[handle] = UINT16_MAX;
			m_transientLast[handle]  = 0;
		}

		const uint32_t numIntervals = m_transientIntervals.getCount();
		bx::quickSort(m_transientIntervals.getPtr(), numIntervals, sizeof(TransientInterval), transientIntervalCompare);
		int64_t aliased = 0;

		for (uint32_t ii = 0; ii < numIntervals; ++ii)
		{
			TransientInterval& at = m_transientIntervals[ii];
			bool moved = true;

			while (moved)
			{
				moved = false;

				for (uint32_t jj = 0; jj < ii; ++jj)
				{
					const TransientInterval& placed = m_transientIntervals[jj];

					if (true
					&&  at.first     <= placed.last
					&&  placed.first <= at.last
					&&  at.offset    <  placed.offset + placed.size
					&&  placed.offset < at.offset + at.size)
					{
						at.offset = placed.offset + placed.size;
						moved     = true;
					}
				}
			}

			aliased = bx::max(aliased, at.offset + at.size);
		}

		m_submit->m_perfStats.transientTextureMemoryUsed    = used;
		m_submit->m_perfStats.transientTextureMemoryAliased = aliased;
	}

	void Context::collectSubmitViewUsed()
	{
		uint64_t used[ViewStatsType::Count][kViewUsedWords] = {};

		const auto collect = [&](const EncoderImpl& _encoder)
		{
			for (uint32_t type = 0; type < ViewStatsType::Count; ++type)
			{
				for (uint32_t ww = 0; ww < kViewUsedWords; ++ww)
				{
					used[type][ww] |= _encoder.m_viewUsed[type][ww];
				}
			}
		};

#if BGFX_CONFIG_MULTITHREADED
		for (uint16_t idx = m_encoderHandle->findFirst(); bx::kInvalidHandle != idx; idx = m_encoderHandle->findNext(idx) )
		{
			collect(m_encoder[idx]);
		}
#else
		collect(m_encoder[0]);
#endif // BGFX_CONFIG_MULTITHREADED

		m_submit->collectUsedViews(used);
	}

	void Context::resolveDynamicBuffers()
	{
		const bool moved = false
			|| !m_dynamicVertexBufferMoves.isEmpty()
			|| !m_dynamicIndexBufferMoves.isEmpty()
			;

		for (uint32_t ii = 0, num = g_caps.limits.maxEncoders; ii < num; ++ii)
		{
			bx::ArrayT<DynamicBufferRef>& refs = m_encoder[ii].m_dynamicBufferRefs;

			if (!moved)
			{
				refs.clear();
				continue;
			}

			for (const DynamicBufferRef& ref : refs)
			{
				if (ref.item >= m_submit->m_numRenderItems)
				{
					continue;
				}

				RenderItem& item = m_submit->m_renderItem[ref.item];

				if (0 != (ref.mask & kDynamicComputeBit) )
				{
					const DynamicIndexBuffer& dib = m_dynamicIndexBuffers[ref.handle[kDynamicIndexSlot] ];
					item.compute.m_startIndex = dib.m_startIndex + ref.start[kDynamicIndexSlot];
					continue;
				}

				RenderDraw& draw = item.draw;

				if (0 != (ref.mask & kDynamicStreamMask) )
				{
					uint32_t numVertices = ref.numVertices;

					for (bx::BitMaskToIndexIteratorT it(ref.mask & kDynamicStreamMask); !it.isDone(); it.next() )
					{
						const uint8_t idx = it.getIndex();
						const DynamicVertexBuffer& dvb = m_dynamicVertexBuffers[ref.handle[idx] ];
						Stream& stream = draw.m_stream[idx];
						stream.m_startVertex = dvb.m_startVertex + ref.start[idx];
						stream.m_handle      = dvb.m_handle;
						numVertices = bx::min(numVertices, bx::satSub(dvb.m_numVertices, ref.start[idx]) );
					}

					draw.m_numVertices = numVertices;
				}

				if (0 != (ref.mask & kDynamicIndexBit) )
				{
					const DynamicIndexBuffer& dib = m_dynamicIndexBuffers[ref.handle[kDynamicIndexSlot] ];
					const uint32_t indexSize = 0 == (dib.m_flags & BGFX_BUFFER_INDEX32) ? 2 : 4;
					draw.m_startIndex  = dib.m_startIndex + ref.start[kDynamicIndexSlot];
					draw.m_numIndices  = bx::min(ref.numIndices, bx::satSub(dib.m_size/indexSize, ref.start[kDynamicIndexSlot]) );
					draw.m_indexBuffer = dib.m_handle;
				}

				if (0 != (ref.mask & kDynamicInstanceBit) )
				{
					const DynamicVertexBuffer& dvb = m_dynamicVertexBuffers[ref.handle[kDynamicInstanceSlot] ];
					draw.m_instanceDataOffset = dvb.m_startVertex*dvb.m_stride + ref.start[kDynamicInstanceSlot];
					draw.m_instanceDataBuffer = dvb.m_handle;
				}
			}

			refs.clear();
		}
	}

	void Context::patchMovedDynamicBuffers()
	{
		if (m_dynamicVertexBufferMoves.isEmpty()
		&&  m_dynamicIndexBufferMoves.isEmpty() )
		{
			return;
		}

		for (uint32_t ii = 0, num = m_submit->m_numRenderBinds; ii < num; ++ii)
		{
			RenderBind& renderBind = m_submit->m_renderBind[ii];

			for (uint32_t stage = 0; stage < BX_COUNTOF(renderBind.m_bind); ++stage)
			{
				Binding& bind = renderBind.m_bind[stage];

				const bx::ArrayT<DynamicBufferMove>* moves = Binding::VertexBuffer == bind.m_type
					? &m_dynamicVertexBufferMoves
					: Binding::IndexBuffer == bind.m_type
					? &m_dynamicIndexBufferMoves
					: NULL
					;

				if (NULL == moves)
				{
					continue;
				}

				for (const DynamicBufferMove& move : *moves)
				{
					if (move.dedicated
					&&  move.handle == bind.m_idx)
					{
						bind.m_idx = move.newHandle;
					}
				}
			}
		}

		for (const DynamicVertexBuffer& dvb : m_movedDynamicVertexBuffers)
		{
			destroy(dvb);
		}

		for (const DynamicIndexBuffer& dib : m_movedDynamicIndexBuffers)
		{
			destroy(dib);
		}

		m_dynamicVertexBufferMoves.clear();
		m_dynamicIndexBufferMoves.clear();
		m_movedDynamicVertexBuffers.clear();
		m_movedDynamicIndexBuffers.clear();
	}

	void Context::checkFragData()
	{
		static const char* s_fragDataType[] =
		{
			"none",
			"float",
			"int",
			"uint",
		};
		static_assert(FragDataType::Count == BX_COUNTOF(s_fragDataType) );

		const FrameArenaT<uint64_t, kDrawCallBlock>& submitKeys = m_submit->m_submitKeys;

		uint32_t last = UINT32_MAX;

		for (uint32_t ii = 0, num = m_submit->m_numRenderItems; ii < num; ++ii)
		{
			const uint64_t encodedKey = submitKeys[ii];

			SortKey key;
			if (key.decode(encodedKey, m_viewRemap) )
			{
				continue;
			}

			const ViewId   view = SortKey::decodeView(encodedKey);
			const uint32_t curr = uint32_t(view)<<16 | key.m_program.idx;

			if (curr == last
			||  !m_programHandle.isValid(key.m_program.idx) )
			{
				continue;
			}

			last = curr;

			const ShaderHandle fsh = m_programRef[key.m_program.idx].m_fsh;
			const uint32_t fragData = isValid(fsh)
				? m_shaderRef[fsh.idx].m_hashOut
				: 0
				;

			if (0 == (kFragDataValid & fragData) )
			{
				continue;
			}

			const FrameBufferHandle fbh = m_view.get(view).m_fbh;
			const bool backBuffer = false
				|| !isValid(fbh)
				|| !m_frameBufferHandle.isValid(fbh.idx)
				|| m_frameBufferRef[fbh.idx].m_window
				;

			uint32_t attachment = backBuffer ? encodeFragData(0, FragDataType::Float) : 0;

			if (!backBuffer)
			{
				uint32_t color = 0;

				for (const TextureHandle th : m_frameBufferRef[fbh.idx].un.m_th)
				{
					if (!isValid(th) )
					{
						break;
					}

					const TextureRef& tr = m_textureRef[th.idx];

					if (tr.isDepth() )
					{
						continue;
					}

					const bx::EncodingType::Enum encoding = bx::EncodingType::Enum(bimg::getBlockInfo(bimg::TextureFormat::Enum(tr.m_format) ).encoding);

					attachment |= encodeFragData(color++
						, bx::EncodingType::Int  == encoding ? FragDataType::Int
						: bx::EncodingType::Uint == encoding ? FragDataType::Uint
						:                                      FragDataType::Float
						);
				}
			}

			for (uint32_t jj = 0; jj < kFragDataMaxNum; ++jj)
			{
				const FragDataType::Enum src = getFragDataType(fragData,   jj);
				const FragDataType::Enum dst = getFragDataType(attachment, jj);
				BX_UNUSED(src, dst);

				BX_ASSERT(false
					|| FragDataType::None == src
					|| FragDataType::None == dst
					|| src == dst
					, "View %d, program %d: gl_FragData[%d] is %s, but frame buffer attachment is %s."
					, view
					, key.m_program.idx
					, jj
					, s_fragDataType[src]
					, s_fragDataType[dst]
					);
			}
		}
	}

	void Context::swap()
	{
		if (BX_ENABLED(BGFX_CONFIG_DEBUG)
		&&  m_init.debug
		&&  0 != (m_init.diagnostics & BGFX_DIAGNOSTIC_DRAW_VALIDATION) )
		{
			checkFragData();
		}

		resolveDynamicBuffers();
		patchMovedDynamicBuffers();
		freeDynamicBuffers();
		m_submit->m_mainSwapChain = m_init.swapChain;
		m_submit->m_reset         = m_init.reset;
		m_init.reset &= ~BGFX_RESET_INTERNAL_FORCE;
		m_submit->m_debug            = m_debug;
		m_submit->m_debugFrameBuffer = m_debugFrameBuffer;
		m_submit->m_debugTextScale   = m_debugTextScale;
		m_submit->m_perfStats.numViewStats = 0;
		m_submit->reserveViewStats(0 != (m_debug & BGFX_DEBUG_PROFILER), m_submit->m_numUsedViewStats);

		{
			// Renderer writes latency stats only when driver returns a report.
			Stats& perfStats = m_submit->m_perfStats;
			perfStats.latencySleep        = m_latencySleep;
			perfStats.latencyTotal        = 0;
			perfStats.latencySimulation   = 0;
			perfStats.latencyRenderSubmit = 0;
			perfStats.latencyPresent      = 0;
			perfStats.latencyQueue        = 0;
			perfStats.latencyGpu          = 0;
			m_latencySleep = 0;
		}

		m_uniformCache.frame(m_submit->m_uniformCacheFrame, m_submit->m_viewUsed);

		static_assert(bx::isTriviallyCopyable<View>(), "Must be memcopyiable...");
		for (uint32_t ww = 0, num = 0; ww < kViewUsedWords; ++ww)
		{
			uint64_t bits = m_submit->m_viewUsed[ww];

			if (0 != bits)
			{
				const View* src = m_view.find(ww*kViewUsedWordBits);
				View*       dst = &m_submit->m_view[num];

				while (0 != bits)
				{
					const uint32_t bit   = bx::countTrailingZeros(bits);
					const ViewId   id    = ViewId(ww*kViewUsedWordBits + bit);
					const ViewId   order = m_viewOrder[id];
					bits &= bits - 1;

					View& view = *dst++;
					view = NULL != src
						? src[bit]
						: m_view.unset()
						;

					if (isValid(view.m_fbh)
					&& !m_frameBufferHandle.isValid(view.m_fbh.idx) )
					{
						view.m_fbh = BGFX_INVALID_HANDLE;
					}

					transientUseFrameBuffer(id, view.m_fbh);

					m_submit->m_viewOrder[id]    = order;
					m_submit->m_viewRemap[order] = id;

					if (0 == (++num % kViewBlock) )
					{
						dst = &m_submit->m_view[num];
					}
				}
			}
		}

		transientPlan();

		for (uint32_t ii = 0; ii < MemoryType::Count; ++ii)
		{
			m_submit->m_perfStats.gpuMemoryUsedByType[ii] = -INT64_MAX;
		}

		m_submit->m_perfStats.gpuMemoryUsedByType[MemoryType::Texture]      = m_textureMemoryUsed;
		m_submit->m_perfStats.gpuMemoryUsedByType[MemoryType::RenderTarget] = m_rtMemoryUsed;
		m_submit->m_perfStats.gpuMemoryReusable                             = -INT64_MAX;

		if (0 != m_init.limits.numDrawCallPeakFrames
		&&  ++m_viewObserve >= m_init.limits.numDrawCallPeakFrames)
		{
			m_view.freeUnset();
			m_viewNames.freeUnused();
			m_textureRef.freeUnused();
			m_shaderRef.freeUnused();
			m_dynamicIndexBuffers.freeUnused();
			m_dynamicVertexBuffers.freeUnused();
			m_indexBuffers.freeUnused();
			m_vertexBuffers.freeUnused();
			m_uniformRef.freeUnused();
			m_frameBufferRef.freeUnused();
			m_viewObserve = 0;
		}

		if (m_colorPaletteDirty > 0)
		{
			--m_colorPaletteDirty;
			bx::memCopy(m_submit->m_colorPalette, m_clearColor, sizeof(m_clearColor) );
		}

		freeAllHandles(m_submit);
		m_submit->resetFreeHandles();

		m_submit->finish();

		bx::swap(m_render, m_submit);

		for (uint16_t ii = 0, num = m_numNewOcclusionQueryHandles; ii < num; ++ii)
		{
			m_submit->m_occlusion[m_newOcclusionQueryHandle[ii].idx] = INT32_MIN;
		}
		m_numNewOcclusionQueryHandles = 0;

		bx::memCopy(m_render->m_occlusion, m_submit->m_occlusion, sizeof(m_submit->m_occlusion) );

		if (!BX_ENABLED(BGFX_CONFIG_MULTITHREADED)
		||  m_singleThreaded)
		{
			renderFrame();
		}

		uint32_t nextFrameNum = m_render->m_frameNum + 1;
		m_submit->start(nextFrameNum);

		if (m_transientEnabled)
		{
			transientAdjust(m_submit->m_transientVb, g_caps.limits.minTransientVbSize, false);
			transientAdjust(m_submit->m_transientIb, g_caps.limits.minTransientIbSize, true);
			transientAcquire(m_submit->m_transientVb, false);
			transientAcquire(m_submit->m_transientIb, true);
		}

		if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG_TEXT) )
		{
			m_submit->m_textVideoMem->resize(
				  m_render->m_textVideoMem->m_small
				, m_init.swapChain.width
				, m_init.swapChain.height
				);
		}

		const int64_t now = bx::getHPCounter();
		m_submit->m_perfStats.cpuTimeFrame = now - m_frameTimeLast;
		m_frameTimeLast = now;
	}

	///
	RendererContextI* rendererCreate(const Init& _init);

	///
	void rendererDestroy(RendererContextI* _renderCtx);

	void Context::flip()
	{
		if (m_rendererInitialized
		&& !m_flipped)
		{
			const uint64_t latencyFrameId = m_latencyPresentFrameId;
			m_latencyPresentFrameId = 0;

			if (0 != latencyFrameId)
			{
				m_renderCtx->setLatencyMarker(LatencyMarker::PresentStart, latencyFrameId);
			}

			m_renderCtx->flip();
			m_flipped = true;

			if (0 != latencyFrameId)
			{
				m_renderCtx->setLatencyMarker(LatencyMarker::PresentEnd, latencyFrameId);
			}

			if (m_renderCtx->isDeviceRemoved() )
			{
				{
					BGFX_MUTEX_SCOPE(m_latencyLock);
					m_lowLatency = false;
					g_caps.supported &= ~BGFX_CAPS_LOW_LATENCY;
				}

				// Something horribly went wrong, fallback to noop renderer.
				rendererDestroy(m_renderCtx);

				Init init;
				init.type = RendererType::Noop;
				m_renderCtx = rendererCreate(init);
				g_caps.rendererType = RendererType::Noop;
			}
		}
	}

#if BX_PLATFORM_OSX || BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS
	struct NSAutoreleasePoolScope
	{
		NSAutoreleasePoolScope()
		{
			id obj = class_createInstance(objc_getClass("NSAutoreleasePool"), 0);
			typedef id(*objc_msgSend_init)(void*, SEL);
			pool = ((objc_msgSend_init)objc_msgSend)(obj, sel_getUid("init") );
		}

		~NSAutoreleasePoolScope()
		{
			typedef void(*objc_msgSend_release)(void*, SEL);
			((objc_msgSend_release)objc_msgSend)(pool, sel_getUid("release") );
		}

		id pool;
	};
#endif // BX_PLATFORM_OSX || BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS

	RenderFrame::Enum Context::renderFrame(int32_t _msecs)
	{
		BGFX_PROFILER_SCOPE("bgfx::renderFrame", kColorSubmit);

#if BX_PLATFORM_OSX || BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS
		NSAutoreleasePoolScope pool;
#endif // BX_PLATFORM_OSX || BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS

		if (!m_flipAfterRender)
		{
			if (!m_flushPrevFrame)
			{
				BGFX_PROFILER_SCOPE("bgfx/flip", kColorSubmit);
				flip();
			}
		}

		if (apiSemWait(_msecs) )
		{
			{
				BGFX_PROFILER_SCOPE("bgfx/Exec commands pre", kColorResource);
				rendererExecCommands(m_render->m_cmdPre);
			}

			if (m_rendererInitialized)
			{
				const uint64_t latencyFrameId = m_render->m_latencyFrameId;

				if (0 != latencyFrameId)
				{
					m_renderCtx->setLatencyMarker(LatencyMarker::RenderSubmitStart, latencyFrameId);
				}

				{
					BGFX_PROFILER_SCOPE("bgfx/Render submit", kColorSubmit);
					m_renderCtx->submit(m_render, m_clearQuad, m_mipGen, m_textVideoMemBlitter);
					m_flipped = false;
				}

				if (0 != latencyFrameId)
				{
					m_renderCtx->setLatencyMarker(LatencyMarker::RenderSubmitEnd, latencyFrameId);
					m_latencyPresentFrameId = latencyFrameId;
				}

				{
					BGFX_PROFILER_SCOPE("bgfx/Screenshot", kColorResource);
					for (uint8_t ii = 0, num = m_render->m_numScreenShots; ii < num; ++ii)
					{
						const ScreenShot& screenShot = m_render->m_screenShot[ii];
						m_renderCtx->requestScreenShot(screenShot.handle, screenShot.filePath.getCPtr() );
					}
				}
			}

			{
				BGFX_PROFILER_SCOPE("bgfx/Exec commands post", kColorResource);
				rendererExecCommands(m_render->m_cmdPost);
			}

			m_flipAfterRender = 0 != (m_render->m_reset & BGFX_RESET_FLIP_AFTER_RENDER);
			m_flushPrevFrame  = m_render->m_flush;

			renderSemPost();

			if (m_flipAfterRender)
			{
				if (!m_flushPrevFrame)
				{
					BGFX_PROFILER_SCOPE("bgfx/flip", kColorSubmit);
					flip();
				}
			}
		}
		else
		{
			return RenderFrame::Timeout;
		}

		return m_exit
			? RenderFrame::Exiting
			: RenderFrame::Render
			;
	}

	void parallelFor(uint32_t _num, uint32_t _grain, JobFn _fn, void* _userData)
	{
		if (_num <= _grain)
		{
			if (0 != _num)
			{
				_fn(0, _num, _userData);
			}

			return;
		}

		g_callback->parallelFor(_num, _grain, _fn, _userData);
	}

	void rendererUpdateUniforms(RendererContextI* _renderCtx, UniformBuffer* _uniformBuffer, uint32_t _begin, uint32_t _end)
	{
		_uniformBuffer->reset(_begin);
		while (_uniformBuffer->getPos() < _end)
		{
			uint32_t opcode = _uniformBuffer->read();

			if (UniformType::End == opcode)
			{
				break;
			}

			uint8_t type;
			uint16_t loc;
			uint16_t num;
			uint16_t copy;
			UniformBuffer::decodeOpcode(opcode, type, loc, num, copy);

			if (type & kUniformRefBit)
			{
				type &= ~kUniformRefBit;
				const void* ptr = bx::loadUnaligned<const void*>(_uniformBuffer->read(sizeof(ptr) ) );
				if (UniformType::Count > type)
				{
					_renderCtx->updateUniform(loc, ptr, g_uniformTypeSize[type]*num);
				}
				continue;
			}

			const uint32_t size = g_uniformTypeSize[type]*num;
			const char* data = _uniformBuffer->read(size);

			if (UniformType::Count > type)
			{
				if (copy)
				{
					_renderCtx->updateUniform(loc, data, size);
				}
				else
				{
					_renderCtx->updateUniform(loc, *(const char**)(data), size);
				}
			}
			else
			{
				_renderCtx->setMarker(data, uint16_t(size)-1);
			}
		}
	}

	void Context::flushTextureUpdateBatch(CommandBuffer& _cmdbuf)
	{
		BGFX_PROFILER_SCOPE("flushTextureUpdateBatch", kColorResource);
		if (m_textureUpdateBatch.sort() )
		{
			const uint32_t pos = _cmdbuf.m_pos;

			for (uint32_t ii = 0, num = m_textureUpdateBatch.m_num; ii < num; ++ii)
			{
				_cmdbuf.m_pos = m_textureUpdateBatch.m_values[ii];

				TextureHandle handle;
				_cmdbuf.read(handle);

				uint8_t side;
				_cmdbuf.read(side);

				uint8_t mip;
				_cmdbuf.read(mip);

				Rect rect;
				_cmdbuf.read(rect);

				uint16_t zz;
				_cmdbuf.read(zz);

				uint16_t depth;
				_cmdbuf.read(depth);

				uint16_t pitch;
				_cmdbuf.read(pitch);

				const Memory* mem;
				_cmdbuf.read(mem);

				m_renderCtx->updateTexture(handle, side, mip, rect, zz, depth, pitch, mem);

				release(mem);
			}

			m_textureUpdateBatch.reset();

			_cmdbuf.m_pos = pos;
		}
	}

	typedef RendererContextI* (*RendererCreateFn)(const Init& _init);
	typedef void (*RendererDestroyFn)();

#define BGFX_RENDERER_CONTEXT(_namespace)                           \
	namespace _namespace                                            \
	{                                                               \
		extern RendererContextI* rendererCreate(const Init& _init); \
		extern void rendererDestroy();                              \
	}

	BGFX_RENDERER_CONTEXT(noop);
	BGFX_RENDERER_CONTEXT(agc);
	BGFX_RENDERER_CONTEXT(d3d11);
	BGFX_RENDERER_CONTEXT(d3d12);
	BGFX_RENDERER_CONTEXT(gnm);
	BGFX_RENDERER_CONTEXT(mtl);
	BGFX_RENDERER_CONTEXT(nvn);
	BGFX_RENDERER_CONTEXT(gl);
	BGFX_RENDERER_CONTEXT(vk);
	BGFX_RENDERER_CONTEXT(wgpu);

#undef BGFX_RENDERER_CONTEXT

	struct RendererCreator
	{
		RendererCreateFn  createFn;
		RendererDestroyFn destroyFn;
		const char* name;
		bool supported;
	};

	BX_PRAGMA_DIAGNOSTIC_PUSH();
	BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG("-Wtautological-constant-compare");
	static RendererCreator s_rendererCreator[] =
	{
		{ noop::rendererCreate,   noop::rendererDestroy,   BGFX_RENDERER_NOOP_NAME,       true                              }, // Noop
		{ agc::rendererCreate,    agc::rendererDestroy,    BGFX_RENDERER_AGC_NAME,        !!BGFX_CONFIG_RENDERER_AGC        }, // GNM
		{ d3d11::rendererCreate,  d3d11::rendererDestroy,  BGFX_RENDERER_DIRECT3D11_NAME, !!BGFX_CONFIG_RENDERER_DIRECT3D11 }, // Direct3D11
		{ d3d12::rendererCreate,  d3d12::rendererDestroy,  BGFX_RENDERER_DIRECT3D12_NAME, !!BGFX_CONFIG_RENDERER_DIRECT3D12 }, // Direct3D12
		{ gnm::rendererCreate,    gnm::rendererDestroy,    BGFX_RENDERER_GNM_NAME,        !!BGFX_CONFIG_RENDERER_GNM        }, // GNM
#if BX_PLATFORM_OSX || BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS
		{ mtl::rendererCreate,    mtl::rendererDestroy,    BGFX_RENDERER_METAL_NAME,      !!BGFX_CONFIG_RENDERER_METAL      }, // Metal
#else
		{ noop::rendererCreate,   noop::rendererDestroy,   BGFX_RENDERER_NOOP_NAME,       false                             }, // Noop
#endif // BX_PLATFORM_OSX || BX_PLATFORM_IOS || BX_PLATFORM_VISIONOS
		{ nvn::rendererCreate,    nvn::rendererDestroy,    BGFX_RENDERER_NVN_NAME,        !!BGFX_CONFIG_RENDERER_NVN        }, // NVN
		{ gl::rendererCreate,     gl::rendererDestroy,     BGFX_RENDERER_OPENGL_NAME,     !!BGFX_CONFIG_RENDERER_OPENGLES   }, // OpenGLES
		{ gl::rendererCreate,     gl::rendererDestroy,     BGFX_RENDERER_OPENGL_NAME,     !!BGFX_CONFIG_RENDERER_OPENGL     }, // OpenGL
		{ vk::rendererCreate,     vk::rendererDestroy,     BGFX_RENDERER_VULKAN_NAME,     !!BGFX_CONFIG_RENDERER_VULKAN     }, // Vulkan
		{ wgpu::rendererCreate,   wgpu::rendererDestroy,   BGFX_RENDERER_WEBGPU_NAME,     !!BGFX_CONFIG_RENDERER_WEBGPU     }, // WebGPU
	};
	BX_PRAGMA_DIAGNOSTIC_POP();
	static_assert(BX_COUNTOF(s_rendererCreator) == RendererType::Count);

	void* findModule(const char* _name)
	{
#if BX_PLATFORM_WINDOWS
		if (NULL == _name
		||  '\0' == *_name)
		{
			return GetModuleHandleA(NULL);
		}

		HANDLE process = GetCurrentProcess();
		DWORD size;
		BOOL result = EnumProcessModules(process
			, NULL
			, 0
			, &size
			);
		if (0 != result)
		{
			HMODULE* modules = (HMODULE*)BX_STACK_ALLOC(size);
			result = EnumProcessModules(process
				, modules
				, size
				, &size
				);

			if (0 != result)
			{
				char moduleName[MAX_PATH];

				for (uint32_t ii = 0, num = uint32_t(size/sizeof(HMODULE) ); ii < num; ++ii)
				{
					result = GetModuleBaseNameA(process
						, modules[ii]
						, moduleName
						, BX_COUNTOF(moduleName)
						);

					if (0 != result
					&&  0 == bx::strCmpI(_name, moduleName) )
					{
						return (void*)modules[ii];
					}
				}
			}
		}

		return NULL;
#elif BX_PLATFORM_LINUX
		struct DlIterateCallbackData
		{
			const char* name;
			void* ptr;
		} cbData =
		{
			.name = _name,
			.ptr  = NULL,
		};

		auto dlIterateCb = [](struct dl_phdr_info* _info, size_t /* _size */, void* _data) -> int
		{
			DlIterateCallbackData& data = *(DlIterateCallbackData*)_data;

			if (bx::hasSuffix(_info->dlpi_name, data.name) )
			{
				data.ptr = dlopen(_info->dlpi_name, RTLD_NOW | RTLD_NOLOAD);
				return 1;
			}

			return 0;
		};

		dl_iterate_phdr(dlIterateCb, &cbData);

		return cbData.ptr;
#else
		BX_UNUSED(_name);
		return NULL;
#endif // BX_PLATFORM_WINDOWS
	}

	bool windowsVersionIs(Condition::Enum _op, uint32_t _version, uint32_t _build)
	{
#if BX_PLATFORM_WINDOWS
		RTL_OSVERSIONINFOW ovi;
		bx::memSet(&ovi, 0 , sizeof(ovi));
		ovi.dwOSVersionInfoSize = sizeof(ovi);
		const HMODULE hMod = GetModuleHandleW(L"ntdll.dll");
		if (NULL != hMod)
		{
			FARPROC (WINAPI* rtlGetVersionPtr) (PRTL_OSVERSIONINFOW) = reinterpret_cast<FARPROC (WINAPI*)(PRTL_OSVERSIONINFOW)>(bx::dlsym(hMod, "RtlGetVersion"));
			if (NULL != rtlGetVersionPtr)
			{
				rtlGetVersionPtr(&ovi);
				if (ovi.dwMajorVersion == 0)
				{
					return false;
				}
				ovi.dwBuildNumber =  UINT32_MAX == _build ? UINT32_MAX : ovi.dwBuildNumber;
			}
		}
		// _WIN32_WINNT_WIN10   0x0A00
		// _WIN32_WINNT_WINBLUE 0x0603
		// _WIN32_WINNT_WIN8    0x0602
		// _WIN32_WINNT_WIN7    0x0601
		// _WIN32_WINNT_VISTA   0x0600
		const DWORD cMajorVersion = HIBYTE(_version);
		const DWORD cMinorVersion = LOBYTE(_version);
		switch (_op)
		{
			case Condition::LessEqual:
				return (ovi.dwMajorVersion < cMajorVersion || (ovi.dwMajorVersion == cMajorVersion && ovi.dwMinorVersion <= cMinorVersion)) && ovi.dwBuildNumber <= _build;
			case Condition::GreaterEqual:
				return (ovi.dwMajorVersion > cMajorVersion || (ovi.dwMajorVersion == cMajorVersion && ovi.dwMinorVersion >= cMinorVersion)) && ovi.dwBuildNumber >= _build;
			default:
				return false;
		}
#else
		BX_UNUSED(_op, _version, _build);
		return false;
#endif // BX_PLATFORM_WINDOWS
	}

	RendererContextI* rendererCreate(const Init& _init)
	{
		int32_t scores[RendererType::Count];
		uint32_t numScores = 0;

		for (uint32_t ii = 0; ii < RendererType::Count; ++ii)
		{
			RendererType::Enum renderer = RendererType::Enum(ii);
			if (s_rendererCreator[ii].supported)
			{
				int32_t score = 0;
				if (_init.type == renderer)
				{
					score += 1000;
				}

				score += RendererType::Noop != renderer ? 1 : 0;

				if constexpr (BX_ENABLED(BX_PLATFORM_WINDOWS) )
				{
					score += RendererType::Direct3D12 == renderer ? 20 : 0;
					score += RendererType::Direct3D11 == renderer ? 10 : 0;
				}
				else if constexpr (BX_ENABLED(BX_PLATFORM_LINUX) )
				{
					score += RendererType::Vulkan     == renderer ? 50 : 0;
					score += RendererType::OpenGL     == renderer ? 40 : 0;
					score += RendererType::OpenGLES   == renderer ? 30 : 0;
					score += RendererType::Direct3D12 == renderer ? 20 : 0;
					score += RendererType::Direct3D11 == renderer ? 10 : 0;
				}
				else if constexpr (BX_ENABLED(BX_PLATFORM_OSX) )
				{
					score += RendererType::Metal    == renderer ? 20 : 0;
					score += RendererType::Vulkan   == renderer ? 10 : 0;
				}
				else if constexpr (BX_ENABLED(BX_PLATFORM_IOS) || BX_ENABLED(BX_PLATFORM_VISIONOS))
				{
					score += RendererType::Metal    == renderer ? 20 : 0;
				}
				else if constexpr (BX_ENABLED(0
					 ||  BX_PLATFORM_ANDROID
					 ||  BX_PLATFORM_EMSCRIPTEN
					 ||  BX_PLATFORM_RPI
					 ) )
				{
					score += RendererType::OpenGLES == renderer ? 20 : 0;
				}
				else if constexpr (BX_ENABLED(BX_PLATFORM_PS4) )
				{
					score += RendererType::Gnm      == renderer ? 20 : 0;
				}
				else if constexpr (BX_ENABLED(0
					 ||  BX_PLATFORM_XBOXONE
					 ||  BX_PLATFORM_WINRT
					 ) )
				{
					score += RendererType::Direct3D12 == renderer ? 20 : 0;
					score += RendererType::Direct3D11 == renderer ? 10 : 0;
				}

				scores[numScores++] = (score<<8) | uint8_t(renderer);
			}
		}

		bx::quickSort(scores, numScores, bx::compareDescending<int32_t>);

		RendererContextI* renderCtx = NULL;
		for (uint32_t ii = 0; ii < numScores; ++ii)
		{
			RendererType::Enum renderer = RendererType::Enum(scores[ii] & 0xff);
			renderCtx = s_rendererCreator[renderer].createFn(_init);
			if (NULL != renderCtx
			||  !_init.fallback)
			{
				break;
			}

			s_rendererCreator[renderer].supported = false;
		}

		return renderCtx;
	}

	void rendererDestroy(RendererContextI* _renderCtx)
	{
		if (NULL != _renderCtx)
		{
			s_rendererCreator[_renderCtx->getRendererType()].destroyFn();
		}
	}

	void Context::rendererExecCommands(CommandBuffer& _cmdbuf)
	{
		_cmdbuf.reset();

		bool end = false;

		if (NULL == m_renderCtx)
		{
			uint8_t command;
			_cmdbuf.read(command);

			switch (command)
			{
			case CommandBuffer::RendererShutdownEnd:
				m_exit = true;
				return;

			case CommandBuffer::End:
				return;

			default:
				{
					BX_ASSERT(CommandBuffer::RendererInit == command
						, "RendererInit must be the first command in command buffer before initialization. Unexpected command %d?"
						, command
						);
					BX_ASSERT(!m_rendererInitialized, "This shouldn't happen! Bad synchronization?");

					Init init;
					_cmdbuf.read(init);

					m_renderCtx = rendererCreate(init);

					m_rendererInitialized = NULL != m_renderCtx;

					if (!m_rendererInitialized)
					{
						_cmdbuf.read(command);
						BX_ASSERT(CommandBuffer::End == command, "Unexpected command %d?"
							, command
							);
						return;
					}
				}
				break;
			}
		}

		do
		{
			uint8_t command;
			_cmdbuf.read(command);

			switch (command)
			{
			case CommandBuffer::RendererShutdownBegin:
				{
					BX_ASSERT(m_rendererInitialized, "This shouldn't happen! Bad synchronization?");
					m_rendererInitialized = false;
				}
				break;

			case CommandBuffer::RendererShutdownEnd:
				{
					BX_ASSERT(!m_rendererInitialized && !m_exit, "This shouldn't happen! Bad synchronization?");

					rendererDestroy(m_renderCtx);
					m_renderCtx = NULL;

					m_exit = true;
				}
				[[fallthrough]];

			case CommandBuffer::End:
				end = true;
				break;

			case CommandBuffer::CreateIndexBuffer:
				{
					BGFX_PROFILER_SCOPE("CreateIndexBuffer", kColorResource);

					IndexBufferHandle handle;
					_cmdbuf.read(handle);

					const Memory* mem;
					_cmdbuf.read(mem);

					uint16_t flags;
					_cmdbuf.read(flags);

					m_renderCtx->createIndexBuffer(handle, mem, flags);

					release(mem);
				}
				break;

			case CommandBuffer::DestroyIndexBuffer:
				{
					BGFX_PROFILER_SCOPE("DestroyIndexBuffer", kColorResource);

					IndexBufferHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyIndexBuffer(handle);
				}
				break;

			case CommandBuffer::CreateVertexLayout:
				{
					BGFX_PROFILER_SCOPE("CreateVertexLayout", kColorResource);

					VertexLayoutHandle handle;
					_cmdbuf.read(handle);

					VertexLayout layout;
					_cmdbuf.read(layout);

					m_renderCtx->createVertexLayout(handle, layout);
				}
				break;

			case CommandBuffer::DestroyVertexLayout:
				{
					BGFX_PROFILER_SCOPE("DestroyVertexLayout", kColorResource);

					VertexLayoutHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyVertexLayout(handle);
				}
				break;

			case CommandBuffer::CreateVertexBuffer:
				{
					BGFX_PROFILER_SCOPE("CreateVertexBuffer", kColorResource);

					VertexBufferHandle handle;
					_cmdbuf.read(handle);

					const Memory* mem;
					_cmdbuf.read(mem);

					VertexLayoutHandle layoutHandle;
					_cmdbuf.read(layoutHandle);

					uint16_t flags;
					_cmdbuf.read(flags);

					m_renderCtx->createVertexBuffer(handle, mem, layoutHandle, flags);

					release(mem);
				}
				break;

			case CommandBuffer::DestroyVertexBuffer:
				{
					BGFX_PROFILER_SCOPE("DestroyVertexBuffer", kColorResource);

					VertexBufferHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyVertexBuffer(handle);
				}
				break;

			case CommandBuffer::CreateDynamicIndexBuffer:
				{
					BGFX_PROFILER_SCOPE("CreateDynamicIndexBuffer", kColorResource);

					IndexBufferHandle handle;
					_cmdbuf.read(handle);

					uint32_t size;
					_cmdbuf.read(size);

					uint16_t flags;
					_cmdbuf.read(flags);

					m_renderCtx->createDynamicIndexBuffer(handle, size, flags);
				}
				break;

			case CommandBuffer::UpdateDynamicIndexBuffer:
				{
					BGFX_PROFILER_SCOPE("UpdateDynamicIndexBuffer", kColorResource);

					IndexBufferHandle handle;
					_cmdbuf.read(handle);

					uint32_t offset;
					_cmdbuf.read(offset);

					uint32_t size;
					_cmdbuf.read(size);

					const Memory* mem;
					_cmdbuf.read(mem);

					m_renderCtx->updateDynamicIndexBuffer(handle, offset, size, mem);

					release(mem);
				}
				break;

			case CommandBuffer::DestroyDynamicIndexBuffer:
				{
					BGFX_PROFILER_SCOPE("DestroyDynamicIndexBuffer", kColorResource);

					IndexBufferHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyDynamicIndexBuffer(handle);
				}
				break;

			case CommandBuffer::CreateDynamicVertexBuffer:
				{
					BGFX_PROFILER_SCOPE("CreateDynamicVertexBuffer", kColorResource);

					VertexBufferHandle handle;
					_cmdbuf.read(handle);

					uint32_t size;
					_cmdbuf.read(size);

					uint16_t flags;
					_cmdbuf.read(flags);

					m_renderCtx->createDynamicVertexBuffer(handle, size, flags);
				}
				break;

			case CommandBuffer::UpdateDynamicVertexBuffer:
				{
					BGFX_PROFILER_SCOPE("UpdateDynamicVertexBuffer", kColorResource);

					VertexBufferHandle handle;
					_cmdbuf.read(handle);

					uint32_t offset;
					_cmdbuf.read(offset);

					uint32_t size;
					_cmdbuf.read(size);

					const Memory* mem;
					_cmdbuf.read(mem);

					m_renderCtx->updateDynamicVertexBuffer(handle, offset, size, mem);

					release(mem);
				}
				break;

			case CommandBuffer::DestroyDynamicVertexBuffer:
				{
					BGFX_PROFILER_SCOPE("DestroyDynamicVertexBuffer", kColorResource);

					VertexBufferHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyDynamicVertexBuffer(handle);
				}
				break;

			case CommandBuffer::CreateTransientStaging:
				{
					BGFX_PROFILER_SCOPE("CreateTransientStaging", kColorResource);

					uint16_t idx;
					_cmdbuf.read(idx);

					m_renderCtx->createTransientStaging(idx, &m_transientStaging[idx]);
				}
				break;

			case CommandBuffer::DestroyTransientStaging:
				{
					BGFX_PROFILER_SCOPE("DestroyTransientStaging", kColorResource);

					uint16_t idx;
					_cmdbuf.read(idx);

					m_renderCtx->destroyTransientStaging(idx, &m_transientStaging[idx]);
				}
				break;

			case CommandBuffer::CreateShader:
				{
					BGFX_PROFILER_SCOPE("CreateShader", kColorResource);

					ShaderHandle handle;
					_cmdbuf.read(handle);

					const Memory* mem;
					_cmdbuf.read(mem);

					m_renderCtx->createShader(handle, mem);

					release(mem);
				}
				break;

			case CommandBuffer::DestroyShader:
				{
					BGFX_PROFILER_SCOPE("DestroyShader", kColorResource);

					ShaderHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyShader(handle);
				}
				break;

			case CommandBuffer::CreateProgram:
				{
					BGFX_PROFILER_SCOPE("CreateProgram", kColorResource);

					ProgramHandle handle;
					_cmdbuf.read(handle);

					ShaderHandle vsh;
					_cmdbuf.read(vsh);

					ShaderHandle fsh;
					_cmdbuf.read(fsh);

					m_renderCtx->createProgram(handle, vsh, fsh);
				}
				break;

			case CommandBuffer::DestroyProgram:
				{
					BGFX_PROFILER_SCOPE("DestroyProgram", kColorResource);

					ProgramHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyProgram(handle);
				}
				break;

			case CommandBuffer::CreateTexture:
				{
					BGFX_PROFILER_SCOPE("CreateTexture", kColorResource);

					TextureHandle handle;
					_cmdbuf.read(handle);

					const Memory* mem;
					_cmdbuf.read(mem);

					uint64_t flags;
					_cmdbuf.read(flags);

					uint8_t skip;
					_cmdbuf.read(skip);

					uint64_t external;
					_cmdbuf.read(external);

					void* ptr = m_renderCtx->createTexture(handle, mem, flags, skip, external);

					if (NULL != ptr)
					{
						setDirectAccessPtr(handle, ptr);
					}

					bx::MemoryReader reader(mem->data, mem->size);
					bx::Error err;

					uint32_t magic;
					bx::read(&reader, magic, &err);

					if (kChunkMagicTex == magic)
					{
						TextureCreate tc;
						bx::read(&reader, tc, &err);

						if (NULL != tc.m_mem)
						{
							release(tc.m_mem);
						}
					}

					release(mem);
				}
				break;

			case CommandBuffer::UpdateTexture:
				{
					BGFX_PROFILER_SCOPE("UpdateTexture", kColorResource);

					if (m_textureUpdateBatch.isFull() )
					{
						flushTextureUpdateBatch(_cmdbuf);
					}

					uint32_t value = _cmdbuf.m_pos;

					TextureHandle handle;
					_cmdbuf.read(handle);

					uint8_t side;
					_cmdbuf.read(side);

					uint8_t mip;
					_cmdbuf.read(mip);

					_cmdbuf.skip<Rect>();
					_cmdbuf.skip<uint16_t>();
					_cmdbuf.skip<uint16_t>();
					_cmdbuf.skip<uint16_t>();
					_cmdbuf.skip<Memory*>();

					uint32_t key = (handle.idx<<16)
						| (side<<8)
						| mip
						;

					m_textureUpdateBatch.add(key, value);
				}
				break;

			case CommandBuffer::ClearTexture:
				{
					BGFX_PROFILER_SCOPE("ClearTexture", kColorResource);

					TextureHandle handle;
					_cmdbuf.read(handle);

					uint8_t mip;
					_cmdbuf.read(mip);

					uint8_t numMips;
					_cmdbuf.read(numMips);

					uint16_t layer;
					_cmdbuf.read(layer);

					uint16_t numLayers;
					_cmdbuf.read(numLayers);

					flushTextureUpdateBatch(_cmdbuf);

					m_renderCtx->clearTexture(handle, mip, numMips, layer, numLayers);
				}
				break;

			case CommandBuffer::ReadTexture:
				{
					BGFX_PROFILER_SCOPE("ReadTexture", kColorResource);

					TextureHandle handle;
					_cmdbuf.read(handle);

					void* data;
					_cmdbuf.read(data);

					uint16_t layer;
					_cmdbuf.read(layer);

					uint8_t mip;
					_cmdbuf.read(mip);

					m_renderCtx->readTexture(handle, data, layer, mip);
				}
				break;

			case CommandBuffer::ReadBuffer:
				{
					BGFX_PROFILER_SCOPE("ReadBuffer", kColorResource);

					Handle handle;
					_cmdbuf.read(handle);

					void* data;
					_cmdbuf.read(data);

					uint32_t offset;
					_cmdbuf.read(offset);

					uint32_t size;
					_cmdbuf.read(size);

					m_renderCtx->readBuffer(handle, data, offset, size);
				}
				break;

			case CommandBuffer::ResizeTexture:
				{
					BGFX_PROFILER_SCOPE("ResizeTexture", kColorResource);

					TextureHandle handle;
					_cmdbuf.read(handle);

					uint16_t width;
					_cmdbuf.read(width);

					uint16_t height;
					_cmdbuf.read(height);

					uint8_t numMips;
					_cmdbuf.read(numMips);

					uint16_t numLayers;
					_cmdbuf.read(numLayers);

					m_renderCtx->resizeTexture(handle, width, height, numMips, numLayers);
				}
				break;

			case CommandBuffer::DestroyTexture:
				{
					BGFX_PROFILER_SCOPE("DestroyTexture", kColorResource);

					TextureHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyTexture(handle);
				}
				break;

			case CommandBuffer::CreateFrameBuffer:
				{
					BGFX_PROFILER_SCOPE("CreateFrameBuffer", kColorResource);

					FrameBufferHandle handle;
					_cmdbuf.read(handle);

					uint8_t type;
					_cmdbuf.read(type);

					if (1 == type) // window (nwh) swap chain
					{
						m_renderCtx->createFrameBuffer(handle, readSwapChain(_cmdbuf) );
					}
					else
					{
						uint8_t num;
						_cmdbuf.read(num);

						Attachment attachment[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
						_cmdbuf.read(attachment, sizeof(Attachment) * num);

						m_renderCtx->createFrameBuffer(handle, num, attachment);
					}
				}
				break;

			case CommandBuffer::ResizeFrameBuffer:
				{
					BGFX_PROFILER_SCOPE("ResizeFrameBuffer", kColorResource);

					FrameBufferHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->resizeFrameBuffer(handle, readSwapChain(_cmdbuf) );
				}
				break;

			case CommandBuffer::DestroyFrameBuffer:
				{
					BGFX_PROFILER_SCOPE("DestroyFrameBuffer", kColorResource);

					FrameBufferHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyFrameBuffer(handle);
				}
				break;

			case CommandBuffer::CreateUniform:
				{
					BGFX_PROFILER_SCOPE("CreateUniform", kColorResource);

					UniformHandle handle;
					_cmdbuf.read(handle);

					UniformType::Enum type;
					_cmdbuf.read(type);

					uint16_t num;
					_cmdbuf.read(num);

					uint8_t len;
					_cmdbuf.read(len);

					const char* name = (const char*)_cmdbuf.skip(len);

					m_renderCtx->createUniform(handle, type, num, name);
				}
				break;

			case CommandBuffer::DestroyUniform:
				{
					BGFX_PROFILER_SCOPE("DestroyUniform", kColorResource);

					UniformHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->destroyUniform(handle);
				}
				break;

			case CommandBuffer::UpdateViewName:
				{
					BGFX_PROFILER_SCOPE("UpdateViewName", kColorResource);

					uint16_t idx;
					_cmdbuf.read(idx);

					uint16_t len;
					_cmdbuf.read(len);

					const char* name = (const char*)_cmdbuf.skip(len);

					bx::strCopy(m_viewNames.data(idx)
						, ViewNameArena::kNameSize-BGFX_CONFIG_MAX_VIEW_NAME_RESERVED
						, name
						);
				}
				break;

			case CommandBuffer::InvalidateOcclusionQuery:
				{
					BGFX_PROFILER_SCOPE("InvalidateOcclusionQuery", kColorResource);

					OcclusionQueryHandle handle;
					_cmdbuf.read(handle);

					m_renderCtx->invalidateOcclusionQuery(handle);
				}
				break;

			case CommandBuffer::SetName:
				{
					BGFX_PROFILER_SCOPE("SetName", kColorResource);

					Handle handle;
					_cmdbuf.read(handle);

					uint16_t len;
					_cmdbuf.read(len);

					const char* name = (const char*)_cmdbuf.skip(len);

					m_renderCtx->setName(handle, name, len-1);
				}
				break;

			default:
				BX_ASSERT(false, "Invalid command: %d", command);
				break;
			}
		} while (!end);

		flushTextureUpdateBatch(_cmdbuf);
	}

	uint32_t topologyConvert(TopologyConvert::Enum _conversion, void* _dst, uint32_t _dstSize, const void* _indices, uint32_t _numIndices, bool _index32)
	{
		return topologyConvert(_conversion, _dst, _dstSize, _indices, _numIndices, _index32, g_allocatorBlk);
	}

	void topologySortTriList(TopologySort::Enum _sort, void* _dst, uint32_t _dstSize, const float _dir[3], const float _pos[3], const void* _vertices, uint32_t _stride, const void* _indices, uint32_t _numIndices, bool _index32)
	{
		topologySortTriList(_sort, _dst, _dstSize, _dir, _pos, _vertices, _stride, _indices, _numIndices, _index32, g_allocatorBlk);
	}

	uint8_t getSupportedRenderers(uint8_t _max, RendererType::Enum* _enum)
	{
		_enum = _max == 0 ? NULL : _enum;

		uint8_t num = 0;
		for (uint8_t ii = 0; ii < RendererType::Count; ++ii)
		{
			if (!s_rendererCreator[ii].supported)
			{
				continue;
			}

			if (NULL == _enum)
			{
				num++;
			}
			else if (num < _max)
			{
				_enum[num++] = RendererType::Enum(ii);
			}
		}

		return num;
	}

	const char* getRendererName(RendererType::Enum _type)
	{
		BX_ASSERT(_type < RendererType::Count, "Invalid renderer type %d.", _type);
		return s_rendererCreator[_type].name;
	}

	PlatformData::PlatformData()
		: context(NULL)
		, queue(NULL)
		, type(NativeWindowHandleType::Default)
	{
	}

	SwapChain::SwapChain()
		: nwh(NULL)
		, ndt(NULL)
		, width(0)
		, height(0)
		, flags(BGFX_SWAP_CHAIN_NONE)
		, formatColor(TextureFormat::Count)
		, colorSpace(ColorSpace::Count)
		, formatDepthStencil(TextureFormat::Count)
		, depth(BGFX_INVALID_HANDLE)
		, numBackBuffers(0)
		, maxFrameLatency(0)
	{
	}

	Init::Limits::Limits()
		: maxEncoders(BGFX_CONFIG_DEFAULT_MAX_ENCODERS)
		, numDrawCalls(BX_ENABLED(BGFX_CONFIG_DYNAMIC_FRAME_STORAGE)
				? BGFX_CONFIG_DRAW_CALL_BLOCK
				: BGFX_CONFIG_MAX_DRAW_CALLS
				)
		, numDrawCallPeakFrames(60)
		, minViews(bx::min<uint32_t>(BGFX_CONFIG_MIN_VIEWS, BGFX_CONFIG_MAX_VIEWS) )
		, minResourceCbSize(BGFX_CONFIG_MIN_RESOURCE_COMMAND_BUFFER_SIZE)
		, minTransientVbSize(BGFX_CONFIG_MIN_TRANSIENT_VERTEX_BUFFER_SIZE)
		, minTransientIbSize(BGFX_CONFIG_MIN_TRANSIENT_INDEX_BUFFER_SIZE)
		, minUniformBufferSize(BGFX_CONFIG_MIN_UNIFORM_BUFFER_SIZE)
		, minUniformCacheSize(BGFX_CONFIG_MIN_UNIFORM_CACHE_SIZE)
		, numTransientKeepFrames(BGFX_CONFIG_TRANSIENT_KEEP_FRAMES)
	{
	}

	Init::Init()
		: type(RendererType::Count)
		, backendType(RendererType::Count)
		, vendorId(BGFX_PCI_ID_NONE)
		, deviceId(0)
		, capabilities(UINT64_MAX)
		, debug(BX_ENABLED(BGFX_CONFIG_DEBUG) )
		, diagnostics(BGFX_DIAGNOSTIC_NONE)
		, profile(BX_ENABLED(BGFX_CONFIG_DEBUG_ANNOTATION) )
		, fallback(true)
		, videoDecode(false)
		, reset(BGFX_RESET_NONE)
		, callback(NULL)
		, allocator(NULL)
	{
		swapChain.width              = 1280;
		swapChain.height             = 720;
		swapChain.formatColor        = TextureFormat::BGRA8;
		swapChain.formatDepthStencil = TextureFormat::D24S8;
		swapChain.numBackBuffers     = 2;
	}

	void Attachment::init(TextureHandle _handle, Access::Enum _access, uint16_t _layer, uint16_t _numLayers, uint16_t _mip, uint8_t _flags)
	{
		access    = _access;
		handle    = _handle;
		mip       = _mip;
		layer     = _layer;
		numLayers = _numLayers;
		flags     = _flags;
	}

	bool init(const Init& _userInit)
	{
		if (NULL != s_ctx)
		{
			BX_TRACE("bgfx is already initialized.");
			return false;
		}

		Init init = _userInit;

		init.limits.maxEncoders       = bx::clamp<uint16_t>(init.limits.maxEncoders, 1, (0 != BGFX_CONFIG_MULTITHREADED) ? 128 : 1);
		init.limits.numDrawCalls      = alignDrawCalls(bx::max(init.limits.numDrawCalls, kDrawCallBlock) );
		init.limits.minViews          = bx::alignUp(bx::clamp<uint32_t>(init.limits.minViews, kViewBlock, BGFX_CONFIG_MAX_VIEWS), kViewBlock);
		init.limits.minResourceCbSize = bx::min<uint32_t>(init.limits.minResourceCbSize, BGFX_CONFIG_MIN_RESOURCE_COMMAND_BUFFER_SIZE);

		BX_WARN(0 == init.limits.numTransientKeepFrames || BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES <= init.limits.numTransientKeepFrames
			, "Init::Limits::numTransientKeepFrames %d raised to the minimum %d."
			, init.limits.numTransientKeepFrames
			, BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES
			);
		init.limits.numTransientKeepFrames = 0 == init.limits.numTransientKeepFrames
			? 0
			: bx::max<uint32_t>(init.limits.numTransientKeepFrames, BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES)
			;

		struct ErrorState
		{
			enum Enum
			{
				Default,
				ContextAllocated,
			};
		};

		ErrorState::Enum errorState = ErrorState::Default;

		if (NULL != init.allocator)
		{
			g_allocator = init.allocator;
		}
		else
		{
			bx::DefaultAllocator allocator;
			g_allocator =
				s_allocatorStub = BX_NEW(&allocator, AllocatorStub);
		}

		g_allocatorBlk =
			s_allocatorBlk = BX_NEW(g_allocator, bx::PointerAllocator)(g_allocator);
		g_allocatorHandle = g_allocatorBlk->getHandle();

		if (NULL != init.callback)
		{
			g_callback = init.callback;
		}
		else
		{
			g_callback =
				s_callbackStub = BX_NEW(g_allocator, CallbackStub);
		}

		bx::memSet(&g_caps, 0, sizeof(g_caps) );
		g_caps.colorSpace[ColorSpace::Srgb] = true;
		g_caps.limits.maxDrawCalls = BX_ENABLED(BGFX_CONFIG_DYNAMIC_FRAME_STORAGE)
			? BGFX_CONFIG_MAX_DRAW_CALLS
			: init.limits.numDrawCalls
			;
		g_caps.limits.maxBlits                = BGFX_CONFIG_MAX_BLIT_ITEMS;
		g_caps.limits.maxTextureSize          = 0;
		g_caps.limits.maxTextureLayers        = 1;
		g_caps.limits.maxViews                = BGFX_CONFIG_MAX_VIEWS;
		g_caps.limits.maxFrameBuffers         = BGFX_CONFIG_MAX_FRAME_BUFFERS;
		g_caps.limits.maxPrograms             = BGFX_CONFIG_MAX_PROGRAMS;
		g_caps.limits.maxShaders              = BGFX_CONFIG_MAX_SHADERS;
		g_caps.limits.maxTextures             = BGFX_CONFIG_MAX_TEXTURES;
		g_caps.limits.maxTextureSamplers      = BGFX_CONFIG_MAX_TEXTURE_SAMPLERS;
		g_caps.limits.maxComputeBindings      = 0;
		g_caps.limits.maxInstanceData         = BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT;
		g_caps.limits.maxVertexLayouts        = BGFX_CONFIG_MAX_VERTEX_LAYOUTS;
		g_caps.limits.maxVertexStreams        = 1;
		g_caps.limits.maxVertexAttributes     = 16;
		g_caps.limits.maxIndexBuffers         = BGFX_CONFIG_MAX_INDEX_BUFFERS;
		g_caps.limits.maxVertexBuffers        = BGFX_CONFIG_MAX_VERTEX_BUFFERS;
		g_caps.limits.maxDynamicIndexBuffers  = BGFX_CONFIG_MAX_DYNAMIC_INDEX_BUFFERS;
		g_caps.limits.maxDynamicVertexBuffers = BGFX_CONFIG_MAX_DYNAMIC_VERTEX_BUFFERS;
		g_caps.limits.maxUniforms             = BGFX_CONFIG_MAX_UNIFORMS;
		g_caps.limits.maxOcclusionQueries     = BGFX_CONFIG_MAX_OCCLUSION_QUERIES;
		g_caps.limits.maxFBAttachments        = 1;
		g_caps.limits.maxEncoders             = init.limits.maxEncoders;
		g_caps.limits.minResourceCbSize       = init.limits.minResourceCbSize;
		g_caps.limits.minTransientVbSize      = init.limits.minTransientVbSize;
		g_caps.limits.minTransientIbSize      = init.limits.minTransientIbSize;
		g_caps.limits.minUniformBufferSize    = init.limits.minUniformBufferSize;
		g_caps.limits.minUniformCacheSize     = init.limits.minUniformCacheSize;
		g_caps.limits.blitRowPitchAlign       = 1;
		g_caps.limits.blitOffsetAlign         = 1;

		g_caps.vendorId = init.vendorId;
		g_caps.deviceId = init.deviceId;

		BX_TRACE("Init...");

		// bgfx 1.104.7082
		//      ^ ^^^ ^^^^
		//      | |   +--- Commit number  (https://github.com/bkaradzic/bgfx / git rev-list --count HEAD)
		//      | +------- API version    (from https://github.com/bkaradzic/bgfx/blob/master/scripts/bgfx.idl#L4)
		//      +--------- Major revision (always 1)
		BX_TRACE("Version 1.%d.%d (commit: " BGFX_REV_SHA1 ")", BGFX_API_VERSION, BGFX_REV_NUMBER);

		errorState = ErrorState::ContextAllocated;

		s_ctx = BX_PLACEMENT_NEW(bx::allocPtr(g_allocatorBlk, sizeof(Context), Context::kAlignment), Context);
		Context* ctx = s_ctx;
		if (ctx->init(init) )
		{
			BX_TRACE("Init complete.");
			return true;
		}

		BX_TRACE("Init failed.");

		switch (errorState)
		{
		case ErrorState::ContextAllocated:
			bx::deletePtr(ctx);
			s_ctx = NULL;
			[[fallthrough]];

		case ErrorState::Default:
			memoryCheckLeaks();

			if (NULL != s_callbackStub)
			{
				bx::deleteObject(g_allocator, s_callbackStub);
				s_callbackStub = NULL;
			}

			bx::deleteObject(g_allocator, s_allocatorBlk);
			s_allocatorBlk = NULL;
			g_allocatorBlk = NULL;
			g_allocatorHandle = { bx::kAllocatorHandleDefault };

			if (NULL != s_allocatorStub)
			{
				bx::DefaultAllocator allocator;
				bx::deleteObject(&allocator, s_allocatorStub);
				s_allocatorStub = NULL;
			}

			s_threadIndex = 0;
			g_callback    = NULL;
			g_allocator   = NULL;
			break;
		}

		return false;
	}

	void shutdown()
	{
		BX_TRACE("Shutdown...");

		BGFX_CHECK_API_THREAD();
		Context* ctx = s_ctx; // it's going to be NULLd inside shutdown.
		ctx->shutdown();
		BX_ASSERT(NULL == s_ctx, "bgfx is should be uninitialized here.");

		bx::deletePtr(ctx);

		memoryCheckLeaks();

		bx::deleteObject(g_allocator, s_allocatorBlk);
		s_allocatorBlk = NULL;
		g_allocatorBlk = NULL;
		g_allocatorHandle = { bx::kAllocatorHandleDefault };

		BX_TRACE("Shutdown complete.");

		if (NULL != s_allocatorStub)
		{
			s_allocatorStub->checkLeaks();
		}

		if (NULL != s_callbackStub)
		{
			bx::deleteObject(g_allocator, s_callbackStub);
			s_callbackStub = NULL;
		}

		if (NULL != s_allocatorStub)
		{
			bx::DefaultAllocator allocator;
			bx::deleteObject(&allocator, s_allocatorStub);
			s_allocatorStub = NULL;
		}

		s_threadIndex = 0;
		g_callback    = NULL;
		g_allocator   = NULL;
	}

	void reset(uint32_t _flags, const SwapChain* _swapChain)
	{
		BGFX_CHECK_API_THREAD();
		BX_ASSERT(0 == (_flags&BGFX_RESET_RESERVED_MASK), "Do not set reset reserved flags!");
		BX_ASSERT(BGFX_RESET_LOW_LATENCY_MASK != (_flags&BGFX_RESET_LOW_LATENCY_MASK), "Set either `BGFX_RESET_LOW_LATENCY_ON` or `BGFX_RESET_LOW_LATENCY_BOOST`, not both!");
		s_ctx->reset(_flags, _swapChain);
	}

	Encoder* begin(bool _forceNewEncoder)
	{
		return s_ctx->begin(_forceNewEncoder);
	}

#define BGFX_ENCODER(_func) reinterpret_cast<EncoderImpl*>(this)->_func

	void Encoder::setMarker(const char* _name, int32_t _len)
	{
		BGFX_ENCODER(setMarker(bx::StringView(_name, _len) ) );
	}

	void Encoder::setState(uint64_t _state, uint32_t _rgba)
	{
		BX_ASSERT(0 == (_state&BGFX_STATE_RESERVED_MASK), "Do not set state reserved flags!");
		BGFX_ENCODER(setState(_state, _rgba) );
	}

	void Encoder::setCondition(OcclusionQueryHandle _handle, bool _visible)
	{
		BGFX_ENCODER(setCondition(_handle, _visible) );
	}

	void Encoder::setStencil(uint32_t _fstencil, uint32_t _bstencil)
	{
		BGFX_ENCODER(setStencil(_fstencil, _bstencil) );
	}

	void Encoder::setSampleMask(uint32_t _mask)
	{
		BGFX_ENCODER(setSampleMask(_mask) );
	}

	uint16_t Encoder::setScissor(uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height)
	{
		return BGFX_ENCODER(setScissor(_x, _y, _width, _height) );
	}

	void Encoder::setScissor(uint16_t _cache)
	{
		BGFX_ENCODER(setScissor(_cache) );
	}

	uint16_t Encoder::setDepthControl(int32_t _constant, float _slopeScale, float _clamp, bool _depthClamp)
	{
		return BGFX_ENCODER(setDepthControl(_constant, _slopeScale, _clamp, _depthClamp) );
	}

	void Encoder::setDepthControl(uint16_t _cache)
	{
		BGFX_ENCODER(setDepthControl(_cache) );
	}

	uint32_t Encoder::setTransform(const void* _mtx, uint16_t _num)
	{
		return BGFX_ENCODER(setTransform(_mtx, _num) );
	}

	uint32_t Encoder::allocTransform(Transform* _transform, uint16_t _num)
	{
		return BGFX_ENCODER(allocTransform(_transform, _num) );
	}

	void Encoder::setTransform(uint32_t _cache, uint16_t _num)
	{
		BGFX_ENCODER(setTransform(_cache, _num) );
	}

	void Encoder::setUniform(UniformHandle _handle, const void* _value, uint16_t _num)
	{
		BGFX_CHECK_HANDLE("setUniform", s_ctx->m_uniformHandle, _handle);
		const UniformRef& uniform = s_ctx->m_uniformRef[_handle.idx];
		BX_ASSERT(uniform.m_freq == UniformFreq::Draw, "Setting uniform per draw call, but uniform is created with different bgfx::UniformFreq::Enum!");
		BX_ASSERT(isValid(_handle) && 0 < uniform.m_refCount, "Setting invalid uniform (handle %3d)!", _handle.idx);
		BX_ASSERT(_num == UINT16_MAX || uniform.m_num >= _num, "Truncated uniform update. %d (max: %d)", _num, uniform.m_num);
		BGFX_ENCODER(setUniform(uniform.m_type, _handle, _value, UINT16_MAX != _num ? _num : uniform.m_num) );
	}

	void Encoder::setUniformRef(UniformHandle _handle, const void* _ptr, uint16_t _num)
	{
		BGFX_CHECK_HANDLE("setUniformRef", s_ctx->m_uniformHandle, _handle);
		const UniformRef& uniform = s_ctx->m_uniformRef[_handle.idx];
		BX_ASSERT(uniform.m_freq == UniformFreq::Draw, "Setting uniform per draw call, but uniform is created with different bgfx::UniformFreq::Enum!");
		BX_ASSERT(isValid(_handle) && 0 < uniform.m_refCount, "Setting invalid uniform (handle %3d)!", _handle.idx);
		BX_ASSERT(_num == UINT16_MAX || uniform.m_num >= _num, "Truncated uniform update. %d (max: %d)", _num, uniform.m_num);
		BGFX_ENCODER(setUniformRef(uniform.m_type, _handle, _ptr, UINT16_MAX != _num ? _num : uniform.m_num) );
	}

	void Encoder::setIndexBuffer(IndexBufferHandle _handle)
	{
		setIndexBuffer(_handle, 0, UINT32_MAX);
	}

	void Encoder::setIndexBuffer(IndexBufferHandle _handle, uint32_t _firstIndex, uint32_t _numIndices)
	{
		BGFX_CHECK_HANDLE("setIndexBuffer", s_ctx->m_indexBufferHandle, _handle);
		const IndexBuffer& ib = s_ctx->m_indexBuffers[_handle.idx];
		BGFX_ENCODER(setIndexBuffer(_handle, ib, _firstIndex, _numIndices) );
	}

	void Encoder::setIndexBuffer(DynamicIndexBufferHandle _handle)
	{
		setIndexBuffer(_handle, 0, UINT32_MAX);
	}

	void Encoder::setIndexBuffer(DynamicIndexBufferHandle _handle, uint32_t _firstIndex, uint32_t _numIndices)
	{
		BGFX_CHECK_HANDLE("setIndexBuffer", s_ctx->m_dynamicIndexBufferHandle, _handle);
		const DynamicIndexBuffer& dib = s_ctx->m_dynamicIndexBuffers[_handle.idx];
		BGFX_ENCODER(setIndexBuffer(_handle, dib, _firstIndex, _numIndices) );
	}

	void Encoder::setIndexBuffer(const TransientIndexBuffer* _tib)
	{
		setIndexBuffer(_tib, 0, UINT32_MAX);
	}

	void Encoder::setIndexBuffer(const TransientIndexBuffer* _tib, uint32_t _firstIndex, uint32_t _numIndices)
	{
		BX_ASSERT(NULL != _tib, "_tib can't be NULL");
		BGFX_CHECK_HANDLE("setIndexBuffer", s_ctx->m_indexBufferHandle, _tib->handle);
		BGFX_ENCODER(setIndexBuffer(_tib, _firstIndex, _numIndices) );
	}

	void Encoder::setVertexBuffer(
		  uint8_t _stream
		, VertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle
	)
	{
		BGFX_CHECK_HANDLE("setVertexBuffer", s_ctx->m_vertexBufferHandle, _handle);
		BGFX_CHECK_HANDLE_INVALID_OK("setVertexBuffer", s_ctx->m_layoutHandle, _layoutHandle);
		BGFX_ENCODER(setVertexBuffer(_stream, _handle, _startVertex, _numVertices, _layoutHandle) );
	}

	void Encoder::setVertexBuffer(uint8_t _stream, VertexBufferHandle _handle)
	{
		setVertexBuffer(_stream, _handle, 0, UINT32_MAX);
	}

	void Encoder::setVertexBuffer(
		  uint8_t _stream
		, DynamicVertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle
		)
	{
		BGFX_CHECK_HANDLE("setVertexBuffer", s_ctx->m_dynamicVertexBufferHandle, _handle);
		BGFX_CHECK_HANDLE_INVALID_OK("setVertexBuffer", s_ctx->m_layoutHandle, _layoutHandle);
		const DynamicVertexBuffer& dvb = s_ctx->m_dynamicVertexBuffers[_handle.idx];
		BX_ASSERT(!isValid(_layoutHandle)
			|| s_ctx->m_vertexLayoutRef.m_stride[_layoutHandle.idx] == dvb.m_stride
			, "Vertex layout override stride (%d) must match dynamic vertex buffer layout stride (%d)."
			, s_ctx->m_vertexLayoutRef.m_stride[_layoutHandle.idx]
			, dvb.m_stride
			);
		BGFX_ENCODER(setVertexBuffer(_stream, _handle, dvb, _startVertex, _numVertices, _layoutHandle) );
	}

	void Encoder::setVertexBuffer(uint8_t _stream, DynamicVertexBufferHandle _handle)
	{
		setVertexBuffer(_stream, _handle, 0, UINT32_MAX);
	}

	void Encoder::setVertexBuffer(
		  uint8_t _stream
		, const TransientVertexBuffer* _tvb
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle
		)
	{
		BX_ASSERT(NULL != _tvb, "_tvb can't be NULL");
		BGFX_CHECK_HANDLE("setVertexBuffer", s_ctx->m_vertexBufferHandle, _tvb->handle);
		BGFX_CHECK_HANDLE_INVALID_OK("setVertexBuffer", s_ctx->m_layoutHandle, _layoutHandle);
		BX_ASSERT(!isValid(_layoutHandle)
			|| s_ctx->m_vertexLayoutRef.m_stride[_layoutHandle.idx] == _tvb->stride
			, "Vertex layout override stride (%d) must match transient vertex buffer stride (%d)."
			, s_ctx->m_vertexLayoutRef.m_stride[_layoutHandle.idx]
			, _tvb->stride
			);
		BGFX_ENCODER(setVertexBuffer(_stream, _tvb, _startVertex, _numVertices, _layoutHandle) );
	}

	void Encoder::setVertexBuffer(uint8_t _stream, const TransientVertexBuffer* _tvb)
	{
		setVertexBuffer(_stream, _tvb, 0, UINT32_MAX);
	}

	void Encoder::setVertexCount(uint32_t _numVertices)
	{
		BGFX_ENCODER(setVertexCount(_numVertices) );
	}

	void Encoder::setInstanceDataBuffer(const InstanceDataBuffer* _idb)
	{
		setInstanceDataBuffer(_idb, 0, UINT32_MAX);
	}

	void Encoder::setInstanceDataBuffer(const InstanceDataBuffer* _idb, uint32_t _start, uint32_t _num)
	{
		BX_ASSERT(NULL != _idb, "_idb can't be NULL");
		BGFX_ENCODER(setInstanceDataBuffer(_idb, _start, _num) );
	}

	void Encoder::setInstanceDataBuffer(VertexBufferHandle _handle, uint32_t _startVertex, uint32_t _num)
	{
		BGFX_CHECK_HANDLE("setInstanceDataBuffer", s_ctx->m_vertexBufferHandle, _handle);
		const VertexBuffer& vb = s_ctx->m_vertexBuffers[_handle.idx];
		BGFX_ENCODER(setInstanceDataBuffer(_handle, _startVertex, _num, vb.m_stride) );
	}

	void Encoder::setInstanceDataBuffer(DynamicVertexBufferHandle _handle, uint32_t _startVertex, uint32_t _num)
	{
		BGFX_CHECK_HANDLE("setInstanceDataBuffer", s_ctx->m_dynamicVertexBufferHandle, _handle);
		const DynamicVertexBuffer& dvb = s_ctx->m_dynamicVertexBuffers[_handle.idx];
		BGFX_ENCODER(setInstanceDataBuffer(_handle, dvb, _startVertex, _num) );
	}

	void Encoder::setInstanceCount(uint32_t _numInstances)
	{
		BGFX_ENCODER(setInstanceCount(_numInstances) );
	}

	inline bool isTransientCurrent(const TextureRef& _ref)
	{
		return !_ref.m_transient || s_ctx->m_submit->m_frameNum == _ref.m_transientFrame;
	}

	static void transientUse(EncoderImpl* _encoder, ViewId _id, TextureHandle _handle)
	{
		if (s_ctx->m_transientTextureBits.get(_handle.idx) )
		{
			_encoder->transientUse(_handle.idx, _id);
		}
	}

	void Encoder::setTexture(uint8_t _stage, UniformHandle _sampler, TextureHandle _handle, uint32_t _flags)
	{
		BGFX_CHECK_HANDLE("setTexture/UniformHandle", s_ctx->m_uniformHandle, _sampler);
		BGFX_CHECK_HANDLE_INVALID_OK("setTexture/TextureHandle", s_ctx->m_textureHandle, _handle);
		BX_ASSERT(_stage < g_caps.limits.maxTextureSamplers, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxTextureSamplers);

		if (isValid(_handle) )
		{
			const TextureRef& ref = s_ctx->m_textureRef[_handle.idx];
			BX_ASSERT(!ref.isReadBack()
				, "Can't sample from texture which was created with BGFX_TEXTURE_READ_BACK. This is CPU only texture."
				);
			BX_ASSERT(isTransientCurrent(ref)
				, "Transient texture (handle %d) used past the frame it was allocated in."
				, _handle.idx
				);
			BX_UNUSED(ref);
		}

		BGFX_ENCODER(setTexture(_stage, _sampler, _handle, _flags) );
	}

	void Encoder::setTexture(uint8_t _stage, UniformHandle _sampler, TextureHandle _handle, uint16_t _firstLayer, uint16_t _numLayers, uint8_t _firstMip, uint8_t _numMips, uint32_t _flags, uint8_t _lodMin, uint8_t _lodMax)
	{
		BGFX_CHECK_HANDLE("setTexture/UniformHandle", s_ctx->m_uniformHandle, _sampler);
		BGFX_CHECK_HANDLE_INVALID_OK("setTexture/TextureHandle", s_ctx->m_textureHandle, _handle);
		BX_ASSERT(_stage < g_caps.limits.maxTextureSamplers, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxTextureSamplers);

		if (isValid(_handle) )
		{
			const TextureRef& ref = s_ctx->m_textureRef[_handle.idx];
			BX_ASSERT(!ref.isReadBack()
				, "Can't sample from texture which was created with BGFX_TEXTURE_READ_BACK. This is CPU only texture."
				);
			BX_ASSERT(isTransientCurrent(ref)
				, "Transient texture (handle %d) used past the frame it was allocated in."
				, _handle.idx
				);
			BX_UNUSED(ref);
		}

		BGFX_ENCODER(setTexture(_stage, _sampler, _handle, _firstLayer, _numLayers, _firstMip, _numMips, _flags, _lodMin, _lodMax) );
	}

	void Encoder::touch(ViewId _id)
	{
		discard();
		submit(_id, BGFX_INVALID_HANDLE);
	}

	void Encoder::submit(ViewId _id, ProgramHandle _program, uint32_t _depth, uint8_t _flags)
	{
		OcclusionQueryHandle handle = BGFX_INVALID_HANDLE;
		submit(_id, _program, handle, _depth, _flags);
	}

	void Encoder::submit(ViewId _id, ProgramHandle _program, OcclusionQueryHandle _occlusionQuery, uint32_t _depth, uint8_t _flags)
	{
		BGFX_CHECK_HANDLE_INVALID_OK("submit", s_ctx->m_programHandle, _program);
		BGFX_CHECK_HANDLE_INVALID_OK("submit", s_ctx->m_occlusionQueryHandle, _occlusionQuery);
		BGFX_ENCODER(submit(_id, _program, _occlusionQuery, _depth, _flags) );
	}

	void Encoder::submit(ViewId _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint32_t _start, uint32_t _num, uint32_t _depth, uint8_t _flags)
	{
		BGFX_CHECK_HANDLE_INVALID_OK("submit", s_ctx->m_programHandle, _program);
		BGFX_CHECK_HANDLE("submit", s_ctx->m_vertexBufferHandle, _indirectHandle);
		BGFX_CHECK_CAPS(BGFX_CAPS_DRAW_INDIRECT, "Draw indirect is not supported!");
		BGFX_ENCODER(submit(_id, _program, _indirectHandle, _start, _num, _depth, _flags) );
	}

	void Encoder::submit(ViewId _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint32_t _start, IndexBufferHandle _numHandle, uint32_t _numIndex, uint32_t _numMax, uint32_t _depth, uint8_t _flags)
	{
		BGFX_CHECK_HANDLE_INVALID_OK("submit", s_ctx->m_programHandle, _program);
		BGFX_CHECK_HANDLE("submit", s_ctx->m_vertexBufferHandle, _indirectHandle);
		BGFX_CHECK_HANDLE("submit", s_ctx->m_indexBufferHandle, _numHandle);
		BGFX_CHECK_CAPS(BGFX_CAPS_DRAW_INDIRECT, "Draw indirect is not supported!");
		BGFX_CHECK_CAPS(BGFX_CAPS_DRAW_INDIRECT_COUNT, "Draw indirect count is not supported!");
		BGFX_ENCODER(submit(_id, _program, _indirectHandle, _start, _numHandle, _numIndex, _numMax, _depth, _flags) );
	}

	void Encoder::setBuffer(uint8_t _stage, IndexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BX_ASSERT(_stage < g_caps.limits.maxComputeBindings, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxComputeBindings);
		BGFX_CHECK_HANDLE("setBuffer", s_ctx->m_indexBufferHandle, _handle);
		BX_ASSERT(0 == _offset % kBufferBindingOffsetAlign, "Buffer binding offset %d is not a multiple of %d bytes.", _offset, kBufferBindingOffsetAlign);
		BGFX_ENCODER(setBuffer(_stage, _handle, _access, _offset, _size) );
	}

	void Encoder::setBuffer(uint8_t _stage, VertexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BX_ASSERT(_stage < g_caps.limits.maxComputeBindings, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxComputeBindings);
		BGFX_CHECK_HANDLE("setBuffer", s_ctx->m_vertexBufferHandle, _handle);
		BX_ASSERT(0 == _offset % kBufferBindingOffsetAlign, "Buffer binding offset %d is not a multiple of %d bytes.", _offset, kBufferBindingOffsetAlign);
		BGFX_ENCODER(setBuffer(_stage, _handle, _access, _offset, _size) );
	}

	void Encoder::setBuffer(uint8_t _stage, DynamicIndexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BX_ASSERT(_stage < g_caps.limits.maxComputeBindings, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxComputeBindings);
		BGFX_CHECK_HANDLE("setBuffer", s_ctx->m_dynamicIndexBufferHandle, _handle);
		BX_ASSERT(0 == _offset % kBufferBindingOffsetAlign, "Buffer binding offset %d is not a multiple of %d bytes.", _offset, kBufferBindingOffsetAlign);
		const DynamicIndexBuffer& dib = s_ctx->m_dynamicIndexBuffers[_handle.idx];
		BGFX_ENCODER(setBuffer(_stage, dib.m_handle, _access, _offset, _size) );
	}

	void Encoder::setBuffer(uint8_t _stage, DynamicVertexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BX_ASSERT(_stage < g_caps.limits.maxComputeBindings, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxComputeBindings);
		BGFX_CHECK_HANDLE("setBuffer", s_ctx->m_dynamicVertexBufferHandle, _handle);
		BX_ASSERT(0 == _offset % kBufferBindingOffsetAlign, "Buffer binding offset %d is not a multiple of %d bytes.", _offset, kBufferBindingOffsetAlign);
		const DynamicVertexBuffer& dvb = s_ctx->m_dynamicVertexBuffers[_handle.idx];
		BGFX_ENCODER(setBuffer(_stage, dvb.m_handle, _access, _offset, _size) );
	}

	void Encoder::setBuffer(uint8_t _stage, IndirectBufferHandle _handle, Access::Enum _access)
	{
		BX_ASSERT(_stage < g_caps.limits.maxComputeBindings, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxComputeBindings);
		BGFX_CHECK_HANDLE("setBuffer", s_ctx->m_vertexBufferHandle, _handle);
		VertexBufferHandle handle = { _handle.idx };
		BGFX_ENCODER(setBuffer(_stage, handle, _access) );
	}

	void Encoder::setImage(uint8_t _stage, TextureHandle _handle, uint8_t _mip, Access::Enum _access, TextureFormat::Enum _format)
	{
		setImage(_stage, _handle, 0, UINT16_MAX, _mip, _access, _format);
	}

	void Encoder::setImage(uint8_t _stage, TextureHandle _handle, uint16_t _firstLayer, uint16_t _numLayers, uint8_t _mip, Access::Enum _access, TextureFormat::Enum _format)
	{
		BX_ASSERT(_stage < g_caps.limits.maxComputeBindings, "Invalid stage %d (max %d).", _stage, g_caps.limits.maxComputeBindings);
		BGFX_CHECK_HANDLE_INVALID_OK("setImage/TextureHandle", s_ctx->m_textureHandle, _handle);
		_format = TextureFormat::Count == _format
			? TextureFormat::Enum(s_ctx->m_textureRef[_handle.idx].m_format)
			: _format
			;
		BX_ASSERT(_format != TextureFormat::BGRA8
			, "Can't use TextureFormat::BGRA8 with compute, use TextureFormat::RGBA8 instead."
			);

		if (isValid(_handle) )
		{
			const TextureRef& ref = s_ctx->m_textureRef[_handle.idx];
			BX_ASSERT(!ref.isReadBack()
				, "Can't texture (handle %d, '%s') which was created with BGFX_TEXTURE_READ_BACK with compute. This is CPU only texture."
				, _handle.idx
				, ref.m_name.getCPtr()
				);
			BX_ASSERT(isTransientCurrent(ref)
				, "Transient texture (handle %d) used past the frame it was allocated in."
				, _handle.idx
				);
			BX_ASSERT(false
				|| Access::Read == _access
				|| 0 != (ref.m_flags & BGFX_TEXTURE_COMPUTE_WRITE)
				, "Can't write to texture (handle %d, '%s') which was created without BGFX_TEXTURE_COMPUTE_WRITE flag."
				, _handle.idx
				, ref.m_name.getCPtr()
				);
			BX_UNUSED(ref);
		}

		BGFX_ENCODER(setImage(_stage, _handle, _firstLayer, _numLayers, _mip, _access, _format) );
	}

	void Encoder::dispatch(ViewId _id, ProgramHandle _program, uint32_t _numX, uint32_t _numY, uint32_t _numZ, uint8_t _flags)
	{
		BGFX_CHECK_CAPS(BGFX_CAPS_COMPUTE, "Compute is not supported!");
		BGFX_CHECK_HANDLE_INVALID_OK("dispatch", s_ctx->m_programHandle, _program);
		BGFX_ENCODER(dispatch(_id, _program, _numX, _numY, _numZ, _flags) );
	}

	void Encoder::dispatch(ViewId _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint32_t _start, uint32_t _num, uint8_t _flags)
	{
		BGFX_CHECK_CAPS(BGFX_CAPS_COMPUTE, "Compute is not supported!");
		BGFX_CHECK_HANDLE_INVALID_OK("dispatch", s_ctx->m_programHandle, _program);
		BGFX_CHECK_HANDLE("dispatch", s_ctx->m_vertexBufferHandle, _indirectHandle);
		BX_ASSERT(!isValid(_program) || !s_ctx->m_shaderRef[s_ctx->m_programRef[_program.idx].m_vsh.idx].m_hasNumWorkGroups
			, "Compute shader uses gl_NumWorkGroups, which is not supported with indirect dispatch."
			);
		BGFX_ENCODER(dispatch(_id, _program, _indirectHandle, _start, _num, _flags) );
	}

	void Encoder::discard(uint8_t _flags)
	{
		BGFX_ENCODER(discard(_flags) );
	}

	static void getTextureRegionDims(uint32_t& _width, uint32_t& _height, uint32_t& _depth, const TextureRef& _ref, uint8_t _mip)
	{
		_width  = bx::max<uint32_t>(1, _ref.m_width  >> _mip);
		_height = bx::max<uint32_t>(1, _ref.m_height >> _mip);
		_depth  = _ref.isCubeMap()
			? 6 * _ref.m_numLayers
			: _ref.m_numLayers > 1
			? _ref.m_numLayers
			: bx::max<uint32_t>(1, _ref.m_depth >> _mip)
			;
	}

	static void alignTextureRegion(uint16_t& _width, uint16_t& _height, TextureFormat::Enum _format)
	{
		if (bimg::isCompressed(bimg::TextureFormat::Enum(_format) ) )
		{
			const bimg::ImageBlockInfo& blockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(_format) );
			const uint32_t blockW = bx::max<uint32_t>(1, blockInfo.blockWidth);
			const uint32_t blockH = bx::max<uint32_t>(1, blockInfo.blockHeight);
			_width  = uint16_t( (uint32_t(_width  + blockW - 1) / blockW) * blockW);
			_height = uint16_t( (uint32_t(_height + blockH - 1) / blockH) * blockH);
		}
	}

	static uint32_t clampRegionExtent(uint32_t _dim, uint16_t _origin, uint16_t _extent)
	{
		return 0 == _extent
			? _dim - _origin
			: bx::min<uint32_t>(_dim, _origin + _extent) - _origin
			;
	}

	struct BufferLayout
	{
		uint32_t m_rowPitch;
		uint32_t m_slicePitch;
		uint32_t m_size;
	};

	static BufferLayout resolveBufferLayout(const BufferRegion& _region, TextureFormat::Enum _format, uint16_t _width, uint16_t _height, uint16_t _depth)
	{
		const uint32_t blockSize  = bimg::getBlockInfo(bimg::TextureFormat::Enum(_format) ).blockSize;
		const uint32_t tightPitch = calcTextureRegionPitch(_format, _width);
		const uint32_t numRows    = calcTextureRegionNumRows(_format, _height);
		const uint32_t numSlices  = bx::max<uint32_t>(1, _depth);

		const uint32_t rowPitch   = 0 == _region.rowPitch   ? tightPitch       : _region.rowPitch;
		const uint32_t slicePitch = 0 == _region.slicePitch ? rowPitch*numRows : _region.slicePitch;

		const BufferLayout layout =
		{
			.m_rowPitch   = rowPitch,
			.m_slicePitch = slicePitch,
			.m_size       = slicePitch*(numSlices - 1) + rowPitch*numRows,
		};

		BX_ASSERT(layout.m_rowPitch >= tightPitch
			, "Blit buffer row pitch is too small (%d < %d)."
			, layout.m_rowPitch
			, tightPitch
			);
		BX_ASSERT(0 == layout.m_rowPitch % blockSize
			, "Blit buffer row pitch (%d) must be multiple of texture format block size (%d)."
			, layout.m_rowPitch
			, blockSize
			);
		BX_UNUSED(blockSize);

		BX_ASSERT(layout.m_slicePitch >= layout.m_rowPitch*numRows
			, "Blit buffer slice pitch is too small (%d < %d)."
			, layout.m_slicePitch
			, layout.m_rowPitch*numRows
			);
		BX_ASSERT(0 == layout.m_slicePitch % layout.m_rowPitch
			, "Blit buffer slice pitch (%d) must be multiple of row pitch (%d)."
			, layout.m_slicePitch
			, layout.m_rowPitch
			);

		return layout;
	}

	static void checkBufferLayout(Frame* _frame, uint32_t _offset, const BufferLayout& _layout)
	{
		const Caps::Limits& limits = g_caps.limits;

		if (0 != _offset            % limits.blitOffsetAlign
		||  0 != _layout.m_rowPitch % limits.blitRowPitchAlign)
		{
			bx::atomicFetchAndAdd<uint32_t>(&_frame->m_numBlitRepack, 1);

			BX_WARN(false
				, "Blit buffer layout (offset %d, row pitch %d) is repacked by the renderer. "
				  "Use `BufferRegion::init` to match `Caps::Limits::blitOffsetAlign` (%d), and `blitRowPitchAlign` (%d)."
				, _offset
				, _layout.m_rowPitch
				, limits.blitOffsetAlign
				, limits.blitRowPitchAlign
				);
		}
	}

	void TextureRegion::init(TextureHandle _handle, uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height)
	{
		handle = _handle;
		mip    = 0;
		x      = _x;
		y      = _y;
		z      = 0;
		width  = _width;
		height = _height;
		depth  = 0;
	}

	void BufferRegion::init(BufferHandle _handle, uint32_t _offset, uint32_t _size)
	{
		handle     = _handle;
		offset     = _offset;
		size       = _size;
		rowPitch   = 0;
		slicePitch = 0;
	}

	void BufferRegion::init(const TextureRegion& _texture)
	{
		BGFX_CHECK_HANDLE("BufferRegion::init TextureHandle", s_ctx->m_textureHandle, _texture.handle);

		const TextureRef& ref = s_ctx->m_textureRef[_texture.handle.idx];
		const TextureFormat::Enum format = TextureFormat::Enum(ref.m_format);

		BX_ASSERT(_texture.mip < ref.m_numMips, "Invalid mip (%d > %d)", _texture.mip, ref.m_numMips - 1);

		uint32_t regionWidth, regionHeight, regionDepth;
		getTextureRegionDims(regionWidth, regionHeight, regionDepth, ref, _texture.mip);

		uint16_t width  = uint16_t(clampRegionExtent(regionWidth,  _texture.x, _texture.width ) );
		uint16_t height = uint16_t(clampRegionExtent(regionHeight, _texture.y, _texture.height) );

		alignTextureRegion(width, height, format);

		const Caps::Limits& limits = g_caps.limits;

		const uint32_t numRows   = calcTextureRegionNumRows(format, height);
		const uint32_t numSlices = bx::max<uint32_t>(1, clampRegionExtent(regionDepth, _texture.z, _texture.depth) );

		rowPitch   = bx::alignUp(calcTextureRegionPitch(format, width), limits.blitRowPitchAlign);
		slicePitch = bx::strideAlign(rowPitch*numRows, bx::lcm(rowPitch, limits.blitOffsetAlign) );
		offset     = bx::alignUp(offset, limits.blitOffsetAlign);
		size       = slicePitch*(numSlices - 1) + rowPitch*numRows;
	}

	void Encoder::blit(ViewId _id, const TextureRegion& _dst, const TextureRegion& _src)
	{
		BGFX_CHECK_HANDLE("blit/src TextureHandle", s_ctx->m_textureHandle, _src.handle);
		BGFX_CHECK_HANDLE("blit/dst TextureHandle", s_ctx->m_textureHandle, _dst.handle);

		const TextureRef& src = s_ctx->m_textureRef[_src.handle.idx];
		const TextureRef& dst = s_ctx->m_textureRef[_dst.handle.idx];
		BX_ASSERT(isTransientCurrent(src)
			, "Transient texture (handle %d) used past the frame it was allocated in."
			, _src.handle.idx
			);
		BX_ASSERT(isTransientCurrent(dst)
			, "Transient texture (handle %d) used past the frame it was allocated in."
			, _dst.handle.idx
			);

		BX_ASSERT(dst.isBlitDst()
			, "Blit destination texture (handle %d, '%s') is not created with `BGFX_TEXTURE_BLIT_DST` flag."
			, _dst.handle.idx
			, dst.m_name.getCPtr()
			);

		BX_ASSERT(src.m_format == dst.m_format
			, "Texture format must match (src %s, dst %s)."
			, bimg::getName(bimg::TextureFormat::Enum(src.m_format) )
			, bimg::getName(bimg::TextureFormat::Enum(dst.m_format) )
			);
		BX_ASSERT(_src.mip < src.m_numMips, "Invalid blit src mip (%d > %d)", _src.mip, src.m_numMips - 1);
		BX_ASSERT(_dst.mip < dst.m_numMips, "Invalid blit dst mip (%d > %d)", _dst.mip, dst.m_numMips - 1);

		uint32_t srcWidth, srcHeight, srcDepth;
		getTextureRegionDims(srcWidth, srcHeight, srcDepth, src, _src.mip);

		uint32_t dstWidth, dstHeight, dstDepth;
		getTextureRegionDims(dstWidth, dstHeight, dstDepth, dst, _dst.mip);

		BX_ASSERT(_src.x < srcWidth && _src.y < srcHeight && _src.z < srcDepth
			, "Blit src coordinates out of range (%d, %d, %d) >= (%d, %d, %d)"
			, _src.x, _src.y, _src.z
			, srcWidth, srcHeight, srcDepth
			);
		BX_ASSERT(_dst.x < dstWidth && _dst.y < dstHeight && _dst.z < dstDepth
			, "Blit dst coordinates out of range (%d, %d, %d) >= (%d, %d, %d)"
			, _dst.x, _dst.y, _dst.z
			, dstWidth, dstHeight, dstDepth
			);

		const uint32_t srcMipWidth  = srcWidth;
		const uint32_t srcMipHeight = srcHeight;
		const uint32_t dstMipWidth  = dstWidth;
		const uint32_t dstMipHeight = dstHeight;

		srcWidth  = clampRegionExtent(srcWidth,  _src.x, _src.width );
		srcHeight = clampRegionExtent(srcHeight, _src.y, _src.height);
		srcDepth  = clampRegionExtent(srcDepth,  _src.z, _src.depth );
		dstWidth  = clampRegionExtent(dstWidth,  _dst.x, _dst.width );
		dstHeight = clampRegionExtent(dstHeight, _dst.y, _dst.height);
		dstDepth  = clampRegionExtent(dstDepth,  _dst.z, _dst.depth );

		uint16_t width  = uint16_t(bx::min(srcWidth,  dstWidth ) );
		uint16_t height = uint16_t(bx::min(srcHeight, dstHeight) );
		const uint16_t depth = uint16_t(bx::min(srcDepth, dstDepth) );

		if (false
		||  src.isDepth()
		||  dst.isDepth()
		||  0 != ( (src.m_flags | dst.m_flags) & BGFX_TEXTURE_MSAA_SAMPLE) )
		{
			const bool whole = true
				&& 0 == (_src.x | _src.y | _dst.x | _dst.y)
				&& srcMipWidth  == dstMipWidth
				&& srcMipHeight == dstMipHeight
				&& width  == srcMipWidth
				&& height == srcMipHeight
				;

			BX_ASSERT(whole
				, "Blit of a depth or BGFX_TEXTURE_MSAA_SAMPLE texture must copy the whole mip (src %dx%d at (%d, %d), dst %dx%d at (%d, %d), size %dx%d)."
				, srcMipWidth, srcMipHeight, _src.x, _src.y
				, dstMipWidth, dstMipHeight, _dst.x, _dst.y
				, width, height
				);

			if (!whole)
			{
				return;
			}
		}

		alignTextureRegion(width, height, TextureFormat::Enum(src.m_format) );

		const BlitItem item =
		{
			.m_srcX   = _src.x,
			.m_srcY   = _src.y,
			.m_srcZ   = _src.z,
			.m_dstX   = _dst.x,
			.m_dstY   = _dst.y,
			.m_dstZ   = _dst.z,
			.m_width  = width,
			.m_height = height,
			.m_depth  = depth,
			.m_srcMip = _src.mip,
			.m_dstMip = _dst.mip,
			.m_src    = _src.handle,
			.m_dst    = _dst.handle,
		};

		transientUse(reinterpret_cast<EncoderImpl*>(this), _id, _src.handle);
		transientUse(reinterpret_cast<EncoderImpl*>(this), _id, _dst.handle);
		BGFX_ENCODER(blit(_id, item) );
	}

	void Encoder::blit(ViewId _id, const BufferRegion& _dst, const BufferRegion& _src)
	{
		const BufferRef src = s_ctx->getBufferRef("blit/src", _src.handle);
		const BufferRef dst = s_ctx->getBufferRef("blit/dst", _dst.handle);

		BX_ASSERT(isBufferReadable(src.m_flags)
			, "Blit source buffer (handle %d, '%s') is not created with any of `BGFX_BUFFER_COMPUTE_*`, or `BGFX_BUFFER_DRAW_INDIRECT` flags."
			, _src.handle.idx
			, getName(src.m_name)
			);
		BX_ASSERT(isBufferWritable(dst.m_flags)
			, "Blit destination buffer (handle %d, '%s') is not created with `BGFX_BUFFER_COMPUTE_WRITE`, or `BGFX_BUFFER_DRAW_INDIRECT` flag."
			, _dst.handle.idx
			, getName(dst.m_name)
			);

		BX_ASSERT(_src.offset <= src.m_size
			, "Blit src offset out of range (%d > %d)."
			, _src.offset
			, src.m_size
			);
		BX_ASSERT(_dst.offset <= dst.m_size
			, "Blit dst offset out of range (%d > %d)."
			, _dst.offset
			, dst.m_size
			);

		const uint32_t maxSize = bx::min(src.m_size - _src.offset, dst.m_size - _dst.offset);
		const uint32_t size    = 0 == _src.size ? maxSize : bx::min(_src.size, maxSize);

		BX_WARN(size == _src.size || 0 == _src.size
			, "Blit buffer size truncated (%d -> %d)."
			, _src.size
			, size
			);

		BX_ASSERT(src.m_handle.idx != dst.m_handle.idx
			|| src.m_handle.type != dst.m_handle.type
			, "Blit source and destination buffer must be different."
			);

		if (0 == size)
		{
			return;
		}

		const uint32_t srcOffset = src.m_offset + _src.offset;
		const uint32_t dstOffset = dst.m_offset + _dst.offset;

		BX_ASSERT(0 == (srcOffset|dstOffset|size) % 4
			, "Blit between buffers must be 4 byte aligned (src offset %d, dst offset %d, size %d)."
			, srcOffset
			, dstOffset
			, size
			);

		const BlitItem item =
		{
			.m_srcOffset = srcOffset,
			.m_dstOffset = dstOffset,
			.m_size      = size,
			.m_src       = src.m_handle,
			.m_dst       = dst.m_handle,
		};

		BGFX_ENCODER(blit(_id, item) );
	}

	void Encoder::blit(ViewId _id, const BufferRegion& _dst, const TextureRegion& _src)
	{
		BGFX_CHECK_HANDLE("blit/src TextureHandle", s_ctx->m_textureHandle, _src.handle);

		const TextureRef& src = s_ctx->m_textureRef[_src.handle.idx];
		const BufferRef   dst = s_ctx->getBufferRef("blit/dst", _dst.handle);
		BX_ASSERT(isTransientCurrent(src)
			, "Transient texture (handle %d) used past the frame it was allocated in."
			, _src.handle.idx
			);

		BX_ASSERT(isBufferWritable(dst.m_flags)
			, "Blit destination buffer (handle %d, '%s') is not created with `BGFX_BUFFER_COMPUTE_WRITE`, or `BGFX_BUFFER_DRAW_INDIRECT` flag."
			, _dst.handle.idx
			, getName(dst.m_name)
			);

		BX_ASSERT(1 == src.m_numSamples
			, "Can't blit multisampled texture (handle %d, '%s') into a buffer."
			, _src.handle.idx
			, src.m_name.getCPtr()
			);

		if (1 != src.m_numSamples)
		{
			return;
		}

		BX_ASSERT(_src.mip < src.m_numMips, "Invalid blit src mip (%d > %d)", _src.mip, src.m_numMips - 1);

		uint32_t srcWidth, srcHeight, srcDepth;
		getTextureRegionDims(srcWidth, srcHeight, srcDepth, src, _src.mip);

		BX_ASSERT(_src.x < srcWidth && _src.y < srcHeight && _src.z < srcDepth
			, "Blit src coordinates out of range (%d, %d, %d) >= (%d, %d, %d)"
			, _src.x, _src.y, _src.z
			, srcWidth, srcHeight, srcDepth
			);

		uint16_t width  = uint16_t(clampRegionExtent(srcWidth,  _src.x, _src.width ) );
		uint16_t height = uint16_t(clampRegionExtent(srcHeight, _src.y, _src.height) );
		const uint16_t depth = uint16_t(clampRegionExtent(srcDepth, _src.z, _src.depth) );

		alignTextureRegion(width, height, TextureFormat::Enum(src.m_format) );

		const BufferLayout layout = resolveBufferLayout(_dst, TextureFormat::Enum(src.m_format), width, height, depth);

		BX_ASSERT(_dst.offset <= dst.m_size
			, "Blit dst offset out of range (%d > %d)."
			, _dst.offset
			, dst.m_size
			);
		BX_ASSERT(_dst.offset + layout.m_size <= dst.m_size
			, "Blit destination buffer (handle %d, '%s') is too small (%d > %d)."
			, _dst.handle.idx
			, getName(dst.m_name)
			, _dst.offset + layout.m_size
			, dst.m_size
			);

		if (0 == layout.m_size)
		{
			return;
		}

		const uint32_t dstOffset = dst.m_offset + _dst.offset;
		checkBufferLayout(BGFX_ENCODER(m_frame), dstOffset, layout);

		const BlitItem item =
		{
			.m_srcX       = _src.x,
			.m_srcY       = _src.y,
			.m_srcZ       = _src.z,
			.m_width      = width,
			.m_height     = height,
			.m_depth      = depth,
			.m_srcMip     = _src.mip,
			.m_dstOffset  = dstOffset,
			.m_size       = layout.m_size,
			.m_rowPitch   = layout.m_rowPitch,
			.m_slicePitch = layout.m_slicePitch,
			.m_src        = _src.handle,
			.m_dst        = dst.m_handle,
		};

		transientUse(reinterpret_cast<EncoderImpl*>(this), _id, _src.handle);
		BGFX_ENCODER(blit(_id, item) );
	}

	void Encoder::blit(ViewId _id, const TextureRegion& _dst, const BufferRegion& _src)
	{
		BGFX_CHECK_HANDLE("blit/dst TextureHandle", s_ctx->m_textureHandle, _dst.handle);

		const TextureRef& dst = s_ctx->m_textureRef[_dst.handle.idx];
		const BufferRef   src = s_ctx->getBufferRef("blit/src", _src.handle);
		BX_ASSERT(isTransientCurrent(dst)
			, "Transient texture (handle %d) used past the frame it was allocated in."
			, _dst.handle.idx
			);

		BX_ASSERT(isBufferReadable(src.m_flags)
			, "Blit source buffer (handle %d, '%s') is not created with any of `BGFX_BUFFER_COMPUTE_*`, or `BGFX_BUFFER_DRAW_INDIRECT` flags."
			, _src.handle.idx
			, getName(src.m_name)
			);
		BX_ASSERT(dst.isBlitDst()
			, "Blit destination texture (handle %d, '%s') is not created with `BGFX_TEXTURE_BLIT_DST` flag."
			, _dst.handle.idx
			, dst.m_name.getCPtr()
			);

		BX_ASSERT(1 == dst.m_numSamples
			, "Can't blit a buffer into multisampled texture (handle %d, '%s')."
			, _dst.handle.idx
			, dst.m_name.getCPtr()
			);

		if (1 != dst.m_numSamples)
		{
			return;
		}

		BX_ASSERT(_dst.mip < dst.m_numMips, "Invalid blit dst mip (%d > %d)", _dst.mip, dst.m_numMips - 1);

		uint32_t dstWidth, dstHeight, dstDepth;
		getTextureRegionDims(dstWidth, dstHeight, dstDepth, dst, _dst.mip);

		BX_ASSERT(_dst.x < dstWidth && _dst.y < dstHeight && _dst.z < dstDepth
			, "Blit dst coordinates out of range (%d, %d, %d) >= (%d, %d, %d)"
			, _dst.x, _dst.y, _dst.z
			, dstWidth, dstHeight, dstDepth
			);

		uint16_t width  = uint16_t(clampRegionExtent(dstWidth,  _dst.x, _dst.width ) );
		uint16_t height = uint16_t(clampRegionExtent(dstHeight, _dst.y, _dst.height) );
		const uint16_t depth = uint16_t(clampRegionExtent(dstDepth, _dst.z, _dst.depth) );

		alignTextureRegion(width, height, TextureFormat::Enum(dst.m_format) );

		const BufferLayout layout = resolveBufferLayout(_src, TextureFormat::Enum(dst.m_format), width, height, depth);

		BX_ASSERT(_src.offset <= src.m_size
			, "Blit src offset out of range (%d > %d)."
			, _src.offset
			, src.m_size
			);
		BX_ASSERT(_src.offset + layout.m_size <= src.m_size
			, "Blit source buffer (handle %d, '%s') is too small (%d > %d)."
			, _src.handle.idx
			, getName(src.m_name)
			, _src.offset + layout.m_size
			, src.m_size
			);

		if (0 == layout.m_size)
		{
			return;
		}

		const uint32_t srcOffset = src.m_offset + _src.offset;
		checkBufferLayout(BGFX_ENCODER(m_frame), srcOffset, layout);

		const BlitItem item =
		{
			.m_dstX       = _dst.x,
			.m_dstY       = _dst.y,
			.m_dstZ       = _dst.z,
			.m_width      = width,
			.m_height     = height,
			.m_depth      = depth,
			.m_dstMip     = _dst.mip,
			.m_srcOffset  = srcOffset,
			.m_size       = layout.m_size,
			.m_rowPitch   = layout.m_rowPitch,
			.m_slicePitch = layout.m_slicePitch,
			.m_src        = src.m_handle,
			.m_dst        = _dst.handle,
		};

		transientUse(reinterpret_cast<EncoderImpl*>(this), _id, _dst.handle);
		BGFX_ENCODER(blit(_id, item) );
	}

#undef BGFX_ENCODER

	void end(Encoder* _encoder)
	{
		s_ctx->end(_encoder);
	}

	uint32_t frame(uint8_t _flags)
	{
		BGFX_CHECK_API_THREAD();
		return s_ctx->frame(_flags);
	}

	const Caps* getCaps()
	{
		return &g_caps;
	}

	const Stats* getStats()
	{
		return s_ctx->getPerfStats();
	}

	RendererType::Enum getRendererType()
	{
		return g_caps.rendererType;
	}

	static constexpr size_t kMemoryAlignment = 16;

	static constexpr uint32_t kMemoryStackSkip      = 2;
	static constexpr uint32_t kMemoryStackMaxFrames = 8;
	static constexpr uint32_t kMemoryStackMaxText   = 2048;

	struct MemoryStack
	{
		uintptr_t frames[kMemoryStackMaxFrames];
		uint32_t  num;
		uint32_t  size;
	};

	using MemoryStackMap = bx::HashMapT<uintptr_t, MemoryStack>;

	static volatile int32_t s_numMemory    = 0;
	static bx::Mutex        s_memoryLock;
	static MemoryStackMap*  s_memoryStacks = NULL;

	static void memoryTrack(const Memory* _mem)
	{
		bx::atomicFetchAndAdd<int32_t>(&s_numMemory, 1);

		if (BX_ENABLED(BGFX_CONFIG_DEBUG) )
		{
			MemoryStack stack;
			stack.num  = bx::getCallStackFast(kMemoryStackSkip, kMemoryStackMaxFrames, stack.frames);
			stack.size = _mem->size;

			bx::MutexScope lock(s_memoryLock);

			if (NULL == s_memoryStacks)
			{
				s_memoryStacks = BX_NEW_PTR(g_allocatorBlk, MemoryStackMap)(g_allocatorHandle);
			}

			s_memoryStacks->add(uintptr_t(_mem), stack);
		}
	}

	static void memoryUntrack(const Memory* _mem)
	{
		bx::atomicFetchAndSub<int32_t>(&s_numMemory, 1);

		if (BX_ENABLED(BGFX_CONFIG_DEBUG) )
		{
			bx::MutexScope lock(s_memoryLock);

			if (NULL != s_memoryStacks)
			{
				s_memoryStacks->tryRemove(uintptr_t(_mem) );
			}
		}
	}

	const Memory* alloc(uint32_t _size)
	{
		BX_ASSERT(0 < _size, "Invalid memory operation. _size is 0.");

		Memory* mem = (Memory*)bx::allocPtr(g_allocatorBlk, sizeof(Memory) + _size, kMemoryAlignment);
		mem->size = _size;
		mem->data = (uint8_t*)mem + sizeof(Memory);

		memoryTrack(mem);

		return mem;
	}

	const Memory* copy(const void* _data, uint32_t _size)
	{
		BX_ASSERT(0 < _size, "Invalid memory operation. _size is 0.");
		const Memory* mem = alloc(_size);
		bx::memCopy(mem->data, _data, _size);
		return mem;
	}

	struct MemoryRef
	{
		Memory mem;
		ReleaseFn releaseFn;
		void* userData;
	};

	const Memory* makeRef(const void* _data, uint32_t _size, ReleaseFn _releaseFn, void* _userData)
	{
		MemoryRef* memRef = (MemoryRef*)bx::allocPtr(g_allocatorBlk, sizeof(MemoryRef) );
		memRef->mem.size  = _size;
		memRef->mem.data  = (uint8_t*)_data;
		memRef->releaseFn = _releaseFn;
		memRef->userData  = _userData;

		memoryTrack(&memRef->mem);

		return &memRef->mem;
	}

	void memoryCheckLeaks()
	{
		const int32_t numMemory = bx::atomicExchange<int32_t>(&s_numMemory, 0);

		if (BX_ENABLED(BGFX_CONFIG_DEBUG) )
		{
			bx::MutexScope lock(s_memoryLock);

			if (NULL != s_memoryStacks)
			{
				if (!s_memoryStacks->isEmpty() )
				{
					BX_TRACE("LEAK: Memory %d", s_memoryStacks->getCount() );

					uint32_t ii = 0;
					for (MemoryStackMap::Iterator it = s_memoryStacks->begin(), itEnd = s_memoryStacks->end(); it != itEnd; ++it, ++ii)
					{
						const MemoryStack& stack = it.getValue();

						char text[kMemoryStackMaxText];
						bx::StaticMemoryBlockWriter writer(text, sizeof(text)-1);
						bx::ErrorIgnore err;
						const int32_t len = bx::writeCallstack(&writer, stack.frames, stack.num, &err);
						text[len] = '\0';

						BX_TRACE("\t%3d: %p, size %d\n%s"
							, ii
							, (const void*)it.getKey()
							, stack.size
							, text
							);
					}
				}

				bx::deletePtr(s_memoryStacks);
				s_memoryStacks = NULL;
			}
		}
		BX_ASSERT(0 == numMemory
			, "%d bgfx::Memory block(s) from bgfx::alloc, bgfx::copy or bgfx::makeRef were never passed to bgfx."
			, numMemory
			);
		BX_UNUSED(numMemory);
	}

	bool isMemoryRef(const Memory* _mem)
	{
		return _mem->data != (uint8_t*)_mem + sizeof(Memory);
	}

	void release(const Memory* _mem)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		Memory* mem = const_cast<Memory*>(_mem);

		memoryUntrack(mem);

		if (isMemoryRef(mem) )
		{
			MemoryRef* memRef = reinterpret_cast<MemoryRef*>(mem);
			if (NULL != memRef->releaseFn)
			{
				memRef->releaseFn(mem->data, memRef->userData);
			}
		}

		bx::freePtr(mem);
	}

	void setDebug(uint32_t _debug, FrameBufferHandle _handle, uint8_t _scale)
	{
		BGFX_CHECK_API_THREAD();
		s_ctx->setDebug(_debug, _handle, _scale);
	}

	void dbgTextClear(uint8_t _attr, bool _small)
	{
		BGFX_CHECK_API_THREAD();
		s_ctx->dbgTextClear(_attr, _small);
	}

	void dbgTextPrintfVargs(uint16_t _x, uint16_t _y, uint8_t _attr, const char* _format, va_list _argList)
	{
		s_ctx->dbgTextPrintfVargs(_x, _y, _attr, _format, _argList);
	}

	void dbgTextPrintf(uint16_t _x, uint16_t _y, uint8_t _attr, const char* _format, ...)
	{
		BGFX_CHECK_API_THREAD();
		va_list argList;
		va_start(argList, _format);
		s_ctx->dbgTextPrintfVargs(_x, _y, _attr, _format, argList);
		va_end(argList);
	}

	void dbgTextImage(uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height, const void* _data, uint16_t _pitch)
	{
		BGFX_CHECK_API_THREAD();
		s_ctx->dbgTextImage(_x, _y, _width, _height, _data, _pitch);
	}

	IndexBufferHandle createIndexBuffer(const Memory* _mem, uint16_t _flags)
	{
		BX_ASSERT(
			  0 == (_flags & BGFX_BUFFER_INDEX32) || 0 != (g_caps.supported & BGFX_CAPS_INDEX32)
			, "32-bit indices are not supported. Use bgfx::getCaps to check BGFX_CAPS_INDEX32 backend renderer capabilities."
			);
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		return s_ctx->createIndexBuffer(_mem, _flags);
	}

	void setName(IndexBufferHandle _handle, const char* _name, int32_t _len)
	{
		s_ctx->setName(_handle, bx::StringView(_name, _len) );
	}

	void destroy(IndexBufferHandle _handle)
	{
		s_ctx->destroyIndexBuffer(_handle);
	}

	VertexLayoutHandle createVertexLayout(const VertexLayout& _layout)
	{
		return s_ctx->createVertexLayout(_layout);
	}

	void destroy(VertexLayoutHandle _handle)
	{
		s_ctx->destroyVertexLayout(_handle);
	}

	VertexBufferHandle createVertexBuffer(const Memory* _mem, const VertexLayout& _layout, uint16_t _flags)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		BX_ASSERT(isValid(_layout), "Invalid VertexLayout.");
		return s_ctx->createVertexBuffer(_mem, _layout, _flags);
	}

	void setName(VertexBufferHandle _handle, const char* _name, int32_t _len)
	{
		s_ctx->setName(_handle, bx::StringView(_name, _len) );
	}

	void destroy(VertexBufferHandle _handle)
	{
		s_ctx->destroyVertexBuffer(_handle);
	}

	DynamicIndexBufferHandle createDynamicIndexBuffer(uint32_t _num, uint16_t _flags)
	{
		return s_ctx->createDynamicIndexBuffer(_num, _flags);
	}

	DynamicIndexBufferHandle createDynamicIndexBuffer(const Memory* _mem, uint16_t _flags)
	{
		BX_ASSERT(
			  0 == (_flags & BGFX_BUFFER_INDEX32) || 0 != (g_caps.supported & BGFX_CAPS_INDEX32)
			, "32-bit indices are not supported. Use bgfx::getCaps to check BGFX_CAPS_INDEX32 backend renderer capabilities."
			);
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		return s_ctx->createDynamicIndexBuffer(_mem, _flags);
	}

	void update(DynamicIndexBufferHandle _handle, uint32_t _startIndex, const Memory* _mem)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		s_ctx->update(_handle, _startIndex, _mem);
	}

	void destroy(DynamicIndexBufferHandle _handle)
	{
		s_ctx->destroyDynamicIndexBuffer(_handle);
	}

	DynamicVertexBufferHandle createDynamicVertexBuffer(uint32_t _num, const VertexLayout& _layout, uint16_t _flags)
	{
		BX_ASSERT(isValid(_layout), "Invalid VertexLayout.");
		return s_ctx->createDynamicVertexBuffer(_num, _layout, _flags);
	}

	DynamicVertexBufferHandle createDynamicVertexBuffer(const Memory* _mem, const VertexLayout& _layout, uint16_t _flags)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		BX_ASSERT(isValid(_layout), "Invalid VertexLayout.");
		return s_ctx->createDynamicVertexBuffer(_mem, _layout, _flags);
	}

	void update(DynamicVertexBufferHandle _handle, uint32_t _startVertex, const Memory* _mem)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		s_ctx->update(_handle, _startVertex, _mem);
	}

	void destroy(DynamicVertexBufferHandle _handle)
	{
		s_ctx->destroyDynamicVertexBuffer(_handle);
	}

	uint32_t getAvailTransientIndexBuffer(uint32_t _num, bool _index32)
	{
		BX_ASSERT(0 < _num, "Requesting 0 indices.");
		return s_ctx->getAvailTransientIndexBuffer(_num, _index32);
	}

	uint32_t getAvailTransientVertexBuffer(uint32_t _num, const VertexLayout& _layout)
	{
		BX_ASSERT(0 < _num, "Requesting 0 vertices.");
		BX_ASSERT(isValid(_layout), "Invalid VertexLayout.");
		return s_ctx->getAvailTransientVertexBuffer(_num, _layout.m_stride);
	}

	uint32_t getAvailInstanceDataBuffer(uint32_t _num, uint16_t _stride)
	{
		BX_ASSERT(0 < _num, "Requesting 0 instances.");
		return s_ctx->getAvailTransientVertexBuffer(_num, _stride);
	}

	void allocTransientIndexBuffer(TransientIndexBuffer* _tib, uint32_t _num, bool _index32)
	{
		BX_ASSERT(NULL != _tib, "_tib can't be NULL");
		BX_ASSERT(0 < _num, "Requesting 0 indices.");
		BX_ASSERT(
			  !_index32 || 0 != (g_caps.supported & BGFX_CAPS_INDEX32)
			, "32-bit indices are not supported. Use bgfx::getCaps to check BGFX_CAPS_INDEX32 backend renderer capabilities."
			);

		s_ctx->allocTransientIndexBuffer(_tib, _num, _index32);

		const uint32_t indexSize = _tib->isIndex16 ? 2 : 4;
		BX_ASSERT(_num == _tib->size/ indexSize
			, "Failed to allocate transient index buffer (requested %d, available %d). "
			  "Use bgfx::getAvailTransient* functions to ensure availability."
			, _num
			, _tib->size/indexSize
			);
		BX_UNUSED(indexSize);
	}

	void allocTransientVertexBuffer(TransientVertexBuffer* _tvb, uint32_t _num, const VertexLayout& _layout)
	{
		BX_ASSERT(NULL != _tvb, "_tvb can't be NULL");
		BX_ASSERT(0 < _num, "Requesting 0 vertices.");
		BX_ASSERT(isValid(_layout), "Invalid VertexLayout.");

		VertexLayoutHandle layoutHandle;
		{
			BGFX_MUTEX_SCOPE(s_ctx->m_resourceApiLock);
			layoutHandle = s_ctx->findOrCreateVertexLayout(_layout, true);
		}
		BX_ASSERT(isValid(layoutHandle), "Failed to allocate vertex layout handle (BGFX_CONFIG_MAX_VERTEX_LAYOUTS, max: %d).", BGFX_CONFIG_MAX_VERTEX_LAYOUTS);

		s_ctx->allocTransientVertexBuffer(_tvb, _num, layoutHandle, _layout.m_stride);

		BX_ASSERT(_num == _tvb->size / _layout.m_stride
			, "Failed to allocate transient vertex buffer (requested %d, available %d). "
			  "Use bgfx::getAvailTransient* functions to ensure availability."
			, _num
			, _tvb->size / _layout.m_stride
			);
	}

	bool allocTransientBuffers(bgfx::TransientVertexBuffer* _tvb, const bgfx::VertexLayout& _layout, uint32_t _numVertices, bgfx::TransientIndexBuffer* _tib, uint32_t _numIndices, bool _index32)
	{
		BX_ASSERT(NULL != _tvb, "_tvb can't be NULL");
		BX_ASSERT(NULL != _tib, "_tib can't be NULL");
		BX_ASSERT(0 < _numVertices, "Requesting 0 vertices.");
		BX_ASSERT(0 < _numIndices, "Requesting 0 indices.");
		BX_ASSERT(isValid(_layout), "Invalid VertexLayout.");
		BX_ASSERT(
			  !_index32 || 0 != (g_caps.supported & BGFX_CAPS_INDEX32)
			, "32-bit indices are not supported. Use bgfx::getCaps to check BGFX_CAPS_INDEX32 backend renderer capabilities."
			);

		BGFX_MUTEX_SCOPE(s_ctx->m_resourceApiLock);

		if (_numVertices == s_ctx->getAvailTransientVertexBufferLocked(_numVertices, _layout.m_stride)
		&&  _numIndices  == s_ctx->getAvailTransientIndexBufferLocked(_numIndices, _index32) )
		{
			const VertexLayoutHandle layoutHandle = s_ctx->findOrCreateVertexLayout(_layout, true);
			BX_ASSERT(isValid(layoutHandle), "Failed to allocate vertex layout handle (BGFX_CONFIG_MAX_VERTEX_LAYOUTS, max: %d).", BGFX_CONFIG_MAX_VERTEX_LAYOUTS);

			s_ctx->allocTransientVertexBufferLocked(_tvb, _numVertices, layoutHandle, _layout.m_stride);
			s_ctx->allocTransientIndexBufferLocked(_tib, _numIndices, _index32);
			return true;
		}

		return false;
	}

	void allocInstanceDataBuffer(InstanceDataBuffer* _idb, uint32_t _num, uint16_t _stride)
	{
		BX_ASSERT(bx::isAligned(_stride, 16), "Stride must be multiple of 16.");
		BX_ASSERT(0 < _num, "Requesting 0 instanced data vertices.");
		s_ctx->allocInstanceDataBuffer(_idb, _num, _stride);
		BX_ASSERT(_num == _idb->size / _stride
			, "Failed to allocate instance data buffer (requested %d, available %d). "
			  "Use bgfx::getAvailTransient* functions to ensure availability."
			, _num
			, _idb->size / _stride
			);
	}

	IndirectBufferHandle createIndirectBuffer(uint32_t _num)
	{
		return s_ctx->createIndirectBuffer(_num);
	}

	void destroy(IndirectBufferHandle _handle)
	{
		s_ctx->destroyIndirectBuffer(_handle);
	}

	ShaderHandle createShader(const Memory* _mem)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		return s_ctx->createShader(_mem);
	}

	uint16_t getShaderUniforms(ShaderHandle _handle, UniformHandle* _uniforms, uint16_t _max)
	{
		BX_WARN(NULL == _uniforms || 0 != _max
			, "Passing uniforms array pointer, but array maximum capacity is set to 0."
			);

		uint16_t num = s_ctx->getShaderUniforms(_handle, _uniforms, _max);

		BX_WARN(0 == _max || num <= _max
			, "Shader has more uniforms that capacity of output array. Output is truncated (num %d, max %d)."
			, num
			, _max
			);

		return num;
	}

	void setName(ShaderHandle _handle, const char* _name, int32_t _len)
	{
		s_ctx->setName(_handle, bx::StringView(_name, _len) );
	}

	void destroy(ShaderHandle _handle)
	{
		s_ctx->destroyShader(_handle);
	}

	ProgramHandle createProgram(ShaderHandle _vsh, ShaderHandle _fsh, bool _destroyShaders)
	{
		if (!isValid(_fsh) )
		{
			return createProgram(_vsh, _destroyShaders);
		}

		return s_ctx->createProgram(_vsh, _fsh, _destroyShaders);
	}

	ProgramHandle createProgram(ShaderHandle _csh, bool _destroyShader)
	{
		return s_ctx->createProgram(_csh, _destroyShader);
	}

	void destroy(ProgramHandle _handle)
	{
		s_ctx->destroyProgram(_handle);
	}

	void isFrameBufferValid(uint8_t _num, const Attachment* _attachment, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err, "Frame buffer validation");

		BGFX_ERROR_CHECK(true
			&& 0 < _num
			, _err
			, BGFX_ERROR_FRAME_BUFFER_VALIDATION
			, "Invalid number of attachments."
			, "Frame buffer must have at least one attachment."
			);

		uint8_t color = 0;
		uint8_t depth = 0;

		BGFX_ERROR_CHECK(true
			&& 0 < _num
			, _err
			, BGFX_ERROR_FRAME_BUFFER_VALIDATION
			, "Frame buffer must have at least one attachment."
			, "Num attachments %d."
			, _num
			);

		BGFX_ERROR_CHECK(true
			&& isValid(_attachment[0].handle)
			&& s_ctx->m_textureHandle.isValid(_attachment[0].handle.idx)
			, _err
			, BGFX_ERROR_FRAME_BUFFER_VALIDATION
			, "Invalid texture attachment."
			, "Attachment 0, texture handle %d."
			, _attachment[0].handle.idx
			);

		const TextureRef& firstTexture = s_ctx->m_textureRef[_attachment[0].handle.idx];

		const uint16_t firstAttachmentWidth  = bx::max<uint16_t>(firstTexture.m_width  >> _attachment[0].mip, 1);
		const uint16_t firstAttachmentHeight = bx::max<uint16_t>(firstTexture.m_height >> _attachment[0].mip, 1);

		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			const Attachment&   at = _attachment[ii];
			const TextureHandle texHandle = at.handle;

			BGFX_ERROR_CHECK(true
				&& isValid(texHandle)
				&& s_ctx->m_textureHandle.isValid(texHandle.idx)
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Invalid texture attachment."
				, "Attachment %d, texture handle %d."
				, ii
				, texHandle.idx
				);

			const TextureRef& tr = s_ctx->m_textureRef[texHandle.idx];

			BGFX_ERROR_CHECK(true
				&& at.mip < tr.m_numMips
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Invalid texture mip level."
				, "Attachment %d, Mip %d, texture (handle %d) number of mips %d."
				, ii
				, at.mip
				, texHandle.idx
				, tr.m_numMips
				);

			{
				const uint16_t numLayers = tr.is3D()
					? bx::max<uint16_t>(tr.m_depth >> at.mip, 1)
					: tr.m_numLayers * (tr.isCubeMap() ? 6 : 1)
					;

				BGFX_ERROR_CHECK(true
					&& (at.layer + at.numLayers) <= numLayers
					, _err
					, BGFX_ERROR_FRAME_BUFFER_VALIDATION
					, "Invalid texture layer range."
					, "Attachment %d, Layer: %d, Num: %d, Max number of layers: %d."
					, ii
					, at.layer
					, at.numLayers
					, numLayers
					);
			}

			BGFX_ERROR_CHECK(true
				&& _attachment[0].numLayers == at.numLayers
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Mismatch in attachment layer count."
				, "Attachment %d, Given: %d, Expected: %d."
				, ii
				, at.numLayers
				, _attachment[0].numLayers
				);

			BGFX_ERROR_CHECK(true
				&& firstTexture.m_bbRatio == tr.m_bbRatio
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Mismatch in texture back-buffer ratio."
				, "Attachment %d, Given: %d, Expected: %d."
				, ii
				, tr.m_bbRatio
				, firstTexture.m_bbRatio
				);

			BGFX_ERROR_CHECK(true
				&& firstTexture.m_numSamples == tr.m_numSamples
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Mismatch in texture sample count."
				, "Attachment %d, Given: %d, Expected: %d."
				, ii
				, tr.m_numSamples
				, firstTexture.m_numSamples
				);

			if (BackbufferRatio::Count == firstTexture.m_bbRatio)
			{
				const uint16_t width  = bx::max<uint16_t>(tr.m_width  >> at.mip, 1);
				const uint16_t height = bx::max<uint16_t>(tr.m_height >> at.mip, 1);

				BGFX_ERROR_CHECK(true
					&& width  == firstAttachmentWidth
					&& height == firstAttachmentHeight
					, _err
					, BGFX_ERROR_FRAME_BUFFER_VALIDATION
					, "Mismatch in texture size."
					, "Attachment %d, Given: %dx%d, Expected: %dx%d."
					, ii
					, width
					, height
					, firstAttachmentWidth
					, firstAttachmentHeight
					);
			}

			if (bimg::isDepth(bimg::TextureFormat::Enum(tr.m_format) ) )
			{
				++depth;

				BGFX_ERROR_CHECK(
					0 == (at.flags & BGFX_ATTACHMENT_AUTO_GEN_MIPS)
					, _err
					, BGFX_ERROR_FRAME_BUFFER_VALIDATION
					, "Frame buffer depth attachment cannot use `BGFX_ATTACHMENT_AUTO_GEN_MIPS`. Depth textures do not support MSAA resolve."
					, "Attachment %d, resolve flags 0x%02x."
					, ii
					, at.flags
					);
			}
			else
			{
				++color;
			}

			BGFX_ERROR_CHECK(true
				&& 0 == (tr.m_flags & BGFX_TEXTURE_READ_BACK)
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Frame buffer texture cannot be created with `BGFX_TEXTURE_READ_BACK`."
				, "Attachment %d, texture flags 0x%016" PRIx64 "."
				, ii
				, tr.m_flags
				);

			BGFX_ERROR_CHECK(true
				&& 0 != (tr.m_flags & BGFX_TEXTURE_RT_MASK)
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Frame buffer texture is not created with one of `BGFX_TEXTURE_RT*` flags."
				, "Attachment %d, texture flags 0x%016" PRIx64 "."
				, ii
				, tr.m_flags
				);

			BGFX_ERROR_CHECK(true
				&& (0 == (at.flags & BGFX_ATTACHMENT_AUTO_GEN_MIPS)
					|| 1 == tr.m_numMips
					|| 0 != (g_caps.formats[tr.m_format] & BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN) )
				, _err
				, BGFX_ERROR_FRAME_BUFFER_VALIDATION
				, "Frame buffer attachment with `BGFX_ATTACHMENT_AUTO_GEN_MIPS` requires a format supporting `BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN`."
				, "Attachment %d, format %s, num mips %d, format caps 0x%08x."
				, ii
				, getName(TextureFormat::Enum(tr.m_format) )
				, tr.m_numMips
				, g_caps.formats[tr.m_format]
				);
		}

		BGFX_ERROR_CHECK(true
			&& color <= g_caps.limits.maxFBAttachments
			, _err
			, BGFX_ERROR_FRAME_BUFFER_VALIDATION
			, "Too many frame buffer color attachments."
			, "Num: %d, Max: %d."
			, _num
			, g_caps.limits.maxFBAttachments
			);

		BGFX_ERROR_CHECK(true
			&& depth <= 1
			, _err
			, BGFX_ERROR_FRAME_BUFFER_VALIDATION
			, "There can be only one depth texture attachment."
			, "Num depth attachments %d."
			, depth
			);
	}

	bool isFrameBufferValid(uint8_t _num, const Attachment* _attachment)
	{
		BGFX_MUTEX_SCOPE(s_ctx->m_resourceApiLock);
		bx::Error err;
		isFrameBufferValid(_num, _attachment, &err);
		return err.isOk();
	}

	static void isTextureValid(uint16_t _width, uint16_t _height, uint16_t _depth, bool _cubeMap, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err, "Texture validation");

		const bool is3DTexture = 1 < _depth;

		BGFX_ERROR_CHECK(false
			|| !_cubeMap
			|| !is3DTexture
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Texture can't be 3D and cube map at the same time."
			, ""
			);

		BGFX_ERROR_CHECK(false
			|| _width  <= g_caps.limits.maxTextureSize
			|| _height <= g_caps.limits.maxTextureSize
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Requested texture width/height is above the `maxTextureSize` limit."
			, "Texture width x height requested %d x %d (Max: %d)."
			, _width
			, _height
			, g_caps.limits.maxTextureSize
			);

		BGFX_ERROR_CHECK(false
			|| 0 == (_flags & BGFX_TEXTURE_RT_MASK)
			|| 0 == (_flags & BGFX_TEXTURE_READ_BACK)
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Can't create render target with `BGFX_TEXTURE_READ_BACK` flag."
			, ""
			);

		BGFX_ERROR_CHECK(false
			|| 0 == (_flags & BGFX_TEXTURE_COMPUTE_WRITE)
			|| 0 == (_flags & BGFX_TEXTURE_READ_BACK)
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Can't create compute texture with `BGFX_TEXTURE_READ_BACK` flag."
			, ""
			);

		BGFX_ERROR_CHECK(false
			|| 0 == (_flags & BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST)
			|| 0 != (g_caps.formats[_format] & BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST)
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Texture format can't be used as video decode destination."
			, "Texture format: %s."
			, getName(_format)
			);

		BGFX_ERROR_CHECK(false
			|| _numLayers <= g_caps.limits.maxTextureLayers
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Requested number of texture array layers is above the `maxTextureLayers` limit."
			, "Number of texture array layers requested %d (Max: %d)."
			, _numLayers
			, g_caps.limits.maxTextureLayers
			);

		BGFX_ERROR_CHECK(false
			|| !_cubeMap
			|| 1 >= _numLayers
			|| 0 != (g_caps.supported & BGFX_CAPS_TEXTURE_CUBE_ARRAY)
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Cube map array textures are not supported! "
			  "Use bgfx::getCaps to check `BGFX_CAPS_TEXTURE_CUBE_ARRAY` backend renderer capabilities."
			, ""
			);

		bool formatSupported;
		if (0 != (_flags & (BGFX_TEXTURE_RT | BGFX_TEXTURE_RT_WRITE_ONLY)) )
		{
			formatSupported = 0 != (g_caps.formats[_format] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER);
		}
		else
		{
			formatSupported = 0 != (g_caps.formats[_format] & (0
				| BGFX_CAPS_FORMAT_TEXTURE_2D
				| BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED
				| BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB
				) );
		}

		uint16_t srgbCaps = BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB;

		if (_cubeMap)
		{
			formatSupported = 0 != (g_caps.formats[_format] & (0
				| BGFX_CAPS_FORMAT_TEXTURE_CUBE
				| BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED
				| BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB
				) );
			srgbCaps = BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB;
		}
		else if (is3DTexture)
		{
			formatSupported = 0 != (g_caps.formats[_format] & (0
				| BGFX_CAPS_FORMAT_TEXTURE_3D
				| BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED
				| BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB
				) );
			srgbCaps = BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB;
		}

		if (formatSupported
		&&  0 != (_flags & BGFX_TEXTURE_RT_MASK) )
		{
			formatSupported = 0 != (g_caps.formats[_format] & (0
				| BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER
				) );
		}

		BGFX_ERROR_CHECK(
			  formatSupported
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Texture format is not supported! "
			  "Use bgfx::isTextureValid to check support for texture format before creating it."
			, "Texture format: %s."
			, getName(_format)
			);

		BGFX_ERROR_CHECK(false
			|| 1 >= ( (_flags & BGFX_TEXTURE_RT_MSAA_MASK) >> BGFX_TEXTURE_RT_MSAA_SHIFT)
			|| 0 != (g_caps.formats[_format] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA)
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "Creating MSAA render target for this texture format is not supported."
			, "Texture format: %s."
			, getName(_format)
			);

		BGFX_ERROR_CHECK(false
			|| 0 == (_flags & BGFX_TEXTURE_MSAA_SAMPLE)
			|| 0 != (g_caps.formats[_format] & BGFX_CAPS_FORMAT_TEXTURE_MSAA)
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "MSAA sampling for this texture format is not supported."
			, "Texture format: %s."
			, getName(_format)
			);

		BGFX_ERROR_CHECK(false
			|| 0 == (_flags & BGFX_TEXTURE_SRGB)
			|| 0 != (g_caps.formats[_format] & srgbCaps & (0
					| BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB
					| BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB
					| BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB
					) )
			, _err
			, BGFX_ERROR_TEXTURE_VALIDATION
			, "sRGB sampling for this texture format is not supported."
			, "Texture format: %s."
			, getName(_format)
			);
	}

	bool isTextureValid(uint16_t _depth, bool _cubeMap, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags)
	{
		bx::Error err;
		isTextureValid(0, 0, _depth, _cubeMap, _numLayers, _format, _flags, &err);
		return err.isOk();
	}

	static void isVideoCodecValid(VideoCodec::Enum _codec, uint8_t _chroma, uint8_t _bitDepth, uint16_t _codedWidth, uint16_t _codedHeight, uint8_t _maxDpbSlots, uint8_t _maxActiveReferences, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err, "Video codec validation");

		BGFX_ERROR_CHECK(false
			|| 0 != (g_caps.supported & BGFX_CAPS_VIDEO_DECODE)
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Hardware video decode is not supported! "
			  "Use bgfx::getCaps to check `BGFX_CAPS_VIDEO_DECODE` backend renderer capabilities. "
			  "Init::videoDecode must be enabled at bgfx::init()."
			, ""
			);

		BGFX_ERROR_CHECK(false
			|| _codec < VideoCodec::Count
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Invalid video codec."
			, "Video codec: %d (Max: %d)."
			, _codec
			, VideoCodec::Count - 1
			);

		const uint32_t codecCaps = g_caps.codecs[_codec];

		uint32_t depthBit = 0;
		switch (_bitDepth)
		{
			case  8: depthBit = BGFX_CAPS_VIDEO_CODEC_BIT_8;  break;
			case 10: depthBit = BGFX_CAPS_VIDEO_CODEC_BIT_10; break;
			case 12: depthBit = BGFX_CAPS_VIDEO_CODEC_BIT_12; break;
			default: break;
		}

		BGFX_ERROR_CHECK(false
			|| 0 != depthBit
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Unsupported video bit depth (must be 8, 10 or 12)."
			, "Bit depth: %d."
			, _bitDepth
			);

		BGFX_ERROR_CHECK(false
			|| 0 != (codecCaps & depthBit)
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Video codec does not support requested bit depth on this device."
			, "Codec: %d, bit depth: %d."
			, _codec
			, _bitDepth
			);

		uint32_t chromaBit = 0;
		switch (_chroma)
		{
			case 0: chromaBit = BGFX_CAPS_VIDEO_CODEC_CHROMA_420; break;
			case 2: chromaBit = BGFX_CAPS_VIDEO_CODEC_CHROMA_422; break;
			case 4: chromaBit = BGFX_CAPS_VIDEO_CODEC_CHROMA_444; break;
			default: break;
		}

		BGFX_ERROR_CHECK(false
			|| 0 != chromaBit
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Invalid chroma subsampling value (must be 0 = 4:2:0, 2 = 4:2:2, 4 = 4:4:4)."
			, "Chroma: %d."
			, _chroma
			);

		BGFX_ERROR_CHECK(false
			|| 0 != (codecCaps & chromaBit)
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Video codec does not support requested chroma subsampling on this device."
			, "Codec: %d, chroma: %d."
			, _codec
			, _chroma
			);

		BGFX_ERROR_CHECK(false
			|| (0 != _codedWidth
			&&  0 != _codedHeight
			&&  _codedWidth  <= g_caps.limits.maxTextureSize
			&&  _codedHeight <= g_caps.limits.maxTextureSize)
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Coded picture dimensions are invalid or above the `maxTextureSize` limit."
			, "Coded width x height requested %d x %d (Max: %d)."
			, _codedWidth
			, _codedHeight
			, g_caps.limits.maxTextureSize
			);

		BGFX_ERROR_CHECK(false
			|| (0 != _maxDpbSlots
			&&  _maxActiveReferences <= _maxDpbSlots)
			, _err
			, BGFX_ERROR_VIDEO_CODEC_VALIDATION
			, "Invalid DPB layout: maxDpbSlots must be > 0 and maxActiveReferences must be <= maxDpbSlots."
			, "maxDpbSlots: %d, maxActiveReferences: %d."
			, _maxDpbSlots
			, _maxActiveReferences
			);
	}

	bool isVideoCodecValid(VideoCodec::Enum _codec, uint8_t _chroma, uint8_t _bitDepth, uint16_t _codedWidth, uint16_t _codedHeight, uint8_t _maxDpbSlots, uint8_t _maxActiveReferences)
	{
		bx::Error err;
		isVideoCodecValid(_codec, _chroma, _bitDepth, _codedWidth, _codedHeight, _maxDpbSlots, _maxActiveReferences, &err);
		return err.isOk();
	}

	void isIdentifierValid(const bx::StringView& _name, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err, "Uniform identifier validation");

		BGFX_ERROR_CHECK(false
			|| !_name.isEmpty()
			, _err
			, BGFX_ERROR_IDENTIFIER_VALIDATION
			, "Identifier can't be empty."
			, ""
			);

		BGFX_ERROR_CHECK(false
			|| PredefinedUniform::Count == nameToPredefinedUniformEnum(_name)
			, _err
			, BGFX_ERROR_IDENTIFIER_VALIDATION
			, "Identifier can't use predefined uniform name."
			, ""
			);

		const char ch = *_name.getPtr();
		BGFX_ERROR_CHECK(false
			|| bx::isAlpha(ch)
			|| '_' == ch
			, _err
			, BGFX_ERROR_IDENTIFIER_VALIDATION
			, "The first character of an identifier should be either an alphabet character or an underscore."
			, ""
			);

		bool result = true;

		for (const char* ptr = _name.getPtr() + 1, *term = _name.getTerm()
			; ptr != term && result
			; ++ptr
			)
		{
			result &= bx::isAlphaNum(*ptr) || '_' == *ptr;
		}

		BGFX_ERROR_CHECK(false
			|| result
			, _err
			, BGFX_ERROR_IDENTIFIER_VALIDATION
			, "Identifier contains invalid characters. Identifier must be the alphabet character, number, or underscore."
			, ""
			);
	}

	void calcTextureSize(TextureInfo& _info, uint16_t _width, uint16_t _height, uint16_t _depth, bool _cubeMap, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format)
	{
		bimg::imageGetSize( (bimg::TextureInfo*)&_info, _width, _height, _depth, _cubeMap, _hasMips, _numLayers, bimg::TextureFormat::Enum(_format) );
	}

	static uint32_t calcTextureStorageSize(uint16_t _width, uint16_t _height, uint16_t _depth, bool _cubeMap, uint8_t _numMips, uint16_t _numLayers, TextureFormat::Enum _format)
	{
		uint64_t size = 0;

		for (uint8_t mip = 0; mip < _numMips; ++mip)
		{
			size += bimg::imageGetSize(
				  NULL
				, bx::max<uint32_t>(1, _width  >> mip)
				, bx::max<uint32_t>(1, _height >> mip)
				, bx::max<uint32_t>(1, _depth  >> mip)
				, _cubeMap
				, false
				, 1
				, bimg::TextureFormat::Enum(_format)
				);
		}

		return uint32_t(size*_numLayers);
	}

	TextureHandle createTexture(const Memory* _mem, uint64_t _flags, uint8_t _skip, TextureInfo* _info)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		return s_ctx->createTexture(_mem, _flags, _skip, _info, BackbufferRatio::Count, false, 0);
	}

	void getTextureSizeFromRatio(BackbufferRatio::Enum _ratio, uint16_t& _width, uint16_t& _height)
	{
		switch (_ratio)
		{
		case BackbufferRatio::Half:      _width /=  2; _height /=  2; break;
		case BackbufferRatio::Quarter:   _width /=  4; _height /=  4; break;
		case BackbufferRatio::Eighth:    _width /=  8; _height /=  8; break;
		case BackbufferRatio::Sixteenth: _width /= 16; _height /= 16; break;
		case BackbufferRatio::Double:    _width *=  2; _height *=  2; break;

		default:
			break;
		}

		_width  = bx::max<uint16_t>(1, _width);
		_height = bx::max<uint16_t>(1, _height);
	}

	static TextureHandle createTexture2D(
		  BackbufferRatio::Enum _ratio
		, uint16_t _width
		, uint16_t _height
		, bool _hasMips
		, uint16_t _numLayers
		, TextureFormat::Enum _format
		, uint64_t _flags
		, const Memory* _mem
		, uint64_t _external
		, bool _resourceApiLocked
		)
	{
		if (BackbufferRatio::Count != _ratio)
		{
			_width  = uint16_t(s_ctx->m_init.swapChain.width);
			_height = uint16_t(s_ctx->m_init.swapChain.height);
			getTextureSizeFromRatio(_ratio, _width, _height);
		}

		bx::ErrorAssert err;

		uint64_t flags = _flags;
		if (NULL != _mem
		&&  _mem->size >= sizeof(VideoDecoderInit) )
		{
			VideoDecoderInit init;
			bx::memCopy(&init, _mem->data, sizeof(init) );

			if (kVideoDecoderInitMagic == init.magic
			&&  init.codec < VideoCodec::Count)
			{
				if (0 == (g_caps.supported & BGFX_CAPS_VIDEO_DECODE)
				||  0 == g_caps.codecs[init.codec])
				{
					BX_WARN(false, "Video codec %d isn't supported by the renderer; video decoder not created.", init.codec);
					release(_mem);

					return BGFX_INVALID_HANDLE;
				}

#if BGFX_CONFIG_VIDEO
				VideoStreamDesc desc;

				const bool valid = true
					&& NULL != init.parameterSets
					&& peekVideoStreamDesc(desc, init.codec, init.parameterSets, init.parameterSetsSize)
					&& desc.codedWidth  <= UINT16_MAX
					&& desc.codedHeight <= UINT16_MAX
					&& isVideoCodecValid(init.codec, desc.chroma, desc.bitDepth, uint16_t(desc.codedWidth), uint16_t(desc.codedHeight), uint8_t(desc.numDpbSlots), uint8_t(desc.numRefs) )
					;

				if (!valid)
				{
					BX_WARN(false, "%s parameter sets describe a stream the renderer doesn't decode; video decoder not created.", getVideoCodecName(init.codec) );
					release(_mem);

					return BGFX_INVALID_HANDLE;
				}
#endif // BGFX_CONFIG_VIDEO

				flags |= BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST;
			}
		}

		isTextureValid(_width, _height, 0, false, _numLayers, _format, flags, &err);

		if (!err.isOk() )
		{
			if (NULL != _mem)
			{
				release(_mem);
			}
			return BGFX_INVALID_HANDLE;
		}

		const uint8_t numMips = calcNumMips(flags, _hasMips, _width, _height);
		_numLayers = bx::max<uint16_t>(_numLayers, 1);

		if (BX_ENABLED(BGFX_CONFIG_DEBUG)
		&&  NULL != _mem
		&&  0 == (flags & BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST) )
		{
			const uint32_t storageSize = calcTextureStorageSize(_width, _height, 1, false, numMips, _numLayers, _format);
			BX_ASSERT(storageSize == _mem->size
				, "createTexture2D: Texture storage size doesn't match passed memory size (storage size: %d, memory size: %d)"
				, storageSize
				, _mem->size
				);
			BX_UNUSED(storageSize);
		}

		uint32_t size = sizeof(uint32_t)+sizeof(TextureCreate);
		const Memory* mem = alloc(size);

		bx::StaticMemoryBlockWriter writer(mem->data, mem->size);
		bx::write(&writer, kChunkMagicTex, bx::ErrorAssert{});

		const TextureCreate tc =
		{
			.m_format    = _format,
			.m_width     = _width,
			.m_height    = _height,
			.m_depth     = 0,
			.m_numLayers = _numLayers,
			.m_numMips   = numMips,
			.m_cubeMap   = false,
			.m_mem       = _mem,
		};
		bx::write(&writer, tc, bx::ErrorAssert{});

		const bool immutable = true
			&& NULL != _mem
			&& 0 == (flags & BGFX_TEXTURE_INTERNAL_VIDEO_DECODE_DST)
			;
		return _resourceApiLocked
			? s_ctx->createTextureLocked(mem, flags, 0, NULL, _ratio, immutable, _external)
			: s_ctx->createTexture(mem, flags, 0, NULL, _ratio, immutable, _external)
			;
	}

	TextureHandle allocTransientTexture2D(uint16_t _width, uint16_t _height, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags)
	{
		return s_ctx->allocTransientTexture(_width, _height, 0, false, _hasMips, _numLayers, _format, _flags);
	}

	TextureHandle allocTransientTexture3D(uint16_t _width, uint16_t _height, uint16_t _depth, bool _hasMips, TextureFormat::Enum _format, uint64_t _flags)
	{
		return s_ctx->allocTransientTexture(_width, _height, _depth, false, _hasMips, 1, _format, _flags);
	}

	TextureHandle allocTransientTextureCube(uint16_t _size, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags)
	{
		return s_ctx->allocTransientTexture(_size, _size, 0, true, _hasMips, _numLayers, _format, _flags);
	}

	TextureHandle createTexture2D(uint16_t _width, uint16_t _height, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags, const Memory* _mem, uint64_t _external)
	{
		BX_ASSERT(false
			|| 0 == _external
			|| 0 != (g_caps.supported & BGFX_CAPS_TEXTURE_EXTERNAL)
			, "External texture is not supported! "
			  "Use bgfx::getCaps to check `BGFX_CAPS_TEXTURE_EXTERNAL` backend renderer capabilities."
			);
		BX_ASSERT(_width > 0 && _height > 0, "Invalid texture size (width %d, height %d).", _width, _height);
		return createTexture2D(BackbufferRatio::Count, _width, _height, _hasMips, _numLayers, _format, _flags, _mem, _external, false);
	}

	TextureHandle createTexture2D(BackbufferRatio::Enum _ratio, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags)
	{
		BX_ASSERT(_ratio < BackbufferRatio::Count, "Invalid back buffer ratio.");
		return createTexture2D(_ratio, 0, 0, _hasMips, _numLayers, _format, _flags, NULL, 0, false);
	}

	static TextureHandle createTexture3D(uint16_t _width, uint16_t _height, uint16_t _depth, bool _hasMips, TextureFormat::Enum _format, uint64_t _flags, const Memory* _mem, uint64_t _external, bool _resourceApiLocked)
	{
		BX_ASSERT(false
			|| 0 == _external
			|| 0 != (g_caps.supported & BGFX_CAPS_TEXTURE_EXTERNAL)
			, "External texture is not supported! "
			  "Use bgfx::getCaps to check `BGFX_CAPS_TEXTURE_EXTERNAL` backend renderer capabilities."
			);

		bx::ErrorAssert err;
		isTextureValid(_width, _height, _depth, false, 1, _format, _flags, &err);

		if (!err.isOk() )
		{
			if (NULL != _mem)
			{
				release(_mem);
			}
			return BGFX_INVALID_HANDLE;
		}

		const uint8_t numMips = calcNumMips(_flags, _hasMips, _width, _height, _depth);

		if (BX_ENABLED(BGFX_CONFIG_DEBUG)
		&&  NULL != _mem)
		{
			const uint32_t storageSize = calcTextureStorageSize(_width, _height, _depth, false, numMips, 1, _format);
			BX_ASSERT(storageSize == _mem->size
				, "createTexture3D: Texture storage size doesn't match passed memory size (storage size: %d, memory size: %d)"
				, storageSize
				, _mem->size
				);
			BX_UNUSED(storageSize);
		}

		uint32_t size = sizeof(uint32_t)+sizeof(TextureCreate);
		const Memory* mem = alloc(size);

		bx::StaticMemoryBlockWriter writer(mem->data, mem->size);
		bx::write(&writer, kChunkMagicTex, bx::ErrorAssert{});

		const TextureCreate tc =
		{
			.m_format    = _format,
			.m_width     = _width,
			.m_height    = _height,
			.m_depth     = _depth,
			.m_numLayers = 1,
			.m_numMips   = numMips,
			.m_cubeMap   = false,
			.m_mem       = _mem,
		};
		bx::write(&writer, tc, bx::ErrorAssert{});

		return _resourceApiLocked
			? s_ctx->createTextureLocked(mem, _flags, 0, NULL, BackbufferRatio::Count, NULL != _mem, _external)
			: s_ctx->createTexture(mem, _flags, 0, NULL, BackbufferRatio::Count, NULL != _mem, _external)
			;
	}

	TextureHandle createTexture3D(uint16_t _width, uint16_t _height, uint16_t _depth, bool _hasMips, TextureFormat::Enum _format, uint64_t _flags, const Memory* _mem, uint64_t _external)
	{
		return createTexture3D(_width, _height, _depth, _hasMips, _format, _flags, _mem, _external, false);
	}

	static TextureHandle createTextureCube(uint16_t _size, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags, const Memory* _mem, uint64_t _external, bool _resourceApiLocked)
	{
		BX_ASSERT(false
			|| 0 == _external
			|| 0 != (g_caps.supported & BGFX_CAPS_TEXTURE_EXTERNAL)
			, "External texture is not supported! "
			  "Use bgfx::getCaps to check `BGFX_CAPS_TEXTURE_EXTERNAL` backend renderer capabilities."
			);

		bx::ErrorAssert err;
		isTextureValid(_size, _size, 0, true, _numLayers, _format, _flags, &err);

		if (!err.isOk() )
		{
			if (NULL != _mem)
			{
				release(_mem);
			}
			return BGFX_INVALID_HANDLE;
		}

		const uint8_t numMips = calcNumMips(_flags, _hasMips, _size, _size);
		_numLayers = bx::max<uint16_t>(_numLayers, 1);

		if (BX_ENABLED(BGFX_CONFIG_DEBUG)
		&&  NULL != _mem)
		{
			const uint32_t storageSize = calcTextureStorageSize(_size, _size, 1, true, numMips, _numLayers, _format);
			BX_ASSERT(storageSize == _mem->size
				, "createTextureCube: Texture storage size doesn't match passed memory size (storage size: %d, memory size: %d)"
				, storageSize
				, _mem->size
				);
			BX_UNUSED(storageSize);
		}

		uint32_t size = sizeof(uint32_t)+sizeof(TextureCreate);
		const Memory* mem = alloc(size);

		bx::StaticMemoryBlockWriter writer(mem->data, mem->size);
		bx::write(&writer, kChunkMagicTex, bx::ErrorAssert{});

		const TextureCreate tc =
		{
			.m_format    = _format,
			.m_width     = _size,
			.m_height    = _size,
			.m_depth     = 0,
			.m_numLayers = _numLayers,
			.m_numMips   = numMips,
			.m_cubeMap   = true,
			.m_mem       = _mem,
		};
		bx::write(&writer, tc, bx::ErrorAssert{});

		return _resourceApiLocked
			? s_ctx->createTextureLocked(mem, _flags, 0, NULL, BackbufferRatio::Count, NULL != _mem, _external)
			: s_ctx->createTexture(mem, _flags, 0, NULL, BackbufferRatio::Count, NULL != _mem, _external)
			;
	}

	TextureHandle createTextureCube(uint16_t _size, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags, const Memory* _mem, uint64_t _external)
	{
		return createTextureCube(_size, _hasMips, _numLayers, _format, _flags, _mem, _external, false);
	}

	TextureHandle Context::allocTransientTexture(uint16_t _width, uint16_t _height, uint16_t _depth, bool _cubeMap, bool _hasMips, uint16_t _numLayers, TextureFormat::Enum _format, uint64_t _flags)
	{
		BGFX_MUTEX_SCOPE(m_resourceApiLock);

		BX_ASSERT(0 == (_flags & BGFX_TEXTURE_READ_BACK)
			, "Transient texture can't be created with BGFX_TEXTURE_READ_BACK."
			);
		BX_ASSERT(0 != (_flags & (BGFX_TEXTURE_RT_MASK | BGFX_TEXTURE_COMPUTE_WRITE | BGFX_TEXTURE_BLIT_DST) )
			, "Transient texture must be written to: BGFX_TEXTURE_RT*, BGFX_TEXTURE_COMPUTE_WRITE or BGFX_TEXTURE_BLIT_DST."
			);

		const uint32_t frameNum = m_submit->m_frameNum;

		for (uint32_t ii = 0, num = m_transientTextures.getCount(); ii < num; ++ii)
		{
			TransientTexture& tt = m_transientTextures[ii];

			if (frameNum   != tt.frameNum
			&&  _width     == tt.width
			&&  _height    == tt.height
			&&  _depth     == tt.depth
			&&  _cubeMap   == tt.cubeMap
			&&  _hasMips   == tt.hasMips
			&&  _numLayers == tt.numLayers
			&&  _format    == tt.format
			&&  _flags     == tt.flags)
			{
				tt.frameNum = frameNum;
				m_textureRef[tt.handle.idx].m_transientFrame = frameNum;
				return tt.handle;
			}
		}

		const uint64_t flags = _flags | BGFX_TEXTURE_INTERNAL_TRANSIENT;

		const TextureHandle handle = _cubeMap
			? createTextureCube(_width, _hasMips, _numLayers, _format, flags, NULL, 0, true)
			: 0 < _depth
			? createTexture3D(_width, _height, _depth, _hasMips, _format, flags, NULL, 0, true)
			: createTexture2D(BackbufferRatio::Count, _width, _height, _hasMips, _numLayers, _format, flags, NULL, 0, true)
			;

		if (isValid(handle) )
		{
			TextureRef& ref = m_textureRef[handle.idx];
			ref.m_transient      = true;
			ref.m_transientFrame = frameNum;
			m_transientTextureBits.set(handle.idx, true);

			m_transientTextures.add(
				{
					.handle    = handle,
					.frameNum  = frameNum,
					.width     = _width,
					.height    = _height,
					.depth     = _depth,
					.numLayers = _numLayers,
					.format    = _format,
					.flags     = _flags,
					.cubeMap   = _cubeMap,
					.hasMips   = _hasMips,
				});
		}

		return handle;
	}

	void setName(TextureHandle _handle, const char* _name, int32_t _len)
	{
		s_ctx->setName(_handle, bx::StringView(_name, _len) );
	}

	void* getDirectAccessPtr(TextureHandle _handle)
	{
		return s_ctx->getDirectAccessPtr(_handle);
	}

	void destroy(TextureHandle _handle)
	{
		if (s_ctx->m_textureHandle.isValid(_handle.idx)
		&&  s_ctx->m_textureRef[_handle.idx].m_transient)
		{
			BX_ASSERT(false, "Transient texture (handle %d) can't be destroyed, bgfx frees it.", _handle.idx);
			return;
		}

		s_ctx->destroyTexture(_handle);
	}

	void updateTexture2D(TextureHandle _handle, uint16_t _layer, uint8_t _mip, uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height, const Memory* _mem, uint16_t _pitch)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		if (_width  == 0
		||  _height == 0)
		{
			release(_mem);
		}
		else
		{
			s_ctx->updateTexture(_handle, 0, _mip, _x, _y, _layer, _width, _height, 1, _pitch, _mem);
		}
	}

	void updateTexture3D(TextureHandle _handle, uint8_t _mip, uint16_t _x, uint16_t _y, uint16_t _z, uint16_t _width, uint16_t _height, uint16_t _depth, const Memory* _mem)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");

		if (0 == _width
		||  0 == _height
		||  0 == _depth)
		{
			release(_mem);
		}
		else
		{
			s_ctx->updateTexture(_handle, 0, _mip, _x, _y, _z, _width, _height, _depth, UINT16_MAX, _mem);
		}
	}

	void updateTextureCube(TextureHandle _handle, uint16_t _layer, uint8_t _side, uint8_t _mip, uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height, const Memory* _mem, uint16_t _pitch)
	{
		BX_ASSERT(NULL != _mem, "_mem can't be NULL");
		BX_ASSERT(_side <= 5, "Invalid side %d.", _side);
		if (0 == _width
		||  0 == _height)
		{
			release(_mem);
		}
		else
		{
			s_ctx->updateTexture(_handle, _side, _mip, _x, _y, _layer, _width, _height, 1, _pitch, _mem);
		}
	}

	uint32_t read(const TextureRegion& _src, void* _data)
	{
		BX_ASSERT(NULL != _data, "_data can't be NULL");
		BGFX_CHECK_HANDLE("read TextureHandle", s_ctx->m_textureHandle, _src.handle);

		const TextureRef& src = s_ctx->m_textureRef[_src.handle.idx];

		BX_ASSERT(_src.mip < src.m_numMips, "Invalid read src mip (%d > %d)", _src.mip, src.m_numMips - 1);

		uint32_t srcWidth, srcHeight, srcDepth;
		getTextureRegionDims(srcWidth, srcHeight, srcDepth, src, _src.mip);

		BX_ASSERT(0 == _src.x
			&& 0 == _src.y
			&& (0 == _src.width  || srcWidth  == _src.width )
			&& (0 == _src.height || srcHeight == _src.height)
			&& (0 == _src.depth  || 1 == _src.depth)
			, "Texture read-back region must cover the whole mip (%dx%d)."
			, srcWidth
			, srcHeight
			);

		BX_UNUSED(src, srcWidth, srcHeight, srcDepth);

		return s_ctx->readTexture(_src.handle, _data, _src.z, _src.mip);
	}

	void clear(TextureHandle _handle, uint8_t _mip, uint8_t _numMips, uint16_t _layer, uint16_t _numLayers)
	{
		BGFX_CHECK_HANDLE("clearTexture", s_ctx->m_textureHandle, _handle);

		const TextureRef& ref = s_ctx->m_textureRef[_handle.idx];
		BX_UNUSED(ref);

		BX_ASSERT(!ref.isDepth()
			, "Texture (handle %d, '%s') has a depth/stencil format and can't be cleared; use a view depth clear instead."
			, _handle.idx
			, ref.m_name.getCPtr()
			);
		BX_ASSERT(!bimg::isCompressed(bimg::TextureFormat::Enum(ref.m_format) )
			, "Texture (handle %d, '%s', %s) is compressed and can't be cleared."
			, _handle.idx
			, ref.m_name.getCPtr()
			, bimg::getName(bimg::TextureFormat::Enum(ref.m_format) )
			);
		BX_ASSERT( (ref.m_flags & BGFX_TEXTURE_RT_MSAA_MASK) <= BGFX_TEXTURE_RT
			, "Texture (handle %d, '%s') is multisampled and can't be cleared; use a view clear instead."
			, _handle.idx
			, ref.m_name.getCPtr()
			);

		s_ctx->clearTexture(_handle, _mip, _numMips, _layer, _numLayers);
	}

	uint32_t read(const BufferRegion& _src, void* _data)
	{
		BX_ASSERT(NULL != _data, "_data can't be NULL");
		return s_ctx->readBuffer(_src.handle, _data, _src.offset, 0 == _src.size ? UINT32_MAX : _src.size);
	}

	FrameBufferHandle createFrameBuffer(uint16_t _width, uint16_t _height, TextureFormat::Enum _format, uint64_t _textureFlags)
	{
		_textureFlags |= _textureFlags&BGFX_TEXTURE_RT_MSAA_MASK ? 0 : BGFX_TEXTURE_RT;
		TextureHandle th = createTexture2D(_width, _height, false, 1, _format, _textureFlags);
		return createFrameBuffer(1, &th, true);
	}

	FrameBufferHandle createFrameBuffer(BackbufferRatio::Enum _ratio, TextureFormat::Enum _format, uint64_t _textureFlags)
	{
		BX_ASSERT(_ratio < BackbufferRatio::Count, "Invalid back buffer ratio.");
		_textureFlags |= _textureFlags&BGFX_TEXTURE_RT_MSAA_MASK ? 0 : BGFX_TEXTURE_RT;
		TextureHandle th = createTexture2D(_ratio, false, 1, _format, _textureFlags);
		return createFrameBuffer(1, &th, true);
	}

	static void attachmentsInit(Attachment* _attachment, uint8_t _num, const TextureHandle* _handles)
	{
		for (uint8_t ii = 0; ii < _num; ++ii)
		{
			const TextureHandle handle = _handles[ii];
			uint8_t flags = BGFX_ATTACHMENT_NONE;

			if (s_ctx->m_textureHandle.isValid(handle.idx) )
			{
				const TextureRef& ref = s_ctx->m_textureRef[handle.idx];

				if (ref.hasMips()
				&& !ref.isDepth() )
				{
					flags = BGFX_ATTACHMENT_AUTO_GEN_MIPS;
				}
			}

			_attachment[ii].init(handle, Access::Write, 0, 1, 0, flags);
		}
	}

	FrameBufferHandle createFrameBuffer(uint8_t _num, const TextureHandle* _handles, bool _destroyTextures)
	{
		Attachment attachment[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		attachmentsInit(attachment, _num, _handles);
		return createFrameBuffer(_num, attachment, _destroyTextures);
	}

	FrameBufferHandle createFrameBuffer(uint8_t _num, const Attachment* _attachment, bool _destroyTextures)
	{
		BX_ASSERT(_num != 0, "Number of frame buffer attachments can't be 0.");
		BX_ASSERT(_num <= BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS
			, "Number of frame buffer attachments is larger than allowed %d (max: %d)."
			, _num
			, BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS
			);
		BX_ASSERT(NULL != _attachment, "_attachment can't be NULL");

		for (uint8_t ii = 0; ii < _num; ++ii)
		{
			if (s_ctx->m_textureHandle.isValid(_attachment[ii].handle.idx)
			&&  s_ctx->m_textureRef[_attachment[ii].handle.idx].m_transient)
			{
				BX_ASSERT(false
					, "Transient texture (handle %d) can't be attached to a frame buffer, use bgfx::allocTransientFrameBuffer."
					, _attachment[ii].handle.idx
					);
				return BGFX_INVALID_HANDLE;
			}
		}

		return s_ctx->createFrameBuffer(_num, _attachment, _destroyTextures);
	}

	FrameBufferHandle allocTransientFrameBuffer(uint8_t _num, const TextureHandle* _handles)
	{
		Attachment attachment[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		attachmentsInit(attachment, _num, _handles);
		return allocTransientFrameBuffer(_num, attachment);
	}

	FrameBufferHandle allocTransientFrameBuffer(uint8_t _num, const Attachment* _attachment)
	{
		BX_ASSERT(_num != 0, "Number of frame buffer attachments can't be 0.");
		BX_ASSERT(_num <= BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS
			, "Number of frame buffer attachments is larger than allowed %d (max: %d)."
			, _num
			, BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS
			);
		BX_ASSERT(NULL != _attachment, "_attachment can't be NULL");
		return s_ctx->allocTransientFrameBuffer(_num, _attachment);
	}

	FrameBufferHandle createFrameBuffer(const SwapChain& _desc)
	{
		BGFX_CHECK_CAPS(BGFX_CAPS_SWAP_CHAIN, "Swap chain is not supported!");
		BX_WARN(_desc.width > 0 && _desc.height > 0
			, "Invalid frame buffer dimensions (width %d, height %d)."
			, _desc.width
			, _desc.height
			);
		BX_ASSERT(_desc.colorSpace <= ColorSpace::Count, "Invalid swap chain color space %d.", _desc.colorSpace);
		BX_ASSERT(_desc.formatColor == TextureFormat::Count || bimg::isColor(bimg::TextureFormat::Enum(_desc.formatColor) )
			, "Invalid texture format for color (%s)."
			, bimg::getName(bimg::TextureFormat::Enum(_desc.formatColor) )
			);
		BX_ASSERT(_desc.formatDepthStencil == TextureFormat::Count || bimg::isDepth(bimg::TextureFormat::Enum(_desc.formatDepthStencil) )
			, "Invalid texture format for depth (%s)."
			, bimg::getName(bimg::TextureFormat::Enum(_desc.formatDepthStencil) )
			);
		return s_ctx->createFrameBuffer(_desc);
	}

	void updateSwapChain(FrameBufferHandle _handle, const SwapChain& _desc)
	{
		BGFX_CHECK_CAPS(BGFX_CAPS_SWAP_CHAIN, "Swap chain is not supported!");
		BX_WARN(_desc.width > 0 && _desc.height > 0
			, "Invalid frame buffer dimensions (width %d, height %d)."
			, _desc.width
			, _desc.height
			);
		s_ctx->updateSwapChain(_handle, _desc);
	}

	void setName(FrameBufferHandle _handle, const char* _name, int32_t _len)
	{
		s_ctx->setName(_handle, bx::StringView(_name, _len) );
	}
	TextureHandle getTexture(FrameBufferHandle _handle, uint8_t _attachment)
	{
		return s_ctx->getTexture(_handle, _attachment);
	}

	void destroy(FrameBufferHandle _handle)
	{
		if (s_ctx->m_frameBufferHandle.isValid(_handle.idx)
		&&  s_ctx->m_frameBufferRef[_handle.idx].m_transient)
		{
			BX_ASSERT(false, "Transient frame buffer (handle %d) can't be destroyed, bgfx frees it.", _handle.idx);
			return;
		}

		s_ctx->destroyFrameBuffer(_handle);
	}

	UniformHandle createUniform(const char* _name, UniformType::Enum _type, uint16_t _num)
	{
		BX_ASSERT(UniformType::End != _type && UniformType::Count > _type
			, "UniformType argument is not valid (_type: %d)!"
			, _type
			);
		return s_ctx->createUniform(_name, UniformFreq::Draw, _type, _num);
	}

	UniformHandle createUniform(const char* _name, UniformFreq::Enum _freq, UniformType::Enum _type, uint16_t _num)
	{
		BX_ASSERT(UniformType::End != _type && UniformType::Count > _type
			, "UniformType argument is not valid (_type: %d)!"
			, _type
			);
		BX_ASSERT(UniformFreq::Count > _freq
			, "UniformFreq argument is not valid (_freq: %d)!"
			, _freq
			);
		return s_ctx->createUniform(_name, _freq, _type, _num);
	}

	void getUniformInfo(UniformHandle _handle, UniformInfo& _info)
	{
		s_ctx->getUniformInfo(_handle, _info);
	}

	void destroy(UniformHandle _handle)
	{
		s_ctx->destroyUniform(_handle);
	}

	OcclusionQueryHandle createOcclusionQuery()
	{
		return s_ctx->createOcclusionQuery();
	}

	OcclusionQueryResult::Enum getResult(OcclusionQueryHandle _handle, int32_t* _result)
	{
		return s_ctx->getResult(_handle, _result);
	}

	void destroy(OcclusionQueryHandle _handle)
	{
		s_ctx->destroyOcclusionQuery(_handle);
	}

	void setPaletteColor(uint8_t _index, uint32_t _rgba)
	{
		const uint8_t rr = uint8_t(_rgba>>24);
		const uint8_t gg = uint8_t(_rgba>>16);
		const uint8_t bb = uint8_t(_rgba>> 8);
		const uint8_t aa = uint8_t(_rgba>> 0);

		const float rgba[4] =
		{
			rr * 1.0f/255.0f,
			gg * 1.0f/255.0f,
			bb * 1.0f/255.0f,
			aa * 1.0f/255.0f,
		};

		s_ctx->setPaletteColor(_index, rgba);
	}

	void setPaletteColor(uint8_t _index, float _r, float _g, float _b, float _a)
	{
		float rgba[4] = { _r, _g, _b, _a };
		s_ctx->setPaletteColor(_index, rgba);
	}

	void setPaletteColor(uint8_t _index, const float _rgba[4])
	{
		s_ctx->setPaletteColor(_index, _rgba);
	}

	bool checkView(ViewId _id)
	{
		// workaround GCC 4.9 type-limit check.
		const uint32_t id = _id;
		return id < BGFX_CONFIG_MAX_VIEWS;
	}

	void setViewName(ViewId _id, const char* _name, int32_t _len)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewName(_id, bx::StringView(_name, _len) );
	}

	void setViewRect(ViewId _id, int16_t _x, int16_t _y, uint16_t _width, uint16_t _height, float _minDepth, float _maxDepth)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewRect(_id, _x, _y, _width, _height, _minDepth, _maxDepth);
	}

	void setViewRect(ViewId _id, int16_t _x, int16_t _y, BackbufferRatio::Enum _ratio)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);

		uint16_t width  = uint16_t(s_ctx->m_init.swapChain.width);
		uint16_t height = uint16_t(s_ctx->m_init.swapChain.height);
		getTextureSizeFromRatio(_ratio, width, height);
		setViewRect(_id, _x, _y, width, height);
	}

	void setViewScissor(ViewId _id, uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewScissor(_id, _x, _y, _width, _height);
	}

	void setViewDepthBias(ViewId _id, int32_t _constant, float _slopeScale, float _clamp)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewDepthBias(_id, _constant, _slopeScale, _clamp);
	}

	void setViewSampleMask(ViewId _id, uint32_t _mask)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewSampleMask(_id, _mask);
	}

	void setViewClear(ViewId _id, uint16_t _flags, uint32_t _rgba, float _depth, uint8_t _stencil)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewClear(_id, _flags, _rgba, _depth, _stencil);
	}

	void setViewClear(ViewId _id, uint16_t _flags, float _depth, uint8_t _stencil, uint8_t _0, uint8_t _1, uint8_t _2, uint8_t _3, uint8_t _4, uint8_t _5, uint8_t _6, uint8_t _7)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);

		if constexpr (BX_ENABLED(BGFX_CONFIG_DEBUG) )
		{
			const uint8_t index[] = { _0, _1, _2, _3, _4, _5, _6, _7 };

			for (uint32_t ii = 0; ii < BX_COUNTOF(index); ++ii)
			{
				BX_ASSERT(UINT8_MAX == index[ii] || index[ii] < BGFX_CONFIG_MAX_COLOR_PALETTE
					, "setViewClear: Invalid palette index %d for frame buffer attachment %d (must be less than BGFX_CONFIG_MAX_COLOR_PALETTE (%d), or UINT8_MAX to leave the attachment unchanged)."
					, index[ii]
					, ii
					, BGFX_CONFIG_MAX_COLOR_PALETTE
					);
			}

			BX_UNUSED(index);
		}

		s_ctx->setViewClear(_id, _flags, _depth, _stencil, _0, _1, _2, _3, _4, _5, _6, _7);
	}

	void setViewMode(ViewId _id, ViewMode::Enum _mode)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewMode(_id, _mode);
	}

	void setViewFrameBuffer(ViewId _id, FrameBufferHandle _handle)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewFrameBuffer(_id, _handle);
	}

	void setViewTransform(ViewId _id, const void* _view, const void* _proj)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewTransform(_id, _view, _proj);
	}

	void setViewOrder(ViewId _id, uint16_t _num, const ViewId* _order)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewOrder(_id, _num, _order);
	}

	void setViewShadingRate(ViewId _id, ShadingRate::Enum _shadingRate)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->setViewShadingRate(_id, _shadingRate);
	}

	void resetView(ViewId _id)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		s_ctx->resetView(_id);
	}

#define BGFX_CHECK_ENCODER0()                               \
	BGFX_CHECK_API_THREAD();                                \
	BGFX_FATAL(NULL != s_ctx->m_encoder0, Fatal::DebugCheck \
		, "bgfx is configured to allow only encoder API. See: `BGFX_CONFIG_ENCODER_API_ONLY`.")

	void setMarker(const char* _name, int32_t _len)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setMarker(_name, _len);
	}

	void setState(uint64_t _state, uint32_t _rgba)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setState(_state, _rgba);
	}

	void setCondition(OcclusionQueryHandle _handle, bool _visible)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setCondition(_handle, _visible);
	}

	void setStencil(uint32_t _fstencil, uint32_t _bstencil)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setStencil(_fstencil, _bstencil);
	}

	void setSampleMask(uint32_t _mask)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setSampleMask(_mask);
	}

	uint16_t setScissor(uint16_t _x, uint16_t _y, uint16_t _width, uint16_t _height)
	{
		BGFX_CHECK_ENCODER0();
		return s_ctx->m_encoder0->setScissor(_x, _y, _width, _height);
	}

	void setScissor(uint16_t _cache)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setScissor(_cache);
	}

	uint16_t setDepthControl(int32_t _constant, float _slopeScale, float _clamp, bool _depthClamp)
	{
		BGFX_CHECK_ENCODER0();
		return s_ctx->m_encoder0->setDepthControl(_constant, _slopeScale, _clamp, _depthClamp);
	}

	void setDepthControl(uint16_t _cache)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setDepthControl(_cache);
	}

	uint32_t setTransform(const void* _mtx, uint16_t _num)
	{
		BGFX_CHECK_ENCODER0();
		return s_ctx->m_encoder0->setTransform(_mtx, _num);
	}

	uint32_t allocTransform(Transform* _transform, uint16_t _num)
	{
		BGFX_CHECK_ENCODER0();
		return s_ctx->m_encoder0->allocTransform(_transform, _num);
	}

	void setTransform(uint32_t _cache, uint16_t _num)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setTransform(_cache, _num);
	}

	void setUniform(UniformHandle _handle, const void* _value, uint16_t _num)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setUniform(_handle, _value, _num);
	}

	void setUniformRef(UniformHandle _handle, const void* _ptr, uint16_t _num)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setUniformRef(_handle, _ptr, _num);
	}

	void setViewUniform(ViewId _id, UniformHandle _handle, const void* _value, uint16_t _num)
	{
		BX_ASSERT(checkView(_id), "Invalid view id: %d", _id);
		BGFX_CHECK_HANDLE("setUniform", s_ctx->m_uniformHandle, _handle);
		s_ctx->setViewUniform(_id, _handle, _value, _num);
	}

	void setFrameUniform(UniformHandle _handle, const void* _value, uint16_t _num)
	{
		BGFX_CHECK_HANDLE("setUniform", s_ctx->m_uniformHandle, _handle);
		s_ctx->setViewUniform(UINT16_MAX, _handle, _value, _num);
	}

	void setIndexBuffer(IndexBufferHandle _handle)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setIndexBuffer(_handle);
	}

	void setIndexBuffer(IndexBufferHandle _handle, uint32_t _firstIndex, uint32_t _numIndices)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setIndexBuffer(_handle, _firstIndex, _numIndices);
	}

	void setIndexBuffer(DynamicIndexBufferHandle _handle)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setIndexBuffer(_handle);
	}

	void setIndexBuffer(DynamicIndexBufferHandle _handle, uint32_t _firstIndex, uint32_t _numIndices)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setIndexBuffer(_handle, _firstIndex, _numIndices);
	}

	void setIndexBuffer(const TransientIndexBuffer* _tib)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setIndexBuffer(_tib);
	}

	void setIndexBuffer(const TransientIndexBuffer* _tib, uint32_t _firstIndex, uint32_t _numIndices)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setIndexBuffer(_tib, _firstIndex, _numIndices);
	}

	void setVertexBuffer(
		  uint8_t _stream
		, VertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle
		)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setVertexBuffer(_stream, _handle, _startVertex, _numVertices, _layoutHandle);
	}

	void setVertexBuffer(uint8_t _stream, VertexBufferHandle _handle)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setVertexBuffer(_stream, _handle);
	}

	void setVertexBuffer(
		  uint8_t _stream
		, DynamicVertexBufferHandle _handle
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle
		)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setVertexBuffer(_stream, _handle, _startVertex, _numVertices, _layoutHandle);
	}

	void setVertexBuffer(uint8_t _stream, DynamicVertexBufferHandle _handle)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setVertexBuffer(_stream, _handle);
	}

	void setVertexBuffer(
		  uint8_t _stream
		, const TransientVertexBuffer* _tvb
		, uint32_t _startVertex
		, uint32_t _numVertices
		, VertexLayoutHandle _layoutHandle
		)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setVertexBuffer(_stream, _tvb, _startVertex, _numVertices, _layoutHandle);
	}

	void setVertexBuffer(uint8_t _stream, const TransientVertexBuffer* _tvb)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setVertexBuffer(_stream, _tvb);
	}

	void setVertexCount(uint32_t _numVertices)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setVertexCount(_numVertices);
	}

	void setInstanceDataBuffer(const InstanceDataBuffer* _idb)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setInstanceDataBuffer(_idb);
	}

	void setInstanceDataBuffer(const InstanceDataBuffer* _idb, uint32_t _start, uint32_t _num)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setInstanceDataBuffer(_idb, _start, _num);
	}

	void setInstanceDataBuffer(VertexBufferHandle _handle, uint32_t _startVertex, uint32_t _num)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setInstanceDataBuffer(_handle, _startVertex, _num);
	}

	void setInstanceDataBuffer(DynamicVertexBufferHandle _handle, uint32_t _startVertex, uint32_t _num)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setInstanceDataBuffer(_handle, _startVertex, _num);
	}

	void setInstanceCount(uint32_t _numInstances)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setInstanceCount(_numInstances);
	}

	void setTexture(uint8_t _stage, UniformHandle _sampler, TextureHandle _handle, uint32_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setTexture(_stage, _sampler, _handle, _flags);
	}

	void setTexture(uint8_t _stage, UniformHandle _sampler, TextureHandle _handle, uint16_t _firstLayer, uint16_t _numLayers, uint8_t _firstMip, uint8_t _numMips, uint32_t _flags, uint8_t _lodMin, uint8_t _lodMax)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setTexture(_stage, _sampler, _handle, _firstLayer, _numLayers, _firstMip, _numMips, _flags, _lodMin, _lodMax);
	}

	void touch(ViewId _id)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->touch(_id);
	}

	void submit(ViewId _id, ProgramHandle _program, uint32_t _depth, uint8_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->submit(_id, _program, _depth, _flags);
	}

	void submit(ViewId _id, ProgramHandle _program, OcclusionQueryHandle _occlusionQuery, uint32_t _depth, uint8_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->submit(_id, _program, _occlusionQuery, _depth, _flags);
	}

	void submit(ViewId _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint32_t _start, uint32_t _num, uint32_t _depth, uint8_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->submit(_id, _program, _indirectHandle, _start, _num, _depth, _flags);
	}

	void submit(ViewId _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint32_t _start, IndexBufferHandle _numHandle, uint32_t _numIndex, uint32_t _numMax, uint32_t _depth, uint8_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->submit(_id, _program, _indirectHandle, _start, _numHandle, _numIndex, _numMax, _depth, _flags);
	}

	void setBuffer(uint8_t _stage, IndexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setBuffer(_stage, _handle, _access, _offset, _size);
	}

	void setBuffer(uint8_t _stage, VertexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setBuffer(_stage, _handle, _access, _offset, _size);
	}

	void setBuffer(uint8_t _stage, DynamicIndexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setBuffer(_stage, _handle, _access, _offset, _size);
	}

	void setBuffer(uint8_t _stage, DynamicVertexBufferHandle _handle, Access::Enum _access, uint32_t _offset, uint32_t _size)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setBuffer(_stage, _handle, _access, _offset, _size);
	}

	void setBuffer(uint8_t _stage, IndirectBufferHandle _handle, Access::Enum _access)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setBuffer(_stage, _handle, _access);
	}

	void setImage(uint8_t _stage, TextureHandle _handle, uint8_t _mip, Access::Enum _access, TextureFormat::Enum _format)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setImage(_stage, _handle, _mip, _access, _format);
	}

	void setImage(uint8_t _stage, TextureHandle _handle, uint16_t _firstLayer, uint16_t _numLayers, uint8_t _mip, Access::Enum _access, TextureFormat::Enum _format)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->setImage(_stage, _handle, _firstLayer, _numLayers, _mip, _access, _format);
	}

	void dispatch(ViewId _id, ProgramHandle _handle, uint32_t _numX, uint32_t _numY, uint32_t _numZ, uint8_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->dispatch(_id, _handle, _numX, _numY, _numZ, _flags);
	}

	void dispatch(ViewId _id, ProgramHandle _handle, IndirectBufferHandle _indirectHandle, uint32_t _start, uint32_t _num, uint8_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->dispatch(_id, _handle, _indirectHandle, _start, _num, _flags);
	}

	void discard(uint8_t _flags)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->discard(_flags);
	}

	void blit(ViewId _id, const TextureRegion& _dst, const TextureRegion& _src)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->blit(_id, _dst, _src);
	}

	void blit(ViewId _id, const BufferRegion& _dst, const BufferRegion& _src)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->blit(_id, _dst, _src);
	}

	void blit(ViewId _id, const BufferRegion& _dst, const TextureRegion& _src)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->blit(_id, _dst, _src);
	}

	void blit(ViewId _id, const TextureRegion& _dst, const BufferRegion& _src)
	{
		BGFX_CHECK_ENCODER0();
		s_ctx->m_encoder0->blit(_id, _dst, _src);
	}

	void requestScreenShot(FrameBufferHandle _handle, const char* _filePath)
	{
		BGFX_CHECK_API_THREAD();
		s_ctx->requestScreenShot(_handle, _filePath);
	}

#undef BGFX_CHECK_ENCODER0

} // namespace bgfx

#if BGFX_CONFIG_PREFER_DISCRETE_GPU
extern "C"
{
	// When laptop setup has integrated and discrete GPU, following driver workarounds will
	// select discrete GPU:

	// Reference(s):
	// - https://web.archive.org/web/20180722051003/https://docs.nvidia.com/gameworks/content/technologies/desktop/optimus.htm
	//
	__declspec(dllexport) uint32_t NvOptimusEnablement = UINT32_C(1);

	// Reference(s):
	// - https://web.archive.org/web/20180722051032/https://gpuopen.com/amdpowerxpressrequesthighperformance/
	//
	__declspec(dllexport) uint32_t AmdPowerXpressRequestHighPerformance = UINT32_C(1);
}
#endif // BGFX_CONFIG_PREFER_DISCRETE_GPU

#define BGFX_TEXTURE_FORMAT_BIMG(_fmt) \
	static_assert(uint32_t(bgfx::TextureFormat::_fmt) == uint32_t(bimg::TextureFormat::_fmt) )

BGFX_TEXTURE_FORMAT_BIMG(BC1);
BGFX_TEXTURE_FORMAT_BIMG(BC2);
BGFX_TEXTURE_FORMAT_BIMG(BC3);
BGFX_TEXTURE_FORMAT_BIMG(BC4);
BGFX_TEXTURE_FORMAT_BIMG(BC4S);
BGFX_TEXTURE_FORMAT_BIMG(BC5);
BGFX_TEXTURE_FORMAT_BIMG(BC5S);
BGFX_TEXTURE_FORMAT_BIMG(BC6H);
BGFX_TEXTURE_FORMAT_BIMG(BC6HU);
BGFX_TEXTURE_FORMAT_BIMG(BC7);
BGFX_TEXTURE_FORMAT_BIMG(ETC1);
BGFX_TEXTURE_FORMAT_BIMG(ETC2);
BGFX_TEXTURE_FORMAT_BIMG(ETC2A);
BGFX_TEXTURE_FORMAT_BIMG(ETC2A1);
BGFX_TEXTURE_FORMAT_BIMG(PTC12);
BGFX_TEXTURE_FORMAT_BIMG(PTC14);
BGFX_TEXTURE_FORMAT_BIMG(PTC12A);
BGFX_TEXTURE_FORMAT_BIMG(PTC14A);
BGFX_TEXTURE_FORMAT_BIMG(PTC22);
BGFX_TEXTURE_FORMAT_BIMG(PTC24);
BGFX_TEXTURE_FORMAT_BIMG(ATC);
BGFX_TEXTURE_FORMAT_BIMG(ATCE);
BGFX_TEXTURE_FORMAT_BIMG(ATCI);
BGFX_TEXTURE_FORMAT_BIMG(ASTC4x4);
BGFX_TEXTURE_FORMAT_BIMG(ASTC5x4);
BGFX_TEXTURE_FORMAT_BIMG(ASTC5x5);
BGFX_TEXTURE_FORMAT_BIMG(ASTC6x5);
BGFX_TEXTURE_FORMAT_BIMG(ASTC6x6);
BGFX_TEXTURE_FORMAT_BIMG(ASTC8x5);
BGFX_TEXTURE_FORMAT_BIMG(ASTC8x6);
BGFX_TEXTURE_FORMAT_BIMG(ASTC8x8);
BGFX_TEXTURE_FORMAT_BIMG(ASTC10x5);
BGFX_TEXTURE_FORMAT_BIMG(ASTC10x6);
BGFX_TEXTURE_FORMAT_BIMG(ASTC10x8);
BGFX_TEXTURE_FORMAT_BIMG(ASTC10x10);
BGFX_TEXTURE_FORMAT_BIMG(ASTC12x10);
BGFX_TEXTURE_FORMAT_BIMG(ASTC12x12);
BGFX_TEXTURE_FORMAT_BIMG(Unknown);
BGFX_TEXTURE_FORMAT_BIMG(R1);
BGFX_TEXTURE_FORMAT_BIMG(A8);
BGFX_TEXTURE_FORMAT_BIMG(R8);
BGFX_TEXTURE_FORMAT_BIMG(R8I);
BGFX_TEXTURE_FORMAT_BIMG(R8U);
BGFX_TEXTURE_FORMAT_BIMG(R8S);
BGFX_TEXTURE_FORMAT_BIMG(R16);
BGFX_TEXTURE_FORMAT_BIMG(R16I);
BGFX_TEXTURE_FORMAT_BIMG(R16U);
BGFX_TEXTURE_FORMAT_BIMG(R16F);
BGFX_TEXTURE_FORMAT_BIMG(R16S);
BGFX_TEXTURE_FORMAT_BIMG(R32I);
BGFX_TEXTURE_FORMAT_BIMG(R32U);
BGFX_TEXTURE_FORMAT_BIMG(R32F);
BGFX_TEXTURE_FORMAT_BIMG(RG8);
BGFX_TEXTURE_FORMAT_BIMG(RG8I);
BGFX_TEXTURE_FORMAT_BIMG(RG8U);
BGFX_TEXTURE_FORMAT_BIMG(RG8S);
BGFX_TEXTURE_FORMAT_BIMG(RG16);
BGFX_TEXTURE_FORMAT_BIMG(RG16I);
BGFX_TEXTURE_FORMAT_BIMG(RG16U);
BGFX_TEXTURE_FORMAT_BIMG(RG16F);
BGFX_TEXTURE_FORMAT_BIMG(RG16S);
BGFX_TEXTURE_FORMAT_BIMG(RG32I);
BGFX_TEXTURE_FORMAT_BIMG(RG32U);
BGFX_TEXTURE_FORMAT_BIMG(RG32F);
BGFX_TEXTURE_FORMAT_BIMG(RGB8);
BGFX_TEXTURE_FORMAT_BIMG(RGB8I);
BGFX_TEXTURE_FORMAT_BIMG(RGB8U);
BGFX_TEXTURE_FORMAT_BIMG(RGB8S);
BGFX_TEXTURE_FORMAT_BIMG(RGB9E5F);
BGFX_TEXTURE_FORMAT_BIMG(BGRA8);
BGFX_TEXTURE_FORMAT_BIMG(RGBA8);
BGFX_TEXTURE_FORMAT_BIMG(RGBA8I);
BGFX_TEXTURE_FORMAT_BIMG(RGBA8U);
BGFX_TEXTURE_FORMAT_BIMG(RGBA8S);
BGFX_TEXTURE_FORMAT_BIMG(RGBA16);
BGFX_TEXTURE_FORMAT_BIMG(RGBA16I);
BGFX_TEXTURE_FORMAT_BIMG(RGBA16U);
BGFX_TEXTURE_FORMAT_BIMG(RGBA16F);
BGFX_TEXTURE_FORMAT_BIMG(RGBA16S);
BGFX_TEXTURE_FORMAT_BIMG(RGBA32I);
BGFX_TEXTURE_FORMAT_BIMG(RGBA32U);
BGFX_TEXTURE_FORMAT_BIMG(RGBA32F);
BGFX_TEXTURE_FORMAT_BIMG(B5G6R5);
BGFX_TEXTURE_FORMAT_BIMG(R5G6B5);
BGFX_TEXTURE_FORMAT_BIMG(BGRA4);
BGFX_TEXTURE_FORMAT_BIMG(RGBA4);
BGFX_TEXTURE_FORMAT_BIMG(BGR5A1);
BGFX_TEXTURE_FORMAT_BIMG(RGB5A1);
BGFX_TEXTURE_FORMAT_BIMG(RGB10A2);
BGFX_TEXTURE_FORMAT_BIMG(RGB10A2U);
BGFX_TEXTURE_FORMAT_BIMG(RG11B10F);
BGFX_TEXTURE_FORMAT_BIMG(UnknownDepth);
BGFX_TEXTURE_FORMAT_BIMG(D16);
BGFX_TEXTURE_FORMAT_BIMG(D24);
BGFX_TEXTURE_FORMAT_BIMG(D24S8);
BGFX_TEXTURE_FORMAT_BIMG(D32);
BGFX_TEXTURE_FORMAT_BIMG(D16F);
BGFX_TEXTURE_FORMAT_BIMG(D24F);
BGFX_TEXTURE_FORMAT_BIMG(D32F);
BGFX_TEXTURE_FORMAT_BIMG(D32FS8);
BGFX_TEXTURE_FORMAT_BIMG(D0S8);
BGFX_TEXTURE_FORMAT_BIMG(Count);

#undef BGFX_TEXTURE_FORMAT_BIMG

#include <bgfx/c99/bgfx.h>

#define FLAGS_MASK_TEST(_flags, _mask) ( (_flags) == ( (_flags) & (_mask) ) )

static_assert(FLAGS_MASK_TEST(0
	| BGFX_SAMPLER_INTERNAL_DEFAULT
	| BGFX_SAMPLER_INTERNAL_SHARED
	, BGFX_SAMPLER_RESERVED_MASK
	) );

static_assert(FLAGS_MASK_TEST(0
	| BGFX_RESET_INTERNAL_FORCE
	, BGFX_RESET_RESERVED_MASK
	) );

static_assert(BGFX_SWAP_CHAIN_FULLSCREEN             == BGFX_RESET_FULLSCREEN);
static_assert(BGFX_SWAP_CHAIN_SRGB_BACKBUFFER        == BGFX_RESET_SRGB_BACKBUFFER);
static_assert(BGFX_SWAP_CHAIN_HDR10                  == BGFX_RESET_HDR10);
static_assert(BGFX_SWAP_CHAIN_HIDPI                  == BGFX_RESET_HIDPI);
static_assert(BGFX_SWAP_CHAIN_TRANSPARENT_BACKBUFFER == BGFX_RESET_TRANSPARENT_BACKBUFFER);
static_assert(BGFX_SWAP_CHAIN_MSAA_X2                == BGFX_RESET_MSAA_X2);
static_assert(BGFX_SWAP_CHAIN_MSAA_X4                == BGFX_RESET_MSAA_X4);
static_assert(BGFX_SWAP_CHAIN_MSAA_X8                == BGFX_RESET_MSAA_X8);
static_assert(BGFX_SWAP_CHAIN_MSAA_X16               == BGFX_RESET_MSAA_X16);
static_assert(BGFX_SWAP_CHAIN_MSAA_SHIFT             == BGFX_RESET_MSAA_SHIFT);
static_assert(BGFX_SWAP_CHAIN_MSAA_MASK              == BGFX_RESET_MSAA_MASK);

static_assert(FLAGS_MASK_TEST(0
	| BGFX_SWAP_CHAIN_FULLSCREEN
	| BGFX_SWAP_CHAIN_MSAA_MASK
	| BGFX_SWAP_CHAIN_SRGB_BACKBUFFER
	| BGFX_SWAP_CHAIN_HDR10
	| BGFX_SWAP_CHAIN_HIDPI
	| BGFX_SWAP_CHAIN_TRANSPARENT_BACKBUFFER
	, ~(0
		| BGFX_RESET_VSYNC
		| BGFX_RESET_MAXANISOTROPY
		| BGFX_RESET_CAPTURE
		| BGFX_RESET_FLUSH_AFTER_RENDER
		| BGFX_RESET_FLIP_AFTER_RENDER
		| BGFX_RESET_SUSPEND
		| BGFX_RESET_LOW_LATENCY_MASK
		| BGFX_RESET_RESERVED_MASK
		)
	) );

static_assert(FLAGS_MASK_TEST(0
	| BGFX_STATE_INTERNAL_SCISSOR
	| BGFX_STATE_INTERNAL_OCCLUSION_QUERY
	, BGFX_STATE_RESERVED_MASK
	) );

static_assert(FLAGS_MASK_TEST(0
	| BGFX_SUBMIT_INTERNAL_OCCLUSION_VISIBLE
	, BGFX_SUBMIT_INTERNAL_RESERVED_MASK
	) );

static_assert( (0
	| BGFX_STATE_ALPHA_REF_MASK
	| BGFX_STATE_BLEND_ALPHA_TO_COVERAGE
	| BGFX_STATE_BLEND_EQUATION_MASK
	| BGFX_STATE_BLEND_INDEPENDENT
	| BGFX_STATE_BLEND_MASK
	| BGFX_STATE_CONSERVATIVE_RASTER
	| BGFX_STATE_CULL_MASK
	| BGFX_STATE_DEPTH_TEST_MASK
	| BGFX_STATE_FRONT_CCW
	| BGFX_STATE_LINEAA
	| BGFX_STATE_MSAA
	| BGFX_STATE_POINT_SIZE_MASK
	| BGFX_STATE_PT_MASK
	| BGFX_STATE_RESERVED_MASK
	| BGFX_STATE_WRITE_MASK
	) == (0
	^ BGFX_STATE_ALPHA_REF_MASK
	^ BGFX_STATE_BLEND_ALPHA_TO_COVERAGE
	^ BGFX_STATE_BLEND_EQUATION_MASK
	^ BGFX_STATE_BLEND_INDEPENDENT
	^ BGFX_STATE_BLEND_MASK
	^ BGFX_STATE_CONSERVATIVE_RASTER
	^ BGFX_STATE_CULL_MASK
	^ BGFX_STATE_DEPTH_TEST_MASK
	^ BGFX_STATE_FRONT_CCW
	^ BGFX_STATE_LINEAA
	^ BGFX_STATE_MSAA
	^ BGFX_STATE_POINT_SIZE_MASK
	^ BGFX_STATE_PT_MASK
	^ BGFX_STATE_RESERVED_MASK
	^ BGFX_STATE_WRITE_MASK
	) );


static_assert( (0
	| BGFX_CAPS_BLEND_INDEPENDENT
	| BGFX_CAPS_COMPUTE
	| BGFX_CAPS_CONSERVATIVE_RASTER
	| BGFX_CAPS_DRAW_INDIRECT
	| BGFX_CAPS_FRAGMENT_ORDERING
	| BGFX_CAPS_GRAPHICS_DEBUGGER
	| BGFX_CAPS_HDR10
	| BGFX_CAPS_INDEX32
	| BGFX_CAPS_RENDERER_MULTITHREADED
	| BGFX_CAPS_SWAP_CHAIN
	| BGFX_CAPS_TEXTURE_ALIASING
	| BGFX_CAPS_TEXTURE_CUBE_ARRAY
	| BGFX_CAPS_TEXTURE_DIRECT_ACCESS
	| BGFX_CAPS_TEXTURE_EXTERNAL
	| BGFX_CAPS_TEXTURE_EXTERNAL_SHARED
	| BGFX_CAPS_VERTEX_ATTRIB_UINT10
	| BGFX_CAPS_PRIMITIVE_ID
	| BGFX_CAPS_VIEWPORT_LAYER_ARRAY
	| BGFX_CAPS_DRAW_INDIRECT_COUNT
	) == (0
	^ BGFX_CAPS_BLEND_INDEPENDENT
	^ BGFX_CAPS_COMPUTE
	^ BGFX_CAPS_CONSERVATIVE_RASTER
	^ BGFX_CAPS_DRAW_INDIRECT
	^ BGFX_CAPS_FRAGMENT_ORDERING
	^ BGFX_CAPS_GRAPHICS_DEBUGGER
	^ BGFX_CAPS_HDR10
	^ BGFX_CAPS_INDEX32
	^ BGFX_CAPS_RENDERER_MULTITHREADED
	^ BGFX_CAPS_SWAP_CHAIN
	^ BGFX_CAPS_TEXTURE_ALIASING
	^ BGFX_CAPS_TEXTURE_CUBE_ARRAY
	^ BGFX_CAPS_TEXTURE_DIRECT_ACCESS
	^ BGFX_CAPS_TEXTURE_EXTERNAL
	^ BGFX_CAPS_TEXTURE_EXTERNAL_SHARED
	^ BGFX_CAPS_VERTEX_ATTRIB_UINT10
	^ BGFX_CAPS_PRIMITIVE_ID
	^ BGFX_CAPS_VIEWPORT_LAYER_ARRAY
	^ BGFX_CAPS_DRAW_INDIRECT_COUNT
	) );

#undef FLAGS_MASK_TEST

namespace bgfx
{
	struct CallbackC99 : public CallbackI
	{
		virtual ~CallbackC99()
		{
		}

		virtual void fatal(const char* _filePath, uint16_t _line, Fatal::Enum _code, const char* _str) override
		{
			m_interface->vtbl->fatal(m_interface, _filePath, _line, (bgfx_fatal_t)_code, _str);
		}

		virtual void traceVargs(const char* _filePath, uint16_t _line, const char* _format, va_list _argList) override
		{
			m_interface->vtbl->trace_vargs(m_interface, _filePath, _line, _format, _argList);
		}

		virtual void profilerBegin(const char* _name, uint32_t _abgr, const char* _filePath, uint16_t _line) override
		{
			if (NULL != m_interface->vtbl->profiler_begin)
			{
				m_interface->vtbl->profiler_begin(m_interface, _name, _abgr, _filePath, _line);
			}
		}

		virtual void profilerBeginLiteral(const char* _name, uint32_t _abgr, const char* _filePath, uint16_t _line) override
		{
			if (NULL != m_interface->vtbl->profiler_begin_literal)
			{
				m_interface->vtbl->profiler_begin_literal(m_interface, _name, _abgr, _filePath, _line);
			}
		}

		virtual void profilerEnd() override
		{
			if (NULL != m_interface->vtbl->profiler_end)
			{
				m_interface->vtbl->profiler_end(m_interface);
			}
		}

		virtual uint32_t cacheReadSize(uint64_t _id) override
		{
			return NULL != m_interface->vtbl->cache_read_size
				? m_interface->vtbl->cache_read_size(m_interface, _id)
				: CallbackI::cacheReadSize(_id)
				;
		}

		virtual bool cacheRead(uint64_t _id, void* _data, uint32_t _size) override
		{
			return NULL != m_interface->vtbl->cache_read
				? m_interface->vtbl->cache_read(m_interface, _id, _data, _size)
				: CallbackI::cacheRead(_id, _data, _size)
				;
		}

		virtual void cacheWrite(uint64_t _id, const void* _data, uint32_t _size) override
		{
			if (NULL != m_interface->vtbl->cache_write)
			{
				m_interface->vtbl->cache_write(m_interface, _id, _data, _size);
			}
		}

		virtual void screenShot(const char* _filePath, uint32_t _width, uint32_t _height, uint32_t _pitch, TextureFormat::Enum _format, const void* _data, uint32_t _size, bool _yflip) override
		{
			m_interface->vtbl->screen_shot(m_interface, _filePath, _width, _height, _pitch, (bgfx_texture_format_t)_format, _data, _size, _yflip);
		}

		virtual void captureBegin(uint32_t _width, uint32_t _height, uint32_t _pitch, TextureFormat::Enum _format, bool _yflip) override
		{
			if (NULL != m_interface->vtbl->capture_begin)
			{
				m_interface->vtbl->capture_begin(m_interface, _width, _height, _pitch, (bgfx_texture_format_t)_format, _yflip);
			}
		}

		virtual void captureEnd() override
		{
			if (NULL != m_interface->vtbl->capture_end)
			{
				m_interface->vtbl->capture_end(m_interface);
			}
		}

		virtual void captureFrame(const void* _data, uint32_t _size) override
		{
			if (NULL != m_interface->vtbl->capture_frame)
			{
				m_interface->vtbl->capture_frame(m_interface, _data, _size);
			}
		}

		virtual void parallelFor(uint32_t _num, uint32_t _grain, JobFn _fn, void* _userData) override
		{
			if (NULL != m_interface->vtbl->parallel_for)
			{
				m_interface->vtbl->parallel_for(m_interface, _num, _grain, _fn, _userData);
			}
			else
			{
				CallbackI::parallelFor(_num, _grain, _fn, _userData);
			}
		}

		bgfx_callback_interface_t* m_interface;
	};

	class AllocatorC99 : public bx::AllocatorI
	{
	public:
		virtual ~AllocatorC99()
		{
		}

		virtual void* realloc(void* _ptr, size_t _size, size_t _align, const char* _file, uint32_t _line) override
		{
			return m_interface->vtbl->realloc(m_interface, _ptr, _size, _align, _file, _line);
		}

		bgfx_allocator_interface_t* m_interface;
	};

} // namespace bgfx

#include "bgfx.idl.inl"
