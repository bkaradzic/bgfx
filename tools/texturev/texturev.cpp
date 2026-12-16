/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "common.h"

#include "video_player.h"

#include <bgfx/bgfx.h>

#include <bx/commandline.h>
#include <bx/easing.h>
#include <bx/file.h>
#include <bx/filepath.h>
#include <bx/math.h>
#include <bx/os.h>
#include <bx/process.h>
#include <bx/settings.h>
#include <bx/sort.h>
#include <bx/stringpool.h>

#include <entry/entry.h>
#include <entry/input.h>
#include <entry/cmd.h>
#include <entry/dialog.h>
#include <imgui/imgui.h>
#include <bgfx_utils.h>


#include <bimg/decode.h>

#include <bgfx/embedded_shader.h>

#include "vs_texture.bin.h"
#include "vs_texture_cube.bin.h"

#include "fs_texture.bin.h"
#include "fs_texture_array.bin.h"
#include "fs_texture_cube.bin.h"
#include "fs_texture_cube2.bin.h"
#include "fs_texture_sdf.bin.h"
#include "fs_texture_msdf.bin.h"
#include "fs_texture_3d.bin.h"

#define BACKGROUND_VIEW_ID 0
#define IMAGE_VIEW_ID      1

#define BGFX_TEXTUREV_VERSION_MAJOR 1
#define BGFX_TEXTUREV_VERSION_MINOR 1

const float kEvMin = -10.0f;
const float kEvMax =  20.0f;

static const bgfx::EmbeddedShader s_embeddedShaders[] =
{
	BGFX_EMBEDDED_SHADER(vs_texture),
	BGFX_EMBEDDED_SHADER(fs_texture),
	BGFX_EMBEDDED_SHADER(fs_texture_array),
	BGFX_EMBEDDED_SHADER(vs_texture_cube),
	BGFX_EMBEDDED_SHADER(fs_texture_cube),
	BGFX_EMBEDDED_SHADER(fs_texture_cube2),
	BGFX_EMBEDDED_SHADER(fs_texture_sdf),
	BGFX_EMBEDDED_SHADER(fs_texture_msdf),
	BGFX_EMBEDDED_SHADER(fs_texture_3d),

	BGFX_EMBEDDED_SHADER_END()
};

static bx::StringView s_supportedExt[64];
static uint32_t       s_numSupportedExt = 0;

static int32_t compareExt(const void* _lhs, const void* _rhs)
{
	const bx::StringView& lhs = *(const bx::StringView*)_lhs;
	const bx::StringView& rhs = *(const bx::StringView*)_rhs;
	return bx::strCmpI(lhs, rhs);
}

static void initSupportedExt()
{
	const char* const* supportedExt = bimg::getSupportedExt();

	for (s_numSupportedExt = 0
		; s_numSupportedExt < BX_COUNTOF(s_supportedExt) && NULL != supportedExt[s_numSupportedExt]
		; ++s_numSupportedExt)
	{
		s_supportedExt[s_numSupportedExt] = supportedExt[s_numSupportedExt];
	}

	BX_ASSERT(NULL == supportedExt[s_numSupportedExt], "s_supportedExt array is too small.");
}

static bool isExtSupported(const bx::StringView& _ext)
{
	return 0 <= bx::binarySearch(_ext, s_supportedExt, s_numSupportedExt, sizeof(s_supportedExt[0]), compareExt);
}

struct Binding
{
	enum Enum
	{
		App,
		View,
		Help,
		About,
		Delete,
		Video,

		Count
	};
};

struct Geometry
{
	enum Enum
	{
		Quad,
		Cross,
		Hexagon,

		Count
	};
};

struct Output
{
	enum Enum
	{
		sRGB,
		scRGB,
		HDR10,

		Count
	};
};

static const char* s_resetCmd =
	"view zoom 1.0\n"
	"view rotate x 0\n"
	"view rotate y 0\n"
	"view rotate z 0\n"
	"view cubemap\n"
	"view pan\n"
	"view ev\n"
	;

static const InputBinding s_bindingApp[] =
{
	{ entry::Key::KeyQ,      entry::Modifier::None,       1, NULL, "exit"                },
	{ entry::Key::KeyF,      entry::Modifier::None,       1, NULL, "graphics fullscreen" },

	{ entry::Key::Up,        entry::Modifier::None,       1, NULL, "view pan\n"
	                                                               "view file-up"        },
	{ entry::Key::Down,      entry::Modifier::None,       1, NULL, "view pan\n"
	                                                               "view file-down"      },
	{ entry::Key::PageUp,    entry::Modifier::None,       1, NULL, "view pan\n"
	                                                               "view file-pgup"      },
	{ entry::Key::PageDown,  entry::Modifier::None,       1, NULL, "view pan\n"
	                                                               "view file-pgdown"    },

	{ entry::Key::Return,    entry::Modifier::None,       1, NULL, "view files"          },
	{ entry::Key::KeyH,      entry::Modifier::None,       1, NULL, "view help"           },
	{ entry::Key::KeyI,      entry::Modifier::None,       1, NULL, "view info"           },
	{ entry::Key::Delete,    entry::Modifier::None,       1, NULL, "view delete"         },

	{ entry::Key::Key1,      entry::Modifier::None,       1, NULL, "view zoom 1.0\n"
	                                                               "view fit\n"          },
	{ entry::Key::Key0,      entry::Modifier::None,       1, NULL, s_resetCmd            },
	{ entry::Key::Plus,      entry::Modifier::None,       1, NULL, "view zoom +0.1"      },
	{ entry::Key::Minus,     entry::Modifier::None,       1, NULL, "view zoom -0.1"      },

	{ entry::Key::KeyZ,      entry::Modifier::None,       1, NULL, "view rotate z -90"   },
	{ entry::Key::KeyZ,      entry::Modifier::LeftShift,  1, NULL, "view rotate z +90"   },

	{ entry::Key::KeyX,      entry::Modifier::None,       1, NULL, "view rotate x +180"  },
	{ entry::Key::KeyY,      entry::Modifier::None,       1, NULL, "view rotate y +180"  },

	{ entry::Key::KeyR,      entry::Modifier::None,       1, NULL, "view rgb r"          },
	{ entry::Key::KeyG,      entry::Modifier::None,       1, NULL, "view rgb g"          },
	{ entry::Key::KeyB,      entry::Modifier::None,       1, NULL, "view rgb b"          },
	{ entry::Key::KeyA,      entry::Modifier::None,       1, NULL, "view rgb a"          },

	{ entry::Key::KeyI,      entry::Modifier::None,       1, NULL, "view info"           },

	{ entry::Key::KeyH,      entry::Modifier::None,       1, NULL, "view help"           },

	{ entry::Key::Return,    entry::Modifier::None,       1, NULL, "view files"          },

	INPUT_BINDING_END
};

static const InputBinding s_bindingView[] =
{
	{ entry::Key::Esc,       entry::Modifier::None,       1, NULL, "exit"                },

	{ entry::Key::Comma,     entry::Modifier::None,       1, NULL, "view mip prev"       },
	{ entry::Key::Period,    entry::Modifier::None,       1, NULL, "view mip next"       },
	{ entry::Key::Comma,     entry::Modifier::LeftShift,  1, NULL, "view mip"            },
	{ entry::Key::Comma,     entry::Modifier::RightShift, 1, NULL, "view mip"            },

	{ entry::Key::Slash,     entry::Modifier::None,       1, NULL, "view filter"         },

	{ entry::Key::Left,      entry::Modifier::None,       1, NULL, "view layer prev"     },
	{ entry::Key::Right,     entry::Modifier::None,       1, NULL, "view layer next"     },

	{ entry::Key::KeyS,      entry::Modifier::None,       1, NULL, "view sdf"            },

	{ entry::Key::Space,     entry::Modifier::None,       1, NULL, "view geo\n"
	                                                               "view pan\n"          },

	INPUT_BINDING_END
};

static const InputBinding s_bindingHelp[] =
{
	{ entry::Key::Esc,  entry::Modifier::None, 1, NULL, "view help" },
	{ entry::Key::KeyH, entry::Modifier::None, 1, NULL, "view help" },
	INPUT_BINDING_END
};

static const InputBinding s_bindingAbout[] =
{
	{ entry::Key::Esc,  entry::Modifier::None, 1, NULL, "view about" },
	INPUT_BINDING_END
};

static const InputBinding s_bindingDelete[] =
{
	{ entry::Key::KeyD, entry::Modifier::None, 1, NULL, "view delete file"   },
	{ entry::Key::KeyT, entry::Modifier::None, 1, NULL, "view delete trash"  },
	{ entry::Key::Esc,  entry::Modifier::None, 1, NULL, "view delete cancel" },
	INPUT_BINDING_END
};

static const InputBinding s_bindingVideo[] =
{
	{ entry::Key::Esc,          entry::Modifier::None, 1, NULL, "exit"            },
	{ entry::Key::Left,         entry::Modifier::None, 1, NULL, "video skip -8"   },
	{ entry::Key::Right,        entry::Modifier::None, 1, NULL, "video skip +8"   },
	{ entry::Key::Space,        entry::Modifier::None, 1, NULL, "video pause"     },
	{ entry::Key::LeftBracket,  entry::Modifier::None, 1, NULL, "video rate down" },
	{ entry::Key::RightBracket, entry::Modifier::None, 1, NULL, "video rate up"   },
	{ entry::Key::KeyL,         entry::Modifier::None, 1, NULL, "video marker"    },

	INPUT_BINDING_END
};

static const char* s_bindingName[] =
{
	"App",
	"View",
	"Help",
	"About",
	"Delete",
	"Video",
};
static_assert(Binding::Count == BX_COUNTOF(s_bindingName) );

static const InputBinding* s_binding[] =
{
	s_bindingApp,
	s_bindingView,
	s_bindingHelp,
	s_bindingAbout,
	s_bindingDelete,
	s_bindingVideo,
};
static_assert(Binding::Count == BX_COUNTOF(s_binding) );

struct FileFormat
{
	const char* name;
	const char* ext[4];
};

static const FileFormat s_fileFormat[] =
{
	{ "AV1 Image File Format",             { "avif"                } },
	{ "Windows Bitmap",                    { "bmp"                 } },
	{ "Direct Draw Surface",               { "dds"                 } },
	{ "OpenEXR",                           { "exr"                 } },
	{ "Graphics Interchange Format",       { "gif"                 } },
	{ "High Efficiency Image File Format", { "heic"                } },
	{ "JPEG Interchange Format",           { "jpg", "jpeg"         } },
	{ "Radiance RGBE",                     { "hdr"                 } },
	{ "Khronos Texture",                   { "ktx"                 } },
	{ "Khronos Texture 2",                 { "ktx2"                } },
	{ "Portable Graymap/Pixmap Format",    { "pgm", "ppm"          } },
	{ "Portable Network Graphics",         { "png"                 } },
	{ "Photoshop Document",                { "psd"                 } },
	{ "PowerVR",                           { "pvr"                 } },
	{ "Scalable Vector Graphics",          { "svg"                 } },
	{ "Truevision TGA",                    { "tga"                 } },
	{ "WebP",                              { "webp"                } },
	{ "MPEG-4/QuickTime Video",            { "mp4", "m4v", "mov"   } },
	{ "H.264 Video",                       { "264", "h264"         } },
	{ "H.265 Video",                       { "265", "h265", "hevc" } },
	{ "AV1 Video",                         { "av1", "obu", "ivf"   } },
};

static char s_filter[4096];

