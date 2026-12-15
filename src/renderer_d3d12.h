/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_RENDERER_D3D12_H_HEADER_GUARD
#define BGFX_RENDERER_D3D12_H_HEADER_GUARD

#define USE_D3D12_DYNAMIC_LIB (BX_PLATFORM_WINDOWS || BX_PLATFORM_LINUX)

#include <sal.h>
#include <unknwn.h>

#if BX_PLATFORM_LINUX || BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT
#   include <d3d12.h>
#   include <d3d12video.h>
#else
#   if !BGFX_CONFIG_DEBUG
#      define D3DCOMPILE_NO_DEBUG 1
#   endif // !BGFX_CONFIG_DEBUG
#   include <d3d12_x.h>
#endif // BX_PLATFORM_XBOXONE

#include "renderer.h"
#include "renderer_d3d.h"
#include "debug_renderdoc.h"
#include "nvapi.h"
#include "dxgi.h"

#if BGFX_CONFIG_DEBUG_ANNOTATION && !BX_PLATFORM_LINUX
#	if BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT
typedef struct PIXEventsThreadInfo* (WINAPI* PFN_PIX_GET_THREAD_INFO)();
typedef uint64_t                    (WINAPI* PFN_PIX_EVENTS_REPLACE_BLOCK)(PIXEventsThreadInfo* _threadInfo, bool _getEarliestTime);

extern PFN_PIX_GET_THREAD_INFO      bgfx_PIXGetThreadInfo;
extern PFN_PIX_EVENTS_REPLACE_BLOCK bgfx_PIXEventsReplaceBlock;

#		define PIXGetThreadInfo      bgfx_PIXGetThreadInfo
#		define PIXEventsReplaceBlock bgfx_PIXEventsReplaceBlock
#	else
extern "C" struct PIXEventsThreadInfo* WINAPI bgfx_PIXGetThreadInfo();
extern "C" uint64_t                    WINAPI bgfx_PIXEventsReplaceBlock(PIXEventsThreadInfo* _threadInfo, bool _getEarliestTime);
#	endif // BX_PLATFORM_WINDOWS

BX_PRAGMA_DIAGNOSTIC_PUSH();
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wundef");
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-but-set-variable");
#	include <pix3.h>
BX_PRAGMA_DIAGNOSTIC_POP();

#	define _PIX3_BEGINEVENT(_commandList, _color, _name) PIXBeginEvent(_commandList, toPixColor(_color), _name)
#	define _PIX3_SETMARKER(_commandList, _color, _name)  PIXSetMarker(_commandList, toPixColor(_color), _name)
#	define _PIX3_ENDEVENT(_commandList)                  PIXEndEvent(_commandList)

#	define PIX3_BEGINEVENT(_commandList, _color, _name) _PIX3_BEGINEVENT(_commandList, _color, _name)
#	define PIX3_SETMARKER(_commandList, _color, _name)  _PIX3_SETMARKER(_commandList, _color, _name)
#	define PIX3_ENDEVENT(_commandList)                  _PIX3_ENDEVENT(_commandList)
#else
#	define PIX3_BEGINEVENT(_commandList, _color, _name) BX_UNUSED(_commandList, _color, _name)
#	define PIX3_SETMARKER(_commandList, _color, _name)  BX_UNUSED(_commandList, _color, _name)
#	define PIX3_ENDEVENT(_commandList)                  BX_UNUSED(_commandList)
#endif // BGFX_CONFIG_DEBUG_ANNOTATION

#define BGFX_D3D12_PROFILER_BEGIN(_view, _abgr)          \
	BX_MACRO_BLOCK_BEGIN                                 \
		PIX3_BEGINEVENT(m_commandList, _abgr, viewName); \
		BGFX_PROFILER_BEGIN(viewName, _abgr);            \
	BX_MACRO_BLOCK_END

#define BGFX_D3D12_PROFILER_BEGIN_LITERAL(_name, _abgr)           \
	BX_MACRO_BLOCK_BEGIN                                          \
		PIX3_BEGINEVENT(m_commandList, _abgr, "" _name);          \
		BGFX_PROFILER_BEGIN_LITERAL("" _name, _abgr);             \
	BX_MACRO_BLOCK_END

#define BGFX_D3D12_PROFILER_END()     \
	BX_MACRO_BLOCK_BEGIN              \
		BGFX_PROFILER_END();          \
		PIX3_ENDEVENT(m_commandList); \
	BX_MACRO_BLOCK_END

