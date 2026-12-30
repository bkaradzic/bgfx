/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_VULKAN
#	include "renderer_vk.h"
#	include "video_vk.h"

#	if BGFX_CONFIG_VIDEO_MEDIACODEC
#		include "video.h"
#		include "cs_yuv_to_rgb_ycbcr.bin.h"
#		include "cs_yuv_to_rgb_ycbcr_float.bin.h"
#		include "cs_yuv_to_rgb_ycbcr_rgb10a2.bin.h"

#		include <bx/os.h>
#		include <bx/timer.h>

#		include <android/hardware_buffer.h>
#		include <media/NdkImageReader.h>
#		include <media/NdkMediaCodec.h>

namespace bgfx { namespace vk
{
	struct RendererContextVK;

	// NDK r27 has no NdkMediaCodecInfo.h, its API 36 functions are loaded at runtime.
	struct MediaCodecInfo;
	struct MediaCodecVideoCapabilities;

	struct MediaCodecIntRange
	{
		int32_t lower;
		int32_t upper;
	};

	constexpr int32_t kMediaCodecTypeHardwareAccelerated = 2;

	bool videoIsExtensionSupported(RendererContextVK* _renderer, const char* _name);
	int32_t videoSelectMemoryType(RendererContextVK* _renderer, uint32_t _typeBits, uint32_t _flags);
	VkCommandBuffer videoGetCommandBuffer(RendererContextVK* _renderer);
	void videoRelease(RendererContextVK* _renderer, VkImageView& _obj);
	void videoRelease(RendererContextVK* _renderer, VkImage& _obj);
	void videoRelease(RendererContextVK* _renderer, VkDeviceMemory& _obj);
	void videoReleaseCallback(RendererContextVK* _renderer, void (*_fn)(void*), void* _userData);

	static VideoBindingVK s_videoVK;

#		define BGFX_MEDIANDK_IMPORT                                   \
			BGFX_MEDIANDK_FUNC(AMediaCodec_createCodecByName);         \
			BGFX_MEDIANDK_FUNC(AMediaCodec_createDecoderByType);       \
			BGFX_MEDIANDK_FUNC(AMediaCodec_getName);                   \
			BGFX_MEDIANDK_FUNC(AMediaCodec_releaseName);               \
			BGFX_MEDIANDK_FUNC(AMediaCodec_configure);                 \
			BGFX_MEDIANDK_FUNC(AMediaCodec_start);                     \
			BGFX_MEDIANDK_FUNC(AMediaCodec_stop);                      \
			BGFX_MEDIANDK_FUNC(AMediaCodec_flush);                     \
			BGFX_MEDIANDK_FUNC(AMediaCodec_delete);                    \
			BGFX_MEDIANDK_FUNC(AMediaCodec_dequeueInputBuffer);        \
			BGFX_MEDIANDK_FUNC(AMediaCodec_getInputBuffer);            \
			BGFX_MEDIANDK_FUNC(AMediaCodec_queueInputBuffer);          \
			BGFX_MEDIANDK_FUNC(AMediaCodec_dequeueOutputBuffer);       \
			BGFX_MEDIANDK_FUNC(AMediaCodec_releaseOutputBuffer);       \
			BGFX_MEDIANDK_FUNC(AMediaFormat_new);                      \
			BGFX_MEDIANDK_FUNC(AMediaFormat_delete);                   \
			BGFX_MEDIANDK_FUNC(AMediaFormat_setString);                \
			BGFX_MEDIANDK_FUNC(AMediaFormat_setInt32);                 \
			BGFX_MEDIANDK_FUNC(AMediaFormat_setBuffer);                \
			BGFX_MEDIANDK_FUNC(AImageReader_newWithUsage);             \
			BGFX_MEDIANDK_FUNC(AImageReader_delete);                   \
			BGFX_MEDIANDK_FUNC(AImageReader_getWindow);                \
			BGFX_MEDIANDK_FUNC(AImageReader_acquireNextImage);         \
			BGFX_MEDIANDK_FUNC(AImage_delete);                         \
			BGFX_MEDIANDK_FUNC(AImage_getTimestamp);                   \
			BGFX_MEDIANDK_FUNC(AImage_getHardwareBuffer);              \

#		define BGFX_ANDROID_IMPORT                                    \
			BGFX_ANDROID_FUNC(AHardwareBuffer_describe);               \

	struct MediaNdk
	{
#		define BGFX_MEDIANDK_FUNC(_func) decltype(&::_func) _func
#		define BGFX_ANDROID_FUNC(_func)  decltype(&::_func) _func
BGFX_MEDIANDK_IMPORT
BGFX_ANDROID_IMPORT
#		undef BGFX_ANDROID_FUNC
#		undef BGFX_MEDIANDK_FUNC

		int             (*AHardwareBuffer_getId)(const AHardwareBuffer*, uint64_t*); // API 31
		media_status_t  (*AMediaCodecStore_findNextDecoderForFormat)(const AMediaFormat*, const MediaCodecInfo**);
		const char*     (*AMediaCodecInfo_getCanonicalName)(const MediaCodecInfo*);
		int32_t         (*AMediaCodecInfo_getMediaCodecInfoType)(const MediaCodecInfo*);
		int32_t         (*AMediaCodecInfo_isFeatureRequired)(const MediaCodecInfo*, const char*);
		media_status_t  (*AMediaCodecInfo_getVideoCapabilities)(const MediaCodecInfo*, const MediaCodecVideoCapabilities**);
		media_status_t  (*ACodecVideoCapabilities_getSupportedWidths)(const MediaCodecVideoCapabilities*, MediaCodecIntRange*);
		media_status_t  (*ACodecVideoCapabilities_getSupportedHeights)(const MediaCodecVideoCapabilities*, MediaCodecIntRange*);

		void* mediandk;
		void* android;
		bool  imported;
	};

	static MediaNdk s_ndk;

