/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "bgfx_p.h"

#if BGFX_CONFIG_RENDERER_VULKAN
#	include "renderer_vk.h"
#	include "video_vk.h"

#	if BGFX_CONFIG_VIDEO_VULKAN
#		include "video_vk.h"
#		include "video.h"

namespace bgfx { namespace vk
{
	struct RendererContextVK;

	bool videoIsExtensionSupported(RendererContextVK* _renderer, const char* _name);
	void initVideoDecoder(RendererContextVK* _renderer, const VideoBindingVK& _binding);
	int32_t videoSelectMemoryType(RendererContextVK* _renderer, uint32_t _typeBits, uint32_t _flags);
	VkPipeline videoGetPipeline(RendererContextVK* _renderer, ProgramHandle _handle);
	const ProgramVK& videoGetProgram(RendererContextVK* _renderer, ProgramHandle _handle);
	VkCommandBuffer videoGetCommandBuffer(RendererContextVK* _renderer);
	VkSampler videoGetSampler(RendererContextVK* _renderer, uint64_t _samplerFlags, VkFormat _format);
	void videoRelease(RendererContextVK* _renderer, VkImageView& _obj);

	static VideoBindingVK s_videoVK;

	static StdVideoH264LevelIdc translateH264Level(int32_t _levelIdc)
	{
		switch (_levelIdc)
		{
		case h264::LEVEL_IDC_1B:  return STD_VIDEO_H264_LEVEL_IDC_1_1;
		case h264::LEVEL_IDC_1_0: return STD_VIDEO_H264_LEVEL_IDC_1_0;
		case h264::LEVEL_IDC_1_1: return STD_VIDEO_H264_LEVEL_IDC_1_1;
		case h264::LEVEL_IDC_1_2: return STD_VIDEO_H264_LEVEL_IDC_1_2;
		case h264::LEVEL_IDC_1_3: return STD_VIDEO_H264_LEVEL_IDC_1_3;
		case h264::LEVEL_IDC_2_0: return STD_VIDEO_H264_LEVEL_IDC_2_0;
		case h264::LEVEL_IDC_2_1: return STD_VIDEO_H264_LEVEL_IDC_2_1;
		case h264::LEVEL_IDC_2_2: return STD_VIDEO_H264_LEVEL_IDC_2_2;
		case h264::LEVEL_IDC_3_0: return STD_VIDEO_H264_LEVEL_IDC_3_0;
		case h264::LEVEL_IDC_3_1: return STD_VIDEO_H264_LEVEL_IDC_3_1;
		case h264::LEVEL_IDC_3_2: return STD_VIDEO_H264_LEVEL_IDC_3_2;
		case h264::LEVEL_IDC_4_0: return STD_VIDEO_H264_LEVEL_IDC_4_0;
		case h264::LEVEL_IDC_4_1: return STD_VIDEO_H264_LEVEL_IDC_4_1;
		case h264::LEVEL_IDC_4_2: return STD_VIDEO_H264_LEVEL_IDC_4_2;
		case h264::LEVEL_IDC_5_0: return STD_VIDEO_H264_LEVEL_IDC_5_0;
		case h264::LEVEL_IDC_5_1: return STD_VIDEO_H264_LEVEL_IDC_5_1;
		case h264::LEVEL_IDC_5_2: return STD_VIDEO_H264_LEVEL_IDC_5_2;
		case h264::LEVEL_IDC_6_0: return STD_VIDEO_H264_LEVEL_IDC_6_0;
		case h264::LEVEL_IDC_6_1: return STD_VIDEO_H264_LEVEL_IDC_6_1;
		case h264::LEVEL_IDC_6_2: return STD_VIDEO_H264_LEVEL_IDC_6_2;
		default: break;
		}

		return STD_VIDEO_H264_LEVEL_IDC_4_0;
	}

	static StdVideoH265LevelIdc translateH265Level(int32_t _levelIdc)
	{
		switch (_levelIdc)
		{
		case h265::LEVEL_IDC_1_0: return STD_VIDEO_H265_LEVEL_IDC_1_0;
		case h265::LEVEL_IDC_2_0: return STD_VIDEO_H265_LEVEL_IDC_2_0;
		case h265::LEVEL_IDC_2_1: return STD_VIDEO_H265_LEVEL_IDC_2_1;
		case h265::LEVEL_IDC_3_0: return STD_VIDEO_H265_LEVEL_IDC_3_0;
		case h265::LEVEL_IDC_3_1: return STD_VIDEO_H265_LEVEL_IDC_3_1;
		case h265::LEVEL_IDC_4_0: return STD_VIDEO_H265_LEVEL_IDC_4_0;
		case h265::LEVEL_IDC_4_1: return STD_VIDEO_H265_LEVEL_IDC_4_1;
		case h265::LEVEL_IDC_5_0: return STD_VIDEO_H265_LEVEL_IDC_5_0;
		case h265::LEVEL_IDC_5_1: return STD_VIDEO_H265_LEVEL_IDC_5_1;
		case h265::LEVEL_IDC_5_2: return STD_VIDEO_H265_LEVEL_IDC_5_2;
		case h265::LEVEL_IDC_6_0: return STD_VIDEO_H265_LEVEL_IDC_6_0;
		case h265::LEVEL_IDC_6_1: return STD_VIDEO_H265_LEVEL_IDC_6_1;
		case h265::LEVEL_IDC_6_2: return STD_VIDEO_H265_LEVEL_IDC_6_2;
		default: break;
		}

		return STD_VIDEO_H265_LEVEL_IDC_6_2;
	}

	static void toStdScalingLists(StdVideoH265ScalingLists& _out, const h265::ScalingList& _sl)
	{
		for (uint32_t ii = 0; ii < 6; ++ii)
		{
			bx::memCopy(_out.ScalingList4x4[ii],   _sl.ScalingList[0][ii], 16);
			bx::memCopy(_out.ScalingList8x8[ii],   _sl.ScalingList[1][ii], 64);
			bx::memCopy(_out.ScalingList16x16[ii], _sl.ScalingList[2][ii], 64);
			_out.ScalingListDCCoef16x16[ii] = uint8_t(_sl.scaling_list_dc_coef[0][ii]);
		}

		for (uint32_t ii = 0; ii < 2; ++ii)
		{
			bx::memCopy(_out.ScalingList32x32[ii], _sl.ScalingList[3][ii*3], 64);
			_out.ScalingListDCCoef32x32[ii] = uint8_t(_sl.scaling_list_dc_coef[1][ii*3]);
		}
	}

	static void toStdShortTermRefPicSet(StdVideoH265ShortTermRefPicSet& _out, const h265::ShortTermRefPicSet& _rps)
	{
		bx::memSet(&_out, 0, sizeof(_out) );

		_out.num_negative_pics = uint8_t(_rps.NumNegativePics);
		_out.num_positive_pics = uint8_t(_rps.NumPositivePics);

		for (int32_t ii = 0, prev = 0; ii < _rps.NumNegativePics; ++ii)
		{
			_out.delta_poc_s0_minus1[ii] = uint16_t(prev - _rps.DeltaPocS0[ii] - 1);
			_out.used_by_curr_pic_s0_flag = uint16_t(_out.used_by_curr_pic_s0_flag | (_rps.UsedByCurrPicS0[ii] << ii) );
			prev = _rps.DeltaPocS0[ii];
		}

		for (int32_t ii = 0, prev = 0; ii < _rps.NumPositivePics; ++ii)
		{
			_out.delta_poc_s1_minus1[ii] = uint16_t(_rps.DeltaPocS1[ii] - prev - 1);
			_out.used_by_curr_pic_s1_flag = uint16_t(_out.used_by_curr_pic_s1_flag | (_rps.UsedByCurrPicS1[ii] << ii) );
			prev = _rps.DeltaPocS1[ii];
		}
	}

	struct H265StdParameterSets
	{
		StdVideoH265VideoParameterSet    vps[h265::MAX_VPS_ID + 1];
		StdVideoH265ProfileTierLevel     vpsPtl[h265::MAX_VPS_ID + 1];
		StdVideoH265DecPicBufMgr         vpsDpbMgr[h265::MAX_VPS_ID + 1];
		StdVideoH265SequenceParameterSet sps[kVideoMaxH265SpsCount];
		StdVideoH265ProfileTierLevel     spsPtl[kVideoMaxH265SpsCount];
		StdVideoH265DecPicBufMgr         spsDpbMgr[kVideoMaxH265SpsCount];
		StdVideoH265ScalingLists         spsScaling[kVideoMaxH265SpsCount];
		StdVideoH265ShortTermRefPicSet   spsStRps[kVideoMaxH265SpsCount][STD_VIDEO_H265_MAX_SHORT_TERM_REF_PIC_SETS];
		StdVideoH265LongTermRefPicsSps   spsLtRps[kVideoMaxH265SpsCount];
		StdVideoH265PictureParameterSet  pps[kVideoMaxH265PpsCount];
		StdVideoH265ScalingLists         ppsScaling[kVideoMaxH265PpsCount];
	};

	struct Av1StdPicture
	{
		StdVideoDecodeAV1PictureInfo picture;
		StdVideoAV1TileInfo          tileInfo;
		StdVideoAV1Quantization      quantization;
		StdVideoAV1Segmentation      segmentation;
		StdVideoAV1LoopFilter        loopFilter;
		StdVideoAV1CDEF              cdef;
		StdVideoAV1LoopRestoration   loopRestoration;
		StdVideoAV1GlobalMotion      globalMotion;
		StdVideoAV1FilmGrain         filmGrain;
		uint16_t                     miColStarts[av1::MAX_TILE_COLS];
		uint16_t                     miRowStarts[av1::MAX_TILE_ROWS];
		uint16_t                     widthInSbsMinus1[av1::MAX_TILE_COLS];
		uint16_t                     heightInSbsMinus1[av1::MAX_TILE_ROWS];
		uint32_t                     tileOffsets[kVideoMaxAv1Tiles];
		uint32_t                     tileSizes[kVideoMaxAv1Tiles];
	};

	static void toStdFilmGrain(StdVideoAV1FilmGrain& _out, const av1::FilmGrainParams& _fg)
	{
		_out =
		{
			.flags =
			{
				.chroma_scaling_from_luma = uint32_t(_fg.chroma_scaling_from_luma),
				.overlap_flag             = uint32_t(_fg.overlap_flag),
				.clip_to_restricted_range = uint32_t(_fg.clip_to_restricted_range),
				.update_grain             = uint32_t(_fg.update_grain),
				.reserved                 = 0,
			},
			.grain_scaling_minus_8     = uint8_t(_fg.grain_scaling_minus_8),
			.ar_coeff_lag              = uint8_t(_fg.ar_coeff_lag),
			.ar_coeff_shift_minus_6    = uint8_t(_fg.ar_coeff_shift_minus_6),
			.grain_scale_shift         = uint8_t(_fg.grain_scale_shift),
			.grain_seed                = uint16_t(_fg.grain_seed),
			.film_grain_params_ref_idx = uint8_t(_fg.film_grain_params_ref_idx),
			.num_y_points              = uint8_t(_fg.num_y_points),
			.point_y_value             = {},
			.point_y_scaling           = {},
			.num_cb_points             = uint8_t(_fg.num_cb_points),
			.point_cb_value            = {},
			.point_cb_scaling          = {},
			.num_cr_points             = uint8_t(_fg.num_cr_points),
			.point_cr_value            = {},
			.point_cr_scaling          = {},
			.ar_coeffs_y_plus_128      = {},
			.ar_coeffs_cb_plus_128     = {},
			.ar_coeffs_cr_plus_128     = {},
			.cb_mult                   = uint8_t(_fg.cb_mult),
			.cb_luma_mult              = uint8_t(_fg.cb_luma_mult),
			.cb_offset                 = uint16_t(_fg.cb_offset),
			.cr_mult                   = uint8_t(_fg.cr_mult),
			.cr_luma_mult              = uint8_t(_fg.cr_luma_mult),
			.cr_offset                 = uint16_t(_fg.cr_offset),
		};

		for (uint32_t ii = 0; ii < av1::MAX_NUM_Y_POINTS; ++ii)
		{
			_out.point_y_value[ii]   = uint8_t(_fg.point_y_value[ii]);
			_out.point_y_scaling[ii] = uint8_t(_fg.point_y_scaling[ii]);
		}

		for (uint32_t ii = 0; ii < av1::MAX_NUM_UV_POINTS; ++ii)
		{
			_out.point_cb_value[ii]   = uint8_t(_fg.point_cb_value[ii]);
			_out.point_cb_scaling[ii] = uint8_t(_fg.point_cb_scaling[ii]);
			_out.point_cr_value[ii]   = uint8_t(_fg.point_cr_value[ii]);
			_out.point_cr_scaling[ii] = uint8_t(_fg.point_cr_scaling[ii]);
		}

		for (uint32_t ii = 0; ii < av1::MAX_NUM_POS_LUMA; ++ii)
		{
			_out.ar_coeffs_y_plus_128[ii] = int8_t(_fg.ar_coeffs_y_plus_128[ii]);
		}

		for (uint32_t ii = 0; ii < av1::MAX_NUM_POS_CHROMA; ++ii)
		{
			_out.ar_coeffs_cb_plus_128[ii] = int8_t(_fg.ar_coeffs_cb_plus_128[ii]);
			_out.ar_coeffs_cr_plus_128[ii] = int8_t(_fg.ar_coeffs_cr_plus_128[ii]);
		}
	}

	static void toStdPicture(Av1StdPicture& _out, const av1::SequenceHeader& _seq, const Av1Frame& _frame, bool _filmGrain)
	{
		const av1::FrameHeader& fh = _frame.fh;

		bx::memSet(&_out, 0, sizeof(_out) );

		_out.tileInfo =
		{
			.flags                   = { .uniform_tile_spacing_flag = uint32_t(fh.tile_info.uniform_tile_spacing_flag), .reserved = 0 },
			.TileCols                = uint8_t(fh.tile_info.TileCols),
			.TileRows                = uint8_t(fh.tile_info.TileRows),
			.context_update_tile_id  = uint16_t(fh.tile_info.context_update_tile_id),
			.tile_size_bytes_minus_1 = uint8_t(fh.tile_info.tile_size_bytes_minus_1),
			.reserved1               = {},
			.pMiColStarts            = _out.miColStarts,
			.pMiRowStarts            = _out.miRowStarts,
			.pWidthInSbsMinus1       = _out.widthInSbsMinus1,
			.pHeightInSbsMinus1      = _out.heightInSbsMinus1,
		};

		// AMD's proprietary driver reads tile starts in superblocks, instead of in mode info units.
		const uint32_t tileStartShift = VK_DRIVER_ID_AMD_PROPRIETARY != s_videoVK.driverId ? 0
		                              : 0 != _seq.use_128x128_superblock ? 5
		                              : 4;

		for (int32_t ii = 0; ii < fh.tile_info.TileCols; ++ii)
		{
			_out.miColStarts[ii]      = uint16_t(fh.tile_info.MiColStarts[ii] >> tileStartShift);
			_out.widthInSbsMinus1[ii] = uint16_t(fh.tile_info.width_in_sbs_minus_1[ii]);
		}

		for (int32_t ii = 0; ii < fh.tile_info.TileRows; ++ii)
		{
			_out.miRowStarts[ii]       = uint16_t(fh.tile_info.MiRowStarts[ii] >> tileStartShift);
			_out.heightInSbsMinus1[ii] = uint16_t(fh.tile_info.height_in_sbs_minus_1[ii]);
		}

		for (uint32_t ii = 0; ii < _frame.numTiles; ++ii)
		{
			_out.tileOffsets[ii] = _frame.tiles[ii].offset - _frame.begin;
			_out.tileSizes[ii]   = _frame.tiles[ii].size;
		}

		_out.quantization =
		{
			.flags =
			{
				.using_qmatrix = uint32_t(fh.quantization.using_qmatrix),
				.diff_uv_delta = uint32_t(fh.quantization.diff_uv_delta),
				.reserved      = 0,
			},
			.base_q_idx = uint8_t(fh.quantization.base_q_idx),
			.DeltaQYDc  = int8_t(fh.quantization.DeltaQYDc),
			.DeltaQUDc  = int8_t(fh.quantization.DeltaQUDc),
			.DeltaQUAc  = int8_t(fh.quantization.DeltaQUAc),
			.DeltaQVDc  = int8_t(fh.quantization.DeltaQVDc),
			.DeltaQVAc  = int8_t(fh.quantization.DeltaQVAc),
			.qm_y       = uint8_t(fh.quantization.qm_y),
			.qm_u       = uint8_t(fh.quantization.qm_u),
			.qm_v       = uint8_t(fh.quantization.qm_v),
		};

		for (uint32_t ii = 0; ii < av1::MAX_SEGMENTS; ++ii)
		{
			for (uint32_t jj = 0; jj < av1::SEG_LVL_MAX; ++jj)
			{
				_out.segmentation.FeatureEnabled[ii]  = uint8_t(_out.segmentation.FeatureEnabled[ii] | (fh.segmentation.FeatureEnabled[ii][jj] << jj) );
				_out.segmentation.FeatureData[ii][jj] = int16_t(fh.segmentation.FeatureData[ii][jj]);
			}
		}

		StdVideoAV1LoopFilter& loopFilter = _out.loopFilter;
		loopFilter.flags.loop_filter_delta_enabled = uint32_t(fh.loop_filter.loop_filter_delta_enabled);
		loopFilter.flags.loop_filter_delta_update  = uint32_t(fh.loop_filter.loop_filter_delta_update);
		loopFilter.loop_filter_sharpness           = uint8_t(fh.loop_filter.loop_filter_sharpness);

		for (uint32_t ii = 0; ii < STD_VIDEO_AV1_MAX_LOOP_FILTER_STRENGTHS; ++ii)
		{
			loopFilter.loop_filter_level[ii] = uint8_t(fh.loop_filter.loop_filter_level[ii]);
		}

		for (uint32_t ii = 0; ii < STD_VIDEO_AV1_TOTAL_REFS_PER_FRAME; ++ii)
		{
			loopFilter.update_ref_delta           = uint8_t(loopFilter.update_ref_delta | (fh.loop_filter.update_ref_delta[ii] << ii) );
			loopFilter.loop_filter_ref_deltas[ii] = int8_t(fh.loop_filter.loop_filter_ref_deltas[ii]);
		}

		for (uint32_t ii = 0; ii < STD_VIDEO_AV1_LOOP_FILTER_ADJUSTMENTS; ++ii)
		{
			loopFilter.update_mode_delta           = uint8_t(loopFilter.update_mode_delta | (fh.loop_filter.update_mode_delta[ii] << ii) );
			loopFilter.loop_filter_mode_deltas[ii] = int8_t(fh.loop_filter.loop_filter_mode_deltas[ii]);
		}

		_out.cdef.cdef_damping_minus_3 = uint8_t(fh.cdef.cdef_damping_minus_3);
		_out.cdef.cdef_bits            = uint8_t(fh.cdef.cdef_bits);

		for (uint32_t ii = 0; ii < av1::MAX_CDEF_STRENGTHS; ++ii)
		{
			_out.cdef.cdef_y_pri_strength[ii]  = uint8_t(fh.cdef.cdef_y_pri_strength[ii]);
			_out.cdef.cdef_y_sec_strength[ii]  = uint8_t(fh.cdef.cdef_y_sec_strength[ii]);
			_out.cdef.cdef_uv_pri_strength[ii] = uint8_t(fh.cdef.cdef_uv_pri_strength[ii]);
			_out.cdef.cdef_uv_sec_strength[ii] = uint8_t(fh.cdef.cdef_uv_sec_strength[ii]);
		}

		for (uint32_t ii = 0; ii < STD_VIDEO_AV1_MAX_NUM_PLANES; ++ii)
		{
			const int32_t shift = fh.loop_restoration.lr_unit_shift - (0 < ii ? fh.loop_restoration.lr_uv_shift : 0);

			_out.loopRestoration.FrameRestorationType[ii] = StdVideoAV1FrameRestorationType(fh.loop_restoration.FrameRestorationType[ii]);
			_out.loopRestoration.LoopRestorationSize[ii]  = uint16_t(1 + shift);
		}

		for (uint32_t ii = 0; ii < av1::TOTAL_REFS_PER_FRAME; ++ii)
		{
			_out.globalMotion.GmType[ii] = uint8_t(fh.GmType[ii]);

			for (uint32_t jj = 0; jj < STD_VIDEO_AV1_GLOBAL_MOTION_PARAMS; ++jj)
			{
				_out.globalMotion.gm_params[ii][jj] = fh.gm_params[ii][jj];
			}
		}

		if (_filmGrain)
		{
			toStdFilmGrain(_out.filmGrain, fh.film_grain);
		}

		_out.picture =
		{
			.flags =
			{
				.error_resilient_mode             = uint32_t(fh.error_resilient_mode),
				.disable_cdf_update               = uint32_t(fh.disable_cdf_update),
				.use_superres                     = uint32_t(fh.use_superres),
				.render_and_frame_size_different  = uint32_t(fh.render_and_frame_size_different),
				.allow_screen_content_tools       = uint32_t(fh.allow_screen_content_tools),
				.is_filter_switchable             = uint32_t(fh.is_filter_switchable),
				.force_integer_mv                 = uint32_t(fh.force_integer_mv),
				.frame_size_override_flag         = uint32_t(fh.frame_size_override_flag),
				.buffer_removal_time_present_flag = uint32_t(fh.buffer_removal_time_present_flag),
				.allow_intrabc                    = uint32_t(fh.allow_intrabc),
				.frame_refs_short_signaling       = uint32_t(fh.frame_refs_short_signaling),
				.allow_high_precision_mv          = uint32_t(fh.allow_high_precision_mv),
				.is_motion_mode_switchable        = uint32_t(fh.is_motion_mode_switchable),
				.use_ref_frame_mvs                = uint32_t(fh.use_ref_frame_mvs),
				.disable_frame_end_update_cdf     = uint32_t(fh.disable_frame_end_update_cdf),
				.allow_warped_motion              = uint32_t(fh.allow_warped_motion),
				.reduced_tx_set                   = uint32_t(fh.reduced_tx_set),
				.reference_select                 = uint32_t(fh.reference_select),
				.skip_mode_present                = uint32_t(fh.skip_mode_present),
				.delta_q_present                  = uint32_t(fh.delta_q_present),
				.delta_lf_present                 = uint32_t(fh.delta_lf_present),
				.delta_lf_multi                   = uint32_t(fh.delta_lf_multi),
				.segmentation_enabled             = uint32_t(fh.segmentation.segmentation_enabled),
				.segmentation_update_map          = uint32_t(fh.segmentation.segmentation_update_map),
				.segmentation_temporal_update     = uint32_t(fh.segmentation.segmentation_temporal_update),
				.segmentation_update_data         = uint32_t(fh.segmentation.segmentation_update_data),
				.UsesLr                           = uint32_t(fh.loop_restoration.UsesLr),
				.usesChromaLr                     = 0 != (fh.loop_restoration.FrameRestorationType[1] | fh.loop_restoration.FrameRestorationType[2]) ? 1u : 0u,
				.apply_grain                      = _filmGrain ? 1u : 0u,
				.reserved                         = 0,
			},
			.frame_type           = StdVideoAV1FrameType(fh.frame_type),
			.current_frame_id     = uint32_t(fh.current_frame_id),
			.OrderHint            = uint8_t(fh.order_hint),
			.primary_ref_frame    = uint8_t(fh.primary_ref_frame),
			.refresh_frame_flags  = uint8_t(fh.refresh_frame_flags),
			.reserved1            = 0,
			.interpolation_filter = StdVideoAV1InterpolationFilter(fh.interpolation_filter),
			.TxMode               = StdVideoAV1TxMode(fh.TxMode),
			.delta_q_res          = uint8_t(fh.delta_q_res),
			.delta_lf_res         = uint8_t(fh.delta_lf_res),
			.SkipModeFrame        = { uint8_t(fh.SkipModeFrame[0]), uint8_t(fh.SkipModeFrame[1]) },
			.coded_denom          = uint8_t(fh.coded_denom),
			.reserved2            = {},
			.OrderHints           = {},
			.expectedFrameId      = {},
			.pTileInfo            = &_out.tileInfo,
			.pQuantization        = &_out.quantization,
			.pSegmentation        = &_out.segmentation,
			.pLoopFilter          = &_out.loopFilter,
			.pCDEF                = &_out.cdef,
			.pLoopRestoration     = &_out.loopRestoration,
			.pGlobalMotion        = &_out.globalMotion,
			.pFilmGrain           = _filmGrain ? &_out.filmGrain : NULL,
		};

		for (uint32_t ii = 0; ii < av1::TOTAL_REFS_PER_FRAME; ++ii)
		{
			_out.picture.OrderHints[ii] = uint8_t(fh.OrderHints[ii]);
		}

		for (uint32_t ii = 0; ii < av1::REFS_PER_FRAME; ++ii)
		{
			_out.picture.expectedFrameId[ii] = uint32_t(fh.expectedFrameId[ii]);
		}
	}

