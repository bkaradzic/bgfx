/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_VIDEO_H_HEADER_GUARD
#define BGFX_VIDEO_H_HEADER_GUARD

#include <mini_video/av1.h>
#include <mini_video/h264.h>
#include <mini_video/h265.h>
#include <mini_video/vp9.h>

namespace bgfx
{
	inline uint32_t getDecodableCodecCaps(VideoCodec::Enum _codec)
	{
		switch (_codec)
		{
		case VideoCodec::H264: return BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420;
		case VideoCodec::H265:
		case VideoCodec::AV1:
		case VideoCodec::VP9:  return BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420;
		default:               break;
		}

		return 0;
	}

	inline const char* getVideoCodecName(VideoCodec::Enum _codec)
	{
		switch (_codec)
		{
		case VideoCodec::H264: return "H.264";
		case VideoCodec::H265: return "H.265";
		case VideoCodec::AV1:  return "AV1";
		case VideoCodec::VP9:  return "VP9";
		default:               break;
		}

		return "Unknown";
	}

	struct VideoPictureRect
	{
		uint32_t x;
		uint32_t y;
		uint32_t width;
		uint32_t height;
	};

	inline VideoPictureRect getPictureRect(const h264::SPS& _sps)
	{
		const uint32_t frameMbsOnly = 0 != _sps.frame_mbs_only_flag ? 1 : 0;
		const uint32_t codedWidth   = uint32_t(_sps.pic_width_in_mbs_minus1 + 1) * 16;
		const uint32_t codedHeight  = uint32_t(_sps.pic_height_in_map_units_minus1 + 1) * 16 * (2 - frameMbsOnly);

		if (0 == _sps.frame_cropping_flag)
		{
			return { .x = 0, .y = 0, .width = codedWidth, .height = codedHeight };
		}

		const uint32_t cropUnitX = 2;
		const uint32_t cropUnitY = 2 * (2 - frameMbsOnly);
		const uint32_t left      = uint32_t(_sps.frame_crop_left_offset)   * cropUnitX;
		const uint32_t right     = uint32_t(_sps.frame_crop_right_offset)  * cropUnitX;
		const uint32_t top       = uint32_t(_sps.frame_crop_top_offset)    * cropUnitY;
		const uint32_t bottom    = uint32_t(_sps.frame_crop_bottom_offset) * cropUnitY;

		if (left + right  >= codedWidth
		||  top  + bottom >= codedHeight)
		{
			return { .x = 0, .y = 0, .width = codedWidth, .height = codedHeight };
		}

		return
		{
			.x      = left,
			.y      = top,
			.width  = codedWidth  - left - right,
			.height = codedHeight - top  - bottom,
		};
	}

	namespace h273
	{
		enum MatrixCoefficients : uint8_t
		{
			MC_BT709       = 1,
			MC_UNSPECIFIED = 2,
			MC_FCC         = 4,
			MC_BT470BG     = 5,
			MC_BT601       = 6,
			MC_SMPTE240M   = 7,
			MC_BT2020_NCL  = 9,
			MC_BT2020_CL   = 10,
		};
	}

	inline void getYuvToRgb(float _result[12], uint8_t _matrixCoefficients, bool _fullRange, uint8_t _bitDepth)
	{
		const uint32_t storageBits = 8 < _bitDepth ? 16 : 8;

		float kr = 0.2126f;
		float kb = 0.0722f;

		switch (_matrixCoefficients)
		{
		case h273::MC_FCC:         kr = 0.30f;   kb = 0.11f;   break;
		case h273::MC_BT470BG:
		case h273::MC_BT601:       kr = 0.299f;  kb = 0.114f;  break;
		case h273::MC_SMPTE240M:   kr = 0.212f;  kb = 0.087f;  break;
		case h273::MC_BT2020_NCL:
		case h273::MC_BT2020_CL:   kr = 0.2627f; kb = 0.0593f; break;
		default:                   break;
		}

		const float kg  = 1.0f - kr - kb;
		const float crR =  2.0f * (1.0f - kr);
		const float cbG = -2.0f * kb * (1.0f - kb) / kg;
		const float crG = -2.0f * kr * (1.0f - kr) / kg;
		const float cbB =  2.0f * (1.0f - kb);

		const float maxValue  = float( (1u<<storageBits) - 1);
		const float maxSample = float( ( (1u<<_bitDepth) - 1) << (storageBits - _bitDepth) );
		const float levels    = float(1u<<(storageBits - 8) );

		const float yScale  = _fullRange ? maxValue/maxSample : maxValue/(219.0f*levels);
		const float yOffset = _fullRange ? 0.0f               :  16.0f*levels/maxValue;
		const float cScale  = _fullRange ? maxValue/maxSample : maxValue/(224.0f*levels);
		const float cOffset = 128.0f*levels/maxValue;

		const float tmp0 = -yScale * yOffset;
		const float tmp1 =  cScale * cOffset;

		_result[ 0] = yScale;
		_result[ 1] = 0.0f;
		_result[ 2] = crR * cScale;
		_result[ 3] = tmp0 - crR * tmp1;

		_result[ 4] = yScale;
		_result[ 5] = cbG * cScale;
		_result[ 6] = crG * cScale;
		_result[ 7] = tmp0 - (cbG + crG) * tmp1;

		_result[ 8] = yScale;
		_result[ 9] = cbB * cScale;
		_result[10] = 0.0f;
		_result[11] = tmp0 - cbB * tmp1;
	}

	inline void getYuvToRgb(float _result[12], const h264::SPS& _sps)
	{
		const bool signalType = true
			&& 0 != _sps.vui_parameters_present_flag
			&& 0 != _sps.vui.video_signal_type_present_flag
			;

		const bool colourDescription = true
			&& signalType
			&& 0 != _sps.vui.colour_description_present_flag
			;

		getYuvToRgb(
			  _result
			, colourDescription ? uint8_t(_sps.vui.matrix_coefficients) : uint8_t(h273::MC_UNSPECIFIED)
			, signalType && 0 != _sps.vui.video_full_range_flag
			, 8
			);
	}

	inline uint32_t stripEmulationPrevention(uint8_t* _dst, const uint8_t* _src, uint32_t _size)
	{
		uint32_t dstIdx = 0;
		uint32_t zeros  = 0;

		for (uint32_t ii = 0; ii < _size; ++ii)
		{
			const uint8_t b = _src[ii];

			if (zeros >= 2 && 0x03 == b)
			{
				zeros = 0;
				continue;
			}

			_dst[dstIdx++] = b;
			zeros = (0 == b) ? zeros + 1 : 0;
		}

		return dstIdx;
	}

	inline uint32_t nalUnitSize(const uint8_t* _data, uint32_t _size)
	{
		if (_size < 3)
		{
			return _size;
		}

		for (uint32_t ii = 0, end = _size - 2; ii < end; ++ii)
		{
			if (0 == _data[ii] && 0 == _data[ii+1] && 1 == _data[ii+2])
			{
				uint32_t startSize = ii;

				if (startSize > 0 && 0 == _data[startSize-1])
				{
					--startSize;
				}

				return startSize;
			}
		}

		return _size;
	}

	static constexpr int32_t kVideoMaxH264SizeInMbsMinus1 = 1023;

	inline bool isDecodableProfile(int32_t _profileIdc)
	{
		return false
			|| h264::PROFILE_IDC_BASELINE == _profileIdc
			|| h264::PROFILE_IDC_MAIN     == _profileIdc
			|| h264::PROFILE_IDC_HIGH     == _profileIdc
			;
	}

	inline bool isH264SpsDecodable(const h264::SPS& _sps)
	{
		return true
			&& 0 == _sps.bit_depth_luma_minus8
			&& 0 == _sps.bit_depth_chroma_minus8
			&& h264::CHROMA_FORMAT_IDC_420 == _sps.chroma_format_idc
			;
	}

	inline bool isSpsInRange(const h264::SPS& _sps)
	{
		return true
			&& isDecodableProfile(_sps.profile_idc)
			&& bx::isInRange(_sps.seq_parameter_set_id,                  0, h264::MAX_SPS_ID)
			&& bx::isInRange(_sps.chroma_format_idc,                     0, h264::MAX_CHROMA_FORMAT_IDC)
			&& bx::isInRange(_sps.bit_depth_luma_minus8,                 0, h264::MAX_BIT_DEPTH_MINUS8)
			&& bx::isInRange(_sps.bit_depth_chroma_minus8,               0, h264::MAX_BIT_DEPTH_MINUS8)
			&& bx::isInRange(_sps.log2_max_frame_num_minus4,             0, h264::MAX_LOG2_MINUS4)
			&& bx::isInRange(_sps.pic_order_cnt_type,                    0, h264::MAX_PIC_ORDER_CNT_TYPE)
			&& bx::isInRange(_sps.log2_max_pic_order_cnt_lsb_minus4,     0, h264::MAX_LOG2_MINUS4)
			&& bx::isInRange(_sps.num_ref_frames_in_pic_order_cnt_cycle, 0, h264::MAX_NUM_REF_FRAMES_IN_PIC_ORDER_CNT_CYCLE)
			&& bx::isInRange(_sps.num_ref_frames,                        0, h264::MAX_NUM_REF_FRAMES)
			&& bx::isInRange(_sps.pic_width_in_mbs_minus1,               0, kVideoMaxH264SizeInMbsMinus1)
			&& bx::isInRange(_sps.pic_height_in_map_units_minus1,        0, kVideoMaxH264SizeInMbsMinus1)
			;
	}

	inline bool isPpsInRange(const h264::PPS& _pps, const h264::SPS& _sps)
	{
		const int32_t qpBdOffset = h264::QP_BD_OFFSET_PER_BIT*_sps.bit_depth_luma_minus8;
		const int32_t maxQpInit  = h264::MAX_QP - h264::PIC_INIT_QP;

		return true
			&& bx::isInRange(_pps.pic_parameter_set_id,          0, h264::MAX_PPS_ID)
			&& bx::isInRange(_pps.seq_parameter_set_id,          0, h264::MAX_SPS_ID)
			&& 0 == _pps.num_slice_groups_minus1
			&& bx::isInRange(_pps.num_ref_idx_l0_active_minus1,  0, h264::MAX_NUM_REF_IDX_ACTIVE_MINUS1)
			&& bx::isInRange(_pps.num_ref_idx_l1_active_minus1,  0, h264::MAX_NUM_REF_IDX_ACTIVE_MINUS1)
			&& bx::isInRange(_pps.weighted_bipred_idc,           0, h264::MAX_WEIGHTED_BIPRED_IDC)
			&& bx::isInRange(_pps.pic_init_qp_minus26,           -h264::PIC_INIT_QP - qpBdOffset,    maxQpInit)
			&& bx::isInRange(_pps.pic_init_qs_minus26,           -h264::PIC_INIT_QP,                 maxQpInit)
			&& bx::isInRange(_pps.chroma_qp_index_offset,        -h264::MAX_CHROMA_QP_INDEX_OFFSET, h264::MAX_CHROMA_QP_INDEX_OFFSET)
			&& bx::isInRange(_pps.second_chroma_qp_index_offset, -h264::MAX_CHROMA_QP_INDEX_OFFSET, h264::MAX_CHROMA_QP_INDEX_OFFSET)
			;
	}

	inline bool isSliceHeaderInRange(const h264::SliceHeader& _sh, const h264::PPS& _pps, const h264::SPS& _sps)
	{
		const int32_t qpBdOffset   = h264::QP_BD_OFFSET_PER_BIT*_sps.bit_depth_luma_minus8;
		const int32_t sliceQp      = h264::PIC_INIT_QP + _pps.pic_init_qp_minus26 + _sh.slice_qp_delta;
		const int32_t frameHeight  = (_sps.pic_height_in_map_units_minus1 + 1) * (0 != _sps.frame_mbs_only_flag ? 1 : 2);
		const int32_t picSizeInMbs = (_sps.pic_width_in_mbs_minus1 + 1) * frameHeight;
		const int32_t mbaff        = 0 != _sps.mb_adaptive_frame_field_flag && 0 == _sh.field_pic_flag ? 1 : 0;

		return true
			&& bx::isInRange(_sh.first_mb_in_slice * (1 + mbaff), 0,           picSizeInMbs - 1)
			&& bx::isInRange(_sh.slice_type,                      0,           h264::MAX_SLICE_TYPE)
			&& bx::isInRange(sliceQp,                             -qpBdOffset, h264::MAX_QP)
			&& bx::isInRange(_sh.num_ref_idx_l0_active_minus1,    0,           h264::MAX_NUM_REF_IDX_ACTIVE_MINUS1)
			&& bx::isInRange(_sh.num_ref_idx_l1_active_minus1,    0,           h264::MAX_NUM_REF_IDX_ACTIVE_MINUS1)
			&& bx::isInRange(_sh.cabac_init_idc,                  0,           h264::MAX_CABAC_INIT_IDC)
			&& bx::isInRange(_sh.disable_deblocking_filter_idc,   0,           h264::MAX_DISABLE_DEBLOCKING_FILTER_IDC)
			&& bx::isInRange(_sh.slice_alpha_c0_offset_div2,      -h264::MAX_DEBLOCKING_OFFSET_DIV2, h264::MAX_DEBLOCKING_OFFSET_DIV2)
			&& bx::isInRange(_sh.slice_beta_offset_div2,          -h264::MAX_DEBLOCKING_OFFSET_DIV2, h264::MAX_DEBLOCKING_OFFSET_DIV2)
			&& bx::isInRange(_sh.idr_pic_id,                      0,           h264::MAX_IDR_PIC_ID)
			&& bx::isInRange(_sh.redundant_pic_cnt,               0,           h264::MAX_REDUNDANT_PIC_CNT)
			;
	}

