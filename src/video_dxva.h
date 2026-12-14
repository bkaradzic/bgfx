/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_VIDEO_DXVA_H_HEADER_GUARD
#define BGFX_VIDEO_DXVA_H_HEADER_GUARD

#include "video.h"
#include <dxva.h>

namespace bgfx
{
	static constexpr uint32_t kDxvaBitstreamPadding = 128;

	struct DxvaH264Picture
	{
		DXVA_PicParams_H264 pp;
		DXVA_Qmatrix_H264   qm;
		uint8_t             refSlots[h264::MAX_NUM_REF_FRAMES];
		uint32_t            numRefs;
	};

	inline void fillDxvaH264Picture(
		  DxvaH264Picture& _out
		, const h264::SPS& _sps
		, const h264::PPS& _pps
		, const H264Picture& _pic
		, const H264Dpb& _dpb
		, uint32_t _statusReportFeedback
		)
	{
		const h264::SliceHeader& sh = _pic.sh;
		const uint8_t fields = getH264Fields(sh);

		bx::memSet(&_out, 0, sizeof(_out) );

		DXVA_PicParams_H264& pp = _out.pp;
		pp.wFrameWidthInMbsMinus1                 = USHORT(_sps.pic_width_in_mbs_minus1);
		pp.wFrameHeightInMbsMinus1                = USHORT( (_sps.pic_height_in_map_units_minus1 + 1) * (0 != _sps.frame_mbs_only_flag ? 1 : 2) - 1);
		pp.CurrPic.Index7Bits                     = UCHAR(_dpb.current.slot);
		pp.CurrPic.AssociatedFlag                 = H264Field::Bottom == fields ? 1 : 0;
		pp.num_ref_frames                         = UCHAR(_sps.num_ref_frames);
		pp.field_pic_flag                         = USHORT(sh.field_pic_flag);
		pp.MbaffFrameFlag                         = 0 != _sps.mb_adaptive_frame_field_flag && 0 == sh.field_pic_flag ? 1 : 0;
		pp.residual_colour_transform_flag         = USHORT(_sps.separate_colour_plane_flag);
		pp.chroma_format_idc                      = 1;
		pp.RefPicFlag                             = 0 != _pic.nal.idc ? 1 : 0;
		pp.constrained_intra_pred_flag            = USHORT(_pps.constrained_intra_pred_flag);
		pp.weighted_pred_flag                     = USHORT(_pps.weighted_pred_flag);
		pp.weighted_bipred_idc                    = USHORT(_pps.weighted_bipred_idc);
		pp.MbsConsecutiveFlag                     = 1;
		pp.frame_mbs_only_flag                    = USHORT(_sps.frame_mbs_only_flag);
		pp.transform_8x8_mode_flag                = USHORT(_pps.transform_8x8_mode_flag);
		pp.MinLumaBipredSize8x8Flag               = _sps.level_idc >= h264::LEVEL_IDC_3_1 ? 1 : 0;
		pp.IntraPicFlag                           = _pic.isIdr ? 1 : 0;
		pp.bit_depth_luma_minus8                  = UCHAR(_sps.bit_depth_luma_minus8);
		pp.bit_depth_chroma_minus8                = UCHAR(_sps.bit_depth_chroma_minus8);
		pp.Reserved16Bits                         = 3;
		pp.StatusReportFeedbackNumber             = _statusReportFeedback;
		pp.CurrFieldOrderCnt[0]                   = 0 != (fields & H264Field::Top)    ? _dpb.current.poc[0] : 0;
		pp.CurrFieldOrderCnt[1]                   = 0 != (fields & H264Field::Bottom) ? _dpb.current.poc[1] : 0;
		pp.pic_init_qs_minus26                    = CHAR(_pps.pic_init_qs_minus26);
		pp.chroma_qp_index_offset                 = CHAR(_pps.chroma_qp_index_offset);
		pp.second_chroma_qp_index_offset          = CHAR(_pps.second_chroma_qp_index_offset);
		pp.ContinuationFlag                       = 1;
		pp.pic_init_qp_minus26                    = CHAR(_pps.pic_init_qp_minus26);
		pp.num_ref_idx_l0_active_minus1           = UCHAR(_pps.num_ref_idx_l0_active_minus1);
		pp.num_ref_idx_l1_active_minus1           = UCHAR(_pps.num_ref_idx_l1_active_minus1);
		pp.frame_num                              = USHORT(sh.frame_num);
		pp.log2_max_frame_num_minus4              = UCHAR(_sps.log2_max_frame_num_minus4);
		pp.pic_order_cnt_type                     = UCHAR(_sps.pic_order_cnt_type);
		pp.log2_max_pic_order_cnt_lsb_minus4      = UCHAR(_sps.log2_max_pic_order_cnt_lsb_minus4);
		pp.delta_pic_order_always_zero_flag       = UCHAR(_sps.delta_pic_order_always_zero_flag);
		pp.direct_8x8_inference_flag              = UCHAR(_sps.direct_8x8_inference_flag);
		pp.entropy_coding_mode_flag               = UCHAR(_pps.entropy_coding_mode_flag);
		pp.pic_order_present_flag                 = UCHAR(_pps.pic_order_present_flag);
		pp.num_slice_groups_minus1                = UCHAR(_pps.num_slice_groups_minus1);
		pp.slice_group_map_type                   = UCHAR(_pps.slice_group_map_type);
		pp.deblocking_filter_control_present_flag = UCHAR(_pps.deblocking_filter_control_present_flag);
		pp.redundant_pic_cnt_present_flag         = UCHAR(_pps.redundant_pic_cnt_present_flag);
		pp.slice_group_change_rate_minus1         = USHORT(_pps.slice_group_change_rate_minus1);

		bx::memSet(pp.RefFrameList, 0xff, sizeof(pp.RefFrameList) );

		for (uint32_t ii = 0; ii < _dpb.numRefs; ++ii)
		{
			const H264Reference& ref = _dpb.refs[ii];
			const uint32_t marked = ref.shortTerm | ref.longTerm;

			pp.RefFrameList[ii].Index7Bits     = UCHAR(ref.slot);
			pp.RefFrameList[ii].AssociatedFlag = 0 != ref.longTerm ? 1 : 0;
			pp.FieldOrderCntList[ii][0]        = ref.poc[0];
			pp.FieldOrderCntList[ii][1]        = ref.poc[1];
			pp.FrameNumList[ii]                = USHORT(0 != ref.longTerm ? ref.longTermFrameIdx : ref.frameNum);
			pp.UsedForReferenceFlags          |= marked << (ii * 2);
			pp.NonExistingFrameFlags          |= USHORT( (ref.nonExisting ? 1 : 0) << ii);

			if (ref.slot != _dpb.current.slot)
			{
				_out.refSlots[_out.numRefs++] = ref.slot;
			}
		}

		if (0 != _sps.seq_scaling_matrix_present_flag
		||  0 != _pps.pic_scaling_matrix_present_flag)
		{
			buildEffectiveScalingLists(_sps, _pps, _out.qm.bScalingLists4x4, _out.qm.bScalingLists8x8);
		}
		else
		{
			bx::memSet(&_out.qm, 16, sizeof(_out.qm) );
		}
	}

