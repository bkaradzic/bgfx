// Minimal cross-platform AV1 video parser utility created by Branimir Karadzic for bgfx: https://github.com/bkaradzic/bgfx
//	This is not using any includes or memory allocations
//	Based on the AV1 Bitstream & Decoding Process Specification, version 1.0.0 with Errata 1
//
// What this library does:
//	- extract descriptor structures from an AV1 bitstream
//		- OBU headers
//		- Sequence header
//		- Frame headers
//		- Tile groups (offset and size of every tile)
//	- track the state frame headers inherit from the reference frames
//
// What this library doesn't do:
//	- read from MP4 file
//	- large scale tile decoding
//	- manage the decoded picture buffer
//	- decode video
//	- encode video
//	- display video
//
// How to use:
// 1) Read the OBU header, data must point to the first byte of an OBU:
//	OBUHeader obu;
//	read_obu_header(&obu, data, size);
//
// 2) Create a bitstream to consume the payload of the OBU:
//	Bitstream bs;
//	bs.init(data + obu.header_size, obu.payload_size);
//
// 3) Depending on obu.type, you can extract the important structures from the bitstream:
//	if (obu.type == OBU_TYPE_SEQUENCE_HEADER)
//	{
//		SequenceHeader seq = {};
//		read_sequence_header(&seq, &bs);
//	}
//	else if (obu.type == OBU_TYPE_FRAME_HEADER || obu.type == OBU_TYPE_FRAME)
//	{
//		FrameHeader fh = {};
//		read_frame_header(&fh, &seq, &refs, &obu, &bs);
//	}
//	else if (obu.type == OBU_TYPE_TILE_GROUP)
//	{
//		TileGroup tg = {};
//		read_tile_group(&tg, tiles, max_tiles, &fh, &bs);
//	}
//
//	Frame header in OBU_TYPE_FRAME is followed by a tile group, call byte_alignment on the bitstream, and then read_tile_group.
//
// 4) After all tiles of the frame are extracted update the reference frames. References must persist for the whole stream:
//	update_references(&refs, &fh);
//
// 5) repeat until you have extracted all that you require or the data ends
//
//	MIT License (see the end of this file)

#ifndef AV1_H
#define AV1_H

namespace av1 {

	enum LIMIT
	{
		REFS_PER_FRAME = 7,
		TOTAL_REFS_PER_FRAME = 8,
		NUM_REF_FRAMES = 8,
		MAX_SEGMENTS = 8,
		SEG_LVL_MAX = 8,
		MAX_TILE_WIDTH = 4096,
		MAX_TILE_AREA = 4096 * 2304,
		MAX_TILE_ROWS = 64,
		MAX_TILE_COLS = 64,
		MAX_OPERATING_POINTS = 32,
		MAX_CDEF_STRENGTHS = 8,
		MAX_LOOP_FILTER = 63,
		MAX_NUM_Y_POINTS = 14,
		MAX_NUM_UV_POINTS = 10,
		MAX_NUM_POS_LUMA = 24,
		MAX_NUM_POS_CHROMA = 25,
	};

	enum CONSTANT
	{
		SELECT_SCREEN_CONTENT_TOOLS = 2,
		SELECT_INTEGER_MV = 2,
		PRIMARY_REF_NONE = 7,
		SUPERRES_NUM = 8,
		SUPERRES_DENOM_MIN = 9,
		SUPERRES_DENOM_BITS = 3,
		SEG_LVL_ALT_Q = 0,
		SEG_LVL_REF_FRAME = 5,
		WARPEDMODEL_PREC_BITS = 16,
		WARP_PARAM_REDUCE_BITS = 6,
		GM_ABS_ALPHA_BITS = 12,
		GM_ALPHA_PREC_BITS = 15,
		GM_ABS_TRANS_ONLY_BITS = 9,
		GM_TRANS_ONLY_PREC_BITS = 3,
		GM_ABS_TRANS_BITS = 12,
		GM_TRANS_PREC_BITS = 6,
		DIV_LUT_BITS = 8,
		DIV_LUT_PREC_BITS = 14,
	};

	enum OBU_TYPE
	{
		OBU_TYPE_SEQUENCE_HEADER = 1,
		OBU_TYPE_TEMPORAL_DELIMITER = 2,
		OBU_TYPE_FRAME_HEADER = 3,
		OBU_TYPE_TILE_GROUP = 4,
		OBU_TYPE_METADATA = 5,
		OBU_TYPE_FRAME = 6,
		OBU_TYPE_REDUNDANT_FRAME_HEADER = 7,
		OBU_TYPE_TILE_LIST = 8,
		OBU_TYPE_PADDING = 15,
	};

	enum PROFILE
	{
		PROFILE_MAIN = 0,
		PROFILE_HIGH = 1,
		PROFILE_PROFESSIONAL = 2,
	};

	enum FRAME_TYPE
	{
		FRAME_TYPE_KEY = 0,
		FRAME_TYPE_INTER = 1,
		FRAME_TYPE_INTRA_ONLY = 2,
		FRAME_TYPE_SWITCH = 3,
	};

	enum REF_FRAME
	{
		REF_FRAME_INTRA = 0,
		REF_FRAME_LAST = 1,
		REF_FRAME_LAST2 = 2,
		REF_FRAME_LAST3 = 3,
		REF_FRAME_GOLDEN = 4,
		REF_FRAME_BWDREF = 5,
		REF_FRAME_ALTREF2 = 6,
		REF_FRAME_ALTREF = 7,
	};

	enum INTERPOLATION_FILTER
	{
		INTERPOLATION_FILTER_EIGHTTAP = 0,
		INTERPOLATION_FILTER_EIGHTTAP_SMOOTH = 1,
		INTERPOLATION_FILTER_EIGHTTAP_SHARP = 2,
		INTERPOLATION_FILTER_BILINEAR = 3,
		INTERPOLATION_FILTER_SWITCHABLE = 4,
	};

	enum RESTORATION_TYPE
	{
		RESTORATION_TYPE_NONE = 0,
		RESTORATION_TYPE_WIENER = 1,
		RESTORATION_TYPE_SGRPROJ = 2,
		RESTORATION_TYPE_SWITCHABLE = 3,
	};

	enum TX_MODE
	{
		TX_MODE_ONLY_4X4 = 0,
		TX_MODE_LARGEST = 1,
		TX_MODE_SELECT = 2,
	};

	enum WARP_MODEL
	{
		WARP_MODEL_IDENTITY = 0,
		WARP_MODEL_TRANSLATION = 1,
		WARP_MODEL_ROTZOOM = 2,
		WARP_MODEL_AFFINE = 3,
	};

	enum COLOR
	{
		COLOR_PRIMARIES_BT_709 = 1,
		COLOR_PRIMARIES_UNSPECIFIED = 2,
		TRANSFER_CHARACTERISTICS_UNSPECIFIED = 2,
		TRANSFER_CHARACTERISTICS_SRGB = 13,
		MATRIX_COEFFICIENTS_IDENTITY = 0,
		MATRIX_COEFFICIENTS_UNSPECIFIED = 2,
	};

	struct OBUHeader
	{
		OBU_TYPE type;
		int has_extension;
		int has_size_field;
		int temporal_id;
		int spatial_id;

		unsigned header_size;	// number of bytes ahead of the payload, including the size field
		unsigned payload_size;
	};

	struct SequenceHeader
	{
		int seq_profile;
		int still_picture;
		int reduced_still_picture_header;

		int timing_info_present_flag;
		struct
		{
			unsigned num_units_in_display_tick;
			unsigned time_scale;
			int equal_picture_interval;
			unsigned num_ticks_per_picture_minus_1;
		} timing_info;

		int decoder_model_info_present_flag;
		struct
		{
			int buffer_delay_length_minus_1;
			unsigned num_units_in_decoding_tick;
			int buffer_removal_time_length_minus_1;
			int frame_presentation_time_length_minus_1;
		} decoder_model_info;

		int initial_display_delay_present_flag;
		int operating_points_cnt_minus_1;
		int operating_point_idc[MAX_OPERATING_POINTS];
		int seq_level_idx[MAX_OPERATING_POINTS];
		int seq_tier[MAX_OPERATING_POINTS];
		int decoder_model_present_for_this_op[MAX_OPERATING_POINTS];

		int frame_width_bits_minus_1;
		int frame_height_bits_minus_1;
		int max_frame_width_minus_1;
		int max_frame_height_minus_1;
		int frame_id_numbers_present_flag;
		int delta_frame_id_length_minus_2;
		int additional_frame_id_length_minus_1;
		int use_128x128_superblock;
		int enable_filter_intra;
		int enable_intra_edge_filter;
		int enable_interintra_compound;
		int enable_masked_compound;
		int enable_warped_motion;
		int enable_dual_filter;
		int enable_order_hint;
		int enable_jnt_comp;
		int enable_ref_frame_mvs;
		int seq_force_screen_content_tools;
		int seq_force_integer_mv;
		int order_hint_bits_minus_1;
		int enable_superres;
		int enable_cdef;
		int enable_restoration;

