/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_DIRECT3D11
#	include "renderer_d3d11.h"
#	include "video_d3d11.h"

#	if BGFX_CONFIG_VIDEO_DIRECT3D11
#		include "video_dxva.h"

namespace bgfx { namespace d3d11
{
	struct RendererContextD3D11;

	const ProgramD3D11& videoGetProgram(RendererContextD3D11* _renderer, ProgramHandle _handle);
	ID3D11SamplerState* videoGetSamplerState(RendererContextD3D11* _renderer, uint32_t _flags);

	static VideoBindingD3D11 s_videoD3D11;

	extern const GUID IID_ID3D11Device3;

	static const GUID IID_ID3D11VideoContext          = { 0x61f21c45, 0x3c0e, 0x4a74, { 0x9c, 0xea, 0x67, 0x10, 0x0d, 0x9a, 0xd5, 0xe4 } };
	static const GUID IID_ID3D11VideoDevice           = { 0x10ec4d5b, 0x975a, 0x4689, { 0xb9, 0xe4, 0xd0, 0xaa, 0xc3, 0x0f, 0xe3, 0x33 } };
	static const GUID DXVA2_ModeH264_E                = { 0x1b81be68, 0xa0c7, 0x11d3, { 0xb9, 0x84, 0x00, 0xc0, 0x4f, 0x2e, 0x73, 0xc5 } };
	static const GUID DXVA2_ModeH264_VLD_FGT          = { 0x1b81be69, 0xa0c7, 0x11d3, { 0xb9, 0x84, 0x00, 0xc0, 0x4f, 0x2e, 0x73, 0xc5 } };
	static const GUID DXVA2_ModeHEVC_VLD_Main         = { 0x5b11d51b, 0x2f4c, 0x4452, { 0xbc, 0xc3, 0x09, 0xf2, 0xa1, 0x16, 0x0c, 0xc0 } };
	static const GUID DXVA2_ModeHEVC_VLD_Main10       = { 0x107af0e0, 0xef1a, 0x4d19, { 0xab, 0xa8, 0x67, 0xa1, 0x63, 0x07, 0x3d, 0x13 } };
	static const GUID DXVA2_NoEncrypt                 = { 0x1b81bed0, 0xa0c7, 0x11d3, { 0xb9, 0x84, 0x00, 0xc0, 0x4f, 0x2e, 0x73, 0xc5 } };
	static const GUID DXVA_ModeAV1_VLD_Profile0       = { 0xb8be4ccb, 0xcf53, 0x46ba, { 0x8d, 0x59, 0xd6, 0xb8, 0xa6, 0xda, 0x5d, 0x2a } };
	static const GUID DXVA_ModeVP9_VLD_10bit_Profile2 = { 0xa4c749ef, 0x6ecf, 0x48aa, { 0x84, 0x48, 0x50, 0xa7, 0xa1, 0x16, 0x5f, 0xf7 } };
	static const GUID DXVA_ModeVP9_VLD_Profile0       = { 0x463707f8, 0xa1d0, 0x4585, { 0x87, 0x6d, 0x83, 0xaa, 0x6d, 0x60, 0xb8, 0x9e } };

	struct VideoDecoderD3D11
	{
		static constexpr uint32_t kNumDpbSlots = 32;

		struct ReorderedPicture
		{
			int32_t                   slotIndex;
			int32_t                   displayOrder;
			int64_t                   ptsUs;
			ID3D11Texture2D*          texture;
			ID3D11ShaderResourceView* srvY;
			ID3D11ShaderResourceView* srvCbCr;
			uint32_t                  width;
			uint32_t                  height;
			DXGI_FORMAT               format;
			float                     yuvToRgb[12];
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
			case VideoCodec::H264:
				_out.guid        = DXVA2_ModeH264_E;
				_out.numDpbSlots = kNumDpbSlots;
				break;

			case VideoCodec::H265: _out.guid = 8 < _out.bitDepth ? DXVA2_ModeHEVC_VLD_Main10       : DXVA2_ModeHEVC_VLD_Main;   break;
			case VideoCodec::AV1:  _out.guid = DXVA_ModeAV1_VLD_Profile0;                                                         break;
			default:               _out.guid = 8 < _out.bitDepth ? DXVA_ModeVP9_VLD_10bit_Profile2 : DXVA_ModeVP9_VLD_Profile0; break;
			}
		}

		struct DecoderBuffer
		{
			D3D11_VIDEO_DECODER_BUFFER_TYPE type;
			const void*                     data;
			uint32_t                        size;
		};

		bool isCurrentConfig(const StreamConfig& _config) const
		{
			return true
				&& NULL != m_decoder
				&& 0 == bx::memCmp(&_config, &m_streamConfig, sizeof(StreamConfig) )
				;
		}