	struct DxvaHevcPicture
	{
		DXVA_PicParams_HEVC pp;
		DXVA_Qmatrix_HEVC   qm;
		bool                hasQm;
		uint8_t             refSlots[kVideoMaxH265DpbSlots];
		uint32_t            numRefs;
	};

	inline void fillDxvaHevcPicture(
		  DxvaHevcPicture& _out
		, const h265::SPS& _sps
		, const h265::PPS& _pps
		, const H265Picture& _pic
		, int32_t _poc
		, uint32_t _currentSlot
		, const H265Dpb& _dpb
		, uint32_t _numSlots
		, const H265RefPicSet& _rps
		, uint32_t _statusReportFeedback
		)
	{
		const h265::SliceHeader& sh = _pic.sh;
		const h265::NAL_UNIT_TYPE type = _pic.nal.type;
		const bool irap = h265::is_irap(type);
		const int32_t minCbLog2 = _sps.log2_min_luma_coding_block_size_minus3 + 3;

		bx::memSet(&_out, 0, sizeof(_out) );

		DXVA_PicParams_HEVC& pp = _out.pp;
		pp.PicWidthInMinCbsY                            = USHORT(_sps.pic_width_in_luma_samples  >> minCbLog2);
		pp.PicHeightInMinCbsY                           = USHORT(_sps.pic_height_in_luma_samples >> minCbLog2);
		pp.chroma_format_idc                            = USHORT(_sps.chroma_format_idc);
		pp.separate_colour_plane_flag                   = USHORT(_sps.separate_colour_plane_flag);
		pp.bit_depth_luma_minus8                        = USHORT(_sps.bit_depth_luma_minus8);
		pp.bit_depth_chroma_minus8                      = USHORT(_sps.bit_depth_chroma_minus8);
		pp.log2_max_pic_order_cnt_lsb_minus4            = USHORT(_sps.log2_max_pic_order_cnt_lsb_minus4);
		pp.CurrPic.Index7Bits                           = UCHAR(_currentSlot);
		pp.sps_max_dec_pic_buffering_minus1             = UCHAR(getH265DpbSize(_sps) - 1);
		pp.log2_min_luma_coding_block_size_minus3       = UCHAR(_sps.log2_min_luma_coding_block_size_minus3);
		pp.log2_diff_max_min_luma_coding_block_size     = UCHAR(_sps.log2_diff_max_min_luma_coding_block_size);
		pp.log2_min_transform_block_size_minus2         = UCHAR(_sps.log2_min_luma_transform_block_size_minus2);
		pp.log2_diff_max_min_transform_block_size       = UCHAR(_sps.log2_diff_max_min_luma_transform_block_size);
		pp.max_transform_hierarchy_depth_inter          = UCHAR(_sps.max_transform_hierarchy_depth_inter);
		pp.max_transform_hierarchy_depth_intra          = UCHAR(_sps.max_transform_hierarchy_depth_intra);
		pp.num_short_term_ref_pic_sets                  = UCHAR(_sps.num_short_term_ref_pic_sets);
		pp.num_long_term_ref_pics_sps                   = UCHAR(_sps.num_long_term_ref_pics_sps);
		pp.num_ref_idx_l0_default_active_minus1         = UCHAR(_pps.num_ref_idx_l0_default_active_minus1);
		pp.num_ref_idx_l1_default_active_minus1         = UCHAR(_pps.num_ref_idx_l1_default_active_minus1);
		pp.init_qp_minus26                              = CHAR(_pps.init_qp_minus26);

		if (0 == sh.short_term_ref_pic_set_sps_flag)
		{
			pp.ucNumDeltaPocsOfRefRpsIdx                = UCHAR(sh.NumDeltaPocsOfRefRpsIdx);
			pp.wNumBitsForShortTermRPSInSlice           = USHORT(sh.NumBitsForShortTermRefPicSetInSlice);
		}

		pp.scaling_list_enabled_flag                    = UINT32(_sps.scaling_list_enabled_flag);
		pp.amp_enabled_flag                             = UINT32(_sps.amp_enabled_flag);
		pp.sample_adaptive_offset_enabled_flag          = UINT32(_sps.sample_adaptive_offset_enabled_flag);
		pp.pcm_enabled_flag                             = UINT32(_sps.pcm_enabled_flag);

		if (0 != _sps.pcm_enabled_flag)
		{
			pp.pcm_sample_bit_depth_luma_minus1             = UINT32(_sps.pcm_sample_bit_depth_luma_minus1);
			pp.pcm_sample_bit_depth_chroma_minus1           = UINT32(_sps.pcm_sample_bit_depth_chroma_minus1);
			pp.log2_min_pcm_luma_coding_block_size_minus3   = UINT32(_sps.log2_min_pcm_luma_coding_block_size_minus3);
			pp.log2_diff_max_min_pcm_luma_coding_block_size = UINT32(_sps.log2_diff_max_min_pcm_luma_coding_block_size);
			pp.pcm_loop_filter_disabled_flag                = UINT32(_sps.pcm_loop_filter_disabled_flag);
		}

		pp.long_term_ref_pics_present_flag              = UINT32(_sps.long_term_ref_pics_present_flag);
		pp.sps_temporal_mvp_enabled_flag                = UINT32(_sps.sps_temporal_mvp_enabled_flag);
		pp.strong_intra_smoothing_enabled_flag          = UINT32(_sps.strong_intra_smoothing_enabled_flag);
		pp.dependent_slice_segments_enabled_flag        = UINT32(_pps.dependent_slice_segments_enabled_flag);
		pp.output_flag_present_flag                     = UINT32(_pps.output_flag_present_flag);
		pp.num_extra_slice_header_bits                  = UINT32(_pps.num_extra_slice_header_bits);
		pp.sign_data_hiding_enabled_flag                = UINT32(_pps.sign_data_hiding_enabled_flag);
		pp.cabac_init_present_flag                      = UINT32(_pps.cabac_init_present_flag);

		pp.constrained_intra_pred_flag                  = UINT32(_pps.constrained_intra_pred_flag);
		pp.transform_skip_enabled_flag                  = UINT32(_pps.transform_skip_enabled_flag);
		pp.cu_qp_delta_enabled_flag                     = UINT32(_pps.cu_qp_delta_enabled_flag);
		pp.pps_slice_chroma_qp_offsets_present_flag     = UINT32(_pps.pps_slice_chroma_qp_offsets_present_flag);
		pp.weighted_pred_flag                           = UINT32(_pps.weighted_pred_flag);
		pp.weighted_bipred_flag                         = UINT32(_pps.weighted_bipred_flag);
		pp.transquant_bypass_enabled_flag               = UINT32(_pps.transquant_bypass_enabled_flag);
		pp.tiles_enabled_flag                           = UINT32(_pps.tiles_enabled_flag);
		pp.entropy_coding_sync_enabled_flag             = UINT32(_pps.entropy_coding_sync_enabled_flag);
		pp.uniform_spacing_flag                         = UINT32(_pps.uniform_spacing_flag);
		pp.loop_filter_across_tiles_enabled_flag        = UINT32(0 != _pps.tiles_enabled_flag ? _pps.loop_filter_across_tiles_enabled_flag : 0);
		pp.pps_loop_filter_across_slices_enabled_flag   = UINT32(_pps.pps_loop_filter_across_slices_enabled_flag);
		pp.deblocking_filter_override_enabled_flag      = UINT32(_pps.deblocking_filter_override_enabled_flag);
		pp.pps_deblocking_filter_disabled_flag          = UINT32(_pps.pps_deblocking_filter_disabled_flag);
		pp.lists_modification_present_flag              = UINT32(_pps.lists_modification_present_flag);
		pp.slice_segment_header_extension_present_flag  = UINT32(_pps.slice_segment_header_extension_present_flag);
		pp.IrapPicFlag                                  = irap ? 1 : 0;
		pp.IdrPicFlag                                   = h265::is_idr(type) ? 1 : 0;
		pp.IntraPicFlag                                 = irap ? 1 : 0;

		pp.pps_cb_qp_offset                             = CHAR(_pps.pps_cb_qp_offset);
		pp.pps_cr_qp_offset                             = CHAR(_pps.pps_cr_qp_offset);

		if (0 != _pps.tiles_enabled_flag)
		{
			pp.num_tile_columns_minus1 = UCHAR(_pps.num_tile_columns_minus1);
			pp.num_tile_rows_minus1    = UCHAR(_pps.num_tile_rows_minus1);

			if (0 == _pps.uniform_spacing_flag)
			{
				for (int32_t ii = 0; ii < _pps.num_tile_columns_minus1; ++ii)
				{
					pp.column_width_minus1[ii] = USHORT(_pps.column_width_minus1[ii]);
				}

				for (int32_t ii = 0; ii < _pps.num_tile_rows_minus1; ++ii)
				{
					pp.row_height_minus1[ii] = USHORT(_pps.row_height_minus1[ii]);
				}
			}
		}

		pp.diff_cu_qp_delta_depth                       = UCHAR(_pps.diff_cu_qp_delta_depth);
		pp.pps_beta_offset_div2                         = CHAR(_pps.pps_beta_offset_div2);
		pp.pps_tc_offset_div2                           = CHAR(_pps.pps_tc_offset_div2);
		pp.log2_parallel_merge_level_minus2             = UCHAR(_pps.log2_parallel_merge_level_minus2);
		pp.CurrPicOrderCntVal                           = _poc;

		uint8_t refIndex[kVideoMaxH265DpbSlots];

		bx::memSet(pp.RefPicList, 0xff, sizeof(pp.RefPicList) );
		bx::memSet(pp.RefPicSetStCurrBefore, 0xff, sizeof(pp.RefPicSetStCurrBefore) );
		bx::memSet(pp.RefPicSetStCurrAfter,  0xff, sizeof(pp.RefPicSetStCurrAfter) );
		bx::memSet(pp.RefPicSetLtCurr,       0xff, sizeof(pp.RefPicSetLtCurr) );

		for (uint32_t ii = 0; ii < _numSlots; ++ii)
		{
			if (H265Dpb::Unused != _dpb.marking[ii]
			&&  _out.numRefs < BX_COUNTOF(pp.RefPicList) )
			{
				pp.RefPicList[_out.numRefs].Index7Bits     = UCHAR(ii);
				pp.RefPicList[_out.numRefs].AssociatedFlag = H265Dpb::LongTerm == _dpb.marking[ii] ? 1 : 0;
				pp.PicOrderCntValList[_out.numRefs]        = _dpb.poc[ii];
				refIndex[ii]                    = uint8_t(_out.numRefs);
				_out.refSlots[_out.numRefs]     = uint8_t(ii);
				++_out.numRefs;
			}
		}

		for (uint32_t ii = 0, num = bx::min<uint32_t>(_rps.numStCurrBefore, 8); ii < num; ++ii)
		{
			pp.RefPicSetStCurrBefore[ii] = refIndex[_rps.stCurrBefore[ii] ];
		}

		for (uint32_t ii = 0, num = bx::min<uint32_t>(_rps.numStCurrAfter, 8); ii < num; ++ii)
		{
			pp.RefPicSetStCurrAfter[ii] = refIndex[_rps.stCurrAfter[ii] ];
		}

		for (uint32_t ii = 0, num = bx::min<uint32_t>(_rps.numLtCurr, 8); ii < num; ++ii)
		{
			pp.RefPicSetLtCurr[ii] = refIndex[_rps.ltCurr[ii] ];
		}

		pp.StatusReportFeedbackNumber = _statusReportFeedback;

		_out.hasQm = 0 != _sps.scaling_list_enabled_flag;

		if (_out.hasQm)
		{
			const h265::ScalingList& sl = 0 != _pps.pps_scaling_list_data_present_flag
				? _pps.scaling_list
				: _sps.scaling_list
				;

			DXVA_Qmatrix_HEVC& qm = _out.qm;

			for (uint32_t ii = 0; ii < 6; ++ii)
			{
				bx::memCopy(qm.ucScalingLists0[ii], sl.ScalingList[0][ii], 16);
				bx::memCopy(qm.ucScalingLists1[ii], sl.ScalingList[1][ii], 64);
				bx::memCopy(qm.ucScalingLists2[ii], sl.ScalingList[2][ii], 64);
				qm.ucScalingListDCCoefSizeID2[ii] = UCHAR(sl.scaling_list_dc_coef[0][ii]);
			}

			for (uint32_t ii = 0; ii < 2; ++ii)
			{
				bx::memCopy(qm.ucScalingLists3[ii], sl.ScalingList[3][ii*3], 64);
				qm.ucScalingListDCCoefSizeID3[ii] = UCHAR(sl.scaling_list_dc_coef[1][ii*3]);
			}
		}
	}