		struct
		{
			int mono_chrome;
			int color_description_present_flag;
			int color_primaries;
			int transfer_characteristics;
			int matrix_coefficients;
			int color_range;
			int subsampling_x;
			int subsampling_y;
			int chroma_sample_position;
			int separate_uv_delta_q;
		} color_config;

		int film_grain_params_present;

		int BitDepth;
		int OrderHintBits;
	};

	struct FilmGrainParams
	{
		int apply_grain;
		int grain_seed;
		int update_grain;
		int film_grain_params_ref_idx;
		int num_y_points;
		int point_y_value[MAX_NUM_Y_POINTS];
		int point_y_scaling[MAX_NUM_Y_POINTS];
		int chroma_scaling_from_luma;
		int num_cb_points;
		int point_cb_value[MAX_NUM_UV_POINTS];
		int point_cb_scaling[MAX_NUM_UV_POINTS];
		int num_cr_points;
		int point_cr_value[MAX_NUM_UV_POINTS];
		int point_cr_scaling[MAX_NUM_UV_POINTS];
		int grain_scaling_minus_8;
		int ar_coeff_lag;
		int ar_coeffs_y_plus_128[MAX_NUM_POS_LUMA];
		int ar_coeffs_cb_plus_128[MAX_NUM_POS_CHROMA];
		int ar_coeffs_cr_plus_128[MAX_NUM_POS_CHROMA];
		int ar_coeff_shift_minus_6;
		int grain_scale_shift;
		int cb_mult;
		int cb_luma_mult;
		int cb_offset;
		int cr_mult;
		int cr_luma_mult;
		int cr_offset;
		int overlap_flag;
		int clip_to_restricted_range;
	};

	struct TileInfo
	{
		int uniform_tile_spacing_flag;
		int width_in_sbs_minus_1[MAX_TILE_COLS];
		int height_in_sbs_minus_1[MAX_TILE_ROWS];
		int MiColStarts[MAX_TILE_COLS + 1];
		int MiRowStarts[MAX_TILE_ROWS + 1];
		int TileCols;
		int TileRows;
		int TileColsLog2;
		int TileRowsLog2;
		int context_update_tile_id;
		int tile_size_bytes_minus_1;
	};

	struct FrameHeader
	{
		int show_existing_frame;
		int frame_to_show_map_idx;
		int frame_type;
		int show_frame;
		int showable_frame;
		int error_resilient_mode;
		int disable_cdf_update;
		int allow_screen_content_tools;
		int force_integer_mv;
		int current_frame_id;
		int frame_size_override_flag;
		int order_hint;
		int primary_ref_frame;
		int buffer_removal_time_present_flag;
		int refresh_frame_flags;
		int allow_intrabc;
		int frame_refs_short_signaling;
		int ref_frame_idx[REFS_PER_FRAME];
		int expectedFrameId[REFS_PER_FRAME];
		int allow_high_precision_mv;
		int is_filter_switchable;
		int interpolation_filter;
		int is_motion_mode_switchable;
		int use_ref_frame_mvs;
		int disable_frame_end_update_cdf;
		int allow_warped_motion;
		int reduced_tx_set;
		int reference_select;
		int skip_mode_present;
		int SkipModeFrame[2];
		int TxMode;

		int use_superres;
		int coded_denom;
		int render_and_frame_size_different;
		int FrameIsIntra;
		int SuperresDenom;
		int UpscaledWidth;
		int FrameWidth;
		int FrameHeight;
		int RenderWidth;
		int RenderHeight;
		int MiCols;
		int MiRows;
		int OrderHints[TOTAL_REFS_PER_FRAME];
		int RefFrameSignBias[TOTAL_REFS_PER_FRAME];
		int CodedLossless;
		int AllLossless;

		TileInfo tile_info;

		struct
		{
			int base_q_idx;
			int diff_uv_delta;
			int DeltaQYDc;
			int DeltaQUDc;
			int DeltaQUAc;
			int DeltaQVDc;
			int DeltaQVAc;
			int using_qmatrix;
			int qm_y;
			int qm_u;
			int qm_v;
		} quantization;

		struct
		{
			int segmentation_enabled;
			int segmentation_update_map;
			int segmentation_temporal_update;
			int segmentation_update_data;
			int FeatureEnabled[MAX_SEGMENTS][SEG_LVL_MAX];
			int FeatureData[MAX_SEGMENTS][SEG_LVL_MAX];
		} segmentation;

		int delta_q_present;
		int delta_q_res;
		int delta_lf_present;
		int delta_lf_res;
		int delta_lf_multi;

		struct
		{
			int loop_filter_level[4];
			int loop_filter_sharpness;
			int loop_filter_delta_enabled;
			int loop_filter_delta_update;
			int update_ref_delta[TOTAL_REFS_PER_FRAME];
			int loop_filter_ref_deltas[TOTAL_REFS_PER_FRAME];
			int update_mode_delta[2];
			int loop_filter_mode_deltas[2];
		} loop_filter;

		// secondary strengths are the coded values, 3 stands for strength 4
		struct
		{
			int cdef_damping_minus_3;
			int cdef_bits;
			int cdef_y_pri_strength[MAX_CDEF_STRENGTHS];
			int cdef_y_sec_strength[MAX_CDEF_STRENGTHS];
			int cdef_uv_pri_strength[MAX_CDEF_STRENGTHS];
			int cdef_uv_sec_strength[MAX_CDEF_STRENGTHS];
		} cdef;

		struct
		{
			int UsesLr;
			int FrameRestorationType[3];
			int lr_unit_shift;
			int lr_uv_shift;
		} loop_restoration;

		int GmType[TOTAL_REFS_PER_FRAME];
		int gm_params[TOTAL_REFS_PER_FRAME][6];

		FilmGrainParams film_grain;
	};

	// Frame headers of the frames in the reference slots
	struct References
	{
		int valid[NUM_REF_FRAMES];
		int order_hint[NUM_REF_FRAMES];
		FrameHeader frame[NUM_REF_FRAMES];
	};

	struct TileGroup
	{
		int tg_start;
		int tg_end;
	};

	// offset is relative to the start of the bitstream the tile group was read from
	struct Tile
	{
		unsigned offset;
		unsigned size;
	};

	struct Bitstream
	{
		const unsigned char* start;
		const unsigned char* p;
		const unsigned char* end;
		int bits_left;
		bool overrun;

		constexpr void init(const unsigned char* buf, unsigned long long size)
		{
			start = buf;
			p = buf;
			end = buf + size;
			bits_left = 8;
			overrun = false;
		}
		constexpr unsigned long long byte_offset() { return (unsigned long long)(p - start); }
		constexpr bool byte_aligned() { return bits_left == 8; }
		constexpr bool eof() { return p >= end; }
		constexpr unsigned f1()
		{
			if (eof())
			{
				overrun = true;
				return 0;
			}
			bits_left--;
			const unsigned r = ((*p) >> bits_left) & 0x01;
			if (bits_left == 0)
			{
				p++;
				bits_left = 8;
			}
			return r;
		}
		constexpr unsigned f(int n)
		{
			unsigned r = 0;
			for (int i = 0; i < n; i++)
			{
				r = (r << 1) | f1();
			}
			return r;
		}
		constexpr int su(int n)
		{
			const int value = (int)f(n);
			const int sign_mask = 1 << (n - 1);
			return (value & sign_mask) ? value - 2 * sign_mask : value;
		}
		constexpr int ns(int n)
		{
			int w = 0;
			for (int x = n; x != 0; x >>= 1)
			{
				w++;
			}
			const int m = (1 << w) - n;
			const int v = (int)f(w - 1);
			if (v < m)
			{
				return v;
			}
			return (v << 1) - m + (int)f1();
		}
		constexpr unsigned uvlc()
		{
			int leading_zeros = 0;
			while (!f1())
			{
				if (overrun || ++leading_zeros >= 32)
				{
					return 0xffffffffu;
				}
			}
			return f(leading_zeros) + (1u << leading_zeros) - 1;
		}
		constexpr unsigned le(int n)
		{
			unsigned r = 0;
			for (int i = 0; i < n; i++)
			{
				r |= f(8) << (i * 8);
			}
			return r;
		}
		constexpr void byte_alignment()
		{
			while (!byte_aligned())
			{
				f1();
			}
		}
	};

	// returns true if a complete OBU is found at the start of data, false otherwise
	constexpr bool read_obu_header(OBUHeader* obu, const unsigned char* data, unsigned size)
	{
		if (size < 1 || (data[0] & 0x80) != 0)
		{
			return false;
		}

		unsigned pos = 1;

		obu->type = OBU_TYPE((data[0] >> 3) & 0x0f);
		obu->has_extension = (data[0] >> 2) & 0x01;
		obu->has_size_field = (data[0] >> 1) & 0x01;
		obu->temporal_id = 0;
		obu->spatial_id = 0;

		if (obu->has_extension)
		{
			if (pos >= size)
			{
				return false;
			}
			obu->temporal_id = data[pos] >> 5;
			obu->spatial_id = (data[pos] >> 3) & 0x03;
			pos++;
		}

		if (obu->has_size_field)
		{
			unsigned long long value = 0;
			bool more = true;

			for (int i = 0; i < 8 && more; i++)
			{
				if (pos >= size)
				{
					return false;
				}
				value |= (unsigned long long)(data[pos] & 0x7f) << (i * 7);
				more = (data[pos] & 0x80) != 0;
				pos++;
			}

			if (more || value > size - pos)
			{
				return false;
			}

			obu->payload_size = (unsigned)value;
		}
		else
		{
			obu->payload_size = size - pos;
		}

		obu->header_size = pos;

		return true;
	}

