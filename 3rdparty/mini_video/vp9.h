// Minimal cross-platform VP9 video parser utility created by Branimir Karadzic for bgfx: https://github.com/bkaradzic/bgfx
//	This is not using any includes or memory allocations
//	Based on the VP9 Bitstream & Decoding Process Specification, version 0.7
//
// What this library does:
//	- extract descriptor structures from a VP9 bitstream
//		- Superframe index (offset and size of every frame)
//		- Uncompressed frame headers
//	- track the state frame headers inherit from the previous frames
//
// What this library doesn't do:
//	- read from WebM or MP4 file
//	- read the compressed header
//	- manage the decoded picture buffer
//	- decode video
//	- encode video
//	- display video
//
// How to use:
// 1) Read the superframe, data must be everything the container stores for one time stamp:
//	Superframe sf;
//	read_superframe(&sf, data, size);
//
// 2) Create a bitstream to consume every frame of the superframe:
//	Bitstream bs;
//	bs.init(data + sf.offset[i], sf.size[i]);
//
// 3) Read the frame header:
//	FrameHeader fh;
//	read_frame_header(&fh, &refs, &bs);
//
// 4) Update the reference frames. References must be zeroed ahead of the first frame, and persist for the whole stream:
//	update_references(&refs, &fh);
//
// 5) repeat until you have extracted all that you require or the data ends
//
//	MIT License (see the end of this file)

#ifndef VP9_H
#define VP9_H

namespace vp9 {

	enum LIMIT
	{
		REFS_PER_FRAME = 3,
		MAX_REF_FRAMES = 4,
		NUM_REF_FRAMES = 8,
		LOOP_FILTER_ADJUSTMENTS = 2,
		MAX_SEGMENTS = 8,
		SEG_LVL_MAX = 4,
		MAX_SEGMENTATION_TREE_PROBS = 7,
		MAX_SEGMENTATION_PRED_PROBS = 3,
		MAX_FRAMES_IN_SUPERFRAME = 8,
		MIN_TILE_WIDTH_B64 = 4,
		MAX_TILE_WIDTH_B64 = 64,
		MAX_TILE_COLS_LOG2 = 6,
	};

	enum CONSTANT
	{
		FRAME_MARKER = 2,
		FRAME_SYNC_CODE = 0x498342,
		SUPERFRAME_MARKER = 6,
		MAX_PROB = 255,
	};

	enum PROFILE
	{
		PROFILE_0 = 0,	// 8-bit 4:2:0
		PROFILE_1 = 1,	// 8-bit 4:2:2, 4:4:0, 4:4:4
		PROFILE_2 = 2,	// 10 or 12-bit 4:2:0
		PROFILE_3 = 3,	// 10 or 12-bit 4:2:2, 4:4:0, 4:4:4
	};

	enum FRAME_TYPE
	{
		FRAME_TYPE_KEY = 0,
		FRAME_TYPE_NON_KEY = 1,
	};

	enum REF_FRAME
	{
		REF_FRAME_INTRA = 0,
		REF_FRAME_LAST = 1,
		REF_FRAME_GOLDEN = 2,
		REF_FRAME_ALTREF = 3,
	};

	enum INTERPOLATION_FILTER
	{
		INTERPOLATION_FILTER_EIGHTTAP = 0,
		INTERPOLATION_FILTER_EIGHTTAP_SMOOTH = 1,
		INTERPOLATION_FILTER_EIGHTTAP_SHARP = 2,
		INTERPOLATION_FILTER_BILINEAR = 3,
		INTERPOLATION_FILTER_SWITCHABLE = 4,
	};

	enum COLOR_SPACE
	{
		COLOR_SPACE_UNKNOWN = 0,
		COLOR_SPACE_BT_601 = 1,
		COLOR_SPACE_BT_709 = 2,
		COLOR_SPACE_SMPTE_170 = 3,
		COLOR_SPACE_SMPTE_240 = 4,
		COLOR_SPACE_BT_2020 = 5,
		COLOR_SPACE_RESERVED = 6,
		COLOR_SPACE_RGB = 7,
	};