	template <typename PictureT>
	inline uint32_t getDxvaBitstreamSize(const PictureT& _pic)
	{
		uint32_t size = 0;

		for (uint32_t ii = 0; ii < _pic.numSlices; ++ii)
		{
			size += 3 + _pic.slices[ii].size;
		}

		return bx::alignUp(size, kDxvaBitstreamPadding);
	}

	template <typename SliceCtlT, typename PictureT>
	inline void buildDxvaBitstream(uint8_t* _dst, SliceCtlT* _sliceCtl, const PictureT& _pic, const uint8_t* _au)
	{
		uint32_t offset = 0;

		for (uint32_t ii = 0; ii < _pic.numSlices; ++ii)
		{
			const auto& slice = _pic.slices[ii];

			_dst[offset + 0] = 0;
			_dst[offset + 1] = 0;
			_dst[offset + 2] = 1;
			bx::memCopy(&_dst[offset + 3], &_au[slice.offset], slice.size);

			_sliceCtl[ii] =
			{
				.BSNALunitDataLocation = offset,
				.SliceBytesInBuffer    = 3 + slice.size,
				.wBadSliceChopping     = 0,
			};

			offset += 3 + slice.size;
		}

		const uint32_t padded = bx::alignUp(offset, kDxvaBitstreamPadding);
		bx::memSet(&_dst[offset], 0, padded - offset);
		_sliceCtl[_pic.numSlices - 1].SliceBytesInBuffer += padded - offset;
	}

