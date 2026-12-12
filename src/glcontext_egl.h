/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_GLCONTEXT_EGL_H_HEADER_GUARD
#define BGFX_GLCONTEXT_EGL_H_HEADER_GUARD

#if BGFX_USE_EGL

#if BGFX_USE_GL_DYNAMIC_LIB
#	define EGL_EGL_PROTOTYPES 0
#endif // BGFX_USE_GL_DYNAMIC_LIB

#include <EGL/egl.h>
#include <EGL/eglext.h>

struct wl_egl_window;

// EGL pulls X11 crap...
#if defined(None)
#	undef None
#endif // defined(None)

#if defined(Success)
#	undef Success
#endif // defined(Success)

#if defined(Status)
#	undef Status
#endif // defined(Status)

namespace bgfx { namespace gl
{
	struct SwapChainGL;

	struct GlContext
	{
		GlContext()
			: m_eglDll(NULL)
			, m_nwh(NULL)
			, m_current(NULL)
			, m_config(NULL)
			, m_context(NULL)
			, m_display(NULL)
			, m_surface(NULL)
			, m_readSurface(NULL)
#if BX_PLATFORM_WINDOWS
			, m_hdc(NULL)
#elif BX_PLATFORM_LINUX
			, m_waylandEglDll(NULL)
			, m_eglWindow(NULL)
#endif // BX_PLATFORM_*
			, m_ownsContext(false)
			, m_msaaContext(false)
			, m_colorspaceSupport(false)
			, m_srgb(false)
			, m_swapInterval(0)
		{
		}

		bool create(const SwapChain& _swapChain, uint32_t _reset);
		void destroy();
		void resize(const SwapChain& _swapChain, uint32_t _reset);

		uint64_t getCaps() const;
		SwapChainGL* createSwapChain(void* _nwh, int32_t _width, int32_t _height);
#	if BX_PLATFORM_ANDROID
		enum class WindowChange { Failed, Unchanged, Changed };
		WindowChange setWindow(SwapChainGL* _swapChain, void* _nwh);
#	endif
		void destroySwapChain(SwapChainGL*  _swapChain);
		void swap(SwapChainGL* _swapChain = NULL, bool _vsync = true);
		void makeCurrent(SwapChainGL* _swapChain = NULL);

		bool import();

		bool isValid() const
		{
			return NULL != m_context;
		}

		void* m_eglDll;
		void* m_nwh;
		SwapChainGL* m_current;
		EGLConfig  m_config;
		EGLContext m_context;
		EGLDisplay m_display;
		EGLSurface m_surface;
		EGLSurface m_readSurface;

#if BX_PLATFORM_WINDOWS
		HDC m_hdc;
#elif BX_PLATFORM_LINUX
		void*  m_waylandEglDll;
		struct wl_egl_window *m_eglWindow;
#endif // BX_PLATFORM_*

		bool m_ownsContext;
		bool m_msaaContext;
		bool m_colorspaceSupport;
		bool m_srgb;
		int  m_swapInterval;
	};
} /* namespace gl */ } // namespace bgfx

#endif // BGFX_USE_EGL

#endif // BGFX_GLCONTEXT_EGL_H_HEADER_GUARD