	// offsets are relative to the start of the data the superframe was read from
	struct Superframe
	{
		int num_frames;
		unsigned offset[MAX_FRAMES_IN_SUPERFRAME];
		unsigned size[MAX_FRAMES_IN_SUPERFRAME];
	};

	struct ColorConfig
	{
		int BitDepth;
		int color_space;
		int color_range;
		int subsampling_x;
		int subsampling_y;
	};

	struct FrameHeader
	{
		int Profile;
		int show_existing_frame;
		int frame_to_show_map_idx;
		int frame_type;
		int show_frame;
		int error_resilient_mode;
		int intra_only;
		int reset_frame_context;
		int refresh_frame_flags;
		int ref_frame_idx[REFS_PER_FRAME];
		int ref_frame_sign_bias[MAX_REF_FRAMES];
		int allow_high_precision_mv;
		int interpolation_filter;
		int refresh_frame_context;
		int frame_parallel_decoding_mode;
		int frame_context_idx;
		int tile_cols_log2;
		int tile_rows_log2;
		int header_size_in_bytes;	// size of the compressed header

		int FrameIsIntra;
		int FrameWidth;
		int FrameHeight;
		int RenderWidth;
		int RenderHeight;
		int UsePrevFrameMvs;
		int FrameContextsValid;	// bit for every frame context that has probabilities saved after this frame

		ColorConfig color_config;

		struct
		{
			int loop_filter_level;
			int loop_filter_sharpness;
			int loop_filter_delta_enabled;
			int loop_filter_delta_update;
			int update_ref_delta[MAX_REF_FRAMES];
			int loop_filter_ref_deltas[MAX_REF_FRAMES];
			int update_mode_delta[LOOP_FILTER_ADJUSTMENTS];
			int loop_filter_mode_deltas[LOOP_FILTER_ADJUSTMENTS];
		} loop_filter;

		struct
		{
			int base_q_idx;
			int delta_q_y_dc;
			int delta_q_uv_dc;
			int delta_q_uv_ac;
		} quantization;

		struct
		{
			int segmentation_enabled;
			int segmentation_update_map;
			int segmentation_tree_probs[MAX_SEGMENTATION_TREE_PROBS];
			int segmentation_pred_prob[MAX_SEGMENTATION_PRED_PROBS];
			int segmentation_temporal_update;
			int segmentation_update_data;
			int segmentation_abs_or_delta_update;
			int FeatureEnabled[MAX_SEGMENTS][SEG_LVL_MAX];
			int FeatureData[MAX_SEGMENTS][SEG_LVL_MAX];
		} segmentation;

		unsigned uncompressed_header_size;	// including the trailing bits
	};

	// Sizes and formats of the frames in the reference slots, and the state frame headers inherit
	struct References
	{
		int valid[NUM_REF_FRAMES];
		int FrameWidth[NUM_REF_FRAMES];
		int FrameHeight[NUM_REF_FRAMES];
		ColorConfig color_config[NUM_REF_FRAMES];

		int has_prev;
		FrameHeader prev;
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
		constexpr int s(int n)
		{
			const int value = (int)f(n);
			return f1() ? -value : value;
		}
		constexpr void trailing_bits()
		{
			while (!byte_aligned())
			{
				f1();
			}
		}
	};

	// returns true if the data holds at least one frame, false otherwise
	constexpr bool read_superframe(Superframe* sf, const unsigned char* data, unsigned size)
	{
		*sf = {};

		if (size == 0)
		{
			return false;
		}

		const unsigned marker = data[size - 1];

		if ((marker >> 5) == SUPERFRAME_MARKER)
		{
			const unsigned frame_size_bytes = ((marker >> 3) & 3) + 1;
			const unsigned num_frames = (marker & 7) + 1;
			const unsigned index_size = 2 + frame_size_bytes * num_frames;

			if (size < index_size
			||	data[size - index_size] != marker)
			{
				return false;
			}

			const unsigned char* p = &data[size - index_size + 1];
			const unsigned data_size = size - index_size;
			unsigned offset = 0;

			for (unsigned i = 0; i < num_frames; i++)
			{
				unsigned frame_size = 0;
				for (unsigned j = 0; j < frame_size_bytes; j++)
				{
					frame_size |= (unsigned)(*p++) << (j * 8);
				}

				if (frame_size > data_size - offset)
				{
					break;
				}

				if (frame_size != 0)
				{
					sf->offset[sf->num_frames] = offset;
					sf->size[sf->num_frames] = frame_size;
					sf->num_frames++;
				}

				offset += frame_size;
			}

			return sf->num_frames != 0;
		}

		sf->num_frames = 1;
		sf->size[0] = size;
		return true;
	}