	inline bool peekH264Sps(const uint8_t* _data, uint32_t _size, h264::SPS& _outSps)
	{
		h264::Bitstream bs;
		bs.init(_data, _size);

		while (h264::find_next_nal(&bs) )
		{
			const uint8_t* nalStart = bs.p;
			const uint32_t nalSize  = nalUnitSize(nalStart, uint32_t(bs.end - bs.p) );

			uint8_t rbsp[1024];
			const uint32_t rbspSize = stripEmulationPrevention(rbsp, nalStart, bx::min<uint32_t>(nalSize, sizeof(rbsp) ) );

			h264::Bitstream nalBs;
			nalBs.init(rbsp, rbspSize);

			h264::NALHeader nal = {};

			if (h264::read_nal_header(&nal, &nalBs)
			&&  h264::NAL_UNIT_TYPE_SPS == nal.type)
			{
				_outSps = {};
				h264::read_sps(&_outSps, &nalBs);

				return true;
			}

			bs.p         = nalStart + nalSize;
			bs.bits_left = 8;
		}

		return false;
	}

	inline bool parseParameterSets(
		  h264::SPS* _spsArray
		, uint32_t _spsArrayLen
		, h264::PPS* _ppsArray
		, uint32_t _ppsArrayLen
		, h264::SPS& _spsActive
		, h264::PPS& _ppsActive
		, const uint8_t* _data
		, uint32_t _size
		, bool* _spsValid = NULL
		, bool* _ppsValid = NULL
		, bool* _outChanged = NULL
		)
	{
		h264::Bitstream bs;
		bs.init(_data, _size);

		bool sawSps = false;
		bool sawPps = false;

		while (h264::find_next_nal(&bs) )
		{
			const uint8_t* nalStart = bs.p;
			const uint32_t nalRemaining = uint32_t(bs.end - bs.p);
			const uint32_t nalSize = nalUnitSize(nalStart, nalRemaining);

			uint8_t rbsp[4096];
			const uint32_t rbspSize = nalSize < sizeof(rbsp)
				? stripEmulationPrevention(rbsp, nalStart, nalSize)
				: nalSize
				;
			const uint8_t* parseData = nalSize < sizeof(rbsp) ? rbsp : nalStart;
			const uint32_t parseSize = nalSize < sizeof(rbsp) ? rbspSize : nalSize;

			h264::Bitstream nalBs;
			nalBs.init(parseData, parseSize);

			h264::NALHeader nal = {};
			if (!h264::read_nal_header(&nal, &nalBs) )
			{
				break;
			}

			if (h264::NAL_UNIT_TYPE_SPS == nal.type)
			{
				h264::SPS sps = {};
				h264::read_sps(&sps, &nalBs);

				if (isSpsInRange(sps)
				&&  sps.seq_parameter_set_id < (int)_spsArrayLen)
				{
					if (NULL != _outChanged
					&&  0 != bx::memCmp(&_spsArray[sps.seq_parameter_set_id], &sps, sizeof(sps) ) )
					{
						*_outChanged = true;
					}

					_spsArray[sps.seq_parameter_set_id] = sps;

					if (NULL != _spsValid)
					{
						_spsValid[sps.seq_parameter_set_id] = true;
					}

					_spsActive = sps;
					sawSps = true;
				}
			}
			else if (h264::NAL_UNIT_TYPE_PPS == nal.type)
			{
				h264::PPS pps = {};
				h264::read_pps(&pps, &nalBs);

				if (bx::isInRange(pps.seq_parameter_set_id, 0, int32_t(_spsArrayLen) - 1)
				&&  isPpsInRange(pps, _spsArray[pps.seq_parameter_set_id])
				&&  pps.pic_parameter_set_id < (int)_ppsArrayLen)
				{
					if (NULL != _outChanged
					&&  0 != bx::memCmp(&_ppsArray[pps.pic_parameter_set_id], &pps, sizeof(pps) ) )
					{
						*_outChanged = true;
					}

					_ppsArray[pps.pic_parameter_set_id] = pps;

					if (NULL != _ppsValid)
					{
						_ppsValid[pps.pic_parameter_set_id] = true;
					}

					_ppsActive = pps;
					sawPps = true;
				}
			}

			bs.p = nalStart + nalSize;
			bs.bits_left = 8;
		}

		return sawSps && sawPps;
	}

	inline bool peekAuIsIdr(const uint8_t* _data, uint32_t _size)
	{
		h264::Bitstream bs;
		bs.init(_data, _size);

		while (h264::find_next_nal(&bs) )
		{
			if (bs.p < bs.end)
			{
				const uint8_t nalType = uint8_t(*bs.p) & 0x1F;
				if (h264::NAL_UNIT_TYPE_CODED_SLICE_IDR == nalType)
				{
					return true;
				}
			}

			const uint32_t nalRemaining = uint32_t(bs.end - bs.p);
			const uint32_t nalSize      = nalUnitSize(bs.p, nalRemaining);
			bs.p += nalSize;
			bs.bits_left = 8;
		}

		return false;
	}

	inline bool hasSliceNal(const uint8_t* _data, uint32_t _size)
	{
		h264::Bitstream bs;
		bs.init(_data, _size);

		while (h264::find_next_nal(&bs) )
		{
			if (bs.p < bs.end)
			{
				const uint8_t nalType = uint8_t(*bs.p) & 0x1F;
				if (h264::NAL_UNIT_TYPE_CODED_SLICE_NON_IDR == nalType
				||  h264::NAL_UNIT_TYPE_CODED_SLICE_IDR     == nalType)
				{
					return true;
				}
			}

			const uint32_t nalRemaining = uint32_t(bs.end - bs.p);
			const uint32_t nalSize      = nalUnitSize(bs.p, nalRemaining);
			bs.p += nalSize;
			bs.bits_left = 8;
		}

		return false;
	}

	static constexpr uint32_t kVideoMaxH264SlicesPerPicture = 600;

	struct VideoSlice
	{
		uint32_t offset;
		uint32_t size;
	};

	struct H264Picture
	{
		h264::NALHeader   nal;
		h264::SliceHeader sh;
		uint32_t          numSlices;
		VideoSlice        slices[kVideoMaxH264SlicesPerPicture];
		bool              isIdr;
		bool              parameterSets;
	};

	inline bool isH264SameField(const H264Picture& _pic, const h264::PPS* _ppsArray, const h264::SPS* _spsArray, const bool* _ppsValid, h264::Bitstream _bs)
	{
		_bs.ue();
		_bs.ue();

		const uint32_t ppsId = _bs.ue();

		if (uint32_t(h264::MAX_PPS_ID) < ppsId
		||  !_ppsValid[ppsId])
		{
			return true;
		}

		const h264::SPS& sps = _spsArray[_ppsArray[ppsId].seq_parameter_set_id];

		if (0 != sps.frame_mbs_only_flag)
		{
			return true;
		}

		_bs.u(sps.log2_max_frame_num_minus4 + 4);

		const int32_t fieldPic    = int32_t(_bs.u1() );
		const int32_t bottomField = 0 != fieldPic ? int32_t(_bs.u1() ) : 0;

		return true
			&& _pic.sh.field_pic_flag    == fieldPic
			&& _pic.sh.bottom_field_flag == bottomField
			;
	}

	inline bool parseH264Picture(
		  H264Picture& _out
		, h264::SPS* _spsArray
		, h264::PPS* _ppsArray
		, bool* _spsValid
		, bool* _ppsValid
		, const uint8_t* _data
		, uint32_t _size
		, uint32_t& _offset
		)
	{
		_out.numSlices     = 0;
		_out.parameterSets = false;

		const bool hasSlice = hasSliceNal(&_data[_offset], _size - _offset);

		h264::Bitstream bs;
		bs.init(&_data[_offset], _size - _offset);

		while (h264::find_next_nal(&bs) )
		{
			const uint8_t* nalStart = bs.p;
			const uint32_t nalSize  = nalUnitSize(nalStart, uint32_t(bs.end - bs.p) );

			bs.p         = nalStart + nalSize;
			bs.bits_left = 8;

			uint8_t rbsp[1024];
			const uint32_t rbspSize = stripEmulationPrevention(rbsp, nalStart, bx::min<uint32_t>(nalSize, sizeof(rbsp) ) );

			h264::Bitstream nalBs;
			nalBs.init(rbsp, rbspSize);

			h264::NALHeader nal = {};
			if (!h264::read_nal_header(&nal, &nalBs) )
			{
				_offset = _size;
				return 0 != _out.numSlices;
			}

			const bool isSlice = false
				|| h264::NAL_UNIT_TYPE_CODED_SLICE_NON_IDR == nal.type
				|| h264::NAL_UNIT_TYPE_CODED_SLICE_IDR     == nal.type
				;

			const bool isParameterSet = false
				|| h264::NAL_UNIT_TYPE_SPS == nal.type
				|| h264::NAL_UNIT_TYPE_PPS == nal.type
				;

			if (0 != _out.numSlices
			&&  (isParameterSet || (isSlice && !isH264SameField(_out, _ppsArray, _spsArray, _ppsValid, nalBs) ) ) )
			{
				_offset = uint32_t(nalStart - _data) - 3;
				return true;
			}

			if (hasSlice
			&&  isParameterSet)
			{
				h264::SPS spsActive;
				h264::PPS ppsActive;
				parseParameterSets(_spsArray, h264::MAX_SPS_ID+1, _ppsArray, h264::MAX_PPS_ID+1, spsActive, ppsActive, nalStart - 3, nalSize + 3, _spsValid, _ppsValid, &_out.parameterSets);
			}
			else if (isSlice)
			{
				if (0 == _out.numSlices)
				{
					h264::Bitstream peek = nalBs;
					peek.ue();
					const uint32_t sliceType = peek.ue();
					const uint32_t ppsId     = peek.ue();

					if (uint32_t(h264::MAX_SLICE_TYPE) < sliceType
					||  uint32_t(h264::MAX_PPS_ID)     < ppsId
					||  !_ppsValid[ppsId])
					{
						return false;
					}

					const uint32_t spsId = uint32_t(_ppsArray[ppsId].seq_parameter_set_id);

					if (uint32_t(h264::MAX_SPS_ID) < spsId
					||  !_spsValid[spsId])
					{
						return false;
					}

					_out.nal   = nal;
					_out.sh    = {};
					_out.isIdr = h264::NAL_UNIT_TYPE_CODED_SLICE_IDR == nal.type;

					h264::read_slice_header(&_out.sh, &nal, _ppsArray, _spsArray, &nalBs);

					if (!isSliceHeaderInRange(_out.sh, _ppsArray[ppsId], _spsArray[spsId]) )
					{
						return false;
					}
				}

				if (BX_COUNTOF(_out.slices) == _out.numSlices)
				{
					BX_TRACE("Video: H.264 picture has too many slices.");
					return false;
				}

				_out.slices[_out.numSlices++] =
				{
					.offset = uint32_t(nalStart - _data),
					.size   = nalSize,
				};
			}
		}

		_offset = _size;

		return 0 != _out.numSlices;
	}

	inline void buildEffectiveScalingLists(
		  const h264::SPS& _sps
		, const h264::PPS& _pps
		, uint8_t (&_out4x4)[6][16]
		, uint8_t (&_out8x8)[2][64]
		)
	{
		// H.264 default scaling lists in zig-zag scan order (table 7-3
		// for 4x4, table 7-4 for 8x8 with the 8x8 zig-zag scan applied).
		static const uint8_t kDefault4x4Intra[16] =
		{
			 6,13,13,20, 20,20,28,28, 28,28,32,32, 32,37,37,42,
		};

		static const uint8_t kDefault4x4Inter[16] =
		{
			10,14,14,20, 20,20,24,24, 24,24,27,27, 27,30,30,34,
		};

		static const uint8_t kDefault8x8Intra[64] =
		{
			 6,10,10,13, 11,13,16,16, 16,16,18,18, 18,18,18,23,
			23,23,23,23, 23,25,25,25, 25,25,25,25, 27,27,27,27,
			27,27,27,27, 29,29,29,29, 29,29,29,31, 31,31,31,31,
			31,33,33,33, 33,33,36,36, 36,36,38,38, 38,40,40,42,
		};

		static const uint8_t kDefault8x8Inter[64] =
		{
			 9,13,13,15, 13,15,17,17, 17,17,19,19, 19,19,19,21,
			21,21,21,21, 21,22,22,22, 22,22,22,22, 24,24,24,24,
			24,24,24,24, 25,25,25,25, 25,25,25,27, 27,27,27,27,
			27,28,28,28, 28,28,30,30, 30,30,32,32, 32,33,33,35,
		};

		uint8_t sps4[6][16] = {};
		uint8_t sps8[2][64] = {};

		const bool spsHas = !!_sps.seq_scaling_matrix_present_flag;

		auto copyDefault4 = [](uint8_t* _dst, bool _intra)
		{
			const uint8_t* src = _intra ? kDefault4x4Intra : kDefault4x4Inter;
			for (uint32_t k = 0; k < 16; ++k) { _dst[k] = src[k]; }
		};

		auto copyDefault8 = [](uint8_t* _dst, bool _intra)
		{
			const uint8_t* src = _intra ? kDefault8x8Intra : kDefault8x8Inter;
			for (uint32_t k = 0; k < 64; ++k) { _dst[k] = src[k]; }
		};

		auto copy4 = [](uint8_t* _dst, const uint8_t* _src)
		{
			for (uint32_t k = 0; k < 16; ++k) { _dst[k] = _src[k]; }
		};

		auto copy8 = [](uint8_t* _dst, const uint8_t* _src)
		{
			for (uint32_t k = 0; k < 64; ++k) { _dst[k] = _src[k]; }
		};

		auto fromInt4 = [](uint8_t* _dst, const int* _src)
		{
			for (uint32_t k = 0; k < 16; ++k) { _dst[k] = uint8_t(_src[k]); }
		};

		auto fromInt8 = [](uint8_t* _dst, const int* _src)
		{
			for (uint32_t k = 0; k < 64; ++k) { _dst[k] = uint8_t(_src[k]); }
		};

		auto fillSps4 = [&](uint32_t _i, const uint8_t* _fallback)
		{
			if (spsHas && _sps.seq_scaling_list_present_flag[_i])
			{
				if (_sps.UseDefaultScalingMatrix4x4Flag[_i])
				{
					copyDefault4(sps4[_i], _i < 3);
				}
				else
				{
					fromInt4(sps4[_i], _sps.ScalingList4x4[_i]);
				}
			}
			else
			{
				copy4(sps4[_i], _fallback);
			}
		};

		fillSps4(0, kDefault4x4Intra);
		fillSps4(1, sps4[0]);
		fillSps4(2, sps4[1]);
		fillSps4(3, kDefault4x4Inter);
		fillSps4(4, sps4[3]);
		fillSps4(5, sps4[4]);

		auto fillSps8 = [&](uint32_t _i, const uint8_t* _fallback)
		{
			if (spsHas && _sps.seq_scaling_list_present_flag[6 + _i])
			{
				if (_sps.UseDefaultScalingMatrix8x8Flag[_i])
				{
					copyDefault8(sps8[_i], 0 == _i);
				}
				else
				{
					fromInt8(sps8[_i], _sps.ScalingList8x8[_i]);
				}
			}
			else
			{
				copy8(sps8[_i], _fallback);
			}
		};

		fillSps8(0, kDefault8x8Intra);
		fillSps8(1, kDefault8x8Inter);

		const bool ppsHas = !!_pps.pic_scaling_matrix_present_flag;

		auto fillPps4 = [&](uint32_t _i, const uint8_t* _fallback)
		{
			if (ppsHas && _pps.pic_scaling_list_present_flag[_i])
			{
				if (_pps.UseDefaultScalingMatrix4x4Flag[_i])
				{
					copyDefault4(_out4x4[_i], _i < 3);
				}
				else
				{
					fromInt4(_out4x4[_i], _pps.ScalingList4x4[_i]);
				}
			}
			else
			{
				copy4(_out4x4[_i], _fallback);
			}
		};

		fillPps4(0, sps4[0]);
		fillPps4(1, _out4x4[0]);
		fillPps4(2, _out4x4[1]);
		fillPps4(3, sps4[3]);
		fillPps4(4, _out4x4[3]);
		fillPps4(5, _out4x4[4]);

		auto fillPps8 = [&](uint32_t _i, const uint8_t* _fallback)
		{
			if (ppsHas && _pps.pic_scaling_list_present_flag[6 + _i])
			{
				if (_pps.UseDefaultScalingMatrix8x8Flag[_i])
				{
					copyDefault8(_out8x8[_i], 0 == _i);
				}
				else
				{
					fromInt8(_out8x8[_i], _pps.ScalingList8x8[_i]);
				}
			}
			else
			{
				copy8(_out8x8[_i], _fallback);
			}
		};

		fillPps8(0, sps8[0]);
		fillPps8(1, sps8[1]);
	}