namespace bgfx { namespace d3d12
{
	struct RenderRp
	{
		enum Enum
		{
			Sampler,
			SRV,
			CBV,
			CBF,
			UAV,

			Count
		};
	};

	struct ComputeRp
	{
		enum Enum
		{
			Sampler,
			SRV,
			CBV,
			UAV,

			Count
		};
	};

	struct SrgbSelect
	{
		enum Enum
		{
			Native,
			Linear,
			Srgb,
		};
	};

	class ScratchBufferD3D12
	{
	public:
		ScratchBufferD3D12()
			: m_heap(NULL)
			, m_incrementSize(0)
			, m_size(0)
			, m_max(0)
			, m_pos(0)
			, m_high(0)
			, m_overflow(false)
		{
		}

		~ScratchBufferD3D12()
		{
		}

		void create(uint32_t _maxDescriptors, uint32_t _initDescriptors);
		void destroy();
		void reset(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, uint32_t _minDescriptors = 0);

		void  allocEmpty(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle);

		void  allocSrv(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, struct TextureD3D12& _texture, uint16_t _firstLayer = 0, uint16_t _numLayers = UINT16_MAX, uint8_t _firstMip = 0, uint8_t _numMips = UINT8_MAX, bool _stencil = false, TextureDimension::Enum _dimension = TextureDimension::Count, SrgbSelect::Enum _srgb = SrgbSelect::Native);
		void  allocSrv(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, struct BufferD3D12& _buffer, bool _raw, uint32_t _offset = 0, uint32_t _size = UINT32_MAX);

		void  allocUav(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, struct TextureD3D12& _texture, uint8_t _mip = 0, uint16_t _firstLayer = 0, uint16_t _numLayers = UINT16_MAX);
		void  allocSrv(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, ID3D12Resource* _resource, const D3D12_SHADER_RESOURCE_VIEW_DESC& _desc);

		void  allocUav(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, struct BufferD3D12& _buffer, bool _raw, uint32_t _offset = 0, uint32_t _size = UINT32_MAX);
		void  allocUav(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, ID3D12Resource* _resource, const D3D12_UNORDERED_ACCESS_VIEW_DESC& _desc);

		void  allocSrvArray(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, struct TextureD3D12& _texture, uint32_t _numSlices);
		void  allocUavArray(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, struct TextureD3D12& _texture, uint8_t _mip, uint32_t _numSlices);

		ID3D12DescriptorHeap* getHeap()
		{
			return m_heap;
		}

	private:
		void allocHeap(uint32_t _num);
		bool alloc(D3D12_GPU_DESCRIPTOR_HANDLE& _gpuHandle, D3D12_CPU_DESCRIPTOR_HANDLE& _cpuHandle);

		ID3D12DescriptorHeap* m_heap;
		D3D12_CPU_DESCRIPTOR_HANDLE m_cpuHandle;
		D3D12_GPU_DESCRIPTOR_HANDLE m_gpuHandle;
		D3D12_CPU_DESCRIPTOR_HANDLE m_cpuHandleStart;
		D3D12_GPU_DESCRIPTOR_HANDLE m_gpuHandleStart;
		uint32_t m_incrementSize;
		uint32_t m_size;
		uint32_t m_max;
		uint32_t m_pos;
		uint32_t m_high;
		bool m_overflow;
	};

	struct ChunkedScratchBufferOffset
	{
		D3D12_GPU_VIRTUAL_ADDRESS buffer;
		uint32_t offsets[2];
	};

	struct ChunkD3D12
	{
		D3D12_GPU_VIRTUAL_ADDRESS buffer;
		ID3D12Resource* upload;
		uint8_t* data;
	};

	struct ChunkedScratchBufferD3D12 : ChunkedScratchBufferT<ChunkedScratchBufferD3D12, D3D12_GPU_VIRTUAL_ADDRESS, ChunkD3D12>
	{
		void createUniform(uint32_t _chunkSize, uint32_t _numChunks);

		void createChunk(ChunkD3D12& _chunk);
		void destroyChunk(ChunkD3D12& _chunk);
		void flushChunk(ChunkD3D12& _chunk, uint32_t _size);
		uint32_t currentFrameInFlight() const;
	};

	class DescriptorAllocatorD3D12
	{
	public:
		DescriptorAllocatorD3D12()
			: m_numDescriptorsPerBlock(1)
		{
		}

