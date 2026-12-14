/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "video_player.h"

#include <bx/allocator.h>
#include <bx/bx.h>
#include <bx/array.h>
#include <bx/debug.h>
#include <bx/endian.h>
#include <bx/file.h>
#include <bx/math.h>
#include <bx/readerwriter.h>
#include <bx/sort.h>
#include <bx/timer.h>

#include <entry/entry.h>

BX_PRAGMA_DIAGNOSTIC_PUSH();
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4127) // warning C4127: conditional expression is constant
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4244) // warning C4244: '=': conversion, possible loss of data
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wshadow")
#include "l-smash/lsmash.h"
BX_PRAGMA_DIAGNOSTIC_POP();

#include <mini_video/av1.h>
#include <mini_video/h264.h>
#include <mini_video/h265.h>
#include <mini_video/vp9.h>

struct VideoPlayer::Impl
{
	enum Container
	{
		Mp4,
		AnnexB,
		Obu,
		Ivf,
		Mkv,
	};

	Container              container = Mp4;
	bgfx::VideoCodec::Enum codec     = bgfx::VideoCodec::Count;
	uint8_t  chroma   = 0;
	uint8_t  bitDepth = 8;
	uint8_t  profile  = 0;
	uint8_t  level    = 0;
	uint16_t width    = 0;
	uint16_t height   = 0;
	uint8_t  maxDpbSlots         = 16;
	uint8_t  maxActiveReferences = 4;
	bx::ArrayT<uint8_t> parameterSets;

	lsmash_root_t*           root       = NULL;
	lsmash_file_parameters_t fp         = {};
	bool                     fpOpened   = false;
	uint32_t                 trackId    = 0;
	uint32_t                 lengthSize = 4;

	bx::FileReader reader;
	bool           readerOpened = false;
	uint64_t       fileSize     = 0;

	bx::ArrayT<uint8_t> scratch;

	struct Frame
	{
		uint64_t ptsUs;
		uint64_t offset;
		uint32_t size;
		bool     isKeyframe;
	};

	bx::ArrayT<Frame> frames;
	uint64_t           totalBytes = 0;

	~Impl()
	{
		if (NULL != root)
		{
			lsmash_destroy_root(root);
			root = NULL;
		}

		if (fpOpened)
		{
			lsmash_close_file(&fp);
			fpOpened = false;
		}

		if (readerOpened)
		{
			bx::close(&reader);
			readerOpened = false;
		}
	}
};

namespace
{
	typedef VideoPlayer::Impl Impl;

	const uint32_t kMaxSubmitPerCall = 1;
	const int64_t  kLookaheadUs      = 2 * 1000000;
	const int64_t  kCacheWindowUs    = 2 * kLookaheadUs;
	const uint32_t kMinCachedAuBytes = 16u << 20;
	const float    kRateStepFactor   = 1.25892541f;
	const float    kRateMin          = 0.1f;
	const float    kRateMax          = 100.0f;
	const int64_t  kDefaultFrameUs   = 1000000 / 30;
	const uint32_t kProbeSize        = 64;
	const uint32_t kNalPeekSize      = 1024;
	const uint32_t kVp9PeekSize      = 1;
	const uint32_t kScanBufferSize   = 1 << 20;
	const uint32_t kBoxHeaderSize    = 8;
	const uint8_t  kH264NalUnitTypeMask = 0x1f;

	const uint32_t kHevcNalHeaderSize = 2;

	h265::NAL_UNIT_TYPE hevcNalType(const uint8_t* _nal)
	{
		return h265::NAL_UNIT_TYPE( (_nal[0] >> 1) & 0x3f);
	}

	bool hevcIsParameterSet(h265::NAL_UNIT_TYPE _type)
	{
		return bx::isInRange(_type, h265::NAL_UNIT_TYPE_VPS, h265::NAL_UNIT_TYPE_PPS);
	}

	bool hevcStartsGop(h265::NAL_UNIT_TYPE _type)
	{
		return h265::is_idr(_type) || h265::is_bla(_type);
	}

	namespace obu
	{
		const uint32_t kHeaderMaxSize = 16;
		const uint32_t kAv1CSize      = 4;
	}

	namespace ivf
	{
		const uint32_t kHeaderSize      = 32;
		const uint32_t kFrameHeaderSize = 12;
	}

	namespace mkv
	{
		enum ElementId : uint32_t
		{
			Block            = 0xa1,
			BlockGroup       = 0xa0,
			Cluster          = 0x1f43b675,
			ClusterTimestamp = 0xe7,
			CodecId          = 0x86,
			ContentEncodings = 0x6d80,
			Ebml             = 0x1a45dfa3,
			Info             = 0x1549a966,
			Segment          = 0x18538067,
			SimpleBlock      = 0xa3,
			TimestampScale   = 0x2ad7b1,
			TrackEntry       = 0xae,
			TrackNumber      = 0xd7,
			TrackType        = 0x83,
			Tracks           = 0x1654ae6b,
		};

		const uint32_t kElementHeaderMaxSize = 12;
		const uint32_t kBlockHeaderMaxSize   = 11;
		const uint32_t kScanBufferSize       = 4 << 10;
		const uint64_t kTimestampScale       = 1000000;
		const uint64_t kMaxTimestamp         = uint64_t(1) << 48;
		const uint64_t kTrackTypeVideo       = 1;
		const uint8_t  kBlockLacingMask      = 0x06;
	}

	template <typename Ty>
	Ty readLe(const uint8_t* _data)
	{
		Ty value;
		bx::memCopy(&value, _data, sizeof(value) );
		return bx::toHostEndian(value, true);
	}

	template <typename Ty>
	Ty readBe(const uint8_t* _data)
	{
		Ty value;
		bx::memCopy(&value, _data, sizeof(value) );
		return bx::toHostEndian(value, false);
	}

	bool isFourCC(const uint8_t* _data, const char* _fourcc)
	{
		return 0 == bx::memCmp(_data, _fourcc, 4);
	}

	void avccToAnnexB(bx::ArrayT<uint8_t>& _out, const uint8_t* _in, uint32_t _size, uint32_t _lengthSize)
	{
		uint32_t pos = 0;

		while (pos + _lengthSize <= _size)
		{
			uint32_t naluLen = 0;

			for (uint32_t ii = 0; ii < _lengthSize; ++ii)
			{
				naluLen = (naluLen << 8) | _in[pos + ii];
			}

			pos += _lengthSize;

			if (pos + naluLen > _size)
			{
				break;
			}

			_out.add(0);
			_out.add(0);
			_out.add(1);
			_out.add(bx::ArrayViewT<uint8_t>(_in + pos, _in + pos + naluLen) );

			pos += naluLen;
		}
	}

	template <typename Fn>
	void visitLengthPrefixedNals(const uint8_t* _data, uint32_t _size, uint32_t _lengthSize, Fn _visit)
	{
		uint32_t pos = 0;

		while (pos + _lengthSize <= _size)
		{
			uint32_t naluLen = 0;

			for (uint32_t ii = 0; ii < _lengthSize; ++ii)
			{
				naluLen = (naluLen << 8) | _data[pos + ii];
			}

			pos += _lengthSize;

			if (pos + naluLen > _size)
			{
				break;
			}

			_visit(_data + pos, naluLen);
			pos += naluLen;
		}
	}

	uint32_t appendNalAsAnnexB(bx::ArrayT<uint8_t>& _out, const uint8_t* _nal, uint32_t _nalLen)
	{
		if (NULL == _nal
		||  0 == _nalLen)
		{
			return 0;
		}

		_out.add(0);
		_out.add(0);
		_out.add(1);
		_out.add(bx::ArrayViewT<uint8_t>(_nal, _nal + _nalLen) );

		return 1;
	}

	uint32_t stripEmulationPrevention(uint8_t* _dst, const uint8_t* _src, uint32_t _size)
	{
		uint32_t dstIdx = 0;
		uint32_t zeros  = 0;

		for (uint32_t ii = 0; ii < _size; ++ii)
		{
			if (zeros >= 2
			&&  0x03 == _src[ii])
			{
				zeros = 0;
				continue;
			}

			zeros = (0 == _src[ii]) ? zeros + 1 : 0;
			_dst[dstIdx++] = _src[ii];
		}

		return dstIdx;
	}

	void stripEmulationPrevention(bx::ArrayT<uint8_t>& _dst, const uint8_t* _src, uint32_t _size)
	{
		_dst.setCount(_size);
		_dst.setCount(stripEmulationPrevention(_dst.getPtr(), _src, _size) );
	}

	uint8_t chromaFromFormatIdc(uint32_t _chromaFormatIdc)
	{
		return 3 == _chromaFormatIdc ? 4
			:  2 == _chromaFormatIdc ? 2
			:                          0
			;
	}

	int32_t computePoc(
		  int32_t& _prevPocMsb
		, int32_t& _prevPocLsb
		, const h264::SPS& _sps
		, const h264::SliceHeader& _sh
		, const h264::NALHeader& _nal
		, bool _isIdr
		)
	{
		if (2 == _sps.pic_order_cnt_type)
		{
			const int32_t maxFrameNum = 1 << (_sps.log2_max_frame_num_minus4 + 4);
			int32_t frameNumOffset;
			int32_t poc;

			if (_isIdr)
			{
				frameNumOffset = 0;
				poc            = 0;
			}
			else
			{
				frameNumOffset = _prevPocLsb > _sh.frame_num
					? _prevPocMsb + maxFrameNum
					: _prevPocMsb
					;

				poc = 2 * (frameNumOffset + _sh.frame_num);

				if (0 == _nal.idc)
				{
					poc -= 1;
				}
			}

			_prevPocMsb = frameNumOffset;
			_prevPocLsb = _sh.frame_num;

			return poc;
		}

		if (0 != _sps.pic_order_cnt_type)
		{
			return _sh.frame_num * 2;
		}

		const int32_t maxPocLsb = 1 << (_sps.log2_max_pic_order_cnt_lsb_minus4 + 4);
		int32_t prevPocMsb = _isIdr ? 0 : _prevPocMsb;
		int32_t prevPocLsb = _isIdr ? 0 : _prevPocLsb;

		const int32_t pocLsb = _sh.pic_order_cnt_lsb;
		int32_t pocMsb;

		if (pocLsb < prevPocLsb
		&&  prevPocLsb - pocLsb >= maxPocLsb / 2)
		{
			pocMsb = prevPocMsb + maxPocLsb;
		}
		else if (pocLsb > prevPocLsb
		     &&  pocLsb - prevPocLsb > maxPocLsb / 2)
		{
			pocMsb = prevPocMsb - maxPocLsb;
		}
		else
		{
			pocMsb = prevPocMsb;
		}

		if (0 != _nal.idc)
		{
			_prevPocMsb = pocMsb;
			_prevPocLsb = pocLsb;
		}

		return pocMsb + pocLsb;
	}

