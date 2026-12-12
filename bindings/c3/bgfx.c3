/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

/*
 *
 * AUTO GENERATED! DO NOT EDIT!
 *
 */
module bgfx;

constdef StateFlags : inline ulong
{
	// Enable R write.
	WRITER                 = 0x0000000000000001,

	// Enable G write.
	WRITEG                 = 0x0000000000000002,

	// Enable B write.
	WRITEB                 = 0x0000000000000004,

	// Enable alpha write.
	WRITEA                 = 0x0000000000000008,

	// Enable depth write.
	WRITEZ                 = 0x0000004000000000,

	// Enable RGB write.
	WRITERGB               = 0x0000000000000007,

	// Write all channels mask.
	WRITEMASK              = 0x000000400000000f,

	// Enable depth test, less.
	DEPTHTESTLESS          = 0x0000000000000010,

	// Enable depth test, less or equal.
	DEPTHTESTLEQUAL        = 0x0000000000000020,

	// Enable depth test, equal.
	DEPTHTESTEQUAL         = 0x0000000000000030,

	// Enable depth test, greater or equal.
	DEPTHTESTGEQUAL        = 0x0000000000000040,

	// Enable depth test, greater.
	DEPTHTESTGREATER       = 0x0000000000000050,

	// Enable depth test, not equal.
	DEPTHTESTNOTEQUAL      = 0x0000000000000060,

	// Enable depth test, never.
	DEPTHTESTNEVER         = 0x0000000000000070,

	// Enable depth test, always.
	DEPTHTESTALWAYS        = 0x0000000000000080,
	DEPTHTESTSHIFT         = 4,
	DEPTHTESTMASK          = 0x00000000000000f0,

	// 0, 0, 0, 0
	BLENDZERO              = 0x0000000000001000,

	// 1, 1, 1, 1
	BLENDONE               = 0x0000000000002000,

	// Rs, Gs, Bs, As
	BLENDSRCCOLOR          = 0x0000000000003000,

	// 1-Rs, 1-Gs, 1-Bs, 1-As
	BLENDINVSRCCOLOR       = 0x0000000000004000,

	// As, As, As, As
	BLENDSRCALPHA          = 0x0000000000005000,

	// 1-As, 1-As, 1-As, 1-As
	BLENDINVSRCALPHA       = 0x0000000000006000,

	// Ad, Ad, Ad, Ad
	BLENDDSTALPHA          = 0x0000000000007000,

	// 1-Ad, 1-Ad, 1-Ad ,1-Ad
	BLENDINVDSTALPHA       = 0x0000000000008000,

	// Rd, Gd, Bd, Ad
	BLENDDSTCOLOR          = 0x0000000000009000,

	// 1-Rd, 1-Gd, 1-Bd, 1-Ad
	BLENDINVDSTCOLOR       = 0x000000000000a000,

	// f, f, f, 1; f = min(As, 1-Ad)
	BLENDSRCALPHASAT       = 0x000000000000b000,

	// Blend factor
	BLENDFACTOR            = 0x000000000000c000,

	// 1-Blend factor
	BLENDINVFACTOR         = 0x000000000000d000,
	BLENDSHIFT             = 12,
	BLENDMASK              = 0x000000000ffff000,

	// Blend add: src + dst.
	BLENDEQUATIONADD       = 0x0000000000000000,

	// Blend subtract: src - dst.
	BLENDEQUATIONSUB       = 0x0000000010000000,

	// Blend reverse subtract: dst - src.
	BLENDEQUATIONREVSUB    = 0x0000000020000000,

	// Blend min: min(src, dst).
	BLENDEQUATIONMIN       = 0x0000000030000000,

	// Blend max: max(src, dst).
	BLENDEQUATIONMAX       = 0x0000000040000000,
	BLENDEQUATIONSHIFT     = 28,
	BLENDEQUATIONMASK      = 0x00000003f0000000,

	// Cull clockwise triangles.
	CULLCW                 = 0x0000001000000000,

	// Cull counter-clockwise triangles.
	CULLCCW                = 0x0000002000000000,
	CULLSHIFT              = 36,
	CULLMASK               = 0x0000003000000000,
	ALPHAREFSHIFT          = 40,
	ALPHAREFMASK           = 0x0000ff0000000000,

	// Tristrip.
	PTTRISTRIP             = 0x0001000000000000,

	// Lines.
	PTLINES                = 0x0002000000000000,

	// Line strip.
	PTLINESTRIP            = 0x0003000000000000,

	// Points.
	PTPOINTS               = 0x0004000000000000,
	PTSHIFT                = 48,
	PTMASK                 = 0x0007000000000000,
	POINTSIZESHIFT         = 52,
	POINTSIZEMASK          = 0x00f0000000000000,

	// Enable MSAA rasterization.
	MSAA                   = 0x0100000000000000,

	// Enable line AA rasterization.
	LINEAA                 = 0x0200000000000000,

	// Enable conservative rasterization.
	CONSERVATIVERASTER     = 0x0400000000000000,

	// No state.
	NONE                   = 0x0000000000000000,

	// Front counter-clockwise (default is clockwise).
	FRONTCCW               = 0x0000008000000000,

	// Enable blend independent.
	BLENDINDEPENDENT       = 0x0000000400000000,

	// Enable alpha to coverage.
	BLENDALPHATOCOVERAGE   = 0x0000000800000000,

	// Default state is write to RGB, alpha, and depth with depth test less enabled, with clockwise
	// culling and MSAA (when writing into MSAA frame buffer, otherwise this flag is ignored).
	DEFAULT                = 0x010000500000001f,
	MASK                   = 0xffffffffffffffff,
	RESERVEDSHIFT          = 61,
	RESERVEDMASK           = 0xe000000000000000,
}

constdef StencilFlags : inline uint
{
	FUNCREFSHIFT           = 0,
	FUNCREFMASK            = 0x000000ff,
	FUNCRMASKSHIFT         = 8,
	FUNCRMASKMASK          = 0x0000ff00,

	// No stencil test.
	NONE                   = 0x0000ff00,

	// Stencil front or back mask.
	MASK                   = 0xffffffff,

	// Enable stencil test, less.
	TESTLESS               = 0x00010000,

	// Enable stencil test, less or equal.
	TESTLEQUAL             = 0x00020000,

	// Enable stencil test, equal.
	TESTEQUAL              = 0x00030000,

	// Enable stencil test, greater or equal.
	TESTGEQUAL             = 0x00040000,

	// Enable stencil test, greater.
	TESTGREATER            = 0x00050000,

	// Enable stencil test, not equal.
	TESTNOTEQUAL           = 0x00060000,

	// Enable stencil test, never.
	TESTNEVER              = 0x00070000,

	// Enable stencil test, always.
	TESTALWAYS             = 0x00080000,
	TESTSHIFT              = 16,
	TESTMASK               = 0x000f0000,

	// Zero.
	OPFAILSZERO            = 0x00000000,

	// Keep.
	OPFAILSKEEP            = 0x00100000,

	// Replace.
	OPFAILSREPLACE         = 0x00200000,

	// Increment and wrap.
	OPFAILSINCR            = 0x00300000,

	// Increment and clamp.
	OPFAILSINCRSAT         = 0x00400000,

	// Decrement and wrap.
	OPFAILSDECR            = 0x00500000,

	// Decrement and clamp.
	OPFAILSDECRSAT         = 0x00600000,

	// Invert.
	OPFAILSINVERT          = 0x00700000,
	OPFAILSSHIFT           = 20,
	OPFAILSMASK            = 0x00f00000,

	// Zero.
	OPFAILZZERO            = 0x00000000,

	// Keep.
	OPFAILZKEEP            = 0x01000000,

	// Replace.
	OPFAILZREPLACE         = 0x02000000,

	// Increment and wrap.
	OPFAILZINCR            = 0x03000000,

	// Increment and clamp.
	OPFAILZINCRSAT         = 0x04000000,

	// Decrement and wrap.
	OPFAILZDECR            = 0x05000000,

	// Decrement and clamp.
	OPFAILZDECRSAT         = 0x06000000,

	// Invert.
	OPFAILZINVERT          = 0x07000000,
	OPFAILZSHIFT           = 24,
	OPFAILZMASK            = 0x0f000000,

	// Zero.
	OPPASSZZERO            = 0x00000000,

	// Keep.
	OPPASSZKEEP            = 0x10000000,

	// Replace.
	OPPASSZREPLACE         = 0x20000000,

	// Increment and wrap.
	OPPASSZINCR            = 0x30000000,

	// Increment and clamp.
	OPPASSZINCRSAT         = 0x40000000,

	// Decrement and wrap.
	OPPASSZDECR            = 0x50000000,

	// Decrement and clamp.
	OPPASSZDECRSAT         = 0x60000000,

	// Invert.
	OPPASSZINVERT          = 0x70000000,
	OPPASSZSHIFT           = 28,
	OPPASSZMASK            = 0xf0000000,
}

constdef ClearFlags : inline ushort
{
	// No clear flags.
	NONE                   = 0x0000,

	// Clear color.
	COLOR                  = 0x0001,

	// Clear depth.
	DEPTH                  = 0x0002,

	// Clear stencil.
	STENCIL                = 0x0004,

	// Discard frame buffer attachment 0.
	DISCARDCOLOR_0         = 0x0008,

	// Discard frame buffer attachment 1.
	DISCARDCOLOR_1         = 0x0010,

	// Discard frame buffer attachment 2.
	DISCARDCOLOR_2         = 0x0020,

	// Discard frame buffer attachment 3.
	DISCARDCOLOR_3         = 0x0040,

	// Discard frame buffer attachment 4.
	DISCARDCOLOR_4         = 0x0080,

	// Discard frame buffer attachment 5.
	DISCARDCOLOR_5         = 0x0100,

	// Discard frame buffer attachment 6.
	DISCARDCOLOR_6         = 0x0200,

	// Discard frame buffer attachment 7.
	DISCARDCOLOR_7         = 0x0400,

	// Discard frame buffer depth attachment.
	DISCARDDEPTH           = 0x0800,

	// Discard frame buffer stencil attachment.
	DISCARDSTENCIL         = 0x1000,
	DISCARDCOLORMASK       = 0x07f8,
	DISCARDMASK            = 0x1ff8,
}

constdef DiscardFlags : inline uint
{
	// Preserve everything.
	NONE                   = 0x00000000,

	// Discard texture sampler and buffer bindings.
	BINDINGS               = 0x00000001,

	// Discard index buffer.
	INDEXBUFFER            = 0x00000002,

	// Discard instance data.
	INSTANCEDATA           = 0x00000004,

	// Discard state and uniform bindings.
	STATE                  = 0x00000008,

	// Discard transform.
	TRANSFORM              = 0x00000010,

	// Discard vertex streams.
	VERTEXSTREAMS          = 0x00000020,

	// Discard all states.
	ALL                    = 0x000000ff,
}

constdef DebugFlags : inline uint
{
	// No debug.
	NONE                   = 0x00000000,

	// Enable wireframe for all primitives.
	WIREFRAME              = 0x00000001,

	// Enable infinitely fast hardware test. No draw calls will be submitted to driver.
	// It's useful when profiling to quickly assess bottleneck between CPU and GPU.
	IFH                    = 0x00000002,

	// Enable statistics display.
	STATS                  = 0x00000004,

	// Enable debug text display.
	TEXT                   = 0x00000008,

	// Enable profiler. This causes per-view statistics to be collected, available through `bgfx::Stats::ViewStats`. This is unrelated to the profiler functions in `bgfx::CallbackI`.
	PROFILER               = 0x00000010,
}

constdef DiagnosticFlags : inline uint
{
	// No diagnostics.
	NONE                   = 0x00000000,

	// Report informational debug layer messages, not only warnings and errors.
	// Requires `Init::debug`.
	VERBOSE                = 0x00000001,

	// Enable GPU-based validation (D3D12 GPU-based validation, Vulkan GPU-assisted
	// validation). Requires `Init::debug`.
	GPUVALIDATION          = 0x00000002,

	// Enable queue synchronization validation (D3D12 synchronized command queue
	// validation, Vulkan synchronization validation). Requires `Init::debug`.
	SYNCVALIDATION         = 0x00000004,

	// Wait for the GPU to finish each submitted command buffer before recording
	// the next one.
	SERIALIZE              = 0x00000008,

	// Check that the type of every fragment shader output a draw call writes matches
	// the frame buffer attachment it's written to. Requires `Init::debug`.
	DRAWVALIDATION         = 0x00000010,
}

constdef BufferFlags : inline ushort
{
	NONE                   = 0x0000,

	// Buffer will be read by shader.
	COMPUTEREAD            = 0x0100,

	// Buffer will be used for writing.
	COMPUTEWRITE           = 0x0200,

	// Buffer will be used for storing draw indirect commands.
	DRAWINDIRECT           = 0x0400,

	// Allow dynamic index/vertex buffer resize during update.
	ALLOWRESIZE            = 0x0800,

	// Index buffer contains 32-bit indices.
	INDEX32                = 0x1000,
	COMPUTEREADWRITE       = 0x0300,
}

constdef TextureFlags : inline ulong
{
	NONE                   = 0x0000000000000000,

	// Texture will be used for MSAA sampling.
	MSAASAMPLE             = 0x0000000800000000,

	// Render target no MSAA.
	RT                     = 0x0000001000000000,

	// Texture will be used for compute write.
	COMPUTEWRITE           = 0x0000100000000000,

	// Sample texture as sRGB.
	SRGB                   = 0x0000200000000000,

	// Texture will be used as blit destination.
	BLITDST                = 0x0000400000000000,

	// Texture will be used for read back from GPU.
	READBACK               = 0x0000800000000000,

	// Render target's contents are kept only within a render pass:
	// not loaded, not stored (a multisampled one is still resolved).
	// Its memory is not allocated where the renderer can do without it.
	RTTRANSIENT            = 0x0000010000000000,

	// Texture is shared with other device or other process.
	EXTERNALSHARED         = 0x0001000000000000,

	// Texture may be sampled and rendered with either sRGB-ness,
	// not just the one implied by its format. Every bind and
	// attachment must then state the encoding it wants (see
	// `BGFX_SAMPLER_SRGB`, `BGFX_ATTACHMENT_SRGB`). Costs nothing
	// until used, but may disable texture compression on some
	// hardware.
	SRGBMUTABLE            = 0x0040000000000000,
	RESERVEDSHIFT          = 60,
	RESERVEDMASK           = 0xf000000000000000,

	// Render target MSAAx2 mode.
	RTMSAAX2               = 0x0000002000000000,

	// Render target MSAAx4 mode.
	RTMSAAX4               = 0x0000003000000000,

	// Render target MSAAx8 mode.
	RTMSAAX8               = 0x0000004000000000,

	// Render target MSAAx16 mode.
	RTMSAAX16              = 0x0000005000000000,
	RTMSAASHIFT            = 36,
	RTMSAAMASK             = 0x0000007000000000,

	// Render target will be used for writing
	RTWRITEONLY            = 0x0000008000000000,
	RTSHIFT                = 36,
	RTMASK                 = 0x000000f000000000,
	MIPCOUNTSHIFT          = 49,
	MIPCOUNTMASK           = 0x003e000000000000,
}

constdef SamplerFlags : inline uint
{
	// Wrap U mode: Mirror
	UMIRROR                = 0x00000001,

	// Wrap U mode: Clamp
	UCLAMP                 = 0x00000002,

	// Wrap U mode: Border
	UBORDER                = 0x00000003,
	USHIFT                 = 0,
	UMASK                  = 0x00000003,

	// Wrap V mode: Mirror
	VMIRROR                = 0x00000004,

	// Wrap V mode: Clamp
	VCLAMP                 = 0x00000008,

	// Wrap V mode: Border
	VBORDER                = 0x0000000c,
	VSHIFT                 = 2,
	VMASK                  = 0x0000000c,

	// Wrap W mode: Mirror
	WMIRROR                = 0x00000010,

	// Wrap W mode: Clamp
	WCLAMP                 = 0x00000020,

	// Wrap W mode: Border
	WBORDER                = 0x00000030,
	WSHIFT                 = 4,
	WMASK                  = 0x00000030,

	// Min sampling mode: Point
	MINPOINT               = 0x00000040,

	// Min sampling mode: Anisotropic
	MINANISOTROPIC         = 0x00000080,
	MINSHIFT               = 6,
	MINMASK                = 0x000000c0,

	// Mag sampling mode: Point
	MAGPOINT               = 0x00000100,

	// Mag sampling mode: Anisotropic
	MAGANISOTROPIC         = 0x00000200,
	MAGSHIFT               = 8,
	MAGMASK                = 0x00000300,

	// Mip sampling mode: Point
	MIPPOINT               = 0x00000400,
	MIPSHIFT               = 10,
	MIPMASK                = 0x00000400,

	// Compare when sampling depth texture: less.
	COMPARELESS            = 0x00010000,

	// Compare when sampling depth texture: less or equal.
	COMPARELEQUAL          = 0x00020000,

	// Compare when sampling depth texture: equal.
	COMPAREEQUAL           = 0x00030000,

	// Compare when sampling depth texture: greater or equal.
	COMPAREGEQUAL          = 0x00040000,

	// Compare when sampling depth texture: greater.
	COMPAREGREATER         = 0x00050000,

	// Compare when sampling depth texture: not equal.
	COMPARENOTEQUAL        = 0x00060000,

	// Compare when sampling depth texture: never.
	COMPARENEVER           = 0x00070000,

	// Compare when sampling depth texture: always.
	COMPAREALWAYS          = 0x00080000,
	COMPARESHIFT           = 16,
	COMPAREMASK            = 0x000f0000,
	BORDERCOLORSHIFT       = 24,
	BORDERCOLORMASK        = 0x0f000000,
	RESERVEDSHIFT          = 28,
	RESERVEDMASK           = 0xf0000000,
	NONE                   = 0x00000000,

	// Sample stencil instead of depth.
	SAMPLESTENCIL          = 0x00100000,

	// Sample with sRGB conversion; absence of this flag samples
	// without it. Only affects textures created
	// `BGFX_TEXTURE_SRGB_MUTABLE`, which must state the encoding
	// explicitly on every bind; ignored for any other texture.
	SRGB                   = 0x00200000,
	POINT                  = 0x00000540,
	UVWMIRROR              = 0x00000015,
	UVWCLAMP               = 0x0000002a,
	UVWBORDER              = 0x0000003f,
	BITSMASK               = 0x000f07ff,
}

constdef ResetFlags : inline uint
{
	// Enable 2x MSAA.
	MSAAX2                 = 0x00000010,

	// Enable 4x MSAA.
	MSAAX4                 = 0x00000020,

	// Enable 8x MSAA.
	MSAAX8                 = 0x00000030,

	// Enable 16x MSAA.
	MSAAX16                = 0x00000040,
	MSAASHIFT              = 4,
	MSAAMASK               = 0x00000070,

	// No reset flags.
	NONE                   = 0x00000000,

	// Not supported yet.
	FULLSCREEN             = 0x00000001,

	// Enable V-Sync.
	VSYNC                  = 0x00000080,

	// Turn on/off max anisotropy.
	MAXANISOTROPY          = 0x00000100,

	// Begin screen capture.
	CAPTURE                = 0x00000200,

	// Flush rendering after submitting to GPU.
	FLUSHAFTERRENDER       = 0x00002000,

	// This flag specifies where flip occurs. Default behaviour is that flip occurs
	// before rendering new frame. This flag only has effect when `BGFX_CONFIG_MULTITHREADED=0`.
	FLIPAFTERRENDER        = 0x00004000,

	// Enable sRGB backbuffer.
	SRGBBACKBUFFER         = 0x00008000,

	// Enable HDR10 rendering.
	HDR10                  = 0x00010000,

	// Enable HiDPI rendering.
	HIDPI                  = 0x00020000,

	// Suspend rendering.
	SUSPEND                = 0x00080000,

	// Transparent backbuffer. Availability depends on: `BGFX_CAPS_TRANSPARENT_BACKBUFFER`.
	TRANSPARENTBACKBUFFER  = 0x00100000,

	// Enable low latency mode (NVIDIA Reflex). Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
	LOWLATENCYON           = 0x00000400,

	// Enable low latency mode, and keep GPU clocks high even when GPU is mostly idle. Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
	LOWLATENCYBOOST        = 0x00000800,
	LOWLATENCYSHIFT        = 10,
	LOWLATENCYMASK         = 0x00000c00,
	FULLSCREENSHIFT        = 0,
	FULLSCREENMASK         = 0x00000001,
	RESERVEDSHIFT          = 31,
	RESERVEDMASK           = 0x80000000,
}

constdef SwapChainFlags : inline uint
{
	// Enable 2x MSAA.
	MSAAX2                 = 0x00000010,

	// Enable 4x MSAA.
	MSAAX4                 = 0x00000020,

	// Enable 8x MSAA.
	MSAAX8                 = 0x00000030,

	// Enable 16x MSAA.
	MSAAX16                = 0x00000040,
	MSAASHIFT              = 4,
	MSAAMASK               = 0x00000070,

	// No swap chain flags.
	NONE                   = 0x00000000,

	// Not supported yet.
	FULLSCREEN             = 0x00000001,

	// Enable sRGB backbuffer.
	SRGBBACKBUFFER         = 0x00008000,

	// Enable HDR10 rendering.
	HDR10                  = 0x00010000,

	// Enable HiDPI rendering.
	HIDPI                  = 0x00020000,

	// Transparent backbuffer. Availability depends on: `BGFX_CAPS_TRANSPARENT_BACKBUFFER`.
	TRANSPARENTBACKBUFFER  = 0x00100000,
	FULLSCREENSHIFT        = 0,
	FULLSCREENMASK         = 0x00000001,
}

