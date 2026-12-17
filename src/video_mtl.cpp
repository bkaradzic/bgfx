/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_METAL
#	include "renderer_mtl.h"
#	include "video_mtl.h"

#	if BGFX_CONFIG_VIDEO_METAL
#		include "video.h"
#		include <VideoToolbox/VideoToolbox.h>
#		include <CoreMedia/CoreMedia.h>
#		include <CoreVideo/CVMetalTextureCache.h>

#		if defined(__MAC_14_0) || defined(__IPHONE_17_0)
#			define BGFX_VIDEO_METAL_AV1 1
#		else
#			define BGFX_VIDEO_METAL_AV1 0
#		endif // defined(__MAC_14_0) || defined(__IPHONE_17_0)

#		if BX_PLATFORM_OSX && defined(__MAC_11_0)
#			define BGFX_VIDEO_METAL_VP9 1
#		else
#			define BGFX_VIDEO_METAL_VP9 0
#		endif // BX_PLATFORM_OSX && defined(__MAC_11_0)

namespace bgfx { namespace mtl
{
	namespace obu
	{
		static constexpr uint32_t kTypeShift             = 3;
		static constexpr uint8_t  kExtensionFlag         = 0x4;
		static constexpr uint8_t  kHasSizeField          = 0x2;
		static constexpr uint32_t kHeaderMaxSize         = 8;
		static constexpr uint8_t  kLeb128ValueMask       = 0x7f;
		static constexpr uint8_t  kLeb128ContinuationBit = 0x80;
		static constexpr uint8_t  kAv1CMarkerVersion     = 0x81;
	}

#if BGFX_VIDEO_METAL_VP9
	static constexpr uint8_t  kVpcCVersion         = 1;
	static constexpr uint8_t  kVpcCUnspecified     = 2;
#endif // BGFX_VIDEO_METAL_VP9

	static constexpr uint32_t kNalLengthSize       = 4;
	static constexpr uint32_t kMaxParameterSets    = 16;
	static constexpr uint8_t  kH264NalUnitTypeMask = 0x1f;

	struct RendererContextMtl;

	void initVideoDecoder();
	PipelineStateMtl* videoGetComputePipelineState(RendererContextMtl* _renderer, ProgramHandle _handle);
	void videoEndEncoding(RendererContextMtl* _renderer);
	MTL::CommandBuffer* videoEnsureCommandBuffer(RendererContextMtl* _renderer);
	MTL::SamplerState* videoGetSamplerState(RendererContextMtl* _renderer, uint64_t _samplerFlags);

	static void freeBlockBxAlloc(void* _refcon, void* _memoryBlock, size_t _sizeInBytes)
	{
		BX_UNUSED(_refcon, _sizeInBytes);

		if (NULL != _memoryBlock)
		{
			bx::freePtr(_memoryBlock);
		}
	}

	template <typename Fn>
	static uint32_t visitAnnexBNalUnits(const uint8_t* _data, uint32_t _size, Fn _visit)
	{
		uint32_t count    = 0;
		uint32_t pos      = 0;
		uint32_t nalStart = UINT32_MAX;

		while (pos + 3 < _size)
		{
			const bool sc4 = true
				&& 0 == _data[pos  ]
				&& 0 == _data[pos+1]
				&& 0 == _data[pos+2]
				&& 1 == _data[pos+3]
				;
			const bool sc3 = true
				&& 0 == _data[pos  ]
				&& 0 == _data[pos+1]
				&& 1 == _data[pos+2]
				;

			if (sc3
			||  sc4)
			{
				const uint32_t scLen = sc4 ? 4 : 3;

				if (UINT32_MAX != nalStart)
				{
					_visit(_data + nalStart, pos - nalStart);
					++count;
				}

				pos     += scLen;
				nalStart = pos;

				continue;
			}

			++pos;
		}

		if (UINT32_MAX != nalStart
		&&  nalStart < _size)
		{
			_visit(_data + nalStart, _size - nalStart);
			++count;
		}

		return count;
	}

	static uint32_t annexBToLengthPrefixed(uint8_t* _out, const uint8_t* _data, uint32_t _size)
	{
		uint32_t outPos = 0;

		visitAnnexBNalUnits(_data, _size, [&](const uint8_t* _nal, uint32_t _nalSize)
		{
			const uint32_t lengthBE = bx::endianSwap(_nalSize);
			bx::memCopy(_out + outPos, &lengthBE, kNalLengthSize);
			outPos += kNalLengthSize;
			bx::memCopy(_out + outPos, _nal, _nalSize);
			outPos += _nalSize;
		});

		return outPos;
	}

	static uint8_t getMatrixCoefficients(CMVideoFormatDescriptionRef _formatDesc)
	{
		CFTypeRef matrix = CMFormatDescriptionGetExtension(_formatDesc, kCMFormatDescriptionExtension_YCbCrMatrix);

		if (NULL != matrix)
		{
			if (CFEqual(matrix, kCMFormatDescriptionYCbCrMatrix_ITU_R_601_4) )
			{
				return h273::MC_BT601;
			}

			if (CFEqual(matrix, kCMFormatDescriptionYCbCrMatrix_SMPTE_240M_1995) )
			{
				return h273::MC_SMPTE240M;
			}

			if (CFEqual(matrix, kCMFormatDescriptionYCbCrMatrix_ITU_R_2020) )
			{
				return h273::MC_BT2020_NCL;
			}
		}

		return h273::MC_BT709;
	}

