// Minimal cross-platform H265 video parser utility created by Branimir Karadzic for bgfx: https://github.com/bkaradzic/bgfx
//	This is not using any includes or memory allocations
//	Based on the H265 specification: Rec. ITU-T H.265 (09/2023)
//
// What this library does:
//	- extract descriptor structures from a H265 bitstream
//		- NAL headers
//		- Video Parameter Set (VPS)
//		- Sequence Parameter Set (SPS)
//		- Picture Parameter Set (PPS)
//		- Slice segments (SliceHeader)
//
// What this library doesn't do:
//	- read from MP4 file
//	- remove emulation prevention bytes (the data must be RBSP)
//	- compute picture order count, or manage the decoded picture buffer
//	- multi-layer (nuh_layer_id > 0) parameter sets and slice headers
//	- decode video
//	- encode video
//	- display video
//
// How to use:
// 1) Create a bitstream to consume binary data, the data pointer must point to one NAL unit with emulation prevention bytes removed:
//	Bitstream bs;
//	bs.init(data, size);
//
// 2) Read the NAL header from the bitstream:
//	NALHeader nal;
//	read_nal_header(&nal, &bs);
//
// 3) Depending on nal.type, you can extract the important structures from the bitstream:
//	if (nal.type == NAL_UNIT_TYPE_VPS)
//	{
//		VPS vps = {};
//		read_vps(&vps, &bs);
//	}
//	else if (nal.type == NAL_UNIT_TYPE_SPS)
//	{
//		SPS sps = {};
//		read_sps(&sps, &bs);
//	}
//	else if (nal.type == NAL_UNIT_TYPE_PPS)
//	{
//		PPS pps = {};
//		read_pps(&pps, &bs);
//	}
//	else if (is_vcl(nal.type))
//	{
//		read_slice_header(&slice_header, &nal, pps_array, sps_array, &bs);
//	}
//
// 4) repeat until you have extracted all that you require or the data ends
//
//	MIT License (see the end of this file)

#ifndef H265_H
#define H265_H

namespace h265 {

	static constexpr unsigned char nal_start_code[] = { 0,0,1 };

	enum LIMIT
	{
		MAX_VPS_ID = 15,
		MAX_SPS_ID = 15,
		MAX_PPS_ID = 63,
		MAX_SUB_LAYERS = 7,
		MAX_DPB_SIZE = 16,
		MAX_SHORT_TERM_REF_PIC_SETS = 64,
		MAX_LONG_TERM_REF_PICS_SPS = 32,
		MAX_LONG_TERM_REF_PICS = 32,
		MAX_NUM_REF_IDX_ACTIVE = 15,
		MAX_TILE_COLUMNS = 20,
		MAX_TILE_ROWS = 22,
		MAX_CHROMA_QP_OFFSET_LIST_LEN = 6,
		MAX_CPB_CNT = 32,
		MAX_LAYER_SETS = 1024,
		MAX_HRD_PARAMETERS = 1024,
		MAX_PALETTE_PREDICTOR_SIZE = 128,
	};

	enum NAL_UNIT_TYPE
	{
		NAL_UNIT_TYPE_TRAIL_N = 0,
		NAL_UNIT_TYPE_TRAIL_R = 1,
		NAL_UNIT_TYPE_TSA_N = 2,
		NAL_UNIT_TYPE_TSA_R = 3,
		NAL_UNIT_TYPE_STSA_N = 4,
		NAL_UNIT_TYPE_STSA_R = 5,
		NAL_UNIT_TYPE_RADL_N = 6,
		NAL_UNIT_TYPE_RADL_R = 7,
		NAL_UNIT_TYPE_RASL_N = 8,
		NAL_UNIT_TYPE_RASL_R = 9,
		NAL_UNIT_TYPE_RSV_VCL_N14 = 14,
		NAL_UNIT_TYPE_BLA_W_LP = 16,
		NAL_UNIT_TYPE_BLA_W_RADL = 17,
		NAL_UNIT_TYPE_BLA_N_LP = 18,
		NAL_UNIT_TYPE_IDR_W_RADL = 19,
		NAL_UNIT_TYPE_IDR_N_LP = 20,
		NAL_UNIT_TYPE_CRA_NUT = 21,
		NAL_UNIT_TYPE_RSV_IRAP_VCL22 = 22,
		NAL_UNIT_TYPE_RSV_IRAP_VCL23 = 23,
		NAL_UNIT_TYPE_RSV_VCL31 = 31,
		NAL_UNIT_TYPE_VPS = 32,	// Video parameter set
		NAL_UNIT_TYPE_SPS = 33,	// Sequence parameter set
		NAL_UNIT_TYPE_PPS = 34,	// Picture parameter set
		NAL_UNIT_TYPE_AUD = 35,	// Access unit delimiter
		NAL_UNIT_TYPE_EOS = 36,	// End of sequence
		NAL_UNIT_TYPE_EOB = 37,	// End of bitstream
		NAL_UNIT_TYPE_FD = 38,	// Filler data
		NAL_UNIT_TYPE_PREFIX_SEI = 39,	// Supplemental enhancement information
		NAL_UNIT_TYPE_SUFFIX_SEI = 40,	// Supplemental enhancement information
	};

	enum PROFILE_IDC
	{
		PROFILE_IDC_MAIN = 1,
		PROFILE_IDC_MAIN_10 = 2,
		PROFILE_IDC_MAIN_STILL_PICTURE = 3,
		PROFILE_IDC_RANGE_EXTENSIONS = 4,
		PROFILE_IDC_HIGH_THROUGHPUT = 5,
		PROFILE_IDC_MULTIVIEW_MAIN = 6,
		PROFILE_IDC_SCALABLE_MAIN = 7,
		PROFILE_IDC_3D_MAIN = 8,
		PROFILE_IDC_SCREEN_CONTENT_CODING = 9,
		PROFILE_IDC_SCALABLE_RANGE_EXTENSIONS = 10,
		PROFILE_IDC_HIGH_THROUGHPUT_SCREEN_CONTENT_CODING = 11,
	};

	enum LEVEL_IDC
	{
		LEVEL_IDC_1_0 = 30,
		LEVEL_IDC_2_0 = 60,
		LEVEL_IDC_2_1 = 63,
		LEVEL_IDC_3_0 = 90,
		LEVEL_IDC_3_1 = 93,
		LEVEL_IDC_4_0 = 120,
		LEVEL_IDC_4_1 = 123,
		LEVEL_IDC_5_0 = 150,
		LEVEL_IDC_5_1 = 153,
		LEVEL_IDC_5_2 = 156,
		LEVEL_IDC_6_0 = 180,
		LEVEL_IDC_6_1 = 183,
		LEVEL_IDC_6_2 = 186,
	};

	enum CHROMA_FORMAT_IDC
	{
		CHROMA_FORMAT_IDC_MONOCHROME = 0,
		CHROMA_FORMAT_IDC_420 = 1,
		CHROMA_FORMAT_IDC_422 = 2,
		CHROMA_FORMAT_IDC_444 = 3,
	};

	enum SH_SLICE_TYPE
	{
		SH_SLICE_TYPE_B = 0,
		SH_SLICE_TYPE_P = 1,
		SH_SLICE_TYPE_I = 2,
	};

	struct NALHeader
	{
		NAL_UNIT_TYPE type;
		int nuh_layer_id;
		int nuh_temporal_id_plus1;
	};

	struct ProfileTierLevel
	{
		int general_profile_space;
		int general_tier_flag;
		int general_profile_idc;
		unsigned general_profile_compatibility_flags; // bit 31 is general_profile_compatibility_flag[0]
		int general_progressive_source_flag;
		int general_interlaced_source_flag;
		int general_non_packed_constraint_flag;
		int general_frame_only_constraint_flag;
		int general_level_idc;
		int sub_layer_profile_present_flag[MAX_SUB_LAYERS];
		int sub_layer_level_present_flag[MAX_SUB_LAYERS];
		int sub_layer_level_idc[MAX_SUB_LAYERS];
	};

	struct HRD
	{
		int nal_hrd_parameters_present_flag;
		int vcl_hrd_parameters_present_flag;
		int sub_pic_hrd_params_present_flag;
		int tick_divisor_minus2;
		int du_cpb_removal_delay_increment_length_minus1;
		int sub_pic_cpb_params_in_pic_timing_sei_flag;
		int dpb_output_delay_du_length_minus1;
		int bit_rate_scale;
		int cpb_size_scale;
		int cpb_size_du_scale;
		int initial_cpb_removal_delay_length_minus1;
		int au_cpb_removal_delay_length_minus1;
		int dpb_output_delay_length_minus1;
		int fixed_pic_rate_general_flag[MAX_SUB_LAYERS];
		int fixed_pic_rate_within_cvs_flag[MAX_SUB_LAYERS];
		int elemental_duration_in_tc_minus1[MAX_SUB_LAYERS];
		int low_delay_hrd_flag[MAX_SUB_LAYERS];
		int cpb_cnt_minus1[MAX_SUB_LAYERS];
	};

	struct ScalingList
	{
		unsigned char ScalingList[4][6][64];
		int scaling_list_dc_coef[2][6]; // scaling_list_dc_coef_minus8 + 8
	};

	struct ShortTermRefPicSet
	{
		int inter_ref_pic_set_prediction_flag;
		int delta_idx_minus1;
		int delta_rps_sign;
		int abs_delta_rps_minus1;
		int NumNegativePics;
		int NumPositivePics;
		int NumDeltaPocs;
		short DeltaPocS0[MAX_DPB_SIZE];
		short DeltaPocS1[MAX_DPB_SIZE];
		unsigned char UsedByCurrPicS0[MAX_DPB_SIZE];
		unsigned char UsedByCurrPicS1[MAX_DPB_SIZE];
	};