constdef CapsFlags : inline ulong
{
	// Blend independent is supported.
	BLENDINDEPENDENT       = 0x0000000000000001,

	// Compute shaders are supported.
	COMPUTE                = 0x0000000000000002,

	// Conservative rasterization is supported.
	CONSERVATIVERASTER     = 0x0000000000000004,

	// Draw indirect is supported.
	DRAWINDIRECT           = 0x0000000000000008,

	// Draw indirect with indirect count is supported.
	DRAWINDIRECTCOUNT      = 0x0000000000000010,

	// Fragment ordering is available in fragment shader.
	FRAGMENTORDERING       = 0x0000000000000020,

	// Graphics debugger is present.
	GRAPHICSDEBUGGER       = 0x0000000000000040,

	// HDR10 rendering is supported.
	HDR10                  = 0x0000000000000080,

	// Image Read/Write is supported.
	IMAGERW                = 0x0000000000000100,

	// 32-bit indices are supported.
	INDEX32                = 0x0000000000000200,

	// Low latency mode (NVIDIA Reflex) is supported.
	LOWLATENCY             = 0x0000000000000400,

	// PrimitiveID is available in fragment shader.
	PRIMITIVEID            = 0x0000000000000800,

	// Renderer is on separate thread.
	RENDERERMULTITHREADED  = 0x0000000000001000,

	// 16-bit floats are supported in shaders.
	SHADERF16              = 0x0000000000002000,

	// Multiple windows are supported.
	SWAPCHAIN              = 0x0000000000004000,

	// Transient textures whose uses don't overlap share memory.
	TEXTUREALIASING        = 0x0000000000008000,

	// Cubemap texture array is supported.
	TEXTURECUBEARRAY       = 0x0000000000010000,

	// CPU direct access to GPU texture memory.
	TEXTUREDIRECTACCESS    = 0x0000000000020000,

	// External texture is supported.
	TEXTUREEXTERNAL        = 0x0000000000040000,

	// External shared texture is supported.
	TEXTUREEXTERNALSHARED  = 0x0000000000080000,

	// Transparent back buffer supported.
	TRANSPARENTBACKBUFFER  = 0x0000000000100000,

	// Variable Rate Shading
	VARIABLERATESHADING    = 0x0000000000200000,

	// Vertex attribute 10_10_10_2 is supported.
	VERTEXATTRIBUINT10     = 0x0000000000400000,

	// Hardware video decode is supported.
	VIDEODECODE            = 0x0000000000800000,

	// Viewport layer is available in vertex shader.
	VIEWPORTLAYERARRAY     = 0x0000000001000000,
}

constdef CapsFormatFlags : inline uint
{
	// Texture format is not supported.
	TEXTURENONE            = 0x00000000,

	// Texture format is supported.
	TEXTURE_2D             = 0x00000001,

	// Texture as sRGB format is supported.
	TEXTURE_2DSRGB         = 0x00000002,

	// Texture format is emulated.
	TEXTURE_2DEMULATED     = 0x00000004,

	// Texture format is supported.
	TEXTURE_3D             = 0x00000008,

	// Texture as sRGB format is supported.
	TEXTURE_3DSRGB         = 0x00000010,

	// Texture format is emulated.
	TEXTURE_3DEMULATED     = 0x00000020,

	// Texture format is supported.
	TEXTURECUBE            = 0x00000040,

	// Texture as sRGB format is supported.
	TEXTURECUBESRGB        = 0x00000080,

	// Texture format is emulated.
	TEXTURECUBEEMULATED    = 0x00000100,

	// Texture format can be used from vertex shader.
	TEXTUREVERTEX          = 0x00000200,

	// Texture format can be used as image and read from.
	TEXTUREIMAGEREAD       = 0x00000400,

	// Texture format can be used as image and written to.
	TEXTUREIMAGEWRITE      = 0x00000800,

	// Texture format can be used as frame buffer.
	TEXTUREFRAMEBUFFER     = 0x00001000,

	// Texture can be sampled as MSAA.
	TEXTUREMSAA            = 0x00002000,

	// Texture format supports auto-generated mips.
	TEXTUREMIPAUTOGEN      = 0x00004000,

	// Texture format can be used as back buffer format.
	TEXTUREBACKBUFFER      = 0x00008000,

	// Texture format can be used as video decode destination.
	TEXTUREVIDEODECODEDST  = 0x00010000,

	// Texture format can be used as MSAA frame buffer with 2 samples.
	TEXTUREFRAMEBUFFERMSAAX2 = 0x00020000,

	// Texture format can be used as MSAA frame buffer with 4 samples.
	TEXTUREFRAMEBUFFERMSAAX4 = 0x00040000,

	// Texture format can be used as MSAA frame buffer with 8 samples.
	TEXTUREFRAMEBUFFERMSAAX8 = 0x00080000,

	// Texture format can be used as MSAA frame buffer with 16 samples.
	TEXTUREFRAMEBUFFERMSAAX16 = 0x00100000,

	// Texture format can be used as MSAA frame buffer with any sample count.
	TEXTUREFRAMEBUFFERMSAA = 0x001e0000,
}

constdef CapsVideoCodecFlags : inline uint
{
	// Video codec is not supported.
	NONE                   = 0x00000000,

	// 8-bit sample depth is supported.
	BIT_8                  = 0x00000001,

	// 10-bit sample depth is supported.
	BIT_10                 = 0x00000002,

	// 12-bit sample depth is supported.
	BIT_12                 = 0x00000004,

	// 4:2:0 chroma subsampling is supported.
	CHROMA_420             = 0x00000008,

	// 4:2:2 chroma subsampling is supported.
	CHROMA_422             = 0x00000010,

	// 4:4:4 chroma subsampling is supported.
	CHROMA_444             = 0x00000020,
}

constdef VideoDecoderInitFlags : inline uint
{
	// No flags.
	NONE                   = 0x00000000,

	// Cache submitted access units in driver-managed memory keyed by `ptsUs` so the
	// presentation clock can revisit / loop without re-streaming. The cache is
	// unbounded: the app picks the total cache size implicitly by choosing how
	// many access units to submit. Without this flag access units are decoded once
	// and dropped (streaming default).
	RETAIN                 = 0x00000001,
}

constdef VideoDecodeFrameFlags : inline uint
{
	// No flags.
	NONE                   = 0x00000000,

	// First batch after a position change. The first access unit must be a clean IDR.
	// Driver flushes its DPB, queued access units, and reorder pool before decoding;
	// subsequent `presentationTimeUs` values may land anywhere (monotonicity is only
	// required between non-`Set` ticks).
	SET                    = 0x00000001,

	// Skip the picker dispatch for this call. Useful while bulk-loading access units
	// so the displayed picture isn't churned mid-load.
	NOBLIT                 = 0x00000002,

	// Marks the last access unit of the clip; permits eager pre-decode in idle time
	// and lets the picker emit the final frame without lookahead stalling.
	FINAL                  = 0x00000004,

	// When `presentationTimeUs` runs past the highest cached `ptsUs`, the picker
	// wraps modulo the cached pts range. Without this flag the picker freezes on
	// the last displayable picture.
	LOOP                   = 0x00000008,
}

constdef AttachmentFlags : inline uint
{
	// No attachment flags.
	NONE                   = 0x00000000,

	// Auto-generate mip maps on resolve.
	AUTOGENMIPS            = 0x00000001,

	// Bind the depth aspect read-only (read-only depth-stencil view) so the
	// attachment can be sampled as a texture in the same pass.
	READONLYDEPTH          = 0x00000002,

	// Bind the stencil aspect read-only.
	READONLYSTENCIL        = 0x00000004,

	// Render with sRGB conversion; absence of this flag renders without
	// it. Only affects textures created `BGFX_TEXTURE_SRGB_MUTABLE`,
	// which must state the encoding explicitly on every attachment;
	// ignored for any other texture.
	SRGB                   = 0x00000008,
}

constdef PciIdFlags : inline ushort
{
	// Autoselect adapter.
	NONE                   = 0x0000,

	// Software rasterizer.
	SOFTWARERASTERIZER     = 0x0001,

	// AMD adapter.
	AMD                    = 0x1002,

	// Apple adapter.
	APPLE                  = 0x106b,

	// ARM adapter.
	ARM                    = 0x13b5,

	// Google adapter.
	GOOGLE                 = 0x1ae0,

	// Imagination adapter.
	IMAGINATION            = 0x1010,

	// Intel adapter.
	INTEL                  = 0x8086,

	// Microsoft adapter.
	MICROSOFT              = 0x1414,

	// NVIDIA adapter.
	NVIDIA                 = 0x10de,

	// Qualcomm adapter.
	QUALCOMM               = 0x5143,
}

constdef CubeMapFlags : inline uint
{
	// Cubemap +x.
	POSITIVEX              = 0x00000000,

	// Cubemap -x.
	NEGATIVEX              = 0x00000001,

	// Cubemap +y.
	POSITIVEY              = 0x00000002,

	// Cubemap -y.
	NEGATIVEY              = 0x00000003,

	// Cubemap +z.
	POSITIVEZ              = 0x00000004,

	// Cubemap -z.
	NEGATIVEZ              = 0x00000005,
}

constdef FrameFlags : inline uint
{
	// No frame flags.
	NONE                   = 0x00000000,

	// Capture frame with graphics debugger.
	DEBUGCAPTURE           = 0x00000001,

	// Discard all draw calls.
	DISCARD                = 0x00000002,

	// Execute all rendering commands without presenting the backbuffer.
	FLUSH                  = 0x00000004,
}

enum Fatal : uint
{
	DEBUGCHECK,
	INVALIDSHADER,
	UNABLETOINITIALIZE,
	UNABLETOCREATETEXTURE,
	DEVICELOST,

	COUNT
}

enum RendererType : uint
{
	// No rendering.
	NOOP,

	// AGC
	AGC,

	// Direct3D 11.0
	DIRECT3D11,

	// Direct3D 12.0
	DIRECT3D12,

	// GNM
	GNM,

	// Metal
	METAL,

	// NVN
	NVN,

	// OpenGL ES 3.0+
	OPENGLES,

	// OpenGL 4.3+
	OPENGL,

	// Vulkan
	VULKAN,

	// WebGPU
	WEBGPU,

	COUNT
}

enum Access : uint
{
	// Read.
	READ,

	// Write.
	WRITE,

	// Read and write.
	READWRITE,

	COUNT
}

enum Attrib : uint
{
	// a_position
	POSITION,

	// a_normal
	NORMAL,

	// a_tangent
	TANGENT,

	// a_bitangent
	BITANGENT,

	// a_color0
	COLOR0,

	// a_color1
	COLOR1,

	// a_color2
	COLOR2,

	// a_color3
	COLOR3,

	// a_indices
	INDICES,

	// a_weight
	WEIGHT,

	// a_texcoord0
	TEXCOORD0,

	// a_texcoord1
	TEXCOORD1,

	// a_texcoord2
	TEXCOORD2,

	// a_texcoord3
	TEXCOORD3,

	// a_texcoord4
	TEXCOORD4,

	// a_texcoord5
	TEXCOORD5,

	// a_texcoord6
	TEXCOORD6,

	// a_texcoord7
	TEXCOORD7,

	// a_texcoord8
	TEXCOORD8,

	// a_texcoord9
	TEXCOORD9,

	// a_texcoord10
	TEXCOORD10,

	// a_texcoord11
	TEXCOORD11,

	// a_texcoord12
	TEXCOORD12,

	// a_texcoord13
	TEXCOORD13,

	// a_texcoord14
	TEXCOORD14,

	// a_texcoord15
	TEXCOORD15,

	COUNT
}

enum AttribType : uint
{
	// Int8
	INT8,

	// Uint8
	UINT8,

	// Uint10, availability depends on: `BGFX_CAPS_VERTEX_ATTRIB_UINT10`.
	UINT10,

	// Int16
	INT16,

	// Uint16
	UINT16,

	// Half.
	HALF,

	// Float
	FLOAT,

	// Int32
	INT32,

	// Uint32
	UINT32,

	COUNT
}

enum TextureFormat : uint
{
	// Block Compression 1. 5-bit R, 6-bit G, 5-bit B, 1-bit A. 4 BPP.
	BC1,

	// Block Compression 2. 5-bit R, 6-bit G, 5-bit B, 4-bit explicit A. 8 BPP.
	BC2,

	// Block Compression 3. 5-bit R, 6-bit G, 5-bit B, 8-bit interpolated A. 8 BPP.
	BC3,

	// Block Compression 4. Single 8-bit red channel, unsigned normalized. 4 BPP.
	BC4,

	// Block Compression 4. Single 8-bit red channel, signed normalized. 4 BPP.
	BC4S,

	// Block Compression 5. Two 8-bit channels (RG), unsigned normalized. 8 BPP.
	BC5,

	// Block Compression 5. Two 8-bit channels (RG), signed normalized. 8 BPP.
	BC5S,

	// Block Compression 6H. Three 16-bit floating-point channels (RGB), HDR. 8 BPP.
	BC6H,

	// Block Compression 6H. Three 16-bit unsigned floating-point channels (RGB), HDR. 8 BPP.
	BC6HU,

	// RGB 4-7 bits per color channel, 0-8 bits alpha. Block Compression 7. High-quality RGBA, 4-7 bits per color, 0-8 bits alpha. 8 BPP.
	BC7,

	// Ericsson Texture Compression 1. 8-bit per channel RGB. 4 BPP.
	ETC1,

	// Ericsson Texture Compression 2. 8-bit per channel RGB. 4 BPP.
	ETC2,

	// Ericsson Texture Compression 2 with full alpha. 8-bit per channel RGBA. 8 BPP.
	ETC2A,

	// Ericsson Texture Compression 2 with 1-bit punch-through alpha. 4 BPP.
	ETC2A1,

	// ETC2 Alpha Compression, single 11-bit red channel, unsigned normalized. 4 BPP.
	EACR11,

	// ETC2 Alpha Compression, single 11-bit red channel, signed normalized. 4 BPP.
	EACR11S,

	// ETC2 Alpha Compression, two 11-bit channels (RG), unsigned normalized. 8 BPP.
	EACRG11,

	// ETC2 Alpha Compression, two 11-bit channels (RG), signed normalized. 8 BPP.
	EACRG11S,

	// PowerVR Texture Compression v1. 3-channel RGB. 2 BPP.
	PTC12,

	// PowerVR Texture Compression v1. 3-channel RGB. 4 BPP.
	PTC14,

	// PowerVR Texture Compression v1. 4-channel RGBA. 2 BPP.
	PTC12A,

	// PowerVR Texture Compression v1. 4-channel RGBA. 4 BPP.
	PTC14A,

	// PowerVR Texture Compression v2. 4-channel RGBA. 2 BPP.
	PTC22,

	// PowerVR Texture Compression v2. 4-channel RGBA. 4 BPP.
	PTC24,

	// AMD Texture Compression. 3-channel RGB. 4 BPP.
	ATC,

	// AMD Texture Compression with explicit alpha. 4-channel RGBA. 8 BPP.
	ATCE,

	// AMD Texture Compression with interpolated alpha. 4-channel RGBA. 8 BPP.
	ATCI,

	// Adaptive Scalable Texture Compression, 4x4 block, RGBA. 8.00 BPP.
	ASTC4X4,

	// Adaptive Scalable Texture Compression, 5x4 block, RGBA. 6.40 BPP.
	ASTC5X4,

	// Adaptive Scalable Texture Compression, 5x5 block, RGBA. 5.12 BPP.
	ASTC5X5,

	// Adaptive Scalable Texture Compression, 6x5 block, RGBA. 4.27 BPP.
	ASTC6X5,

	// Adaptive Scalable Texture Compression, 6x6 block, RGBA. 3.56 BPP.
	ASTC6X6,

	// Adaptive Scalable Texture Compression, 8x5 block, RGBA. 3.20 BPP.
	ASTC8X5,

	// Adaptive Scalable Texture Compression, 8x6 block, RGBA. 2.67 BPP.
	ASTC8X6,

	// Adaptive Scalable Texture Compression, 8x8 block, RGBA. 2.00 BPP.
	ASTC8X8,

	// Adaptive Scalable Texture Compression, 10x5 block, RGBA. 2.56 BPP.
	ASTC10X5,

	// Adaptive Scalable Texture Compression, 10x6 block, RGBA. 2.13 BPP.
	ASTC10X6,

	// Adaptive Scalable Texture Compression, 10x8 block, RGBA. 1.60 BPP.
	ASTC10X8,

	// Adaptive Scalable Texture Compression, 10x10 block, RGBA. 1.28 BPP.
	ASTC10X10,

	// Adaptive Scalable Texture Compression, 12x10 block, RGBA. 1.07 BPP.
	ASTC12X10,

	// Adaptive Scalable Texture Compression, 12x12 block, RGBA. 0.89 BPP.
	ASTC12X12,

	// Compressed formats above.
	UNKNOWN,

	// 1-bit single-channel red. Monochrome, 1-bit per pixel. 1 BPP.
	R1,

	// 8-bit single-channel alpha, unsigned normalized. 8 BPP.
	A8,

	// 8-bit single-channel red, unsigned normalized. 8 BPP.
	R8,

	// 8-bit single-channel red, signed integer. 8 BPP.
	R8I,

	// 8-bit single-channel red, unsigned integer. 8 BPP.
	R8U,

	// 8-bit single-channel red, signed normalized. 8 BPP.
	R8S,

	// 16-bit single-channel red, unsigned normalized. 16 BPP.
	R16,

	// 16-bit single-channel red, signed integer. 16 BPP.
	R16I,

	// 16-bit single-channel red, unsigned integer. 16 BPP.
	R16U,

	// 16-bit single-channel red, half-precision floating point. 16 BPP.
	R16F,

	// 16-bit single-channel red, signed normalized. 16 BPP.
	R16S,

	// 32-bit single-channel red, signed integer. 32 BPP.
	R32I,

	// 32-bit single-channel red, unsigned integer. 32 BPP.
	R32U,

	// 32-bit single-channel red, full-precision floating point. 32 BPP.
	R32F,

	// Two 8-bit channels (red, green), unsigned normalized. 16 BPP.
	RG8,

	// Two 8-bit channels (red, green), signed integer. 16 BPP.
	RG8I,

	// Two 8-bit channels (red, green), unsigned integer. 16 BPP.
	RG8U,

	// Two 8-bit channels (red, green), signed normalized. 16 BPP.
	RG8S,

	// Two 16-bit channels (red, green), unsigned normalized. 32 BPP.
	RG16,

	// Two 16-bit channels (red, green), signed integer. 32 BPP.
	RG16I,

	// Two 16-bit channels (red, green), unsigned integer. 32 BPP.
	RG16U,

	// Two 16-bit channels (red, green), half-precision floating point. 32 BPP.
	RG16F,

	// Two 16-bit channels (red, green), signed normalized. 32 BPP.
	RG16S,

	// Two 32-bit channels (red, green), signed integer. 64 BPP.
	RG32I,

	// Two 32-bit channels (red, green), unsigned integer. 64 BPP.
	RG32U,

	// Two 32-bit channels (red, green), full-precision floating point. 64 BPP.
	RG32F,

	// Three 8-bit channels (red, green, blue), unsigned normalized. 24 BPP.
	RGB8,

	// Three 8-bit channels (red, green, blue), signed integer. 24 BPP.
	RGB8I,

	// Three 8-bit channels (red, green, blue), unsigned integer. 24 BPP.
	RGB8U,

	// Three 8-bit channels (red, green, blue), signed normalized. 24 BPP.
	RGB8S,

	// Shared-exponent RGB. 9 bits per RGB channel with a shared 5-bit exponent, floating point. 32 BPP.
	RGB9E5F,

	// Four 8-bit channels (blue, green, red, alpha), unsigned normalized. BGRA byte order. 32 BPP.
	BGRA8,

	// Four 8-bit channels (red, green, blue, alpha), unsigned normalized. 32 BPP.
	RGBA8,

	// Four 8-bit channels (red, green, blue, alpha), signed integer. 32 BPP.
	RGBA8I,

	// Four 8-bit channels (red, green, blue, alpha), unsigned integer. 32 BPP.
	RGBA8U,

	// Four 8-bit channels (red, green, blue, alpha), signed normalized. 32 BPP.
	RGBA8S,

	// Four 16-bit channels (red, green, blue, alpha), unsigned normalized. 64 BPP.
	RGBA16,

	// Four 16-bit channels (red, green, blue, alpha), signed integer. 64 BPP.
	RGBA16I,

	// Four 16-bit channels (red, green, blue, alpha), unsigned integer. 64 BPP.
	RGBA16U,

	// Four 16-bit channels (red, green, blue, alpha), half-precision floating point. 64 BPP.
	RGBA16F,

	// Four 16-bit channels (red, green, blue, alpha), signed normalized. 64 BPP.
	RGBA16S,

	// Four 32-bit channels (red, green, blue, alpha), signed integer. 128 BPP.
	RGBA32I,

	// Four 32-bit channels (red, green, blue, alpha), unsigned integer. 128 BPP.
	RGBA32U,

	// Four 32-bit channels (red, green, blue, alpha), full-precision floating point. 128 BPP.
	RGBA32F,

	// Packed 16-bit, 5-bit blue, 6-bit green, 5-bit red. BGR byte order, unsigned normalized. 16 BPP.
	B5G6R5,

	// Packed 16-bit, 5-bit red, 6-bit green, 5-bit blue. RGB byte order, unsigned normalized. 16 BPP.
	R5G6B5,

	// Packed 16-bit, 4-bit per channel (blue, green, red, alpha). BGRA byte order, unsigned normalized. 16 BPP.
	BGRA4,

	// Packed 16-bit, 4-bit per channel (red, green, blue, alpha), unsigned normalized. 16 BPP.
	RGBA4,

	// Packed 16-bit, 5-bit blue, 5-bit green, 5-bit red, 1-bit alpha. BGRA byte order, unsigned normalized. 16 BPP.
	BGR5A1,

	// Packed 16-bit, 5-bit red, 5-bit green, 5-bit blue, 1-bit alpha, unsigned normalized. 16 BPP.
	RGB5A1,

	// Packed 32-bit, 10-bit red, 10-bit green, 10-bit blue, 2-bit alpha, unsigned normalized. 32 BPP.
	RGB10A2,