	struct H264Tables
	{
		H264Tables()
			: prevPocMsb(0)
			, prevPocLsb(0)
		{
			sps.setCount(h264::MAX_SPS_ID + 1);
			pps.setCount(h264::MAX_PPS_ID + 1);
			bx::memSet(spsValid, 0, sizeof(spsValid) );
			bx::memSet(ppsValid, 0, sizeof(ppsValid) );
		}

		bx::ArrayT<h264::SPS> sps;
		bx::ArrayT<h264::PPS> pps;
		bool    spsValid[h264::MAX_SPS_ID + 1];
		bool    ppsValid[h264::MAX_PPS_ID + 1];
		int32_t prevPocMsb;
		int32_t prevPocLsb;
	};

	void noteH264Sps(Impl& _video, const h264::SPS& _sps, int64_t& _frameUs)
	{
		_video.profile  = uint8_t(_sps.profile_idc);
		_video.level    = uint8_t(_sps.level_idc);
		_video.chroma   = chromaFromFormatIdc(_sps.chroma_format_idc);
		_video.bitDepth = uint8_t(_sps.bit_depth_luma_minus8 + 8);

		const uint32_t frameMbsOnly = 0 != _sps.frame_mbs_only_flag ? 1 : 0;
		const uint32_t codedWidth   = uint32_t(_sps.pic_width_in_mbs_minus1 + 1) * 16;
		const uint32_t codedHeight  = uint32_t(_sps.pic_height_in_map_units_minus1 + 1) * 16 * (2 - frameMbsOnly);

		uint32_t width  = codedWidth;
		uint32_t height = codedHeight;

		if (0 != _sps.frame_cropping_flag)
		{
			const uint32_t cropUnitX = 2;
			const uint32_t cropUnitY = 2 * (2 - frameMbsOnly);
			const uint32_t cropX     = uint32_t(_sps.frame_crop_left_offset + _sps.frame_crop_right_offset) * cropUnitX;
			const uint32_t cropY     = uint32_t(_sps.frame_crop_top_offset  + _sps.frame_crop_bottom_offset) * cropUnitY;

			if (cropX < codedWidth
			&&  cropY < codedHeight)
			{
				width  = codedWidth  - cropX;
				height = codedHeight - cropY;
			}
		}

		_video.width  = uint16_t(width);
		_video.height = uint16_t(height);

		if (0 != _sps.vui_parameters_present_flag
		&&  0 != _sps.vui.timing_info_present_flag
		&&  0 <  _sps.vui.time_scale
		&&  0 <  _sps.vui.num_units_in_tick)
		{
			_frameUs = int64_t(2000000ull * uint64_t(_sps.vui.num_units_in_tick) / uint64_t(_sps.vui.time_scale) );
		}
	}

	bool parseH264ParameterSet(H264Tables& _tables, Impl& _video, int64_t& _frameUs, const uint8_t* _rbsp, uint32_t _size)
	{
		h264::Bitstream bs;
		bs.init(_rbsp, _size);

		h264::NALHeader nal = {};

		if (!h264::read_nal_header(&nal, &bs) )
		{
			return false;
		}

		if (h264::NAL_UNIT_TYPE_SPS == nal.type)
		{
			h264::SPS sps = {};
			h264::read_sps(&sps, &bs);

			if (sps.seq_parameter_set_id < 0
			||  sps.seq_parameter_set_id > h264::MAX_SPS_ID)
			{
				return false;
			}

			_tables.sps[sps.seq_parameter_set_id]      = sps;
			_tables.spsValid[sps.seq_parameter_set_id] = true;
			noteH264Sps(_video, sps, _frameUs);

			return true;
		}

		if (h264::NAL_UNIT_TYPE_PPS == nal.type)
		{
			h264::PPS pps = {};
			h264::read_pps(&pps, &bs);

			if (pps.pic_parameter_set_id < 0
			||  pps.pic_parameter_set_id > h264::MAX_PPS_ID
			||  pps.seq_parameter_set_id < 0
			||  pps.seq_parameter_set_id > h264::MAX_SPS_ID)
			{
				return false;
			}

			_tables.pps[pps.pic_parameter_set_id]      = pps;
			_tables.ppsValid[pps.pic_parameter_set_id] = true;

			return true;
		}

		return false;
	}

	bool h264SlicePoc(H264Tables& _tables, const uint8_t* _rbsp, uint32_t _size, int32_t& _poc)
	{
		h264::Bitstream bs;
		bs.init(_rbsp, _size);

		h264::NALHeader nal = {};

		if (!h264::read_nal_header(&nal, &bs) )
		{
			return false;
		}

		h264::Bitstream peek = bs;
		peek.ue();
		peek.ue();
		const uint32_t ppsId = peek.ue();

		if (ppsId > uint32_t(h264::MAX_PPS_ID)
		||  !_tables.ppsValid[ppsId])
		{
			return false;
		}

		const uint32_t spsId = uint32_t(_tables.pps[ppsId].seq_parameter_set_id);

		if (spsId > uint32_t(h264::MAX_SPS_ID)
		||  !_tables.spsValid[spsId])
		{
			return false;
		}

		h264::SliceHeader sh = {};
		h264::read_slice_header(&sh, &nal, _tables.pps.getPtr(), _tables.sps.getPtr(), &bs);

		const bool isIdr = h264::NAL_UNIT_TYPE_CODED_SLICE_IDR == nal.type;
		_poc = computePoc(_tables.prevPocMsb, _tables.prevPocLsb, _tables.sps[spsId], sh, nal, isIdr);

		return true;
	}

	struct HevcTables
	{
		HevcTables()
			: prevPocMsb(0)
			, prevPocLsb(0)
			, firstPicture(true)
		{
			sps.setCount(h265::MAX_SPS_ID + 1);
			pps.setCount(h265::MAX_PPS_ID + 1);
			bx::memSet(sps.getPtr(), 0, sps.getCount() * sizeof(h265::SPS) );
			bx::memSet(pps.getPtr(), 0, pps.getCount() * sizeof(h265::PPS) );
			bx::memSet(spsValid, 0, sizeof(spsValid) );
			bx::memSet(ppsValid, 0, sizeof(ppsValid) );
		}

		bx::ArrayT<h265::SPS> sps;
		bx::ArrayT<h265::PPS> pps;
		bool    spsValid[h265::MAX_SPS_ID + 1];
		bool    ppsValid[h265::MAX_PPS_ID + 1];
		int32_t prevPocMsb;
		int32_t prevPocLsb;
		bool    firstPicture;
	};

	bool hevcPictureSize(const h265::SPS& _sps, uint32_t& _width, uint32_t& _height)
	{
		const uint32_t chromaFormatIdc = uint32_t(_sps.chroma_format_idc);
		const uint32_t width           = uint32_t(_sps.pic_width_in_luma_samples);
		const uint32_t height          = uint32_t(_sps.pic_height_in_luma_samples);

		uint32_t cropX = 0;
		uint32_t cropY = 0;

		if (0 != _sps.conformance_window_flag)
		{
			const uint32_t subWidthC  = (1 == chromaFormatIdc || 2 == chromaFormatIdc) ? 2 : 1;
			const uint32_t subHeightC = 1 == chromaFormatIdc ? 2 : 1;
			cropX = uint32_t(_sps.conf_win_left_offset + _sps.conf_win_right_offset)  * subWidthC;
			cropY = uint32_t(_sps.conf_win_top_offset  + _sps.conf_win_bottom_offset) * subHeightC;
		}

		if (3 < chromaFormatIdc
		||  0 == width
		||  0 == height
		||  cropX >= width
		||  cropY >= height
		||  8 < uint32_t(_sps.bit_depth_luma_minus8)
		||  12 < uint32_t(_sps.log2_max_pic_order_cnt_lsb_minus4) )
		{
			return false;
		}

		_width  = width  - cropX;
		_height = height - cropY;

		return true;
	}

	int64_t hevcFrameUs(const h265::SPS& _sps)
	{
		const auto& vui = _sps.vui;

		if (0 == _sps.vui_parameters_present_flag
		||  0 == vui.vui_timing_info_present_flag
		||  0 == vui.vui_num_units_in_tick
		||  0 == vui.vui_time_scale)
		{
			return 0;
		}

		return int64_t(1000000ull * uint64_t(uint32_t(vui.vui_num_units_in_tick) ) / uint64_t(uint32_t(vui.vui_time_scale) ) );
	}

	void noteHevcSps(Impl& _video, const h265::SPS& _sps)
	{
		uint32_t width  = 0;
		uint32_t height = 0;
		hevcPictureSize(_sps, width, height);

		_video.profile  = uint8_t(_sps.ptl.general_profile_idc);
		_video.level    = uint8_t(_sps.ptl.general_level_idc);
		_video.chroma   = chromaFromFormatIdc(uint32_t(_sps.chroma_format_idc) );
		_video.bitDepth = uint8_t(_sps.bit_depth_luma_minus8 + 8);
		_video.width    = uint16_t(width);
		_video.height   = uint16_t(height);
	}

	bool readHevcSps(const uint8_t* _rbsp, uint32_t _size, h265::SPS& _out)
	{
		if (_size <= kHevcNalHeaderSize)
		{
			return false;
		}

		h265::Bitstream bs;
		bs.init(_rbsp + kHevcNalHeaderSize, _size - kHevcNalHeaderSize);

		_out = {};
		h265::read_sps(&_out, &bs);

		uint32_t width;
		uint32_t height;

		return true
			&& uint32_t(_out.sps_seq_parameter_set_id) <= h265::MAX_SPS_ID
			&& hevcPictureSize(_out, width, height)
			;
	}

	bool parseHevcParameterSet(HevcTables& _tables, const uint8_t* _rbsp, uint32_t _size)
	{
		if (_size <= kHevcNalHeaderSize)
		{
			return false;
		}

		const h265::NAL_UNIT_TYPE type = hevcNalType(_rbsp);

		if (h265::NAL_UNIT_TYPE_SPS == type)
		{
			h265::SPS sps;

			if (readHevcSps(_rbsp, _size, sps) )
			{
				const uint32_t id = uint32_t(sps.sps_seq_parameter_set_id);
				_tables.sps[id]      = sps;
				_tables.spsValid[id] = true;
				return true;
			}
		}
		else if (h265::NAL_UNIT_TYPE_PPS == type)
		{
			h265::Bitstream bs;
			bs.init(_rbsp + kHevcNalHeaderSize, _size - kHevcNalHeaderSize);

			h265::PPS pps = {};
			h265::read_pps(&pps, &bs);

			const uint32_t id = uint32_t(pps.pps_pic_parameter_set_id);

			if (id <= h265::MAX_PPS_ID
			&&  uint32_t(pps.pps_seq_parameter_set_id) <= h265::MAX_SPS_ID)
			{
				_tables.pps[id]      = pps;
				_tables.ppsValid[id] = true;
				return true;
			}
		}

		return false;
	}