	struct VPS
	{
		int vps_video_parameter_set_id;
		int vps_base_layer_internal_flag;
		int vps_base_layer_available_flag;
		int vps_max_layers_minus1;
		int vps_max_sub_layers_minus1;
		int vps_temporal_id_nesting_flag;
		ProfileTierLevel ptl;
		int vps_sub_layer_ordering_info_present_flag;
		int vps_max_dec_pic_buffering_minus1[MAX_SUB_LAYERS];
		int vps_max_num_reorder_pics[MAX_SUB_LAYERS];
		int vps_max_latency_increase_plus1[MAX_SUB_LAYERS];
		int vps_max_layer_id;
		int vps_num_layer_sets_minus1;
		int vps_timing_info_present_flag;
		int vps_num_units_in_tick;
		int vps_time_scale;
		int vps_poc_proportional_to_timing_flag;
		int vps_num_ticks_poc_diff_one_minus1;
		int vps_num_hrd_parameters;
		int vps_extension_flag;
	};

	struct SPS
	{
		int sps_video_parameter_set_id;
		int sps_max_sub_layers_minus1;
		int sps_temporal_id_nesting_flag;
		ProfileTierLevel ptl;
		int sps_seq_parameter_set_id;
		int chroma_format_idc;
		int separate_colour_plane_flag;
		int pic_width_in_luma_samples;
		int pic_height_in_luma_samples;
		int conformance_window_flag;
		int conf_win_left_offset;
		int conf_win_right_offset;
		int conf_win_top_offset;
		int conf_win_bottom_offset;
		int bit_depth_luma_minus8;
		int bit_depth_chroma_minus8;
		int log2_max_pic_order_cnt_lsb_minus4;
		int sps_sub_layer_ordering_info_present_flag;
		int sps_max_dec_pic_buffering_minus1[MAX_SUB_LAYERS];
		int sps_max_num_reorder_pics[MAX_SUB_LAYERS];
		int sps_max_latency_increase_plus1[MAX_SUB_LAYERS];
		int log2_min_luma_coding_block_size_minus3;
		int log2_diff_max_min_luma_coding_block_size;
		int log2_min_luma_transform_block_size_minus2;
		int log2_diff_max_min_luma_transform_block_size;
		int max_transform_hierarchy_depth_inter;
		int max_transform_hierarchy_depth_intra;
		int scaling_list_enabled_flag;
		int sps_scaling_list_data_present_flag;
		ScalingList scaling_list;
		int amp_enabled_flag;
		int sample_adaptive_offset_enabled_flag;
		int pcm_enabled_flag;
		int pcm_sample_bit_depth_luma_minus1;
		int pcm_sample_bit_depth_chroma_minus1;
		int log2_min_pcm_luma_coding_block_size_minus3;
		int log2_diff_max_min_pcm_luma_coding_block_size;
		int pcm_loop_filter_disabled_flag;
		int num_short_term_ref_pic_sets;
		ShortTermRefPicSet st_rps[MAX_SHORT_TERM_REF_PIC_SETS];
		int long_term_ref_pics_present_flag;
		int num_long_term_ref_pics_sps;
		int lt_ref_pic_poc_lsb_sps[MAX_LONG_TERM_REF_PICS_SPS];
		int used_by_curr_pic_lt_sps_flag[MAX_LONG_TERM_REF_PICS_SPS];
		int sps_temporal_mvp_enabled_flag;
		int strong_intra_smoothing_enabled_flag;
		int vui_parameters_present_flag;

		struct
		{
			int aspect_ratio_info_present_flag;
			int aspect_ratio_idc;
			int sar_width;
			int sar_height;
			int overscan_info_present_flag;
			int overscan_appropriate_flag;
			int video_signal_type_present_flag;
			int video_format;
			int video_full_range_flag;
			int colour_description_present_flag;
			int colour_primaries;
			int transfer_characteristics;
			int matrix_coeffs;
			int chroma_loc_info_present_flag;
			int chroma_sample_loc_type_top_field;
			int chroma_sample_loc_type_bottom_field;
			int neutral_chroma_indication_flag;
			int field_seq_flag;
			int frame_field_info_present_flag;
			int default_display_window_flag;
			int def_disp_win_left_offset;
			int def_disp_win_right_offset;
			int def_disp_win_top_offset;
			int def_disp_win_bottom_offset;
			int vui_timing_info_present_flag;
			int vui_num_units_in_tick;
			int vui_time_scale;
			int vui_poc_proportional_to_timing_flag;
			int vui_num_ticks_poc_diff_one_minus1;
			int vui_hrd_parameters_present_flag;
			int bitstream_restriction_flag;
			int tiles_fixed_structure_flag;
			int motion_vectors_over_pic_boundaries_flag;
			int restricted_ref_pic_lists_flag;
			int min_spatial_segmentation_idc;
			int max_bytes_per_pic_denom;
			int max_bits_per_min_cu_denom;
			int log2_max_mv_length_horizontal;
			int log2_max_mv_length_vertical;
		} vui;

		HRD hrd;

		int sps_extension_present_flag;
		int sps_range_extension_flag;
		int sps_multilayer_extension_flag;
		int sps_3d_extension_flag;
		int sps_scc_extension_flag;
		int sps_extension_4bits;

		struct
		{
			int transform_skip_rotation_enabled_flag;
			int transform_skip_context_enabled_flag;
			int implicit_rdpcm_enabled_flag;
			int explicit_rdpcm_enabled_flag;
			int extended_precision_processing_flag;
			int intra_smoothing_disabled_flag;
			int high_precision_offsets_enabled_flag;
			int persistent_rice_adaptation_enabled_flag;
			int cabac_bypass_alignment_enabled_flag;
		} range;

		struct
		{
			int sps_curr_pic_ref_enabled_flag;
			int palette_mode_enabled_flag;
			int palette_max_size;
			int delta_palette_max_predictor_size;
			int sps_palette_predictor_initializers_present_flag;
			int sps_num_palette_predictor_initializers_minus1;
			int motion_vector_resolution_control_idc;
			int intra_boundary_filtering_disabled_flag;
		} scc;
	};

	struct PPS
	{
		int pps_pic_parameter_set_id;
		int pps_seq_parameter_set_id;
		int dependent_slice_segments_enabled_flag;
		int output_flag_present_flag;
		int num_extra_slice_header_bits;
		int sign_data_hiding_enabled_flag;
		int cabac_init_present_flag;
		int num_ref_idx_l0_default_active_minus1;
		int num_ref_idx_l1_default_active_minus1;
		int init_qp_minus26;
		int constrained_intra_pred_flag;
		int transform_skip_enabled_flag;
		int cu_qp_delta_enabled_flag;
		int diff_cu_qp_delta_depth;
		int pps_cb_qp_offset;
		int pps_cr_qp_offset;
		int pps_slice_chroma_qp_offsets_present_flag;
		int weighted_pred_flag;
		int weighted_bipred_flag;
		int transquant_bypass_enabled_flag;
		int tiles_enabled_flag;
		int entropy_coding_sync_enabled_flag;
		int num_tile_columns_minus1;
		int num_tile_rows_minus1;
		int uniform_spacing_flag;
		int column_width_minus1[MAX_TILE_COLUMNS];
		int row_height_minus1[MAX_TILE_ROWS];
		int loop_filter_across_tiles_enabled_flag;
		int pps_loop_filter_across_slices_enabled_flag;
		int deblocking_filter_control_present_flag;
		int deblocking_filter_override_enabled_flag;
		int pps_deblocking_filter_disabled_flag;
		int pps_beta_offset_div2;
		int pps_tc_offset_div2;
		int pps_scaling_list_data_present_flag;
		ScalingList scaling_list;
		int lists_modification_present_flag;
		int log2_parallel_merge_level_minus2;
		int slice_segment_header_extension_present_flag;
		int pps_extension_present_flag;
		int pps_range_extension_flag;
		int pps_multilayer_extension_flag;
		int pps_3d_extension_flag;
		int pps_scc_extension_flag;
		int pps_extension_4bits;

		struct
		{
			int log2_max_transform_skip_block_size_minus2;
			int cross_component_prediction_enabled_flag;
			int chroma_qp_offset_list_enabled_flag;
			int diff_cu_chroma_qp_offset_depth;
			int chroma_qp_offset_list_len_minus1;
			int cb_qp_offset_list[MAX_CHROMA_QP_OFFSET_LIST_LEN];
			int cr_qp_offset_list[MAX_CHROMA_QP_OFFSET_LIST_LEN];
			int log2_sao_offset_scale_luma;
			int log2_sao_offset_scale_chroma;
		} range;

		struct
		{
			int pps_curr_pic_ref_enabled_flag;
			int residual_adaptive_colour_transform_enabled_flag;
			int pps_slice_act_qp_offsets_present_flag;
			int pps_act_y_qp_offset_plus5;
			int pps_act_cb_qp_offset_plus5;
			int pps_act_cr_qp_offset_plus3;
			int pps_palette_predictor_initializers_present_flag;
			int pps_num_palette_predictor_initializers;
			int monochrome_palette_flag;
			int luma_bit_depth_entry_minus8;
			int chroma_bit_depth_entry_minus8;
		} scc;
	};

	struct SliceHeader
	{
		int first_slice_segment_in_pic_flag;
		int no_output_of_prior_pics_flag;
		int slice_pic_parameter_set_id;
		int dependent_slice_segment_flag;
		int slice_segment_address;
		int slice_type;
		int pic_output_flag;
		int colour_plane_id;
		int slice_pic_order_cnt_lsb;
		int short_term_ref_pic_set_sps_flag;
		ShortTermRefPicSet st_rps;
		int short_term_ref_pic_set_idx;
		int num_long_term_sps;
		int num_long_term_pics;
		int lt_idx_sps[MAX_LONG_TERM_REF_PICS];
		int poc_lsb_lt[MAX_LONG_TERM_REF_PICS];
		int used_by_curr_pic_lt_flag[MAX_LONG_TERM_REF_PICS];
		int delta_poc_msb_present_flag[MAX_LONG_TERM_REF_PICS];
		int delta_poc_msb_cycle_lt[MAX_LONG_TERM_REF_PICS];
		int slice_temporal_mvp_enabled_flag;
		int slice_sao_luma_flag;
		int slice_sao_chroma_flag;
		int num_ref_idx_active_override_flag;
		int num_ref_idx_l0_active_minus1;
		int num_ref_idx_l1_active_minus1;
		int ref_pic_list_modification_flag_l0;
		int list_entry_l0[MAX_NUM_REF_IDX_ACTIVE];
		int ref_pic_list_modification_flag_l1;
		int list_entry_l1[MAX_NUM_REF_IDX_ACTIVE];
		int mvd_l1_zero_flag;
		int cabac_init_flag;
		int collocated_from_l0_flag;
		int collocated_ref_idx;