		~DescriptorAllocatorD3D12()
		{
		}

		void create(D3D12_DESCRIPTOR_HEAP_TYPE _type, uint16_t _maxDescriptors, uint16_t _numDescriptorsPerBlock = 1);
		void destroy();

		uint16_t alloc(ID3D12Resource* _ptr, const D3D12_SHADER_RESOURCE_VIEW_DESC* _desc);
		uint16_t alloc(uint32_t _hash, const uint32_t* _flags, uint32_t _num, const float _palette[][4], const uint16_t* _lod = NULL);
		void free(uint16_t _handle);
		void reset();

		uint32_t getCount() const
		{
			return m_stateCache.getCount();
		}

		D3D12_GPU_DESCRIPTOR_HANDLE get(uint16_t _handle);

		ID3D12DescriptorHeap* getHeap()
		{
			return m_heap;
		}

	private:
		static constexpr uint16_t kMaxBlocks = 2048;

		StateCache m_stateCache;
		ID3D12DescriptorHeap* m_heap;
		bx::HandleAllocLruT<kMaxBlocks> m_handleAlloc;
		uint32_t m_blockHash[kMaxBlocks];
		D3D12_CPU_DESCRIPTOR_HANDLE m_cpuHandle;
		D3D12_GPU_DESCRIPTOR_HANDLE m_gpuHandle;
		uint32_t m_incrementSize;
		uint16_t m_numDescriptorsPerBlock;
		uint16_t m_numBlocks;
	};

	struct TransientStagingD3D12
	{
		ID3D12Resource* m_ptr = NULL;
		TransientStaging* m_staging = NULL;
	};

	struct HeapAllocationD3D12
	{
		static constexpr uint32_t kCommitted = UINT32_MAX;

		uint32_t blockIdx = kCommitted;
		uint32_t offset   = 0;
		uint32_t size     = 0;
		uint16_t slabIdx  = 0;
	};

	struct MemoryKindD3D12
	{
		enum Enum
		{
			Buffer,
			Texture,

			Count
		};
	};

	struct MemoryAllocatorD3D12
	{
		static constexpr uint32_t kMinSlabSize  = 8<<20;
		static constexpr uint32_t kMaxSlabSize  = 64<<20;
		static constexpr uint32_t kMaxBlockSize = kMaxSlabSize/4;
		static constexpr uint32_t kMinFreeSize  = 2*kMinSlabSize;
		static constexpr uint32_t kMinBlockSize = 4<<10;
		static constexpr uint32_t kSmallSize    = 64<<10;
		static constexpr uint32_t kSlabShift    = 32;
		static constexpr uint16_t kMaxSlabs     = 256;

		using Allocator = bx::TwoLevelSegregatedFitAllocatorT<kMinBlockSize, false>;

		struct Slab
		{
			ID3D12Heap*           heap;
			uint32_t              size;
			MemoryKindD3D12::Enum kind;
		};

		MemoryAllocatorD3D12();

		void shutdown();
		ID3D12Resource* createResource(MemoryKindD3D12::Enum _kind, const D3D12_RESOURCE_DESC* _resourceDesc, D3D12_RESOURCE_STATES _state, HeapAllocationD3D12* _alloc);
		void free(const HeapAllocationD3D12& _alloc);
		uint64_t getFree() const;

		bool addSlab(Allocator& _allocator, uint32_t _size, MemoryKindD3D12::Enum _kind);
		void removeSlab(uint16_t _slabIdx);

		Allocator* m_allocator[MemoryKindD3D12::Count];
		uint8_t m_numSlabs[MemoryKindD3D12::Count];
		Slab m_slab[kMaxSlabs];
		bx::HandleAllocT<kMaxSlabs> m_slabHandle;
	};

	struct BufferD3D12
	{
		BufferD3D12()
			: m_ptr(NULL)
			, m_state(D3D12_RESOURCE_STATE_COMMON)
			, m_size(0)
			, m_flags(BGFX_BUFFER_NONE)
			, m_dynamic(false)
		{
		}

		void create(uint32_t _size, void* _data, uint16_t _flags, bool _vertex, uint32_t _stride = 0);
		void update(ID3D12GraphicsCommandList* _commandList, uint32_t _offset, uint32_t _size, void* _data, bool _discard = false);
		void copy(ID3D12GraphicsCommandList* _commandList, ID3D12Resource* _src, uint32_t _size);
		void destroy();