	struct DxvaAv1Picture
	{
		DXVA_PicParams_AV1 pp;
		DXVA_Tile_AV1      tiles[kVideoMaxAv1Tiles];
		uint8_t            refSlots[av1::NUM_REF_FRAMES];
		uint32_t           numRefs;
	};

	inline void fillDxvaAv1FilmGrain(DXVA_PicParams_AV1& _pp, const av1::SequenceHeader& _seq, const av1::FilmGrainParams& _fg)
	{
		auto& fg = _pp.film_grain;

		fg.apply_grain              = 1;
		fg.scaling_shift_minus8     = USHORT(_fg.grain_scaling_minus_8);
		fg.chroma_scaling_from_luma = USHORT(_fg.chroma_scaling_from_luma);
		fg.ar_coeff_lag             = USHORT(_fg.ar_coeff_lag);
		fg.ar_coeff_shift_minus6    = USHORT(_fg.ar_coeff_shift_minus_6);
		fg.grain_scale_shift        = USHORT(_fg.grain_scale_shift);
		fg.overlap_flag             = USHORT(_fg.overlap_flag);
		fg.clip_to_restricted_range = USHORT(_fg.clip_to_restricted_range);
		fg.matrix_coeff_is_identity = av1::MATRIX_COEFFICIENTS_IDENTITY == _seq.color_config.matrix_coefficients ? 1 : 0;
		fg.grain_seed               = USHORT(_fg.grain_seed);
		fg.num_y_points             = UCHAR(_fg.num_y_points);
		fg.num_cb_points            = UCHAR(_fg.num_cb_points);
		fg.num_cr_points            = UCHAR(_fg.num_cr_points);

		for (uint32_t ii = 0; ii < av1::MAX_NUM_Y_POINTS; ++ii)
		{
			fg.scaling_points_y[ii][0] = UCHAR(_fg.point_y_value[ii]);
			fg.scaling_points_y[ii][1] = UCHAR(_fg.point_y_scaling[ii]);
		}

		for (uint32_t ii = 0; ii < av1::MAX_NUM_UV_POINTS; ++ii)
		{
			fg.scaling_points_cb[ii][0] = UCHAR(_fg.point_cb_value[ii]);
			fg.scaling_points_cb[ii][1] = UCHAR(_fg.point_cb_scaling[ii]);
			fg.scaling_points_cr[ii][0] = UCHAR(_fg.point_cr_value[ii]);
			fg.scaling_points_cr[ii][1] = UCHAR(_fg.point_cr_scaling[ii]);
		}

		for (uint32_t ii = 0; ii < av1::MAX_NUM_POS_LUMA; ++ii)
		{
			fg.ar_coeffs_y[ii] = UCHAR(_fg.ar_coeffs_y_plus_128[ii]);
		}

		for (uint32_t ii = 0; ii < av1::MAX_NUM_POS_CHROMA; ++ii)
		{
			fg.ar_coeffs_cb[ii] = UCHAR(_fg.ar_coeffs_cb_plus_128[ii]);
			fg.ar_coeffs_cr[ii] = UCHAR(_fg.ar_coeffs_cr_plus_128[ii]);
		}

		fg.cb_mult      = UCHAR(_fg.cb_mult);
		fg.cb_luma_mult = UCHAR(_fg.cb_luma_mult);
		fg.cr_mult      = UCHAR(_fg.cr_mult);
		fg.cr_luma_mult = UCHAR(_fg.cr_luma_mult);
		fg.cb_offset    = SHORT(_fg.cb_offset);
		fg.cr_offset    = SHORT(_fg.cr_offset);
	}