		struct
		{
			int luma_log2_weight_denom;
			int delta_chroma_log2_weight_denom;
			int luma_weight_l0_flag[MAX_NUM_REF_IDX_ACTIVE];
			int chroma_weight_l0_flag[MAX_NUM_REF_IDX_ACTIVE];
			int delta_luma_weight_l0[MAX_NUM_REF_IDX_ACTIVE];
			int luma_offset_l0[MAX_NUM_REF_IDX_ACTIVE];
			int delta_chroma_weight_l0[MAX_NUM_REF_IDX_ACTIVE][2];
			int delta_chroma_offset_l0[MAX_NUM_REF_IDX_ACTIVE][2];
			int luma_weight_l1_flag[MAX_NUM_REF_IDX_ACTIVE];
			int chroma_weight_l1_flag[MAX_NUM_REF_IDX_ACTIVE];
			int delta_luma_weight_l1[MAX_NUM_REF_IDX_ACTIVE];
			int luma_offset_l1[MAX_NUM_REF_IDX_ACTIVE];
			int delta_chroma_weight_l1[MAX_NUM_REF_IDX_ACTIVE][2];
			int delta_chroma_offset_l1[MAX_NUM_REF_IDX_ACTIVE][2];
		} pwt; // predictive weight table

		int five_minus_max_num_merge_cand;
		int use_integer_mv_flag;
		int slice_qp_delta;
		int slice_cb_qp_offset;
		int slice_cr_qp_offset;
		int slice_act_y_qp_offset;
		int slice_act_cb_qp_offset;
		int slice_act_cr_qp_offset;
		int cu_chroma_qp_offset_enabled_flag;
		int deblocking_filter_override_flag;
		int slice_deblocking_filter_disabled_flag;
		int slice_beta_offset_div2;
		int slice_tc_offset_div2;
		int slice_loop_filter_across_slices_enabled_flag;
		int num_entry_point_offsets;
		int offset_len_minus1;
		int slice_segment_header_extension_length;

		int NumBitsForShortTermRefPicSetInSlice;
		int NumDeltaPocsOfRefRpsIdx;
		int NumPicTotalCurr;
		int slice_data_byte_offset;
	};

	struct Bitstream
	{
		const unsigned char* start;
		const unsigned char* p;
		const unsigned char* end;
		int bits_left;

		constexpr void init(const unsigned char* buf, unsigned long long size)
		{
			start = buf;
			p = buf;
			end = buf + size;
			bits_left = 8;
		}
		constexpr unsigned long long byte_offset() { return (unsigned long long)(p - start); }
		constexpr unsigned long long bit_offset() { return byte_offset() * 8 + (unsigned long long)(8 - bits_left); }
		constexpr bool byte_aligned() { return bits_left == 8; }
		constexpr bool eof() { if (p >= end) { return true; } else { return false; } }
		constexpr void back_1byte()
		{
			bits_left = 8;
			p--;
		}
		constexpr unsigned u1()
		{
			unsigned r = 0;
			bits_left--;
			if (!eof())
			{
				r = ((*(p)) >> bits_left) & 0x01;
			}
			if (bits_left == 0)
			{
				p++;
				bits_left = 8;
			}
			return r;
		}
		constexpr unsigned u(int n)
		{
			unsigned r = 0;
			for (int i = 0; i < n; i++)
			{
				r |= (u1() << (n - i - 1));
			}
			return r;
		}
		constexpr unsigned ue()
		{
			int i = 0;

			while ((u1() == 0) && (i < 32) && (!eof()))
			{
				i++;
			}
			return (unsigned)(u(i) + (1ull << i) - 1);
		}
		constexpr int se()
		{
			const unsigned r = ue();
			if (r & 0x01)
			{
				return (int)((r >> 1) + 1);
			}
			return -(int)(r >> 1);
		}
	};

	constexpr int ue_max(Bitstream* b, int max)
	{
		const unsigned r = b->ue();
		return r > (unsigned)max ? max : (int)r;
	}

	constexpr int se_clamp(Bitstream* b, int min, int max)
	{
		const int r = b->se();
		return r < min ? min : r > max ? max : r;
	}

	constexpr bool is_vcl(NAL_UNIT_TYPE type) { return type <= NAL_UNIT_TYPE_RSV_VCL31; }
	constexpr bool is_irap(NAL_UNIT_TYPE type) { return type >= NAL_UNIT_TYPE_BLA_W_LP && type <= NAL_UNIT_TYPE_RSV_IRAP_VCL23; }
	constexpr bool is_idr(NAL_UNIT_TYPE type) { return type == NAL_UNIT_TYPE_IDR_W_RADL || type == NAL_UNIT_TYPE_IDR_N_LP; }
	constexpr bool is_bla(NAL_UNIT_TYPE type) { return type >= NAL_UNIT_TYPE_BLA_W_LP && type <= NAL_UNIT_TYPE_BLA_N_LP; }
	constexpr bool is_rasl(NAL_UNIT_TYPE type) { return type == NAL_UNIT_TYPE_RASL_N || type == NAL_UNIT_TYPE_RASL_R; }
	constexpr bool is_radl(NAL_UNIT_TYPE type) { return type == NAL_UNIT_TYPE_RADL_N || type == NAL_UNIT_TYPE_RADL_R; }
	constexpr bool is_sub_layer_non_reference(NAL_UNIT_TYPE type) { return type <= NAL_UNIT_TYPE_RSV_VCL_N14 && (type & 1) == 0; }

	// returns true if a nal header is found, false otherwise
	constexpr bool find_next_nal(Bitstream* b)
	{
		while (!b->eof())
		{
			// Read in 3 byte increments because the nal header is 3 bytes normally:
			const unsigned int b0 = b->u(8);
			const unsigned int b1 = b->u(8);
			const unsigned int b2 = b->u(8);
			if (b0 == 0 && b1 == 0 && b2 == 1)
				return true;
			// step back 2 bytes, so the next iteration has a chance to succeed if extended NAL start code is being used which is 4 bytes:
			b->back_1byte();
			b->back_1byte();
		}
		return false;
	}

	// returns true if a valid nal header was read, false otherwise
	constexpr bool read_nal_header(NALHeader* nal, Bitstream* b)
	{
		unsigned forbidden_zero_bit = b->u(1);
		if (forbidden_zero_bit != 0)
			return false;
		nal->type = (h265::NAL_UNIT_TYPE)b->u(6);
		nal->nuh_layer_id = b->u(6);
		nal->nuh_temporal_id_plus1 = b->u(3);
		return nal->nuh_temporal_id_plus1 != 0;
	}

	constexpr int intlog2(int x)
	{
		int log = 0;
		if (x < 0) { x = 0; }
		while ((x >> log) > 0)
		{
			log++;
		}
		if (log > 0 && x == 1 << (log - 1)) { log--; }
		return log;
	}

	constexpr void read_profile_tier_level(ProfileTierLevel* ptl, int profilePresentFlag, int maxNumSubLayersMinus1, Bitstream* b)
	{
		if (profilePresentFlag)
		{
			ptl->general_profile_space = b->u(2);
			ptl->general_tier_flag = b->u1();
			ptl->general_profile_idc = b->u(5);
			ptl->general_profile_compatibility_flags = b->u(32);
			ptl->general_progressive_source_flag = b->u1();
			ptl->general_interlaced_source_flag = b->u1();
			ptl->general_non_packed_constraint_flag = b->u1();
			ptl->general_frame_only_constraint_flag = b->u1();
			/* general_max_12bit_constraint_flag ... general_reserved_zero_43bits */ b->u(32); b->u(11);
			/* general_inbld_flag or general_reserved_zero_bit */ b->u1();
		}
		ptl->general_level_idc = b->u(8);
		for (int i = 0; i < maxNumSubLayersMinus1 && i < MAX_SUB_LAYERS; i++)
		{
			ptl->sub_layer_profile_present_flag[i] = b->u1();
			ptl->sub_layer_level_present_flag[i] = b->u1();
		}
		if (maxNumSubLayersMinus1 > 0)
		{
			for (int i = maxNumSubLayersMinus1; i < 8; i++)
			{
				/* reserved_zero_2bits */ b->u(2);
			}
		}
		for (int i = 0; i < maxNumSubLayersMinus1 && i < MAX_SUB_LAYERS; i++)
		{
			if (ptl->sub_layer_profile_present_flag[i])
			{
				/* sub_layer_profile_space ... sub_layer_inbld_flag */ b->u(32); b->u(32); b->u(24);
			}
			if (ptl->sub_layer_level_present_flag[i])
			{
				ptl->sub_layer_level_idc[i] = b->u(8);
			}
		}
	}

	constexpr void read_sub_layer_hrd_parameters(int CpbCnt, int sub_pic_hrd_params_present_flag, Bitstream* b)
	{
		for (int i = 0; i < CpbCnt && i < MAX_CPB_CNT && !b->eof(); i++)
		{
			/* bit_rate_value_minus1 */ b->ue();
			/* cpb_size_value_minus1 */ b->ue();
			if (sub_pic_hrd_params_present_flag)
			{
				/* cpb_size_du_value_minus1 */ b->ue();
				/* bit_rate_du_value_minus1 */ b->ue();
			}
			/* cbr_flag */ b->u1();
		}
	}

