/*
 * Copyright 2011-2025 Attila Kocsis. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_RENDERER_METAL_H_HEADER_GUARD
#define BGFX_RENDERER_METAL_H_HEADER_GUARD

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_METAL

#include <metal-cpp/metal.hpp>
#include <CoreFoundation/CoreFoundation.h>

#include "renderer.h"

#define BGFX_MTL_PROFILER_BEGIN(_view, _abgr) \
	BX_MACRO_BLOCK_BEGIN                      \
		BGFX_PROFILER_BEGIN(viewName, _abgr); \
	BX_MACRO_BLOCK_END

#define BGFX_MTL_PROFILER_BEGIN_LITERAL(_name, _abgr) \
	BX_MACRO_BLOCK_BEGIN                              \
		BGFX_PROFILER_BEGIN_LITERAL("" _name, _abgr); \
	BX_MACRO_BLOCK_END

#define BGFX_MTL_PROFILER_END() \
	BX_MACRO_BLOCK_BEGIN        \
		BGFX_PROFILER_END();    \
	BX_MACRO_BLOCK_END

#define _MTL_RELEASE(_obj, _expected, _check)                                               \
	BX_MACRO_BLOCK_BEGIN                                                                    \
		if (NULL != _obj)                                                                   \
		{                                                                                   \
			const NS::UInteger count = ((NS::Object*)(const void*)_obj)->retainCount() - 1; \
			_check(isGraphicsDebuggerPresent()                                              \
				|| _expected == count                                                       \
				, "%p RefCount is %d (expected %d). Label: \"%s\"."                         \
				, _obj                                                                      \
				, count                                                                     \
				, _expected                                                                 \
				, bgfx::mtl::getObjectLabel((const void*)_obj)                              \
				);                                                                          \
			BX_UNUSED(count);                                                               \
			((NS::Object*)(const void*)_obj)->release();                                    \
			_obj = NULL;                                                                    \
		}                                                                                   \
	BX_MACRO_BLOCK_END

#define _MTL_CHECK_REFCOUNT(_obj, _expected)                                        \
	BX_MACRO_BLOCK_BEGIN                                                            \
		const NS::UInteger count = ((NS::Object*)(const void*)_obj)->retainCount(); \
		BX_ASSERT(isGraphicsDebuggerPresent()                                       \
			|| _expected == count                                                   \
			, "%p RefCount is %d (expected %d). Label: \"%s\"."                     \
			, _obj                                                                  \
			, count                                                                 \
			, _expected                                                             \
			, bgfx::mtl::getObjectLabel((const void*)_obj)                          \
			);                                                                      \
	BX_MACRO_BLOCK_END

#if BGFX_CONFIG_DEBUG
#	define MTL_CHECK_REFCOUNT(_ptr, _expected) _MTL_CHECK_REFCOUNT(_ptr, _expected)
#else
#	define MTL_CHECK_REFCOUNT(_ptr, _expected)
#endif // BGFX_CONFIG_DEBUG

#define MTL_RELEASE(_obj, _expected)   _MTL_RELEASE(_obj, _expected, BX_WARN)
#define MTL_RELEASE_W(_obj, _expected) _MTL_RELEASE(_obj, _expected, BX_WARN)
#define MTL_RELEASE_I(_obj)            _MTL_RELEASE(_obj, 0, BX_NOOP)

#define MTL_RELEASE_DEFERRED(_obj)                                \
	BX_MACRO_BLOCK_BEGIN                                          \
		if (NULL != _obj)                                         \
		{                                                         \
			bgfx::mtl::deferredRelease( (NS::Object*)(void*)_obj); \
			_obj = NULL;                                          \
		}                                                         \
	BX_MACRO_BLOCK_END

#define MTL_RELEASE_DEFERRED_MEMORY(_obj, _type)     \
	BX_MACRO_BLOCK_BEGIN                             \
		if (NULL != _obj)                            \
		{                                            \
			bgfx::mtl::deferredRelease(_obj, _type); \
			_obj = NULL;                             \
		}                                            \
	BX_MACRO_BLOCK_END

namespace bgfx { namespace mtl
{
	// Helper to access NS::Object's protected sendMessage for label retrieval
	struct MtlObjAccess : public NS::Object
	{
		static bool hasLabel(const void* _obj)
		{
			return respondsToSelector(_obj, sel_registerName("label"));
		}

		static const char* label(const void* _obj)
		{
			NS::String* str = sendMessage<NS::String*>(_obj, sel_registerName("label"));
			return str ? str->utf8String() : "?!";
		}

		template<typename _Ret, typename... _Args>
		static _Ret send(const void* _obj, SEL _sel, _Args... _args)
		{
			return sendMessage<_Ret>(_obj, _sel, _args...);
		}
	};

	inline const char* getObjectLabel(const void* _obj)
	{
		return MtlObjAccess::hasLabel(_obj) ? MtlObjAccess::label(_obj) : "?!";
	}

	inline NS::String* nsstr(const char* _str)
	{
		return NS::String::string(_str, NS::UTF8StringEncoding);
	}

	inline MTL::Library* newLibraryWithSource(MTL::Device* _device, NS::String* _source)
	{
		NS::Error*  error  = NULL;
		MTL::CompileOptions* options = MTL::CompileOptions::alloc()->init();

		if (__builtin_available(macOS 11.0, iOS 14.0, tvOS 14.0, macCatalyst 14.0, *) )
		{
			options->setPreserveInvariance(true);
		}

		MTL::Library*  lib = _device->newLibrary(_source, options, &error);
		options->release();

		BX_WARN(NULL == error
			, "Shader compilation failed: %s"
			, error->localizedDescription()->utf8String()
			);

		return lib;
	}

	inline MTL::Library* newLibraryWithSource(MTL::Device* _device, const char* _source)
	{
		return newLibraryWithSource(_device, NS::String::string(_source, NS::ASCIIStringEncoding) );
	}

	inline MTL::Library* newLibraryWithData(MTL::Device* _device, const void* _data, uint32_t _size)
	{
		dispatch_data_t data = dispatch_data_create(_data, _size, NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT);
		NS::Error*  error = NULL;
		MTL::Library* lib = _device->newLibrary(data, &error);
		dispatch_release(data);

		BX_WARN(NULL == error
			, "Shader library load failed: %s"
			, error->localizedDescription()->utf8String()
			);

		return lib;
	}

	inline char s_lastPipelineError[1024] = "";

	inline MTL::RenderPipelineState* newRenderPipelineStateWithDescriptor(MTL::Device* _device, MTL::RenderPipelineDescriptor* _descriptor)
	{
		NS::Error* error = NULL;
		MTL::RenderPipelineState* state = _device->newRenderPipelineState(_descriptor, &error);
		BX_WARN(NULL == error
			, "newRenderPipelineStateWithDescriptor failed: %s"
			, error->localizedDescription()->utf8String()
			);
		return state;
	}

	inline MTL::RenderPipelineState* newRenderPipelineStateWithDescriptor(
		  MTL::Device* _device
		, MTL::RenderPipelineDescriptor* _descriptor
		, MTL::PipelineOption _options
		, MTL::RenderPipelineReflection** _reflection
		)
	{
		NS::Error* error = NULL;
		MTL::RenderPipelineState* state = _device->newRenderPipelineState(_descriptor, _options, _reflection, &error);
		if (NULL != error)
		{
			bx::strCopy(s_lastPipelineError, sizeof(s_lastPipelineError), error->localizedDescription()->utf8String() );
		}

		BX_WARN(NULL == error
			, "newRenderPipelineStateWithDescriptor failed: %s"
			, error->localizedDescription()->utf8String()
			);
		return state;
	}

	inline MTL::ComputePipelineState* newComputePipelineStateWithFunction(
		  MTL::Device* _device
		, MTL::Function* _function
		, MTL::PipelineOption _options
		, MTL::ComputePipelineReflection** _reflection
		)
	{
		NS::Error* error = NULL;
		MTL::ComputePipelineState* state = _device->newComputePipelineState(_function, _options, _reflection, &error);
		BX_WARN(NULL == error
			, "newComputePipelineStateWithFunction failed: %s"
			, error->localizedDescription()->utf8String()
			);
		return state;
	}

	inline MTL::RenderPipelineDescriptor* newRenderPipelineDescriptor()
	{
		return MTL::RenderPipelineDescriptor::alloc()->init();
	}

	inline void reset(MTL::RenderPipelineDescriptor* _desc)
	{
		_desc->reset();
	}

	inline MTL::DepthStencilDescriptor* newDepthStencilDescriptor()
	{
		return MTL::DepthStencilDescriptor::alloc()->init();
	}

	inline MTL::StencilDescriptor* newStencilDescriptor()
	{
		return MTL::StencilDescriptor::alloc()->init();
	}

	inline MTL::RenderPassDescriptor* newRenderPassDescriptor()
	{
		return MTL::RenderPassDescriptor::alloc()->init();
	}

	inline MTL::ComputePassDescriptor* newComputePassDescriptor()
	{
		return MTL::ComputePassDescriptor::alloc()->init();
	}

	inline MTL::BlitPassDescriptor* newBlitPassDescriptor()
	{
		return MTL::BlitPassDescriptor::alloc()->init();
	}

	inline MTL::VertexDescriptor* newVertexDescriptor()
	{
		return MTL::VertexDescriptor::alloc()->init();
	}

	inline void reset(MTL::VertexDescriptor* _desc)
	{
		_desc->reset();
	}

	inline MTL::SamplerDescriptor* newSamplerDescriptor()
	{
		return MTL::SamplerDescriptor::alloc()->init();
	}

	inline MTL::TextureDescriptor* newTextureDescriptor()
	{
		return MTL::TextureDescriptor::alloc()->init();
	}

	inline MTL::CaptureManager* getSharedCaptureManager()
	{
		return MTL::CaptureManager::sharedCaptureManager();
	}

	inline MTL::CaptureDescriptor* newCaptureDescriptor()
	{
		return MTL::CaptureDescriptor::alloc()->init();
	}

	inline MTL::RasterizationRateLayerDescriptor* newRasterizationRateLayerDescriptor(float _rate)
	{
		const float rate[1] = { _rate };
		return MTL::RasterizationRateLayerDescriptor::alloc()->init(MTL::Size::Make(1, 1, 0), rate, rate);
	}

	inline MTL::RasterizationRateMapDescriptor* newRasterizationRateMapDescriptor()
	{
		return MTL::RasterizationRateMapDescriptor::alloc()->init();
	}

	void deferredRelease(NS::Object* _obj);
	void deferredRelease(MTL::Resource* _resource, MemoryType::Enum _type);
	void memoryTrack(MTL::Resource* _resource, MemoryType::Enum _type);

	//helper functions
	template<typename T>
	inline void release(T* _obj)
	{
		((NS::Object*)(void*)_obj)->release();
	}

	template<typename T>
	inline void retain(T* _obj)
	{
		((NS::Object*)(void*)_obj)->retain();
	}

	inline const char* utf8String(NS::String* _str)
	{
		return _str->utf8String();
	}

	// end of c++ wrapper

	struct BufferMtl
	{
		BufferMtl()
			: m_flags(BGFX_BUFFER_NONE)
			, m_ptr(NULL)
			, m_dynamic(NULL)
		{
		}

		void create(uint32_t _size, void* _data, uint16_t _flags, uint16_t _stride = 0, bool _vertex = false);
		void update(uint32_t _offset, uint32_t _size, void* _data, bool _discard = false);

		void destroy()
		{
			MTL_RELEASE_DEFERRED_MEMORY(m_ptr, MemoryType::Buffer);

			if (NULL != m_dynamic)
			{
				bx::deletePtr(m_dynamic);
				m_dynamic = NULL;
			}
		}

		uint32_t m_size;
		uint16_t m_flags;
		bool     m_vertex;

		MTL::Buffer*   m_ptr;
		uint8_t* m_dynamic;
	};

	typedef BufferMtl IndexBufferMtl;

	struct VertexBufferMtl : public BufferMtl
	{
		VertexBufferMtl()
			: BufferMtl()
		{
		}

		void create(uint32_t _size, void* _data, VertexLayoutHandle _layoutHandle, uint16_t _flags);

		VertexLayoutHandle m_layoutHandle;
	};

	struct ShaderRequestMtl
	{
		void compile(MTL::Device* _device);

		MTL::Library*  m_lib;
		MTL::Function* m_function;
		NS::String*    m_source;
		bool           m_compiled;
	};

	struct ShaderMtl
	{
		ShaderMtl()
			: m_lib(NULL)
			, m_function(NULL)
			, m_request(NULL)
			, m_label(NULL)
		{
		}

		void create(const Memory* _mem);
		void resolve() const;
		void setLabel(const char* _name);

		MTL::Function* getFunction(uint32_t _sampleMask = UINT32_MAX) const;

		UniformHandle findUniform(const char* _name) const;

		void destroy()
		{
			resolve();

			for (FunctionMap::Iterator it = m_functions.begin(), itEnd = m_functions.end(); it != itEnd; ++it)
			{
				MTL_RELEASE_DEFERRED(it.getValue() );
			}

			m_functions.clear();
			m_function = NULL;
			m_uniforms.clear();

			MTL_RELEASE_DEFERRED(m_lib);
			MTL_RELEASE_DEFERRED(m_label);
		}

		using FunctionMap = bx::HashMapT<uint32_t, MTL::Function*>;
		using UniformMap  = bx::HashMapT<uint32_t, UniformHandle>;

		mutable MTL::Library*     m_lib;
		mutable MTL::Function*    m_function;
		mutable ShaderRequestMtl* m_request;
		NS::String* m_label;
		mutable FunctionMap m_functions{g_allocatorHandle};
		UniformMap m_uniforms{g_allocatorHandle};
		uint32_t m_magic;
		uint32_t m_hash;
		uint16_t m_numThreads[3];
	};

	struct PipelineStateMtl;

	struct PipelineRequestMtl
	{
		uint32_t                        m_hash;
		MTL::RenderPipelineDescriptor*  m_descriptor;
		MTL::RenderPipelineState*       m_rps;
		MTL::RenderPipelineReflection*  m_reflection;
		MTL::Function*                  m_function;
		MTL::ComputePipelineState*      m_cps;
		MTL::ComputePipelineReflection* m_computeReflection;
		uint64_t                        m_state;
		uint32_t                        m_rgba;
		FrameBufferHandle               m_fbh;
		ProgramHandle                   m_program;
		uint32_t                        m_sampleMask;
		uint8_t                         m_numInstanceData;
		uint8_t                         m_numStreams;
		uint8_t                         m_mrtMask;
		uint8_t                         m_mrtFormatMask;
		const VertexLayout*             m_layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];
	};

	struct ProgramMtl
	{
		ProgramMtl()
			: m_vsh(NULL)
			, m_fsh(NULL)
			, m_computePS(NULL)
			, m_resolved(false)
		{
		}

		void create(const ShaderMtl* _vsh, const ShaderMtl* _fsh);
		void resolve() const;
		void destroy();

		mutable uint8_t  m_used[Attrib::Count+1]; // dense
		mutable uint32_t m_attributes[Attrib::Count]; // sparse
		mutable uint32_t m_instanceData[BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT+1];

		const ShaderMtl* m_vsh;
		const ShaderMtl* m_fsh;

		PipelineStateMtl* m_computePS;
		mutable bool m_resolved;
	};

	struct PipelineStateMtl
	{
		PipelineStateMtl()
			: m_vshConstantBuffer(NULL)
			, m_fshConstantBuffer(NULL)
			, m_vshConstantBufferSize(0)
			, m_vshConstantBufferAlignment(0)
			, m_fshConstantBufferSize(0)
			, m_fshConstantBufferAlignment(0)
			, m_numPredefined(0)
			, m_rps(NULL)
			, m_cps(NULL)
		{
			m_numThreads[0] = 1;
			m_numThreads[1] = 1;
			m_numThreads[2] = 1;

			for (uint32_t ii = 0; ii < BGFX_CONFIG_MAX_TEXTURE_SAMPLERS; ++ii)
			{
				m_bindingTypes[ii] = 0;
				m_textureTypes[ii] = kTextureTypeAny;
			}
		}

		~PipelineStateMtl()
		{
			if (NULL != m_vshConstantBuffer)
			{
				UniformBuffer::destroy(m_vshConstantBuffer);
				m_vshConstantBuffer = NULL;
			}

			if (NULL != m_fshConstantBuffer)
			{
				UniformBuffer::destroy(m_fshConstantBuffer);
				m_fshConstantBuffer = NULL;
			}

			MTL_RELEASE_DEFERRED(m_rps);
			MTL_RELEASE_DEFERRED(m_cps);
		}

		UniformBuffer* m_vshConstantBuffer;
		UniformBuffer* m_fshConstantBuffer;

		uint32_t m_vshConstantBufferSize;
		uint32_t m_vshConstantBufferAlignment;
		uint32_t m_fshConstantBufferSize;
		uint32_t m_fshConstantBufferAlignment;

		enum
		{
			BindToVertexShader   = 1 << 0,
			BindToFragmentShader = 1 << 1,
		};
		uint8_t m_bindingTypes[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];

		static constexpr uint8_t kTextureTypeAny = UINT8_MAX;
		uint8_t m_textureTypes[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];

		uint16_t m_numThreads[3];

		PredefinedUniform m_predefined[PredefinedUniform::Count*2];
		uint8_t m_numPredefined;

		MTL::RenderPipelineState*  m_rps;
		MTL::ComputePipelineState* m_cps;
	};

	inline void release(PipelineStateMtl* _ptr)
	{
		bx::deletePtr(_ptr);
	}

	template<typename T>
	inline void evict(T* _ptr)
	{
		deferredRelease( (NS::Object*)(void*)_ptr);
	}

	inline void evict(PipelineStateMtl* _ptr)
	{
		release(_ptr);
	}

	struct VideoDecoderMtl;

	struct TransientTextureMtl;

	struct TextureMtl
	{
		enum Enum
		{
			Texture2D,
			Texture3D,
			TextureCube,
		};

		TextureMtl()
			: m_ptr(NULL)
			, m_ptrMsaa(NULL)
			, m_ptrStencil(NULL)
			, m_ptrAlt(NULL)
			, m_ptrMsaaAlt(NULL)
			, m_ptrMsaaStencil(NULL)
			, m_videoDecoder(NULL)
			, m_flags(0)
			, m_width(0)
			, m_height(0)
			, m_depth(0)
			, m_numMips(0)
		{
		}

		void create(const Memory* _mem, uint64_t _flags, uint8_t _skip, uint64_t _external);
		void destroy();
		void update(
			  uint8_t _side
			, uint8_t _mip
			, const Rect& _rect
			, uint16_t _z
			, uint16_t _depth
			, uint16_t _pitch
			, const Memory* _mem
			);

		void clear(uint8_t _mip, uint8_t _numMips, uint16_t _layer, uint16_t _numLayers);

		void commit(
			  uint8_t _stage
			, bool _vertex
			, bool _fragment
			, uint32_t _flags = BGFX_SAMPLER_INTERNAL_DEFAULT
			, uint8_t _mip = UINT8_MAX
			, uint16_t _firstLayer = 0
			, uint16_t _numLayers = UINT16_MAX
			, uint8_t _firstMip = 0
			, uint8_t _numMips = UINT8_MAX
			, uint8_t _lodMin = 0
			, uint8_t _lodMax = UINT8_MAX
			, uint8_t _textureType = UINT8_MAX
			);

		MTL::Texture* getMultisampleView(uint32_t _flags) const;
		MTL::Texture* getMultisampleStencilView();
		MTL::Texture* getSampledView(uint8_t _textureType, uint32_t _flags, uint16_t _firstLayer, uint16_t _numLayers, uint8_t _firstMip, uint8_t _numMips, bool _stencil);

		MTL::Texture* getTextureImage(uint8_t _mip, uint16_t _firstLayer = 0, uint16_t _numLayers = UINT16_MAX);
		MTL::Texture* getTextureView(uint16_t _firstLayer, uint16_t _numLayers, uint8_t _firstMip, uint8_t _numMips, bool _stencil = false, bool _alt = false, uint8_t _textureType = UINT8_MAX);

		void transientInit(const MTL::TextureDescriptor* _desc, uint32_t _idx);
		void transientCreate(MTL::Heap* _heap, uint64_t _offset, uint32_t _heapGeneration);
		void transientRelease();

		bool useAltFormat(uint32_t _flags, uint32_t _bit) const;
		MTL::PixelFormat getPixelFormat() const;
		MTL::PixelFormat getStencilPixelFormat() const;
		MTL::PixelFormat getAttachmentPixelFormat(uint8_t _flags) const;

		MTL::Texture* m_ptr;
		MTL::Texture* m_ptrMsaa;
		MTL::Texture* m_ptrStencil; // for emulating packed depth/stencil formats - only for iOS8...
		MTL::Texture* m_ptrAlt;
		MTL::Texture* m_ptrMsaaAlt;
		MTL::Texture* m_ptrMsaaStencil;
		bx::HashMapT<uint64_t, MTL::Texture*> m_ptrViews{g_allocatorHandle};
		VideoDecoderMtl*   m_videoDecoder;
		uint64_t m_flags;
		uint32_t m_width;
		uint32_t m_height;
		uint32_t m_depth;
		uint8_t m_type;
		uint8_t m_requestedFormat;
		uint8_t m_textureFormat;
		uint8_t m_numMips;
		TransientTextureMtl* m_transient = NULL;
	};

	struct TransientTextureMtl
	{
		static constexpr uint32_t kNumTextures = 3;
		static constexpr uint32_t kMaxName     = 64;

		MTL::TextureDescriptor* desc[kNumTextures];
		uint64_t                offset[kNumTextures];
		uint64_t                size;
		uint64_t                alignment;
		uint64_t                heapOffset;
		uint32_t                heapGeneration;
		MTL::PixelFormat        altFormat;
		bool                    srgbMutable;
		char                    name[kMaxName];
	};

	struct FrameBufferMtl;

	struct SwapChainMtl
	{
		SwapChainMtl()
			: m_metalLayer(NULL)
			, m_drawable(NULL)
			, m_drawableTexture(NULL)
			, m_screenshotTarget(NULL)
			, m_backBufferColorMsaa()
			, m_backBufferDepth()
			, m_backBufferStencil()
			, m_colorFormat(TextureFormat::Count)
			, m_borrowedDepth(false)
			, m_backBufferMemory(0)
			, m_width(0)
			, m_height(0)
			, m_colorSpace(ColorSpace::Count)
			, m_transparent(false)
		{
		}

		~SwapChainMtl();

		void init(void* _nwh);

		void releaseBackBuffer();

		void releaseTransparent();
		void releaseColorSpace();

		uint32_t resize(const SwapChain& _desc);

		MTL::Texture* currentDrawableTexture();

		CA::MetalLayer* m_metalLayer;
		CA::MetalDrawable* m_drawable;

		MTL::Texture* m_drawableTexture;
		MTL::Texture* m_screenshotTarget;

		MTL::Texture* m_backBufferColorMsaa;
		MTL::Texture* m_backBufferDepth;
		MTL::Texture* m_backBufferStencil;

		void* m_nwh;
		TextureFormat::Enum m_colorFormat;
		bool m_borrowedDepth;
		int64_t m_backBufferMemory;
		uint32_t m_width;
		uint32_t m_height;
		ColorSpace::Enum m_colorSpace;
		bool m_transparent;
	};

	struct FrameBufferMtl
	{
		FrameBufferMtl()
			: m_swapChain(NULL)
			, m_nwh(NULL)
			, m_pixelFormatHash(0)
			, m_denseIdx(UINT16_MAX)
			, m_num(0)
		{
			m_depthHandle = BGFX_INVALID_HANDLE;
		}

		void create(uint8_t _num, const Attachment* _attachment);
		void create(uint16_t _denseIdx, const SwapChain& _desc);
		void postReset();
		uint16_t destroy();

		void resolve();
		void resizeSwapChain(const SwapChain& _desc);

		SwapChainMtl* m_swapChain;
		void* m_nwh;
		uint32_t m_pixelFormatHash;
		uint32_t m_width;
		uint32_t m_height;
		uint16_t m_denseIdx;

		TextureHandle m_colorHandle[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		TextureHandle m_depthHandle;
		Attachment m_colorAttachment[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		Attachment m_depthAttachment;
		uint8_t m_num; // number of color handles
	};

	struct CommandQueueMtl
	{
		CommandQueueMtl()
			: m_commandQueue(NULL)
			, m_externalQueue(false)
			, m_activeCommandBuffer(NULL)
			, m_maxFrameLatency(BGFX_CONFIG_MAX_FRAME_LATENCY)
			, m_submittedFrames(0)
			, m_completedFrames(0)
		{
		}

		void init(MTL::Device* _device, uint32_t _maxFrameLatency);
		void shutdown();
		MTL::CommandBuffer* alloc();
		void kick(bool _endFrame, bool _waitForFinish);
		void finish(bool _finishAll);
		void release(NS::Object* _ptr, MemoryType::Enum _type = MemoryType::Count, int64_t _size = 0);

		template<typename T>
		void release(T* _ptr) { release( (NS::Object*)(const void*)_ptr ); }

		void consume();

		bx::Semaphore m_framesSemaphore;

		MTL::CommandQueue*  m_commandQueue;
		bool                m_externalQueue;
		MTL::CommandBuffer* m_activeCommandBuffer;

		uint32_t m_maxFrameLatency;
		uint32_t m_submittedFrames;
		volatile uint32_t m_completedFrames;
		struct Release
		{
			NS::Object*      ptr;
			uint32_t         frame;
			int64_t          size;
			MemoryType::Enum type;
		};

		using ReleaseArray = bx::ArrayT<Release>;
		ReleaseArray m_release{g_allocatorHandle};
	};

	struct TimerQueryMtl
	{
		TimerQueryMtl()
			: m_frameNum(0)
			, m_control(4)
			, m_samplingIdx(0)
		{
		}

		void init();
		void shutdown();
		uint32_t begin(uint32_t _resultIdx, uint32_t _frameNum);
		void end(uint32_t _idx);
		void addHandlers(MTL::CommandBuffer*& _commandBuffer, uint32_t _frameNum);
		bool get();

		bool isViewTimingSupported() const
		{
			return NULL != m_sampling[0].m_sampleBuffer;
		}

		void beginFrame(uint32_t _frameNum);
		void attach(MTL::RenderPassDescriptor* _renderPassDescriptor);
		void attach(MTL::ComputePassDescriptor* _computePassDescriptor);
		void attach(MTL::BlitPassDescriptor* _blitPassDescriptor);
		void resolve(uint32_t _samplingIdx);

		struct Result
		{
			void reset()
			{
				m_begin    = 0;
				m_end      = 0;
				m_pending  = 0;
				m_frameNum = 0;
			}

			uint64_t m_begin;
			uint64_t m_end;
			uint32_t m_pending;
			uint32_t m_frameNum;
		};

		struct Query
		{
			uint32_t m_resultIdx;
			uint32_t m_frameNum;
			uint32_t m_first;
			uint32_t m_num;
		};

		struct Sampling
		{
			MTL::CounterSampleBuffer* m_sampleBuffer;
			Query    m_query[BGFX_CONFIG_MAX_VIEWS];
			uint32_t m_numQueries;
			uint32_t m_numSamples;
			uint32_t m_activeQuery;
			uint64_t m_cpuTimestamp;
			uint64_t m_gpuTimestamp;
		};

		uint64_t m_begin;
		uint64_t m_end;
		uint64_t m_elapsed;
		uint64_t m_frequency;
		uint32_t m_frameNum;

		TimerResultT<Result> m_result;
		Result m_frameResult[4];
		bx::RingBufferControl m_control;

		Sampling m_sampling[BGFX_CONFIG_MAX_FRAME_LATENCY];
		uint32_t m_samplingIdx;
	};

	struct OcclusionQueryMTL
	{
		OcclusionQueryMTL()
			: m_buffer(NULL)
			, m_control(BX_COUNTOF(m_query) )
		{
		}

		void postReset();
		void preReset();
		void begin(MTL::RenderCommandEncoder*& _rce, Frame* _render, OcclusionQueryHandle _handle);
		void end(MTL::RenderCommandEncoder*& _rce);
		void resolve(Frame* _render, bool _wait = false);
		void invalidate(OcclusionQueryHandle _handle);

		struct Query
		{
			OcclusionQueryHandle m_handle;
			uint32_t m_frame;
		};

		MTL::Buffer* m_buffer;
		Query m_query[BGFX_CONFIG_MAX_OCCLUSION_QUERIES];
		bx::RingBufferControl m_control;
	};

} /* namespace metal */ } // namespace bgfx

namespace bgfx
{
	template<typename Ty>
	struct StateCacheFuncT<Ty*>
	{
		static void evict(Ty* _ptr)
		{
			mtl::evict(_ptr);
		}

		static void validate(Ty* /*_ptr*/, uint64_t /*_key*/)
		{
		}
	};

} // namespace bgfx

#endif // BGFX_CONFIG_RENDERER_METAL

#endif // BGFX_RENDERER_METAL_H_HEADER_GUARD