	bool hevcSlicePoc(HevcTables& _tables, const uint8_t* _rbsp, uint32_t _size, int32_t& _poc)
	{
		h265::Bitstream bs;
		bs.init(_rbsp, _size);

		h265::NALHeader nal;

		if (!h265::read_nal_header(&nal, &bs) )
		{
			return false;
		}

		h265::SliceHeader sh = {};

		if (!h265::read_slice_header(&sh, &nal, _tables.pps.getPtr(), _tables.sps.getPtr(), &bs)
		||  !_tables.ppsValid[sh.slice_pic_parameter_set_id])
		{
			return false;
		}

		const uint32_t spsId = uint32_t(_tables.pps[sh.slice_pic_parameter_set_id].pps_seq_parameter_set_id);

		if (!_tables.spsValid[spsId])
		{
			return false;
		}

		const h265::SPS& sps = _tables.sps[spsId];

		const int32_t maxPocLsb = 1 << (sps.log2_max_pic_order_cnt_lsb_minus4 + 4);
		const int32_t pocLsb    = int32_t(sh.slice_pic_order_cnt_lsb);

		int32_t pocMsb;

		if (hevcStartsGop(nal.type)
		|| (h265::NAL_UNIT_TYPE_CRA_NUT == nal.type && _tables.firstPicture) )
		{
			pocMsb = 0;
		}
		else if (pocLsb < _tables.prevPocLsb
		     &&  _tables.prevPocLsb - pocLsb >= maxPocLsb / 2)
		{
			pocMsb = _tables.prevPocMsb + maxPocLsb;
		}
		else if (pocLsb > _tables.prevPocLsb
		     &&  pocLsb - _tables.prevPocLsb > maxPocLsb / 2)
		{
			pocMsb = _tables.prevPocMsb - maxPocLsb;
		}
		else
		{
			pocMsb = _tables.prevPocMsb;
		}

		_tables.prevPocMsb   = pocMsb;
		_tables.prevPocLsb   = pocLsb;
		_tables.firstPicture = false;

		_poc = pocMsb + pocLsb;

		return true;
	}

	bool parseAv1SequenceHeader(const uint8_t* _data, uint32_t _size, av1::SequenceHeader& _out)
	{
		av1::Bitstream bs;
		bs.init(_data, _size);

		return av1::read_sequence_header(&_out, &bs);
	}

	int64_t av1FrameUs(const av1::SequenceHeader& _seq)
	{
		const auto& timing = _seq.timing_info;

		if (!_seq.timing_info_present_flag
		||  0 == timing.num_units_in_display_tick
		||  0 == timing.time_scale)
		{
			return 0;
		}

		const uint64_t ticksPerPicture = timing.equal_picture_interval
			? uint64_t(timing.num_ticks_per_picture_minus_1) + 1
			: 1
			;

		return int64_t(1000000ull * uint64_t(timing.num_units_in_display_tick) * ticksPerPicture / uint64_t(timing.time_scale) );
	}

	void noteAv1SequenceHeader(Impl& _video, const av1::SequenceHeader& _seq)
	{
		const auto& color = _seq.color_config;

		_video.profile  = uint8_t(_seq.seq_profile);
		_video.level    = uint8_t(_seq.seq_level_idx[0]);
		_video.bitDepth = uint8_t(_seq.BitDepth);
		_video.chroma   = color.subsampling_x && color.subsampling_y ? 0
			:             color.subsampling_x                        ? 2
			:                                                          4
			;
		_video.width  = uint16_t(_seq.max_frame_width_minus_1  + 1);
		_video.height = uint16_t(_seq.max_frame_height_minus_1 + 1);
	}

	template <typename Fn>
	void visitObus(const uint8_t* _data, uint32_t _size, Fn _visit)
	{
		uint32_t pos = 0;

		while (pos < _size)
		{
			av1::OBUHeader obu;

			if (!av1::read_obu_header(&obu, _data + pos, _size - pos) )
			{
				break;
			}

			const uint32_t obuSize = obu.header_size + obu.payload_size;
			_visit(obu.type, _data + pos, obuSize, _data + pos + obu.header_size, obu.payload_size);
			pos += obuSize;
		}
	}

	bool av1FrameIsKey(const uint8_t* _payload, uint32_t _size, bool _reducedStillPictureHeader)
	{
		if (0 == _size)
		{
			return false;
		}

		if (_reducedStillPictureHeader)
		{
			return true;
		}

		av1::Bitstream bs;
		bs.init(_payload, _size);

		if (0 != bs.f1() )
		{
			return false;
		}

		const uint32_t frameType = bs.f(2);
		const bool     showFrame = 0 != bs.f1();

		return av1::FRAME_TYPE_KEY == frameType && showFrame;
	}

	bool av1TemporalUnitIsKey(const uint8_t* _data, uint32_t _size, bool _reducedStillPictureHeader)
	{
		bool seen = false;
		bool key  = false;

		visitObus(_data, _size, [&](av1::OBU_TYPE _type, const uint8_t*, uint32_t, const uint8_t* _payload, uint32_t _payloadSize)
		{
			if (!seen
			&& (av1::OBU_TYPE_FRAME_HEADER == _type || av1::OBU_TYPE_FRAME == _type) )
			{
				seen = true;
				key  = av1FrameIsKey(_payload, _payloadSize, _reducedStillPictureHeader);
			}
		});

		return key;
	}

	bool takeAv1SequenceHeader(Impl& _video, av1::SequenceHeader& _seq, const uint8_t* _data, uint32_t _size)
	{
		bool found = false;

		visitObus(_data, _size, [&](av1::OBU_TYPE _type, const uint8_t* _obu, uint32_t _obuSize, const uint8_t* _payload, uint32_t _payloadSize)
		{
			if (!found
			&&  av1::OBU_TYPE_SEQUENCE_HEADER == _type
			&&  parseAv1SequenceHeader(_payload, _payloadSize, _seq) )
			{
				found = true;
				_video.parameterSets.clear();
				_video.parameterSets.add(bx::ArrayViewT<uint8_t>(_obu, _obu + _obuSize) );
			}
		});

		return found;
	}

	bool vp9FrameIsKey(const uint8_t* _data, uint32_t _size)
	{
		vp9::Bitstream bs;
		bs.init(_data, _size);

		if (uint32_t(vp9::FRAME_MARKER) != bs.f(2) )
		{
			return false;
		}

		const uint32_t profileLow  = bs.f1();
		const uint32_t profileHigh = bs.f1();

		if (0 != profileLow
		&&  0 != profileHigh)
		{
			bs.f1();
		}

		const bool showExistingFrame = 0 != bs.f1();
		const bool key = uint32_t(vp9::FRAME_TYPE_KEY) == bs.f1();

		return true
			&& !bs.overrun
			&& !showExistingFrame
			&& key
			;
	}

	bool takeVp9KeyFrame(Impl& _video, const uint8_t* _data, uint32_t _size)
	{
		vp9::Superframe superframe;

		if (!vp9::read_superframe(&superframe, _data, _size) )
		{
			return false;
		}

		vp9::References  refs  = {};
		vp9::ColorConfig color = {};

		int32_t width   = 0;
		int32_t height  = 0;
		int32_t profile = 0;
		bool    key     = false;

		for (int32_t ii = 0; ii < superframe.num_frames; ++ii)
		{
			vp9::Bitstream bs;
			bs.init(_data + superframe.offset[ii], superframe.size[ii]);

			vp9::FrameHeader fh;

			if (!vp9::read_frame_header(&fh, &refs, &bs) )
			{
				break;
			}

			if (0 == fh.show_existing_frame
			&&  vp9::FRAME_TYPE_KEY == fh.frame_type)
			{
				profile = fh.Profile;
				color   = fh.color_config;
				key     = true;
			}

			width  = bx::max(width,  fh.FrameWidth);
			height = bx::max(height, fh.FrameHeight);

			vp9::update_references(&refs, &fh);
		}

		if (!key
		||  width  > UINT16_MAX
		||  height > UINT16_MAX)
		{
			return false;
		}

		_video.profile  = uint8_t(profile);
		_video.level    = 0;
		_video.bitDepth = uint8_t(color.BitDepth);
		_video.chroma   = 0 != color.subsampling_x && 0 != color.subsampling_y ? 0
			:             0 != color.subsampling_x                             ? 2
			:                                                                    4
			;
		_video.width               = uint16_t(width);
		_video.height              = uint16_t(height);
		_video.maxDpbSlots         = vp9::NUM_REF_FRAMES + 1;
		_video.maxActiveReferences = vp9::REFS_PER_FRAME;

		_video.parameterSets.clear();
		_video.parameterSets.add(bx::ArrayViewT<uint8_t>(_data, _data + _size) );

		return true;
	}

	struct Probe
	{
		Impl::Container        container;
		bgfx::VideoCodec::Enum codec;
	};

	bool probeAnnexB(const uint8_t* _data, uint32_t _size, bgfx::VideoCodec::Enum& _codec)
	{
		uint32_t header = 0;

		if (4 <= _size && 0 == _data[0] && 0 == _data[1] && 0 == _data[2] && 1 == _data[3])
		{
			header = 4;
		}
		else if (3 <= _size && 0 == _data[0] && 0 == _data[1] && 1 == _data[2])
		{
			header = 3;
		}
		else
		{
			return false;
		}

		if (_size < header + 2
		||  0 != (_data[header] & 0x80) )
		{
			return false;
		}

		h265::Bitstream hevcBs;
		hevcBs.init(_data + header, kHevcNalHeaderSize);

		h265::NALHeader hevcNal;

		if (h265::read_nal_header(&hevcNal, &hevcBs)
		&&  0 == hevcNal.nuh_layer_id
		&& (false
			|| hevcIsParameterSet(hevcNal.type)
			|| h265::NAL_UNIT_TYPE_AUD        == hevcNal.type
			|| h265::NAL_UNIT_TYPE_PREFIX_SEI == hevcNal.type
			|| h265::is_irap(hevcNal.type)
			) )
		{
			_codec = bgfx::VideoCodec::H265;
			return true;
		}

		const uint8_t h264Type = _data[header] & kH264NalUnitTypeMask;

		const bool h264Head = false
			|| h264::NAL_UNIT_TYPE_SPS             == h264Type
			|| h264::NAL_UNIT_TYPE_PPS             == h264Type
			|| h264::NAL_UNIT_TYPE_AUD             == h264Type
			|| h264::NAL_UNIT_TYPE_SEI             == h264Type
			|| h264::NAL_UNIT_TYPE_CODED_SLICE_IDR == h264Type
			;

		if (h264Head)
		{
			_codec = bgfx::VideoCodec::H264;
			return true;
		}

		return false;
	}

	bool probeObu(const uint8_t* _data, uint32_t _size)
	{
		av1::OBUHeader obu;

		if (!av1::read_obu_header(&obu, _data, _size)
		||  !obu.has_size_field)
		{
			return false;
		}

		if (av1::OBU_TYPE_SEQUENCE_HEADER == obu.type)
		{
			return true;
		}

		if (av1::OBU_TYPE_TEMPORAL_DELIMITER != obu.type
		||  0 != obu.payload_size)
		{
			return false;
		}

		const uint32_t next = obu.header_size;

		return true
			&& av1::read_obu_header(&obu, _data + next, _size - next)
			&& obu.has_size_field
			&& av1::OBU_TYPE_SEQUENCE_HEADER == obu.type
			;
	}