		D3D12_RESOURCE_STATES setState(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _state);

		D3D12_SHADER_RESOURCE_VIEW_DESC  m_srvd;
		D3D12_UNORDERED_ACCESS_VIEW_DESC m_uavd;

		D3D12_SHADER_RESOURCE_VIEW_DESC  m_srvdRaw;
		D3D12_UNORDERED_ACCESS_VIEW_DESC m_uavdRaw;

		ID3D12Resource* m_ptr;
		HeapAllocationD3D12 m_alloc;
		D3D12_GPU_VIRTUAL_ADDRESS m_gpuVA;
		D3D12_RESOURCE_STATES m_state;
		uint32_t m_size;
		uint16_t m_flags;
		bool m_dynamic;
	};

	struct VertexBufferD3D12 : public BufferD3D12
	{
		void create(uint32_t _size, void* _data, VertexLayoutHandle _layoutHandle, uint16_t _flags);

		VertexLayoutHandle m_layoutHandle;
	};

	struct ShaderD3D12
	{
		ShaderD3D12()
			: m_code(NULL)
			, m_constantBuffer(NULL)
			, m_hash(0)
			, m_rawSrvMask(0)
			, m_rawUavMask(0)
			, m_numUniforms(0)
			, m_numPredefined(0)
		{
			bx::memSet(m_textureDimension, uint8_t(TextureDimension::Count), sizeof(m_textureDimension) );
		}

		void create(const Memory* _mem);

		bool isRawSrv(uint8_t _stage) const
		{
			return 0 != (m_rawSrvMask & (UINT32_C(1) << _stage) );
		}

		bool isRawUav(uint8_t _stage) const
		{
			return 0 != (m_rawUavMask & (UINT32_C(1) << _stage) );
		}

		TextureDimension::Enum getTextureDimension(uint8_t _stage) const
		{
			return _stage < BX_COUNTOF(m_textureDimension)
				? TextureDimension::Enum(m_textureDimension[_stage])
				: TextureDimension::Count
				;
		}

		void destroy()
		{
			if (NULL != m_constantBuffer)
			{
				UniformBuffer::destroy(m_constantBuffer);
				m_constantBuffer = NULL;
			}

			m_numPredefined = 0;

			if (NULL != m_code)
			{
				release(m_code);
				m_code = NULL;
				m_hash = 0;
			}
		}

		const Memory* m_code;
		UniformBuffer* m_constantBuffer;

		PredefinedUniform m_predefined[PredefinedUniform::Count];
		uint16_t m_attrMask[Attrib::Count];

		uint32_t m_hash;

		uint32_t m_rawSrvMask;
		uint32_t m_rawUavMask;

		uint8_t m_textureDimension[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];

		uint16_t m_numUniforms;
		uint16_t m_size;
		uint8_t m_numPredefined;
	};

	struct PipelineRequestD3D12
	{
		uint32_t             m_hash;
		uint64_t             m_state;
		uint64_t             m_stencil;
		uint32_t             m_rgba;
		uint32_t             m_sampleMask;
		int32_t              m_depthBias;
		float                m_slopeScale;
		float                m_biasClamp;
		FrameBufferHandle    m_fbh;
		ProgramHandle        m_program;
		uint8_t              m_numStreams;
		uint8_t              m_numInstanceData;
		bool                 m_index32;
		bool                 m_depthClamp;
		bool                 m_compute;
		const VertexLayout*  m_layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];
		void*                m_cachedData;
		uint32_t             m_cachedSize;
		ID3D12PipelineState* m_pso;
		HRESULT              m_result;
	};

	struct ProgramD3D12
	{
		ProgramD3D12()
			: m_vsh(NULL)
			, m_fsh(NULL)
			, m_textureDimensionHash(0)
		{
		}