	static void toStdReferenceInfo(StdVideoDecodeAV1ReferenceInfo& _out, const av1::FrameHeader& _fh)
	{
		_out =
		{
			.flags =
			{
				.disable_frame_end_update_cdf = uint32_t(_fh.disable_frame_end_update_cdf),
				.segmentation_enabled         = uint32_t(_fh.segmentation.segmentation_enabled),
				.reserved                     = 0,
			},
			.frame_type       = uint8_t(_fh.frame_type),
			.RefFrameSignBias = 0,
			.OrderHint        = uint8_t(_fh.order_hint),
			.SavedOrderHints  = {},
		};

		for (uint32_t ii = 0; ii < av1::TOTAL_REFS_PER_FRAME; ++ii)
		{
			_out.RefFrameSignBias    = uint8_t(_out.RefFrameSignBias | (_fh.RefFrameSignBias[ii] << ii) );
			_out.SavedOrderHints[ii] = uint8_t(_fh.OrderHints[ii]);
		}
	}

	struct Vp9StdPicture
	{
		StdVideoDecodeVP9PictureInfo picture;
		StdVideoVP9ColorConfig       colorConfig;
		StdVideoVP9LoopFilter        loopFilter;
		StdVideoVP9Segmentation      segmentation;
	};

	static void toStdPicture(Vp9StdPicture& _out, const vp9::FrameHeader& _fh)
	{
		bx::memSet(&_out, 0, sizeof(_out) );

		_out.colorConfig =
		{
			.flags         = { .color_range = uint32_t(_fh.color_config.color_range), .reserved = 0 },
			.BitDepth      = uint8_t(_fh.color_config.BitDepth),
			.subsampling_x = uint8_t(_fh.color_config.subsampling_x),
			.subsampling_y = uint8_t(_fh.color_config.subsampling_y),
			.reserved1     = 0,
			.color_space   = StdVideoVP9ColorSpace(_fh.color_config.color_space),
		};

		StdVideoVP9LoopFilter& loopFilter = _out.loopFilter;
		loopFilter.flags.loop_filter_delta_enabled = uint32_t(_fh.loop_filter.loop_filter_delta_enabled);
		loopFilter.flags.loop_filter_delta_update  = uint32_t(_fh.loop_filter.loop_filter_delta_update);
		loopFilter.loop_filter_level               = uint8_t(_fh.loop_filter.loop_filter_level);
		loopFilter.loop_filter_sharpness           = uint8_t(_fh.loop_filter.loop_filter_sharpness);

		for (uint32_t ii = 0; ii < vp9::MAX_REF_FRAMES; ++ii)
		{
			loopFilter.update_ref_delta           = uint8_t(loopFilter.update_ref_delta | (_fh.loop_filter.update_ref_delta[ii] << ii) );
			loopFilter.loop_filter_ref_deltas[ii] = int8_t(_fh.loop_filter.loop_filter_ref_deltas[ii]);
		}

		for (uint32_t ii = 0; ii < vp9::LOOP_FILTER_ADJUSTMENTS; ++ii)
		{
			loopFilter.update_mode_delta           = uint8_t(loopFilter.update_mode_delta | (_fh.loop_filter.update_mode_delta[ii] << ii) );
			loopFilter.loop_filter_mode_deltas[ii] = int8_t(_fh.loop_filter.loop_filter_mode_deltas[ii]);
		}

		StdVideoVP9Segmentation& segmentation = _out.segmentation;
		segmentation.flags.segmentation_update_map          = uint32_t(_fh.segmentation.segmentation_update_map);
		segmentation.flags.segmentation_temporal_update     = uint32_t(_fh.segmentation.segmentation_temporal_update);
		segmentation.flags.segmentation_update_data         = uint32_t(_fh.segmentation.segmentation_update_data);
		segmentation.flags.segmentation_abs_or_delta_update = uint32_t(_fh.segmentation.segmentation_abs_or_delta_update);

		for (uint32_t ii = 0; ii < vp9::MAX_SEGMENTATION_TREE_PROBS; ++ii)
		{
			segmentation.segmentation_tree_probs[ii] = uint8_t(_fh.segmentation.segmentation_tree_probs[ii]);
		}

		for (uint32_t ii = 0; ii < vp9::MAX_SEGMENTATION_PRED_PROBS; ++ii)
		{
			segmentation.segmentation_pred_prob[ii] = uint8_t(_fh.segmentation.segmentation_pred_prob[ii]);
		}

		for (uint32_t ii = 0; ii < vp9::MAX_SEGMENTS; ++ii)
		{
			for (uint32_t jj = 0; jj < vp9::SEG_LVL_MAX; ++jj)
			{
				segmentation.FeatureEnabled[ii]  = uint8_t(segmentation.FeatureEnabled[ii] | (_fh.segmentation.FeatureEnabled[ii][jj] << jj) );
				segmentation.FeatureData[ii][jj] = int16_t(_fh.segmentation.FeatureData[ii][jj]);
			}
		}

		uint8_t signBiasMask = 0;

		for (uint32_t ii = 0; ii < vp9::MAX_REF_FRAMES; ++ii)
		{
			signBiasMask = uint8_t(signBiasMask | (_fh.ref_frame_sign_bias[ii] << ii) );
		}

		_out.picture =
		{
			.flags =
			{
				.error_resilient_mode         = uint32_t(_fh.error_resilient_mode),
				.intra_only                   = uint32_t(_fh.intra_only),
				.allow_high_precision_mv      = uint32_t(_fh.allow_high_precision_mv),
				.refresh_frame_context        = uint32_t(_fh.refresh_frame_context),
				.frame_parallel_decoding_mode = uint32_t(_fh.frame_parallel_decoding_mode),
				.segmentation_enabled         = uint32_t(_fh.segmentation.segmentation_enabled),
				.show_frame                   = uint32_t(_fh.show_frame),
				.UsePrevFrameMvs              = uint32_t(_fh.UsePrevFrameMvs),
				.reserved                     = 0,
			},
			.profile                  = StdVideoVP9Profile(_fh.Profile),
			.frame_type               = StdVideoVP9FrameType(_fh.frame_type),
			.frame_context_idx        = uint8_t(_fh.frame_context_idx),
			.reset_frame_context      = uint8_t(_fh.reset_frame_context),
			.refresh_frame_flags      = uint8_t(_fh.refresh_frame_flags),
			.ref_frame_sign_bias_mask = signBiasMask,
			.interpolation_filter     = StdVideoVP9InterpolationFilter(_fh.interpolation_filter),
			.base_q_idx               = uint8_t(_fh.quantization.base_q_idx),
			.delta_q_y_dc             = int8_t(_fh.quantization.delta_q_y_dc),
			.delta_q_uv_dc            = int8_t(_fh.quantization.delta_q_uv_dc),
			.delta_q_uv_ac            = int8_t(_fh.quantization.delta_q_uv_ac),
			.tile_cols_log2           = uint8_t(_fh.tile_cols_log2),
			.tile_rows_log2           = uint8_t(_fh.tile_rows_log2),
			.reserved1                = {},
			.pColorConfig             = &_out.colorConfig,
			.pLoopFilter              = &_out.loopFilter,
			.pSegmentation            = &_out.segmentation,
		};
	}

	static void toStdScalingLists(
		  StdVideoH264ScalingLists& _out
		, const int (&_present)[8]
		, const int (&_useDefault4x4)[6]
		, const int (&_useDefault8x8)[2]
		, const int (&_lists4x4)[6][16]
		, const int (&_lists8x8)[2][64]
		)
	{
		_out = {};

		for (uint32_t ii = 0; ii < 8; ++ii)
		{
			const bool useDefault = 0 != (ii < 6 ? _useDefault4x4[ii] : _useDefault8x8[ii - 6]);

			_out.scaling_list_present_mask       = uint16_t(_out.scaling_list_present_mask       | ( (0 != _present[ii] ? 1 : 0) << ii) );
			_out.use_default_scaling_matrix_mask = uint16_t(_out.use_default_scaling_matrix_mask | ( (useDefault        ? 1 : 0) << ii) );
		}

		for (uint32_t ii = 0; ii < 6; ++ii)
		{
			for (uint32_t jj = 0; jj < 16; ++jj)
			{
				_out.ScalingList4x4[ii][jj] = uint8_t(_lists4x4[ii][jj]);
			}
		}

		for (uint32_t ii = 0; ii < 2; ++ii)
		{
			for (uint32_t jj = 0; jj < 64; ++jj)
			{
				_out.ScalingList8x8[ii][jj] = uint8_t(_lists8x8[ii][jj]);
			}
		}
	}

	struct H264Slot
	{
		uint8_t fields;
		bool    fieldCoded;
	};

	static VkVideoCodecOperationFlagBitsKHR getVideoCodecOperation(VideoCodec::Enum _codec)
	{
		switch (_codec)
		{
		case VideoCodec::H264: return VK_VIDEO_CODEC_OPERATION_DECODE_H264_BIT_KHR;
		case VideoCodec::H265: return VK_VIDEO_CODEC_OPERATION_DECODE_H265_BIT_KHR;
		case VideoCodec::AV1:  return VK_VIDEO_CODEC_OPERATION_DECODE_AV1_BIT_KHR;
		default:               return VK_VIDEO_CODEC_OPERATION_DECODE_VP9_BIT_KHR;
		}
	}

	union VideoCodecProfileInfo
	{
		VkVideoDecodeH264ProfileInfoKHR h264;
		VkVideoDecodeH265ProfileInfoKHR h265;
		VkVideoDecodeAV1ProfileInfoKHR  av1;
		VkVideoDecodeVP9ProfileInfoKHR  vp9;
	};

	static void initVideoProfile(
		  VkVideoProfileInfoKHR&           _out
		, VideoCodecProfileInfo&           _codecProfile
		, VideoCodec::Enum                 _codec
		, int32_t                          _profile
		, VkVideoChromaSubsamplingFlagsKHR _chroma
		, VkVideoComponentBitDepthFlagsKHR _bitDepth
		, bool                             _interlaced
		, bool                             _filmGrain
		)
	{
		bx::memSet(&_codecProfile, 0, sizeof(_codecProfile) );

		switch (_codec)
		{
		case VideoCodec::H264:
			_codecProfile.h264 =
			{
				.sType         = VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_PROFILE_INFO_KHR,
				.pNext         = NULL,
				.stdProfileIdc = StdVideoH264ProfileIdc(_profile),
				.pictureLayout = _interlaced
					? VK_VIDEO_DECODE_H264_PICTURE_LAYOUT_INTERLACED_INTERLEAVED_LINES_BIT_KHR
					: VK_VIDEO_DECODE_H264_PICTURE_LAYOUT_PROGRESSIVE_KHR
					,
			};
			break;

		case VideoCodec::H265:
			_codecProfile.h265 =
			{
				.sType         = VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_PROFILE_INFO_KHR,
				.pNext         = NULL,
				.stdProfileIdc = StdVideoH265ProfileIdc(_profile),
			};
			break;

		case VideoCodec::AV1:
			_codecProfile.av1 =
			{
				.sType            = VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_PROFILE_INFO_KHR,
				.pNext            = NULL,
				.stdProfile       = StdVideoAV1Profile(_profile),
				.filmGrainSupport = _filmGrain ? VK_TRUE : VK_FALSE,
			};
			break;

		default:
			_codecProfile.vp9 =
			{
				.sType      = VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_PROFILE_INFO_KHR,
				.pNext      = NULL,
				.stdProfile = StdVideoVP9Profile(_profile),
			};
			break;
		}

		_out =
		{
			.sType               = VK_STRUCTURE_TYPE_VIDEO_PROFILE_INFO_KHR,
			.pNext               = &_codecProfile,
			.videoCodecOperation = getVideoCodecOperation(_codec),
			.chromaSubsampling   = _chroma,
			.lumaBitDepth        = _bitDepth,
			.chromaBitDepth      = _bitDepth,
		};
	}

	struct VideoDecoderVK
	{
		static constexpr uint32_t kNumDpbSlots           = 32;
		static constexpr uint32_t kMaxSessionMemory      = 8;
		static constexpr uint32_t kCopyRingSize          = 16;
		static constexpr uint32_t kYuvDescriptorRingSize = 4;
		static constexpr uint32_t kNumConfigs            = 32;
		static constexpr uint32_t kConfigStride          = 256;

		struct ReorderedPicture
		{
			ReorderedPicture()
				: image(VK_NULL_HANDLE)
				, memory(VK_NULL_HANDLE)
				, yView(VK_NULL_HANDLE)
				, cbcrView(VK_NULL_HANDLE)
				, layout(VK_IMAGE_LAYOUT_UNDEFINED)
				, ptsUs(0)
				, displayOrder(-1)
				, width(0)
				, height(0)
				, format(VK_FORMAT_UNDEFINED)
				, config(0)
			{
			}

			VkImage        image;
			VkDeviceMemory memory;
			VkImageView    yView;
			VkImageView    cbcrView;
			VkImageLayout  layout;
			int64_t        ptsUs;
			int32_t        displayOrder;
			uint32_t       width;
			uint32_t       height;
			VkFormat       format;
			uint32_t       config;
		};

		typedef VideoStreamDesc StreamConfig;

		template <typename SequenceT>
		static void makeConfig(StreamConfig& _out, const SequenceT& _seq)
		{
			getVideoStreamDesc(_out, _seq);

			if (VideoCodec::H264 == _out.codec)
			{
				_out.numRefs *= 2;
			}
		}

		bool hasFilmGrain() const
		{
			return true
				&& VideoCodec::AV1 == m_codec
				&& VK_TRUE == m_codecProfile.av1.filmGrainSupport
				;
		}

		bool isCurrentConfig(const StreamConfig& _config) const
		{
			return true
				&& VK_NULL_HANDLE != m_videoSession
				&& 0 == bx::memCmp(&_config, &m_streamConfig, sizeof(StreamConfig) )
				;
		}

		VideoDecoderVK()
			: m_created(false)
			, m_dstWidth(0)
			, m_dstHeight(0)
			, m_codedWidth(0)
			, m_codedHeight(0)
			, m_numDpbSlots(kNumDpbSlots)
			, m_nextSlot(0)
			, m_currentSlot(0)
			, m_displayOrderNext(0)
			, m_displayedSlot(-1)
			, m_prevDisplayedSlot(-1)
			, m_initFlags(0)
			, m_cachedAuBytes(0)
			, m_codec(VideoCodec::H264)
			, m_h264ReorderSlot(0)
			, m_renderer(NULL)
			, m_videoSession(VK_NULL_HANDLE)
			, m_sessionParams(VK_NULL_HANDLE)
			, m_numSessionMemory(0)
			, m_maxActiveRefs(0)
			, m_dpbCoincide(false)
			, m_decodeOutputImage(VK_NULL_HANDLE)
			, m_decodeOutputImageMemory(VK_NULL_HANDLE)
			, m_decodeOutputImageView(VK_NULL_HANDLE)
			, m_numDecodeOutputs(0)
			, m_format(VK_FORMAT_G8_B8R8_2PLANE_420_UNORM)
			, m_bitstreamBuffer(VK_NULL_HANDLE)
			, m_bitstreamBufferMemory(VK_NULL_HANDLE)
			, m_bitstreamBufferSize(0)
			, m_bitstreamMapped(NULL)
			, m_bitstreamAlignment(1)
			, m_yuvToRgbBuffer(VK_NULL_HANDLE)
			, m_yuvToRgbBufferMemory(VK_NULL_HANDLE)
			, m_yuvToRgbMapped(NULL)
			, m_config(0)
			, m_videoCommandPool(VK_NULL_HANDLE)
			, m_videoCommandBuffer(VK_NULL_HANDLE)
			, m_videoFence(VK_NULL_HANDLE)
			, m_copyCommandPool(VK_NULL_HANDLE)
			, m_copyControl(kCopyRingSize)
			, m_lastCopyRingIdx(0)
			, m_haveCopyInFlight(false)
			, m_yuvDescriptorPool(VK_NULL_HANDLE)
			, m_yuvDescriptorIndex(0)
			, m_firstDecode(true)
		{
			bx::memSet(&m_picture, 0, sizeof(m_picture) );
			bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );
			bx::memSet(m_spsArray, 0, sizeof(m_spsArray) );
			bx::memSet(m_ppsArray, 0, sizeof(m_ppsArray) );
			bx::memSet(m_spsValid, 0, sizeof(m_spsValid) );
			bx::memSet(m_ppsValid, 0, sizeof(m_ppsValid) );
			bx::memSet(&m_h265, 0, sizeof(m_h265) );
			resetH264Dpb(m_h264Dpb);
			bx::memSet(m_h264Slots, 0, sizeof(m_h264Slots) );
			resetH265Dpb(m_h265Dpb);
			bx::memSet(&m_av1, 0, sizeof(m_av1) );
			bx::memSet(&m_av1SessionSeq, 0, sizeof(m_av1SessionSeq) );
			bx::memSet(&m_vp9, 0, sizeof(m_vp9) );
			bx::memSet(&m_vp9Sequence, 0, sizeof(m_vp9Sequence) );
			bx::memSet(m_sessionMemory, 0, sizeof(m_sessionMemory) );
			bx::memSet(&m_codecProfile, 0, sizeof(m_codecProfile) );
			bx::memSet(&m_videoProfile, 0, sizeof(m_videoProfile) );
			bx::memSet(&m_codedExtent, 0, sizeof(m_codedExtent) );
			bx::memSet(&m_minCodedExtent, 0, sizeof(m_minCodedExtent) );
			bx::memSet(&m_maxCodedExtent, 0, sizeof(m_maxCodedExtent) );
			bx::memSet(m_slotExtent, 0, sizeof(m_slotExtent) );
			bx::memSet(&m_stdHeaderVersion, 0, sizeof(m_stdHeaderVersion) );
			bx::memSet(m_yuvDescriptorSet, 0, sizeof(m_yuvDescriptorSet) );
			bx::memSet(m_copyCommandBufferRing, 0, sizeof(m_copyCommandBufferRing) );
			bx::memSet(m_copyFenceRing, 0, sizeof(m_copyFenceRing) );
			bx::memSet(m_videoSemaphoreRing, 0, sizeof(m_videoSemaphoreRing) );

			m_dpbImage       = VK_NULL_HANDLE;
			m_dpbImageMemory = VK_NULL_HANDLE;
			m_dpbImageView   = VK_NULL_HANDLE;

			for (uint32_t ii = 0; ii < kNumDpbSlots; ++ii)
			{
				m_dpbLayouts[ii]          = VK_IMAGE_LAYOUT_UNDEFINED;
				m_decodeOutputLayouts[ii] = VK_IMAGE_LAYOUT_UNDEFINED;
				m_distinctOutput[ii]      = false;
			}
		}

		bool create(const VideoDecoderInit& _init, RendererContextVK* _renderer, uint16_t _width, uint16_t _height)
		{
			m_renderer      = _renderer;
			m_initFlags     = _init.flags;
			m_cachedAuBytes = (0 != _init.cachedAuBytes) ? _init.cachedAuBytes : (4u << 20);

			m_auQueue.configure(m_cachedAuBytes, 0 != (m_initFlags & BGFX_VIDEO_DECODER_INIT_RETAIN) );

			if (VideoCodec::H264 != _init.codec
			&&  VideoCodec::H265 != _init.codec
			&&  VideoCodec::AV1  != _init.codec
			&&  VideoCodec::VP9  != _init.codec)
			{
				BX_TRACE("VideoDecoderVK: codec %d not yet supported.", _init.codec);
				return false;
			}

			if (NULL == _init.parameterSets
			||  0    == _init.parameterSetsSize)
			{
				BX_TRACE("VideoDecoderVK: empty parameter sets.");
				return false;
			}

			if (NULL       == vkCmdBeginVideoCodingKHR
			||  NULL       == vkCmdDecodeVideoKHR
			||  NULL       == vkCreateVideoSessionKHR
			||  UINT32_MAX == s_videoVK.videoDecodeQueueFamily
			   )
			{
				BX_TRACE("VideoDecoderVK: VK_KHR_video decode entry points/queue are unavailable.");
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
					BX_TRACE("VideoDecoderVK: no decodable H.265 SPS/PPS in parameter sets (8 or 10-bit 4:2:0 only).");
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
					BX_TRACE("VideoDecoderVK: no decodable AV1 sequence header in parameter sets (8 or 10-bit 4:2:0 only).");
					return false;
				}

				makeConfig(config, m_av1.seq);
			}
			else if (VideoCodec::VP9 == m_codec)
			{
				if (!peekVp9Sequence(_init.parameterSets, _init.parameterSetsSize, m_vp9Sequence)
				||  !isVp9SequenceDecodable(m_vp9Sequence) )
				{
					BX_TRACE("VideoDecoderVK: no decodable VP9 key frame in parameter sets (8 or 10-bit 4:2:0 only).");
					return false;
				}

				makeConfig(config, m_vp9Sequence);
			}
			else
			{
				h264::SPS spsActive = {};
				h264::PPS ppsActive = {};

				if (!bgfx::parseParameterSets(
					  m_spsArray
					, BX_COUNTOF(m_spsArray)
					, m_ppsArray
					, BX_COUNTOF(m_ppsArray)
					, spsActive
					, ppsActive
					, _init.parameterSets
					, _init.parameterSetsSize
					, m_spsValid
					, m_ppsValid
					) )
				{
					BX_TRACE("VideoDecoderVK: failed to parse SPS/PPS.");
					return false;
				}

				if (!isH264SpsDecodable(spsActive) )
				{
					BX_TRACE("VideoDecoderVK: only 8-bit 4:2:0/NV12 H.264 is supported.");
					return false;
				}

				makeConfig(config, spsActive);
			}