static void writeFilterLine(bx::WriterI* _writer, const char* _name, const bx::StringView* _ext, uint32_t _num, bx::Error* _err)
{
	bx::write(_writer, _err, "%s (", _name);

	for (uint32_t ii = 0; ii < _num; ++ii)
	{
		bx::write(_writer, _err, "%s%S", 0 == ii ? "" : ", ", &_ext[ii]);
	}

	bx::write(_writer, _err, ") |");

	for (uint32_t ii = 0; ii < _num; ++ii)
	{
		bx::write(_writer, _err, " *.%S", &_ext[ii]);
	}

	bx::write(_writer, '\n', _err);
}

static void initFilter()
{
	bx::StaticMemoryBlockWriter writer(s_filter, sizeof(s_filter)-1);
	bx::Error err;

	writeFilterLine(&writer, "All Supported Formats", s_supportedExt, s_numSupportedExt, &err);

	for (uint32_t ii = 0; ii < BX_COUNTOF(s_fileFormat); ++ii)
	{
		const FileFormat& format = s_fileFormat[ii];

		bx::StringView ext[BX_COUNTOF(format.ext)];
		uint32_t num = 0;

		for (uint32_t jj = 0; jj < BX_COUNTOF(format.ext) && NULL != format.ext[jj]; ++jj)
		{
			if (isExtSupported(format.ext[jj]) )
			{
				ext[num++] = format.ext[jj];
			}
		}

		if (0 < num)
		{
			writeFilterLine(&writer, format.name, ext, num, &err);
		}
	}

	BX_ASSERT(err.isOk(), "s_filter array is too small.");
	s_filter[bx::seek(&writer)] = '\0';
}

#if BX_PLATFORM_WINDOWS

extern "C" void*    __stdcall GetModuleHandleA(const char* _moduleName);
extern "C" uint32_t __stdcall GetModuleFileNameA(void* _module, char* _outFilePath, uint32_t _size);

#endif // BX_PLATFORM_WINDOWS

struct RendererTypeRemap
{
	bx::StringView           name;
	bgfx::RendererType::Enum type;
};

struct View
{
	struct Action
	{
		enum Enum
		{
			None,
			Delete,
			Trash,
		};
	};

	View()
		: m_rendererType(bgfx::RendererType::Count)
		, m_cubeMapGeo(Geometry::Quad)
		, m_outputFormat(Output::sRGB)
		, m_action(Action::None)
		, m_fileIndex(0)
		, m_fileRows(1)
		, m_fileScroll(0)
		, m_scaleFn(0)
		, m_mip(0)
		, m_layer(0)
		, m_abgr(UINT32_MAX)
		, m_ev(0.0f)
		, m_evMin(kEvMin)
		, m_evMax(kEvMax)
		, m_posx(0.0f)
		, m_posy(0.0f)
		, m_angx(0.0f)
		, m_angy(0.0f)
		, m_zoom(1.0f)
		, m_orientation(0.0f)
		, m_flipH(0.0f)
		, m_flipV(0.0f)
		, m_transitionTime(1.0f)
		, m_width(1280)
		, m_height(720)
		, m_filter(true)
		, m_fit(true)
		, m_alpha(false)
		, m_help(false)
		, m_about(false)
		, m_delete(false)
		, m_info(false)
		, m_files(false)
		, m_sdf(false)
		, m_inLinear(false)
	{
		m_rotate[0] = 0.0f;
		m_rotate[1] = 0.0f;
		m_rotate[2] = 0.0f;

		load();

		m_textureInfo.format = bgfx::TextureFormat::Count;
	}

	~View()
	{
	}

	int32_t cmd(int32_t _argc, char const* const* _argv)
	{
		if (_argc >= 2)
		{
			if (0 == bx::strCmp(_argv[1], "mip") )
			{
				if (_argc >= 3)
				{
					uint32_t mip = m_mip;
					if (0 == bx::strCmp(_argv[2], "next") )
					{
						++mip;
					}
					else if (0 == bx::strCmp(_argv[2], "prev") )
					{
						--mip;
					}
					else if (0 == bx::strCmp(_argv[2], "last") )
					{
						mip = INT32_MAX;
					}
					else
					{
						bx::fromString(&mip, _argv[2]);
					}

					m_mip = bx::clamp(mip, 0, m_textureInfo.numMips-1);
				}
				else
				{
					m_mip = 0;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "layer") )
			{
				if (_argc >= 3)
				{
					uint32_t layer = m_layer;
					if (0 == bx::strCmp(_argv[2], "next") )
					{
						++layer;
					}
					else if (0 == bx::strCmp(_argv[2], "prev") )
					{
						--layer;
					}
					else if (0 == bx::strCmp(_argv[2], "last") )
					{
						layer = INT32_MAX;
					}
					else
					{
						bx::fromString(&layer, _argv[2]);
					}

					m_layer = bx::clamp(layer, 0, m_textureInfo.numLayers-1);
				}
				else
				{
					m_layer = 0;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "ev") )
			{
				if (_argc >= 3)
				{
					float ev = m_ev;
					bx::fromString(&ev, _argv[2]);

					m_ev = bx::clamp(ev, kEvMin, kEvMax);
				}
				else
				{
					m_ev = 0.0f;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "pan") )
			{
				if (_argc >= 3)
				{
					if (_argc >= 4)
					{
						float yy;
						bx::fromString(&yy, _argv[3]);
						if (_argv[3][0] == '+'
						||  _argv[3][0] == '-')
						{
							m_posy += yy;
						}
						else
						{
							m_posy = yy;
						}
					}

					float xx;
					bx::fromString(&xx, _argv[2]);
					if (_argv[2][0] == '+'
					||  _argv[2][0] == '-')
					{
						m_posx += xx;
					}
					else
					{
						m_posx = xx;
					}
				}
				else
				{
					m_posx = 0.0f;
					m_posy = 0.0f;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "cubemap") )
			{
				if (_argc >= 3)
				{
					if (_argc >= 4)
					{
						float yy;
						bx::fromString(&yy, _argv[3]);
						if (_argv[3][0] == '+'
						||  _argv[3][0] == '-')
						{
							m_angy += bx::toRad(yy);
						}
						else
						{
							m_angy = bx::toRad(yy);
						}
					}

					float xx;
					bx::fromString(&xx, _argv[2]);
					if (_argv[2][0] == '+'
					||  _argv[2][0] == '-')
					{
						m_angx += bx::toRad(xx);
					}
					else
					{
						m_angx = bx::toRad(xx);
					}
				}
				else
				{
					m_angx = 0.0f;
					m_angy = 0.0f;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "zoom") )
			{
				if (_argc >= 3)
				{
					float zoom;
					bx::fromString(&zoom, _argv[2]);

					if (_argv[2][0] == '+'
					||  _argv[2][0] == '-')
					{
						m_zoom += zoom;
					}
					else
					{
						m_zoom = zoom;
					}

					m_zoom = bx::clamp(m_zoom, 0.01f, 10.0f);
				}
				else
				{
					m_zoom = 1.0f;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "rotate") )
			{
				if (_argc >= 3)
				{
					int8_t axis = bx::clamp<int8_t>(bx::toLower(_argv[2][0]) - 'x', 0, 2);

					float angle;
					bx::fromString(&angle, _argv[3]);

					if (_argv[3][0] == '+'
					||  _argv[3][0] == '-')
					{
						m_rotate[axis] += bx::toRad(angle);
					}
					else
					{
						m_rotate[axis] = bx::toRad(angle);
					}

					m_rotate[axis] = bx::wrap(m_rotate[axis], bx::kPi*2.0f);
				}
				else
				{
					m_rotate[0] = 0.0f;
					m_rotate[1] = 0.0f;
					m_rotate[2] = 0.0f;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "orientation") )
			{
				if (_argc >= 3)
				{
					float* dst = NULL;
					char axis = bx::toLower(_argv[2][0]);
					switch (axis)
					{
					case 'x': dst = &m_flipV;       break;
					case 'y': dst = &m_flipH;       break;
					case 'z': dst = &m_orientation; break;
					default:  break;
					}

					if (NULL != dst)
					{
						if (_argc >= 4)
						{
							float angle;
							bx::fromString(&angle, _argv[3]);
							angle = bx::toRad(angle);
							*dst = bx::wrap(angle, bx::kPi*2.0f);
						}
						else
						{
							*dst = 0.0f;
						}
					}
				}
				else
				{
					m_flipH = 0.0f;
					m_flipV = 0.0f;
					m_orientation = 0.0f;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "transition") )
			{
				if (_argc >= 3)
				{
					float time;
					bx::fromString(&time, _argv[2]);
					m_transitionTime = bx::clamp(time, 0.0f, 5.0f);
				}
				else
				{
					m_transitionTime = 1.0f;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "filter") )
			{
				if (_argc >= 3)
				{
					bx::fromString(&m_filter, _argv[2]);
				}
				else
				{
					m_filter ^= true;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "fit") )
			{
				if (_argc >= 3)
				{
					bx::fromString(&m_fit, _argv[2]);
				}
				else
				{
					m_fit ^= true;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "file-up") )
			{
				m_fileIndex  = bx::satSub<uint32_t>(m_fileIndex, 1u);
				m_fileScroll = -1;
			}
			else if (0 == bx::strCmp(_argv[1], "file-down") )
			{
				uint32_t numFiles = bx::satSub<uint32_t>(m_fileList.getCount(), 1u);
				++m_fileIndex;
				m_fileIndex  = bx::min(m_fileIndex, numFiles);
				m_fileScroll = 1;
			}
			else if (0 == bx::strCmp(_argv[1], "file-pgup") )
			{
				m_fileIndex  = bx::satSub<uint32_t>(m_fileIndex, m_fileRows);
				m_fileScroll = -1;
			}
			else if (0 == bx::strCmp(_argv[1], "file-pgdown") )
			{
				uint32_t numFiles = bx::satSub<uint32_t>(m_fileList.getCount(), 1u);
				m_fileIndex += m_fileRows;
				m_fileIndex  = bx::min(m_fileIndex, numFiles);
				m_fileScroll = 1;
			}
			else if (0 == bx::strCmp(_argv[1], "rgb") )
			{
				if (_argc >= 3)
				{
					if (_argv[2][0] == 'r')
					{
						m_abgr ^= 0x000000ff;
					}
					else if (_argv[2][0] == 'g')
					{
						m_abgr ^= 0x0000ff00;
					}
					else if (_argv[2][0] == 'b')
					{
						m_abgr ^= 0x00ff0000;
					}
					else if (_argv[2][0] == 'a')
					{
						m_alpha ^= true;
					}
				}
				else
				{
					m_abgr  = UINT32_MAX;
					m_alpha = false;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "sdf") )
			{
				m_sdf ^= true;
			}
			else if (0 == bx::strCmp(_argv[1], "geo") )
			{
				if (_argc >= 3)
				{
					if (bx::toLower(_argv[2][0]) == 'c')
					{
						m_cubeMapGeo = Geometry::Cross;
					}
					else if (bx::toLower(_argv[2][0]) == 'h')
					{
						m_cubeMapGeo = Geometry::Hexagon;
					}
					else
					{
						m_cubeMapGeo = Geometry::Quad;
					}
				}
				else
				{
					m_cubeMapGeo = Geometry::Enum( (m_cubeMapGeo + 1) % Geometry::Count);
				}
			}
			else if (0 == bx::strCmp(_argv[1], "output") )
			{
				Output::Enum outputPrev = m_outputFormat;
				if (_argc >= 3)
				{
					if (0 == bx::strCmp(_argv[2], "srgb") )
					{
						m_outputFormat = Output::sRGB;
					}
					else if (0 == bx::strCmp(_argv[2], "scrgb") )
					{
						m_outputFormat = Output::scRGB;
					}
					else if (0 == bx::strCmp(_argv[2], "hdr10") )
					{
						m_outputFormat = Output::HDR10;
					}
				}
				else
				{
					m_outputFormat = Output::Enum( (m_outputFormat + 1) % Output::Count);
				}

				if (outputPrev != m_outputFormat)
				{
				    bgfx::TextureFormat::Enum format = bgfx::TextureFormat::RGBA8;
					uint32_t formatFlag = 0;
					if (Output::scRGB == m_outputFormat)
					{
						format = bgfx::TextureFormat::RGBA16F;
					}
					else if (Output::HDR10 == m_outputFormat)
					{
						format = bgfx::TextureFormat::RGB10A2;
						formatFlag = BGFX_SWAP_CHAIN_HDR10;
					}

					bgfx::SwapChain swapChain;
					swapChain.width       = m_width;
					swapChain.height      = m_height;
					swapChain.flags       = formatFlag;
					swapChain.formatColor = format;

					bgfx::reset(BGFX_RESET_VSYNC, &swapChain);
				}
			}
			else if (0 == bx::strCmp(_argv[1], "help") )
			{
				m_help ^= true;
			}
			else if (0 == bx::strCmp(_argv[1], "about") )
			{
				m_about ^= true;
			}
			else if (0 == bx::strCmp(_argv[1], "delete") )
			{
				if (_argc >= 3)
				{
					if (0 == bx::strCmp(_argv[2], "file") )
					{
						m_action = Action::Delete;
					}
					else if (0 == bx::strCmp(_argv[2], "trash") )
					{
						m_action = Action::Trash;
					}

					m_delete = false;
				}
				else if (!m_delete)
				{
					m_delete = !m_fileList.isEmpty();
				}
				else
				{
					m_delete = false;
				}
			}
			else if (0 == bx::strCmp(_argv[1], "save") )
			{
				save();
			}
			else if (0 == bx::strCmp(_argv[1], "info") )
			{
				m_info ^= true;
			}
			else if (0 == bx::strCmp(_argv[1], "files") )
			{
				m_files ^= true;
				m_fileScroll = -1;
			}
		}

		return 0;
	}