	// returns true if the OBU belongs to the operating point that is being decoded
	constexpr bool is_in_operating_point(const OBUHeader* obu, int operating_point_idc)
	{
		if (obu->type == OBU_TYPE_SEQUENCE_HEADER || obu->type == OBU_TYPE_TEMPORAL_DELIMITER || operating_point_idc == 0 || !obu->has_extension)
		{
			return true;
		}

		return ((operating_point_idc >> obu->temporal_id) & 1) != 0
			&& ((operating_point_idc >> (obu->spatial_id + 8)) & 1) != 0
			;
	}

	constexpr void read_color_config(SequenceHeader* seq, Bitstream* b)
	{
		auto& cc = seq->color_config;

		const int high_bitdepth = b->f1();
		if (seq->seq_profile == PROFILE_PROFESSIONAL && high_bitdepth)
		{
			seq->BitDepth = /* twelve_bit */ b->f1() ? 12 : 10;
		}
		else
		{
			seq->BitDepth = high_bitdepth ? 10 : 8;
		}

		cc.mono_chrome = seq->seq_profile == PROFILE_HIGH ? 0 : b->f1();
		cc.color_description_present_flag = b->f1();
		if (cc.color_description_present_flag)
		{
			cc.color_primaries = b->f(8);
			cc.transfer_characteristics = b->f(8);
			cc.matrix_coefficients = b->f(8);
		}
		else
		{
			cc.color_primaries = COLOR_PRIMARIES_UNSPECIFIED;
			cc.transfer_characteristics = TRANSFER_CHARACTERISTICS_UNSPECIFIED;
			cc.matrix_coefficients = MATRIX_COEFFICIENTS_UNSPECIFIED;
		}

		if (cc.mono_chrome)
		{
			cc.color_range = b->f1();
			cc.subsampling_x = 1;
			cc.subsampling_y = 1;
			return;
		}

		if (cc.color_primaries == COLOR_PRIMARIES_BT_709
			&& cc.transfer_characteristics == TRANSFER_CHARACTERISTICS_SRGB
			&& cc.matrix_coefficients == MATRIX_COEFFICIENTS_IDENTITY)
		{
			cc.color_range = 1;
			cc.subsampling_x = 0;
			cc.subsampling_y = 0;
		}
		else
		{
			cc.color_range = b->f1();
			if (seq->seq_profile == PROFILE_MAIN)
			{
				cc.subsampling_x = 1;
				cc.subsampling_y = 1;
			}
			else if (seq->seq_profile == PROFILE_HIGH)
			{
				cc.subsampling_x = 0;
				cc.subsampling_y = 0;
			}
			else if (seq->BitDepth == 12)
			{
				cc.subsampling_x = b->f1();
				cc.subsampling_y = cc.subsampling_x ? b->f1() : 0;
			}
			else
			{
				cc.subsampling_x = 1;
				cc.subsampling_y = 0;
			}
			if (cc.subsampling_x && cc.subsampling_y)
			{
				cc.chroma_sample_position = b->f(2);
			}
		}

		cc.separate_uv_delta_q = b->f1();
	}

	// returns true if a valid sequence header was read, false otherwise
	constexpr bool read_sequence_header(SequenceHeader* seq, Bitstream* b)
	{
		*seq = {};

		seq->seq_profile = b->f(3);
		if (seq->seq_profile > PROFILE_PROFESSIONAL)
		{
			return false;
		}

		seq->still_picture = b->f1();
		seq->reduced_still_picture_header = b->f1();

		if (seq->reduced_still_picture_header)
		{
			seq->seq_level_idx[0] = b->f(5);
		}
		else
		{
			seq->timing_info_present_flag = b->f1();
			if (seq->timing_info_present_flag)
			{
				seq->timing_info.num_units_in_display_tick = b->f(32);
				seq->timing_info.time_scale = b->f(32);
				seq->timing_info.equal_picture_interval = b->f1();
				if (seq->timing_info.equal_picture_interval)
				{
					seq->timing_info.num_ticks_per_picture_minus_1 = b->uvlc();
				}

				seq->decoder_model_info_present_flag = b->f1();
				if (seq->decoder_model_info_present_flag)
				{
					seq->decoder_model_info.buffer_delay_length_minus_1 = b->f(5);
					seq->decoder_model_info.num_units_in_decoding_tick = b->f(32);
					seq->decoder_model_info.buffer_removal_time_length_minus_1 = b->f(5);
					seq->decoder_model_info.frame_presentation_time_length_minus_1 = b->f(5);
				}
			}

			seq->initial_display_delay_present_flag = b->f1();
			seq->operating_points_cnt_minus_1 = b->f(5);
			for (int i = 0; i <= seq->operating_points_cnt_minus_1; i++)
			{
				seq->operating_point_idc[i] = b->f(12);
				seq->seq_level_idx[i] = b->f(5);
				seq->seq_tier[i] = seq->seq_level_idx[i] > 7 ? b->f1() : 0;
				if (seq->decoder_model_info_present_flag)
				{
					seq->decoder_model_present_for_this_op[i] = b->f1();
					if (seq->decoder_model_present_for_this_op[i])
					{
						const int n = seq->decoder_model_info.buffer_delay_length_minus_1 + 1;
						/* decoder_buffer_delay */ b->f(n);
						/* encoder_buffer_delay */ b->f(n);
						/* low_delay_mode_flag */ b->f1();
					}
				}
				if (seq->initial_display_delay_present_flag && /* initial_display_delay_present_for_this_op */ b->f1())
				{
					/* initial_display_delay_minus_1 */ b->f(4);
				}
			}
		}

		seq->frame_width_bits_minus_1 = b->f(4);
		seq->frame_height_bits_minus_1 = b->f(4);
		seq->max_frame_width_minus_1 = b->f(seq->frame_width_bits_minus_1 + 1);
		seq->max_frame_height_minus_1 = b->f(seq->frame_height_bits_minus_1 + 1);

		if (!seq->reduced_still_picture_header)
		{
			seq->frame_id_numbers_present_flag = b->f1();
		}
		if (seq->frame_id_numbers_present_flag)
		{
			seq->delta_frame_id_length_minus_2 = b->f(4);
			seq->additional_frame_id_length_minus_1 = b->f(3);
			if (seq->additional_frame_id_length_minus_1 + seq->delta_frame_id_length_minus_2 + 3 > 16)
			{
				return false;
			}
		}

		seq->use_128x128_superblock = b->f1();
		seq->enable_filter_intra = b->f1();
		seq->enable_intra_edge_filter = b->f1();
		seq->seq_force_screen_content_tools = SELECT_SCREEN_CONTENT_TOOLS;
		seq->seq_force_integer_mv = SELECT_INTEGER_MV;

		if (!seq->reduced_still_picture_header)
		{
			seq->enable_interintra_compound = b->f1();
			seq->enable_masked_compound = b->f1();
			seq->enable_warped_motion = b->f1();
			seq->enable_dual_filter = b->f1();
			seq->enable_order_hint = b->f1();
			if (seq->enable_order_hint)
			{
				seq->enable_jnt_comp = b->f1();
				seq->enable_ref_frame_mvs = b->f1();
			}
			if (!/* seq_choose_screen_content_tools */ b->f1())
			{
				seq->seq_force_screen_content_tools = b->f1();
			}
			if (seq->seq_force_screen_content_tools > 0 && !/* seq_choose_integer_mv */ b->f1())
			{
				seq->seq_force_integer_mv = b->f1();
			}
			if (seq->enable_order_hint)
			{
				seq->order_hint_bits_minus_1 = b->f(3);
				seq->OrderHintBits = seq->order_hint_bits_minus_1 + 1;
			}
		}

		seq->enable_superres = b->f1();
		seq->enable_cdef = b->f1();
		seq->enable_restoration = b->f1();

		read_color_config(seq, b);

		seq->film_grain_params_present = b->f1();

		return !b->overrun;
	}

	constexpr int get_relative_dist(const SequenceHeader* seq, int a, int b)
	{
		if (!seq->enable_order_hint)
		{
			return 0;
		}
		const int diff = a - b;
		const int m = 1 << (seq->OrderHintBits - 1);
		return (diff & (m - 1)) - (diff & m);
	}

	constexpr int tile_log2(int blk_size, int target)
	{
		int k = 0;
		while ((blk_size << k) < target)
		{
			k++;
		}
		return k;
	}