	// Packed 32-bit, 10-bit red, 10-bit green, 10-bit blue, 2-bit alpha, unsigned integer. 32 BPP.
	RGB10A2U,

	// Packed 32-bit, 11-bit red, 11-bit green, 10-bit blue, unsigned floating point. No alpha. 32 BPP.
	RG11B10F,

	// Depth formats below.
	UNKNOWNDEPTH,

	// 16-bit depth, unsigned normalized. 16 BPP.
	D16,

	// 24-bit depth, unsigned normalized (stored as 32-bit with 8 bits unused). 32 BPP.
	D24,

	// 24-bit depth, unsigned normalized, with 8-bit stencil. 32 BPP.
	D24S8,

	// 32-bit depth, unsigned normalized. 32 BPP.
	D32,

	// 16-bit depth, floating point. 16 BPP.
	D16F,

	// 24-bit depth, floating point (stored as 32-bit). 32 BPP.
	D24F,

	// 32-bit depth, floating point. 32 BPP.
	D32F,

	// 32-bit depth, floating point, with 8-bit stencil (stored as 64-bit). 64 BPP.
	D32FS8,

	// 8-bit stencil only, no depth. 8 BPP.
	D0S8,

	COUNT
}

enum UniformType : uint
{
	// Sampler.
	SAMPLER,

	// Reserved, do not use.
	END,

	// 4 floats vector.
	VEC4,

	// 3x3 matrix.
	MAT3,

	// 4x4 matrix.
	MAT4,

	COUNT
}

enum UniformFreq : uint
{
	// Changing per draw call.
	DRAW,

	// Changing per view.
	VIEW,

	// Changing per frame.
	FRAME,

	COUNT
}

enum ColorSpace : uint
{
	// sRGB: BT.709 primaries, sRGB transfer function.
	SRGB,

	// Display P3: P3 primaries, D65 white point, sRGB transfer function.
	DISPLAYP3,

	// scRGB: BT.709 primaries, linear. 1.0 is SDR white, values above it are
	// brighter (HDR), values below 0.0 are colors outside of BT.709 gamut.
	// Needs floating point color format (`TextureFormat::RGBA16F`).
	SCRGB,

	// HDR10: BT.2020 primaries, SMPTE ST 2084 (PQ) transfer function. 1.0 is
	// 10000 cd/m^2. Needs at least 10-bit color format (`TextureFormat::RGB10A2`).
	BT2100PQ,

	// HLG: BT.2020 primaries, ARIB STD-B67 (HLG) transfer function. Needs at
	// least 10-bit color format (`TextureFormat::RGB10A2`).
	BT2100HLG,

	COUNT
}

enum BackbufferRatio : uint
{
	// Equal to the main window's backbuffer.
	EQUAL,

	// One half size of the main window's backbuffer.
	HALF,

	// One quarter size of the main window's backbuffer.
	QUARTER,

	// One eighth size of the main window's backbuffer.
	EIGHTH,

	// One sixteenth size of the main window's backbuffer.
	SIXTEENTH,

	// Double size of the main window's backbuffer.
	DOUBLE,

	COUNT
}

enum OcclusionQueryResult : uint
{
	// Query failed test.
	INVISIBLE,

	// Query passed test.
	VISIBLE,

	// Query result is not available yet.
	NORESULT,

	COUNT
}

enum VideoCodec : uint
{
	// H.264 / AVC.
	H264,

	// H.265 / HEVC.
	H265,

	// AV1.
	AV1,

	COUNT
}

enum Topology : uint
{
	// Triangle list.
	TRILIST,

	// Triangle strip.
	TRISTRIP,

	// Line list.
	LINELIST,

	// Line strip.
	LINESTRIP,

	// Point list.
	POINTLIST,

	COUNT
}

enum TopologyConvert : uint
{
	// Flip winding order of triangle list.
	TRILISTFLIPWINDING,

	// Flip winding order of triangle strip.
	TRISTRIPFLIPWINDING,

	// Convert triangle list to line list.
	TRILISTTOLINELIST,

	// Convert triangle strip to triangle list.
	TRISTRIPTOTRILIST,

	// Convert line strip to line list.
	LINESTRIPTOLINELIST,

	COUNT
}

enum TopologySort : uint
{
	DIRECTIONFRONTTOBACKMIN,
	DIRECTIONFRONTTOBACKAVG,
	DIRECTIONFRONTTOBACKMAX,
	DIRECTIONBACKTOFRONTMIN,
	DIRECTIONBACKTOFRONTAVG,
	DIRECTIONBACKTOFRONTMAX,
	DISTANCEFRONTTOBACKMIN,
	DISTANCEFRONTTOBACKAVG,
	DISTANCEFRONTTOBACKMAX,
	DISTANCEBACKTOFRONTMIN,
	DISTANCEBACKTOFRONTAVG,
	DISTANCEBACKTOFRONTMAX,

	COUNT
}

enum ViewMode : uint
{
	// Default sort order.
	DEFAULT,

	// Sort in the same order in which submit calls were called.
	SEQUENTIAL,

	// Sort draw call depth in ascending order.
	DEPTHASCENDING,

	// Sort draw call depth in descending order.
	DEPTHDESCENDING,

	COUNT
}

enum ViewStatsType : uint
{
	// Blits submitted to the view.
	BLIT,

	// Compute dispatches submitted to the view.
	COMPUTE,

	// Draw calls submitted to the view.
	DRAW,

	COUNT
}

enum MemoryType : uint
{
	// Textures, not render targets.
	TEXTURE,

	// Render target and depth stencil textures, their samples and resolved copies.
	RENDERTARGET,

	// Vertex, index, dynamic, compute, indirect and transient buffers.
	BUFFER,

	// Uniform (constant) buffers.
	UNIFORMBUFFER,

	// Upload and read back memory.
	STAGING,

	// Swap chains' back buffers.
	SWAPCHAIN,

	// Descriptor heaps, query heaps, scratch, allocators' free and cached memory, and other renderer internals.
	INTERNAL,

	COUNT
}

enum ShadingRate : uint
{
	// 1x1
	RATE1X1,

	// 1x2
	RATE1X2,

	// 2x1
	RATE2X1,

	// 2x2
	RATE2X2,

	// 2x4
	RATE2X4,

	// 4x2
	RATE4X2,

	// 4x4
	RATE4X4,

	COUNT
}

enum NativeWindowHandleType : uint
{
	// Platform default handle type (X11 on Linux).
	DEFAULT,

	// Wayland.
	WAYLAND,

	COUNT
}

enum RenderFrame : uint
{
	// Renderer context is not created yet.
	NOCONTEXT,

	// Renderer context is created and rendering.
	RENDER,

	// Renderer context wait for main thread signal timed out without rendering.
	TIMEOUT,

	// Renderer context is getting destroyed.
	EXITING,

	COUNT
}

// GPU info.
struct CapsGPU
{
	// Vendor PCI id. See `BGFX_PCI_ID_*`.
	ushort vendorId;
	// Device id.
	ushort deviceId;
}

// Renderer runtime limits.
struct CapsLimits
{
	// Maximum number of draw calls.
	uint maxDrawCalls;
	// Maximum number of blit calls.
	uint maxBlits;
	// Maximum texture size.
	uint maxTextureSize;
	// Maximum texture layers.
	uint maxTextureLayers;
	// Maximum number of views.
	uint maxViews;
	// Maximum number of frame buffer handles.
	uint maxFrameBuffers;
	// Maximum number of frame buffer attachments.
	uint maxFBAttachments;
	// Maximum number of program handles.
	uint maxPrograms;
	// Maximum number of shader handles.
	uint maxShaders;
	// Maximum number of texture handles.
	uint maxTextures;
	// Maximum number of texture samplers.
	uint maxTextureSamplers;
	// Maximum number of compute bindings.
	uint maxComputeBindings;
	// Maximum number of vertex format layouts.
	uint maxVertexLayouts;
	// Maximum number of vertex streams.
	uint maxVertexStreams;
	// Maximum number of vertex attributes.
	uint maxVertexAttributes;
	// Maximum number of instance data slots.
	uint maxInstanceData;
	// Maximum number of index buffer handles.
	uint maxIndexBuffers;
	// Maximum number of vertex buffer handles.
	uint maxVertexBuffers;
	// Maximum number of dynamic index buffer handles.
	uint maxDynamicIndexBuffers;
	// Maximum number of dynamic vertex buffer handles.
	uint maxDynamicVertexBuffers;
	// Maximum number of uniform handles.
	uint maxUniforms;
	// Maximum number of occlusion query handles.
	uint maxOcclusionQueries;
	// Maximum number of encoder threads.
	uint maxEncoders;
	// Minimum resource command buffer size.
	uint minResourceCbSize;
	// Minimum transient vertex buffer size, it grows on demand.
	uint minTransientVbSize;
	// Minimum transient index buffer size, it grows on demand.
	uint minTransientIbSize;
	// Mimimum uniform buffer size.
	uint minUniformBufferSize;
	// Minimum view and frame uniform cache size.
	uint minUniformCacheSize;
	// Row pitch alignment, in bytes, that buffer to texture blit copies
	// natively. Any other `BufferRegion::rowPitch` is repacked internally.
	uint blitRowPitchAlign;
	// Offset alignment, in bytes, that buffer to texture blit copies
	// natively. Any other `BufferRegion::offset` is repacked internally.
	uint blitOffsetAlign;
}

// Renderer capabilities.
struct Caps
{
	// Renderer backend type. See: `bgfx::RendererType`
	RendererType rendererType;
	// Supported functionality.
	//   @attention See `BGFX_CAPS_*` flags at https://bkaradzic.github.io/bgfx/bgfx.html#available-caps
	ulong supported;
	// Selected GPU vendor PCI id.
	ushort vendorId;
	// Selected GPU device id.
	ushort deviceId;
	// True when NDC depth is in [-1, 1] range, otherwise its [0, 1].
	bool homogeneousDepth;
	// True when NDC origin is at bottom left.
	bool originBottomLeft;
	// Number of enumerated GPUs.
	char numGPUs;
	// Enumerated GPUs.
	uint[4] gpu;
	// Renderer runtime limits.
	CapsLimits limits;
	// Swap chain color spaces the window bgfx was initialized with can be
	// presented in: true for each `ColorSpace::Enum` it can. `ColorSpace::Srgb`
	// always is. See: `SwapChain::colorSpace`.
	bool[5] colorSpace;
	// Supported texture format capabilities flags:
	//   - `BGFX_CAPS_FORMAT_TEXTURE_NONE` - Texture format is not supported.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_2D` - Texture format is supported.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB` - Texture as sRGB format is supported.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED` - Texture format is emulated.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_3D` - Texture format is supported.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB` - Texture as sRGB format is supported.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED` - Texture format is emulated.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_CUBE` - Texture format is supported.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB` - Texture as sRGB format is supported.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED` - Texture format is emulated.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_VERTEX` - Texture format can be used from vertex shader.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ` - Texture format can be used as image
	//     and read from.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE` - Texture format can be used as image
	//     and written to.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER` - Texture format can be used as frame
	//     buffer.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2`, `_X4`, `_X8`, `_X16` - Texture
	//     format can be used as MSAA frame buffer with that many samples. A
	//     `BGFX_TEXTURE_RT_MSAA_X*` request is clamped to the highest one set.
	//     `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA` is the mask of all of them.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_MSAA` - Texture can be sampled as MSAA.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN` - Texture format supports auto-generated
	//     mips.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER` - Texture format can be used as back buffer format.
	//   - `BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST` - Texture format can be used as video
	//     decode destination.
	uint[105] formats;
	// Supported video codec capabilities flags. A non-zero entry means the codec is
	// supported for hardware decode; bits describe sample depths and chroma
	// subsamplings:
	//   - `BGFX_CAPS_VIDEO_CODEC_NONE` - Video codec is not supported.
	//   - `BGFX_CAPS_VIDEO_CODEC_BIT_8` - 8-bit sample depth is supported.
	//   - `BGFX_CAPS_VIDEO_CODEC_BIT_10` - 10-bit sample depth is supported.
	//   - `BGFX_CAPS_VIDEO_CODEC_BIT_12` - 12-bit sample depth is supported.
	//   - `BGFX_CAPS_VIDEO_CODEC_CHROMA_420` - 4:2:0 chroma subsampling is supported.
	//   - `BGFX_CAPS_VIDEO_CODEC_CHROMA_422` - 4:2:2 chroma subsampling is supported.
	//   - `BGFX_CAPS_VIDEO_CODEC_CHROMA_444` - 4:4:4 chroma subsampling is supported.
	uint[3] codecs;
}

// Internal data.
struct InternalData
{
	// Renderer capabilities.
	Caps* caps;
	// GL context, or D3D device.
	void* context;
	// D3D12 or Metal command queue.
	void* queue;
}

// Platform data.
struct PlatformData
{
	// GL context, D3D device, or Vulkan device. If `NULL`, bgfx
	// will create context/device.
	void* context;
	// D3D12 or Metal command queue. If `NULL` bgfx will create queue.
	void* queue;
	// Handle type. Needed for platforms having more than one option.
	NativeWindowHandleType type;
}

// Swap chain description.
struct SwapChain
{
	// Native window handle. If `NULL`, bgfx will create a headless
	// context/device, provided the rendering API supports it.
	void* nwh;
	// Native display type (*nix specific). A window that leaves this
	// `NULL` uses the one the main window was initialized with.
	void* ndt;
	// Swap chain width.
	uint width;
	// Swap chain height.
	uint height;
	// See: `BGFX_SWAP_CHAIN_*`.
	uint flags;
	// Color format.
	TextureFormat formatColor;
	// Color space the color buffer's values are in. `ColorSpace::Count` leaves it
	// to `BGFX_SWAP_CHAIN_HDR10` and `formatColor`: with the flag set
	// `TextureFormat::RGBA16F` is `ColorSpace::ScRgb` and `TextureFormat::RGB10A2`
	// is `ColorSpace::Bt2100Pq`, otherwise it is the platform's default (sRGB; on
	// macOS and iOS the display's own, not color managed). A color space
	// `Caps::colorSpace` doesn't have, or the window's surface has no `formatColor`
	// for, is ignored.
	ColorSpace colorSpace;
	// Depth/stencil format, or `TextureFormat::Count` for no depth. Ignored
	// when `depth` is valid.
	TextureFormat formatDepthStencil;
	// Depth attachment. Must be created with `BGFX_TEXTURE_RT`, and match the
	// swap chain width, height and sample count. When invalid, bgfx creates and
	// owns a depth surface per `formatDepthStencil`. A texture supplied here is
	// never destroyed by bgfx, and may be shared by several same-size swap chains.
	TextureHandle depth;
	// Number of back buffers.
	char numBackBuffers;
	// Maximum frame latency.
	char maxFrameLatency;
}

// Configurable runtime limits parameters.
struct InitLimits
{
	// Maximum number of encoder threads.
	ushort maxEncoders;
	// Number of draw calls per frame to reserve storage for. Rounded
	// up to a multiple of `BGFX_CONFIG_DRAW_CALL_BLOCK`, which is also
	// the minimum. This is a reservation, not a limit: submitting more
	// than this grows the storage during the frame, up to
	// `BGFX_CONFIG_MAX_DRAW_CALLS`. With
	// `BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled nothing grows, and
	// this is a hard limit that `Caps::Limits::maxDrawCalls` reports
	// back; submissions past it are dropped. See
	// `Stats::numDrawCallsPeak` to size it.
	uint numDrawCalls;
	// Number of frames the draw-call peak (high-water mark) is observed
	// before unused storage is released. Also used for view storage,
	// resource command buffers and uniform buffers. Set to 0 to keep
	// whatever has been allocated for the lifetime of the context. With
	// `BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled draw/blit/rect storage
	// is not resized; unused uniform and resource command buffer space
	// is still released.
	uint numDrawCallPeakFrames;
	// Minimum number of views to keep state for. Rounded up to a
	// multiple of 64. This is a reservation, not a limit: a view past it
	// gets storage when it is first set, up to
	// `Caps::Limits::maxViews`, and that storage is released again once
	// the views sharing it are all reset. Per-frame view data is sized
	// by the views used in a frame, see `numDrawCallPeakFrames`. With
	// `BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled storage for all views
	// is allocated up front.
	uint minViews;
	// Minimum resource command buffer size.
	uint minResourceCbSize;
	// Minimum transient vertex buffer size, it grows on demand.
	uint minTransientVbSize;
	// Minimum transient index buffer size, it grows on demand.
	uint minTransientIbSize;
	// Mimimum uniform buffer size.
	uint minUniformBufferSize;
	// Minimum view and frame uniform cache size. This is a reservation,
	// the cache grows on demand.
	uint minUniformCacheSize;
	// Number of frames a transient texture or frame buffer
	// (`bgfx::allocTransientTexture2D`, `bgfx::allocTransientFrameBuffer`)
	// no frame allocates is kept, to be allocated again, before it's
	// destroyed. Set to 0 to keep them for the lifetime of the context.
	// Other values under `BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES` (16) are
	// raised to it.
	uint numTransientKeepFrames;
}

// Initialization parameters used by `bgfx::init`.
struct Init
{
	// Select rendering backend. When set to RendererType::Count
	// a default rendering backend will be selected appropriate to the platform.
	// See: `bgfx::RendererType`
	RendererType type;
	// Select native API a layered rendering backend (WebGPU) runs on. When
	// set to RendererType::Count implementation's default will be selected.
	RendererType backendType;
	// Vendor PCI ID. If set to `BGFX_PCI_ID_NONE`, discrete and integrated
	// GPUs will be prioritised.
	//   - `BGFX_PCI_ID_NONE` - Autoselect adapter.
	//   - `BGFX_PCI_ID_SOFTWARE_RASTERIZER` - Software rasterizer.
	//   - `BGFX_PCI_ID_AMD` - AMD adapter.
	//   - `BGFX_PCI_ID_APPLE` - Apple adapter.
	//   - `BGFX_PCI_ID_INTEL` - Intel adapter.
	//   - `BGFX_PCI_ID_NVIDIA` - NVIDIA adapter.
	//   - `BGFX_PCI_ID_MICROSOFT` - Microsoft adapter.
	ushort vendorId;
	// Device ID. If set to 0 it will select first device, or device with
	// matching ID.
	ushort deviceId;
	// Capabilities initialization mask (default: UINT64_MAX).
	ulong capabilities;
	// Enable device for debugging.
	bool debug;
	// Diagnostic flags. See: `BGFX_DIAGNOSTIC_*`.
	uint diagnostics;
	// Enable device for profiling.
	bool profile;
	// Enable fallback to next available renderer.
	bool fallback;
	// Enable video decoding.
	bool videoDecode;
	// Platform data.
	PlatformData platformData;
	// Swap chain for the window bgfx creates its device on.
	// See: `bgfx::SwapChain`.
	SwapChain swapChain;
	// Device and frame global settings. Anything that is a
	// property of one surface belongs in `swapChain` instead.
	// See: `BGFX_RESET_*`.
	uint reset;
	// Configurable runtime limits parameters.
	InitLimits limits;
	// Provide application specific callback interface.
	// See: `bgfx::CallbackI`
	void* callback;
	// Custom allocator. When a custom allocator is not
	// specified, bgfx uses the CRT allocator. Bgfx assumes
	// custom allocator is thread safe.
	void* allocator;
}

// Memory must be obtained by calling `bgfx::alloc`, `bgfx::copy`, or `bgfx::makeRef`.
// 
// @attention It is illegal to create this structure on stack and pass it to any bgfx API.
struct Memory
{
	// Pointer to data.
	char* data;
	// Data size.
	uint size;
}

// Transient index buffer.
struct TransientIndexBuffer
{
	// Pointer to data.
	char* data;
	// Data size.
	uint size;
	// First index.
	uint startIndex;
	// Index buffer handle.
	IndexBufferHandle handle;
	// Index buffer format is 16-bits if true, otherwise it is 32-bit.
	bool isIndex16;
}

// Transient vertex buffer.
struct TransientVertexBuffer
{
	// Pointer to data.
	char* data;
	// Data size.
	uint size;
	// First vertex.
	uint startVertex;
	// Vertex stride.
	ushort stride;
	// Vertex buffer handle.
	VertexBufferHandle handle;
	// Vertex layout handle.
	VertexLayoutHandle layoutHandle;
}

// Instance data buffer info.
struct InstanceDataBuffer
{
	// Pointer to data.
	char* data;
	// Data size.
	uint size;
	// Offset in vertex buffer.
	uint offset;
	// Number of instances.
	uint num;
	// Vertex buffer stride.
	ushort stride;
	// Vertex buffer object handle.
	VertexBufferHandle handle;
}

// Region of a texture, used as the source or destination of a blit, or as
// the region handed to `bgfx::read`.
// 
// Every field defaults to zero, and zero always means "the natural whole".
// `{ .handle = tex }` therefore addresses all of mip 0.
struct TextureRegion
{
	// Texture handle.
	TextureHandle handle;
	// Mip level.
	char mip;
	// X position of the region.
	ushort x;
	// Y position of the region.
	ushort y;
	// If texture is 2D this should be 0. If the texture is a cube map
	// this is the cube face, for a 2D array it is the layer, and for a
	// 3D texture it is the Z position.
	ushort z;
	// Width of the region. 0 uses the rest of the mip from `x`.
	ushort width;
	// Height of the region. 0 uses the rest of the mip from `y`.
	ushort height;
	// Depth of the region for a 3D texture, or the number of layers or
	// cube faces otherwise. 0 uses the rest from `z`.
	ushort depth;
}