	inline void fillDxvaAv1Picture(DxvaAv1Picture& _out, const Av1Stream& _stream, const Av1Frame& _frame, uint32_t _currentSlot)
	{
		const av1::SequenceHeader& seq = _stream.seq;
		const av1::FrameHeader&    fh  = _frame.fh;

		bx::memSet(&_out.pp, 0, sizeof(_out.pp) );
		_out.numRefs = 0;

		DXVA_PicParams_AV1& pp = _out.pp;
		pp.width                                = UINT(fh.UpscaledWidth);
		pp.height                               = UINT(fh.FrameHeight);
		pp.max_width                            = UINT(seq.max_frame_width_minus_1  + 1);
		pp.max_height                           = UINT(seq.max_frame_height_minus_1 + 1);
		pp.CurrPicTextureIndex                  = UCHAR(_currentSlot);
		pp.superres_denom                       = UCHAR(fh.SuperresDenom);
		pp.bitdepth                             = UCHAR(seq.BitDepth);
		pp.seq_profile                          = UCHAR(seq.seq_profile);

		pp.tiles.cols                           = UCHAR(fh.tile_info.TileCols);
		pp.tiles.rows                           = UCHAR(fh.tile_info.TileRows);
		pp.tiles.context_update_id              = USHORT(fh.tile_info.context_update_tile_id);

		for (int32_t ii = 0; ii < fh.tile_info.TileCols; ++ii)
		{
			pp.tiles.widths[ii] = USHORT(fh.tile_info.width_in_sbs_minus_1[ii] + 1);
		}

		for (int32_t ii = 0; ii < fh.tile_info.TileRows; ++ii)
		{
			pp.tiles.heights[ii] = USHORT(fh.tile_info.height_in_sbs_minus_1[ii] + 1);
		}

		pp.coding.use_128x128_superblock        = UINT(seq.use_128x128_superblock);
		pp.coding.intra_edge_filter             = UINT(seq.enable_intra_edge_filter);
		pp.coding.interintra_compound           = UINT(seq.enable_interintra_compound);
		pp.coding.masked_compound               = UINT(seq.enable_masked_compound);
		pp.coding.warped_motion                 = UINT(fh.allow_warped_motion);
		pp.coding.dual_filter                   = UINT(seq.enable_dual_filter);
		pp.coding.jnt_comp                      = UINT(seq.enable_jnt_comp);
		pp.coding.screen_content_tools          = UINT(fh.allow_screen_content_tools);
		pp.coding.integer_mv                    = UINT(fh.force_integer_mv);
		pp.coding.cdef                          = UINT(seq.enable_cdef);
		pp.coding.restoration                   = UINT(seq.enable_restoration);
		pp.coding.film_grain                    = UINT(seq.film_grain_params_present);
		pp.coding.intrabc                       = UINT(fh.allow_intrabc);
		pp.coding.high_precision_mv             = UINT(fh.allow_high_precision_mv);
		pp.coding.switchable_motion_mode        = UINT(fh.is_motion_mode_switchable);
		pp.coding.filter_intra                  = UINT(seq.enable_filter_intra);
		pp.coding.disable_frame_end_update_cdf  = UINT(fh.disable_frame_end_update_cdf);
		pp.coding.disable_cdf_update            = UINT(fh.disable_cdf_update);
		pp.coding.reference_mode                = UINT(fh.reference_select);
		pp.coding.skip_mode                     = UINT(fh.skip_mode_present);
		pp.coding.reduced_tx_set                = UINT(fh.reduced_tx_set);
		pp.coding.superres                      = UINT(fh.use_superres);
		pp.coding.tx_mode                       = UINT(fh.TxMode);
		pp.coding.use_ref_frame_mvs             = UINT(fh.use_ref_frame_mvs);
		pp.coding.enable_ref_frame_mvs          = UINT(seq.enable_ref_frame_mvs);
		pp.coding.reference_frame_update        = 1;

		pp.format.frame_type                    = UCHAR(fh.frame_type);
		pp.format.show_frame                    = UCHAR(fh.show_frame);
		pp.format.showable_frame                = UCHAR(fh.showable_frame);
		pp.format.subsampling_x                 = UCHAR(seq.color_config.subsampling_x);
		pp.format.subsampling_y                 = UCHAR(seq.color_config.subsampling_y);
		pp.format.mono_chrome                   = UCHAR(seq.color_config.mono_chrome);

		pp.primary_ref_frame                    = UCHAR(fh.primary_ref_frame);
		pp.order_hint                           = UCHAR(fh.order_hint);
		pp.order_hint_bits                      = UCHAR(seq.OrderHintBits);

		uint32_t usedSlots = 0;

		for (uint32_t ii = 0; ii < av1::NUM_REF_FRAMES; ++ii)
		{
			const uint32_t slot = _stream.slots[ii];
			const bool     used = 0 != _stream.refs.valid[ii];

			pp.RefFrameMapTextureIndex[ii] = used ? UCHAR(slot) : UCHAR(0xff);

			if (used
			&&  0 == (usedSlots & (1u<<slot) ) )
			{
				usedSlots |= 1u<<slot;
				_out.refSlots[_out.numRefs++] = uint8_t(slot);
			}
		}

		for (uint32_t ii = 0; ii < av1::REFS_PER_FRAME; ++ii)
		{
			DXVA_PicEntry_AV1& ref = pp.frame_refs[ii];

			ref.Index = 0xff;

			if (0 == fh.FrameIsIntra)
			{
				const uint32_t          name  = av1::REF_FRAME_LAST + ii;
				const av1::FrameHeader& refFh = _stream.refs.frame[fh.ref_frame_idx[ii] ];

				ref.width     = UINT(refFh.UpscaledWidth);
				ref.height    = UINT(refFh.FrameHeight);
				ref.wminvalid = av1::is_warp_valid(fh.gm_params[name]) ? 0 : 1;
				ref.wmtype    = UCHAR(fh.GmType[name]);
				ref.Index     = UCHAR(fh.ref_frame_idx[ii]);

				for (uint32_t jj = 0; jj < 6; ++jj)
				{
					ref.wmmat[jj] = fh.gm_params[name][jj];
				}
			}
		}

		pp.loop_filter.filter_level[0]          = UCHAR(fh.loop_filter.loop_filter_level[0]);
		pp.loop_filter.filter_level[1]          = UCHAR(fh.loop_filter.loop_filter_level[1]);
		pp.loop_filter.filter_level_u           = UCHAR(fh.loop_filter.loop_filter_level[2]);
		pp.loop_filter.filter_level_v           = UCHAR(fh.loop_filter.loop_filter_level[3]);
		pp.loop_filter.sharpness_level          = UCHAR(fh.loop_filter.loop_filter_sharpness);
		pp.loop_filter.mode_ref_delta_enabled   = UCHAR(fh.loop_filter.loop_filter_delta_enabled);
		pp.loop_filter.mode_ref_delta_update    = UCHAR(fh.loop_filter.loop_filter_delta_update);
		pp.loop_filter.delta_lf_multi           = UCHAR(fh.delta_lf_multi);
		pp.loop_filter.delta_lf_present         = UCHAR(fh.delta_lf_present);
		pp.loop_filter.delta_lf_res             = UCHAR(fh.delta_lf_res);

		for (uint32_t ii = 0; ii < av1::TOTAL_REFS_PER_FRAME; ++ii)
		{
			pp.loop_filter.ref_deltas[ii] = CHAR(fh.loop_filter.loop_filter_ref_deltas[ii]);
		}

		pp.loop_filter.mode_deltas[0]           = CHAR(fh.loop_filter.loop_filter_mode_deltas[0]);
		pp.loop_filter.mode_deltas[1]           = CHAR(fh.loop_filter.loop_filter_mode_deltas[1]);

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const int32_t shift = fh.loop_restoration.lr_unit_shift - (0 < ii ? fh.loop_restoration.lr_uv_shift : 0);

			pp.loop_filter.frame_restoration_type[ii]     = UCHAR(fh.loop_restoration.FrameRestorationType[ii]);
			pp.loop_filter.log2_restoration_unit_size[ii] = USHORT(0 != fh.loop_restoration.UsesLr ? 6 + shift : 8);
		}