	static uint8_t parseHevcSpsBitDepth(const uint8_t* _nal, uint32_t _size)
	{
		uint8_t rbsp[256];
		const uint32_t size = stripEmulationPrevention(rbsp, _nal, bx::min<uint32_t>(_size, sizeof(rbsp) ) );

		h265::Bitstream bs;
		bs.init(rbsp, size);

		h265::NALHeader nal;
		h265::SPS       sps = {};

		if (!h265::read_nal_header(&nal, &bs) )
		{
			return 8;
		}

		h265::read_sps(&sps, &bs);

		if (8 < uint32_t(sps.bit_depth_luma_minus8)
		||  8 < uint32_t(sps.bit_depth_chroma_minus8) )
		{
			return 8;
		}

		return getH265BitDepth(sps);
	}

	template <typename Fn>
	static uint32_t visitObus(const uint8_t* _data, uint32_t _size, Fn _visit)
	{
		uint32_t count = 0;

		forEachObu(_data, _size, [&](const av1::OBUHeader& _obu, const uint8_t* _payload)
		{
			const uint8_t* header = _payload - _obu.header_size;
			_visit(_obu.type, _obu.has_extension ? header[1] : uint8_t(0), 0 != _obu.has_extension, _payload, _obu.payload_size);
			count++;
			return true;
		});

		return count;
	}

	static uint32_t writeObuWithSize(uint8_t* _out, av1::OBU_TYPE _type, uint8_t _extension, bool _hasExtension, const uint8_t* _payload, uint32_t _payloadSize)
	{
		uint32_t outPos = 0;

		_out[outPos++] = uint8_t( (_type << obu::kTypeShift) | (_hasExtension ? obu::kExtensionFlag : 0) | obu::kHasSizeField);

		if (_hasExtension)
		{
			_out[outPos++] = _extension;
		}

		uint32_t size = _payloadSize;

		do
		{
			uint8_t byte = uint8_t(size & obu::kLeb128ValueMask);
			size >>= 7;
			_out[outPos++] = uint8_t(byte | (0 != size ? obu::kLeb128ContinuationBit : 0) );
		}
		while (0 != size);

		bx::memCopy(&_out[outPos], _payload, _payloadSize);

		return outPos + _payloadSize;
	}

	static uint32_t av1TemporalUnitToSample(uint8_t* _out, const uint8_t* _data, uint32_t _size)
	{
		uint32_t outPos = 0;

		visitObus(_data, _size, [&](av1::OBU_TYPE _type, uint8_t _extension, bool _hasExtension, const uint8_t* _payload, uint32_t _payloadSize)
		{
			if (av1::OBU_TYPE_TEMPORAL_DELIMITER != _type)
			{
				outPos += writeObuWithSize(&_out[outPos], _type, _extension, _hasExtension, _payload, _payloadSize);
			}
		});

		return outPos;
	}

	struct VideoDecoderMtl
	{
		struct ReorderedPicture
		{
			CVPixelBufferRef pb;
			int32_t          displayOrder;
			int64_t          ptsUs;
			uint32_t         generation;
			float            yuvToRgb[12];
		};

		VideoDecoderMtl()
			: m_renderer(NULL)
			, m_device(NULL)
			, m_formatDesc(NULL)
			, m_session(NULL)
			, m_textureCache(NULL)
			, m_codec(VideoCodec::Count)
			, m_bitDepth(8)
			, m_dstWidth(0)
			, m_dstHeight(0)
			, m_initFlags(0)
			, m_cachedAuBytes(0)
			, m_dtsCounter(0)
			, m_decodeCounter(0)
			, m_displayedSlot(-1)
			, m_prevDisplayedSlot(-1)
			, m_leadingUntilUs(INT64_MIN)
			, m_isStart(true)
			, m_sessionFailed(false)
		{
			bx::memSet(&m_av1, 0, sizeof(m_av1) );
			bx::memSet(&m_vp9, 0, sizeof(m_vp9) );
			bx::memSet(m_yuvToRgb, 0, sizeof(m_yuvToRgb) );

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				m_reorderPool[ii] =
				{
					.pb           = NULL,
					.displayOrder = -1,
					.ptsUs        = 0,
					.generation   = 0,
					.yuvToRgb     = {},
				};
			}
		}

		bool create(const VideoDecoderInit& _init, RendererContextMtl* _renderer, MTL::Device* _device, uint16_t _width, uint16_t _height)
		{
			m_renderer      = _renderer;
			m_device        = _device;
			m_codec         = _init.codec;
			m_dstWidth      = _width;
			m_dstHeight     = _height;
			m_initFlags     = _init.flags;
			m_cachedAuBytes = (0 != _init.cachedAuBytes) ? _init.cachedAuBytes : (4u << 20);
			m_auQueue.configure(m_cachedAuBytes, 0 != (m_initFlags & BGFX_VIDEO_DECODER_INIT_RETAIN) );

			if (!createFormatDescription(_init.parameterSets, _init.parameterSetsSize) )
			{
				return false;
			}

			if (!createSession() )
			{
				CFRelease(m_formatDesc);
				m_formatDesc = NULL;

				return false;
			}

			CVReturn cvr = CVMetalTextureCacheCreate(
				  kCFAllocatorDefault
				, NULL
				, (id<MTLDevice>)_device
				, NULL
				, &m_textureCache
				);

			BX_ASSERT(kCVReturnSuccess == cvr, "CVMetalTextureCacheCreate failed: %d", (int)cvr);
			BX_UNUSED(cvr);

			return true;
		}