	constexpr void read_superres_params(FrameHeader* fh, const SequenceHeader* seq, Bitstream* b)
	{
		fh->use_superres = seq->enable_superres ? b->f1() : 0;
		fh->coded_denom = fh->use_superres ? b->f(SUPERRES_DENOM_BITS) : 0;
		fh->SuperresDenom = fh->use_superres ? fh->coded_denom + SUPERRES_DENOM_MIN : SUPERRES_NUM;
		fh->FrameWidth = (fh->UpscaledWidth * SUPERRES_NUM + (fh->SuperresDenom / 2)) / fh->SuperresDenom;
		fh->MiCols = 2 * ((fh->FrameWidth + 7) >> 3);
		fh->MiRows = 2 * ((fh->FrameHeight + 7) >> 3);
	}

	constexpr void read_frame_size(FrameHeader* fh, const SequenceHeader* seq, Bitstream* b)
	{
		if (fh->frame_size_override_flag)
		{
			fh->UpscaledWidth = b->f(seq->frame_width_bits_minus_1 + 1) + 1;
			fh->FrameHeight = b->f(seq->frame_height_bits_minus_1 + 1) + 1;
		}
		else
		{
			fh->UpscaledWidth = seq->max_frame_width_minus_1 + 1;
			fh->FrameHeight = seq->max_frame_height_minus_1 + 1;
		}

		read_superres_params(fh, seq, b);

		fh->render_and_frame_size_different = b->f1();
		if (fh->render_and_frame_size_different)
		{
			fh->RenderWidth = b->f(16) + 1;
			fh->RenderHeight = b->f(16) + 1;
		}
		else
		{
			fh->RenderWidth = fh->UpscaledWidth;
			fh->RenderHeight = fh->FrameHeight;
		}
	}

	constexpr void read_frame_size_with_refs(FrameHeader* fh, const SequenceHeader* seq, const References* refs, Bitstream* b)
	{
		for (int i = 0; i < REFS_PER_FRAME; i++)
		{
			if (/* found_ref */ b->f1())
			{
				const FrameHeader& ref = refs->frame[fh->ref_frame_idx[i]];
				fh->UpscaledWidth = ref.UpscaledWidth;
				fh->FrameHeight = ref.FrameHeight;
				fh->RenderWidth = ref.RenderWidth;
				fh->RenderHeight = ref.RenderHeight;
				read_superres_params(fh, seq, b);
				return;
			}
		}

		read_frame_size(fh, seq, b);
	}

	constexpr void set_frame_refs(FrameHeader* fh, const SequenceHeader* seq, const References* refs, int last_frame_idx, int gold_frame_idx)
	{
		bool used[NUM_REF_FRAMES] = {};
		int hints[NUM_REF_FRAMES] = {};
		const int cur_hint = 1 << (seq->OrderHintBits - 1);

		for (int i = 0; i < REFS_PER_FRAME; i++)
		{
			fh->ref_frame_idx[i] = -1;
		}
		for (int i = 0; i < NUM_REF_FRAMES; i++)
		{
			hints[i] = cur_hint + get_relative_dist(seq, refs->order_hint[i], fh->order_hint);
		}

		fh->ref_frame_idx[REF_FRAME_LAST - REF_FRAME_LAST] = last_frame_idx;
		fh->ref_frame_idx[REF_FRAME_GOLDEN - REF_FRAME_LAST] = gold_frame_idx;
		used[last_frame_idx] = true;
		used[gold_frame_idx] = true;

		const REF_FRAME backward[] = { REF_FRAME_ALTREF, REF_FRAME_BWDREF, REF_FRAME_ALTREF2 };
		for (int n = 0; n < 3; n++)
		{
			int ref = -1;
			for (int i = 0; i < NUM_REF_FRAMES; i++)
			{
				if (!used[i] && hints[i] >= cur_hint
					&& (ref < 0 || (n == 0 ? hints[i] >= hints[ref] : hints[i] < hints[ref])))
				{
					ref = i;
				}
			}
			if (ref >= 0)
			{
				fh->ref_frame_idx[backward[n] - REF_FRAME_LAST] = ref;
				used[ref] = true;
			}
		}

		const REF_FRAME forward[] = { REF_FRAME_LAST2, REF_FRAME_LAST3, REF_FRAME_BWDREF, REF_FRAME_ALTREF2, REF_FRAME_ALTREF };
		for (int n = 0; n < REFS_PER_FRAME - 2; n++)
		{
			if (fh->ref_frame_idx[forward[n] - REF_FRAME_LAST] >= 0)
			{
				continue;
			}
			int ref = -1;
			for (int i = 0; i < NUM_REF_FRAMES; i++)
			{
				if (!used[i] && hints[i] < cur_hint && (ref < 0 || hints[i] >= hints[ref]))
				{
					ref = i;
				}
			}
			if (ref >= 0)
			{
				fh->ref_frame_idx[forward[n] - REF_FRAME_LAST] = ref;
				used[ref] = true;
			}
		}

		int earliest = 0;
		for (int i = 1; i < NUM_REF_FRAMES; i++)
		{
			if (hints[i] < hints[earliest])
			{
				earliest = i;
			}
		}
		for (int i = 0; i < REFS_PER_FRAME; i++)
		{
			if (fh->ref_frame_idx[i] < 0)
			{
				fh->ref_frame_idx[i] = earliest;
			}
		}
	}

	// returns true if a valid tile info was read, false otherwise
	constexpr bool read_tile_info(FrameHeader* fh, const SequenceHeader* seq, Bitstream* b)
	{
		TileInfo& ti = fh->tile_info;

		const int sb_shift = seq->use_128x128_superblock ? 5 : 4;
		const int sb_size = sb_shift + 2;
		const int sb_cols = (fh->MiCols + (1 << sb_shift) - 1) >> sb_shift;
		const int sb_rows = (fh->MiRows + (1 << sb_shift) - 1) >> sb_shift;
		const int max_tile_width_sb = MAX_TILE_WIDTH >> sb_size;
		int max_tile_area_sb = MAX_TILE_AREA >> (2 * sb_size);
		const int min_log2_tile_cols = tile_log2(max_tile_width_sb, sb_cols);
		const int max_log2_tile_cols = tile_log2(1, sb_cols < MAX_TILE_COLS ? sb_cols : MAX_TILE_COLS);
		const int max_log2_tile_rows = tile_log2(1, sb_rows < MAX_TILE_ROWS ? sb_rows : MAX_TILE_ROWS);
		const int min_log2_area = tile_log2(max_tile_area_sb, sb_rows * sb_cols);
		const int min_log2_tiles = min_log2_tile_cols > min_log2_area ? min_log2_tile_cols : min_log2_area;

		ti.uniform_tile_spacing_flag = b->f1();

		if (ti.uniform_tile_spacing_flag)
		{
			ti.TileColsLog2 = min_log2_tile_cols;
			while (ti.TileColsLog2 < max_log2_tile_cols && /* increment_tile_cols_log2 */ b->f1())
			{
				ti.TileColsLog2++;
			}

			const int tile_width_sb = (sb_cols + (1 << ti.TileColsLog2) - 1) >> ti.TileColsLog2;
			for (int start_sb = 0; start_sb < sb_cols; start_sb += tile_width_sb)
			{
				if (ti.TileCols == MAX_TILE_COLS)
				{
					return false;
				}
				const int remaining = sb_cols - start_sb;
				ti.MiColStarts[ti.TileCols] = start_sb << sb_shift;
				ti.width_in_sbs_minus_1[ti.TileCols] = (remaining < tile_width_sb ? remaining : tile_width_sb) - 1;
				ti.TileCols++;
			}

			ti.TileRowsLog2 = min_log2_tiles > ti.TileColsLog2 ? min_log2_tiles - ti.TileColsLog2 : 0;
			while (ti.TileRowsLog2 < max_log2_tile_rows && /* increment_tile_rows_log2 */ b->f1())
			{
				ti.TileRowsLog2++;
			}

			const int tile_height_sb = (sb_rows + (1 << ti.TileRowsLog2) - 1) >> ti.TileRowsLog2;
			for (int start_sb = 0; start_sb < sb_rows; start_sb += tile_height_sb)
			{
				if (ti.TileRows == MAX_TILE_ROWS)
				{
					return false;
				}
				const int remaining = sb_rows - start_sb;
				ti.MiRowStarts[ti.TileRows] = start_sb << sb_shift;
				ti.height_in_sbs_minus_1[ti.TileRows] = (remaining < tile_height_sb ? remaining : tile_height_sb) - 1;
				ti.TileRows++;
			}
		}
		else
		{
			int widest_tile_sb = 1;
			for (int start_sb = 0; start_sb < sb_cols; ti.TileCols++)
			{
				if (ti.TileCols == MAX_TILE_COLS)
				{
					return false;
				}
				const int remaining = sb_cols - start_sb;
				const int size_sb = b->ns(remaining < max_tile_width_sb ? remaining : max_tile_width_sb) + 1;
				ti.MiColStarts[ti.TileCols] = start_sb << sb_shift;
				ti.width_in_sbs_minus_1[ti.TileCols] = size_sb - 1;
				widest_tile_sb = size_sb > widest_tile_sb ? size_sb : widest_tile_sb;
				start_sb += size_sb;
			}
			ti.TileColsLog2 = tile_log2(1, ti.TileCols);

			max_tile_area_sb = min_log2_tiles > 0 ? (sb_rows * sb_cols) >> (min_log2_tiles + 1) : sb_rows * sb_cols;
			const int tile_height_sb = max_tile_area_sb / widest_tile_sb;
			const int max_tile_height_sb = tile_height_sb > 1 ? tile_height_sb : 1;

			for (int start_sb = 0; start_sb < sb_rows; ti.TileRows++)
			{
				if (ti.TileRows == MAX_TILE_ROWS)
				{
					return false;
				}
				const int remaining = sb_rows - start_sb;
				const int size_sb = b->ns(remaining < max_tile_height_sb ? remaining : max_tile_height_sb) + 1;
				ti.MiRowStarts[ti.TileRows] = start_sb << sb_shift;
				ti.height_in_sbs_minus_1[ti.TileRows] = size_sb - 1;
				start_sb += size_sb;
			}
			ti.TileRowsLog2 = tile_log2(1, ti.TileRows);
		}

		ti.MiColStarts[ti.TileCols] = fh->MiCols;
		ti.MiRowStarts[ti.TileRows] = fh->MiRows;

		if (ti.TileColsLog2 > 0 || ti.TileRowsLog2 > 0)
		{
			ti.context_update_tile_id = b->f(ti.TileRowsLog2 + ti.TileColsLog2);
			ti.tile_size_bytes_minus_1 = b->f(2);
		}

		return ti.context_update_tile_id < ti.TileCols * ti.TileRows;
	}