	struct H264Field
	{
		enum Enum : uint8_t
		{
			Top    = 1,
			Bottom = 2,
			Frame  = Top | Bottom,
		};
	};

	struct H264Reference
	{
		int32_t poc[2];
		int32_t frameNum;
		int32_t longTermFrameIdx;
		uint8_t slot;
		uint8_t shortTerm;
		uint8_t longTerm;
		bool    nonExisting;
		bool    fieldCoded;
	};

	struct H264Dpb
	{
		H264Reference refs[h264::MAX_NUM_REF_FRAMES];
		uint32_t      numRefs;

		H264Reference current;
		uint8_t       decoded;
		bool          isIdr;
		bool          secondField;

		int32_t pocMsb;
		int32_t prevPocMsb;
		int32_t prevPocLsb;
		int32_t frameNumOffset;
		int32_t prevFrameNum;
		int32_t prevFrameNumOffset;
		int32_t prevRefFrameNum;
	};

	inline void resetH264Dpb(H264Dpb& _dpb)
	{
		bx::memSet(&_dpb, 0, sizeof(_dpb) );
		_dpb.prevRefFrameNum = -1;
	}

	inline uint8_t getH264Fields(const h264::SliceHeader& _sh)
	{
		return 0 == _sh.field_pic_flag   ? H264Field::Frame
			: 0 == _sh.bottom_field_flag ? H264Field::Top
			: H264Field::Bottom
			;
	}

	inline H264Reference* findH264Reference(H264Dpb& _dpb, uint8_t _slot)
	{
		for (uint32_t ii = 0; ii < _dpb.numRefs; ++ii)
		{
			if (_slot == _dpb.refs[ii].slot)
			{
				return &_dpb.refs[ii];
			}
		}

		return NULL;
	}

	inline void removeH264Reference(H264Dpb& _dpb, uint32_t _index)
	{
		--_dpb.numRefs;

		for (uint32_t ii = _index; ii < _dpb.numRefs; ++ii)
		{
			_dpb.refs[ii] = _dpb.refs[ii + 1];
		}
	}

	inline int32_t getH264FrameNumWrap(const H264Reference& _ref, int32_t _frameNum, int32_t _maxFrameNum)
	{
		return _ref.frameNum > _frameNum
			? _ref.frameNum - _maxFrameNum
			: _ref.frameNum
			;
	}

	inline void slideH264Window(H264Dpb& _dpb, int32_t _frameNum, int32_t _maxFrameNum, uint32_t _maxRefs)
	{
		while (_maxRefs <= _dpb.numRefs)
		{
			uint32_t oldest = 0;
			int32_t  minFrameNumWrap = INT32_MAX;

			for (uint32_t ii = 0; ii < _dpb.numRefs; ++ii)
			{
				const H264Reference& ref = _dpb.refs[ii];

				if (0 != ref.shortTerm)
				{
					const int32_t frameNumWrap = getH264FrameNumWrap(ref, _frameNum, _maxFrameNum);

					if (frameNumWrap < minFrameNumWrap)
					{
						minFrameNumWrap = frameNumWrap;
						oldest          = ii;
					}
				}
			}

			removeH264Reference(_dpb, oldest);
		}
	}

	inline void computeH264Poc(H264Dpb& _dpb, const h264::SPS& _sps, const H264Picture& _pic)
	{
		const h264::SliceHeader& sh = _pic.sh;

		const uint8_t fields = getH264Fields(sh);
		const bool    isRef  = 0 != _pic.nal.idc;

		uint32_t top    = 0;
		uint32_t bottom = 0;

		if (0 == _sps.pic_order_cnt_type)
		{
			const int32_t maxPocLsb  = 1 << (_sps.log2_max_pic_order_cnt_lsb_minus4 + 4);
			const int32_t pocLsb     = sh.pic_order_cnt_lsb;
			const int32_t prevPocMsb = _pic.isIdr ? 0 : _dpb.prevPocMsb;
			const int32_t prevPocLsb = _pic.isIdr ? 0 : _dpb.prevPocLsb;

			uint32_t pocMsb = uint32_t(prevPocMsb);

			if (pocLsb < prevPocLsb
			&&  prevPocLsb - pocLsb >= maxPocLsb/2)
			{
				pocMsb += uint32_t(maxPocLsb);
			}
			else if (pocLsb > prevPocLsb
			     &&  pocLsb - prevPocLsb > maxPocLsb/2)
			{
				pocMsb -= uint32_t(maxPocLsb);
			}

			_dpb.pocMsb = int32_t(pocMsb);

			top    = pocMsb + uint32_t(pocLsb);
			bottom = top + (H264Field::Frame == fields ? uint32_t(sh.delta_pic_order_cnt_bottom) : 0);
		}
		else
		{
			const uint32_t maxFrameNum = 1u << (_sps.log2_max_frame_num_minus4 + 4);

			uint32_t frameNumOffset = 0;

			if (!_pic.isIdr)
			{
				frameNumOffset = uint32_t(_dpb.prevFrameNumOffset) + (_dpb.prevFrameNum > sh.frame_num ? maxFrameNum : 0);
			}

			_dpb.frameNumOffset = int32_t(frameNumOffset);

			const uint32_t frameNum = frameNumOffset + uint32_t(sh.frame_num);

			if (1 == _sps.pic_order_cnt_type)
			{
				const uint32_t numInCycle = uint32_t(_sps.num_ref_frames_in_pic_order_cnt_cycle);

				uint32_t absFrameNum = 0 != numInCycle ? frameNum : 0;

				if (!isRef
				&&  0 != absFrameNum)
				{
					--absFrameNum;
				}

				uint32_t expected = isRef ? 0 : uint32_t(_sps.offset_for_non_ref_pic);

				if (0 != absFrameNum)
				{
					const uint32_t numCycles = (absFrameNum - 1) / numInCycle;
					const uint32_t inCycle   = (absFrameNum - 1) % numInCycle;

					for (uint32_t ii = 0; ii < numInCycle; ++ii)
					{
						expected += uint32_t(_sps.offset_for_ref_frame[ii]) * (numCycles + (ii <= inCycle ? 1 : 0) );
					}
				}

				top    = expected + uint32_t(sh.delta_pic_order_cnt[0]);
				bottom = top
					+ uint32_t(_sps.offset_for_top_to_bottom_field)
					+ uint32_t(sh.delta_pic_order_cnt[1])
					;
			}
			else
			{
				top    = 2*frameNum - (isRef ? 0 : 1);
				bottom = top;
			}
		}

		if (0 != (fields & H264Field::Top) )
		{
			_dpb.current.poc[0] = int32_t(top);
		}

		if (0 != (fields & H264Field::Bottom) )
		{
			_dpb.current.poc[1] = int32_t(bottom);
		}
	}

	template <typename IsPinnedFn>
	inline uint32_t pickFreeDpbSlot(H264Dpb& _dpb, uint32_t _nextSlot, uint32_t _numSlots, IsPinnedFn _isPinned)
	{
		for (uint32_t ii = 0; ii < _numSlots; ++ii)
		{
			const uint32_t slot = (_nextSlot + ii) % _numSlots;

			if (NULL == findH264Reference(_dpb, uint8_t(slot) )
			&&  !_isPinned(slot) )
			{
				return slot;
			}
		}

		return UINT32_MAX;
	}

	inline uint32_t getH264MaxRefs(const h264::SPS& _sps, uint32_t _numSlots)
	{
		return bx::clamp<uint32_t>(uint32_t(_sps.num_ref_frames), 1, _numSlots - 1);
	}

	template <typename IsPinnedFn>
	inline void fillH264FrameNumGap(H264Dpb& _dpb, const h264::SPS& _sps, int32_t _frameNum, uint32_t& _nextSlot, uint32_t _numSlots, IsPinnedFn _isPinned)
	{
		const int32_t maxFrameNum = 1 << (_sps.log2_max_frame_num_minus4 + 4);

		if (0 == _sps.gaps_in_frame_num_value_allowed_flag
		||  0 >  _dpb.prevRefFrameNum
		||  _frameNum == _dpb.prevRefFrameNum)
		{
			return;
		}

		const uint32_t maxRefs    = getH264MaxRefs(_sps, _numSlots);
		const int32_t  numMissing = (_frameNum - _dpb.prevRefFrameNum - 1 + maxFrameNum) % maxFrameNum;

		for (int32_t ii = bx::min<int32_t>(numMissing, int32_t(maxRefs) ); 0 < ii; --ii)
		{
			const int32_t frameNum = (_frameNum - ii + maxFrameNum) % maxFrameNum;

			slideH264Window(_dpb, frameNum, maxFrameNum, maxRefs);

			const uint32_t slot = pickFreeDpbSlot(_dpb, _nextSlot, _numSlots, _isPinned);

			if (UINT32_MAX != slot)
			{
				_dpb.refs[_dpb.numRefs++] =
				{
					.poc              = { 0, 0 },
					.frameNum         = frameNum,
					.longTermFrameIdx = 0,
					.slot             = uint8_t(slot),
					.shortTerm        = H264Field::Frame,
					.longTerm         = 0,
					.nonExisting      = true,
					.fieldCoded       = false,
				};

				_nextSlot = (slot + 1) % _numSlots;
			}

			if (_dpb.prevFrameNum > frameNum)
			{
				_dpb.prevFrameNumOffset = int32_t(uint32_t(_dpb.prevFrameNumOffset) + uint32_t(maxFrameNum) );
			}

			_dpb.prevFrameNum    = frameNum;
			_dpb.prevRefFrameNum = frameNum;
		}
	}

	template <typename IsPinnedFn>
	inline bool beginH264Picture(H264Dpb& _dpb, const h264::SPS& _sps, const H264Picture& _pic, uint32_t& _nextSlot, uint32_t _numSlots, IsPinnedFn _isPinned)
	{
		const uint8_t fields = getH264Fields(_pic.sh);

		_dpb.secondField = true
			&& H264Field::Frame == (_dpb.decoded | fields)
			&& H264Field::Frame != _dpb.decoded
			&& H264Field::Frame != fields
			&& _dpb.current.frameNum == _pic.sh.frame_num
			&& (!_pic.isIdr || _dpb.isIdr)
			;

		if (_dpb.secondField)
		{
			_dpb.decoded = H264Field::Frame;
			computeH264Poc(_dpb, _sps, _pic);

			return true;
		}

		_dpb.decoded = 0;

		if (_pic.isIdr)
		{
			_dpb.numRefs = 0;
			_nextSlot    = 0;
		}
		else
		{
			fillH264FrameNumGap(_dpb, _sps, _pic.sh.frame_num, _nextSlot, _numSlots, _isPinned);
		}

		const uint32_t slot = pickFreeDpbSlot(_dpb, _nextSlot, _numSlots, _isPinned);

		if (UINT32_MAX == slot)
		{
			return false;
		}

		_nextSlot = (slot + 1) % _numSlots;

		_dpb.decoded = fields;
		_dpb.isIdr   = _pic.isIdr;
		_dpb.current =
		{
			.poc              = { 0, 0 },
			.frameNum         = _pic.sh.frame_num,
			.longTermFrameIdx = 0,
			.slot             = uint8_t(slot),
			.shortTerm        = 0,
			.longTerm         = 0,
			.nonExisting      = false,
			.fieldCoded       = H264Field::Frame != fields,
		};

		computeH264Poc(_dpb, _sps, _pic);

		return true;
	}