		const bool usingQm = 0 != fh.quantization.using_qmatrix;

		pp.quantization.delta_q_present         = UCHAR(fh.delta_q_present);
		pp.quantization.delta_q_res             = UCHAR(fh.delta_q_res);
		pp.quantization.base_qindex             = UCHAR(fh.quantization.base_q_idx);
		pp.quantization.y_dc_delta_q            = CHAR(fh.quantization.DeltaQYDc);
		pp.quantization.u_dc_delta_q            = CHAR(fh.quantization.DeltaQUDc);
		pp.quantization.v_dc_delta_q            = CHAR(fh.quantization.DeltaQVDc);
		pp.quantization.u_ac_delta_q            = CHAR(fh.quantization.DeltaQUAc);
		pp.quantization.v_ac_delta_q            = CHAR(fh.quantization.DeltaQVAc);
		pp.quantization.qm_y                    = usingQm ? UCHAR(fh.quantization.qm_y) : UCHAR(0xff);
		pp.quantization.qm_u                    = usingQm ? UCHAR(fh.quantization.qm_u) : UCHAR(0xff);
		pp.quantization.qm_v                    = usingQm ? UCHAR(fh.quantization.qm_v) : UCHAR(0xff);

		pp.cdef.damping                         = UCHAR(fh.cdef.cdef_damping_minus_3);
		pp.cdef.bits                            = UCHAR(fh.cdef.cdef_bits);