	constexpr bool read_color_config(FrameHeader* fh, Bitstream* b)
	{
		ColorConfig& cc = fh->color_config;
		const bool high = fh->Profile == PROFILE_1 || fh->Profile == PROFILE_3;

		cc.BitDepth = fh->Profile >= PROFILE_2 ? (b->f1() ? 12 : 10) : 8;
		cc.color_space = (int)b->f(3);

		if (cc.color_space != COLOR_SPACE_RGB)
		{
			cc.color_range = (int)b->f1();
			cc.subsampling_x = 1;
			cc.subsampling_y = 1;

			if (high)
			{
				cc.subsampling_x = (int)b->f1();
				cc.subsampling_y = (int)b->f1();
				const bool reserved_zero = b->f1() == 0;

				return reserved_zero && !(cc.subsampling_x && cc.subsampling_y);
			}

			return true;
		}

		cc.color_range = 1;
		cc.subsampling_x = 0;
		cc.subsampling_y = 0;

		return high && b->f1() == 0;
	}

	constexpr void read_frame_size(FrameHeader* fh, Bitstream* b)
	{
		fh->FrameWidth = (int)b->f(16) + 1;
		fh->FrameHeight = (int)b->f(16) + 1;
	}

	constexpr void read_render_size(FrameHeader* fh, Bitstream* b)
	{
		fh->RenderWidth = fh->FrameWidth;
		fh->RenderHeight = fh->FrameHeight;

		if (b->f1())
		{
			fh->RenderWidth = (int)b->f(16) + 1;
			fh->RenderHeight = (int)b->f(16) + 1;
		}
	}

	constexpr void read_frame_size_with_refs(FrameHeader* fh, const References* refs, Bitstream* b)
	{
		bool found_ref = false;

		for (int i = 0; i < REFS_PER_FRAME && !found_ref; i++)
		{
			found_ref = b->f1() != 0;

			if (found_ref)
			{
				fh->FrameWidth = refs->FrameWidth[fh->ref_frame_idx[i]];
				fh->FrameHeight = refs->FrameHeight[fh->ref_frame_idx[i]];
			}
		}

		if (!found_ref)
		{
			read_frame_size(fh, b);
		}

		read_render_size(fh, b);
	}

	constexpr bool is_reference_size_valid(const FrameHeader* fh, const References* refs, int idx)
	{
		return 2 * fh->FrameWidth >= refs->FrameWidth[idx]
			&& 2 * fh->FrameHeight >= refs->FrameHeight[idx]
			&& fh->FrameWidth <= 16 * refs->FrameWidth[idx]
			&& fh->FrameHeight <= 16 * refs->FrameHeight[idx]
			;
	}

	constexpr bool are_references_valid(const FrameHeader* fh, const References* refs)
	{
		bool valid_size = false;

		for (int i = 0; i < REFS_PER_FRAME; i++)
		{
			const int idx = fh->ref_frame_idx[i];
			const ColorConfig& cc = refs->color_config[idx];

			if (cc.BitDepth != fh->color_config.BitDepth
			||	cc.subsampling_x != fh->color_config.subsampling_x
			||	cc.subsampling_y != fh->color_config.subsampling_y)
			{
				return false;
			}

			valid_size |= is_reference_size_valid(fh, refs, idx);
		}

		return valid_size;
	}