	bool probeBytes(const uint8_t* _data, uint32_t _size, Probe& _out)
	{
		if (12 <= _size)
		{
			const uint8_t* box = _data + 4;

			if (isFourCC(box, "ftyp")
			||  isFourCC(box, "moov")
			||  isFourCC(box, "mdat")
			||  isFourCC(box, "free")
			||  isFourCC(box, "skip")
			||  isFourCC(box, "wide") )
			{
				_out = { Impl::Mp4, bgfx::VideoCodec::Count };
				return true;
			}

			if (isFourCC(_data, "DKIF")
			&&  isFourCC(_data + 8, "AV01") )
			{
				_out = { Impl::Ivf, bgfx::VideoCodec::AV1 };
				return true;
			}

			if (isFourCC(_data, "DKIF")
			&&  isFourCC(_data + 8, "VP90") )
			{
				_out = { Impl::Ivf, bgfx::VideoCodec::VP9 };
				return true;
			}

			if (uint32_t(mkv::Ebml) == readBe<uint32_t>(_data) )
			{
				_out = { Impl::Mkv, bgfx::VideoCodec::VP9 };
				return true;
			}
		}

		bgfx::VideoCodec::Enum codec;

		if (probeAnnexB(_data, _size, codec) )
		{
			_out = { Impl::AnnexB, codec };
			return true;
		}

		if (probeObu(_data, _size) )
		{
			_out = { Impl::Obu, bgfx::VideoCodec::AV1 };
			return true;
		}

		return false;
	}

	bool probeFile(const bx::FilePath& _filePath, Probe& _out)
	{
		bx::FileReader reader;
		bx::Error err;

		if (!bx::open(&reader, _filePath, &err) )
		{
			return false;
		}

		uint8_t data[kProbeSize] = {};
		const int32_t size = bx::read(&reader, data, sizeof(data), &err);
		bx::close(&reader);

		return 0 < size
			&& probeBytes(data, uint32_t(size), _out)
			;
	}

	class FileScanner
	{
	public:
		FileScanner(bx::FileReaderI* _reader, uint64_t _size, uint32_t _bufferSize = kScanBufferSize)
			: m_reader(_reader)
			, m_size(_size)
			, m_bufferPos(0)
			, m_bufferLen(0)
		{
			m_buffer.setCount(_bufferSize);
		}

		const uint8_t* window(uint64_t _pos, uint32_t _minLen, uint32_t& _len)
		{
			if (_pos >= m_size)
			{
				_len = 0;
				return NULL;
			}

			const uint64_t want = bx::min<uint64_t>(_minLen, m_size - _pos);

			if (_pos < m_bufferPos
			||  _pos + want > m_bufferPos + m_bufferLen)
			{
				refill(_pos);
			}

			_len = uint32_t(bx::min<uint64_t>(m_bufferPos + m_bufferLen - _pos, UINT32_MAX) );

			return &m_buffer[uint32_t(_pos - m_bufferPos)];
		}

		uint64_t size() const
		{
			return m_size;
		}

	private:
		void refill(uint64_t _pos)
		{
			bx::Error err;
			bx::seek(m_reader, int64_t(_pos), bx::Whence::Begin);
			const int32_t len = bx::read(m_reader, m_buffer.getPtr(), int32_t(m_buffer.getCount() ), &err);

			m_bufferPos = _pos;
			m_bufferLen = 0 < len ? uint32_t(len) : 0;
		}

		bx::FileReaderI*     m_reader;
		uint64_t             m_size;
		uint64_t             m_bufferPos;
		uint32_t             m_bufferLen;
		bx::ArrayT<uint8_t> m_buffer;
	};

	uint64_t findStartCode(FileScanner& _scanner, uint64_t _pos)
	{
		const uint64_t size = _scanner.size();

		while (_pos + 3 <= size)
		{
			uint32_t len;
			const uint8_t* data = _scanner.window(_pos, 3, len);

			if (NULL == data
			||  len < 3)
			{
				break;
			}

			uint32_t ii = 0;

			for (; ii + 3 <= len; ++ii)
			{
				if (0 == data[ii]
				&&  0 == data[ii+1]
				&&  1 == data[ii+2])
				{
					const uint64_t sc = _pos + ii;

					if (0 < ii)
					{
						return 0 == data[ii-1] ? sc - 1 : sc;
					}

					if (0 < sc)
					{
						uint32_t prevLen;
						const uint8_t* prev = _scanner.window(sc - 1, 1, prevLen);
						return NULL != prev && 0 == prev[0] ? sc - 1 : sc;
					}

					return sc;
				}
			}

			_pos += ii;
		}

		return size;
	}

	struct GopPicture
	{
		int32_t  poc;
		uint32_t frame;
	};

	int32_t compareGopPicture(const void* _lhs, const void* _rhs)
	{
		const GopPicture& lhs = *(const GopPicture*)_lhs;
		const GopPicture& rhs = *(const GopPicture*)_rhs;

		if (lhs.poc != rhs.poc)
		{
			return lhs.poc < rhs.poc ? -1 : 1;
		}

		return lhs.frame < rhs.frame ? -1 : lhs.frame > rhs.frame ? 1 : 0;
	}

	void finalizeGop(Impl& _video, bx::ArrayT<GopPicture>& _gop, uint64_t& _displayBase, int64_t _frameUs)
	{
		if (_gop.isEmpty() )
		{
			return;
		}

		bx::quickSort(_gop.getPtr(), _gop.getCount(), sizeof(GopPicture), compareGopPicture);

		for (uint32_t ii = 0, num = _gop.getCount(); ii < num; ++ii)
		{
			_video.frames[_gop[ii].frame].ptsUs = (_displayBase + ii) * uint64_t(_frameUs);
		}

		_displayBase += _gop.getCount();
		_gop.clear();
	}

	void closeFrame(Impl& _video, uint64_t _end)
	{
		if (!_video.frames.isEmpty() )
		{
			Impl::Frame& last = _video.frames[_video.frames.getCount()-1];
			last.size = uint32_t(_end - last.offset);
			_video.totalBytes += last.size;
		}
	}

	bool indexAnnexB(Impl& _video)
	{
		const bool isHevc = bgfx::VideoCodec::H265 == _video.codec;

		FileScanner scanner(&_video.reader, _video.fileSize);

		H264Tables h264Tables;
		HevcTables hevcTables;

		int64_t  frameUs     = 0;
		uint64_t displayBase = 0;
		uint64_t unitBegin   = UINT64_MAX;
		uint64_t pos         = findStartCode(scanner, 0);

		bx::ArrayT<GopPicture> gop;
		bx::ArrayT<uint8_t>    rbsp;
		rbsp.setCount(kNalPeekSize);

		while (pos < scanner.size() )
		{
			uint32_t len;
			const uint8_t* sc = scanner.window(pos, 4, len);

			if (NULL == sc
			||  len < 3)
			{
				break;
			}

			const uint32_t scLen  = 1 == sc[2] ? 3 : 4;
			const uint64_t header = pos + scLen;
			const uint64_t next   = findStartCode(scanner, header);

			if (header >= next)
			{
				pos = next;
				continue;
			}

			const uint32_t peek     = uint32_t(bx::min<uint64_t>(next - header, kNalPeekSize) );
			const uint8_t* nal      = scanner.window(header, peek, len);
			const uint32_t nalLen   = bx::min(peek, len);
			const uint32_t rbspSize = stripEmulationPrevention(rbsp.getPtr(), nal, nalLen);
			const uint32_t minSize  = isHevc ? kHevcNalHeaderSize + 1 : 2;

			if (rbspSize < minSize)
			{
				pos = next;
				continue;
			}

			bool parameterSet;
			bool slice;
			bool firstSlice;
			bool keyframe;

			if (isHevc)
			{
				const h265::NAL_UNIT_TYPE type = hevcNalType(rbsp.getPtr() );
				parameterSet = hevcIsParameterSet(type);
				slice        = h265::is_vcl(type);
				firstSlice   = 0 != (rbsp[kHevcNalHeaderSize] & 0x80);
				keyframe     = h265::is_irap(type);
			}
			else
			{
				const uint8_t type = rbsp[0] & kH264NalUnitTypeMask;
				parameterSet = h264::NAL_UNIT_TYPE_SPS == type || h264::NAL_UNIT_TYPE_PPS == type;
				slice        = h264::NAL_UNIT_TYPE_CODED_SLICE_NON_IDR == type || h264::NAL_UNIT_TYPE_CODED_SLICE_IDR == type;
				firstSlice   = 0 != (rbsp[1] & 0x80);
				keyframe     = h264::NAL_UNIT_TYPE_CODED_SLICE_IDR == type;
			}

			if (parameterSet)
			{
				if (isHevc)
				{
					parseHevcParameterSet(hevcTables, rbsp.getPtr(), rbspSize);
				}
				else
				{
					parseH264ParameterSet(h264Tables, _video, frameUs, rbsp.getPtr(), rbspSize);
				}

				if (_video.frames.isEmpty()
				&&  UINT64_MAX == unitBegin)
				{
					appendNalAsAnnexB(_video.parameterSets, nal, nalLen);
				}
				else
				{
					unitBegin = bx::min(unitBegin, pos);
				}
			}
			else if (slice && firstSlice)
			{
				const uint64_t start = UINT64_MAX != unitBegin ? unitBegin : pos;
				closeFrame(_video, start);

				int32_t poc = 0;

				const bool haveOrder = isHevc
					? hevcSlicePoc(hevcTables, rbsp.getPtr(), rbspSize, poc)
					: h264SlicePoc(h264Tables, rbsp.getPtr(), rbspSize, poc)
					;

				const bool gopStart = isHevc
					? hevcStartsGop(hevcNalType(rbsp.getPtr() ) )
					: keyframe
					;

				if (gopStart)
				{
					finalizeGop(_video, gop, displayBase, 0 != frameUs ? frameUs : kDefaultFrameUs);
				}

				const uint32_t frameIdx = _video.frames.getCount();

				_video.frames.add(
					{
						.ptsUs      = 0,
						.offset     = start,
						.size       = 0,
						.isKeyframe = keyframe,
					});

				gop.add({ haveOrder ? poc : int32_t(frameIdx), frameIdx });
				unitBegin = UINT64_MAX;
			}
			else if (!slice
			     &&  !_video.frames.isEmpty() )
			{
				unitBegin = bx::min(unitBegin, pos);
			}

			pos = next;
		}

		closeFrame(_video, scanner.size() );

		if (0 == frameUs
		&&  isHevc)
		{
			for (uint32_t ii = 0; ii <= h265::MAX_SPS_ID; ++ii)
			{
				if (hevcTables.spsValid[ii])
				{
					noteHevcSps(_video, hevcTables.sps[ii]);
					frameUs = hevcFrameUs(hevcTables.sps[ii]);
					break;
				}
			}
		}

		finalizeGop(_video, gop, displayBase, 0 != frameUs ? frameUs : kDefaultFrameUs);

		return !_video.frames.isEmpty()
			&& !_video.parameterSets.isEmpty()
			&& 0 != _video.width
			&& 0 != _video.height
			;
	}