	static bool loadMediaNdk()
	{
		if (NULL != s_ndk.mediandk)
		{
			return s_ndk.imported;
		}

		s_ndk.mediandk = bx::dlopen("libmediandk.so");
		s_ndk.android  = bx::dlopen("libandroid.so");

		if (NULL == s_ndk.mediandk
		||  NULL == s_ndk.android)
		{
			BX_TRACE("MediaCodec: Failed to load libmediandk.so or libandroid.so.");
			return false;
		}

		bool imported = true;

#		define BGFX_MEDIANDK_FUNC(_func)                                            \
			s_ndk._func = bx::dlsym<decltype(&::_func)>(s_ndk.mediandk, #_func); \
			imported &= NULL != s_ndk._func

#		define BGFX_ANDROID_FUNC(_func)                                             \
			s_ndk._func = bx::dlsym<decltype(&::_func)>(s_ndk.android, #_func);  \
			imported &= NULL != s_ndk._func

BGFX_MEDIANDK_IMPORT
BGFX_ANDROID_IMPORT

#		undef BGFX_ANDROID_FUNC
#		undef BGFX_MEDIANDK_FUNC

		s_ndk.AHardwareBuffer_getId = bx::dlsym<decltype(s_ndk.AHardwareBuffer_getId)>(s_ndk.android, "AHardwareBuffer_getId");
		imported &= NULL != s_ndk.AHardwareBuffer_getId;

		s_ndk.AMediaCodecStore_findNextDecoderForFormat = bx::dlsym<decltype(s_ndk.AMediaCodecStore_findNextDecoderForFormat)>(s_ndk.mediandk, "AMediaCodecStore_findNextDecoderForFormat");
		s_ndk.AMediaCodecInfo_getCanonicalName          = bx::dlsym<decltype(s_ndk.AMediaCodecInfo_getCanonicalName)         >(s_ndk.mediandk, "AMediaCodecInfo_getCanonicalName");
		s_ndk.AMediaCodecInfo_getMediaCodecInfoType     = bx::dlsym<decltype(s_ndk.AMediaCodecInfo_getMediaCodecInfoType)    >(s_ndk.mediandk, "AMediaCodecInfo_getMediaCodecInfoType");
		s_ndk.AMediaCodecInfo_isFeatureRequired         = bx::dlsym<decltype(s_ndk.AMediaCodecInfo_isFeatureRequired)        >(s_ndk.mediandk, "AMediaCodecInfo_isFeatureRequired");
		s_ndk.AMediaCodecInfo_getVideoCapabilities      = bx::dlsym<decltype(s_ndk.AMediaCodecInfo_getVideoCapabilities)     >(s_ndk.mediandk, "AMediaCodecInfo_getVideoCapabilities");
		s_ndk.ACodecVideoCapabilities_getSupportedWidths  = bx::dlsym<decltype(s_ndk.ACodecVideoCapabilities_getSupportedWidths) >(s_ndk.mediandk, "ACodecVideoCapabilities_getSupportedWidths");
		s_ndk.ACodecVideoCapabilities_getSupportedHeights = bx::dlsym<decltype(s_ndk.ACodecVideoCapabilities_getSupportedHeights)>(s_ndk.mediandk, "ACodecVideoCapabilities_getSupportedHeights");

		BX_TRACE("MediaCodec: NDK functions %s.", imported ? "imported" : "missing");

		// Codec2 never returns output to a process without binder threads, as one started from the shell.
		void* binder = bx::dlopen("libbinder_ndk.so");

		if (NULL != binder)
		{
			void (*startThreadPool)() = bx::dlsym<void (*)()>(binder, "ABinderProcess_startThreadPool");

			if (NULL != startThreadPool)
			{
				startThreadPool();
			}
		}

		s_ndk.imported = imported;

		return imported;
	}

	static constexpr uint32_t kMaxDecoderName  = 128;
	static constexpr uint32_t kMaxImages       = kVideoMaxReorderInFlight + 6;
	static constexpr uint32_t kMaxImports      = 32;
	static constexpr uint32_t kMaxYcbcrStates  = 4;
	static constexpr uint32_t kMaxDescriptors  = 64;
	static constexpr uint32_t kNumDpbSlots     = 17;
	static constexpr int64_t  kEpochShift      = 40;
	static constexpr int64_t  kEpochMask       = 0xfff;
	static constexpr int64_t  kWaitTimeoutMs   = 1000;
	static constexpr int64_t  kStuckTimeoutMs  = 30;
	static constexpr int64_t  kInputTimeoutMs  = 500;
	static constexpr int64_t  kImageTimeoutMs  = 50;
	static constexpr uint32_t kMinCodecSize    = 64;

	struct Decoder
	{
		char               name[kMaxDecoderName];
		MediaCodecIntRange widths;
		MediaCodecIntRange heights;
	};

	static Decoder s_decoder[VideoCodec::Count][2];

	static bool isSizeSupported(const Decoder& _decoder, uint32_t _width, uint32_t _height)
	{
		return true
			&& int32_t(_width)  <= _decoder.widths.upper
			&& int32_t(_height) <= _decoder.heights.upper
			;
	}

	static const char* getMimeType(VideoCodec::Enum _codec)
	{
		switch (_codec)
		{
		case VideoCodec::H264: return "video/avc";
		case VideoCodec::H265: return "video/hevc";
		case VideoCodec::AV1:  return "video/av01";
		case VideoCodec::VP9:  return "video/x-vnd.on2.vp9";
		default:               break;
		}

		return NULL;
	}

	static int32_t getHighBitDepthProfile(VideoCodec::Enum _codec)
	{
		switch (_codec)
		{
		case VideoCodec::H265: return 0x2;
		case VideoCodec::AV1:  return 0x2;
		case VideoCodec::VP9:  return 0x4;
		default:               break;
		}

		return -1;
	}

	static bool isSoftwareDecoderName(const char* _name)
	{
		return false
			|| 0 == bx::strCmp(_name, "c2.android.", 11)
			|| 0 == bx::strCmp(_name, "OMX.google.", 11)
			;
	}

	static bool findDecoder(Decoder& _out, VideoCodec::Enum _codec, bool _highBitDepth)
	{
		_out =
		{
			.name    = {},
			.widths  = { .lower = 0, .upper = INT32_MAX },
			.heights = { .lower = 0, .upper = INT32_MAX },
		};

		const char* mime = getMimeType(_codec);

		if (NULL != s_ndk.AMediaCodecStore_findNextDecoderForFormat
		&&  NULL != s_ndk.AMediaCodecInfo_getCanonicalName
		&&  NULL != s_ndk.AMediaCodecInfo_getMediaCodecInfoType
		&&  NULL != s_ndk.AMediaCodecInfo_isFeatureRequired)
		{
			AMediaFormat* format = s_ndk.AMediaFormat_new();
			s_ndk.AMediaFormat_setString(format, "mime", mime);

			if (_highBitDepth)
			{
				s_ndk.AMediaFormat_setInt32(format, "profile", getHighBitDepthProfile(_codec) );
			}

			bool found = false;
			const MediaCodecInfo* info = NULL;

			while (!found
			&&     AMEDIA_OK == s_ndk.AMediaCodecStore_findNextDecoderForFormat(format, &info)
			&&     NULL != info)
			{
				const char* name = s_ndk.AMediaCodecInfo_getCanonicalName(info);

				found = true
					&& NULL != name
					&& kMediaCodecTypeHardwareAccelerated == s_ndk.AMediaCodecInfo_getMediaCodecInfoType(info)
					&& 0 == s_ndk.AMediaCodecInfo_isFeatureRequired(info, "secure-playback")
					&& 0 == s_ndk.AMediaCodecInfo_isFeatureRequired(info, "tunneled-playback")
					;

				if (found)
				{
					bx::strCopy(_out.name, kMaxDecoderName, name);

					const MediaCodecVideoCapabilities* videoCaps = NULL;

					if (NULL != s_ndk.AMediaCodecInfo_getVideoCapabilities
					&&  NULL != s_ndk.ACodecVideoCapabilities_getSupportedWidths
					&&  NULL != s_ndk.ACodecVideoCapabilities_getSupportedHeights
					&&  AMEDIA_OK == s_ndk.AMediaCodecInfo_getVideoCapabilities(info, &videoCaps)
					&&  NULL != videoCaps)
					{
						s_ndk.ACodecVideoCapabilities_getSupportedWidths (videoCaps, &_out.widths);
						s_ndk.ACodecVideoCapabilities_getSupportedHeights(videoCaps, &_out.heights);
					}
				}
			}

			s_ndk.AMediaFormat_delete(format);

			return found;
		}

		if (_highBitDepth)
		{
			return false;
		}

		AMediaCodec* codec = s_ndk.AMediaCodec_createDecoderByType(mime);

		if (NULL == codec)
		{
			return false;
		}

		char* name = NULL;
		bool found = false;

		if (AMEDIA_OK == s_ndk.AMediaCodec_getName(codec, &name) )
		{
			found = !isSoftwareDecoderName(name);

			if (found)
			{
				bx::strCopy(_out.name, kMaxDecoderName, name);
			}

			s_ndk.AMediaCodec_releaseName(codec, name);
		}

		s_ndk.AMediaCodec_delete(codec);

		return found;
	}

	static bool readComputeSpirv(bx::ArrayT<uint32_t>& _outSpirv, const uint8_t* _data, uint32_t _size)
	{
		bx::MemoryReader reader(_data, _size);
		bx::Error err;

		uint32_t magic = 0;
		bx::read(&reader, magic, &err);

		if (!isShaderBin(magic)
		||  !isShaderType(magic, 'C')
		||  isShaderVerLess(magic, 12) )
		{
			return false;
		}

		uint32_t hashIn, hashOut;
		bx::read(&reader, hashIn,  &err);
		bx::read(&reader, hashOut, &err);

		uint32_t rawSrvMask, rawUavMask;
		readRawBindings(&reader, rawSrvMask, rawUavMask, &err);

		uint16_t count = 0;
		bx::read(&reader, count, &err);

		for (uint16_t ii = 0; ii < count && err.isOk(); ++ii)
		{
			uint8_t nameSize = 0;
			bx::read(&reader, nameSize, &err);
			bx::skip(&reader, nameSize + sizeof(uint8_t) );
			readUniformNum(&reader, magic, &err);
			bx::skip(&reader, 2*sizeof(uint16_t) + 2*sizeof(uint8_t) + sizeof(uint16_t) );
		}

		uint32_t size = 0;
		bx::read(&reader, size, &err);

		if (!err.isOk()
		||  0 != size % sizeof(uint32_t)
		||  int64_t(size) > reader.remaining() )
		{
			return false;
		}

		_outSpirv.setCount(size/sizeof(uint32_t) );
		bx::read(&reader, _outSpirv.getPtr(), int32_t(size), &err);

		return err.isOk();
	}

	static void appendBytes(bx::ArrayT<uint8_t>& _array, const uint8_t* _data, uint32_t _size)
	{
		const uint32_t count = _array.getCount();
		_array.setCount(count + _size, bx::InitNone);
		bx::memCopy(&_array[count], _data, _size);
	}

	static void releaseImage(void* _userData)
	{
		s_ndk.AImage_delete( (AImage*)_userData);
	}

	static void releaseImageReader(void* _userData)
	{
		s_ndk.AImageReader_delete( (AImageReader*)_userData);
	}

	struct DeferredDescriptorSet
	{
		VkDescriptorPool pool;
		VkDescriptorSet  set;
	};

	static void releaseDescriptorSet(void* _userData)
	{
		DeferredDescriptorSet* deferred = (DeferredDescriptorSet*)_userData;
		vkFreeDescriptorSets(s_videoVK.device, deferred->pool, 1, &deferred->set);
		bx::deletePtr(deferred);
	}

	struct VideoDecoderVK
	{
		struct ReorderedPicture
		{
			AImage*          image;
			int64_t          ptsUs;
			int32_t          displayOrder;
			VideoPictureRect picture;
			float            yuvToRgb[12];
			bool             dispatched;
		};

		struct YcbcrState
		{
			uint64_t                 key;
			VkSamplerYcbcrConversion conversion;
			VkSampler                sampler;
			VkDescriptorSetLayout    setLayout;
			VkPipelineLayout         pipelineLayout;
			VkDescriptorPool         descriptorPool;
			VkPipeline               pipeline[3];
		};

		struct Import
		{
			uint64_t       id;
			uint64_t       lastUse;
			uint32_t       width;
			uint32_t       height;
			uint32_t       state;
			VkImage        image;
			VkDeviceMemory memory;
			VkImageView    view;
		};

		struct AcceptedAu
		{
			VideoPictureRect picture;
			float            yuvToRgb[12];
			bool             shown;
		};

		struct PushConstants
		{
			float yuvToRgb[12];
			float uvRect[4];
		};

		VideoDecoderVK()
			: m_renderer(NULL)
			, m_codec(NULL)
			, m_reader(NULL)
			, m_window(NULL)
			, m_videoCodec(VideoCodec::Count)
			, m_dstWidth(0)
			, m_dstHeight(0)
			, m_codedWidth(0)
			, m_codedHeight(0)
			, m_bitDepth(8)
			, m_epoch(0)
			, m_useCounter(0)
			, m_numStates(0)
			, m_numImports(0)
			, m_nextSlot(0)
			, m_currentSlot(0)
			, m_displayOrderNext(0)
			, m_displayedSlot(-1)
			, m_prevDisplayedSlot(-1)
			, m_eosSent(false)
			, m_eosDone(false)
			, m_codecFailed(false)
			, m_inputIdx(-1)
			, m_needKey(true)
			, m_needAv1Sequence(true)
			, m_recreate(false)
		{
			bx::memSet(m_reorderPool, 0, sizeof(m_reorderPool) );
			bx::memSet(m_states,      0, sizeof(m_states) );
			bx::memSet(m_imports,     0, sizeof(m_imports) );
			bx::memSet(&m_av1,        0, sizeof(m_av1) );
			bx::memSet(&m_vp9,        0, sizeof(m_vp9) );
			bx::memSet(&m_vp9Sequence, 0, sizeof(m_vp9Sequence) );
			bx::memSet(m_spsValid,    0, sizeof(m_spsValid) );
			bx::memSet(m_ppsValid,    0, sizeof(m_ppsValid) );
			bx::memSet(&m_h265,       0, sizeof(m_h265) );

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				m_reorderPool[ii].displayOrder = -1;
			}

			resetH264Dpb(m_h264Dpb);
			resetH265Dpb(m_h265Dpb);
		}

		bool create(const VideoDecoderInit& _init, RendererContextVK* _renderer, uint16_t _width, uint16_t _height)
		{
			if (NULL == _init.parameterSets
			||  0    == _init.parameterSetsSize)
			{
				BX_TRACE("MediaCodec: Empty parameter sets.");
				return false;
			}

			m_renderer   = _renderer;
			m_videoCodec = _init.codec;
			m_dstWidth   = _width;
			m_dstHeight  = _height;

			m_auQueue.configure(
				  0 != _init.cachedAuBytes ? _init.cachedAuBytes : (4u << 20)
				, 0 != (_init.flags & BGFX_VIDEO_DECODER_INIT_RETAIN)
				);

			switch (m_videoCodec)
			{
			case VideoCodec::H264:
				{
					h264::SPS spsActive = {};
					h264::PPS ppsActive = {};

					if (!parseParameterSets(m_spsArray, BX_COUNTOF(m_spsArray), m_ppsArray, BX_COUNTOF(m_ppsArray), spsActive, ppsActive, _init.parameterSets, _init.parameterSetsSize, m_spsValid, m_ppsValid)
					||  !isH264SpsDecodable(spsActive) )
					{
						BX_TRACE("MediaCodec: No decodable H.264 SPS/PPS in parameter sets.");
						return false;
					}

					setCodedSize(spsActive);
				}
				break;

			case VideoCodec::H265:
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
						BX_TRACE("MediaCodec: No decodable H.265 SPS/PPS in parameter sets.");
						return false;
					}

					setCodedSize(*sps);
				}
				break;

			case VideoCodec::AV1:
				{
					parseAv1ParameterSets(m_av1, _init.parameterSets, _init.parameterSetsSize);

					if (!m_av1.seqValid
					||  !isAv1SequenceDecodable(m_av1.seq) )
					{
						BX_TRACE("MediaCodec: No decodable AV1 sequence header in parameter sets.");
						return false;
					}

					storeAv1SequenceHeader(_init.parameterSets, _init.parameterSetsSize);
					setCodedSize(m_av1.seq);
				}
				break;

			case VideoCodec::VP9:
				if (!peekVp9Sequence(_init.parameterSets, _init.parameterSetsSize, m_vp9Sequence)
				||  !isVp9SequenceDecodable(m_vp9Sequence) )
				{
					BX_TRACE("MediaCodec: No decodable VP9 key frame in parameter sets.");
					return false;
				}

				setCodedSize(m_vp9Sequence);
				break;

			default:
				return false;
			}

			const Decoder& decoder = s_decoder[m_videoCodec][8 < m_bitDepth];

			if (0 == decoder.name[0])
			{
				BX_TRACE("MediaCodec: No hardware %s decoder for %d-bit.", getVideoCodecName(m_videoCodec), m_bitDepth);
				return false;
			}

			if (!isSizeSupported(decoder, m_codedWidth, m_codedHeight) )
			{
				BX_TRACE("MediaCodec: %s doesn't decode %ux%u.", decoder.name, m_codedWidth, m_codedHeight);
				return false;
			}

			m_csd[0].clear();
			m_csd[1].clear();

			if (VideoCodec::H264 == m_videoCodec
			||  VideoCodec::H265 == m_videoCodec)
			{
				forEachNal(_init.parameterSets, _init.parameterSetsSize, [&](const uint8_t* _nal, uint32_t _nalSize)
				{
					const bool isH264 = VideoCodec::H264 == m_videoCodec;
					const uint8_t type = isH264 ? (_nal[0] & 0x1f) : getH265NalType(_nal, _nalSize);

					const bool parameterSet = isH264
						? h264::NAL_UNIT_TYPE_SPS == type || h264::NAL_UNIT_TYPE_PPS == type
						: h265::NAL_UNIT_TYPE_VPS == type || h265::NAL_UNIT_TYPE_SPS == type || h265::NAL_UNIT_TYPE_PPS == type
						;

					if (parameterSet)
					{
						static const uint8_t kStartCode[] = { 0, 0, 0, 1 };

						bx::ArrayT<uint8_t>& csd = m_csd[isH264 && h264::NAL_UNIT_TYPE_PPS == type ? 1 : 0];
						appendBytes(csd, kStartCode, BX_COUNTOF(kStartCode) );
						appendBytes(csd, _nal, _nalSize);
					}

					return true;
				});
			}

			return createCodec();
		}

