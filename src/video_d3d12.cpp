/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_DIRECT3D12
#	include "renderer_d3d12.h"
#	include "video_d3d12.h"

#	if BGFX_CONFIG_VIDEO_DIRECT3D12
#		include "video_dxva.h"

namespace bgfx { namespace d3d12
{
	struct RendererContextD3D12;

	void initVideoDecoder(const VideoBindingD3D12& _binding);
	ID3D12PipelineState* videoGetPipelineState(RendererContextD3D12* _renderer, ProgramHandle _handle);
	ScratchBufferD3D12& videoGetScratchBuffer(RendererContextD3D12* _renderer);
	D3D12_GPU_DESCRIPTOR_HANDLE videoGetSamplerHandle(RendererContextD3D12* _renderer, const uint32_t* _samplerFlags);
	ID3D12GraphicsCommandList* videoGetCommandList(RendererContextD3D12* _renderer);
	void videoReleaseResource(RendererContextD3D12* _renderer, ID3D12Resource* _resource);

	static VideoBindingD3D12 s_videoD3D12;

	extern const GUID IID_ID3D12CommandAllocator;
	extern const GUID IID_ID3D12CommandQueue;
	extern const GUID IID_ID3D12Fence;
	extern const GUID IID_ID3D12GraphicsCommandList;
	extern const GUID IID_ID3D12Resource;

	static const GUID IID_ID3D12VideoDecodeCommandList              = { 0x3b60536e, 0xad29, 0x4e64, { 0xa2, 0x69, 0xf8, 0x53, 0x83, 0x7e, 0x5e, 0x53 } };
	static const GUID IID_ID3D12VideoDecoder                        = { 0xc59b6bdc, 0x7720, 0x4074, { 0xa1, 0x36, 0x17, 0xa1, 0x56, 0x03, 0x74, 0x70 } };
	static const GUID IID_ID3D12VideoDecoderHeap                    = { 0x0946b7c9, 0xebf6, 0x4047, { 0xbb, 0x73, 0x86, 0x83, 0xe2, 0x7d, 0xbb, 0x1f } };
	static const GUID IID_ID3D12VideoDevice                         = { 0x1f052807, 0x0b46, 0x4acc, { 0x8a, 0x89, 0x36, 0x4f, 0x79, 0x37, 0x18, 0xa4 } };
	static const GUID D3D12_VIDEO_DECODE_PROFILE_AV1_PROFILE0       = { 0xb8be4ccb, 0xcf53, 0x46ba, { 0x8d, 0x59, 0xd6, 0xb8, 0xa6, 0xda, 0x5d, 0x2a } };
	static const GUID D3D12_VIDEO_DECODE_PROFILE_H264               = { 0x1b81be68, 0xa0c7, 0x11d3, { 0xb9, 0x84, 0x00, 0xc0, 0x4f, 0x2e, 0x73, 0xc5 } };
	static const GUID D3D12_VIDEO_DECODE_PROFILE_HEVC_MAIN          = { 0x5b11d51b, 0x2f4c, 0x4452, { 0xbc, 0xc3, 0x09, 0xf2, 0xa1, 0x16, 0x0c, 0xc0 } };
	static const GUID D3D12_VIDEO_DECODE_PROFILE_HEVC_MAIN10        = { 0x107af0e0, 0xef1a, 0x4d19, { 0xab, 0xa8, 0x67, 0xa1, 0x63, 0x07, 0x3d, 0x13 } };
	static const GUID D3D12_VIDEO_DECODE_PROFILE_VP9                = { 0x463707f8, 0xa1d0, 0x4585, { 0x87, 0x6d, 0x83, 0xaa, 0x6d, 0x60, 0xb8, 0x9e } };
	static const GUID D3D12_VIDEO_DECODE_PROFILE_VP9_10BIT_PROFILE2 = { 0xa4c749ef, 0x6ecf, 0x48aa, { 0x84, 0x48, 0x50, 0xa7, 0xa1, 0x16, 0x5f, 0xf7 } };

	template <uint32_t SizeT>
	static void zigZagToRaster(uint8_t* _list)
	{
		uint8_t raster[SizeT*SizeT];

		for (uint32_t ii = 0, xx = 0, yy = 0; ii < SizeT*SizeT; ++ii)
		{
			raster[yy*SizeT + xx] = _list[ii];

			const bool up = 0 == ( (xx + yy) & 1);
			uint32_t& along  = up ? xx : yy;
			uint32_t& across = up ? yy : xx;

			if (SizeT - 1 == along)
			{
				++across;
			}
			else
			{
				++along;
				across -= 0 != across ? 1 : 0;
			}
		}

		bx::memCopy(_list, raster, sizeof(raster) );
	}

	struct VideoDecoderD3D12
	{
		static constexpr uint32_t kNumDpbSlots         = 17;
		static constexpr uint32_t kBitstreamRingFrames = 8;
		static constexpr uint32_t kCopyRingSize        = 16;
		static constexpr uint32_t kNumConfigs          = 32;
		static constexpr uint32_t kConfigCbvStride     = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;

		struct ReorderedPicture
		{
			ID3D12Resource* texture;
			int32_t         displayOrder;
			int64_t         ptsUs;
			uint32_t        width;
			uint32_t        height;
			DXGI_FORMAT     format;
			uint32_t        config;
		};

		struct StreamConfig : VideoStreamDesc
		{
			GUID guid;
		};

		template <typename SequenceT>
		static void makeConfig(StreamConfig& _out, const SequenceT& _seq)
		{
			bx::memSet(&_out, 0, sizeof(_out) );
			getVideoStreamDesc(_out, _seq);

			switch (_out.codec)
			{
			case VideoCodec::H264: _out.guid = D3D12_VIDEO_DECODE_PROFILE_H264;                                                                      break;
			case VideoCodec::H265: _out.guid = 8 < _out.bitDepth ? D3D12_VIDEO_DECODE_PROFILE_HEVC_MAIN10        : D3D12_VIDEO_DECODE_PROFILE_HEVC_MAIN; break;
			case VideoCodec::AV1:  _out.guid = D3D12_VIDEO_DECODE_PROFILE_AV1_PROFILE0;                                                              break;
			default:               _out.guid = 8 < _out.bitDepth ? D3D12_VIDEO_DECODE_PROFILE_VP9_10BIT_PROFILE2 : D3D12_VIDEO_DECODE_PROFILE_VP9;       break;
			}
		}

		bool isCurrentConfig(const StreamConfig& _config) const
		{
			return true
				&& NULL != m_decoderHeap
				&& 0 == bx::memCmp(&_config, &m_streamConfig, sizeof(StreamConfig) )
				;
		}

		struct DpbState
		{
			D3D12_RESOURCE_STATES state;
		};

		VideoDecoderD3D12()
			: m_renderer(NULL)
			, m_videoDevice(NULL)
			, m_decoder(NULL)
			, m_decoderHeap(NULL)
			, m_videoQueue(NULL)
			, m_videoFence(NULL)
			, m_videoFenceValue(0)
			, m_videoControl(BX_COUNTOF(m_videoCmdAllocator) )
			, m_copyControl(BX_COUNTOF(m_copyCmdAllocator) )
			, m_bitstreamBuffer(NULL)
			, m_bitstreamMapped(NULL)
			, m_bitstreamCapacity(0)
			, m_bitstreamCursor(0)
			, m_yuvToRgbCbv(NULL)
			, m_yuvToRgbMapped(NULL)
			, m_config(0)
			, m_dpb(NULL)
			, m_dpbOutput(NULL)
			, m_numDpbOutputs(1)
			, m_referenceOnly(false)
			, m_dstWidth(0)
			, m_dstHeight(0)
			, m_numDpbSlots(kNumDpbSlots)
			, m_nextSlot(0)
			, m_currentSlot(0)
			, m_displayOrderNext(0)
			, m_displayedSlot(-1)
			, m_prevDisplayedSlot(-1)
			, m_statusReportFeedback(0)
			, m_initFlags(0)
			, m_cachedAuBytes(0)
			, m_codec(VideoCodec::H264)
			, m_decodeFormat(DXGI_FORMAT_NV12)
			, m_h264ReorderSlot(0)
			, m_h264FirstPicture(false)
		{
			bx::memSet(&m_h265, 0, sizeof(m_h265) );
			resetH264Dpb(m_h264Dpb);
			resetH265Dpb(m_h265Dpb);
			bx::memSet(&m_av1, 0, sizeof(m_av1) );
			bx::memSet(&m_vp9, 0, sizeof(m_vp9) );
			bx::memSet(&m_vp9Sequence, 0, sizeof(m_vp9Sequence) );

			bx::memSet(m_dpbState, 0, sizeof(m_dpbState) );
			bx::memSet(m_spsValid, 0, sizeof(m_spsValid) );
			bx::memSet(m_ppsValid, 0, sizeof(m_ppsValid) );
			bx::memSet(&m_picture,   0, sizeof(m_picture) );
			bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );

			for (uint32_t ii = 0; ii < kBitstreamRingFrames; ++ii)
			{
				m_videoCmdAllocator[ii] = NULL;
				m_videoCmdAllocatorFence[ii] = 0;
			}

			m_videoCmd = NULL;

			for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
			{
				m_copyCmdAllocator[ii] = NULL;
				m_copyFenceRing[ii] = 0;
			}

			m_copyCmdList        = NULL;
			m_copyFence      = NULL;
			m_copyFenceValue = 0;

			bx::memSet(m_slotLastCopyFence, 0, sizeof(m_slotLastCopyFence) );

			m_lastDpbOutputCopyFence = 0;

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				m_reorderPool[ii] =
				{
					.texture      = NULL,
					.displayOrder = -1,
					.ptsUs        = 0,
					.width        = 0,
					.height       = 0,
					.format       = DXGI_FORMAT_UNKNOWN,
					.config       = 0,
				};
			}
		}