	inline void assignH264LongTermFrameIdx(H264Dpb& _dpb, int32_t _longTermFrameIdx, uint8_t _slot)
	{
		for (uint32_t ii = 0; ii < _dpb.numRefs; ++ii)
		{
			H264Reference& ref = _dpb.refs[ii];

			if (ref.longTermFrameIdx == _longTermFrameIdx
			&&  ref.slot != _slot)
			{
				ref.longTerm = 0;
			}
		}
	}

	inline H264Reference* findH264PicNum(H264Dpb& _dpb, const h264::SliceHeader& _sh, int32_t _maxFrameNum, int32_t _picNum, bool _longTerm, uint8_t& _outFields)
	{
		const uint8_t fields = getH264Fields(_sh);

		for (uint32_t ii = 0; ii < _dpb.numRefs; ++ii)
		{
			H264Reference& ref = _dpb.refs[ii];

			const uint8_t marked = _longTerm ? ref.longTerm : ref.shortTerm;
			const int32_t num    = _longTerm ? ref.longTermFrameIdx : getH264FrameNumWrap(ref, _sh.frame_num, _maxFrameNum);

			if (H264Field::Frame == fields)
			{
				if (H264Field::Frame == marked
				&&  _picNum == num)
				{
					_outFields = H264Field::Frame;
					return &ref;
				}
			}
			else
			{
				_outFields = _picNum == 2*num + 1
					? fields
					: uint8_t(H264Field::Frame & ~fields)
					;

				if (0 != (marked & _outFields)
				&&  (_picNum == 2*num + 1 || _picNum == 2*num) )
				{
					return &ref;
				}
			}
		}

		return NULL;
	}

	inline void endH264Picture(H264Dpb& _dpb, const h264::SPS& _sps, const H264Picture& _pic, uint32_t _numSlots)
	{
		const h264::SliceHeader& sh = _pic.sh;

		const uint8_t  fields      = getH264Fields(sh);
		const int32_t  maxFrameNum = 1 << (_sps.log2_max_frame_num_minus4 + 4);
		const uint32_t maxRefs     = getH264MaxRefs(_sps, _numSlots);

		_dpb.prevFrameNum       = sh.frame_num;
		_dpb.prevFrameNumOffset = _dpb.frameNumOffset;

		if (0 == _pic.nal.idc)
		{
			return;
		}

		H264Reference& current = _dpb.current;

		bool longTerm = false;
		bool resetAll = false;

		if (_pic.isIdr)
		{
			longTerm = 0 != sh.drpm.long_term_reference_flag;
			current.longTermFrameIdx = 0;
		}
		else if (0 != sh.drpm.adaptive_ref_pic_marking_mode_flag)
		{
			const int32_t currPicNum = H264Field::Frame == fields
				? sh.frame_num
				: sh.frame_num*2 + 1
				;

			for (uint32_t ii = 0; ii < h264::MAX_MEMORY_MANAGEMENT_CONTROL_OPS; ++ii)
			{
				const int32_t op = sh.drpm.memory_management_control_operation[ii];

				if (h264::MMCO_END == op)
				{
					break;
				}

				const int32_t picNum           = int32_t(uint32_t(currPicNum) - uint32_t(sh.drpm.difference_of_pic_nums_minus1[ii]) - 1);
				const int32_t longTermFrameIdx = bx::clamp(sh.drpm.long_term_frame_idx[ii], 0, h264::MAX_NUM_REF_FRAMES - 1);

				uint8_t marked = 0;

				switch (op)
				{
				case h264::MMCO_UNMARK_SHORT_TERM:
					if (H264Reference* ref = findH264PicNum(_dpb, sh, maxFrameNum, picNum, false, marked) )
					{
						ref->shortTerm &= ~marked;
					}
					break;

				case h264::MMCO_UNMARK_LONG_TERM:
					if (H264Reference* ref = findH264PicNum(_dpb, sh, maxFrameNum, sh.drpm.long_term_pic_num[ii], true, marked) )
					{
						ref->longTerm &= ~marked;
					}
					break;

				case h264::MMCO_SHORT_TERM_TO_LONG_TERM:
					if (H264Reference* ref = findH264PicNum(_dpb, sh, maxFrameNum, picNum, false, marked) )
					{
						assignH264LongTermFrameIdx(_dpb, longTermFrameIdx, ref->slot);
						ref->longTermFrameIdx = longTermFrameIdx;
						ref->shortTerm       &= ~marked;
						ref->longTerm        |= marked;
					}
					break;

				case h264::MMCO_MAX_LONG_TERM_FRAME_IDX:
					for (uint32_t jj = 0; jj < _dpb.numRefs; ++jj)
					{
						H264Reference& ref = _dpb.refs[jj];

						if (ref.longTermFrameIdx >= sh.drpm.max_long_term_frame_idx_plus1[ii])
						{
							ref.longTerm = 0;
						}
					}
					break;

				case h264::MMCO_UNMARK_ALL:
					_dpb.numRefs = 0;
					longTerm     = false;
					resetAll     = true;
					break;

				case h264::MMCO_CURRENT_TO_LONG_TERM:
					assignH264LongTermFrameIdx(_dpb, longTermFrameIdx, current.slot);
					current.longTermFrameIdx = longTermFrameIdx;
					longTerm = true;
					break;

				default:
					break;
				}
			}

			for (uint32_t ii = _dpb.numRefs; 0 < ii; --ii)
			{
				const H264Reference& ref = _dpb.refs[ii - 1];

				if (0 == (ref.shortTerm | ref.longTerm) )
				{
					removeH264Reference(_dpb, ii - 1);
				}
			}
		}

		if (resetAll)
		{
			const uint32_t base = uint32_t(H264Field::Frame == fields ? bx::min(current.poc[0], current.poc[1])
				: H264Field::Top == fields ? current.poc[0]
				: current.poc[1]
				);

			current.poc[0]   = int32_t(uint32_t(current.poc[0]) - (0 != (fields & H264Field::Top)    ? base : 0) );
			current.poc[1]   = int32_t(uint32_t(current.poc[1]) - (0 != (fields & H264Field::Bottom) ? base : 0) );
			current.frameNum = 0;

			_dpb.prevPocMsb         = 0;
			_dpb.prevPocLsb         = H264Field::Bottom == fields ? 0 : bx::max(current.poc[0], 0);
			_dpb.prevFrameNum       = 0;
			_dpb.prevFrameNumOffset = 0;
			_dpb.prevRefFrameNum    = 0;
		}
		else
		{
			_dpb.prevPocMsb      = _dpb.pocMsb;
			_dpb.prevPocLsb      = sh.pic_order_cnt_lsb;
			_dpb.prevRefFrameNum = sh.frame_num;
		}

		H264Reference* ref = findH264Reference(_dpb, current.slot);

		if (NULL == ref)
		{
			slideH264Window(_dpb, sh.frame_num, maxFrameNum, maxRefs);

			ref  = &_dpb.refs[_dpb.numRefs++];
			*ref = current;
		}

		ref->poc[0]           = current.poc[0];
		ref->poc[1]           = current.poc[1];
		ref->frameNum         = current.frameNum;
		ref->longTermFrameIdx = current.longTermFrameIdx;

		(longTerm ? ref->longTerm : ref->shortTerm) |= fields;
	}

	static constexpr uint32_t kVideoMaxReorderInFlight = 16;
	static constexpr uint32_t kVideoMaxH264SpsCount    = 32;
	static constexpr uint32_t kVideoMaxH264PpsCount    = 256;

	static constexpr uint32_t kVideoMaxH265SpsCount         = h265::MAX_SPS_ID + 1;
	static constexpr uint32_t kVideoMaxH265PpsCount         = h265::MAX_PPS_ID + 1;
	static constexpr uint32_t kVideoMaxH265SlicesPerPicture = 600;
	static constexpr uint32_t kVideoMaxH265ParameterSetSize = 4096;
	static constexpr uint32_t kVideoMaxH265SliceHeaderSize  = 2048;
	static constexpr uint32_t kVideoMaxH265DpbSlots         = h265::MAX_DPB_SIZE + 1;
	static constexpr uint32_t kVideoMaxH265SizeInSamples    = 16384;

	template <typename NalFnT>
	inline void forEachNal(const uint8_t* _data, uint32_t _size, NalFnT _fn)
	{
		h264::Bitstream bs;
		bs.init(_data, _size);

		while (h264::find_next_nal(&bs) )
		{
			const uint8_t* nal     = bs.p;
			const uint32_t nalSize = nalUnitSize(nal, uint32_t(bs.end - bs.p) );

			if (!_fn(nal, nalSize) )
			{
				return;
			}

			bs.p         = nal + nalSize;
			bs.bits_left = 8;
		}
	}

	inline uint8_t getH265NalType(const uint8_t* _nal, uint32_t _size)
	{
		return 2 <= _size
			? uint8_t( (_nal[0] >> 1) & 0x3f)
			: uint8_t(UINT8_MAX)
			;
	}

	inline uint8_t getH265LayerId(const uint8_t* _nal)
	{
		return uint8_t( ( (_nal[0] & 0x01) << 5) | (_nal[1] >> 3) );
	}

	inline bool isH265Slice(uint8_t _nalType)
	{
		return false
			|| _nalType <= h265::NAL_UNIT_TYPE_RASL_R
			|| (_nalType >= h265::NAL_UNIT_TYPE_BLA_W_LP && _nalType <= h265::NAL_UNIT_TYPE_CRA_NUT)
			;
	}

	inline bool peekH265AuIsIrap(const uint8_t* _data, uint32_t _size)
	{
		bool irap = false;

		forEachNal(_data, _size, [&](const uint8_t* _nal, uint32_t _nalSize)
		{
			const uint8_t type = getH265NalType(_nal, _nalSize);

			if (isH265Slice(type) )
			{
				irap = h265::is_irap(h265::NAL_UNIT_TYPE(type) );
				return false;
			}

			return true;
		});

		return irap;
	}

	inline uint8_t getH265BitDepth(const h265::SPS& _sps)
	{
		return uint8_t(8 + bx::max(_sps.bit_depth_luma_minus8, _sps.bit_depth_chroma_minus8) );
	}

	inline uint32_t getH265DpbSize(const h265::SPS& _sps)
	{
		const int32_t highestTid = bx::clamp(_sps.sps_max_sub_layers_minus1, 0, h265::MAX_SUB_LAYERS - 1);
		return uint32_t(bx::clamp(_sps.sps_max_dec_pic_buffering_minus1[highestTid] + 1, 1, h265::MAX_DPB_SIZE) );
	}

	inline bool isH265SpsDecodable(const h265::SPS& _sps)
	{
		const int32_t minCbLog2 = _sps.log2_min_luma_coding_block_size_minus3 + 3;
		const int32_t ctbLog2   = minCbLog2 + _sps.log2_diff_max_min_luma_coding_block_size;
		const int32_t minTbLog2 = _sps.log2_min_luma_transform_block_size_minus2 + 2;
		const int32_t maxTbLog2 = minTbLog2 + _sps.log2_diff_max_min_luma_transform_block_size;
		const int32_t width     = _sps.pic_width_in_luma_samples;
		const int32_t height    = _sps.pic_height_in_luma_samples;

		const bool noRangeTools = false
			|| 0 == _sps.sps_range_extension_flag
			|| 0 == (0
				| _sps.range.transform_skip_rotation_enabled_flag
				| _sps.range.transform_skip_context_enabled_flag
				| _sps.range.implicit_rdpcm_enabled_flag
				| _sps.range.explicit_rdpcm_enabled_flag
				| _sps.range.extended_precision_processing_flag
				| _sps.range.intra_smoothing_disabled_flag
				| _sps.range.high_precision_offsets_enabled_flag
				| _sps.range.persistent_rice_adaptation_enabled_flag
				| _sps.range.cabac_bypass_alignment_enabled_flag
				)
			;

		return true
			&& noRangeTools
			&& h265::CHROMA_FORMAT_IDC_420 == _sps.chroma_format_idc
			&& 0 == _sps.separate_colour_plane_flag
			&& 0 == _sps.sps_multilayer_extension_flag
			&& 0 == _sps.sps_3d_extension_flag
			&& 0 == _sps.sps_scc_extension_flag
			&& bx::isInRange(_sps.bit_depth_luma_minus8,   0, 2)
			&& bx::isInRange(_sps.bit_depth_chroma_minus8, 0, 2)
			&& bx::isInRange(ctbLog2, 4, 6)
			&& 2 <= minTbLog2
			&& minTbLog2 < minCbLog2
			&& maxTbLog2 <= bx::min(ctbLog2, 5)
			&& bx::isInRange(width,  1 << minCbLog2, int32_t(kVideoMaxH265SizeInSamples) )
			&& bx::isInRange(height, 1 << minCbLog2, int32_t(kVideoMaxH265SizeInSamples) )
			&& bx::isAligned(width,  size_t(1) << minCbLog2)
			&& bx::isAligned(height, size_t(1) << minCbLog2)
			;
	}

	inline bool isH265PpsDecodable(const h265::PPS& _pps, const h265::SPS& _sps)
	{
		const int32_t qpBdOffset = 6*_sps.bit_depth_luma_minus8;
		const int32_t minCbLog2  = _sps.log2_min_luma_coding_block_size_minus3 + 3;
		const int32_t ctbLog2    = minCbLog2 + _sps.log2_diff_max_min_luma_coding_block_size;

		const bool noRangeTools = false
			|| 0 == _pps.pps_range_extension_flag
			|| 0 == (0
				| _pps.range.log2_max_transform_skip_block_size_minus2
				| _pps.range.cross_component_prediction_enabled_flag
				| _pps.range.chroma_qp_offset_list_enabled_flag
				| _pps.range.log2_sao_offset_scale_luma
				| _pps.range.log2_sao_offset_scale_chroma
				)
			;

		return true
			&& noRangeTools
			&& 0 == _pps.pps_multilayer_extension_flag
			&& 0 == _pps.pps_3d_extension_flag
			&& 0 == _pps.pps_scc_extension_flag
			&& bx::isInRange(_pps.num_ref_idx_l0_default_active_minus1, 0, 14)
			&& bx::isInRange(_pps.num_ref_idx_l1_default_active_minus1, 0, 14)
			&& bx::isInRange(_pps.init_qp_minus26,          -(26 + qpBdOffset), 25)
			&& bx::isInRange(_pps.diff_cu_qp_delta_depth,   0, _sps.log2_diff_max_min_luma_coding_block_size)
			&& bx::isInRange(_pps.pps_cb_qp_offset,         -12, 12)
			&& bx::isInRange(_pps.pps_cr_qp_offset,         -12, 12)
			&& bx::isInRange(_pps.num_tile_columns_minus1,  0, 19)
			&& bx::isInRange(_pps.num_tile_rows_minus1,     0, 21)
			&& bx::isInRange(_pps.pps_beta_offset_div2,     -6, 6)
			&& bx::isInRange(_pps.pps_tc_offset_div2,       -6, 6)
			&& bx::isInRange(_pps.log2_parallel_merge_level_minus2, 0, ctbLog2 - 2)
			;
	}