		void create(const ShaderD3D12* _vsh, const ShaderD3D12* _fsh)
		{
			BX_ASSERT(NULL != _vsh->m_code, "Vertex shader doesn't exist.");
			m_vsh = _vsh;
			bx::memCopy(&m_predefined[0], _vsh->m_predefined, _vsh->m_numPredefined*sizeof(PredefinedUniform));
			m_numPredefined = _vsh->m_numPredefined;

			if (NULL != _fsh)
			{
				BX_ASSERT(NULL != _fsh->m_code, "Fragment shader doesn't exist.");
				m_fsh = _fsh;
				bx::memCopy(&m_predefined[m_numPredefined], _fsh->m_predefined, _fsh->m_numPredefined*sizeof(PredefinedUniform));
				m_numPredefined += _fsh->m_numPredefined;
			}

			bx::HashMurmur2A murmur;
			murmur.begin();
			for (uint8_t stage = 0; stage < BGFX_CONFIG_MAX_TEXTURE_SAMPLERS; ++stage)
			{
				const uint8_t dim = uint8_t(getTextureDimension(stage) );
				murmur.add(dim);
			}
			m_textureDimensionHash = murmur.end();
		}

		void destroy()
		{
			m_numPredefined = 0;
			m_vsh = NULL;
			m_fsh = NULL;
			m_textureDimensionHash = 0;
		}

		uint32_t getRawSrvMask() const
		{
			return (NULL != m_vsh ? m_vsh->m_rawSrvMask : 0)
				|  (NULL != m_fsh ? m_fsh->m_rawSrvMask : 0)
				;
		}

		uint32_t getRawUavMask() const
		{
			return (NULL != m_vsh ? m_vsh->m_rawUavMask : 0)
				|  (NULL != m_fsh ? m_fsh->m_rawUavMask : 0)
				;
		}

		TextureDimension::Enum getTextureDimension(uint8_t _stage) const
		{
			TextureDimension::Enum dim = NULL != m_fsh
				? m_fsh->getTextureDimension(_stage)
				: TextureDimension::Count
				;

			if (TextureDimension::Count == dim
			&&  NULL != m_vsh)
			{
				dim = m_vsh->getTextureDimension(_stage);
			}

			return dim;
		}

		uint32_t getTextureDimensionHash() const
		{
			return m_textureDimensionHash;
		}

		const ShaderD3D12* m_vsh;
		const ShaderD3D12* m_fsh;

		PredefinedUniform m_predefined[PredefinedUniform::Count * 2];
		uint32_t m_textureDimensionHash;
		uint8_t m_numPredefined;
	};

	struct VideoDecoderD3D12;

	struct TransientTextureD3D12
	{
		static constexpr uint32_t kMaxName = 64;

		D3D12_RESOURCE_DESC   desc;
		D3D12_RESOURCE_DESC   resolveDesc;
		D3D12_CLEAR_VALUE     clearValue;
		D3D12_RESOURCE_STATES state;
		uint64_t              size;
		uint64_t              alignment;
		uint64_t              resolveOffset;
		uint64_t              offset;
		uint32_t              heapGeneration;
		uint16_t              last;
		bool                  hasClearValue;
		bool                  hasResolve;
		char                  name[kMaxName];
	};

	struct TextureD3D12
	{
		enum Enum
		{
			Texture2D,
			Texture3D,
			TextureCube,
		};

		TextureD3D12()
			: m_ptr(NULL)
			, m_singleMsaa(NULL)
			, m_handle(NULL)
			, m_directAccessPtr(NULL)
			, m_state(D3D12_RESOURCE_STATE_COMMON)
			, m_subStates(NULL)
			, m_numMips(0)
			, m_videoDecoder(NULL)
			, m_transient(NULL)
		{
			bx::memSet(&m_srvd, 0, sizeof(m_srvd) );
			bx::memSet(&m_uavd, 0, sizeof(m_uavd) );
			m_srvHandle.ptr = 0;
			m_sampleDesc = { 1, 0 };
		}

		void* create(const Memory* _mem, uint64_t _flags, uint8_t _skip, uint64_t _external);
		void destroy();
		void clear(ID3D12GraphicsCommandList* _commandList, uint8_t _mip, uint8_t _numMips, uint16_t _layer, uint16_t _numLayers);
		void update(ID3D12GraphicsCommandList* _commandList, uint8_t _side, uint8_t _mip, const Rect& _rect, uint16_t _z, uint16_t _depth, uint16_t _pitch, const Memory* _mem);
		void resolve(ID3D12GraphicsCommandList* _commandList, uint8_t _resolve, uint32_t _layer, uint32_t _numLayers, uint32_t _mip, const Rect& _rect);
		D3D12_RESOURCE_STATES setState(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _state);

		void transientInit(const D3D12_RESOURCE_DESC& _desc, const D3D12_CLEAR_VALUE* _clearValue, D3D12_RESOURCE_STATES _state, bool _resolve, bool _depth);
		void transientCreate(ID3D12Heap* _heap, uint64_t _offset, uint32_t _heapGeneration);
		void transientRelease();