	constexpr int read_delta_q(Bitstream* b)
	{
		return /* delta_coded */ b->f1() ? b->su(1 + 6) : 0;
	}

	constexpr void read_quantization_params(FrameHeader* fh, const SequenceHeader* seq, Bitstream* b)
	{
		auto& q = fh->quantization;

		q.base_q_idx = b->f(8);
		q.DeltaQYDc = read_delta_q(b);
		if (!seq->color_config.mono_chrome)
		{
			q.diff_uv_delta = seq->color_config.separate_uv_delta_q ? b->f1() : 0;
			q.DeltaQUDc = read_delta_q(b);
			q.DeltaQUAc = read_delta_q(b);
			q.DeltaQVDc = q.diff_uv_delta ? read_delta_q(b) : q.DeltaQUDc;
			q.DeltaQVAc = q.diff_uv_delta ? read_delta_q(b) : q.DeltaQUAc;
		}
		q.using_qmatrix = b->f1();
		if (q.using_qmatrix)
		{
			q.qm_y = b->f(4);
			q.qm_u = b->f(4);
			q.qm_v = seq->color_config.separate_uv_delta_q ? (int)b->f(4) : q.qm_u;
		}
	}

	constexpr void read_segmentation_params(FrameHeader* fh, const FrameHeader* prev, Bitstream* b)
	{
		const int bits[SEG_LVL_MAX] = { 8, 6, 6, 6, 6, 3, 0, 0 };
		const int is_signed[SEG_LVL_MAX] = { 1, 1, 1, 1, 1, 0, 0, 0 };
		const int limit[SEG_LVL_MAX] = { 255, MAX_LOOP_FILTER, MAX_LOOP_FILTER, MAX_LOOP_FILTER, MAX_LOOP_FILTER, 7, 0, 0 };

		auto& seg = fh->segmentation;

		seg.segmentation_enabled = b->f1();
		if (!seg.segmentation_enabled)
		{
			return;
		}

		seg.segmentation_update_map = 1;
		seg.segmentation_update_data = 1;
		if (prev != nullptr)
		{
			seg.segmentation_update_map = b->f1();
			seg.segmentation_temporal_update = seg.segmentation_update_map ? b->f1() : 0;
			seg.segmentation_update_data = b->f1();
			if (!seg.segmentation_update_data)
			{
				for (int i = 0; i < MAX_SEGMENTS; i++)
				{
					for (int j = 0; j < SEG_LVL_MAX; j++)
					{
						seg.FeatureEnabled[i][j] = prev->segmentation.FeatureEnabled[i][j];
						seg.FeatureData[i][j] = prev->segmentation.FeatureData[i][j];
					}
				}
				return;
			}
		}

		for (int i = 0; i < MAX_SEGMENTS; i++)
		{
			for (int j = 0; j < SEG_LVL_MAX; j++)
			{
				seg.FeatureEnabled[i][j] = b->f1();
				if (seg.FeatureEnabled[i][j])
				{
					const int value = is_signed[j] ? b->su(1 + bits[j]) : (int)b->f(bits[j]);
					seg.FeatureData[i][j] = value < -limit[j] ? -limit[j] : value > limit[j] ? limit[j] : value;
				}
			}
		}
	}

	constexpr void compute_lossless(FrameHeader* fh)
	{
		const auto& q = fh->quantization;

		const bool no_delta = q.DeltaQYDc == 0 && q.DeltaQUAc == 0 && q.DeltaQUDc == 0 && q.DeltaQVAc == 0 && q.DeltaQVDc == 0;

		fh->CodedLossless = 1;
		for (int i = 0; i < MAX_SEGMENTS; i++)
		{
			int qindex = q.base_q_idx;
			if (fh->segmentation.segmentation_enabled && fh->segmentation.FeatureEnabled[i][SEG_LVL_ALT_Q])
			{
				qindex += fh->segmentation.FeatureData[i][SEG_LVL_ALT_Q];
			}
			if (qindex > 0 || !no_delta)
			{
				fh->CodedLossless = 0;
			}
		}
		fh->AllLossless = fh->CodedLossless && fh->FrameWidth == fh->UpscaledWidth;
	}

	constexpr void read_loop_filter_params(FrameHeader* fh, const SequenceHeader* seq, const FrameHeader* prev, Bitstream* b)
	{
		const int default_ref_deltas[TOTAL_REFS_PER_FRAME] = { 1, 0, 0, 0, -1, 0, -1, -1 };

		auto& lf = fh->loop_filter;

		const bool disabled = fh->CodedLossless || fh->allow_intrabc;
		const bool inherit = prev != nullptr && !disabled;

		for (int i = 0; i < TOTAL_REFS_PER_FRAME; i++)
		{
			lf.loop_filter_ref_deltas[i] = inherit ? prev->loop_filter.loop_filter_ref_deltas[i] : default_ref_deltas[i];
		}
		for (int i = 0; i < 2; i++)
		{
			lf.loop_filter_mode_deltas[i] = inherit ? prev->loop_filter.loop_filter_mode_deltas[i] : 0;
		}

		if (disabled)
		{
			return;
		}

		lf.loop_filter_level[0] = b->f(6);
		lf.loop_filter_level[1] = b->f(6);
		if (!seq->color_config.mono_chrome && (lf.loop_filter_level[0] || lf.loop_filter_level[1]))
		{
			lf.loop_filter_level[2] = b->f(6);
			lf.loop_filter_level[3] = b->f(6);
		}
		lf.loop_filter_sharpness = b->f(3);
		lf.loop_filter_delta_enabled = b->f1();
		if (lf.loop_filter_delta_enabled)
		{
			lf.loop_filter_delta_update = b->f1();
		}
		if (lf.loop_filter_delta_update)
		{
			for (int i = 0; i < TOTAL_REFS_PER_FRAME; i++)
			{
				lf.update_ref_delta[i] = b->f1();
				if (lf.update_ref_delta[i])
				{
					lf.loop_filter_ref_deltas[i] = b->su(1 + 6);
				}
			}
			for (int i = 0; i < 2; i++)
			{
				lf.update_mode_delta[i] = b->f1();
				if (lf.update_mode_delta[i])
				{
					lf.loop_filter_mode_deltas[i] = b->su(1 + 6);
				}
			}
		}
	}

	constexpr void read_cdef_params(FrameHeader* fh, const SequenceHeader* seq, Bitstream* b)
	{
		if (fh->CodedLossless || fh->allow_intrabc || !seq->enable_cdef)
		{
			return;
		}

		auto& cdef = fh->cdef;

		cdef.cdef_damping_minus_3 = b->f(2);
		cdef.cdef_bits = b->f(2);
		for (int i = 0; i < (1 << cdef.cdef_bits); i++)
		{
			cdef.cdef_y_pri_strength[i] = b->f(4);
			cdef.cdef_y_sec_strength[i] = b->f(2);
			if (!seq->color_config.mono_chrome)
			{
				cdef.cdef_uv_pri_strength[i] = b->f(4);
				cdef.cdef_uv_sec_strength[i] = b->f(2);
			}
		}
	}