		template <typename SeqT>
		void setCodedSize(const SeqT& _seq)
		{
			VideoStreamDesc desc;
			getVideoStreamDesc(desc, _seq);

			m_codedWidth  = desc.codedWidth;
			m_codedHeight = desc.codedHeight;
			m_bitDepth    = desc.bitDepth;
		}

		bool createCodec()
		{
			// Exynos decoders reject configure with an odd or small size, the bitstream carries the real one.
			const int32_t width  = int32_t(bx::max(bx::alignUp(m_codedWidth,  2), kMinCodecSize) );
			const int32_t height = int32_t(bx::max(bx::alignUp(m_codedHeight, 2), kMinCodecSize) );

			if (NULL == m_reader)
			{
				const media_status_t readerStatus = s_ndk.AImageReader_newWithUsage(
					  width
					, height
					, AIMAGE_FORMAT_PRIVATE
					, AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE
					, kMaxImages
					, &m_reader
					);
	
				if (AMEDIA_OK != readerStatus
				||  AMEDIA_OK != s_ndk.AImageReader_getWindow(m_reader, &m_window) )
				{
					BX_TRACE("MediaCodec: AImageReader_newWithUsage failed (%d).", readerStatus);
					destroyCodec();
					return false;
				}
			}

			const char* name = s_decoder[m_videoCodec][8 < m_bitDepth].name;
			m_codec = s_ndk.AMediaCodec_createCodecByName(name);

			if (NULL == m_codec)
			{
				BX_TRACE("MediaCodec: AMediaCodec_createCodecByName(%s) failed.", name);
				destroyCodec();
				return false;
			}

			AMediaFormat* format = s_ndk.AMediaFormat_new();
			s_ndk.AMediaFormat_setString(format, "mime",           getMimeType(m_videoCodec) );
			s_ndk.AMediaFormat_setInt32 (format, "width",          width);
			s_ndk.AMediaFormat_setInt32 (format, "height",         height);
			s_ndk.AMediaFormat_setInt32 (format, "max-input-size", bx::max(width*height*3/2, 1<<20) );

			if (8 < m_bitDepth)
			{
				s_ndk.AMediaFormat_setInt32(format, "profile", getHighBitDepthProfile(m_videoCodec) );
			}

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_csd); ++ii)
			{
				if (!m_csd[ii].isEmpty() )
				{
					s_ndk.AMediaFormat_setBuffer(format, 0 == ii ? "csd-0" : "csd-1", m_csd[ii].getPtr(), m_csd[ii].getCount() );
				}
			}

			media_status_t status = s_ndk.AMediaCodec_configure(m_codec, format, m_window, NULL, 0);
			s_ndk.AMediaFormat_delete(format);

			if (AMEDIA_OK == status)
			{
				status = s_ndk.AMediaCodec_start(m_codec);
			}

			if (AMEDIA_OK != status)
			{
				BX_TRACE("MediaCodec: %s configure/start failed (%d).", name, status);
				destroyCodec();
				return false;
			}

			BX_TRACE("MediaCodec: %s started for %ux%u %d-bit.", name, m_codedWidth, m_codedHeight, m_bitDepth);

			m_eosSent         = false;
			m_eosDone         = false;
			m_codecFailed     = false;
			m_inputIdx       = -1;
			m_needAv1Sequence = true;