	constexpr void setup_past_independence(FrameHeader* fh)
	{
		for (int i = 0; i < MAX_SEGMENTS; i++)
		{
			for (int j = 0; j < SEG_LVL_MAX; j++)
			{
				fh->segmentation.FeatureEnabled[i][j] = 0;
				fh->segmentation.FeatureData[i][j] = 0;
			}
		}
		fh->segmentation.segmentation_abs_or_delta_update = 0;

		fh->loop_filter.loop_filter_ref_deltas[REF_FRAME_INTRA] = 1;
		fh->loop_filter.loop_filter_ref_deltas[REF_FRAME_LAST] = 0;
		fh->loop_filter.loop_filter_ref_deltas[REF_FRAME_GOLDEN] = -1;
		fh->loop_filter.loop_filter_ref_deltas[REF_FRAME_ALTREF] = -1;

		for (int i = 0; i < LOOP_FILTER_ADJUSTMENTS; i++)
		{
			fh->loop_filter.loop_filter_mode_deltas[i] = 0;
		}

		for (int i = 0; i < MAX_REF_FRAMES; i++)
		{
			fh->ref_frame_sign_bias[i] = 0;
		}
	}

	constexpr void read_loop_filter_params(FrameHeader* fh, Bitstream* b)
	{
		auto& lf = fh->loop_filter;

		lf.loop_filter_level = (int)b->f(6);
		lf.loop_filter_sharpness = (int)b->f(3);
		lf.loop_filter_delta_enabled = (int)b->f1();

		if (lf.loop_filter_delta_enabled)
		{
			lf.loop_filter_delta_update = (int)b->f1();

			if (lf.loop_filter_delta_update)
			{
				for (int i = 0; i < MAX_REF_FRAMES; i++)
				{
					lf.update_ref_delta[i] = (int)b->f1();
					if (lf.update_ref_delta[i])
					{
						lf.loop_filter_ref_deltas[i] = b->s(6);
					}
				}

				for (int i = 0; i < LOOP_FILTER_ADJUSTMENTS; i++)
				{
					lf.update_mode_delta[i] = (int)b->f1();
					if (lf.update_mode_delta[i])
					{
						lf.loop_filter_mode_deltas[i] = b->s(6);
					}
				}
			}
		}
	}

	constexpr int read_delta_q(Bitstream* b)
	{
		return b->f1() ? b->s(4) : 0;
	}

	constexpr int read_prob(Bitstream* b)
	{
		return b->f1() ? (int)b->f(8) : (int)MAX_PROB;
	}

	constexpr void read_segmentation_params(FrameHeader* fh, Bitstream* b)
	{
		constexpr int feature_bits[SEG_LVL_MAX] = { 8, 6, 2, 0 };
		constexpr bool feature_signed[SEG_LVL_MAX] = { true, true, false, false };

		auto& seg = fh->segmentation;

		for (int i = 0; i < MAX_SEGMENTATION_TREE_PROBS; i++)
		{
			seg.segmentation_tree_probs[i] = MAX_PROB;
		}

		for (int i = 0; i < MAX_SEGMENTATION_PRED_PROBS; i++)
		{
			seg.segmentation_pred_prob[i] = MAX_PROB;
		}

		seg.segmentation_enabled = (int)b->f1();

		if (!seg.segmentation_enabled)
		{
			return;
		}

		seg.segmentation_update_map = (int)b->f1();

		if (seg.segmentation_update_map)
		{
			for (int i = 0; i < MAX_SEGMENTATION_TREE_PROBS; i++)
			{
				seg.segmentation_tree_probs[i] = read_prob(b);
			}

			seg.segmentation_temporal_update = (int)b->f1();

			for (int i = 0; i < MAX_SEGMENTATION_PRED_PROBS && seg.segmentation_temporal_update; i++)
			{
				seg.segmentation_pred_prob[i] = read_prob(b);
			}
		}

		seg.segmentation_update_data = (int)b->f1();

		if (seg.segmentation_update_data)
		{
			seg.segmentation_abs_or_delta_update = (int)b->f1();

			for (int i = 0; i < MAX_SEGMENTS; i++)
			{
				for (int j = 0; j < SEG_LVL_MAX; j++)
				{
					seg.FeatureEnabled[i][j] = (int)b->f1();
					seg.FeatureData[i][j] = 0;

					if (seg.FeatureEnabled[i][j])
					{
						seg.FeatureData[i][j] = feature_signed[j] ? b->s(feature_bits[j]) : (int)b->f(feature_bits[j]);
					}
				}
			}
		}
	}