	constexpr void read_lr_params(FrameHeader* fh, const SequenceHeader* seq, Bitstream* b)
	{
		if (fh->AllLossless || fh->allow_intrabc || !seq->enable_restoration)
		{
			return;
		}

		const RESTORATION_TYPE remap[] = { RESTORATION_TYPE_NONE, RESTORATION_TYPE_SWITCHABLE, RESTORATION_TYPE_WIENER, RESTORATION_TYPE_SGRPROJ };

		auto& lr = fh->loop_restoration;

		bool uses_chroma_lr = false;
		for (int i = 0; i < (seq->color_config.mono_chrome ? 1 : 3); i++)
		{
			lr.FrameRestorationType[i] = remap[/* lr_type */ b->f(2)];
			if (lr.FrameRestorationType[i] != RESTORATION_TYPE_NONE)
			{
				lr.UsesLr = 1;
				uses_chroma_lr |= i > 0;
			}
		}
		if (lr.UsesLr)
		{
			lr.lr_unit_shift = b->f1();
			if (seq->use_128x128_superblock)
			{
				lr.lr_unit_shift++;
			}
			else if (lr.lr_unit_shift)
			{
				lr.lr_unit_shift += /* lr_unit_extra_shift */ b->f1();
			}
			if (seq->color_config.subsampling_x && seq->color_config.subsampling_y && uses_chroma_lr)
			{
				lr.lr_uv_shift = b->f1();
			}
		}
	}

	constexpr void read_skip_mode_params(FrameHeader* fh, const SequenceHeader* seq, const References* refs, Bitstream* b)
	{
		if (fh->FrameIsIntra || !fh->reference_select || !seq->enable_order_hint)
		{
			return;
		}

		int forward_idx = -1, forward_hint = 0;
		int backward_idx = -1, backward_hint = 0;
		int second_idx = -1, second_hint = 0;

		for (int i = 0; i < REFS_PER_FRAME; i++)
		{
			const int hint = refs->order_hint[fh->ref_frame_idx[i]];
			const int dist = get_relative_dist(seq, hint, fh->order_hint);
			if (dist < 0 && (forward_idx < 0 || get_relative_dist(seq, hint, forward_hint) > 0))
			{
				forward_idx = i;
				forward_hint = hint;
			}
			else if (dist > 0 && (backward_idx < 0 || get_relative_dist(seq, hint, backward_hint) < 0))
			{
				backward_idx = i;
				backward_hint = hint;
			}
		}

		if (forward_idx < 0)
		{
			return;
		}

		if (backward_idx >= 0)
		{
			second_idx = backward_idx;
		}
		else
		{
			for (int i = 0; i < REFS_PER_FRAME; i++)
			{
				const int hint = refs->order_hint[fh->ref_frame_idx[i]];
				if (get_relative_dist(seq, hint, forward_hint) < 0
					&& (second_idx < 0 || get_relative_dist(seq, hint, second_hint) > 0))
				{
					second_idx = i;
					second_hint = hint;
				}
			}
		}

		if (second_idx < 0)
		{
			return;
		}

		fh->SkipModeFrame[0] = REF_FRAME_LAST + (forward_idx < second_idx ? forward_idx : second_idx);
		fh->SkipModeFrame[1] = REF_FRAME_LAST + (forward_idx < second_idx ? second_idx : forward_idx);
		fh->skip_mode_present = b->f1();
	}

	constexpr int inverse_recenter(int r, int v)
	{
		if (v > 2 * r)
		{
			return v;
		}
		return (v & 1) ? r - ((v + 1) >> 1) : r + (v >> 1);
	}

	constexpr int decode_subexp(int num_syms, Bitstream* b)
	{
		int i = 0;
		int mk = 0;
		while (true)
		{
			const int b2 = i ? 3 + i - 1 : 3;
			const int a = 1 << b2;
			if (num_syms <= mk + 3 * a)
			{
				return /* subexp_final_bits */ b->ns(num_syms - mk) + mk;
			}
			if (!/* subexp_more_bits */ b->f1())
			{
				return /* subexp_bits */ (int)b->f(b2) + mk;
			}
			i++;
			mk += a;
		}
	}

	constexpr int decode_signed_subexp_with_ref(int low, int high, int r, Bitstream* b)
	{
		const int mx = high - low;
		const int v = decode_subexp(mx, b);
		r -= low;
		return ((r << 1) <= mx ? inverse_recenter(r, v) : mx - 1 - inverse_recenter(mx - 1 - r, v)) + low;
	}

	constexpr int default_gm_param(int idx)
	{
		return (idx % 3) == 2 ? 1 << WARPEDMODEL_PREC_BITS : 0;
	}

	constexpr void read_global_param(FrameHeader* fh, const FrameHeader* prev, int type, int ref, int idx, Bitstream* b)
	{
		int abs_bits = GM_ABS_ALPHA_BITS;
		int prec_bits = GM_ALPHA_PREC_BITS;
		if (idx < 2)
		{
			const int low_precision = fh->allow_high_precision_mv ? 0 : 1;
			abs_bits = type == WARP_MODEL_TRANSLATION ? GM_ABS_TRANS_ONLY_BITS - low_precision : GM_ABS_TRANS_BITS;
			prec_bits = type == WARP_MODEL_TRANSLATION ? GM_TRANS_ONLY_PREC_BITS - low_precision : GM_TRANS_PREC_BITS;
		}

		const int prec_diff = WARPEDMODEL_PREC_BITS - prec_bits;
		const int round = default_gm_param(idx);
		const int sub = (idx % 3) == 2 ? 1 << prec_bits : 0;
		const int mx = 1 << abs_bits;
		const int prev_param = prev != nullptr ? prev->gm_params[ref][idx] : default_gm_param(idx);
		const int r = (prev_param >> prec_diff) - sub;

		fh->gm_params[ref][idx] = decode_signed_subexp_with_ref(-mx, mx + 1, r, b) * (1 << prec_diff) + round;
	}

	constexpr void read_global_motion_params(FrameHeader* fh, const FrameHeader* prev, Bitstream* b)
	{
		for (int ref = 0; ref < TOTAL_REFS_PER_FRAME; ref++)
		{
			fh->GmType[ref] = WARP_MODEL_IDENTITY;
			for (int i = 0; i < 6; i++)
			{
				fh->gm_params[ref][i] = default_gm_param(i);
			}
		}

		if (fh->FrameIsIntra)
		{
			return;
		}

		for (int ref = REF_FRAME_LAST; ref <= REF_FRAME_ALTREF; ref++)
		{
			int type = WARP_MODEL_IDENTITY;
			if (/* is_global */ b->f1())
			{
				if (/* is_rot_zoom */ b->f1())
				{
					type = WARP_MODEL_ROTZOOM;
				}
				else
				{
					type = /* is_translation */ b->f1() ? WARP_MODEL_TRANSLATION : WARP_MODEL_AFFINE;
				}
			}
			fh->GmType[ref] = type;

			if (type >= WARP_MODEL_ROTZOOM)
			{
				read_global_param(fh, prev, type, ref, 2, b);
				read_global_param(fh, prev, type, ref, 3, b);
				if (type == WARP_MODEL_AFFINE)
				{
					read_global_param(fh, prev, type, ref, 4, b);
					read_global_param(fh, prev, type, ref, 5, b);
				}
				else
				{
					fh->gm_params[ref][4] = -fh->gm_params[ref][3];
					fh->gm_params[ref][5] = fh->gm_params[ref][2];
				}
			}
			if (type >= WARP_MODEL_TRANSLATION)
			{
				read_global_param(fh, prev, type, ref, 0, b);
				read_global_param(fh, prev, type, ref, 1, b);
			}
		}
	}

	// returns true if valid film grain params were read, false otherwise
	constexpr bool read_film_grain_params(FrameHeader* fh, const SequenceHeader* seq, const References* refs, Bitstream* b)
	{
		if (!seq->film_grain_params_present || (!fh->show_frame && !fh->showable_frame))
		{
			return true;
		}

		FilmGrainParams& fg = fh->film_grain;

		fg.apply_grain = b->f1();
		if (!fg.apply_grain)
		{
			return true;
		}

		fg.grain_seed = b->f(16);
		fg.update_grain = fh->frame_type == FRAME_TYPE_INTER ? b->f1() : 1;
		if (!fg.update_grain)
		{
			const int ref_idx = b->f(3);
			const int grain_seed = fg.grain_seed;
			bool found = false;
			for (int i = 0; i < REFS_PER_FRAME; i++)
			{
				found |= fh->ref_frame_idx[i] == ref_idx;
			}
			if (!found)
			{
				return false;
			}
			fg = refs->frame[ref_idx].film_grain;
			fg.grain_seed = grain_seed;
			fg.update_grain = 0;
			fg.film_grain_params_ref_idx = ref_idx;
			return true;
		}

		const auto& cc = seq->color_config;

		fg.num_y_points = b->f(4);
		if (fg.num_y_points > MAX_NUM_Y_POINTS)
		{
			return false;
		}
		for (int i = 0; i < fg.num_y_points; i++)
		{
			fg.point_y_value[i] = b->f(8);
			fg.point_y_scaling[i] = b->f(8);
		}

		fg.chroma_scaling_from_luma = cc.mono_chrome ? 0 : b->f1();
		if (!cc.mono_chrome && !fg.chroma_scaling_from_luma && !(cc.subsampling_x && cc.subsampling_y && fg.num_y_points == 0))
		{
			fg.num_cb_points = b->f(4);
			if (fg.num_cb_points > MAX_NUM_UV_POINTS)
			{
				return false;
			}
			for (int i = 0; i < fg.num_cb_points; i++)
			{
				fg.point_cb_value[i] = b->f(8);
				fg.point_cb_scaling[i] = b->f(8);
			}
			fg.num_cr_points = b->f(4);
			if (fg.num_cr_points > MAX_NUM_UV_POINTS)
			{
				return false;
			}
			for (int i = 0; i < fg.num_cr_points; i++)
			{
				fg.point_cr_value[i] = b->f(8);
				fg.point_cr_scaling[i] = b->f(8);
			}
		}

		fg.grain_scaling_minus_8 = b->f(2);
		fg.ar_coeff_lag = b->f(2);
		const int num_pos_luma = 2 * fg.ar_coeff_lag * (fg.ar_coeff_lag + 1);
		const int num_pos_chroma = fg.num_y_points ? num_pos_luma + 1 : num_pos_luma;
		if (fg.num_y_points)
		{
			for (int i = 0; i < num_pos_luma; i++)
			{
				fg.ar_coeffs_y_plus_128[i] = b->f(8);
			}
		}
		if (fg.chroma_scaling_from_luma || fg.num_cb_points)
		{
			for (int i = 0; i < num_pos_chroma; i++)
			{
				fg.ar_coeffs_cb_plus_128[i] = b->f(8);
			}
		}
		if (fg.chroma_scaling_from_luma || fg.num_cr_points)
		{
			for (int i = 0; i < num_pos_chroma; i++)
			{
				fg.ar_coeffs_cr_plus_128[i] = b->f(8);
			}
		}
		fg.ar_coeff_shift_minus_6 = b->f(2);
		fg.grain_scale_shift = b->f(2);
		if (fg.num_cb_points)
		{
			fg.cb_mult = b->f(8);
			fg.cb_luma_mult = b->f(8);
			fg.cb_offset = b->f(9);
		}
		if (fg.num_cr_points)
		{
			fg.cr_mult = b->f(8);
			fg.cr_luma_mult = b->f(8);
			fg.cr_offset = b->f(9);
		}
		fg.overlap_flag = b->f1();
		fg.clip_to_restricted_range = b->f1();

		return true;
	}