	constexpr void read_hrd_parameters(HRD* hrd, int commonInfPresentFlag, int maxNumSubLayersMinus1, Bitstream* b)
	{
		if (commonInfPresentFlag)
		{
			hrd->nal_hrd_parameters_present_flag = b->u1();
			hrd->vcl_hrd_parameters_present_flag = b->u1();
			if (hrd->nal_hrd_parameters_present_flag || hrd->vcl_hrd_parameters_present_flag)
			{
				hrd->sub_pic_hrd_params_present_flag = b->u1();
				if (hrd->sub_pic_hrd_params_present_flag)
				{
					hrd->tick_divisor_minus2 = b->u(8);
					hrd->du_cpb_removal_delay_increment_length_minus1 = b->u(5);
					hrd->sub_pic_cpb_params_in_pic_timing_sei_flag = b->u1();
					hrd->dpb_output_delay_du_length_minus1 = b->u(5);
				}
				hrd->bit_rate_scale = b->u(4);
				hrd->cpb_size_scale = b->u(4);
				if (hrd->sub_pic_hrd_params_present_flag)
				{
					hrd->cpb_size_du_scale = b->u(4);
				}
				hrd->initial_cpb_removal_delay_length_minus1 = b->u(5);
				hrd->au_cpb_removal_delay_length_minus1 = b->u(5);
				hrd->dpb_output_delay_length_minus1 = b->u(5);
			}
		}
		for (int i = 0; i <= maxNumSubLayersMinus1 && i < MAX_SUB_LAYERS; i++)
		{
			hrd->fixed_pic_rate_general_flag[i] = b->u1();
			hrd->fixed_pic_rate_within_cvs_flag[i] = 1;
			if (!hrd->fixed_pic_rate_general_flag[i])
			{
				hrd->fixed_pic_rate_within_cvs_flag[i] = b->u1();
			}
			hrd->low_delay_hrd_flag[i] = 0;
			if (hrd->fixed_pic_rate_within_cvs_flag[i])
			{
				hrd->elemental_duration_in_tc_minus1[i] = b->ue();
			}
			else
			{
				hrd->low_delay_hrd_flag[i] = b->u1();
			}
			hrd->cpb_cnt_minus1[i] = 0;
			if (!hrd->low_delay_hrd_flag[i])
			{
				hrd->cpb_cnt_minus1[i] = ue_max(b, MAX_CPB_CNT - 1);
			}
			if (hrd->nal_hrd_parameters_present_flag)
			{
				read_sub_layer_hrd_parameters(hrd->cpb_cnt_minus1[i] + 1, hrd->sub_pic_hrd_params_present_flag, b);
			}
			if (hrd->vcl_hrd_parameters_present_flag)
			{
				read_sub_layer_hrd_parameters(hrd->cpb_cnt_minus1[i] + 1, hrd->sub_pic_hrd_params_present_flag, b);
			}
		}
	}

	constexpr unsigned char default_scaling_list_intra[64] =
	{
		16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 17, 16, 17, 16, 17, 18,
		17, 18, 18, 17, 18, 21, 19, 20, 21, 20, 19, 21, 24, 22, 22, 24,
		24, 22, 22, 24, 25, 25, 27, 30, 27, 25, 25, 29, 31, 35, 35, 31,
		29, 36, 41, 44, 41, 36, 47, 54, 54, 47, 65, 70, 65, 88, 88, 115,
	};

	constexpr unsigned char default_scaling_list_inter[64] =
	{
		16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 17, 17, 17, 17, 17, 18,
		18, 18, 18, 18, 18, 20, 20, 20, 20, 20, 20, 20, 24, 24, 24, 24,
		24, 24, 24, 24, 25, 25, 25, 25, 25, 25, 25, 28, 28, 28, 28, 28,
		28, 33, 33, 33, 33, 33, 41, 41, 41, 41, 54, 54, 54, 71, 71, 91,
	};

	constexpr void set_default_scaling_list(ScalingList* sl, int sizeId, int matrixId)
	{
		for (int i = 0; i < 64; i++)
		{
			sl->ScalingList[sizeId][matrixId][i] = sizeId == 0
				? 16
				: matrixId < 3 ? default_scaling_list_intra[i] : default_scaling_list_inter[i];
		}
		if (sizeId > 1)
		{
			sl->scaling_list_dc_coef[sizeId - 2][matrixId] = 16;
		}
	}

	constexpr void set_default_scaling_lists(ScalingList* sl)
	{
		for (int sizeId = 0; sizeId < 4; sizeId++)
		{
			for (int matrixId = 0; matrixId < 6; matrixId++)
			{
				set_default_scaling_list(sl, sizeId, matrixId);
			}
		}
	}

	constexpr void read_scaling_list_data(ScalingList* sl, int chroma_format_idc, Bitstream* b)
	{
		for (int sizeId = 0; sizeId < 4; sizeId++)
		{
			for (int matrixId = 0; matrixId < 6; matrixId += (sizeId == 3) ? 3 : 1)
			{
				const int scaling_list_pred_mode_flag = b->u1();
				if (!scaling_list_pred_mode_flag)
				{
					const int scaling_list_pred_matrix_id_delta = ue_max(b, 5);
					const int refMatrixId = matrixId - scaling_list_pred_matrix_id_delta * (sizeId == 3 ? 3 : 1);
					if (scaling_list_pred_matrix_id_delta == 0 || refMatrixId < 0)
					{
						set_default_scaling_list(sl, sizeId, matrixId);
					}
					else
					{
						for (int i = 0; i < 64; i++)
						{
							sl->ScalingList[sizeId][matrixId][i] = sl->ScalingList[sizeId][refMatrixId][i];
						}
						if (sizeId > 1)
						{
							sl->scaling_list_dc_coef[sizeId - 2][matrixId] = sl->scaling_list_dc_coef[sizeId - 2][refMatrixId];
						}
					}
				}
				else
				{
					int nextCoef = 8;
					const int coefNum = sizeId == 0 ? 16 : 64;
					if (sizeId > 1)
					{
						const int scaling_list_dc_coef_minus8 = se_clamp(b, -7, 247);
						nextCoef = scaling_list_dc_coef_minus8 + 8;
						sl->scaling_list_dc_coef[sizeId - 2][matrixId] = nextCoef;
					}
					for (int i = 0; i < coefNum; i++)
					{
						const int scaling_list_delta_coef = se_clamp(b, -128, 127);
						nextCoef = (nextCoef + scaling_list_delta_coef + 256) % 256;
						sl->ScalingList[sizeId][matrixId][i] = (unsigned char)nextCoef;
					}
				}
			}
		}
		if (chroma_format_idc == 3)
		{
			for (int matrixId = 1; matrixId < 6; matrixId++)
			{
				if (matrixId == 3)
				{
					continue;
				}
				for (int i = 0; i < 64; i++)
				{
					sl->ScalingList[3][matrixId][i] = sl->ScalingList[2][matrixId][i];
				}
				sl->scaling_list_dc_coef[1][matrixId] = sl->scaling_list_dc_coef[0][matrixId];
			}
		}
	}

	constexpr void read_st_ref_pic_set(ShortTermRefPicSet* rps, int stRpsIdx, int num_short_term_ref_pic_sets, const ShortTermRefPicSet* sets, Bitstream* b)
	{
		rps->inter_ref_pic_set_prediction_flag = 0;
		rps->delta_idx_minus1 = 0;
		rps->delta_rps_sign = 0;
		rps->abs_delta_rps_minus1 = 0;
		if (stRpsIdx != 0)
		{
			rps->inter_ref_pic_set_prediction_flag = b->u1();
		}
		if (rps->inter_ref_pic_set_prediction_flag)
		{
			if (stRpsIdx == num_short_term_ref_pic_sets)
			{
				rps->delta_idx_minus1 = ue_max(b, stRpsIdx - 1);
			}
			rps->delta_rps_sign = b->u1();
			rps->abs_delta_rps_minus1 = ue_max(b, 32767);

			const int RefRpsIdx = stRpsIdx - (rps->delta_idx_minus1 + 1);
			const ShortTermRefPicSet* ref = sets + RefRpsIdx;
			const int deltaRps = (1 - 2 * rps->delta_rps_sign) * (rps->abs_delta_rps_minus1 + 1);

			int used_by_curr_pic_flag[MAX_DPB_SIZE * 2 + 1] = {};
			int use_delta_flag[MAX_DPB_SIZE * 2 + 1] = {};
			for (int j = 0; j <= ref->NumDeltaPocs && j <= MAX_DPB_SIZE * 2; j++)
			{
				used_by_curr_pic_flag[j] = b->u1();
				use_delta_flag[j] = 1;
				if (!used_by_curr_pic_flag[j])
				{
					use_delta_flag[j] = b->u1();
				}
			}

			// (7-61)
			int i = 0;
			for (int j = ref->NumPositivePics - 1; j >= 0; j--)
			{
				const int dPoc = ref->DeltaPocS1[j] + deltaRps;
				if (dPoc < 0 && use_delta_flag[ref->NumNegativePics + j] && i < MAX_DPB_SIZE)
				{
					rps->DeltaPocS0[i] = (short)dPoc;
					rps->UsedByCurrPicS0[i++] = (unsigned char)used_by_curr_pic_flag[ref->NumNegativePics + j];
				}
			}
			if (deltaRps < 0 && use_delta_flag[ref->NumDeltaPocs] && i < MAX_DPB_SIZE)
			{
				rps->DeltaPocS0[i] = (short)deltaRps;
				rps->UsedByCurrPicS0[i++] = (unsigned char)used_by_curr_pic_flag[ref->NumDeltaPocs];
			}
			for (int j = 0; j < ref->NumNegativePics; j++)
			{
				const int dPoc = ref->DeltaPocS0[j] + deltaRps;
				if (dPoc < 0 && use_delta_flag[j] && i < MAX_DPB_SIZE)
				{
					rps->DeltaPocS0[i] = (short)dPoc;
					rps->UsedByCurrPicS0[i++] = (unsigned char)used_by_curr_pic_flag[j];
				}
			}
			rps->NumNegativePics = i;

			// (7-62)
			i = 0;
			for (int j = ref->NumNegativePics - 1; j >= 0; j--)
			{
				const int dPoc = ref->DeltaPocS0[j] + deltaRps;
				if (dPoc > 0 && use_delta_flag[j] && i < MAX_DPB_SIZE)
				{
					rps->DeltaPocS1[i] = (short)dPoc;
					rps->UsedByCurrPicS1[i++] = (unsigned char)used_by_curr_pic_flag[j];
				}
			}
			if (deltaRps > 0 && use_delta_flag[ref->NumDeltaPocs] && i < MAX_DPB_SIZE)
			{
				rps->DeltaPocS1[i] = (short)deltaRps;
				rps->UsedByCurrPicS1[i++] = (unsigned char)used_by_curr_pic_flag[ref->NumDeltaPocs];
			}
			for (int j = 0; j < ref->NumPositivePics; j++)
			{
				const int dPoc = ref->DeltaPocS1[j] + deltaRps;
				if (dPoc > 0 && use_delta_flag[ref->NumNegativePics + j] && i < MAX_DPB_SIZE)
				{
					rps->DeltaPocS1[i] = (short)dPoc;
					rps->UsedByCurrPicS1[i++] = (unsigned char)used_by_curr_pic_flag[ref->NumNegativePics + j];
				}
			}
			rps->NumPositivePics = i;
		}
		else
		{
			rps->NumNegativePics = ue_max(b, MAX_DPB_SIZE);
			rps->NumPositivePics = ue_max(b, MAX_DPB_SIZE);

			// (7-67) to (7-70)
			int poc = 0;
			for (int i = 0; i < rps->NumNegativePics; i++)
			{
				const int delta_poc_s0_minus1 = ue_max(b, 32767);
				poc -= delta_poc_s0_minus1 + 1;
				rps->DeltaPocS0[i] = (short)poc;
				rps->UsedByCurrPicS0[i] = (unsigned char)b->u1();
			}
			poc = 0;
			for (int i = 0; i < rps->NumPositivePics; i++)
			{
				const int delta_poc_s1_minus1 = ue_max(b, 32767);
				poc += delta_poc_s1_minus1 + 1;
				rps->DeltaPocS1[i] = (short)poc;
				rps->UsedByCurrPicS1[i] = (unsigned char)b->u1();
			}
		}
		rps->NumDeltaPocs = rps->NumNegativePics + rps->NumPositivePics;
	}