		bool createFormatDescription(const uint8_t* _data, uint32_t _size)
		{
			m_formatDesc = NULL;
			m_bitDepth   = 8;

			bool created = false;

			switch (m_codec)
			{
			case VideoCodec::H264:
			case VideoCodec::H265:
				created = createFormatDescriptionFromParameterSets(_data, _size);
				break;

			case VideoCodec::AV1:
				created = createAv1FormatDescription(_data, _size);
				break;

			case VideoCodec::VP9:
				created = createVp9FormatDescription(_data, _size);
				break;

			default:
				break;
			}

			if (!created)
			{
				return false;
			}

			if (VideoCodec::VP9 == m_codec)
			{
				getYuvToRgb(m_yuvToRgb, m_vp9);
			}
			else
			{
				getYuvToRgb(
					  m_yuvToRgb
					, VideoCodec::AV1 == m_codec ? uint8_t(m_av1.color_config.matrix_coefficients) : getMatrixCoefficients(m_formatDesc)
					, false
					, 8 < m_bitDepth ? 10 : 8
					);
			}

			return true;
		}

		bool hasParameterSet(const uint8_t* _nal, uint32_t _nalSize) const
		{
			size_t count = 1;

			for (size_t ii = 0; ii < count; ++ii)
			{
				const uint8_t* ps     = NULL;
				size_t         psSize = 0;
				OSStatus       status = noErr;

				if (VideoCodec::H265 == m_codec)
				{
					if (__builtin_available(macOS 10.13, iOS 11.0, tvOS 11.0, *) )
					{
						status = CMVideoFormatDescriptionGetHEVCParameterSetAtIndex(m_formatDesc, ii, &ps, &psSize, &count, NULL);
					}
					else
					{
						return false;
					}
				}
				else
				{
					status = CMVideoFormatDescriptionGetH264ParameterSetAtIndex(m_formatDesc, ii, &ps, &psSize, &count, NULL);
				}

				if (noErr != status)
				{
					return false;
				}

				if (_nalSize == psSize
				&&  0 == bx::memCmp(_nal, ps, _nalSize) )
				{
					return true;
				}
			}

			return false;
		}

		bool hasNewSequence(const uint8_t* _data, uint32_t _size) const
		{
			if (!peekAuIsKey(m_codec, _data, _size) )
			{
				return false;
			}

			if (VideoCodec::H264 != m_codec
			&&  VideoCodec::H265 != m_codec)
			{
				return true;
			}

			bool result = false;

			visitAnnexBNalUnits(_data, _size, [&](const uint8_t* _nal, uint32_t _nalSize)
			{
				if (0 == _nalSize)
				{
					return;
				}

				const bool isSps = VideoCodec::H265 == m_codec
					? h265::NAL_UNIT_TYPE_SPS == getH265NalType(_nal, _nalSize)
					: h264::NAL_UNIT_TYPE_SPS == (_nal[0] & kH264NalUnitTypeMask)
					;

				result = result || (isSps && !hasParameterSet(_nal, _nalSize) );
			});

			return result;
		}

		void updateFormatDescription(const uint8_t* _data, uint32_t _size)
		{
			if (!hasNewSequence(_data, _size) )
			{
				return;
			}

			const CMVideoFormatDescriptionRef prevFormatDesc = m_formatDesc;
			const av1::SequenceHeader         prevAv1        = m_av1;
			const Vp9Sequence                 prevVp9        = m_vp9;
			const uint8_t                     prevBitDepth   = m_bitDepth;

			float prevYuvToRgb[BX_COUNTOF(m_yuvToRgb)];
			bx::memCopy(prevYuvToRgb, m_yuvToRgb, sizeof(m_yuvToRgb) );

			if (!createFormatDescription(_data, _size)
			||  CMFormatDescriptionEqual(m_formatDesc, prevFormatDesc) )
			{
				if (NULL != m_formatDesc)
				{
					CFRelease(m_formatDesc);
				}

				m_formatDesc = prevFormatDesc;
				m_av1        = prevAv1;
				m_vp9        = prevVp9;
				m_bitDepth   = prevBitDepth;
				bx::memCopy(m_yuvToRgb, prevYuvToRgb, sizeof(m_yuvToRgb) );

				return;
			}

			destroySession();
			CFRelease(prevFormatDesc);
		}

		bool createFormatDescriptionFromParameterSets(const uint8_t* _data, uint32_t _size)
		{
			const uint8_t* psPtrs[kMaxParameterSets];
			size_t         psSize[kMaxParameterSets];
			uint32_t       psCount = 0;
			const bool     isHevc  = VideoCodec::H265 == m_codec;

			visitAnnexBNalUnits(_data, _size, [&](const uint8_t* _nal, uint32_t _nalSize)
			{
				if (0 == _nalSize
				||  psCount >= BX_COUNTOF(psPtrs) )
				{
					return;
				}

				bool keep = false;

				if (isHevc)
				{
					const uint8_t nalType = getH265NalType(_nal, _nalSize);
					keep = bx::isInRange<uint8_t>(nalType, h265::NAL_UNIT_TYPE_VPS, h265::NAL_UNIT_TYPE_PPS);

					if (h265::NAL_UNIT_TYPE_SPS == nalType)
					{
						m_bitDepth = bx::max(m_bitDepth, parseHevcSpsBitDepth(_nal, _nalSize) );
					}
				}
				else
				{
					const uint8_t nalType = _nal[0] & kH264NalUnitTypeMask;
					keep = h264::NAL_UNIT_TYPE_SPS == nalType
						|| h264::NAL_UNIT_TYPE_PPS == nalType
						;
				}

				if (keep)
				{
					psPtrs[psCount] = _nal;
					psSize[psCount] = _nalSize;
					++psCount;
				}
			});

			if (0 == psCount)
			{
				BX_TRACE("VideoDecoderMtl: no parameter set NAL units found (codec=%d).", int(m_codec) );
				return false;
			}

			OSStatus status = noErr;

			if (isHevc)
			{
				if (__builtin_available(macOS 10.13, iOS 11.0, tvOS 11.0, *) )
				{
					status = CMVideoFormatDescriptionCreateFromHEVCParameterSets(
						  kCFAllocatorDefault
						, psCount
						, psPtrs
						, psSize
						, kNalLengthSize
						, NULL
						, &m_formatDesc
						);
				}
				else
				{
					BX_TRACE("VideoDecoderMtl: HEVC requires macOS 10.13+.");
					return false;
				}
			}
			else
			{
				status = CMVideoFormatDescriptionCreateFromH264ParameterSets(
					  kCFAllocatorDefault
					, psCount
					, psPtrs
					, psSize
					, kNalLengthSize
					, &m_formatDesc
					);
			}

			if (noErr != status
			||  NULL == m_formatDesc)
			{
				BX_TRACE("VideoDecoderMtl: CMVideoFormatDescriptionCreateFrom%sParameterSets failed: %d"
					, isHevc ? "HEVC" : "H264"
					, (int)status
					);

				return false;
			}

			return true;
		}