	static int32_t sortNameAscending(const void* _lhs, const void* _rhs)
	{
		const bx::String& lhs = *(const bx::String*)_lhs;
		const bx::String& rhs = *(const bx::String*)_rhs;
		return bx::strCmpV(lhs.getCPtr(), rhs.getCPtr() );
	}

	void updateFileList(const bx::FilePath& _filePath)
	{
		bx::DirectoryReader dr;

		if (bx::open(&dr, _filePath) )
		{
			m_path = _filePath;
		}
		else if (bx::open(&dr, _filePath.getPath() ) )
		{
			m_path = _filePath.getPath();
		}
		else
		{
			DBG("File path `%s` not found.", _filePath.getCPtr() );
			return;
		}

		bx::Error err;

		m_fileList.clear();

		while (err.isOk() )
		{
			bx::FileInfo fi;
			bx::read(&dr, fi, &err);

			if (err.isOk()
			&&  bx::FileType::File == fi.type)
			{
				bx::StringView ext = fi.filePath.getExt();
				bool supported = false;

				if (!ext.isEmpty() )
				{
					ext.set(ext.getPtr()+1, ext.getTerm() );
					supported = isExtSupported(ext);
				}
				else
				{
					bx::FilePath fullPath = m_path;
					fullPath.join(fi.filePath.getFileName() );
					supported = VideoPlayer::isVideoFile(fullPath);
				}

				if (supported)
				{
					const bx::StringView fileName = fi.filePath.getFileName();
					m_fileList.add(bx::String(fileName) );
				}
			}
		}

		bx::close(&dr);

		const bx::StringView fileName = _filePath.getFileName();

		{
			bx::FileInfo fi;
			bool listed = false;

			for (const bx::String& file : m_fileList)
			{
				listed |= 0 == bx::strCmp(file.getCPtr(), fileName);
			}

			if (!listed
			&&  !fileName.isEmpty()
			&&  bx::stat(fi, _filePath)
			&&  bx::FileType::File == fi.type)
			{
				m_fileList.add(bx::String(fileName) );
			}
		}

		bx::quickSort(m_fileList.getPtr(), m_fileList.getCount(), sizeof(bx::String), sortNameAscending);

		m_fileIndex = 0;
		uint32_t idx = 0;

		for (uint32_t num = m_fileList.getCount(); idx < num; ++idx)
		{
			const bx::String& file = m_fileList[idx];

			if (0 == bx::strCmpI(file.getCPtr(), fileName) )
			{
				// If it is case-insensitive match then might be correct one, but keep
				// searching.
				m_fileIndex = idx;

				if (0 == bx::strCmp(file.getCPtr(), fileName) )
				{
					// If it is exact match we're done.
					break;
				}
			}
		}
	}

	void load()
	{
		bx::FilePath filePath(bx::Dir::Home);
		filePath.join(".config/bgfx/texturev.ini");

		bx::Settings settings(entry::getAllocator() );

		bx::FileReader reader;
		if (bx::open(&reader, filePath) )
		{
			bx::read(&reader, settings, bx::ErrorAssert{});
			bx::close(&reader);

			if (!bx::fromString(&m_transitionTime, settings.get("view/transition") ) )
			{
				m_transitionTime = 1.0f;
			}

			if (!bx::fromString(&m_width, settings.get("view/width") ) )
			{
				m_width = 1280;
			}

			if (!bx::fromString(&m_height, settings.get("view/height") ) )
			{
				m_height = 720;
			}

			m_rendererType = getType(settings.get("view/renderer") );
		}
	}

	void save()
	{
		bx::FilePath filePath(bx::Dir::Home);
		filePath.join(".config/bgfx/texturev.ini");

		if (bx::makeAll(filePath.getPath() ) )
		{
			bx::Settings settings(entry::getAllocator() );

			char tmp[256];
			bx::toString(tmp, sizeof(tmp), m_transitionTime);
			settings.set("view/transition", tmp);

			bx::toString(tmp, sizeof(tmp), m_width);
			settings.set("view/width", tmp);

			bx::toString(tmp, sizeof(tmp), m_height);
			settings.set("view/height", tmp);

			if (m_rendererType != bgfx::RendererType::Count)
			{
				settings.set("view/renderer", getName(m_rendererType) );
			}

			bx::FileWriter writer;
			if (bx::open(&writer, filePath) )
			{
				bx::write(&writer, settings, bx::ErrorAssert{});
				bx::close(&writer);
			}
		}
	}

	bx::FilePath m_path;

	using FileList = bx::ArrayT<bx::String>;
	FileList m_fileList;

	bgfx::RendererType::Enum m_rendererType;
	bgfx::TextureInfo m_textureInfo;
	Geometry::Enum m_cubeMapGeo;
	Output::Enum m_outputFormat;
	Action::Enum m_action;
	uint32_t m_fileIndex;
	uint32_t m_fileRows;
	int32_t  m_fileScroll;
	uint32_t m_scaleFn;
	uint32_t m_mip;
	uint32_t m_layer;
	uint32_t m_abgr;
	float    m_ev;
	float    m_evMin;
	float    m_evMax;
	float    m_posx;
	float    m_posy;
	float    m_angx;
	float    m_angy;
	float    m_zoom;
	float    m_rotate[3];
	float    m_orientation;
	float    m_flipH;
	float    m_flipV;
	float    m_transitionTime;
	uint32_t m_width;
	uint32_t m_height;
	bool     m_filter;
	bool     m_fit;
	bool     m_alpha;
	bool     m_help;
	bool     m_about;
	bool     m_delete;
	bool     m_info;
	bool     m_files;
	bool     m_sdf;
	bool     m_inLinear;
};

int cmdView(CmdContext* /*_context*/, void* _userData, int _argc, char const* const* _argv)
{
	View* view = static_cast<View*>(_userData);
	return view->cmd(_argc, _argv);
}

int cmdVideo(CmdContext* /*_context*/, void* _userData, int _argc, char const* const* _argv)
{
	VideoPlayer* player = static_cast<VideoPlayer*>(_userData);
	if (NULL == player || !player->isOpen() || _argc < 2)
	{
		return 0;
	}

	const bx::StringView verb(_argv[1]);

	if (0 == bx::strCmp(verb, "skip", 4) )
	{
		float seconds = 0.0f;
		if (_argc >= 3)
		{
			bx::fromString(&seconds, _argv[2]);
		}
		player->seekRelative(int64_t(seconds * 1.0e6f) );
	}
	else if (0 == bx::strCmp(verb, "pause", 5) )
	{
		player->togglePause();
	}
	else if (0 == bx::strCmp(verb, "rate", 4) )
	{
		if (_argc >= 3 && 0 == bx::strCmp(_argv[2], "up", 2) )
		{
			player->rateUp();
		}
		else if (_argc >= 3 && 0 == bx::strCmp(_argv[2], "down", 4) )
		{
			player->rateDown();
		}
	}
	else if (0 == bx::strCmp(verb, "marker", 6) )
	{
		player->cycleAbMarker();
	}
	else if (0 == bx::strCmp(verb, "restart", 7) )
	{
		player->restart();
	}

	return 0;
}

struct PosUvwColorVertex
{
	float m_x;
	float m_y;
	float m_u;
	float m_v;
	float m_w;
	uint32_t m_abgr;

	static void init()
	{
		ms_layout
			.begin()
			.add(bgfx::Attrib::Position,  2, bgfx::AttribType::Float)
			.add(bgfx::Attrib::TexCoord0, 3, bgfx::AttribType::Float)
			.add(bgfx::Attrib::Color0,    4, bgfx::AttribType::Uint8, true)
			.end();
	}

	void set(float _x, float _y, float _u, float _v, float _w, uint32_t _abgr)
	{
		m_x = _x;
		m_y = _y;
		m_u = _u;
		m_v = _v;
		m_w = _w;
		m_abgr = _abgr;
	}

	static bgfx::VertexLayout ms_layout;
};

bgfx::VertexLayout PosUvwColorVertex::ms_layout;

static uint32_t addQuad(uint16_t* _indices, uint16_t _idx0, uint16_t _idx1, uint16_t _idx2, uint16_t _idx3)
{
	_indices[0] = _idx0;
	_indices[1] = _idx3;
	_indices[2] = _idx1;

	_indices[3] = _idx1;
	_indices[4] = _idx3;
	_indices[5] = _idx2;

	return 6;
}