	constexpr void read_vui_parameters(SPS* sps, Bitstream* b)
	{
		sps->vui.aspect_ratio_info_present_flag = b->u1();
		if (sps->vui.aspect_ratio_info_present_flag)
		{
			sps->vui.aspect_ratio_idc = b->u(8);
			if (sps->vui.aspect_ratio_idc == 255) // EXTENDED_SAR
			{
				sps->vui.sar_width = b->u(16);
				sps->vui.sar_height = b->u(16);
			}
		}
		sps->vui.overscan_info_present_flag = b->u1();
		if (sps->vui.overscan_info_present_flag)
		{
			sps->vui.overscan_appropriate_flag = b->u1();
		}
		sps->vui.video_format = 5;
		sps->vui.colour_primaries = 2;
		sps->vui.transfer_characteristics = 2;
		sps->vui.matrix_coeffs = 2;
		sps->vui.video_signal_type_present_flag = b->u1();
		if (sps->vui.video_signal_type_present_flag)
		{
			sps->vui.video_format = b->u(3);
			sps->vui.video_full_range_flag = b->u1();
			sps->vui.colour_description_present_flag = b->u1();
			if (sps->vui.colour_description_present_flag)
			{
				sps->vui.colour_primaries = b->u(8);
				sps->vui.transfer_characteristics = b->u(8);
				sps->vui.matrix_coeffs = b->u(8);
			}
		}
		sps->vui.chroma_loc_info_present_flag = b->u1();
		if (sps->vui.chroma_loc_info_present_flag)
		{
			sps->vui.chroma_sample_loc_type_top_field = b->ue();
			sps->vui.chroma_sample_loc_type_bottom_field = b->ue();
		}
		sps->vui.neutral_chroma_indication_flag = b->u1();
		sps->vui.field_seq_flag = b->u1();
		sps->vui.frame_field_info_present_flag = b->u1();
		sps->vui.default_display_window_flag = b->u1();
		if (sps->vui.default_display_window_flag)
		{
			sps->vui.def_disp_win_left_offset = b->ue();
			sps->vui.def_disp_win_right_offset = b->ue();
			sps->vui.def_disp_win_top_offset = b->ue();
			sps->vui.def_disp_win_bottom_offset = b->ue();
		}
		sps->vui.vui_timing_info_present_flag = b->u1();
		if (sps->vui.vui_timing_info_present_flag)
		{
			sps->vui.vui_num_units_in_tick = b->u(32);
			sps->vui.vui_time_scale = b->u(32);
			sps->vui.vui_poc_proportional_to_timing_flag = b->u1();
			if (sps->vui.vui_poc_proportional_to_timing_flag)
			{
				sps->vui.vui_num_ticks_poc_diff_one_minus1 = b->ue();
			}
			sps->vui.vui_hrd_parameters_present_flag = b->u1();
			if (sps->vui.vui_hrd_parameters_present_flag)
			{
				read_hrd_parameters(&sps->hrd, 1, sps->sps_max_sub_layers_minus1, b);
			}
		}
		sps->vui.bitstream_restriction_flag = b->u1();
		if (sps->vui.bitstream_restriction_flag)
		{
			sps->vui.tiles_fixed_structure_flag = b->u1();
			sps->vui.motion_vectors_over_pic_boundaries_flag = b->u1();
			sps->vui.restricted_ref_pic_lists_flag = b->u1();
			sps->vui.min_spatial_segmentation_idc = b->ue();
			sps->vui.max_bytes_per_pic_denom = b->ue();
			sps->vui.max_bits_per_min_cu_denom = b->ue();
			sps->vui.log2_max_mv_length_horizontal = b->ue();
			sps->vui.log2_max_mv_length_vertical = b->ue();
		}
	}

	constexpr void read_vps(VPS* vps, Bitstream* b)
	{
		vps->vps_video_parameter_set_id = b->u(4);
		vps->vps_base_layer_internal_flag = b->u1();
		vps->vps_base_layer_available_flag = b->u1();
		vps->vps_max_layers_minus1 = b->u(6);
		vps->vps_max_sub_layers_minus1 = b->u(3);
		vps->vps_temporal_id_nesting_flag = b->u1();
		/* vps_reserved_0xffff_16bits */ b->u(16);
		read_profile_tier_level(&vps->ptl, 1, vps->vps_max_sub_layers_minus1, b);
		vps->vps_sub_layer_ordering_info_present_flag = b->u1();
		for (int i = vps->vps_sub_layer_ordering_info_present_flag ? 0 : vps->vps_max_sub_layers_minus1; i <= vps->vps_max_sub_layers_minus1 && i < MAX_SUB_LAYERS; i++)
		{
			vps->vps_max_dec_pic_buffering_minus1[i] = b->ue();
			vps->vps_max_num_reorder_pics[i] = b->ue();
			vps->vps_max_latency_increase_plus1[i] = b->ue();
		}
		if (!vps->vps_sub_layer_ordering_info_present_flag && vps->vps_max_sub_layers_minus1 < MAX_SUB_LAYERS)
		{
			for (int i = 0; i < vps->vps_max_sub_layers_minus1; i++)
			{
				vps->vps_max_dec_pic_buffering_minus1[i] = vps->vps_max_dec_pic_buffering_minus1[vps->vps_max_sub_layers_minus1];
				vps->vps_max_num_reorder_pics[i] = vps->vps_max_num_reorder_pics[vps->vps_max_sub_layers_minus1];
				vps->vps_max_latency_increase_plus1[i] = vps->vps_max_latency_increase_plus1[vps->vps_max_sub_layers_minus1];
			}
		}
		vps->vps_max_layer_id = b->u(6);
		vps->vps_num_layer_sets_minus1 = ue_max(b, MAX_LAYER_SETS - 1);
		for (int i = 1; i <= vps->vps_num_layer_sets_minus1 && !b->eof(); i++)
		{
			for (int j = 0; j <= vps->vps_max_layer_id; j++)
			{
				/* layer_id_included_flag */ b->u1();
			}
		}
		vps->vps_timing_info_present_flag = b->u1();
		if (vps->vps_timing_info_present_flag)
		{
			vps->vps_num_units_in_tick = b->u(32);
			vps->vps_time_scale = b->u(32);
			vps->vps_poc_proportional_to_timing_flag = b->u1();
			if (vps->vps_poc_proportional_to_timing_flag)
			{
				vps->vps_num_ticks_poc_diff_one_minus1 = b->ue();
			}
			vps->vps_num_hrd_parameters = ue_max(b, MAX_HRD_PARAMETERS);
			for (int i = 0; i < vps->vps_num_hrd_parameters && !b->eof(); i++)
			{
				/* hrd_layer_set_idx */ b->ue();
				int cprms_present_flag = 1;
				if (i > 0)
				{
					cprms_present_flag = b->u1();
				}
				HRD hrd = {};
				read_hrd_parameters(&hrd, cprms_present_flag, vps->vps_max_sub_layers_minus1, b);
			}
		}
		vps->vps_extension_flag = b->u1();
	}