			return true;
		}

		void stopCodec()
		{
			if (NULL != m_codec)
			{
				s_ndk.AMediaCodec_stop(m_codec);
				s_ndk.AMediaCodec_delete(m_codec);
				m_codec = NULL;
				m_inputIdx = -1;
			}
		}

		void destroyCodec()
		{
			stopCodec();

			releasePictures();

			if (NULL != m_reader)
			{
				videoReleaseCallback(m_renderer, releaseImageReader, m_reader);
				m_reader = NULL;
				m_window = NULL;
			}
		}

		void destroy()
		{
			destroyCodec();
			m_auQueue.clear();

			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			for (uint32_t ii = 0; ii < m_numImports; ++ii)
			{
				Import& import = m_imports[ii];
				vkDestroyImageView(device, import.view,   allocCb);
				vkDestroyImage    (device, import.image,  allocCb);
				vkFreeMemory      (device, import.memory, allocCb);
			}

			for (uint32_t ii = 0; ii < m_numStates; ++ii)
			{
				destroyState(m_states[ii]);
			}

			m_numImports = 0;
			m_numStates  = 0;
		}

		void destroyState(YcbcrState& _state)
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			for (uint32_t ii = 0; ii < BX_COUNTOF(_state.pipeline); ++ii)
			{
				vkDestroyPipeline(device, _state.pipeline[ii], allocCb);
			}

			vkDestroyDescriptorPool        (device, _state.descriptorPool, allocCb);
			vkDestroyPipelineLayout        (device, _state.pipelineLayout, allocCb);
			vkDestroyDescriptorSetLayout   (device, _state.setLayout,      allocCb);
			vkDestroySampler               (device, _state.sampler,        allocCb);
			vkDestroySamplerYcbcrConversion(device, _state.conversion,     allocCb);

			bx::memSet(&_state, 0, sizeof(_state) );
		}

		void releasePicture(ReorderedPicture& _picture)
		{
			if (NULL != _picture.image)
			{
				if (_picture.dispatched)
				{
					videoReleaseCallback(m_renderer, releaseImage, _picture.image);
				}
				else
				{
					s_ndk.AImage_delete(_picture.image);
				}

				_picture.image = NULL;
			}

			_picture.dispatched = false;
		}

		void releasePictures()
		{
			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				releasePicture(m_reorderPool[ii]);
				m_reorderPool[ii].displayOrder = -1;
			}

			m_displayedSlot     = -1;
			m_prevDisplayedSlot = -1;
		}

		void resetShadow()
		{
			m_needKey     = true;
			m_nextSlot    = 0;
			m_currentSlot = 0;

			resetH264Dpb(m_h264Dpb);
			resetH265Dpb(m_h265Dpb);
			resetAv1References(m_av1);
			resetVp9References(m_vp9);
		}

		void flushCodec()
		{
			if (NULL != m_codec)
			{
				m_inputIdx = -1;

				if (AMEDIA_OK != s_ndk.AMediaCodec_flush(m_codec) )
				{
					m_codecFailed = true;
				}

				AImage* image = NULL;

				while (AMEDIA_OK == s_ndk.AImageReader_acquireNextImage(m_reader, &image) )
				{
					s_ndk.AImage_delete(image);
				}
			}

			m_eosSent         = false;
			m_eosDone         = false;
			m_needAv1Sequence = true;
			m_epoch           = (m_epoch + 1) & kEpochMask;

			resetShadow();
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

			releasePictures();
			flushCodec();
		}

		int64_t toToken(int64_t _ptsUs) const
		{
			return (m_epoch << kEpochShift) + _ptsUs;
		}

		bool fromToken(int64_t _token, int64_t& _outPtsUs) const
		{
			const int64_t base = m_epoch << kEpochShift;
			const int64_t half = INT64_C(1) << (kEpochShift - 1);

			_outPtsUs = _token - base;

			return bx::isInRange(_outPtsUs, -half, half - 1);
		}

		void sweep()
		{
			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				ReorderedPicture& picture = m_reorderPool[ii];

				if (-1 == picture.displayOrder)
				{
					releasePicture(picture);
				}
			}
		}

		void pump()
		{
			sweep();

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				if (-1 == m_reorderPool[ii].displayOrder)
				{
					releasePicture(m_reorderPool[ii]);
				}
			}

			if (NULL == m_codec
			||  m_codecFailed)
			{
				return;
			}

			acquireImages();

			for (;;)
			{
				AMediaCodecBufferInfo info;
				const ssize_t idx = s_ndk.AMediaCodec_dequeueOutputBuffer(m_codec, &info, 0);

				if (0 <= idx)
				{
					const bool render = 0 < info.size;
					s_ndk.AMediaCodec_releaseOutputBuffer(m_codec, size_t(idx), render);

					if (render)
					{
						waitForImage();
					}

					if (0 != (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) )
					{
						m_eosDone = true;
					}

					continue;
				}

				if (AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED  == idx
				||  AMEDIACODEC_INFO_OUTPUT_BUFFERS_CHANGED == idx)
				{
					continue;
				}

				if (AMEDIACODEC_INFO_TRY_AGAIN_LATER != idx)
				{
					BX_TRACE("MediaCodec: dequeueOutputBuffer failed (%d).", int32_t(idx) );
					m_codecFailed = true;
				}

				break;
			}
		}

		void waitForImage()
		{
			// Codec2 replaces a queued frame that isn't acquired before the next one is rendered.
			const int64_t timeout = bx::getHPFrequency() * kImageTimeoutMs / 1000;
			const int64_t start   = bx::getHPCounter();

			while (0 == acquireImages()
			&&     bx::getHPCounter() - start < timeout)
			{
				bx::sleep(0);
			}
		}

		uint32_t acquireImages()
		{
			uint32_t numImages = 0;
			AImage*  image     = NULL;

			while (AMEDIA_OK == s_ndk.AImageReader_acquireNextImage(m_reader, &image) )
			{
				++numImages;

				int64_t timestampNs = 0;
				int64_t ptsUs       = 0;
				s_ndk.AImage_getTimestamp(image, &timestampNs);

				ReorderedPicture* match = NULL;

				if (fromToken(timestampNs / 1000, ptsUs) )
				{
					for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight && NULL == match; ++ii)
					{
						ReorderedPicture& picture = m_reorderPool[ii];

						if (-1    != picture.displayOrder
						&&  NULL  == picture.image
						&&  ptsUs == picture.ptsUs)
						{
							match = &picture;
						}
					}
				}

				if (NULL != match)
				{
					match->image = image;
				}
				else
				{
					s_ndk.AImage_delete(image);
				}
			}

			return numImages;
		}

		bool acquireInput(int64_t _timeoutMs)
		{
			const int64_t timeout = bx::getHPFrequency() * _timeoutMs / 1000;
			const int64_t start   = bx::getHPCounter();

			while (0 > m_inputIdx
			&&     !m_codecFailed)
			{
				const ssize_t idx = s_ndk.AMediaCodec_dequeueInputBuffer(m_codec, 1000);

				if (0 <= idx)
				{
					m_inputIdx = int32_t(idx);
					break;
				}

				if (AMEDIACODEC_INFO_TRY_AGAIN_LATER != idx)
				{
					m_codecFailed = true;
					break;
				}

				pump();

				if (bx::getHPCounter() - start > timeout)
				{
					break;
				}
			}

			return 0 <= m_inputIdx;
		}

		bool queueInput(const uint8_t* _data, uint32_t _size, int64_t _ptsUs, uint32_t _flags)
		{
			if (!acquireInput(kInputTimeoutMs) )
			{
				BX_TRACE("MediaCodec: Timed out waiting for an input buffer.");
				return false;
			}

			const size_t idx = size_t(m_inputIdx);
			m_inputIdx = -1;

			size_t capacity = 0;
			uint8_t* buffer = s_ndk.AMediaCodec_getInputBuffer(m_codec, idx, &capacity);

			const uint32_t size = NULL != buffer && 0 != _size
				? writeInput(buffer, uint32_t(capacity), _data, _size)
				: 0
				;

			if (0 == size
			&&  0 != _size)
			{
				BX_TRACE("MediaCodec: Access unit of %u bytes doesn't fit input buffer of %u bytes.", _size, uint32_t(capacity) );
				s_ndk.AMediaCodec_queueInputBuffer(m_codec, idx, 0, 0, uint64_t(toToken(_ptsUs) ), 0);
				return false;
			}

			const media_status_t status = s_ndk.AMediaCodec_queueInputBuffer(m_codec, idx, 0, size, uint64_t(toToken(_ptsUs) ), _flags);

			if (AMEDIA_OK != status)
			{
				m_codecFailed = true;
				return false;
			}

			return true;
		}

		uint32_t writeInput(uint8_t* _dst, uint32_t _capacity, const uint8_t* _data, uint32_t _size)
		{
			uint32_t prefix = 0;
			bool     prepend = false;

			if (VideoCodec::AV1 == m_videoCodec
			&&  m_needAv1Sequence
			&&  0 != _size)
			{
				bool hasSequence = false;

				forEachObu(_data, _size, [&](const av1::OBUHeader& _obu, const uint8_t* _payload)
				{
					BX_UNUSED(_payload);

					if (0 == prefix
					&&  av1::OBU_TYPE_TEMPORAL_DELIMITER == _obu.type)
					{
						prefix = _obu.header_size + _obu.payload_size;
					}

					hasSequence |= av1::OBU_TYPE_SEQUENCE_HEADER == _obu.type;

					return true;
				});

				prepend = !hasSequence;
			}

			const uint32_t sequenceSize = prepend ? m_av1SequenceObu.getCount() : 0;

			if (_size + sequenceSize > _capacity)
			{
				return 0;
			}

			if (0 != sequenceSize)
			{
				bx::memCopy(_dst, _data, prefix);
				bx::memCopy(&_dst[prefix], m_av1SequenceObu.getPtr(), sequenceSize);
				bx::memCopy(&_dst[prefix + sequenceSize], &_data[prefix], _size - prefix);
			}
			else
			{
				bx::memCopy(_dst, _data, _size);
			}

			m_needAv1Sequence = false;

			return _size + sequenceSize;
		}

		void storeAv1SequenceHeader(const uint8_t* _data, uint32_t _size)
		{
			uint32_t offset = 0;

			forEachObu(_data, _size, [&](const av1::OBUHeader& _obu, const uint8_t* _payload)
			{
				BX_UNUSED(_payload);

				if (av1::OBU_TYPE_SEQUENCE_HEADER == _obu.type)
				{
					m_av1SequenceObu.clear();
					appendBytes(m_av1SequenceObu, &_data[offset], _obu.header_size + _obu.payload_size);
				}

				offset += _obu.header_size + _obu.payload_size;

				return true;
			});
		}

		void sendEndOfStream()
		{
			if (!m_eosSent
			&&  NULL != m_codec
			&&  !m_codecFailed)
			{
				m_eosSent = queueInput(NULL, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM);
			}
		}

		bool prepareInput()
		{
			if (m_codecFailed)
			{
				BX_TRACE("MediaCodec: Recreating failed decoder.");
				destroyCodec();
				resetShadow();

				if (!createCodec() )
				{
					return false;
				}
			}

			if (m_eosSent)
			{
				const int64_t timeout = bx::getHPFrequency() * kInputTimeoutMs / 1000;
				const int64_t start   = bx::getHPCounter();

				while (!m_eosDone
				&&     !m_codecFailed
				&&     bx::getHPCounter() - start < timeout)
				{
					pump();
					bx::sleep(1);
				}

				pump();
				flushCodecKeepPictures();
			}

			return NULL != m_codec;
		}

		void flushCodecKeepPictures()
		{
			m_inputIdx = -1;

			if (AMEDIA_OK != s_ndk.AMediaCodec_flush(m_codec) )
			{
				m_codecFailed = true;
			}

			m_eosSent         = false;
			m_eosDone         = false;
			m_needAv1Sequence = true;

			resetShadow();
		}

		bool decode(const VideoDecoderFrame& _frame, TextureVK& _dst)
		{
			if (0 != (_frame.flags & BGFX_VIDEO_DECODE_FRAME_SET) )
			{
				resetForSet();
			}

			if (NULL != _frame.bitstream
			&&  0 != _frame.numAus)
			{
				const uint8_t* bs = _frame.bitstream;

				for (uint32_t ii = 0; ii < _frame.numAus; ++ii)
				{
					const uint32_t auSize = _frame.aus[ii].size;
					m_auQueue.enqueue(bs, auSize, _frame.aus[ii].ptsUs, peekAuIsKey(m_videoCodec, bs, auSize) );
					bs += auSize;
				}
			}

			pump();

			while (!m_auQueue.empty()
			&&     hasReorderSpace(m_reorderPool, kVideoMaxReorderInFlight) )
			{
				const PendingAU& au = m_auQueue.front();

				if (!decodeOneAU(au.data.getPtr(), au.data.getCount(), au.ptsUs, kStuckTimeoutMs) )
				{
					break;
				}

				m_auQueue.pop();
			}

			m_auQueue.compact();

			if (0 != (_frame.flags & BGFX_VIDEO_DECODE_FRAME_FINAL)
			&&  m_auQueue.empty() )
			{
				sendEndOfStream();
			}

			pump();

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
								  decodeOneAU(_bs, _bsSize, _pts, kInputTimeoutMs);
							  }
							, m_reorderPool
							, kVideoMaxReorderInFlight
							);
					}
				}

				pickDisplaySlotForTime(
					  adjustedClock
					, m_reorderPool
					, kVideoMaxReorderInFlight
					, m_displayedSlot
					, m_prevDisplayedSlot
					, m_auQueue.empty()
					, [this, &_dst](uint32_t _slot)
					{
						dispatchYuvToRgb(_slot, _dst);
					});
			}

			return true;
		}

		bool decodeOneAU(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs, int64_t _timeoutMs)
		{
			if (!prepareInput() )
			{
				return true;
			}

			if (!acquireInput(_timeoutMs) )
			{
				return m_codecFailed;
			}

			AcceptedAu accepted =
			{
				.picture  = {},
				.yuvToRgb = {},
				.shown    = false,
			};

			bool valid = false;

			switch (m_videoCodec)
			{
			case VideoCodec::H264: valid = validateH264(accepted, _bitstream, _bitstreamSize); break;
			case VideoCodec::H265: valid = validateH265(accepted, _bitstream, _bitstreamSize); break;
			case VideoCodec::AV1:  valid = validateAv1 (accepted, _bitstream, _bitstreamSize); break;
			case VideoCodec::VP9:  valid = validateVp9 (accepted, _bitstream, _bitstreamSize); break;
			default:                                                                         break;
			}

			if (!valid)
			{
				return true;
			}

			int32_t slot = -1;

			if (accepted.shown)
			{
				slot = int32_t(pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs) );

				ReorderedPicture& picture = m_reorderPool[slot];
				releasePicture(picture);

				if (slot == m_displayedSlot)
				{
					m_displayedSlot = -1;
				}

				picture.picture = accepted.picture;
				bx::memCopy(picture.yuvToRgb, accepted.yuvToRgb, sizeof(picture.yuvToRgb) );
			}

			if (m_recreate
			&&  !recreateCodec() )
			{
				if (0 <= slot)
				{
					m_reorderPool[slot].displayOrder = -1;
				}

				return true;
			}

			if (!queueInput(_bitstream, _bitstreamSize, _ptsUs, 0) )
			{
				if (0 <= slot)
				{
					m_reorderPool[slot].displayOrder = -1;
				}

				resetShadow();
			}

			return true;
		}

		bool isConfigChange(uint32_t _codedWidth, uint32_t _codedHeight, uint8_t _bitDepth, bool _newSequence)
		{
			if (_bitDepth    == m_bitDepth
			&&  _codedWidth  == m_codedWidth
			&&  _codedHeight == m_codedHeight)
			{
				return false;
			}

			const Decoder& decoder = s_decoder[m_videoCodec][8 < _bitDepth];

			if (!_newSequence
			||  0 == decoder.name[0]
			||  !isSizeSupported(decoder, _codedWidth, _codedHeight) )
			{
				return true;
			}

			m_recreate   |= _bitDepth != m_bitDepth;
			m_bitDepth    = _bitDepth;
			m_codedWidth  = _codedWidth;
			m_codedHeight = _codedHeight;

			return false;
		}

		bool recreateCodec()
		{
			sendEndOfStream();

			const int64_t timeout = bx::getHPFrequency() * kInputTimeoutMs / 1000;
			const int64_t start   = bx::getHPCounter();

			while (m_eosSent
			&&     !m_eosDone
			&&     !m_codecFailed
			&&     bx::getHPCounter() - start < timeout)
			{
				pump();
				bx::sleep(1);
			}

			pump();
			stopCodec();

			m_recreate = false;

			return createCodec();
		}

		template <typename SeqT>
		bool isConfigChange(const SeqT& _seq, bool _newSequence)
		{
			VideoStreamDesc desc;
			getVideoStreamDesc(desc, _seq);

			return isConfigChange(desc.codedWidth, desc.codedHeight, desc.bitDepth, _newSequence);
		}

		bool validateH264(AcceptedAu& _out, const uint8_t* _bitstream, uint32_t _bitstreamSize)
		{
			uint32_t offset      = 0;
			uint32_t numPictures = 0;

			while (parseH264Picture(m_h264Picture, m_spsArray, m_ppsArray, m_spsValid, m_ppsValid, _bitstream, _bitstreamSize, offset) )
			{
				const H264Picture& pic = m_h264Picture;

				const h264::PPS& pps = m_ppsArray[pic.sh.pic_parameter_set_id];
				const h264::SPS& sps = m_spsArray[pps.seq_parameter_set_id];

				if ( (m_needKey && !pic.isIdr)
				||  !isH264SpsDecodable(sps)
				||  isConfigChange(sps, pic.isIdr)
				||  !beginH264Picture(m_h264Dpb, sps, pic, m_nextSlot, kNumDpbSlots, [](uint32_t) { return false; }) )
				{
					if (0 != numPictures)
					{
						resetShadow();
					}

					return false;
				}

				endH264Picture(m_h264Dpb, sps, pic, kNumDpbSlots);

				m_needKey     = false;
				_out.shown    = true;
				_out.picture  = getPictureRect(sps);
				getYuvToRgb(_out.yuvToRgb, sps);

				++numPictures;
			}

			if (offset < _bitstreamSize
			&&  hasSliceNal(&_bitstream[offset], _bitstreamSize - offset) )
			{
				if (0 != numPictures)
				{
					resetShadow();
				}

				return false;
			}

			return 0 != numPictures;
		}

		bool validateH265(AcceptedAu& _out, const uint8_t* _bitstream, uint32_t _bitstreamSize)
		{
			H265Picture& pic = m_h265Picture;

			if (!parseH265Picture(pic, m_h265Dpb, m_h265, _bitstream, _bitstreamSize) )
			{
				return false;
			}

			if (!isH265PictureDecodable(m_h265, pic.sh.slice_pic_parameter_set_id) )
			{
				return false;
			}

			const h265::PPS& pps = m_h265.pps[pic.sh.slice_pic_parameter_set_id];
			const h265::SPS& sps = m_h265.sps[pps.pps_seq_parameter_set_id];

			if ( (m_needKey && !pic.newSequence)
			||  isConfigChange(sps, pic.newSequence) )
			{
				return false;
			}

			H265RefPicSet rps;
			int32_t  poc;
			uint32_t slot;

			if (!beginH265Picture(m_h265Dpb, rps, poc, slot, sps, pic, m_nextSlot, kVideoMaxH265DpbSlots) )
			{
				return false;
			}

			m_nextSlot = (slot + 1) % kVideoMaxH265DpbSlots;
			m_needKey  = false;

			endH265Picture(m_h265Dpb, slot, poc);

			_out.shown   = 0 != pic.sh.pic_output_flag;
			_out.picture = getPictureRect(sps);
			getYuvToRgb(_out.yuvToRgb, sps);

			return true;
		}

		template <typename StreamT, typename FrameT, typename CheckFn>
		bool validateFrames(AcceptedAu& _out, StreamT& _stream, FrameT& _frame, const uint8_t* _bitstream, uint32_t _bitstreamSize, CheckFn _check)
		{
			uint32_t numFrames = 0;
			bool     valid     = true;

			decodeAccessUnit(_stream, _frame, _bitstream, _bitstreamSize, m_currentSlot
				, [&](const FrameT& _decodeFrame)
				{
					if (valid
					&&  (0 != _decodeFrame.fh.show_existing_frame || _check(_decodeFrame) ) )
					{
						++numFrames;
						return true;
					}

					valid = false;
					return false;
				}
				, [&](const VideoPictureRect& _picture)
				{
					_out.shown   = true;
					_out.picture = _picture;
				});

			if (!valid)
			{
				if (0 != numFrames)
				{
					resetShadow();
				}

				return false;
			}

			return 0 != numFrames;
		}

		template <typename StreamT>
		bool pickSlot(const StreamT& _stream)
		{
			const uint32_t slot = pickFreeDpbSlot(_stream, m_nextSlot, kNumDpbSlots);

			if (UINT32_MAX == slot)
			{
				return false;
			}

			m_currentSlot = slot;
			m_nextSlot    = (slot + 1) % kNumDpbSlots;

			return true;
		}

		bool validateAv1(AcceptedAu& _out, const uint8_t* _bitstream, uint32_t _bitstreamSize)
		{
			if (!validateFrames(_out, m_av1, m_av1Frame, _bitstream, _bitstreamSize
				, [&](const Av1Frame& _frame)
				{
					const av1::FrameHeader& fh = _frame.fh;
					const bool newSequence = av1::FRAME_TYPE_KEY == fh.frame_type && 0 != fh.show_frame;

					if ( (m_needKey && !newSequence)
					||  !isAv1SequenceDecodable(m_av1.seq)
					||  isConfigChange(m_av1.seq, newSequence)
					||  !pickSlot(m_av1) )
					{
						return false;
					}

					m_needKey = false;
					return true;
				}) )
			{
				return false;
			}

			bool wellFormed = true;
			uint32_t offset = 0;

			forEachObu(_bitstream, _bitstreamSize, [&](const av1::OBUHeader& _obu, const uint8_t* _payload)
			{
				BX_UNUSED(_payload);

				const uint32_t obuSize = _obu.header_size + _obu.payload_size;
				wellFormed = offset + obuSize <= _bitstreamSize;
				offset    += obuSize;

				return wellFormed;
			});

			if (!wellFormed
			||  offset != _bitstreamSize)
			{
				resetShadow();
				return false;
			}

			storeAv1SequenceHeader(_bitstream, _bitstreamSize);
			getYuvToRgb(_out.yuvToRgb, m_av1.seq);

			return true;
		}

		bool validateVp9(AcceptedAu& _out, const uint8_t* _bitstream, uint32_t _bitstreamSize)
		{
			Vp9Sequence seq;

			if (peekVp9Sequence(_bitstream, _bitstreamSize, seq) )
			{
				if (!isVp9SequenceDecodable(seq)
				||  isConfigChange(seq, true) )
				{
					bx::memSet(&m_vp9Sequence, 0, sizeof(m_vp9Sequence) );
					return false;
				}

				m_vp9Sequence = seq;
			}

			Vp9Frame frame;

			if (!validateFrames(_out, m_vp9, frame, _bitstream, _bitstreamSize
				, [&](const Vp9Frame& _frame)
				{
					const vp9::FrameHeader& fh = _frame.fh;

					if ( (m_needKey && vp9::FRAME_TYPE_KEY != fh.frame_type)
					||  !isVp9FrameDecodable(fh, m_vp9Sequence)
					||  !pickSlot(m_vp9) )
					{
						return false;
					}

					m_needKey = false;
					return true;
				}) )
			{
				return false;
			}

			getYuvToRgb(_out.yuvToRgb, m_vp9Sequence);

			return true;
		}

		bool waitForPicture(uint32_t _slot)
		{
			const int64_t freq  = bx::getHPFrequency();
			const int64_t start = bx::getHPCounter();

			ReorderedPicture& picture = m_reorderPool[_slot];

			for (;;)
			{
				pump();

				if (NULL != picture.image)
				{
					return true;
				}

				const int64_t elapsedMs = (bx::getHPCounter() - start) * 1000 / freq;

				if (m_codecFailed
				||  -1 == picture.displayOrder
				||  kWaitTimeoutMs < elapsedMs)
				{
					BX_TRACE("MediaCodec: Picture %lld wasn't decoded.", (long long)picture.ptsUs);
					return false;
				}

				if (!m_auQueue.empty()
				&&  hasReorderSpace(m_reorderPool, kVideoMaxReorderInFlight)
				&&  decodeOneAU(m_auQueue.front().data.getPtr(), m_auQueue.front().data.getCount(), m_auQueue.front().ptsUs, 0) )
				{
					m_auQueue.pop();
					continue;
				}

				if (m_auQueue.empty()
				&&  kStuckTimeoutMs < elapsedMs)
				{
					sendEndOfStream();
				}

				bx::sleep(1);
			}
		}

		YcbcrState* getYcbcrState(const VkAndroidHardwareBufferFormatPropertiesANDROID& _format)
		{
			const VkComponentMapping& comp = _format.samplerYcbcrConversionComponents;

			const uint64_t key = 0
				^ _format.externalFormat
				^ (uint64_t(_format.format)                                                          << 32)
				^ (uint64_t(_format.suggestedXChromaOffset | (_format.suggestedYChromaOffset << 1) ) << 56)
				^ (uint64_t(comp.r | (comp.g << 3) | (comp.b << 6) | (comp.a << 9) )                 << 40)
				;

			for (uint32_t ii = 0; ii < m_numStates; ++ii)
			{
				if (key == m_states[ii].key)
				{
					return &m_states[ii];
				}
			}

			if (kMaxYcbcrStates == m_numStates)
			{
				BX_TRACE("MediaCodec: Too many distinct decoder output formats.");
				return NULL;
			}

			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			YcbcrState& state = m_states[m_numStates];
			bx::memSet(&state, 0, sizeof(state) );
			state.key = key;

			const bool linear = 0 != (_format.formatFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER_BIT);
			const VkFilter filter = linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;

			VkExternalFormatANDROID externalFormat =
			{
				.sType          = VK_STRUCTURE_TYPE_EXTERNAL_FORMAT_ANDROID,
				.pNext          = NULL,
				.externalFormat = _format.externalFormat,
			};

			const VkSamplerYcbcrConversionCreateInfo sycci =
			{
				.sType                       = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_CREATE_INFO,
				.pNext                       = 0 != _format.externalFormat ? &externalFormat : NULL,
				.format                      = 0 != _format.externalFormat ? VK_FORMAT_UNDEFINED : _format.format,
				.ycbcrModel                  = VK_SAMPLER_YCBCR_MODEL_CONVERSION_RGB_IDENTITY,
				.ycbcrRange                  = VK_SAMPLER_YCBCR_RANGE_ITU_FULL,
				.components                  = comp,
				.xChromaOffset               = _format.suggestedXChromaOffset,
				.yChromaOffset               = _format.suggestedYChromaOffset,
				.chromaFilter                = filter,
				.forceExplicitReconstruction = VK_FALSE,
			};

			VkResult result = vkCreateSamplerYcbcrConversion(device, &sycci, allocCb, &state.conversion);

			const VkSamplerYcbcrConversionInfo conversionInfo =
			{
				.sType      = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_INFO,
				.pNext      = NULL,
				.conversion = state.conversion,
			};

			if (VK_SUCCESS == result)
			{
				const VkSamplerCreateInfo sci =
				{
					.sType                   = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
					.pNext                   = &conversionInfo,
					.flags                   = 0,
					.magFilter               = filter,
					.minFilter               = filter,
					.mipmapMode              = VK_SAMPLER_MIPMAP_MODE_NEAREST,
					.addressModeU            = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
					.addressModeV            = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
					.addressModeW            = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
					.mipLodBias              = 0.0f,
					.anisotropyEnable        = VK_FALSE,
					.maxAnisotropy           = 1.0f,
					.compareEnable           = VK_FALSE,
					.compareOp               = VK_COMPARE_OP_NEVER,
					.minLod                  = 0.0f,
					.maxLod                  = 0.0f,
					.borderColor             = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK,
					.unnormalizedCoordinates = VK_FALSE,
				};

				result = vkCreateSampler(device, &sci, allocCb, &state.sampler);
			}

			if (VK_SUCCESS == result)
			{
				const VkDescriptorSetLayoutBinding bindings[] =
				{
					{
						.binding            = kSpirvBindShift + 0,
						.descriptorType     = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
						.descriptorCount    = 1,
						.stageFlags         = VK_SHADER_STAGE_COMPUTE_BIT,
						.pImmutableSamplers = NULL,
					},
					{
						.binding            = kSpirvBindShift + 1,
						.descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
						.descriptorCount    = 1,
						.stageFlags         = VK_SHADER_STAGE_COMPUTE_BIT,
						.pImmutableSamplers = &state.sampler,
					},
				};

				const VkDescriptorSetLayoutCreateInfo dslci =
				{
					.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
					.pNext        = NULL,
					.flags        = 0,
					.bindingCount = BX_COUNTOF(bindings),
					.pBindings    = bindings,
				};

				result = vkCreateDescriptorSetLayout(device, &dslci, allocCb, &state.setLayout);
			}

			if (VK_SUCCESS == result)
			{
				const VkPushConstantRange range =
				{
					.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
					.offset     = 0,
					.size       = sizeof(PushConstants),
				};

				const VkPipelineLayoutCreateInfo plci =
				{
					.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
					.pNext                  = NULL,
					.flags                  = 0,
					.setLayoutCount         = 1,
					.pSetLayouts            = &state.setLayout,
					.pushConstantRangeCount = 1,
					.pPushConstantRanges    = &range,
				};

				result = vkCreatePipelineLayout(device, &plci, allocCb, &state.pipelineLayout);
			}

			if (VK_SUCCESS == result)
			{
				const VkDescriptorPoolSize poolSizes[] =
				{
					{ .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          .descriptorCount = kMaxDescriptors     },
					{ .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = kMaxDescriptors * 3 },
				};

				const VkDescriptorPoolCreateInfo dpci =
				{
					.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
					.pNext         = NULL,
					.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
					.maxSets       = kMaxDescriptors,
					.poolSizeCount = BX_COUNTOF(poolSizes),
					.pPoolSizes    = poolSizes,
				};

				result = vkCreateDescriptorPool(device, &dpci, allocCb, &state.descriptorPool);
			}

			if (VK_SUCCESS != result)
			{
				BX_TRACE("MediaCodec: Failed to create Y'CbCr conversion state (%d).", result);
				destroyState(state);
				return NULL;
			}

			++m_numStates;

			return &state;
		}

		VkPipeline getPipeline(YcbcrState& _state, TextureFormat::Enum _format)
		{
			const uint32_t variant = TextureFormat::RGBA16F == _format ? 1
				: TextureFormat::RGB10A2 == _format ? 2
				: 0
				;

			if (VK_NULL_HANDLE != _state.pipeline[variant])
			{
				return _state.pipeline[variant];
			}

			static const struct { const uint8_t* data; uint32_t size; } kShaders[] =
			{
				{ cs_yuv_to_rgb_ycbcr_spv,         sizeof(cs_yuv_to_rgb_ycbcr_spv)         },
				{ cs_yuv_to_rgb_ycbcr_float_spv,   sizeof(cs_yuv_to_rgb_ycbcr_float_spv)   },
				{ cs_yuv_to_rgb_ycbcr_rgb10a2_spv, sizeof(cs_yuv_to_rgb_ycbcr_rgb10a2_spv) },
			};

			bx::ArrayT<uint32_t> spirv(g_allocatorHandle);

			if (!readComputeSpirv(spirv, kShaders[variant].data, kShaders[variant].size) )
			{
				return VK_NULL_HANDLE;
			}

			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			const VkShaderModuleCreateInfo smci =
			{
				.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
				.pNext    = NULL,
				.flags    = 0,
				.codeSize = spirv.getCount()*sizeof(uint32_t),
				.pCode    = spirv.getPtr(),
			};

			VkShaderModule module = VK_NULL_HANDLE;

			if (VK_SUCCESS != vkCreateShaderModule(device, &smci, allocCb, &module) )
			{
				return VK_NULL_HANDLE;
			}

			const VkComputePipelineCreateInfo cpci =
			{
				.sType  = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
				.pNext  = NULL,
				.flags  = 0,
				.stage  =
				{
					.sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
					.pNext               = NULL,
					.flags               = 0,
					.stage               = VK_SHADER_STAGE_COMPUTE_BIT,
					.module              = module,
					.pName               = "main",
					.pSpecializationInfo = NULL,
				},
				.layout             = _state.pipelineLayout,
				.basePipelineHandle = VK_NULL_HANDLE,
				.basePipelineIndex  = -1,
			};

			const VkResult result = vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &cpci, allocCb, &_state.pipeline[variant]);
			vkDestroyShaderModule(device, module, allocCb);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("MediaCodec: vkCreateComputePipelines failed (%d).", result);
				_state.pipeline[variant] = VK_NULL_HANDLE;
			}

			return _state.pipeline[variant];
		}

		void releaseImport(Import& _import)
		{
			videoRelease(m_renderer, _import.view);
			videoRelease(m_renderer, _import.image);
			videoRelease(m_renderer, _import.memory);
		}

		Import* getImport(AHardwareBuffer* _buffer)
		{
			uint64_t id = 0;

			if (0 != s_ndk.AHardwareBuffer_getId(_buffer, &id) )
			{
				return NULL;
			}

			++m_useCounter;

			for (uint32_t ii = 0; ii < m_numImports; ++ii)
			{
				if (id == m_imports[ii].id)
				{
					m_imports[ii].lastUse = m_useCounter;
					return &m_imports[ii];
				}
			}

			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			VkAndroidHardwareBufferFormatPropertiesANDROID formatProps =
			{
				.sType                            = VK_STRUCTURE_TYPE_ANDROID_HARDWARE_BUFFER_FORMAT_PROPERTIES_ANDROID,
				.pNext                            = NULL,
				.format                           = VK_FORMAT_UNDEFINED,
				.externalFormat                   = 0,
				.formatFeatures                   = 0,
				.samplerYcbcrConversionComponents = {},
				.suggestedYcbcrModel              = VK_SAMPLER_YCBCR_MODEL_CONVERSION_RGB_IDENTITY,
				.suggestedYcbcrRange              = VK_SAMPLER_YCBCR_RANGE_ITU_FULL,
				.suggestedXChromaOffset           = VK_CHROMA_LOCATION_COSITED_EVEN,
				.suggestedYChromaOffset           = VK_CHROMA_LOCATION_COSITED_EVEN,
			};

			VkAndroidHardwareBufferPropertiesANDROID props =
			{
				.sType          = VK_STRUCTURE_TYPE_ANDROID_HARDWARE_BUFFER_PROPERTIES_ANDROID,
				.pNext          = &formatProps,
				.allocationSize = 0,
				.memoryTypeBits = 0,
			};

			VkResult result = vkGetAndroidHardwareBufferPropertiesANDROID(device, _buffer, &props);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("MediaCodec: vkGetAndroidHardwareBufferPropertiesANDROID failed (%d).", result);
				return NULL;
			}

			YcbcrState* state = getYcbcrState(formatProps);

			if (NULL == state)
			{
				return NULL;
			}

			AHardwareBuffer_Desc desc;
			s_ndk.AHardwareBuffer_describe(_buffer, &desc);

			Import import;
			bx::memSet(&import, 0, sizeof(import) );
			import.id      = id;
			import.lastUse = m_useCounter;
			import.width   = desc.width;
			import.height  = desc.height;
			import.state   = uint32_t(state - m_states);

			VkExternalFormatANDROID externalFormat =
			{
				.sType          = VK_STRUCTURE_TYPE_EXTERNAL_FORMAT_ANDROID,
				.pNext          = NULL,
				.externalFormat = formatProps.externalFormat,
			};

			VkExternalMemoryImageCreateInfo emici =
			{
				.sType       = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,
				.pNext       = &externalFormat,
				.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID,
			};

			const VkFormat format = 0 != formatProps.externalFormat ? VK_FORMAT_UNDEFINED : formatProps.format;

			const VkImageCreateInfo ici =
			{
				.sType                 = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
				.pNext                 = &emici,
				.flags                 = 0,
				.imageType             = VK_IMAGE_TYPE_2D,
				.format                = format,
				.extent                = { desc.width, desc.height, 1 },
				.mipLevels             = 1,
				.arrayLayers           = 1,
				.samples               = VK_SAMPLE_COUNT_1_BIT,
				.tiling                = VK_IMAGE_TILING_OPTIMAL,
				.usage                 = VK_IMAGE_USAGE_SAMPLED_BIT,
				.sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
				.queueFamilyIndexCount = 0,
				.pQueueFamilyIndices   = NULL,
				.initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED,
			};

			result = vkCreateImage(device, &ici, allocCb, &import.image);

			if (VK_SUCCESS == result)
			{
				const VkMemoryDedicatedAllocateInfo mdai =
				{
					.sType  = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO,
					.pNext  = NULL,
					.image  = import.image,
					.buffer = VK_NULL_HANDLE,
				};

				const VkImportAndroidHardwareBufferInfoANDROID iahbi =
				{
					.sType  = VK_STRUCTURE_TYPE_IMPORT_ANDROID_HARDWARE_BUFFER_INFO_ANDROID,
					.pNext  = &mdai,
					.buffer = _buffer,
				};

				const int32_t memoryType = videoSelectMemoryType(m_renderer, props.memoryTypeBits, 0);

				const VkMemoryAllocateInfo mai =
				{
					.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
					.pNext           = &iahbi,
					.allocationSize  = props.allocationSize,
					.memoryTypeIndex = uint32_t(bx::max(memoryType, 0) ),
				};

				result = vkAllocateMemory(device, &mai, allocCb, &import.memory);
			}

			if (VK_SUCCESS == result)
			{
				result = vkBindImageMemory(device, import.image, import.memory, 0);
			}

			if (VK_SUCCESS == result)
			{
				const VkSamplerYcbcrConversionInfo conversionInfo =
				{
					.sType      = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_INFO,
					.pNext      = NULL,
					.conversion = state->conversion,
				};

				const VkImageViewCreateInfo ivci =
				{
					.sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
					.pNext            = &conversionInfo,
					.flags            = 0,
					.image            = import.image,
					.viewType         = VK_IMAGE_VIEW_TYPE_2D,
					.format           = format,
					.components       =
					{
						.r = VK_COMPONENT_SWIZZLE_IDENTITY,
						.g = VK_COMPONENT_SWIZZLE_IDENTITY,
						.b = VK_COMPONENT_SWIZZLE_IDENTITY,
						.a = VK_COMPONENT_SWIZZLE_IDENTITY,
					},
					.subresourceRange =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = 1,
						.baseArrayLayer = 0,
						.layerCount     = 1,
					},
				};

				result = vkCreateImageView(device, &ivci, allocCb, &import.view);
			}

			if (VK_SUCCESS != result)
			{
				BX_TRACE("MediaCodec: Failed to import AHardwareBuffer (%d).", result);
				vkDestroyImageView(device, import.view,   allocCb);
				vkDestroyImage    (device, import.image,  allocCb);
				vkFreeMemory      (device, import.memory, allocCb);
				return NULL;
			}

			uint32_t idx = m_numImports;

			if (kMaxImports == m_numImports)
			{
				idx = 0;

				for (uint32_t ii = 1; ii < kMaxImports; ++ii)
				{
					if (m_imports[ii].lastUse < m_imports[idx].lastUse)
					{
						idx = ii;
					}
				}

				releaseImport(m_imports[idx]);
			}
			else
			{
				++m_numImports;
			}

			m_imports[idx] = import;

			return &m_imports[idx];
		}

		void dispatchYuvToRgb(uint32_t _slot, TextureVK& _dst)
		{
			if (!waitForPicture(_slot) )
			{
				return;
			}

			ReorderedPicture& picture = m_reorderPool[_slot];

			AHardwareBuffer* buffer = NULL;

			if (AMEDIA_OK != s_ndk.AImage_getHardwareBuffer(picture.image, &buffer)
			||  NULL == buffer)
			{
				return;
			}

			Import* import = getImport(buffer);

			if (NULL == import)
			{
				return;
			}

			YcbcrState& state = m_states[import->state];

			const TextureFormat::Enum dstFormat = TextureFormat::Enum(_dst.m_textureFormat);
			const VkPipeline pipeline = getPipeline(state, dstFormat);

			if (VK_NULL_HANDLE == pipeline)
			{
				return;
			}

			VkDevice device = s_videoVK.device;

			const VkDescriptorSetAllocateInfo dsai =
			{
				.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
				.pNext              = NULL,
				.descriptorPool     = state.descriptorPool,
				.descriptorSetCount = 1,
				.pSetLayouts        = &state.setLayout,
			};

			VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

			if (VK_SUCCESS != vkAllocateDescriptorSets(device, &dsai, &descriptorSet) )
			{
				BX_TRACE("MediaCodec: vkAllocateDescriptorSets failed.");
				return;
			}

			const VkImageViewCreateInfo viewInfo =
			{
				.sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.pNext            = NULL,
				.flags            = 0,
				.image            = _dst.m_textureImage,
				.viewType         = VK_IMAGE_VIEW_TYPE_2D,
				.format           = TextureFormat::RGBA16F == dstFormat ? VK_FORMAT_R16G16B16A16_SFLOAT
					:                   TextureFormat::RGB10A2 == dstFormat ? VK_FORMAT_A2B10G10R10_UNORM_PACK32
					:                   VK_FORMAT_R8G8B8A8_UNORM
					,
				.components       =
				{
					.r = VK_COMPONENT_SWIZZLE_IDENTITY,
					.g = VK_COMPONENT_SWIZZLE_IDENTITY,
					.b = VK_COMPONENT_SWIZZLE_IDENTITY,
					.a = VK_COMPONENT_SWIZZLE_IDENTITY,
				},
				.subresourceRange =
				{
					.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
					.baseMipLevel   = 0,
					.levelCount     = 1,
					.baseArrayLayer = 0,
					.layerCount     = 1,
				},
			};

			VkImageView dstView = VK_NULL_HANDLE;

			if (VK_SUCCESS != vkCreateImageView(device, &viewInfo, s_videoVK.allocCb, &dstView) )
			{
				vkFreeDescriptorSets(device, state.descriptorPool, 1, &descriptorSet);
				return;
			}

			const VkDescriptorImageInfo dstInfo =
			{
				.sampler     = VK_NULL_HANDLE,
				.imageView   = dstView,
				.imageLayout = VK_IMAGE_LAYOUT_GENERAL,
			};

			const VkDescriptorImageInfo srcInfo =
			{
				.sampler     = state.sampler,
				.imageView   = import->view,
				.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			};

			const VkWriteDescriptorSet writes[] =
			{
				{
					.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.pNext            = NULL,
					.dstSet           = descriptorSet,
					.dstBinding       = kSpirvBindShift + 0,
					.dstArrayElement  = 0,
					.descriptorCount  = 1,
					.descriptorType   = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
					.pImageInfo       = &dstInfo,
					.pBufferInfo      = NULL,
					.pTexelBufferView = NULL,
				},
				{
					.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.pNext            = NULL,
					.dstSet           = descriptorSet,
					.dstBinding       = kSpirvBindShift + 1,
					.dstArrayElement  = 0,
					.descriptorCount  = 1,
					.descriptorType   = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
					.pImageInfo       = &srcInfo,
					.pBufferInfo      = NULL,
					.pTexelBufferView = NULL,
				},
			};

			vkUpdateDescriptorSets(device, BX_COUNTOF(writes), writes, 0, NULL);

			PushConstants constants;
			bx::memCopy(constants.yuvToRgb, picture.yuvToRgb, sizeof(constants.yuvToRgb) );

			const VideoPictureRect& rect = picture.picture;
			const float invWidth  = 1.0f / float(import->width);
			const float invHeight = 1.0f / float(import->height);
			constants.uvRect[0] = float(bx::min(rect.width,  import->width) ) * invWidth;
			constants.uvRect[1] = float(bx::min(rect.height, import->height) ) * invHeight;
			constants.uvRect[2] = float(rect.x) * invWidth;
			constants.uvRect[3] = float(rect.y) * invHeight;

			VkCommandBuffer commandBuffer = videoGetCommandBuffer(m_renderer);

			const VkImageSubresourceRange range =
			{
				.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
				.baseMipLevel   = 0,
				.levelCount     = 1,
				.baseArrayLayer = 0,
				.layerCount     = 1,
			};

			const VkImageMemoryBarrier acquire =
			{
				.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
				.pNext               = NULL,
				.srcAccessMask       = 0,
				.dstAccessMask       = VK_ACCESS_SHADER_READ_BIT,
				.oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED,
				.newLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_FOREIGN_EXT,
				.dstQueueFamilyIndex = s_videoVK.globalQueueFamily,
				.image               = import->image,
				.subresourceRange    = range,
			};

			vkCmdPipelineBarrier(commandBuffer
				, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
				, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
				, 0
				, 0, NULL
				, 0, NULL
				, 1, &acquire
				);

			_dst.setState(commandBuffer, VK_IMAGE_LAYOUT_GENERAL);

			vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
			vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, state.pipelineLayout, 0, 1, &descriptorSet, 0, NULL);
			vkCmdPushConstants(commandBuffer, state.pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(constants), &constants);
			vkCmdDispatch(commandBuffer, bx::max<uint32_t>( (m_dstWidth + 7) / 8, 1), bx::max<uint32_t>( (m_dstHeight + 7) / 8, 1), 1);

			const VkImageMemoryBarrier barriers[] =
			{
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = VK_ACCESS_SHADER_WRITE_BIT,
					.dstAccessMask       = VK_ACCESS_SHADER_READ_BIT,
					.oldLayout           = VK_IMAGE_LAYOUT_GENERAL,
					.newLayout           = VK_IMAGE_LAYOUT_GENERAL,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = _dst.m_textureImage,
					.subresourceRange    = range,
				},
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = 0,
					.dstAccessMask       = 0,
					.oldLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					.newLayout           = VK_IMAGE_LAYOUT_GENERAL,
					.srcQueueFamilyIndex = s_videoVK.globalQueueFamily,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_FOREIGN_EXT,
					.image               = import->image,
					.subresourceRange    = range,
				},
			};

			vkCmdPipelineBarrier(commandBuffer
				, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
				, 0
				| VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
				| VK_PIPELINE_STAGE_VERTEX_SHADER_BIT
				| VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
				, 0
				, 0, NULL
				, 0, NULL
				, BX_COUNTOF(barriers), barriers
				);

			videoRelease(m_renderer, dstView);

			DeferredDescriptorSet* deferred = BX_NEW_PTR(g_allocatorBlk, DeferredDescriptorSet);
			deferred->pool = state.descriptorPool;
			deferred->set  = descriptorSet;

			videoReleaseCallback(m_renderer, releaseDescriptorSet, deferred);

			picture.dispatched = true;
		}

		RendererContextVK* m_renderer;
		AMediaCodec*       m_codec;
		AImageReader*      m_reader;
		ANativeWindow*     m_window;
		VideoCodec::Enum   m_videoCodec;

		uint32_t m_dstWidth;
		uint32_t m_dstHeight;
		uint32_t m_codedWidth;
		uint32_t m_codedHeight;
		uint8_t  m_bitDepth;
		int64_t  m_epoch;
		uint64_t m_useCounter;
		uint32_t m_numStates;
		uint32_t m_numImports;
		uint32_t m_nextSlot;
		uint32_t m_currentSlot;
		int32_t  m_displayOrderNext;
		int32_t  m_displayedSlot;
		int32_t  m_prevDisplayedSlot;
		bool     m_eosSent;
		bool     m_eosDone;
		bool     m_codecFailed;
		int32_t  m_inputIdx;
		bool     m_needKey;
		bool     m_needAv1Sequence;
		bool     m_recreate;

		ReorderedPicture m_reorderPool[kVideoMaxReorderInFlight];
		YcbcrState       m_states[kMaxYcbcrStates];
		Import           m_imports[kMaxImports];

		AuQueue             m_auQueue;
		bx::ArrayT<uint8_t> m_csd[2]{ bx::ArrayT<uint8_t>(g_allocatorHandle), bx::ArrayT<uint8_t>(g_allocatorHandle) };
		bx::ArrayT<uint8_t> m_av1SequenceObu{ g_allocatorHandle };

		h264::SPS   m_spsArray[h264::MAX_SPS_ID + 1];
		h264::PPS   m_ppsArray[h264::MAX_PPS_ID + 1];
		bool        m_spsValid[h264::MAX_SPS_ID + 1];
		bool        m_ppsValid[h264::MAX_PPS_ID + 1];
		H264Picture m_h264Picture;
		H264Dpb     m_h264Dpb;

		H265ParameterSets m_h265;
		H265Picture       m_h265Picture;
		H265Dpb           m_h265Dpb;

		Av1Stream   m_av1;
		Av1Frame    m_av1Frame;
		Vp9Stream   m_vp9;
		Vp9Sequence m_vp9Sequence;
	};

	static void destroyDecoder(void* _userData)
	{
		VideoDecoderVK* decoder = (VideoDecoderVK*)_userData;
		decoder->destroy();
		bx::deletePtr(decoder);
	}

	void initVideoDecoder(RendererContextVK* _renderer, const VideoBindingVK& _binding)
	{
		s_videoVK = _binding;

		if (!videoIsExtensionSupported(_renderer, "VK_ANDROID_external_memory_android_hardware_buffer")
		||  NULL == vkGetAndroidHardwareBufferPropertiesANDROID
		||  NULL == vkCreateSamplerYcbcrConversion
		||  NULL == vkDestroySamplerYcbcrConversion)
		{
			BX_TRACE("MediaCodec: VK_ANDROID_external_memory_android_hardware_buffer with Y'CbCr conversion isn't supported.");
			return;
		}

		if (!loadMediaNdk() )
		{
			return;
		}

		bool anySupported = false;

		for (uint32_t ii = 0; ii < VideoCodec::Count; ++ii)
		{
			const VideoCodec::Enum codec = VideoCodec::Enum(ii);

			uint32_t caps = 0;

			if (findDecoder(s_decoder[ii][0], codec, false) )
			{
				caps |= BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420;
			}

			if (VideoCodec::H264 != codec
			&&  findDecoder(s_decoder[ii][1], codec, true) )
			{
				caps |= BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420;
			}

			caps &= getDecodableCodecCaps(codec);

			if (0 != caps)
			{
				g_caps.codecs[ii] |= caps;
				anySupported = true;

				BX_TRACE("MediaCodec: %s decode supported (8-bit: %s, max %dx%d, 10-bit: %s)."
					, getVideoCodecName(codec)
					, s_decoder[ii][0].name
					, s_decoder[ii][0].widths.upper
					, s_decoder[ii][0].heights.upper
					, s_decoder[ii][1].name
					);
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
				const uint32_t required = 0
					| BGFX_CAPS_FORMAT_TEXTURE_2D
					| BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE
					;

				if (required == (g_caps.formats[fmt] & required) )
				{
					g_caps.formats[fmt] |= BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST;
				}
			}
		}
	}

	VideoDecoderVK* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextVK* _renderer, uint16_t _width, uint16_t _height)
	{
		VideoDecoderVK* decoder = BX_NEW_PTR(g_allocatorBlk, VideoDecoderVK);

		if (!decoder->create(_init, _renderer, _width, _height) )
		{
			decoder->destroy();
			bx::deletePtr(decoder);
			return NULL;
		}

		return decoder;
	}

	void videoDecoderDestroy(VideoDecoderVK* _decoder)
	{
		if (NULL != _decoder)
		{
			_decoder->destroyCodec();
			videoReleaseCallback(_decoder->m_renderer, destroyDecoder, _decoder);
		}
	}

	bool videoDecoderDecode(VideoDecoderVK* _decoder, const VideoDecoderFrame& _frame, TextureVK& _dst)
	{
		return _decoder->decode(_frame, _dst);
	}

} } // namespace bgfx::vk

#	endif // BGFX_CONFIG_VIDEO_MEDIACODEC

#endif // BGFX_CONFIG_RENDERER_VULKAN