// Region of a buffer, used as the source or destination of a blit, or as the
// region handed to `bgfx::read`.
// 
// `rowPitch` and `slicePitch` describe how texture data is laid out in the
// buffer, and are ignored when the other end of the blit is also a buffer.
// Both are in bytes, and 0 selects the tightly packed layout: a row pitch of
// the region width in blocks multiplied by the block size, and a slice pitch
// of that row pitch multiplied by the region height in blocks.
// 
// A pitch the backend cannot copy natively is repacked by bgfx, which costs
// an extra pass over the data. `Caps::Limits::blitRowPitchAlign` and
// `blitOffsetAlign` report what the backend copies directly, and
// `BufferRegion::init` fills in a layout that matches them.
struct BufferRegion
{
	// Buffer handle.
	BufferHandle handle;
	// Byte offset into the buffer.
	uint offset;
	// Number of bytes. Only used when both ends of a blit are
	// buffers, or by `bgfx::read`. 0 uses the rest of the buffer.
	uint size;
	// Distance in bytes between the start of two consecutive rows
	// of blocks. 0 is tightly packed.
	uint rowPitch;
	// Distance in bytes between the start of two consecutive
	// slices, layers or cube faces. 0 is tightly packed.
	uint slicePitch;
}

// Texture info.
struct TextureInfo
{
	// Texture format.
	TextureFormat format;
	// Total amount of bytes required to store texture.
	uint storageSize;
	// Texture width.
	ushort width;
	// Texture height.
	ushort height;
	// Texture depth.
	ushort depth;
	// Number of layers in texture array.
	ushort numLayers;
	// Number of MIP maps.
	char numMips;
	// Format bits per pixel.
	char bitsPerPixel;
	// Texture is cubemap.
	bool cubeMap;
}

// Video decoder initialization. Serialized into the Memory passed to
// `createTexture2D`. When the memory blob begins with `magic`, bgfx
// infers the texture is a video decode destination (the caller need not set
// any extra texture flag). Everything else the renderer needs about the
// stream (chroma format, bit depth, profile, level, coded dimensions, DPB
// layout, color metadata) is parsed out of the codec parameter sets at
// create time.
struct VideoDecoderInit
{
	// Structure magic. Must be `BX_MAKEFOURCC('V', 'D', 'I', 0x0)`.
	uint magic;
	// Video codec. See: `VideoCodec::Enum`.
	VideoCodec codec;
	// Codec parameter sets (Annex B for H.264/H.265, OBUs for AV1).
	char* parameterSets;
	// Parameter sets size in bytes.
	uint parameterSetsSize;
	// Soft cap (in bytes) on the streaming access-unit FIFO (when
	// `BGFX_VIDEO_DECODER_INIT_RETAIN` is NOT set). 0 selects the
	// default. Ignored in RETAIN mode (the retain cache is unbounded).
	uint cachedAuBytes;
	// Decoder lifetime flags. See: `BGFX_VIDEO_DECODER_INIT_*`.
	char flags;
}

// One access unit entry inside a `VideoDecoderFrame` batch. The bitstream
// for the AU lives at offset `Σ aus[0..ii].size` inside the frame's
// `bitstream` buffer (access units are stored back-to-back in decode /
// submission order).
struct VideoDecoderAu
{
	// Access unit size in bytes.
	uint size;
	// Presentation timestamp in microseconds for this access unit (container-provided).
	long ptsUs;
}

// Video decoder per-frame submission. Serialized into the Memory passed
// to `updateTexture2D` for a video decode destination texture. The
// renderer parses the slice / tile-group header out of the bitstream and
// translates it to the backend-specific decoder arguments.
// 
// A single call may submit a batch of access units: `bitstream` is the
// back-to-back concatenation of `numAus` access units, and `aus[ii]`
// holds the size and PTS of each. AUs are enqueued in array order
// (which is the codec's decode order). Set `numAus == 0` (and
// `bitstream == NULL`) for a presentation-only tick that only advances
// the playback clock.
// 
// The `bitstream` and `aus` pointers must remain valid until bgfx has
// consumed the submission (`bgfx::copy` only deep-copies the
// `VideoDecoderFrame` struct itself, not the buffers it references).
struct VideoDecoderFrame
{
	// Structure magic. Must be `BX_MAKEFOURCC('V', 'D', 'F', 0x0)`.
	uint magic;
	// Concatenated access-unit bitstream (decode order). NULL for presentation-only ticks.
	char* bitstream;
	// Per-AU size and PTS array. NULL when `numAus == 0`.
	VideoDecoderAu* aus;
	// Number of access units in this batch. 0 for presentation-only ticks.
	uint numAus;
	// Current playback wall-clock time. Driver dispatches the picture whose `ptsUs`
	// best matches. Must be monotonically non-decreasing between non-`SET` calls.
	long presentationTimeUs;
	// Per-frame submission flags. See: `BGFX_VIDEO_DECODE_FRAME_*`.
	char flags;
}

// Uniform info.
struct UniformInfo
{
	// Uniform name.
	char[256] name;
	// Uniform type.
	UniformType type;
	// Number of elements in array.
	ushort num;
}

// Frame buffer texture attachment info.
struct Attachment
{
	// Attachment access. See `Access::Enum`.
	Access access;
	// Render target texture handle.
	TextureHandle handle;
	// Mip level.
	ushort mip;
	// Cubemap side or depth layer/slice to use.
	ushort layer;
	// Number of texture layer/slice(s) in array to use.
	ushort numLayers;
	// Attachment flags. See: `BGFX_ATTACHMENT_*`
	char flags;
}

// Transform data.
struct Transform
{
	// Pointer to first 4x4 matrix.
	float* data;
	// Number of matrices.
	ushort num;
}

// View stats.
struct ViewStats
{
	// View name.
	char[256] name;
	// View id.
	ushort view;
	// View stats type.
	ViewStatsType type;
	// CPU (submit) begin time.
	long cpuTimeBegin;
	// CPU (submit) end time.
	long cpuTimeEnd;
	// GPU begin time.
	long gpuTimeBegin;
	// GPU end time.
	long gpuTimeEnd;
	// Frame which generated gpuTimeBegin, gpuTimeEnd.
	uint gpuFrameNum;
	// Number of blits, compute dispatches or draw calls submitted to the view, by type.
	uint numCalls;
}

// Encoder stats.
struct EncoderStats
{
	// Encoder thread CPU submit begin time.
	long cpuTimeBegin;
	// Encoder thread CPU submit end time.
	long cpuTimeEnd;
}

// Renderer statistics data.
// 
// @remarks All time values are high-resolution timestamps, while
// time frequencies define timestamps-per-second for that hardware.
struct Stats
{
	// CPU time between two `bgfx::frame` calls.
	long cpuTimeFrame;
	// Render thread CPU submit begin time.
	long cpuTimeBegin;
	// Render thread CPU submit end time.
	long cpuTimeEnd;
	// CPU timer frequency. Timestamps-per-second
	long cpuTimerFreq;
	// GPU frame begin time.
	long gpuTimeBegin;
	// GPU frame end time.
	long gpuTimeEnd;
	// GPU timer frequency.
	long gpuTimerFreq;
	// Time spent waiting for render backend thread to finish issuing draw commands to underlying graphics API.
	long waitRender;
	// Time spent waiting for submit thread to advance to next frame.
	long waitSubmit;
	// Time `bgfx::frame` slept in low latency mode.
	long latencySleep;
	// Time from simulation start until GPU finished the frame.
	long latencyTotal;
	// Simulation, API thread time between `bgfx::frame` calls.
	long latencySimulation;
	// Render thread time issuing the frame to the graphics API.
	long latencyRenderSubmit;
	// Time spent in present.
	long latencyPresent;
	// Time between present and GPU starting the frame.
	long latencyQueue;
	// GPU time from start to end of the frame.
	long latencyGpu;
	// Number of draw calls submitted.
	uint numDraw;
	// Number of compute calls submitted.
	uint numCompute;
	// Number of blit calls submitted.
	uint numBlit;
	// Number of buffer to texture blit calls that had to be repacked,
	// because `BufferRegion::rowPitch` or `offset` didn't match
	// `Caps::Limits::blitRowPitchAlign` or `blitOffsetAlign`.
	uint numBlitRepack;
	// Highest number of draw+compute calls requested in a single
	// frame so far (peak demand, before any were dropped). Useful
	// to tune `Init::Limits::numDrawCalls`.
	uint numDrawCallsPeak;
	// GPU driver latency.
	uint maxGpuLatency;
	// Frame which generated gpuTimeBegin, gpuTimeEnd.
	uint gpuFrameNum;
	// Number of used dynamic index buffers.
	ushort numDynamicIndexBuffers;
	// Number of used dynamic vertex buffers.
	ushort numDynamicVertexBuffers;
	// Number of used frame buffers.
	ushort numFrameBuffers;
	// Number of used index buffers.
	ushort numIndexBuffers;
	// Number of used occlusion queries.
	ushort numOcclusionQueries;
	// Number of used programs.
	ushort numPrograms;
	// Number of used shaders.
	ushort numShaders;
	// Number of used textures.
	ushort numTextures;
	// Number of used uniforms.
	ushort numUniforms;
	// Number of used vertex buffers.
	ushort numVertexBuffers;
	// Number of used vertex layouts.
	ushort numVertexLayouts;
	// Estimate of texture memory used.
	long textureMemoryUsed;
	// Estimate of render target memory used.
	long rtMemoryUsed;
	// Amount of transient vertex buffer used.
	int transientVbUsed;
	// Amount of transient index buffer used.
	int transientIbUsed;
	// Number of primitives rendered.
	uint[5] numPrims;
	// Maximum available GPU memory for application.
	long gpuMemoryMax;
	// Amount of GPU memory used by the application.
	long gpuMemoryUsed;
	// Backbuffer width in pixels.
	ushort width;
	// Backbuffer height in pixels.
	ushort height;
	// Debug text width in characters.
	ushort textWidth;
	// Debug text height in characters.
	ushort textHeight;
	// Number of view stats. View has one for each type of work
	// submitted to it. See: `bgfx::ViewStatsType`
	ushort numViewStats;
	// Array of View stats.
	ViewStats* viewStats;
	// Number of encoders used during frame.
	char numEncoders;
	// Array of encoder stats.
	EncoderStats* encoderStats;
	// The frame's transient textures' memory
	// (`bgfx::allocTransientTexture2D`, 3D, Cube), each its own:
	// the renderer's sizes where it aliases them
	// (`BGFX_CAPS_TEXTURE_ALIASING`), else an estimate.
	long transientTextureMemoryUsed;
	// The frame's transient textures' memory placed by their
	// lifetimes (their first use to their last, in the views'
	// order), sharing it where they don't overlap: the memory
	// the renderer needed where it aliases them, else an estimate.
	long transientTextureMemoryAliased;
	// GPU memory allocated, by type (`bgfx::MemoryType`): what the
	// renderer allocated where it reports it, else an estimate
	// (textures and render targets) or -INT64_MAX (not reported).
	long[7] memoryUsed;
}

// Vertex layout.
struct VertexLayout
{
	// Hash.
	uint hash;
	// Stride.
	ushort stride;
	// Attribute offsets.
	ushort[26] offset;
	// Used attributes.
	ushort[26] attributes;
}

// Encoders are used for submitting draw calls from multiple threads. Only one encoder
// per thread should be used. Use `bgfx::begin()` to obtain an encoder for a thread.
alias Encoder = any;

struct DynamicIndexBufferHandle {
    ushort idx;
}

struct DynamicVertexBufferHandle {
    ushort idx;
}

struct FrameBufferHandle {
    ushort idx;
}

struct IndexBufferHandle {
    ushort idx;
}

struct IndirectBufferHandle {
    ushort idx;
}

struct OcclusionQueryHandle {
    ushort idx;
}

struct ProgramHandle {
    ushort idx;
}

struct ShaderHandle {
    ushort idx;
}

struct TextureHandle {
    ushort idx;
}

struct UniformHandle {
    ushort idx;
}

struct VertexBufferHandle {
    ushort idx;
}

struct VertexLayoutHandle {
    ushort idx;
}

struct BufferHandle {
    ushort idx;
    ushort type;
}

// Fill in the region of a plain 2D texture. `mip`, `z` and `depth` are left
// at zero, which addresses mip 0 of the only slice a 2D texture has.
// _handle : `Texture handle.`
// _x : `X position of the region.`
// _y : `Y position of the region.`
// _width : `Width of the region. 0 uses the rest of the mip from `_x`.`
// _height : `Height of the region. 0 uses the rest of the mip from `_y`.`
extern fn void texture_region_init(TextureRegion* _this, TextureHandle _handle, ushort _x, ushort _y, ushort _width, ushort _height) @cname("bgfx_texture_region_init");

// Fill `rowPitch`, `slicePitch` and `size` with the layout the backend copies
// fastest for `_texture`, and round `offset` up to `Caps::Limits::blitOffsetAlign`.
// `handle` is left untouched, so `size` can be used to create the buffer the
// region will point at.
// _texture : `Texture region the buffer is copied to or from.`
extern fn void buffer_region_init_texture(BufferRegion* _this, TextureRegion* _texture) @cname("bgfx_buffer_region_init_texture");

// Fill in the region a blit between two buffers copies. `rowPitch` and
// `slicePitch` are left at zero, since neither end of such a blit is a
// texture.
// _handle : `Buffer handle.`
// _offset : `Byte offset into the buffer.`
// _size : `Number of bytes. 0 uses the rest of the buffer.`
extern fn void buffer_region_init_buffer(BufferRegion* _this, BufferHandle _handle, uint _offset, uint _size) @cname("bgfx_buffer_region_init_buffer");

// Init attachment.
// _handle : `Render target texture handle.`
// _access : `Access. See `Access::Enum`.`
// _layer : `Cubemap side or depth layer/slice to use.`
// _numLayers : `Number of texture layer/slice(s) in array to use.`
// _mip : `Mip level.`
// _flags : `Attachment flags. See: `BGFX_ATTACHMENT_*``
extern fn void attachment_init(Attachment* _this, TextureHandle _handle, Access _access, ushort _layer, ushort _numLayers, ushort _mip, char _flags) @cname("bgfx_attachment_init");

// Start VertexLayout.
// _rendererType : `Renderer backend type. See: `bgfx::RendererType``
extern fn VertexLayout* vertex_layout_begin(VertexLayout* _this, RendererType _rendererType) @cname("bgfx_vertex_layout_begin");

// Add attribute to VertexLayout.
// 
// @remarks Must be called between begin/end.
// 
// _attrib : `Attribute semantics. See: `bgfx::Attrib``
// _num : `Number of elements 1, 2, 3 or 4.`
// _type : `Element type.`
// _normalized : `When using fixed point AttribType (f.e. Uint8) value will be normalized for vertex shader usage. When normalized is set to true, AttribType::Uint8 value in range 0-255 will be in range 0.0-1.0 in vertex shader.`
// _asInt : `Packaging rule for vertexPack, vertexUnpack, and vertexConvert for AttribType::Uint8 and AttribType::Int16. Unpacking code must be implemented inside vertex shader.`
extern fn VertexLayout* vertex_layout_add(VertexLayout* _this, Attrib _attrib, char _num, AttribType _type, bool _normalized, bool _asInt) @cname("bgfx_vertex_layout_add");

// Decode attribute.
// _attrib : `Attribute semantics. See: `bgfx::Attrib``
// _num : `Number of elements.`
// _type : `Element type.`
// _normalized : `Attribute is normalized.`
// _asInt : `Attribute is packed as int.`
extern fn void vertex_layout_decode(VertexLayout* _this, Attrib _attrib, char * _num, AttribType* _type, bool* _normalized, bool* _asInt) @cname("bgfx_vertex_layout_decode");

// Skip `_num` bytes in vertex stream.
// _num : `Number of bytes to skip.`
extern fn VertexLayout* vertex_layout_skip(VertexLayout* _this, char _num) @cname("bgfx_vertex_layout_skip");

// End VertexLayout.
extern fn void vertex_layout_end(VertexLayout* _this) @cname("bgfx_vertex_layout_end");

// Pack vertex attribute into vertex stream format.
// _input : `Value to be packed into vertex stream.`
// _inputNormalized : ``true` if input value is already normalized.`
// _attr : `Attribute to pack.`
// _layout : `Vertex stream layout.`
// _data : `Destination vertex stream where data will be packed.`
// _index : `Vertex index that will be modified.`
extern fn void vertex_pack(float _input, bool _inputNormalized, Attrib _attr, VertexLayout* _layout, void* _data, uint _index) @cname("bgfx_vertex_pack");

// Unpack vertex attribute from vertex stream format.
// _output : `Result of unpacking.`
// _attr : `Attribute to unpack.`
// _layout : `Vertex stream layout.`
// _data : `Source vertex stream from where data will be unpacked.`
// _index : `Vertex index that will be unpacked.`
extern fn void vertex_unpack(float _output, Attrib _attr, VertexLayout* _layout, void* _data, uint _index) @cname("bgfx_vertex_unpack");

// Converts vertex stream data from one vertex stream format to another.
// _dstLayout : `Destination vertex stream layout.`
// _dstData : `Destination vertex stream.`
// _srcLayout : `Source vertex stream layout.`
// _srcData : `Source vertex stream data.`
// _num : `Number of vertices to convert from source to destination.`
extern fn void vertex_convert(VertexLayout* _dstLayout, void* _dstData, VertexLayout* _srcLayout, void* _srcData, uint _num) @cname("bgfx_vertex_convert");

// Convert index buffer for use with different primitive topologies.
// _conversion : `Conversion type, see `TopologyConvert::Enum`.`
// _dst : `Destination index buffer. If this argument is NULL function will return number of indices after conversion.`
// _dstSize : `Destination index buffer in bytes. It must be large enough to contain output indices. If destination size is insufficient index buffer will be truncated.`
// _indices : `Source indices.`
// _numIndices : `Number of input indices.`
// _index32 : `Set to `true` if input indices are 32-bit.`
extern fn uint topology_convert(TopologyConvert _conversion, void* _dst, uint _dstSize, void* _indices, uint _numIndices, bool _index32) @cname("bgfx_topology_convert");

// Sort indices.
// _sort : `Sort order, see `TopologySort::Enum`.`
// _dst : `Destination index buffer.`
// _dstSize : `Destination index buffer in bytes. It must be large enough to contain output indices. If destination size is insufficient index buffer will be truncated.`
// _dir : `Direction (vector must be normalized).`
// _pos : `Position.`
// _vertices : `Pointer to first vertex represented as float x, y, z. Must contain at least number of vertices referencende by index buffer.`
// _stride : `Vertex stride.`
// _indices : `Source indices.`
// _numIndices : `Number of input indices.`
// _index32 : `Set to `true` if input indices are 32-bit.`
extern fn void topology_sort_tri_list(TopologySort _sort, void* _dst, uint _dstSize, float _dir, float _pos, void* _vertices, uint _stride, void* _indices, uint _numIndices, bool _index32) @cname("bgfx_topology_sort_tri_list");

// Returns supported backend API renderers.
// _max : `Maximum number of elements in _enum array.`
// _enum : `Array where supported renderers will be written.`
extern fn char get_supported_renderers(char _max, RendererType* _enum) @cname("bgfx_get_supported_renderers");

// Returns name of renderer.
// _type : `Renderer backend type. See: `bgfx::RendererType``
extern fn ZString get_renderer_name(RendererType _type) @cname("bgfx_get_renderer_name");

// Fill bgfx::Init struct with default values, before using it to initialize the library.
// _init : `Pointer to structure to be initialized. See: `bgfx::Init` for more info.`
extern fn void init_ctor(Init* _init) @cname("bgfx_init_ctor");

// Initialize the bgfx library.
// _init : `Initialization parameters. See: `bgfx::Init` for more info.`
extern fn bool init(Init* _init) @cname("bgfx_init");

// Shutdown bgfx library.
extern fn void shutdown() @cname("bgfx_shutdown");

// Reset graphic settings and back-buffer size.
// 
// @attention This call doesn’t change the window size, it just resizes
//   the back-buffer. Your windowing code controls the window size.
// 
// _flags : `See: `BGFX_RESET_*` for more info.   - `BGFX_RESET_NONE` - No reset flags.   - `BGFX_RESET_VSYNC` - Enable V-Sync.   - `BGFX_RESET_MAXANISOTROPY` - Turn on/off max anisotropy.   - `BGFX_RESET_CAPTURE` - Begin screen capture.   - `BGFX_RESET_FLUSH_AFTER_RENDER` - Flush rendering after submitting to GPU.   - `BGFX_RESET_FLIP_AFTER_RENDER` - This flag  specifies where flip     occurs. Default behaviour is that flip occurs before rendering new     frame. This flag only has effect when `BGFX_CONFIG_MULTITHREADED=0`.   - `BGFX_RESET_LOW_LATENCY_ON` - Enable low latency mode (NVIDIA Reflex).     Availability depends on: `BGFX_CAPS_LOW_LATENCY`.   - `BGFX_RESET_LOW_LATENCY_BOOST` - Enable low latency mode, and keep GPU     clocks high even when GPU is mostly idle. Availability depends on:     `BGFX_CAPS_LOW_LATENCY`. Set either `BGFX_RESET_LOW_LATENCY_ON` or     `BGFX_RESET_LOW_LATENCY_BOOST`, not both. Per-surface settings are not here. `BGFX_SWAP_CHAIN_*` flags belong on `SwapChain::flags`, and are ignored if passed here.`
// _swapChain : `Main window swap chain. When `NULL` the main window is left untouched and only the device and frame globals above are applied, which is what an application driving its own swap chains wants. Otherwise the main window takes on this description: resize it, change its format, or change its per-surface flags. Fields left neutral keep their current value. A new `nwh` moves the main window to another native window: the renderer recreates the main swap chain for it and keeps the device, context and every GPU resource. `ndt` must stay what `bgfx::init` received. Must be `NULL` when `bgfx::init` created no main window.`
extern fn void reset(uint _flags, SwapChain* _swapChain) @cname("bgfx_reset");