		bool createAv1FormatDescription(const uint8_t* _data, uint32_t _size)
		{
#if BGFX_VIDEO_METAL_AV1
			const uint8_t* seqPayload     = NULL;
			uint32_t       seqPayloadSize = 0;
			uint8_t        seqExtension   = 0;
			bool           seqHasExtension = false;

			visitObus(_data, _size, [&](av1::OBU_TYPE _type, uint8_t _extension, bool _hasExtension, const uint8_t* _payload, uint32_t _payloadSize)
			{
				if (av1::OBU_TYPE_SEQUENCE_HEADER == _type
				&&  NULL == seqPayload)
				{
					seqPayload      = _payload;
					seqPayloadSize  = _payloadSize;
					seqExtension    = _extension;
					seqHasExtension = _hasExtension;
				}
			});

			av1::Bitstream seqBs;
			seqBs.init(seqPayload, seqPayloadSize);

			if (NULL == seqPayload
			||  !av1::read_sequence_header(&m_av1, &seqBs) )
			{
				BX_TRACE("VideoDecoderMtl: no AV1 sequence header OBU found.");
				return false;
			}

			m_bitDepth = 8 < m_av1.BitDepth ? 10 : 8;

			const auto& color = m_av1.color_config;

			const uint8_t av1c[4] =
			{
				obu::kAv1CMarkerVersion,
				uint8_t( (m_av1.seq_profile << 5) | m_av1.seq_level_idx[0]),
				uint8_t(0
					| (m_av1.seq_tier[0]              << 7)
					| (uint32_t(8 < m_av1.BitDepth)   << 6)
					| (uint32_t(12 == m_av1.BitDepth) << 5)
					| (color.mono_chrome              << 4)
					| (color.subsampling_x            << 3)
					| (color.subsampling_y            << 2)
					|  color.chroma_sample_position
					),
				0,
			};

			uint8_t* seqObu = (uint8_t*)bx::allocPtr(g_allocatorBlk, seqPayloadSize + obu::kHeaderMaxSize);
			const uint32_t seqObuSize = writeObuWithSize(seqObu, av1::OBU_TYPE_SEQUENCE_HEADER, seqExtension, seqHasExtension, seqPayload, seqPayloadSize);

			CFMutableDataRef av1cData = CFDataCreateMutable(kCFAllocatorDefault, 0);
			CFDataAppendBytes(av1cData, av1c, sizeof(av1c) );
			CFDataAppendBytes(av1cData, seqObu, seqObuSize);
			bx::freePtr(seqObu);

			return createAtomFormatDescription(
				  kCMVideoCodecType_AV1
				, CFSTR("av1C")
				, av1cData
				, int32_t(m_av1.max_frame_width_minus_1 + 1)
				, int32_t(m_av1.max_frame_height_minus_1 + 1)
				);
#else
			BX_UNUSED(_data, _size);
			return false;
#endif // BGFX_VIDEO_METAL_AV1
		}

		bool createVp9FormatDescription(const uint8_t* _data, uint32_t _size)
		{
#if BGFX_VIDEO_METAL_VP9
			if (!peekVp9Sequence(_data, _size, m_vp9)
			||  !isVp9SequenceDecodable(m_vp9) )
			{
				BX_TRACE("VideoDecoderMtl: no decodable VP9 key frame found.");
				return false;
			}

			m_bitDepth = 8 < m_vp9.color.BitDepth ? 10 : 8;

			const uint8_t vpcc[] =
			{
				kVpcCVersion, 0, 0, 0,
				uint8_t(m_vp9.profile),
				0,
				uint8_t( (m_vp9.color.BitDepth << 4) | (0 != m_vp9.color.color_range) ),
				kVpcCUnspecified,
				kVpcCUnspecified,
				getMatrixCoefficients(m_vp9),
				0, 0,
			};

			CFMutableDataRef vpccData = CFDataCreateMutable(kCFAllocatorDefault, 0);
			CFDataAppendBytes(vpccData, vpcc, sizeof(vpcc) );

			return createAtomFormatDescription(
				  kCMVideoCodecType_VP9
				, CFSTR("vpcC")
				, vpccData
				, m_vp9.width
				, m_vp9.height
				);
#else
			BX_UNUSED(_data, _size);
			return false;
#endif // BGFX_VIDEO_METAL_VP9
		}