		bool create(const VideoDecoderInit& _init, RendererContextD3D12* _renderer, uint16_t _width, uint16_t _height)
		{
			m_renderer = _renderer;
			m_initFlags     = _init.flags;
			m_cachedAuBytes = (0 != _init.cachedAuBytes) ? _init.cachedAuBytes : (4u << 20);
			m_auQueue.configure(m_cachedAuBytes, 0 != (m_initFlags & BGFX_VIDEO_DECODER_INIT_RETAIN) );

			if (VideoCodec::H264 != _init.codec
			&&  VideoCodec::H265 != _init.codec
			&&  VideoCodec::AV1  != _init.codec
			&&  VideoCodec::VP9  != _init.codec)
			{
				BX_TRACE("VideoDecoderD3D12: codec %d not yet supported on D3D12.", _init.codec);
				return false;
			}

			if (NULL == _init.parameterSets
			||  0    == _init.parameterSetsSize)
			{
				BX_TRACE("VideoDecoderD3D12: empty parameter sets.");
				return false;
			}

			m_codec = _init.codec;

			StreamConfig config;

			if (VideoCodec::H265 == m_codec)
			{
				parseH265ParameterSets(m_h265, _init.parameterSets, _init.parameterSetsSize);

				const h265::SPS* sps = NULL;

				for (uint32_t ii = 0; ii < kVideoMaxH265PpsCount && NULL == sps; ++ii)
				{
					if (isH265PictureDecodable(m_h265, int32_t(ii) ) )
					{
						sps = &m_h265.sps[m_h265.pps[ii].pps_seq_parameter_set_id];
					}
				}

				if (NULL == sps)
				{
					BX_TRACE("VideoDecoderD3D12: no decodable H.265 SPS/PPS in parameter sets (8 or 10-bit 4:2:0 only).");
					return false;
				}

				makeConfig(config, *sps);
			}
			else if (VideoCodec::AV1 == m_codec)
			{
				parseAv1ParameterSets(m_av1, _init.parameterSets, _init.parameterSetsSize);

				if (!m_av1.seqValid
				||  !isAv1SequenceDecodable(m_av1.seq) )
				{
					BX_TRACE("VideoDecoderD3D12: no decodable AV1 sequence header in parameter sets (8 or 10-bit 4:2:0 only).");
					return false;
				}

				makeConfig(config, m_av1.seq);
			}
			else if (VideoCodec::VP9 == m_codec)
			{
				if (!peekVp9Sequence(_init.parameterSets, _init.parameterSetsSize, m_vp9Sequence)
				||  !isVp9SequenceDecodable(m_vp9Sequence) )
				{
					BX_TRACE("VideoDecoderD3D12: no decodable VP9 key frame in parameter sets (8 or 10-bit 4:2:0 only).");
					return false;
				}

				makeConfig(config, m_vp9Sequence);
			}
			else
			{
				h264::SPS spsActive = {};
				h264::PPS ppsActive = {};
				if (!bgfx::parseParameterSets(m_spsArray, BX_COUNTOF(m_spsArray), m_ppsArray, BX_COUNTOF(m_ppsArray), spsActive, ppsActive, _init.parameterSets, _init.parameterSetsSize, m_spsValid, m_ppsValid) )
				{
					BX_TRACE("VideoDecoderD3D12: failed to parse SPS/PPS from parameter sets.");
					return false;
				}

				if (!isH264SpsDecodable(spsActive) )
				{
					BX_TRACE("VideoDecoderD3D12: only 8-bit 4:2:0 (NV12) is supported.");
					return false;
				}

				makeConfig(config, spsActive);
			}

			HRESULT hr = s_videoD3D12.device->QueryInterface(IID_ID3D12VideoDevice, (void**)&m_videoDevice);
			if (FAILED(hr)
			||  NULL == m_videoDevice)
			{
				BX_TRACE("VideoDecoderD3D12: ID3D12VideoDevice not available.");
				return false;
			}

			m_dstWidth  = _width;
			m_dstHeight = _height;

			D3D12_COMMAND_QUEUE_DESC queueDesc
			{
				.Type     = D3D12_COMMAND_LIST_TYPE_VIDEO_DECODE,
				.Priority = 0,
				.Flags    = D3D12_COMMAND_QUEUE_FLAG_NONE,
				.NodeMask = 0,
			};

			hr = s_videoD3D12.device->CreateCommandQueue(&queueDesc, IID_ID3D12CommandQueue, (void**)&m_videoQueue);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: video CreateCommandQueue failed (0x%08x).", hr);
				destroy();
				return false;
			}