		void setState(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _state, uint16_t _firstMip, uint16_t _numMips, uint16_t _firstSlice, uint16_t _numSlices);
		void setPlaneStates(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _depthState, D3D12_RESOURCE_STATES _stencilState);

		uint32_t getNumSlices() const;
		uint32_t getNumPtrMips() const;
		uint32_t getNumPlanes() const;
		uint32_t getNumSubresources() const;

		bool isMsaaSurface() const;
		bool isMultisampled() const;

		DXGI_FORMAT getSrvFormat(SrgbSelect::Enum _srgb = SrgbSelect::Native) const;

		D3D12_SHADER_RESOURCE_VIEW_DESC  m_srvd;
		D3D12_UNORDERED_ACCESS_VIEW_DESC m_uavd;
		D3D12_CPU_DESCRIPTOR_HANDLE m_srvHandle;
		ID3D12Resource* m_ptr;
		HeapAllocationD3D12 m_alloc;
		ID3D12Resource* m_singleMsaa;
		HANDLE m_handle;
		void* m_directAccessPtr;
		D3D12_RESOURCE_STATES m_state;
		D3D12_RESOURCE_STATES* m_subStates;
		DXGI_SAMPLE_DESC m_sampleDesc;
		uint64_t m_flags;
		uint32_t m_width;
		uint32_t m_height;
		uint32_t m_depth;
		uint32_t m_numLayers;
		uint8_t m_type;
		uint8_t m_requestedFormat;
		uint8_t m_textureFormat;
		uint8_t m_numMips;
		VideoDecoderD3D12* m_videoDecoder;
		TransientTextureD3D12* m_transient;
	};

	constexpr uint16_t kMainFrameBufferIdx = BGFX_CONFIG_MAX_FRAME_BUFFERS;

	struct FrameBufferD3D12
	{
		FrameBufferD3D12()
			: m_swapChain(NULL)
			, m_swapChainFormat(DXGI_FORMAT_UNKNOWN)
			, m_msaaRt(NULL)
			, m_backBufferDepthStencil(NULL)
			, m_nwh(NULL)
			, m_width(0)
			, m_height(0)
			, m_denseIdx(UINT16_MAX)
			, m_num(0)
			, m_numTh(0)
			, m_state(D3D12_RESOURCE_STATE_PRESENT)
			, m_needPresent(false)
			, m_needToRecreateSwapChain(false)
			, m_frameLatencyWaitableObject(NULL)
		{
			m_depth.idx = bgfx::kInvalidHandle;
			bx::memSet(&m_desc, 0, sizeof(m_desc) );
			bx::memSet(&m_descPending, 0, sizeof(m_descPending) );
			bx::memSet(m_backBufferColor, 0, sizeof(m_backBufferColor) );
		}

		void create(uint8_t _num, const Attachment* _attachment);
		void create(uint16_t _denseIdx, const SwapChain& _desc);
		void update(const SwapChain& _desc);
		DxgiSwapChainDesc getSwapChainDesc() const;
		void createSwapChainViews();
		void destroySwapChainViews(bool _defer = false);
		uint16_t destroy();
		HRESULT present(uint32_t _syncInterval, uint32_t _flags);
		void preReset();
		void postReset();
		void resolve(const Rect& _rect);
		void clear(ID3D12GraphicsCommandList* _commandList, const Clear& _clear, const float _palette[][4], const D3D12_RECT* _rect = NULL, uint32_t _num = 0);
		D3D12_RESOURCE_STATES setState(ID3D12GraphicsCommandList* _commandList, uint8_t _idx, D3D12_RESOURCE_STATES _state);

		bool isSwapChain() const
		{
			return NULL != m_swapChain;
		}