	bool indexObu(Impl& _video)
	{
		FileScanner scanner(&_video.reader, _video.fileSize);

		av1::SequenceHeader seq = {};
		bool haveSeq   = false;
		bool keySeen   = false;
		uint64_t pos   = 0;

		while (pos < scanner.size() )
		{
			uint32_t len;
			const uint8_t* data = scanner.window(pos, obu::kHeaderMaxSize, len);
			av1::OBUHeader obu;

			if (NULL == data
			||  !av1::read_obu_header(&obu, data, uint32_t(bx::min<uint64_t>(scanner.size() - pos, UINT32_MAX) ) ) )
			{
				break;
			}

			const uint64_t payload = pos + obu.header_size;
			const uint64_t next    = obu.has_size_field
				? payload + obu.payload_size
				: scanner.size()
				;

			if (av1::OBU_TYPE_TEMPORAL_DELIMITER == obu.type
			||  _video.frames.isEmpty() )
			{
				closeFrame(_video, pos);

				_video.frames.add(
					{
						.ptsUs      = 0,
						.offset     = pos,
						.size       = 0,
						.isKeyframe = false,
					});

				keySeen = false;
			}

			if (av1::OBU_TYPE_SEQUENCE_HEADER == obu.type
			&&  !haveSeq)
			{
				const uint32_t obuSize = uint32_t(next - pos);
				const uint8_t* whole   = scanner.window(pos, obuSize, len);

				if (NULL != whole
				&&  obuSize <= len
				&&  parseAv1SequenceHeader(whole + obu.header_size, obu.payload_size, seq) )
				{
					haveSeq = true;
					_video.parameterSets.add(bx::ArrayViewT<uint8_t>(whole, whole + obuSize) );
				}
			}
			else if (!keySeen
			     && (av1::OBU_TYPE_FRAME_HEADER == obu.type || av1::OBU_TYPE_FRAME == obu.type) )
			{
				const uint8_t* head = scanner.window(payload, 1, len);
				keySeen = true;
				_video.frames[_video.frames.getCount()-1].isKeyframe = NULL != head && av1FrameIsKey(head, 1, 0 != seq.reduced_still_picture_header);
			}

			pos = next;
		}

		closeFrame(_video, scanner.size() );

		if (!haveSeq)
		{
			return false;
		}

		noteAv1SequenceHeader(_video, seq);

		const int64_t seqFrameUs = av1FrameUs(seq);
		const int64_t frameUs    = 0 != seqFrameUs ? seqFrameUs : kDefaultFrameUs;

		for (uint32_t ii = 0, num = _video.frames.getCount(); ii < num; ++ii)
		{
			_video.frames[ii].ptsUs = uint64_t(ii) * uint64_t(frameUs);
		}

		return !_video.frames.isEmpty();
	}

	bool takeFirstVp9KeyFrame(Impl& _video)
	{
		for (uint32_t ii = 0; ii < uint32_t(_video.frames.getCount() ); ++ii)
		{
			const Impl::Frame& frame = _video.frames[ii];

			if (!frame.isKeyframe)
			{
				continue;
			}

			bx::ArrayT<uint8_t> data;
			data.setCount(frame.size);

			bx::Error err;
			bx::seek(&_video.reader, int64_t(frame.offset), bx::Whence::Begin);
			const int32_t read = bx::read(&_video.reader, data.getPtr(), int32_t(frame.size), &err);

			return true
				&& err.isOk()
				&& uint32_t(read) == frame.size
				&& takeVp9KeyFrame(_video, data.getPtr(), frame.size)
				;
		}

		return false;
	}

	bool indexIvf(Impl& _video)
	{
		FileScanner scanner(&_video.reader, _video.fileSize);

		uint32_t len;
		const uint8_t* header = scanner.window(0, ivf::kHeaderSize, len);

		if (NULL == header
		||  len < ivf::kHeaderSize)
		{
			return false;
		}

		const uint32_t headerSize  = readLe<uint16_t>(header + 6);
		const uint32_t timebaseDen = readLe<uint32_t>(header + 16);
		const uint32_t timebaseNum = readLe<uint32_t>(header + 20);

		const bool isVp9 = bgfx::VideoCodec::VP9 == _video.codec;

		av1::SequenceHeader seq = {};
		bool haveSeq = false;

		uint64_t pos = bx::max<uint32_t>(headerSize, ivf::kHeaderSize);

		while (pos + ivf::kFrameHeaderSize <= scanner.size() )
		{
			const uint8_t* frameHeader = scanner.window(pos, ivf::kFrameHeaderSize, len);

			if (NULL == frameHeader
			||  len < ivf::kFrameHeaderSize)
			{
				break;
			}

			const uint32_t size   = readLe<uint32_t>(frameHeader);
			const uint64_t pts    = readLe<uint64_t>(frameHeader + 4);
			const uint64_t offset = pos + ivf::kFrameHeaderSize;
			const uint32_t want   = isVp9 ? bx::min(size, kVp9PeekSize) : size;

			if (0 == size
			||  offset + size > scanner.size()
			||  kScanBufferSize < want)
			{
				break;
			}

			const uint8_t* data = scanner.window(offset, want, len);

			if (NULL == data
			||  len < want)
			{
				break;
			}

			if (!isVp9
			&&  !haveSeq)
			{
				haveSeq = takeAv1SequenceHeader(_video, seq, data, size);
			}

			const uint64_t ptsUs = 0 != timebaseDen
				? pts * uint64_t(timebaseNum) * 1000000ull / uint64_t(timebaseDen)
				: uint64_t(_video.frames.getCount() ) * uint64_t(kDefaultFrameUs)
				;

			_video.frames.add(
				{
					.ptsUs      = ptsUs,
					.offset     = offset,
					.size       = size,
					.isKeyframe = isVp9
						? vp9FrameIsKey(data, want)
						: av1TemporalUnitIsKey(data, size, 0 != seq.reduced_still_picture_header),
				});

			_video.totalBytes += size;
			pos = offset + size;
		}

		if (isVp9)
		{
			return takeFirstVp9KeyFrame(_video);
		}

		if (!haveSeq)
		{
			return false;
		}

		noteAv1SequenceHeader(_video, seq);

		return !_video.frames.isEmpty();
	}

	struct MkvElement
	{
		uint32_t id;
		uint64_t data;
		uint64_t size;
		bool     unknownSize;
	};

	uint32_t getMkvVintLength(uint8_t _first)
	{
		return bx::countLeadingZeros<uint8_t>(_first) + 1;
	}

	bool readMkvVint(const uint8_t* _data, uint32_t _size, uint32_t& _outLength, uint64_t& _outValue, bool& _outUnknown)
	{
		_outLength = 0 < _size ? getMkvVintLength(_data[0]) : 9;

		if (8 < _outLength
		||  _outLength > _size)
		{
			return false;
		}

		const uint64_t max = (uint64_t(1) << (7 * _outLength) ) - 1;

		_outValue = _data[0] & (0xff >> _outLength);

		for (uint32_t ii = 1; ii < _outLength; ++ii)
		{
			_outValue = (_outValue << 8) | _data[ii];
		}

		_outUnknown = max == _outValue;

		return true;
	}

	bool readMkvElement(FileScanner& _scanner, uint64_t _pos, MkvElement& _out)
	{
		uint32_t len;
		const uint8_t* data = _scanner.window(_pos, mkv::kElementHeaderMaxSize, len);

		if (NULL == data
		||  0 == len)
		{
			return false;
		}

		const uint32_t idLength = getMkvVintLength(data[0]);

		if (4 < idLength
		||  idLength >= len)
		{
			return false;
		}

		_out.id = 0;

		for (uint32_t ii = 0; ii < idLength; ++ii)
		{
			_out.id = (_out.id << 8) | data[ii];
		}

		uint32_t sizeLength;

		if (!readMkvVint(data + idLength, len - idLength, sizeLength, _out.size, _out.unknownSize) )
		{
			return false;
		}

		_out.data = _pos + idLength + sizeLength;

		return true;
	}

	uint64_t readMkvUint(FileScanner& _scanner, const MkvElement& _element)
	{
		if (8 < _element.size)
		{
			return 0;
		}

		const uint32_t size = uint32_t(_element.size);

		uint32_t len;
		const uint8_t* data = _scanner.window(_element.data, size, len);

		if (NULL == data
		||  len < size)
		{
			return 0;
		}

		uint64_t value = 0;

		for (uint32_t ii = 0; ii < size; ++ii)
		{
			value = (value << 8) | data[ii];
		}

		return value;
	}

	bool isMkvVp9(FileScanner& _scanner, const MkvElement& _element)
	{
		static const char s_codecId[] = "V_VP9";
		const uint32_t size = sizeof(s_codecId) - 1;

		uint32_t len;
		const uint8_t* data = _scanner.window(_element.data, size, len);

		return true
			&& NULL != data
			&& size <= len
			&& size <= _element.size
			&& 0 == bx::memCmp(data, s_codecId, size)
			;
	}

	struct MkvTrack
	{
		uint64_t number = 0;
		uint64_t type   = 0;
		bool     isVp9  = false;
		bool     encoded = false;
	};