		for (uint32_t ii = 0; ii < av1::MAX_CDEF_STRENGTHS; ++ii)
		{
			pp.cdef.y_strengths[ii].primary    = UCHAR(fh.cdef.cdef_y_pri_strength[ii]);
			pp.cdef.y_strengths[ii].secondary  = UCHAR(fh.cdef.cdef_y_sec_strength[ii]);
			pp.cdef.uv_strengths[ii].primary   = UCHAR(fh.cdef.cdef_uv_pri_strength[ii]);
			pp.cdef.uv_strengths[ii].secondary = UCHAR(fh.cdef.cdef_uv_sec_strength[ii]);
		}

		pp.interp_filter                        = UCHAR(fh.interpolation_filter);

		pp.segmentation.enabled                 = UCHAR(fh.segmentation.segmentation_enabled);
		pp.segmentation.update_map              = UCHAR(fh.segmentation.segmentation_update_map);
		pp.segmentation.update_data             = UCHAR(fh.segmentation.segmentation_update_data);
		pp.segmentation.temporal_update         = UCHAR(fh.segmentation.segmentation_temporal_update);

		for (uint32_t ii = 0; ii < av1::MAX_SEGMENTS; ++ii)
		{
			uint32_t mask = 0;

			for (uint32_t jj = 0; jj < av1::SEG_LVL_MAX; ++jj)
			{
				mask |= uint32_t(fh.segmentation.FeatureEnabled[ii][jj])<<jj;
				pp.segmentation.feature_data[ii][jj] = SHORT(fh.segmentation.FeatureData[ii][jj]);
			}

			pp.segmentation.feature_mask[ii].mask = UCHAR(mask);
		}