	struct H265ParameterSets
	{
		h265::SPS sps[kVideoMaxH265SpsCount];
		h265::PPS pps[kVideoMaxH265PpsCount];
		bool      spsValid[kVideoMaxH265SpsCount];
		bool      ppsValid[kVideoMaxH265PpsCount];
	};

	inline bool parseH265ParameterSet(H265ParameterSets& _sets, const uint8_t* _nal, uint32_t _size)
	{
		const uint8_t type = getH265NalType(_nal, _size);

		if ( (h265::NAL_UNIT_TYPE_SPS != type && h265::NAL_UNIT_TYPE_PPS != type)
		||  kVideoMaxH265ParameterSetSize < _size
		||  0 != getH265LayerId(_nal) )
		{
			return false;
		}

		uint8_t rbsp[kVideoMaxH265ParameterSetSize];
		const uint32_t rbspSize = stripEmulationPrevention(rbsp, _nal, _size);

		h265::Bitstream bs;
		bs.init(rbsp, rbspSize);

		h265::NALHeader nal = {};

		if (!h265::read_nal_header(&nal, &bs) )
		{
			return false;
		}

		if (h265::NAL_UNIT_TYPE_SPS == type)
		{
			h265::SPS sps = {};
			h265::read_sps(&sps, &bs);

			if (bx::isInRange(sps.sps_seq_parameter_set_id, 0, h265::MAX_SPS_ID) )
			{
				const int32_t id    = sps.sps_seq_parameter_set_id;
				const bool    valid = isH265SpsDecodable(sps);

				const bool changed = false
					|| valid != _sets.spsValid[id]
					|| 0 != bx::memCmp(&_sets.sps[id], &sps, sizeof(sps) )
					;

				_sets.sps[id]      = sps;
				_sets.spsValid[id] = valid;

				return changed;
			}
		}
		else
		{
			h265::PPS pps = {};
			h265::read_pps(&pps, &bs);

			if (bx::isInRange(pps.pps_pic_parameter_set_id, 0, h265::MAX_PPS_ID)
			&&  bx::isInRange(pps.pps_seq_parameter_set_id, 0, h265::MAX_SPS_ID) )
			{
				const int32_t id = pps.pps_pic_parameter_set_id;

				const bool changed = false
					|| !_sets.ppsValid[id]
					|| 0 != bx::memCmp(&_sets.pps[id], &pps, sizeof(pps) )
					;

				_sets.pps[id]      = pps;
				_sets.ppsValid[id] = true;

				return changed;
			}
		}

		return false;
	}

	inline void parseH265ParameterSets(H265ParameterSets& _sets, const uint8_t* _data, uint32_t _size)
	{
		forEachNal(_data, _size, [&](const uint8_t* _nal, uint32_t _nalSize)
		{
			parseH265ParameterSet(_sets, _nal, _nalSize);
			return true;
		});
	}

	inline bool isH265PictureDecodable(const H265ParameterSets& _sets, int32_t _ppsId)
	{
		if (!bx::isInRange(_ppsId, 0, h265::MAX_PPS_ID)
		||  !_sets.ppsValid[_ppsId])
		{
			return false;
		}

		const h265::PPS& pps = _sets.pps[_ppsId];

		return true
			&& _sets.spsValid[pps.pps_seq_parameter_set_id]
			&& isH265PpsDecodable(pps, _sets.sps[pps.pps_seq_parameter_set_id])
			;
	}

	inline VideoPictureRect getPictureRect(const h265::SPS& _sps)
	{
		const uint32_t width  = uint32_t(_sps.pic_width_in_luma_samples);
		const uint32_t height = uint32_t(_sps.pic_height_in_luma_samples);

		if (0 == _sps.conformance_window_flag)
		{
			return { .x = 0, .y = 0, .width = width, .height = height };
		}

		const uint32_t left   = uint32_t(_sps.conf_win_left_offset)   * 2;
		const uint32_t right  = uint32_t(_sps.conf_win_right_offset)  * 2;
		const uint32_t top    = uint32_t(_sps.conf_win_top_offset)    * 2;
		const uint32_t bottom = uint32_t(_sps.conf_win_bottom_offset) * 2;

		if (left + right  >= width
		||  top  + bottom >= height)
		{
			return { .x = 0, .y = 0, .width = width, .height = height };
		}

		return
		{
			.x      = left,
			.y      = top,
			.width  = width  - left - right,
			.height = height - top  - bottom,
		};
	}

	inline void getYuvToRgb(float _result[12], const h265::SPS& _sps)
	{
		const bool signalType = true
			&& 0 != _sps.vui_parameters_present_flag
			&& 0 != _sps.vui.video_signal_type_present_flag
			;

		const bool colourDescription = true
			&& signalType
			&& 0 != _sps.vui.colour_description_present_flag
			;

		const uint8_t bitDepth = getH265BitDepth(_sps);

		getYuvToRgb(
			  _result
			, colourDescription ? uint8_t(_sps.vui.matrix_coeffs) : uint8_t(h273::MC_UNSPECIFIED)
			, signalType && 0 != _sps.vui.video_full_range_flag
			, bitDepth
			);
	}

	struct H265Picture
	{
		h265::NALHeader   nal;
		h265::SliceHeader sh;
		uint32_t          numSlices;
		VideoSlice        slices[kVideoMaxH265SlicesPerPicture];
		bool              endOfSequence;
		bool              parameterSets;
		bool              newSequence;
	};

	inline bool parseH265AccessUnit(H265Picture& _out, H265ParameterSets& _sets, const uint8_t* _data, uint32_t _size)
	{
		_out.numSlices     = 0;
		_out.endOfSequence = false;
		_out.parameterSets = false;

		bool valid = true;

		forEachNal(_data, _size, [&](const uint8_t* _nal, uint32_t _nalSize)
		{
			const uint8_t type = getH265NalType(_nal, _nalSize);

			if (3 > _nalSize
			||  0 != getH265LayerId(_nal) )
			{
				return true;
			}

			if (h265::NAL_UNIT_TYPE_SPS == type
			||  h265::NAL_UNIT_TYPE_PPS == type)
			{
				_out.parameterSets |= parseH265ParameterSet(_sets, _nal, _nalSize);
			}
			else if (h265::NAL_UNIT_TYPE_EOS == type
			     ||  h265::NAL_UNIT_TYPE_EOB == type)
			{
				_out.endOfSequence = true;
			}
			else if (isH265Slice(type) )
			{
				const bool first = 0 != (_nal[2] & 0x80);

				if (first
				&&  0 != _out.numSlices)
				{
					return false;
				}

				if (!first
				&&  0 == _out.numSlices)
				{
					return true;
				}

				if (first)
				{
					uint8_t rbsp[kVideoMaxH265SliceHeaderSize];
					const uint32_t rbspSize = stripEmulationPrevention(rbsp, _nal, bx::min(_nalSize, kVideoMaxH265SliceHeaderSize) );

					h265::Bitstream bs;
					bs.init(rbsp, rbspSize);

					_out.nal = {};
					_out.sh  = {};

					if (!h265::read_nal_header(&_out.nal, &bs)
					||  !h265::read_slice_header(&_out.sh, &_out.nal, _sets.pps, _sets.sps, &bs)
					||  !isH265PictureDecodable(_sets, _out.sh.slice_pic_parameter_set_id) )
					{
						valid = false;
						return false;
					}
				}

				if (kVideoMaxH265SlicesPerPicture == _out.numSlices)
				{
					valid = false;
					return false;
				}

				_out.slices[_out.numSlices++] =
				{
					.offset = uint32_t(_nal - _data),
					.size   = _nalSize,
				};
			}

			return true;
		});

		return valid && 0 != _out.numSlices;
	}

	inline int32_t computeH265Poc(int32_t _prevTid0Poc, const h265::SPS& _sps, const h265::SliceHeader& _sh, bool _msbReset)
	{
		const int32_t maxPocLsb = 1 << (_sps.log2_max_pic_order_cnt_lsb_minus4 + 4);
		const int32_t pocLsb    = _sh.slice_pic_order_cnt_lsb;

		if (_msbReset)
		{
			return pocLsb;
		}

		const int32_t prevPocLsb = _prevTid0Poc & (maxPocLsb - 1);
		const int32_t prevPocMsb = _prevTid0Poc - prevPocLsb;

		int32_t pocMsb = prevPocMsb;

		if (pocLsb < prevPocLsb
		&&  prevPocLsb - pocLsb >= maxPocLsb/2)
		{
			pocMsb = prevPocMsb + maxPocLsb;
		}
		else if (pocLsb > prevPocLsb
		     &&  pocLsb - prevPocLsb > maxPocLsb/2)
		{
			pocMsb = prevPocMsb - maxPocLsb;
		}

		return pocMsb + pocLsb;
	}

	struct H265RefPicSet
	{
		uint8_t  stCurrBefore[h265::MAX_DPB_SIZE];
		uint8_t  stCurrAfter[h265::MAX_DPB_SIZE];
		uint8_t  ltCurr[h265::MAX_DPB_SIZE];
		uint32_t numStCurrBefore;
		uint32_t numStCurrAfter;
		uint32_t numLtCurr;
		bool     missing;
	};

	struct H265Dpb
	{
		enum Enum : uint8_t
		{
			Unused,
			ShortTerm,
			LongTerm,
		};

		int32_t poc[kVideoMaxH265DpbSlots];
		Enum    marking[kVideoMaxH265DpbSlots];
		int32_t prevTid0Poc;
		bool    noRaslOutput;
		bool    firstPicture;
		bool    afterEos;
	};

	inline void clearH265References(H265Dpb& _dpb)
	{
		bx::memSet(_dpb.poc,     0, sizeof(_dpb.poc) );
		bx::memSet(_dpb.marking, 0, sizeof(_dpb.marking) );
	}

	inline void resetH265Dpb(H265Dpb& _dpb)
	{
		bx::memSet(&_dpb, 0, sizeof(_dpb) );
		_dpb.noRaslOutput = true;
		_dpb.firstPicture = true;
	}

	inline uint32_t findH265Reference(const H265Dpb& _dpb, const H265Dpb::Enum* _marking, uint32_t _numSlots, int32_t _poc, int32_t _pocMask, bool _shortTermOnly)
	{
		for (uint32_t ii = 0; ii < _numSlots; ++ii)
		{
			if (H265Dpb::Unused != _dpb.marking[ii]
			&&  H265Dpb::Unused == _marking[ii]
			&&  (!_shortTermOnly || H265Dpb::ShortTerm == _dpb.marking[ii])
			&&  _poc == (_dpb.poc[ii] & _pocMask) )
			{
				return ii;
			}
		}

		return UINT32_MAX;
	}

	inline void applyH265Rps(H265RefPicSet& _out, H265Dpb& _dpb, uint32_t _numSlots, const h265::SPS& _sps, const h265::SliceHeader& _sh, int32_t _poc, bool _clearAll)
	{
		bx::memSet(&_out, 0, sizeof(_out) );

		H265Dpb::Enum marking[kVideoMaxH265DpbSlots] = {};

		if (!_clearAll)
		{
			const int32_t maxPocLsb = 1 << (_sps.log2_max_pic_order_cnt_lsb_minus4 + 4);
			const int32_t numLt     = bx::min(_sh.num_long_term_sps + _sh.num_long_term_pics, int32_t(h265::MAX_LONG_TERM_REF_PICS) );

			int32_t msbCycle = 0;

			for (int32_t ii = 0; ii < numLt; ++ii)
			{
				msbCycle = 0 == ii || _sh.num_long_term_sps == ii
					? _sh.delta_poc_msb_cycle_lt[ii]
					: _sh.delta_poc_msb_cycle_lt[ii] + msbCycle
					;

				const bool msb   = 0 != _sh.delta_poc_msb_present_flag[ii];
				const bool used  = 0 != _sh.used_by_curr_pic_lt_flag[ii];
				const int32_t poc = msb
					? _sh.poc_lsb_lt[ii] + _poc - msbCycle*maxPocLsb - (_poc & (maxPocLsb - 1) )
					: _sh.poc_lsb_lt[ii]
					;

				const uint32_t slot = findH265Reference(_dpb, marking, _numSlots, poc, msb ? -1 : maxPocLsb - 1, false);

				if (UINT32_MAX != slot)
				{
					marking[slot] = H265Dpb::LongTerm;

					if (used
					&&  _out.numLtCurr < BX_COUNTOF(_out.ltCurr) )
					{
						_out.ltCurr[_out.numLtCurr++] = uint8_t(slot);
					}
				}
				else
				{
					_out.missing |= used;
				}
			}

			const h265::ShortTermRefPicSet& rps = 0 != _sh.short_term_ref_pic_set_sps_flag
				? _sps.st_rps[_sh.short_term_ref_pic_set_idx % h265::MAX_SHORT_TERM_REF_PIC_SETS]
				: _sh.st_rps
				;

			for (int32_t ii = 0, num = bx::min(rps.NumNegativePics, int32_t(h265::MAX_DPB_SIZE) ); ii < num; ++ii)
			{
				const bool     used = 0 != rps.UsedByCurrPicS0[ii];
				const uint32_t slot = findH265Reference(_dpb, marking, _numSlots, _poc + rps.DeltaPocS0[ii], -1, true);

				if (UINT32_MAX != slot)
				{
					marking[slot] = H265Dpb::ShortTerm;

					if (used)
					{
						_out.stCurrBefore[_out.numStCurrBefore++] = uint8_t(slot);
					}
				}
				else
				{
					_out.missing |= used;
				}
			}

			for (int32_t ii = 0, num = bx::min(rps.NumPositivePics, int32_t(h265::MAX_DPB_SIZE) ); ii < num; ++ii)
			{
				const bool     used = 0 != rps.UsedByCurrPicS1[ii];
				const uint32_t slot = findH265Reference(_dpb, marking, _numSlots, _poc + rps.DeltaPocS1[ii], -1, true);

				if (UINT32_MAX != slot)
				{
					marking[slot] = H265Dpb::ShortTerm;

					if (used)
					{
						_out.stCurrAfter[_out.numStCurrAfter++] = uint8_t(slot);
					}
				}
				else
				{
					_out.missing |= used;
				}
			}
		}

		bx::memCopy(_dpb.marking, marking, sizeof(marking) );
	}