// Advance to next frame. This is the main frame-advancement call on the
// API thread (the thread from which `bgfx::init` was called).
// 
// **Multithreaded renderer** (`BGFX_CONFIG_MULTITHREADED=1`, default):
// This call waits for the render thread to finish processing the previous
// frame, then swaps internal submit/render buffers, signals the render
// thread to begin processing the new frame via `bgfx::renderFrame`, and
// returns immediately. The render thread and API thread then run in
// parallel: the API thread builds the next frame while the render thread
// executes GPU commands for the current frame.
// 
// **Single-threaded renderer** (`BGFX_CONFIG_MULTITHREADED=0`, or when
// `bgfx::renderFrame` and `bgfx::init` are called from the same thread):
// This call swaps internal buffers and performs frame rendering inline
// (internally calls `bgfx::renderFrame`), then returns.
// 
// @remarks
//   Must be called from the API thread (the thread that called
//   `bgfx::init`). In multithreaded mode, this call synchronizes with
//   `bgfx::renderFrame` running on the render thread via semaphores:
//   `bgfx::frame` waits for the render thread to finish, then posts a
//   signal that `bgfx::renderFrame` waits on to begin the next frame.
//   See also: `bgfx::renderFrame`.
// 
// _flags : `Frame flags. See: `BGFX_FRAME_*` for more info.   - `BGFX_FRAME_NONE` - No frame flag.   - `BGFX_FRAME_DEBUG_CAPTURE` - Capture frame with graphics debugger.   - `BGFX_FRAME_DISCARD` - Discard all draw calls.   - `BGFX_FRAME_FLUSH` - Execute all rendering commands     without presenting the backbuffer.`
extern fn uint frame(char _flags) @cname("bgfx_frame");

// Returns current renderer backend API type.
// 
// @remarks
//   Library must be initialized.
// 
extern fn RendererType get_renderer_type() @cname("bgfx_get_renderer_type");

// Returns renderer capabilities.
// 
// @remarks
//   Library must be initialized.
// 
extern fn Caps* get_caps() @cname("bgfx_get_caps");

// Returns performance counters.
// 
// @attention Pointer returned is valid until `bgfx::frame` is called.
// 
extern fn Stats* get_stats() @cname("bgfx_get_stats");

// Allocate buffer to pass to bgfx calls. Data will be freed inside bgfx.
// _size : `Size to allocate.`
extern fn Memory* alloc(uint _size) @cname("bgfx_alloc");

// Allocate buffer and copy data into it. Data will be freed inside bgfx.
// _data : `Pointer to data to be copied.`
// _size : `Size of data to be copied.`
extern fn Memory* copy(void* _data, uint _size) @cname("bgfx_copy");

// Make reference to data to pass to bgfx. Unlike `bgfx::alloc`, this call
// doesn't allocate memory for data. It just copies the _data pointer. You
// can pass `ReleaseFn` function pointer to release this memory after it's
// consumed, otherwise you must make sure _data is available for at least 2
// `bgfx::frame` calls. `ReleaseFn` function must be able to be called
// from any thread.
// 
// @attention Data passed must be available for at least 2 `bgfx::frame` calls.
// 
// _data : `Pointer to data.`
// _size : `Size of data.`
extern fn Memory* make_ref(void* _data, uint _size) @cname("bgfx_make_ref");

// Make reference to data to pass to bgfx. Unlike `bgfx::alloc`, this call
// doesn't allocate memory for data. It just copies the _data pointer. You
// can pass `ReleaseFn` function pointer to release this memory after it's
// consumed, otherwise you must make sure _data is available for at least 2
// `bgfx::frame` calls. `ReleaseFn` function must be able to be called
// from any thread.
// 
// @attention Data passed must be available for at least 2 `bgfx::frame` calls.
// 
// _data : `Pointer to data.`
// _size : `Size of data.`
// _releaseFn : `Callback function to release memory after use.`
// _userData : `User data to be passed to callback function.`
extern fn Memory* make_ref_release(void* _data, uint _size, void* _releaseFn, void* _userData) @cname("bgfx_make_ref_release");

// Set debug flags.
// _debug : `Available flags:   - `BGFX_DEBUG_IFH` - Infinitely fast hardware. When this flag is set     all rendering calls will be skipped. This is useful when profiling     to quickly assess potential bottlenecks between CPU and GPU.   - `BGFX_DEBUG_PROFILER` - Enable profiler.   - `BGFX_DEBUG_STATS` - Display internal statistics.   - `BGFX_DEBUG_TEXT` - Display debug text.   - `BGFX_DEBUG_WIREFRAME` - Wireframe rendering. All rendering     primitives will be rendered as lines.`
// _handle : `Frame buffer the debug text and statistics are drawn on. Invalid handle selects the window bgfx was initialized with.`
// _scale : `Debug text scale factor. 0 is the same as 1.`
extern fn void set_debug(uint _debug, FrameBufferHandle _handle, char _scale) @cname("bgfx_set_debug");

// Clear internal debug text buffer.
// _attr : `Background color.`
// _small : `Default 8x16 or 8x8 font.`
extern fn void dbg_text_clear(char _attr, bool _small) @cname("bgfx_dbg_text_clear");

// Print formatted data to internal debug text character-buffer (VGA-compatible text mode).
// _x : `Position x from the left corner of the window.`
// _y : `Position y from the top corner of the window.`
// _attr : `Color palette. Where top 4-bits represent index of background, and bottom 4-bits represent foreground color from standard VGA text palette (ANSI escape codes).`
// _format : ``printf` style format.`
extern fn void dbg_text_printf(ushort _x, ushort _y, char _attr, ZString _format, ... ) @cname("bgfx_dbg_text_printf");

// Print formatted data from variable argument list to internal debug text character-buffer (VGA-compatible text mode).
// _x : `Position x from the left corner of the window.`
// _y : `Position y from the top corner of the window.`
// _attr : `Color palette. Where top 4-bits represent index of background, and bottom 4-bits represent foreground color from standard VGA text palette (ANSI escape codes).`
// _format : ``printf` style format.`
// _argList : `Variable arguments list for format string.`
extern fn void dbg_text_vprintf(ushort _x, ushort _y, char _attr, ZString _format, void* _argList) @cname("bgfx_dbg_text_vprintf");

// Draw image into internal debug text buffer.
// _x : `Position x from the left corner of the window.`
// _y : `Position y from the top corner of the window.`
// _width : `Image width.`
// _height : `Image height.`
// _data : `Raw image data (character/attribute raw encoding).`
// _pitch : `Image pitch in bytes.`
extern fn void dbg_text_image(ushort _x, ushort _y, ushort _width, ushort _height, void* _data, ushort _pitch) @cname("bgfx_dbg_text_image");

// Create static index buffer.
// _mem : `Index buffer data.`
// _flags : `Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.`
extern fn IndexBufferHandle create_index_buffer(Memory* _mem, ushort _flags) @cname("bgfx_create_index_buffer");

// Read back contents of buffer.
// 
// @remarks
//   Read back is asynchronous, and the result is available at the returned frame.
//   A zero `size` reads the rest of the buffer. `rowPitch` and `slicePitch` are
//   unused.
// 
//   Read back is intended for reading GPU written (compute, or draw indirect) buffers
//   back to the CPU. It's not intended to be used in the main render loop, since it
//   stalls the GPU.
// 
// @attention Buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flags.
// 
// _src : `Source buffer region.`
// _data : `Destination buffer.`
extern fn uint read_buffer(BufferRegion* _src, void* _data) @cname("bgfx_read_buffer");

// Set static index buffer debug name.
// _handle : `Static index buffer handle.`
// _name : `Static index buffer name.`
// _len : `Static index buffer name length (if length is INT32_MAX, it's expected that _name is zero terminated string.`
extern fn void set_index_buffer_name(IndexBufferHandle _handle, ZString _name, int _len) @cname("bgfx_set_index_buffer_name");

// Destroy static index buffer.
// _handle : `Static index buffer handle.`
extern fn void destroy_index_buffer(IndexBufferHandle _handle) @cname("bgfx_destroy_index_buffer");

// Create vertex layout. Vertex layouts are used to describe the format of vertex data.
// _layout : `Vertex layout.`
extern fn VertexLayoutHandle create_vertex_layout(VertexLayout* _layout) @cname("bgfx_create_vertex_layout");

// Destroy vertex layout.
// _layoutHandle : `Vertex layout handle.`
extern fn void destroy_vertex_layout(VertexLayoutHandle _layoutHandle) @cname("bgfx_destroy_vertex_layout");

// Create static vertex buffer.
// _mem : `Vertex buffer data.`
// _layout : `Vertex layout.`
// _flags : `Buffer creation flags.  - `BGFX_BUFFER_NONE` - No flags.  - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.  - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer      is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.  - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.  - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of      data is passed. If this flag is not specified, and more data is passed on update, the buffer      will be trimmed to fit the existing buffer size. This flag has effect only on dynamic buffers.  - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on index buffers.`
extern fn VertexBufferHandle create_vertex_buffer(Memory* _mem, VertexLayout* _layout, ushort _flags) @cname("bgfx_create_vertex_buffer");

// Set static vertex buffer debug name.
// _handle : `Static vertex buffer handle.`
// _name : `Static vertex buffer name.`
// _len : `Static vertex buffer name length (if length is INT32_MAX, it's expected that _name is zero terminated string.`
extern fn void set_vertex_buffer_name(VertexBufferHandle _handle, ZString _name, int _len) @cname("bgfx_set_vertex_buffer_name");

// Destroy static vertex buffer.
// _handle : `Static vertex buffer handle.`
extern fn void destroy_vertex_buffer(VertexBufferHandle _handle) @cname("bgfx_destroy_vertex_buffer");

// Create empty dynamic index buffer.
// _num : `Number of indices.`
// _flags : `Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.`
extern fn DynamicIndexBufferHandle create_dynamic_index_buffer(uint _num, ushort _flags) @cname("bgfx_create_dynamic_index_buffer");

// Create a dynamic index buffer and initialize it.
// _mem : `Index buffer data.`
// _flags : `Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.`
extern fn DynamicIndexBufferHandle create_dynamic_index_buffer_mem(Memory* _mem, ushort _flags) @cname("bgfx_create_dynamic_index_buffer_mem");

// Update dynamic index buffer.
// _handle : `Dynamic index buffer handle.`
// _startIndex : `Start index.`
// _mem : `Index buffer data.`
extern fn void update_dynamic_index_buffer(DynamicIndexBufferHandle _handle, uint _startIndex, Memory* _mem) @cname("bgfx_update_dynamic_index_buffer");

// Destroy dynamic index buffer.
// _handle : `Dynamic index buffer handle.`
extern fn void destroy_dynamic_index_buffer(DynamicIndexBufferHandle _handle) @cname("bgfx_destroy_dynamic_index_buffer");

// Create empty dynamic vertex buffer.
// _num : `Number of vertices.`
// _layout : `Vertex layout.`
// _flags : `Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.`
extern fn DynamicVertexBufferHandle create_dynamic_vertex_buffer(uint _num, VertexLayout* _layout, ushort _flags) @cname("bgfx_create_dynamic_vertex_buffer");

// Create dynamic vertex buffer and initialize it.
// _mem : `Vertex buffer data.`
// _layout : `Vertex layout.`
// _flags : `Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.`
extern fn DynamicVertexBufferHandle create_dynamic_vertex_buffer_mem(Memory* _mem, VertexLayout* _layout, ushort _flags) @cname("bgfx_create_dynamic_vertex_buffer_mem");

// Update dynamic vertex buffer.
// _handle : `Dynamic vertex buffer handle.`
// _startVertex : `Start vertex.`
// _mem : `Vertex buffer data.`
extern fn void update_dynamic_vertex_buffer(DynamicVertexBufferHandle _handle, uint _startVertex, Memory* _mem) @cname("bgfx_update_dynamic_vertex_buffer");

// Destroy dynamic vertex buffer.
// _handle : `Dynamic vertex buffer handle.`
extern fn void destroy_dynamic_vertex_buffer(DynamicVertexBufferHandle _handle) @cname("bgfx_destroy_dynamic_vertex_buffer");

// Returns number of requested or maximum available indices.
// _num : `Number of required indices.`
// _index32 : `Set to `true` if input indices will be 32-bit.`
extern fn uint get_avail_transient_index_buffer(uint _num, bool _index32) @cname("bgfx_get_avail_transient_index_buffer");

// Returns number of requested or maximum available vertices.
// _num : `Number of required vertices.`
// _layout : `Vertex layout.`
extern fn uint get_avail_transient_vertex_buffer(uint _num, VertexLayout* _layout) @cname("bgfx_get_avail_transient_vertex_buffer");

// Returns number of requested or maximum available instance buffer slots.
// _num : `Number of required instances.`
// _stride : `Stride per instance.`
extern fn uint get_avail_instance_data_buffer(uint _num, ushort _stride) @cname("bgfx_get_avail_instance_data_buffer");

// Allocate transient index buffer.
// 
// _tib : `TransientIndexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.`
// _num : `Number of indices to allocate.`
// _index32 : `Set to `true` if input indices will be 32-bit.`
extern fn void alloc_transient_index_buffer(TransientIndexBuffer* _tib, uint _num, bool _index32) @cname("bgfx_alloc_transient_index_buffer");

// Allocate transient vertex buffer.
// _tvb : `TransientVertexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.`
// _num : `Number of vertices to allocate.`
// _layout : `Vertex layout.`
extern fn void alloc_transient_vertex_buffer(TransientVertexBuffer* _tvb, uint _num, VertexLayout* _layout) @cname("bgfx_alloc_transient_vertex_buffer");

// Check for required space and allocate transient vertex and index
// buffers. If both space requirements are satisfied function returns
// true.
// 
// _tvb : `TransientVertexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.`
// _layout : `Vertex layout.`
// _numVertices : `Number of vertices to allocate.`
// _tib : `TransientIndexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.`
// _numIndices : `Number of indices to allocate.`
// _index32 : `Set to `true` if input indices will be 32-bit.`
extern fn bool alloc_transient_buffers(TransientVertexBuffer* _tvb, VertexLayout* _layout, uint _numVertices, TransientIndexBuffer* _tib, uint _numIndices, bool _index32) @cname("bgfx_alloc_transient_buffers");

// Allocate instance data buffer.
// _idb : `InstanceDataBuffer structure will be filled, and will be valid for duration of frame, and can be reused for multiple draw calls.`
// _num : `Number of instances.`
// _stride : `Instance stride. Must be multiple of 16.`
extern fn void alloc_instance_data_buffer(InstanceDataBuffer* _idb, uint _num, ushort _stride) @cname("bgfx_alloc_instance_data_buffer");

// Create draw indirect buffer.
// _num : `Number of indirect calls.`
extern fn IndirectBufferHandle create_indirect_buffer(uint _num) @cname("bgfx_create_indirect_buffer");

// Destroy draw indirect buffer.
// _handle : `Indirect buffer handle.`
extern fn void destroy_indirect_buffer(IndirectBufferHandle _handle) @cname("bgfx_destroy_indirect_buffer");

// Create shader from memory buffer.
// 
// @remarks
//   Shader binary is obtained by compiling shader offline with shaderc command line tool.
// 
// _mem : `Shader binary.`
extern fn ShaderHandle create_shader(Memory* _mem) @cname("bgfx_create_shader");

// Returns the number of uniforms and uniform handles used inside a shader.
// 
// @remarks
//   Only non-predefined uniforms are returned.
// 
// _handle : `Shader handle.`
// _uniforms : `UniformHandle array where data will be stored.`
// _max : `Maximum capacity of array.`
extern fn ushort get_shader_uniforms(ShaderHandle _handle, UniformHandle* _uniforms, ushort _max) @cname("bgfx_get_shader_uniforms");

// Set shader debug name.
// _handle : `Shader handle.`
// _name : `Shader name.`
// _len : `Shader name length (if length is INT32_MAX, it's expected that _name is zero terminated string).`
extern fn void set_shader_name(ShaderHandle _handle, ZString _name, int _len) @cname("bgfx_set_shader_name");

// Destroy shader.
// 
// @remark Once a shader program is created with _handle,
//   it is safe to destroy that shader.
// 
// _handle : `Shader handle.`
extern fn void destroy_shader(ShaderHandle _handle) @cname("bgfx_destroy_shader");

// Create program with vertex and fragment shaders.
// _vsh : `Vertex shader.`
// _fsh : `Fragment shader.`
// _destroyShaders : `If true, shaders will be destroyed when program is destroyed.`
extern fn ProgramHandle create_program(ShaderHandle _vsh, ShaderHandle _fsh, bool _destroyShaders) @cname("bgfx_create_program");

// Create program with compute shader.
// _csh : `Compute shader.`
// _destroyShaders : `If true, shaders will be destroyed when program is destroyed.`
extern fn ProgramHandle create_compute_program(ShaderHandle _csh, bool _destroyShaders) @cname("bgfx_create_compute_program");

// Destroy program.
// _handle : `Program handle.`
extern fn void destroy_program(ProgramHandle _handle) @cname("bgfx_destroy_program");

// Validate texture parameters.
// _depth : `Depth dimension of volume texture.`
// _cubeMap : `Indicates that texture contains cubemap.`
// _numLayers : `Number of layers in texture array.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture flags. See `BGFX_TEXTURE_*`.`
extern fn bool is_texture_valid(ushort _depth, bool _cubeMap, ushort _numLayers, TextureFormat _format, ulong _flags) @cname("bgfx_is_texture_valid");

// Validate video codec parameters. Use to check whether the requested
// combination of codec / bit depth / chroma / dimensions / DPB layout can
// be hardware decoded on the current device. Coarse capability discovery
// is `Caps::supported & BGFX_CAPS_VIDEO_DECODE` and `Caps::codecs[]`.
// _codec : `Video codec. See: `VideoCodec::Enum`.`
// _chroma : `Chroma subsampling. 0 = 4:2:0, 2 = 4:2:2, 4 = 4:4:4.`
// _bitDepth : `Bit depth per component. 8, 10 or 12.`
// _codedWidth : `Coded picture width (macroblock / CTU / superblock aligned).`
// _codedHeight : `Coded picture height.`
// _maxDpbSlots : `Maximum decoded picture buffer slot count.`
// _maxActiveReferences : `Maximum number of reference frames active at once.`
extern fn bool is_video_codec_valid(VideoCodec _codec, char _chroma, char _bitDepth, ushort _codedWidth, ushort _codedHeight, char _maxDpbSlots, char _maxActiveReferences) @cname("bgfx_is_video_codec_valid");

// Validate frame buffer parameters.
// _num : `Number of attachments.`
// _attachment : `Attachment texture info. See: `bgfx::Attachment`.`
extern fn bool is_frame_buffer_valid(char _num, Attachment* _attachment) @cname("bgfx_is_frame_buffer_valid");

// Calculate amount of memory required for texture.
// _info : `Resulting texture info structure. See: `TextureInfo`.`
// _width : `Width.`
// _height : `Height.`
// _depth : `Depth dimension of volume texture.`
// _cubeMap : `Indicates that texture contains cubemap.`
// _hasMips : `Indicates that texture contains full mip-map chain.`
// _numLayers : `Number of layers in texture array.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
extern fn void calc_texture_size(TextureInfo* _info, ushort _width, ushort _height, ushort _depth, bool _cubeMap, bool _hasMips, ushort _numLayers, TextureFormat _format) @cname("bgfx_calc_texture_size");

// Create texture from memory buffer.
// _mem : `DDS, KTX or PVR texture binary data.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.`
// _skip : `Skip top level mips when parsing texture.`
// _info : `When non-`NULL` is specified it returns parsed texture information.`
extern fn TextureHandle create_texture(Memory* _mem, ulong _flags, char _skip, TextureInfo* _info) @cname("bgfx_create_texture");

// Create 2D texture.
// _width : `Width.`
// _height : `Height.`
// _hasMips : `Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.`
// _numLayers : `Number of layers in texture array.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.`
// _mem : `Texture data. If `_mem` is non-NULL, created texture will be immutable. If `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than 1, expected memory layout is texture and all mips together for each array element.`
// _external : `Native API pointer to texture.`
extern fn TextureHandle create_texture_2d(ushort _width, ushort _height, bool _hasMips, ushort _numLayers, TextureFormat _format, ulong _flags, Memory* _mem, ulong _external) @cname("bgfx_create_texture_2d");

// Create texture with size based on back-buffer ratio. Texture will maintain ratio
// if back buffer resolution changes.
// _ratio : `Texture size in respect to back-buffer size. See: `BackbufferRatio::Enum`.`
// _hasMips : `Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.`
// _numLayers : `Number of layers in texture array.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.`
extern fn TextureHandle create_texture_2d_scaled(BackbufferRatio _ratio, bool _hasMips, ushort _numLayers, TextureFormat _format, ulong _flags) @cname("bgfx_create_texture_2d_scaled");

// Allocate transient 2D texture. It's valid until `bgfx::frame` is called, and freed by
// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
// of it (clear, blit, compute write).
// _width : `Width.`
// _height : `Height.`
// _hasMips : `Indicates that texture contains full mip-map chain.`
// _numLayers : `Number of layers in texture array.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST` is required, `BGFX_TEXTURE_READ_BACK` is not allowed.`
extern fn TextureHandle alloc_transient_texture_2d(ushort _width, ushort _height, bool _hasMips, ushort _numLayers, TextureFormat _format, ulong _flags) @cname("bgfx_alloc_transient_texture_2d");

// Create 3D texture.
// _width : `Width.`
// _height : `Height.`
// _depth : `Depth.`
// _hasMips : `Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.`
// _mem : `Texture data. If `_mem` is non-NULL, created texture will be immutable. If `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than 1, expected memory layout is texture and all mips together for each array element.`
// _external : `Native API pointer to texture.`
extern fn TextureHandle create_texture_3d(ushort _width, ushort _height, ushort _depth, bool _hasMips, TextureFormat _format, ulong _flags, Memory* _mem, ulong _external) @cname("bgfx_create_texture_3d");

// Allocate transient 3D texture. It's valid until `bgfx::frame` is called, and freed by
// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
// of it (clear, blit, compute write).
// _width : `Width.`
// _height : `Height.`
// _depth : `Depth.`
// _hasMips : `Indicates that texture contains full mip-map chain.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST` is required, `BGFX_TEXTURE_READ_BACK` is not allowed.`
extern fn TextureHandle alloc_transient_texture_3d(ushort _width, ushort _height, ushort _depth, bool _hasMips, TextureFormat _format, ulong _flags) @cname("bgfx_alloc_transient_texture_3d");