		bool createAtomFormatDescription(CMVideoCodecType _codecType, CFStringRef _atomName, CFMutableDataRef _atom, int32_t _width, int32_t _height)
		{
			const void* atomKeys[]   = { _atomName };
			const void* atomValues[] = { _atom };
			CFDictionaryRef atoms = CFDictionaryCreate(
				  kCFAllocatorDefault
				, atomKeys
				, atomValues
				, 1
				, &kCFTypeDictionaryKeyCallBacks
				, &kCFTypeDictionaryValueCallBacks
				);
			CFRelease(_atom);

			const void* extKeys[]   = { kCMFormatDescriptionExtension_SampleDescriptionExtensionAtoms };
			const void* extValues[] = { atoms };
			CFDictionaryRef extensions = CFDictionaryCreate(
				  kCFAllocatorDefault
				, extKeys
				, extValues
				, 1
				, &kCFTypeDictionaryKeyCallBacks
				, &kCFTypeDictionaryValueCallBacks
				);
			CFRelease(atoms);

			const OSStatus status = CMVideoFormatDescriptionCreate(
				  kCFAllocatorDefault
				, _codecType
				, _width
				, _height
				, extensions
				, &m_formatDesc
				);
			CFRelease(extensions);

			if (noErr != status
			||  NULL == m_formatDesc)
			{
				BX_TRACE("VideoDecoderMtl: CMVideoFormatDescriptionCreate failed: %d", (int)status);
				return false;
			}

			return true;
		}

		bool createSession()
		{
			const int32_t pixelFormat = 8 < m_bitDepth
				? kCVPixelFormatType_420YpCbCr10BiPlanarVideoRange
				: kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange
				;

			CFNumberRef     pixelFormatNum = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &pixelFormat);
			CFDictionaryRef ioSurfaceProps = CFDictionaryCreate(kCFAllocatorDefault, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);

			const void* keys[]   = { kCVPixelBufferPixelFormatTypeKey, kCVPixelBufferMetalCompatibilityKey, kCVPixelBufferIOSurfacePropertiesKey };
			const void* values[] = { pixelFormatNum,                  kCFBooleanTrue,                      ioSurfaceProps                      };
			CFDictionaryRef destAttrs = CFDictionaryCreate(
				  kCFAllocatorDefault
				, keys
				, values
				, BX_COUNTOF(keys)
				, &kCFTypeDictionaryKeyCallBacks
				, &kCFTypeDictionaryValueCallBacks
				);
			CFRelease(pixelFormatNum);
			CFRelease(ioSurfaceProps);

			VTDecompressionOutputCallbackRecord callback;
			callback.decompressionOutputCallback = &VideoDecoderMtl::decodeOutputCallback;
			callback.decompressionOutputRefCon   = this;

			OSStatus status = VTDecompressionSessionCreate(
				  kCFAllocatorDefault
				, m_formatDesc
				, NULL
				, destAttrs
				, &callback
				, &m_session
				);

			CFRelease(destAttrs);

			if (noErr != status
			||  NULL == m_session)
			{
				BX_TRACE("VideoDecoderMtl: VTDecompressionSessionCreate failed: %d", (int)status);
				m_session = NULL;
				return false;
			}

			VTSessionSetProperty(m_session, kVTDecompressionPropertyKey_RealTime, kCFBooleanFalse);

			return true;
		}

		void destroySession()
		{
			if (NULL != m_session)
			{
				VTDecompressionSessionWaitForAsynchronousFrames(m_session);
				VTDecompressionSessionInvalidate(m_session);
				CFRelease(m_session);
				m_session = NULL;
			}
		}

		void releasePicture(uint32_t _poolIdx)
		{
			ReorderedPicture& pic = m_reorderPool[_poolIdx];

			bx::MutexScope lock(m_poolMutex);

			if (NULL != pic.pb)
			{
				CFRelease(pic.pb);
			}

			pic.pb           = NULL;
			pic.displayOrder = -1;
			pic.ptsUs        = 0;
			++pic.generation;
		}

		CVPixelBufferRef acquirePicture(uint32_t _poolIdx)
		{
			bx::MutexScope lock(m_poolMutex);

			CVPixelBufferRef pb = m_reorderPool[_poolIdx].pb;

			if (NULL != pb)
			{
				CFRetain(pb);
			}

			return pb;
		}

		bool takeSessionFailed()
		{
			bx::MutexScope lock(m_poolMutex);

			const bool failed = m_sessionFailed;
			m_sessionFailed = false;

			return failed;
		}

		void waitForPendingFrames()
		{
			if (NULL != m_session)
			{
				VTDecompressionSessionWaitForAsynchronousFrames(m_session);
			}
		}