	inline bool parseH265Picture(H265Picture& _pic, H265Dpb& _dpb, H265ParameterSets& _sets, const uint8_t* _data, uint32_t _size)
	{
		const bool afterEos = _dpb.afterEos;

		if (!parseH265AccessUnit(_pic, _sets, _data, _size) )
		{
			_dpb.afterEos |= _pic.endOfSequence;
			return false;
		}

		_dpb.afterEos = _pic.endOfSequence;

		const h265::NAL_UNIT_TYPE type = _pic.nal.type;

		_pic.newSequence = true
			&& h265::is_irap(type)
			&& (false
				|| h265::is_idr(type)
				|| h265::is_bla(type)
				|| _dpb.firstPicture
				|| afterEos
				)
			;

		return true;
	}

	inline uint32_t pickFreeDpbSlot(const H265Dpb& _dpb, uint32_t _nextSlot, uint32_t _numSlots)
	{
		for (uint32_t ii = 0; ii < _numSlots; ++ii)
		{
			const uint32_t slot = (_nextSlot + ii) % _numSlots;

			if (H265Dpb::Unused == _dpb.marking[slot])
			{
				return slot;
			}
		}

		return UINT32_MAX;
	}

	inline bool beginH265Picture(H265Dpb& _dpb, H265RefPicSet& _outRps, int32_t& _outPoc, uint32_t& _outSlot, const h265::SPS& _sps, const H265Picture& _pic, uint32_t _nextSlot, uint32_t _numSlots)
	{
		const h265::NAL_UNIT_TYPE type = _pic.nal.type;
		const bool irap = h265::is_irap(type);
		const bool rasl = h265::is_rasl(type);

		if (irap)
		{
			_dpb.noRaslOutput = _pic.newSequence;
		}
		else if (_dpb.firstPicture)
		{
			return false;
		}

		if (rasl
		&&  _dpb.noRaslOutput)
		{
			return false;
		}

		_dpb.firstPicture = false;

		const bool msbReset = irap && _dpb.noRaslOutput;
		_outPoc = computeH265Poc(_dpb.prevTid0Poc, _sps, _pic.sh, msbReset);

		if (1 == _pic.nal.nuh_temporal_id_plus1
		&&  !rasl
		&&  !h265::is_radl(type)
		&&  !h265::is_sub_layer_non_reference(type) )
		{
			_dpb.prevTid0Poc = _outPoc;
		}

		applyH265Rps(_outRps, _dpb, _numSlots, _sps, _pic.sh, _outPoc, msbReset);

		if (_outRps.missing)
		{
			BX_TRACE("Video: H.265 picture POC %d references a picture that isn't decoded.", _outPoc);
			return false;
		}

		_outSlot = pickFreeDpbSlot(_dpb, _nextSlot, _numSlots);

		if (UINT32_MAX == _outSlot)
		{
			BX_TRACE("Video: H.265 DPB has no free slot.");
			return false;
		}

		return true;
	}

	inline void endH265Picture(H265Dpb& _dpb, uint32_t _slot, int32_t _poc)
	{
		_dpb.marking[_slot] = H265Dpb::ShortTerm;
		_dpb.poc[_slot]     = _poc;
	}

	static constexpr uint32_t kVideoMaxAv1Tiles         = 256;
	static constexpr uint32_t kVideoMaxAv1DpbSlots      = av1::NUM_REF_FRAMES + 1;
	static constexpr int32_t  kVideoMinAv1SizeInSamples = 16;
	static constexpr int32_t  kVideoMaxAv1SizeInSamples = 16384;

	struct Av1Stream
	{
		av1::SequenceHeader seq;
		av1::References     refs;
		uint8_t             slots[av1::NUM_REF_FRAMES];
		bool                seqValid;
	};

	struct Av1Frame
	{
		av1::FrameHeader fh;
		av1::Tile        tiles[kVideoMaxAv1Tiles];
		uint32_t         numTiles;
		uint32_t         begin;
		uint32_t         end;
	};

	inline void resetAv1References(Av1Stream& _stream)
	{
		bx::memSet(&_stream.refs, 0, sizeof(_stream.refs) );
		bx::memSet(_stream.slots, 0, sizeof(_stream.slots) );
	}

	inline void parseAv1SequenceHeader(Av1Stream& _stream, const uint8_t* _payload, uint32_t _size)
	{
		av1::Bitstream bs;
		bs.init(_payload, _size);

		av1::SequenceHeader seq;
		const bool valid = av1::read_sequence_header(&seq, &bs);

		if (valid
		&&  _stream.seqValid
		&&  0 == bx::memCmp(&seq, &_stream.seq, sizeof(seq) ) )
		{
			return;
		}

		bx::memCopy(&_stream.seq, &seq, sizeof(seq) );
		_stream.seqValid = valid;
		resetAv1References(_stream);
	}

	template <typename ObuFnT>
	inline void forEachObu(const uint8_t* _data, uint32_t _size, ObuFnT _fn)
	{
		for (uint32_t offset = 0; offset < _size;)
		{
			av1::OBUHeader obu;

			if (!av1::read_obu_header(&obu, &_data[offset], _size - offset) )
			{
				return;
			}

			offset += obu.header_size;

			if (!_fn(obu, &_data[offset]) )
			{
				return;
			}

			offset += obu.payload_size;
		}
	}

	inline void parseAv1ParameterSets(Av1Stream& _stream, const uint8_t* _data, uint32_t _size)
	{
		forEachObu(_data, _size, [&](const av1::OBUHeader& _obu, const uint8_t* _payload)
		{
			if (av1::OBU_TYPE_SEQUENCE_HEADER == _obu.type)
			{
				parseAv1SequenceHeader(_stream, _payload, _obu.payload_size);
			}

			return true;
		});
	}

	inline bool peekAv1SequenceHeader(const uint8_t* _data, uint32_t _size, av1::SequenceHeader& _outSeq)
	{
		bool valid = false;

		forEachObu(_data, _size, [&](const av1::OBUHeader& _obu, const uint8_t* _payload)
		{
			if (av1::OBU_TYPE_SEQUENCE_HEADER != _obu.type)
			{
				return true;
			}

			av1::Bitstream bs;
			bs.init(_payload, _obu.payload_size);

			valid = av1::read_sequence_header(&_outSeq, &bs);

			return false;
		});

		return valid;
	}

	inline bool peekAv1AuIsKey(const uint8_t* _data, uint32_t _size)
	{
		bool reducedStillPicture = false;
		bool key = false;

		forEachObu(_data, _size, [&](const av1::OBUHeader& _obu, const uint8_t* _payload)
		{
			av1::Bitstream bs;
			bs.init(_payload, _obu.payload_size);

			if (av1::OBU_TYPE_SEQUENCE_HEADER == _obu.type)
			{
				av1::SequenceHeader seq;
				reducedStillPicture = true
					&& av1::read_sequence_header(&seq, &bs)
					&& 0 != seq.reduced_still_picture_header
					;
			}
			else if (av1::OBU_TYPE_FRAME_HEADER == _obu.type
			     ||  av1::OBU_TYPE_FRAME        == _obu.type)
			{
				const bool     showExistingFrame = 0 != bs.f1();
				const uint32_t frameType         = bs.f(2);
				const bool     showFrame         = 0 != bs.f1();

				key = false
					|| reducedStillPicture
					|| (true
						&& !bs.overrun
						&& !showExistingFrame
						&& av1::FRAME_TYPE_KEY == frameType
						&& showFrame
						)
					;

				return false;
			}

			return true;
		});

		return key;
	}

	static constexpr uint32_t kVideoMaxVp9DpbSlots      = vp9::NUM_REF_FRAMES + 1;
	static constexpr int32_t  kVideoMinVp9SizeInSamples = 16;
	static constexpr int32_t  kVideoMaxVp9SizeInSamples = 16384;

	struct Vp9Sequence
	{
		int32_t          profile;
		int32_t          width;
		int32_t          height;
		vp9::ColorConfig color;
	};

	struct Vp9Stream
	{
		vp9::References refs;
		uint8_t         slots[vp9::NUM_REF_FRAMES];
	};

	struct Vp9Frame
	{
		vp9::FrameHeader fh;
		uint32_t         offset;
		uint32_t         size;
	};

	inline void resetVp9References(Vp9Stream& _stream)
	{
		bx::memSet(&_stream, 0, sizeof(_stream) );
	}

	template <typename StreamT, typename FrameHeaderT>
	inline void updateFrameReferences(StreamT& _stream, const FrameHeaderT& _fh, uint32_t _slot)
	{
		update_references(&_stream.refs, &_fh);

		for (uint32_t ii = 0; ii < BX_COUNTOF(_stream.slots); ++ii)
		{
			if (0 != (_fh.refresh_frame_flags & (1<<ii) ) )
			{
				_stream.slots[ii] = uint8_t(_slot);
			}
		}
	}

	inline bool nextVp9Frame(Vp9Frame& _out, Vp9Stream& _stream, const uint8_t* _data, const vp9::Superframe& _superframe, uint32_t& _index)
	{
		while (_index < uint32_t(_superframe.num_frames) )
		{
			_out.offset = _superframe.offset[_index];
			_out.size   = _superframe.size[_index];
			++_index;

			vp9::Bitstream bs;
			bs.init(&_data[_out.offset], _out.size);

			if (vp9::read_frame_header(&_out.fh, &_stream.refs, &bs) )
			{
				return true;
			}

			resetVp9References(_stream);
		}

		return false;
	}

	inline bool peekVp9Sequence(const uint8_t* _data, uint32_t _size, Vp9Sequence& _outSeq)
	{
		vp9::Superframe superframe;
		vp9::read_superframe(&superframe, _data, _size);

		Vp9Stream stream;
		resetVp9References(stream);

		bx::memSet(&_outSeq, 0, sizeof(_outSeq) );

		Vp9Frame frame;
		uint32_t index = 0;
		bool     key   = false;

		while (nextVp9Frame(frame, stream, _data, superframe, index) )
		{
			const vp9::FrameHeader& fh = frame.fh;

			if (0 == fh.show_existing_frame
			&&  vp9::FRAME_TYPE_KEY == fh.frame_type)
			{
				_outSeq.profile = fh.Profile;
				_outSeq.color   = fh.color_config;
				key = true;
			}

			_outSeq.width  = bx::max(_outSeq.width,  fh.FrameWidth);
			_outSeq.height = bx::max(_outSeq.height, fh.FrameHeight);

			updateFrameReferences(stream, fh, 0);
		}

		return key;
	}

	struct Vp9FramePeek
	{
		bool showExistingFrame;
		bool key;
		bool show;
	};

	inline bool peekVp9Frame(Vp9FramePeek& _out, const uint8_t* _data, uint32_t _size)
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

		_out.showExistingFrame = 0 != bs.f1();
		_out.key               = !_out.showExistingFrame && uint32_t(vp9::FRAME_TYPE_KEY) == bs.f1();
		_out.show              =  _out.showExistingFrame || 0 != bs.f1();