// Create Cube texture.
// _size : `Cube side size.`
// _hasMips : `Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.`
// _numLayers : `Number of layers in texture array.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.`
// _mem : `Texture data. If `_mem` is non-NULL, created texture will be immutable. If `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than`
// _external : `Native API pointer to texture.`
extern fn TextureHandle create_texture_cube(ushort _size, bool _hasMips, ushort _numLayers, TextureFormat _format, ulong _flags, Memory* _mem, ulong _external) @cname("bgfx_create_texture_cube");

// Allocate transient cube texture. It's valid until `bgfx::frame` is called, and freed by
// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
// of it (clear, blit, compute write).
// _size : `Cube side size.`
// _hasMips : `Indicates that texture contains full mip-map chain.`
// _numLayers : `Number of layers in texture array.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _flags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST` is required, `BGFX_TEXTURE_READ_BACK` is not allowed.`
extern fn TextureHandle alloc_transient_texture_cube(ushort _size, bool _hasMips, ushort _numLayers, TextureFormat _format, ulong _flags) @cname("bgfx_alloc_transient_texture_cube");

// Update 2D texture.
// 
// @attention It's valid to update only mutable texture. See `bgfx::createTexture2D` for more info.
// 
// _handle : `Texture handle.`
// _layer : `Layer in texture array.`
// _mip : `Mip level.`
// _x : `X offset in texture.`
// _y : `Y offset in texture.`
// _width : `Width of texture block.`
// _height : `Height of texture block.`
// _mem : `Texture update data.`
// _pitch : `Pitch of input image (bytes). When _pitch is set to UINT16_MAX, it will be calculated internally based on _width.`
extern fn void update_texture_2d(TextureHandle _handle, ushort _layer, char _mip, ushort _x, ushort _y, ushort _width, ushort _height, Memory* _mem, ushort _pitch) @cname("bgfx_update_texture_2d");

// Update 3D texture.
// 
// @attention It's valid to update only mutable texture. See `bgfx::createTexture3D` for more info.
// 
// _handle : `Texture handle.`
// _mip : `Mip level.`
// _x : `X offset in texture.`
// _y : `Y offset in texture.`
// _z : `Z offset in texture.`
// _width : `Width of texture block.`
// _height : `Height of texture block.`
// _depth : `Depth of texture block.`
// _mem : `Texture update data.`
extern fn void update_texture_3d(TextureHandle _handle, char _mip, ushort _x, ushort _y, ushort _z, ushort _width, ushort _height, ushort _depth, Memory* _mem) @cname("bgfx_update_texture_3d");

// Update Cube texture.
// 
// @attention It's valid to update only mutable texture. See `bgfx::createTextureCube` for more info.
// 
// _handle : `Texture handle.`
// _layer : `Layer in texture array.`
// _side : `Cubemap side `BGFX_CUBE_MAP_<POSITIVE or NEGATIVE>_<X, Y or Z>`,   where 0 is +X, 1 is -X, 2 is +Y, 3 is -Y, 4 is +Z, and 5 is -Z.                  +----------+                  |-z       2|                  | ^  +y    |                  | |        |    Unfolded cube:                  | +---->+x |       +----------+----------+----------+----------+       |+y       1|+y       4|+y       0|+y       5|       | ^  -x    | ^  +z    | ^  +x    | ^  -z    |       | |        | |        | |        | |        |       | +---->+z | +---->+x | +---->-z | +---->-x |       +----------+----------+----------+----------+                  |+z       3|                  | ^  -y    |                  | |        |                  | +---->+x |                  +----------+`
// _mip : `Mip level.`
// _x : `X offset in texture.`
// _y : `Y offset in texture.`
// _width : `Width of texture block.`
// _height : `Height of texture block.`
// _mem : `Texture update data.`
// _pitch : `Pitch of input image (bytes). When _pitch is set to UINT16_MAX, it will be calculated internally based on _width.`
extern fn void update_texture_cube(TextureHandle _handle, ushort _layer, char _side, char _mip, ushort _x, ushort _y, ushort _width, ushort _height, Memory* _mem, ushort _pitch) @cname("bgfx_update_texture_cube");

// Clear a texture subresource range to zero.
// 
// _handle : `Texture handle.`
// _mip : `First mip level.`
// _numMips : `Number of mip levels.`
// _layer : `First array layer (or 3D depth slice base).`
// _numLayers : `Number of layers.`
extern fn void clear_texture(TextureHandle _handle, char _mip, char _numMips, ushort _layer, ushort _numLayers) @cname("bgfx_clear_texture");

// Read back texture content.
// 
// @remarks
//   Read back is asynchronous, and the result is available at the returned frame.
//   `TextureRegion::z` selects cube face, 3D slice, or array layer. The region must
//   cover the whole mip.
// 
//   Read back is not intended to be used in the main render loop, since it stalls
//   the GPU.
// 
// @attention Texture must be created with `BGFX_TEXTURE_READ_BACK` flag.
//            It's a texture for CPU readback, and can't be a GPU resource
//            at the same time. See `examples/30-picking`.
// 
// _src : `Source texture region.`
// _data : `Destination buffer.`
extern fn uint read_texture(TextureRegion* _src, void* _data) @cname("bgfx_read_texture");

// Set texture debug name.
// _handle : `Texture handle.`
// _name : `Texture name.`
// _len : `Texture name length (if length is INT32_MAX, it's expected that _name is zero terminated string.`
extern fn void set_texture_name(TextureHandle _handle, ZString _name, int _len) @cname("bgfx_set_texture_name");

// Returns texture direct access pointer.
// 
// @attention Availability depends on: `BGFX_CAPS_TEXTURE_DIRECT_ACCESS`. This feature
//   is available on GPUs that have unified memory architecture (UMA) support.
// 
// _handle : `Texture handle.`
extern fn void* get_direct_access_ptr(TextureHandle _handle) @cname("bgfx_get_direct_access_ptr");

// Destroy texture.
// _handle : `Texture handle.`
extern fn void destroy_texture(TextureHandle _handle) @cname("bgfx_destroy_texture");

// Create frame buffer (simple).
// _width : `Texture width.`
// _height : `Texture height.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _textureFlags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.`
extern fn FrameBufferHandle create_frame_buffer(ushort _width, ushort _height, TextureFormat _format, ulong _textureFlags) @cname("bgfx_create_frame_buffer");

// Create frame buffer with size based on back-buffer ratio. Frame buffer will maintain ratio
// if back buffer resolution changes.
// _ratio : `Frame buffer size in respect to back-buffer size. See: `BackbufferRatio::Enum`.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
// _textureFlags : `Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.`
extern fn FrameBufferHandle create_frame_buffer_scaled(BackbufferRatio _ratio, TextureFormat _format, ulong _textureFlags) @cname("bgfx_create_frame_buffer_scaled");

// Create MRT frame buffer from texture handles (simple).
// _num : `Number of texture handles.`
// _handles : `Texture attachments.`
// _destroyTexture : `If true, textures will be destroyed when frame buffer is destroyed.`
extern fn FrameBufferHandle create_frame_buffer_from_handles(char _num, TextureHandle* _handles, bool _destroyTexture) @cname("bgfx_create_frame_buffer_from_handles");

// Create MRT frame buffer from texture handles with specific layer and
// mip level.
// _num : `Number of attachments.`
// _attachment : `Attachment texture info. See: `bgfx::Attachment`.`
// _destroyTexture : `If true, textures will be destroyed when frame buffer is destroyed.`
extern fn FrameBufferHandle create_frame_buffer_from_attachment(char _num, Attachment* _attachment, bool _destroyTexture) @cname("bgfx_create_frame_buffer_from_attachment");

// Allocate transient MRT frame buffer from texture handles (simple). It's valid until
// `bgfx::frame` is called, and freed by bgfx (never destroyed). Attachments can be
// transient textures (`bgfx::allocTransientTexture2D`) allocated this frame, or textures;
// textures are never destroyed with it.
// _num : `Number of texture handles.`
// _handles : `Texture attachments.`
extern fn FrameBufferHandle alloc_transient_frame_buffer_from_handles(char _num, TextureHandle* _handles) @cname("bgfx_alloc_transient_frame_buffer_from_handles");

// Allocate transient MRT frame buffer from texture handles with specific layer and mip
// level. It's valid until `bgfx::frame` is called, and freed by bgfx (never destroyed).
// Attachments can be transient textures (`bgfx::allocTransientTexture2D`) allocated this
// frame, or textures; textures are never destroyed with it.
// _num : `Number of attachments.`
// _attachment : `Attachment texture info. See: `bgfx::Attachment`.`
extern fn FrameBufferHandle alloc_transient_frame_buffer_from_attachment(char _num, Attachment* _attachment) @cname("bgfx_alloc_transient_frame_buffer_from_attachment");

// Create a frame buffer for a window, from a full swap chain description.
// 
// @remarks
//   Frame buffer cannot be used for sampling.
// 
// @attention Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
// 
// _desc : `Swap chain description. See: `bgfx::SwapChain`.`
extern fn FrameBufferHandle create_frame_buffer_from_swap_chain(SwapChain* _desc) @cname("bgfx_create_frame_buffer_from_swap_chain");

// Change a swap chain's size, format or per-surface flags, in place.
// 
// The frame buffer handle stays valid, so nothing that refers to it has to be
// rebuilt. Pass `BGFX_INVALID_HANDLE` to address the window bgfx was
// initialized with.
// 
// @attention Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
// 
// _handle : `Window frame buffer handle. The window bgfx was initialized with is not addressed here; it is `bgfx::reset`'s swap chain.`
// _desc : `Swap chain description. See: `bgfx::SwapChain`.`
extern fn void update_swap_chain(FrameBufferHandle _handle, SwapChain* _desc) @cname("bgfx_update_swap_chain");

// Set frame buffer debug name.
// _handle : `Frame buffer handle.`
// _name : `Frame buffer name.`
// _len : `Frame buffer name length (if length is INT32_MAX, it's expected that _name is zero terminated string.`
extern fn void set_frame_buffer_name(FrameBufferHandle _handle, ZString _name, int _len) @cname("bgfx_set_frame_buffer_name");

// Obtain texture handle of frame buffer attachment.
// _handle : `Frame buffer handle.`
extern fn TextureHandle get_texture(FrameBufferHandle _handle, char _attachment) @cname("bgfx_get_texture");

// Destroy frame buffer.
// _handle : `Frame buffer handle.`
extern fn void destroy_frame_buffer(FrameBufferHandle _handle) @cname("bgfx_destroy_frame_buffer");

// Create shader uniform parameter.
// 
// @remarks
//   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
//      multiple times with the same uniform name. The library will always
//      return the same handle, but the handle reference count will be
//      incremented. This means that the same number of `bgfx::destroyUniform`
//      must be called to properly destroy the uniform.
// 
//   2. Predefined uniforms (declared in `bgfx_shader.sh`):
//      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
//        view, in pixels.
//      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
//        width and height
//      - `u_view mat4` - view matrix
//      - `u_invView mat4` - inverted view matrix
//      - `u_proj mat4` - projection matrix
//      - `u_invProj mat4` - inverted projection matrix
//      - `u_viewProj mat4` - concatenated view projection matrix
//      - `u_invViewProj mat4` - concatenated inverted view projection matrix
//      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
//      - `u_modelView mat4` - concatenated model view matrix, only first
//        model matrix from array is used.
//      - `u_invModelView mat4` - inverted concatenated model view matrix.
//      - `u_modelViewProj mat4` - concatenated model view projection matrix.
//      - `u_alphaRef float` - alpha reference value for alpha test.
// 
// _name : `Uniform name in shader.`
// _type : `Type of uniform (See: `bgfx::UniformType`).`
// _num : `Number of elements in array.`
extern fn UniformHandle create_uniform(ZString _name, UniformType _type, ushort _num) @cname("bgfx_create_uniform");

// Create shader uniform parameter.
// 
// @remarks
//   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
//      multiple times with the same uniform name. The library will always
//      return the same handle, but the handle reference count will be
//      incremented. This means that the same number of `bgfx::destroyUniform`
//      must be called to properly destroy the uniform.
// 
//   2. Predefined uniforms (declared in `bgfx_shader.sh`):
//      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
//        view, in pixels.
//      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
//        width and height
//      - `u_view mat4` - view matrix
//      - `u_invView mat4` - inverted view matrix
//      - `u_proj mat4` - projection matrix
//      - `u_invProj mat4` - inverted projection matrix
//      - `u_viewProj mat4` - concatenated view projection matrix
//      - `u_invViewProj mat4` - concatenated inverted view projection matrix
//      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
//      - `u_modelView mat4` - concatenated model view matrix, only first
//        model matrix from array is used.
//      - `u_invModelView mat4` - inverted concatenated model view matrix.
//      - `u_modelViewProj mat4` - concatenated model view projection matrix.
//      - `u_alphaRef float` - alpha reference value for alpha test.
// 
// _name : `Uniform name in shader.`
// _freq : `Uniform change frequency (See: `bgfx::UniformFreq`).`
// _type : `Type of uniform (See: `bgfx::UniformType`).`
// _num : `Number of elements in array.`
extern fn UniformHandle create_uniform_with_freq(ZString _name, UniformFreq _freq, UniformType _type, ushort _num) @cname("bgfx_create_uniform_with_freq");

// Retrieve uniform info.
// _handle : `Handle to uniform object.`
// _info : `Uniform info.`
extern fn void get_uniform_info(UniformHandle _handle, UniformInfo* _info) @cname("bgfx_get_uniform_info");

// Destroy shader uniform parameter.
// _handle : `Handle to uniform object.`
extern fn void destroy_uniform(UniformHandle _handle) @cname("bgfx_destroy_uniform");

// Create occlusion query. Occlusion queries allow the GPU to determine
// if any pixels passed the depth test.
extern fn OcclusionQueryHandle create_occlusion_query() @cname("bgfx_create_occlusion_query");

// Retrieve occlusion query result from previous frame.
// _handle : `Handle to occlusion query object.`
// _result : `Number of pixels that passed test. This argument can be `NULL` if result of occlusion query is not needed.`
extern fn OcclusionQueryResult get_result(OcclusionQueryHandle _handle, int* _result) @cname("bgfx_get_result");

// Destroy occlusion query.
// _handle : `Handle to occlusion query object.`
extern fn void destroy_occlusion_query(OcclusionQueryHandle _handle) @cname("bgfx_destroy_occlusion_query");

// Set palette color value.
// _index : `Index into palette.`
// _rgba : `RGBA floating point values.`
extern fn void set_palette_color(char _index, float _rgba) @cname("bgfx_set_palette_color");

// Set palette color value.
// _index : `Index into palette.`
// _r : `Red value (RGBA floating point values)`
// _g : `Green value (RGBA floating point values)`
// _b : `Blue value (RGBA floating point values)`
// _a : `Alpha value (RGBA floating point values)`
extern fn void set_palette_color_rgba32f(char _index, float _r, float _g, float _b, float _a) @cname("bgfx_set_palette_color_rgba32f");

// Set palette color value.
// _index : `Index into palette.`
// _rgba : `Packed 32-bit RGBA value.`
extern fn void set_palette_color_rgba8(char _index, uint _rgba) @cname("bgfx_set_palette_color_rgba8");

// Set view name.
// 
// @remarks
//   This is debug only feature.
// 
//   In graphics debugger view name will appear as:
// 
//       "nnnnc <view name>"
//        ^   ^ ^
//        |   +--- compute (C)
//        +------- view id
// 
// _id : `View id.`
// _name : `View name.`
// _len : `View name length (if length is INT32_MAX, it's expected that _name is zero terminated string.`
extern fn void set_view_name(ushort _id, ZString _name, int _len) @cname("bgfx_set_view_name");

// Set view rectangle. Draw primitive outside view will be clipped.
// _id : `View id.`
// _x : `Position x from the left corner of the window. Can be negative to place view origin outside of the window.`
// _y : `Position y from the top corner of the window. Can be negative to place view origin outside of the window.`
// _width : `Width of view port region.`
// _height : `Height of view port region.`
// _minDepth : `Viewport minimum depth (maps clip-space z=0).`
// _maxDepth : `Viewport maximum depth (maps clip-space z=1).`
extern fn void set_view_rect(ushort _id, short _x, short _y, ushort _width, ushort _height, float _minDepth, float _maxDepth) @cname("bgfx_set_view_rect");

// Set view rectangle. Draw primitive outside view will be clipped.
// _id : `View id.`
// _x : `Position x from the left corner of the window. Can be negative to place view origin outside of the window.`
// _y : `Position y from the top corner of the window. Can be negative to place view origin outside of the window.`
// _ratio : `Width and height will be set in respect to back-buffer size. See: `BackbufferRatio::Enum`.`
extern fn void set_view_rect_ratio(ushort _id, short _x, short _y, BackbufferRatio _ratio) @cname("bgfx_set_view_rect_ratio");

// Set view scissor. Draw primitive outside view will be clipped. When
// _x, _y, _width and _height are set to 0, scissor will be disabled.
// _id : `View id.`
// _x : `Position x from the left corner of the window.`
// _y : `Position y from the top corner of the window.`
// _width : `Width of view scissor region.`
// _height : `Height of view scissor region.`
extern fn void set_view_scissor(ushort _id, ushort _x, ushort _y, ushort _width, ushort _height) @cname("bgfx_set_view_scissor");

// Set view depth bias. Applies to all draws in the view unless overridden per-draw
// with `bgfx::setDepthControl`.
// _id : `View id.`
// _constant : `Constant depth bias.`
// _slopeScale : `Slope-scaled depth bias.`
// _clamp : `Depth bias clamp.`
extern fn void set_view_depth_bias(ushort _id, int _constant, float _slopeScale, float _clamp) @cname("bgfx_set_view_depth_bias");

// Set view multisample coverage mask. Combined with the per-draw mask set by
// `bgfx::setSampleMask`, so a draw can narrow the view's mask but not widen it.
// _id : `View id.`
// _mask : `Sample coverage mask.`
extern fn void set_view_sample_mask(ushort _id, uint _mask) @cname("bgfx_set_view_sample_mask");

// Set view clear flags.
// _id : `View id.`
// _flags : `Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear operation. See: `BGFX_CLEAR_*`.`
// _rgba : `Color clear value.`
// _depth : `Depth clear value.`
// _stencil : `Stencil clear value.`
extern fn void set_view_clear(ushort _id, ushort _flags, uint _rgba, float _depth, char _stencil) @cname("bgfx_set_view_clear");

// Set view clear flags with different clear color for each
// frame buffer texture. `bgfx::setPaletteColor` must be used to set up a
// clear color palette. Frame buffer attachment with palette index set to
// `UINT8_MAX` is not cleared.
// _id : `View id.`
// _flags : `Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear operation. See: `BGFX_CLEAR_*`.`
// _depth : `Depth clear value.`
// _stencil : `Stencil clear value.`
// _c0 : `Palette index for frame buffer attachment 0.`
// _c1 : `Palette index for frame buffer attachment 1.`
// _c2 : `Palette index for frame buffer attachment 2.`
// _c3 : `Palette index for frame buffer attachment 3.`
// _c4 : `Palette index for frame buffer attachment 4.`
// _c5 : `Palette index for frame buffer attachment 5.`
// _c6 : `Palette index for frame buffer attachment 6.`
// _c7 : `Palette index for frame buffer attachment 7.`
extern fn void set_view_clear_mrt(ushort _id, ushort _flags, float _depth, char _stencil, char _c0, char _c1, char _c2, char _c3, char _c4, char _c5, char _c6, char _c7) @cname("bgfx_set_view_clear_mrt");

// Set view sorting mode.
// 
// @remarks
//   View mode must be set prior calling `bgfx::submit` for the view.
// 
// _id : `View id.`
// _mode : `View sort mode. See `ViewMode::Enum`.`
extern fn void set_view_mode(ushort _id, ViewMode _mode) @cname("bgfx_set_view_mode");

// Set view frame buffer.
// 
// @remarks
//   Not persistent after `bgfx::reset` call.
// 
// _id : `View id.`
// _handle : `Frame buffer handle. Passing `BGFX_INVALID_HANDLE` as frame buffer handle will draw primitives from this view into default back buffer.`
extern fn void set_view_frame_buffer(ushort _id, FrameBufferHandle _handle) @cname("bgfx_set_view_frame_buffer");

// Set view's view matrix and projection matrix,
// all draw primitives in this view will use these two matrices.
// _id : `View id.`
// _view : `View matrix.`
// _proj : `Projection matrix.`
extern fn void set_view_transform(ushort _id, void* _view, void* _proj) @cname("bgfx_set_view_transform");

// Post submit view reordering. A view in `_order` that currently renders
// outside the remapped range swaps places with the view it displaces, so the
// order stays a permutation of all view ids.
// _id : `First view id.`
// _num : `Number of views to remap.`
// _order : `View remap id table. Passing `NULL` will reset view ids to default state.`
extern fn void set_view_order(ushort _id, ushort _num, ushort* _order) @cname("bgfx_set_view_order");

// Set view shading rate.
// 
// @attention Availability depends on: `BGFX_CAPS_VARIABLE_RATE_SHADING`.
// 
// _id : `View id.`
// _shadingRate : `Shading rate.`
extern fn void set_view_shading_rate(ushort _id, ShadingRate _shadingRate) @cname("bgfx_set_view_shading_rate");

// Reset all view settings to default, including the view name.
// _id : `_id View id.`
extern fn void reset_view(ushort _id) @cname("bgfx_reset_view");