		void releasePictures()
		{
			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				releasePicture(ii);
			}
		}

		void resetForSet()
		{
			waitForPendingFrames();

			if (m_auQueue.isRetaining() )
			{
				m_auQueue.rewindTo(m_auQueue.size() );
			}
			else
			{
				m_auQueue.clear();
			}

			releasePictures();

			m_displayedSlot     = -1;
			m_prevDisplayedSlot = -1;
		}

		bool isLeading(const uint8_t* _data, uint32_t _size, int64_t _ptsUs)
		{
			if (m_isStart)
			{
				m_isStart = false;

				if (VideoCodec::H264 == m_codec
				&&  !peekAuIsIdr(_data, _size) )
				{
					destroySession();
					m_leadingUntilUs = _ptsUs;
				}

				return false;
			}

			if (_ptsUs < m_leadingUntilUs)
			{
				return true;
			}

			m_leadingUntilUs = INT64_MIN;
			return false;
		}

		void destroy()
		{
			destroySession();
			releasePictures();
			m_auQueue.clear();

			if (NULL != m_textureCache)
			{
				CVMetalTextureCacheFlush(m_textureCache, 0);
				CFRelease(m_textureCache);
				m_textureCache = NULL;
			}

			if (NULL != m_formatDesc)
			{
				CFRelease(m_formatDesc);
				m_formatDesc = NULL;
			}
		}

		bool decode(const VideoDecoderFrame& _frame, MTL::Texture* _dst)
		{
			if (NULL == m_formatDesc)
			{
				return false;
			}

			if (0 != (_frame.flags & BGFX_VIDEO_DECODE_FRAME_SET) )
			{
				resetForSet();
				m_isStart        = true;
				m_leadingUntilUs = INT64_MIN;
			}

			if (NULL != _frame.bitstream
			&&  0 != _frame.numAus)
			{
				const uint8_t* bs = _frame.bitstream;

				for (uint32_t ii = 0; ii < _frame.numAus; ++ii)
				{
					const uint32_t auSize = _frame.aus[ii].size;

					if (!isLeading(bs, auSize, _frame.aus[ii].ptsUs) )
					{
						m_auQueue.enqueue(bs, auSize, _frame.aus[ii].ptsUs, peekAuIsKey(m_codec, bs, auSize) );
					}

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

				bgfx::pickDisplaySlotForTime(
					  adjustedClock
					, m_reorderPool
					, kVideoMaxReorderInFlight
					, m_displayedSlot
					, m_prevDisplayedSlot
					, m_auQueue.empty()
					, [this, _dst](uint32_t _slot)
					{
						dispatchYuvToRgb(_slot, _dst);
					});
			}

			return true;
		}

		bool decodeOneAU(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			if (takeSessionFailed() )
			{
				destroySession();
			}

			updateFormatDescription(_bitstream, _bitstreamSize);

			if (NULL == m_session
			&&  !createSession() )
			{
				return false;
			}

			uint8_t* sampleBytes = NULL;
			uint32_t sampleSize  = 0;

			if (VideoCodec::AV1 == m_codec)
			{
				const uint32_t numObus = visitObus(_bitstream, _bitstreamSize, [](av1::OBU_TYPE, uint8_t, bool, const uint8_t*, uint32_t) {});
				sampleBytes = (uint8_t*)bx::allocPtr(g_allocatorBlk, _bitstreamSize + obu::kHeaderMaxSize*numObus);
				sampleSize  = av1TemporalUnitToSample(sampleBytes, _bitstream, _bitstreamSize);
			}
			else if (VideoCodec::VP9 == m_codec)
			{
				if (0 == _bitstreamSize)
				{
					return false;
				}

				sampleBytes = (uint8_t*)bx::allocPtr(g_allocatorBlk, _bitstreamSize);
				sampleSize  = _bitstreamSize;
				bx::memCopy(sampleBytes, _bitstream, _bitstreamSize);
			}
			else
			{
				const uint32_t numNals = visitAnnexBNalUnits(_bitstream, _bitstreamSize, [](const uint8_t*, uint32_t) {});
				sampleBytes = (uint8_t*)bx::allocPtr(g_allocatorBlk, _bitstreamSize + kNalLengthSize*numNals);
				sampleSize  = annexBToLengthPrefixed(sampleBytes, _bitstream, _bitstreamSize);
			}

			if (0 == sampleSize)
			{
				bx::freePtr(sampleBytes);
				return false;
			}

			CMBlockBufferCustomBlockSource customSource = {};
			customSource.version   = kCMBlockBufferCustomBlockSourceVersion;
			customSource.FreeBlock = freeBlockBxAlloc;

			CMBlockBufferRef blockBuffer = NULL;
			OSStatus status = CMBlockBufferCreateWithMemoryBlock(
				  kCFAllocatorDefault
				, sampleBytes
				, sampleSize
				, kCFAllocatorNull
				, &customSource
				, 0
				, sampleSize
				, 0
				, &blockBuffer
				);

			if (noErr != status)
			{
				bx::freePtr(sampleBytes);
				return false;
			}

			const size_t  sampleSizes[] = { sampleSize };
			const int64_t dtsUs         = int64_t(++m_dtsCounter * 1000ull);

			const CMSampleTimingInfo timing =
			{
				.duration              = kCMTimeInvalid,
				.presentationTimeStamp = CMTimeMake(_ptsUs, 1000000),
				.decodeTimeStamp       = CMTimeMake(dtsUs,  1000000),
			};

			CMSampleBufferRef sampleBuffer = NULL;
			status = CMSampleBufferCreate(
				  kCFAllocatorDefault
				, blockBuffer
				, true
				, NULL
				, NULL
				, m_formatDesc
				, 1
				, 1, &timing
				, 1, sampleSizes
				, &sampleBuffer
				);

			CFRelease(blockBuffer);

			if (noErr != status)
			{
				return false;
			}

			uintptr_t refCon = kVideoMaxReorderInFlight;

			const bool shown = false
				|| VideoCodec::VP9 != m_codec
				|| peekVp9AuIsShown(_bitstream, _bitstreamSize)
				;

			uint32_t poolIdx = kVideoMaxReorderInFlight;

			if (shown)
			{
				poolIdx = pickReorderSlotOrEvictOldest(m_reorderPool, kVideoMaxReorderInFlight);
				releasePicture(poolIdx);

				ReorderedPicture& pic = m_reorderPool[poolIdx];
				pic.displayOrder = int32_t(m_decodeCounter++ & 0x7fffffff);
				pic.ptsUs        = _ptsUs;
				bx::memCopy(pic.yuvToRgb, m_yuvToRgb, sizeof(m_yuvToRgb) );

				refCon = (uintptr_t(pic.generation) << 32) | uintptr_t(poolIdx);
			}

			VTDecodeInfoFlags infoFlags = 0;
			status = VTDecompressionSessionDecodeFrame(
				  m_session
				, sampleBuffer
				, kVTDecodeFrame_EnableAsynchronousDecompression
				, (void*)refCon
				, &infoFlags
				);

			CFRelease(sampleBuffer);

			if (noErr != status)
			{
				BX_TRACE("VideoDecoderMtl: VTDecompressionSessionDecodeFrame failed: %d", (int)status);

				if (shown)
				{
					releasePicture(poolIdx);
				}

				destroySession();
				return false;
			}

			return true;
		}

		void dispatchYuvToRgb(uint32_t _poolIdx, MTL::Texture* _dst)
		{
			BX_ASSERT(NULL != g_videoDecode, "Video decode program not initialized.");
			BX_ASSERT(_poolIdx < kVideoMaxReorderInFlight, "Reorder pool index out of range.");

			if (NULL == _dst)
			{
				return;
			}

			CVPixelBufferRef pic = acquirePicture(_poolIdx);

			if (NULL == pic)
			{
				waitForPendingFrames();
				pic = acquirePicture(_poolIdx);
			}

			if (NULL == pic)
			{
				return;
			}

			const size_t yWidth  = CVPixelBufferGetWidthOfPlane (pic, 0);
			const size_t yHeight = CVPixelBufferGetHeightOfPlane(pic, 0);
			const size_t cWidth  = CVPixelBufferGetWidthOfPlane (pic, 1);
			const size_t cHeight = CVPixelBufferGetHeightOfPlane(pic, 1);
			const bool   is10Bit = kCVPixelFormatType_420YpCbCr10BiPlanarVideoRange == CVPixelBufferGetPixelFormatType(pic);

			CVMetalTextureRef yMtlTex = NULL;
			CVMetalTextureRef cMtlTex = NULL;

			CVReturn cvr = CVMetalTextureCacheCreateTextureFromImage(
				  kCFAllocatorDefault
				, m_textureCache
				, pic
				, NULL
				, is10Bit ? MTLPixelFormatR16Unorm : MTLPixelFormatR8Unorm
				, yWidth, yHeight, 0
				, &yMtlTex
				);

			if (kCVReturnSuccess != cvr
			||  NULL == yMtlTex)
			{
				BX_TRACE("VideoDecoderMtl: Y plane texture create failed: %d", (int)cvr);
				CFRelease(pic);
				return;
			}

			cvr = CVMetalTextureCacheCreateTextureFromImage(
				  kCFAllocatorDefault
				, m_textureCache
				, pic
				, NULL
				, is10Bit ? MTLPixelFormatRG16Unorm : MTLPixelFormatRG8Unorm
				, cWidth, cHeight, 1
				, &cMtlTex
				);

			if (kCVReturnSuccess != cvr
			||  NULL == cMtlTex)
			{
				BX_TRACE("VideoDecoderMtl: CbCr plane texture create failed: %d", (int)cvr);
				CFRelease(yMtlTex);
				CFRelease(pic);
				return;
			}

			const TextureFormat::Enum dstFormat = MTL::PixelFormatRGBA16Float == _dst->pixelFormat()
				? TextureFormat::RGBA16F
				: TextureFormat::RGBA8
				;

			PipelineStateMtl* pso = videoGetComputePipelineState(m_renderer, g_videoDecode->getProgram(dstFormat) );

			if (NULL == pso)
			{
				CFRelease(yMtlTex);
				CFRelease(cMtlTex);
				CFRelease(pic);
				return;
			}

			MTL::Texture* yTex = (MTL::Texture*)CVMetalTextureGetTexture(yMtlTex);
			MTL::Texture* cTex = (MTL::Texture*)CVMetalTextureGetTexture(cMtlTex);

			videoEndEncoding(m_renderer);

			MTL::CommandBuffer* cmdBuf = videoEnsureCommandBuffer(m_renderer);

			MTL::ComputeCommandEncoder* cce = cmdBuf->computeCommandEncoder();
			cce->setComputePipelineState(pso->m_cps);

			MTL::SamplerState* linearClamp = videoGetSamplerState(m_renderer, 0
				| BGFX_SAMPLER_U_CLAMP
				| BGFX_SAMPLER_V_CLAMP
				| BGFX_SAMPLER_W_CLAMP
				);

			cce->setTexture(_dst, 0);
			cce->setTexture(yTex, 1);
			cce->setSamplerState(linearClamp, 1);
			cce->setTexture(cTex, 2);
			cce->setSamplerState(linearClamp, 2);
			cce->setBytes(m_reorderPool[_poolIdx].yuvToRgb, sizeof(m_reorderPool[_poolIdx].yuvToRgb), 0);

			const MTL::Size threadsPerGroup = MTL::Size::Make(8, 8, 1);
			const MTL::Size groupCount      = MTL::Size::Make(
				  (m_dstWidth  + 7) / 8
				, (m_dstHeight + 7) / 8
				, 1
				);
			cce->dispatchThreadgroups(groupCount, threadsPerGroup);
			cce->endEncoding();

			MTL::HandlerFunction releaseRefs = [pic, yMtlTex, cMtlTex](MTL::CommandBuffer*)
			{
				CFRelease(yMtlTex);
				CFRelease(cMtlTex);
				CFRelease(pic);
			};

			cmdBuf->addCompletedHandler(releaseRefs);
		}

		static void decodeOutputCallback(
			  void* _refCon
			, void* _sourceFrameRefCon
			, OSStatus _status
			, VTDecodeInfoFlags _infoFlags
			, CVImageBufferRef _imageBuffer
			, CMTime /*_pts*/
			, CMTime /*_duration*/
			)
		{
			VideoDecoderMtl* self       = (VideoDecoderMtl*)_refCon;
			const uintptr_t  refCon     = uintptr_t(_sourceFrameRefCon);
			const uint32_t   poolIdx    = uint32_t(refCon & UINT32_MAX);
			const uint32_t   generation = uint32_t(refCon >> 32);

			bx::MutexScope lock(self->m_poolMutex);

			if (noErr != _status)
			{
				self->m_sessionFailed = true;
				return;
			}

			if (NULL == _imageBuffer
			||  0 != (_infoFlags & kVTDecodeInfo_FrameDropped)
			||  kVideoMaxReorderInFlight <= poolIdx)
			{
				return;
			}

			ReorderedPicture& pic = self->m_reorderPool[poolIdx];

			if (generation != pic.generation)
			{
				return;
			}

			if (NULL != pic.pb)
			{
				CFRelease(pic.pb);
			}

			pic.pb = (CVPixelBufferRef)CFRetain(_imageBuffer);
		}

		RendererContextMtl* m_renderer;
		MTL::Device*        m_device;

		CMVideoFormatDescriptionRef m_formatDesc;
		VTDecompressionSessionRef   m_session;
		CVMetalTextureCacheRef      m_textureCache;

		bx::Mutex         m_poolMutex;
		AuQueue           m_auQueue;
		ReorderedPicture  m_reorderPool[kVideoMaxReorderInFlight];
		av1::SequenceHeader m_av1;
		Vp9Sequence       m_vp9;
		VideoCodec::Enum  m_codec;
		uint8_t           m_bitDepth;
		uint16_t          m_dstWidth;
		uint16_t          m_dstHeight;
		uint32_t          m_initFlags;
		uint32_t          m_cachedAuBytes;
		uint64_t          m_dtsCounter;
		uint32_t          m_decodeCounter;
		int32_t           m_displayedSlot;
		int32_t           m_prevDisplayedSlot;
		int64_t           m_leadingUntilUs;
		bool              m_isStart;
		bool              m_sessionFailed;
		float             m_yuvToRgb[12];
	};

	VideoDecoderMtl* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextMtl* _renderer, MTL::Device* _device, uint16_t _width, uint16_t _height)
	{
		VideoDecoderMtl* decoder = BX_NEW_PTR(g_allocatorBlk, VideoDecoderMtl);

		if (!decoder->create(_init, _renderer, _device, _width, _height) )
		{
			decoder->destroy();
			bx::deletePtr(decoder);

			return NULL;
		}

		return decoder;
	}

	void videoDecoderDestroy(VideoDecoderMtl* _decoder)
	{
		if (NULL != _decoder)
		{
			_decoder->destroy();
			bx::deletePtr(_decoder);
		}
	}

	bool videoDecoderDecode(VideoDecoderMtl* _decoder, const VideoDecoderFrame& _frame, MTL::Texture* _dst)
	{
		return _decoder->decode(_frame, _dst);
	}

	struct CodecProbe
	{
		VideoCodec::Enum codec;
		CMVideoCodecType cmType;
		uint32_t         bitDepths;
		uint32_t         chroma;
	};

	static const CodecProbe s_probes[] =
	{
		{ VideoCodec::H264, kCMVideoCodecType_H264, BGFX_CAPS_VIDEO_CODEC_BIT_8,                                BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
		{ VideoCodec::H265, kCMVideoCodecType_HEVC, BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_BIT_10, BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
#if BGFX_VIDEO_METAL_AV1
		{ VideoCodec::AV1,  kCMVideoCodecType_AV1,  BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_BIT_10, BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
#endif // BGFX_VIDEO_METAL_AV1
#if BGFX_VIDEO_METAL_VP9
		{ VideoCodec::VP9,  kCMVideoCodecType_VP9,  BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_BIT_10, BGFX_CAPS_VIDEO_CODEC_CHROMA_420 },
#endif // BGFX_VIDEO_METAL_VP9
	};

	void initVideoDecoder()
	{
		bool anySupported = false;

#if BGFX_VIDEO_METAL_VP9
		if (__builtin_available(macOS 11.0, *) )
		{
			VTRegisterSupplementalVideoDecoderIfAvailable(kCMVideoCodecType_VP9);
		}
#endif // BGFX_VIDEO_METAL_VP9

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_probes); ++ii)
		{
			const CodecProbe& probe = s_probes[ii];
			bool supported = false;

			if (__builtin_available(macOS 10.13, iOS 11.0, tvOS 11.0, *) )
			{
				supported = VTIsHardwareDecodeSupported(probe.cmType);
			}

			if (supported)
			{
				g_caps.codecs[probe.codec] = probe.bitDepths | probe.chroma;
				anySupported = true;

				BX_TRACE("[MTL] Video decode supported: codec = %d caps = 0x%08x"
					, probe.codec
					, g_caps.codecs[probe.codec]
					);
			}
		}

		if (anySupported)
		{
			g_caps.supported |= BGFX_CAPS_VIDEO_DECODE;

			const TextureFormat::Enum dstFormats[] =
			{
				TextureFormat::BGRA8,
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
	}

} } // namespace bgfx::mtl

#else

namespace bgfx { namespace mtl
{
	void initVideoDecoder()
	{
	}

	VideoDecoderMtl* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextMtl* _renderer, MTL::Device* _device, uint16_t _width, uint16_t _height)
	{
		BX_UNUSED(_init, _renderer, _device, _width, _height);
		return NULL;
	}

	void videoDecoderDestroy(VideoDecoderMtl* _decoder)
	{
		BX_UNUSED(_decoder);
	}

	bool videoDecoderDecode(VideoDecoderMtl* _decoder, const VideoDecoderFrame& _frame, MTL::Texture* _dst)
	{
		BX_UNUSED(_decoder, _frame, _dst);
		return false;
	}

} } // namespace bgfx::mtl

#	endif // BGFX_CONFIG_VIDEO_METAL

#endif // BGFX_CONFIG_RENDERER_METAL