	constexpr void read_sps(SPS* sps, Bitstream* b)
	{
		sps->sps_video_parameter_set_id = b->u(4);
		sps->sps_max_sub_layers_minus1 = b->u(3);
		sps->sps_temporal_id_nesting_flag = b->u1();
		read_profile_tier_level(&sps->ptl, 1, sps->sps_max_sub_layers_minus1, b);
		sps->sps_seq_parameter_set_id = b->ue();
		sps->chroma_format_idc = b->ue();
		if (sps->chroma_format_idc == 3)
		{
			sps->separate_colour_plane_flag = b->u1();
		}
		sps->pic_width_in_luma_samples = b->ue();
		sps->pic_height_in_luma_samples = b->ue();
		sps->conformance_window_flag = b->u1();
		if (sps->conformance_window_flag)
		{
			sps->conf_win_left_offset = b->ue();
			sps->conf_win_right_offset = b->ue();
			sps->conf_win_top_offset = b->ue();
			sps->conf_win_bottom_offset = b->ue();
		}
		sps->bit_depth_luma_minus8 = ue_max(b, 8);
		sps->bit_depth_chroma_minus8 = ue_max(b, 8);
		sps->log2_max_pic_order_cnt_lsb_minus4 = ue_max(b, 12);
		sps->sps_sub_layer_ordering_info_present_flag = b->u1();
		for (int i = sps->sps_sub_layer_ordering_info_present_flag ? 0 : sps->sps_max_sub_layers_minus1; i <= sps->sps_max_sub_layers_minus1 && i < MAX_SUB_LAYERS; i++)
		{
			sps->sps_max_dec_pic_buffering_minus1[i] = b->ue();
			sps->sps_max_num_reorder_pics[i] = b->ue();
			sps->sps_max_latency_increase_plus1[i] = b->ue();
		}
		if (!sps->sps_sub_layer_ordering_info_present_flag && sps->sps_max_sub_layers_minus1 < MAX_SUB_LAYERS)
		{
			for (int i = 0; i < sps->sps_max_sub_layers_minus1; i++)
			{
				sps->sps_max_dec_pic_buffering_minus1[i] = sps->sps_max_dec_pic_buffering_minus1[sps->sps_max_sub_layers_minus1];
				sps->sps_max_num_reorder_pics[i] = sps->sps_max_num_reorder_pics[sps->sps_max_sub_layers_minus1];
				sps->sps_max_latency_increase_plus1[i] = sps->sps_max_latency_increase_plus1[sps->sps_max_sub_layers_minus1];
			}
		}
		sps->log2_min_luma_coding_block_size_minus3 = b->ue();
		sps->log2_diff_max_min_luma_coding_block_size = b->ue();
		sps->log2_min_luma_transform_block_size_minus2 = b->ue();
		sps->log2_diff_max_min_luma_transform_block_size = b->ue();
		sps->max_transform_hierarchy_depth_inter = b->ue();
		sps->max_transform_hierarchy_depth_intra = b->ue();
		sps->scaling_list_enabled_flag = b->u1();
		if (sps->scaling_list_enabled_flag)
		{
			set_default_scaling_lists(&sps->scaling_list);
			sps->sps_scaling_list_data_present_flag = b->u1();
			if (sps->sps_scaling_list_data_present_flag)
			{
				read_scaling_list_data(&sps->scaling_list, sps->chroma_format_idc, b);
			}
		}
		sps->amp_enabled_flag = b->u1();
		sps->sample_adaptive_offset_enabled_flag = b->u1();
		sps->pcm_enabled_flag = b->u1();
		if (sps->pcm_enabled_flag)
		{
			sps->pcm_sample_bit_depth_luma_minus1 = b->u(4);
			sps->pcm_sample_bit_depth_chroma_minus1 = b->u(4);
			sps->log2_min_pcm_luma_coding_block_size_minus3 = b->ue();
			sps->log2_diff_max_min_pcm_luma_coding_block_size = b->ue();
			sps->pcm_loop_filter_disabled_flag = b->u1();
		}
		sps->num_short_term_ref_pic_sets = ue_max(b, MAX_SHORT_TERM_REF_PIC_SETS);
		for (int i = 0; i < sps->num_short_term_ref_pic_sets; i++)
		{
			read_st_ref_pic_set(&sps->st_rps[i], i, sps->num_short_term_ref_pic_sets, sps->st_rps, b);
		}
		sps->long_term_ref_pics_present_flag = b->u1();
		if (sps->long_term_ref_pics_present_flag)
		{
			sps->num_long_term_ref_pics_sps = ue_max(b, MAX_LONG_TERM_REF_PICS_SPS);
			for (int i = 0; i < sps->num_long_term_ref_pics_sps; i++)
			{
				sps->lt_ref_pic_poc_lsb_sps[i] = b->u(sps->log2_max_pic_order_cnt_lsb_minus4 + 4);
				sps->used_by_curr_pic_lt_sps_flag[i] = b->u1();
			}
		}
		sps->sps_temporal_mvp_enabled_flag = b->u1();
		sps->strong_intra_smoothing_enabled_flag = b->u1();
		sps->vui_parameters_present_flag = b->u1();
		if (sps->vui_parameters_present_flag)
		{
			read_vui_parameters(sps, b);
		}
		else
		{
			sps->vui.video_format = 5;
			sps->vui.colour_primaries = 2;
			sps->vui.transfer_characteristics = 2;
			sps->vui.matrix_coeffs = 2;
		}
		sps->sps_extension_present_flag = b->u1();
		if (sps->sps_extension_present_flag)
		{
			sps->sps_range_extension_flag = b->u1();
			sps->sps_multilayer_extension_flag = b->u1();
			sps->sps_3d_extension_flag = b->u1();
			sps->sps_scc_extension_flag = b->u1();
			sps->sps_extension_4bits = b->u(4);
		}
		if (sps->sps_range_extension_flag)
		{
			sps->range.transform_skip_rotation_enabled_flag = b->u1();
			sps->range.transform_skip_context_enabled_flag = b->u1();
			sps->range.implicit_rdpcm_enabled_flag = b->u1();
			sps->range.explicit_rdpcm_enabled_flag = b->u1();
			sps->range.extended_precision_processing_flag = b->u1();
			sps->range.intra_smoothing_disabled_flag = b->u1();
			sps->range.high_precision_offsets_enabled_flag = b->u1();
			sps->range.persistent_rice_adaptation_enabled_flag = b->u1();
			sps->range.cabac_bypass_alignment_enabled_flag = b->u1();
		}
		if (sps->sps_multilayer_extension_flag)
		{
			/* inter_view_mv_vert_constraint_flag */ b->u1();
		}
		if (sps->sps_3d_extension_flag)
		{
			return;
		}
		if (sps->sps_scc_extension_flag)
		{
			sps->scc.sps_curr_pic_ref_enabled_flag = b->u1();
			sps->scc.palette_mode_enabled_flag = b->u1();
			if (sps->scc.palette_mode_enabled_flag)
			{
				sps->scc.palette_max_size = b->ue();
				sps->scc.delta_palette_max_predictor_size = b->ue();
				sps->scc.sps_palette_predictor_initializers_present_flag = b->u1();
				if (sps->scc.sps_palette_predictor_initializers_present_flag)
				{
					sps->scc.sps_num_palette_predictor_initializers_minus1 = ue_max(b, MAX_PALETTE_PREDICTOR_SIZE - 1);
					const int numComps = sps->chroma_format_idc == 0 ? 1 : 3;
					for (int comp = 0; comp < numComps; comp++)
					{
						const int bits = comp == 0 ? sps->bit_depth_luma_minus8 + 8 : sps->bit_depth_chroma_minus8 + 8;
						for (int i = 0; i <= sps->scc.sps_num_palette_predictor_initializers_minus1; i++)
						{
							/* sps_palette_predictor_initializer */ b->u(bits);
						}
					}
				}
			}
			sps->scc.motion_vector_resolution_control_idc = b->u(2);
			sps->scc.intra_boundary_filtering_disabled_flag = b->u1();
		}
	}

	constexpr void read_pps(PPS* pps, Bitstream* b)
	{
		pps->pps_pic_parameter_set_id = b->ue();
		pps->pps_seq_parameter_set_id = b->ue();
		pps->dependent_slice_segments_enabled_flag = b->u1();
		pps->output_flag_present_flag = b->u1();
		pps->num_extra_slice_header_bits = b->u(3);
		pps->sign_data_hiding_enabled_flag = b->u1();
		pps->cabac_init_present_flag = b->u1();
		pps->num_ref_idx_l0_default_active_minus1 = b->ue();
		pps->num_ref_idx_l1_default_active_minus1 = b->ue();
		pps->init_qp_minus26 = b->se();
		pps->constrained_intra_pred_flag = b->u1();
		pps->transform_skip_enabled_flag = b->u1();
		pps->cu_qp_delta_enabled_flag = b->u1();
		if (pps->cu_qp_delta_enabled_flag)
		{
			pps->diff_cu_qp_delta_depth = b->ue();
		}
		pps->pps_cb_qp_offset = b->se();
		pps->pps_cr_qp_offset = b->se();
		pps->pps_slice_chroma_qp_offsets_present_flag = b->u1();
		pps->weighted_pred_flag = b->u1();
		pps->weighted_bipred_flag = b->u1();
		pps->transquant_bypass_enabled_flag = b->u1();
		pps->tiles_enabled_flag = b->u1();
		pps->entropy_coding_sync_enabled_flag = b->u1();
		if (pps->tiles_enabled_flag)
		{
			pps->num_tile_columns_minus1 = b->ue();
			pps->num_tile_rows_minus1 = b->ue();
			pps->uniform_spacing_flag = b->u1();
			if (!pps->uniform_spacing_flag)
			{
				for (int i = 0; i < pps->num_tile_columns_minus1 && i < MAX_TILE_COLUMNS; i++)
				{
					pps->column_width_minus1[i] = b->ue();
				}
				for (int i = 0; i < pps->num_tile_rows_minus1 && i < MAX_TILE_ROWS; i++)
				{
					pps->row_height_minus1[i] = b->ue();
				}
			}
			pps->loop_filter_across_tiles_enabled_flag = b->u1();
		}
		pps->pps_loop_filter_across_slices_enabled_flag = b->u1();
		pps->deblocking_filter_control_present_flag = b->u1();
		if (pps->deblocking_filter_control_present_flag)
		{
			pps->deblocking_filter_override_enabled_flag = b->u1();
			pps->pps_deblocking_filter_disabled_flag = b->u1();
			if (!pps->pps_deblocking_filter_disabled_flag)
			{
				pps->pps_beta_offset_div2 = b->se();
				pps->pps_tc_offset_div2 = b->se();
			}
		}
		pps->pps_scaling_list_data_present_flag = b->u1();
		if (pps->pps_scaling_list_data_present_flag)
		{
			set_default_scaling_lists(&pps->scaling_list);
			read_scaling_list_data(&pps->scaling_list, 0, b);
		}
		pps->lists_modification_present_flag = b->u1();
		pps->log2_parallel_merge_level_minus2 = b->ue();
		pps->slice_segment_header_extension_present_flag = b->u1();
		pps->pps_extension_present_flag = b->u1();
		if (pps->pps_extension_present_flag)
		{
			pps->pps_range_extension_flag = b->u1();
			pps->pps_multilayer_extension_flag = b->u1();
			pps->pps_3d_extension_flag = b->u1();
			pps->pps_scc_extension_flag = b->u1();
			pps->pps_extension_4bits = b->u(4);
		}
		if (pps->pps_range_extension_flag)
		{
			if (pps->transform_skip_enabled_flag)
			{
				pps->range.log2_max_transform_skip_block_size_minus2 = b->ue();
			}
			pps->range.cross_component_prediction_enabled_flag = b->u1();
			pps->range.chroma_qp_offset_list_enabled_flag = b->u1();
			if (pps->range.chroma_qp_offset_list_enabled_flag)
			{
				pps->range.diff_cu_chroma_qp_offset_depth = b->ue();
				pps->range.chroma_qp_offset_list_len_minus1 = ue_max(b, MAX_CHROMA_QP_OFFSET_LIST_LEN - 1);
				for (int i = 0; i <= pps->range.chroma_qp_offset_list_len_minus1; i++)
				{
					pps->range.cb_qp_offset_list[i] = b->se();
					pps->range.cr_qp_offset_list[i] = b->se();
				}
			}
			pps->range.log2_sao_offset_scale_luma = b->ue();
			pps->range.log2_sao_offset_scale_chroma = b->ue();
		}
		if (pps->pps_multilayer_extension_flag || pps->pps_3d_extension_flag)
		{
			return;
		}
		if (pps->pps_scc_extension_flag)
		{
			pps->scc.pps_curr_pic_ref_enabled_flag = b->u1();
			pps->scc.residual_adaptive_colour_transform_enabled_flag = b->u1();
			if (pps->scc.residual_adaptive_colour_transform_enabled_flag)
			{
				pps->scc.pps_slice_act_qp_offsets_present_flag = b->u1();
				pps->scc.pps_act_y_qp_offset_plus5 = b->se();
				pps->scc.pps_act_cb_qp_offset_plus5 = b->se();
				pps->scc.pps_act_cr_qp_offset_plus3 = b->se();
			}
			pps->scc.pps_palette_predictor_initializers_present_flag = b->u1();
			if (pps->scc.pps_palette_predictor_initializers_present_flag)
			{
				pps->scc.pps_num_palette_predictor_initializers = ue_max(b, MAX_PALETTE_PREDICTOR_SIZE);
				if (pps->scc.pps_num_palette_predictor_initializers > 0)
				{
					pps->scc.monochrome_palette_flag = b->u1();
					pps->scc.luma_bit_depth_entry_minus8 = ue_max(b, 8);
					if (!pps->scc.monochrome_palette_flag)
					{
						pps->scc.chroma_bit_depth_entry_minus8 = ue_max(b, 8);
					}
					const int numComps = pps->scc.monochrome_palette_flag ? 1 : 3;
					for (int comp = 0; comp < numComps; comp++)
					{
						const int bits = comp == 0 ? pps->scc.luma_bit_depth_entry_minus8 + 8 : pps->scc.chroma_bit_depth_entry_minus8 + 8;
						for (int i = 0; i < pps->scc.pps_num_palette_predictor_initializers; i++)
						{
							/* pps_palette_predictor_initializer */ b->u(bits);
						}
					}
				}
			}
		}
	}