	bool indexMkv(Impl& _video)
	{
		FileScanner scanner(&_video.reader, _video.fileSize, mkv::kScanBufferSize);

		MkvTrack track;
		MkvTrack video;

		uint64_t timestampScale   = mkv::kTimestampScale;
		uint64_t clusterTimestamp = 0;

		MkvElement element;

		for (uint64_t pos = 0; pos < scanner.size() && readMkvElement(scanner, pos, element);)
		{
			if (mkv::TrackEntry == element.id
			||  mkv::Cluster    == element.id)
			{
				if (mkv::kTrackTypeVideo == track.type
				&&  mkv::kTrackTypeVideo != video.type)
				{
					video = track;
				}

				track = MkvTrack();
			}

			if (mkv::Cluster == element.id
			&&  (!video.isVp9 || video.encoded) )
			{
				return false;
			}

			switch (element.id)
			{
			case mkv::Segment:
			case mkv::Info:
			case mkv::Tracks:
			case mkv::TrackEntry:
			case mkv::Cluster:
			case mkv::BlockGroup:
				pos = element.data;
				continue;

			default:
				break;
			}

			if (element.unknownSize
			||  element.data > scanner.size()
			||  element.size > scanner.size() - element.data)
			{
				break;
			}

			switch (element.id)
			{
			case mkv::TimestampScale:   timestampScale   = bx::max<uint64_t>(readMkvUint(scanner, element), 1);                     break;
			case mkv::ClusterTimestamp: clusterTimestamp = bx::min<uint64_t>(readMkvUint(scanner, element), mkv::kMaxTimestamp); break;
			case mkv::TrackNumber:      track.number     = readMkvUint(scanner, element);                                           break;
			case mkv::TrackType:        track.type       = readMkvUint(scanner, element);                                           break;
			case mkv::CodecId:          track.isVp9      = isMkvVp9(scanner, element);                                              break;
			case mkv::ContentEncodings: track.encoded    = true;                                                                    break;
			case mkv::SimpleBlock:
			case mkv::Block:
				{
					uint32_t len;
					const uint8_t* data = scanner.window(element.data, mkv::kBlockHeaderMaxSize + kVp9PeekSize, len);

					uint32_t numberLength;
					uint64_t number;
					bool     unknown;

					if (NULL == data
					||  !readMkvVint(data, len, numberLength, number, unknown)
					||  number != video.number)
					{
						break;
					}

					const uint32_t headerSize = numberLength + 3;

					if (headerSize + kVp9PeekSize > len
					||  headerSize + kVp9PeekSize > element.size
					||  element.size > uint64_t(INT32_MAX) )
					{
						break;
					}

					if (0 != (data[headerSize - 1] & mkv::kBlockLacingMask) )
					{
						return false;
					}

					const int64_t timestamp = int64_t(clusterTimestamp) + int16_t(readBe<uint16_t>(data + numberLength) );
					const uint32_t size     = uint32_t(element.size) - headerSize;

					_video.frames.add(
						{
							.ptsUs      = uint64_t(bx::max<int64_t>(timestamp, 0) * timestampScale / 1000),
							.offset     = element.data + headerSize,
							.size       = size,
							.isKeyframe = vp9FrameIsKey(data + headerSize, kVp9PeekSize),
						});

					_video.totalBytes += size;
				}
				break;

			default:
				break;
			}

			pos = element.data + element.size;
		}

		if (_video.frames.isEmpty() )
		{
			return false;
		}

		const uint64_t startUs = _video.frames[0].ptsUs;

		for (uint32_t ii = 0; ii < uint32_t(_video.frames.getCount() ); ++ii)
		{
			_video.frames[ii].ptsUs -= bx::min(startUs, _video.frames[ii].ptsUs);
		}

		return takeFirstVp9KeyFrame(_video);
	}

	bool parseAvcC(Impl& _video, const uint8_t* _data, uint32_t _size, uint32_t& _lengthSize)
	{
		if (NULL == _data
		||  _size < kBoxHeaderSize + 7)
		{
			return false;
		}

		uint32_t pos = kBoxHeaderSize;
		++pos;

		const uint8_t profileIdc = _data[pos++];
		++pos;

		const uint8_t levelIdc = _data[pos++];
		_lengthSize            = uint32_t(_data[pos++] & 0x03) + 1;
		const uint32_t numSps  = uint32_t(_data[pos++] & 0x1f);

		_video.profile  = profileIdc;
		_video.level    = levelIdc;
		_video.chroma   = 0;
		_video.bitDepth = 8;

		H264Tables tables;
		int64_t    frameUs = 0;
		bx::ArrayT<uint8_t> rbsp;

		for (uint32_t ii = 0; ii < numSps; ++ii)
		{
			if (pos + 2 > _size)
			{
				return false;
			}

			const uint32_t nalLen = readBe<uint16_t>(_data + pos);
			pos += 2;

			if (pos + nalLen > _size)
			{
				return false;
			}

			appendNalAsAnnexB(_video.parameterSets, _data + pos, nalLen);
			stripEmulationPrevention(rbsp, _data + pos, nalLen);
			parseH264ParameterSet(tables, _video, frameUs, rbsp.getPtr(), rbsp.getCount() );

			pos += nalLen;
		}

		if (pos + 1 > _size)
		{
			return false;
		}

		const uint32_t numPps = _data[pos++];

		for (uint32_t ii = 0; ii < numPps; ++ii)
		{
			if (pos + 2 > _size)
			{
				return false;
			}

			const uint32_t nalLen = readBe<uint16_t>(_data + pos);
			pos += 2;

			if (pos + nalLen > _size)
			{
				return false;
			}

			appendNalAsAnnexB(_video.parameterSets, _data + pos, nalLen);
			pos += nalLen;
		}

		return true;
	}

	bool parseHvcC(Impl& _video, const uint8_t* _data, uint32_t _size, uint32_t& _lengthSize)
	{
		if (NULL == _data
		||  _size < kBoxHeaderSize + 23)
		{
			return false;
		}

		uint32_t pos = kBoxHeaderSize;
		++pos;

		const uint8_t profileIdc = _data[pos++] & 0x1f;
		pos += 10;

		const uint8_t levelIdc = _data[pos++];
		pos += 3;

		const uint8_t chromaFormat = _data[pos++] & 0x03;
		const uint8_t bitDepthLuma = uint8_t( (_data[pos++] & 0x07) + 8);
		pos += 3;

		_lengthSize = uint32_t(_data[pos++] & 0x03) + 1;

		if (pos + 1 > _size)
		{
			return false;
		}

		const uint32_t numArrays = _data[pos++];

		_video.profile  = profileIdc;
		_video.level    = levelIdc;
		_video.chroma   = chromaFromFormatIdc(chromaFormat);
		_video.bitDepth = bitDepthLuma;

		bx::ArrayT<uint8_t> vps;
		bx::ArrayT<uint8_t> sps;
		bx::ArrayT<uint8_t> pps;

		for (uint32_t aa = 0; aa < numArrays; ++aa)
		{
			if (pos + 3 > _size)
			{
				return false;
			}

			const uint8_t  nalUnitType = _data[pos++] & 0x3f;
			const uint32_t numNalus    = readBe<uint16_t>(_data + pos);
			pos += 2;

			bx::ArrayT<uint8_t>* dst = NULL;

			switch (nalUnitType)
			{
				case h265::NAL_UNIT_TYPE_VPS: dst = &vps; break;
				case h265::NAL_UNIT_TYPE_SPS: dst = &sps; break;
				case h265::NAL_UNIT_TYPE_PPS: dst = &pps; break;
				default:                             break;
			}

			for (uint32_t nn = 0; nn < numNalus; ++nn)
			{
				if (pos + 2 > _size)
				{
					return false;
				}

				const uint32_t nalLen = readBe<uint16_t>(_data + pos);
				pos += 2;

				if (pos + nalLen > _size)
				{
					return false;
				}

				if (NULL != dst)
				{
					appendNalAsAnnexB(*dst, _data + pos, nalLen);
				}

				pos += nalLen;
			}
		}

		_video.parameterSets.add(vps);
		_video.parameterSets.add(sps);
		_video.parameterSets.add(pps);

		return true;
	}

	bool parseAv1C(Impl& _video, const uint8_t* _data, uint32_t _size)
	{
		if (NULL == _data
		||  _size < kBoxHeaderSize + obu::kAv1CSize)
		{
			return false;
		}

		const uint8_t* av1c = _data + kBoxHeaderSize;

		const uint8_t highBitdepth = (av1c[2] >> 6) & 1;
		const uint8_t twelveBit    = (av1c[2] >> 5) & 1;
		const uint8_t subsamplingX = (av1c[2] >> 3) & 1;
		const uint8_t subsamplingY = (av1c[2] >> 2) & 1;

		_video.profile  = av1c[1] >> 5;
		_video.level    = av1c[1] & 0x1f;
		_video.bitDepth = twelveBit ? 12 : highBitdepth ? 10 : 8;
		_video.chroma   = subsamplingX && subsamplingY ? 0
			:             subsamplingX                 ? 2
			:                                            4
			;

		av1::SequenceHeader seq;
		takeAv1SequenceHeader(_video, seq, av1c + obu::kAv1CSize, _size - kBoxHeaderSize - obu::kAv1CSize);

		return true;
	}

	lsmash_codec_specific_t* getUnstructuredCodecSpecific(lsmash_summary_t* _sum, uint32_t _idx, lsmash_codec_specific_t*& _cs)
	{
		_cs = lsmash_get_codec_specific_data(_sum, _idx + 1);

		if (NULL == _cs)
		{
			return NULL;
		}

		return LSMASH_CODEC_SPECIFIC_FORMAT_UNSTRUCTURED == _cs->format
			? _cs
			: lsmash_convert_codec_specific_format(_cs, LSMASH_CODEC_SPECIFIC_FORMAT_UNSTRUCTURED)
			;
	}

	void parseMp4CodecSpecific(Impl& _video, lsmash_summary_t* _sum, uint32_t& _lengthSize)
	{
		for (uint32_t ii = 0; ; ++ii)
		{
			lsmash_codec_specific_t* cs;
			lsmash_codec_specific_t* raw = getUnstructuredCodecSpecific(_sum, ii, cs);

			if (NULL == cs)
			{
				break;
			}

			bool done = false;

			if (NULL != raw)
			{
				const uint8_t* data = raw->data.unstructured;
				const uint32_t size = raw->size;

				if (bgfx::VideoCodec::H264 == _video.codec
				&&  LSMASH_CODEC_SPECIFIC_DATA_TYPE_ISOM_VIDEO_H264 == cs->type)
				{
					done = parseAvcC(_video, data, size, _lengthSize);
				}
				else if (bgfx::VideoCodec::H265 == _video.codec
				     &&  LSMASH_CODEC_SPECIFIC_DATA_TYPE_ISOM_VIDEO_HEVC == cs->type)
				{
					done = parseHvcC(_video, data, size, _lengthSize);
				}
				else if (bgfx::VideoCodec::AV1 == _video.codec
				     &&  LSMASH_CODEC_SPECIFIC_DATA_TYPE_UNKNOWN == cs->type
				     &&  kBoxHeaderSize <= size
				     &&  isFourCC(data + 4, "av1C") )
				{
					done = parseAv1C(_video, data, size);
				}
			}

			if (raw != cs
			&&  NULL != raw)
			{
				lsmash_destroy_codec_specific_data(raw);
			}

			if (done)
			{
				break;
			}
		}
	}

	void takeInBandParameterSets(Impl& _video)
	{
		lsmash_sample_t* s = lsmash_get_sample_from_media_timeline(_video.root, _video.trackId, 1);

		if (NULL == s)
		{
			return;
		}

		if (bgfx::VideoCodec::AV1 == _video.codec)
		{
			av1::SequenceHeader seq;
			takeAv1SequenceHeader(_video, seq, s->data, s->length);
		}
		else if (bgfx::VideoCodec::VP9 == _video.codec)
		{
			takeVp9KeyFrame(_video, s->data, s->length);
		}
		else
		{
			const bool isHevc = bgfx::VideoCodec::H265 == _video.codec;
			H264Tables tables;
			int64_t    frameUs = 0;
			bx::ArrayT<uint8_t> rbsp;

			visitLengthPrefixedNals(s->data, s->length, _video.lengthSize, [&](const uint8_t* _nal, uint32_t _nalLen)
			{
				if (0 == _nalLen)
				{
					return;
				}

				bool keep;

				if (isHevc)
				{
					keep = kHevcNalHeaderSize <= _nalLen && hevcIsParameterSet(hevcNalType(_nal) );
				}
				else
				{
					const uint8_t type = _nal[0] & kH264NalUnitTypeMask;
					keep = h264::NAL_UNIT_TYPE_SPS == type || h264::NAL_UNIT_TYPE_PPS == type;

					if (keep)
					{
						stripEmulationPrevention(rbsp, _nal, _nalLen);
						parseH264ParameterSet(tables, _video, frameUs, rbsp.getPtr(), rbsp.getCount() );
					}
				}

				if (keep)
				{
					appendNalAsAnnexB(_video.parameterSets, _nal, _nalLen);
				}
			});
		}

		lsmash_delete_sample(s);
	}