		if (0 != fh.film_grain.apply_grain)
		{
			fillDxvaAv1FilmGrain(pp, seq, fh.film_grain);
		}
	}

	inline uint32_t getDxvaAv1BitstreamSize(const Av1Frame& _frame)
	{
		uint32_t size = 0;

		for (uint32_t ii = 0; ii < _frame.numTiles; ++ii)
		{
			size += _frame.tiles[ii].size;
		}

		return bx::alignUp(size, kDxvaBitstreamPadding);
	}

	inline void buildDxvaAv1Bitstream(uint8_t* _dst, DXVA_Tile_AV1* _tiles, const Av1Frame& _frame, const uint8_t* _au)
	{
		const uint32_t numCols = uint32_t(_frame.fh.tile_info.TileCols);

		uint32_t offset = 0;

		for (uint32_t ii = 0; ii < _frame.numTiles; ++ii)
		{
			const av1::Tile& tile = _frame.tiles[ii];

			bx::memCopy(&_dst[offset], &_au[tile.offset], tile.size);

			_tiles[ii] =
			{
				.DataOffset     = offset,
				.DataSize       = tile.size,
				.row            = USHORT(ii / numCols),
				.column         = USHORT(ii % numCols),
				.Reserved16Bits = 0,
				.anchor_frame   = 0xff,
				.Reserved8Bits  = 0,
			};

			offset += tile.size;
		}

		const uint32_t padded = bx::alignUp(offset, kDxvaBitstreamPadding);
		bx::memSet(&_dst[offset], 0, padded - offset);
	}

	struct DxvaVp9Picture
	{
		DXVA_PicParams_VP9   pp;
		DXVA_Slice_VPx_Short sliceCtl;
		uint8_t              refSlots[vp9::NUM_REF_FRAMES];
		uint32_t             numRefs;
	};

	inline void fillDxvaVp9Picture(DxvaVp9Picture& _out, const Vp9Stream& _stream, const Vp9Frame& _frame, uint32_t _currentSlot, uint32_t _statusReportFeedback)
	{
		const vp9::FrameHeader& fh = _frame.fh;

		bx::memSet(&_out, 0, sizeof(_out) );

		DXVA_PicParams_VP9& pp = _out.pp;
		pp.CurrPic.Index7Bits                    = UCHAR(_currentSlot);
		pp.profile                               = UCHAR(fh.Profile);
		pp.frame_type                            = USHORT(fh.frame_type);
		pp.show_frame                            = USHORT(fh.show_frame);
		pp.error_resilient_mode                  = USHORT(fh.error_resilient_mode);
		pp.subsampling_x                         = USHORT(fh.color_config.subsampling_x);
		pp.subsampling_y                         = USHORT(fh.color_config.subsampling_y);
		pp.refresh_frame_context                 = USHORT(fh.refresh_frame_context);
		pp.frame_parallel_decoding_mode          = USHORT(fh.frame_parallel_decoding_mode);
		pp.intra_only                            = USHORT(fh.intra_only);
		pp.frame_context_idx                     = USHORT(fh.frame_context_idx);
		pp.reset_frame_context                   = USHORT(fh.reset_frame_context);
		pp.allow_high_precision_mv               = USHORT(fh.allow_high_precision_mv);
		pp.width                                 = UINT(fh.FrameWidth);
		pp.height                                = UINT(fh.FrameHeight);
		pp.BitDepthMinus8Luma                    = UCHAR(fh.color_config.BitDepth - 8);
		pp.BitDepthMinus8Chroma                  = UCHAR(fh.color_config.BitDepth - 8);
		pp.interp_filter                         = UCHAR(fh.interpolation_filter);

		uint32_t usedSlots = 0;

		for (uint32_t ii = 0; ii < vp9::NUM_REF_FRAMES; ++ii)
		{
			const uint32_t slot = _stream.slots[ii];

			pp.ref_frame_map[ii].bPicEntry = 0xff;

			if (0 != _stream.refs.valid[ii])
			{
				pp.ref_frame_map[ii].bPicEntry = UCHAR(slot);
				pp.ref_frame_coded_width[ii]   = UINT(_stream.refs.FrameWidth[ii]);
				pp.ref_frame_coded_height[ii]  = UINT(_stream.refs.FrameHeight[ii]);

				if (0 == (usedSlots & (1u<<slot) ) )
				{
					usedSlots |= 1u<<slot;
					_out.refSlots[_out.numRefs++] = uint8_t(slot);
				}
			}
		}

		for (uint32_t ii = 0; ii < vp9::REFS_PER_FRAME; ++ii)
		{
			pp.frame_refs[ii].bPicEntry = 0 == fh.FrameIsIntra ? pp.ref_frame_map[fh.ref_frame_idx[ii] ].bPicEntry : UCHAR(0xff);
		}

		for (uint32_t ii = 0; ii < vp9::MAX_REF_FRAMES; ++ii)
		{
			pp.ref_frame_sign_bias[ii] = CHAR(fh.ref_frame_sign_bias[ii]);
			pp.ref_deltas[ii]          = CHAR(fh.loop_filter.loop_filter_ref_deltas[ii]);
		}

		pp.filter_level                          = CHAR(fh.loop_filter.loop_filter_level);
		pp.sharpness_level                       = CHAR(fh.loop_filter.loop_filter_sharpness);
		pp.mode_ref_delta_enabled                = UCHAR(fh.loop_filter.loop_filter_delta_enabled);
		pp.mode_ref_delta_update                 = UCHAR(fh.loop_filter.loop_filter_delta_update);
		pp.use_prev_in_find_mv_refs              = UCHAR(fh.UsePrevFrameMvs);
		pp.mode_deltas[0]                        = CHAR(fh.loop_filter.loop_filter_mode_deltas[0]);
		pp.mode_deltas[1]                        = CHAR(fh.loop_filter.loop_filter_mode_deltas[1]);

		pp.base_qindex                           = SHORT(fh.quantization.base_q_idx);
		pp.y_dc_delta_q                          = CHAR(fh.quantization.delta_q_y_dc);
		pp.uv_dc_delta_q                         = CHAR(fh.quantization.delta_q_uv_dc);
		pp.uv_ac_delta_q                         = CHAR(fh.quantization.delta_q_uv_ac);

		pp.stVP9Segments.enabled                 = UCHAR(fh.segmentation.segmentation_enabled);
		pp.stVP9Segments.update_map              = UCHAR(fh.segmentation.segmentation_update_map);
		pp.stVP9Segments.temporal_update         = UCHAR(fh.segmentation.segmentation_temporal_update);
		pp.stVP9Segments.abs_delta               = UCHAR(fh.segmentation.segmentation_abs_or_delta_update);

		for (uint32_t ii = 0; ii < vp9::MAX_SEGMENTATION_TREE_PROBS; ++ii)
		{
			pp.stVP9Segments.tree_probs[ii] = UCHAR(fh.segmentation.segmentation_tree_probs[ii]);
		}

		for (uint32_t ii = 0; ii < vp9::MAX_SEGMENTATION_PRED_PROBS; ++ii)
		{
			pp.stVP9Segments.pred_probs[ii] = UCHAR(fh.segmentation.segmentation_pred_prob[ii]);
		}

		for (uint32_t ii = 0; ii < vp9::MAX_SEGMENTS; ++ii)
		{
			uint32_t mask = 0;

			for (uint32_t jj = 0; jj < vp9::SEG_LVL_MAX; ++jj)
			{
				mask |= uint32_t(fh.segmentation.FeatureEnabled[ii][jj])<<jj;
				pp.stVP9Segments.feature_data[ii][jj] = SHORT(fh.segmentation.FeatureData[ii][jj]);
			}

			pp.stVP9Segments.feature_mask[ii] = UCHAR(mask);
		}

		pp.log2_tile_cols                        = UCHAR(fh.tile_cols_log2);
		pp.log2_tile_rows                        = UCHAR(fh.tile_rows_log2);
		pp.uncompressed_header_size_byte_aligned = USHORT(fh.uncompressed_header_size);
		pp.first_partition_size                  = USHORT(fh.header_size_in_bytes);
		pp.StatusReportFeedbackNumber            = _statusReportFeedback;

		_out.sliceCtl.BSNALunitDataLocation      = 0;
		_out.sliceCtl.SliceBytesInBuffer         = _frame.size;
		_out.sliceCtl.wBadSliceChopping          = 0;
	}

	inline uint32_t getDxvaVp9BitstreamSize(const Vp9Frame& _frame)
	{
		return bx::alignUp(_frame.size, kDxvaBitstreamPadding);
	}

	inline void buildDxvaVp9Bitstream(uint8_t* _dst, const Vp9Frame& _frame, const uint8_t* _au)
	{
		const uint32_t padded = getDxvaVp9BitstreamSize(_frame);

		bx::memCopy(_dst, &_au[_frame.offset], _frame.size);
		bx::memSet(&_dst[_frame.size], 0, padded - _frame.size);
	}

} // namespace bgfx

#endif // BGFX_VIDEO_DXVA_H_HEADER_GUARD