			for (uint32_t ii = 0; ii < kBitstreamRingFrames; ++ii)
			{
				hr = s_videoD3D12.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_VIDEO_DECODE, IID_ID3D12CommandAllocator, (void**)&m_videoCmdAllocator[ii]);
				if (FAILED(hr) )
				{
					BX_TRACE("VideoDecoderD3D12: video CreateCommandAllocator failed (0x%08x).", hr);
					destroy();
					return false;
				}
			}

			hr = s_videoD3D12.device->CreateCommandList(0
				, D3D12_COMMAND_LIST_TYPE_VIDEO_DECODE
				, m_videoCmdAllocator[0]
				, NULL
				, IID_ID3D12VideoDecodeCommandList
				, (void**)&m_videoCmd
				);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: CreateCommandList(VIDEO_DECODE) failed (0x%08x).", hr);
				destroy();
				return false;
			}

			m_videoCmd->Close();

			hr = s_videoD3D12.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, (void**)&m_videoFence);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: CreateFence failed (0x%08x).", hr);
				destroy();
				return false;
			}

			for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
			{
				hr = s_videoD3D12.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, (void**)&m_copyCmdAllocator[ii]);
				if (FAILED(hr) )
				{
					BX_TRACE("VideoDecoderD3D12: copy CreateCommandAllocator failed (0x%08x).", hr);
					destroy();
					return false;
				}
			}

			hr = s_videoD3D12.device->CreateCommandList(0
				, D3D12_COMMAND_LIST_TYPE_DIRECT
				, m_copyCmdAllocator[0]
				, NULL
				, IID_ID3D12GraphicsCommandList
				, (void**)&m_copyCmdList
				);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: CreateCommandList(DIRECT) failed (0x%08x).", hr);
				destroy();
				return false;
			}

			m_copyCmdList->Close();

			hr = s_videoD3D12.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, (void**)&m_copyFence);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: copy CreateFence failed (0x%08x).", hr);
				destroy();
				return false;
			}

			for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
			{
				m_copyFenceRing[ii] = 0;
			}

			m_copyFenceValue = 0;
			m_videoControl.reset();
			m_copyControl.reset();
			bx::memSet(m_slotLastCopyFence, 0, sizeof(m_slotLastCopyFence) );

			{
				D3D12_RESOURCE_DESC desc
				{
					.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER,
					.Alignment        = 0,
					.Width            = kNumConfigs*kConfigCbvStride,
					.Height           = 1,
					.DepthOrArraySize = 1,
					.MipLevels        = 1,
					.Format           = DXGI_FORMAT_UNKNOWN,
					.SampleDesc       = { .Count = 1, .Quality = 0 },
					.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
					.Flags            = D3D12_RESOURCE_FLAG_NONE,
				};

				D3D12_HEAP_PROPERTIES heap
				{
					.Type                 = D3D12_HEAP_TYPE_UPLOAD,
					.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
					.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN,
					.CreationNodeMask     = 0,
					.VisibleNodeMask      = 0,
				};

				hr = s_videoD3D12.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_ID3D12Resource, (void**)&m_yuvToRgbCbv);

				if (FAILED(hr) )
				{
					BX_TRACE("VideoDecoderD3D12: YUV to RGB CBV create failed (0x%08x).", hr);
					destroy();
					return false;
				}

				const D3D12_RANGE readRange = { 0, 0 };
				hr = m_yuvToRgbCbv->Map(0, &readRange, (void**)&m_yuvToRgbMapped);

				if (FAILED(hr) )
				{
					BX_TRACE("VideoDecoderD3D12: YUV to RGB CBV map failed (0x%08x).", hr);
					destroy();
					return false;
				}
			}

			if (!configure(config) )
			{
				destroy();
				return false;
			}

			return true;
		}

		bool recreateDecoder()
		{
			waitForIdle();
			DX_RELEASE(m_decoder, 0);

			const HRESULT hr = m_videoDevice->CreateVideoDecoder(&m_decoderDesc, IID_ID3D12VideoDecoder, (void**)&m_decoder);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: CreateVideoDecoder failed (0x%08x).", hr);
				releaseDpb();
				bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );
				return false;
			}

			return true;
		}

		void waitForIdle()
		{
			if (NULL != m_videoFence
			&&  NULL != m_videoQueue)
			{
				const uint64_t fence = ++m_videoFenceValue;
				m_videoQueue->Signal(m_videoFence, fence);

				if (m_videoFence->GetCompletedValue() < fence)
				{
					HANDLE evt = CreateEventA(NULL, FALSE, FALSE, NULL);
					m_videoFence->SetEventOnCompletion(fence, evt);
					WaitForSingleObject(evt, INFINITE);
					CloseHandle(evt);
				}
			}

			if (NULL != m_copyFence
			&&  NULL != s_videoD3D12.commandQueue)
			{
				const uint64_t fence = ++m_copyFenceValue;
				s_videoD3D12.commandQueue->Signal(m_copyFence, fence);

				if (m_copyFence->GetCompletedValue() < fence)
				{
					HANDLE evt = CreateEventA(NULL, FALSE, FALSE, NULL);
					m_copyFence->SetEventOnCompletion(fence, evt);
					WaitForSingleObject(evt, INFINITE);
					CloseHandle(evt);
				}
			}
		}

		void releaseBitstreamBuffer()
		{
			if (NULL != m_bitstreamBuffer
			&&  NULL != m_bitstreamMapped)
			{
				D3D12_RANGE noWrite = { 0, 0 };
				m_bitstreamBuffer->Unmap(0, &noWrite);
			}

			m_bitstreamMapped   = NULL;
			m_bitstreamCapacity = 0;
			m_bitstreamCursor   = 0;
			DX_RELEASE(m_bitstreamBuffer, 0);
		}

		bool createBitstreamBuffer(uint64_t _capacity)
		{
			D3D12_RESOURCE_DESC desc
			{
				.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER,
				.Alignment        = 0,
				.Width            = _capacity,
				.Height           = 1,
				.DepthOrArraySize = 1,
				.MipLevels        = 1,
				.Format           = DXGI_FORMAT_UNKNOWN,
				.SampleDesc       = { .Count = 1, .Quality = 0 },
				.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
				.Flags            = D3D12_RESOURCE_FLAG_NONE,
			};

			D3D12_HEAP_PROPERTIES heap
			{
				.Type                 = D3D12_HEAP_TYPE_UPLOAD,
				.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
				.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN,
				.CreationNodeMask     = 0,
				.VisibleNodeMask      = 0,
			};

			HRESULT hr = s_videoD3D12.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_ID3D12Resource, (void**)&m_bitstreamBuffer);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: bitstream buffer create failed (0x%08x).", hr);
				return false;
			}

			D3D12_RANGE noRead = { 0, 0 };
			hr = m_bitstreamBuffer->Map(0, &noRead, (void**)&m_bitstreamMapped);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: bitstream Map failed (0x%08x).", hr);
				m_bitstreamMapped = NULL;
				DX_RELEASE(m_bitstreamBuffer, 0);
				return false;
			}

			m_bitstreamCapacity = _capacity;
			m_bitstreamCursor   = 0;

			return true;
		}

		void releaseDpb()
		{
			DX_RELEASE(m_dpbOutput, 0);
			DX_RELEASE(m_dpb, 0);
			DX_RELEASE(m_decoderHeap, 0);
		}

		bool configure(const StreamConfig& _config)
		{
			if (isCurrentConfig(_config) )
			{
				return true;
			}

			const DXGI_FORMAT decodeFormat = 8 < _config.bitDepth ? DXGI_FORMAT_P010 : DXGI_FORMAT_NV12;

			const bool keepDpb = true
				&& NULL != m_decoderHeap
				&& 0 == bx::memCmp(&_config.guid, &m_streamConfig.guid, sizeof(GUID) )
				&& _config.codedWidth  == m_streamConfig.codedWidth
				&& _config.codedHeight == m_streamConfig.codedHeight
				&& _config.numDpbSlots == m_streamConfig.numDpbSlots
				&& _config.bitDepth    == m_streamConfig.bitDepth
				&& _config.interlaced  == m_streamConfig.interlaced
				;

			if (!keepDpb)
			{
				waitForIdle();
				releaseDpb();

				if (NULL != m_decoder
				&&  (0 != bx::memCmp(&_config.guid, &m_streamConfig.guid, sizeof(GUID) ) || _config.interlaced != m_streamConfig.interlaced) )
				{
					DX_RELEASE(m_decoder, 0);
				}

				bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );

				D3D12_VIDEO_DECODER_DESC decoderDesc
				{
					.NodeMask      = 0,
					.Configuration =
					{
						.DecodeProfile       = _config.guid,
						.BitstreamEncryption = {},
						.InterlaceType       = _config.interlaced
							? D3D12_VIDEO_FRAME_CODED_INTERLACE_TYPE_FIELD_BASED
							: D3D12_VIDEO_FRAME_CODED_INTERLACE_TYPE_NONE
							,
					},
				};

				D3D12_FEATURE_DATA_VIDEO_DECODE_SUPPORT decodeSupport
				{
					.NodeIndex          = 0,
					.Configuration      = decoderDesc.Configuration,
					.Width              = _config.codedWidth,
					.Height             = _config.codedHeight,
					.DecodeFormat       = decodeFormat,
					.FrameRate          = { 0, 1 },
					.BitRate            = 0,
					.SupportFlags       = D3D12_VIDEO_DECODE_SUPPORT_FLAG_NONE,
					.ConfigurationFlags = D3D12_VIDEO_DECODE_CONFIGURATION_FLAG_NONE,
					.DecodeTier         = D3D12_VIDEO_DECODE_TIER_NOT_SUPPORTED,
				};

				HRESULT hr = m_videoDevice->CheckFeatureSupport(D3D12_FEATURE_VIDEO_DECODE_SUPPORT, &decodeSupport, sizeof(decodeSupport) );

				if (_config.interlaced
				&&  (FAILED(hr) || 0 == (decodeSupport.SupportFlags & D3D12_VIDEO_DECODE_SUPPORT_FLAG_SUPPORTED) ) )
				{
					BX_TRACE("VideoDecoderD3D12: field based decoding isn't reported as supported.");
					decoderDesc.Configuration.InterlaceType = D3D12_VIDEO_FRAME_CODED_INTERLACE_TYPE_NONE;
					decodeSupport.Configuration             = decoderDesc.Configuration;
					hr = m_videoDevice->CheckFeatureSupport(D3D12_FEATURE_VIDEO_DECODE_SUPPORT, &decodeSupport, sizeof(decodeSupport) );
				}

				if (FAILED(hr)
				||  0 == (decodeSupport.SupportFlags & D3D12_VIDEO_DECODE_SUPPORT_FLAG_SUPPORTED)
				||  decodeSupport.DecodeTier < D3D12_VIDEO_DECODE_TIER_1)
				{
					BX_TRACE("VideoDecoderD3D12: %s %d-bit %dx%d not supported by hardware (tier=%d, hr=0x%08x)."
						, getVideoCodecName(m_codec)
						, _config.bitDepth
						, _config.codedWidth
						, _config.codedHeight
						, decodeSupport.DecodeTier
						, hr
						);
					return false;
				}

				m_referenceOnly = false
					|| 0 != (decodeSupport.ConfigurationFlags & D3D12_VIDEO_DECODE_CONFIGURATION_FLAG_REFERENCE_ONLY_ALLOCATIONS_REQUIRED)
					|| BGFX_PCI_ID_INTEL == s_videoD3D12.vendorId
					;

				const uint32_t alignment = 0 != (decodeSupport.ConfigurationFlags & D3D12_VIDEO_DECODE_CONFIGURATION_FLAG_HEIGHT_ALIGNMENT_MULTIPLE_32_REQUIRED)
					? 32
					: 1
					;

				const uint32_t dpbAlignment = VideoCodec::H264 == m_codec ? alignment : 128;
				const uint32_t dpbWidth     = bx::strideAlign(_config.codedWidth,  dpbAlignment);
				const uint32_t dpbHeight    = bx::strideAlign(_config.codedHeight, dpbAlignment);

				D3D12_VIDEO_DECODER_HEAP_DESC heapDesc
				{
					.NodeMask                    = 0,
					.Configuration               = decoderDesc.Configuration,
					.DecodeWidth                 = dpbWidth,
					.DecodeHeight                = dpbHeight,
					.Format                      = decodeFormat,
					.FrameRate                   = { 0, 1 },
					.BitRate                     = 0,
					.MaxDecodePictureBufferCount = _config.numDpbSlots,
				};
				hr = m_videoDevice->CreateVideoDecoderHeap(&heapDesc, IID_ID3D12VideoDecoderHeap, (void**)&m_decoderHeap);

				if (FAILED(hr) )
				{
					BX_TRACE("VideoDecoderD3D12: CreateVideoDecoderHeap failed (0x%08x).", hr);
					releaseDpb();
					return false;
				}

				if (NULL == m_decoder)
				{
					m_decoderDesc = decoderDesc;
					hr = m_videoDevice->CreateVideoDecoder(&decoderDesc, IID_ID3D12VideoDecoder, (void**)&m_decoder);

					if (FAILED(hr) )
					{
						BX_TRACE("VideoDecoderD3D12: CreateVideoDecoder failed (0x%08x).", hr);
						releaseDpb();
						return false;
					}
				}

				D3D12_RESOURCE_DESC desc
				{
					.Dimension        = D3D12_RESOURCE_DIMENSION_TEXTURE2D,
					.Alignment        = 0,
					.Width            = dpbWidth,
					.Height           = dpbHeight,
					.DepthOrArraySize = uint16_t(_config.numDpbSlots),
					.MipLevels        = 1,
					.Format           = decodeFormat,
					.SampleDesc       = { .Count = 1, .Quality = 0 },
					.Layout           = D3D12_TEXTURE_LAYOUT_UNKNOWN,
					.Flags            = m_referenceOnly
						? (D3D12_RESOURCE_FLAG_VIDEO_DECODE_REFERENCE_ONLY | D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE)
						: D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS
						,
				};

				D3D12_HEAP_PROPERTIES heap
				{
					.Type                 = D3D12_HEAP_TYPE_DEFAULT,
					.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
					.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN,
					.CreationNodeMask     = 0,
					.VisibleNodeMask      = 0,
				};

				hr = s_videoD3D12.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, NULL, IID_ID3D12Resource, (void**)&m_dpb);

				if (FAILED(hr) )
				{
					BX_TRACE("VideoDecoderD3D12: DPB texture create failed (0x%08x).", hr);
					releaseDpb();
					return false;
				}

				if (m_referenceOnly)
				{
					m_numDpbOutputs = (VideoCodec::AV1 == m_codec || VideoCodec::VP9 == m_codec) ? _config.numDpbSlots : 1;

					desc.DepthOrArraySize = uint16_t(m_numDpbOutputs);
					desc.Flags = D3D12_RESOURCE_FLAG_NONE;
					hr = s_videoD3D12.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, NULL, IID_ID3D12Resource, (void**)&m_dpbOutput);

					if (FAILED(hr) )
					{
						BX_TRACE("VideoDecoderD3D12: DPB output texture create failed (0x%08x).", hr);
						releaseDpb();
						return false;
					}
				}

				const uint64_t bitstreamCapacity = bx::alignUp<uint64_t>(
					  uint64_t(bx::max<uint32_t>(2u*1024u*1024u, _config.codedWidth*_config.codedHeight) )*kBitstreamRingFrames
					, D3D12_VIDEO_DECODE_MIN_BITSTREAM_OFFSET_ALIGNMENT
					);

				if (bitstreamCapacity > m_bitstreamCapacity)
				{
					releaseBitstreamBuffer();

					if (!createBitstreamBuffer(bitstreamCapacity) )
					{
						releaseDpb();
						return false;
					}
				}

				for (uint32_t ii = 0; ii < kNumDpbSlots; ++ii)
				{
					m_dpbState[ii] = { .state = D3D12_RESOURCE_STATE_COMMON };
				}

				bx::memSet(m_slotLastCopyFence, 0, sizeof(m_slotLastCopyFence) );
				m_lastDpbOutputCopyFence = 0;
				m_nextSlot      = 0;
				m_currentSlot   = 0;
				resetH264Dpb(m_h264Dpb);
				clearH265References(m_h265Dpb);
				resetAv1References(m_av1);
				resetVp9References(m_vp9);
			}

			bx::memCopy(&m_streamConfig, &_config, sizeof(StreamConfig) );
			m_numDpbSlots  = _config.numDpbSlots;
			m_picture      = _config.picture;
			m_decodeFormat = decodeFormat;

			m_config = (m_config + 1) % kNumConfigs;
			bx::memCopy(&m_yuvToRgbMapped[m_config*kConfigCbvStride], _config.yuvToRgb, sizeof(_config.yuvToRgb) );

			BX_TRACE("VideoDecoderD3D12: %s %d-bit decoder ready, coded %dx%d, picture %dx%d, dst %dx%d, %s DPB."
				, getVideoCodecName(m_codec)
				, _config.bitDepth
				, _config.codedWidth, _config.codedHeight
				, m_picture.width, m_picture.height
				, m_dstWidth, m_dstHeight
				, m_referenceOnly ? "reference-only" : "shared"
				);

			return true;
		}

		void destroy()
		{
			waitForIdle();

			DX_RELEASE(m_videoCmd, 0);
			DX_RELEASE(m_copyCmdList, 0);

			for (uint32_t ii = 0; ii < kBitstreamRingFrames; ++ii)
			{
				if (NULL != m_videoCmdAllocator[ii])
				{
					m_videoCmdAllocator[ii]->Reset();
				}
			}

			for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
			{
				if (NULL != m_copyCmdAllocator[ii])
				{
					m_copyCmdAllocator[ii]->Reset();
				}
			}

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				if (NULL != m_reorderPool[ii].texture)
				{
					videoReleaseResource(m_renderer, m_reorderPool[ii].texture);
					m_reorderPool[ii].texture = NULL;
				}

				m_reorderPool[ii].displayOrder = -1;
			}

			releaseBitstreamBuffer();
			releaseDpb();

			if (NULL != m_yuvToRgbCbv
			&&  NULL != m_yuvToRgbMapped)
			{
				m_yuvToRgbCbv->Unmap(0, NULL);
				m_yuvToRgbMapped = NULL;
			}

			DX_RELEASE(m_yuvToRgbCbv, 0);

			for (uint32_t ii = 0; ii < kBitstreamRingFrames; ++ii)
			{
				DX_RELEASE(m_videoCmdAllocator[ii], 0);
			}

			for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
			{
				DX_RELEASE(m_copyCmdAllocator[ii], 0);
			}

			DX_RELEASE(m_copyFence, 0);
			DX_RELEASE(m_videoFence, 0);
			DX_RELEASE(m_videoQueue, 0);
			DX_RELEASE(m_decoder, 0);

			DX_RELEASE_I(m_videoDevice);
		}

		bool decode(const VideoDecoderFrame& _frame, TextureD3D12& _dst)
		{
			if (NULL == m_videoQueue
			||  FAILED(s_videoD3D12.device->GetDeviceRemovedReason() ) )
			{
				return false;
			}

			if (0 != (_frame.flags & BGFX_VIDEO_DECODE_FRAME_SET) )
			{
				resetForSet();
			}

			if (NULL != _frame.bitstream && 0 != _frame.numAus)
			{
				const uint8_t* bs = _frame.bitstream;
				for (uint32_t ii = 0; ii < _frame.numAus; ++ii)
				{
					const uint32_t auSize = _frame.aus[ii].size;
					m_auQueue.enqueue(bs, auSize, _frame.aus[ii].ptsUs, peekAuIsKey(m_codec, bs, auSize) );
					bs += auSize;
				}
			}

			while (!m_auQueue.empty()
			&&     bgfx::hasReorderSpace(m_reorderPool, kVideoMaxReorderInFlight) )
			{
				const bgfx::PendingAU& au = m_auQueue.front();
				decodeOneAU(au.data.getPtr(), au.data.getCount(), au.ptsUs);
				m_auQueue.pop();
			}

			m_auQueue.compact();

			if (0 == _frame.numAus
			&&  0 == (_frame.flags & BGFX_VIDEO_DECODE_FRAME_NO_BLIT) )
			{
				int64_t adjustedClock = _frame.presentationTimeUs;

				if (0 != (_frame.flags & BGFX_VIDEO_DECODE_FRAME_LOOP)
				&&  m_auQueue.isRetaining()
				&&  m_auQueue.minPts() < m_auQueue.maxPts() )
				{
					adjustedClock = bgfx::applyLoopWrap(adjustedClock, m_auQueue.minPts(), m_auQueue.maxPts(), m_auQueue.size() );

					const bool poolCovers = bgfx::reorderPoolCovers(m_auQueue, m_reorderPool, kVideoMaxReorderInFlight, adjustedClock);
					const bool forwardCanCatchUp = true
						&& !m_auQueue.empty()
						&& m_auQueue.front().ptsUs <= adjustedClock + 500000
						;

					if (!poolCovers
					&&  !forwardCanCatchUp)
					{
						bgfx::faultInFromCache(
							  m_auQueue
							, adjustedClock
							, [this]() { resetForSet(); }
							, [this](const uint8_t* _bs, uint32_t _bsSize, int64_t _pts)
							  {
								  decodeOneAU(_bs, _bsSize, _pts);
							  }
							, m_reorderPool
							, kVideoMaxReorderInFlight
							);
					}
				}

				pickDisplaySlotForTime(adjustedClock, _dst);
			}

			return true;
		}

		void resetForSet()
		{
			if (m_auQueue.isRetaining() )
			{
				m_auQueue.rewindTo(m_auQueue.size() );
			}
			else
			{
				m_auQueue.clear();
			}

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				m_reorderPool[ii].displayOrder = -1;
				m_reorderPool[ii].ptsUs        = 0;
			}

			m_displayedSlot     = -1;
			m_prevDisplayedSlot = -1;
			m_displayOrderNext  = 0;
			m_nextSlot          = 0;
			m_currentSlot       = 0;

			resetH264Dpb(m_h264Dpb);
			resetH265Dpb(m_h265Dpb);

			resetAv1References(m_av1);
			resetVp9References(m_vp9);

			m_h264FirstPicture = true;
		}

		bool decodeOneAU(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			if (VideoCodec::H265 == m_codec)
			{
				return decodeOneAuH265(_bitstream, _bitstreamSize, _ptsUs);
			}

			if (VideoCodec::AV1 == m_codec)
			{
				return decodeOneAuFrames(m_av1, m_av1Frame, _bitstream, _bitstreamSize, _ptsUs);
			}

			if (VideoCodec::VP9 == m_codec)
			{
				return decodeOneAuVp9(_bitstream, _bitstreamSize, _ptsUs);
			}

			return decodeOneAuH264(_bitstream, _bitstreamSize, _ptsUs);
		}

		bool decodeOneAuH264(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			uint32_t offset  = 0;
			bool     decoded = false;

			while (parseH264Picture(m_h264Picture, m_spsArray, m_ppsArray, m_spsValid, m_ppsValid, _bitstream, _bitstreamSize, offset)
			&&     decodePictureH264(_bitstream, _ptsUs) )
			{
				decoded = true;
			}

			return decoded;
		}

		bool decodePictureH264(const uint8_t* _bitstream, int64_t _ptsUs)
		{
			const H264Picture& pic = m_h264Picture;

			const h264::PPS& pps = m_ppsArray[pic.sh.pic_parameter_set_id];
			const h264::SPS& sps = m_spsArray[pps.seq_parameter_set_id];

			StreamConfig config;
			makeConfig(config, sps);

			if (!isCurrentConfig(config)
			&&  (!pic.isIdr || !isH264SpsDecodable(sps) || !configure(config) ) )
			{
				BX_TRACE("VideoDecoderD3D12: H.264 picture's SPS doesn't match the decoder's.");
				return false;
			}

			if (m_h264FirstPicture
			&&  !pic.isIdr
			&&  !recreateDecoder() )
			{
				return false;
			}

			m_h264FirstPicture = false;

			if (!beginH264Picture(m_h264Dpb, sps, pic, m_nextSlot, m_numDpbSlots, [](uint32_t){ return false; }) )
			{
				BX_TRACE("VideoDecoderD3D12: H.264 DPB has no free slot.");
				return false;
			}

			m_currentSlot = m_h264Dpb.current.slot;

			if (!m_h264Dpb.secondField
			||  -1 == m_reorderPool[m_h264ReorderSlot].displayOrder)
			{
				m_h264ReorderSlot = pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs);
			}

			DxvaH264Picture& dxva = m_h264Dxva;
			fillDxvaH264Picture(dxva, sps, pps, pic, m_h264Dpb, ++m_statusReportFeedback);

			// AMD reads H.264 scaling lists in raster order.
			if (BGFX_PCI_ID_AMD == s_videoD3D12.vendorId)
			{
				for (uint32_t ii = 0; ii < BX_COUNTOF(dxva.qm.bScalingLists4x4); ++ii)
				{
					zigZagToRaster<4>(dxva.qm.bScalingLists4x4[ii]);
				}

				for (uint32_t ii = 0; ii < BX_COUNTOF(dxva.qm.bScalingLists8x8); ++ii)
				{
					zigZagToRaster<8>(dxva.qm.bScalingLists8x8[ii]);
				}
			}

			const D3D12_VIDEO_DECODE_FRAME_ARGUMENT args[] =
			{
				{ .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_PICTURE_PARAMETERS,          .Size = sizeof(dxva.pp), .pData = &dxva.pp },
				{ .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_INVERSE_QUANTIZATION_MATRIX, .Size = sizeof(dxva.qm), .pData = &dxva.qm },
				{
					.Type  = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_SLICE_CONTROL,
					.Size  = UINT(sizeof(DXVA_Slice_H264_Short)*pic.numSlices),
					.pData = m_h264SliceCtl,
				},
			};

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaBitstream(_dst, m_h264SliceCtl, pic, _bitstream);
			};

			if (!decodePicture(args, BX_COUNTOF(args), getDxvaBitstreamSize(pic), buildBitstream, dxva.refSlots, dxva.numRefs, int32_t(m_h264ReorderSlot) ) )
			{
				return false;
			}

			endH264Picture(m_h264Dpb, sps, pic, m_numDpbSlots);

			return true;
		}

		bool decodeOneAuH265(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			H265Picture& pic = m_h265Picture;

			if (!parseH265Picture(pic, m_h265Dpb, m_h265, _bitstream, _bitstreamSize) )
			{
				return false;
			}

			const h265::PPS& pps = m_h265.pps[pic.sh.slice_pic_parameter_set_id];
			const h265::SPS& sps = m_h265.sps[pps.pps_seq_parameter_set_id];

			StreamConfig config;
			makeConfig(config, sps);

			if (!isCurrentConfig(config)
			&&  (!pic.newSequence || !configure(config) ) )
			{
				BX_TRACE("VideoDecoderD3D12: H.265 picture's SPS doesn't match the decoder's.");
				return false;
			}

			H265RefPicSet rps;
			int32_t  poc;
			uint32_t slot;

			if (!beginH265Picture(m_h265Dpb, rps, poc, slot, sps, pic, m_nextSlot, m_numDpbSlots) )
			{
				return false;
			}

			m_currentSlot = slot;
			m_nextSlot    = (slot + 1) % m_numDpbSlots;

			int32_t reorderSlot = -1;

			if (0 != pic.sh.pic_output_flag)
			{
				reorderSlot = int32_t(pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs) );
			}

			DxvaHevcPicture& dxva = m_h265Dxva;
			fillDxvaHevcPicture(dxva, sps, pps, pic, poc, m_currentSlot, m_h265Dpb, m_numDpbSlots, rps, ++m_statusReportFeedback);

			D3D12_VIDEO_DECODE_FRAME_ARGUMENT args[3];
			uint32_t numArgs = 0;

			args[numArgs++] = { .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_PICTURE_PARAMETERS, .Size = sizeof(dxva.pp), .pData = &dxva.pp };

			if (dxva.hasQm)
			{
				args[numArgs++] = { .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_INVERSE_QUANTIZATION_MATRIX, .Size = sizeof(dxva.qm), .pData = &dxva.qm };
			}

			args[numArgs++] =
			{
				.Type  = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_SLICE_CONTROL,
				.Size  = UINT(sizeof(DXVA_Slice_HEVC_Short)*pic.numSlices),
				.pData = m_h265SliceCtl,
			};

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaBitstream(_dst, m_h265SliceCtl, pic, _bitstream);
			};

			if (!decodePicture(args, numArgs, getDxvaBitstreamSize(pic), buildBitstream, dxva.refSlots, dxva.numRefs, reorderSlot) )
			{
				return false;
			}

			endH265Picture(m_h265Dpb, m_currentSlot, poc);

			return true;
		}

		template <typename StreamT, typename FrameT>
		bool decodeOneAuFrames(StreamT& _stream, FrameT& _frame, const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			int32_t reorderSlot = -1;

			decodeAccessUnit(_stream, _frame, _bitstream, _bitstreamSize, m_currentSlot
				, [&](const FrameT& _decodeFrame)
				{
					return false
						|| 0 != _decodeFrame.fh.show_existing_frame
						|| decodeFrame(_decodeFrame, _bitstream)
						;
				}
				, [&](const VideoPictureRect& _picture)
				{
					if (0 > reorderSlot)
					{
						reorderSlot = int32_t(pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs) );
					}

					m_picture = _picture;
					copyToReorder(uint32_t(reorderSlot), m_videoFenceValue);
				});

			return 0 <= reorderSlot;
		}

		bool decodeFrame(const Av1Frame& _frame, const uint8_t* _bitstream)
		{
			const av1::FrameHeader& fh = _frame.fh;

			StreamConfig config;
			makeConfig(config, m_av1.seq);

			const bool newSequence = av1::FRAME_TYPE_KEY == fh.frame_type && 0 != fh.show_frame;

			if (!isCurrentConfig(config)
			&&  (!newSequence || !isAv1SequenceDecodable(m_av1.seq) || !configure(config) ) )
			{
				BX_TRACE("VideoDecoderD3D12: AV1 frame's sequence header doesn't match the decoder's.");
				return false;
			}

			const uint32_t slot = pickFreeDpbSlot(m_av1, m_nextSlot, m_numDpbSlots);

			if (UINT32_MAX == slot)
			{
				BX_TRACE("VideoDecoderD3D12: AV1 DPB has no free slot.");
				return false;
			}

			m_currentSlot = slot;
			m_nextSlot    = (slot + 1) % m_numDpbSlots;

			DxvaAv1Picture& dxva = m_av1Dxva;
			fillDxvaAv1Picture(dxva, m_av1, _frame, m_currentSlot);

			const D3D12_VIDEO_DECODE_FRAME_ARGUMENT args[] =
			{
				{ .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_PICTURE_PARAMETERS, .Size = sizeof(dxva.pp),                             .pData = &dxva.pp   },
				{ .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_SLICE_CONTROL,      .Size = UINT(sizeof(DXVA_Tile_AV1)*_frame.numTiles), .pData = dxva.tiles },
			};

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaAv1Bitstream(_dst, dxva.tiles, _frame, _bitstream);
			};

			return decodePicture(args, BX_COUNTOF(args), getDxvaAv1BitstreamSize(_frame), buildBitstream, dxva.refSlots, dxva.numRefs, -1);
		}

		bool decodeOneAuVp9(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			Vp9Sequence seq;

			if (peekVp9Sequence(_bitstream, _bitstreamSize, seq) )
			{
				StreamConfig config;
				makeConfig(config, seq);

				if (!isCurrentConfig(config)
				&&  (!isVp9SequenceDecodable(seq) || !configure(config) ) )
				{
					BX_TRACE("VideoDecoderD3D12: VP9 key frame isn't decodable.");
					bx::memSet(&m_vp9Sequence, 0, sizeof(m_vp9Sequence) );
					return false;
				}

				m_vp9Sequence = seq;
			}

			Vp9Frame frame;
			return decodeOneAuFrames(m_vp9, frame, _bitstream, _bitstreamSize, _ptsUs);
		}

		bool decodeFrame(const Vp9Frame& _frame, const uint8_t* _bitstream)
		{
			if (!isVp9FrameDecodable(_frame.fh, m_vp9Sequence) )
			{
				BX_TRACE("VideoDecoderD3D12: VP9 frame doesn't match the key frame the decoder was configured with.");
				return false;
			}

			const uint32_t slot = pickFreeDpbSlot(m_vp9, m_nextSlot, m_numDpbSlots);

			if (UINT32_MAX == slot)
			{
				BX_TRACE("VideoDecoderD3D12: VP9 DPB has no free slot.");
				return false;
			}

			m_currentSlot = slot;
			m_nextSlot    = (slot + 1) % m_numDpbSlots;

			DxvaVp9Picture dxva;
			fillDxvaVp9Picture(dxva, m_vp9, _frame, m_currentSlot, ++m_statusReportFeedback);

			const D3D12_VIDEO_DECODE_FRAME_ARGUMENT args[] =
			{
				{ .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_PICTURE_PARAMETERS, .Size = sizeof(dxva.pp),       .pData = &dxva.pp       },
				{ .Type = D3D12_VIDEO_DECODE_ARGUMENT_TYPE_SLICE_CONTROL,      .Size = sizeof(dxva.sliceCtl), .pData = &dxva.sliceCtl },
			};

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaVp9Bitstream(_dst, _frame, _bitstream);
			};

			return decodePicture(args, BX_COUNTOF(args), getDxvaVp9BitstreamSize(_frame), buildBitstream, dxva.refSlots, dxva.numRefs, -1);
		}

		uint32_t getDpbOutputSlot() const
		{
			return 1 < m_numDpbOutputs ? m_currentSlot : 0;
		}

		template <typename BuildFn>
		bool decodePicture(
			  const D3D12_VIDEO_DECODE_FRAME_ARGUMENT* _args
			, uint32_t       _numArgs
			, uint32_t       _bitstreamSize
			, const BuildFn& _buildBitstream
			, const uint8_t* _refSlots
			, uint32_t       _numRefs
			, int32_t        _reorderSlot
			)
		{
			while (0 == m_videoControl.reserve(1) )
			{
				const uint32_t readIdx = m_videoControl.m_read;
				const uint64_t waitFence = m_videoCmdAllocatorFence[readIdx];
				if (waitFence > m_videoFence->GetCompletedValue() )
				{
					HANDLE evt = CreateEventA(NULL, FALSE, FALSE, NULL);
					m_videoFence->SetEventOnCompletion(waitFence, evt);
					WaitForSingleObject(evt, INFINITE);
					CloseHandle(evt);
				}
				m_videoControl.consume(1);
			}

			const uint32_t allocIdx = m_videoControl.m_current;

			const uint32_t alignedSize = bx::alignUp<uint32_t>(_bitstreamSize, D3D12_VIDEO_DECODE_MIN_BITSTREAM_OFFSET_ALIGNMENT);

			if (alignedSize > m_bitstreamCapacity)
			{
				BX_TRACE("VideoDecoderD3D12: access unit of %u bytes doesn't fit the bitstream buffer.", _bitstreamSize);
				return false;
			}

			if (m_bitstreamCursor + alignedSize > m_bitstreamCapacity)
			{
				m_bitstreamCursor = 0;
			}

			const uint64_t bitstreamOffset = m_bitstreamCursor;
			_buildBitstream(m_bitstreamMapped + bitstreamOffset);
			m_bitstreamCursor += alignedSize;

			HRESULT hr = m_videoCmdAllocator[allocIdx]->Reset();
			BX_WARN(SUCCEEDED(hr), "VideoDecoderD3D12: video allocator Reset failed (0x%08x).", hr);

			if (SUCCEEDED(hr) )
			{
				hr = m_videoCmd->Reset(m_videoCmdAllocator[allocIdx]);
				BX_WARN(SUCCEEDED(hr), "VideoDecoderD3D12: video cmdlist Reset failed (0x%08x).", hr);
			}

			if (FAILED(hr) )
			{
				return false;
			}

			if (m_dpbState[m_currentSlot].state != D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE)
			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = m_dpb,
							.Subresource = m_currentSlot,
							.StateBefore = m_dpbState[m_currentSlot].state,
							.StateAfter  = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE,
						},
					},
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = m_dpb,
							.Subresource = m_numDpbSlots + m_currentSlot,
							.StateBefore = m_dpbState[m_currentSlot].state,
							.StateAfter  = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE,
						},
					},
				};
				m_videoCmd->ResourceBarrier(BX_COUNTOF(barriers), barriers);
				m_dpbState[m_currentSlot].state = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE;
			}

			if (m_referenceOnly)
			{
				D3D12_RESOURCE_BARRIER barrier
				{
					.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
					.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
					.Transition =
					{
						.pResource   = m_dpbOutput,
						.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
						.StateBefore = D3D12_RESOURCE_STATE_COMMON,
						.StateAfter  = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE,
					},
				};
				m_videoCmd->ResourceBarrier(1, &barrier);
			}

			ID3D12Resource* refFrames[kNumDpbSlots]      = {};
			UINT            refSubresources[kNumDpbSlots] = {};
			refFrames[m_currentSlot]       = m_dpb;
			refSubresources[m_currentSlot] = UINT(m_currentSlot);
			D3D12_RESOURCE_BARRIER referenceBarriers[2 * kNumDpbSlots];
			uint32_t numReferenceBarriers = 0;
			for (uint32_t ii = 0; ii < _numRefs; ++ii)
			{
				const uint32_t refSlot = _refSlots[ii];
				refFrames[refSlot]       = m_dpb;
				refSubresources[refSlot] = UINT(refSlot);
				for (uint32_t plane = 0; plane < 2; ++plane)
				{
					referenceBarriers[numReferenceBarriers++] =
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = m_dpb,
							.Subresource = plane * m_numDpbSlots + refSlot,
							.StateBefore = m_dpbState[refSlot].state,
							.StateAfter  = D3D12_RESOURCE_STATE_VIDEO_DECODE_READ,
						},
					};
				}
			}

			D3D12_VIDEO_DECODE_INPUT_STREAM_ARGUMENTS input
			{
				.NumFrameArguments = _numArgs,
				.FrameArguments    = {},
				.ReferenceFrames   =
				{
					.NumTexture2Ds = m_numDpbSlots,
					.ppTexture2Ds  = refFrames,
					.pSubresources = refSubresources,
					.ppHeaps       = NULL,
				},
				.CompressedBitstream =
				{
					.pBuffer = m_bitstreamBuffer,
					.Offset  = bitstreamOffset,
					.Size    = _bitstreamSize,
				},
				.pHeap = m_decoderHeap,
			};

			for (uint32_t ii = 0; ii < _numArgs; ++ii)
			{
				input.FrameArguments[ii] = _args[ii];
			}

			D3D12_VIDEO_DECODE_OUTPUT_STREAM_ARGUMENTS output = m_referenceOnly
				? D3D12_VIDEO_DECODE_OUTPUT_STREAM_ARGUMENTS
				{
					.pOutputTexture2D    = m_dpbOutput,
					.OutputSubresource   = getDpbOutputSlot(),
					.ConversionArguments =
					{
						.Enable               = TRUE,
						.pReferenceTexture2D  = m_dpb,
						.ReferenceSubresource = m_currentSlot,
						.OutputColorSpace     = DXGI_COLOR_SPACE_YCBCR_STUDIO_G22_LEFT_P709,
						.DecodeColorSpace     = DXGI_COLOR_SPACE_YCBCR_STUDIO_G22_LEFT_P709,
					},
				}
				: D3D12_VIDEO_DECODE_OUTPUT_STREAM_ARGUMENTS
				{
					.pOutputTexture2D    = m_dpb,
					.OutputSubresource   = m_currentSlot,
					.ConversionArguments = {},
				}
				;

			if (numReferenceBarriers > 0)
			{
				m_videoCmd->ResourceBarrier(numReferenceBarriers, referenceBarriers);
			}
			if (FAILED(s_videoD3D12.device->GetDeviceRemovedReason() ) )
			{
				m_videoCmd->Close();
				return false;
			}

			m_videoCmd->DecodeFrame(m_decoder, &output, &input);
			if (numReferenceBarriers > 0)
			{
				for (uint32_t ii = 0; ii < numReferenceBarriers; ++ii)
				{
					const D3D12_RESOURCE_STATES previousState = referenceBarriers[ii].Transition.StateBefore;
					referenceBarriers[ii].Transition.StateBefore = referenceBarriers[ii].Transition.StateAfter;
					referenceBarriers[ii].Transition.StateAfter = previousState;
				}
				m_videoCmd->ResourceBarrier(numReferenceBarriers, referenceBarriers);
			}

			if (m_referenceOnly)
			{
				D3D12_RESOURCE_BARRIER barrier
				{
					.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
					.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
					.Transition =
					{
						.pResource   = m_dpbOutput,
						.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
						.StateBefore = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE,
						.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
					},
				};
				m_videoCmd->ResourceBarrier(1, &barrier);
			}

			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = m_dpb,
							.Subresource = m_currentSlot,
							.StateBefore = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = m_dpb,
							.Subresource = m_numDpbSlots + m_currentSlot,
							.StateBefore = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
				};
				m_videoCmd->ResourceBarrier(BX_COUNTOF(barriers), barriers);
				m_dpbState[m_currentSlot].state = D3D12_RESOURCE_STATE_COMMON;
			}

			hr = m_videoCmd->Close();
			BX_WARN(SUCCEEDED(hr), "VideoDecoderD3D12: video Close failed (0x%08x).", hr);

			ID3D12CommandList* lists[] = { m_videoCmd };

			if (m_slotLastCopyFence[m_currentSlot] > 0)
			{
				m_videoQueue->Wait(m_copyFence, m_slotLastCopyFence[m_currentSlot]);
			}

			if (m_referenceOnly && m_lastDpbOutputCopyFence > 0)
			{
				m_videoQueue->Wait(m_copyFence, m_lastDpbOutputCopyFence);
			}

			m_videoQueue->ExecuteCommandLists(BX_COUNTOF(lists), lists);

			const uint64_t signalValue = ++m_videoFenceValue;
			m_videoQueue->Signal(m_videoFence, signalValue);
			m_videoCmdAllocatorFence[allocIdx] = signalValue;
			m_videoControl.commit(1);

			if (0 > _reorderSlot)
			{
				return true;
			}

			copyToReorder(uint32_t(_reorderSlot), signalValue);

			return true;
		}

		void copyToReorder(uint32_t _reorderSlot, uint64_t _decodeSignal)
		{
			while (0 == m_copyControl.reserve(1) )
			{
				const uint32_t readIdx = m_copyControl.m_read;
				const uint64_t waitFence = m_copyFenceRing[readIdx];

				if (m_copyFence->GetCompletedValue() < waitFence)
				{
					HANDLE evt = CreateEventA(NULL, FALSE, FALSE, NULL);
					m_copyFence->SetEventOnCompletion(waitFence, evt);
					WaitForSingleObject(evt, INFINITE);
					CloseHandle(evt);
				}

				m_copyControl.consume(1);
			}

			const uint32_t copyRingIdx = m_copyControl.m_current;

			HRESULT hr = m_copyCmdAllocator[copyRingIdx]->Reset();
			BX_WARN(SUCCEEDED(hr), "VideoDecoderD3D12: copy allocator Reset failed (0x%08x).", hr);

			if (SUCCEEDED(hr) )
			{
				hr = m_copyCmdList->Reset(m_copyCmdAllocator[copyRingIdx], NULL);
				BX_WARN(SUCCEEDED(hr), "VideoDecoderD3D12: copy cmdlist Reset failed (0x%08x).", hr);
			}

			if (FAILED(hr) )
			{
				return;
			}

			ID3D12GraphicsCommandList* commandList = m_copyCmdList;

			ID3D12Resource* nv12Source = m_referenceOnly
				? m_dpbOutput
				: m_dpb;

			const uint32_t nv12LumaSubres   = m_referenceOnly ? getDpbOutputSlot() : m_currentSlot;
			const uint32_t nv12ChromaSubres = m_referenceOnly ? m_numDpbOutputs + getDpbOutputSlot() : m_numDpbSlots + m_currentSlot;

			ID3D12Resource* reorderTex = acquireReorderTexture(_reorderSlot);

			if (NULL == reorderTex)
			{
				m_copyCmdList->Close();
				return;
			}

			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = reorderTex,
							.Subresource = 0,
							.StateBefore = D3D12_RESOURCE_STATE_COMMON,
							.StateAfter  = D3D12_RESOURCE_STATE_COPY_DEST,
						},
					},
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = reorderTex,
							.Subresource = 1,
							.StateBefore = D3D12_RESOURCE_STATE_COMMON,
							.StateAfter  = D3D12_RESOURCE_STATE_COPY_DEST,
						},
					},
				};

				commandList->ResourceBarrier(BX_COUNTOF(barriers), barriers);
			}

			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12Source,
							.Subresource = nv12LumaSubres,
							.StateBefore = D3D12_RESOURCE_STATE_COMMON,
							.StateAfter  = D3D12_RESOURCE_STATE_COPY_SOURCE,
						},
					},
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12Source,
							.Subresource = nv12ChromaSubres,
							.StateBefore = D3D12_RESOURCE_STATE_COMMON,
							.StateAfter  = D3D12_RESOURCE_STATE_COPY_SOURCE,
						},
					},
				};

				commandList->ResourceBarrier(BX_COUNTOF(barriers), barriers);
			}

			{
				const uint32_t x0 = m_picture.x;
				const uint32_t y0 = m_picture.y;
				const uint32_t x1 = m_picture.x + m_picture.width;
				const uint32_t y1 = m_picture.y + m_picture.height;

				const D3D12_BOX lumaBox   = { .left = x0,     .top = y0,     .front = 0, .right = x1,     .bottom = y1,     .back = 1 };
				const D3D12_BOX chromaBox = { .left = x0 / 2, .top = y0 / 2, .front = 0, .right = x1 / 2, .bottom = y1 / 2, .back = 1 };

				{
					D3D12_TEXTURE_COPY_LOCATION dst
					{
						.pResource        = reorderTex,
						.Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
						.SubresourceIndex = 0,
					};
					D3D12_TEXTURE_COPY_LOCATION src
					{
						.pResource        = nv12Source,
						.Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
						.SubresourceIndex = nv12LumaSubres,
					};
					commandList->CopyTextureRegion(&dst, 0, 0, 0, &src, &lumaBox);
				}

				{
					D3D12_TEXTURE_COPY_LOCATION dst
					{
						.pResource        = reorderTex,
						.Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
						.SubresourceIndex = 1,
					};
					D3D12_TEXTURE_COPY_LOCATION src
					{
						.pResource        = nv12Source,
						.Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
						.SubresourceIndex = nv12ChromaSubres,
					};
					commandList->CopyTextureRegion(&dst, 0, 0, 0, &src, &chromaBox);
				}
			}

			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12Source,
							.Subresource = nv12LumaSubres,
							.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12Source,
							.Subresource = nv12ChromaSubres,
							.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
				};
				commandList->ResourceBarrier(BX_COUNTOF(barriers), barriers);
			}

			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = reorderTex,
							.Subresource = 0,
							.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
					{
						.Type       = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags      = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = reorderTex,
							.Subresource = 1,
							.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
				};
				commandList->ResourceBarrier(BX_COUNTOF(barriers), barriers);
			}

			hr = m_copyCmdList->Close();
			BX_WARN(SUCCEEDED(hr), "VideoDecoderD3D12: copy Close failed (0x%08x).", hr);

			ID3D12CommandQueue* gfxQueue = s_videoD3D12.commandQueue;
			gfxQueue->Wait(m_videoFence, _decodeSignal);

			ID3D12CommandList* copyLists[] = { m_copyCmdList };
			gfxQueue->ExecuteCommandLists(BX_COUNTOF(copyLists), copyLists);

			const uint64_t copySignal = ++m_copyFenceValue;
			gfxQueue->Signal(m_copyFence, copySignal);

			m_copyFenceRing[copyRingIdx] = copySignal;
			m_slotLastCopyFence[m_currentSlot] = copySignal;
			m_lastDpbOutputCopyFence = copySignal;
			m_copyControl.commit(1);
		}

		void pickDisplaySlotForTime(int64_t _presentationTimeUs, TextureD3D12& _dst)
		{
			bgfx::pickDisplaySlotForTime(
				  _presentationTimeUs
				, m_reorderPool
				, kVideoMaxReorderInFlight
				, m_displayedSlot
				, m_prevDisplayedSlot
				, m_auQueue.empty()
				, [this, &_dst](uint32_t _slot)
				  {
					  ID3D12GraphicsCommandList* gfx = videoGetCommandList(m_renderer);
					  dispatchYuvToRgb(gfx, m_reorderPool[_slot], _dst);
				  }
				);
		}

		RendererContextD3D12* m_renderer;

		ID3D12Resource* acquireReorderTexture(uint32_t _slot)
		{
			BX_ASSERT(_slot < kVideoMaxReorderInFlight, "VideoDecoderD3D12: reorder slot %u out of range.", _slot);

			ReorderedPicture& picture = m_reorderPool[_slot];
			picture.config = m_config;

			if (NULL != picture.texture
			&&  picture.width  == m_picture.width
			&&  picture.height == m_picture.height
			&&  picture.format == m_decodeFormat)
			{
				return picture.texture;
			}

			if (NULL != picture.texture)
			{
				videoReleaseResource(m_renderer, picture.texture);
				picture.texture = NULL;
			}

			picture.width  = m_picture.width;
			picture.height = m_picture.height;
			picture.format = m_decodeFormat;

			ID3D12Device* device = s_videoD3D12.device;

			D3D12_RESOURCE_DESC desc
			{
				.Dimension        = D3D12_RESOURCE_DIMENSION_TEXTURE2D,
				.Alignment        = 0,
				.Width            = m_picture.width,
				.Height           = m_picture.height,
				.DepthOrArraySize = 1,
				.MipLevels        = 1,
				.Format           = m_decodeFormat,
				.SampleDesc       = { .Count = 1, .Quality = 0 },
				.Layout           = D3D12_TEXTURE_LAYOUT_UNKNOWN,
				.Flags            = D3D12_RESOURCE_FLAG_NONE,
			};

			D3D12_HEAP_PROPERTIES heap
			{
				.Type                 = D3D12_HEAP_TYPE_DEFAULT,
				.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
				.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN,
				.CreationNodeMask     = 0,
				.VisibleNodeMask      = 0,
			};

			HRESULT hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, NULL, IID_ID3D12Resource, (void**)&m_reorderPool[_slot].texture);
			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D12: reorder texture create failed (0x%08x).", hr);
				return NULL;
			}

			return m_reorderPool[_slot].texture;
		}

		void dispatchYuvToRgb(ID3D12GraphicsCommandList* _commandList, const ReorderedPicture& _picture, TextureD3D12& _dst)
		{
			BX_ASSERT(NULL != g_videoDecode, "Video decode program not initialized.");

			ID3D12Resource* nv12 = _picture.texture;
			const bool      p010 = DXGI_FORMAT_P010 == _picture.format;

			ID3D12PipelineState* pso = videoGetPipelineState(m_renderer, g_videoDecode->getProgram(TextureFormat::Enum(_dst.m_textureFormat) ) );

			if (NULL == pso)
			{
				return;
			}

			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type  = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12,
							.Subresource = 0,
							.StateBefore = D3D12_RESOURCE_STATE_COMMON,
							.StateAfter  = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
						},
					},
					{
						.Type  = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12,
							.Subresource = 1,
							.StateBefore = D3D12_RESOURCE_STATE_COMMON,
							.StateAfter  = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
						},
					},
				};
				_commandList->ResourceBarrier(BX_COUNTOF(barriers), barriers);
			}

			_dst.setState(_commandList, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

			ScratchBufferD3D12& scratch = videoGetScratchBuffer(m_renderer);

			_commandList->SetComputeRootSignature(s_videoD3D12.computeRootSignature);
			ID3D12DescriptorHeap* heaps[] =
			{
				s_videoD3D12.samplerHeap,
				scratch.getHeap(),
			};
			_commandList->SetDescriptorHeaps(BX_COUNTOF(heaps), heaps);
			_commandList->SetPipelineState(pso);

			uint32_t samplerFlags[BGFX_MAX_COMPUTE_BINDINGS] = {};
			samplerFlags[1] = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_W_CLAMP;
			samplerFlags[2] = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_W_CLAMP;
			_commandList->SetComputeRootDescriptorTable(ComputeRp::Sampler, videoGetSamplerHandle(m_renderer, samplerFlags) );

			const D3D12_GPU_VIRTUAL_ADDRESS cbvAddress = m_yuvToRgbCbv->GetGPUVirtualAddress() + _picture.config*kConfigCbvStride;
			_commandList->SetComputeRootConstantBufferView(ComputeRp::CBV, cbvAddress);

			D3D12_GPU_DESCRIPTOR_HANDLE srvHandle[BGFX_MAX_COMPUTE_BINDINGS] = {};
			{
				scratch.allocEmpty(srvHandle[0]);

				D3D12_SHADER_RESOURCE_VIEW_DESC srvDescY
				{
					.Format                  = p010 ? DXGI_FORMAT_R16_UNORM : DXGI_FORMAT_R8_UNORM,
					.ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D,
					.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
					.Texture2D               =
					{
						.MostDetailedMip     = 0,
						.MipLevels           = 1,
						.PlaneSlice          = 0,
						.ResourceMinLODClamp = 0.0f,
					},
				};
				scratch.allocSrv(srvHandle[1], nv12, srvDescY);

				D3D12_SHADER_RESOURCE_VIEW_DESC srvDescCbCr
				{
					.Format                  = p010 ? DXGI_FORMAT_R16G16_UNORM : DXGI_FORMAT_R8G8_UNORM,
					.ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D,
					.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
					.Texture2D               =
					{
						.MostDetailedMip     = 0,
						.MipLevels           = 1,
						.PlaneSlice          = 1,
						.ResourceMinLODClamp = 0.0f,
					},
				};
				scratch.allocSrv(srvHandle[2], nv12, srvDescCbCr);

				for (uint32_t ii = 3; ii < BGFX_MAX_COMPUTE_BINDINGS; ++ii)
				{
					scratch.allocEmpty(srvHandle[ii]);
				}
			}
			_commandList->SetComputeRootDescriptorTable(ComputeRp::SRV, srvHandle[0]);

			D3D12_GPU_DESCRIPTOR_HANDLE uavHandle[BGFX_MAX_COMPUTE_BINDINGS] = {};
			{
				scratch.allocUav(uavHandle[0], _dst, 0);

				for (uint32_t ii = 1; ii < BGFX_MAX_COMPUTE_BINDINGS; ++ii)
				{
					scratch.allocEmpty(uavHandle[ii]);
				}
			}
			_commandList->SetComputeRootDescriptorTable(ComputeRp::UAV, uavHandle[0]);

			_commandList->Dispatch(
				  bx::max<uint32_t>( (m_dstWidth  + 7) / 8, 1)
				, bx::max<uint32_t>( (m_dstHeight + 7) / 8, 1)
				, 1
				);

			{
				D3D12_RESOURCE_BARRIER barriers[2]
				{
					{
						.Type  = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12,
							.Subresource = 0,
							.StateBefore = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
					{
						.Type  = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
						.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE,
						.Transition =
						{
							.pResource   = nv12,
							.Subresource = 1,
							.StateBefore = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
							.StateAfter  = D3D12_RESOURCE_STATE_COMMON,
						},
					},
				};
				_commandList->ResourceBarrier(BX_COUNTOF(barriers), barriers);
			}
		}

		ID3D12VideoDevice*            m_videoDevice;
		ID3D12VideoDecoder*           m_decoder;
		ID3D12VideoDecoderHeap*       m_decoderHeap;
		D3D12_VIDEO_DECODER_DESC      m_decoderDesc;
		ID3D12CommandQueue*           m_videoQueue;
		ID3D12CommandAllocator*       m_videoCmdAllocator[kBitstreamRingFrames];
		uint64_t                      m_videoCmdAllocatorFence[kBitstreamRingFrames];
		ID3D12VideoDecodeCommandList* m_videoCmd;
		ID3D12Fence*                  m_videoFence;
		uint64_t                      m_videoFenceValue;
		bx::RingBufferControl         m_videoControl;

		ID3D12CommandAllocator*    m_copyCmdAllocator[kCopyRingSize];
		ID3D12GraphicsCommandList* m_copyCmdList;
		ID3D12Fence*               m_copyFence;
		uint64_t                   m_copyFenceValue;
		uint64_t                   m_copyFenceRing[kCopyRingSize];
		uint64_t                   m_slotLastCopyFence[kNumDpbSlots];

		uint64_t              m_lastDpbOutputCopyFence;
		bx::RingBufferControl m_copyControl;

		ID3D12Resource* m_bitstreamBuffer;
		uint8_t*        m_bitstreamMapped;
		uint64_t        m_bitstreamCapacity;
		uint64_t        m_bitstreamCursor;
		ID3D12Resource* m_yuvToRgbCbv;
		uint8_t*        m_yuvToRgbMapped;
		uint32_t        m_config;

		StreamConfig     m_streamConfig;
		VideoPictureRect m_picture;

		ID3D12Resource* m_dpb;
		ID3D12Resource* m_dpbOutput;
		uint32_t        m_numDpbOutputs;
		bool            m_referenceOnly;
		DpbState        m_dpbState[kNumDpbSlots];

		uint32_t m_dstWidth;
		uint32_t m_dstHeight;
		uint32_t m_numDpbSlots;
		uint32_t m_nextSlot;
		uint32_t m_currentSlot;

		int32_t  m_displayOrderNext;

		ReorderedPicture m_reorderPool[kVideoMaxReorderInFlight];
		int32_t   m_displayedSlot;
		int32_t   m_prevDisplayedSlot;

		uint32_t  m_statusReportFeedback;

		bgfx::AuQueue m_auQueue;

		uint32_t  m_initFlags;
		uint32_t  m_cachedAuBytes;

		h264::SPS m_spsArray[kVideoMaxH264SpsCount];
		h264::PPS m_ppsArray[kVideoMaxH264PpsCount];
		bool      m_spsValid[kVideoMaxH264SpsCount];
		bool      m_ppsValid[kVideoMaxH264PpsCount];

		VideoCodec::Enum m_codec;
		DXGI_FORMAT      m_decodeFormat;

		H264Picture           m_h264Picture;
		H264Dpb               m_h264Dpb;
		DXVA_Slice_H264_Short m_h264SliceCtl[kVideoMaxH264SlicesPerPicture];
		DxvaH264Picture       m_h264Dxva;
		uint32_t              m_h264ReorderSlot;
		bool                  m_h264FirstPicture;


		H265ParameterSets     m_h265;
		H265Picture           m_h265Picture;
		H265Dpb               m_h265Dpb;
		DXVA_Slice_HEVC_Short m_h265SliceCtl[kVideoMaxH265SlicesPerPicture];
		DxvaHevcPicture       m_h265Dxva;

		Av1Stream           m_av1;
		Av1Frame            m_av1Frame;
		DxvaAv1Picture      m_av1Dxva;

		Vp9Stream           m_vp9;
		Vp9Sequence         m_vp9Sequence;
	};

	VideoDecoderD3D12* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextD3D12* _renderer, uint16_t _width, uint16_t _height)
	{
		VideoDecoderD3D12* decoder = BX_NEW_PTR(g_allocatorBlk, VideoDecoderD3D12);
		if (!decoder->create(_init, _renderer, _width, _height) )
		{
			decoder->destroy();
			bx::deletePtr(decoder);
			return NULL;
		}
		return decoder;
	}

	void videoDecoderDestroy(VideoDecoderD3D12* _decoder)
	{
		if (NULL != _decoder)
		{
			_decoder->destroy();
			bx::deletePtr(_decoder);
		}
	}

	bool videoDecoderDecode(VideoDecoderD3D12* _decoder, const VideoDecoderFrame& _frame, TextureD3D12& _dst)
	{
		return _decoder->decode(_frame, _dst);
	}

	void initVideoDecoder(const VideoBindingD3D12& _binding)
	{
		s_videoD3D12 = _binding;

		ID3D12VideoDevice* videoDevice = NULL;
		HRESULT hr = _binding.device->QueryInterface(IID_ID3D12VideoDevice, (void**)&videoDevice);

		if (FAILED(hr) || NULL == videoDevice)
		{
			return;
		}

		D3D12_FEATURE_DATA_VIDEO_DECODE_PROFILE_COUNT profileCount = {};
		hr = videoDevice->CheckFeatureSupport(
			  D3D12_FEATURE_VIDEO_DECODE_PROFILE_COUNT
			, &profileCount
			, sizeof(profileCount)
			);

		if (FAILED(hr) || 0 == profileCount.ProfileCount)
		{
			DX_RELEASE(videoDevice, 0);
			return;
		}

		GUID* profiles = (GUID*)BX_STACK_ALLOC(profileCount.ProfileCount * sizeof(GUID) );

		D3D12_FEATURE_DATA_VIDEO_DECODE_PROFILES profileList
		{
			.NodeIndex    = 0,
			.ProfileCount = profileCount.ProfileCount,
			.pProfiles    = profiles,
		};

		hr = videoDevice->CheckFeatureSupport(
			  D3D12_FEATURE_VIDEO_DECODE_PROFILES
			, &profileList
			, sizeof(profileList)
			);

		if (FAILED(hr) )
		{
			DX_RELEASE(videoDevice, 0);
			return;
		}

		struct ProfileEntry
		{
			const GUID*      guid;
			VideoCodec::Enum codec;
			uint32_t         caps;
		};

		static const ProfileEntry s_profiles[] =
		{
			{ &D3D12_VIDEO_DECODE_PROFILE_H264,               VideoCodec::H264, BGFX_CAPS_VIDEO_CODEC_BIT_8  | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &D3D12_VIDEO_DECODE_PROFILE_HEVC_MAIN,          VideoCodec::H265, BGFX_CAPS_VIDEO_CODEC_BIT_8  | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &D3D12_VIDEO_DECODE_PROFILE_HEVC_MAIN10,        VideoCodec::H265, BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &D3D12_VIDEO_DECODE_PROFILE_AV1_PROFILE0,       VideoCodec::AV1,  BGFX_CAPS_VIDEO_CODEC_BIT_8
			                                                                  | BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &D3D12_VIDEO_DECODE_PROFILE_VP9,                VideoCodec::VP9,  BGFX_CAPS_VIDEO_CODEC_BIT_8  | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &D3D12_VIDEO_DECODE_PROFILE_VP9_10BIT_PROFILE2, VideoCodec::VP9,  BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
		};

		struct DepthEntry
		{
			uint32_t    caps;
			DXGI_FORMAT format;
		};

		static constexpr DepthEntry s_depths[] =
		{
			{ BGFX_CAPS_VIDEO_CODEC_BIT_8,  DXGI_FORMAT_NV12 },
			{ BGFX_CAPS_VIDEO_CODEC_BIT_10, DXGI_FORMAT_P010 },
		};

		static constexpr uint32_t kDepthMask = 0
			| BGFX_CAPS_VIDEO_CODEC_BIT_8
			| BGFX_CAPS_VIDEO_CODEC_BIT_10
			;

		bool anySupported = false;

		for (UINT ii = 0; ii < profileList.ProfileCount; ++ii)
		{
			for (uint32_t jj = 0; jj < BX_COUNTOF(s_profiles); ++jj)
			{
				if (0 != bx::memCmp(&profiles[ii], s_profiles[jj].guid, sizeof(GUID) ) )
				{
					continue;
				}

				for (uint32_t kk = 0; kk < BX_COUNTOF(s_depths); ++kk)
				{
					if (0 == (s_profiles[jj].caps & s_depths[kk].caps) )
					{
						continue;
					}

					D3D12_FEATURE_DATA_VIDEO_DECODE_SUPPORT support
					{
						.NodeIndex     = 0,
						.Configuration =
						{
							.DecodeProfile       = profiles[ii],
							.BitstreamEncryption = D3D12_BITSTREAM_ENCRYPTION_TYPE_NONE,
							.InterlaceType       = D3D12_VIDEO_FRAME_CODED_INTERLACE_TYPE_NONE,
						},
						.Width              = 1920,
						.Height             = 1080,
						.DecodeFormat       = s_depths[kk].format,
						.FrameRate          = { .Numerator = 30, .Denominator = 1 },
						.BitRate            = 0,
						.SupportFlags       = D3D12_VIDEO_DECODE_SUPPORT_FLAG_NONE,
						.ConfigurationFlags = D3D12_VIDEO_DECODE_CONFIGURATION_FLAG_NONE,
						.DecodeTier         = D3D12_VIDEO_DECODE_TIER_NOT_SUPPORTED,
					};

					hr = videoDevice->CheckFeatureSupport(
						  D3D12_FEATURE_VIDEO_DECODE_SUPPORT
						, &support
						, sizeof(support)
						);

					if (SUCCEEDED(hr)
					&&  0 != (support.SupportFlags & D3D12_VIDEO_DECODE_SUPPORT_FLAG_SUPPORTED) )
					{
						g_caps.codecs[s_profiles[jj].codec] |= s_depths[kk].caps | (s_profiles[jj].caps & ~kDepthMask);
						anySupported = true;
					}
				}

				break;
			}
		}

		if (anySupported)
		{
			g_caps.supported |= BGFX_CAPS_VIDEO_DECODE;

			const TextureFormat::Enum dstFormats[] =
			{
				TextureFormat::RGBA8,
				TextureFormat::RGB10A2,
				TextureFormat::RGBA16F,
			};

			for (uint32_t ii = 0; ii < BX_COUNTOF(dstFormats); ++ii)
			{
				const TextureFormat::Enum fmt = dstFormats[ii];
				if (0 != (g_caps.formats[fmt] & BGFX_CAPS_FORMAT_TEXTURE_2D) )
				{
					g_caps.formats[fmt] |= BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST;
				}
			}
		}

		DX_RELEASE_I(videoDevice);
	}

} } // namespace bgfx::d3d12

#	else

namespace bgfx { namespace d3d12
{
	void initVideoDecoder(const VideoBindingD3D12& _binding)
	{
		BX_UNUSED(_binding);
	}

	VideoDecoderD3D12* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextD3D12* _renderer, uint16_t _width, uint16_t _height)
	{
		BX_UNUSED(_init, _renderer, _width, _height);
		return NULL;
	}

	void videoDecoderDestroy(VideoDecoderD3D12* _decoder)
	{
		BX_UNUSED(_decoder);
	}

	bool videoDecoderDecode(VideoDecoderD3D12* _decoder, const VideoDecoderFrame& _frame, TextureD3D12& _dst)
	{
		BX_UNUSED(_decoder, _frame, _dst);
		return false;
	}

} } // namespace bgfx::d3d12

#	endif // BGFX_CONFIG_VIDEO_DIRECT3D12

#endif // BGFX_CONFIG_RENDERER_DIRECT3D12