		VideoDecoderD3D11()
			: m_renderer(NULL)
			, m_videoDevice(NULL)
			, m_videoContext(NULL)
			, m_decoder(NULL)
			, m_dpbArray(NULL)
			, m_dstWidth(0)
			, m_dstHeight(0)
			, m_numDpbSlots(kNumDpbSlots)
			, m_nextSlot(0)
			, m_currentSlot(0)
			, m_displayOrderNext(0)
			, m_displayedSlot(-1)
			, m_prevDisplayedSlot(-1)
			, m_decodeFormat(DXGI_FORMAT_NV12)
			, m_statusReportFeedback(0)
			, m_initFlags(0)
			, m_cachedAuBytes(0)
			, m_codec(VideoCodec::H264)
			, m_h264ReorderSlot(0)
			, m_h264FirstPicture(false)
		{
			bx::memSet(m_dpbViews,       0, sizeof(m_dpbViews) );
			bx::memSet(&m_picture,       0, sizeof(m_picture) );
			bx::memSet(&m_streamConfig,  0, sizeof(m_streamConfig) );
			bx::memSet(m_spsArray,       0, sizeof(m_spsArray) );
			bx::memSet(m_ppsArray,       0, sizeof(m_ppsArray) );
			bx::memSet(m_spsValid,       0, sizeof(m_spsValid) );
			bx::memSet(m_ppsValid,       0, sizeof(m_ppsValid) );
			bx::memSet(&m_h265,          0, sizeof(m_h265) );
			resetH264Dpb(m_h264Dpb);
			resetH265Dpb(m_h265Dpb);
			bx::memSet(&m_av1,           0, sizeof(m_av1) );
			bx::memSet(&m_vp9,           0, sizeof(m_vp9) );
			bx::memSet(&m_vp9Sequence,   0, sizeof(m_vp9Sequence) );
			bx::memSet(m_reorderPool,    0, sizeof(m_reorderPool) );

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				m_reorderPool[ii].slotIndex    = -1;
				m_reorderPool[ii].displayOrder = -1;
			}
		}