	constexpr void read_pred_weight_table(SliceHeader* sh, const SPS* sps, Bitstream* b)
	{
		const int ChromaArrayType = sps->separate_colour_plane_flag ? 0 : sps->chroma_format_idc;

		sh->pwt.luma_log2_weight_denom = b->ue();
		if (ChromaArrayType != 0)
		{
			sh->pwt.delta_chroma_log2_weight_denom = b->se();
		}
		for (int i = 0; i <= sh->num_ref_idx_l0_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
		{
			sh->pwt.luma_weight_l0_flag[i] = b->u1();
		}
		if (ChromaArrayType != 0)
		{
			for (int i = 0; i <= sh->num_ref_idx_l0_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
			{
				sh->pwt.chroma_weight_l0_flag[i] = b->u1();
			}
		}
		for (int i = 0; i <= sh->num_ref_idx_l0_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
		{
			if (sh->pwt.luma_weight_l0_flag[i])
			{
				sh->pwt.delta_luma_weight_l0[i] = b->se();
				sh->pwt.luma_offset_l0[i] = b->se();
			}
			if (sh->pwt.chroma_weight_l0_flag[i])
			{
				for (int j = 0; j < 2; j++)
				{
					sh->pwt.delta_chroma_weight_l0[i][j] = b->se();
					sh->pwt.delta_chroma_offset_l0[i][j] = b->se();
				}
			}
		}
		if (sh->slice_type == SH_SLICE_TYPE_B)
		{
			for (int i = 0; i <= sh->num_ref_idx_l1_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
			{
				sh->pwt.luma_weight_l1_flag[i] = b->u1();
			}
			if (ChromaArrayType != 0)
			{
				for (int i = 0; i <= sh->num_ref_idx_l1_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
				{
					sh->pwt.chroma_weight_l1_flag[i] = b->u1();
				}
			}
			for (int i = 0; i <= sh->num_ref_idx_l1_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
			{
				if (sh->pwt.luma_weight_l1_flag[i])
				{
					sh->pwt.delta_luma_weight_l1[i] = b->se();
					sh->pwt.luma_offset_l1[i] = b->se();
				}
				if (sh->pwt.chroma_weight_l1_flag[i])
				{
					for (int j = 0; j < 2; j++)
					{
						sh->pwt.delta_chroma_weight_l1[i][j] = b->se();
						sh->pwt.delta_chroma_offset_l1[i][j] = b->se();
					}
				}
			}
		}
	}

	constexpr bool read_slice_header(SliceHeader* sh, const NALHeader* nal, const PPS* pps_array, const SPS* sps_array, Bitstream* b)
	{
		sh->first_slice_segment_in_pic_flag = b->u1();
		if (is_irap(nal->type))
		{
			sh->no_output_of_prior_pics_flag = b->u1();
		}
		sh->slice_pic_parameter_set_id = ue_max(b, MAX_PPS_ID + 1);
		if (sh->slice_pic_parameter_set_id > MAX_PPS_ID)
		{
			return false;
		}
		const PPS* pps = pps_array + sh->slice_pic_parameter_set_id;
		if ((unsigned)pps->pps_seq_parameter_set_id > MAX_SPS_ID)
		{
			return false;
		}
		const SPS* sps = sps_array + pps->pps_seq_parameter_set_id;

		const int ChromaArrayType = sps->separate_colour_plane_flag ? 0 : sps->chroma_format_idc;
		const unsigned MinCbLog2SizeY = (unsigned)sps->log2_min_luma_coding_block_size_minus3 + 3;
		const unsigned CtbLog2SizeY = MinCbLog2SizeY + (unsigned)sps->log2_diff_max_min_luma_coding_block_size;
		if (CtbLog2SizeY < 4 || CtbLog2SizeY > 6 ||
			(unsigned)sps->pic_width_in_luma_samples - 1 >= 16888 ||
			(unsigned)sps->pic_height_in_luma_samples - 1 >= 16888)
		{
			return false;
		}
		const int CtbSizeY = 1 << CtbLog2SizeY;
		const int PicWidthInCtbsY = (sps->pic_width_in_luma_samples + CtbSizeY - 1) / CtbSizeY;
		const int PicHeightInCtbsY = (sps->pic_height_in_luma_samples + CtbSizeY - 1) / CtbSizeY;
		const int PicSizeInCtbsY = PicWidthInCtbsY * PicHeightInCtbsY;

		sh->dependent_slice_segment_flag = 0;
		sh->slice_segment_address = 0;
		if (!sh->first_slice_segment_in_pic_flag)
		{
			if (pps->dependent_slice_segments_enabled_flag)
			{
				sh->dependent_slice_segment_flag = b->u1();
			}
			sh->slice_segment_address = b->u(intlog2(PicSizeInCtbsY));
		}

		if (!sh->dependent_slice_segment_flag)
		{
			for (int i = 0; i < pps->num_extra_slice_header_bits; i++)
			{
				/* slice_reserved_flag */ b->u1();
			}
			sh->slice_type = b->ue();
			sh->pic_output_flag = 1;
			if (pps->output_flag_present_flag)
			{
				sh->pic_output_flag = b->u1();
			}
			sh->colour_plane_id = 0;
			if (sps->separate_colour_plane_flag)
			{
				sh->colour_plane_id = b->u(2);
			}

			sh->slice_pic_order_cnt_lsb = 0;
			sh->short_term_ref_pic_set_sps_flag = 0;
			sh->short_term_ref_pic_set_idx = 0;
			sh->num_long_term_sps = 0;
			sh->num_long_term_pics = 0;
			sh->slice_temporal_mvp_enabled_flag = 0;
			sh->NumBitsForShortTermRefPicSetInSlice = 0;
			sh->NumDeltaPocsOfRefRpsIdx = 0;
			sh->st_rps = {};

			const ShortTermRefPicSet* rps = &sh->st_rps;
			if (!is_idr(nal->type))
			{
				sh->slice_pic_order_cnt_lsb = b->u(sps->log2_max_pic_order_cnt_lsb_minus4 + 4);
				sh->short_term_ref_pic_set_sps_flag = b->u1();
				if (!sh->short_term_ref_pic_set_sps_flag)
				{
					const unsigned long long start = b->bit_offset();
					read_st_ref_pic_set(&sh->st_rps, sps->num_short_term_ref_pic_sets, sps->num_short_term_ref_pic_sets, sps->st_rps, b);
					sh->NumBitsForShortTermRefPicSetInSlice = (int)(b->bit_offset() - start);
					if (sh->st_rps.inter_ref_pic_set_prediction_flag)
					{
						const int RefRpsIdx = sps->num_short_term_ref_pic_sets - (sh->st_rps.delta_idx_minus1 + 1);
						sh->NumDeltaPocsOfRefRpsIdx = sps->st_rps[RefRpsIdx].NumDeltaPocs;
					}
				}
				else
				{
					if (sps->num_short_term_ref_pic_sets > 1)
					{
						sh->short_term_ref_pic_set_idx = b->u(intlog2(sps->num_short_term_ref_pic_sets));
					}
					if (sh->short_term_ref_pic_set_idx < MAX_SHORT_TERM_REF_PIC_SETS)
					{
						rps = &sps->st_rps[sh->short_term_ref_pic_set_idx];
					}
				}
				if (sps->long_term_ref_pics_present_flag)
				{
					if (sps->num_long_term_ref_pics_sps > 0)
					{
						sh->num_long_term_sps = ue_max(b, MAX_LONG_TERM_REF_PICS);
					}
					sh->num_long_term_pics = ue_max(b, MAX_LONG_TERM_REF_PICS - sh->num_long_term_sps);
					for (int i = 0; i < sh->num_long_term_sps + sh->num_long_term_pics; i++)
					{
						if (i < sh->num_long_term_sps)
						{
							sh->lt_idx_sps[i] = 0;
							if (sps->num_long_term_ref_pics_sps > 1)
							{
								sh->lt_idx_sps[i] = b->u(intlog2(sps->num_long_term_ref_pics_sps));
							}
							// (7-52)
							sh->poc_lsb_lt[i] = sps->lt_ref_pic_poc_lsb_sps[sh->lt_idx_sps[i] % MAX_LONG_TERM_REF_PICS_SPS];
							sh->used_by_curr_pic_lt_flag[i] = sps->used_by_curr_pic_lt_sps_flag[sh->lt_idx_sps[i] % MAX_LONG_TERM_REF_PICS_SPS];
						}
						else
						{
							sh->poc_lsb_lt[i] = b->u(sps->log2_max_pic_order_cnt_lsb_minus4 + 4);
							sh->used_by_curr_pic_lt_flag[i] = b->u1();
						}
						sh->delta_poc_msb_present_flag[i] = b->u1();
						sh->delta_poc_msb_cycle_lt[i] = 0;
						if (sh->delta_poc_msb_present_flag[i])
						{
							sh->delta_poc_msb_cycle_lt[i] = b->ue();
						}
					}
				}
				if (sps->sps_temporal_mvp_enabled_flag)
				{
					sh->slice_temporal_mvp_enabled_flag = b->u1();
				}
			}

			// (7-55)
			sh->NumPicTotalCurr = 0;
			for (int i = 0; i < rps->NumNegativePics; i++)
			{
				sh->NumPicTotalCurr += rps->UsedByCurrPicS0[i];
			}
			for (int i = 0; i < rps->NumPositivePics; i++)
			{
				sh->NumPicTotalCurr += rps->UsedByCurrPicS1[i];
			}
			for (int i = 0; i < sh->num_long_term_sps + sh->num_long_term_pics; i++)
			{
				sh->NumPicTotalCurr += sh->used_by_curr_pic_lt_flag[i];
			}
			if (pps->scc.pps_curr_pic_ref_enabled_flag)
			{
				sh->NumPicTotalCurr++;
			}

			sh->slice_sao_luma_flag = 0;
			sh->slice_sao_chroma_flag = 0;
			if (sps->sample_adaptive_offset_enabled_flag)
			{
				sh->slice_sao_luma_flag = b->u1();
				if (ChromaArrayType != 0)
				{
					sh->slice_sao_chroma_flag = b->u1();
				}
			}

			sh->num_ref_idx_active_override_flag = 0;
			sh->num_ref_idx_l0_active_minus1 = 0;
			sh->num_ref_idx_l1_active_minus1 = 0;
			sh->ref_pic_list_modification_flag_l0 = 0;
			sh->ref_pic_list_modification_flag_l1 = 0;
			sh->mvd_l1_zero_flag = 0;
			sh->cabac_init_flag = 0;
			sh->collocated_from_l0_flag = 1;
			sh->collocated_ref_idx = 0;
			sh->five_minus_max_num_merge_cand = 0;
			sh->use_integer_mv_flag = sps->scc.motion_vector_resolution_control_idc != 0 ? 1 : 0;
			sh->pwt = {};
			if (sh->slice_type == SH_SLICE_TYPE_P || sh->slice_type == SH_SLICE_TYPE_B)
			{
				sh->num_ref_idx_l0_active_minus1 = pps->num_ref_idx_l0_default_active_minus1;
				if (sh->slice_type == SH_SLICE_TYPE_B)
				{
					sh->num_ref_idx_l1_active_minus1 = pps->num_ref_idx_l1_default_active_minus1;
				}
				sh->num_ref_idx_active_override_flag = b->u1();
				if (sh->num_ref_idx_active_override_flag)
				{
					sh->num_ref_idx_l0_active_minus1 = b->ue();
					if (sh->slice_type == SH_SLICE_TYPE_B)
					{
						sh->num_ref_idx_l1_active_minus1 = b->ue();
					}
				}
				if (pps->lists_modification_present_flag && sh->NumPicTotalCurr > 1)
				{
					const int bits = intlog2(sh->NumPicTotalCurr);
					sh->ref_pic_list_modification_flag_l0 = b->u1();
					if (sh->ref_pic_list_modification_flag_l0)
					{
						for (int i = 0; i <= sh->num_ref_idx_l0_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
						{
							sh->list_entry_l0[i] = b->u(bits);
						}
					}
					if (sh->slice_type == SH_SLICE_TYPE_B)
					{
						sh->ref_pic_list_modification_flag_l1 = b->u1();
						if (sh->ref_pic_list_modification_flag_l1)
						{
							for (int i = 0; i <= sh->num_ref_idx_l1_active_minus1 && i < MAX_NUM_REF_IDX_ACTIVE; i++)
							{
								sh->list_entry_l1[i] = b->u(bits);
							}
						}
					}
				}
				if (sh->slice_type == SH_SLICE_TYPE_B)
				{
					sh->mvd_l1_zero_flag = b->u1();
				}
				if (pps->cabac_init_present_flag)
				{
					sh->cabac_init_flag = b->u1();
				}
				if (sh->slice_temporal_mvp_enabled_flag)
				{
					if (sh->slice_type == SH_SLICE_TYPE_B)
					{
						sh->collocated_from_l0_flag = b->u1();
					}
					if ((sh->collocated_from_l0_flag && sh->num_ref_idx_l0_active_minus1 > 0) ||
						(!sh->collocated_from_l0_flag && sh->num_ref_idx_l1_active_minus1 > 0))
					{
						sh->collocated_ref_idx = b->ue();
					}
				}
				if ((pps->weighted_pred_flag && sh->slice_type == SH_SLICE_TYPE_P) ||
					(pps->weighted_bipred_flag && sh->slice_type == SH_SLICE_TYPE_B))
				{
					read_pred_weight_table(sh, sps, b);
				}
				sh->five_minus_max_num_merge_cand = b->ue();
				if (sps->scc.motion_vector_resolution_control_idc == 2)
				{
					sh->use_integer_mv_flag = b->u1();
				}
			}
			sh->slice_qp_delta = b->se();
			sh->slice_cb_qp_offset = 0;
			sh->slice_cr_qp_offset = 0;
			if (pps->pps_slice_chroma_qp_offsets_present_flag)
			{
				sh->slice_cb_qp_offset = b->se();
				sh->slice_cr_qp_offset = b->se();
			}
			sh->slice_act_y_qp_offset = 0;
			sh->slice_act_cb_qp_offset = 0;
			sh->slice_act_cr_qp_offset = 0;
			if (pps->scc.pps_slice_act_qp_offsets_present_flag)
			{
				sh->slice_act_y_qp_offset = b->se();
				sh->slice_act_cb_qp_offset = b->se();
				sh->slice_act_cr_qp_offset = b->se();
			}
			sh->cu_chroma_qp_offset_enabled_flag = 0;
			if (pps->range.chroma_qp_offset_list_enabled_flag)
			{
				sh->cu_chroma_qp_offset_enabled_flag = b->u1();
			}
			sh->deblocking_filter_override_flag = 0;
			if (pps->deblocking_filter_override_enabled_flag)
			{
				sh->deblocking_filter_override_flag = b->u1();
			}
			sh->slice_deblocking_filter_disabled_flag = pps->pps_deblocking_filter_disabled_flag;
			sh->slice_beta_offset_div2 = pps->pps_beta_offset_div2;
			sh->slice_tc_offset_div2 = pps->pps_tc_offset_div2;
			if (sh->deblocking_filter_override_flag)
			{
				sh->slice_deblocking_filter_disabled_flag = b->u1();
				if (!sh->slice_deblocking_filter_disabled_flag)
				{
					sh->slice_beta_offset_div2 = b->se();
					sh->slice_tc_offset_div2 = b->se();
				}
			}
			sh->slice_loop_filter_across_slices_enabled_flag = pps->pps_loop_filter_across_slices_enabled_flag;
			if (pps->pps_loop_filter_across_slices_enabled_flag &&
				(sh->slice_sao_luma_flag || sh->slice_sao_chroma_flag || !sh->slice_deblocking_filter_disabled_flag))
			{
				sh->slice_loop_filter_across_slices_enabled_flag = b->u1();
			}
		}

		sh->num_entry_point_offsets = 0;
		sh->offset_len_minus1 = 0;
		if (pps->tiles_enabled_flag || pps->entropy_coding_sync_enabled_flag)
		{
			sh->num_entry_point_offsets = ue_max(b, PicSizeInCtbsY - 1);
			if (sh->num_entry_point_offsets > 0)
			{
				sh->offset_len_minus1 = ue_max(b, 31);
				for (int i = 0; i < sh->num_entry_point_offsets && !b->eof(); i++)
				{
					/* entry_point_offset_minus1 */ b->u(sh->offset_len_minus1 + 1);
				}
			}
		}
		sh->slice_segment_header_extension_length = 0;
		if (pps->slice_segment_header_extension_present_flag)
		{
			sh->slice_segment_header_extension_length = ue_max(b, 256);
			for (int i = 0; i < sh->slice_segment_header_extension_length && !b->eof(); i++)
			{
				/* slice_segment_header_extension_data_byte */ b->u(8);
			}
		}

		/* alignment_bit_equal_to_one */ b->u1();
		while (!b->byte_aligned())
		{
			/* alignment_bit_equal_to_zero */ b->u1();
		}
		sh->slice_data_byte_offset = (int)b->byte_offset();

		return true;
	}

}

#endif // H265_H

//Copyright(c) 2026 Branimir Karadzic
//
//Permission is hereby granted, free of charge, to any person obtaining a copy
//of this software and associated documentation files(the "Software"), to deal
//in the Software without restriction, including without limitation the rights
//to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
//copies of the Software, and to permit persons to whom the Software is
//furnished to do so, subject to the following conditions :
//
//The above copyright notice and this permission notice shall be included in
//all copies or substantial portions of the Software.
//
//THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
//AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
//THE SOFTWARE.