	constexpr bool is_reference_usable(const FrameHeader* fh, const SequenceHeader* seq, const References* refs, int i)
	{
		const int idx = fh->ref_frame_idx[i];
		return refs->valid[idx]
			&& (!seq->frame_id_numbers_present_flag || refs->frame[idx].current_frame_id == fh->expectedFrameId[i])
			;
	}

	constexpr bool is_reference_size_valid(const FrameHeader* fh, const FrameHeader* ref)
	{
		return 2 * fh->FrameWidth >= ref->UpscaledWidth
			&& 2 * fh->FrameHeight >= ref->FrameHeight
			&& fh->FrameWidth <= 16 * ref->UpscaledWidth
			&& fh->FrameHeight <= 16 * ref->FrameHeight
			;
	}

	// returns true if a valid frame header that only depends on valid references was read, false otherwise
	constexpr bool read_frame_header(FrameHeader* fh, const SequenceHeader* seq, References* refs, const OBUHeader* obu, Bitstream* b)
	{
		*fh = {};

		const int id_len = seq->additional_frame_id_length_minus_1 + seq->delta_frame_id_length_minus_2 + 3;
		const int all_frames = (1 << NUM_REF_FRAMES) - 1;
		const bool has_presentation_time = seq->decoder_model_info_present_flag && !seq->timing_info.equal_picture_interval;

		if (seq->reduced_still_picture_header)
		{
			fh->frame_type = FRAME_TYPE_KEY;
			fh->show_frame = 1;
			fh->error_resilient_mode = 1;
		}
		else
		{
			fh->show_existing_frame = b->f1();
			if (fh->show_existing_frame)
			{
				const int idx = b->f(3);
				if (has_presentation_time)
				{
					/* frame_presentation_time */ b->f(seq->decoder_model_info.frame_presentation_time_length_minus_1 + 1);
				}
				const int display_frame_id = seq->frame_id_numbers_present_flag ? b->f(id_len) : 0;

				if (b->overrun
					|| !refs->valid[idx]
					|| !refs->frame[idx].showable_frame
					|| refs->frame[idx].current_frame_id != display_frame_id)
				{
					return false;
				}

				*fh = refs->frame[idx];
				fh->show_existing_frame = 1;
				fh->frame_to_show_map_idx = idx;
				fh->refresh_frame_flags = fh->frame_type == FRAME_TYPE_KEY ? all_frames : 0;
				return true;
			}

			fh->frame_type = b->f(2);
			fh->show_frame = b->f1();
			if (fh->show_frame && has_presentation_time)
			{
				/* frame_presentation_time */ b->f(seq->decoder_model_info.frame_presentation_time_length_minus_1 + 1);
			}
			fh->showable_frame = fh->show_frame ? fh->frame_type != FRAME_TYPE_KEY : b->f1();
			if (fh->frame_type == FRAME_TYPE_SWITCH || (fh->frame_type == FRAME_TYPE_KEY && fh->show_frame))
			{
				fh->error_resilient_mode = 1;
			}
			else
			{
				fh->error_resilient_mode = b->f1();
			}
		}

		fh->FrameIsIntra = fh->frame_type == FRAME_TYPE_KEY || fh->frame_type == FRAME_TYPE_INTRA_ONLY;

		if (fh->frame_type == FRAME_TYPE_KEY && fh->show_frame)
		{
			for (int i = 0; i < NUM_REF_FRAMES; i++)
			{
				refs->valid[i] = 0;
				refs->order_hint[i] = 0;
			}
		}

		fh->disable_cdf_update = b->f1();
		fh->allow_screen_content_tools = seq->seq_force_screen_content_tools;
		if (seq->seq_force_screen_content_tools == SELECT_SCREEN_CONTENT_TOOLS)
		{
			fh->allow_screen_content_tools = b->f1();
		}
		if (fh->allow_screen_content_tools)
		{
			fh->force_integer_mv = seq->seq_force_integer_mv;
			if (seq->seq_force_integer_mv == SELECT_INTEGER_MV)
			{
				fh->force_integer_mv = b->f1();
			}
		}
		if (fh->FrameIsIntra)
		{
			fh->force_integer_mv = 1;
		}

		if (seq->frame_id_numbers_present_flag)
		{
			fh->current_frame_id = b->f(id_len);
			const int diff_len = seq->delta_frame_id_length_minus_2 + 2;
			for (int i = 0; i < NUM_REF_FRAMES; i++)
			{
				const int ref_id = refs->frame[i].current_frame_id;
				if (fh->current_frame_id > (1 << diff_len))
				{
					if (ref_id > fh->current_frame_id || ref_id < fh->current_frame_id - (1 << diff_len))
					{
						refs->valid[i] = 0;
					}
				}
				else if (ref_id > fh->current_frame_id && ref_id < (1 << id_len) + fh->current_frame_id - (1 << diff_len))
				{
					refs->valid[i] = 0;
				}
			}
		}

		if (fh->frame_type == FRAME_TYPE_SWITCH)
		{
			fh->frame_size_override_flag = 1;
		}
		else if (!seq->reduced_still_picture_header)
		{
			fh->frame_size_override_flag = b->f1();
		}

		fh->order_hint = b->f(seq->OrderHintBits);
		fh->primary_ref_frame = PRIMARY_REF_NONE;
		if (!fh->FrameIsIntra && !fh->error_resilient_mode)
		{
			fh->primary_ref_frame = b->f(3);
		}

		if (seq->decoder_model_info_present_flag)
		{
			fh->buffer_removal_time_present_flag = b->f1();
			if (fh->buffer_removal_time_present_flag)
			{
				for (int i = 0; i <= seq->operating_points_cnt_minus_1; i++)
				{
					const int idc = seq->operating_point_idc[i];
					if (seq->decoder_model_present_for_this_op[i]
						&& (idc == 0 || (((idc >> obu->temporal_id) & 1) && ((idc >> (obu->spatial_id + 8)) & 1))))
					{
						/* buffer_removal_time */ b->f(seq->decoder_model_info.buffer_removal_time_length_minus_1 + 1);
					}
				}
			}
		}

		fh->refresh_frame_flags = all_frames;
		if (fh->frame_type != FRAME_TYPE_SWITCH && !(fh->frame_type == FRAME_TYPE_KEY && fh->show_frame))
		{
			fh->refresh_frame_flags = b->f(8);
		}

		if (fh->frame_type == FRAME_TYPE_INTRA_ONLY && fh->refresh_frame_flags == all_frames)
		{
			return false;
		}

		if ((!fh->FrameIsIntra || fh->refresh_frame_flags != all_frames)
			&& fh->error_resilient_mode && seq->enable_order_hint)
		{
			for (int i = 0; i < NUM_REF_FRAMES; i++)
			{
				const int ref_order_hint = b->f(seq->OrderHintBits);
				if (ref_order_hint != refs->order_hint[i])
				{
					refs->valid[i] = 0;
					refs->order_hint[i] = ref_order_hint;
				}
			}
		}

		if (fh->FrameIsIntra)
		{
			read_frame_size(fh, seq, b);
			if (fh->allow_screen_content_tools && fh->UpscaledWidth == fh->FrameWidth)
			{
				fh->allow_intrabc = b->f1();
			}
		}
		else
		{
			fh->frame_refs_short_signaling = seq->enable_order_hint ? b->f1() : 0;
			if (fh->frame_refs_short_signaling)
			{
				const int last_frame_idx = b->f(3);
				const int gold_frame_idx = b->f(3);
				set_frame_refs(fh, seq, refs, last_frame_idx, gold_frame_idx);
			}
			for (int i = 0; i < REFS_PER_FRAME; i++)
			{
				if (!fh->frame_refs_short_signaling)
				{
					fh->ref_frame_idx[i] = b->f(3);
				}
				if (seq->frame_id_numbers_present_flag)
				{
					const int delta_frame_id = (int)b->f(seq->delta_frame_id_length_minus_2 + 2) + 1;
					fh->expectedFrameId[i] = (fh->current_frame_id + (1 << id_len) - delta_frame_id) % (1 << id_len);
				}
				if (!is_reference_usable(fh, seq, refs, i))
				{
					return false;
				}
			}

			if (fh->frame_size_override_flag && !fh->error_resilient_mode)
			{
				read_frame_size_with_refs(fh, seq, refs, b);
			}
			else
			{
				read_frame_size(fh, seq, b);
			}

			for (int i = 0; i < REFS_PER_FRAME; i++)
			{
				if (!is_reference_size_valid(fh, &refs->frame[fh->ref_frame_idx[i]]))
				{
					return false;
				}
			}

			fh->allow_high_precision_mv = fh->force_integer_mv ? 0 : b->f1();
			fh->is_filter_switchable = b->f1();
			fh->interpolation_filter = INTERPOLATION_FILTER_SWITCHABLE;
			if (!fh->is_filter_switchable)
			{
				fh->interpolation_filter = b->f(2);
			}
			fh->is_motion_mode_switchable = b->f1();
			fh->use_ref_frame_mvs = fh->error_resilient_mode || !seq->enable_ref_frame_mvs ? 0 : b->f1();

			for (int i = 0; i < REFS_PER_FRAME; i++)
			{
				const int hint = refs->order_hint[fh->ref_frame_idx[i]];
				fh->OrderHints[REF_FRAME_LAST + i] = hint;
				fh->RefFrameSignBias[REF_FRAME_LAST + i] = get_relative_dist(seq, hint, fh->order_hint) > 0;
			}
		}

		if (fh->UpscaledWidth > seq->max_frame_width_minus_1 + 1
			|| fh->FrameHeight > seq->max_frame_height_minus_1 + 1)
		{
			return false;
		}

		fh->disable_frame_end_update_cdf = 1;
		if (!seq->reduced_still_picture_header && !fh->disable_cdf_update)
		{
			fh->disable_frame_end_update_cdf = b->f1();
		}

		const FrameHeader* prev = nullptr;
		if (fh->primary_ref_frame != PRIMARY_REF_NONE)
		{
			prev = &refs->frame[fh->ref_frame_idx[fh->primary_ref_frame]];
		}

		if (!read_tile_info(fh, seq, b))
		{
			return false;
		}

		read_quantization_params(fh, seq, b);
		read_segmentation_params(fh, prev, b);

		fh->delta_q_present = fh->quantization.base_q_idx > 0 ? b->f1() : 0;
		fh->delta_q_res = fh->delta_q_present ? b->f(2) : 0;
		if (fh->delta_q_present && !fh->allow_intrabc)
		{
			fh->delta_lf_present = b->f1();
			if (fh->delta_lf_present)
			{
				fh->delta_lf_res = b->f(2);
				fh->delta_lf_multi = b->f1();
			}
		}

		compute_lossless(fh);
		read_loop_filter_params(fh, seq, prev, b);
		read_cdef_params(fh, seq, b);
		read_lr_params(fh, seq, b);

		if (!fh->CodedLossless)
		{
			fh->TxMode = /* tx_mode_select */ b->f1() ? TX_MODE_SELECT : TX_MODE_LARGEST;
		}

		fh->reference_select = fh->FrameIsIntra ? 0 : b->f1();
		read_skip_mode_params(fh, seq, refs, b);
		fh->allow_warped_motion = fh->FrameIsIntra || fh->error_resilient_mode || !seq->enable_warped_motion ? 0 : b->f1();
		fh->reduced_tx_set = b->f1();
		read_global_motion_params(fh, prev, b);

		if (!read_film_grain_params(fh, seq, refs, b))
		{
			return false;
		}

		return !b->overrun;
	}