		bool create(const VideoDecoderInit& _init, RendererContextD3D11* _renderer, uint16_t _width, uint16_t _height)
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
				BX_TRACE("VideoDecoderD3D11: codec %d not yet supported on D3D11.", _init.codec);
				return false;
			}

			if (NULL == _init.parameterSets
			||  0    == _init.parameterSetsSize)
			{
				BX_TRACE("VideoDecoderD3D11: empty parameter sets.");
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
					BX_TRACE("VideoDecoderD3D11: no decodable H.265 SPS/PPS in parameter sets (8 or 10-bit 4:2:0 only).");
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
					BX_TRACE("VideoDecoderD3D11: no decodable AV1 sequence header in parameter sets (8 or 10-bit 4:2:0 only).");
					return false;
				}

				makeConfig(config, m_av1.seq);
			}
			else if (VideoCodec::VP9 == m_codec)
			{
				if (!peekVp9Sequence(_init.parameterSets, _init.parameterSetsSize, m_vp9Sequence)
				||  !isVp9SequenceDecodable(m_vp9Sequence) )
				{
					BX_TRACE("VideoDecoderD3D11: no decodable VP9 key frame in parameter sets (8 or 10-bit 4:2:0 only).");
					return false;
				}

				makeConfig(config, m_vp9Sequence);
			}
			else
			{
				h264::SPS spsActive = {};
				h264::PPS ppsActive = {};

				if (!parseParameterSets(m_spsArray, BX_COUNTOF(m_spsArray), m_ppsArray, BX_COUNTOF(m_ppsArray), spsActive, ppsActive, _init.parameterSets, _init.parameterSetsSize, m_spsValid, m_ppsValid) )
				{
					BX_TRACE("VideoDecoderD3D11: failed to parse SPS/PPS from parameter sets.");
					return false;
				}

				if (!isH264SpsDecodable(spsActive) )
				{
					BX_TRACE("VideoDecoderD3D11: only 8-bit 4:2:0 (NV12) is supported.");
					return false;
				}

				makeConfig(config, spsActive);
			}

			m_dstWidth  = _width;
			m_dstHeight = _height;

			HRESULT hr = s_videoD3D11.device->QueryInterface(IID_ID3D11VideoDevice, (void**)&m_videoDevice);

			if (FAILED(hr)
			||  NULL == m_videoDevice)
			{
				BX_TRACE("VideoDecoderD3D11: ID3D11VideoDevice not available (hr=0x%08x).", hr);
				return false;
			}

			hr = s_videoD3D11.deviceCtx->QueryInterface(IID_ID3D11VideoContext, (void**)&m_videoContext);

			if (FAILED(hr)
			||  NULL == m_videoContext)
			{
				BX_TRACE("VideoDecoderD3D11: ID3D11VideoContext not available (hr=0x%08x).", hr);
				return false;
			}

			return configure(config);
		}

		void releaseDecoder()
		{
			for (uint32_t ii = 0; ii < kNumDpbSlots; ++ii)
			{
				DX_RELEASE(m_dpbViews[ii], 0);
			}

			DX_RELEASE(m_dpbArray, 0);
			DX_RELEASE(m_decoder, 0);
		}

		void releaseReorderPicture(ReorderedPicture& _picture)
		{
			DX_RELEASE(_picture.srvCbCr, 0);
			DX_RELEASE(_picture.srvY, 0);
			DX_RELEASE(_picture.texture, 0);
		}

		bool isProfileSupported(const GUID& _profile, DXGI_FORMAT _format)
		{
			const uint32_t numProfiles = m_videoDevice->GetVideoDecoderProfileCount();

			for (uint32_t ii = 0; ii < numProfiles; ++ii)
			{
				GUID profile = {};

				if (SUCCEEDED(m_videoDevice->GetVideoDecoderProfile(ii, &profile) )
				&&  0 == bx::memCmp(&profile, &_profile, sizeof(GUID) ) )
				{
					BOOL supported = FALSE;
					const HRESULT hr = m_videoDevice->CheckVideoDecoderFormat(&_profile, _format, &supported);

					return SUCCEEDED(hr) && supported;
				}
			}

			return false;
		}

		bool configure(const StreamConfig& _config)
		{
			if (isCurrentConfig(_config) )
			{
				return true;
			}

			const bool h264 = VideoCodec::H264 == m_codec;
			const DXGI_FORMAT decodeFormat = 8 < _config.bitDepth ? DXGI_FORMAT_P010 : DXGI_FORMAT_NV12;

			const bool keepDecoder = true
				&& NULL != m_decoder
				&& 0 == bx::memCmp(&_config.guid, &m_streamConfig.guid, sizeof(GUID) )
				&& _config.codedWidth  == m_streamConfig.codedWidth
				&& _config.codedHeight == m_streamConfig.codedHeight
				&& _config.numDpbSlots == m_streamConfig.numDpbSlots
				&& _config.bitDepth    == m_streamConfig.bitDepth
				;

			if (!keepDecoder)
			{
				releaseDecoder();
				bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );

				if (!isProfileSupported(_config.guid, decodeFormat) )
				{
					BX_TRACE("VideoDecoderD3D11: %s %d-bit decode profile not supported by hardware."
						, getVideoCodecName(m_codec)
						, _config.bitDepth
						);
					return false;
				}

				const uint32_t alignment = h264 ? 16 : 128;
				const uint32_t width     = bx::strideAlign(_config.codedWidth,  alignment);
				const uint32_t height    = bx::strideAlign(_config.codedHeight, alignment);

				D3D11_VIDEO_DECODER_DESC decoderDesc
				{
					.Guid         = _config.guid,
					.SampleWidth  = width,
					.SampleHeight = height,
					.OutputFormat = decodeFormat,
				};

				uint32_t configCount = 0;
				HRESULT hr = m_videoDevice->GetVideoDecoderConfigCount(&decoderDesc, &configCount);

				if (FAILED(hr)
				||  0 == configCount)
				{
					BX_TRACE("VideoDecoderD3D11: GetVideoDecoderConfigCount failed (hr=0x%08x, count=%u).", hr, configCount);
					return false;
				}

				D3D11_VIDEO_DECODER_CONFIG decoderConfig = {};
				bool gotConfig = false;

				for (uint32_t pass = h264 ? 0 : 1; pass < 2 && !gotConfig; ++pass)
				{
					const UCHAR want = (0 == pass) ? 2 : 1;

					for (uint32_t ii = 0; ii < configCount; ++ii)
					{
						D3D11_VIDEO_DECODER_CONFIG cfg = {};

						if (FAILED(m_videoDevice->GetVideoDecoderConfig(&decoderDesc, ii, &cfg) ) )
						{
							continue;
						}

						const bool noEnc = true
							&& 0 == bx::memCmp(&cfg.guidConfigBitstreamEncryption, &DXVA2_NoEncrypt, sizeof(GUID) )
							&& 0 == bx::memCmp(&cfg.guidConfigMBcontrolEncryption, &DXVA2_NoEncrypt, sizeof(GUID) )
							&& 0 == bx::memCmp(&cfg.guidConfigResidDiffEncryption, &DXVA2_NoEncrypt, sizeof(GUID) )
							;

						if (noEnc
						&&  want == cfg.ConfigBitstreamRaw)
						{
							decoderConfig = cfg;
							gotConfig     = true;
							break;
						}
					}
				}

				if (!gotConfig)
				{
					BX_TRACE("VideoDecoderD3D11: no compatible D3D11_VIDEO_DECODER_CONFIG found.");
					return false;
				}

				hr = m_videoDevice->CreateVideoDecoder(&decoderDesc, &decoderConfig, &m_decoder);

				if (FAILED(hr)
				||  NULL == m_decoder)
				{
					BX_TRACE("VideoDecoderD3D11: CreateVideoDecoder %ux%u failed (hr=0x%08x).", width, height, hr);
					releaseDecoder();
					return false;
				}

				D3D11_TEXTURE2D_DESC desc
				{
					.Width          = width,
					.Height         = height,
					.MipLevels      = 1,
					.ArraySize      = _config.numDpbSlots,
					.Format         = decodeFormat,
					.SampleDesc     = { .Count = 1, .Quality = 0 },
					.Usage          = D3D11_USAGE_DEFAULT,
					.BindFlags      = D3D11_BIND_DECODER,
					.CPUAccessFlags = 0,
					.MiscFlags      = 0,
				};

				hr = s_videoD3D11.device->CreateTexture2D(&desc, NULL, &m_dpbArray);

				if (FAILED(hr)
				||  NULL == m_dpbArray)
				{
					BX_TRACE("VideoDecoderD3D11: DPB array texture create failed (hr=0x%08x).", hr);
					releaseDecoder();
					return false;
				}

				for (uint32_t slot = 0; slot < _config.numDpbSlots; ++slot)
				{
					D3D11_VIDEO_DECODER_OUTPUT_VIEW_DESC viewDesc
					{
						.DecodeProfile = _config.guid,
						.ViewDimension = D3D11_VDOV_DIMENSION_TEXTURE2D,
						.Texture2D     = { .ArraySlice = slot },
					};

					hr = m_videoDevice->CreateVideoDecoderOutputView(m_dpbArray, &viewDesc, &m_dpbViews[slot]);

					if (FAILED(hr)
					||  NULL == m_dpbViews[slot])
					{
						BX_TRACE("VideoDecoderD3D11: CreateVideoDecoderOutputView slot %u failed (hr=0x%08x).", slot, hr);
						releaseDecoder();
						return false;
					}
				}

				m_nextSlot      = 0;
				m_currentSlot   = 0;

				resetH264Dpb(m_h264Dpb);
				clearH265References(m_h265Dpb);
				resetAv1References(m_av1);
				resetVp9References(m_vp9);

				for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
				{
					m_reorderPool[ii].slotIndex = -1;
				}
			}

			bx::memCopy(&m_streamConfig, &_config, sizeof(StreamConfig) );
			m_numDpbSlots  = _config.numDpbSlots;
			m_picture      = _config.picture;
			m_decodeFormat = decodeFormat;

			BX_TRACE("VideoDecoderD3D11: %s %d-bit decoder ready, coded %dx%d, picture %dx%d, dst %dx%d."
				, getVideoCodecName(m_codec)
				, _config.bitDepth
				, _config.codedWidth, _config.codedHeight
				, m_picture.width, m_picture.height
				, m_dstWidth, m_dstHeight
				);

			return true;
		}

		bool recreateDecoder()
		{
			D3D11_VIDEO_DECODER_DESC   desc   = {};
			D3D11_VIDEO_DECODER_CONFIG config = {};
			HRESULT hr = m_decoder->GetCreationParameters(&desc, &config);

			if (SUCCEEDED(hr) )
			{
				DX_RELEASE(m_decoder, 0);
				hr = m_videoDevice->CreateVideoDecoder(&desc, &config, &m_decoder);
			}

			if (FAILED(hr)
			||  NULL == m_decoder)
			{
				BX_TRACE("VideoDecoderD3D11: CreateVideoDecoder failed (hr=0x%08x).", hr);
				releaseDecoder();
				bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );
				return false;
			}

			return true;
		}

		void destroy()
		{
			releaseDecoder();

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				releaseReorderPicture(m_reorderPool[ii]);
				m_reorderPool[ii].slotIndex    = -1;
				m_reorderPool[ii].displayOrder = -1;
				m_reorderPool[ii].ptsUs        = 0;
			}

			DX_RELEASE_I(m_videoContext);
			DX_RELEASE_I(m_videoDevice);

			m_currentSlot          = 0;
			m_nextSlot             = 0;
			m_displayedSlot        = -1;
			m_statusReportFeedback = 0;
		}

		bool decode(const VideoDecoderFrame& _frame, TextureD3D11& _dst)
		{
			if (NULL == m_decoder)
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
			&&     hasReorderSpace(m_reorderPool, kVideoMaxReorderInFlight) )
			{
				const PendingAU& au = m_auQueue.front();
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
					adjustedClock = applyLoopWrap(adjustedClock, m_auQueue.minPts(), m_auQueue.maxPts(), m_auQueue.size() );

					const bool poolCovers = reorderPoolCovers(m_auQueue, m_reorderPool, kVideoMaxReorderInFlight, adjustedClock);
					const bool forwardCanCatchUp = true
						&& !m_auQueue.empty()
						&& m_auQueue.front().ptsUs <= adjustedClock + 500000
						;

					if (!poolCovers
					&&  !forwardCanCatchUp)
					{
						faultInFromCache(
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
				m_reorderPool[ii].slotIndex    = -1;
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
				BX_TRACE("VideoDecoderD3D11: H.264 picture's SPS doesn't match the decoder's.");
				return false;
			}

			if (m_h264FirstPicture
			&&  !pic.isIdr
			&&  !recreateDecoder() )
			{
				return false;
			}

			m_h264FirstPicture = false;

			const auto isPinned = [this](uint32_t _slot)
			{
				for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
				{
					if (-1 != m_reorderPool[ii].displayOrder
					&&  m_reorderPool[ii].slotIndex == int32_t(_slot) )
					{
						return true;
					}
				}

				return false;
			};

			if (!beginH264Picture(m_h264Dpb, sps, pic, m_nextSlot, m_numDpbSlots, isPinned) )
			{
				BX_TRACE("VideoDecoderD3D11: H.264 DPB has no free slot.");
				return false;
			}

			m_currentSlot = m_h264Dpb.current.slot;

			DxvaH264Picture& dxva = m_h264Dxva;
			fillDxvaH264Picture(dxva, sps, pps, pic, m_h264Dpb, ++m_statusReportFeedback);

			const DecoderBuffer buffers[] =
			{
				{ .type = D3D11_VIDEO_DECODER_BUFFER_PICTURE_PARAMETERS,          .data = &dxva.pp,       .size = sizeof(dxva.pp) },
				{ .type = D3D11_VIDEO_DECODER_BUFFER_INVERSE_QUANTIZATION_MATRIX, .data = &dxva.qm,       .size = sizeof(dxva.qm) },
				{ .type = D3D11_VIDEO_DECODER_BUFFER_SLICE_CONTROL,               .data = m_h264SliceCtl, .size = uint32_t(sizeof(DXVA_Slice_H264_Short)*pic.numSlices) },
			};

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaBitstream(_dst, m_h264SliceCtl, pic, _bitstream);
			};

			if (!decodePicture(buffers, BX_COUNTOF(buffers), getDxvaBitstreamSize(pic), buildBitstream) )
			{
				return false;
			}

			if (!m_h264Dpb.secondField
			||  -1 == m_reorderPool[m_h264ReorderSlot].displayOrder)
			{
				m_h264ReorderSlot = pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs);
				m_reorderPool[m_h264ReorderSlot].slotIndex = int32_t(m_currentSlot);
			}

			copyToReorder(m_h264ReorderSlot);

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
				BX_TRACE("VideoDecoderD3D11: H.265 picture's SPS doesn't match the decoder's.");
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

			DxvaHevcPicture& dxva = m_h265Dxva;
			fillDxvaHevcPicture(dxva, sps, pps, pic, poc, m_currentSlot, m_h265Dpb, m_numDpbSlots, rps, ++m_statusReportFeedback);

			DecoderBuffer buffers[3];
			uint32_t numBuffers = 0;

			buffers[numBuffers++] = { .type = D3D11_VIDEO_DECODER_BUFFER_PICTURE_PARAMETERS, .data = &dxva.pp, .size = sizeof(dxva.pp) };

			if (dxva.hasQm)
			{
				buffers[numBuffers++] = { .type = D3D11_VIDEO_DECODER_BUFFER_INVERSE_QUANTIZATION_MATRIX, .data = &dxva.qm, .size = sizeof(dxva.qm) };
			}

			buffers[numBuffers++] = { .type = D3D11_VIDEO_DECODER_BUFFER_SLICE_CONTROL, .data = m_h265SliceCtl, .size = uint32_t(sizeof(DXVA_Slice_HEVC_Short)*pic.numSlices) };

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaBitstream(_dst, m_h265SliceCtl, pic, _bitstream);
			};

			if (!decodePicture(buffers, numBuffers, getDxvaBitstreamSize(pic), buildBitstream) )
			{
				return false;
			}

			if (0 != pic.sh.pic_output_flag)
			{
				const uint32_t poolIdx = pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs);
				m_reorderPool[poolIdx].slotIndex = int32_t(m_currentSlot);
				copyToReorder(poolIdx);
			}

			endH265Picture(m_h265Dpb, m_currentSlot, poc);

			return true;
		}

		template <typename StreamT, typename FrameT>
		bool decodeOneAuFrames(StreamT& _stream, FrameT& _frame, const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			int32_t poolIdx = -1;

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
					if (0 > poolIdx)
					{
						poolIdx = int32_t(pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs) );
					}

					m_picture = _picture;
					m_reorderPool[poolIdx].slotIndex = int32_t(m_currentSlot);
					copyToReorder(uint32_t(poolIdx) );
				});

			return 0 <= poolIdx;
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
				BX_TRACE("VideoDecoderD3D11: AV1 frame's sequence header doesn't match the decoder's.");
				return false;
			}

			const uint32_t slot = pickFreeDpbSlot(m_av1, m_nextSlot, m_numDpbSlots);

			if (UINT32_MAX == slot)
			{
				BX_TRACE("VideoDecoderD3D11: AV1 DPB has no free slot.");
				return false;
			}

			m_currentSlot = slot;
			m_nextSlot    = (slot + 1) % m_numDpbSlots;

			DxvaAv1Picture& dxva = m_av1Dxva;
			fillDxvaAv1Picture(dxva, m_av1, _frame, m_currentSlot);

			const DecoderBuffer buffers[] =
			{
				{ .type = D3D11_VIDEO_DECODER_BUFFER_PICTURE_PARAMETERS, .data = &dxva.pp,   .size = sizeof(dxva.pp)                                 },
				{ .type = D3D11_VIDEO_DECODER_BUFFER_SLICE_CONTROL,      .data = dxva.tiles, .size = uint32_t(sizeof(DXVA_Tile_AV1)*_frame.numTiles) },
			};

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaAv1Bitstream(_dst, dxva.tiles, _frame, _bitstream);
			};

			return decodePicture(buffers, BX_COUNTOF(buffers), getDxvaAv1BitstreamSize(_frame), buildBitstream);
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
					BX_TRACE("VideoDecoderD3D11: VP9 key frame isn't decodable.");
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
				BX_TRACE("VideoDecoderD3D11: VP9 frame doesn't match the key frame the decoder was configured with.");
				return false;
			}

			const uint32_t slot = pickFreeDpbSlot(m_vp9, m_nextSlot, m_numDpbSlots);

			if (UINT32_MAX == slot)
			{
				BX_TRACE("VideoDecoderD3D11: VP9 DPB has no free slot.");
				return false;
			}

			m_currentSlot = slot;
			m_nextSlot    = (slot + 1) % m_numDpbSlots;

			DxvaVp9Picture dxva;
			fillDxvaVp9Picture(dxva, m_vp9, _frame, m_currentSlot, ++m_statusReportFeedback);

			const DecoderBuffer buffers[] =
			{
				{ .type = D3D11_VIDEO_DECODER_BUFFER_PICTURE_PARAMETERS, .data = &dxva.pp,       .size = sizeof(dxva.pp)       },
				{ .type = D3D11_VIDEO_DECODER_BUFFER_SLICE_CONTROL,      .data = &dxva.sliceCtl, .size = sizeof(dxva.sliceCtl) },
			};

			const auto buildBitstream = [&](uint8_t* _dst)
			{
				buildDxvaVp9Bitstream(_dst, _frame, _bitstream);
			};

			return decodePicture(buffers, BX_COUNTOF(buffers), getDxvaVp9BitstreamSize(_frame), buildBitstream);
		}

		template <typename WriteFn>
		bool writeDecoderBuffer(D3D11_VIDEO_DECODER_BUFFER_DESC& _desc, D3D11_VIDEO_DECODER_BUFFER_TYPE _type, uint32_t _size, const WriteFn& _write)
		{
			uint32_t bufSize = 0;
			void*    bufPtr  = NULL;

			HRESULT hr = m_videoContext->GetDecoderBuffer(m_decoder, _type, &bufSize, &bufPtr);

			if (FAILED(hr)
			||  NULL == bufPtr)
			{
				BX_TRACE("VideoDecoderD3D11: GetDecoderBuffer(%d) failed (hr=0x%08x).", _type, hr);
				return false;
			}

			if (bufSize < _size)
			{
				BX_TRACE("VideoDecoderD3D11: decoder buffer %d holds %u bytes, need %u.", _type, bufSize, _size);
				m_videoContext->ReleaseDecoderBuffer(m_decoder, _type);
				return false;
			}

			_write( (uint8_t*)bufPtr);
			m_videoContext->ReleaseDecoderBuffer(m_decoder, _type);

			_desc =
			{
				.BufferType         = _type,
				.BufferIndex        = 0,
				.DataOffset         = 0,
				.DataSize           = _size,
				.FirstMBaddress     = 0,
				.NumMBsInBuffer     = 0,
				.Width              = 0,
				.Height             = 0,
				.Stride             = 0,
				.ReservedBits       = 0,
				.pIV                = NULL,
				.IVSize             = 0,
				.PartialEncryption  = FALSE,
				.EncryptedBlockInfo = {},
			};

			return true;
		}

		template <typename BuildFn>
		bool decodePicture(const DecoderBuffer* _buffers, uint32_t _numBuffers, uint32_t _bitstreamSize, const BuildFn& _buildBitstream)
		{
			HRESULT hr = m_videoContext->DecoderBeginFrame(m_decoder, m_dpbViews[m_currentSlot], 0, NULL);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D11: DecoderBeginFrame failed (hr=0x%08x).", hr);
				return false;
			}

			D3D11_VIDEO_DECODER_BUFFER_DESC desc[4];
			BX_ASSERT(_numBuffers < BX_COUNTOF(desc), "Too many decoder buffers.");

			bool ok = writeDecoderBuffer(desc[_numBuffers], D3D11_VIDEO_DECODER_BUFFER_BITSTREAM, _bitstreamSize, _buildBitstream);

			for (uint32_t ii = 0; ok && ii < _numBuffers; ++ii)
			{
				const DecoderBuffer& buffer = _buffers[ii];

				ok = writeDecoderBuffer(desc[ii], buffer.type, buffer.size, [&](uint8_t* _dst)
				{
					bx::memCopy(_dst, buffer.data, buffer.size);
				});
			}

			if (!ok)
			{
				m_videoContext->DecoderEndFrame(m_decoder);
				return false;
			}

			hr = m_videoContext->SubmitDecoderBuffers(m_decoder, _numBuffers + 1, desc);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D11: SubmitDecoderBuffers failed (hr=0x%08x).", hr);
				m_videoContext->DecoderEndFrame(m_decoder);
				return false;
			}

			hr = m_videoContext->DecoderEndFrame(m_decoder);

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D11: DecoderEndFrame failed (hr=0x%08x).", hr);
				return false;
			}

			return true;
		}

		bool acquireReorderPicture(ReorderedPicture& _picture)
		{
			bx::memCopy(_picture.yuvToRgb, m_streamConfig.yuvToRgb, sizeof(_picture.yuvToRgb) );

			if (NULL != _picture.texture
			&&  _picture.width  == m_picture.width
			&&  _picture.height == m_picture.height
			&&  _picture.format == m_decodeFormat)
			{
				return true;
			}

			releaseReorderPicture(_picture);

			_picture.width  = m_picture.width;
			_picture.height = m_picture.height;
			_picture.format = m_decodeFormat;

			const bool p010 = DXGI_FORMAT_P010 == m_decodeFormat;

			D3D11_TEXTURE2D_DESC desc
			{
				.Width          = m_picture.width,
				.Height         = m_picture.height,
				.MipLevels      = 1,
				.ArraySize      = 1,
				.Format         = m_decodeFormat,
				.SampleDesc     = { .Count = 1, .Quality = 0 },
				.Usage          = D3D11_USAGE_DEFAULT,
				.BindFlags      = D3D11_BIND_SHADER_RESOURCE,
				.CPUAccessFlags = 0,
				.MiscFlags      = 0,
			};

			HRESULT hr = s_videoD3D11.device->CreateTexture2D(&desc, NULL, &_picture.texture);

			if (FAILED(hr)
			||  NULL == _picture.texture)
			{
				BX_TRACE("VideoDecoderD3D11: reorder texture create failed (hr=0x%08x).", hr);
				return false;
			}

			ID3D11Device3* device3 = NULL;
			hr = s_videoD3D11.device->QueryInterface(IID_ID3D11Device3, (void**)&device3);

			if (FAILED(hr)
			||  NULL == device3)
			{
				BX_TRACE("VideoDecoderD3D11: ID3D11Device3 not available, planar SRVs require it (hr=0x%08x).", hr);
				releaseReorderPicture(_picture);
				return false;
			}

			const D3D11_SHADER_RESOURCE_VIEW_DESC1 srvDescY
			{
				.Format        = p010 ? DXGI_FORMAT_R16_UNORM : DXGI_FORMAT_R8_UNORM,
				.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D,
				.Texture2D     = { .MostDetailedMip = 0, .MipLevels = 1, .PlaneSlice = 0 },
			};

			const D3D11_SHADER_RESOURCE_VIEW_DESC1 srvDescCbCr
			{
				.Format        = p010 ? DXGI_FORMAT_R16G16_UNORM : DXGI_FORMAT_R8G8_UNORM,
				.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D,
				.Texture2D     = { .MostDetailedMip = 0, .MipLevels = 1, .PlaneSlice = 1 },
			};

			ID3D11ShaderResourceView1* srvY    = NULL;
			ID3D11ShaderResourceView1* srvCbCr = NULL;

			hr = device3->CreateShaderResourceView1(_picture.texture, &srvDescY, &srvY);

			if (SUCCEEDED(hr) )
			{
				hr = device3->CreateShaderResourceView1(_picture.texture, &srvDescCbCr, &srvCbCr);
			}

			DX_RELEASE_I(device3);

			_picture.srvY    = srvY;
			_picture.srvCbCr = srvCbCr;

			if (FAILED(hr) )
			{
				BX_TRACE("VideoDecoderD3D11: reorder SRV create failed (hr=0x%08x).", hr);
				releaseReorderPicture(_picture);
				return false;
			}

			return true;
		}

		void copyToReorder(uint32_t _poolIdx)
		{
			ReorderedPicture& picture = m_reorderPool[_poolIdx];

			if (!acquireReorderPicture(picture) )
			{
				picture.displayOrder = -1;
				return;
			}

			const uint32_t x0 = m_picture.x;
			const uint32_t y0 = m_picture.y;
			const uint32_t x1 = m_picture.x + m_picture.width;
			const uint32_t y1 = m_picture.y + m_picture.height;

			const D3D11_BOX lumaBox   = { .left = x0,     .top = y0,     .front = 0, .right = x1,     .bottom = y1,     .back = 1 };
			const D3D11_BOX chromaBox = { .left = x0 / 2, .top = y0 / 2, .front = 0, .right = x1 / 2, .bottom = y1 / 2, .back = 1 };

			ID3D11DeviceContext* deviceCtx = s_videoD3D11.deviceCtx;
			deviceCtx->CopySubresourceRegion(picture.texture, 0, 0, 0, 0, m_dpbArray, m_currentSlot,                 &lumaBox);
			deviceCtx->CopySubresourceRegion(picture.texture, 1, 0, 0, 0, m_dpbArray, m_numDpbSlots + m_currentSlot, &chromaBox);
		}

		void pickDisplaySlotForTime(int64_t _presentationTimeUs, TextureD3D11& _dst)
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
					  dispatchYuvToRgb(m_reorderPool[_slot], _dst);
				});
		}

		void dispatchYuvToRgb(ReorderedPicture& _picture, TextureD3D11& _dst)
		{
			BX_ASSERT(NULL != g_videoDecode, "Video decode program not initialized.");

			ID3D11DeviceContext* deviceCtx = s_videoD3D11.deviceCtx;
			const ProgramD3D11&  program   = videoGetProgram(m_renderer, g_videoDecode->getProgram(TextureFormat::Enum(_dst.m_textureFormat) ) );

			if (NULL == program.m_vsh
			||  NULL == program.m_vsh->m_computeShader
			||  NULL == _dst.m_uav
			||  NULL == _picture.srvY)
			{
				return;
			}

			ID3D11ComputeShader* cs = program.m_vsh->m_computeShader;

			deviceCtx->CSSetShader(cs, NULL, 0);

			ID3D11ShaderResourceView* nullSrv = NULL;
			deviceCtx->VSSetShaderResources(0, 1, &nullSrv);
			deviceCtx->PSSetShaderResources(0, 1, &nullSrv);

			ID3D11ShaderResourceView* srvs[3] = { NULL, _picture.srvY, _picture.srvCbCr };
			deviceCtx->CSSetShaderResources(0, 3, srvs);

			ID3D11SamplerState* sampler = videoGetSamplerState(
				  m_renderer
				, BGFX_SAMPLER_U_CLAMP
				| BGFX_SAMPLER_V_CLAMP
				);

			ID3D11SamplerState* samplers[3] = { NULL, sampler, sampler };
			deviceCtx->CSSetSamplers(0, 3, samplers);

			ID3D11UnorderedAccessView* uav = _dst.m_uav;
			deviceCtx->CSSetUnorderedAccessViews(0, 1, &uav, NULL);

			ID3D11Buffer* cb = program.m_vsh->m_buffer;

			if (NULL != cb)
			{
				deviceCtx->UpdateSubresource(cb, 0, NULL, _picture.yuvToRgb, 0, 0);
				deviceCtx->CSSetConstantBuffers(0, 1, &cb);
			}

			deviceCtx->Dispatch(
				  bx::max<uint32_t>( (m_dstWidth  + 7) / 8, 1)
				, bx::max<uint32_t>( (m_dstHeight + 7) / 8, 1)
				, 1
				);

			ID3D11UnorderedAccessView* nullUav = NULL;
			deviceCtx->CSSetUnorderedAccessViews(0, 1, &nullUav, NULL);

			ID3D11ShaderResourceView* nullSrvs[3] = { NULL, NULL, NULL };
			deviceCtx->CSSetShaderResources(0, 3, nullSrvs);

			ID3D11SamplerState* nullSamplers[3] = { NULL, NULL, NULL };
			deviceCtx->CSSetSamplers(0, 3, nullSamplers);

			ID3D11Buffer* nullCb = NULL;
			deviceCtx->CSSetConstantBuffers(0, 1, &nullCb);

			deviceCtx->CSSetShader(NULL, NULL, 0);
		}

		RendererContextD3D11* m_renderer;

		ID3D11VideoDevice*  m_videoDevice;
		ID3D11VideoContext* m_videoContext;
		ID3D11VideoDecoder* m_decoder;

		ID3D11Texture2D*              m_dpbArray;
		ID3D11VideoDecoderOutputView* m_dpbViews[kNumDpbSlots];

		uint32_t m_dstWidth;
		uint32_t m_dstHeight;
		uint32_t m_numDpbSlots;
		uint32_t m_nextSlot;
		uint32_t m_currentSlot;

		int32_t  m_displayOrderNext;

		ReorderedPicture m_reorderPool[kVideoMaxReorderInFlight];
		int32_t          m_displayedSlot;
		int32_t          m_prevDisplayedSlot;

		VideoPictureRect m_picture;
		StreamConfig     m_streamConfig;
		DXGI_FORMAT      m_decodeFormat;

		uint32_t m_statusReportFeedback;

		AuQueue  m_auQueue;

		uint32_t m_initFlags;
		uint32_t m_cachedAuBytes;

		VideoCodec::Enum m_codec;

		h264::SPS m_spsArray[kVideoMaxH264SpsCount];
		h264::PPS m_ppsArray[kVideoMaxH264PpsCount];
		bool      m_spsValid[kVideoMaxH264SpsCount];
		bool      m_ppsValid[kVideoMaxH264PpsCount];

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

	VideoDecoderD3D11* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextD3D11* _renderer, uint16_t _width, uint16_t _height)
	{
		VideoDecoderD3D11* decoder = BX_NEW_PTR(g_allocatorBlk, VideoDecoderD3D11);

		if (!decoder->create(_init, _renderer, _width, _height) )
		{
			decoder->destroy();
			bx::deletePtr(decoder);
			return NULL;
		}

		return decoder;
	}

	void videoDecoderDestroy(VideoDecoderD3D11* _decoder)
	{
		if (NULL != _decoder)
		{
			_decoder->destroy();
			bx::deletePtr(_decoder);
		}
	}

	bool videoDecoderDecode(VideoDecoderD3D11* _decoder, const VideoDecoderFrame& _frame, TextureD3D11& _dst)
	{
		return _decoder->decode(_frame, _dst);
	}

	void initVideoDecoder(const VideoBindingD3D11& _binding)
	{
		s_videoD3D11 = _binding;

		ID3D11VideoDevice* videoDevice = NULL;
		HRESULT hr = _binding.device->QueryInterface(IID_ID3D11VideoDevice, (void**)&videoDevice);

		if (FAILED(hr)
		||  NULL == videoDevice)
		{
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
			// H.264
			{ &DXVA2_ModeH264_E,                VideoCodec::H264, BGFX_CAPS_VIDEO_CODEC_BIT_8  | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &DXVA2_ModeH264_VLD_FGT,          VideoCodec::H264, BGFX_CAPS_VIDEO_CODEC_BIT_8  | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },

			// HEVC / H.265
			{ &DXVA2_ModeHEVC_VLD_Main,         VideoCodec::H265, BGFX_CAPS_VIDEO_CODEC_BIT_8  | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &DXVA2_ModeHEVC_VLD_Main10,       VideoCodec::H265, BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },

			// AV1
			{ &DXVA_ModeAV1_VLD_Profile0,       VideoCodec::AV1,  BGFX_CAPS_VIDEO_CODEC_BIT_8
			                                                    | BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },

			// VP9
			{ &DXVA_ModeVP9_VLD_Profile0,       VideoCodec::VP9,  BGFX_CAPS_VIDEO_CODEC_BIT_8  | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
			{ &DXVA_ModeVP9_VLD_10bit_Profile2, VideoCodec::VP9,  BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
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

		const uint32_t supportedCount = videoDevice->GetVideoDecoderProfileCount();

		bool anySupported = false;

		for (uint32_t ii = 0; ii < supportedCount; ++ii)
		{
			GUID profile;

			if (FAILED(videoDevice->GetVideoDecoderProfile(ii, &profile) ) )
			{
				continue;
			}

			for (uint32_t jj = 0; jj < BX_COUNTOF(s_profiles); ++jj)
			{
				if (0 != bx::memCmp(&profile, s_profiles[jj].guid, sizeof(GUID) ) )
				{
					continue;
				}

				for (uint32_t kk = 0; kk < BX_COUNTOF(s_depths); ++kk)
				{
					if (0 == (s_profiles[jj].caps & s_depths[kk].caps) )
					{
						continue;
					}

					BOOL supported = false;
					hr = videoDevice->CheckVideoDecoderFormat(s_profiles[jj].guid, s_depths[kk].format, &supported);

					if (SUCCEEDED(hr)
					&&  supported)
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
} } // namespace bgfx::d3d11

#	else

namespace bgfx { namespace d3d11
{
	void initVideoDecoder(const VideoBindingD3D11& _binding)
	{
		BX_UNUSED(_binding);
	}

	VideoDecoderD3D11* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextD3D11* _renderer, uint16_t _width, uint16_t _height)
	{
		BX_UNUSED(_init, _renderer, _width, _height);
		return NULL;
	}

	void videoDecoderDestroy(VideoDecoderD3D11* _decoder)
	{
		BX_UNUSED(_decoder);
	}

	bool videoDecoderDecode(VideoDecoderD3D11* _decoder, const VideoDecoderFrame& _frame, TextureD3D11& _dst)
	{
		BX_UNUSED(_decoder, _frame, _dst);
		return false;
	}
} } // namespace bgfx::d3d11

#	endif // BGFX_CONFIG_VIDEO_DIRECT3D11

#endif // BGFX_CONFIG_RENDERER_DIRECT3D11