		TextureHandle m_texture[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		DXGI_FORMAT m_rtvFormat[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		TextureHandle m_depth;
		Dxgi::SwapChainI* m_swapChain;
		DXGI_FORMAT m_swapChainFormat;
		SwapChain m_desc;
		SwapChain m_descPending;
		ID3D12Resource* m_backBufferColor[BGFX_CONFIG_MAX_BACK_BUFFERS];
		ID3D12Resource* m_msaaRt;
		ID3D12Resource* m_backBufferDepthStencil;
		void* m_nwh;
		uint32_t m_width;
		uint32_t m_height;
		uint16_t m_denseIdx;
		uint8_t m_num;
		uint8_t m_numTh;
		uint8_t m_colorAttachIdx[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		Attachment m_attachment[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		D3D12_RESOURCE_STATES m_state;
		bool m_needPresent;
		bool m_needToRecreateSwapChain;
		void* m_frameLatencyWaitableObject;
	};

	struct CommandQueueD3D12
	{
		static constexpr uint32_t kMaxCommandLists = 256;

		CommandQueueD3D12()
			: m_currentFence(0)
			, m_completedFence(0)
			, m_control(BX_COUNTOF(m_commandList) )
			, m_externalQueue(false)
		{
			static_assert(BX_COUNTOF(m_commandList) == BX_COUNTOF(m_release) );
			setAllocatorHandle(m_release, g_allocatorHandle);
			setAllocatorHandle(m_free, g_allocatorHandle);
			setAllocatorHandle(m_transientStaging, g_allocatorHandle);
		}

		void init(ID3D12Device* _device, ID3D12CommandQueue* _queue);
		void shutdown();
		ID3D12GraphicsCommandList* alloc();
		uint64_t kick();
		void finish(uint64_t _waitFence = UINT64_MAX, bool _finishAll = false);
		bool tryFinish(uint64_t _waitFence);
		void release(IUnknown* _ptr);
		void free(const HeapAllocationD3D12& _alloc);
		void releaseTransientStaging(TransientStaging* _staging);
		bool consume(uint32_t _ms = UINT32_MAX);

		void addExternal(TextureHandle _handle);
		void removeExternal(TextureHandle _handle);

		struct CommandList
		{
			ID3D12GraphicsCommandList* m_commandList;
			ID3D12CommandAllocator* m_commandAllocator;
			HANDLE m_event;
		};

		struct PipelineStats
		{
			PipelineStats()
			{
				reset();
			}

			void reset()
			{
				IAVertices    = 0;
				IAPrimitives  = 0;
				VSInvocations = 0;
				CInvocations  = 0;
				CPrimitives   = 0;
				PSInvocations = 0;
				CSInvocations = 0;
			}

			void add(const D3D12_QUERY_DATA_PIPELINE_STATISTICS& _stats)
			{
				IAVertices    += _stats.IAVertices;
				IAPrimitives  += _stats.IAPrimitives;
				VSInvocations += _stats.VSInvocations;
				CInvocations  += _stats.CInvocations;
				CPrimitives   += _stats.CPrimitives;
				PSInvocations += _stats.PSInvocations;
				CSInvocations += _stats.CSInvocations;
			}

			uint64_t IAVertices;
			uint64_t IAPrimitives;
			uint64_t VSInvocations;
			uint64_t CInvocations;
			uint64_t CPrimitives;
			uint64_t PSInvocations;
			uint64_t CSInvocations;
		};

		ID3D12CommandQueue* m_commandQueue;
		uint64_t m_currentFence;
		uint64_t m_completedFence;
		ID3D12Fence* m_fence;
		CommandList m_commandList[kMaxCommandLists];
		using ResourceArray = bx::ArrayT<IUnknown*>;
		ResourceArray m_release[kMaxCommandLists];
		using AllocationArray = bx::ArrayT<HeapAllocationD3D12>;
		AllocationArray m_free[kMaxCommandLists];
		bx::ArrayT<TransientStaging*> m_transientStaging[kMaxCommandLists];
		using ExternalTextureArray = bx::ArrayT<TextureHandle>;
		ExternalTextureArray m_external{g_allocatorHandle};
		bx::RingBufferControl m_control;
		bool m_externalQueue;

		ID3D12Resource*  m_pipelineStatsReadBack;
		ID3D12QueryHeap* m_pipelineStatsQueryHeap;
		D3D12_QUERY_DATA_PIPELINE_STATISTICS* m_pipelineStats;
		PipelineStats m_pipelineStatsSum;
	};

	struct BatchD3D12
	{
		enum Enum
		{
			Draw,
			DrawIndexed,

			Count
		};

		BatchD3D12()
			: m_currIndirect(0)
			, m_maxDrawPerBatch(0)
			, m_minIndirect(0)
			, m_flushPerBatch(0)
			, m_indirectAllocated(false)
		{
			bx::memSet(m_num, 0, sizeof(m_num) );
		}

		~BatchD3D12()
		{
		}

		void create(uint32_t _maxDrawPerBatch);
		void destroy();

		void allocIndirectBuffers();

		template<typename Ty>
		Ty& getCmd(Enum _type);

		uint32_t draw(ID3D12GraphicsCommandList* _commandList, D3D12_GPU_VIRTUAL_ADDRESS _cbv, D3D12_GPU_VIRTUAL_ADDRESS _cbf, const RenderDraw& _draw);

		void flush(ID3D12GraphicsCommandList* _commandList, Enum _type);
		void flush(ID3D12GraphicsCommandList* _commandList, bool _clean = false);

		void begin();
		void end(ID3D12GraphicsCommandList* _commandList);

		void setSeqMode(bool _enabled)
		{
			m_flushPerBatch = _enabled ? 1 : m_maxDrawPerBatch;
		}

		void setIndirectMode(bool _enabled)
		{
			m_minIndirect = _enabled ? 64 : UINT32_MAX;
		}

		ID3D12CommandSignature* m_commandSignature[Count];
		uint32_t m_num[Count];
		void* m_cmds[Count];

		struct DrawIndirectCommand
		{
			D3D12_VERTEX_BUFFER_VIEW vbv[BGFX_CONFIG_MAX_VERTEX_STREAMS + 1 /* instanced buffer */];
			D3D12_GPU_VIRTUAL_ADDRESS cbv;
			D3D12_GPU_VIRTUAL_ADDRESS cbf;
			D3D12_DRAW_ARGUMENTS args;
		};

		struct DrawIndexedIndirectCommand
		{
			D3D12_VERTEX_BUFFER_VIEW vbv[BGFX_CONFIG_MAX_VERTEX_STREAMS + 1 /* instanced buffer */];
			D3D12_INDEX_BUFFER_VIEW ibv;
			D3D12_GPU_VIRTUAL_ADDRESS cbv;
			D3D12_GPU_VIRTUAL_ADDRESS cbf;
			D3D12_DRAW_INDEXED_ARGUMENTS args;
		};

		struct Stats
		{
			uint32_t m_numImmediate[Count];
			uint32_t m_numIndirect[Count];
		};

		BufferD3D12 m_indirect[32];
		uint32_t m_currIndirect;
		DrawIndexedIndirectCommand m_current;
		uint8_t m_currentNumVbv;

		Stats m_stats;
		uint32_t m_maxDrawPerBatch;
		uint32_t m_minIndirect;
		uint32_t m_flushPerBatch;
		bool m_indirectAllocated;
	};

	struct TimerQueryD3D12
	{
		TimerQueryD3D12()
			: m_query(kMinTimerQueries)
			, m_control(kMinTimerQueries)
		{
		}

		void init();
		void shutdown();
		void create();
		void resize(uint32_t _size);
		uint32_t begin(uint32_t _resultIdx, uint32_t _frameNum);
		void end(uint32_t _idx);
		bool update();

		struct Query
		{
			uint32_t m_resultIdx;
			uint32_t m_frameNum;
			uint64_t m_fence;
			bool     m_ready;
		};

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

		uint64_t m_frequency;

		TimerResultT<Result> m_result;
		TimerQueryArrayT<Query> m_query;

		ID3D12Resource*  m_readback;
		ID3D12QueryHeap* m_queryHeap;
		uint64_t* m_queryResult;
		bx::RingBufferControl m_control;
	};

	struct OcclusionQueryD3D12
	{
		OcclusionQueryD3D12()
			: m_control(BX_COUNTOF(m_handle) )
		{
		}

		void init();
		void shutdown();
		void begin(ID3D12GraphicsCommandList* _commandList, Frame* _render, OcclusionQueryHandle _handle);
		void end(ID3D12GraphicsCommandList* _commandList);
		void resolve(Frame* _render);
		void invalidate(OcclusionQueryHandle _handle);

		ID3D12Resource*  m_readback;
		ID3D12QueryHeap* m_queryHeap;
		OcclusionQueryHandle m_handle[BGFX_CONFIG_MAX_OCCLUSION_QUERIES];
		uint64_t m_fence[BGFX_CONFIG_MAX_OCCLUSION_QUERIES];
		uint64_t* m_result;
		bx::RingBufferControl m_control;
	};

} /* namespace d3d12 */ } // namespace bgfx

#endif // BGFX_RENDERER_D3D12_H_HEADER_GUARD