		return !bs.overrun;
	}

	template <typename PredicateFn>
	inline bool anyVp9Frame(const uint8_t* _data, uint32_t _size, PredicateFn _predicate)
	{
		vp9::Superframe superframe;
		vp9::read_superframe(&superframe, _data, _size);

		for (uint32_t ii = 0; ii < uint32_t(superframe.num_frames); ++ii)
		{
			Vp9FramePeek peek;

			if (peekVp9Frame(peek, &_data[superframe.offset[ii] ], superframe.size[ii])
			&&  _predicate(peek) )
			{
				return true;
			}
		}

		return false;
	}

	inline bool peekVp9AuIsKey(const uint8_t* _data, uint32_t _size)
	{
		return anyVp9Frame(_data, _size, [](const Vp9FramePeek& _peek) { return _peek.key; });
	}

	inline bool peekVp9AuIsShown(const uint8_t* _data, uint32_t _size)
	{
		return anyVp9Frame(_data, _size, [](const Vp9FramePeek& _peek) { return _peek.show; });
	}

	inline bool isVp9SequenceDecodable(const Vp9Sequence& _seq)
	{
		return true
			&& 1  == _seq.color.subsampling_x
			&& 1  == _seq.color.subsampling_y
			&& 10 >= _seq.color.BitDepth
			&& bx::isInRange(_seq.width,  kVideoMinVp9SizeInSamples, kVideoMaxVp9SizeInSamples)
			&& bx::isInRange(_seq.height, kVideoMinVp9SizeInSamples, kVideoMaxVp9SizeInSamples)
			;
	}

	inline bool isVp9FrameDecodable(const vp9::FrameHeader& _fh, const Vp9Sequence& _seq)
	{
		return true
			&& _seq.profile        == _fh.Profile
			&& _seq.color.BitDepth == _fh.color_config.BitDepth
			&& bx::isInRange(_fh.FrameWidth,  kVideoMinVp9SizeInSamples, _seq.width)
			&& bx::isInRange(_fh.FrameHeight, kVideoMinVp9SizeInSamples, _seq.height)
			;
	}

	inline VideoPictureRect getPictureRect(const vp9::FrameHeader& _fh)
	{
		return
		{
			.x      = 0,
			.y      = 0,
			.width  = bx::alignDown(uint32_t(_fh.FrameWidth),  2),
			.height = bx::alignDown(uint32_t(_fh.FrameHeight), 2),
		};
	}

	inline uint8_t getMatrixCoefficients(const Vp9Sequence& _seq)
	{
		switch (_seq.color.color_space)
		{
		case vp9::COLOR_SPACE_BT_601:
		case vp9::COLOR_SPACE_SMPTE_170: return h273::MC_BT601;
		case vp9::COLOR_SPACE_BT_709:    return h273::MC_BT709;
		case vp9::COLOR_SPACE_SMPTE_240: return h273::MC_SMPTE240M;
		case vp9::COLOR_SPACE_BT_2020:   return h273::MC_BT2020_NCL;
		default:                         return h273::MC_UNSPECIFIED;
		}
	}

	inline void getYuvToRgb(float _result[12], const Vp9Sequence& _seq)
	{
		getYuvToRgb(
			  _result
			, getMatrixCoefficients(_seq)
			, 0 != _seq.color.color_range
			, uint8_t(_seq.color.BitDepth)
			);
	}

	inline bool peekAuIsKey(VideoCodec::Enum _codec, const uint8_t* _data, uint32_t _size)
	{
		switch (_codec)
		{
		case VideoCodec::H265: return peekH265AuIsIrap(_data, _size);
		case VideoCodec::AV1:  return peekAv1AuIsKey(_data, _size);
		case VideoCodec::VP9:  return peekVp9AuIsKey(_data, _size);
		default:               break;
		}

		return peekAuIsIdr(_data, _size);
	}

	inline bool isAv1SequenceDecodable(const av1::SequenceHeader& _seq)
	{
		return true
			&& av1::PROFILE_MAIN == _seq.seq_profile
			&& 0 == _seq.color_config.mono_chrome
			&& bx::isInRange(_seq.max_frame_width_minus_1  + 1, kVideoMinAv1SizeInSamples, kVideoMaxAv1SizeInSamples)
			&& bx::isInRange(_seq.max_frame_height_minus_1 + 1, kVideoMinAv1SizeInSamples, kVideoMaxAv1SizeInSamples)
			;
	}

	inline VideoPictureRect getPictureRect(const av1::FrameHeader& _fh)
	{
		return
		{
			.x      = 0,
			.y      = 0,
			.width  = bx::alignDown(uint32_t(_fh.UpscaledWidth), 2),
			.height = bx::alignDown(uint32_t(_fh.FrameHeight),   2),
		};
	}

	inline void getYuvToRgb(float _result[12], const av1::SequenceHeader& _seq)
	{
		const uint8_t bitDepth = uint8_t(_seq.BitDepth);

		getYuvToRgb(
			  _result
			, uint8_t(_seq.color_config.matrix_coefficients)
			, 0 != _seq.color_config.color_range
			, bitDepth
			);
	}

	struct VideoStreamDesc
	{
		VideoCodec::Enum codec;
		uint32_t         codedWidth;
		uint32_t         codedHeight;
		uint32_t         numDpbSlots;
		uint32_t         numRefs;
		VideoPictureRect picture;
		float            yuvToRgb[12];
		int32_t          profile;
		uint8_t          chroma;
		uint8_t          bitDepth;
		bool             interlaced;
		bool             filmGrain;
	};

	inline uint8_t getVideoChroma(bool _monochrome, bool _subsamplingX, bool _subsamplingY)
	{
		if (_monochrome
		|| (!_subsamplingX && _subsamplingY) )
		{
			return UINT8_MAX;
		}

		return _subsamplingY ? 0 : _subsamplingX ? 2 : 4;
	}

	inline uint8_t getVideoChroma(int32_t _chromaFormatIdc)
	{
		return getVideoChroma(0 == _chromaFormatIdc, 3 != _chromaFormatIdc, 1 == _chromaFormatIdc);
	}

	inline void getVideoStreamDesc(VideoStreamDesc& _out, const h264::SPS& _sps)
	{
		bx::memSet(&_out, 0, sizeof(VideoStreamDesc) );

		const uint32_t numRefs = uint32_t(bx::clamp(_sps.num_ref_frames, 0, 16) );

		_out.codec       = VideoCodec::H264;
		_out.codedWidth  = uint32_t(_sps.pic_width_in_mbs_minus1 + 1) * 16;
		_out.codedHeight = uint32_t(_sps.pic_height_in_map_units_minus1 + 1) * 16 * (0 != _sps.frame_mbs_only_flag ? 1 : 2);
		_out.numDpbSlots = bx::max<uint32_t>(numRefs + 1, 2);
		_out.numRefs     = numRefs;
		_out.picture     = getPictureRect(_sps);
		_out.profile     = _sps.profile_idc;
		_out.chroma      = getVideoChroma(_sps.chroma_format_idc);
		_out.bitDepth    = uint8_t(8 + bx::max(_sps.bit_depth_luma_minus8, _sps.bit_depth_chroma_minus8) );
		_out.interlaced  = 0 == _sps.frame_mbs_only_flag;
		getYuvToRgb(_out.yuvToRgb, _sps);
	}

	inline void getVideoStreamDesc(VideoStreamDesc& _out, const h265::SPS& _sps)
	{
		bx::memSet(&_out, 0, sizeof(VideoStreamDesc) );

		const uint32_t dpbSize = getH265DpbSize(_sps);

		_out.codec       = VideoCodec::H265;
		_out.codedWidth  = uint32_t(_sps.pic_width_in_luma_samples);
		_out.codedHeight = uint32_t(_sps.pic_height_in_luma_samples);
		_out.numDpbSlots = bx::clamp<uint32_t>(dpbSize + 1, 2, kVideoMaxH265DpbSlots);
		_out.numRefs     = dpbSize;
		_out.picture     = getPictureRect(_sps);
		_out.chroma      = getVideoChroma(_sps.chroma_format_idc);
		_out.bitDepth    = getH265BitDepth(_sps);
		_out.profile     = 8 < _out.bitDepth ? h265::PROFILE_IDC_MAIN_10 : h265::PROFILE_IDC_MAIN;
		getYuvToRgb(_out.yuvToRgb, _sps);
	}

	inline void getVideoStreamDesc(VideoStreamDesc& _out, const av1::SequenceHeader& _seq)
	{
		bx::memSet(&_out, 0, sizeof(VideoStreamDesc) );

		const auto& color = _seq.color_config;

		_out.codec       = VideoCodec::AV1;
		_out.codedWidth  = uint32_t(_seq.max_frame_width_minus_1  + 1);
		_out.codedHeight = uint32_t(_seq.max_frame_height_minus_1 + 1);
		_out.numDpbSlots = kVideoMaxAv1DpbSlots;
		_out.numRefs     = av1::REFS_PER_FRAME;
		_out.picture     = { .x = 0, .y = 0, .width = _out.codedWidth, .height = _out.codedHeight };
		_out.profile     = _seq.seq_profile;
		_out.chroma      = getVideoChroma(0 != color.mono_chrome, 0 != color.subsampling_x, 0 != color.subsampling_y);
		_out.bitDepth    = uint8_t(_seq.BitDepth);
		_out.filmGrain   = 0 != _seq.film_grain_params_present;
		getYuvToRgb(_out.yuvToRgb, _seq);
	}

	inline void getVideoStreamDesc(VideoStreamDesc& _out, const Vp9Sequence& _seq)
	{
		bx::memSet(&_out, 0, sizeof(VideoStreamDesc) );

		_out.codec       = VideoCodec::VP9;
		_out.codedWidth  = uint32_t(_seq.width);
		_out.codedHeight = uint32_t(_seq.height);
		_out.numDpbSlots = kVideoMaxVp9DpbSlots;
		_out.numRefs     = vp9::REFS_PER_FRAME;
		_out.picture     = { .x = 0, .y = 0, .width = _out.codedWidth, .height = _out.codedHeight };
		_out.profile     = _seq.profile;
		_out.chroma      = getVideoChroma(false, 0 != _seq.color.subsampling_x, 0 != _seq.color.subsampling_y);
		_out.bitDepth    = uint8_t(_seq.color.BitDepth);
		getYuvToRgb(_out.yuvToRgb, _seq);
	}

	inline bool peekH265Sps(const uint8_t* _data, uint32_t _size, h265::SPS& _outSps)
	{
		bool found = false;

		forEachNal(_data, _size, [&](const uint8_t* _nal, uint32_t _nalSize)
		{
			if (h265::NAL_UNIT_TYPE_SPS != getH265NalType(_nal, _nalSize)
			||  kVideoMaxH265ParameterSetSize < _nalSize
			||  0 != getH265LayerId(_nal) )
			{
				return true;
			}

			uint8_t rbsp[kVideoMaxH265ParameterSetSize];
			const uint32_t rbspSize = stripEmulationPrevention(rbsp, _nal, _nalSize);

			h265::Bitstream bs;
			bs.init(rbsp, rbspSize);

			h265::NALHeader nal = {};

			if (h265::read_nal_header(&nal, &bs) )
			{
				_outSps = {};
				h265::read_sps(&_outSps, &bs);
				found = isH265SpsDecodable(_outSps);
			}

			return !found;
		});

		return found;
	}

	inline bool peekVideoStreamDesc(VideoStreamDesc& _out, VideoCodec::Enum _codec, const uint8_t* _data, uint32_t _size)
	{
		switch (_codec)
		{
		case VideoCodec::H264:
			{
				h264::SPS sps = {};

				if (peekH264Sps(_data, _size, sps)
				&&  isSpsInRange(sps) )
				{
					getVideoStreamDesc(_out, sps);
					return true;
				}
			}
			break;

		case VideoCodec::H265:
			{
				h265::SPS sps;

				if (peekH265Sps(_data, _size, sps) )
				{
					getVideoStreamDesc(_out, sps);
					return true;
				}
			}
			break;

		case VideoCodec::AV1:
			{
				av1::SequenceHeader seq = {};

				if (peekAv1SequenceHeader(_data, _size, seq) )
				{
					getVideoStreamDesc(_out, seq);
					return true;
				}
			}
			break;

		case VideoCodec::VP9:
			{
				Vp9Sequence seq;

				if (peekVp9Sequence(_data, _size, seq) )
				{
					getVideoStreamDesc(_out, seq);
					return true;
				}
			}
			break;

		default:
			break;
		}

		return false;
	}

	inline bool nextAv1Frame(Av1Frame& _out, Av1Stream& _stream, const uint8_t* _data, uint32_t _size, uint32_t& _offset)
	{
		bool    header   = false;
		int32_t nextTile = 0;

		while (_offset < _size)
		{
			av1::OBUHeader obu;

			if (!av1::read_obu_header(&obu, &_data[_offset], _size - _offset) )
			{
				_offset = _size;
				break;
			}

			const uint32_t obuOffset     = _offset;
			const uint32_t payloadOffset = obuOffset + obu.header_size;

			_offset = payloadOffset + obu.payload_size;

			if (av1::OBU_TYPE_SEQUENCE_HEADER == obu.type)
			{
				if (header)
				{
					av1::invalidate_references(&_stream.refs, &_out.fh);
					header = false;
				}

				parseAv1SequenceHeader(_stream, &_data[payloadOffset], obu.payload_size);
				continue;
			}

			if (!_stream.seqValid
			||  !av1::is_in_operating_point(&obu, _stream.seq.operating_point_idc[0]) )
			{
				continue;
			}

			av1::Bitstream bs;
			bs.init(&_data[payloadOffset], obu.payload_size);

			const bool frame = av1::OBU_TYPE_FRAME == obu.type;

			if (frame
			|| (!header && av1::OBU_TYPE_FRAME_HEADER == obu.type) )
			{
				if (header)
				{
					av1::invalidate_references(&_stream.refs, &_out.fh);
				}

				header = av1::read_frame_header(&_out.fh, &_stream.seq, &_stream.refs, &obu, &bs);

				if (!header)
				{
					av1::invalidate_references(&_stream.refs, &_out.fh);
					continue;
				}

				_out.begin    = obuOffset;
				_out.end      = _offset;
				_out.numTiles = 0;
				nextTile      = 0;

				if (0 != _out.fh.show_existing_frame)
				{
					return true;
				}

				_out.numTiles = uint32_t(_out.fh.tile_info.TileCols*_out.fh.tile_info.TileRows);

				bs.byte_alignment();
			}

			if (header
			&& (frame || av1::OBU_TYPE_TILE_GROUP == obu.type) )
			{
				av1::TileGroup tg;

				if (!av1::read_tile_group(&tg, _out.tiles, kVideoMaxAv1Tiles, &_out.fh, &bs)
				||  nextTile != tg.tg_start)
				{
					av1::invalidate_references(&_stream.refs, &_out.fh);
					header = false;
					continue;
				}

				for (int32_t ii = tg.tg_start; ii <= tg.tg_end; ++ii)
				{
					_out.tiles[ii].offset += payloadOffset;
				}

				_out.end = _offset;
				nextTile = tg.tg_end + 1;

				if (uint32_t(nextTile) == _out.numTiles)
				{
					return true;
				}
			}
		}

		if (header)
		{
			av1::invalidate_references(&_stream.refs, &_out.fh);
		}

		return false;
	}

	inline void invalidateFrameReferences(Av1Stream& _stream, const av1::FrameHeader& _fh)
	{
		av1::invalidate_references(&_stream.refs, &_fh);
	}

	inline void invalidateFrameReferences(Vp9Stream& _stream, const vp9::FrameHeader& _fh)
	{
		BX_UNUSED(_fh);
		resetVp9References(_stream);
	}

	template <typename StreamT, typename FrameT, typename NextFn, typename DecodeFn, typename ShowFn>
	inline void decodeFrames(StreamT& _stream, FrameT& _frame, uint32_t& _currentSlot, NextFn _next, DecodeFn _decode, ShowFn _show)
	{
		while (_next(_frame) )
		{
			const auto& fh = _frame.fh;

			if (0 != fh.show_existing_frame)
			{
				_currentSlot = _stream.slots[fh.frame_to_show_map_idx];
			}

			if (!_decode(_frame) )
			{
				invalidateFrameReferences(_stream, fh);
				continue;
			}

			updateFrameReferences(_stream, fh, _currentSlot);

			if (0 != fh.show_frame
			||  0 != fh.show_existing_frame)
			{
				_show(getPictureRect(fh) );
			}
		}
	}

	template <typename DecodeFn, typename ShowFn>
	inline void decodeAccessUnit(Av1Stream& _stream, Av1Frame& _frame, const uint8_t* _data, uint32_t _size, uint32_t& _currentSlot, DecodeFn _decode, ShowFn _show)
	{
		uint32_t offset = 0;

		decodeFrames(_stream, _frame, _currentSlot
			, [&](Av1Frame& _out) { return nextAv1Frame(_out, _stream, _data, _size, offset); }
			, _decode
			, _show
			);
	}

	template <typename DecodeFn, typename ShowFn>
	inline void decodeAccessUnit(Vp9Stream& _stream, Vp9Frame& _frame, const uint8_t* _data, uint32_t _size, uint32_t& _currentSlot, DecodeFn _decode, ShowFn _show)
	{
		vp9::Superframe superframe;
		vp9::read_superframe(&superframe, _data, _size);

		uint32_t index = 0;

		decodeFrames(_stream, _frame, _currentSlot
			, [&](Vp9Frame& _out) { return nextVp9Frame(_out, _stream, _data, superframe, index); }
			, _decode
			, _show
			);
	}

	template <typename StreamT>
	inline uint32_t pickFreeDpbSlot(const StreamT& _stream, uint32_t _nextSlot, uint32_t _numSlots)
	{
		uint32_t used = 0;

		for (uint32_t ii = 0; ii < BX_COUNTOF(_stream.slots); ++ii)
		{
			used |= 0 != _stream.refs.valid[ii] ? 1u<<_stream.slots[ii] : 0u;
		}

		for (uint32_t ii = 0; ii < _numSlots; ++ii)
		{
			const uint32_t slot = (_nextSlot + ii) % _numSlots;

			if (0 == (used & (1u<<slot) ) )
			{
				return slot;
			}
		}

		return UINT32_MAX;
	}

	struct PendingAU
	{
		BX_CLASS(PendingAU, TRIVIALLY_RELOCATABLE);

		bx::ArrayT<uint8_t> data{g_allocatorHandle};
		int64_t             ptsUs;
		int32_t             gopId;
		bool                isIdr;

		void swap(PendingAU& _other)
		{
			bx::ArrayT<uint8_t> tmp(bx::move(data) );
			data = bx::move(_other.data);
			_other.data = bx::move(tmp);
			int64_t tmpPts = ptsUs; ptsUs = _other.ptsUs; _other.ptsUs = tmpPts;
			int32_t tmpGop = gopId; gopId = _other.gopId; _other.gopId = tmpGop;
			bool    tmpIdr = isIdr; isIdr = _other.isIdr; _other.isIdr = tmpIdr;
		}
	};

	class AuCache
	{
	public:
		AuCache()
			: m_head(0)
			, m_softCapBytes(0)
			, m_totalBytes(0)
			, m_currentGopId(-1)
			, m_minPts(INT64_MAX)
			, m_maxPts(INT64_MIN)
			, m_retain(false)
			, m_seenAnyIdr(false)
		{
		}

		void configure(uint32_t _softCapBytes, bool _retain)
		{
			m_softCapBytes = _softCapBytes;
			m_retain       = _retain;
		}

		void enqueue(const uint8_t* _bitstream, uint32_t _size, int64_t _ptsUs, bool _isIdr)
		{
			if (_isIdr)
			{
				++m_currentGopId;
				m_seenAnyIdr = true;
			}

			m_items.add(bx::Emplace);

			PendingAU& au = m_items[m_items.getCount()-1];
			au.data.setCount(_size, bx::InitNone);

			bx::memCopy(au.data.getPtr(), _bitstream, _size);

			au.ptsUs = _ptsUs;
			au.gopId = m_currentGopId;
			au.isIdr = _isIdr;

			m_totalBytes += _size;

			m_minPts = bx::min(m_minPts, _ptsUs);
			m_maxPts = bx::max(m_maxPts, _ptsUs);
		}

		bool empty() const
		{
			return m_head >= m_items.getCount();
		}

		const PendingAU& front() const
		{
			return m_items[m_head];
		}

		void pop()
		{
			++m_head;
		}

		void compact()
		{
			if (m_retain)
			{
				return;
			}

			dropOverSoftCap();

			if (m_head == m_items.getCount() && m_head > 0)
			{
				m_items.clear();
				m_head        = 0;
				m_totalBytes  = 0;
				m_minPts      = INT64_MAX;
				m_maxPts      = INT64_MIN;
				return;
			}

			if (m_head > 64)
			{
				size_t freedBytes = 0;

				for (uint32_t ii = 0; ii < m_head; ++ii)
				{
					freedBytes += m_items[ii].data.getCount();
				}

				m_items.remove(0, bx::kOrdered, m_head);
				m_head = 0;
				m_totalBytes -= uint32_t(freedBytes);
			}
		}

		void dropOverSoftCap()
		{
			if (0 == m_softCapBytes)
			{
				return;
			}

			size_t pendingBytes = 0;

			for (uint32_t ii = m_head, num = m_items.getCount(); ii < num; ++ii)
			{
				pendingBytes += m_items[ii].data.getCount();
			}

			while (pendingBytes > m_softCapBytes)
			{
				uint32_t nextIdr = m_head + 1;

				while (nextIdr < m_items.getCount()
				&&     !m_items[nextIdr].isIdr)
				{
					++nextIdr;
				}

				if (nextIdr >= m_items.getCount() )
				{
					break;
				}

				for (uint32_t ii = m_head; ii < nextIdr; ++ii)
				{
					pendingBytes -= m_items[ii].data.getCount();
				}

				m_head = nextIdr;
			}
		}

		void clear()
		{
			m_items.clear();
			m_head = 0;
			m_totalBytes = 0;
			m_minPts = INT64_MAX;
			m_maxPts = INT64_MIN;
			m_currentGopId = -1;
			m_seenAnyIdr   = false;
		}

		uint32_t size() const
		{
			return m_items.getCount();
		}

		const PendingAU& at(uint32_t _idx) const
		{
			return m_items[_idx];
		}

		int32_t findRunHeadForPts(int64_t _ptsUs) const
		{
			int32_t best = -1;
			for (uint32_t ii = 0, num = m_items.getCount(); ii < num; ++ii)
			{
				if (m_items[ii].isIdr
				&&  m_items[ii].ptsUs <= _ptsUs)
				{
					best = int32_t(ii);
				}
			}

			return best;
		}

		void rewindTo(uint32_t _idx)
		{
			m_head = _idx;
		}

		uint32_t readCursor() const
		{
			return m_head;
		}

		bool isRetaining() const { return m_retain; }
		bool hasIdr()    const   { return m_seenAnyIdr; }
		int64_t minPts() const   { return m_minPts; }
		int64_t maxPts() const   { return m_maxPts; }

	private:
		bx::ArrayT<PendingAU>  m_items{g_allocatorHandle};
		uint32_t               m_head;
		uint32_t               m_softCapBytes;
		uint32_t               m_totalBytes;
		int32_t                m_currentGopId;
		int64_t                m_minPts;
		int64_t                m_maxPts;
		bool                   m_retain;
		bool                   m_seenAnyIdr;
	};

	typedef AuCache AuQueue;

	inline int64_t applyLoopWrap(int64_t _ptsUs, int64_t _minPts, int64_t _maxPts, uint32_t _numAus)
	{
		if (_minPts >= _maxPts
		||  _ptsUs  <= _maxPts
		||  2 > _numAus)
		{
			return _ptsUs;
		}

		const int64_t duration = (_maxPts - _minPts) / int64_t(_numAus - 1);
		const int64_t span     = _maxPts - _minPts + duration;
		const int64_t wrapped = ( (_ptsUs - _minPts) % span) + _minPts;
		return wrapped;
	}

	template <typename ReorderEntryT>
	inline bool reorderPoolCovers(
		  const AuCache&       _cache
		, const ReorderEntryT* _pool
		, uint32_t             _count
		, int64_t              _ptsUs
		)
	{
		int64_t targetPts = INT64_MIN;

		for (uint32_t ii = 0; ii < _cache.size(); ++ii)
		{
			const int64_t pts = _cache.at(ii).ptsUs;

			if (pts <= _ptsUs
			&&  pts >  targetPts)
			{
				targetPts = pts;
			}
		}

		if (INT64_MIN == targetPts)
		{
			return true;
		}

		for (uint32_t ii = 0; ii < _count; ++ii)
		{
			if (-1 != _pool[ii].displayOrder
			&&  targetPts == _pool[ii].ptsUs)
			{
				return true;
			}
		}

		return false;
	}

	template <typename ReorderEntryT>
	inline bool hasReorderSpace(const ReorderEntryT* _pool, uint32_t _count)
	{
		for (uint32_t ii = 0; ii < _count; ++ii)
		{
			if (-1 == _pool[ii].displayOrder)
			{
				return true;
			}
		}

		return false;
	}

	template <typename ReorderEntryT>
	inline void releaseReorderBefore(ReorderEntryT* _pool, uint32_t _count, int64_t _ptsUs)
	{
		for (uint32_t ii = 0; ii < _count; ++ii)
		{
			if (-1 != _pool[ii].displayOrder
			&&  _pool[ii].ptsUs < _ptsUs)
			{
				_pool[ii].displayOrder = -1;
			}
		}
	}

	template <typename ReorderEntryT, typename ResetFn, typename DecodeOneFn>
	inline bool faultInFromCache(
		  AuCache&       _cache
		, int64_t        _ptsUs
		, ResetFn        _reset
		, DecodeOneFn    _decodeOne
		, ReorderEntryT* _pool
		, uint32_t       _count
		)
	{
		if (!_cache.isRetaining()
		||  !_cache.hasIdr() )
		{
			return false;
		}

		const int32_t idx = _cache.findRunHeadForPts(_ptsUs);

		if (idx < 0)
		{
			return false;
		}

		_reset();
		_cache.rewindTo(uint32_t(idx) );

		int64_t bestPts = INT64_MIN;

		while (!_cache.empty()
		&&     hasReorderSpace(_pool, _count) )
		{
			const PendingAU& au = _cache.front();
			const int64_t    pts = au.ptsUs;

			_decodeOne(au.data.getPtr(), au.data.getCount(), pts);
			_cache.pop();

			if (pts <= _ptsUs
			&&  pts >  bestPts)
			{
				bestPts = pts;
				releaseReorderBefore(_pool, _count, bestPts);
			}
		}

		return true;
	}

	template <typename ReorderEntryT>
	inline uint32_t pickReorderSlotOrEvictOldest(const ReorderEntryT* _pool, uint32_t _count)
	{
		for (uint32_t ii = 0; ii < _count; ++ii)
		{
			if (-1 == _pool[ii].displayOrder)
			{
				return ii;
			}
		}

		uint32_t evict = 0;

		for (uint32_t ii = 1; ii < _count; ++ii)
		{
			if (_pool[ii].ptsUs < _pool[evict].ptsUs)
			{
				evict = ii;
			}
		}

		return evict;
	}

	template <typename ReorderEntryT>
	inline uint32_t pickReorderSlot(ReorderEntryT* _pool, uint32_t _count, int32_t& _displayOrderNext, int64_t _ptsUs)
	{
		const uint32_t slot = pickReorderSlotOrEvictOldest(_pool, _count);
		_pool[slot].displayOrder = _displayOrderNext++;
		_pool[slot].ptsUs        = _ptsUs;

		return slot;
	}

	template <typename ReorderEntryT, typename DispatchFn>
	inline void pickDisplaySlotForTime(
		  int64_t        _presentationTimeUs
		, ReorderEntryT* _pool
		, uint32_t       _poolCount
		, int32_t&       _displayedSlot
		, int32_t&       _prevDisplayedSlot
		, bool           _streamDrained
		, DispatchFn     _dispatch
		)
	{
		int32_t minSlot  = -1;
		int64_t minPts   = INT64_MAX;
		int64_t maxPts   = INT64_MIN;

		for (uint32_t ii = 0; ii < _poolCount; ++ii)
		{
			if (-1 != _pool[ii].displayOrder)
			{
				if (_pool[ii].ptsUs < minPts)
				{
					minPts  = _pool[ii].ptsUs;
					minSlot = int32_t(ii);
				}

				maxPts = bx::max(maxPts, _pool[ii].ptsUs);
			}
		}

		if (-1 == minSlot)
		{
			return;
		}

		int32_t pickSlot = -1;
		int64_t pickPts  = INT64_MIN;

		for (uint32_t ii = 0; ii < _poolCount; ++ii)
		{
			const int64_t pts = _pool[ii].ptsUs;

			if (-1 != _pool[ii].displayOrder
			&&  pts >  pickPts
			&&  pts <= _presentationTimeUs
			&& (pts <  maxPts || _streamDrained) )
			{
				pickPts  = pts;
				pickSlot = int32_t(ii);
			}
		}

		if (-1 == pickSlot)
		{
			if (-1 != _displayedSlot
			|| (minPts == maxPts && !_streamDrained) )
			{
				return;
			}

			pickPts  = minPts;
			pickSlot = minSlot;
		}

		if (pickSlot == _displayedSlot)
		{
			return;
		}

		for (uint32_t ii = 0; ii < _poolCount; ++ii)
		{
			if (int32_t(ii) != _displayedSlot
			&&  -1 != _pool[ii].displayOrder
			&&  _pool[ii].ptsUs < pickPts)
			{
				_pool[ii].displayOrder = -1;
			}
		}

		_prevDisplayedSlot = _displayedSlot;
		_displayedSlot     = pickSlot;
		_dispatch(uint32_t(_displayedSlot) );
	}
}

#endif // BGFX_VIDEO_H_HEADER_GUARD