			m_dstWidth  = _width;
			m_dstHeight = _height;

			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			{
				VkBufferCreateInfo bi
				{
					.sType                 = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
					.pNext                 = NULL,
					.flags                 = 0,
					.size                  = kNumConfigs*kConfigStride,
					.usage                 = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
					.sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
					.queueFamilyIndexCount = 0,
					.pQueueFamilyIndices   = NULL,
				};
				VkResult result = vkCreateBuffer(device, &bi, allocCb, &m_yuvToRgbBuffer);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkCreateBuffer(YUV->RGB) failed (%d).", result);
					return false;
				}

				VkMemoryRequirements req = {};
				vkGetBufferMemoryRequirements(device, m_yuvToRgbBuffer, &req);

				const int32_t typeIdx = videoSelectMemoryType(
					  m_renderer
					, req.memoryTypeBits
					, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
					);

				if (-1 == typeIdx)
				{
					BX_TRACE("VideoDecoderVK: no host-visible memory type for YUV->RGB buffer.");
					return false;
				}

				VkMemoryAllocateInfo ai
				{
					.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
					.pNext           = NULL,
					.allocationSize  = req.size,
					.memoryTypeIndex = uint32_t(typeIdx),
				};
				result = vkAllocateMemory(device, &ai, allocCb, &m_yuvToRgbBufferMemory);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkAllocateMemory(YUV->RGB) failed (%d).", result);
					return false;
				}

				vkBindBufferMemory(device, m_yuvToRgbBuffer, m_yuvToRgbBufferMemory, 0);