	bool loadMp4(Impl& _video, const char* _path)
	{
		lsmash_root_t* root = lsmash_create_root();

		if (NULL == root)
		{
			return false;
		}

		lsmash_file_parameters_t fp = {};

		if (lsmash_open_file(_path, 1, &fp) < 0)
		{
			lsmash_destroy_root(root);
			return false;
		}

		_video.root     = root;
		_video.fp       = fp;
		_video.fpOpened = true;

		lsmash_file_t* fh = lsmash_set_file(root, &fp);

		if (NULL == fh
		||  lsmash_read_file(fh, &fp) < 0)
		{
			return false;
		}

		lsmash_movie_parameters_t mp;
		lsmash_initialize_movie_parameters(&mp);

		if (lsmash_get_movie_parameters(root, &mp) < 0)
		{
			return false;
		}

		uint32_t trackId = 0;
		lsmash_media_parameters_t md;
		lsmash_initialize_media_parameters(&md);

		for (uint32_t ii = 0; ii < mp.number_of_tracks; ++ii)
		{
			const uint32_t tid = lsmash_get_track_ID(root, ii + 1);

			if (0 == tid)
			{
				continue;
			}

			lsmash_initialize_media_parameters(&md);

			if (lsmash_get_media_parameters(root, tid, &md) < 0)
			{
				continue;
			}

			if (md.handler_type == ISOM_MEDIA_HANDLER_TYPE_VIDEO_TRACK)
			{
				trackId = tid;
				break;
			}
		}

		if (0 == trackId)
		{
			return false;
		}

		lsmash_summary_t* sum = lsmash_get_summary(root, trackId, 1);

		if (NULL == sum)
		{
			return false;
		}

		if (lsmash_check_codec_type_identical(sum->sample_type, ISOM_CODEC_TYPE_AVC1_VIDEO)
		||  lsmash_check_codec_type_identical(sum->sample_type, ISOM_CODEC_TYPE_AVC2_VIDEO)
		||  lsmash_check_codec_type_identical(sum->sample_type, ISOM_CODEC_TYPE_AVC3_VIDEO)
		||  lsmash_check_codec_type_identical(sum->sample_type, ISOM_CODEC_TYPE_AVC4_VIDEO) )
		{
			_video.codec = bgfx::VideoCodec::H264;
		}
		else if (lsmash_check_codec_type_identical(sum->sample_type, ISOM_CODEC_TYPE_HVC1_VIDEO)
		     ||  lsmash_check_codec_type_identical(sum->sample_type, ISOM_CODEC_TYPE_HEV1_VIDEO) )
		{
			_video.codec = bgfx::VideoCodec::H265;
		}
		else if (LSMASH_4CC('a', 'v', '0', '1') == sum->sample_type.fourcc)
		{
			_video.codec = bgfx::VideoCodec::AV1;
		}
		else if (LSMASH_4CC('v', 'p', '0', '9') == sum->sample_type.fourcc)
		{
			_video.codec = bgfx::VideoCodec::VP9;
		}
		else
		{
			lsmash_cleanup_summary(sum);
			return false;
		}

		const lsmash_video_summary_t* vsum = (const lsmash_video_summary_t*)sum;
		_video.width  = uint16_t(vsum->width);
		_video.height = uint16_t(vsum->height);

		uint32_t lengthSize = 4;
		parseMp4CodecSpecific(_video, sum, lengthSize);
		lsmash_cleanup_summary(sum);

		_video.trackId    = trackId;
		_video.lengthSize = lengthSize;

		if (lsmash_construct_timeline(root, trackId) < 0)
		{
			return false;
		}

		if (_video.parameterSets.isEmpty() )
		{
			takeInBandParameterSets(_video);
		}

		const uint32_t timescale  = bx::max<uint32_t>(md.timescale, 1);
		const uint32_t numSamples = lsmash_get_sample_count_in_media_timeline(root, trackId);

		_video.frames.setCapacity(numSamples);

		for (uint32_t ii = 0; ii < numSamples; ++ii)
		{
			lsmash_sample_t s = {};

			if (0 != lsmash_get_sample_info_from_media_timeline(root, trackId, ii + 1, &s) )
			{
				break;
			}

			_video.frames.add(
				{
					.ptsUs      = s.cts * 1000000ull / timescale,
					.offset     = 0,
					.size       = s.length,
					.isKeyframe = 0 != (s.prop.ra_flags & ISOM_SAMPLE_RANDOM_ACCESS_FLAG_SYNC),
				});

			_video.totalBytes += s.length;
		}

		return !_video.frames.isEmpty()
			&& !_video.parameterSets.isEmpty()
			;
	}

	bool loadVideoFile(Impl& _video, const char* _path)
	{
		const bx::FilePath filePath(_path);
		Probe probe;

		if (!probeFile(filePath, probe) )
		{
			return false;
		}

		_video.container = probe.container;
		_video.codec     = probe.codec;

		if (Impl::Mp4 == probe.container)
		{
			return loadMp4(_video, _path);
		}

		bx::Error err;

		if (!bx::open(&_video.reader, filePath, &err) )
		{
			return false;
		}

		_video.readerOpened = true;
		_video.fileSize     = uint64_t(bx::seek(&_video.reader, 0, bx::Whence::End) );
		bx::seek(&_video.reader, 0, bx::Whence::Begin);

		switch (probe.container)
		{
		case Impl::AnnexB: return indexAnnexB(_video);
		case Impl::Obu:    return indexObu(_video);
		case Impl::Ivf:    return indexIvf(_video);
		case Impl::Mkv:    return indexMkv(_video);
		default:           break;
		}

		return false;
	}

} // namespace

VideoPlayer::VideoPlayer()
	: m_impl(NULL)
	, m_isOpen(false)
	, m_hasError(false)
	, m_paused(false)
	, m_pendingSet(false)
	, m_width(0)
	, m_height(0)
	, m_durationUs(0)
	, m_playbackTimeUs(0)
	, m_lastTickHpc(0)
	, m_nextAuToSubmit(0)
	, m_lastSetIdr(0)
	, m_playbackRate(1.0f)
	, m_aMarkerUs(-1)
	, m_bMarkerUs(-1)
	, m_videoTexture(BGFX_INVALID_HANDLE)
	, m_format(bgfx::TextureFormat::Count)
{
}

VideoPlayer::~VideoPlayer()
{
	close();
}

bool VideoPlayer::isVideoFile(const bx::FilePath& _filePath)
{
	Probe probe;
	return probeFile(_filePath, probe);
}

bool VideoPlayer::open(const char* _filePath)
{
	close();

	m_impl = BX_NEW(entry::getAllocator(), Impl);

	if (NULL == m_impl)
	{
		m_hasError = true;
		return false;
	}

	if (!loadVideoFile(*m_impl, _filePath) )
	{
		bx::deleteObject(entry::getAllocator(), m_impl);
		m_impl = NULL;
		m_hasError = true;

		return false;
	}

	m_width  = m_impl->width;
	m_height = m_impl->height;

	const bgfx::Caps* caps = bgfx::getCaps();

	m_format = 0 != (caps->formats[bgfx::TextureFormat::RGBA8] & BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST)
		? bgfx::TextureFormat::RGBA8
		: bgfx::TextureFormat::BGRA8
		;

	const bool codecAvailable  = 0 != (caps->supported & BGFX_CAPS_VIDEO_DECODE);
	const bool targetSupported = 0 != (caps->formats[m_format] & BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST);
	const bool codecValid = bgfx::isVideoCodecValid(
		  m_impl->codec
		, m_impl->chroma
		, m_impl->bitDepth
		, m_impl->width
		, m_impl->height
		, m_impl->maxDpbSlots
		, m_impl->maxActiveReferences
		);

	if (!codecAvailable
	||  !targetSupported
	||  !codecValid)
	{
		bx::deleteObject(entry::getAllocator(), m_impl);
		m_impl = NULL;
		m_hasError = true;
		return false;
	}

	const uint32_t psSize    = m_impl->parameterSets.getCount();
	const uint32_t totalSize = uint32_t(sizeof(bgfx::VideoDecoderInit) ) + psSize;

	const uint64_t durationUs    = bx::max<uint64_t>(m_impl->frames[m_impl->frames.getCount()-1].ptsUs, 1);
	const uint64_t bytesPerSec   = m_impl->totalBytes * 1000000ull / durationUs;
	const uint32_t cachedAuBytes = uint32_t(bx::clamp<uint64_t>(bytesPerSec * kCacheWindowUs / 1000000ull, kMinCachedAuBytes, UINT32_MAX) );

	const bgfx::Memory* mem = bgfx::alloc(totalSize);

	bgfx::VideoDecoderInit* decInit = (bgfx::VideoDecoderInit*)mem->data;
	*decInit =
	{
		.magic             = BX_MAKEFOURCC('V', 'D', 'I', 0x0),
		.codec             = m_impl->codec,
		.parameterSets     = mem->data + sizeof(bgfx::VideoDecoderInit),
		.parameterSetsSize = psSize,
		.cachedAuBytes     = cachedAuBytes,
		.flags             = 0,
	};

	bx::memCopy(
		  mem->data + sizeof(bgfx::VideoDecoderInit)
		, m_impl->parameterSets.getPtr()
		, psSize
		);

	m_videoTexture = bgfx::createTexture2D(
		  m_width
		, m_height
		, false
		, 1
		, m_format
		, BGFX_SAMPLER_U_CLAMP
		| BGFX_SAMPLER_V_CLAMP
		, mem
		);

	if (!bgfx::isValid(m_videoTexture) )
	{
		bx::deleteObject(entry::getAllocator(), m_impl);
		m_impl     = NULL;
		m_hasError = true;

		return false;
	}

	m_durationUs     = m_impl->frames[m_impl->frames.getCount()-1].ptsUs;
	m_playbackTimeUs = 0;
	m_lastTickHpc    = bx::getHPCounter();
	m_nextAuToSubmit = 0;
	m_lastSetIdr     = 0;
	m_playbackRate   = 1.0f;
	m_paused         = false;
	m_pendingSet     = false;
	m_aMarkerUs      = -1;
	m_bMarkerUs      = -1;
	m_isOpen         = true;
	m_hasError       = false;

	submitAccessUnitsUpTo(kLookaheadUs);

	return true;
}