void setGeometry(
	  Geometry::Enum _type
	, int32_t  _x
	, int32_t  _y
	, uint32_t _width
	, uint32_t _height
	, uint32_t _abgr
	, float _maxu = 1.0f
	, float _maxv = 1.0f
	)
{
	if (Geometry::Quad == _type)
	{
		if (6 == bgfx::getAvailTransientVertexBuffer(6, PosUvwColorVertex::ms_layout) )
		{
			bgfx::TransientVertexBuffer vb;
			bgfx::allocTransientVertexBuffer(&vb, 6, PosUvwColorVertex::ms_layout);
			PosUvwColorVertex* vertex = (PosUvwColorVertex*)vb.data;

			const float widthf  = float(_width);
			const float heightf = float(_height);

			const float minx = float(_x);
			const float miny = float(_y);
			const float maxx = minx+widthf;
			const float maxy = miny+heightf;

			const float minu = 0.0f;
			const float maxu = _maxu;
			const float minv = 0.0f;
			const float maxv = _maxv;

			vertex->set(minx, miny, minu, minv, 0.0f, _abgr); ++vertex;
			vertex->set(maxx, miny, maxu, minv, 0.0f, _abgr); ++vertex;
			vertex->set(maxx, maxy, maxu, maxv, 0.0f, _abgr); ++vertex;

			vertex->set(maxx, maxy, maxu, maxv, 0.0f, _abgr); ++vertex;
			vertex->set(minx, maxy, minu, maxv, 0.0f, _abgr); ++vertex;
			vertex->set(minx, miny, minu, minv, 0.0f, _abgr); ++vertex;

			bgfx::setVertexBuffer(0, &vb);
		}
	}
	else
	{
		const uint32_t numVertices = 14;
		const uint32_t numIndices  = 36;
		if (checkAvailTransientBuffers(numVertices, PosUvwColorVertex::ms_layout, numIndices) )
		{
			bgfx::TransientVertexBuffer tvb;
			bgfx::allocTransientVertexBuffer(&tvb, numVertices, PosUvwColorVertex::ms_layout);

			bgfx::TransientIndexBuffer tib;
			bgfx::allocTransientIndexBuffer(&tib, numIndices);

			PosUvwColorVertex* vertex = (PosUvwColorVertex*)tvb.data;
			uint16_t* indices = (uint16_t*)tib.data;

			if (Geometry::Cross == _type)
			{
				const float sx = _width /1.5f;
				const float sy = _height/1.5f;
				const float px = float(_x)-sx/4.0f;
				const float py = float(_y);

				vertex->set(0.0f*sx+px, 0.5f*sy+py, -1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(0.0f*sx+px, 1.0f*sy+py, -1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				vertex->set(0.5f*sx+px, 0.0f*sy+py, -1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(0.5f*sx+px, 0.5f*sy+py, -1.0f,  1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(0.5f*sx+px, 1.0f*sy+py, -1.0f, -1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(0.5f*sx+px, 1.5f*sy+py, -1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				vertex->set(1.0f*sx+px, 0.0f*sy+py,  1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(1.0f*sx+px, 0.5f*sy+py,  1.0f,  1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(1.0f*sx+px, 1.0f*sy+py,  1.0f, -1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(1.0f*sx+px, 1.5f*sy+py,  1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				vertex->set(1.5f*sx+px, 0.5f*sy+py,  1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(1.5f*sx+px, 1.0f*sy+py,  1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				vertex->set(2.0f*sx+px, 0.5f*sy+py, -1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(2.0f*sx+px, 1.0f*sy+py, -1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				indices += addQuad(indices,  0,  3,  4,  1);
				indices += addQuad(indices,  2,  6,  7,  3);
				indices += addQuad(indices,  3,  7,  8,  4);
				indices += addQuad(indices,  4,  8,  9,  5);
				indices += addQuad(indices,  7, 10, 11,  8);
				indices += addQuad(indices, 10, 12, 13, 11);
			}
			else
			{
				const float sx = float(_width);
				const float sy = float(_height);
				const float px = float(_x) - sx/2.0f;
				const float py = float(_y);

				vertex->set(0.0f*sx+px, 0.25f*sy+py, -1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(0.0f*sx+px, 0.75f*sy+py, -1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				vertex->set(0.5f*sx+px, 0.00f*sy+py, -1.0f,  1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(0.5f*sx+px, 0.50f*sy+py, -1.0f, -1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(0.5f*sx+px, 1.00f*sy+py,  1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				vertex->set(1.0f*sx+px, 0.25f*sy+py,  1.0f,  1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(1.0f*sx+px, 0.75f*sy+py,  1.0f, -1.0f,  1.0f, _abgr); ++vertex;

				vertex->set(1.0f*sx+px, 0.25f*sy+py,  1.0f,  1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(1.0f*sx+px, 0.75f*sy+py,  1.0f, -1.0f,  1.0f, _abgr); ++vertex;

				vertex->set(1.5f*sx+px, 0.00f*sy+py, -1.0f,  1.0f,  1.0f, _abgr); ++vertex;
				vertex->set(1.5f*sx+px, 0.50f*sy+py,  1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(1.5f*sx+px, 1.00f*sy+py,  1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				vertex->set(2.0f*sx+px, 0.25f*sy+py, -1.0f,  1.0f, -1.0f, _abgr); ++vertex;
				vertex->set(2.0f*sx+px, 0.75f*sy+py, -1.0f, -1.0f, -1.0f, _abgr); ++vertex;

				indices += addQuad(indices,  0,  2,  3,  1);
				indices += addQuad(indices,  1,  3,  6,  4);
				indices += addQuad(indices,  2,  5,  6,  3);
				indices += addQuad(indices,  7,  9, 12, 10);
				indices += addQuad(indices,  7, 10, 11,  8);
				indices += addQuad(indices, 10, 12, 13, 11);
			}

			bgfx::setVertexBuffer(0, &tvb);
			bgfx::setIndexBuffer(&tib);
		}
	}
}

template<bx::LerpFn lerpT, bx::EaseFn easeT>
struct InterpolatorT
{
	float from;
	float to;
	float duration;
	int64_t offset;

	InterpolatorT(float _value)
	{
		reset(_value);
	}

	void reset(float _value)
	{
		from     = _value;
		to       = _value;
		duration = 0.0f;
		offset   = bx::getHPCounter();
	}

	void set(float _value, float _duration)
	{
		if (_value != to)
		{
			from     = getValue();
			to       = _value;
			duration = _duration;
			offset   = bx::getHPCounter();
		}
	}

	float getValue()
	{
		if (isActive() )
		{
			const double freq = double(bx::getHPFrequency() );
			const int64_t now = bx::getHPCounter();
			float time = (float)(double(now - offset) / freq);
			float lerp = duration != 0.0f ? bx::clamp(time, 0.0f, duration) / duration : 0.0f;
			return lerpT(from, to, easeT(lerp) );
		}

		return to;
	}

	bool isActive() const
	{
		if (0.0f < duration)
		{
			const double freq = double(bx::getHPFrequency() );
			const int64_t now = bx::getHPCounter();
			float time = (float)(double(now - offset) / freq);
			float lerp = bx::clamp(time, 0.0f, duration) / duration;
			return lerp < 1.0f;
		}

		return false;
	}
};

typedef InterpolatorT<bx::lerp,      bx::easeInOutQuad>  Interpolator;
typedef InterpolatorT<bx::angleLerp, bx::easeInOutCubic> InterpolatorAngle;
typedef InterpolatorT<bx::lerp,      bx::easeLinear>     InterpolatorLinear;

void keyBindingHelp(const char* _bindings, const char* _description)
{
	ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%s", _bindings);
	ImGui::SameLine(100);
	ImGui::Text("%s", _description);
}

inline void replaceAll(bx::StringBuilder& _out, const bx::StringView& _str, const bx::StringView& _from, const bx::StringView& _to)
{
	bx::StringView str = _str;
	for (bx::StringView found = bx::strFind(str, _from); !found.isEmpty(); found = bx::strFind(str, _from) )
	{
		_out.add(bx::StringView(str.getPtr(), found.getPtr() ) );
		_out.add(_to);
		str.set(found.getTerm(), str.getTerm() );
	}

	_out.add(str);
}

void associate()
{
#if BX_PLATFORM_WINDOWS
	bx::StringBuilder str;

	char exec[bx::kMaxFilePath];
	GetModuleFileNameA(GetModuleHandleA(NULL), exec, sizeof(exec) );

	bx::StringBuilder strExec;
	replaceAll(strExec, exec, "\\", "\\\\");

	bx::StringBuilder value;
	value.addPrintf("@=\"\\\"%s\\\" \\\"%%1\\\"\"\r\n\r\n", strExec.getView().getPtr() );

	str.add("Windows Registry Editor Version 5.00\r\n\r\n");

	str.add("[HKEY_CLASSES_ROOT\\texturev\\shell\\open\\command]\r\n");
	str.add(value.getView() );

	str.add("[HKEY_CLASSES_ROOT\\Applications\\texturev.exe\\shell\\open\\command]\r\n");
	str.add(value.getView() );

	for (uint32_t ii = 0; ii < s_numSupportedExt; ++ii)
	{
		const bx::StringView& ext = s_supportedExt[ii];

		str.addPrintf("[-HKEY_CLASSES_ROOT\\.%S]\r\n\r\n", &ext);
		str.addPrintf("[-HKEY_CURRENT_USER\\Software\\Classes\\.%S]\r\n\r\n", &ext);

		str.addPrintf("[HKEY_CLASSES_ROOT\\.%S]\r\n@=\"texturev\"\r\n\r\n", &ext);
		str.addPrintf("[HKEY_CURRENT_USER\\Software\\Classes\\.%S]\r\n@=\"texturev\"\r\n\r\n", &ext);
	}

	bx::FilePath filePath(bx::Dir::Temp);
	filePath.join("texture.reg");

	bx::FileWriter writer;
	bx::Error err;
	if (bx::open(&writer, filePath, false, &err) )
	{
		const bx::StringView strView = str.getView();
		bx::write(&writer, strView.getPtr(), strView.getLength(), &err);
		bx::close(&writer);

		if (err.isOk() )
		{
			bx::StringBuilder cmd;
			cmd.addPrintf("/s %s", filePath.getCPtr() );

			bx::ProcessReader reader;
			if (bx::open(&reader, "regedit.exe", cmd.getView().getPtr(), &err) )
			{
				bx::close(&reader);
			}
		}
	}
#elif BX_PLATFORM_LINUX

	bx::StringBuilder mimeType;

	auto associate = [&mimeType](const bx::StringView _ext)
	{
		bx::StringBuilder tmp;
		tmp.addPrintf("default texturev.desktop image/%S", &_ext);

		bx::ProcessReader reader;
		bx::Error err;
		if (bx::open(&reader, "xdg-mime", tmp.getView().getPtr(), &err) )
		{
			bx::close(&reader);
		}
		else
		{
			const bx::StringLiteral msg = err.getMessage();
			bx::printf("Failed to associate MIME type image/%S (error: \"%S\")!\n", &_ext, &msg);
		}

		mimeType.addPrintf("image/%S;", &_ext);
	};

	for (uint32_t ii = 0; ii < s_numSupportedExt; ++ii)
	{
		associate(s_supportedExt[ii]);
	}

	associate("x-dds");

	bx::FileWriter writer;
	bx::Error err;
	if (bx::open(&writer, "/usr/share/applications/texturev.desktop", false, &err) )
	{
		bx::write(&writer, &err
			, "[Desktop Entry]\n"
			  "Version=%d.%d.%d\n"
			  "Type=Application\n"
			  "Name=texturev\n"
			  "GenericName=bgfx Image/Texture Viewer\n"
			  "Exec=texturev %%U\n"
			  "Terminal=false\n"
			  "Categories=Graphics\n"
			  "StartupNotify=true\n"
			  "MimeType=%s\n"
			, BGFX_TEXTUREV_VERSION_MAJOR
			, BGFX_TEXTUREV_VERSION_MINOR
			, BGFX_API_VERSION
			, mimeType.getView().getPtr()
			);
		bx::close(&writer);
	}
	else
	{
		const bx::StringLiteral msg = err.getMessage();
		bx::printf("Failed to create texturev desktop entry (error: \"%S\")! Permissions (try sudo)?!\n", &msg);
	}
#endif // BX_PLATFORM_WINDOWS
}

static const bx::CommandLineOption s_options[] =
{
	{ 'h',  "help",      0, NULL, "Help."                                     },
	{ 'v',  "version",   0, NULL, "Version information only."                 },
	{ '\0', "associate", 0, NULL, "Associate file extensions with texturev."  },
};

void help(const char* _error = NULL)
{
	if (NULL != _error)
	{
		bx::printf("Error:\n%s\n\n", _error);
	}

	bx::printf(
		  "texturev, bgfx texture viewer tool, version %d.%d.%d.\n"
		  "Copyright 2011-2026 Branimir Karadzic. All rights reserved.\n"
		  "License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE\n\n"
		, BGFX_TEXTUREV_VERSION_MAJOR
		, BGFX_TEXTUREV_VERSION_MINOR
		, BGFX_API_VERSION
		);

	bx::printf(
		  "Usage: texturev <file path>\n"
		  "\n"
		  "Supported input file types:\n"
		  );

	for (uint32_t ii = 0; ii < s_numSupportedExt; ++ii)
	{
		bx::printf("    *.%S\n", &s_supportedExt[ii]);
	}

	bx::printf(
		  "\n"
		  "Options:\n"
		);

	bx::Error err;
	bx::write(bx::getStdOut(), s_options, BX_COUNTOF(s_options), &err);

	bx::printf("\n");

	bx::write(bx::getStdOut(), Args::s_rendererOptions, BX_COUNTOF(Args::s_rendererOptions), &err);

	bx::printf("\n");

	bx::write(bx::getStdOut(), Args::s_vendorOptions, BX_COUNTOF(Args::s_vendorOptions), &err);

	bx::printf(
		  "\n"
		  "For additional information, see https://github.com/bkaradzic/bgfx\n"
		);
}

int _main_(int _argc, char** _argv)
{
	initSupportedExt();

	bx::CommandLine cmdLine(_argc, _argv, s_options, BX_COUNTOF(s_options) );

	if (cmdLine.hasArg('v', "version") )
	{
		bx::printf(
			  "texturev, bgfx texture viewer tool, version %d.%d.%d.\n"
			, BGFX_TEXTUREV_VERSION_MAJOR
			, BGFX_TEXTUREV_VERSION_MINOR
			, BGFX_API_VERSION
			);
		return bx::kExitSuccess;
	}

	if (cmdLine.hasArg('h', "help") )
	{
		help();
		return bx::kExitFailure;
	}
	else if (cmdLine.hasArg("associate") )
	{
		associate();
		return bx::kExitFailure;
	}

	uint32_t debug = BGFX_DEBUG_TEXT;

	Args args(_argc, _argv);

	inputAddBindings(s_bindingName[Binding::App],  s_binding[Binding::App]);
	inputAddBindings(s_bindingName[Binding::View], s_binding[Binding::View]);

	View view;
	cmdAdd("view", cmdView, &view);

	VideoPlayer videoPlayer;
	cmdAdd("video", cmdVideo, &videoPlayer);

	entry::setWindowFlags(entry::kDefaultWindowHandle, ENTRY_WINDOW_FLAG_ASPECT_RATIO, false);
	entry::setWindowSize(entry::kDefaultWindowHandle, view.m_width, view.m_height);

	bgfx::Init init;
	init.type = bgfx::RendererType::Count != args.m_type
		? args.m_type
		: view.m_rendererType
		;
	init.vendorId          = args.m_pciId;
	init.swapChain.nwh     = entry::getNativeWindowHandle(entry::kDefaultWindowHandle);
	init.swapChain.ndt     = entry::getNativeDisplayHandle();
	init.swapChain.width  = view.m_width;
	init.swapChain.height = view.m_height;
	init.reset  = BGFX_RESET_VSYNC;
	init.videoDecode       = true;

	bgfx::init(init);

	// Set view 0 clear state.
	bgfx::setViewClear(BACKGROUND_VIEW_ID
		, BGFX_CLEAR_COLOR|BGFX_CLEAR_DEPTH
		, 0x000000ff
		, 1.0f
		, 0
		);

	imguiCreate();

	ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;

	PosUvwColorVertex::init();

	const bgfx::Caps* caps = bgfx::getCaps();
	bgfx::RendererType::Enum type = caps->rendererType;

	if (0 != (caps->supported & BGFX_CAPS_VIDEO_DECODE) )
	{
		struct CodecExt
		{
			bgfx::VideoCodec::Enum codec;
			const char* const* ext;
		};

		static const char* const s_containerExt[] = { "mp4", "m4v",  "mov",  NULL };
		static const char* const s_h264Ext[]      = { "264", "h264",         NULL };
		static const char* const s_h265Ext[]      = { "265", "h265", "hevc", NULL };
		static const char* const s_av1Ext[]       = { "av1", "obu",  "ivf",  NULL };
		static const char* const s_vp9Ext[]       = { "ivf", "mkv",  "webm", NULL };

		static const CodecExt s_codecExt[] =
		{
			{ bgfx::VideoCodec::Count, s_containerExt },
			{ bgfx::VideoCodec::H264,  s_h264Ext      },
			{ bgfx::VideoCodec::H265,  s_h265Ext      },
			{ bgfx::VideoCodec::AV1,   s_av1Ext       },
			{ bgfx::VideoCodec::VP9,   s_vp9Ext       },
		};

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_codecExt); ++ii)
		{
			const CodecExt& codecExt = s_codecExt[ii];

			if (bgfx::VideoCodec::Count != codecExt.codec
			&&  0 == caps->codecs[codecExt.codec])
			{
				continue;
			}

			for (const char* const* ext = codecExt.ext; NULL != *ext && s_numSupportedExt < BX_COUNTOF(s_supportedExt); ++ext)
			{
				bool listed = false;

				for (uint32_t jj = 0; jj < s_numSupportedExt && !listed; ++jj)
				{
					listed = 0 == bx::strCmpI(s_supportedExt[jj], *ext);
				}

				if (!listed)
				{
					s_supportedExt[s_numSupportedExt++] = *ext;
				}
			}
		}

		bx::quickSort(s_supportedExt, s_numSupportedExt, sizeof(s_supportedExt[0]), compareExt);
	}

	initFilter();

	bgfx::UniformHandle s_texColor = bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);
	bgfx::UniformHandle u_mtx      = bgfx::createUniform("u_mtx",      bgfx::UniformType::Mat4);
	bgfx::UniformHandle u_params0  = bgfx::createUniform("u_params0",  bgfx::UniformType::Vec4);
	bgfx::UniformHandle u_params1  = bgfx::createUniform("u_params1",  bgfx::UniformType::Vec4);

	bgfx::ShaderHandle vsTexture      = bgfx::createEmbeddedShader(s_embeddedShaders, type, "vs_texture");
	bgfx::ShaderHandle fsTexture      = bgfx::createEmbeddedShader(s_embeddedShaders, type, "fs_texture");
	bgfx::ShaderHandle fsTextureArray = bgfx::createEmbeddedShader(s_embeddedShaders, type, "fs_texture_array");

	bgfx::ProgramHandle textureProgram = bgfx::createProgram(
		  vsTexture
		, fsTexture
		, true
		);

	bgfx::ProgramHandle textureArrayProgram = bgfx::createProgram(
		  vsTexture
		, bgfx::isValid(fsTextureArray)
		? fsTextureArray
		: fsTexture
		, true
		);

	bgfx::ProgramHandle textureCubeProgram = bgfx::createProgram(
		  bgfx::createEmbeddedShader(s_embeddedShaders, type, "vs_texture_cube")
		, bgfx::createEmbeddedShader(s_embeddedShaders, type, "fs_texture_cube")
		, true
		);

	bgfx::ProgramHandle textureCube2Program = bgfx::createProgram(
		  vsTexture
		, bgfx::createEmbeddedShader(s_embeddedShaders, type, "fs_texture_cube2")
		, true
		);

	bgfx::ProgramHandle textureSdfProgram = bgfx::createProgram(
		  vsTexture
		, bgfx::createEmbeddedShader(s_embeddedShaders, type, "fs_texture_sdf")
		, true
		);

	bgfx::ProgramHandle textureMsdfProgram = bgfx::createProgram(
		  vsTexture
		, bgfx::createEmbeddedShader(s_embeddedShaders, type, "fs_texture_msdf")
		, true
		);

	bgfx::ProgramHandle texture3DProgram = bgfx::createProgram(
		  vsTexture
		, bgfx::createEmbeddedShader(s_embeddedShaders, type, "fs_texture_3d")
		, true
		);

	const uint32_t checkerBoardSize = 64;
	bgfx::TextureHandle checkerBoard;
	{
		const bgfx::Memory* mem = bgfx::alloc(checkerBoardSize*checkerBoardSize*4);
		bimg::imageCheckerboard(mem->data, checkerBoardSize, checkerBoardSize, 8, 0xff8e8e8e, 0xff5d5d5d);
		checkerBoard = bgfx::createTexture2D(checkerBoardSize, checkerBoardSize, false, 1
			, bgfx::TextureFormat::BGRA8
			, 0
			| BGFX_SAMPLER_MIN_POINT
			| BGFX_SAMPLER_MIP_POINT
			| BGFX_SAMPLER_MAG_POINT
			, mem
			);
	}

	float speed = 0.37f;
	float time  = 0.0f;

	Interpolator menuFade(5.0f);
	Interpolator mip(0.0f);
	Interpolator layer(0.0f);
	InterpolatorLinear ev(0.0f);
	Interpolator zoom(1.0f);
	Interpolator scale(1.0f);
	Interpolator posx(0.0f);
	Interpolator posy(0.0f);
	InterpolatorAngle rotateX(0.0f);
	InterpolatorAngle rotateY(0.0f);
	InterpolatorAngle rotateZ(0.0f);
	InterpolatorAngle angx(0.0f);
	InterpolatorAngle angy(0.0f);

	auto anyActive = [&]() -> bool
	{
		return false
			|| ImGui::MouseOverArea()
			|| menuFade.isActive()
			|| mip.isActive()
			|| layer.isActive()
			|| ev.isActive()
			|| zoom.isActive()
			|| scale.isActive()
			|| posx.isActive()
			|| posy.isActive()
			|| rotateX.isActive()
			|| rotateY.isActive()
			|| rotateZ.isActive()
			|| angx.isActive()
			|| angy.isActive()
			;
	};

	const char* filePath = cmdLine.getPositional(1);
	filePath = NULL == filePath ? "" : filePath;

	view.updateFileList(filePath);

	int exitcode = bx::kExitSuccess;
	bgfx::TextureHandle texture = BGFX_INVALID_HANDLE;
	bool videoOwnsTexture = false;
	int playbackBinding = Binding::View;

	{
		uint32_t fileIndex = UINT32_MAX;
		bool dragging = false;

		entry::WindowState windowState;
		entry::MouseState mouseStatePrev;
		while (!entry::processWindowEvents(windowState, debug, init.reset) )
		{
			const entry::MouseState& mouseState = windowState.m_mouse;
			view.m_width  = windowState.m_width;
			view.m_height = windowState.m_height;

			if (!windowState.m_dropFile.isEmpty() )
			{
				view.updateFileList(windowState.m_dropFile);
				windowState.m_dropFile.clear();
			}

			imguiBeginFrame(mouseState.m_mx
				,  mouseState.m_my
				, (mouseState.m_buttons[entry::MouseButton::Left  ] ? IMGUI_MBUT_LEFT   : 0)
				| (mouseState.m_buttons[entry::MouseButton::Right ] ? IMGUI_MBUT_RIGHT  : 0)
				| (mouseState.m_buttons[entry::MouseButton::Middle] ? IMGUI_MBUT_MIDDLE : 0)
				,  mouseState.m_mz
				,  uint16_t(view.m_width)
				,  uint16_t(view.m_height)
				);

			bool modalWindow = view.m_help || view.m_about || view.m_delete;
			bool overArea = false
				|| ImGui::GetMousePos().y <= ImGui::GetTextLineHeightWithSpacing()
				|| ImGui::MouseOverArea()
				;
			overArea &= !modalWindow;

			if (overArea)
			{
				menuFade.set(5.0f, 0.25f);
			}
			else if (modalWindow)
			{
				menuFade.reset(0.0f);
			}
			else
			{
				menuFade.set(0.0f, 2.0f);
			}

			ImGui::PushStyleVar(ImGuiStyleVar_Alpha, bx::clamp(menuFade.getValue(), 0.0f, 1.0f) );
			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);

			if (ImGui::BeginMainMenuBar() )
			{
				if (ImGui::BeginMenu("File"))
				{
					if (ImGui::MenuItem("Open File") )
					{
						bx::FilePath tmp = view.m_path;
						if (openFileSelectionDialog(
							  tmp
							, FileSelectionDialogType::Open
							, "texturev: Open File"
							, s_filter
							) )
						{
							view.updateFileList(tmp);
						}
					}

					if (ImGui::MenuItem("Show File List", NULL, view.m_files) )
					{
						cmdExec("view files");
					}

					ImGui::Separator();
					if (ImGui::MenuItem("Exit") )
					{
						cmdExec("exit");
					}

					ImGui::EndMenu();
				}

				if (ImGui::BeginMenu("View") )
				{
					if (ImGui::MenuItem("Info", NULL, view.m_info) )
					{
						cmdExec("view info");
					}

					if (ImGui::MenuItem("Reset") )
					{
						cmdExec(s_resetCmd);
					}

					ImGui::Separator();
					bool filter = view.m_filter;
					if (ImGui::MenuItem("Filter", NULL, &filter) )
					{
						cmdExec("view filter");
					}

					bool animate = 0.0f < view.m_transitionTime;
					if (ImGui::MenuItem("Animate", NULL, &animate) )
					{
						cmdExec("view transition %f", animate ? 1.0f : 0.0f);
					}

					if (ImGui::BeginMenu("Cubemap", view.m_textureInfo.cubeMap) )
					{
						if (ImGui::MenuItem("Quad", NULL, Geometry::Quad == view.m_cubeMapGeo) )
						{
							cmdExec("view geo quad");
						}

						if (ImGui::MenuItem("Cross", NULL, Geometry::Cross == view.m_cubeMapGeo) )
						{
							cmdExec("view geo cross");
						}

						if (ImGui::MenuItem("Hexagon", NULL, Geometry::Hexagon == view.m_cubeMapGeo) )
						{
							cmdExec("view geo hexagon");
						}

						ImGui::EndMenu();
					}

					if (ImGui::BeginMenu("Output") )
					{
						const bool hdrCap = (bgfx::getCaps()->supported & BGFX_CAPS_HDR10);

						if (ImGui::MenuItem("sRGB", NULL, Output::sRGB == view.m_outputFormat) )
						{
							cmdExec("view output srgb");
						}

						if (hdrCap)
						{
							if (ImGui::MenuItem("scRGB", NULL, Output::scRGB == view.m_outputFormat) )
							{
								cmdExec("view output scrgb");
							}

							if (ImGui::MenuItem("HDR10", NULL, Output::HDR10 == view.m_outputFormat) )
							{
								cmdExec("view output hdr10");
							}
						}

						ImGui::EndMenu();
					}

					bool sdf = view.m_sdf;
					if (ImGui::MenuItem("SDF", NULL, &sdf) )
					{
						cmdExec("view sdf");
					}

					bool rr = 0 != (view.m_abgr & 0x000000ff);
					if (ImGui::MenuItem("R", NULL, &rr) )
					{
						cmdExec("view rgb r");
					}

					bool gg = 0 != (view.m_abgr & 0x0000ff00);
					if (ImGui::MenuItem("G", NULL, &gg) )
					{
						cmdExec("view rgb g");
					}

					bool bb = 0 != (view.m_abgr & 0x00ff0000);
					if (ImGui::MenuItem("B", NULL, &bb) )
					{
						cmdExec("view rgb b");
					}

					bool alpha = view.m_alpha;
					if (ImGui::MenuItem("Checkerboard", NULL, &alpha) )
					{
						cmdExec("view rgb a");
					}

					ImGui::Separator();

					if (ImGui::MenuItem("Save Options") )
					{
						cmdExec("view save");
					}

					ImGui::EndMenu();
				}

				if (ImGui::BeginMenu("Help") )
				{
					if (ImGui::MenuItem("View Help") )
					{
						cmdExec("view help");
					}

					ImGui::Separator();
					if (ImGui::MenuItem("About") )
					{
						cmdExec("view about");
					}

					ImGui::EndMenu();
				}

				if (0 != view.m_fileList.getCount() )
				{
					ImGui::Separator();
					ImGui::TextColored(
						  ImVec4(0.0f, 1.0f, 1.0f, 1.0f)
						, "%s"
						, view.m_fileList[view.m_fileIndex].getCPtr()
						);

					ImGui::Separator();
					const char* name = "";
					if (view.m_textureInfo.cubeMap)
					{
						name = " CubeMap";
					}
					else if (1 < view.m_textureInfo.depth)
					{
						name = " 3D";
						view.m_textureInfo.numLayers = view.m_textureInfo.depth;
					}
					else if (1 < view.m_textureInfo.numLayers)
					{
						name = " 2D Array";
					}

					const char* codecName = "";

					if (videoPlayer.isOpen() )
					{
						static const char* s_videoCodecName[] =
						{
							", H.264", // VideoCodec::H264
							", H.265", // VideoCodec::H265
							", AV1",   // VideoCodec::AV1
							", VP9",   // VideoCodec::VP9
						};
						static_assert(BX_COUNTOF(s_videoCodecName) == bgfx::VideoCodec::Count);
						const bgfx::VideoCodec::Enum codec = videoPlayer.codec();
						codecName = s_videoCodecName[codec];
					}

					ImGui::Text("%d x %d%s, mips: %d, layers %d, %s%s"
						, view.m_textureInfo.width
						, view.m_textureInfo.height
						, name
						, view.m_textureInfo.numMips
						, view.m_textureInfo.numLayers
						, bimg::getName(bimg::TextureFormat::Enum(view.m_textureInfo.format) )
						, codecName
						);
				}

				if (videoPlayer.isOpen() )
				{
					ImGui::Separator();

					const bool paused = videoPlayer.isPaused();
					if (ImGui::Button(paused ? ICON_FA_PLAY : ICON_FA_PAUSE) )
					{
						videoPlayer.togglePause();
					}

					const int64_t curUs = videoPlayer.playbackTimeUs();
					const int64_t durUs = int64_t(videoPlayer.durationUs() );
					const float   curS  = float(double(curUs) * 1e-6);
					const float   durS  = bx::max(0.001f, float(double(durUs) * 1e-6) );

					float sliderS = bx::clamp(curS, 0.0f, durS);
					ImGui::PushItemWidth(240.0f);

					ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
					if (ImGui::SliderFloat("##videoProgress", &sliderS, 0.0f, durS, "%.2fs", ImGuiSliderFlags_AlwaysClamp) )
					{
						videoPlayer.seekTo(uint64_t(double(sliderS) * 1e6) );
					}

					ImGui::PopItemFlag();
					ImGui::PopItemWidth();

					ImGui::Text("/ %5.2fs  " ICON_FA_FORWARD " %.2fx", durS, videoPlayer.playbackRate() );

					const int64_t aUs = videoPlayer.aMarkerUs();
					const int64_t bUs = videoPlayer.bMarkerUs();
					if (aUs >= 0 && bUs >= 0)
					{
						ImGui::Separator();
						ImGui::TextColored(
							  ImVec4(1.0f, 1.0f, 0.0f, 1.0f)
							, ICON_FA_REPEAT " A=%.2fs  B=%.2fs"
							, double(aUs)*1e-6
							, double(bUs)*1e-6
							);
					}
					else if (aUs >= 0)
					{
						ImGui::Separator();
						ImGui::TextColored(
							  ImVec4(1.0f, 1.0f, 0.0f, 1.0f)
							, "A=%.2fs"
							, double(aUs)*1e-6
							);
					}
				}

				ImGui::EndMainMenuBar();
			}

			ImGui::PopStyleVar(2);

			static bool help = false;
			static bool about = false;
			static bool deleteFile = false;
			static bool deleteOpened = false;
			static bool mouseDelta = false;

			if (!mouseDelta)
			{
				mouseStatePrev = mouseState;
				mouseDelta = true;
			}

			int32_t zoomDelta = overArea ? 0 : mouseState.m_mz - mouseStatePrev.m_mz;
			if (zoomDelta != 0)
			{
				char exec[64];
				bx::snprintf(exec, BX_COUNTOF(exec), "view zoom %+f", -zoomDelta*0.1f);
				cmdExec(exec);
			}

			const float xDelta = float(mouseStatePrev.m_mx - mouseState.m_mx);
			const float yDelta = float(mouseStatePrev.m_my - mouseState.m_my);

			if (!overArea
			&&  !help
			&&  mouseState.m_buttons[entry::MouseButton::Left] != mouseStatePrev.m_buttons[entry::MouseButton::Left])
			{
				dragging = !!mouseState.m_buttons[entry::MouseButton::Left];
			}

			if (dragging)
			{
				if (view.m_textureInfo.cubeMap
				&&  Geometry::Quad == view.m_cubeMapGeo)
				{
					char exec[64];
					bx::snprintf(exec, BX_COUNTOF(exec), "view cubemap %+f %+f", -yDelta, -xDelta);
					cmdExec(exec);
				}
				else
				{
					char exec[64];
					bx::snprintf(exec, BX_COUNTOF(exec), "view pan %+f %+f", xDelta, yDelta);
					cmdExec(exec);
				}
			}

			mouseStatePrev = mouseState;

			if (help != view.m_help)
			{
				if (!help)
				{
					ImGui::OpenPopup("Help");
					inputRemoveBindings(s_bindingName[playbackBinding]);
					inputAddBindings(s_bindingName[Binding::Help], s_binding[Binding::Help]);
				}
				else
				{
					inputRemoveBindings(s_bindingName[Binding::Help]);
					inputAddBindings(s_bindingName[playbackBinding], s_binding[playbackBinding]);
				}

				help = view.m_help;
			}

			if (about != view.m_about)
			{
				if (!about)
				{
					ImGui::OpenPopup("About");
					inputRemoveBindings(s_bindingName[playbackBinding]);
					inputAddBindings(s_bindingName[Binding::About], s_binding[Binding::About]);
				}
				else
				{
					inputRemoveBindings(s_bindingName[Binding::About]);
					inputAddBindings(s_bindingName[playbackBinding], s_binding[playbackBinding]);
				}

				about = view.m_about;
			}

			if (deleteFile != view.m_delete)
			{
				if (!deleteFile)
				{
					ImGui::OpenPopup("Delete");
					deleteOpened = true;
					inputRemoveBindings(s_bindingName[Binding::App]);
					inputRemoveBindings(s_bindingName[playbackBinding]);
					inputAddBindings(s_bindingName[Binding::Delete], s_binding[Binding::Delete]);
				}
				else
				{
					inputRemoveBindings(s_bindingName[Binding::Delete]);
					inputAddBindings(s_bindingName[Binding::App], s_binding[Binding::App]);
					inputAddBindings(s_bindingName[playbackBinding], s_binding[playbackBinding]);
				}

				deleteFile = view.m_delete;
			}

			if (view.m_info)
			{
				ImGui::SetNextWindowSize(
					  ImVec2(300.0f, 320.0f)
					, ImGuiCond_FirstUseEver
					);

				if (ImGui::Begin("Info", &view.m_info) )
				{
					if (ImGui::BeginChild("##info", ImVec2(0.0f, 0.0f) ) )
					{
						if (!bgfx::isValid(texture) )
						{
							ImGui::Text("Texture is not loaded.");
						}
						else
						{
							ImGui::Text("Name: %s", view.m_fileList[view.m_fileIndex].getCPtr() );

							ImGui::Text("Dimensions: %d x %d"
								, view.m_textureInfo.width
								, view.m_textureInfo.height
								);

							ImGui::Text("Format: %s"
								, bimg::getName(bimg::TextureFormat::Enum(view.m_textureInfo.format) )
								);

							uint32_t numLayers = view.m_textureInfo.numLayers;
							if (1 < view.m_textureInfo.depth)
							{
								numLayers = bx::max(1, view.m_textureInfo.depth >> view.m_mip);
							}
							view.m_layer = bx::clamp<int32_t>(view.m_layer, 0, numLayers - 1);
							ImGui::SliderInt("Layer", (int32_t*)&view.m_layer, 0, numLayers - 1);
							ImGui::SliderInt("Mip",   (int32_t*)&view.m_mip,   0, view.m_textureInfo.numMips - 1);

							ImGui::Separator();

							ImGui::Checkbox("Input linear", &view.m_inLinear);
							ImGui::RangeSliderFloat("EV range", &view.m_evMin, &view.m_evMax, kEvMin, kEvMax);
							ImGui::SliderFloat("EV", &view.m_ev, view.m_evMin, view.m_evMax);

							ImGui::Separator();

							ImGui::Checkbox("Fit to window", &view.m_fit);
							ImGui::SliderFloat("Scale", &view.m_zoom, 0.01f, 10.0f);
						}

						ImGui::EndChild();
					}

				}

				ImGui::End();
			}

			if (view.m_files)
			{
				ImGui::PushFont(ImGui::Font::Mono);
				const float itemHeight = ImGui::GetTextLineHeightWithSpacing();
				ImGui::PopFont();

				char temp[bx::kMaxFilePath];
				bx::snprintf(temp, BX_COUNTOF(temp), "%s##File", view.m_path.getCPtr() );

				ImGui::SetNextWindowSize(
					  ImVec2(400.0f, 20*itemHeight)
					, ImGuiCond_FirstUseEver
					);

				if (ImGui::Begin(temp, &view.m_files) )
				{
					if (ImGui::BeginChild("##file_list", ImVec2(0.0f, 0.0f) ) )
					{
						ImGui::PushFont(ImGui::Font::Mono);
						const float listHeight =
							  bx::max(1.0f, bx::floor(ImGui::GetWindowHeight()/itemHeight) )
							* itemHeight
							;

						ImGui::PushItemWidth(-1);
						if (ImGui::BeginListBox("##empty", ImVec2(0.0f, listHeight) ) )
						{
							const int32_t itemCount = int32_t(view.m_fileList.getCount() );
							const int32_t index     = int32_t(view.m_fileIndex);
							const int32_t scroll    = view.m_fileScroll;

							view.m_fileRows = bx::max<uint32_t>(1
								, uint32_t(ImGui::GetWindowHeight()/itemHeight)
								);
							view.m_fileScroll = 0;

							ImGuiListClipper clipper;
							clipper.Begin(itemCount, itemHeight);

							if (0 != scroll
							&&  index < itemCount)
							{
								clipper.IncludeItemByIndex(index);
							}

							while (clipper.Step() )
							{
								for (int32_t pos = clipper.DisplayStart; pos < clipper.DisplayEnd; ++pos)
								{
									ImGui::PushID(pos);

									const bool isSelected = pos == index;

									if (ImGui::Selectable(view.m_fileList[pos].getCPtr(), isSelected) )
									{
										view.m_fileIndex = pos;
									}

									if (isSelected
									&&  0 != scroll)
									{
										const float itemTop = ImGui::GetItemRectMin().y;
										const float itemBot = ImGui::GetItemRectMax().y;
										const float viewTop = ImGui::GetWindowPos().y;
										const float viewBot = viewTop + ImGui::GetWindowHeight();

										if (itemTop < viewTop
										||  itemBot > viewBot)
										{
											ImGui::SetScrollHereY(0 < scroll ? 1.0f : 0.0f);
										}
									}

									ImGui::PopID();
								}
							}

							clipper.End();

							ImGui::EndListBox();
						}

						ImGui::PopFont();
						ImGui::EndChild();
					}
				}

				ImGui::End();
			}

			if (ImGui::BeginPopupModal("About", &view.m_about, ImGuiWindowFlags_AlwaysAutoResize) )
			{
				ImGui::Text(
					"texturev, bgfx texture viewer tool " ICON_KI_WRENCH ", version %d.%d.%d.\n"
					"Copyright 2011-2026 Branimir Karadzic. All rights reserved.\n"
					"License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE\n"
					, BGFX_TEXTUREV_VERSION_MAJOR
					, BGFX_TEXTUREV_VERSION_MINOR
					, BGFX_API_VERSION
					);

				ImGui::Dummy(ImVec2(0.0f, 0.0f) );
				ImGui::SameLine(ImGui::GetWindowWidth() - 136.0f);
				if (ImGui::Button("Close", ImVec2(128.0f, 0.0f) )
				|| !view.m_about)
				{
					view.m_about = false;
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}

			if (ImGui::BeginPopupModal("Help", &view.m_help, ImGuiWindowFlags_AlwaysAutoResize) )
			{
				ImGui::Text("Key bindings:\n\n");

				ImGui::PushFont(ImGui::Font::Mono);
				keyBindingHelp("ESC", "Exit.");
				keyBindingHelp("h", "Toggle help screen.");
				keyBindingHelp("f", "Toggle full-screen.");
				ImGui::NextLine();

				keyBindingHelp("LMB+drag",  "Pan.");
				keyBindingHelp("=/- or MW", "Zoom in/out.");
				keyBindingHelp("x",         "Horizontal flip (z-axis relative).");
				keyBindingHelp("y",         "Vertical flip (z-axis relative).");
				keyBindingHelp("z/Z",       "Rotate around Z axis.");
				keyBindingHelp("0",         "Reset.");
				keyBindingHelp("1",         "Fit to window.");
				ImGui::NextLine();

				keyBindingHelp("<",       "Reset MIP level.");
				keyBindingHelp(",/,",     "MIP level up/down.");
				keyBindingHelp("/",       "Toggle linear/point texture sampling.");
				keyBindingHelp("[space]", "Change cubemap mode.");
				ImGui::NextLine();

				keyBindingHelp("left",  "Previous layer in texture array.");
				keyBindingHelp("right", "Next layer in texture array.");
				ImGui::NextLine();

				keyBindingHelp("up",   "Previous texture.");
				keyBindingHelp("down", "Next texture.");
				ImGui::NextLine();

				keyBindingHelp("delete", "Delete current file (or move it to trash).");
				ImGui::NextLine();

				keyBindingHelp("r/g/b", "Toggle R, G, or B color channel.");
				keyBindingHelp("a",     "Toggle alpha blending.");
				ImGui::NextLine();

				keyBindingHelp("s", "Toggle Multi-channel SDF rendering");
				ImGui::NextLine();

				ImGui::PopFont();

				ImGui::Dummy(ImVec2(0.0f, 0.0f) );
				ImGui::SameLine(ImGui::GetWindowWidth() - 136.0f);
				if (ImGui::Button("Close", ImVec2(128.0f, 0.0f) )
				|| !view.m_help)
				{
					view.m_help = false;
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}

			if (ImGui::BeginPopupModal("Delete", &view.m_delete, ImGuiWindowFlags_AlwaysAutoResize) )
			{
				ImGui::Text("Delete file:\n\n");

				ImGui::PushFont(ImGui::Font::Mono);
				ImGui::Text("%s", view.m_fileList.isEmpty() ? "" : view.m_fileList[view.m_fileIndex].getCPtr() );
				ImGui::NextLine();

				keyBindingHelp("d",     "Delete file.");
				keyBindingHelp("t",     "Move file to trash.");
				keyBindingHelp("[any]", "Cancel.");
				ImGui::PopFont();

				ImGui::Dummy(ImVec2(0.0f, 0.0f) );

				bool cancel = false;

				if (ImGui::Button("Delete", ImVec2(96.0f, 0.0f) ) )
				{
					view.m_action = View::Action::Delete;
				}

				ImGui::SameLine();
				if (ImGui::Button("Trash", ImVec2(96.0f, 0.0f) ) )
				{
					view.m_action = View::Action::Trash;
				}

				ImGui::SameLine();
				cancel |= ImGui::Button("Cancel", ImVec2(96.0f, 0.0f) );

				// Any key other than the ones bound above cancels. Skip the frame
				// popup is opened, otherwise key that opened it would cancel it.
				if (!deleteOpened)
				{
					for (int32_t key = ImGuiKey_Tab; key <= ImGuiKey_Oem102 && !cancel; ++key)
					{
						if (key >= ImGuiKey_LeftCtrl
						&&  key <= ImGuiKey_RightSuper)
						{
							continue;
						}

						cancel = ImGui::IsKeyPressed(ImGuiKey(key), false);
					}
				}

				deleteOpened = false;

				if (cancel
				||  View::Action::None != view.m_action
				||  view.m_fileList.isEmpty()
				||  !view.m_delete)
				{
					view.m_delete = false;
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}

			imguiEndFrame();

			if (View::Action::None != view.m_action)
			{
				const View::Action::Enum action = view.m_action;
				view.m_action = View::Action::None;

				if (!view.m_fileList.isEmpty() )
				{
					bx::FilePath fp = view.m_path;
					fp.join(view.m_fileList[view.m_fileIndex].getCPtr() );

					if (videoOwnsTexture)
					{
						videoPlayer.close();
						videoOwnsTexture = false;
						texture = BGFX_INVALID_HANDLE;
					}
					else if (bgfx::isValid(texture) )
					{
						bgfx::destroy(texture);
						texture = BGFX_INVALID_HANDLE;
					}

					bx::Error err;
					const bool result = View::Action::Trash == action
						? bx::moveToTrash(fp, &err)
						: bx::remove(fp, &err)
						;

					if (result)
					{
						view.m_fileList.remove(view.m_fileIndex, bx::kOrdered);

						if (view.m_fileIndex >= view.m_fileList.getCount() )
						{
							view.m_fileIndex = bx::satSub<uint32_t>(view.m_fileList.getCount(), 1u);
						}
					}
					else
					{
						const bx::StringView& msg = err.getMessage();
						bx::printf("Failed to delete %s: %S\n", fp.getCPtr(), &msg);
					}

					fileIndex = UINT32_MAX;

					if (view.m_fileList.isEmpty() )
					{
						entry::setWindowTitle(entry::kDefaultWindowHandle, "texturev");
					}
				}
			}

			if (view.m_fileIndex != fileIndex
			&&  0 != view.m_fileList.getCount() )
			{
				fileIndex = view.m_fileIndex;

				bx::FilePath fp = view.m_path;
				fp.join(view.m_fileList[view.m_fileIndex].getCPtr() );

				const bool nextIsVideo = VideoPlayer::isVideoFile(fp);

				if (videoOwnsTexture)
				{
					videoPlayer.close();
					videoOwnsTexture = false;
					texture = BGFX_INVALID_HANDLE;
				}
				else if (bgfx::isValid(texture) )
				{
					bgfx::destroy(texture);
					texture = BGFX_INVALID_HANDLE;
				}

				const int desiredBinding = nextIsVideo ? Binding::Video : Binding::View;
				const bool modalOpen = view.m_help || view.m_about || view.m_delete;
				if (desiredBinding != playbackBinding && !modalOpen)
				{
					inputRemoveBindings(s_bindingName[playbackBinding]);
					inputAddBindings(s_bindingName[desiredBinding], s_binding[desiredBinding]);
				}
				playbackBinding = desiredBinding;

				bx::StringBuilder title;

				if (nextIsVideo)
				{
					if (videoPlayer.open(fp.getCPtr() ) )
					{
						texture = videoPlayer.texture();
						videoOwnsTexture = true;

						view.m_textureInfo =
						{
							.format       = videoPlayer.format(),
							.storageSize  = 0,
							.width        = uint16_t(videoPlayer.width() ),
							.height       = uint16_t(videoPlayer.height() ),
							.depth        = 1,
							.numLayers    = 1,
							.numMips      = 1,
							.bitsPerPixel = 32,
							.cubeMap      = false,
						};
						view.m_inLinear = false;

						cmdExec("view orientation\nview orientation z 0");

						title.addPrintf("%s (%d x %d, video, %5.2fs)"
							, fp.getCPtr()
							, view.m_textureInfo.width
							, view.m_textureInfo.height
							, double(videoPlayer.durationUs() ) * 1e-6
							);
					}
					else
					{
						title.addPrintf("Failed to load %s!", filePath);
					}
				}
				else
				{
					bimg::Orientation::Enum orientation;
					bx::Error loadErr;
					texture = loadTexture(fp.getCPtr()
						, 0
						| BGFX_SAMPLER_U_CLAMP
						| BGFX_SAMPLER_V_CLAMP
						| BGFX_SAMPLER_W_CLAMP
						, 0
						, &view.m_textureInfo
						, &orientation
						, &loadErr
						);

					bimg::TextureFormat::Enum format = bimg::TextureFormat::Enum(view.m_textureInfo.format);

					if (format < bimg::TextureFormat::Count)
					{
						view.m_inLinear = bimg::isFloat(format);

						switch (orientation)
						{
						default:
						case bimg::Orientation::R0:        cmdExec("view orientation\nview orientation z    0"); break;
						case bimg::Orientation::R90:       cmdExec("view orientation\nview orientation z  -90"); break;
						case bimg::Orientation::R180:      cmdExec("view orientation\nview orientation z -180"); break;
						case bimg::Orientation::R270:      cmdExec("view orientation\nview orientation z -270"); break;
						case bimg::Orientation::HFlip:     cmdExec("view orientation\nview orientation x -180"); break;
						case bimg::Orientation::HFlipR90:  cmdExec("view orientation\nview orientation z  -90\nview orientation x -180");  break;
						case bimg::Orientation::HFlipR270: cmdExec("view orientation\nview orientation z -270\nview orientation x -180"); break;
						case bimg::Orientation::VFlip:     cmdExec("view orientation\nview orientation y -180"); break;
						}
					}

					if (!loadErr.isOk() )
					{
						const bx::StringView& msg = loadErr.getMessage();
						title.addPrintf("Failed to load %s: %S", filePath, &msg);
						bx::printf("Failed to load %s: %S\n", filePath, &msg);
					}
					else
					{
						const char* name = "";
						if (view.m_textureInfo.cubeMap)
						{
							name = " CubeMap";
						}
						else if (1 < view.m_textureInfo.depth)
						{
							name = " 3D";
							view.m_textureInfo.numLayers = view.m_textureInfo.depth;
						}
						else if (1 < view.m_textureInfo.numLayers)
						{
							name = " 2D Array";
						}

						title.addPrintf("%s (%d x %d%s, mips: %d, layers %d, %s)"
							, fp.getCPtr()
							, view.m_textureInfo.width
							, view.m_textureInfo.height
							, name
							, view.m_textureInfo.numMips
							, view.m_textureInfo.numLayers
							, bimg::getName(bimg::TextureFormat::Enum(view.m_textureInfo.format) )
							);
					}
				}

				entry::setWindowTitle(entry::kDefaultWindowHandle, title.getView().getPtr() );
			}

			const int64_t now = bx::getHPCounter();
			static int64_t last = now;
			const int64_t frameTime = now - last;
			last = now;
			const double freq = double(bx::getHPFrequency() );

			time += (float)(frameTime*speed/freq);

			float transitionTime = dragging ? 0.0f : 0.25f*view.m_transitionTime;

			posx.set(view.m_posx, transitionTime);
			posy.set(view.m_posy, transitionTime);

			float ortho[16];

			bx::mtxOrtho(
				  ortho
				, 0.0f
				, float(view.m_width)
				, float(view.m_height)
				, 0.0f
				, 0.0f
				, 1000.0f
				, 0.0f
				, caps->homogeneousDepth
				);
			bgfx::setViewTransform(BACKGROUND_VIEW_ID, NULL, ortho);
			bgfx::setViewRect(BACKGROUND_VIEW_ID, 0, 0, uint16_t(view.m_width), uint16_t(view.m_height) );

			setGeometry(Geometry::Quad
				, 0
				, 0
				, view.m_width
				, view.m_height
				, view.m_alpha || !bgfx::isValid(texture) ? UINT32_MAX : 0
				, float(view.m_width )/float(checkerBoardSize)
				, float(view.m_height)/float(checkerBoardSize)
				);
			bgfx::setTexture(0
				, s_texColor
				, checkerBoard
				);
			bgfx::setState(0
				| BGFX_STATE_WRITE_RGB
				| BGFX_STATE_WRITE_A
				);
			bgfx::submit(BACKGROUND_VIEW_ID
				, textureProgram
				);

			float px = posx.getValue();
			float py = posy.getValue();
			bx::mtxOrtho(
				  ortho
				, px-view.m_width/2.0f
				, px+view.m_width/2.0f
				, py+view.m_height/2.0f
				, py-view.m_height/2.0f
				, -10.0f
				,  10.0f
				, 0.0f
				, caps->homogeneousDepth
				);
			bgfx::setViewTransform(IMAGE_VIEW_ID, NULL, ortho);
			bgfx::setViewRect(IMAGE_VIEW_ID, 0, 0, uint16_t(view.m_width), uint16_t(view.m_height) );

			bgfx::dbgTextClear();

			float orientation[16];
			bx::mtxRotateXYZ(orientation, rotateY.getValue()+view.m_flipH, rotateX.getValue()+view.m_flipV, rotateZ.getValue()+view.m_orientation);

			if (view.m_fit)
			{
				const bx::Vec3 wh = { float(view.m_textureInfo.width), float(view.m_textureInfo.height), 0.0f };
				const bx::Vec3 result = bx::round(bx::abs(bx::mul(wh, orientation) ) );

				scale.set(bx::min(float(view.m_width)  / result.x
					,             float(view.m_height) / result.y)
					, 0.1f*view.m_transitionTime
					);
			}
			else
			{
				scale.set(1.0f, 0.1f*view.m_transitionTime);
			}

			zoom.set(view.m_zoom, transitionTime);
			rotateX.set(view.m_rotate[0], transitionTime);
			rotateY.set(view.m_rotate[1], transitionTime);
			rotateZ.set(view.m_rotate[2], transitionTime);
			angx.set(view.m_angx, transitionTime);
			angy.set(view.m_angy, transitionTime);

			float ss = scale.getValue()
				* zoom.getValue()
				;

			setGeometry(view.m_textureInfo.cubeMap ? view.m_cubeMapGeo : Geometry::Quad
				, -int(view.m_textureInfo.width  * ss)/2
				, -int(view.m_textureInfo.height * ss)/2
				,  int(view.m_textureInfo.width  * ss)
				,  int(view.m_textureInfo.height * ss)
				, view.m_abgr
				);

			bgfx::setTransform(orientation);

			float mtx[16];
			bx::mtxRotateXY(mtx, angx.getValue(), angy.getValue() );
			bgfx::setUniform(u_mtx, mtx);

			mip.set(float(view.m_mip), 0.5f*view.m_transitionTime);
			layer.set(float(view.m_layer), 0.25f*view.m_transitionTime);
			ev.set(view.m_ev, 0.5f*view.m_transitionTime);

			float params[4] = { mip.getValue(), layer.getValue(), view.m_inLinear ? 1.0f : 0.0f, ev.getValue() };
			if (1 < view.m_textureInfo.depth)
			{
				params[1] = layer.getValue()/float(bx::max(1, view.m_textureInfo.depth >> view.m_mip) );
			}

			bgfx::setUniform(u_params0, params);

			float params1[4] = { float(view.m_outputFormat), 80.0f, 0.0, 0.0f };
			bgfx::setUniform(u_params1, params1);

			const uint32_t textureFlags = 0
				| BGFX_SAMPLER_U_CLAMP
				| BGFX_SAMPLER_V_CLAMP
				| BGFX_SAMPLER_W_CLAMP
				| (view.m_filter ? 0 : 0
				| BGFX_SAMPLER_MIN_POINT
				| BGFX_SAMPLER_MIP_POINT
				| BGFX_SAMPLER_MAG_POINT
				  )
				;

			bgfx::setTexture(0
				, s_texColor
				, texture
				, textureFlags
				);
			bgfx::setState(0
				| BGFX_STATE_WRITE_RGB
				| BGFX_STATE_WRITE_A
				| (view.m_alpha ? BGFX_STATE_BLEND_ALPHA : BGFX_STATE_NONE)
				);

			bgfx:: ProgramHandle program = textureProgram;
			if (1 < view.m_textureInfo.depth)
			{
				program = texture3DProgram;
			}
			else if (view.m_textureInfo.cubeMap)
			{
				program = Geometry::Quad == view.m_cubeMapGeo
					? textureCubeProgram
					: textureCube2Program
					;
			}
			else if (1 < view.m_textureInfo.numLayers)
			{
				program = textureArrayProgram;
			}
			else if (view.m_sdf)
			{
				if (8 < bimg::getBitsPerPixel(bimg::TextureFormat::Enum(view.m_textureInfo.format) ) )
				{
					program = textureMsdfProgram;
				}
				else
				{
					program = textureSdfProgram;
				}
			}

			if (bgfx::isValid(texture) )
			{
				bgfx::submit(IMAGE_VIEW_ID, program);
			}
			else
			{
				bgfx::discard();
			}

			if (videoPlayer.isOpen() )
			{
				videoPlayer.tick();
			}

			bgfx::frame();

			// Slow down when nothing is animating...
			if (!dragging
			&&  !anyActive()
			&&  !videoPlayer.isOpen() )
			{
				bx::sleep(100);
			}
		}
	}

	if (videoOwnsTexture)
	{
		videoPlayer.close();
		texture = BGFX_INVALID_HANDLE;
	}
	else if (bgfx::isValid(texture) )
	{
		bgfx::destroy(texture);
	}

	bgfx::destroy(checkerBoard);
	bgfx::destroy(s_texColor);
	bgfx::destroy(u_mtx);
	bgfx::destroy(u_params0);
	bgfx::destroy(u_params1);
	bgfx::destroy(textureProgram);
	bgfx::destroy(textureArrayProgram);
	bgfx::destroy(textureCubeProgram);
	bgfx::destroy(textureCube2Program);
	bgfx::destroy(textureSdfProgram);
	bgfx::destroy(textureMsdfProgram);
	bgfx::destroy(texture3DProgram);

	imguiDestroy();

	bgfx::shutdown();

	return exitcode;
}