// Begin submitting draw calls from thread. Obtains an encoder that can be
// used to submit draw calls, compute dispatches, and state changes.
// 
// In multithreaded mode (`BGFX_CONFIG_MULTITHREADED=1`), multiple threads
// can each obtain their own encoder and submit draw calls in parallel.
// Each encoder writes into its own uniform buffer, so there is no
// contention between threads. The maximum number of simultaneous encoders
// is configured via `Limits.maxEncoders` in `bgfx::Init` (default: 8).
// 
// When called from the API thread (the thread that called `bgfx::init`)
// with `_forceNewEncoder` set to `false`, the default internal encoder
// (encoder 0) is returned. This is the same encoder used by the legacy
// non-encoder API (`bgfx::setState`, `bgfx::submit`, etc.). When called
// from a worker thread (or with `_forceNewEncoder` set to `true`), a new
// encoder is allocated from the encoder pool.
// 
// @remarks
//   The returned `Encoder` pointer is valid until `bgfx::end` is called
//   with it. All encoders must be ended before `bgfx::frame` is called.
//   If `bgfx::frame` is called while encoders are still active, it will
//   wait for them to finish. Returns `NULL` if no encoder slots are
//   available (all `maxEncoders` slots are in use).
//   See also: `bgfx::end`, `bgfx::frame`.
// 
// _forceNewEncoder : `Force allocation of a new encoder from the pool, even when called from the API thread.`
extern fn Encoder* encoder_begin(bool _forceNewEncoder) @cname("bgfx_encoder_begin");

// End submitting draw calls from thread. Returns the encoder obtained from
// `bgfx::begin` back to the encoder pool.
// 
// After this call the `Encoder` pointer is no longer valid and must not
// be used. The encoder's recorded draw calls and state changes are finalized
// and will be included in the next frame when `bgfx::frame` is called.
// 
// @remarks
//   Must be called from the same thread that called `bgfx::begin` for
//   this encoder. All encoders must be ended before `bgfx::frame` is
//   called. The default encoder (encoder 0, used by the legacy API) is
//   managed internally and does not need to be passed to `bgfx::end`;
//   passing it is harmless but has no effect.
//   See also: `bgfx::begin`, `bgfx::frame`.
// 
// _encoder : `Encoder.`
extern fn void encoder_end(Encoder* _encoder) @cname("bgfx_encoder_end");

// Sets a debug marker. This allows you to group graphics calls together for easy browsing in
// graphics debugging tools.
// _name : `Marker name.`
// _len : `Marker name length (if length is INT32_MAX, it's expected that _name is zero terminated string.`
extern fn void encoder_set_marker(Encoder* _this, ZString _name, int _len) @cname("bgfx_encoder_set_marker");

// Set render states for draw primitive.
// 
// @remarks
//   1. To set up more complex states use:
//      `BGFX_STATE_ALPHA_REF(_ref)`,
//      `BGFX_STATE_POINT_SIZE(_size)`,
//      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
//      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
//      `BGFX_STATE_BLEND_EQUATION(_equation)`,
//      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
//   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
//      equation is specified.
// 
// _state : `State flags. Default state for primitive type is   triangles. See: `BGFX_STATE_DEFAULT`.   - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.   - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.   - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.   - `BGFX_STATE_CULL_*` - Backface culling mode.   - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.   - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.   - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.`
// _rgba : `Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and   `BGFX_STATE_BLEND_INV_FACTOR` blend modes.`
extern fn void encoder_set_state(Encoder* _this, ulong _state, uint _rgba) @cname("bgfx_encoder_set_state");

// Set condition for rendering.
// _handle : `Occlusion query handle.`
// _visible : `Render if occlusion query is visible.`
extern fn void encoder_set_condition(Encoder* _this, OcclusionQueryHandle _handle, bool _visible) @cname("bgfx_encoder_set_condition");

// Set stencil test state.
// _fstencil : `Front stencil state.`
// _bstencil : `Back stencil state. If back is set to `BGFX_STENCIL_NONE` _fstencil is applied to both front and back facing primitives.`
extern fn void encoder_set_stencil(Encoder* _this, uint _fstencil, uint _bstencil) @cname("bgfx_encoder_set_stencil");

// Set multisample coverage mask for draw primitive. Samples whose bit is clear
// in the mask are never written, regardless of the coverage the rasterizer
// computes. Only has an effect when rendering to a multisampled target.
// _mask : `Sample coverage mask.`
extern fn void encoder_set_sample_mask(Encoder* _this, uint _mask) @cname("bgfx_encoder_set_sample_mask");

// Set scissor for draw primitive.
// 
// @remark
//   To scissor for all primitives in view see `bgfx::setViewScissor`.
// 
// _x : `Position x from the left corner of the window.`
// _y : `Position y from the top corner of the window.`
// _width : `Width of view scissor region.`
// _height : `Height of view scissor region.`
extern fn ushort encoder_set_scissor(Encoder* _this, ushort _x, ushort _y, ushort _width, ushort _height) @cname("bgfx_encoder_set_scissor");

// Set scissor from cache for draw primitive.
// 
// @remark
//   To scissor for all primitives in view see `bgfx::setViewScissor`.
// 
// _cache : `Index in scissor cache.`
extern fn void encoder_set_scissor_cached(Encoder* _this, ushort _cache) @cname("bgfx_encoder_set_scissor_cached");

// Set depth control (depth bias and depth clip) for draw primitive. Overrides the
// view depth bias for this draw.
// _constant : `Constant depth bias.`
// _slopeScale : `Slope-scaled depth bias.`
// _clamp : `Depth bias clamp.`
// _depthClamp : `Disable depth clipping and clamp NDC depth to the [0,1] range instead.`
extern fn ushort encoder_set_depth_control(Encoder* _this, int _constant, float _slopeScale, float _clamp, bool _depthClamp) @cname("bgfx_encoder_set_depth_control");

// Set depth control from depth-control cache for draw primitive.
// _cache : `Index in depth control cache.`
extern fn void encoder_set_depth_control_cached(Encoder* _this, ushort _cache) @cname("bgfx_encoder_set_depth_control_cached");

// Set model matrix for draw primitive. If it is not called,
// the model will be rendered with an identity model matrix.
// _mtx : `Pointer to first matrix in array.`
// _num : `Number of matrices in array.`
extern fn uint encoder_set_transform(Encoder* _this, void* _mtx, ushort _num) @cname("bgfx_encoder_set_transform");

//  Set model matrix from matrix cache for draw primitive.
// _cache : `Index in matrix cache.`
// _num : `Number of matrices from cache.`
extern fn void encoder_set_transform_cached(Encoder* _this, uint _cache, ushort _num) @cname("bgfx_encoder_set_transform_cached");

// Reserve matrices in internal matrix cache.
// 
// @attention Pointer returned can be modified until `bgfx::frame` is called.
// 
// _transform : `Pointer to `Transform` structure.`
// _num : `Number of matrices.`
extern fn uint encoder_alloc_transform(Encoder* _this, Transform* _transform, ushort _num) @cname("bgfx_encoder_alloc_transform");

// Set shader uniform parameter for draw primitive.
// _handle : `Uniform.`
// _value : `Pointer to uniform data.`
// _num : `Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.`
extern fn void encoder_set_uniform(Encoder* _this, UniformHandle _handle, void* _value, ushort _num) @cname("bgfx_encoder_set_uniform");

// Set shader uniform parameter by reference. Unlike `Encoder::setUniform`, the data
// is not copied immediately; the renderer reads it from `_value` at frame render
// time. The pointer must remain valid and unchanged until the frame is rendered
// (up to two `bgfx::frame` calls with multithreaded submission).
// _handle : `Uniform.`
// _value : `Pointer to uniform data. Must stay valid until the frame is rendered.`
// _num : `Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.`
extern fn void encoder_set_uniform_ref(Encoder* _this, UniformHandle _handle, void* _value, ushort _num) @cname("bgfx_encoder_set_uniform_ref");

// Set shader uniform parameter for view.
// 
// @attention Uniform must be created with `bgfx::UniformFreq::View` argument.
// 
// _id : `View id.`
// _handle : `Uniform.`
// _value : `Pointer to uniform data.`
// _num : `Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.`
extern fn void set_view_uniform(ushort _id, UniformHandle _handle, void* _value, ushort _num) @cname("bgfx_set_view_uniform");

// Set shader uniform parameter for frame.
// 
// @attention Uniform must be created with `bgfx::UniformFreq::Frame` argument.
// 
// _handle : `Uniform.`
// _value : `Pointer to uniform data.`
// _num : `Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.`
extern fn void set_frame_uniform(UniformHandle _handle, void* _value, ushort _num) @cname("bgfx_set_frame_uniform");

// Set index buffer for draw primitive.
// _handle : `Index buffer.`
// _firstIndex : `First index to render.`
// _numIndices : `Number of indices to render.`
extern fn void encoder_set_index_buffer(Encoder* _this, IndexBufferHandle _handle, uint _firstIndex, uint _numIndices) @cname("bgfx_encoder_set_index_buffer");

// Set index buffer for draw primitive.
// _handle : `Dynamic index buffer.`
// _firstIndex : `First index to render.`
// _numIndices : `Number of indices to render.`
extern fn void encoder_set_dynamic_index_buffer(Encoder* _this, DynamicIndexBufferHandle _handle, uint _firstIndex, uint _numIndices) @cname("bgfx_encoder_set_dynamic_index_buffer");

