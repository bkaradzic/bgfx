/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if (BGFX_CONFIG_RENDERER_OPENGLES || BGFX_CONFIG_RENDERER_OPENGL)
#	include "renderer_gl.h"

#	if BGFX_USE_EGL

#		if BX_PLATFORM_RPI
#			include <X11/Xlib.h>
#			include <bcm_host.h>
#		endif // BX_PLATFORM_RPI

#define _EGL_CHECK(_check, _call)                                   \
	BX_MACRO_BLOCK_BEGIN                                            \
		EGLBoolean success = _call;                                 \
		_check(success, #_call "; EGL error 0x%x", eglGetError() ); \
	BX_MACRO_BLOCK_END

#if BGFX_CONFIG_DEBUG
#	define EGL_CHECK(_call) _EGL_CHECK(BX_ASSERT, _call)
#else
#	define EGL_CHECK(_call) _call
#endif // BGFX_CONFIG_DEBUG

namespace bgfx { namespace gl
{
#ifndef EGL_CONTEXT_FLAG_NO_ERROR_BIT_KHR
#	define EGL_CONTEXT_FLAG_NO_ERROR_BIT_KHR 0x00000008
#endif // EGL_CONTEXT_FLAG_NO_ERROR_BIT_KHR

#if BGFX_USE_GL_DYNAMIC_LIB

#define EGL_IMPORT                                                            \
	EGL_IMPORT_FUNC(PFNEGLBINDAPIPROC,              eglBindAPI);              \
	EGL_IMPORT_FUNC(PFNEGLCHOOSECONFIGPROC,         eglChooseConfig);         \
	EGL_IMPORT_FUNC(PFNEGLCREATECONTEXTPROC,        eglCreateContext);        \
	EGL_IMPORT_FUNC(PFNEGLCREATEPBUFFERSURFACEPROC, eglCreatePbufferSurface); \
	EGL_IMPORT_FUNC(PFNEGLCREATEWINDOWSURFACEPROC,  eglCreateWindowSurface);  \
	EGL_IMPORT_FUNC(PFNEGLDESTROYCONTEXTPROC,       eglDestroyContext);       \
	EGL_IMPORT_FUNC(PFNEGLDESTROYSURFACEPROC,       eglDestroySurface);       \
	EGL_IMPORT_FUNC(PFNEGLGETCURRENTCONTEXTPROC,    eglGetCurrentContext);    \
	EGL_IMPORT_FUNC(PFNEGLGETCURRENTDISPLAYPROC,    eglGetCurrentDisplay);    \
	EGL_IMPORT_FUNC(PFNEGLGETCURRENTSURFACEPROC,    eglGetCurrentSurface);    \
	EGL_IMPORT_FUNC(PFNEGLGETPLATFORMDISPLAYPROC,   eglGetPlatformDisplay);   \
	EGL_IMPORT_FUNC(PFNEGLGETDISPLAYPROC,           eglGetDisplay);           \
	EGL_IMPORT_FUNC(PFNEGLGETERRORPROC,             eglGetError);             \
	EGL_IMPORT_FUNC(PFNEGLGETPROCADDRESSPROC,       eglGetProcAddress);       \
	EGL_IMPORT_FUNC(PFNEGLINITIALIZEPROC,           eglInitialize);           \
	EGL_IMPORT_FUNC(PFNEGLMAKECURRENTPROC,          eglMakeCurrent);          \
	EGL_IMPORT_FUNC(PFNEGLQUERYCONTEXTPROC,         eglQueryContext);         \
	EGL_IMPORT_FUNC(PFNEGLRELEASETHREADPROC,        eglReleaseThread);        \
	EGL_IMPORT_FUNC(PFNEGLSWAPBUFFERSPROC,          eglSwapBuffers);          \
	EGL_IMPORT_FUNC(PFNEGLSWAPINTERVALPROC,         eglSwapInterval);         \
	EGL_IMPORT_FUNC(PFNEGLTERMINATEPROC,            eglTerminate);            \
	EGL_IMPORT_FUNC(PFNEGLQUERYSTRINGPROC,          eglQueryString);          \
	EGL_IMPORT_FUNC(PFNEGLGETCONFIGSPROC,           eglGetConfigs);           \
	EGL_IMPORT_FUNC(PFNEGLGETCONFIGATTRIBPROC,      eglGetConfigAttrib);      \

#define EGL_IMPORT_FUNC(_proto, _func) _proto _func
EGL_IMPORT
#undef EGL_IMPORT_FUNC

	void eglClose(void* _handle)
	{
		bx::dlclose(_handle);

#define EGL_IMPORT_FUNC(_proto, _func) _func = NULL
EGL_IMPORT
#undef EGL_IMPORT_FUNC
	}

	void* eglOpen()
	{
		const char* eglDllName =
#if BX_PLATFORM_LINUX
			"libEGL.so.1"
#else
			"libEGL." BX_DL_EXT
#endif // BX_PLATFORM_*
			;

		void* handle = bx::dlopen(eglDllName);

		if (NULL == handle)
		{
			BX_TRACE("Init error: Failed to load %s.", eglDllName);
			return NULL;
		}

		bool imported = true;

#define EGL_IMPORT_FUNC(_proto, _func)         \
	_func = (_proto)bx::dlsym(handle, #_func); \
	BX_TRACE("%p " #_func, _func);             \
	imported &= NULL != _func
EGL_IMPORT
#undef EGL_IMPORT_FUNC

		if (!imported)
		{
			BX_TRACE("Init error: Failed to import functions from %s.", eglDllName);
			eglClose(handle);
			return NULL;
		}

		return handle;
	}

#else

	void* eglOpen()
	{
		return NULL;
	}

	void eglClose(void* /*_handle*/)
	{
	}
#endif // BGFX_USE_GL_DYNAMIC_LIB

#if BX_PLATFORM_LINUX
#	define WL_EGL_IMPORT                                                                            \
		WL_EGL_FUNC(struct wl_egl_window *, wl_egl_window_create, (struct wl_surface *, int, int) ) \
		WL_EGL_FUNC(void, wl_egl_window_destroy, (struct wl_egl_window *))                          \
		WL_EGL_FUNC(void, wl_egl_window_resize, (struct wl_egl_window *, int, int, int, int))       \
		WL_EGL_FUNC(void, wl_egl_window_get_attached_size, (struct wl_egl_window *, int *, int *) ) \

#	define WL_EGL_FUNC(rt, fname, params)     \
		typedef rt(*PFNWLEGL_##fname) params; \
		PFNWLEGL_##fname fname;

WL_EGL_IMPORT

#	undef WL_EGL_FUNC

	void* waylandEglOpen()
	{
		void* handle = bx::dlopen("libwayland-egl.so.1");

		if (NULL == handle)
		{
			BX_TRACE("Init error: Failed to load libwayland-egl.so.1.");
			return NULL;
		}

#	define WL_EGL_FUNC(rt, fname, params) fname = (PFNWLEGL_##fname) bx::dlsym(handle, #fname);
		WL_EGL_IMPORT
#	undef WL_EGL_FUNC

		return handle;
	}

	void waylandEglClose(void* _handle)
	{
		bx::dlclose(_handle);

#	define WL_EGL_FUNC(rt, fname, params) fname = NULL;
		WL_EGL_IMPORT
#	undef WL_EGL_FUNC
	}
#endif // BX_PLATFORM_LINUX

#	define GL_IMPORT(_optional, _proto, _func, _import) _proto _func = NULL
#	include "glimports.h"

	static EGLint s_contextAttrs[16];

	static EGLSurface createWindowSurface(EGLDisplay _display, EGLConfig _config, EGLNativeWindowType _nwh, bool _colorspaceSupport, bool _srgb)
	{
		if (_colorspaceSupport
		&&  _srgb)
		{
			const EGLint attribs[] =
			{
				EGL_GL_COLORSPACE_KHR, EGL_GL_COLORSPACE_SRGB_KHR,
				EGL_NONE
			};

			EGLSurface surface = eglCreateWindowSurface(_display, _config, _nwh, attribs);

			if (EGL_NO_SURFACE != surface)
			{
				return surface;
			}
		}

		return eglCreateWindowSurface(_display, _config, _nwh, NULL);
	}

	struct SwapChainGL
	{
		SwapChainGL(EGLDisplay _display, EGLConfig _config, EGLContext _context, EGLNativeWindowType _nwh, int32_t _width, int32_t _height)
			: m_nwh(_nwh)
			, m_display(_display)
#	if BX_PLATFORM_LINUX
			, m_eglWindow(NULL)
#	endif
			, m_swapInterval(-1)
		{
			EGLSurface defaultDrawSurface = eglGetCurrentSurface(EGL_DRAW);
			EGLSurface defaultReadSurface = eglGetCurrentSurface(EGL_READ);

			BX_UNUSED(_width, _height);

			if (EGLNativeWindowType(0) == _nwh)
			{
#	if BX_PLATFORM_ANDROID
				// Keep a drawable for queued work after the native window goes away.
				const EGLint attrs[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
				m_pbuffer = m_surface = eglCreatePbufferSurface(m_display, _config, attrs);
#	else
				m_surface = eglCreatePbufferSurface(m_display, _config, NULL);
#	endif // BX_PLATFORM_ANDROID
			}
			else
			{
#	if BX_PLATFORM_LINUX
				if (g_platformData.type == NativeWindowHandleType::Wayland)
				{
					// A wl_surface needs to be first wrapped in a wl_egl_window
					// before it can be used to create the EGLSurface.
					m_eglWindow = wl_egl_window_create( (wl_surface*)_nwh, _width, _height);
					_nwh = (EGLNativeWindowType) m_eglWindow;
				}
#	endif
				m_surface = eglCreateWindowSurface(m_display, _config, _nwh, NULL);
			}

			BGFX_FATAL(m_surface != EGL_NO_SURFACE, Fatal::UnableToInitialize, "Failed to create surface.");

			m_context = eglCreateContext(m_display, _config, _context, s_contextAttrs);
			BX_ASSERT(NULL != m_context, "Create swap chain failed: %x", eglGetError() );

			makeCurrent();
			GL_CHECK(glClearColor(0.0f, 0.0f, 0.0f, 0.0f) );
			GL_CHECK(glClear(GL_COLOR_BUFFER_BIT) );
			swapBuffers();

			GL_CHECK(glClear(GL_COLOR_BUFFER_BIT) );
			swapBuffers();

			EGL_CHECK(eglMakeCurrent(m_display, defaultDrawSurface, defaultReadSurface, _context) );
		}

		~SwapChainGL()
		{
			EGLSurface defaultDrawSurface = eglGetCurrentSurface(EGL_DRAW);
			EGLSurface defaultReadSurface = eglGetCurrentSurface(EGL_READ);
			EGLContext defaultContext = eglGetCurrentContext();

			EGL_CHECK(eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT) );
			EGL_CHECK(eglDestroyContext(m_display, m_context) );
			EGL_CHECK(eglDestroySurface(m_display, m_surface) );
#	if BX_PLATFORM_ANDROID
			if (EGL_NO_SURFACE != m_pbuffer && m_surface != m_pbuffer)
			{
				EGL_CHECK(eglDestroySurface(m_display, m_pbuffer) );
			}
#	elif BX_PLATFORM_LINUX
			if (m_eglWindow)
			{
				wl_egl_window_destroy(m_eglWindow);
			}
#	endif
			EGL_CHECK(eglMakeCurrent(m_display, defaultDrawSurface, defaultReadSurface, defaultContext) );
		}

		void makeCurrent()
		{
			EGL_CHECK(eglMakeCurrent(m_display, m_surface, m_surface, m_context) );
		}

		void swapBuffers()
		{
#	if BX_PLATFORM_ANDROID
			if (m_surface == m_pbuffer)
			{
				return;
			}
#	endif
			EGL_CHECK(eglSwapBuffers(m_display, m_surface) );
		}

#	if BX_PLATFORM_ANDROID
		bool attach(EGLConfig _config, EGLNativeWindowType _nwh)
		{
			EGLSurface surface = eglCreateWindowSurface(m_display, _config, _nwh, NULL);
			if (EGL_NO_SURFACE == surface)
			{
				return false;
			}

			m_surface = surface;
			m_nwh = _nwh;
			m_swapInterval = -1;
			return true;
		}

		bool detach()
		{
			if (!eglDestroySurface(m_display, m_surface) )
			{
				return false;
			}

			m_surface = m_pbuffer;
			m_nwh = NULL;
			return true;
		}
#	endif // BX_PLATFORM_ANDROID

		EGLNativeWindowType m_nwh;
		EGLContext m_context;
		EGLDisplay m_display;
		EGLSurface m_surface;
#	if BX_PLATFORM_ANDROID
		EGLSurface m_pbuffer = EGL_NO_SURFACE;
#	elif BX_PLATFORM_LINUX
		wl_egl_window *m_eglWindow;
#	endif
		int m_swapInterval;
	};

#	if BX_PLATFORM_RPI
	typedef uint32_t DISPMANX_ELEMENT_HANDLE_T;
	typedef struct {
		DISPMANX_ELEMENT_HANDLE_T element;
		int width;   /* This is necessary because dispmanx elements are not queriable. */
		int height;
		} EGL_DISPMANX_WINDOW_T;
	static EGL_DISPMANX_WINDOW_T s_dispmanWindow;
#	endif // BX_PLATFORM_RPI

	bool GlContext::create(const SwapChain& _swapChain, uint32_t _reset)
	{
		struct ErrorState
		{
			enum Enum
			{
				Default,
				LoadedEGL,
				InitializedDisplay,
				CreatedSurface,
				CreatedContext,
			};
		};

		ErrorState::Enum errorState = ErrorState::Default;

		m_nwh = _swapChain.nwh;

#	if BX_PLATFORM_RPI
		bcm_host_init();
#	endif // BX_PLATFORM_RPI

		m_eglDll = eglOpen();

		if (BX_ENABLED(BGFX_USE_GL_DYNAMIC_LIB)
		&&  NULL == m_eglDll)
		{
			goto error;
		}

		errorState = ErrorState::LoadedEGL;

		m_ownsContext = NULL == g_platformData.context;

		if (m_ownsContext)
		{
			void* ndtRaw = _swapChain.ndt;
#	if BX_PLATFORM_RPI
			ndtRaw = EGL_DEFAULT_DISPLAY;
#	endif // BX_PLATFORM_RPI

			EGLNativeDisplayType ndt = (EGLNativeDisplayType)ndtRaw;
			EGLNativeWindowType  nwh = (EGLNativeWindowType )m_nwh;

#	if BX_PLATFORM_WINDOWS
			if (NULL == ndtRaw
			&&  NULL != nwh)
			{
				m_hdc = GetDC( (HWND)nwh);
				ndt   = m_hdc;
			}
#	endif // BX_PLATFORM_WINDOWS

			m_display = eglGetDisplay(NULL == ndt ? EGL_DEFAULT_DISPLAY : ndt);

			if (EGL_NO_DISPLAY == m_display)
			{
				BX_TRACE("Init error: Failed to get display (error: 0x%x).", eglGetError() );
				goto error;
			}

			EGLint major = 0;
			EGLint minor = 0;
			EGLBoolean success = eglInitialize(m_display, &major, &minor);

			if (!success)
			{
				BX_TRACE("Init error: Failed to initialize display (error: 0x%x).", eglGetError() );
				goto error;
			}

			errorState = ErrorState::InitializedDisplay;

			if (major < 1
			||  minor < 3)
			{
				BX_TRACE("Init error: EGL %d.%d is not supported.", major, minor);
				goto error;
			}

			BX_TRACE("EGL info:");
			const char* clientApis = eglQueryString(m_display, EGL_CLIENT_APIS);
			BX_TRACE("   APIs: %s", clientApis); BX_UNUSED(clientApis);

			const char* vendor = eglQueryString(m_display, EGL_VENDOR);
			BX_TRACE(" Vendor: %s", vendor); BX_UNUSED(vendor);

			const char* version = eglQueryString(m_display, EGL_VERSION);
			BX_TRACE("Version: %s", version); BX_UNUSED(version);

			const char* extensions = eglQueryString(m_display, EGL_EXTENSIONS);
			BX_TRACE("Supported EGL extensions:");
			dumpExtensions(extensions);

			m_colorspaceSupport = !bx::findIdentifierMatch(extensions, "EGL_KHR_gl_colorspace").isEmpty();
			m_srgb = 0 != (_swapChain.flags & BGFX_SWAP_CHAIN_SRGB_BACKBUFFER);

			if constexpr (BX_ENABLED(BGFX_CONFIG_RENDERER_OPENGL) )
			{
				EGLBoolean ok = eglBindAPI(EGL_OPENGL_API);

				if (!ok)
				{
					BX_TRACE("Init error: Failed to bind OpenGL API (error: 0x%x).", eglGetError() );
					goto error;
				}
			}

			const bool isAngle = !bx::findIdentifierMatch(version, "ANGLE").isEmpty();

			const bool hasEglAndroidRecordable = true
				&& !isAngle // Extension reports it exist with ANGLE, but initialization with it fails.
				&& !bx::findIdentifierMatch(extensions, "EGL_ANDROID_recordable").isEmpty()
				;

			const uint32_t glVersion = !!BGFX_CONFIG_RENDERER_OPENGL
				? BGFX_CONFIG_RENDERER_OPENGL
				: BGFX_CONFIG_RENDERER_OPENGLES
				;

			const uint32_t msaa = (_swapChain.flags & BGFX_SWAP_CHAIN_MSAA_MASK)>>BGFX_SWAP_CHAIN_MSAA_SHIFT;
			uint32_t msaaSamples = 0 == msaa ? 0 : 1<<msaa;

			const bool headless = EGLNativeWindowType(0) == nwh;

			const bimg::ImageBlockInfo& colorBlockInfo = bimg::getBlockInfo(bimg::TextureFormat::Enum(_swapChain.formatColor) );
			const bimg::ImageBlockInfo noDepth = {};
			const bimg::ImageBlockInfo& depthStecilBlockInfo = TextureFormat::Count == _swapChain.formatDepthStencil
				? noDepth
				: bimg::getBlockInfo(bimg::TextureFormat::Enum(_swapChain.formatDepthStencil) )
				;

			EGLint numConfigs = 0;
			EGLConfig configs[256];
			eglGetConfigs(m_display, configs, BX_COUNTOF(configs), &numConfigs);

			BX_TRACE("");
			BX_TRACE("Number of EGL configs %d:", numConfigs);
			BX_TRACE("\t  +---------------------------------------------------------------  Configuration number.");
			BX_TRACE("\t  |                                          Renderable type bits:");
			BX_TRACE("\t  |   +-----------------------------------------------------------   - EGL_OPENGL_BIT");
			BX_TRACE("\t  |   |+----------------------------------------------------------   - EGL_OPENGL_ES2_BIT");
			BX_TRACE("\t  |   ||+---------------------------------------------------------   - EGL_OPENGL_ES3_BIT_KHR");
			BX_TRACE("\t  |   |||                                       Surface type bits:");
			BX_TRACE("\t  |   |||    +----------------------------------------------------   - EGL_SWAP_BEHAVIOR_PRESERVED_BIT");
			BX_TRACE("\t  |   |||    |+---------------------------------------------------   - EGL_MULTISAMPLE_RESOLVE_BOX_BIT");
			BX_TRACE("\t  |   |||    ||+--------------------------------------------------   - EGL_PBUFFER_BIT");
			BX_TRACE("\t  |   |||    |||+-------------------------------------------------   - EGL_PIXMAP_BIT");
			BX_TRACE("\t  |   |||    ||||+------------------------------------------------   - EGL_WINDOW_BIT");
			BX_TRACE("\t  |   |||    |||||                                                ");
			BX_TRACE("\t  |   |||    |||||    +-------------------------------------------  R size.");
			BX_TRACE("\t  |   |||    |||||    |   +---------------------------------------  G size.");
			BX_TRACE("\t  |   |||    |||||    |   |   +-----------------------------------  B size.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   +-------------------------------  A size.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   +---------------------------  Depth size.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   +-----------------------  Stencil size.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |                       ");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |   +-------------------  Min swap interval.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |   |   +---------------  Max swap interval.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |   |   |   +-----------  Samples");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |   |   |   |   +-------  Sample buffers.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |   |   |   |   |       ");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |   |   |   |   |    +--  Config ID.");
			BX_TRACE("\t  |   |||    |||||    |   |   |   |   |   |   |   |   |   |    |  ");

			EGLint maxSamples = 0;

			for (EGLint ii = 0; ii < numConfigs; ++ii)
			{
				char buffer[1024];
				bx::StaticMemoryBlockWriter smbw(buffer, sizeof(buffer)-1);

				int32_t total = 0;

				total += bx::write(&smbw, bx::ErrorAssert{}, "%3d: ", ii);

				EGLint renderableTypeBits;
				eglGetConfigAttrib(m_display, configs[ii], EGL_RENDERABLE_TYPE, &renderableTypeBits);

				total += bx::write(&smbw, bx::ErrorAssert{}, "[%c%c%c]"
					, renderableTypeBits & EGL_OPENGL_BIT         ? 'x' : ' '
					, renderableTypeBits & EGL_OPENGL_ES2_BIT     ? 'x' : ' '
					, renderableTypeBits & EGL_OPENGL_ES3_BIT_KHR ? 'x' : ' '
					);

				EGLint surfaceTypeBits;
				eglGetConfigAttrib(m_display, configs[ii], EGL_SURFACE_TYPE, &surfaceTypeBits);

				total += bx::write(&smbw, bx::ErrorAssert{}, ", [%c%c%c%c%c]"
					, surfaceTypeBits & EGL_MULTISAMPLE_RESOLVE_BOX_BIT ? 'x' : ' '
					, surfaceTypeBits & EGL_PBUFFER_BIT                 ? 'x' : ' '
					, surfaceTypeBits & EGL_PIXMAP_BIT                  ? 'x' : ' '
					, surfaceTypeBits & EGL_SWAP_BEHAVIOR_PRESERVED_BIT ? 'x' : ' '
					, surfaceTypeBits & EGL_WINDOW_BIT                  ? 'x' : ' '
					);

				EGLint samples;
				eglGetConfigAttrib(m_display, configs[ii], EGL_SAMPLES, &samples);
				maxSamples = bx::max(maxSamples, samples);

#define GET_CONFIG_ATTRIB(_attrib, _format) \
	{ \
		EGLint attribValue; \
		eglGetConfigAttrib(m_display, configs[ii], _attrib, &attribValue); \
		total += bx::write(&smbw, bx::ErrorAssert{}, _format, attribValue); \
	}

				GET_CONFIG_ATTRIB(EGL_RED_SIZE,          ", %2d");
				GET_CONFIG_ATTRIB(EGL_GREEN_SIZE,        ", %2d");
				GET_CONFIG_ATTRIB(EGL_BLUE_SIZE,         ", %2d");
				GET_CONFIG_ATTRIB(EGL_ALPHA_SIZE,        ", %2d");
				GET_CONFIG_ATTRIB(EGL_DEPTH_SIZE,        ", %2d");
				GET_CONFIG_ATTRIB(EGL_STENCIL_SIZE,      ", %2d");

				GET_CONFIG_ATTRIB(EGL_MIN_SWAP_INTERVAL, ", %2d");
				GET_CONFIG_ATTRIB(EGL_MAX_SWAP_INTERVAL, ", %2d");
				GET_CONFIG_ATTRIB(EGL_SAMPLES,           ", %2d");
				GET_CONFIG_ATTRIB(EGL_SAMPLE_BUFFERS,    ", %2d");

				GET_CONFIG_ATTRIB(EGL_CONFIG_ID,         ", %3d");

#undef GET_CONFIG_ATTRIB

				buffer[total] = '\0';

				BX_TRACE("\t%s", buffer);
			}

			for (uint32_t retry = 0; retry < 2; ++retry)
			{
				EGLint attrs[16*2 + 1];
				uint32_t numAttrs = 0;

				attrs[numAttrs++] = EGL_RENDERABLE_TYPE;
				attrs[numAttrs++] = !!BGFX_CONFIG_RENDERER_OPENGL
					? EGL_OPENGL_BIT
					: EGL_OPENGL_ES3_BIT_KHR
					;

				attrs[numAttrs++] = EGL_SURFACE_TYPE;
				attrs[numAttrs++] = headless ? EGL_PBUFFER_BIT : EGL_WINDOW_BIT;

				attrs[numAttrs++] = EGL_BLUE_SIZE;
				attrs[numAttrs++] = colorBlockInfo.bBits;

				attrs[numAttrs++] = EGL_GREEN_SIZE;
				attrs[numAttrs++] = colorBlockInfo.gBits;

				attrs[numAttrs++] = EGL_RED_SIZE;
				attrs[numAttrs++] = colorBlockInfo.rBits;

				attrs[numAttrs++] = EGL_ALPHA_SIZE;
				attrs[numAttrs++] = colorBlockInfo.aBits;

				attrs[numAttrs++] = EGL_DEPTH_SIZE;
				attrs[numAttrs++] = depthStecilBlockInfo.depthBits;

				attrs[numAttrs++] = EGL_STENCIL_SIZE;
				attrs[numAttrs++] = depthStecilBlockInfo.stencilBits;

				attrs[numAttrs++] = EGL_SAMPLES;
				attrs[numAttrs++] = (EGLint)bx::min(msaaSamples, maxSamples);

				if (hasEglAndroidRecordable)
				{
					attrs[numAttrs++] = EGL_RECORDABLE_ANDROID;
					attrs[numAttrs++] = 1;
				}

				attrs[numAttrs++] = EGL_NONE;

				BX_ASSERT(numAttrs < BX_COUNTOF(attrs), "Out-of-bounds (numAttrs %d, max %d)."
					, numAttrs
					, BX_COUNTOF(attrs)
					);

				success = eglChooseConfig(m_display, attrs, &m_config, 1, &numConfigs);

				if (!success
				||  0 == numConfigs)
				{
					msaaSamples = 0;
					continue;
				}

				break;
			}

			if (!success
			||  0 == numConfigs)
			{
				BX_TRACE("Init error: Failed to choose config (error: 0x%x).", eglGetError() );
				goto error;
			}

			m_msaaContext = 1 < msaaSamples;

#	if BX_PLATFORM_ANDROID
			if (!headless)
			{
				EGLint format;
				eglGetConfigAttrib(m_display, m_config, EGL_NATIVE_VISUAL_ID, &format);
				ANativeWindow_setBuffersGeometry(
					  (ANativeWindow*)m_nwh
					, _swapChain.width
					, _swapChain.height
					, format
					);
			}

#	elif BX_PLATFORM_RPI
			DISPMANX_DISPLAY_HANDLE_T dispmanDisplay = vc_dispmanx_display_open(0);
			DISPMANX_UPDATE_HANDLE_T  dispmanUpdate  = vc_dispmanx_update_start(0);

			VC_RECT_T dstRect = { 0, 0, int32_t(_swapChain.width),        int32_t(_swapChain.height)       };
			VC_RECT_T srcRect = { 0, 0, int32_t(_swapChain.width)  << 16, int32_t(_swapChain.height) << 16 };

			DISPMANX_ELEMENT_HANDLE_T dispmanElement = vc_dispmanx_element_add(dispmanUpdate
				, dispmanDisplay
				, 0
				, &dstRect
				, 0
				, &srcRect
				, DISPMANX_PROTECTION_NONE
				, NULL
				, NULL
				, DISPMANX_NO_ROTATE
				);

			s_dispmanWindow.element = dispmanElement;
			s_dispmanWindow.width   = _swapChain.width;
			s_dispmanWindow.height  = _swapChain.height;
			nwh = (EGLNativeWindowType) &s_dispmanWindow;

			vc_dispmanx_update_submit_sync(dispmanUpdate);
#	endif // BX_PLATFORM_ANDROID

#	if BX_PLATFORM_LINUX
			if (g_platformData.type == NativeWindowHandleType::Wayland)
			{
				m_waylandEglDll = waylandEglOpen();

				if (NULL == m_waylandEglDll)
				{
					goto error;
				}
			}
#	endif // BX_PLATFORM_LINUX

			if (headless)
			{
				EGLint pbAttribs[] =
				{
					EGL_WIDTH,  EGLint(1),
					EGL_HEIGHT, EGLint(1),

					EGL_NONE
				};

				m_surface = eglCreatePbufferSurface(m_display, m_config, pbAttribs);
			}
			else
			{
#	if BX_PLATFORM_LINUX
				if (g_platformData.type == NativeWindowHandleType::Wayland)
				{
					// A wl_surface needs to be first wrapped in a wl_egl_window
					// before it can be used to create the EGLSurface.
					m_eglWindow = wl_egl_window_create(
						  (wl_surface*)nwh
						, _swapChain.width
						, _swapChain.height
						);
					nwh = (EGLNativeWindowType) m_eglWindow;
				}
#	endif // BX_PLATFORM_LINUX

				m_surface = createWindowSurface(m_display, m_config, nwh, m_colorspaceSupport, m_srgb);
			}

			if (EGL_NO_SURFACE == m_surface)
			{
				BX_TRACE("Init error: Failed to create surface (error: 0x%x).", eglGetError() );
				goto error;
			}

			errorState = ErrorState::CreatedSurface;
			m_readSurface = m_surface;

			const bool hasEglKhrCreateContext = !bx::findIdentifierMatch(extensions, "EGL_KHR_create_context").isEmpty();
			const bool hasEglKhrNoError       = !bx::findIdentifierMatch(extensions, "EGL_KHR_create_context_no_error").isEmpty();

			for (uint32_t ii = 0; ii < 2; ++ii)
			{
				bx::StaticMemoryBlockWriter writer(s_contextAttrs, sizeof(s_contextAttrs) );

				EGLint flags = 0;

#	if BX_PLATFORM_RPI
				BX_UNUSED(hasEglKhrCreateContext, hasEglKhrNoError);
#	else
				if (hasEglKhrCreateContext)
				{
					if constexpr (BX_ENABLED(BGFX_CONFIG_RENDERER_OPENGL) )
					{
						bx::write(&writer, EGLint(EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR), bx::ErrorAssert{});
						bx::write(&writer, EGLint(EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR), bx::ErrorAssert{});
					}

					bx::write(&writer, EGLint(EGL_CONTEXT_MAJOR_VERSION_KHR), bx::ErrorAssert{});
					bx::write(&writer, EGLint(glVersion / 10), bx::ErrorAssert{});

					bx::write(&writer, EGLint(EGL_CONTEXT_MINOR_VERSION_KHR), bx::ErrorAssert{});
					bx::write(&writer, EGLint(glVersion % 10), bx::ErrorAssert{});

					flags |= BGFX_CONFIG_DEBUG && hasEglKhrNoError ? 0
						| EGL_CONTEXT_FLAG_NO_ERROR_BIT_KHR
						: 0
						;

					if (0 == ii)
					{
						flags |= BGFX_CONFIG_DEBUG ? 0
							| EGL_CONTEXT_OPENGL_DEBUG_BIT_KHR
//							| EGL_OPENGL_ES3_BIT_KHR
							: 0
							;

						bx::write(&writer, EGLint(EGL_CONTEXT_FLAGS_KHR), bx::ErrorAssert{} );
						bx::write(&writer, flags, bx::ErrorAssert{});
					}
				}
				else
#	endif // BX_PLATFORM_RPI
				{
					bx::write(&writer, EGLint(EGL_CONTEXT_CLIENT_VERSION), bx::ErrorAssert{} );
					bx::write(&writer, EGLint(glVersion / 10), bx::ErrorAssert{} );
				}

				bx::write(&writer, EGLint(EGL_NONE), bx::ErrorAssert{} );

				m_context = eglCreateContext(m_display, m_config, EGL_NO_CONTEXT, s_contextAttrs);
				if (NULL != m_context)
				{
					break;
				}

				BX_TRACE("Failed to create EGL context with EGL_CONTEXT_FLAGS_KHR (%08x). Retrying without it!", flags);
			}

			if (EGL_NO_CONTEXT == m_context)
			{
				BX_TRACE("Init error: Failed to create context (error: 0x%x).", eglGetError() );
				goto error;
			}

			errorState = ErrorState::CreatedContext;

			success = eglMakeCurrent(m_display, m_surface, m_surface, m_context);

			if (!success)
			{
				BX_TRACE("Init error: Failed to set context (error: 0x%x).", eglGetError() );
				goto error;
			}

			m_current = NULL;

			m_swapInterval = !!(_reset & BGFX_RESET_VSYNC) ? 1 : 0;
			eglSwapInterval(m_display, m_swapInterval);
		}
		else
		{
			m_context = (EGLContext)g_platformData.context;

			if (m_context != eglGetCurrentContext() )
			{
				BX_TRACE("Init error: Caller-provided EGL context must be current.");
				goto error;
			}

			m_display = eglGetCurrentDisplay();

			if (EGL_NO_DISPLAY == m_display)
			{
				BX_TRACE("Init error: Caller-provided EGL context has no current display.");
				goto error;
			}

			m_surface = eglGetCurrentSurface(EGL_DRAW);
			m_readSurface = eglGetCurrentSurface(EGL_READ);

			if constexpr (BX_ENABLED(BGFX_CONFIG_RENDERER_OPENGL) )
			{
				EGLBoolean ok = eglBindAPI(EGL_OPENGL_API);

				if (!ok)
				{
					BX_TRACE("Init error: Failed to bind OpenGL API (error: 0x%x).", eglGetError() );
					goto error;
				}
			}

			EGLint configId = 0;
			EGLBoolean success = eglQueryContext(m_display, m_context, EGL_CONFIG_ID, &configId);

			if (EGL_TRUE == success
			&&  0 != configId)
			{
				const EGLint attrs[] =
				{
					EGL_CONFIG_ID, configId,
					EGL_NONE,
				};

				EGLint numConfigs = 0;
				success = eglChooseConfig(m_display, attrs, &m_config, 1, &numConfigs);

				if (EGL_TRUE != success
				||  1 != numConfigs)
				{
					BX_TRACE("Failed to find caller-provided EGL context config %d (error: 0x%x)."
						, configId
						, eglGetError()
						);
					m_config = NULL;
				}
			}
			else
			{
				BX_TRACE("Caller-provided EGL context has no config; secondary swap chains are unavailable.");
			}

			s_contextAttrs[0] = EGL_NONE;

			if (NULL != m_config)
			{
				EGLint clientType = 0;
				success = eglQueryContext(m_display, m_context, EGL_CONTEXT_CLIENT_TYPE, &clientType);
				const EGLint expectedClientType = BX_ENABLED(BGFX_CONFIG_RENDERER_OPENGL)
					? EGL_OPENGL_API
					: EGL_OPENGL_ES_API
					;

				if (EGL_TRUE == success
				&&  expectedClientType == clientType)
				{
					const char* extensions = eglQueryString(m_display, EGL_EXTENSIONS);
					const bool hasEglKhrCreateContext = !bx::findIdentifierMatch(extensions, "EGL_KHR_create_context").isEmpty();
					const uint32_t glVersion = BX_ENABLED(BGFX_CONFIG_RENDERER_OPENGL)
						? BGFX_CONFIG_RENDERER_OPENGL
						: BGFX_CONFIG_RENDERER_OPENGLES
						;

					bx::StaticMemoryBlockWriter writer(s_contextAttrs, sizeof(s_contextAttrs) );

					if (hasEglKhrCreateContext)
					{
						if constexpr (BX_ENABLED(BGFX_CONFIG_RENDERER_OPENGL) )
						{
							bx::write(&writer, EGLint(EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR), bx::ErrorAssert{});
							bx::write(&writer, EGLint(EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR), bx::ErrorAssert{});
						}

						bx::write(&writer, EGLint(EGL_CONTEXT_MAJOR_VERSION_KHR), bx::ErrorAssert{});
						bx::write(&writer, EGLint(glVersion / 10), bx::ErrorAssert{});

						bx::write(&writer, EGLint(EGL_CONTEXT_MINOR_VERSION_KHR), bx::ErrorAssert{});
						bx::write(&writer, EGLint(glVersion % 10), bx::ErrorAssert{});
					}
					else
					{
						bx::write(&writer, EGLint(EGL_CONTEXT_CLIENT_VERSION), bx::ErrorAssert{});
						bx::write(&writer, EGLint(glVersion / 10), bx::ErrorAssert{});
					}

					bx::write(&writer, EGLint(EGL_NONE), bx::ErrorAssert{});
				}
				else
				{
					BX_TRACE("Caller-provided EGL context API does not match renderer; secondary swap chains are unavailable (expected: 0x%x, actual: 0x%x)."
						, expectedClientType
						, clientType
						);
					m_config = NULL;
				}
			}

			m_current = NULL;
			m_swapInterval = !!(_reset & BGFX_RESET_VSYNC) ? 1 : 0;
		}

		if (!import() )
		{
			goto error;
		}

		g_internalData.context = m_context;

		return true;

	error:
		switch (errorState)
		{
		case ErrorState::CreatedContext:
			eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
			eglDestroyContext(m_display, m_context);
			[[fallthrough]];

		case ErrorState::CreatedSurface:
			eglDestroySurface(m_display, m_surface);
			[[fallthrough]];

		case ErrorState::InitializedDisplay:
#	if BX_PLATFORM_LINUX
			if (NULL != m_eglWindow)
			{
				wl_egl_window_destroy(m_eglWindow);
				m_eglWindow = NULL;
			}

			if (NULL != m_waylandEglDll)
			{
				waylandEglClose(m_waylandEglDll);
				m_waylandEglDll = NULL;
			}
#	endif // BX_PLATFORM_LINUX

			eglTerminate(m_display);
			eglReleaseThread();
			[[fallthrough]];

		case ErrorState::LoadedEGL:
			eglClose(m_eglDll);
			m_eglDll = NULL;
			[[fallthrough]];

		case ErrorState::Default:
		default:
#	if BX_PLATFORM_WINDOWS
			if (NULL != m_hdc)
			{
				ReleaseDC( (HWND)m_nwh, m_hdc);
				m_hdc = NULL;
			}
#	endif // BX_PLATFORM_WINDOWS

#	if BX_PLATFORM_RPI
			bcm_host_deinit();
#	endif // BX_PLATFORM_RPI

			m_config      = NULL;
			m_context     = NULL;
			m_display     = NULL;
			m_surface     = NULL;
			m_readSurface = NULL;
			break;
		}

		return false;
	}

	void GlContext::destroy()
	{
		BX_TRACE("GLContext::destroy()");
		if (NULL != m_display)
		{
			if (m_ownsContext)
			{
				EGL_CHECK(eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT) );
				EGL_CHECK(eglDestroyContext(m_display, m_context) );
				EGL_CHECK(eglDestroySurface(m_display, m_surface) );

#	if BX_PLATFORM_LINUX
				if (m_eglWindow)
				{
					wl_egl_window_destroy(m_eglWindow);
					waylandEglClose(m_waylandEglDll);
					m_waylandEglDll = NULL;
				}
#	endif

				EGL_CHECK(eglTerminate(m_display) );
				EGL_CHECK(eglReleaseThread() );
			}
			else if (m_context != eglGetCurrentContext() )
			{
				EGL_CHECK(eglMakeCurrent(m_display, m_surface, m_readSurface, m_context) );
			}

			m_config      = NULL;
			m_context     = NULL;
			m_display     = NULL;
			m_surface     = NULL;
			m_readSurface = NULL;
			m_current     = NULL;
		}

		eglClose(m_eglDll);
		m_eglDll = NULL;

#	if BX_PLATFORM_WINDOWS
		if (NULL != m_hdc)
		{
			ReleaseDC( (HWND)m_nwh, m_hdc);
			m_hdc = NULL;
		}
#	endif // BX_PLATFORM_WINDOWS

#	if BX_PLATFORM_RPI
		bcm_host_deinit();
#	endif // BX_PLATFORM_RPI
	}

	void GlContext::resize(const SwapChain& _swapChain, uint32_t _reset)
	{
		if (!m_ownsContext
		&&  m_context == eglGetCurrentContext() )
		{
			m_surface = eglGetCurrentSurface(EGL_DRAW);
			m_readSurface = eglGetCurrentSurface(EGL_READ);
		}

		const bool srgb = 0 != (_swapChain.flags & BGFX_SWAP_CHAIN_SRGB_BACKBUFFER);

		const bool hasWindow = true
			&& m_ownsContext
			&& NULL != m_display
			&& NULL != m_nwh
			&& NULL != _swapChain.nwh
			;

		bool recreateSurface = hasWindow
			&& (m_nwh != _swapChain.nwh || m_srgb != srgb)
			;

#	if BX_PLATFORM_ANDROID
		recreateSurface |= hasWindow;
#	endif // BX_PLATFORM_ANDROID

		if (recreateSurface)
		{
			BX_TRACE("EGL window changed: %p -> %p", m_nwh, _swapChain.nwh);
			m_nwh = _swapChain.nwh;
			m_srgb = srgb;

			eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
			eglDestroySurface(m_display, m_surface);

			EGLNativeWindowType nwh = (EGLNativeWindowType)m_nwh;

#	if BX_PLATFORM_LINUX
			if (NULL != m_eglWindow)
			{
				wl_egl_window_destroy(m_eglWindow);
				m_eglWindow = NULL;
			}

			if (g_platformData.type == NativeWindowHandleType::Wayland)
			{
				m_eglWindow = wl_egl_window_create(
					  (wl_surface*)nwh
					, _swapChain.width
					, _swapChain.height
					);
				nwh = (EGLNativeWindowType)m_eglWindow;
			}
#	endif // BX_PLATFORM_LINUX

			m_surface = createWindowSurface(m_display, m_config, nwh, m_colorspaceSupport, m_srgb);
			BGFX_FATAL(m_surface != EGL_NO_SURFACE, Fatal::UnableToInitialize, "Failed to create surface.");
			m_readSurface = m_surface;

			EGLBoolean success = eglMakeCurrent(m_display, m_surface, m_surface, m_context);
			BGFX_FATAL(success, Fatal::UnableToInitialize, "Failed to set context.");
		}

#	if BX_PLATFORM_ANDROID
		if (hasWindow)
		{
			EGLint format;
			eglGetConfigAttrib(m_display, m_config, EGL_NATIVE_VISUAL_ID, &format);
			ANativeWindow_setBuffersGeometry(
				  (ANativeWindow*)m_nwh
				, _swapChain.width
				, _swapChain.height
				, format
				);
		}
#	elif BX_PLATFORM_EMSCRIPTEN
		EMSCRIPTEN_CHECK(emscripten_set_canvas_element_size(
			  HTML5_TARGET_CANVAS_SELECTOR
			, _swapChain.width
			, _swapChain.height
			)
			);
#	elif BX_PLATFORM_LINUX
		if (NULL != m_eglWindow)
		{
			wl_egl_window_resize(
				  m_eglWindow
				, _swapChain.width
				, _swapChain.height
				, 0
				, 0
				);
		}
#	endif // BX_PLATFORM_*

		const bool vsync = !!(_reset & BGFX_RESET_VSYNC);
		m_swapInterval = vsync ? 1 : 0;

		if (NULL != m_display
		&&  EGL_NO_SURFACE != m_surface)
		{
			makeCurrent(NULL);
			eglSwapInterval(m_display, m_swapInterval);
		}
	}

	uint64_t GlContext::getCaps() const
	{
		const bool platformSwapChain = BX_ENABLED(0
			| BX_PLATFORM_LINUX
			| BX_PLATFORM_WINDOWS
			| BX_PLATFORM_ANDROID
			)
			;

		if (!platformSwapChain)
		{
			return 0;
		}

		if (!m_ownsContext)
		{
			EGLint surfaceType = 0;
			if (NULL == m_config
			||  EGL_TRUE != eglGetConfigAttrib(m_display, m_config, EGL_SURFACE_TYPE, &surfaceType)
			||  0 == (surfaceType & EGL_WINDOW_BIT) )
			{
				return 0;
			}
		}

		return BGFX_CAPS_SWAP_CHAIN;
	}

	SwapChainGL* GlContext::createSwapChain(void* _nwh, int32_t _width, int32_t _height)
	{
		return BX_NEW_PTR(g_allocatorBlk, SwapChainGL)(m_display, m_config, m_context, (EGLNativeWindowType)_nwh, _width, _height);
	}

#	if BX_PLATFORM_ANDROID
	GlContext::WindowChange GlContext::setWindow(SwapChainGL* _swapChain, void* _nwh)
	{
		SwapChainGL& sc = *_swapChain;
		if (EGL_NO_SURFACE == sc.m_pbuffer)
		{
			return WindowChange::Failed;
		}

		if (sc.m_nwh == _nwh)
		{
			return WindowChange::Unchanged;
		}

		// Release the old window explicitly before binding another one.
		if (NULL != sc.m_nwh && NULL != _nwh)
		{
			return WindowChange::Failed;
		}

		if (m_current == _swapChain)
		{
			makeCurrent(NULL);
		}

		// EGL defers destruction of a current surface.
		if (sc.m_surface == eglGetCurrentSurface(EGL_DRAW)
		||  sc.m_surface == eglGetCurrentSurface(EGL_READ) )
		{
			m_current = _swapChain;
			return WindowChange::Failed;
		}

		const bool ok = NULL == _nwh
			? sc.detach()
			: sc.attach(m_config, (EGLNativeWindowType)_nwh)
			;
		return ok ? WindowChange::Changed : WindowChange::Failed;
	}
#	endif // BX_PLATFORM_ANDROID

	void GlContext::destroySwapChain(SwapChainGL* _swapChain)
	{
		bx::deletePtr(_swapChain);
	}

	void GlContext::swap(SwapChainGL* _swapChain, bool _vsync)
	{
		makeCurrent(_swapChain);

		if (NULL == _swapChain)
		{
			if (NULL != m_display
			&&  EGL_NO_SURFACE != m_surface)
			{
				EGL_CHECK(eglSwapBuffers(m_display, m_surface) );
			}
		}
		else
		{
			const int swapInterval = _vsync ? m_swapInterval : 0;

			if (swapInterval != _swapChain->m_swapInterval)
			{
				_swapChain->m_swapInterval = swapInterval;
				eglSwapInterval(m_display, swapInterval);
			}

			_swapChain->swapBuffers();
		}
	}

	void GlContext::makeCurrent(SwapChainGL* _swapChain)
	{
		if (m_current != _swapChain)
		{
			GLsync sync = NULL;

			if (NULL != m_display
			&&  NULL != glFenceSync)
			{
				sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
			}

			m_current = _swapChain;

			if (NULL == _swapChain)
			{
				if (NULL != m_display)
				{
					EGL_CHECK(eglMakeCurrent(m_display, m_surface, m_readSurface, m_context) );
				}
			}
			else
			{
				_swapChain->makeCurrent();
			}

			if (NULL != sync)
			{
				GL_CHECK(glWaitSync(sync, 0, GL_TIMEOUT_IGNORED) );
				GL_CHECK(glDeleteSync(sync) );
			}
		}
	}

	bool GlContext::import()
	{
		BX_TRACE("Import:");

		bool imported = true;

#	if BX_PLATFORM_WINDOWS || BX_PLATFORM_LINUX
#		if BX_PLATFORM_WINDOWS
#			if BGFX_CONFIG_RENDERER_OPENGL
#				define LIBRARY_NAME "libGL.dll"
#			else
#				define LIBRARY_NAME "libGLESv2.dll"
#			endif // BGFX_CONFIG_RENDERER_OPENGL
#		elif BX_PLATFORM_LINUX
#			if BGFX_CONFIG_RENDERER_OPENGL
#				define LIBRARY_NAME "libGL.so.1"
#			else
#				define LIBRARY_NAME "libGLESv2.so.2"
#			endif // BGFX_CONFIG_RENDERER_OPENGL
#		endif

		void* lib = bx::dlopen(LIBRARY_NAME);

#		define GL_EXTENSION(_optional, _proto, _func, _import)                           \
			{                                                                            \
				if (NULL == _func)                                                       \
				{                                                                        \
					_func = bx::dlsym<_proto>(lib, #_import);                            \
					BX_TRACE("\t%p " #_func " (" #_import ")", _func);                   \
					if (!BX_IGNORE_C4127(_optional)                                      \
					&&  NULL == _func)                                                   \
					{                                                                    \
						BX_TRACE("Init error: Failed to import %s.", #_import);          \
						imported = false;                                                \
					}                                                                    \
				}                                                                        \
			}
#	else
#		define GL_EXTENSION(_optional, _proto, _func, _import)                           \
			{                                                                            \
				if (NULL == _func)                                                       \
				{                                                                        \
					_func = reinterpret_cast<_proto>(eglGetProcAddress(#_import) );      \
					BX_TRACE("\t%p " #_func " (" #_import ")", _func);                   \
					if (!BX_IGNORE_C4127(_optional)                                      \
					&&  NULL == _func)                                                   \
					{                                                                    \
						BX_TRACE("Init error: Failed to import %s.", #_import);          \
						imported = false;                                                \
					}                                                                    \
				}                                                                        \
			}

#	endif // BX_PLATFORM_

#	include "glimports.h"

#	undef GL_EXTENSION

		return imported;
	}

} /* namespace gl */ } // namespace bgfx

#	endif // BGFX_USE_EGL
#endif // (BGFX_CONFIG_RENDERER_OPENGLES || BGFX_CONFIG_RENDERER_OPENGL)