void VideoPlayer::close()
{
	if (bgfx::isValid(m_videoTexture) )
	{
		bgfx::destroy(m_videoTexture);
		m_videoTexture = BGFX_INVALID_HANDLE;
	}

	if (NULL != m_impl)
	{
		bx::deleteObject(entry::getAllocator(), m_impl);
		m_impl = NULL;
	}

	m_isOpen         = false;
	m_hasError       = false;
	m_paused         = false;
	m_pendingSet     = false;
	m_width          = 0;
	m_height         = 0;
	m_durationUs     = 0;
	m_playbackTimeUs = 0;
	m_nextAuToSubmit = 0;
	m_lastSetIdr     = 0;
	m_playbackRate   = 1.0f;
	m_aMarkerUs      = -1;
	m_bMarkerUs      = -1;
}

bgfx::VideoCodec::Enum VideoPlayer::codec() const
{
	return NULL != m_impl ? m_impl->codec : bgfx::VideoCodec::Count;
}

uint32_t VideoPlayer::findIdrAtOrBefore(uint64_t _ptsUs) const
{
	if (NULL == m_impl
	||  m_impl->frames.isEmpty() )
	{
		return 0;
	}

	uint32_t lastIdr = 0;

	for (uint32_t ii = 0, num = m_impl->frames.getCount(); ii < num; ++ii)
	{
		if (m_impl->frames[ii].ptsUs > _ptsUs)
		{
			break;
		}

		if (m_impl->frames[ii].isKeyframe)
		{
			lastIdr = ii;
		}
	}

	return lastIdr;
}

uint32_t VideoPlayer::findIdrAtOrAfter(uint64_t _ptsUs) const
{
	if (NULL == m_impl
	||  m_impl->frames.isEmpty() )
	{
		return 0;
	}

	const uint32_t numFrames = m_impl->frames.getCount();

	for (uint32_t ii = 0; ii < numFrames; ++ii)
	{
		if (m_impl->frames[ii].ptsUs >= _ptsUs
		&&  m_impl->frames[ii].isKeyframe)
		{
			return ii;
		}
	}

	return numFrames;
}

bool VideoPlayer::isPicturePassed(int64_t _ptsUs) const
{
	for (uint32_t ii = m_lastSetIdr; ii < m_nextAuToSubmit; ++ii)
	{
		const Impl::Frame& frame = m_impl->frames[ii];
		const int64_t pts = int64_t(frame.ptsUs);

		if (pts >  _ptsUs
		&&  pts <= int64_t(m_playbackTimeUs) )
		{
			return true;
		}
	}

	return false;
}

void VideoPlayer::submitDecodeFrame(uint32_t _index, bool _setPosition)
{
	const Impl::Frame& f = m_impl->frames[_index];

	bx::ArrayT<uint8_t>& scratch = m_impl->scratch;
	scratch.clear();

	if (Impl::Mp4 == m_impl->container)
	{
		lsmash_sample_t* s = lsmash_get_sample_from_media_timeline(
			  m_impl->root
			, m_impl->trackId
			, _index + 1
			);

		if (NULL == s)
		{
			return;
		}

		if (bgfx::VideoCodec::AV1 == m_impl->codec
		||  bgfx::VideoCodec::VP9 == m_impl->codec)
		{
			scratch.add(bx::ArrayViewT<uint8_t>(s->data, s->data + s->length) );
		}
		else
		{
			avccToAnnexB(scratch, s->data, s->length, m_impl->lengthSize);
		}

		lsmash_delete_sample(s);
	}
	else
	{
		scratch.setCount(f.size);

		bx::Error err;
		bx::seek(&m_impl->reader, int64_t(f.offset), bx::Whence::Begin);
		const int32_t read = bx::read(&m_impl->reader, scratch.getPtr(), int32_t(f.size), &err);

		if (!err.isOk()
		||  uint32_t(read) != f.size)
		{
			return;
		}
	}

	struct Payload
	{
		bgfx::VideoDecoderFrame frame;
		bgfx::VideoDecoderAu    au;
	};

	const uint32_t bitstreamSize = scratch.getCount();
	const uint32_t totalSize     = uint32_t(sizeof(Payload) ) + bitstreamSize;

	const bgfx::Memory* mem = bgfx::alloc(totalSize);
	Payload* dstPayload     = (Payload*)mem->data;
	uint8_t* dstBitstream   = (uint8_t*)(dstPayload + 1);

	bx::memCopy(dstBitstream, scratch.getPtr(), bitstreamSize);

	dstPayload->au =
	{
		.size  = bitstreamSize,
		.ptsUs = int64_t(f.ptsUs),
	};

	dstPayload->frame =
	{
		.magic              = BX_MAKEFOURCC('V', 'D', 'F', 0x0),
		.bitstream          = dstBitstream,
		.aus                = &dstPayload->au,
		.numAus             = 1,
		.presentationTimeUs = 0,
		.flags              = uint8_t(_setPosition
			? BGFX_VIDEO_DECODE_FRAME_SET
			: BGFX_VIDEO_DECODE_FRAME_NONE
			),
	};

	bgfx::updateTexture2D(
		  m_videoTexture
		, 0
		, 0
		, 0, 0
		, m_width
		, m_height
		, mem
		);
}

void VideoPlayer::submitAccessUnitsUpTo(int64_t _untilPtsUs)
{
	if (NULL == m_impl)
	{
		return;
	}

	uint32_t submitted = 0;

	while (m_nextAuToSubmit < m_impl->frames.getCount()
		&& int64_t(m_impl->frames[m_nextAuToSubmit].ptsUs) <= _untilPtsUs
		&& submitted < kMaxSubmitPerCall)
	{
		submitDecodeFrame(m_nextAuToSubmit, m_pendingSet);
		m_pendingSet = false;
		++m_nextAuToSubmit;
		++submitted;
	}
}

void VideoPlayer::submitPresentationTick(int64_t _presentationTimeUs)
{
	const bgfx::VideoDecoderFrame desc =
	{
		.magic              = BX_MAKEFOURCC('V', 'D', 'F', 0x0),
		.bitstream          = NULL,
		.aus                = NULL,
		.numAus             = 0,
		.presentationTimeUs = _presentationTimeUs,
		.flags              = BGFX_VIDEO_DECODE_FRAME_NONE,
	};

	bgfx::updateTexture2D(
		  m_videoTexture
		, 0
		, 0
		, 0, 0
		, m_width
		, m_height
		, bgfx::copy(&desc, sizeof(desc) )
		);
}

void VideoPlayer::tick()
{
	if (!m_isOpen)
	{
		return;
	}

	const int64_t nowHpc   = bx::getHPCounter();
	const int64_t deltaHpc = nowHpc - m_lastTickHpc;
	m_lastTickHpc = nowHpc;

	if (!m_paused)
	{
		const uint64_t deltaUs = uint64_t(double(deltaHpc) * 1000000.0 * double(m_playbackRate) / double(bx::getHPFrequency() ) );
		m_playbackTimeUs += deltaUs;

		if (m_aMarkerUs >= 0
		&&  m_bMarkerUs >  m_aMarkerUs
		&&  int64_t(m_playbackTimeUs) >= m_bMarkerUs)
		{
			seekTo(uint64_t(m_aMarkerUs) );
		}
		else if (m_playbackTimeUs > m_durationUs)
		{
			seekTo(m_aMarkerUs >= 0 ? uint64_t(m_aMarkerUs) : 0);
		}
	}

	submitPresentationTick(int64_t(m_playbackTimeUs) );
	submitAccessUnitsUpTo(int64_t(m_playbackTimeUs) + kLookaheadUs);
}

void VideoPlayer::seekTo(uint64_t _targetUs)
{
	if (!m_isOpen
	||  NULL == m_impl)
	{
		return;
	}

	const uint64_t target = bx::min(_targetUs, m_durationUs);

	const uint32_t idr   = findIdrAtOrBefore(target);
	const uint64_t clock = m_paused
		? target
		: m_impl->frames[idr].ptsUs
		;

	if (idr < m_lastSetIdr
	||  idr > m_nextAuToSubmit
	||  isPicturePassed(int64_t(clock) ) )
	{
		m_nextAuToSubmit = idr;
		m_pendingSet     = true;
		m_lastSetIdr     = idr;
	}

	m_playbackTimeUs = clock;
	m_lastTickHpc    = bx::getHPCounter();
}

void VideoPlayer::seekRelative(int64_t _deltaUs)
{
	if (!m_isOpen
	||  NULL == m_impl)
	{
		return;
	}

	int64_t target = int64_t(m_playbackTimeUs) + _deltaUs;

	int64_t lo = 0;
	int64_t hi = int64_t(m_durationUs);

	if (m_aMarkerUs >= 0
	&&  m_bMarkerUs > m_aMarkerUs)
	{
		lo = m_aMarkerUs;
		hi = m_bMarkerUs;
	}

	if (_deltaUs > 0
	&&  target > hi)
	{
		seekTo(uint64_t(lo) );
		return;
	}

	target = bx::clamp(target, lo, hi);

	if (_deltaUs > 0)
	{
		const uint32_t idrBefore    = findIdrAtOrBefore(uint64_t(target) );
		const uint64_t idrBeforePts = m_impl->frames[idrBefore].ptsUs;

		if (idrBeforePts <= m_playbackTimeUs)
		{
			const uint32_t numFrames = m_impl->frames.getCount();
			const uint32_t idrAfter  = findIdrAtOrAfter(m_playbackTimeUs + 1);

			if (idrAfter < numFrames)
			{
				m_nextAuToSubmit = idrAfter;
				m_pendingSet     = true;
				m_lastSetIdr     = idrAfter;
				m_playbackTimeUs = m_impl->frames[idrAfter].ptsUs;
				m_lastTickHpc    = bx::getHPCounter();
				return;
			}

			return;
		}
	}

	seekTo(uint64_t(target) );
}

void VideoPlayer::restart()
{
	if (!m_isOpen)
	{
		return;
	}

	seekTo(m_aMarkerUs >= 0 ? uint64_t(m_aMarkerUs) : 0);
}

void VideoPlayer::togglePause()
{
	if (!m_isOpen)
	{
		return;
	}

	m_paused = !m_paused;

	m_lastTickHpc = bx::getHPCounter();
}

void VideoPlayer::rateUp()
{
	if (!m_isOpen)
	{
		return;
	}

	m_playbackRate = bx::min(m_playbackRate * kRateStepFactor, kRateMax);
}

void VideoPlayer::rateDown()
{
	if (!m_isOpen)
	{
		return;
	}

	m_playbackRate = bx::max(m_playbackRate / kRateStepFactor, kRateMin);
}

void VideoPlayer::cycleAbMarker()
{
	if (!m_isOpen)
	{
		return;
	}

	if (m_aMarkerUs < 0)
	{
		m_aMarkerUs = int64_t(m_playbackTimeUs);
		m_bMarkerUs = -1;
	}
	else if (m_bMarkerUs < 0)
	{
		int64_t b = int64_t(m_playbackTimeUs);

		if (b < m_aMarkerUs)
		{
			m_bMarkerUs = m_aMarkerUs;
			m_aMarkerUs = b;
		}
		else
		{
			m_bMarkerUs = b;
		}
	}
	else
	{
		m_aMarkerUs = -1;
		m_bMarkerUs = -1;
	}
}