// Set index buffer for draw primitive.
// _tib : `Transient index buffer.`
// _firstIndex : `First index to render.`
// _numIndices : `Number of indices to render.`
extern fn void encoder_set_transient_index_buffer(Encoder* _this, TransientIndexBuffer* _tib, uint _firstIndex, uint _numIndices) @cname("bgfx_encoder_set_transient_index_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
extern fn void encoder_set_vertex_buffer(Encoder* _this, char _stream, VertexBufferHandle _handle, uint _startVertex, uint _numVertices) @cname("bgfx_encoder_set_vertex_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
// _layoutHandle : `Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.`
extern fn void encoder_set_vertex_buffer_with_layout(Encoder* _this, char _stream, VertexBufferHandle _handle, uint _startVertex, uint _numVertices, VertexLayoutHandle _layoutHandle) @cname("bgfx_encoder_set_vertex_buffer_with_layout");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Dynamic vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
extern fn void encoder_set_dynamic_vertex_buffer(Encoder* _this, char _stream, DynamicVertexBufferHandle _handle, uint _startVertex, uint _numVertices) @cname("bgfx_encoder_set_dynamic_vertex_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Dynamic vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
// _layoutHandle : `Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.`
extern fn void encoder_set_dynamic_vertex_buffer_with_layout(Encoder* _this, char _stream, DynamicVertexBufferHandle _handle, uint _startVertex, uint _numVertices, VertexLayoutHandle _layoutHandle) @cname("bgfx_encoder_set_dynamic_vertex_buffer_with_layout");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _tvb : `Transient vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
extern fn void encoder_set_transient_vertex_buffer(Encoder* _this, char _stream, TransientVertexBuffer* _tvb, uint _startVertex, uint _numVertices) @cname("bgfx_encoder_set_transient_vertex_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _tvb : `Transient vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
// _layoutHandle : `Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.`
extern fn void encoder_set_transient_vertex_buffer_with_layout(Encoder* _this, char _stream, TransientVertexBuffer* _tvb, uint _startVertex, uint _numVertices, VertexLayoutHandle _layoutHandle) @cname("bgfx_encoder_set_transient_vertex_buffer_with_layout");

// Set number of vertices for auto generated vertices use in conjunction
// with gl_VertexID.
// 
// 
// _numVertices : `Number of vertices.`
extern fn void encoder_set_vertex_count(Encoder* _this, uint _numVertices) @cname("bgfx_encoder_set_vertex_count");

// Set instance data buffer for draw primitive.
// _idb : `Transient instance data buffer.`
// _start : `First instance data.`
// _num : `Number of data instances.`
extern fn void encoder_set_instance_data_buffer(Encoder* _this, InstanceDataBuffer* _idb, uint _start, uint _num) @cname("bgfx_encoder_set_instance_data_buffer");

// Set instance data buffer for draw primitive.
// _handle : `Vertex buffer.`
// _startVertex : `First instance data.`
// _num : `Number of data instances.`
extern fn void encoder_set_instance_data_from_vertex_buffer(Encoder* _this, VertexBufferHandle _handle, uint _startVertex, uint _num) @cname("bgfx_encoder_set_instance_data_from_vertex_buffer");

// Set instance data buffer for draw primitive.
// _handle : `Dynamic vertex buffer.`
// _startVertex : `First instance data.`
// _num : `Number of data instances.`
extern fn void encoder_set_instance_data_from_dynamic_vertex_buffer(Encoder* _this, DynamicVertexBufferHandle _handle, uint _startVertex, uint _num) @cname("bgfx_encoder_set_instance_data_from_dynamic_vertex_buffer");

// Set number of instances for auto generated instances use in conjunction
// with gl_InstanceID.
// 
// 
// _numInstances : `Number of instances.`
extern fn void encoder_set_instance_count(Encoder* _this, uint _numInstances) @cname("bgfx_encoder_set_instance_count");

// Set texture stage for draw primitive.
// _stage : `Texture unit.`
// _sampler : `Program sampler.`
// _handle : `Texture handle.`
// _flags : `Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.`
extern fn void encoder_set_texture(Encoder* _this, char _stage, UniformHandle _sampler, TextureHandle _handle, uint _flags) @cname("bgfx_encoder_set_texture");

// Set texture stage for draw primitive, selecting a sub-range of the
// texture's array layers and mip levels.
// _stage : `Texture unit.`
// _sampler : `Program sampler.`
// _handle : `Texture handle.`
// _firstLayer : `First array layer.`
// _numLayers : `Number of array layers.`
// _firstMip : `First (most detailed) mip level.`
// _numMips : `Number of mip levels.`
// _flags : `Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.`
// _lodMin : `Lowest (most detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`.`
// _lodMax : `Highest (least detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it unclamped.`
extern fn void encoder_set_texture_view(Encoder* _this, char _stage, UniformHandle _sampler, TextureHandle _handle, ushort _firstLayer, ushort _numLayers, char _firstMip, char _numMips, uint _flags, char _lodMin, char _lodMax) @cname("bgfx_encoder_set_texture_view");

// Submit an empty primitive for rendering. Uniforms and draw state
// will be applied but no geometry will be submitted. Useful in cases
// when no other draw/compute primitive is submitted to view, but it's
// desired to execute clear view.
// 
// @remark
//   These empty draw calls will sort before ordinary draw calls.
// 
// _id : `View id.`
extern fn void encoder_touch(Encoder* _this, ushort _id) @cname("bgfx_encoder_touch");

// Submit primitive for rendering.
// _id : `View id.`
// _program : `Program.`
// _depth : `Depth for sorting.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void encoder_submit(Encoder* _this, ushort _id, ProgramHandle _program, uint _depth, char _flags) @cname("bgfx_encoder_submit");

// Submit primitive with occlusion query for rendering.
// _id : `View id.`
// _program : `Program.`
// _occlusionQuery : `Occlusion query.`
// _depth : `Depth for sorting.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void encoder_submit_occlusion_query(Encoder* _this, ushort _id, ProgramHandle _program, OcclusionQueryHandle _occlusionQuery, uint _depth, char _flags) @cname("bgfx_encoder_submit_occlusion_query");

// Submit primitive for rendering with index and instance data info from
// indirect buffer.
// 
// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
// 
// _id : `View id.`
// _program : `Program.`
// _indirectHandle : `Indirect buffer.`
// _start : `First element in indirect buffer.`
// _num : `Number of draws.`
// _depth : `Depth for sorting.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void encoder_submit_indirect(Encoder* _this, ushort _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint _start, uint _num, uint _depth, char _flags) @cname("bgfx_encoder_submit_indirect");

// Submit primitive for rendering with index and instance data info and
// draw count from indirect buffers.
// 
// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
// 
// _id : `View id.`
// _program : `Program.`
// _indirectHandle : `Indirect buffer.`
// _start : `First element in indirect buffer.`
// _numHandle : `Buffer for number of draws. Must be   created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.`
// _numIndex : `Element in number buffer.`
// _numMax : `Max number of draws.`
// _depth : `Depth for sorting.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void encoder_submit_indirect_count(Encoder* _this, ushort _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint _start, IndexBufferHandle _numHandle, uint _numIndex, uint _numMax, uint _depth, char _flags) @cname("bgfx_encoder_submit_indirect_count");

// Set compute index buffer.
// _stage : `Compute stage.`
// _handle : `Index buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void encoder_set_compute_index_buffer(Encoder* _this, char _stage, IndexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_encoder_set_compute_index_buffer");

// Set compute vertex buffer.
// _stage : `Compute stage.`
// _handle : `Vertex buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void encoder_set_compute_vertex_buffer(Encoder* _this, char _stage, VertexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_encoder_set_compute_vertex_buffer");

// Set compute dynamic index buffer.
// _stage : `Compute stage.`
// _handle : `Dynamic index buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void encoder_set_compute_dynamic_index_buffer(Encoder* _this, char _stage, DynamicIndexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_encoder_set_compute_dynamic_index_buffer");

// Set compute dynamic vertex buffer.
// _stage : `Compute stage.`
// _handle : `Dynamic vertex buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void encoder_set_compute_dynamic_vertex_buffer(Encoder* _this, char _stage, DynamicVertexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_encoder_set_compute_dynamic_vertex_buffer");

// Set compute indirect buffer.
// _stage : `Compute stage.`
// _handle : `Indirect buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
extern fn void encoder_set_compute_indirect_buffer(Encoder* _this, char _stage, IndirectBufferHandle _handle, Access _access) @cname("bgfx_encoder_set_compute_indirect_buffer");

// Set compute image from texture.
// _stage : `Compute stage.`
// _handle : `Texture handle.`
// _mip : `Mip level.`
// _access : `Image access. See `Access::Enum`.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
extern fn void encoder_set_image(Encoder* _this, char _stage, TextureHandle _handle, char _mip, Access _access, TextureFormat _format) @cname("bgfx_encoder_set_image");

// Set compute image stage for draw primitive, selecting a sub-range of the
// texture's array layers and mip levels.
// _stage : `Compute stage.`
// _handle : `Texture handle.`
// _firstLayer : `First array layer.`
// _numLayers : `Number of array layers.`
// _mip : `Mip level.`
// _access : `Image access. See `Access::Enum`.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
extern fn void encoder_set_image_view(Encoder* _this, char _stage, TextureHandle _handle, ushort _firstLayer, ushort _numLayers, char _mip, Access _access, TextureFormat _format) @cname("bgfx_encoder_set_image_view");

// Dispatch compute.
// _id : `View id.`
// _program : `Compute program.`
// _numX : `Number of groups X.`
// _numY : `Number of groups Y.`
// _numZ : `Number of groups Z.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void encoder_dispatch(Encoder* _this, ushort _id, ProgramHandle _program, uint _numX, uint _numY, uint _numZ, char _flags) @cname("bgfx_encoder_dispatch");

// Dispatch compute indirect.
// _id : `View id.`
// _program : `Compute program.`
// _indirectHandle : `Indirect buffer.`
// _start : `First element in indirect buffer.`
// _num : `Number of dispatches.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void encoder_dispatch_indirect(Encoder* _this, ushort _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint _start, uint _num, char _flags) @cname("bgfx_encoder_dispatch_indirect");

// Discard previously set state for draw or compute call.
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void encoder_discard(Encoder* _this, char _flags) @cname("bgfx_encoder_discard");

// Blit texture region between two textures.
// 
// @remarks
//   The copy covers the region the two sides have in common: each side gives
//   the origin it starts at, and the size is the smaller of the two extents.
//   A zero `width`, `height` or `depth` extends to the rest of that mip.
// 
//   Blit is performed on GPU, and it is ordered within the view. In views, all
//   draw commands are executed after blit and compute commands.
// 
// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
// 
// @attention A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
//   be blitted whole: both sides start at the origin of mips of the same size, and
//   the copy covers the whole mip.
// 
// _id : `View id.`
// _dst : `Destination texture region.`
// _src : `Source texture region.`
extern fn void encoder_blit(Encoder* _this, ushort _id, TextureRegion* _dst, TextureRegion* _src) @cname("bgfx_encoder_blit");

// Blit buffer region between two buffers.
// 
// @remarks
//   The source region gives the number of bytes copied, and the destination
//   region gives only the offset they land at. A zero `size` copies the rest of
//   the source buffer. `rowPitch` and `slicePitch` are unused.
// 
//   Buffer blit is performed on GPU, and it is ordered within the view, same as
//   texture blit. In views, all draw commands are executed after blit and compute
//   commands.
// 
// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flags.
// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flag.
// @attention Source and destination buffer must be different.
// 
// _id : `View id.`
// _dst : `Destination buffer region.`
// _src : `Source buffer region.`
extern fn void encoder_blit_buffer(Encoder* _this, ushort _id, BufferRegion* _dst, BufferRegion* _src) @cname("bgfx_encoder_blit_buffer");

// Blit texture region into buffer.
// 
// @remarks
//   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
//   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
//   them tightly. `BufferRegion::init` fills in the layout the backend copies
//   fastest, and bgfx repacks internally for any other layout.
// 
//   Blit is performed on GPU, and it is ordered within the view, same as texture
//   blit. In views, all draw commands are executed after blit and compute commands.
// 
// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flag.
// 
// _id : `View id.`
// _dst : `Destination buffer region.`
// _src : `Source texture region.`
extern fn void encoder_blit_to_buffer(Encoder* _this, ushort _id, BufferRegion* _dst, TextureRegion* _src) @cname("bgfx_encoder_blit_to_buffer");

// Blit buffer contents into texture region.
// 
// @remarks
//   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
//   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
//   them tightly packed. `BufferRegion::init` fills in the layout the backend
//   copies fastest, and bgfx repacks internally for any other layout.
// 
//   Blit is performed on GPU, and it is ordered within the view, same as texture
//   blit. In views, all draw commands are executed after blit and compute commands.
// 
// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flags.
// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
// 
// _id : `View id.`
// _dst : `Destination texture region.`
// _src : `Source buffer region.`
extern fn void encoder_blit_from_buffer(Encoder* _this, ushort _id, TextureRegion* _dst, BufferRegion* _src) @cname("bgfx_encoder_blit_from_buffer");

// Request screen shot of window back buffer.
// 
// @remarks
//   `bgfx::CallbackI::screenShot` must be implemented.
// @attention Frame buffer handle must be created with OS' target native window handle.
// 
// _handle : `Frame buffer handle. If handle is `BGFX_INVALID_HANDLE` request will be made for main window back buffer.`
// _filePath : `Will be passed to `bgfx::CallbackI::screenShot` callback. If the device is lost before the screenshot is taken, `bgfx::CallbackI::fatal` reports `Fatal::DeviceLost` in that frame and `screenShot` is not called for this request.`
extern fn void request_screen_shot(FrameBufferHandle _handle, ZString _filePath) @cname("bgfx_request_screen_shot");

// Render frame. Executes the actual GPU rendering work for one frame.
// 
// In the default **multithreaded** configuration, `bgfx::renderFrame` runs
// on the **render thread** while `bgfx::frame` runs on the **API thread**.
// Their interaction is as follows:
// 
//   1. The render thread calls `bgfx::renderFrame`, which blocks waiting
//      for the API thread to signal that a new frame is ready.
//   2. On the API thread, `bgfx::frame` finishes building the frame,
//      swaps internal submit/render buffers, and signals the render thread.
//   3. `bgfx::renderFrame` wakes up, executes pre-render commands,
//      submits GPU draw calls, executes post-render commands, flips the
//      back buffer, then signals back to the API thread that rendering
//      is complete.
//   4. The API thread's next `bgfx::frame` call waits for this completion
//      signal before swapping buffers again.
// 
// This double-buffered semaphore handshake allows the API thread and
// render thread to run in parallel, overlapping CPU frame building with
// GPU rendering.
// 
// @attention `bgfx::renderFrame` is a blocking call. It waits for
//   `bgfx::frame` to be called from the API thread to process the frame.
//   If a timeout value is passed, the call will return
//   `RenderFrame::Timeout` even if `bgfx::frame` has not been called.
//   A value of -1 (default) means wait indefinitely (up to
//   `BGFX_CONFIG_API_SEMAPHORE_TIMEOUT`).
// 
// @warning This call should only be used on platforms that don't allow
//   creating a separate rendering thread. If it is called before
//   `bgfx::init`, the internal render thread won't be created by the
//   `bgfx::init` call, and the user is responsible for calling
//   `bgfx::renderFrame` on the render thread each frame. If both
//   `bgfx::renderFrame` and `bgfx::init` are called from the same
//   thread, bgfx operates in single-threaded mode and `bgfx::frame`
//   will internally invoke `bgfx::renderFrame` automatically.
//   See also: `bgfx::frame`.
// 
// _msecs : `Timeout in milliseconds.`
extern fn RenderFrame render_frame(int _msecs) @cname("bgfx_render_frame");

// Bind a native window to a secondary swap chain created with a NULL nwh.
// Pass NULL to detach and discard any pending presentation. Keep nwh NULL
// in updateSwapChain. After a successful detach the old window can be released.
// Detach before binding a different window. Rebinding the same window is a no-op.
// 
// @warning Call only on the render thread between renderFrame calls, after
//   the frame creating the swap chain has been processed.
// 
// _handle : `Window frame buffer handle.`
// _nwh : `Native window handle or NULL to detach.`
extern fn bool set_swap_chain_window(FrameBufferHandle _handle, void* _nwh) @cname("bgfx_set_swap_chain_window");

// Get internal data for interop.
// 
// @attention It's expected you understand some bgfx internals before you
//   use this call.
// 
// @warning Must be called only on render thread.
// 
extern fn InternalData* get_internal_data() @cname("bgfx_get_internal_data");

// Sets a debug marker. This allows you to group graphics calls together for easy browsing in
// graphics debugging tools.
// _name : `Marker name.`
// _len : `Marker name length (if length is INT32_MAX, it's expected that _name is zero terminated string.`
extern fn void set_marker(ZString _name, int _len) @cname("bgfx_set_marker");

// Set render states for draw primitive.
// 
// @remarks
//   1. To set up more complex states use:
//      `BGFX_STATE_ALPHA_REF(_ref)`,
//      `BGFX_STATE_POINT_SIZE(_size)`,
//      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
//      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
//      `BGFX_STATE_BLEND_EQUATION(_equation)`,
//      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
//   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
//      equation is specified.
// 
// _state : `State flags. Default state for primitive type is   triangles. See: `BGFX_STATE_DEFAULT`.   - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.   - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.   - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.   - `BGFX_STATE_CULL_*` - Backface culling mode.   - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.   - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.   - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.`
// _rgba : `Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and   `BGFX_STATE_BLEND_INV_FACTOR` blend modes.`
extern fn void set_state(ulong _state, uint _rgba) @cname("bgfx_set_state");

// Set condition for rendering.
// _handle : `Occlusion query handle.`
// _visible : `Render if occlusion query is visible.`
extern fn void set_condition(OcclusionQueryHandle _handle, bool _visible) @cname("bgfx_set_condition");

// Set stencil test state.
// _fstencil : `Front stencil state.`
// _bstencil : `Back stencil state. If back is set to `BGFX_STENCIL_NONE` _fstencil is applied to both front and back facing primitives.`
extern fn void set_stencil(uint _fstencil, uint _bstencil) @cname("bgfx_set_stencil");

// Set multisample coverage mask for draw primitive. Samples whose bit is clear
// in the mask are never written, regardless of the coverage the rasterizer
// computes. Only has an effect when rendering to a multisampled target.
// _mask : `Sample coverage mask.`
extern fn void set_sample_mask(uint _mask) @cname("bgfx_set_sample_mask");

// Set scissor for draw primitive.
// 
// @remark
//   To scissor for all primitives in view see `bgfx::setViewScissor`.
// 
// _x : `Position x from the left corner of the window.`
// _y : `Position y from the top corner of the window.`
// _width : `Width of view scissor region.`
// _height : `Height of view scissor region.`
extern fn ushort set_scissor(ushort _x, ushort _y, ushort _width, ushort _height) @cname("bgfx_set_scissor");

// Set scissor from cache for draw primitive.
// 
// @remark
//   To scissor for all primitives in view see `bgfx::setViewScissor`.
// 
// _cache : `Index in scissor cache.`
extern fn void set_scissor_cached(ushort _cache) @cname("bgfx_set_scissor_cached");

// Set depth control (depth bias and depth clip) for draw primitive. Overrides the
// view depth bias for this draw.
// _constant : `Constant depth bias.`
// _slopeScale : `Slope-scaled depth bias.`
// _clamp : `Depth bias clamp.`
// _depthClamp : `Disable depth clipping and clamp NDC depth to the [0,1] range instead.`
extern fn ushort set_depth_control(int _constant, float _slopeScale, float _clamp, bool _depthClamp) @cname("bgfx_set_depth_control");

// Set depth control from depth-control cache for draw primitive.
// _cache : `Index in depth control cache.`
extern fn void set_depth_control_cached(ushort _cache) @cname("bgfx_set_depth_control_cached");

// Set model matrix for draw primitive. If it is not called,
// the model will be rendered with an identity model matrix.
// _mtx : `Pointer to first matrix in array.`
// _num : `Number of matrices in array.`
extern fn uint set_transform(void* _mtx, ushort _num) @cname("bgfx_set_transform");

//  Set model matrix from matrix cache for draw primitive.
// _cache : `Index in matrix cache.`
// _num : `Number of matrices from cache.`
extern fn void set_transform_cached(uint _cache, ushort _num) @cname("bgfx_set_transform_cached");

// Reserve matrices in internal matrix cache.
// 
// @attention Pointer returned can be modified until `bgfx::frame` is called.
// 
// _transform : `Pointer to `Transform` structure.`
// _num : `Number of matrices.`
extern fn uint alloc_transform(Transform* _transform, ushort _num) @cname("bgfx_alloc_transform");

// Set shader uniform parameter for draw primitive.
// _handle : `Uniform.`
// _value : `Pointer to uniform data.`
// _num : `Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.`
extern fn void set_uniform(UniformHandle _handle, void* _value, ushort _num) @cname("bgfx_set_uniform");

// Set shader uniform parameter by reference. Unlike `bgfx::setUniform`, the data
// is not copied immediately; the renderer reads it from `_value` at frame render
// time. The pointer must remain valid and unchanged until the frame is rendered
// (up to two `bgfx::frame` calls with multithreaded submission).
// _handle : `Uniform.`
// _value : `Pointer to uniform data. Must stay valid until the frame is rendered.`
// _num : `Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.`
extern fn void set_uniform_ref(UniformHandle _handle, void* _value, ushort _num) @cname("bgfx_set_uniform_ref");

// Set index buffer for draw primitive.
// _handle : `Index buffer.`
// _firstIndex : `First index to render.`
// _numIndices : `Number of indices to render.`
extern fn void set_index_buffer(IndexBufferHandle _handle, uint _firstIndex, uint _numIndices) @cname("bgfx_set_index_buffer");

// Set index buffer for draw primitive.
// _handle : `Dynamic index buffer.`
// _firstIndex : `First index to render.`
// _numIndices : `Number of indices to render.`
extern fn void set_dynamic_index_buffer(DynamicIndexBufferHandle _handle, uint _firstIndex, uint _numIndices) @cname("bgfx_set_dynamic_index_buffer");

// Set index buffer for draw primitive.
// _tib : `Transient index buffer.`
// _firstIndex : `First index to render.`
// _numIndices : `Number of indices to render.`
extern fn void set_transient_index_buffer(TransientIndexBuffer* _tib, uint _firstIndex, uint _numIndices) @cname("bgfx_set_transient_index_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
extern fn void set_vertex_buffer(char _stream, VertexBufferHandle _handle, uint _startVertex, uint _numVertices) @cname("bgfx_set_vertex_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
// _layoutHandle : `Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.`
extern fn void set_vertex_buffer_with_layout(char _stream, VertexBufferHandle _handle, uint _startVertex, uint _numVertices, VertexLayoutHandle _layoutHandle) @cname("bgfx_set_vertex_buffer_with_layout");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Dynamic vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
extern fn void set_dynamic_vertex_buffer(char _stream, DynamicVertexBufferHandle _handle, uint _startVertex, uint _numVertices) @cname("bgfx_set_dynamic_vertex_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _handle : `Dynamic vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
// _layoutHandle : `Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.`
extern fn void set_dynamic_vertex_buffer_with_layout(char _stream, DynamicVertexBufferHandle _handle, uint _startVertex, uint _numVertices, VertexLayoutHandle _layoutHandle) @cname("bgfx_set_dynamic_vertex_buffer_with_layout");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _tvb : `Transient vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
extern fn void set_transient_vertex_buffer(char _stream, TransientVertexBuffer* _tvb, uint _startVertex, uint _numVertices) @cname("bgfx_set_transient_vertex_buffer");

// Set vertex buffer for draw primitive.
// _stream : `Vertex stream.`
// _tvb : `Transient vertex buffer.`
// _startVertex : `First vertex to render.`
// _numVertices : `Number of vertices to render.`
// _layoutHandle : `Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.`
extern fn void set_transient_vertex_buffer_with_layout(char _stream, TransientVertexBuffer* _tvb, uint _startVertex, uint _numVertices, VertexLayoutHandle _layoutHandle) @cname("bgfx_set_transient_vertex_buffer_with_layout");

// Set number of vertices for auto generated vertices use in conjunction
// with gl_VertexID.
// 
// 
// _numVertices : `Number of vertices.`
extern fn void set_vertex_count(uint _numVertices) @cname("bgfx_set_vertex_count");

// Set instance data buffer for draw primitive.
// _idb : `Transient instance data buffer.`
// _start : `First instance data.`
// _num : `Number of data instances.`
extern fn void set_instance_data_buffer(InstanceDataBuffer* _idb, uint _start, uint _num) @cname("bgfx_set_instance_data_buffer");

// Set instance data buffer for draw primitive.
// _handle : `Vertex buffer.`
// _startVertex : `First instance data.`
// _num : `Number of data instances.`
extern fn void set_instance_data_from_vertex_buffer(VertexBufferHandle _handle, uint _startVertex, uint _num) @cname("bgfx_set_instance_data_from_vertex_buffer");

// Set instance data buffer for draw primitive.
// _handle : `Dynamic vertex buffer.`
// _startVertex : `First instance data.`
// _num : `Number of data instances.`
extern fn void set_instance_data_from_dynamic_vertex_buffer(DynamicVertexBufferHandle _handle, uint _startVertex, uint _num) @cname("bgfx_set_instance_data_from_dynamic_vertex_buffer");

// Set number of instances for auto generated instances use in conjunction
// with gl_InstanceID.
// 
// 
// _numInstances : `Number of instances.`
extern fn void set_instance_count(uint _numInstances) @cname("bgfx_set_instance_count");

// Set texture stage for draw primitive.
// _stage : `Texture unit.`
// _sampler : `Program sampler.`
// _handle : `Texture handle.`
// _flags : `Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.`
extern fn void set_texture(char _stage, UniformHandle _sampler, TextureHandle _handle, uint _flags) @cname("bgfx_set_texture");

// Set texture stage for draw primitive, selecting a sub-range of the
// texture's array layers and mip levels.
// _stage : `Texture unit.`
// _sampler : `Program sampler.`
// _handle : `Texture handle.`
// _firstLayer : `First array layer.`
// _numLayers : `Number of array layers.`
// _firstMip : `First (most detailed) mip level.`
// _numMips : `Number of mip levels.`
// _flags : `Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.`
// _lodMin : `Lowest (most detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`.`
// _lodMax : `Highest (least detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it unclamped.`
extern fn void set_texture_view(char _stage, UniformHandle _sampler, TextureHandle _handle, ushort _firstLayer, ushort _numLayers, char _firstMip, char _numMips, uint _flags, char _lodMin, char _lodMax) @cname("bgfx_set_texture_view");

// Submit an empty primitive for rendering. Uniforms and draw state
// will be applied but no geometry will be submitted.
// 
// @remark
//   These empty draw calls will sort before ordinary draw calls.
// 
// _id : `View id.`
extern fn void touch(ushort _id) @cname("bgfx_touch");

// Submit primitive for rendering.
// _id : `View id.`
// _program : `Program.`
// _depth : `Depth for sorting.`
// _flags : `Which states to discard for next draw. See `BGFX_DISCARD_*`.`
extern fn void submit(ushort _id, ProgramHandle _program, uint _depth, char _flags) @cname("bgfx_submit");

// Submit primitive with occlusion query for rendering.
// _id : `View id.`
// _program : `Program.`
// _occlusionQuery : `Occlusion query.`
// _depth : `Depth for sorting.`
// _flags : `Which states to discard for next draw. See `BGFX_DISCARD_*`.`
extern fn void submit_occlusion_query(ushort _id, ProgramHandle _program, OcclusionQueryHandle _occlusionQuery, uint _depth, char _flags) @cname("bgfx_submit_occlusion_query");

// Submit primitive for rendering with index and instance data info from
// indirect buffer.
// 
// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
// 
// _id : `View id.`
// _program : `Program.`
// _indirectHandle : `Indirect buffer.`
// _start : `First element in indirect buffer.`
// _num : `Number of draws.`
// _depth : `Depth for sorting.`
// _flags : `Which states to discard for next draw. See `BGFX_DISCARD_*`.`
extern fn void submit_indirect(ushort _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint _start, uint _num, uint _depth, char _flags) @cname("bgfx_submit_indirect");

// Submit primitive for rendering with index and instance data info and
// draw count from indirect buffers.
// 
// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
// 
// _id : `View id.`
// _program : `Program.`
// _indirectHandle : `Indirect buffer.`
// _start : `First element in indirect buffer.`
// _numHandle : `Buffer for number of draws. Must be   created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.`
// _numIndex : `Element in number buffer.`
// _numMax : `Max number of draws.`
// _depth : `Depth for sorting.`
// _flags : `Which states to discard for next draw. See `BGFX_DISCARD_*`.`
extern fn void submit_indirect_count(ushort _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint _start, IndexBufferHandle _numHandle, uint _numIndex, uint _numMax, uint _depth, char _flags) @cname("bgfx_submit_indirect_count");

// Set compute index buffer.
// _stage : `Compute stage.`
// _handle : `Index buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void set_compute_index_buffer(char _stage, IndexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_set_compute_index_buffer");

// Set compute vertex buffer.
// _stage : `Compute stage.`
// _handle : `Vertex buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void set_compute_vertex_buffer(char _stage, VertexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_set_compute_vertex_buffer");

// Set compute dynamic index buffer.
// _stage : `Compute stage.`
// _handle : `Dynamic index buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void set_compute_dynamic_index_buffer(char _stage, DynamicIndexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_set_compute_dynamic_index_buffer");

// Set compute dynamic vertex buffer.
// _stage : `Compute stage.`
// _handle : `Dynamic vertex buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
// _offset : `Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.`
// _size : `Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.`
extern fn void set_compute_dynamic_vertex_buffer(char _stage, DynamicVertexBufferHandle _handle, Access _access, uint _offset, uint _size) @cname("bgfx_set_compute_dynamic_vertex_buffer");

// Set compute indirect buffer.
// _stage : `Compute stage.`
// _handle : `Indirect buffer handle.`
// _access : `Buffer access. See `Access::Enum`.`
extern fn void set_compute_indirect_buffer(char _stage, IndirectBufferHandle _handle, Access _access) @cname("bgfx_set_compute_indirect_buffer");

// Set compute image from texture.
// _stage : `Compute stage.`
// _handle : `Texture handle.`
// _mip : `Mip level.`
// _access : `Image access. See `Access::Enum`.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
extern fn void set_image(char _stage, TextureHandle _handle, char _mip, Access _access, TextureFormat _format) @cname("bgfx_set_image");

// Set compute image stage for draw primitive, selecting a sub-range of the
// texture's array layers and mip levels.
// _stage : `Compute stage.`
// _handle : `Texture handle.`
// _firstLayer : `First array layer.`
// _numLayers : `Number of array layers.`
// _mip : `Mip level.`
// _access : `Image access. See `Access::Enum`.`
// _format : `Texture format. See: `TextureFormat::Enum`.`
extern fn void set_image_view(char _stage, TextureHandle _handle, ushort _firstLayer, ushort _numLayers, char _mip, Access _access, TextureFormat _format) @cname("bgfx_set_image_view");

// Dispatch compute.
// _id : `View id.`
// _program : `Compute program.`
// _numX : `Number of groups X.`
// _numY : `Number of groups Y.`
// _numZ : `Number of groups Z.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void dispatch(ushort _id, ProgramHandle _program, uint _numX, uint _numY, uint _numZ, char _flags) @cname("bgfx_dispatch");

// Dispatch compute indirect.
// _id : `View id.`
// _program : `Compute program.`
// _indirectHandle : `Indirect buffer.`
// _start : `First element in indirect buffer.`
// _num : `Number of dispatches.`
// _flags : `Discard or preserve states. See `BGFX_DISCARD_*`.`
extern fn void dispatch_indirect(ushort _id, ProgramHandle _program, IndirectBufferHandle _indirectHandle, uint _start, uint _num, char _flags) @cname("bgfx_dispatch_indirect");

// Discard previously set state for draw or compute call.
// _flags : `Draw/compute states to discard.`
extern fn void discard(char _flags) @cname("bgfx_discard");

// Blit texture region between two textures.
// 
// @remarks
//   The copy covers the region the two sides have in common: each side gives
//   the origin it starts at, and the size is the smaller of the two extents.
//   A zero `width`, `height` or `depth` extends to the rest of that mip.
// 
//   Blit is performed on GPU, and it is ordered within the view. In views, all
//   draw commands are executed after blit and compute commands.
// 
// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
// 
// @attention A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
//   be blitted whole: both sides start at the origin of mips of the same size, and
//   the copy covers the whole mip.
// 
// _id : `View id.`
// _dst : `Destination texture region.`
// _src : `Source texture region.`
extern fn void blit(ushort _id, TextureRegion* _dst, TextureRegion* _src) @cname("bgfx_blit");

// Blit buffer region between two buffers.
// 
// @remarks
//   The source region gives the number of bytes copied, and the destination
//   region gives only the offset they land at. A zero `size` copies the rest of
//   the source buffer. `rowPitch` and `slicePitch` are unused.
// 
//   Buffer blit is performed on GPU, and it is ordered within the view, same as
//   texture blit. In views, all draw commands are executed after blit and compute
//   commands.
// 
// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flags.
// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flag.
// @attention Source and destination buffer must be different.
// 
// _id : `View id.`
// _dst : `Destination buffer region.`
// _src : `Source buffer region.`
extern fn void blit_buffer(ushort _id, BufferRegion* _dst, BufferRegion* _src) @cname("bgfx_blit_buffer");

// Blit texture region into buffer.
// 
// @remarks
//   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
//   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
//   them tightly. `BufferRegion::init` fills in the layout the backend copies
//   fastest, and bgfx repacks internally for any other layout.
// 
//   Blit is performed on GPU, and it is ordered within the view, same as texture
//   blit. In views, all draw commands are executed after blit and compute commands.
// 
// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flag.
// 
// _id : `View id.`
// _dst : `Destination buffer region.`
// _src : `Source texture region.`
extern fn void blit_to_buffer(ushort _id, BufferRegion* _dst, TextureRegion* _src) @cname("bgfx_blit_to_buffer");

// Blit buffer contents into texture region.
// 
// @remarks
//   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
//   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
//   them tightly packed. `BufferRegion::init` fills in the layout the backend
//   copies fastest, and bgfx repacks internally for any other layout.
// 
//   Blit is performed on GPU, and it is ordered within the view, same as texture
//   blit. In views, all draw commands are executed after blit and compute commands.
// 
// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
//   `BGFX_BUFFER_DRAW_INDIRECT` flags.
// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
// 
// _id : `View id.`
// _dst : `Destination texture region.`
// _src : `Source buffer region.`
extern fn void blit_from_buffer(ushort _id, TextureRegion* _dst, BufferRegion* _src) @cname("bgfx_blit_from_buffer");