	constexpr bool read_tile_info(FrameHeader* fh, Bitstream* b)
	{
		const int sb64_cols = (((fh->FrameWidth + 7) >> 3) + 7) >> 3;

		int min_log2 = 0;
		while ((MAX_TILE_WIDTH_B64 << min_log2) < sb64_cols)
		{
			min_log2++;
		}

		int max_log2 = 1;
		while ((sb64_cols >> max_log2) >= MIN_TILE_WIDTH_B64)
		{
			max_log2++;
		}
		max_log2--;

		fh->tile_cols_log2 = min_log2;
		while (fh->tile_cols_log2 < max_log2 && b->f1())
		{
			fh->tile_cols_log2++;
		}

		fh->tile_rows_log2 = (int)b->f1();
		if (fh->tile_rows_log2)
		{
			fh->tile_rows_log2 += (int)b->f1();
		}

		return fh->tile_cols_log2 <= MAX_TILE_COLS_LOG2;
	}

	constexpr bool read_frame_sync_code(Bitstream* b)
	{
		return b->f(24) == FRAME_SYNC_CODE;
	}

	// returns true if the frame header was valid, and the frames it refers to are in the references, false otherwise
	constexpr bool read_frame_header(FrameHeader* fh, const References* refs, Bitstream* b)
	{
		*fh = {};

		if (b->f(2) != FRAME_MARKER)
		{
			return false;
		}

		fh->Profile = (int)b->f1();
		fh->Profile |= (int)b->f1() << 1;

		if (fh->Profile == PROFILE_3
		&&	b->f1() != 0)
		{
			return false;
		}

		fh->show_existing_frame = (int)b->f1();

		if (fh->show_existing_frame)
		{
			const int idx = (int)b->f(3);

			fh->frame_to_show_map_idx = idx;
			fh->FrameWidth = refs->FrameWidth[idx];
			fh->FrameHeight = refs->FrameHeight[idx];
			fh->RenderWidth = refs->FrameWidth[idx];
			fh->RenderHeight = refs->FrameHeight[idx];
			fh->color_config = refs->color_config[idx];

			return !b->overrun && refs->valid[idx] != 0;
		}

		const FrameHeader& prev = refs->prev;

		fh->frame_type = (int)b->f1();
		fh->show_frame = (int)b->f1();
		fh->error_resilient_mode = (int)b->f1();
		fh->color_config = prev.color_config;

		for (int i = 0; i < MAX_REF_FRAMES; i++)
		{
			fh->loop_filter.loop_filter_ref_deltas[i] = prev.loop_filter.loop_filter_ref_deltas[i];
		}

		for (int i = 0; i < LOOP_FILTER_ADJUSTMENTS; i++)
		{
			fh->loop_filter.loop_filter_mode_deltas[i] = prev.loop_filter.loop_filter_mode_deltas[i];
		}

		fh->segmentation.segmentation_abs_or_delta_update = prev.segmentation.segmentation_abs_or_delta_update;

		for (int i = 0; i < MAX_SEGMENTS; i++)
		{
			for (int j = 0; j < SEG_LVL_MAX; j++)
			{
				fh->segmentation.FeatureEnabled[i][j] = prev.segmentation.FeatureEnabled[i][j];
				fh->segmentation.FeatureData[i][j] = prev.segmentation.FeatureData[i][j];
			}
		}

		if (fh->frame_type == FRAME_TYPE_KEY)
		{
			if (!read_frame_sync_code(b)
			||	!read_color_config(fh, b))
			{
				return false;
			}

			read_frame_size(fh, b);
			read_render_size(fh, b);

			fh->refresh_frame_flags = 0xff;
			fh->FrameIsIntra = 1;
		}
		else
		{
			fh->intra_only = fh->show_frame ? 0 : (int)b->f1();
			fh->FrameIsIntra = fh->intra_only;
			fh->reset_frame_context = fh->error_resilient_mode ? 0 : (int)b->f(2);

			if (fh->intra_only)
			{
				if (!read_frame_sync_code(b))
				{
					return false;
				}

				if (fh->Profile > PROFILE_0)
				{
					if (!read_color_config(fh, b))
					{
						return false;
					}
				}
				else
				{
					fh->color_config.BitDepth = 8;
					fh->color_config.color_space = COLOR_SPACE_BT_601;
					fh->color_config.color_range = 0;
					fh->color_config.subsampling_x = 1;
					fh->color_config.subsampling_y = 1;
				}

				fh->refresh_frame_flags = (int)b->f(8);
				read_frame_size(fh, b);
				read_render_size(fh, b);
			}
			else
			{
				fh->refresh_frame_flags = (int)b->f(8);

				for (int i = 0; i < REFS_PER_FRAME; i++)
				{
					fh->ref_frame_idx[i] = (int)b->f(3);
					fh->ref_frame_sign_bias[REF_FRAME_LAST + i] = (int)b->f1();

					if (!refs->valid[fh->ref_frame_idx[i]])
					{
						return false;
					}
				}

				read_frame_size_with_refs(fh, refs, b);

				if (!are_references_valid(fh, refs))
				{
					return false;
				}

				fh->allow_high_precision_mv = (int)b->f1();

				if (b->f1())
				{
					fh->interpolation_filter = INTERPOLATION_FILTER_SWITCHABLE;
				}
				else
				{
					constexpr int literal_to_type[4] =
					{
						INTERPOLATION_FILTER_EIGHTTAP_SMOOTH,
						INTERPOLATION_FILTER_EIGHTTAP,
						INTERPOLATION_FILTER_EIGHTTAP_SHARP,
						INTERPOLATION_FILTER_BILINEAR,
					};
					fh->interpolation_filter = literal_to_type[b->f(2)];
				}
			}
		}

		if (fh->error_resilient_mode)
		{
			fh->frame_parallel_decoding_mode = 1;
		}
		else
		{
			fh->refresh_frame_context = (int)b->f1();
			fh->frame_parallel_decoding_mode = (int)b->f1();
		}

		fh->frame_context_idx = (int)b->f(2);
		fh->FrameContextsValid = prev.FrameContextsValid;

		if (fh->FrameIsIntra
		||	fh->error_resilient_mode)
		{
			setup_past_independence(fh);

			if (fh->frame_type == FRAME_TYPE_KEY
			||	fh->error_resilient_mode
			||	fh->reset_frame_context == 3)
			{
				fh->FrameContextsValid = 0xf;
			}
			else if (fh->reset_frame_context == 2)
			{
				fh->FrameContextsValid |= 1 << fh->frame_context_idx;
			}

			fh->frame_context_idx = 0;
		}

		if (!((fh->FrameContextsValid >> fh->frame_context_idx) & 1))
		{
			return false;
		}

		fh->UsePrevFrameMvs = refs->has_prev
			&& prev.FrameWidth == fh->FrameWidth
			&& prev.FrameHeight == fh->FrameHeight
			&& prev.show_frame
			&& !prev.FrameIsIntra
			&& !fh->error_resilient_mode
			&& !fh->FrameIsIntra
			;

		read_loop_filter_params(fh, b);

		fh->quantization.base_q_idx = (int)b->f(8);
		fh->quantization.delta_q_y_dc = read_delta_q(b);
		fh->quantization.delta_q_uv_dc = read_delta_q(b);
		fh->quantization.delta_q_uv_ac = read_delta_q(b);

		read_segmentation_params(fh, b);

		if (!read_tile_info(fh, b))
		{
			return false;
		}

		fh->header_size_in_bytes = (int)b->f(16);
		b->trailing_bits();
		fh->uncompressed_header_size = (unsigned)b->byte_offset();

		return !b->overrun
			&& fh->header_size_in_bytes != 0
			&& (unsigned long long)fh->header_size_in_bytes < (unsigned long long)(b->end - b->p)
			;
	}

	constexpr void update_references(References* refs, const FrameHeader* fh)
	{
		if (fh->show_existing_frame)
		{
			return;
		}

		for (int i = 0; i < NUM_REF_FRAMES; i++)
		{
			if ((fh->refresh_frame_flags >> i) & 1)
			{
				refs->valid[i] = 1;
				refs->FrameWidth[i] = fh->FrameWidth;
				refs->FrameHeight[i] = fh->FrameHeight;
				refs->color_config[i] = fh->color_config;
			}
		}

		refs->has_prev = 1;
		refs->prev = *fh;
	}

}

#endif // VP9_H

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