				void* data = NULL;
				result = vkMapMemory(device, m_yuvToRgbBufferMemory, 0, VK_WHOLE_SIZE, 0, &data);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkMapMemory(YUV->RGB) failed (%d).", result);
					return false;
				}

				m_yuvToRgbMapped = (uint8_t*)data;
			}

			{
				VkCommandPoolCreateInfo pci
				{
					.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
					.pNext            = NULL,
					.flags            = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
					.queueFamilyIndex = s_videoVK.videoDecodeQueueFamily,
				};
				VkResult result = vkCreateCommandPool(device, &pci, allocCb, &m_videoCommandPool);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkCreateCommandPool(video) failed (%d).", result);
					return false;
				}

				VkCommandBufferAllocateInfo cbi
				{
					.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
					.pNext              = NULL,
					.commandPool        = m_videoCommandPool,
					.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
					.commandBufferCount = 1,
				};
				result = vkAllocateCommandBuffers(device, &cbi, &m_videoCommandBuffer);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkAllocateCommandBuffers(video) failed (%d).", result);
					return false;
				}

				VkFenceCreateInfo fci
				{
					.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
					.pNext = NULL,
					.flags = VK_FENCE_CREATE_SIGNALED_BIT,
				};
				result = vkCreateFence(device, &fci, allocCb, &m_videoFence);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkCreateFence(video) failed (%d).", result);
					return false;
				}
			}

			{
				VkCommandPoolCreateInfo pci
				{
					.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
					.pNext            = NULL,
					.flags            = 0
						| VK_COMMAND_POOL_CREATE_TRANSIENT_BIT
						| VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT
						,
					.queueFamilyIndex = s_videoVK.globalQueueFamily,
				};
				VkResult result = vkCreateCommandPool(device, &pci, allocCb, &m_copyCommandPool);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkCreateCommandPool(copy) failed (%d).", result);
					return false;
				}

				VkCommandBufferAllocateInfo cbi
				{
					.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
					.pNext              = NULL,
					.commandPool        = m_copyCommandPool,
					.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
					.commandBufferCount = kCopyRingSize,
				};
				result = vkAllocateCommandBuffers(device, &cbi, m_copyCommandBufferRing);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkAllocateCommandBuffers(copy ring) failed (%d).", result);
					return false;
				}

				VkFenceCreateInfo cfci
				{
					.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
					.pNext = NULL,
					.flags = VK_FENCE_CREATE_SIGNALED_BIT,
				};

				for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
				{
					result = vkCreateFence(device, &cfci, allocCb, &m_copyFenceRing[ii]);

					if (VK_SUCCESS != result)
					{
						BX_TRACE("VideoDecoderVK: vkCreateFence(copy ring) failed (%d).", result);
						return false;
					}
				}

				VkSemaphoreCreateInfo sci
				{
					.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
					.pNext = NULL,
					.flags = 0,
				};

				for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
				{
					result = vkCreateSemaphore(device, &sci, allocCb, &m_videoSemaphoreRing[ii]);

					if (VK_SUCCESS != result)
					{
						BX_TRACE("VideoDecoderVK: vkCreateSemaphore(video ring) failed (%d).", result);
						return false;
					}
				}

				m_copyControl.reset();
			}

			if (!configure(config) )
			{
				return false;
			}

			m_created = true;

			return true;
		}

		void waitForIdle()
		{
			vkQueueWaitIdle(s_videoVK.videoDecodeQueue);
			vkQueueWaitIdle(s_videoVK.globalQueue);
			m_haveCopyInFlight = false;
		}

		void releaseVideoSession()
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			if (VK_NULL_HANDLE != m_sessionParams)
			{
				vkDestroyVideoSessionParametersKHR(device, m_sessionParams, allocCb);
				m_sessionParams = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_videoSession)
			{
				vkDestroyVideoSessionKHR(device, m_videoSession, allocCb);
				m_videoSession = VK_NULL_HANDLE;
			}

			for (uint32_t ii = 0; ii < m_numSessionMemory; ++ii)
			{
				if (VK_NULL_HANDLE != m_sessionMemory[ii])
				{
					vkFreeMemory(device, m_sessionMemory[ii], allocCb);
					m_sessionMemory[ii] = VK_NULL_HANDLE;
				}
			}

			m_numSessionMemory = 0;
		}

		bool createVideoSession()
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			VkVideoSessionCreateInfoKHR sessionCi
			{
				.sType                      = VK_STRUCTURE_TYPE_VIDEO_SESSION_CREATE_INFO_KHR,
				.pNext                      = NULL,
				.queueFamilyIndex           = s_videoVK.videoDecodeQueueFamily,
				.flags                      = 0,
				.pVideoProfile              = &m_videoProfile,
				.pictureFormat              = m_format,
				.maxCodedExtent             = m_maxCodedExtent,
				.referencePictureFormat     = m_format,
				.maxDpbSlots                = m_numDpbSlots,
				.maxActiveReferencePictures = bx::min<uint32_t>(m_streamConfig.numRefs, m_maxActiveRefs),
				.pStdHeaderVersion          = &m_stdHeaderVersion,
			};

			VkResult result = vkCreateVideoSessionKHR(device, &sessionCi, allocCb, &m_videoSession);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateVideoSessionKHR failed (%d).", result);
				return false;
			}

			uint32_t reqCount = 0;
			vkGetVideoSessionMemoryRequirementsKHR(device, m_videoSession, &reqCount, NULL);

			if (reqCount > kMaxSessionMemory)
			{
				BX_TRACE("VideoDecoderVK: too many session memory requirements (%u > %u).", reqCount, kMaxSessionMemory);
				return false;
			}

			VkVideoSessionMemoryRequirementsKHR reqs[kMaxSessionMemory] = {};

			for (uint32_t ii = 0; ii < reqCount; ++ii)
			{
				reqs[ii].sType = VK_STRUCTURE_TYPE_VIDEO_SESSION_MEMORY_REQUIREMENTS_KHR;
			}

			vkGetVideoSessionMemoryRequirementsKHR(device, m_videoSession, &reqCount, reqs);

			VkBindVideoSessionMemoryInfoKHR binds[kMaxSessionMemory] = {};

			for (uint32_t ii = 0; ii < reqCount; ++ii)
			{
				VkMemoryAllocateInfo ai
				{
					.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
					.pNext           = NULL,
					.allocationSize  = reqs[ii].memoryRequirements.size,
					.memoryTypeIndex = uint32_t(videoSelectMemoryType(m_renderer, reqs[ii].memoryRequirements.memoryTypeBits, 0) ),
				};

				result = vkAllocateMemory(device, &ai, allocCb, &m_sessionMemory[ii]);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkAllocateMemory[%u] failed (%d).", ii, result);
					return false;
				}

				m_numSessionMemory = ii + 1;

				binds[ii] =
				{
					.sType           = VK_STRUCTURE_TYPE_BIND_VIDEO_SESSION_MEMORY_INFO_KHR,
					.pNext           = NULL,
					.memoryBindIndex = reqs[ii].memoryBindIndex,
					.memory          = m_sessionMemory[ii],
					.memoryOffset    = 0,
					.memorySize      = ai.allocationSize,
				};
			}

			if (0 < reqCount)
			{
				result = vkBindVideoSessionMemoryKHR(device, m_videoSession, reqCount, binds);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkBindVideoSessionMemoryKHR failed (%d).", result);
					return false;
				}
			}

			return createSessionParameters();
		}

		void recreateVideoSession()
		{
			waitForIdle();
			releaseVideoSession();

			if (!createVideoSession() )
			{
				releaseVideoSession();
			}

			m_firstDecode = true;
		}

		void beginSequence(bool _newSequence)
		{
			if (_newSequence
			&&  !m_firstDecode
			&&  BGFX_PCI_ID_INTEL == s_videoVK.vendorId)
			{
				recreateVideoSession();
			}
		}

		void releaseImages()
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			if (VK_NULL_HANDLE != m_bitstreamBufferMemory
			&&  NULL != m_bitstreamMapped)
			{
				vkUnmapMemory(device, m_bitstreamBufferMemory);
				m_bitstreamMapped = NULL;
			}

			if (VK_NULL_HANDLE != m_bitstreamBuffer)
			{
				vkDestroyBuffer(device, m_bitstreamBuffer, allocCb);
				m_bitstreamBuffer = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_bitstreamBufferMemory)
			{
				vkFreeMemory(device, m_bitstreamBufferMemory, allocCb);
				m_bitstreamBufferMemory = VK_NULL_HANDLE;
			}

			m_bitstreamBufferSize = 0;

			if (VK_NULL_HANDLE != m_decodeOutputImageView)
			{
				vkDestroyImageView(device, m_decodeOutputImageView, allocCb);
				m_decodeOutputImageView = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_decodeOutputImage)
			{
				vkDestroyImage(device, m_decodeOutputImage, allocCb);
				m_decodeOutputImage = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_decodeOutputImageMemory)
			{
				vkFreeMemory(device, m_decodeOutputImageMemory, allocCb);
				m_decodeOutputImageMemory = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_dpbImageView)
			{
				vkDestroyImageView(device, m_dpbImageView, allocCb);
				m_dpbImageView = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_dpbImage)
			{
				vkDestroyImage(device, m_dpbImage, allocCb);
				m_dpbImage = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_dpbImageMemory)
			{
				vkFreeMemory(device, m_dpbImageMemory, allocCb);
				m_dpbImageMemory = VK_NULL_HANDLE;
			}
		}

		bool createImage(const VkImageCreateInfo& _ci, VkImageViewType _viewType, VkImageUsageFlags _viewUsage, VkImage& _image, VkDeviceMemory& _memory, VkImageView& _view)
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			VkResult result = vkCreateImage(device, &_ci, allocCb, &_image);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateImage failed (%d).", result);
				return false;
			}

			VkMemoryRequirements req = {};
			vkGetImageMemoryRequirements(device, _image, &req);

			VkMemoryAllocateInfo ai
			{
				.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
				.pNext           = NULL,
				.allocationSize  = req.size,
				.memoryTypeIndex = uint32_t(videoSelectMemoryType(m_renderer, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) ),
			};
			result = vkAllocateMemory(device, &ai, allocCb, &_memory);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkAllocateMemory(image) failed (%d).", result);
				return false;
			}

			vkBindImageMemory(device, _image, _memory, 0);

			VkImageViewUsageCreateInfo viewUsage
			{
				.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO,
				.pNext = NULL,
				.usage = _viewUsage,
			};

			VkImageViewCreateInfo vci
			{
				.sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.pNext            = &viewUsage,
				.flags            = 0,
				.image            = _image,
				.viewType         = _viewType,
				.format           = _ci.format,
				.components       = {},
				.subresourceRange =
				{
					.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
					.baseMipLevel   = 0,
					.levelCount     = 1,
					.baseArrayLayer = 0,
					.layerCount     = _ci.arrayLayers,
				},
			};
			result = vkCreateImageView(device, &vci, allocCb, &_view);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateImageView failed (%d).", result);
				return false;
			}

			return true;
		}

		bool createImages()
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			VkVideoProfileListInfoKHR profileList
			{
				.sType        = VK_STRUCTURE_TYPE_VIDEO_PROFILE_LIST_INFO_KHR,
				.pNext        = NULL,
				.profileCount = 1,
				.pProfiles    = &m_videoProfile,
			};

			const uint32_t videoSharedQueueFamilies[] =
			{
				s_videoVK.globalQueueFamily,
				s_videoVK.videoDecodeQueueFamily,
			};

			const bool isMultiQueue = s_videoVK.globalQueueFamily != s_videoVK.videoDecodeQueueFamily;
			const VkSharingMode videoSharingMode  = isMultiQueue ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE;
			const uint32_t videoSharedQueueCount  = isMultiQueue ? uint32_t(BX_COUNTOF(videoSharedQueueFamilies) ) : 0u;
			const uint32_t* videoSharedQueuePtr   = isMultiQueue ? videoSharedQueueFamilies : NULL;

			{
				const VkImageUsageFlags dpbViewUsage = m_dpbCoincide
					? VkImageUsageFlags(VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR | VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR)
					: VkImageUsageFlags(VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR)
					;

				const VkImageCreateInfo ci
				{
					.sType                 = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
					.pNext                 = &profileList,
					.flags                 = 0,
					.imageType             = VK_IMAGE_TYPE_2D,
					.format                = m_format,
					.extent                = { m_codedExtent.width, m_codedExtent.height, 1 },
					.mipLevels             = 1,
					.arrayLayers           = m_numDpbSlots,
					.samples               = VK_SAMPLE_COUNT_1_BIT,
					.tiling                = VK_IMAGE_TILING_OPTIMAL,
					.usage                 = m_dpbCoincide ? dpbViewUsage | VK_IMAGE_USAGE_TRANSFER_SRC_BIT : dpbViewUsage,
					.sharingMode           = m_dpbCoincide ? videoSharingMode      : VK_SHARING_MODE_EXCLUSIVE,
					.queueFamilyIndexCount = m_dpbCoincide ? videoSharedQueueCount : 0u,
					.pQueueFamilyIndices   = m_dpbCoincide ? videoSharedQueuePtr   : NULL,
					.initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED,
				};

				if (!createImage(ci, VK_IMAGE_VIEW_TYPE_2D_ARRAY, dpbViewUsage, m_dpbImage, m_dpbImageMemory, m_dpbImageView) )
				{
					BX_TRACE("VideoDecoderVK: DPB image create failed.");
					return false;
				}
			}

			if (0 != m_numDecodeOutputs)
			{
				const VkImageCreateInfo ci
				{
					.sType                 = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
					.pNext                 = &profileList,
					.flags                 = VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT,
					.imageType             = VK_IMAGE_TYPE_2D,
					.format                = m_format,
					.extent                = { m_codedExtent.width, m_codedExtent.height, 1 },
					.mipLevels             = 1,
					.arrayLayers           = m_numDecodeOutputs,
					.samples               = VK_SAMPLE_COUNT_1_BIT,
					.tiling                = VK_IMAGE_TILING_OPTIMAL,
					.usage                 = 0
						| VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR
						| VK_IMAGE_USAGE_TRANSFER_SRC_BIT
						,
					.sharingMode           = videoSharingMode,
					.queueFamilyIndexCount = videoSharedQueueCount,
					.pQueueFamilyIndices   = videoSharedQueuePtr,
					.initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED,
				};

				if (!createImage(ci, 1 < m_numDecodeOutputs ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR, m_decodeOutputImage, m_decodeOutputImageMemory, m_decodeOutputImageView) )
				{
					BX_TRACE("VideoDecoderVK: decode output image create failed.");
					return false;
				}
			}

			{
				const VkDeviceSize pixelFootprint = VkDeviceSize(m_codedWidth) * VkDeviceSize(m_codedHeight) * 3 / 2;
				m_bitstreamBufferSize = bx::max<VkDeviceSize>(4 * 1024 * 1024, pixelFootprint);
				m_bitstreamBufferSize = bx::alignUp<VkDeviceSize>(m_bitstreamBufferSize, size_t(m_bitstreamAlignment) );

				VkBufferCreateInfo bi
				{
					.sType                 = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
					.pNext                 = &profileList,
					.flags                 = 0,
					.size                  = m_bitstreamBufferSize,
					.usage                 = VK_BUFFER_USAGE_VIDEO_DECODE_SRC_BIT_KHR,
					.sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
					.queueFamilyIndexCount = 0,
					.pQueueFamilyIndices   = NULL,
				};
				VkResult result = vkCreateBuffer(device, &bi, allocCb, &m_bitstreamBuffer);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkCreateBuffer(bitstream) failed (%d).", result);
					return false;
				}

				VkMemoryRequirements req = {};
				vkGetBufferMemoryRequirements(device, m_bitstreamBuffer, &req);

				const int32_t typeIdx = videoSelectMemoryType(
					  m_renderer
					, req.memoryTypeBits
					, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
					);

				if (-1 == typeIdx)
				{
					BX_TRACE("VideoDecoderVK: no host-visible memory type for bitstream buffer.");
					return false;
				}

				VkMemoryAllocateInfo ai
				{
					.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
					.pNext           = NULL,
					.allocationSize  = req.size,
					.memoryTypeIndex = uint32_t(typeIdx),
				};
				result = vkAllocateMemory(device, &ai, allocCb, &m_bitstreamBufferMemory);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkAllocateMemory(bitstream) failed (%d).", result);
					return false;
				}

				vkBindBufferMemory(device, m_bitstreamBuffer, m_bitstreamBufferMemory, 0);
				result = vkMapMemory(device, m_bitstreamBufferMemory, 0, m_bitstreamBufferSize, 0, &m_bitstreamMapped);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkMapMemory(bitstream) failed (%d).", result);
					return false;
				}
			}

			return true;
		}

		bool configure(const StreamConfig& _config)
		{
			if (isCurrentConfig(_config) )
			{
				return true;
			}

			const bool keepSession = true
				&& VK_NULL_HANDLE != m_videoSession
				&& _config.codec       == m_streamConfig.codec
				&& _config.profile     == m_streamConfig.profile
				&& _config.bitDepth    == m_streamConfig.bitDepth
				&& _config.codedWidth  == m_streamConfig.codedWidth
				&& _config.codedHeight == m_streamConfig.codedHeight
				&& _config.numDpbSlots == m_streamConfig.numDpbSlots
				&& _config.numRefs     == m_streamConfig.numRefs
				&& _config.interlaced  == m_streamConfig.interlaced
				&& _config.filmGrain   == m_streamConfig.filmGrain
				;

			if (!keepSession)
			{
				waitForIdle();
				releaseVideoSession();
				releaseImages();

				bx::memCopy(&m_streamConfig, &_config, sizeof(StreamConfig) );
				m_codedWidth   = _config.codedWidth;
				m_codedHeight  = _config.codedHeight;
				m_numDpbSlots  = _config.numDpbSlots;
				m_format       = 8 < _config.bitDepth
					? VK_FORMAT_G10X6_B10X6R10X6_2PLANE_420_UNORM_3PACK16
					: VK_FORMAT_G8_B8R8_2PLANE_420_UNORM
					;

				const VkVideoComponentBitDepthFlagsKHR bitDepth = 8 < _config.bitDepth
					? VK_VIDEO_COMPONENT_BIT_DEPTH_10_BIT_KHR
					: VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR
					;

				initVideoProfile(m_videoProfile, m_codecProfile, _config.codec, _config.profile, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR, bitDepth, _config.interlaced, _config.filmGrain);

				VkVideoDecodeH264CapabilitiesKHR h264Caps
				{
					.sType                  = VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_CAPABILITIES_KHR,
					.pNext                  = NULL,
					.maxLevelIdc            = STD_VIDEO_H264_LEVEL_IDC_INVALID,
					.fieldOffsetGranularity = {},
				};

				VkVideoDecodeH265CapabilitiesKHR h265Caps
				{
					.sType       = VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_CAPABILITIES_KHR,
					.pNext       = NULL,
					.maxLevelIdc = STD_VIDEO_H265_LEVEL_IDC_INVALID,
				};

				VkVideoDecodeAV1CapabilitiesKHR av1Caps
				{
					.sType    = VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_CAPABILITIES_KHR,
					.pNext    = NULL,
					.maxLevel = STD_VIDEO_AV1_LEVEL_INVALID,
				};

				VkVideoDecodeVP9CapabilitiesKHR vp9Caps
				{
					.sType    = VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_CAPABILITIES_KHR,
					.pNext    = NULL,
					.maxLevel = STD_VIDEO_VP9_LEVEL_INVALID,
				};

				VkVideoDecodeCapabilitiesKHR decodeCaps
				{
					.sType = VK_STRUCTURE_TYPE_VIDEO_DECODE_CAPABILITIES_KHR,
					.pNext = VideoCodec::H264 == m_codec ? (void*)&h264Caps
					       : VideoCodec::H265 == m_codec ? (void*)&h265Caps
					       : VideoCodec::AV1  == m_codec ? (void*)&av1Caps
					       : (void*)&vp9Caps,
					.flags = 0,
				};

				VkVideoCapabilitiesKHR videoCaps
				{
					.sType                             = VK_STRUCTURE_TYPE_VIDEO_CAPABILITIES_KHR,
					.pNext                             = &decodeCaps,
					.flags                             = 0,
					.minBitstreamBufferOffsetAlignment = 0,
					.minBitstreamBufferSizeAlignment   = 0,
					.pictureAccessGranularity          = {},
					.minCodedExtent                    = {},
					.maxCodedExtent                    = {},
					.maxDpbSlots                       = 0,
					.maxActiveReferencePictures        = 0,
					.stdHeaderVersion                  = {},
				};

				VkResult result = vkGetPhysicalDeviceVideoCapabilitiesKHR(s_videoVK.physicalDevice, &m_videoProfile, &videoCaps);

				if (VK_SUCCESS != result
				&&  hasFilmGrain() )
				{
					BX_TRACE("VideoDecoderVK: AV1 film grain is not supported, pictures are shown without it.");
					m_codecProfile.av1.filmGrainSupport = VK_FALSE;
					result = vkGetPhysicalDeviceVideoCapabilitiesKHR(s_videoVK.physicalDevice, &m_videoProfile, &videoCaps);
				}

				if (VK_SUCCESS != result
				&&  _config.interlaced)
				{
					BX_TRACE("VideoDecoderVK: H.264 interlaced picture layout is not supported, only frames are decoded.");
					m_codecProfile.h264.pictureLayout = VK_VIDEO_DECODE_H264_PICTURE_LAYOUT_PROGRESSIVE_KHR;
					result = vkGetPhysicalDeviceVideoCapabilitiesKHR(s_videoVK.physicalDevice, &m_videoProfile, &videoCaps);
				}

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkGetPhysicalDeviceVideoCapabilitiesKHR failed (%d).", result);
					bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );
					return false;
				}

				if (m_codedWidth  > videoCaps.maxCodedExtent.width
				||  m_codedHeight > videoCaps.maxCodedExtent.height)
				{
					BX_TRACE("VideoDecoderVK: %ux%u exceeds the decoder's maximum %ux%u."
						, m_codedWidth
						, m_codedHeight
						, videoCaps.maxCodedExtent.width
						, videoCaps.maxCodedExtent.height
						);
					bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );
					return false;
				}

				m_maxActiveRefs    = videoCaps.maxActiveReferencePictures;
				m_stdHeaderVersion = videoCaps.stdHeaderVersion;

				if (BGFX_PCI_ID_INTEL != s_videoVK.vendorId)
				{
					m_numDpbSlots = bx::min<uint32_t>(m_numDpbSlots, videoCaps.maxDpbSlots);
				}

				// AMD HEVC decode corrupts pictures unless the DPB is 128 aligned.
				const uint32_t hevcAlignment = VideoCodec::H265 == m_codec ? 128 : 1;
				const VkExtent2D granularity = videoCaps.pictureAccessGranularity;
				m_codedExtent.width  = bx::min(bx::strideAlign(bx::strideAlign(m_codedWidth,  hevcAlignment), bx::max<uint32_t>(granularity.width,  1) ), videoCaps.maxCodedExtent.width);
				m_codedExtent.height = bx::min(bx::strideAlign(bx::strideAlign(m_codedHeight, hevcAlignment), bx::max<uint32_t>(granularity.height, 1) ), videoCaps.maxCodedExtent.height);

				m_minCodedExtent = videoCaps.minCodedExtent;
				m_maxCodedExtent = BGFX_PCI_ID_NVIDIA == s_videoVK.vendorId
					? videoCaps.maxCodedExtent
					: m_codedExtent
					;

				m_dpbCoincide        = 0 != (decodeCaps.flags & VK_VIDEO_DECODE_CAPABILITY_DPB_AND_OUTPUT_COINCIDE_BIT_KHR);
				m_numDecodeOutputs   = m_dpbCoincide && !hasFilmGrain() ? 0
				                     : (VideoCodec::AV1 == m_codec || VideoCodec::VP9 == m_codec) ? m_numDpbSlots
				                     : 1;
				m_bitstreamAlignment = uint32_t(bx::max<VkDeviceSize>(videoCaps.minBitstreamBufferOffsetAlignment, videoCaps.minBitstreamBufferSizeAlignment) );
				m_bitstreamAlignment = bx::max<uint32_t>(m_bitstreamAlignment, 1);

				if (!createVideoSession()
				||  !createImages() )
				{
					releaseVideoSession();
					releaseImages();
					bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );
					return false;
				}

				for (uint32_t ii = 0; ii < kNumDpbSlots; ++ii)
				{
					m_dpbLayouts[ii]          = VK_IMAGE_LAYOUT_UNDEFINED;
					m_decodeOutputLayouts[ii] = VK_IMAGE_LAYOUT_UNDEFINED;
					m_distinctOutput[ii]      = !m_dpbCoincide;
					m_slotExtent[ii]          = m_codedExtent;
				}

				m_firstDecode   = true;
				m_nextSlot      = 0;
				m_currentSlot   = 0;
				resetH264Dpb(m_h264Dpb);
				clearH265References(m_h265Dpb);
				resetAv1References(m_av1);
				resetVp9References(m_vp9);
			}

			bx::memCopy(&m_streamConfig, &_config, sizeof(StreamConfig) );
			m_picture      = _config.picture;

			m_config = (m_config + 1) % kNumConfigs;
			bx::memCopy(&m_yuvToRgbMapped[m_config*kConfigStride], _config.yuvToRgb, sizeof(_config.yuvToRgb) );

			BX_TRACE(
				  "VideoDecoderVK: %s %d-bit session ready, coded %ux%u, picture %ux%u, dst %ux%u, %u DPB slots, coincide=%d."
				, getVideoCodecName(m_codec)
				, _config.bitDepth
				, m_codedWidth
				, m_codedHeight
				, m_picture.width
				, m_picture.height
				, m_dstWidth
				, m_dstHeight
				, m_numDpbSlots
				, m_dpbCoincide ? 1 : 0
				);

			return true;
		}

		void destroy()
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			vkDeviceWaitIdle(device);

			if (VK_NULL_HANDLE != m_videoFence)
			{
				vkWaitForFences(device, 1, &m_videoFence, VK_TRUE, UINT64_MAX);
				vkDestroyFence(device, m_videoFence, allocCb);
				m_videoFence = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_videoCommandPool)
			{
				vkDestroyCommandPool(device, m_videoCommandPool, allocCb);
				m_videoCommandPool   = VK_NULL_HANDLE;
				m_videoCommandBuffer = VK_NULL_HANDLE;
			}

			for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
			{
				if (VK_NULL_HANDLE != m_copyFenceRing[ii])
				{
					vkWaitForFences(device, 1, &m_copyFenceRing[ii], VK_TRUE, UINT64_MAX);
					vkDestroyFence(device, m_copyFenceRing[ii], allocCb);
					m_copyFenceRing[ii] = VK_NULL_HANDLE;
				}
			}

			for (uint32_t ii = 0; ii < kCopyRingSize; ++ii)
			{
				if (VK_NULL_HANDLE != m_videoSemaphoreRing[ii])
				{
					vkDestroySemaphore(device, m_videoSemaphoreRing[ii], allocCb);
					m_videoSemaphoreRing[ii] = VK_NULL_HANDLE;
				}
			}

			if (VK_NULL_HANDLE != m_copyCommandPool)
			{
				vkDestroyCommandPool(device, m_copyCommandPool, allocCb);
				m_copyCommandPool = VK_NULL_HANDLE;
				bx::memSet(m_copyCommandBufferRing, 0, sizeof(m_copyCommandBufferRing) );
			}

			if (VK_NULL_HANDLE != m_yuvDescriptorPool)
			{
				vkDestroyDescriptorPool(device, m_yuvDescriptorPool, allocCb);
				m_yuvDescriptorPool = VK_NULL_HANDLE;
				bx::memSet(m_yuvDescriptorSet, 0, sizeof(m_yuvDescriptorSet) );
				m_yuvDescriptorIndex = 0;
			}

			if (VK_NULL_HANDLE != m_yuvToRgbBufferMemory
			&&  NULL != m_yuvToRgbMapped)
			{
				vkUnmapMemory(device, m_yuvToRgbBufferMemory);
				m_yuvToRgbMapped = NULL;
			}

			if (VK_NULL_HANDLE != m_yuvToRgbBuffer)
			{
				vkDestroyBuffer(device, m_yuvToRgbBuffer, allocCb);
				m_yuvToRgbBuffer = VK_NULL_HANDLE;
			}

			if (VK_NULL_HANDLE != m_yuvToRgbBufferMemory)
			{
				vkFreeMemory(device, m_yuvToRgbBufferMemory, allocCb);
				m_yuvToRgbBufferMemory = VK_NULL_HANDLE;
			}

			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				destroyReorderImage(m_reorderPool[ii]);
			}

			releaseImages();
			releaseVideoSession();

			for (uint32_t ii = 0; ii < kNumDpbSlots; ++ii)
			{
				m_dpbLayouts[ii]          = VK_IMAGE_LAYOUT_UNDEFINED;
				m_decodeOutputLayouts[ii] = VK_IMAGE_LAYOUT_UNDEFINED;
			}

			bx::memSet(&m_streamConfig, 0, sizeof(m_streamConfig) );

			m_firstDecode      = true;
			m_haveCopyInFlight = false;
			m_lastCopyRingIdx  = 0;

			m_created = false;
			resetReorder();
		}

		bool decode(const VideoDecoderFrame& _frame, TextureVK& _dst)
		{
			if (!m_created)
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
				&&  m_auQueue.minPts() < m_auQueue.maxPts()
				   )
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

			m_nextSlot      = 0;
			m_currentSlot   = 0;

			resetH264Dpb(m_h264Dpb);
			resetH265Dpb(m_h265Dpb);

			m_firstDecode = true;

			resetAv1References(m_av1);
			resetVp9References(m_vp9);

			for (uint32_t ii = 0; ii < kNumDpbSlots; ++ii)
			{
				m_dpbLayouts[ii]          = VK_IMAGE_LAYOUT_UNDEFINED;
				m_decodeOutputLayouts[ii] = VK_IMAGE_LAYOUT_UNDEFINED;
			}

			if (BGFX_PCI_ID_INTEL == s_videoVK.vendorId)
			{
				recreateVideoSession();
			}
		}

		void pickDisplaySlotForTime(int64_t _presentationTimeUs, TextureVK& _dst)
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
					  dispatchYuvToRgb(_slot, _dst);
				  }
				);
		}

		void refreshSessionParameters()
		{
			waitForIdle();

			if (VK_NULL_HANDLE != m_sessionParams)
			{
				vkDestroyVideoSessionParametersKHR(s_videoVK.device, m_sessionParams, s_videoVK.allocCb);
				m_sessionParams = VK_NULL_HANDLE;
			}

			createSessionParameters();
		}

		bool decodeOneAU(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			if (NULL == _bitstream
			||     0 == _bitstreamSize)
			{
				return false;
			}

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
			const H264Picture&       pic = m_h264Picture;
			const h264::SliceHeader& sh  = pic.sh;

			const h264::PPS& pps = m_ppsArray[sh.pic_parameter_set_id];
			const h264::SPS& sps = m_spsArray[pps.seq_parameter_set_id];

			StreamConfig config;
			makeConfig(config, sps);

			const bool configChange = !isCurrentConfig(config);

			if (configChange
			&&  (!pic.isIdr || !isH264SpsDecodable(sps) || !configure(config) ) )
			{
				BX_TRACE("VideoDecoderVK: H.264 picture's SPS doesn't match the decoder's.");
				return false;
			}

			if (pic.parameterSets
			&&  !configChange)
			{
				refreshSessionParameters();
			}

			if (0 != sh.field_pic_flag
			&&  VK_VIDEO_DECODE_H264_PICTURE_LAYOUT_PROGRESSIVE_KHR == m_codecProfile.h264.pictureLayout)
			{
				BX_TRACE("VideoDecoderVK: H.264 field pictures are not supported.");
				return false;
			}

			if (!beginH264Picture(m_h264Dpb, sps, pic, m_nextSlot, m_numDpbSlots, [](uint32_t){ return false; }) )
			{
				BX_TRACE("VideoDecoderVK: H.264 DPB has no free slot.");
				return false;
			}

			m_currentSlot = m_h264Dpb.current.slot;

			const bool newSequence = pic.isIdr && !m_h264Dpb.secondField;

			beginSequence(newSequence);

			const bool isIntra = false
				|| pic.isIdr
				|| h264::is_slice_type(sh.slice_type, h264::SH_SLICE_TYPE_I)
				|| h264::is_slice_type(sh.slice_type, h264::SH_SLICE_TYPE_SI)
				;

			uint32_t bitstreamSize = 0;

			if (!writeBitstream(pic.slices, pic.numSlices, _bitstream, m_sliceOffsets, bitstreamSize) )
			{
				return false;
			}

			const uint32_t fieldPic = uint32_t(sh.field_pic_flag);
			const uint8_t  fields   = getH264Fields(sh);

			if (m_firstDecode)
			{
				bx::memSet(m_h264Slots, 0, sizeof(m_h264Slots) );
			}

			StdVideoDecodeH264PictureInfo stdPic
			{
				.flags =
				{
					.field_pic_flag           = fieldPic,
					.is_intra                 = isIntra ? 1u : 0u,
					.IdrPicFlag               = pic.isIdr ? 1u : 0u,
					.bottom_field_flag        = uint32_t(sh.bottom_field_flag),
					.is_reference             = 0 != pic.nal.idc ? 1u : 0u,
					.complementary_field_pair = m_h264Dpb.secondField ? 1u : 0u,
				},

				.seq_parameter_set_id = uint8_t(pps.seq_parameter_set_id),
				.pic_parameter_set_id = uint8_t(sh.pic_parameter_set_id),
				.reserved1            = 0,
				.reserved2            = 0,
				.frame_num            = uint16_t(sh.frame_num),
				.idr_pic_id           = uint16_t(sh.idr_pic_id),
				.PicOrderCnt          = { m_h264Dpb.current.poc[0], m_h264Dpb.current.poc[1] },
			};

			VkVideoDecodeH264DpbSlotInfoKHR slotDpbH264[h264::MAX_NUM_REF_FRAMES + 1];
			StdVideoDecodeH264ReferenceInfo slotRef[h264::MAX_NUM_REF_FRAMES + 1];
			const void*                     slotStdInfo[kNumDpbSlots] = {};
			const void*                     firstFieldStdInfo = NULL;
			uint32_t                        numStdInfos = 0;

			const auto addStdInfo = [&](const H264Reference& _ref, uint32_t _fields) -> const void*
			{
				const uint32_t index     = numStdInfos++;
				const bool     useFields = _ref.fieldCoded || H264Field::Frame != _fields;

				slotRef[index] =
				{
					.flags =
					{
						.top_field_flag               = useFields && 0 != (_fields & H264Field::Top)    ? 1u : 0u,
						.bottom_field_flag            = useFields && 0 != (_fields & H264Field::Bottom) ? 1u : 0u,
						.used_for_long_term_reference = 0 != _ref.longTerm ? 1u : 0u,
						.is_non_existing              = _ref.nonExisting ? 1u : 0u,
					},
					.FrameNum    = uint16_t(0 != _ref.longTerm ? _ref.longTermFrameIdx : _ref.frameNum),
					.reserved    = 0,
					.PicOrderCnt = { _ref.poc[0], _ref.poc[1] },
				};

				slotDpbH264[index] =
				{
					.sType             = VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_DPB_SLOT_INFO_KHR,
					.pNext             = NULL,
					.pStdReferenceInfo = &slotRef[index],
				};

				return &slotDpbH264[index];
			};

			slotStdInfo[m_currentSlot] = addStdInfo(m_h264Dpb.current, fields);

			uint8_t  refSlots[h264::MAX_NUM_REF_FRAMES];
			uint32_t numRefs = 0;

			for (uint32_t ii = 0; ii < m_h264Dpb.numRefs; ++ii)
			{
				H264Reference ref = m_h264Dpb.refs[ii];
				const uint32_t marked = ref.shortTerm | ref.longTerm;

				if (0 == fieldPic
				&&  H264Field::Frame != marked)
				{
					continue;
				}

				if (ref.nonExisting)
				{
					const H264Slot& content = m_h264Slots[ref.slot];

					if (H264Field::Frame != content.fields)
					{
						continue;
					}

					ref.fieldCoded = content.fieldCoded;
				}

				const void* stdInfo = addStdInfo(ref, marked);

				(ref.slot == m_currentSlot ? firstFieldStdInfo : slotStdInfo[ref.slot]) = stdInfo;
				refSlots[numRefs++] = ref.slot;
			}

			VkVideoDecodeH264PictureInfoKHR pictureInfoH264
			{
				.sType           = VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_PICTURE_INFO_KHR,
				.pNext           = NULL,
				.pStdPictureInfo = &stdPic,
				.sliceCount      = pic.numSlices,
				.pSliceOffsets   = m_sliceOffsets,
			};

			uint32_t ringIdx = 0;

			if (!decodePicture(&pictureInfoH264, slotStdInfo, refSlots, numRefs, bitstreamSize, true, true, ringIdx, firstFieldStdInfo) )
			{
				return false;
			}

			const bool isReference = 0 != pic.nal.idc;

			m_h264Slots[m_currentSlot] =
			{
				.fields     = uint8_t(0
					| (m_h264Dpb.secondField ? m_h264Slots[m_currentSlot].fields : 0)
					| (isReference ? fields : 0)
					),
				.fieldCoded = m_h264Dpb.current.fieldCoded,
			};

			endH264Picture(m_h264Dpb, sps, pic, m_numDpbSlots);

			if (!m_h264Dpb.secondField
			||  -1 == m_reorderPool[m_h264ReorderSlot].displayOrder)
			{
				m_h264ReorderSlot = pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs);
			}

			return copyToReorder(ringIdx, m_h264ReorderSlot, true);
		}

		bool decodeOneAuH265(const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			H265Picture& pic = m_h265Picture;

			if (!parseH265Picture(pic, m_h265Dpb, m_h265, _bitstream, _bitstreamSize) )
			{

				if (pic.parameterSets)
				{
					refreshSessionParameters();
				}

				return false;
			}

			const h265::PPS& pps = m_h265.pps[pic.sh.slice_pic_parameter_set_id];
			const h265::SPS& sps = m_h265.sps[pps.pps_seq_parameter_set_id];

			const h265::NAL_UNIT_TYPE type = pic.nal.type;
			const bool irap = h265::is_irap(type);

			StreamConfig config;
			makeConfig(config, sps);

			const bool configChange = !isCurrentConfig(config);

			if (configChange
			&&  (!pic.newSequence || !configure(config) ) )
			{
				BX_TRACE("VideoDecoderVK: H.265 picture's SPS doesn't match the decoder's.");

				if (pic.parameterSets)
				{
					refreshSessionParameters();
				}

				return false;
			}

			if (pic.parameterSets
			&&  !configChange)
			{
				refreshSessionParameters();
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

			beginSequence(pic.newSequence);

			uint32_t bitstreamSize = 0;

			if (!writeBitstream(pic.slices, pic.numSlices, _bitstream, m_sliceOffsets, bitstreamSize) )
			{
				return false;
			}

			const h265::SliceHeader& sh = pic.sh;

			StdVideoDecodeH265PictureInfo stdPic
			{
				.flags =
				{
					.IrapPicFlag                     = irap ? 1u : 0u,
					.IdrPicFlag                      = h265::is_idr(type) ? 1u : 0u,
					.IsReference                     = 1,
					.short_term_ref_pic_set_sps_flag = uint32_t(sh.short_term_ref_pic_set_sps_flag),
				},
				.sps_video_parameter_set_id   = uint8_t(sps.sps_video_parameter_set_id),
				.pps_seq_parameter_set_id     = uint8_t(pps.pps_seq_parameter_set_id),
				.pps_pic_parameter_set_id     = uint8_t(pps.pps_pic_parameter_set_id),
				.NumDeltaPocsOfRefRpsIdx      = uint8_t(0 == sh.short_term_ref_pic_set_sps_flag ? sh.NumDeltaPocsOfRefRpsIdx : 0),
				.PicOrderCntVal               = poc,
				.NumBitsForSTRefPicSetInSlice = uint16_t(0 == sh.short_term_ref_pic_set_sps_flag ? sh.NumBitsForShortTermRefPicSetInSlice : 0),
				.reserved                     = 0,
				.RefPicSetStCurrBefore        = {},
				.RefPicSetStCurrAfter         = {},
				.RefPicSetLtCurr              = {},
			};

			bx::memSet(stdPic.RefPicSetStCurrBefore, STD_VIDEO_H265_NO_REFERENCE_PICTURE, sizeof(stdPic.RefPicSetStCurrBefore) );
			bx::memSet(stdPic.RefPicSetStCurrAfter,  STD_VIDEO_H265_NO_REFERENCE_PICTURE, sizeof(stdPic.RefPicSetStCurrAfter) );
			bx::memSet(stdPic.RefPicSetLtCurr,       STD_VIDEO_H265_NO_REFERENCE_PICTURE, sizeof(stdPic.RefPicSetLtCurr) );

			for (uint32_t ii = 0, num = bx::min<uint32_t>(rps.numStCurrBefore, 8); ii < num; ++ii)
			{
				stdPic.RefPicSetStCurrBefore[ii] = uint8_t(rps.stCurrBefore[ii]);
			}

			for (uint32_t ii = 0, num = bx::min<uint32_t>(rps.numStCurrAfter, 8); ii < num; ++ii)
			{
				stdPic.RefPicSetStCurrAfter[ii] = uint8_t(rps.stCurrAfter[ii]);
			}

			for (uint32_t ii = 0, num = bx::min<uint32_t>(rps.numLtCurr, 8); ii < num; ++ii)
			{
				stdPic.RefPicSetLtCurr[ii] = uint8_t(rps.ltCurr[ii]);
			}

			VkVideoDecodeH265DpbSlotInfoKHR slotDpbH265[kNumDpbSlots] = {};
			StdVideoDecodeH265ReferenceInfo slotRef[kNumDpbSlots]     = {};
			const void*                     slotStdInfo[kNumDpbSlots] = {};
			uint8_t                         refSlots[kNumDpbSlots];
			uint32_t                        numRefs = 0;

			for (uint32_t ii = 0; ii < m_numDpbSlots; ++ii)
			{
				const bool current = ii == m_currentSlot;

				slotRef[ii] =
				{
					.flags =
					{
						.used_for_long_term_reference = !current && H265Dpb::LongTerm == m_h265Dpb.marking[ii] ? 1u : 0u,
						.unused_for_reference         = 0,
					},
					.PicOrderCntVal = current ? poc : m_h265Dpb.poc[ii],
				};

				slotDpbH265[ii] =
				{
					.sType             = VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_DPB_SLOT_INFO_KHR,
					.pNext             = NULL,
					.pStdReferenceInfo = &slotRef[ii],
				};

				slotStdInfo[ii] = &slotDpbH265[ii];

				if (!current
				&&  H265Dpb::Unused != m_h265Dpb.marking[ii])
				{
					refSlots[numRefs++] = uint8_t(ii);
				}
			}

			VkVideoDecodeH265PictureInfoKHR pictureInfoH265
			{
				.sType                = VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_PICTURE_INFO_KHR,
				.pNext                = NULL,
				.pStdPictureInfo      = &stdPic,
				.sliceSegmentCount    = pic.numSlices,
				.pSliceSegmentOffsets = m_sliceOffsets,
			};

			const bool output = 0 != sh.pic_output_flag;
			uint32_t ringIdx = 0;

			if (!decodePicture(&pictureInfoH265, slotStdInfo, refSlots, numRefs, bitstreamSize, output, output, ringIdx) )
			{
				return false;
			}

			endH265Picture(m_h265Dpb, m_currentSlot, poc);

			return output
				? copyToReorder(ringIdx, pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs), true)
				: true
				;
		}

		template <typename StreamT, typename FrameT>
		bool decodeOneAuFrames(StreamT& _stream, FrameT& _frame, const uint8_t* _bitstream, uint32_t _bitstreamSize, int64_t _ptsUs)
		{
			int32_t  reorderSlot = -1;
			uint32_t ringIdx     = 0;
			bool     shown       = false;
			bool     waitVideo   = true;

			decodeAccessUnit(_stream, _frame, _bitstream, _bitstreamSize, m_currentSlot
				, [&](const FrameT& _decodeFrame)
				{
					ringIdx   = 0;
					waitVideo = true;

					if (0 != _decodeFrame.fh.show_existing_frame)
					{
						if (VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL == getPictureLayout() )
						{
							waitVideo = false;
							return reserveCopyRing(ringIdx);
						}

						return true
							&& beginVideoCommands(true, ringIdx)
							&& submitVideoCommands(true, true, ringIdx)
							;
					}

					return decodeFrame(_decodeFrame, _bitstream, ringIdx);
				}
				, [&](const VideoPictureRect& _picture)
				{
					if (0 > reorderSlot)
					{
						reorderSlot = int32_t(pickReorderSlot(m_reorderPool, kVideoMaxReorderInFlight, m_displayOrderNext, _ptsUs) );
					}

					m_picture = _picture;
					shown = copyToReorder(ringIdx, uint32_t(reorderSlot), waitVideo);
				});

			return shown;
		}

		bool decodeFrame(const Av1Frame& _frame, const uint8_t* _bitstream, uint32_t& _outRingIdx)
		{
			const av1::FrameHeader& fh = _frame.fh;

			StreamConfig config;
			makeConfig(config, m_av1.seq);

			const bool newSequence = av1::FRAME_TYPE_KEY == fh.frame_type && 0 != fh.show_frame;

			if (!isCurrentConfig(config)
			&&  (!newSequence || !isAv1SequenceDecodable(m_av1.seq) || !configure(config) ) )
			{
				BX_TRACE("VideoDecoderVK: AV1 frame's sequence header doesn't match the decoder's.");
				return false;
			}

			if (0 != bx::memCmp(&m_av1SessionSeq, &m_av1.seq, sizeof(m_av1SessionSeq) ) )
			{
				refreshSessionParameters();
			}

			const VkExtent2D extent =
			{
				.width  = uint32_t(fh.UpscaledWidth),
				.height = uint32_t(fh.FrameHeight),
			};

			if (extent.width  < m_minCodedExtent.width
			||  extent.height < m_minCodedExtent.height)
			{
				BX_TRACE("VideoDecoderVK: AV1 frame %ux%u is smaller than the decoder's minimum %ux%u."
					, extent.width
					, extent.height
					, m_minCodedExtent.width
					, m_minCodedExtent.height
					);
				return false;
			}

			const uint32_t slot = pickFreeDpbSlot(m_av1, m_nextSlot, m_numDpbSlots);

			if (UINT32_MAX == slot)
			{
				BX_TRACE("VideoDecoderVK: AV1 DPB has no free slot.");
				return false;
			}

			const bool filmGrain = hasFilmGrain() && 0 != fh.film_grain.apply_grain;

			m_currentSlot          = slot;
			m_nextSlot             = (slot + 1) % m_numDpbSlots;
			m_slotExtent[slot]     = extent;
			m_distinctOutput[slot] = !m_dpbCoincide || filmGrain;

			beginSequence(newSequence);

			const uint32_t bitstreamSize = _frame.end - _frame.begin;

			if (!writeBitstream(&_bitstream[_frame.begin], bitstreamSize) )
			{
				return false;
			}

			Av1StdPicture& std = m_av1Std;
			toStdPicture(std, m_av1.seq, _frame, filmGrain);

			StdVideoDecodeAV1ReferenceInfo slotRef[kNumDpbSlots]     = {};
			VkVideoDecodeAV1DpbSlotInfoKHR slotDpbAv1[kNumDpbSlots]  = {};
			const void*                    slotStdInfo[kNumDpbSlots] = {};
			uint8_t                        refSlots[av1::REFS_PER_FRAME];
			uint32_t                       numRefs = 0;

			const auto fillSlot = [&](uint32_t _slot, const av1::FrameHeader& _fh)
			{
				toStdReferenceInfo(slotRef[_slot], _fh);

				slotDpbAv1[_slot] =
				{
					.sType             = VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_DPB_SLOT_INFO_KHR,
					.pNext             = NULL,
					.pStdReferenceInfo = &slotRef[_slot],
				};

				slotStdInfo[_slot] = &slotDpbAv1[_slot];
			};

			fillSlot(slot, fh);

			VkVideoDecodeAV1PictureInfoKHR pictureInfoAv1
			{
				.sType                    = VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_PICTURE_INFO_KHR,
				.pNext                    = NULL,
				.pStdPictureInfo          = &std.picture,
				.referenceNameSlotIndices = {},
				.frameHeaderOffset        = 0,
				.tileCount                = _frame.numTiles,
				.pTileOffsets             = std.tileOffsets,
				.pTileSizes               = std.tileSizes,
			};

			for (uint32_t ii = 0; ii < av1::REFS_PER_FRAME; ++ii)
			{
				pictureInfoAv1.referenceNameSlotIndices[ii] = -1;

				if (0 == fh.FrameIsIntra)
				{
					const int32_t  ref     = fh.ref_frame_idx[ii];
					const uint32_t refSlot = m_av1.slots[ref];

					pictureInfoAv1.referenceNameSlotIndices[ii] = int32_t(refSlot);

					if (NULL == slotStdInfo[refSlot])
					{
						fillSlot(refSlot, m_av1.refs.frame[ref]);
						refSlots[numRefs++] = uint8_t(refSlot);
					}
				}
			}

			const bool output   = 0 != fh.show_frame;
			const bool transfer = false
				|| output
				|| (0 != fh.showable_frame && m_distinctOutput[m_currentSlot])
				;

			return decodePicture(&pictureInfoAv1, slotStdInfo, refSlots, numRefs, bitstreamSize, output, transfer, _outRingIdx);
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
					BX_TRACE("VideoDecoderVK: VP9 key frame isn't decodable.");
					bx::memSet(&m_vp9Sequence, 0, sizeof(m_vp9Sequence) );
					return false;
				}

				m_vp9Sequence = seq;
			}

			Vp9Frame frame;
			return decodeOneAuFrames(m_vp9, frame, _bitstream, _bitstreamSize, _ptsUs);
		}

		bool decodeFrame(const Vp9Frame& _frame, const uint8_t* _bitstream, uint32_t& _outRingIdx)
		{
			const vp9::FrameHeader& fh = _frame.fh;

			if (!isVp9FrameDecodable(fh, m_vp9Sequence) )
			{
				BX_TRACE("VideoDecoderVK: VP9 frame doesn't match the key frame the decoder was configured with.");
				return false;
			}

			const VkExtent2D extent =
			{
				.width  = uint32_t(fh.FrameWidth),
				.height = uint32_t(fh.FrameHeight),
			};

			if (extent.width  < m_minCodedExtent.width
			||  extent.height < m_minCodedExtent.height)
			{
				BX_TRACE("VideoDecoderVK: VP9 frame %ux%u is smaller than the decoder's minimum %ux%u."
					, extent.width
					, extent.height
					, m_minCodedExtent.width
					, m_minCodedExtent.height
					);
				return false;
			}

			const uint32_t slot = pickFreeDpbSlot(m_vp9, m_nextSlot, m_numDpbSlots);

			if (UINT32_MAX == slot)
			{
				BX_TRACE("VideoDecoderVK: VP9 DPB has no free slot.");
				return false;
			}

			const bool newSequence = vp9::FRAME_TYPE_KEY == fh.frame_type;

			m_currentSlot          = slot;
			m_nextSlot             = (slot + 1) % m_numDpbSlots;
			m_slotExtent[slot]     = extent;
			m_distinctOutput[slot] = !m_dpbCoincide;

			beginSequence(newSequence);

			if (!writeBitstream(&_bitstream[_frame.offset], _frame.size) )
			{
				return false;
			}

			Vp9StdPicture std;
			toStdPicture(std, fh);

			const void* slotStdInfo[kNumDpbSlots] = {};
			uint8_t     refSlots[vp9::REFS_PER_FRAME];
			uint32_t    numRefs   = 0;
			uint32_t    usedSlots = 0;

			VkVideoDecodeVP9PictureInfoKHR pictureInfoVp9
			{
				.sType                    = VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_PICTURE_INFO_KHR,
				.pNext                    = NULL,
				.pStdPictureInfo          = &std.picture,
				.referenceNameSlotIndices = {},
				.uncompressedHeaderOffset = 0,
				.compressedHeaderOffset   = fh.uncompressed_header_size,
				.tilesOffset              = fh.uncompressed_header_size + uint32_t(fh.header_size_in_bytes),
			};

			for (uint32_t ii = 0; ii < vp9::REFS_PER_FRAME; ++ii)
			{
				pictureInfoVp9.referenceNameSlotIndices[ii] = -1;

				if (0 == fh.FrameIsIntra)
				{
					const uint32_t refSlot = m_vp9.slots[fh.ref_frame_idx[ii] ];

					pictureInfoVp9.referenceNameSlotIndices[ii] = int32_t(refSlot);

					if (0 == (usedSlots & (1u<<refSlot) ) )
					{
						usedSlots |= 1u<<refSlot;
						refSlots[numRefs++] = uint8_t(refSlot);
					}
				}
			}

			const bool output   = 0 != fh.show_frame;
			const bool transfer = output || m_distinctOutput[m_currentSlot];

			return decodePicture(&pictureInfoVp9, slotStdInfo, refSlots, numRefs, _frame.size, output, transfer, _outRingIdx);
		}

		bool waitForBitstream()
		{
			const VkResult result = vkWaitForFences(s_videoVK.device, 1, &m_videoFence, VK_TRUE, UINT64_MAX);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkWaitForFences(video) failed (%d).", result);
				return false;
			}

			return true;
		}

		void flushBitstream(uint32_t _size)
		{
			const VkDeviceSize alignedSize = bx::alignUp<VkDeviceSize>(_size, m_bitstreamAlignment);

			if (alignedSize > _size)
			{
				bx::memSet( (uint8_t*)m_bitstreamMapped + _size, 0, size_t(alignedSize - _size) );
			}

			const VkMappedMemoryRange range
			{
				.sType  = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
				.pNext  = NULL,
				.memory = m_bitstreamBufferMemory,
				.offset = 0,
				.size   = VK_WHOLE_SIZE,
			};

			vkFlushMappedMemoryRanges(s_videoVK.device, 1, &range);
		}

		bool writeBitstream(const uint8_t* _data, uint32_t _size)
		{
			if (bx::alignUp<VkDeviceSize>(_size, m_bitstreamAlignment) > m_bitstreamBufferSize)
			{
				BX_TRACE("VideoDecoderVK: bitstream %u exceeds buffer %u; skipping picture.", _size, uint32_t(m_bitstreamBufferSize) );
				return false;
			}

			if (!waitForBitstream() )
			{
				return false;
			}

			bx::memCopy(m_bitstreamMapped, _data, _size);
			flushBitstream(_size);

			return true;
		}

		bool writeBitstream(const VideoSlice* _slices, uint32_t _numSlices, const uint8_t* _bitstream, uint32_t* _outOffsets, uint32_t& _outSize)
		{
			uint32_t size = 0;

			for (uint32_t ii = 0; ii < _numSlices; ++ii)
			{
				_outOffsets[ii] = size;
				size += 3 + _slices[ii].size;
			}

			if (bx::alignUp<VkDeviceSize>(size, m_bitstreamAlignment) > m_bitstreamBufferSize)
			{
				BX_TRACE("VideoDecoderVK: bitstream %u exceeds buffer %u; skipping picture.", size, uint32_t(m_bitstreamBufferSize) );
				return false;
			}

			if (!waitForBitstream() )
			{
				return false;
			}

			for (uint32_t ii = 0; ii < _numSlices; ++ii)
			{
				uint8_t* dst = (uint8_t*)m_bitstreamMapped + _outOffsets[ii];

				dst[0] = 0;
				dst[1] = 0;
				dst[2] = 1;
				bx::memCopy(&dst[3], &_bitstream[_slices[ii].offset], _slices[ii].size);
			}

			flushBitstream(size);
			_outSize = size;

			return true;
		}

		VkImage getPictureImage() const
		{
			return m_distinctOutput[m_currentSlot] ? m_decodeOutputImage : m_dpbImage;
		}

		uint32_t getPictureLayer() const
		{
			return !m_distinctOutput[m_currentSlot] || 1 < m_numDecodeOutputs ? m_currentSlot : 0;
		}

		VkImageLayout& getPictureLayout()
		{
			return m_distinctOutput[m_currentSlot]
				? m_decodeOutputLayouts[getPictureLayer()]
				: m_dpbLayouts[m_currentSlot]
				;
		}

		bool reserveCopyRing(uint32_t& _outRingIdx)
		{
			VkDevice device = s_videoVK.device;

			while (0 == m_copyControl.reserve(1) )
			{
				const uint32_t readIdx = m_copyControl.m_read;
				const VkResult wres = vkWaitForFences(
					  device
					, 1
					, &m_copyFenceRing[readIdx]
					, VK_TRUE
					, UINT64_MAX
					);

				if (VK_SUCCESS != wres)
				{
					BX_TRACE("VideoDecoderVK: vkWaitForFences(copy ring) failed (%d).", wres);
					return false;
				}

				m_copyControl.consume(1);
			}

			_outRingIdx = m_copyControl.m_current;

			return true;
		}

		bool beginVideoCommands(bool _output, uint32_t& _outRingIdx)
		{
			VkDevice device = s_videoVK.device;

			vkResetCommandPool(device, m_videoCommandPool, 0);

			if (m_haveCopyInFlight)
			{
				vkWaitForFences(device, 1, &m_copyFenceRing[m_lastCopyRingIdx], VK_TRUE, UINT64_MAX);
				m_haveCopyInFlight = false;
			}

			if (_output
			&&  !reserveCopyRing(_outRingIdx) )
			{
				return false;
			}

			VkCommandBufferBeginInfo cbBegin
			{
				.sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
				.pNext            = NULL,
				.flags            = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
				.pInheritanceInfo = NULL,
			};
			vkBeginCommandBuffer(m_videoCommandBuffer, &cbBegin);

			return true;
		}

		bool submitVideoCommands(bool _output, bool _transfer, uint32_t _ringIdx)
		{
			VkDevice device = s_videoVK.device;

			if (_transfer
			&&  VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL != getPictureLayout() )
			{
				VkImageMemoryBarrier post
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = VK_ACCESS_MEMORY_WRITE_BIT,
					.dstAccessMask       = VK_ACCESS_MEMORY_READ_BIT,
					.oldLayout           = getPictureLayout(),
					.newLayout           = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = getPictureImage(),
					.subresourceRange    =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = 1,
						.baseArrayLayer = getPictureLayer(),
						.layerCount     = 1,
					},
				};
				vkCmdPipelineBarrier(m_videoCommandBuffer
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, 0, 0, NULL, 0, NULL, 1, &post);
			}

			const VkResult eres = vkEndCommandBuffer(m_videoCommandBuffer);

			if (VK_SUCCESS != eres)
			{
				BX_TRACE("VideoDecoderVK: vkEndCommandBuffer(video) failed (%d).", eres);
				return false;
			}

			VkSubmitInfo submit
			{
				.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
				.pNext                = NULL,
				.waitSemaphoreCount   = 0,
				.pWaitSemaphores      = NULL,
				.pWaitDstStageMask    = NULL,
				.commandBufferCount   = 1,
				.pCommandBuffers      = &m_videoCommandBuffer,
				.signalSemaphoreCount = _output ? 1u : 0u,
				.pSignalSemaphores    = _output ? &m_videoSemaphoreRing[_ringIdx] : NULL,
			};

			vkResetFences(device, 1, &m_videoFence);
			const VkResult sres = vkQueueSubmit(s_videoVK.videoDecodeQueue, 1, &submit, m_videoFence);

			if (VK_SUCCESS != sres)
			{
				BX_TRACE("VideoDecoderVK: vkQueueSubmit(video) failed (%d).", sres);
				return false;
			}

			vkWaitForFences(device, 1, &m_videoFence, VK_TRUE, UINT64_MAX);

			if (_transfer)
			{
				getPictureLayout() = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
			}

			return true;
		}

		bool decodePicture(
			  const void*    _pictureInfo
			, const void**   _slotStdInfo
			, const uint8_t* _refSlots
			, uint32_t       _numRefs
			, uint32_t       _bitstreamSize
			, bool           _output
			, bool           _transfer
			, uint32_t&      _outRingIdx
			, const void*    _firstFieldStdInfo = NULL
			)
		{
			if (VK_NULL_HANDLE == m_videoSession
			||  (VK_NULL_HANDLE == m_sessionParams && VideoCodec::VP9 != m_codec) )
			{
				return false;
			}

			if (!beginVideoCommands(_output, _outRingIdx) )
			{
				return false;
			}

			if (m_firstDecode)
			{
				VkImageMemoryBarrier barrier =
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = 0,
					.dstAccessMask       = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
					.oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED,
					.newLayout           = VK_IMAGE_LAYOUT_VIDEO_DECODE_DPB_KHR,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = m_dpbImage,
					.subresourceRange    =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = VK_REMAINING_MIP_LEVELS,
						.baseArrayLayer = 0,
						.layerCount     = m_numDpbSlots,
					},
				};

				vkCmdPipelineBarrier(
					  m_videoCommandBuffer
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, 0
					, 0
					, NULL
					, 0
					, NULL
					, 1
					, &barrier
					);

				for (uint32_t ii = 0; ii < kNumDpbSlots; ++ii)
				{
					m_dpbLayouts[ii] = VK_IMAGE_LAYOUT_VIDEO_DECODE_DPB_KHR;
				}
			}

			VkImageMemoryBarrier barriers[kNumDpbSlots + 1];
			uint32_t numBarriers = 0;

			const auto pushBarrier = [&](VkImage _image, uint32_t _layer, VkImageLayout& _layout, VkImageLayout _oldLayout, VkImageLayout _newLayout)
			{
				barriers[numBarriers++] =
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
					.dstAccessMask       = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
					.oldLayout           = _oldLayout,
					.newLayout           = _newLayout,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = _image,
					.subresourceRange    =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = 1,
						.baseArrayLayer = _layer,
						.layerCount     = 1,
					},
				};
				_layout = _newLayout;
			};

			const auto pushDpbBarrier = [&](uint32_t _slot)
			{
				if (VK_IMAGE_LAYOUT_VIDEO_DECODE_DPB_KHR != m_dpbLayouts[_slot])
				{
					pushBarrier(m_dpbImage, _slot, m_dpbLayouts[_slot], m_dpbLayouts[_slot], VK_IMAGE_LAYOUT_VIDEO_DECODE_DPB_KHR);
				}
			};

			pushDpbBarrier(m_currentSlot);

			for (uint32_t ii = 0; ii < _numRefs; ++ii)
			{
				pushDpbBarrier(_refSlots[ii]);
			}

			if (m_distinctOutput[m_currentSlot])
			{
				const VkImageLayout oldLayout = m_h264Dpb.secondField ? getPictureLayout() : VK_IMAGE_LAYOUT_UNDEFINED;
				pushBarrier(getPictureImage(), getPictureLayer(), getPictureLayout(), oldLayout, VK_IMAGE_LAYOUT_VIDEO_DECODE_DST_KHR);
			}

			if (0 != numBarriers)
			{
				vkCmdPipelineBarrier(
					  m_videoCommandBuffer
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT
					, 0
					, 0
					, NULL
					, 0
					, NULL
					, numBarriers
					, barriers
					);
			}

			VkVideoPictureResourceInfoKHR slotPics[kNumDpbSlots]  = {};
			VkVideoReferenceSlotInfoKHR   slotInfos[kNumDpbSlots] = {};

			for (uint32_t ii = 0; ii < m_numDpbSlots; ++ii)
			{
				slotPics[ii] =
				{
					.sType            = VK_STRUCTURE_TYPE_VIDEO_PICTURE_RESOURCE_INFO_KHR,
					.pNext            = NULL,
					.codedOffset      = {},
					.codedExtent      = m_slotExtent[ii],
					.baseArrayLayer   = ii,
					.imageViewBinding = m_dpbImageView,
				};

				slotInfos[ii] =
				{
					.sType            = VK_STRUCTURE_TYPE_VIDEO_REFERENCE_SLOT_INFO_KHR,
					.pNext            = _slotStdInfo[ii],
					.slotIndex        = int32_t(ii),
					.pPictureResource = &slotPics[ii],
				};
			}

			VkVideoReferenceSlotInfoKHR beginSlots[kNumDpbSlots + 1] = {};
			uint32_t numActiveRefs = 0;

			for (uint32_t ii = 0; ii < _numRefs; ++ii)
			{
				const uint32_t refSlot = _refSlots[ii];
				BX_ASSERT(refSlot != m_currentSlot || NULL != _firstFieldStdInfo, "Current slot must not be in reference list yet.");
				beginSlots[numActiveRefs] = slotInfos[refSlot];

				if (refSlot == m_currentSlot)
				{
					beginSlots[numActiveRefs].pNext = _firstFieldStdInfo;
				}

				++numActiveRefs;
			}

			uint32_t numBeginSlots = numActiveRefs;

			if (NULL == _firstFieldStdInfo)
			{
				beginSlots[numBeginSlots] = slotInfos[m_currentSlot];
				beginSlots[numBeginSlots].slotIndex = -1;
				++numBeginSlots;
			}

			VkVideoBeginCodingInfoKHR beginInfo
			{
				.sType                  = VK_STRUCTURE_TYPE_VIDEO_BEGIN_CODING_INFO_KHR,
				.pNext                  = NULL,
				.flags                  = 0,
				.videoSession           = m_videoSession,
				.videoSessionParameters = m_sessionParams,
				.referenceSlotCount     = numBeginSlots,
				.pReferenceSlots        = beginSlots,
			};
			vkCmdBeginVideoCodingKHR(m_videoCommandBuffer, &beginInfo);

			if (m_firstDecode)
			{
				VkVideoCodingControlInfoKHR control
				{
					.sType = VK_STRUCTURE_TYPE_VIDEO_CODING_CONTROL_INFO_KHR,
					.pNext = NULL,
					.flags = VK_VIDEO_CODING_CONTROL_RESET_BIT_KHR,
				};
				vkCmdControlVideoCodingKHR(m_videoCommandBuffer, &control);
			}

			VkVideoDecodeInfoKHR decodeInfo
			{
				.sType             = VK_STRUCTURE_TYPE_VIDEO_DECODE_INFO_KHR,
				.pNext             = _pictureInfo,
				.flags             = 0,
				.srcBuffer         = m_bitstreamBuffer,
				.srcBufferOffset   = 0,
				.srcBufferRange    = bx::alignUp<VkDeviceSize>(_bitstreamSize, m_bitstreamAlignment),
				.dstPictureResource =
				{
					.sType            = VK_STRUCTURE_TYPE_VIDEO_PICTURE_RESOURCE_INFO_KHR,
					.pNext            = NULL,
					.codedOffset      = {},
					.codedExtent      = m_slotExtent[m_currentSlot],
					.baseArrayLayer   = getPictureLayer(),
					.imageViewBinding = m_distinctOutput[m_currentSlot] ? m_decodeOutputImageView : m_dpbImageView,
				},
				.pSetupReferenceSlot = &slotInfos[m_currentSlot],
				.referenceSlotCount  = numActiveRefs,
				.pReferenceSlots     = 0 != numActiveRefs ? beginSlots : NULL,
			};
			vkCmdDecodeVideoKHR(m_videoCommandBuffer, &decodeInfo);

			VkVideoEndCodingInfoKHR endInfo
			{
				.sType = VK_STRUCTURE_TYPE_VIDEO_END_CODING_INFO_KHR,
				.pNext = NULL,
				.flags = 0,
			};
			vkCmdEndVideoCodingKHR(m_videoCommandBuffer, &endInfo);

			if (!submitVideoCommands(_output, _transfer, _outRingIdx) )
			{
				return false;
			}

			m_firstDecode = false;

			return true;
		}

		bool copyToReorder(uint32_t _ringIdx, uint32_t _reorderSlot, bool _waitVideo)
		{
			VkDevice device = s_videoVK.device;

			VkCommandBuffer gfx       = m_copyCommandBufferRing[_ringIdx];
			VkFence         copyFence = m_copyFenceRing[_ringIdx];
			vkResetFences(device, 1, &copyFence);

			const bool imageValid = acquireReorderImage(_reorderSlot);

			VkCommandBufferBeginInfo copyBegin
			{
				.sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
				.pNext            = NULL,
				.flags            = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
				.pInheritanceInfo = NULL,
			};

			const VkResult bres = vkBeginCommandBuffer(gfx, &copyBegin);

			if (VK_SUCCESS != bres)
			{
				BX_TRACE("VideoDecoderVK: vkBeginCommandBuffer(copy) failed (%d).", bres);
				return false;
			}

			ReorderedPicture& reorder = m_reorderPool[_reorderSlot];

			if (imageValid)
			{
				VkImageMemoryBarrier preCopy
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = VK_ACCESS_SHADER_READ_BIT,
					.dstAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
					.oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED,
					.newLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = reorder.image,
					.subresourceRange    =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = VK_REMAINING_MIP_LEVELS,
						.baseArrayLayer = 0,
						.layerCount     = VK_REMAINING_ARRAY_LAYERS,
					},
				};

				vkCmdPipelineBarrier(gfx
					, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT
					, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT
					, VK_DEPENDENCY_BY_REGION_BIT
					, 0, NULL, 0, NULL, 1, &preCopy);

				const VkImage  srcImage = getPictureImage();
				const uint32_t srcLayer = getPictureLayer();

				VkImageCopy cpy
				{
					.srcSubresource = { .aspectMask = VK_IMAGE_ASPECT_PLANE_0_BIT, .mipLevel = 0, .baseArrayLayer = srcLayer, .layerCount = 1 },
					.srcOffset      = { .x = int32_t(m_picture.x), .y = int32_t(m_picture.y), .z = 0 },
					.dstSubresource = { .aspectMask = VK_IMAGE_ASPECT_PLANE_0_BIT, .mipLevel = 0, .baseArrayLayer = 0,        .layerCount = 1 },
					.dstOffset      = {},
					.extent         = { m_picture.width, m_picture.height, 1 },
				};
				vkCmdCopyImage(gfx, srcImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, reorder.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cpy);

				cpy.srcOffset.x   = int32_t(m_picture.x / 2);
				cpy.srcOffset.y   = int32_t(m_picture.y / 2);
				cpy.extent.width  = m_picture.width  / 2;
				cpy.extent.height = m_picture.height / 2;
				cpy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_1_BIT;
				cpy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_1_BIT;
				vkCmdCopyImage(gfx, srcImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, reorder.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cpy);

				VkImageMemoryBarrier postCopy
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
					.dstAccessMask       = VK_ACCESS_SHADER_READ_BIT,
					.oldLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
					.newLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = reorder.image,
					.subresourceRange    =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = VK_REMAINING_MIP_LEVELS,
						.baseArrayLayer = 0,
						.layerCount     = VK_REMAINING_ARRAY_LAYERS,
					},
				};
				vkCmdPipelineBarrier(
					  gfx
					, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT
					, VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT
					, VK_DEPENDENCY_BY_REGION_BIT
					, 0
					, NULL
					, 0
					, NULL
					, 1
					, &postCopy
					);

				reorder.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			}
			else
			{
				reorder.displayOrder = -1;
			}

			vkEndCommandBuffer(gfx);

			const VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_TRANSFER_BIT;

			VkSubmitInfo copySubmit
			{
				.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
				.pNext                = NULL,
				.waitSemaphoreCount   = _waitVideo ? 1u : 0u,
				.pWaitSemaphores      = _waitVideo ? &m_videoSemaphoreRing[_ringIdx] : NULL,
				.pWaitDstStageMask    = _waitVideo ? &waitStage : NULL,
				.commandBufferCount   = 1,
				.pCommandBuffers      = &gfx,
				.signalSemaphoreCount = 0,
				.pSignalSemaphores    = NULL,
			};
			const VkResult cres = vkQueueSubmit(s_videoVK.globalQueue, 1, &copySubmit, copyFence);

			if (VK_SUCCESS != cres)
			{
				BX_TRACE("VideoDecoderVK: vkQueueSubmit(copy) failed (%d).", cres);
				return false;
			}

			m_copyControl.commit(1);

			m_lastCopyRingIdx  = _ringIdx;
			m_haveCopyInFlight = true;

			return imageValid;
		}

		void destroyReorderImage(ReorderedPicture& _picture)
		{
			release(_picture.yView);
			release(_picture.cbcrView);
			release(_picture.image);
			release(_picture.memory);

			_picture.layout = VK_IMAGE_LAYOUT_UNDEFINED;
			_picture.width  = 0;
			_picture.height = 0;
			_picture.format = VK_FORMAT_UNDEFINED;
		}

		bool acquireReorderImage(uint32_t _slot)
		{
			BX_ASSERT(_slot < kVideoMaxReorderInFlight, "Invalid reorder slot %u.", _slot);
			ReorderedPicture& pic = m_reorderPool[_slot];
			pic.config = m_config;

			if (VK_NULL_HANDLE != pic.image
			&&  pic.width  == m_picture.width
			&&  pic.height == m_picture.height
			&&  pic.format == m_format)
			{
				return true;
			}

			destroyReorderImage(pic);

			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			const bool p010 = VK_FORMAT_G8_B8R8_2PLANE_420_UNORM != m_format;

			VkImageCreateInfo ci
			{
				.sType                 = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
				.pNext                 = NULL,
				.flags                 = VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT,
				.imageType             = VK_IMAGE_TYPE_2D,
				.format                = m_format,
				.extent                = { m_picture.width, m_picture.height, 1 },
				.mipLevels             = 1,
				.arrayLayers           = 1,
				.samples               = VK_SAMPLE_COUNT_1_BIT,
				.tiling                = VK_IMAGE_TILING_OPTIMAL,
				.usage                 = 0
					| VK_IMAGE_USAGE_TRANSFER_DST_BIT
					| VK_IMAGE_USAGE_SAMPLED_BIT
					,
				.sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
				.queueFamilyIndexCount = 0,
				.pQueueFamilyIndices   = NULL,
				.initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED,
			};

			VkResult result = vkCreateImage(device, &ci, allocCb, &pic.image);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateImage(reorder) failed (%d).", result);
				return false;
			}

			VkMemoryRequirements req = {};
			vkGetImageMemoryRequirements(device, pic.image, &req);

			VkMemoryAllocateInfo ai
			{
				.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
				.pNext           = NULL,
				.allocationSize  = req.size,
				.memoryTypeIndex = uint32_t(videoSelectMemoryType(m_renderer, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) ),
			};
			result = vkAllocateMemory(device, &ai, allocCb, &pic.memory);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkAllocateMemory(reorder) failed (%d).", result);
				destroyReorderImage(pic);
				return false;
			}

			result = vkBindImageMemory(device, pic.image, pic.memory, 0);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkBindImageMemory(reorder) failed (%d).", result);
				destroyReorderImage(pic);
				return false;
			}

			VkImageViewCreateInfo vci
			{
				.sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.pNext            = NULL,
				.flags            = 0,
				.image            = pic.image,
				.viewType         = VK_IMAGE_VIEW_TYPE_2D,
				.format           = p010 ? VK_FORMAT_R16_UNORM : VK_FORMAT_R8_UNORM,
				.components       = {},
				.subresourceRange =
				{
					.aspectMask     = VK_IMAGE_ASPECT_PLANE_0_BIT,
					.baseMipLevel   = 0,
					.levelCount     = 1,
					.baseArrayLayer = 0,
					.layerCount     = 1,
				},
			};
			result = vkCreateImageView(device, &vci, allocCb, &pic.yView);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateImageView(reorder Y) failed (%d).", result);
				destroyReorderImage(pic);
				return false;
			}

			vci.format = p010 ? VK_FORMAT_R16G16_UNORM : VK_FORMAT_R8G8_UNORM;
			vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_PLANE_1_BIT;
			result = vkCreateImageView(device, &vci, allocCb, &pic.cbcrView);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateImageView(reorder CbCr) failed (%d).", result);
				destroyReorderImage(pic);
				return false;
			}

			pic.layout = VK_IMAGE_LAYOUT_UNDEFINED;
			pic.width  = m_picture.width;
			pic.height = m_picture.height;
			pic.format = m_format;

			return true;
		}

		bool dispatchYuvToRgb(uint32_t _displaySlot, TextureVK& _dst)
		{
			const ReorderedPicture& picture = m_reorderPool[_displaySlot];
			const bool p010 = VK_FORMAT_G8_B8R8_2PLANE_420_UNORM != picture.format;

			const TextureFormat::Enum dstFormat = TextureFormat::Enum(_dst.m_textureFormat);
			const ProgramHandle program = g_videoDecode->getProgram(dstFormat);
			BX_ASSERT(isValid(program), "Video decode program not initialized.");

			VkPipeline pso = videoGetPipeline(m_renderer, program);
			if (VK_NULL_HANDLE == pso)
			{
				return false;
			}

			const ProgramVK& prog = videoGetProgram(m_renderer, program);
			VkDevice device = s_videoVK.device;
			VkCommandBuffer commandBuffer = videoGetCommandBuffer(m_renderer);

			if (VK_NULL_HANDLE == m_yuvDescriptorPool)
			{
				const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

				VkDescriptorPoolSize poolSizes[]
				{
					{ .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, .descriptorCount = kYuvDescriptorRingSize     },
					{ .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          .descriptorCount = kYuvDescriptorRingSize     },
					{ .type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,          .descriptorCount = kYuvDescriptorRingSize * 2 },
					{ .type = VK_DESCRIPTOR_TYPE_SAMPLER,                .descriptorCount = kYuvDescriptorRingSize * 2 },
				};

				VkDescriptorPoolCreateInfo dpci
				{
					.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
					.pNext         = NULL,
					.flags         = 0,
					.maxSets       = kYuvDescriptorRingSize,
					.poolSizeCount = BX_COUNTOF(poolSizes),
					.pPoolSizes    = poolSizes,
				};

				VkResult result = vkCreateDescriptorPool(device, &dpci, allocCb, &m_yuvDescriptorPool);
				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkCreateDescriptorPool(YUV->RGB) failed (%d).", result);
					return false;
				}

				::VkDescriptorSetLayout layouts[kYuvDescriptorRingSize];
				for (uint32_t ii = 0; ii < kYuvDescriptorRingSize; ++ii)
				{
					layouts[ii] = prog.m_descriptorSetLayout;
				}

				VkDescriptorSetAllocateInfo dsai
				{
					.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
					.pNext              = NULL,
					.descriptorPool     = m_yuvDescriptorPool,
					.descriptorSetCount = kYuvDescriptorRingSize,
					.pSetLayouts        = layouts,
				};
				result = vkAllocateDescriptorSets(device, &dsai, m_yuvDescriptorSet);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkAllocateDescriptorSets(YUV->RGB ring) failed (%d).", result);
					return false;
				}
			}

			VkDescriptorSet descriptorSet = m_yuvDescriptorSet[m_yuvDescriptorIndex];
			m_yuvDescriptorIndex = (m_yuvDescriptorIndex + 1) % kYuvDescriptorRingSize;

			_dst.setState(commandBuffer, VK_IMAGE_LAYOUT_GENERAL);

			VkImageView dstView = VK_NULL_HANDLE;
			{
				VkImageViewCreateInfo viewInfo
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

				const VkResult result = vkCreateImageView(device, &viewInfo, s_videoVK.allocCb, &dstView);

				if (VK_SUCCESS != result)
				{
					BX_TRACE("VideoDecoderVK: vkCreateImageView(YUV->RGB dst) failed (%d).", result);
					return false;
				}
			}

			VkDescriptorImageInfo imageInfo[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS * 2] = {};
			VkWriteDescriptorSet     writes[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS * 2] = {};
			uint32_t imageCount = 0;
			uint32_t writeCount = 0;

			const uint32_t samplerFlags = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_W_CLAMP;
			VkSampler ySampler    = videoGetSampler(m_renderer, samplerFlags, p010 ? VK_FORMAT_R16_UNORM    : VK_FORMAT_R8_UNORM);
			VkSampler cbcrSampler = videoGetSampler(m_renderer, samplerFlags, p010 ? VK_FORMAT_R16G16_UNORM : VK_FORMAT_R8G8_UNORM);

			for (uint32_t stage = 0; stage < BGFX_CONFIG_MAX_TEXTURE_SAMPLERS; ++stage)
			{
				const BindInfo& bindInfo = prog.m_bindInfo[stage];
				if (!isValid(bindInfo.uniformHandle) )
				{
					continue;
				}

				if (BindType::Image == bindInfo.type)
				{
					imageInfo[imageCount] =
					{
						.sampler     = VK_NULL_HANDLE,
						.imageView   = dstView,
						.imageLayout = VK_IMAGE_LAYOUT_GENERAL,
					};

					writes[writeCount] =
					{
						.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
						.pNext            = NULL,
						.dstSet           = descriptorSet,
						.dstBinding       = bindInfo.binding,
						.dstArrayElement  = 0,
						.descriptorCount  = 1,
						.descriptorType   = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
						.pImageInfo       = &imageInfo[imageCount],
						.pBufferInfo      = NULL,
						.pTexelBufferView = NULL,
					};
					++writeCount;
					++imageCount;
				}
				else if (BindType::Sampler == bindInfo.type)
				{
					const bool yPlane = 1 == stage;

					imageInfo[imageCount] =
					{
						.sampler     = yPlane ? ySampler : cbcrSampler,
						.imageView   = yPlane ? picture.yView : picture.cbcrView,
						.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					};

					writes[writeCount] =
					{
						.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
						.pNext            = NULL,
						.dstSet           = descriptorSet,
						.dstBinding       = bindInfo.binding,
						.dstArrayElement  = 0,
						.descriptorCount  = 1,
						.descriptorType   = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
						.pImageInfo       = &imageInfo[imageCount],
						.pBufferInfo      = NULL,
						.pTexelBufferView = NULL,
					};
					++writeCount;

					writes[writeCount] =
					{
						.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
						.pNext            = NULL,
						.dstSet           = descriptorSet,
						.dstBinding       = bindInfo.samplerBinding,
						.dstArrayElement  = 0,
						.descriptorCount  = 1,
						.descriptorType   = VK_DESCRIPTOR_TYPE_SAMPLER,
						.pImageInfo       = &imageInfo[imageCount],
						.pBufferInfo      = NULL,
						.pTexelBufferView = NULL,
					};
					++writeCount;
					++imageCount;
				}
			}

			VkDescriptorBufferInfo bufferInfo
			{
				.buffer = m_yuvToRgbBuffer,
				.offset = 0,
				.range  = prog.m_vsh->m_size,
			};

			const uint32_t dynamicOffset = picture.config * kConfigStride;
			uint32_t numDynamicOffsets = 0;

			if (0 < prog.m_vsh->m_size)
			{
				writes[writeCount] =
				{
					.sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.pNext            = NULL,
					.dstSet           = descriptorSet,
					.dstBinding       = prog.m_vsh->m_uniformBinding,
					.dstArrayElement  = 0,
					.descriptorCount  = 1,
					.descriptorType   = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
					.pImageInfo       = NULL,
					.pBufferInfo      = &bufferInfo,
					.pTexelBufferView = NULL,
				};
				++writeCount;
				++numDynamicOffsets;
			}

			vkUpdateDescriptorSets(device, writeCount, writes, 0, NULL);

			{
				VkImageMemoryBarrier reorderImb
				{
					.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
					.pNext               = NULL,
					.srcAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
					.dstAccessMask       = VK_ACCESS_SHADER_READ_BIT,
					.oldLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					.newLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
					.image               = picture.image,
					.subresourceRange    =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = 1,
						.baseArrayLayer = 0,
						.layerCount     = 1,
					},
				};
				vkCmdPipelineBarrier(commandBuffer
					, VK_PIPELINE_STAGE_TRANSFER_BIT
					, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
					, 0
					, 0, NULL
					, 0, NULL
					, 1, &reorderImb
					);
			}

			vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pso);
			vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, prog.m_pipelineLayout, 0, 1, &descriptorSet, numDynamicOffsets, &dynamicOffset);
			vkCmdDispatch(commandBuffer, bx::max<uint32_t>((m_dstWidth + 7) / 8, 1), bx::max<uint32_t>((m_dstHeight + 7) / 8, 1), 1);

			{
				VkImageMemoryBarrier imb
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
					.subresourceRange    =
					{
						.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
						.baseMipLevel   = 0,
						.levelCount     = 1,
						.baseArrayLayer = 0,
						.layerCount     = 1,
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
					, 1, &imb
					);
			}

			videoRelease(m_renderer, dstView);

			return true;
		}

		bool createSessionParameters()
		{
			switch (m_codec)
			{
			case VideoCodec::H265: return createH265SessionParameters();
			case VideoCodec::AV1:  return createAv1SessionParameters();
			case VideoCodec::VP9:  return true;
			default:               break;
			}

			return createH264SessionParameters();
		}

		bool createAv1SessionParameters()
		{
			const av1::SequenceHeader& seq = m_av1.seq;

			bx::memCopy(&m_av1SessionSeq, &seq, sizeof(m_av1SessionSeq) );

			const StdVideoAV1TimingInfo timingInfo
			{
				.flags                         = { .equal_picture_interval = uint32_t(seq.timing_info.equal_picture_interval), .reserved = 0 },
				.num_units_in_display_tick     = seq.timing_info.num_units_in_display_tick,
				.time_scale                    = seq.timing_info.time_scale,
				.num_ticks_per_picture_minus_1 = seq.timing_info.num_ticks_per_picture_minus_1,
			};

			const StdVideoAV1ColorConfig colorConfig
			{
				.flags =
				{
					.mono_chrome                    = uint32_t(seq.color_config.mono_chrome),
					.color_range                    = uint32_t(seq.color_config.color_range),
					.separate_uv_delta_q            = uint32_t(seq.color_config.separate_uv_delta_q),
					.color_description_present_flag = uint32_t(seq.color_config.color_description_present_flag),
					.reserved                       = 0,
				},
				.BitDepth                 = uint8_t(seq.BitDepth),
				.subsampling_x            = uint8_t(seq.color_config.subsampling_x),
				.subsampling_y            = uint8_t(seq.color_config.subsampling_y),
				.reserved1                = 0,
				.color_primaries          = StdVideoAV1ColorPrimaries(seq.color_config.color_primaries),
				.transfer_characteristics = StdVideoAV1TransferCharacteristics(seq.color_config.transfer_characteristics),
				.matrix_coefficients      = StdVideoAV1MatrixCoefficients(seq.color_config.matrix_coefficients),
				.chroma_sample_position   = StdVideoAV1ChromaSamplePosition(seq.color_config.chroma_sample_position),
			};

			const StdVideoAV1SequenceHeader stdSeq
			{
				.flags =
				{
					.still_picture                      = uint32_t(seq.still_picture),
					.reduced_still_picture_header       = uint32_t(seq.reduced_still_picture_header),
					.use_128x128_superblock             = uint32_t(seq.use_128x128_superblock),
					.enable_filter_intra                = uint32_t(seq.enable_filter_intra),
					.enable_intra_edge_filter           = uint32_t(seq.enable_intra_edge_filter),
					.enable_interintra_compound         = uint32_t(seq.enable_interintra_compound),
					.enable_masked_compound             = uint32_t(seq.enable_masked_compound),
					.enable_warped_motion               = uint32_t(seq.enable_warped_motion),
					.enable_dual_filter                 = uint32_t(seq.enable_dual_filter),
					.enable_order_hint                  = uint32_t(seq.enable_order_hint),
					.enable_jnt_comp                    = uint32_t(seq.enable_jnt_comp),
					.enable_ref_frame_mvs               = uint32_t(seq.enable_ref_frame_mvs),
					.frame_id_numbers_present_flag      = uint32_t(seq.frame_id_numbers_present_flag),
					.enable_superres                    = uint32_t(seq.enable_superres),
					.enable_cdef                        = uint32_t(seq.enable_cdef),
					.enable_restoration                 = uint32_t(seq.enable_restoration),
					.film_grain_params_present          = uint32_t(seq.film_grain_params_present),
					.timing_info_present_flag           = uint32_t(seq.timing_info_present_flag),
					.initial_display_delay_present_flag = uint32_t(seq.initial_display_delay_present_flag),
					.reserved                           = 0,
				},
				.seq_profile                        = StdVideoAV1Profile(seq.seq_profile),
				.frame_width_bits_minus_1           = uint8_t(seq.frame_width_bits_minus_1),
				.frame_height_bits_minus_1          = uint8_t(seq.frame_height_bits_minus_1),
				.max_frame_width_minus_1            = uint16_t(seq.max_frame_width_minus_1),
				.max_frame_height_minus_1           = uint16_t(seq.max_frame_height_minus_1),
				.delta_frame_id_length_minus_2      = uint8_t(seq.delta_frame_id_length_minus_2),
				.additional_frame_id_length_minus_1 = uint8_t(seq.additional_frame_id_length_minus_1),
				.order_hint_bits_minus_1            = uint8_t(seq.order_hint_bits_minus_1),
				.seq_force_integer_mv               = uint8_t(seq.seq_force_integer_mv),
				.seq_force_screen_content_tools     = uint8_t(seq.seq_force_screen_content_tools),
				.reserved1                          = {},
				.pColorConfig                       = &colorConfig,
				.pTimingInfo                        = &timingInfo,
			};

			const VkVideoDecodeAV1SessionParametersCreateInfoKHR av1Ci
			{
				.sType              = VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_SESSION_PARAMETERS_CREATE_INFO_KHR,
				.pNext              = NULL,
				.pStdSequenceHeader = &stdSeq,
			};

			const VkVideoSessionParametersCreateInfoKHR ci
			{
				.sType                          = VK_STRUCTURE_TYPE_VIDEO_SESSION_PARAMETERS_CREATE_INFO_KHR,
				.pNext                          = &av1Ci,
				.flags                          = 0,
				.videoSessionParametersTemplate = VK_NULL_HANDLE,
				.videoSession                   = m_videoSession,
			};

			const VkResult result = vkCreateVideoSessionParametersKHR(s_videoVK.device, &ci, s_videoVK.allocCb, &m_sessionParams);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateVideoSessionParametersKHR(AV1) failed (%d).", result);
				return false;
			}

			return true;
		}

		bool createH265SessionParameters()
		{
			H265StdParameterSets& ps = m_h265Std;

			uint32_t numVps = 0;
			uint32_t numSps = 0;
			uint32_t numPps = 0;
			uint16_t vpsMask = 0;

			const auto toStdPtl = [](StdVideoH265ProfileTierLevel& _out, const h265::ProfileTierLevel& _ptl, uint8_t _bitDepth)
			{
				const bool knownProfile = bx::isInRange<int32_t>(_ptl.general_profile_idc, h265::PROFILE_IDC_MAIN, h265::PROFILE_IDC_RANGE_EXTENSIONS);

				_out =
				{
					.flags =
					{
						.general_tier_flag                  = uint32_t(_ptl.general_tier_flag),
						.general_progressive_source_flag    = uint32_t(_ptl.general_progressive_source_flag),
						.general_interlaced_source_flag     = uint32_t(_ptl.general_interlaced_source_flag),
						.general_non_packed_constraint_flag = uint32_t(_ptl.general_non_packed_constraint_flag),
						.general_frame_only_constraint_flag = uint32_t(_ptl.general_frame_only_constraint_flag),
					},
					.general_profile_idc = knownProfile
						? StdVideoH265ProfileIdc(_ptl.general_profile_idc)
						: 8 < _bitDepth ? STD_VIDEO_H265_PROFILE_IDC_MAIN_10 : STD_VIDEO_H265_PROFILE_IDC_MAIN
						,
					.general_level_idc = translateH265Level(_ptl.general_level_idc),
				};
			};

			const auto toStdDpbMgr = [](StdVideoH265DecPicBufMgr& _out, const h265::SPS& _sps)
			{
				bx::memSet(&_out, 0, sizeof(_out) );

				for (int32_t ii = 0; ii <= _sps.sps_max_sub_layers_minus1 && ii < int32_t(STD_VIDEO_H265_SUBLAYERS_LIST_SIZE); ++ii)
				{
					_out.max_latency_increase_plus1[ii]   = uint32_t(_sps.sps_max_latency_increase_plus1[ii]);
					_out.max_dec_pic_buffering_minus1[ii] = uint8_t(_sps.sps_max_dec_pic_buffering_minus1[ii]);
					_out.max_num_reorder_pics[ii]         = uint8_t(_sps.sps_max_num_reorder_pics[ii]);
				}
			};

			for (uint32_t ii = 0; ii < kVideoMaxH265SpsCount; ++ii)
			{
				if (!m_h265.spsValid[ii])
				{
					continue;
				}

				const h265::SPS& sps = m_h265.sps[ii];
				const uint8_t bitDepth = getH265BitDepth(sps);
				const uint32_t vpsId = uint32_t(sps.sps_video_parameter_set_id) & h265::MAX_VPS_ID;

				if (0 == (vpsMask & (1 << vpsId) ) )
				{
					vpsMask = uint16_t(vpsMask | (1 << vpsId) );

					toStdPtl(ps.vpsPtl[numVps], sps.ptl, bitDepth);
					toStdDpbMgr(ps.vpsDpbMgr[numVps], sps);

					ps.vps[numVps] =
					{
						.flags =
						{
							.vps_temporal_id_nesting_flag             = uint32_t(sps.sps_temporal_id_nesting_flag),
							.vps_sub_layer_ordering_info_present_flag = uint32_t(sps.sps_sub_layer_ordering_info_present_flag),
							.vps_timing_info_present_flag             = 0,
							.vps_poc_proportional_to_timing_flag      = 0,
						},
						.vps_video_parameter_set_id        = uint8_t(vpsId),
						.vps_max_sub_layers_minus1         = uint8_t(sps.sps_max_sub_layers_minus1),
						.reserved1                         = 0,
						.reserved2                         = 0,
						.vps_num_units_in_tick             = 0,
						.vps_time_scale                    = 0,
						.vps_num_ticks_poc_diff_one_minus1 = 0,
						.reserved3                         = 0,
						.pDecPicBufMgr                     = &ps.vpsDpbMgr[numVps],
						.pHrdParameters                    = NULL,
						.pProfileTierLevel                 = &ps.vpsPtl[numVps],
					};

					++numVps;
				}

				toStdPtl(ps.spsPtl[numSps], sps.ptl, bitDepth);
				toStdDpbMgr(ps.spsDpbMgr[numSps], sps);
				toStdScalingLists(ps.spsScaling[numSps], sps.scaling_list);

				const uint32_t numStRps = bx::min<uint32_t>(uint32_t(sps.num_short_term_ref_pic_sets), STD_VIDEO_H265_MAX_SHORT_TERM_REF_PIC_SETS);

				for (uint32_t jj = 0; jj < numStRps; ++jj)
				{
					toStdShortTermRefPicSet(ps.spsStRps[numSps][jj], sps.st_rps[jj]);
				}

				StdVideoH265LongTermRefPicsSps& ltRps = ps.spsLtRps[numSps];
				bx::memSet(&ltRps, 0, sizeof(ltRps) );

				for (int32_t jj = 0; jj < sps.num_long_term_ref_pics_sps && jj < int32_t(STD_VIDEO_H265_MAX_LONG_TERM_REF_PICS_SPS); ++jj)
				{
					ltRps.used_by_curr_pic_lt_sps_flag |= uint32_t(sps.used_by_curr_pic_lt_sps_flag[jj]) << jj;
					ltRps.lt_ref_pic_poc_lsb_sps[jj]    = uint32_t(sps.lt_ref_pic_poc_lsb_sps[jj]);
				}

				ps.sps[numSps] =
				{
					.flags =
					{
						.sps_temporal_id_nesting_flag                    = uint32_t(sps.sps_temporal_id_nesting_flag),
						.separate_colour_plane_flag                      = uint32_t(sps.separate_colour_plane_flag),
						.conformance_window_flag                         = uint32_t(sps.conformance_window_flag),
						.sps_sub_layer_ordering_info_present_flag        = uint32_t(sps.sps_sub_layer_ordering_info_present_flag),
						.scaling_list_enabled_flag                       = uint32_t(sps.scaling_list_enabled_flag),
						.sps_scaling_list_data_present_flag              = uint32_t(sps.sps_scaling_list_data_present_flag),
						.amp_enabled_flag                                = uint32_t(sps.amp_enabled_flag),
						.sample_adaptive_offset_enabled_flag             = uint32_t(sps.sample_adaptive_offset_enabled_flag),
						.pcm_enabled_flag                                = uint32_t(sps.pcm_enabled_flag),
						.pcm_loop_filter_disabled_flag                   = uint32_t(sps.pcm_loop_filter_disabled_flag),
						.long_term_ref_pics_present_flag                 = uint32_t(sps.long_term_ref_pics_present_flag),
						.sps_temporal_mvp_enabled_flag                   = uint32_t(sps.sps_temporal_mvp_enabled_flag),
						.strong_intra_smoothing_enabled_flag             = uint32_t(sps.strong_intra_smoothing_enabled_flag),
						.vui_parameters_present_flag                     = 0,
						.sps_extension_present_flag                      = uint32_t(sps.sps_extension_present_flag),
						.sps_range_extension_flag                        = uint32_t(sps.sps_range_extension_flag),
						.transform_skip_rotation_enabled_flag            = uint32_t(sps.range.transform_skip_rotation_enabled_flag),
						.transform_skip_context_enabled_flag             = uint32_t(sps.range.transform_skip_context_enabled_flag),
						.implicit_rdpcm_enabled_flag                     = uint32_t(sps.range.implicit_rdpcm_enabled_flag),
						.explicit_rdpcm_enabled_flag                     = uint32_t(sps.range.explicit_rdpcm_enabled_flag),
						.extended_precision_processing_flag              = uint32_t(sps.range.extended_precision_processing_flag),
						.intra_smoothing_disabled_flag                   = uint32_t(sps.range.intra_smoothing_disabled_flag),
						.high_precision_offsets_enabled_flag             = uint32_t(sps.range.high_precision_offsets_enabled_flag),
						.persistent_rice_adaptation_enabled_flag         = uint32_t(sps.range.persistent_rice_adaptation_enabled_flag),
						.cabac_bypass_alignment_enabled_flag             = uint32_t(sps.range.cabac_bypass_alignment_enabled_flag),
						.sps_scc_extension_flag                          = 0,
						.sps_curr_pic_ref_enabled_flag                   = 0,
						.palette_mode_enabled_flag                       = 0,
						.sps_palette_predictor_initializers_present_flag = 0,
						.intra_boundary_filtering_disabled_flag          = 0,
					},
					.chroma_format_idc                             = StdVideoH265ChromaFormatIdc(sps.chroma_format_idc),
					.pic_width_in_luma_samples                     = uint32_t(sps.pic_width_in_luma_samples),
					.pic_height_in_luma_samples                    = uint32_t(sps.pic_height_in_luma_samples),
					.sps_video_parameter_set_id                    = uint8_t(vpsId),
					.sps_max_sub_layers_minus1                     = uint8_t(sps.sps_max_sub_layers_minus1),
					.sps_seq_parameter_set_id                      = uint8_t(sps.sps_seq_parameter_set_id),
					.bit_depth_luma_minus8                         = uint8_t(sps.bit_depth_luma_minus8),
					.bit_depth_chroma_minus8                       = uint8_t(sps.bit_depth_chroma_minus8),
					.log2_max_pic_order_cnt_lsb_minus4             = uint8_t(sps.log2_max_pic_order_cnt_lsb_minus4),
					.log2_min_luma_coding_block_size_minus3        = uint8_t(sps.log2_min_luma_coding_block_size_minus3),
					.log2_diff_max_min_luma_coding_block_size      = uint8_t(sps.log2_diff_max_min_luma_coding_block_size),
					.log2_min_luma_transform_block_size_minus2     = uint8_t(sps.log2_min_luma_transform_block_size_minus2),
					.log2_diff_max_min_luma_transform_block_size   = uint8_t(sps.log2_diff_max_min_luma_transform_block_size),
					.max_transform_hierarchy_depth_inter           = uint8_t(sps.max_transform_hierarchy_depth_inter),
					.max_transform_hierarchy_depth_intra           = uint8_t(sps.max_transform_hierarchy_depth_intra),
					.num_short_term_ref_pic_sets                   = uint8_t(numStRps),
					.num_long_term_ref_pics_sps                    = uint8_t(sps.num_long_term_ref_pics_sps),
					.pcm_sample_bit_depth_luma_minus1              = uint8_t(sps.pcm_sample_bit_depth_luma_minus1),
					.pcm_sample_bit_depth_chroma_minus1            = uint8_t(sps.pcm_sample_bit_depth_chroma_minus1),
					.log2_min_pcm_luma_coding_block_size_minus3    = uint8_t(sps.log2_min_pcm_luma_coding_block_size_minus3),
					.log2_diff_max_min_pcm_luma_coding_block_size  = uint8_t(sps.log2_diff_max_min_pcm_luma_coding_block_size),
					.reserved1                                     = 0,
					.reserved2                                     = 0,
					.palette_max_size                              = 0,
					.delta_palette_max_predictor_size              = 0,
					.motion_vector_resolution_control_idc          = 0,
					.sps_num_palette_predictor_initializers_minus1 = 0,
					.conf_win_left_offset                          = uint32_t(sps.conf_win_left_offset),
					.conf_win_right_offset                         = uint32_t(sps.conf_win_right_offset),
					.conf_win_top_offset                           = uint32_t(sps.conf_win_top_offset),
					.conf_win_bottom_offset                        = uint32_t(sps.conf_win_bottom_offset),
					.pProfileTierLevel                             = &ps.spsPtl[numSps],
					.pDecPicBufMgr                                 = &ps.spsDpbMgr[numSps],
					.pScalingLists                                 = 0 != sps.scaling_list_enabled_flag ? &ps.spsScaling[numSps] : NULL,
					.pShortTermRefPicSet                           = 0 != numStRps ? ps.spsStRps[numSps] : NULL,
					.pLongTermRefPicsSps                           = 0 != sps.long_term_ref_pics_present_flag ? &ltRps : NULL,
					.pSequenceParameterSetVui                      = NULL,
					.pPredictorPaletteEntries                      = NULL,
				};

				++numSps;
			}

			for (uint32_t ii = 0; ii < kVideoMaxH265PpsCount; ++ii)
			{
				if (!m_h265.ppsValid[ii])
				{
					continue;
				}

				const h265::PPS& pps = m_h265.pps[ii];
				const h265::SPS& sps = m_h265.sps[pps.pps_seq_parameter_set_id];

				const h265::ScalingList& scalingList = 0 != pps.pps_scaling_list_data_present_flag
					? pps.scaling_list
					: sps.scaling_list
					;
				toStdScalingLists(ps.ppsScaling[numPps], scalingList);

				StdVideoH265PictureParameterSet& out = ps.pps[numPps];

				out =
				{
					.flags =
					{
						.dependent_slice_segments_enabled_flag           = uint32_t(pps.dependent_slice_segments_enabled_flag),
						.output_flag_present_flag                        = uint32_t(pps.output_flag_present_flag),
						.sign_data_hiding_enabled_flag                   = uint32_t(pps.sign_data_hiding_enabled_flag),
						.cabac_init_present_flag                         = uint32_t(pps.cabac_init_present_flag),
						.constrained_intra_pred_flag                     = uint32_t(pps.constrained_intra_pred_flag),
						.transform_skip_enabled_flag                     = uint32_t(pps.transform_skip_enabled_flag),
						.cu_qp_delta_enabled_flag                        = uint32_t(pps.cu_qp_delta_enabled_flag),
						.pps_slice_chroma_qp_offsets_present_flag        = uint32_t(pps.pps_slice_chroma_qp_offsets_present_flag),
						.weighted_pred_flag                              = uint32_t(pps.weighted_pred_flag),
						.weighted_bipred_flag                            = uint32_t(pps.weighted_bipred_flag),
						.transquant_bypass_enabled_flag                  = uint32_t(pps.transquant_bypass_enabled_flag),
						.tiles_enabled_flag                              = uint32_t(pps.tiles_enabled_flag),
						.entropy_coding_sync_enabled_flag                = uint32_t(pps.entropy_coding_sync_enabled_flag),
						.uniform_spacing_flag                            = uint32_t(pps.uniform_spacing_flag),
						.loop_filter_across_tiles_enabled_flag           = uint32_t(pps.loop_filter_across_tiles_enabled_flag),
						.pps_loop_filter_across_slices_enabled_flag      = uint32_t(pps.pps_loop_filter_across_slices_enabled_flag),
						.deblocking_filter_control_present_flag          = uint32_t(pps.deblocking_filter_control_present_flag),
						.deblocking_filter_override_enabled_flag         = uint32_t(pps.deblocking_filter_override_enabled_flag),
						.pps_deblocking_filter_disabled_flag             = uint32_t(pps.pps_deblocking_filter_disabled_flag),
						.pps_scaling_list_data_present_flag              = uint32_t(pps.pps_scaling_list_data_present_flag),
						.lists_modification_present_flag                 = uint32_t(pps.lists_modification_present_flag),
						.slice_segment_header_extension_present_flag     = uint32_t(pps.slice_segment_header_extension_present_flag),
						.pps_extension_present_flag                      = uint32_t(pps.pps_extension_present_flag),
						.cross_component_prediction_enabled_flag         = uint32_t(pps.range.cross_component_prediction_enabled_flag),
						.chroma_qp_offset_list_enabled_flag              = uint32_t(pps.range.chroma_qp_offset_list_enabled_flag),
						.pps_curr_pic_ref_enabled_flag                   = 0,
						.residual_adaptive_colour_transform_enabled_flag = 0,
						.pps_slice_act_qp_offsets_present_flag           = 0,
						.pps_palette_predictor_initializers_present_flag = 0,
						.monochrome_palette_flag                         = 0,
						.pps_range_extension_flag                        = uint32_t(pps.pps_range_extension_flag),
					},
					.pps_pic_parameter_set_id                  = uint8_t(pps.pps_pic_parameter_set_id),
					.pps_seq_parameter_set_id                  = uint8_t(pps.pps_seq_parameter_set_id),
					.sps_video_parameter_set_id                = uint8_t(uint32_t(sps.sps_video_parameter_set_id) & h265::MAX_VPS_ID),
					.num_extra_slice_header_bits               = uint8_t(pps.num_extra_slice_header_bits),
					.num_ref_idx_l0_default_active_minus1      = uint8_t(pps.num_ref_idx_l0_default_active_minus1),
					.num_ref_idx_l1_default_active_minus1      = uint8_t(pps.num_ref_idx_l1_default_active_minus1),
					.init_qp_minus26                           = int8_t(pps.init_qp_minus26),
					.diff_cu_qp_delta_depth                    = uint8_t(pps.diff_cu_qp_delta_depth),
					.pps_cb_qp_offset                          = int8_t(pps.pps_cb_qp_offset),
					.pps_cr_qp_offset                          = int8_t(pps.pps_cr_qp_offset),
					.pps_beta_offset_div2                      = int8_t(pps.pps_beta_offset_div2),
					.pps_tc_offset_div2                        = int8_t(pps.pps_tc_offset_div2),
					.log2_parallel_merge_level_minus2          = uint8_t(pps.log2_parallel_merge_level_minus2),
					.log2_max_transform_skip_block_size_minus2 = uint8_t(pps.range.log2_max_transform_skip_block_size_minus2),
					.diff_cu_chroma_qp_offset_depth            = uint8_t(pps.range.diff_cu_chroma_qp_offset_depth),
					.chroma_qp_offset_list_len_minus1          = uint8_t(pps.range.chroma_qp_offset_list_len_minus1),
					.cb_qp_offset_list                         = {},
					.cr_qp_offset_list                         = {},
					.log2_sao_offset_scale_luma                = uint8_t(pps.range.log2_sao_offset_scale_luma),
					.log2_sao_offset_scale_chroma              = uint8_t(pps.range.log2_sao_offset_scale_chroma),
					.pps_act_y_qp_offset_plus5                 = 0,
					.pps_act_cb_qp_offset_plus5                = 0,
					.pps_act_cr_qp_offset_plus3                = 0,
					.pps_num_palette_predictor_initializers    = 0,
					.luma_bit_depth_entry_minus8               = 0,
					.chroma_bit_depth_entry_minus8             = 0,
					.num_tile_columns_minus1                   = uint8_t(pps.num_tile_columns_minus1),
					.num_tile_rows_minus1                      = uint8_t(pps.num_tile_rows_minus1),
					.reserved1                                 = 0,
					.reserved2                                 = 0,
					.column_width_minus1                       = {},
					.row_height_minus1                         = {},
					.reserved3                                 = 0,
					.pScalingLists                             = 0 != sps.scaling_list_enabled_flag ? &ps.ppsScaling[numPps] : NULL,
					.pPredictorPaletteEntries                  = NULL,
				};

				for (uint32_t jj = 0; jj < STD_VIDEO_H265_CHROMA_QP_OFFSET_LIST_SIZE; ++jj)
				{
					out.cb_qp_offset_list[jj] = int8_t(pps.range.cb_qp_offset_list[jj]);
					out.cr_qp_offset_list[jj] = int8_t(pps.range.cr_qp_offset_list[jj]);
				}

				for (int32_t jj = 0; jj < pps.num_tile_columns_minus1 && jj < int32_t(STD_VIDEO_H265_CHROMA_QP_OFFSET_TILE_COLS_LIST_SIZE); ++jj)
				{
					out.column_width_minus1[jj] = uint16_t(pps.column_width_minus1[jj]);
				}

				for (int32_t jj = 0; jj < pps.num_tile_rows_minus1 && jj < int32_t(STD_VIDEO_H265_CHROMA_QP_OFFSET_TILE_ROWS_LIST_SIZE); ++jj)
				{
					out.row_height_minus1[jj] = uint16_t(pps.row_height_minus1[jj]);
				}

				++numPps;
			}

			if (0 == numSps
			||  0 == numPps)
			{
				BX_TRACE("VideoDecoderVK: no H.265 SPS/PPS to populate session parameters.");
				return false;
			}

			VkVideoDecodeH265SessionParametersAddInfoKHR addInfo
			{
				.sType       = VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_SESSION_PARAMETERS_ADD_INFO_KHR,
				.pNext       = NULL,
				.stdVPSCount = numVps,
				.pStdVPSs    = ps.vps,
				.stdSPSCount = numSps,
				.pStdSPSs    = ps.sps,
				.stdPPSCount = numPps,
				.pStdPPSs    = ps.pps,
			};

			VkVideoDecodeH265SessionParametersCreateInfoKHR h265Ci
			{
				.sType              = VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_SESSION_PARAMETERS_CREATE_INFO_KHR,
				.pNext              = NULL,
				.maxStdVPSCount     = numVps,
				.maxStdSPSCount     = numSps,
				.maxStdPPSCount     = numPps,
				.pParametersAddInfo = &addInfo,
			};

			VkVideoSessionParametersCreateInfoKHR ci
			{
				.sType                          = VK_STRUCTURE_TYPE_VIDEO_SESSION_PARAMETERS_CREATE_INFO_KHR,
				.pNext                          = &h265Ci,
				.flags                          = 0,
				.videoSessionParametersTemplate = VK_NULL_HANDLE,
				.videoSession                   = m_videoSession,
			};

			const VkResult result = vkCreateVideoSessionParametersKHR(s_videoVK.device, &ci, s_videoVK.allocCb, &m_sessionParams);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateVideoSessionParametersKHR(H.265) failed (%d).", result);
				return false;
			}

			return true;
		}

		bool createH264SessionParameters()
		{
			VkDevice device = s_videoVK.device;
			const VkAllocationCallbacks* allocCb = s_videoVK.allocCb;

			uint32_t numSps = 0;
			uint32_t numPps = 0;
			StdVideoH264SequenceParameterSet vkSpsArr[BX_COUNTOF(m_spsArray)] = {};
			StdVideoH264PictureParameterSet  vkPpsArr[BX_COUNTOF(m_ppsArray)] = {};
			StdVideoH264ScalingLists         vkSpsScalingArr[BX_COUNTOF(m_spsArray)] = {};
			StdVideoH264ScalingLists         vkPpsScalingArr[BX_COUNTOF(m_ppsArray)] = {};

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_spsArray); ++ii)
			{
				if (!m_spsValid[ii])
				{
					continue;
				}

				const h264::SPS& sps = m_spsArray[ii];
				StdVideoH264ScalingLists& vkScaling = vkSpsScalingArr[numSps];

				toStdScalingLists(
					  vkScaling
					, sps.seq_scaling_list_present_flag
					, sps.UseDefaultScalingMatrix4x4Flag
					, sps.UseDefaultScalingMatrix8x8Flag
					, sps.ScalingList4x4
					, sps.ScalingList8x8
					);

				vkSpsArr[numSps++] =
				{
					.flags =
					{
						.constraint_set0_flag                 = uint32_t(sps.constraint_set0_flag),
						.constraint_set1_flag                 = uint32_t(sps.constraint_set1_flag),
						.constraint_set2_flag                 = uint32_t(sps.constraint_set2_flag),
						.constraint_set3_flag                 = uint32_t(sps.constraint_set3_flag),
						.constraint_set4_flag                 = uint32_t(sps.constraint_set4_flag),
						.constraint_set5_flag                 = uint32_t(sps.constraint_set5_flag),
						.direct_8x8_inference_flag            = uint32_t(sps.direct_8x8_inference_flag),
						.mb_adaptive_frame_field_flag         = uint32_t(sps.mb_adaptive_frame_field_flag),
						.frame_mbs_only_flag                  = uint32_t(sps.frame_mbs_only_flag),
						.delta_pic_order_always_zero_flag     = uint32_t(sps.delta_pic_order_always_zero_flag),
						.separate_colour_plane_flag           = uint32_t(sps.separate_colour_plane_flag),
						.gaps_in_frame_num_value_allowed_flag = uint32_t(sps.gaps_in_frame_num_value_allowed_flag),
						.qpprime_y_zero_transform_bypass_flag = uint32_t(sps.qpprime_y_zero_transform_bypass_flag),
						.frame_cropping_flag                  = uint32_t(sps.frame_cropping_flag),
						.seq_scaling_matrix_present_flag      = uint32_t(sps.seq_scaling_matrix_present_flag),
						.vui_parameters_present_flag          = 0,
					},
					.profile_idc                           = StdVideoH264ProfileIdc(sps.profile_idc),
					.level_idc                             = translateH264Level(sps.level_idc),
					.chroma_format_idc                     = STD_VIDEO_H264_CHROMA_FORMAT_IDC_420,
					.seq_parameter_set_id                  = uint8_t(sps.seq_parameter_set_id),
					.bit_depth_luma_minus8                 = uint8_t(sps.bit_depth_luma_minus8),
					.bit_depth_chroma_minus8               = uint8_t(sps.bit_depth_chroma_minus8),
					.log2_max_frame_num_minus4             = uint8_t(sps.log2_max_frame_num_minus4),
					.pic_order_cnt_type                    = StdVideoH264PocType(sps.pic_order_cnt_type),
					.offset_for_non_ref_pic                = int32_t(sps.offset_for_non_ref_pic),
					.offset_for_top_to_bottom_field        = int32_t(sps.offset_for_top_to_bottom_field),
					.log2_max_pic_order_cnt_lsb_minus4     = uint8_t(sps.log2_max_pic_order_cnt_lsb_minus4),
					.num_ref_frames_in_pic_order_cnt_cycle = uint8_t(sps.num_ref_frames_in_pic_order_cnt_cycle),
					.max_num_ref_frames                    = uint8_t(sps.num_ref_frames),
					.reserved1                             = 0,
					.pic_width_in_mbs_minus1               = uint32_t(sps.pic_width_in_mbs_minus1),
					.pic_height_in_map_units_minus1        = uint32_t(sps.pic_height_in_map_units_minus1),
					.frame_crop_left_offset                = uint32_t(sps.frame_crop_left_offset),
					.frame_crop_right_offset               = uint32_t(sps.frame_crop_right_offset),
					.frame_crop_top_offset                 = uint32_t(sps.frame_crop_top_offset),
					.frame_crop_bottom_offset              = uint32_t(sps.frame_crop_bottom_offset),
					.reserved2                             = 0,
					.pOffsetForRefFrame                    = 0 != sps.num_ref_frames_in_pic_order_cnt_cycle ? sps.offset_for_ref_frame : NULL,
					.pScalingLists                         = 0 != sps.seq_scaling_matrix_present_flag ? &vkScaling : NULL,
					.pSequenceParameterSetVui              = NULL,
				};
			}

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_ppsArray); ++ii)
			{
				if (!m_ppsValid[ii])
				{
					continue;
				}
				const h264::PPS& pps = m_ppsArray[ii];
				StdVideoH264ScalingLists& vkScaling = vkPpsScalingArr[numPps];

				toStdScalingLists(
					  vkScaling
					, pps.pic_scaling_list_present_flag
					, pps.UseDefaultScalingMatrix4x4Flag
					, pps.UseDefaultScalingMatrix8x8Flag
					, pps.ScalingList4x4
					, pps.ScalingList8x8
					);

				vkPpsArr[numPps++] =
				{
					.flags =
					{
						.transform_8x8_mode_flag                      = uint32_t(pps.transform_8x8_mode_flag),
						.redundant_pic_cnt_present_flag               = uint32_t(pps.redundant_pic_cnt_present_flag),
						.constrained_intra_pred_flag                  = uint32_t(pps.constrained_intra_pred_flag),
						.deblocking_filter_control_present_flag       = uint32_t(pps.deblocking_filter_control_present_flag),
						.weighted_pred_flag                           = uint32_t(pps.weighted_pred_flag),
						.bottom_field_pic_order_in_frame_present_flag = uint32_t(pps.pic_order_present_flag),
						.entropy_coding_mode_flag                     = uint32_t(pps.entropy_coding_mode_flag),
						.pic_scaling_matrix_present_flag              = uint32_t(pps.pic_scaling_matrix_present_flag),
					},
					.seq_parameter_set_id                 = uint8_t(pps.seq_parameter_set_id),
					.pic_parameter_set_id                 = uint8_t(pps.pic_parameter_set_id),
					.num_ref_idx_l0_default_active_minus1 = uint8_t(pps.num_ref_idx_l0_active_minus1),
					.num_ref_idx_l1_default_active_minus1 = uint8_t(pps.num_ref_idx_l1_active_minus1),
					.weighted_bipred_idc                  = StdVideoH264WeightedBipredIdc(pps.weighted_bipred_idc),
					.pic_init_qp_minus26                  = int8_t(pps.pic_init_qp_minus26),
					.pic_init_qs_minus26                  = int8_t(pps.pic_init_qs_minus26),
					.chroma_qp_index_offset               = int8_t(pps.chroma_qp_index_offset),
					.second_chroma_qp_index_offset        = int8_t(pps.second_chroma_qp_index_offset),
					.pScalingLists                        = 0 != pps.pic_scaling_matrix_present_flag ? &vkScaling : NULL,
				};
			}

			if (0 == numSps
			||  0 == numPps)
			{
				BX_TRACE("VideoDecoderVK: no SPS/PPS to populate session parameters.");
				return false;
			}

			VkVideoDecodeH264SessionParametersAddInfoKHR addInfo
			{
				.sType       = VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_SESSION_PARAMETERS_ADD_INFO_KHR,
				.pNext       = NULL,
				.stdSPSCount = numSps,
				.pStdSPSs    = vkSpsArr,
				.stdPPSCount = numPps,
				.pStdPPSs    = vkPpsArr,
			};

			VkVideoDecodeH264SessionParametersCreateInfoKHR h264Ci
			{
				.sType              = VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_SESSION_PARAMETERS_CREATE_INFO_KHR,
				.pNext              = NULL,
				.maxStdSPSCount     = numSps,
				.maxStdPPSCount     = numPps,
				.pParametersAddInfo = &addInfo,
			};

			VkVideoSessionParametersCreateInfoKHR ci
			{
				.sType                          = VK_STRUCTURE_TYPE_VIDEO_SESSION_PARAMETERS_CREATE_INFO_KHR,
				.pNext                          = &h264Ci,
				.flags                          = 0,
				.videoSessionParametersTemplate = VK_NULL_HANDLE,
				.videoSession                   = m_videoSession,
			};

			VkResult result = vkCreateVideoSessionParametersKHR(device, &ci, allocCb, &m_sessionParams);

			if (VK_SUCCESS != result)
			{
				BX_TRACE("VideoDecoderVK: vkCreateVideoSessionParametersKHR failed (%d).", result);
				return false;
			}

			return true;
		}

		void resetReorder()
		{
			for (uint32_t ii = 0; ii < kVideoMaxReorderInFlight; ++ii)
			{
				if (int32_t(ii) != m_displayedSlot
				&&  int32_t(ii) != m_prevDisplayedSlot)
				{
					m_reorderPool[ii].displayOrder = -1;
				}
			}

			m_displayOrderNext = 0;
			m_nextSlot = 0;
		}

		bool             m_created;
		uint32_t         m_dstWidth;
		uint32_t         m_dstHeight;
		uint32_t         m_codedWidth;
		uint32_t         m_codedHeight;
		uint32_t         m_numDpbSlots;
		uint32_t         m_nextSlot;
		uint32_t         m_currentSlot;
		int32_t          m_displayOrderNext;
		int32_t          m_displayedSlot;
		int32_t          m_prevDisplayedSlot;
		ReorderedPicture m_reorderPool[kVideoMaxReorderInFlight];
		h264::SPS        m_spsArray[kVideoMaxH264SpsCount];
		h264::PPS        m_ppsArray[kVideoMaxH264PpsCount];
		bool             m_spsValid[kVideoMaxH264SpsCount];
		bool             m_ppsValid[kVideoMaxH264PpsCount];

		bgfx::AuQueue m_auQueue;

		uint32_t m_initFlags;
		uint32_t m_cachedAuBytes;

		VideoCodec::Enum m_codec;
		StreamConfig     m_streamConfig;

		H264Picture          m_h264Picture;
		H264Dpb              m_h264Dpb;
		uint32_t             m_sliceOffsets[bx::max(kVideoMaxH264SlicesPerPicture, kVideoMaxH265SlicesPerPicture)];
		uint32_t             m_h264ReorderSlot;
		H264Slot             m_h264Slots[kNumDpbSlots];

		H265ParameterSets    m_h265;
		H265StdParameterSets m_h265Std;
		H265Picture          m_h265Picture;
		H265Dpb              m_h265Dpb;

		Av1Stream           m_av1;
		Av1Frame            m_av1Frame;
		Av1StdPicture       m_av1Std;
		av1::SequenceHeader m_av1SessionSeq;

		Vp9Stream           m_vp9;
		Vp9Sequence         m_vp9Sequence;

		RendererContextVK* m_renderer;

		VkVideoSessionKHR           m_videoSession;
		VkVideoSessionParametersKHR m_sessionParams;

		VkDeviceMemory m_sessionMemory[kMaxSessionMemory];

		uint32_t       m_numSessionMemory;
		uint32_t       m_maxActiveRefs;

		VideoCodecProfileInfo           m_codecProfile;
		VkVideoProfileInfoKHR           m_videoProfile;

		VkImage         m_dpbImage;
		VkDeviceMemory  m_dpbImageMemory;
		VkImageView     m_dpbImageView;
		VkImageLayout   m_dpbLayouts[kNumDpbSlots];
		bool            m_dpbCoincide;

		VkImage         m_decodeOutputImage;
		VkDeviceMemory  m_decodeOutputImageMemory;
		VkImageView     m_decodeOutputImageView;
		VkImageLayout   m_decodeOutputLayouts[kNumDpbSlots];
		uint32_t        m_numDecodeOutputs;
		bool            m_distinctOutput[kNumDpbSlots];

		VkFormat        m_format;

		VkBuffer        m_bitstreamBuffer;
		VkDeviceMemory  m_bitstreamBufferMemory;
		VkDeviceSize    m_bitstreamBufferSize;
		void*           m_bitstreamMapped;
		uint32_t        m_bitstreamAlignment;

		VkBuffer        m_yuvToRgbBuffer;
		VkDeviceMemory  m_yuvToRgbBufferMemory;
		uint8_t*        m_yuvToRgbMapped;
		uint32_t        m_config;

		VideoPictureRect m_picture;

		VkCommandPool   m_videoCommandPool;
		VkCommandBuffer m_videoCommandBuffer;
		VkFence         m_videoFence;
		VkCommandPool   m_copyCommandPool;

		VkCommandBuffer m_copyCommandBufferRing[kCopyRingSize];

		VkFence         m_copyFenceRing[kCopyRingSize];

		VkSemaphore           m_videoSemaphoreRing[kCopyRingSize];
		bx::RingBufferControl m_copyControl;

		uint32_t        m_lastCopyRingIdx;
		bool            m_haveCopyInFlight;

		VkDescriptorPool  m_yuvDescriptorPool;
		::VkDescriptorSet m_yuvDescriptorSet[kYuvDescriptorRingSize];
		uint32_t          m_yuvDescriptorIndex;

		VkExtent2D            m_codedExtent;
		VkExtent2D            m_minCodedExtent;
		VkExtent2D            m_maxCodedExtent;
		VkExtent2D            m_slotExtent[kNumDpbSlots];
		VkExtensionProperties m_stdHeaderVersion;
		bool                  m_firstDecode;
	};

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
			_decoder->destroy();
			bx::deletePtr(_decoder);
		}
	}

	bool videoDecoderDecode(VideoDecoderVK* _decoder, const VideoDecoderFrame& _frame, TextureVK& _dst)
	{
		return _decoder->decode(_frame, _dst);
	}

	struct ProfileEntry
	{
		VideoCodec::Enum                    codec;
		const char*                         extensionName;
		int32_t                             profile;
		VkVideoChromaSubsamplingFlagBitsKHR chroma;
		VkVideoComponentBitDepthFlagBitsKHR depth;
		uint32_t                            caps;
	};

	static const ProfileEntry s_probes[] =
	{
		{
			  VideoCodec::H264
			, "VK_KHR_video_decode_h264"
			, STD_VIDEO_H264_PROFILE_IDC_HIGH
			, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR
			, VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR
			, BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420
		},
		{
			  VideoCodec::H265
			, "VK_KHR_video_decode_h265"
			, STD_VIDEO_H265_PROFILE_IDC_MAIN
			, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR
			, VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR
			, BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420
		},
		{
			  VideoCodec::H265
			, "VK_KHR_video_decode_h265"
			, STD_VIDEO_H265_PROFILE_IDC_MAIN_10
			, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR
			, VK_VIDEO_COMPONENT_BIT_DEPTH_10_BIT_KHR
			, BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420
		},
		{
			  VideoCodec::AV1
			, "VK_KHR_video_decode_av1"
			, STD_VIDEO_AV1_PROFILE_MAIN
			, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR
			, VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR
			, BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420
		},
		{
			  VideoCodec::AV1
			, "VK_KHR_video_decode_av1"
			, STD_VIDEO_AV1_PROFILE_MAIN
			, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR
			, VK_VIDEO_COMPONENT_BIT_DEPTH_10_BIT_KHR
			, BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420
		},
		{
			  VideoCodec::VP9
			, "VK_KHR_video_decode_vp9"
			, STD_VIDEO_VP9_PROFILE_0
			, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR
			, VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR
			, BGFX_CAPS_VIDEO_CODEC_BIT_8 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420
		},
		{
			  VideoCodec::VP9
			, "VK_KHR_video_decode_vp9"
			, STD_VIDEO_VP9_PROFILE_2
			, VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR
			, VK_VIDEO_COMPONENT_BIT_DEPTH_10_BIT_KHR
			, BGFX_CAPS_VIDEO_CODEC_BIT_10 | BGFX_CAPS_VIDEO_CODEC_CHROMA_420
		},
	};

	void initVideoDecoder(RendererContextVK* _renderer, const VideoBindingVK& _binding)
	{
		s_videoVK = _binding;

		if (!videoIsExtensionSupported(_renderer, "VK_KHR_video_queue")
		||  NULL == vkGetPhysicalDeviceVideoCapabilitiesKHR)
		{
			return;
		}

		bool anySupported = false;
		for (uint32_t ii = 0; ii < BX_COUNTOF(s_probes); ++ii)
		{
			const ProfileEntry& probe = s_probes[ii];
			if (!videoIsExtensionSupported(_renderer, probe.extensionName))
			{
				continue;
			}

			VideoCodecProfileInfo codecProfile;
			VkVideoProfileInfoKHR profileInfo;
			initVideoProfile(profileInfo, codecProfile, probe.codec, probe.profile, VkVideoChromaSubsamplingFlagsKHR(probe.chroma), VkVideoComponentBitDepthFlagsKHR(probe.depth), false, false);

			VkVideoDecodeH264CapabilitiesKHR h264Caps
			{
				.sType                  = VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_CAPABILITIES_KHR,
				.pNext                  = NULL,
				.maxLevelIdc            = STD_VIDEO_H264_LEVEL_IDC_INVALID,
				.fieldOffsetGranularity = {},
			};

			VkVideoDecodeH265CapabilitiesKHR h265Caps
			{
				.sType       = VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_CAPABILITIES_KHR,
				.pNext       = NULL,
				.maxLevelIdc = STD_VIDEO_H265_LEVEL_IDC_INVALID,
			};

			VkVideoDecodeAV1CapabilitiesKHR av1Caps
			{
				.sType    = VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_CAPABILITIES_KHR,
				.pNext    = NULL,
				.maxLevel = STD_VIDEO_AV1_LEVEL_INVALID,
			};

			VkVideoDecodeVP9CapabilitiesKHR vp9Caps
			{
				.sType    = VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_CAPABILITIES_KHR,
				.pNext    = NULL,
				.maxLevel = STD_VIDEO_VP9_LEVEL_INVALID,
			};

			VkVideoDecodeCapabilitiesKHR decodeCaps
			{
				.sType = VK_STRUCTURE_TYPE_VIDEO_DECODE_CAPABILITIES_KHR,
				.pNext = probe.codec == VideoCodec::H264 ? (void*)&h264Caps
				       : probe.codec == VideoCodec::H265 ? (void*)&h265Caps
				       : probe.codec == VideoCodec::AV1  ? (void*)&av1Caps
				       : probe.codec == VideoCodec::VP9  ? (void*)&vp9Caps
				       : NULL,
				.flags = 0,
			};

			VkVideoCapabilitiesKHR videoCaps
			{
				.sType                             = VK_STRUCTURE_TYPE_VIDEO_CAPABILITIES_KHR,
				.pNext                             = &decodeCaps,
				.flags                             = 0,
				.minBitstreamBufferOffsetAlignment = 0,
				.minBitstreamBufferSizeAlignment   = 0,
				.pictureAccessGranularity          = {},
				.minCodedExtent                    = {},
				.maxCodedExtent                    = {},
				.maxDpbSlots                       = 0,
				.maxActiveReferencePictures        = 0,
				.stdHeaderVersion                  = {},
			};

			VkResult result = vkGetPhysicalDeviceVideoCapabilitiesKHR(
				  _binding.physicalDevice
				, &profileInfo
				, &videoCaps
				);

			const uint32_t codecCaps = probe.caps & getDecodableCodecCaps(probe.codec);

			if (VK_SUCCESS == result
			&&  0 != codecCaps)
			{
				g_caps.codecs[probe.codec] |= codecCaps;
				anySupported = true;

				BX_TRACE("[VK] Video decode supported: codec=%d caps=0x%08x"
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

} } // namespace bgfx::vk

#	elif !BGFX_CONFIG_VIDEO_MEDIACODEC

namespace bgfx { namespace vk
{
	void initVideoDecoder(RendererContextVK* _renderer, const VideoBindingVK& _binding)
	{
		BX_UNUSED(_renderer, _binding);
	}

	VideoDecoderVK* videoDecoderCreate(const VideoDecoderInit& _init, RendererContextVK* _renderer, uint16_t _width, uint16_t _height)
	{
		BX_UNUSED(_init, _renderer, _width, _height);
		return NULL;
	}

	void videoDecoderDestroy(VideoDecoderVK* _decoder)
	{
		BX_UNUSED(_decoder);
	}

	bool videoDecoderDecode(VideoDecoderVK* _decoder, const VideoDecoderFrame& _frame, TextureVK& _dst)
	{
		BX_UNUSED(_decoder, _frame, _dst);
		return false;
	}

} } // namespace bgfx::vk

#endif // BGFX_CONFIG_VIDEO_VULKAN

#endif // BGFX_CONFIG_RENDERER_VULKAN