	// returns true if a valid tile group was read, false otherwise
	// tiles is indexed by tile number, only entries from tg_start to tg_end are written
	constexpr bool read_tile_group(TileGroup* tg, Tile* tiles, int max_tiles, const FrameHeader* fh, Bitstream* b)
	{
		const TileInfo& ti = fh->tile_info;
		const int num_tiles = ti.TileCols * ti.TileRows;

		if (num_tiles > max_tiles)
		{
			return false;
		}

		tg->tg_start = 0;
		tg->tg_end = num_tiles - 1;
		if (num_tiles > 1 && /* tile_start_and_end_present_flag */ b->f1())
		{
			const int tile_bits = ti.TileColsLog2 + ti.TileRowsLog2;
			tg->tg_start = b->f(tile_bits);
			tg->tg_end = b->f(tile_bits);
			if (tg->tg_start > tg->tg_end || tg->tg_end >= num_tiles)
			{
				return false;
			}
		}
		b->byte_alignment();

		for (int i = tg->tg_start; i <= tg->tg_end; i++)
		{
			unsigned long long size = (unsigned long long)(b->end - b->p);
			if (i != tg->tg_end)
			{
				size = (unsigned long long)b->le(ti.tile_size_bytes_minus_1 + 1) + 1;
			}
			if (size == 0 || size > (unsigned long long)(b->end - b->p))
			{
				return false;
			}
			tiles[i].offset = (unsigned)b->byte_offset();
			tiles[i].size = (unsigned)size;
			b->p += size;
		}

		return !b->overrun;
	}

	// call it once all tiles of the frame are extracted, or right after the frame header is read when show_existing_frame is set
	constexpr void update_references(References* refs, const FrameHeader* fh)
	{
		for (int i = 0; i < NUM_REF_FRAMES; i++)
		{
			if ((fh->refresh_frame_flags >> i) & 1)
			{
				refs->valid[i] = 1;
				refs->order_hint[i] = fh->order_hint;
				refs->frame[i] = *fh;
				refs->frame[i].show_existing_frame = 0;
			}
		}
	}

	// call it instead of update_references when the frame can't be decoded
	constexpr void invalidate_references(References* refs, const FrameHeader* fh)
	{
		for (int i = 0; i < NUM_REF_FRAMES; i++)
		{
			if ((fh->refresh_frame_flags >> i) & 1)
			{
				refs->valid[i] = 0;
				refs->order_hint[i] = fh->order_hint;
			}
		}
	}

	constexpr long long round2signed(long long x, int n)
	{
		const long long offset = n == 0 ? 0 : 1ll << (n - 1);
		return x < 0 ? -((-x + offset) >> n) : (x + offset) >> n;
	}

	constexpr int clip_int16(long long x)
	{
		return x < -32768 ? -32768 : x > 32767 ? 32767 : (int)x;
	}

	// returns true if warp params represent a valid pair of shears, false otherwise
	constexpr bool is_warp_valid(const int params[6])
	{
		if (params[2] <= 0)
		{
			return false;
		}

		int n = 0;
		while ((params[2] >> (n + 1)) != 0)
		{
			n++;
		}
		const int e = params[2] - (1 << n);
		const int f = n > DIV_LUT_BITS ? (int)round2signed(e, n - DIV_LUT_BITS) : e << (DIV_LUT_BITS - n);
		const int d = (1 << DIV_LUT_BITS) + f;
		const long long div_factor = ((1 << (DIV_LUT_BITS + DIV_LUT_PREC_BITS)) + d / 2) / d;
		const int div_shift = n + DIV_LUT_PREC_BITS;

		const long long v = (long long)params[4] * (1 << WARPEDMODEL_PREC_BITS);
		const long long w = (long long)params[3] * params[4];

		const int shear[4] =
		{
			clip_int16((long long)params[2] - (1 << WARPEDMODEL_PREC_BITS)),
			clip_int16(params[3]),
			clip_int16(round2signed(v * div_factor, div_shift)),
			clip_int16(params[5] - round2signed(w * div_factor, div_shift) - (1 << WARPEDMODEL_PREC_BITS)),
		};

		long long magnitude[4] = {};
		for (int i = 0; i < 4; i++)
		{
			const long long reduced = round2signed(shear[i], WARP_PARAM_REDUCE_BITS) * (1 << WARP_PARAM_REDUCE_BITS);
			magnitude[i] = reduced < 0 ? -reduced : reduced;
		}

		return 4 * magnitude[0] + 7 * magnitude[1] < (1 << WARPEDMODEL_PREC_BITS)
			&& 4 * magnitude[2] + 4 * magnitude[3] < (1 << WARPEDMODEL_PREC_BITS)
			;
	}

}

#endif // AV1_H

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
