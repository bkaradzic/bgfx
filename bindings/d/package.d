/+
+ ┌==============================┐
+ │ AUTO GENERATED! DO NOT EDIT! │
+ └==============================┘
+/
module bgfx;

import bindbc.common.types: c_int64, c_uint64, va_list;
import bindbc.bgfx.config;
static import bgfx.impl;

enum uint apiVersion = 177;

alias ViewID = ushort;

enum invalidHandle(T) = T(ushort.max);

alias ReleaseFn = extern(C++) void function(void* ptr, void* userData) nothrow;

///Memory release callback.

///Color RGB/alpha/depth write. When it's not specified write will be disabled.
alias StateWrite_ = ulong;
enum StateWrite: StateWrite_{
	r     = 0x0000_0000_0000_0001, ///Enable R write.
	g     = 0x0000_0000_0000_0002, ///Enable G write.
	b     = 0x0000_0000_0000_0004, ///Enable B write.
	a     = 0x0000_0000_0000_0008, ///Enable alpha write.
	z     = 0x0000_0040_0000_0000, ///Enable depth write.
	rgb   = 0x0000_0000_0000_0007, ///Enable RGB write.
	mask  = 0x0000_0040_0000_000F, ///Write all channels mask.
}

///Depth test state. When `BGFX_STATE_DEPTH_` is not specified depth test will be disabled.
alias StateDepthTest_ = ulong;
enum StateDepthTest: StateDepthTest_{
	less      = 0x0000_0000_0000_0010, ///Enable depth test, less.
	lEqual    = 0x0000_0000_0000_0020, ///Enable depth test, less or equal.
	equal     = 0x0000_0000_0000_0030, ///Enable depth test, equal.
	gEqual    = 0x0000_0000_0000_0040, ///Enable depth test, greater or equal.
	greater   = 0x0000_0000_0000_0050, ///Enable depth test, greater.
	notEqual  = 0x0000_0000_0000_0060, ///Enable depth test, not equal.
	never     = 0x0000_0000_0000_0070, ///Enable depth test, never.
	always    = 0x0000_0000_0000_0080, ///Enable depth test, always.
	shift     = 4, ///Depth test state bit shift
	mask      = 0x0000_0000_0000_00F0, ///Depth test state bit mask
}

/**
Use BGFX_STATE_BLEND_FUNC(_src, _dst) or BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)
helper macros.
*/
alias StateBlend_ = ulong;
enum StateBlend: StateBlend_{
	zero         = 0x0000_0000_0000_1000, ///0, 0, 0, 0
	one          = 0x0000_0000_0000_2000, ///1, 1, 1, 1
	srcColor     = 0x0000_0000_0000_3000, ///Rs, Gs, Bs, As
	srcColour    = srcColor,
	invSrcColor  = 0x0000_0000_0000_4000, ///1-Rs, 1-Gs, 1-Bs, 1-As
	invSrcColour = invSrcColor,
	srcAlpha     = 0x0000_0000_0000_5000, ///As, As, As, As
	invSrcAlpha  = 0x0000_0000_0000_6000, ///1-As, 1-As, 1-As, 1-As
	dstAlpha     = 0x0000_0000_0000_7000, ///Ad, Ad, Ad, Ad
	invDstAlpha  = 0x0000_0000_0000_8000, ///1-Ad, 1-Ad, 1-Ad ,1-Ad
	dstColor     = 0x0000_0000_0000_9000, ///Rd, Gd, Bd, Ad
	dstColour    = dstColor,
	invDstColor  = 0x0000_0000_0000_A000, ///1-Rd, 1-Gd, 1-Bd, 1-Ad
	invDstColour = invDstColor,
	srcAlphaSat  = 0x0000_0000_0000_B000, ///f, f, f, 1; f = min(As, 1-Ad)
	factor       = 0x0000_0000_0000_C000, ///Blend factor
	invFactor    = 0x0000_0000_0000_D000, ///1-Blend factor
	shift        = 12, ///Blend state bit shift
	mask         = 0x0000_0000_0FFF_F000, ///Blend state bit mask
}

/**
Use BGFX_STATE_BLEND_EQUATION(_equation) or BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)
helper macros.
*/
alias StateBlendEquation_ = ulong;
enum StateBlendEquation: StateBlendEquation_{
	add     = 0x0000_0000_0000_0000, ///Blend add: src + dst.
	sub     = 0x0000_0000_1000_0000, ///Blend subtract: src - dst.
	revSub  = 0x0000_0000_2000_0000, ///Blend reverse subtract: dst - src.
	min     = 0x0000_0000_3000_0000, ///Blend min: min(src, dst).
	max     = 0x0000_0000_4000_0000, ///Blend max: max(src, dst).
	shift   = 28, ///Blend equation bit shift
	mask    = 0x0000_0003_F000_0000, ///Blend equation bit mask
}

///Cull state. When `BGFX_STATE_CULL_*` is not specified culling will be disabled.
alias StateCull_ = ulong;
enum StateCull: StateCull_{
	cw     = 0x0000_0010_0000_0000, ///Cull clockwise triangles.
	ccw    = 0x0000_0020_0000_0000, ///Cull counter-clockwise triangles.
	acw    = ccw,
	shift  = 36, ///Culling mode bit shift
	mask   = 0x0000_0030_0000_0000, ///Culling mode bit mask
}

///Alpha reference value.
alias StateAlphaRef_ = ulong;
enum StateAlphaRef: StateAlphaRef_{
	shift  = 40, ///Alpha reference bit shift
	mask   = 0x0000_FF00_0000_0000, ///Alpha reference bit mask
}
StateAlphaRef_ toStateAlphaRef(ulong v) nothrow @nogc pure @safe{ return (v << StateAlphaRef.shift) & StateAlphaRef.mask; }

alias StatePT_ = ulong;
enum StatePT: StatePT_{
	triStrip   = 0x0001_0000_0000_0000, ///Tristrip.
	lines      = 0x0002_0000_0000_0000, ///Lines.
	lineStrip  = 0x0003_0000_0000_0000, ///Line strip.
	points     = 0x0004_0000_0000_0000, ///Points.
	shift      = 48, ///Primitive type bit shift
	mask       = 0x0007_0000_0000_0000, ///Primitive type bit mask
}

///Point size value.
alias StatePointSize_ = ulong;
enum StatePointSize: StatePointSize_{
	shift  = 52, ///Point size bit shift
	mask   = 0x00F0_0000_0000_0000, ///Point size bit mask
}
StatePointSize_ toStatePointSize(ulong v) nothrow @nogc pure @safe{ return (v << StatePointSize.shift) & StatePointSize.mask; }

/**
Enable MSAA write when writing into MSAA frame buffer.
This flag is ignored when not writing into MSAA frame buffer.
*/
alias State_ = ulong;
enum State: State_{
	msaa                  = 0x0100_0000_0000_0000, ///Enable MSAA rasterization.
	lineAA                = 0x0200_0000_0000_0000, ///Enable line AA rasterization.
	conservativeRaster    = 0x0400_0000_0000_0000, ///Enable conservative rasterization.
	none                  = 0x0000_0000_0000_0000, ///No state.
	frontCCW              = 0x0000_0080_0000_0000, ///Front counter-clockwise (default is clockwise).
	frontACW              = frontCCW,
	blendIndependent      = 0x0000_0004_0000_0000, ///Enable blend independent.
	blendAlphaToCoverage  = 0x0000_0008_0000_0000, ///Enable alpha to coverage.
	/**
	Default state is write to RGB, alpha, and depth with depth test less enabled, with clockwise
	culling and MSAA (when writing into MSAA frame buffer, otherwise this flag is ignored).
	*/
	default_              = StateWrite.rgb | StateWrite.a | StateWrite.z | StateDepthTest.less | StateCull.cw | State.msaa,
	mask                  = 0xFFFF_FFFF_FFFF_FFFF, ///State bit mask
}

///Do not use!
alias StateReserved_ = ulong;
enum StateReserved: StateReserved_{
	shift  = 61,
	mask   = 0xE000_0000_0000_0000,
}

///Set stencil ref value.
alias StencilFuncRef_ = uint;
enum StencilFuncRef: StencilFuncRef_{
	shift  = 0,
	mask   = 0x0000_00FF,
}
StencilFuncRef_ toStencilFuncRef(uint v) nothrow @nogc pure @safe{ return (v << StencilFuncRef.shift) & StencilFuncRef.mask; }

///Set stencil rmask value.
alias StencilFuncRMask_ = uint;
enum StencilFuncRMask: StencilFuncRMask_{
	shift  = 8,
	mask   = 0x0000_FF00,
}
StencilFuncRMask_ toStencilFuncRMask(uint v) nothrow @nogc pure @safe{ return (v << StencilFuncRMask.shift) & StencilFuncRMask.mask; }

alias Stencil_ = uint;
enum Stencil: Stencil_{
	none  = 0x0000_FF00, ///No stencil test.
	mask  = 0xFFFF_FFFF, ///Stencil front or back mask.
}

alias StencilTest_ = uint;
enum StencilTest: StencilTest_{
	less      = 0x0001_0000, ///Enable stencil test, less.
	lEqual    = 0x0002_0000, ///Enable stencil test, less or equal.
	equal     = 0x0003_0000, ///Enable stencil test, equal.
	gEqual    = 0x0004_0000, ///Enable stencil test, greater or equal.
	greater   = 0x0005_0000, ///Enable stencil test, greater.
	notEqual  = 0x0006_0000, ///Enable stencil test, not equal.
	never     = 0x0007_0000, ///Enable stencil test, never.
	always    = 0x0008_0000, ///Enable stencil test, always.
	shift     = 16, ///Stencil test bit shift
	mask      = 0x000F_0000, ///Stencil test bit mask
}

alias StencilOpFailS_ = uint;
enum StencilOpFailS: StencilOpFailS_{
	zero     = 0x0000_0000, ///Zero.
	keep     = 0x0010_0000, ///Keep.
	replace  = 0x0020_0000, ///Replace.
	incr     = 0x0030_0000, ///Increment and wrap.
	incrSat  = 0x0040_0000, ///Increment and clamp.
	decr     = 0x0050_0000, ///Decrement and wrap.
	decrSat  = 0x0060_0000, ///Decrement and clamp.
	invert   = 0x0070_0000, ///Invert.
	shift    = 20, ///Stencil operation fail bit shift
	mask     = 0x00F0_0000, ///Stencil operation fail bit mask
}

alias StencilOpFailZ_ = uint;
enum StencilOpFailZ: StencilOpFailZ_{
	zero     = 0x0000_0000, ///Zero.
	keep     = 0x0100_0000, ///Keep.
	replace  = 0x0200_0000, ///Replace.
	incr     = 0x0300_0000, ///Increment and wrap.
	incrSat  = 0x0400_0000, ///Increment and clamp.
	decr     = 0x0500_0000, ///Decrement and wrap.
	decrSat  = 0x0600_0000, ///Decrement and clamp.
	invert   = 0x0700_0000, ///Invert.
	shift    = 24, ///Stencil operation depth fail bit shift
	mask     = 0x0F00_0000, ///Stencil operation depth fail bit mask
}

alias StencilOpPassZ_ = uint;
enum StencilOpPassZ: StencilOpPassZ_{
	zero     = 0x0000_0000, ///Zero.
	keep     = 0x1000_0000, ///Keep.
	replace  = 0x2000_0000, ///Replace.
	incr     = 0x3000_0000, ///Increment and wrap.
	incrSat  = 0x4000_0000, ///Increment and clamp.
	decr     = 0x5000_0000, ///Decrement and wrap.
	decrSat  = 0x6000_0000, ///Decrement and clamp.
	invert   = 0x7000_0000, ///Invert.
	shift    = 28, ///Stencil operation depth pass bit shift
	mask     = 0xF000_0000, ///Stencil operation depth pass bit mask
}

alias Clear_ = ushort;
enum Clear: Clear_{
	none              = 0x0000, ///No clear flags.
	color             = 0x0001, ///Clear color.
	colour            = color,
	depth             = 0x0002, ///Clear depth.
	stencil           = 0x0004, ///Clear stencil.
	discardColor0     = 0x0008, ///Discard frame buffer attachment 0.
	discardColour0    = discardColor0,
	discardColor1     = 0x0010, ///Discard frame buffer attachment 1.
	discardColour1    = discardColor1,
	discardColor2     = 0x0020, ///Discard frame buffer attachment 2.
	discardColour2    = discardColor2,
	discardColor3     = 0x0040, ///Discard frame buffer attachment 3.
	discardColour3    = discardColor3,
	discardColor4     = 0x0080, ///Discard frame buffer attachment 4.
	discardColour4    = discardColor4,
	discardColor5     = 0x0100, ///Discard frame buffer attachment 5.
	discardColour5    = discardColor5,
	discardColor6     = 0x0200, ///Discard frame buffer attachment 6.
	discardColour6    = discardColor6,
	discardColor7     = 0x0400, ///Discard frame buffer attachment 7.
	discardColour7    = discardColor7,
	discardDepth      = 0x0800, ///Discard frame buffer depth attachment.
	discardStencil    = 0x1000, ///Discard frame buffer stencil attachment.
	discardColorMask  = 0x07F8,
	discardColourMask = discardColorMask,
	discardMask       = 0x1FF8,
}

/**
Rendering state discard. When state is preserved in submit, rendering states can be discarded
on a finer grain.
*/
alias Discard_ = ubyte;
enum Discard: Discard_{
	none           = 0x00, ///Preserve everything.
	bindings       = 0x01, ///Discard texture sampler and buffer bindings.
	indexBuffer    = 0x02, ///Discard index buffer.
	instanceData   = 0x04, ///Discard instance data.
	state          = 0x08, ///Discard state and uniform bindings.
	transform      = 0x10, ///Discard transform.
	vertexStreams  = 0x20, ///Discard vertex streams.
	all            = 0xFF, ///Discard all states.
}

alias Debug_ = uint;
enum Debug: Debug_{
	none       = 0x0000_0000, ///No debug.
	wireframe  = 0x0000_0001, ///Enable wireframe for all primitives.
	/**
	Enable infinitely fast hardware test. No draw calls will be submitted to driver.
	It's useful when profiling to quickly assess bottleneck between CPU and GPU.
	*/
	ifh        = 0x0000_0002,
	stats      = 0x0000_0004, ///Enable statistics display.
	text       = 0x0000_0008, ///Enable debug text display.
	profiler   = 0x0000_0010, ///Enable profiler. This causes per-view statistics to be collected, available through `bgfx::Stats::ViewStats`. This is unrelated to the profiler functions in `bgfx::CallbackI`.
}

alias Diagnostic_ = uint;
enum Diagnostic: Diagnostic_{
	none            = 0x0000_0000, ///No diagnostics.
	/**
	Report informational debug layer messages, not only warnings and errors.
	Requires `Init::debug`.
	*/
	verbose         = 0x0000_0001,
	/**
	Enable GPU-based validation (D3D12 GPU-based validation, Vulkan GPU-assisted
	validation). Requires `Init::debug`.
	*/
	gpuValidation   = 0x0000_0002,
	/**
	Enable queue synchronization validation (D3D12 synchronized command queue
	validation, Vulkan synchronization validation). Requires `Init::debug`.
	*/
	syncValidation  = 0x0000_0004,
	/**
	Wait for the GPU to finish each submitted command buffer before recording
	the next one.
	*/
	serialize       = 0x0000_0008,
	/**
	Check that the type of every fragment shader output a draw call writes matches
	the frame buffer attachment it's written to. Requires `Init::debug`.
	*/
	drawValidation  = 0x0000_0010,
}

alias Buffer_ = ushort;
enum Buffer: Buffer_{
	none              = 0x0000,
	computeRead       = 0x0100, ///Buffer will be read by shader.
	computeWrite      = 0x0200, ///Buffer will be used for writing.
	drawIndirect      = 0x0400, ///Buffer will be used for storing draw indirect commands.
	allowResize       = 0x0800, ///Allow dynamic index/vertex buffer resize during update.
	index32           = 0x1000, ///Index buffer contains 32-bit indices.
	computeReadWrite  = 0x0300,
}

alias Texture_ = ulong;
enum Texture: Texture_{
	none            = 0x0000_0000_0000_0000,
	msaaSample      = 0x0000_0008_0000_0000, ///Texture will be used for MSAA sampling.
	rt              = 0x0000_0010_0000_0000, ///Render target no MSAA.
	computeWrite    = 0x0000_1000_0000_0000, ///Texture will be used for compute write.
	srgb            = 0x0000_2000_0000_0000, ///Sample texture as sRGB.
	blitDst         = 0x0000_4000_0000_0000, ///Texture will be used as blit destination.
	readBack        = 0x0000_8000_0000_0000, ///Texture will be used for read back from GPU.
	/**
	Render target's contents are kept only within a render pass:
	not loaded, not stored (a multisampled one is still resolved).
	Its memory is not allocated where the renderer can do without it.
	*/
	rtTransient     = 0x0000_0100_0000_0000,
	externalShared  = 0x0001_0000_0000_0000, ///Texture is shared with other device or other process.
	/**
	Texture may be sampled and rendered with either sRGB-ness,
	not just the one implied by its format. Every bind and
	attachment must then state the encoding it wants (see
	`BGFX_SAMPLER_SRGB`, `BGFX_ATTACHMENT_SRGB`). Costs nothing
	until used, but may disable texture compression on some
	hardware.
	*/
	srgbMutable     = 0x0040_0000_0000_0000,
}

///Do not use! Top nibble is reserved for internal texture flags (see bgfx_p.h).
alias TextureReserved_ = ulong;
enum TextureReserved: TextureReserved_{
	shift  = 60,
	mask   = 0xF000_0000_0000_0000,
}

alias TextureRTMSAA_ = ulong;
enum TextureRTMSAA: TextureRTMSAA_{
	x2     = 0x0000_0020_0000_0000, ///Render target MSAAx2 mode.
	x4     = 0x0000_0030_0000_0000, ///Render target MSAAx4 mode.
	x8     = 0x0000_0040_0000_0000, ///Render target MSAAx8 mode.
	x16    = 0x0000_0050_0000_0000, ///Render target MSAAx16 mode.
	shift  = 36,
	mask   = 0x0000_0070_0000_0000,
}

alias TextureRT_ = ulong;
enum TextureRT: TextureRT_{
	writeOnly  = 0x0000_0080_0000_0000, ///Render target will be used for writing
	shift      = 36,
	mask       = 0x0000_00F0_0000_0000,
}

/**
Mip level count, `BGFX_TEXTURE_MIP_COUNT(n)`. Overrides `_hasMips` of
`createTexture2D`, `createTexture3D` and `createTextureCube`: the texture
gets `n` levels, clamped to the full chain for its size. Zero keeps the
`_hasMips` behaviour. A texture created from an image container keeps the
container's level count.
*/
alias TextureMIPCount_ = ulong;
enum TextureMIPCount: TextureMIPCount_{
	shift  = 49, ///Mip level count bit shift
	mask   = 0x003E_0000_0000_0000, ///Mip level count bit mask
}
TextureMIPCount_ toTextureMIPCount(ulong v) nothrow @nogc pure @safe{ return (v << TextureMIPCount.shift) & TextureMIPCount.mask; }

///Sampler flags.
alias SamplerU_ = uint;
enum SamplerU: SamplerU_{
	mirror  = 0x0000_0001, ///Wrap U mode: Mirror
	clamp   = 0x0000_0002, ///Wrap U mode: Clamp
	border  = 0x0000_0003, ///Wrap U mode: Border
	shift   = 0,
	mask    = 0x0000_0003,
}

alias SamplerV_ = uint;
enum SamplerV: SamplerV_{
	mirror  = 0x0000_0004, ///Wrap V mode: Mirror
	clamp   = 0x0000_0008, ///Wrap V mode: Clamp
	border  = 0x0000_000C, ///Wrap V mode: Border
	shift   = 2,
	mask    = 0x0000_000C,
}

alias SamplerW_ = uint;
enum SamplerW: SamplerW_{
	mirror  = 0x0000_0010, ///Wrap W mode: Mirror
	clamp   = 0x0000_0020, ///Wrap W mode: Clamp
	border  = 0x0000_0030, ///Wrap W mode: Border
	shift   = 4,
	mask    = 0x0000_0030,
}

alias SamplerMin_ = uint;
enum SamplerMin: SamplerMin_{
	point        = 0x0000_0040, ///Min sampling mode: Point
	anisotropic  = 0x0000_0080, ///Min sampling mode: Anisotropic
	shift        = 6,
	mask         = 0x0000_00C0,
}

alias SamplerMag_ = uint;
enum SamplerMag: SamplerMag_{
	point        = 0x0000_0100, ///Mag sampling mode: Point
	anisotropic  = 0x0000_0200, ///Mag sampling mode: Anisotropic
	shift        = 8,
	mask         = 0x0000_0300,
}

alias SamplerMIP_ = uint;
enum SamplerMIP: SamplerMIP_{
	point  = 0x0000_0400, ///Mip sampling mode: Point
	shift  = 10,
	mask   = 0x0000_0400,
}

alias SamplerCompare_ = uint;
enum SamplerCompare: SamplerCompare_{
	less      = 0x0001_0000, ///Compare when sampling depth texture: less.
	lEqual    = 0x0002_0000, ///Compare when sampling depth texture: less or equal.
	equal     = 0x0003_0000, ///Compare when sampling depth texture: equal.
	gEqual    = 0x0004_0000, ///Compare when sampling depth texture: greater or equal.
	greater   = 0x0005_0000, ///Compare when sampling depth texture: greater.
	notEqual  = 0x0006_0000, ///Compare when sampling depth texture: not equal.
	never     = 0x0007_0000, ///Compare when sampling depth texture: never.
	always    = 0x0008_0000, ///Compare when sampling depth texture: always.
	shift     = 16,
	mask      = 0x000F_0000,
}

alias SamplerBorderColor_ = uint;
enum SamplerBorderColor: SamplerBorderColor_{
	shift  = 24,
	mask   = 0x0F00_0000,
}
alias SamplerBorderColour = SamplerBorderColor;
SamplerBorderColor_ toSamplerBorderColor(uint v) nothrow @nogc pure @safe{ return (v << SamplerBorderColor.shift) & SamplerBorderColor.mask; }
alias toSamplerBorderColour = toSamplerBorderColor;

alias SamplerReserved_ = uint;
enum SamplerReserved: SamplerReserved_{
	shift  = 28,
	mask   = 0xF000_0000,
}

alias Sampler_ = uint;
enum Sampler: Sampler_{
	none           = 0x0000_0000,
	sampleStencil  = 0x0010_0000, ///Sample stencil instead of depth.
	/**
	Sample with sRGB conversion; absence of this flag samples
	without it. Only affects textures created
	`BGFX_TEXTURE_SRGB_MUTABLE`, which must state the encoding
	explicitly on every bind; ignored for any other texture.
	*/
	srgb           = 0x0020_0000,
	point          = SamplerMin.point | SamplerMag.point | SamplerMIP.point,
	uvwMirror      = SamplerU.mirror | SamplerV.mirror | SamplerW.mirror,
	uvwClamp       = SamplerU.clamp | SamplerV.clamp | SamplerW.clamp,
	uvwBorder      = SamplerU.border | SamplerV.border | SamplerW.border,
	bitsMask       = SamplerU.mask | SamplerV.mask | SamplerW.mask | SamplerMin.mask | SamplerMag.mask | SamplerMIP.mask | SamplerCompare.mask,
}

alias ResetMSAA_ = uint;
enum ResetMSAA: ResetMSAA_{
	x2     = 0x0000_0010, ///Enable 2x MSAA.
	x4     = 0x0000_0020, ///Enable 4x MSAA.
	x8     = 0x0000_0030, ///Enable 8x MSAA.
	x16    = 0x0000_0040, ///Enable 16x MSAA.
	shift  = 4,
	mask   = 0x0000_0070,
}

alias Reset_ = uint;
enum Reset: Reset_{
	none                   = 0x0000_0000, ///No reset flags.
	fullscreen             = 0x0000_0001, ///Not supported yet.
	vsync                  = 0x0000_0080, ///Enable V-Sync.
	maxAnisotropy          = 0x0000_0100, ///Turn on/off max anisotropy.
	capture                = 0x0000_0200, ///Begin screen capture.
	flushAfterRender       = 0x0000_2000, ///Flush rendering after submitting to GPU.
	/**
	This flag specifies where flip occurs. Default behaviour is that flip occurs
	before rendering new frame. This flag only has effect when `BGFX_CONFIG_MULTITHREADED=0`.
	*/
	flipAfterRender        = 0x0000_4000,
	srgbBackbuffer         = 0x0000_8000, ///Enable sRGB backbuffer.
	hdr10                  = 0x0001_0000, ///Enable HDR10 rendering.
	hiDPI                  = 0x0002_0000, ///Enable HiDPI rendering.
	suspend                = 0x0008_0000, ///Suspend rendering.
	transparentBackbuffer  = 0x0010_0000, ///Transparent backbuffer. Availability depends on: `BGFX_CAPS_TRANSPARENT_BACKBUFFER`.
}

alias ResetLowLatency_ = uint;
enum ResetLowLatency: ResetLowLatency_{
	on     = 0x0000_0400, ///Enable low latency mode (NVIDIA Reflex). Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
	boost  = 0x0000_0800, ///Enable low latency mode, and keep GPU clocks high even when GPU is mostly idle. Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
	shift  = 10, ///Low latency mode bit shift
	mask   = 0x0000_0C00, ///Low latency mode bit mask
}

alias ResetFullscreen_ = uint;
enum ResetFullscreen: ResetFullscreen_{
	shift  = 0,
	mask   = 0x0000_0001,
}

alias ResetReserved_ = uint;
enum ResetReserved: ResetReserved_{
	shift  = 31, ///Internal bit shift
	mask   = 0x8000_0000, ///Internal bit mask
}

alias SwapChainMSAA_ = uint;
enum SwapChainMSAA: SwapChainMSAA_{
	x2     = 0x0000_0010, ///Enable 2x MSAA.
	x4     = 0x0000_0020, ///Enable 4x MSAA.
	x8     = 0x0000_0030, ///Enable 8x MSAA.
	x16    = 0x0000_0040, ///Enable 16x MSAA.
	shift  = 4,
	mask   = 0x0000_0070,
}

alias SwapChain_ = uint;
enum SwapChain: SwapChain_{
	none                   = 0x0000_0000, ///No swap chain flags.
	fullscreen             = 0x0000_0001, ///Not supported yet.
	srgbBackbuffer         = 0x0000_8000, ///Enable sRGB backbuffer.
	hdr10                  = 0x0001_0000, ///Enable HDR10 rendering.
	hiDPI                  = 0x0002_0000, ///Enable HiDPI rendering.
	transparentBackbuffer  = 0x0010_0000, ///Transparent backbuffer. Availability depends on: `BGFX_CAPS_TRANSPARENT_BACKBUFFER`.
}

alias SwapChainFullscreen_ = uint;
enum SwapChainFullscreen: SwapChainFullscreen_{
	shift  = 0,
	mask   = 0x0000_0001,
}

alias CapFlags_ = ulong;
enum CapFlags: CapFlags_{
	blendIndependent       = 0x0000_0000_0000_0001, ///Blend independent is supported.
	compute                = 0x0000_0000_0000_0002, ///Compute shaders are supported.
	conservativeRaster     = 0x0000_0000_0000_0004, ///Conservative rasterization is supported.
	drawIndirect           = 0x0000_0000_0000_0008, ///Draw indirect is supported.
	drawIndirectCount      = 0x0000_0000_0000_0010, ///Draw indirect with indirect count is supported.
	fragmentOrdering       = 0x0000_0000_0000_0020, ///Fragment ordering is available in fragment shader.
	graphicsDebugger       = 0x0000_0000_0000_0040, ///Graphics debugger is present.
	hdr10                  = 0x0000_0000_0000_0080, ///HDR10 rendering is supported.
	imageRW                = 0x0000_0000_0000_0100, ///Image Read/Write is supported.
	index32                = 0x0000_0000_0000_0200, ///32-bit indices are supported.
	lowLatency             = 0x0000_0000_0000_0400, ///Low latency mode (NVIDIA Reflex) is supported.
	primitiveID            = 0x0000_0000_0000_0800, ///PrimitiveID is available in fragment shader.
	rendererMultithreaded  = 0x0000_0000_0000_1000, ///Renderer is on separate thread.
	shaderF16              = 0x0000_0000_0000_2000, ///16-bit floats are supported in shaders.
	swapChain              = 0x0000_0000_0000_4000, ///Multiple windows are supported.
	textureAliasing        = 0x0000_0000_0000_8000, ///Transient textures whose uses don't overlap share memory.
	textureCubeArray       = 0x0000_0000_0001_0000, ///Cubemap texture array is supported.
	textureDirectAccess    = 0x0000_0000_0002_0000, ///CPU direct access to GPU texture memory.
	textureExternal        = 0x0000_0000_0004_0000, ///External texture is supported.
	textureExternalShared  = 0x0000_0000_0008_0000, ///External shared texture is supported.
	transparentBackbuffer  = 0x0000_0000_0010_0000, ///Transparent back buffer supported.
	variableRateShading    = 0x0000_0000_0020_0000, ///Variable Rate Shading
	vertexAttribUint10     = 0x0000_0000_0040_0000, ///Vertex attribute 10_10_10_2 is supported.
	videoDecode            = 0x0000_0000_0080_0000, ///Hardware video decode is supported.
	viewportLayerArray     = 0x0000_0000_0100_0000, ///Viewport layer is available in vertex shader.
}

alias CapsFormat_ = uint;
enum CapsFormat: CapsFormat_{
	textureNone                = 0x0000_0000, ///Texture format is not supported.
	texture2D                  = 0x0000_0001, ///Texture format is supported.
	texture2DSRGB              = 0x0000_0002, ///Texture as sRGB format is supported.
	texture2DEmulated          = 0x0000_0004, ///Texture format is emulated.
	texture3D                  = 0x0000_0008, ///Texture format is supported.
	texture3DSRGB              = 0x0000_0010, ///Texture as sRGB format is supported.
	texture3DEmulated          = 0x0000_0020, ///Texture format is emulated.
	textureCube                = 0x0000_0040, ///Texture format is supported.
	textureCubeSRGB            = 0x0000_0080, ///Texture as sRGB format is supported.
	textureCubeEmulated        = 0x0000_0100, ///Texture format is emulated.
	textureVertex              = 0x0000_0200, ///Texture format can be used from vertex shader.
	textureImageRead           = 0x0000_0400, ///Texture format can be used as image and read from.
	textureImageWrite          = 0x0000_0800, ///Texture format can be used as image and written to.
	textureFramebuffer         = 0x0000_1000, ///Texture format can be used as frame buffer.
	textureMSAA                = 0x0000_2000, ///Texture can be sampled as MSAA.
	textureMIPAutogen          = 0x0000_4000, ///Texture format supports auto-generated mips.
	textureBackbuffer          = 0x0000_8000, ///Texture format can be used as back buffer format.
	textureVideoDecodeDst      = 0x0001_0000, ///Texture format can be used as video decode destination.
	textureFramebufferMSAAX2   = 0x0002_0000, ///Texture format can be used as MSAA frame buffer with 2 samples.
	textureFramebufferMSAAX4   = 0x0004_0000, ///Texture format can be used as MSAA frame buffer with 4 samples.
	textureFramebufferMSAAX8   = 0x0008_0000, ///Texture format can be used as MSAA frame buffer with 8 samples.
	textureFramebufferMSAAX16  = 0x0010_0000, ///Texture format can be used as MSAA frame buffer with 16 samples.
	textureFramebufferMSAA     = 0x001E_0000, ///Texture format can be used as MSAA frame buffer with any sample count.
}

alias CapsVideoCodec_ = uint;
enum CapsVideoCodec: CapsVideoCodec_{
	none        = 0x0000_0000, ///Video codec is not supported.
	bit8        = 0x0000_0001, ///8-bit sample depth is supported.
	bit10       = 0x0000_0002, ///10-bit sample depth is supported.
	bit12       = 0x0000_0004, ///12-bit sample depth is supported.
	chroma420   = 0x0000_0008, ///4:2:0 chroma subsampling is supported.
	chroma422   = 0x0000_0010, ///4:2:2 chroma subsampling is supported.
	chroma444   = 0x0000_0020, ///4:4:4 chroma subsampling is supported.
}

///Video decoder lifetime flags (per `VideoDecoderInit::flags`).
alias VideoDecoderInit_ = ubyte;
enum VideoDecoderInit: VideoDecoderInit_{
	none    = 0x00, ///No flags.
	/**
	Cache submitted access units in driver-managed memory keyed by `ptsUs` so the
	presentation clock can revisit / loop without re-streaming. The cache is
	unbounded: the app picks the total cache size implicitly by choosing how
	many access units to submit. Without this flag access units are decoded once
	and dropped (streaming default).
	*/
	retain  = 0x01,
}

///Video decoder per-frame submission flags (per `VideoDecoderFrame::flags`).
alias VideoDecodeFrame_ = ubyte;
enum VideoDecodeFrame: VideoDecodeFrame_{
	none    = 0x00, ///No flags.
	/**
	First batch after a position change. The first access unit must be a clean IDR.
	Driver flushes its DPB, queued access units, and reorder pool before decoding;
	subsequent `presentationTimeUs` values may land anywhere (monotonicity is only
	required between non-`Set` ticks).
	*/
	set     = 0x01,
	/**
	Skip the picker dispatch for this call. Useful while bulk-loading access units
	so the displayed picture isn't churned mid-load.
	*/
	noBlit  = 0x02,
	/**
	Marks the last access unit of the clip; permits eager pre-decode in idle time
	and lets the picker emit the final frame without lookahead stalling.
	*/
	final_  = 0x04,
	/**
	When `presentationTimeUs` runs past the highest cached `ptsUs`, the picker
	wraps modulo the cached pts range. Without this flag the picker freezes on
	the last displayable picture.
	*/
	loop    = 0x08,
}

alias Attachment_ = ubyte;
enum Attachment: Attachment_{
	none             = 0x00, ///No attachment flags.
	autoGenMIPs      = 0x01, ///Auto-generate mip maps on resolve.
	/**
	Bind the depth aspect read-only (read-only depth-stencil view) so the
	attachment can be sampled as a texture in the same pass.
	*/
	readOnlyDepth    = 0x02,
	readOnlyStencil  = 0x04, ///Bind the stencil aspect read-only.
	/**
	Render with sRGB conversion; absence of this flag renders without
	it. Only affects textures created `BGFX_TEXTURE_SRGB_MUTABLE`,
	which must state the encoding explicitly on every attachment;
	ignored for any other texture.
	*/
	srgb             = 0x08,
}

alias PCIID_ = ushort;
enum PCIID: PCIID_{
	none                = 0x0000, ///Autoselect adapter.
	softwareRasterizer  = 0x0001, ///Software rasterizer.
	softwareRasteriser  = softwareRasterizer,
	amd                 = 0x1002, ///AMD adapter.
	apple               = 0x106B, ///Apple adapter.
	arm                 = 0x13B5, ///ARM adapter.
	google              = 0x1AE0, ///Google adapter.
	imagination         = 0x1010, ///Imagination adapter.
	intel               = 0x8086, ///Intel adapter.
	microsoft           = 0x1414, ///Microsoft adapter.
	nvidia              = 0x10DE, ///NVIDIA adapter.
	qualcomm            = 0x5143, ///Qualcomm adapter.
}

alias CubeMap_ = ubyte;
enum CubeMap: CubeMap_{
	positiveX  = 0x00, ///Cubemap +x.
	negativeX  = 0x01, ///Cubemap -x.
	positiveY  = 0x02, ///Cubemap +y.
	negativeY  = 0x03, ///Cubemap -y.
	positiveZ  = 0x04, ///Cubemap +z.
	negativeZ  = 0x05, ///Cubemap -z.
}

alias Frame_ = ubyte;
enum Frame: Frame_{
	none          = 0x00, ///No frame flags.
	debugCapture  = 0x01, ///Capture frame with graphics debugger.
	discard       = 0x02, ///Discard all draw calls.
	flush         = 0x04, ///Execute all rendering commands without presenting the backbuffer.
}

///Fatal error enum.
enum Fatal: bgfx.impl.Fatal.Enum{
	debugCheck = bgfx.impl.Fatal.Enum.debugCheck,
	invalidShader = bgfx.impl.Fatal.Enum.invalidShader,
	unableToInitialize = bgfx.impl.Fatal.Enum.unableToInitialize,
	unableToInitialise = bgfx.impl.Fatal.Enum.unableToInitialize,
	unableToCreateTexture = bgfx.impl.Fatal.Enum.unableToCreateTexture,
	deviceLost = bgfx.impl.Fatal.Enum.deviceLost,
	count = bgfx.impl.Fatal.Enum.count,
}

///Renderer backend type enum.
enum RendererType: bgfx.impl.RendererType.Enum{
	noop = bgfx.impl.RendererType.Enum.noop,
	agc = bgfx.impl.RendererType.Enum.agc,
	direct3D11 = bgfx.impl.RendererType.Enum.direct3D11,
	direct3D12 = bgfx.impl.RendererType.Enum.direct3D12,
	gnm = bgfx.impl.RendererType.Enum.gnm,
	metal = bgfx.impl.RendererType.Enum.metal,
	nvn = bgfx.impl.RendererType.Enum.nvn,
	openGLES = bgfx.impl.RendererType.Enum.openGLES,
	openGL = bgfx.impl.RendererType.Enum.openGL,
	vulkan = bgfx.impl.RendererType.Enum.vulkan,
	webGPU = bgfx.impl.RendererType.Enum.webGPU,
	count = bgfx.impl.RendererType.Enum.count,
}

///Access mode enum.
enum Access: bgfx.impl.Access.Enum{
	read = bgfx.impl.Access.Enum.read,
	write = bgfx.impl.Access.Enum.write,
	readWrite = bgfx.impl.Access.Enum.readWrite,
	count = bgfx.impl.Access.Enum.count,
}

///Vertex attribute enum.
enum Attrib: bgfx.impl.Attrib.Enum{
	position = bgfx.impl.Attrib.Enum.position,
	normal = bgfx.impl.Attrib.Enum.normal,
	tangent = bgfx.impl.Attrib.Enum.tangent,
	bitangent = bgfx.impl.Attrib.Enum.bitangent,
	color0 = bgfx.impl.Attrib.Enum.color0,
	colour0 = bgfx.impl.Attrib.Enum.color0,
	color1 = bgfx.impl.Attrib.Enum.color1,
	colour1 = bgfx.impl.Attrib.Enum.color1,
	color2 = bgfx.impl.Attrib.Enum.color2,
	colour2 = bgfx.impl.Attrib.Enum.color2,
	color3 = bgfx.impl.Attrib.Enum.color3,
	colour3 = bgfx.impl.Attrib.Enum.color3,
	indices = bgfx.impl.Attrib.Enum.indices,
	weight = bgfx.impl.Attrib.Enum.weight,
	texCoord0 = bgfx.impl.Attrib.Enum.texCoord0,
	texCoord1 = bgfx.impl.Attrib.Enum.texCoord1,
	texCoord2 = bgfx.impl.Attrib.Enum.texCoord2,
	texCoord3 = bgfx.impl.Attrib.Enum.texCoord3,
	texCoord4 = bgfx.impl.Attrib.Enum.texCoord4,
	texCoord5 = bgfx.impl.Attrib.Enum.texCoord5,
	texCoord6 = bgfx.impl.Attrib.Enum.texCoord6,
	texCoord7 = bgfx.impl.Attrib.Enum.texCoord7,
	texCoord8 = bgfx.impl.Attrib.Enum.texCoord8,
	texCoord9 = bgfx.impl.Attrib.Enum.texCoord9,
	texCoord10 = bgfx.impl.Attrib.Enum.texCoord10,
	texCoord11 = bgfx.impl.Attrib.Enum.texCoord11,
	texCoord12 = bgfx.impl.Attrib.Enum.texCoord12,
	texCoord13 = bgfx.impl.Attrib.Enum.texCoord13,
	texCoord14 = bgfx.impl.Attrib.Enum.texCoord14,
	texCoord15 = bgfx.impl.Attrib.Enum.texCoord15,
	count = bgfx.impl.Attrib.Enum.count,
}

///Vertex attribute type enum.
enum AttribType: bgfx.impl.AttribType.Enum{
	int8 = bgfx.impl.AttribType.Enum.int8,
	uint8 = bgfx.impl.AttribType.Enum.uint8,
	uint10 = bgfx.impl.AttribType.Enum.uint10,
	int16 = bgfx.impl.AttribType.Enum.int16,
	uint16 = bgfx.impl.AttribType.Enum.uint16,
	half = bgfx.impl.AttribType.Enum.half,
	float_ = bgfx.impl.AttribType.Enum.float_,
	int32 = bgfx.impl.AttribType.Enum.int32,
	uint32 = bgfx.impl.AttribType.Enum.uint32,
	count = bgfx.impl.AttribType.Enum.count,
}

/**
Texture format enum.

Notation:

      RGBA16S
      ^   ^ ^
      |   | +-- [ ]Unorm
      |   |     [F]loat
      |   |     [S]norm
      |   |     [I]nt
      |   |     [U]int
      |   +---- Number of bits per component
      +-------- Components

@attention Availability depends on Caps (see: formats).
*/
enum TextureFormat: bgfx.impl.TextureFormat.Enum{
	bc1 = bgfx.impl.TextureFormat.Enum.bc1,
	bc2 = bgfx.impl.TextureFormat.Enum.bc2,
	bc3 = bgfx.impl.TextureFormat.Enum.bc3,
	bc4 = bgfx.impl.TextureFormat.Enum.bc4,
	bc4s = bgfx.impl.TextureFormat.Enum.bc4s,
	bc5 = bgfx.impl.TextureFormat.Enum.bc5,
	bc5s = bgfx.impl.TextureFormat.Enum.bc5s,
	bc6h = bgfx.impl.TextureFormat.Enum.bc6h,
	bc6hu = bgfx.impl.TextureFormat.Enum.bc6hu,
	bc7 = bgfx.impl.TextureFormat.Enum.bc7,
	etc1 = bgfx.impl.TextureFormat.Enum.etc1,
	etc2 = bgfx.impl.TextureFormat.Enum.etc2,
	etc2a = bgfx.impl.TextureFormat.Enum.etc2a,
	etc2a1 = bgfx.impl.TextureFormat.Enum.etc2a1,
	eacr11 = bgfx.impl.TextureFormat.Enum.eacr11,
	eacr11s = bgfx.impl.TextureFormat.Enum.eacr11s,
	eacrg11 = bgfx.impl.TextureFormat.Enum.eacrg11,
	eacrg11s = bgfx.impl.TextureFormat.Enum.eacrg11s,
	ptc12 = bgfx.impl.TextureFormat.Enum.ptc12,
	ptc14 = bgfx.impl.TextureFormat.Enum.ptc14,
	ptc12a = bgfx.impl.TextureFormat.Enum.ptc12a,
	ptc14a = bgfx.impl.TextureFormat.Enum.ptc14a,
	ptc22 = bgfx.impl.TextureFormat.Enum.ptc22,
	ptc24 = bgfx.impl.TextureFormat.Enum.ptc24,
	atc = bgfx.impl.TextureFormat.Enum.atc,
	atce = bgfx.impl.TextureFormat.Enum.atce,
	atci = bgfx.impl.TextureFormat.Enum.atci,
	astc4x4 = bgfx.impl.TextureFormat.Enum.astc4x4,
	astc5x4 = bgfx.impl.TextureFormat.Enum.astc5x4,
	astc5x5 = bgfx.impl.TextureFormat.Enum.astc5x5,
	astc6x5 = bgfx.impl.TextureFormat.Enum.astc6x5,
	astc6x6 = bgfx.impl.TextureFormat.Enum.astc6x6,
	astc8x5 = bgfx.impl.TextureFormat.Enum.astc8x5,
	astc8x6 = bgfx.impl.TextureFormat.Enum.astc8x6,
	astc8x8 = bgfx.impl.TextureFormat.Enum.astc8x8,
	astc10x5 = bgfx.impl.TextureFormat.Enum.astc10x5,
	astc10x6 = bgfx.impl.TextureFormat.Enum.astc10x6,
	astc10x8 = bgfx.impl.TextureFormat.Enum.astc10x8,
	astc10x10 = bgfx.impl.TextureFormat.Enum.astc10x10,
	astc12x10 = bgfx.impl.TextureFormat.Enum.astc12x10,
	astc12x12 = bgfx.impl.TextureFormat.Enum.astc12x12,
	unknown = bgfx.impl.TextureFormat.Enum.unknown,
	r1 = bgfx.impl.TextureFormat.Enum.r1,
	a8 = bgfx.impl.TextureFormat.Enum.a8,
	r8 = bgfx.impl.TextureFormat.Enum.r8,
	r8i = bgfx.impl.TextureFormat.Enum.r8i,
	r8u = bgfx.impl.TextureFormat.Enum.r8u,
	r8s = bgfx.impl.TextureFormat.Enum.r8s,
	r16 = bgfx.impl.TextureFormat.Enum.r16,
	r16i = bgfx.impl.TextureFormat.Enum.r16i,
	r16u = bgfx.impl.TextureFormat.Enum.r16u,
	r16f = bgfx.impl.TextureFormat.Enum.r16f,
	r16s = bgfx.impl.TextureFormat.Enum.r16s,
	r32i = bgfx.impl.TextureFormat.Enum.r32i,
	r32u = bgfx.impl.TextureFormat.Enum.r32u,
	r32f = bgfx.impl.TextureFormat.Enum.r32f,
	rg8 = bgfx.impl.TextureFormat.Enum.rg8,
	rg8i = bgfx.impl.TextureFormat.Enum.rg8i,
	rg8u = bgfx.impl.TextureFormat.Enum.rg8u,
	rg8s = bgfx.impl.TextureFormat.Enum.rg8s,
	rg16 = bgfx.impl.TextureFormat.Enum.rg16,
	rg16i = bgfx.impl.TextureFormat.Enum.rg16i,
	rg16u = bgfx.impl.TextureFormat.Enum.rg16u,
	rg16f = bgfx.impl.TextureFormat.Enum.rg16f,
	rg16s = bgfx.impl.TextureFormat.Enum.rg16s,
	rg32i = bgfx.impl.TextureFormat.Enum.rg32i,
	rg32u = bgfx.impl.TextureFormat.Enum.rg32u,
	rg32f = bgfx.impl.TextureFormat.Enum.rg32f,
	rgb8 = bgfx.impl.TextureFormat.Enum.rgb8,
	rgb8i = bgfx.impl.TextureFormat.Enum.rgb8i,
	rgb8u = bgfx.impl.TextureFormat.Enum.rgb8u,
	rgb8s = bgfx.impl.TextureFormat.Enum.rgb8s,
	rgb9e5f = bgfx.impl.TextureFormat.Enum.rgb9e5f,
	bgra8 = bgfx.impl.TextureFormat.Enum.bgra8,
	rgba8 = bgfx.impl.TextureFormat.Enum.rgba8,
	rgba8i = bgfx.impl.TextureFormat.Enum.rgba8i,
	rgba8u = bgfx.impl.TextureFormat.Enum.rgba8u,
	rgba8s = bgfx.impl.TextureFormat.Enum.rgba8s,
	rgba16 = bgfx.impl.TextureFormat.Enum.rgba16,
	rgba16i = bgfx.impl.TextureFormat.Enum.rgba16i,
	rgba16u = bgfx.impl.TextureFormat.Enum.rgba16u,
	rgba16f = bgfx.impl.TextureFormat.Enum.rgba16f,
	rgba16s = bgfx.impl.TextureFormat.Enum.rgba16s,
	rgba32i = bgfx.impl.TextureFormat.Enum.rgba32i,
	rgba32u = bgfx.impl.TextureFormat.Enum.rgba32u,
	rgba32f = bgfx.impl.TextureFormat.Enum.rgba32f,
	b5g6r5 = bgfx.impl.TextureFormat.Enum.b5g6r5,
	r5g6b5 = bgfx.impl.TextureFormat.Enum.r5g6b5,
	bgra4 = bgfx.impl.TextureFormat.Enum.bgra4,
	rgba4 = bgfx.impl.TextureFormat.Enum.rgba4,
	bgr5a1 = bgfx.impl.TextureFormat.Enum.bgr5a1,
	rgb5a1 = bgfx.impl.TextureFormat.Enum.rgb5a1,
	rgb10a2 = bgfx.impl.TextureFormat.Enum.rgb10a2,
	rgb10a2u = bgfx.impl.TextureFormat.Enum.rgb10a2u,
	rg11b10f = bgfx.impl.TextureFormat.Enum.rg11b10f,
	unknownDepth = bgfx.impl.TextureFormat.Enum.unknownDepth,
	d16 = bgfx.impl.TextureFormat.Enum.d16,
	d24 = bgfx.impl.TextureFormat.Enum.d24,
	d24s8 = bgfx.impl.TextureFormat.Enum.d24s8,
	d32 = bgfx.impl.TextureFormat.Enum.d32,
	d16f = bgfx.impl.TextureFormat.Enum.d16f,
	d24f = bgfx.impl.TextureFormat.Enum.d24f,
	d32f = bgfx.impl.TextureFormat.Enum.d32f,
	d32fs8 = bgfx.impl.TextureFormat.Enum.d32fs8,
	d0s8 = bgfx.impl.TextureFormat.Enum.d0s8,
	count = bgfx.impl.TextureFormat.Enum.count,
}

///Uniform type enum.
enum UniformType: bgfx.impl.UniformType.Enum{
	sampler = bgfx.impl.UniformType.Enum.sampler,
	end = bgfx.impl.UniformType.Enum.end,
	vec4 = bgfx.impl.UniformType.Enum.vec4,
	mat3 = bgfx.impl.UniformType.Enum.mat3,
	mat4 = bgfx.impl.UniformType.Enum.mat4,
	count = bgfx.impl.UniformType.Enum.count,
}

///Uniform frequency enum.
enum UniformFreq: bgfx.impl.UniformFreq.Enum{
	draw = bgfx.impl.UniformFreq.Enum.draw,
	view = bgfx.impl.UniformFreq.Enum.view,
	frame = bgfx.impl.UniformFreq.Enum.frame,
	count = bgfx.impl.UniformFreq.Enum.count,
}

/**
Swap chain color space: the primaries and the transfer function the color
buffer's values are presented as. The compositor takes them from there to the
display. See: `SwapChain::colorSpace`, `Caps::colorSpace`.
*/
enum ColorSpace: bgfx.impl.ColorSpace.Enum{
	srgb = bgfx.impl.ColorSpace.Enum.srgb,
	displayP3 = bgfx.impl.ColorSpace.Enum.displayP3,
	/**
	scRGB: BT.709 primaries, linear. 1.0 is SDR white, values above it are
	brighter (HDR), values below 0.0 are colors outside of BT.709 gamut.
	Needs floating point color format (`TextureFormat::RGBA16F`).
	*/
	scRgb = bgfx.impl.ColorSpace.Enum.scRgb,
	/**
	HDR10: BT.2020 primaries, SMPTE ST 2084 (PQ) transfer function. 1.0 is
	10000 cd/m^2. Needs at least 10-bit color format (`TextureFormat::RGB10A2`).
	*/
	bt2100Pq = bgfx.impl.ColorSpace.Enum.bt2100Pq,
	/**
	HLG: BT.2020 primaries, ARIB STD-B67 (HLG) transfer function. Needs at
	least 10-bit color format (`TextureFormat::RGB10A2`).
	*/
	bt2100Hlg = bgfx.impl.ColorSpace.Enum.bt2100Hlg,
	count = bgfx.impl.ColorSpace.Enum.count,
}

/**
Backbuffer ratio enum.

The ratio is always relative to the window bgfx was initialized with, and is
re-resolved by `bgfx::reset`. It is not relative to whichever window a texture
happens to be rendered to, so on a second window a ratio texture is not
meaningfully sized. For that reason a ratio texture cannot be used as
`SwapChain::depth`.
*/
enum BackbufferRatio: bgfx.impl.BackbufferRatio.Enum{
	equal = bgfx.impl.BackbufferRatio.Enum.equal,
	half = bgfx.impl.BackbufferRatio.Enum.half,
	quarter = bgfx.impl.BackbufferRatio.Enum.quarter,
	eighth = bgfx.impl.BackbufferRatio.Enum.eighth,
	sixteenth = bgfx.impl.BackbufferRatio.Enum.sixteenth,
	double_ = bgfx.impl.BackbufferRatio.Enum.double_,
	count = bgfx.impl.BackbufferRatio.Enum.count,
}

///Occlusion query result.
enum OcclusionQueryResult: bgfx.impl.OcclusionQueryResult.Enum{
	invisible = bgfx.impl.OcclusionQueryResult.Enum.invisible,
	visible = bgfx.impl.OcclusionQueryResult.Enum.visible,
	noResult = bgfx.impl.OcclusionQueryResult.Enum.noResult,
	count = bgfx.impl.OcclusionQueryResult.Enum.count,
}

///Video codec enum.
enum VideoCodec: bgfx.impl.VideoCodec.Enum{
	h264 = bgfx.impl.VideoCodec.Enum.h264,
	h265 = bgfx.impl.VideoCodec.Enum.h265,
	av1 = bgfx.impl.VideoCodec.Enum.av1,
	count = bgfx.impl.VideoCodec.Enum.count,
}

///Primitive topology.
enum Topology: bgfx.impl.Topology.Enum{
	triList = bgfx.impl.Topology.Enum.triList,
	triStrip = bgfx.impl.Topology.Enum.triStrip,
	lineList = bgfx.impl.Topology.Enum.lineList,
	lineStrip = bgfx.impl.Topology.Enum.lineStrip,
	pointList = bgfx.impl.Topology.Enum.pointList,
	count = bgfx.impl.Topology.Enum.count,
}

///Topology conversion function.
enum TopologyConvert: bgfx.impl.TopologyConvert.Enum{
	triListFlipWinding = bgfx.impl.TopologyConvert.Enum.triListFlipWinding,
	triStripFlipWinding = bgfx.impl.TopologyConvert.Enum.triStripFlipWinding,
	triListToLineList = bgfx.impl.TopologyConvert.Enum.triListToLineList,
	triStripToTriList = bgfx.impl.TopologyConvert.Enum.triStripToTriList,
	lineStripToLineList = bgfx.impl.TopologyConvert.Enum.lineStripToLineList,
	count = bgfx.impl.TopologyConvert.Enum.count,
}

///Topology sort order.
enum TopologySort: bgfx.impl.TopologySort.Enum{
	directionFrontToBackMin = bgfx.impl.TopologySort.Enum.directionFrontToBackMin,
	directionFrontToBackAvg = bgfx.impl.TopologySort.Enum.directionFrontToBackAvg,
	directionFrontToBackMax = bgfx.impl.TopologySort.Enum.directionFrontToBackMax,
	directionBackToFrontMin = bgfx.impl.TopologySort.Enum.directionBackToFrontMin,
	directionBackToFrontAvg = bgfx.impl.TopologySort.Enum.directionBackToFrontAvg,
	directionBackToFrontMax = bgfx.impl.TopologySort.Enum.directionBackToFrontMax,
	distanceFrontToBackMin = bgfx.impl.TopologySort.Enum.distanceFrontToBackMin,
	distanceFrontToBackAvg = bgfx.impl.TopologySort.Enum.distanceFrontToBackAvg,
	distanceFrontToBackMax = bgfx.impl.TopologySort.Enum.distanceFrontToBackMax,
	distanceBackToFrontMin = bgfx.impl.TopologySort.Enum.distanceBackToFrontMin,
	distanceBackToFrontAvg = bgfx.impl.TopologySort.Enum.distanceBackToFrontAvg,
	distanceBackToFrontMax = bgfx.impl.TopologySort.Enum.distanceBackToFrontMax,
	count = bgfx.impl.TopologySort.Enum.count,
}

///View mode sets draw call sort order.
enum ViewMode: bgfx.impl.ViewMode.Enum{
	default_ = bgfx.impl.ViewMode.Enum.default_,
	sequential = bgfx.impl.ViewMode.Enum.sequential,
	depthAscending = bgfx.impl.ViewMode.Enum.depthAscending,
	depthDescending = bgfx.impl.ViewMode.Enum.depthDescending,
	count = bgfx.impl.ViewMode.Enum.count,
}

///View stats type.
enum ViewStatsType: bgfx.impl.ViewStatsType.Enum{
	blit = bgfx.impl.ViewStatsType.Enum.blit,
	compute = bgfx.impl.ViewStatsType.Enum.compute,
	draw = bgfx.impl.ViewStatsType.Enum.draw,
	count = bgfx.impl.ViewStatsType.Enum.count,
}

///GPU memory types (`Stats::memoryUsed`):
enum MemoryType: bgfx.impl.MemoryType.Enum{
	texture = bgfx.impl.MemoryType.Enum.texture,
	renderTarget = bgfx.impl.MemoryType.Enum.renderTarget,
	buffer = bgfx.impl.MemoryType.Enum.buffer,
	uniformBuffer = bgfx.impl.MemoryType.Enum.uniformBuffer,
	staging = bgfx.impl.MemoryType.Enum.staging,
	swapChain = bgfx.impl.MemoryType.Enum.swapChain,
	internal = bgfx.impl.MemoryType.Enum.internal,
	count = bgfx.impl.MemoryType.Enum.count,
}

///Shading Rate.
enum ShadingRate: bgfx.impl.ShadingRate.Enum{
	rate1x1 = bgfx.impl.ShadingRate.Enum.rate1x1,
	rate1x2 = bgfx.impl.ShadingRate.Enum.rate1x2,
	rate2x1 = bgfx.impl.ShadingRate.Enum.rate2x1,
	rate2x2 = bgfx.impl.ShadingRate.Enum.rate2x2,
	rate2x4 = bgfx.impl.ShadingRate.Enum.rate2x4,
	rate4x2 = bgfx.impl.ShadingRate.Enum.rate4x2,
	rate4x4 = bgfx.impl.ShadingRate.Enum.rate4x4,
	count = bgfx.impl.ShadingRate.Enum.count,
}

///Native window handle type.
enum NativeWindowHandleType: bgfx.impl.NativeWindowHandleType.Enum{
	default_ = bgfx.impl.NativeWindowHandleType.Enum.default_,
	wayland = bgfx.impl.NativeWindowHandleType.Enum.wayland,
	count = bgfx.impl.NativeWindowHandleType.Enum.count,
}

///Render frame enum.
enum RenderFrame: bgfx.impl.RenderFrame.Enum{
	noContext = bgfx.impl.RenderFrame.Enum.noContext,
	render = bgfx.impl.RenderFrame.Enum.render,
	timeout = bgfx.impl.RenderFrame.Enum.timeout,
	exiting = bgfx.impl.RenderFrame.Enum.exiting,
	count = bgfx.impl.RenderFrame.Enum.count,
}

extern(C++, "bgfx") struct DynamicIndexBufferHandle{
	ushort idx;
}

extern(C++, "bgfx") struct DynamicVertexBufferHandle{
	ushort idx;
}

extern(C++, "bgfx") struct FrameBufferHandle{
	ushort idx;
}

extern(C++, "bgfx") struct IndexBufferHandle{
	ushort idx;
}

extern(C++, "bgfx") struct IndirectBufferHandle{
	ushort idx;
}

extern(C++, "bgfx") struct OcclusionQueryHandle{
	ushort idx;
}

extern(C++, "bgfx") struct ProgramHandle{
	ushort idx;
}

extern(C++, "bgfx") struct ShaderHandle{
	ushort idx;
}

extern(C++, "bgfx") struct TextureHandle{
	ushort idx;
}

extern(C++, "bgfx") struct UniformHandle{
	ushort idx;
}

extern(C++, "bgfx") struct VertexBufferHandle{
	ushort idx;
}

extern(C++, "bgfx") struct VertexLayoutHandle{
	ushort idx;
}

/**
Tagged buffer handle. All buffer handle types implicitly convert to it, and the tag
keeps track of which type the handle originally was.
*/
extern(C++, "bgfx") struct BufferHandle{
	ushort idx;
	ushort type;
}

pragma(inline,true) nothrow @nogc{
	/**
	Allocate a buffer to pass to bgfx. Data will be freed inside bgfx.
	Params:
		size = Size to allocate.
	*/
	MemoryRef alloc(uint size){
		auto mem = bgfx.impl.alloc(__traits(parameters));
		return MemoryRef(cast(ubyte[])mem.data[0..mem.size], mem);
	}
	/**
	Allocate a buffer to pass to bgfx and copy `data` into it. Data will be freed inside bgfx.
	Params:
		data = Pointer to data to be copied.
		size = Size of data to be copied.
	*/
	MemoryRef copy(const(void)* data, uint size){
		auto mem = bgfx.impl.copy(__traits(parameters));
		return MemoryRef(cast(ubyte[])mem.data[0..mem.size], mem);
	}
	
	pure @safe:
	StateBlend_ blendFuncSeparate(StateBlend_ srcRGB, StateBlend_ dstRGB, StateBlend_ srcA, StateBlend_ dstA){
		return (srcRGB | ((dstRGB) << 4)) | ((srcA | (dstA << 4)) << 8);
	}
	
	///Blend equation separate.
	StateBlendEquation_ blendEquationSeparate(StateBlendEquation_ equationRGB, StateBlendEquation_ equationA){
		return equationRGB | (equationA << 3);
	}
	
	///Blend function.
	StateBlend_ blendFunc(StateBlend_ src, StateBlend_ dst){ return blendFuncSeparate(src, dst, src, dst); }
	
	///Blend equation.
	StateBlendEquation_ blendEquation(StateBlendEquation_ equation){ return blendEquationSeparate(equation, equation); }
	
	///Utility predefined blend modes.
	enum StateBlendFunc: StateBlend_{
		///Additive blending.
		add = blendFunc(StateBlend.one, StateBlend.one),
		
		///Alpha blend.
		alpha = blendFunc(StateBlend.srcAlpha, StateBlend.invSrcAlpha),
		
		///Selects darker color of blend.
		darken = blendFunc(StateBlend.one, StateBlend.one) | blendEquation(StateBlendEquation.min),
		
		///Selects lighter color of blend.
		lighten = blendFunc(StateBlend.one, StateBlend.one) | blendEquation(StateBlendEquation.max),
		
		///Multiplies colors.
		multiply = blendFunc(StateBlend.dstColor, StateBlend.zero),
		
		///Opaque pixels will cover the pixels directly below them without any math or algorithm applied to them.
		normal = blendFunc(StateBlend.one, StateBlend.invSrcAlpha),
		
		///Multiplies the inverse of the blend and base colors.
		screen = blendFunc(StateBlend.one, StateBlend.invSrcColor),
		
		///Decreases the brightness of the base color based on the value of the blend color.
		linearBurn = blendFunc(StateBlend.dstColor, StateBlend.invDstColor) | blendEquation(StateBlendEquation.sub),
	}
	
	StateBlend_ blendFuncRTx(StateBlend_ src, StateBlend_ dst){
		return cast(uint)(src >> StateBlend.shift) | (cast(uint)(dst >> StateBlend.shift) << 4);
	}
	
	StateBlend_ blendFuncRTxE(StateBlend_ src, StateBlend_ dst, StateBlendEquation_ equation){
		return blendFuncRTx(src, dst) | (cast(uint)(equation >> StateBlendEquation.shift) << 8);
	}
	
	StateBlend_ blendFuncRT1(StateBlend_ src, StateBlend_ dst){ return blendFuncRTx(src, dst) <<  0; }
	StateBlend_ blendFuncRT2(StateBlend_ src, StateBlend_ dst){ return blendFuncRTx(src, dst) << 11; }
	StateBlend_ blendFuncRT3(StateBlend_ src, StateBlend_ dst){ return blendFuncRTx(src, dst) << 22; }
	
	StateBlend_ blendFuncRT1E(StateBlend_ src, StateBlend_ dst, StateBlendEquation_ equation){
		return blendFuncRTxE(src, dst, equation) <<  0;
	}
	StateBlend_ blendFuncRT2E(StateBlend_ src, StateBlend_ dst, StateBlendEquation_ equation){
		return blendFuncRTxE(src, dst, equation) << 11;
	}
	StateBlend_ blendFuncRT3E(StateBlend_ src, StateBlend_ dst, StateBlendEquation_ equation){
		return blendFuncRTxE(src, dst, equation) << 22;
	}
}

/**
A wrapper around `Memory` that allows you to mutate its `data`.
Do not create instances of this struct yourself.
*/
struct MemoryRef{
	ubyte[] data;
	const(Memory)* memory;
	alias memory this;
}

///Renderer capabilities.
extern(C++, "bgfx") struct Caps{
	///GPU info.
	extern(C++) struct GPU{
		ushort vendorID; ///Vendor PCI id. See `BGFX_PCI_ID_*`.
		ushort deviceID; ///Device id.
	}
	///Renderer runtime limits.
	extern(C++) struct Limits{
		uint maxDrawCalls; ///Maximum number of draw calls.
		uint maxBlits; ///Maximum number of blit calls.
		uint maxTextureSize; ///Maximum texture size.
		uint maxTextureLayers; ///Maximum texture layers.
		uint maxViews; ///Maximum number of views.
		uint maxFrameBuffers; ///Maximum number of frame buffer handles.
		uint maxFBAttachments; ///Maximum number of frame buffer attachments.
		uint maxPrograms; ///Maximum number of program handles.
		uint maxShaders; ///Maximum number of shader handles.
		uint maxTextures; ///Maximum number of texture handles.
		uint maxTextureSamplers; ///Maximum number of texture samplers.
		uint maxComputeBindings; ///Maximum number of compute bindings.
		uint maxVertexLayouts; ///Maximum number of vertex format layouts.
		uint maxVertexStreams; ///Maximum number of vertex streams.
		uint maxVertexAttributes; ///Maximum number of vertex attributes.
		uint maxInstanceData; ///Maximum number of instance data slots.
		uint maxIndexBuffers; ///Maximum number of index buffer handles.
		uint maxVertexBuffers; ///Maximum number of vertex buffer handles.
		uint maxDynamicIndexBuffers; ///Maximum number of dynamic index buffer handles.
		uint maxDynamicVertexBuffers; ///Maximum number of dynamic vertex buffer handles.
		uint maxUniforms; ///Maximum number of uniform handles.
		uint maxOcclusionQueries; ///Maximum number of occlusion query handles.
		uint maxEncoders; ///Maximum number of encoder threads.
		uint minResourceCBSize; ///Minimum resource command buffer size.
		uint minTransientVBSize; ///Minimum transient vertex buffer size, it grows on demand.
		uint minTransientIBSize; ///Minimum transient index buffer size, it grows on demand.
		uint minUniformBufferSize; ///Mimimum uniform buffer size.
		uint minUniformCacheSize; ///Minimum view and frame uniform cache size.
		
		/**
		Row pitch alignment, in bytes, that buffer to texture blit copies
		natively. Any other `BufferRegion::rowPitch` is repacked internally.
		*/
		uint blitRowPitchAlign;
		
		/**
		Offset alignment, in bytes, that buffer to texture blit copies
		natively. Any other `BufferRegion::offset` is repacked internally.
		*/
		uint blitOffsetAlign;
	}
	
	RendererType rendererType; ///Renderer backend type. See: `bgfx::RendererType`
	
	/**
	Supported functionality.
	  @attention See `BGFX_CAPS_*` flags at https://bkaradzic.github.io/bgfx/bgfx.html#available-caps
	*/
	c_uint64 supported;
	ushort vendorID; ///Selected GPU vendor PCI id.
	ushort deviceID; ///Selected GPU device id.
	bool homogeneousDepth; ///True when NDC depth is in [-1, 1] range, otherwise its [0, 1].
	bool originBottomLeft; ///True when NDC origin is at bottom left.
	ubyte numGPUs; ///Number of enumerated GPUs.
	GPU[4] gpu; ///Enumerated GPUs.
	Limits limits; ///Renderer runtime limits.
	
	/**
	Swap chain color spaces the window bgfx was initialized with can be
	presented in: true for each `ColorSpace::Enum` it can. `ColorSpace::Srgb`
	always is. See: `SwapChain::colorSpace`.
	*/
	bool[ColorSpace.count] colorSpace;
	
	/**
	Supported texture format capabilities flags:
	  - `BGFX_CAPS_FORMAT_TEXTURE_NONE` - Texture format is not supported.
	  - `BGFX_CAPS_FORMAT_TEXTURE_2D` - Texture format is supported.
	  - `BGFX_CAPS_FORMAT_TEXTURE_2D_SRGB` - Texture as sRGB format is supported.
	  - `BGFX_CAPS_FORMAT_TEXTURE_2D_EMULATED` - Texture format is emulated.
	  - `BGFX_CAPS_FORMAT_TEXTURE_3D` - Texture format is supported.
	  - `BGFX_CAPS_FORMAT_TEXTURE_3D_SRGB` - Texture as sRGB format is supported.
	  - `BGFX_CAPS_FORMAT_TEXTURE_3D_EMULATED` - Texture format is emulated.
	  - `BGFX_CAPS_FORMAT_TEXTURE_CUBE` - Texture format is supported.
	  - `BGFX_CAPS_FORMAT_TEXTURE_CUBE_SRGB` - Texture as sRGB format is supported.
	  - `BGFX_CAPS_FORMAT_TEXTURE_CUBE_EMULATED` - Texture format is emulated.
	  - `BGFX_CAPS_FORMAT_TEXTURE_VERTEX` - Texture format can be used from vertex shader.
	  - `BGFX_CAPS_FORMAT_TEXTURE_IMAGE_READ` - Texture format can be used as image
	    and read from.
	  - `BGFX_CAPS_FORMAT_TEXTURE_IMAGE_WRITE` - Texture format can be used as image
	    and written to.
	  - `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER` - Texture format can be used as frame
	    buffer.
	  - `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2`, `_X4`, `_X8`, `_X16` - Texture
	    format can be used as MSAA frame buffer with that many samples. A
	    `BGFX_TEXTURE_RT_MSAA_X*` request is clamped to the highest one set.
	    `BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA` is the mask of all of them.
	  - `BGFX_CAPS_FORMAT_TEXTURE_MSAA` - Texture can be sampled as MSAA.
	  - `BGFX_CAPS_FORMAT_TEXTURE_MIP_AUTOGEN` - Texture format supports auto-generated
	    mips.
	  - `BGFX_CAPS_FORMAT_TEXTURE_BACKBUFFER` - Texture format can be used as back buffer format.
	  - `BGFX_CAPS_FORMAT_TEXTURE_VIDEO_DECODE_DST` - Texture format can be used as video
	    decode destination.
	*/
	uint[TextureFormat.count] formats;
	
	/**
	Supported video codec capabilities flags. A non-zero entry means the codec is
	supported for hardware decode; bits describe sample depths and chroma
	subsamplings:
	  - `BGFX_CAPS_VIDEO_CODEC_NONE` - Video codec is not supported.
	  - `BGFX_CAPS_VIDEO_CODEC_BIT_8` - 8-bit sample depth is supported.
	  - `BGFX_CAPS_VIDEO_CODEC_BIT_10` - 10-bit sample depth is supported.
	  - `BGFX_CAPS_VIDEO_CODEC_BIT_12` - 12-bit sample depth is supported.
	  - `BGFX_CAPS_VIDEO_CODEC_CHROMA_420` - 4:2:0 chroma subsampling is supported.
	  - `BGFX_CAPS_VIDEO_CODEC_CHROMA_422` - 4:2:2 chroma subsampling is supported.
	  - `BGFX_CAPS_VIDEO_CODEC_CHROMA_444` - 4:4:4 chroma subsampling is supported.
	*/
	uint[VideoCodec.count] codecs;
}

///Internal data.
extern(C++, "bgfx") struct InternalData{
	const(Caps)* caps; ///Renderer capabilities.
	void* context; ///GL context, or D3D device.
	void* queue; ///D3D12 or Metal command queue.
}

///Platform data.
extern(C++, "bgfx") struct PlatformData{
	/**
	GL context, D3D device, or Vulkan device. If `NULL`, bgfx
	will create context/device.
	*/
	void* context;
	void* queue; ///D3D12 or Metal command queue. If `NULL` bgfx will create queue.
	NativeWindowHandleType type; ///Handle type. Needed for platforms having more than one option.
}

///Swap chain description.
extern(C++, "bgfx") struct SwapChain{
	/**
	Native window handle. If `NULL`, bgfx will create a headless
	context/device, provided the rendering API supports it.
	*/
	void* nwh;
	
	/**
	Native display type (*nix specific). A window that leaves this
	`NULL` uses the one the main window was initialized with.
	*/
	void* ndt;
	uint width; ///Swap chain width.
	uint height; ///Swap chain height.
	uint flags; ///See: `BGFX_SWAP_CHAIN_*`.
	TextureFormat formatColor; ///Color format.
	
	/**
	Color space the color buffer's values are in. `ColorSpace::Count` leaves it
	to `BGFX_SWAP_CHAIN_HDR10` and `formatColor`: with the flag set
	`TextureFormat::RGBA16F` is `ColorSpace::ScRgb` and `TextureFormat::RGB10A2`
	is `ColorSpace::Bt2100Pq`, otherwise it is the platform's default (sRGB; on
	macOS and iOS the display's own, not color managed). A color space
	`Caps::colorSpace` doesn't have, or the window's surface has no `formatColor`
	for, is ignored.
	*/
	ColorSpace colorSpace;
	
	/**
	Depth/stencil format, or `TextureFormat::Count` for no depth. Ignored
	when `depth` is valid.
	*/
	TextureFormat formatDepthStencil;
	
	/**
	Depth attachment. Must be created with `BGFX_TEXTURE_RT`, and match the
	swap chain width, height and sample count. When invalid, bgfx creates and
	owns a depth surface per `formatDepthStencil`. A texture supplied here is
	never destroyed by bgfx, and may be shared by several same-size swap chains.
	*/
	TextureHandle depth;
	ubyte numBackBuffers; ///Number of back buffers.
	ubyte maxFrameLatency; ///Maximum frame latency.
	extern(D) mixin(joinFnBinds((){
		FnBind[] ret = [
			{q{void}, q{this}, q{}, ext: `C++`},
		];
		return ret;
	}()));
}

///Initialization parameters used by `bgfx::init`.
extern(C++, "bgfx") struct Init{
	///Configurable runtime limits parameters.
	extern(C++) struct Limits{
		ushort maxEncoders; ///Maximum number of encoder threads.
		
		/**
		Number of draw calls per frame to reserve storage for. Rounded
		up to a multiple of `BGFX_CONFIG_DRAW_CALL_BLOCK`, which is also
		the minimum. This is a reservation, not a limit: submitting more
		than this grows the storage during the frame, up to
		`BGFX_CONFIG_MAX_DRAW_CALLS`. With
		`BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled nothing grows, and
		this is a hard limit that `Caps::Limits::maxDrawCalls` reports
		back; submissions past it are dropped. See
		`Stats::numDrawCallsPeak` to size it.
		*/
		uint numDrawCalls;
		
		/**
		Number of frames the draw-call peak (high-water mark) is observed
		before unused storage is released. Also used for view storage,
		resource command buffers and uniform buffers. Set to 0 to keep
		whatever has been allocated for the lifetime of the context. With
		`BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled draw/blit/rect storage
		is not resized; unused uniform and resource command buffer space
		is still released.
		*/
		uint numDrawCallPeakFrames;
		
		/**
		Minimum number of views to keep state for. Rounded up to a
		multiple of 64. This is a reservation, not a limit: a view past it
		gets storage when it is first set, up to
		`Caps::Limits::maxViews`, and that storage is released again once
		the views sharing it are all reset. Per-frame view data is sized
		by the views used in a frame, see `numDrawCallPeakFrames`. With
		`BGFX_CONFIG_DYNAMIC_FRAME_STORAGE` disabled storage for all views
		is allocated up front.
		*/
		uint minViews;
		uint minResourceCBSize; ///Minimum resource command buffer size.
		uint minTransientVBSize; ///Minimum transient vertex buffer size, it grows on demand.
		uint minTransientIBSize; ///Minimum transient index buffer size, it grows on demand.
		uint minUniformBufferSize; ///Mimimum uniform buffer size.
		
		/**
		Minimum view and frame uniform cache size. This is a reservation,
		the cache grows on demand.
		*/
		uint minUniformCacheSize;
		
		/**
		Number of frames a transient texture or frame buffer
		(`bgfx::allocTransientTexture2D`, `bgfx::allocTransientFrameBuffer`)
		no frame allocates is kept, to be allocated again, before it's
		destroyed. Set to 0 to keep them for the lifetime of the context.
		Other values under `BGFX_CONFIG_MIN_TRANSIENT_KEEP_FRAMES` (16) are
		raised to it.
		*/
		uint numTransientKeepFrames;
		extern(D) mixin(joinFnBinds((){
			FnBind[] ret = [
				{q{void}, q{this}, q{}, ext: `C++`},
			];
			return ret;
		}()));
	}
	
	/**
	Select rendering backend. When set to RendererType::Count
	a default rendering backend will be selected appropriate to the platform.
	See: `bgfx::RendererType`
	*/
	RendererType type;
	
	/**
	Select native API a layered rendering backend (WebGPU) runs on. When
	set to RendererType::Count implementation's default will be selected.
	*/
	RendererType backendType;
	
	/**
	Vendor PCI ID. If set to `BGFX_PCI_ID_NONE`, discrete and integrated
	GPUs will be prioritised.
	  - `BGFX_PCI_ID_NONE` - Autoselect adapter.
	  - `BGFX_PCI_ID_SOFTWARE_RASTERIZER` - Software rasterizer.
	  - `BGFX_PCI_ID_AMD` - AMD adapter.
	  - `BGFX_PCI_ID_APPLE` - Apple adapter.
	  - `BGFX_PCI_ID_INTEL` - Intel adapter.
	  - `BGFX_PCI_ID_NVIDIA` - NVIDIA adapter.
	  - `BGFX_PCI_ID_MICROSOFT` - Microsoft adapter.
	*/
	ushort vendorID;
	
	/**
	Device ID. If set to 0 it will select first device, or device with
	matching ID.
	*/
	ushort deviceID;
	c_uint64 capabilities; ///Capabilities initialization mask (default: UINT64_MAX).
	bool debug_; ///Enable device for debugging.
	uint diagnostics; ///Diagnostic flags. See: `BGFX_DIAGNOSTIC_*`.
	bool profile; ///Enable device for profiling.
	bool fallback; ///Enable fallback to next available renderer.
	bool videoDecode; ///Enable video decoding.
	PlatformData platformData; ///Platform data.
	
	/**
	Swap chain for the window bgfx creates its device on.
	See: `bgfx::SwapChain`.
	*/
	SwapChain swapChain;
	
	/**
	Device and frame global settings. Anything that is a
	property of one surface belongs in `swapChain` instead.
	See: `BGFX_RESET_*`.
	*/
	uint reset;
	Limits limits; ///Configurable runtime limits parameters.
	
	/**
	Provide application specific callback interface.
	See: `bgfx::CallbackI`
	*/
	void* callback;
	
	/**
	Custom allocator. When a custom allocator is not
	specified, bgfx uses the CRT allocator. Bgfx assumes
	custom allocator is thread safe.
	*/
	void* allocator;
	extern(D) mixin(joinFnBinds((){
		FnBind[] ret = [
			{q{void}, q{this}, q{}, ext: `C++`},
		];
		return ret;
	}()));
}

/**
Memory must be obtained by calling `bgfx::alloc`, `bgfx::copy`, or `bgfx::makeRef`.

@attention It is illegal to create this structure on stack and pass it to any bgfx API.
*/
extern(C++, "bgfx") struct Memory{
	ubyte* data; ///Pointer to data.
	uint size; ///Data size.
}

///Transient index buffer.
extern(C++, "bgfx") struct TransientIndexBuffer{
	ubyte* data; ///Pointer to data.
	uint size; ///Data size.
	uint startIndex; ///First index.
	IndexBufferHandle handle; ///Index buffer handle.
	bool isIndex16; ///Index buffer format is 16-bits if true, otherwise it is 32-bit.
}

///Transient vertex buffer.
extern(C++, "bgfx") struct TransientVertexBuffer{
	ubyte* data; ///Pointer to data.
	uint size; ///Data size.
	uint startVertex; ///First vertex.
	ushort stride; ///Vertex stride.
	VertexBufferHandle handle; ///Vertex buffer handle.
	VertexLayoutHandle layoutHandle; ///Vertex layout handle.
}

///Instance data buffer info.
extern(C++, "bgfx") struct InstanceDataBuffer{
	ubyte* data; ///Pointer to data.
	uint size; ///Data size.
	uint offset; ///Offset in vertex buffer.
	uint num; ///Number of instances.
	ushort stride; ///Vertex buffer stride.
	VertexBufferHandle handle; ///Vertex buffer object handle.
}

/**
Region of a texture, used as the source or destination of a blit, or as
the region handed to `bgfx::read`.

Every field defaults to zero, and zero always means "the natural whole".
`{ .handle = tex }` therefore addresses all of mip 0.
*/
extern(C++, "bgfx") struct TextureRegion{
	TextureHandle handle; ///Texture handle.
	ubyte mip; ///Mip level.
	ushort x; ///X position of the region.
	ushort y; ///Y position of the region.
	
	/**
	If texture is 2D this should be 0. If the texture is a cube map
	this is the cube face, for a 2D array it is the layer, and for a
	3D texture it is the Z position.
	*/
	ushort z;
	ushort width; ///Width of the region. 0 uses the rest of the mip from `x`.
	ushort height; ///Height of the region. 0 uses the rest of the mip from `y`.
	
	/**
	Depth of the region for a 3D texture, or the number of layers or
	cube faces otherwise. 0 uses the rest from `z`.
	*/
	ushort depth;
	extern(D) mixin(joinFnBinds((){
		FnBind[] ret = [
			/**
			Fill in the region of a plain 2D texture. `mip`, `z` and `depth` are left
			at zero, which addresses mip 0 of the only slice a 2D texture has.
			Params:
				handle = Texture handle.
				x = X position of the region.
				y = Y position of the region.
				width = Width of the region. 0 uses the rest of the mip from `_x`.
				height = Height of the region. 0 uses the rest of the mip from `_y`.
			*/
			{q{void}, q{init}, q{TextureHandle handle, ushort x=0, ushort y=0, ushort width=0, ushort height=0}, ext: `C++`},
		];
		return ret;
	}()));
}

/**
Region of a buffer, used as the source or destination of a blit, or as the
region handed to `bgfx::read`.

`rowPitch` and `slicePitch` describe how texture data is laid out in the
buffer, and are ignored when the other end of the blit is also a buffer.
Both are in bytes, and 0 selects the tightly packed layout: a row pitch of
the region width in blocks multiplied by the block size, and a slice pitch
of that row pitch multiplied by the region height in blocks.

A pitch the backend cannot copy natively is repacked by bgfx, which costs
an extra pass over the data. `Caps::Limits::blitRowPitchAlign` and
`blitOffsetAlign` report what the backend copies directly, and
`BufferRegion::init` fills in a layout that matches them.
*/
extern(C++, "bgfx") struct BufferRegion{
	BufferHandle handle; ///Buffer handle.
	uint offset; ///Byte offset into the buffer.
	
	/**
	Number of bytes. Only used when both ends of a blit are
	buffers, or by `bgfx::read`. 0 uses the rest of the buffer.
	*/
	uint size;
	
	/**
	Distance in bytes between the start of two consecutive rows
	of blocks. 0 is tightly packed.
	*/
	uint rowPitch;
	
	/**
	Distance in bytes between the start of two consecutive
	slices, layers or cube faces. 0 is tightly packed.
	*/
	uint slicePitch;
	extern(D) mixin(joinFnBinds((){
		FnBind[] ret = [
			/**
			Fill `rowPitch`, `slicePitch` and `size` with the layout the backend copies
			fastest for `_texture`, and round `offset` up to `Caps::Limits::blitOffsetAlign`.
			`handle` is left untouched, so `size` can be used to create the buffer the
			region will point at.
			Params:
				texture = Texture region the buffer is copied to or from.
			*/
			{q{void}, q{init}, q{ref const TextureRegion texture}, ext: `C++`},
			
			/**
			Fill in the region a blit between two buffers copies. `rowPitch` and
			`slicePitch` are left at zero, since neither end of such a blit is a
			texture.
			Params:
				handle = Buffer handle.
				offset = Byte offset into the buffer.
				size = Number of bytes. 0 uses the rest of the buffer.
			*/
			{q{void}, q{init}, q{BufferHandle handle, uint offset=0, uint size=0}, ext: `C++`},
		];
		return ret;
	}()));
}

///Texture info.
extern(C++, "bgfx") struct TextureInfo{
	TextureFormat format; ///Texture format.
	uint storageSize; ///Total amount of bytes required to store texture.
	ushort width; ///Texture width.
	ushort height; ///Texture height.
	ushort depth; ///Texture depth.
	ushort numLayers; ///Number of layers in texture array.
	ubyte numMIPs; ///Number of MIP maps.
	ubyte bitsPerPixel; ///Format bits per pixel.
	bool cubeMap; ///Texture is cubemap.
}

/**
Video decoder initialization. Serialized into the Memory passed to
`createTexture2D`. When the memory blob begins with `magic`, bgfx
infers the texture is a video decode destination (the caller need not set
any extra texture flag). Everything else the renderer needs about the
stream (chroma format, bit depth, profile, level, coded dimensions, DPB
layout, color metadata) is parsed out of the codec parameter sets at
create time.
*/
extern(C++, "bgfx") struct VideoDecoderInit{
	uint magic; ///Structure magic. Must be `BX_MAKEFOURCC('V', 'D', 'I', 0x0)`.
	VideoCodec codec; ///Video codec. See: `VideoCodec::Enum`.
	const(ubyte)* parameterSets; ///Codec parameter sets (Annex B for H.264/H.265, OBUs for AV1).
	uint parameterSetsSize; ///Parameter sets size in bytes.
	
	/**
	Soft cap (in bytes) on the streaming access-unit FIFO (when
	`BGFX_VIDEO_DECODER_INIT_RETAIN` is NOT set). 0 selects the
	default. Ignored in RETAIN mode (the retain cache is unbounded).
	*/
	uint cachedAuBytes;
	ubyte flags; ///Decoder lifetime flags. See: `BGFX_VIDEO_DECODER_INIT_*`.
}

/**
One access unit entry inside a `VideoDecoderFrame` batch. The bitstream
for the AU lives at offset `Σ aus[0..ii].size` inside the frame's
`bitstream` buffer (access units are stored back-to-back in decode /
submission order).
*/
extern(C++, "bgfx") struct VideoDecoderAu{
	uint size; ///Access unit size in bytes.
	c_int64 ptsUs; ///Presentation timestamp in microseconds for this access unit (container-provided).
}

/**
Video decoder per-frame submission. Serialized into the Memory passed
to `updateTexture2D` for a video decode destination texture. The
renderer parses the slice / tile-group header out of the bitstream and
translates it to the backend-specific decoder arguments.

A single call may submit a batch of access units: `bitstream` is the
back-to-back concatenation of `numAus` access units, and `aus[ii]`
holds the size and PTS of each. AUs are enqueued in array order
(which is the codec's decode order). Set `numAus == 0` (and
`bitstream == NULL`) for a presentation-only tick that only advances
the playback clock.

The `bitstream` and `aus` pointers must remain valid until bgfx has
consumed the submission (`bgfx::copy` only deep-copies the
`VideoDecoderFrame` struct itself, not the buffers it references).
*/
extern(C++, "bgfx") struct VideoDecoderFrame{
	uint magic; ///Structure magic. Must be `BX_MAKEFOURCC('V', 'D', 'F', 0x0)`.
	const(ubyte)* bitstream; ///Concatenated access-unit bitstream (decode order). NULL for presentation-only ticks.
	const(VideoDecoderAu)* aus; ///Per-AU size and PTS array. NULL when `numAus == 0`.
	uint numAus; ///Number of access units in this batch. 0 for presentation-only ticks.
	
	/**
	Current playback wall-clock time. Driver dispatches the picture whose `ptsUs`
	best matches. Must be monotonically non-decreasing between non-`SET` calls.
	*/
	c_int64 presentationTimeUs;
	ubyte flags; ///Per-frame submission flags. See: `BGFX_VIDEO_DECODE_FRAME_*`.
}

///Uniform info.
extern(C++, "bgfx") struct UniformInfo{
	char[256] name; ///Uniform name.
	UniformType type; ///Uniform type.
	ushort num; ///Number of elements in array.
}

///Frame buffer texture attachment info.
extern(C++, "bgfx") struct Attachment{
	Access access; ///Attachment access. See `Access::Enum`.
	TextureHandle handle; ///Render target texture handle.
	ushort mip; ///Mip level.
	ushort layer; ///Cubemap side or depth layer/slice to use.
	ushort numLayers; ///Number of texture layer/slice(s) in array to use.
	ubyte flags; ///Attachment flags. See: `BGFX_ATTACHMENT_*`
	extern(D) mixin(joinFnBinds((){
		FnBind[] ret = [
			/**
			Init attachment.
			Params:
				handle = Render target texture handle.
				access = Access. See `Access::Enum`.
				layer = Cubemap side or depth layer/slice to use.
				numLayers = Number of texture layer/slice(s) in array to use.
				mip = Mip level.
				flags = Attachment flags. See: `BGFX_ATTACHMENT_*`
			*/
			{q{void}, q{init}, q{TextureHandle handle, bgfx.impl.Access.Enum access=Access.write, ushort layer=0, ushort numLayers=1, ushort mip=0, ubyte flags=Attachment.autoGenMIPs}, ext: `C++`},
		];
		return ret;
	}()));
}

///Transform data.
extern(C++, "bgfx") struct Transform{
	float* data; ///Pointer to first 4x4 matrix.
	ushort num; ///Number of matrices.
}

///View stats.
extern(C++, "bgfx") struct ViewStats{
	char[256] name; ///View name.
	ViewID view; ///View id.
	ViewStatsType type; ///View stats type.
	c_int64 cpuTimeBegin; ///CPU (submit) begin time.
	c_int64 cpuTimeEnd; ///CPU (submit) end time.
	c_int64 gpuTimeBegin; ///GPU begin time.
	c_int64 gpuTimeEnd; ///GPU end time.
	uint gpuFrameNum; ///Frame which generated gpuTimeBegin, gpuTimeEnd.
	uint numCalls; ///Number of blits, compute dispatches or draw calls submitted to the view, by type.
}

///Encoder stats.
extern(C++, "bgfx") struct EncoderStats{
	c_int64 cpuTimeBegin; ///Encoder thread CPU submit begin time.
	c_int64 cpuTimeEnd; ///Encoder thread CPU submit end time.
}

/**
Renderer statistics data.

@remarks All time values are high-resolution timestamps, while
time frequencies define timestamps-per-second for that hardware.
*/
extern(C++, "bgfx") struct Stats{
	c_int64 cpuTimeFrame; ///CPU time between two `bgfx::frame` calls.
	c_int64 cpuTimeBegin; ///Render thread CPU submit begin time.
	c_int64 cpuTimeEnd; ///Render thread CPU submit end time.
	c_int64 cpuTimerFreq; ///CPU timer frequency. Timestamps-per-second
	c_int64 gpuTimeBegin; ///GPU frame begin time.
	c_int64 gpuTimeEnd; ///GPU frame end time.
	c_int64 gpuTimerFreq; ///GPU timer frequency.
	c_int64 waitRender; ///Time spent waiting for render backend thread to finish issuing draw commands to underlying graphics API.
	c_int64 waitSubmit; ///Time spent waiting for submit thread to advance to next frame.
	c_int64 latencySleep; ///Time `bgfx::frame` slept in low latency mode.
	c_int64 latencyTotal; ///Time from simulation start until GPU finished the frame.
	c_int64 latencySimulation; ///Simulation, API thread time between `bgfx::frame` calls.
	c_int64 latencyRenderSubmit; ///Render thread time issuing the frame to the graphics API.
	c_int64 latencyPresent; ///Time spent in present.
	c_int64 latencyQueue; ///Time between present and GPU starting the frame.
	c_int64 latencyGpu; ///GPU time from start to end of the frame.
	uint numDraw; ///Number of draw calls submitted.
	uint numCompute; ///Number of compute calls submitted.
	uint numBlit; ///Number of blit calls submitted.
	
	/**
	Number of buffer to texture blit calls that had to be repacked,
	because `BufferRegion::rowPitch` or `offset` didn't match
	`Caps::Limits::blitRowPitchAlign` or `blitOffsetAlign`.
	*/
	uint numBlitRepack;
	
	/**
	Highest number of draw+compute calls requested in a single
	frame so far (peak demand, before any were dropped). Useful
	to tune `Init::Limits::numDrawCalls`.
	*/
	uint numDrawCallsPeak;
	uint maxGpuLatency; ///GPU driver latency.
	uint gpuFrameNum; ///Frame which generated gpuTimeBegin, gpuTimeEnd.
	ushort numDynamicIndexBuffers; ///Number of used dynamic index buffers.
	ushort numDynamicVertexBuffers; ///Number of used dynamic vertex buffers.
	ushort numFrameBuffers; ///Number of used frame buffers.
	ushort numIndexBuffers; ///Number of used index buffers.
	ushort numOcclusionQueries; ///Number of used occlusion queries.
	ushort numPrograms; ///Number of used programs.
	ushort numShaders; ///Number of used shaders.
	ushort numTextures; ///Number of used textures.
	ushort numUniforms; ///Number of used uniforms.
	ushort numVertexBuffers; ///Number of used vertex buffers.
	ushort numVertexLayouts; ///Number of used vertex layouts.
	c_int64 textureMemoryUsed; ///Estimate of texture memory used.
	c_int64 rtMemoryUsed; ///Estimate of render target memory used.
	int transientVBUsed; ///Amount of transient vertex buffer used.
	int transientIBUsed; ///Amount of transient index buffer used.
	uint[Topology.count] numPrims; ///Number of primitives rendered.
	c_int64 gpuMemoryMax; ///Maximum available GPU memory for application.
	c_int64 gpuMemoryUsed; ///Amount of GPU memory used by the application.
	ushort width; ///Backbuffer width in pixels.
	ushort height; ///Backbuffer height in pixels.
	ushort textWidth; ///Debug text width in characters.
	ushort textHeight; ///Debug text height in characters.
	
	/**
	Number of view stats. View has one for each type of work
	submitted to it. See: `bgfx::ViewStatsType`
	*/
	ushort numViewStats;
	ViewStats* viewStats; ///Array of View stats.
	ubyte numEncoders; ///Number of encoders used during frame.
	EncoderStats* encoderStats; ///Array of encoder stats.
	
	/**
	The frame's transient textures' memory
	(`bgfx::allocTransientTexture2D`, 3D, Cube), each its own:
	the renderer's sizes where it aliases them
	(`BGFX_CAPS_TEXTURE_ALIASING`), else an estimate.
	*/
	c_int64 transientTextureMemoryUsed;
	
	/**
	The frame's transient textures' memory placed by their
	lifetimes (their first use to their last, in the views'
	order), sharing it where they don't overlap: the memory
	the renderer needed where it aliases them, else an estimate.
	*/
	c_int64 transientTextureMemoryAliased;
	
	/**
	GPU memory allocated, by type (`bgfx::MemoryType`): what the
	renderer allocated where it reports it, else an estimate
	(textures and render targets) or -INT64_MAX (not reported).
	*/
	c_int64[MemoryType.count] memoryUsed;
}

///Vertex layout.
extern(C++, "bgfx") struct VertexLayout{
	uint hash; ///Hash.
	ushort stride; ///Stride.
	ushort[Attrib.count] offset; ///Attribute offsets.
	ushort[Attrib.count] attributes; ///Used attributes.
	extern(D) mixin(joinFnBinds((){
		FnBind[] ret = [
			{q{void}, q{this}, q{}, ext: `C++`},
			
			/**
			Start VertexLayout.
			Params:
				rendererType = Renderer backend type. See: `bgfx::RendererType`
			*/
			{q{VertexLayout*}, q{begin}, q{bgfx.impl.RendererType.Enum rendererType=RendererType.noop}, ext: `C++`},
			
			/**
			Add attribute to VertexLayout.
			
			Remarks: Must be called between begin/end.
			
			Params:
				attrib = Attribute semantics. See: `bgfx::Attrib`
				num = Number of elements 1, 2, 3 or 4.
				type = Element type.
				normalised = When using fixed point AttribType (f.e. Uint8)
			value will be normalized for vertex shader usage. When normalized
			is set to true, AttribType::Uint8 value in range 0-255 will be
			in range 0.0-1.0 in vertex shader.
				asInt = Packaging rule for vertexPack, vertexUnpack, and
			vertexConvert for AttribType::Uint8 and AttribType::Int16.
			Unpacking code must be implemented inside vertex shader.
			*/
			{q{VertexLayout*}, q{add}, q{bgfx.impl.Attrib.Enum attrib, ubyte num, bgfx.impl.AttribType.Enum type, bool normalised=false, bool asInt=false}, ext: `C++`},
			
			/**
			Decode attribute.
			Params:
				attrib = Attribute semantics. See: `bgfx::Attrib`
				num = Number of elements.
				type = Element type.
				normalised = Attribute is normalized.
				asInt = Attribute is packed as int.
			*/
			{q{void}, q{decode}, q{bgfx.impl.Attrib.Enum attrib, ref ubyte num, ref bgfx.impl.AttribType.Enum type, ref bool normalised, ref bool asInt}, ext: `C++`, memAttr: q{const}},
			
			/**
			Skip `_num` bytes in vertex stream.
			Params:
				num = Number of bytes to skip.
			*/
			{q{VertexLayout*}, q{skip}, q{ubyte num}, ext: `C++`},
			
			/**
			End VertexLayout.
			*/
			{q{void}, q{end}, q{}, ext: `C++`},
		];
		return ret;
	}()));
}

/**
Encoders are used for submitting draw calls from multiple threads. Only one encoder
per thread should be used. Use `bgfx::begin()` to obtain an encoder for a thread.
*/
extern(C++, "bgfx") struct Encoder{
	extern(D) mixin(joinFnBinds((){
		FnBind[] ret = [
			/**
			Sets a debug marker. This allows you to group graphics calls together for easy browsing in
			graphics debugging tools.
			Params:
				name = Marker name.
				len = Marker name length (if length is INT32_MAX, it's expected
			that _name is zero terminated string.
			*/
			{q{void}, q{setMarker}, q{const(char)* name, int len=int.max}, ext: `C++`},
			
			/**
			Set render states for draw primitive.
			
			Remarks:
			  1. To set up more complex states use:
			     `BGFX_STATE_ALPHA_REF(_ref)`,
			     `BGFX_STATE_POINT_SIZE(_size)`,
			     `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
			     `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
			     `BGFX_STATE_BLEND_EQUATION(_equation)`,
			     `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
			  2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
			     equation is specified.
			
			Params:
				state = State flags. Default state for primitive type is
			  triangles. See: `BGFX_STATE_DEFAULT`.
			  - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.
			  - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.
			  - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.
			  - `BGFX_STATE_CULL_*` - Backface culling mode.
			  - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.
			  - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.
			  - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.
				rgba = Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and
			  `BGFX_STATE_BLEND_INV_FACTOR` blend modes.
			*/
			{q{void}, q{setState}, q{c_uint64 state, uint rgba=0}, ext: `C++`},
			
			/**
			Set condition for rendering.
			Params:
				handle = Occlusion query handle.
				visible = Render if occlusion query is visible.
			*/
			{q{void}, q{setCondition}, q{OcclusionQueryHandle handle, bool visible}, ext: `C++`},
			
			/**
			Set stencil test state.
			Params:
				fStencil = Front stencil state.
				bStencil = Back stencil state. If back is set to `BGFX_STENCIL_NONE`
			_fstencil is applied to both front and back facing primitives.
			*/
			{q{void}, q{setStencil}, q{uint fStencil, uint bStencil=Stencil.none}, ext: `C++`},
			
			/**
			Set multisample coverage mask for draw primitive. Samples whose bit is clear
			in the mask are never written, regardless of the coverage the rasterizer
			computes. Only has an effect when rendering to a multisampled target.
			Params:
				mask = Sample coverage mask.
			*/
			{q{void}, q{setSampleMask}, q{uint mask=uint.max}, ext: `C++`},
			
			/**
			Set scissor for draw primitive.
			
			Remarks:
			  To scissor for all primitives in view see `bgfx::setViewScissor`.
			
			Params:
				x = Position x from the left corner of the window.
				y = Position y from the top corner of the window.
				width = Width of view scissor region.
				height = Height of view scissor region.
			*/
			{q{ushort}, q{setScissor}, q{ushort x, ushort y, ushort width, ushort height}, ext: `C++`},
			
			/**
			Set scissor from cache for draw primitive.
			
			Remarks:
			  To scissor for all primitives in view see `bgfx::setViewScissor`.
			
			Params:
				cache = Index in scissor cache.
			*/
			{q{void}, q{setScissor}, q{ushort cache=ushort.max}, ext: `C++`},
			
			/**
			Set depth control (depth bias and depth clip) for draw primitive. Overrides the
			view depth bias for this draw.
			Params:
				constant = Constant depth bias.
				slopeScale = Slope-scaled depth bias.
				clamp = Depth bias clamp.
				depthClamp = Disable depth clipping and clamp NDC depth to the [0,1] range instead.
			*/
			{q{ushort}, q{setDepthControl}, q{int constant, float slopeScale, float clamp=0.0f, bool depthClamp=false}, ext: `C++`},
			
			/**
			Set depth control from depth-control cache for draw primitive.
			Params:
				cache = Index in depth control cache.
			*/
			{q{void}, q{setDepthControl}, q{ushort cache=ushort.max}, ext: `C++`},
			
			/**
			Set model matrix for draw primitive. If it is not called,
			the model will be rendered with an identity model matrix.
			Params:
				mtx = Pointer to first matrix in array.
				num = Number of matrices in array.
			*/
			{q{uint}, q{setTransform}, q{const(void)* mtx, ushort num=1}, ext: `C++`},
			
			/**
			 Set model matrix from matrix cache for draw primitive.
			Params:
				cache = Index in matrix cache.
				num = Number of matrices from cache.
			*/
			{q{void}, q{setTransform}, q{uint cache, ushort num=1}, ext: `C++`},
			
			/**
			Reserve matrices in internal matrix cache.
			
			Attention: Pointer returned can be modified until `bgfx::frame` is called.
			
			Params:
				transform = Pointer to `Transform` structure.
				num = Number of matrices.
			*/
			{q{uint}, q{allocTransform}, q{Transform* transform, ushort num}, ext: `C++`},
			
			/**
			Set shader uniform parameter for draw primitive.
			Params:
				handle = Uniform.
				value = Pointer to uniform data.
				num = Number of elements. Passing `UINT16_MAX` will
			use the _num passed on uniform creation.
			*/
			{q{void}, q{setUniform}, q{UniformHandle handle, const(void)* value, ushort num=1}, ext: `C++`},
			
			/**
			Set shader uniform parameter by reference. Unlike `Encoder::setUniform`, the data
			is not copied immediately; the renderer reads it from `_value` at frame render
			time. The pointer must remain valid and unchanged until the frame is rendered
			(up to two `bgfx::frame` calls with multithreaded submission).
			Params:
				handle = Uniform.
				value = Pointer to uniform data. Must stay valid until the frame is rendered.
				num = Number of elements. Passing `UINT16_MAX` will
			use the _num passed on uniform creation.
			*/
			{q{void}, q{setUniformRef}, q{UniformHandle handle, const(void)* value, ushort num=ushort.max}, ext: `C++`},
			
			/**
			Set index buffer for draw primitive.
			Params:
				handle = Index buffer.
			*/
			{q{void}, q{setIndexBuffer}, q{IndexBufferHandle handle}, ext: `C++`},
			
			/**
			Set index buffer for draw primitive.
			Params:
				handle = Index buffer.
				firstIndex = First index to render.
				numIndices = Number of indices to render.
			*/
			{q{void}, q{setIndexBuffer}, q{IndexBufferHandle handle, uint firstIndex, uint numIndices}, ext: `C++`},
			
			/**
			Set index buffer for draw primitive.
			Params:
				handle = Dynamic index buffer.
			*/
			{q{void}, q{setIndexBuffer}, q{DynamicIndexBufferHandle handle}, ext: `C++`},
			
			/**
			Set index buffer for draw primitive.
			Params:
				handle = Dynamic index buffer.
				firstIndex = First index to render.
				numIndices = Number of indices to render.
			*/
			{q{void}, q{setIndexBuffer}, q{DynamicIndexBufferHandle handle, uint firstIndex, uint numIndices}, ext: `C++`},
			
			/**
			Set index buffer for draw primitive.
			Params:
				tib = Transient index buffer.
			*/
			{q{void}, q{setIndexBuffer}, q{const(TransientIndexBuffer)* tib}, ext: `C++`},
			
			/**
			Set index buffer for draw primitive.
			Params:
				tib = Transient index buffer.
				firstIndex = First index to render.
				numIndices = Number of indices to render.
			*/
			{q{void}, q{setIndexBuffer}, q{const(TransientIndexBuffer)* tib, uint firstIndex, uint numIndices}, ext: `C++`},
			
			/**
			Set vertex buffer for draw primitive.
			Params:
				stream = Vertex stream.
				handle = Vertex buffer.
			*/
			{q{void}, q{setVertexBuffer}, q{ubyte stream, VertexBufferHandle handle}, ext: `C++`},
			
			/**
			Set vertex buffer for draw primitive.
			Params:
				stream = Vertex stream.
				handle = Vertex buffer.
				startVertex = First vertex to render.
				numVertices = Number of vertices to render.
				layoutHandle = Vertex layout for aliasing vertex buffer. If invalid
			handle is used, vertex layout used for creation
			of vertex buffer will be used.
			*/
			{q{void}, q{setVertexBuffer}, q{ubyte stream, VertexBufferHandle handle, uint startVertex, uint numVertices, VertexLayoutHandle layoutHandle=invalidHandle!VertexLayoutHandle}, ext: `C++`},
			
			/**
			Set vertex buffer for draw primitive.
			Params:
				stream = Vertex stream.
				handle = Dynamic vertex buffer.
			*/
			{q{void}, q{setVertexBuffer}, q{ubyte stream, DynamicVertexBufferHandle handle}, ext: `C++`},
			
			/**
			Set vertex buffer for draw primitive.
			Params:
				stream = Vertex stream.
				handle = Dynamic vertex buffer.
				startVertex = First vertex to render.
				numVertices = Number of vertices to render.
				layoutHandle = Vertex layout for aliasing vertex buffer. If invalid
			handle is used, vertex layout used for creation
			of vertex buffer will be used.
			*/
			{q{void}, q{setVertexBuffer}, q{ubyte stream, DynamicVertexBufferHandle handle, uint startVertex, uint numVertices, VertexLayoutHandle layoutHandle=invalidHandle!VertexLayoutHandle}, ext: `C++`},
			
			/**
			Set vertex buffer for draw primitive.
			Params:
				stream = Vertex stream.
				tvb = Transient vertex buffer.
			*/
			{q{void}, q{setVertexBuffer}, q{ubyte stream, const(TransientVertexBuffer)* tvb}, ext: `C++`},
			
			/**
			Set vertex buffer for draw primitive.
			Params:
				stream = Vertex stream.
				tvb = Transient vertex buffer.
				startVertex = First vertex to render.
				numVertices = Number of vertices to render.
				layoutHandle = Vertex layout for aliasing vertex buffer. If invalid
			handle is used, vertex layout used for creation
			of vertex buffer will be used.
			*/
			{q{void}, q{setVertexBuffer}, q{ubyte stream, const(TransientVertexBuffer)* tvb, uint startVertex, uint numVertices, VertexLayoutHandle layoutHandle=invalidHandle!VertexLayoutHandle}, ext: `C++`},
			
			/**
			Set number of vertices for auto generated vertices use in conjunction
			with gl_VertexID.
			
			
			Params:
				numVertices = Number of vertices.
			*/
			{q{void}, q{setVertexCount}, q{uint numVertices}, ext: `C++`},
			
			/**
			Set instance data buffer for draw primitive.
			Params:
				idb = Transient instance data buffer.
			*/
			{q{void}, q{setInstanceDataBuffer}, q{const(InstanceDataBuffer)* idb}, ext: `C++`},
			
			/**
			Set instance data buffer for draw primitive.
			Params:
				idb = Transient instance data buffer.
				start = First instance data.
				num = Number of data instances.
			*/
			{q{void}, q{setInstanceDataBuffer}, q{const(InstanceDataBuffer)* idb, uint start, uint num}, ext: `C++`},
			
			/**
			Set instance data buffer for draw primitive.
			Params:
				handle = Vertex buffer.
				startVertex = First instance data.
				num = Number of data instances.
			*/
			{q{void}, q{setInstanceDataBuffer}, q{VertexBufferHandle handle, uint startVertex, uint num}, ext: `C++`},
			
			/**
			Set instance data buffer for draw primitive.
			Params:
				handle = Dynamic vertex buffer.
				startVertex = First instance data.
				num = Number of data instances.
			*/
			{q{void}, q{setInstanceDataBuffer}, q{DynamicVertexBufferHandle handle, uint startVertex, uint num}, ext: `C++`},
			
			/**
			Set number of instances for auto generated instances use in conjunction
			with gl_InstanceID.
			
			
			Params:
				numInstances = Number of instances.
			*/
			{q{void}, q{setInstanceCount}, q{uint numInstances}, ext: `C++`},
			
			/**
			Set texture stage for draw primitive.
			Params:
				stage = Texture unit.
				sampler = Program sampler.
				handle = Texture handle.
				flags = Texture sampling mode. Default value UINT32_MAX uses
			  texture sampling settings from the texture.
			  - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
			    mode.
			  - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
			    sampling.
			*/
			{q{void}, q{setTexture}, q{ubyte stage, UniformHandle sampler, TextureHandle handle, uint flags=uint.max}, ext: `C++`},
			
			/**
			Set texture stage for draw primitive, selecting a sub-range of the
			texture's array layers and mip levels.
			Params:
				stage = Texture unit.
				sampler = Program sampler.
				handle = Texture handle.
				firstLayer = First array layer.
				numLayers = Number of array layers.
				firstMIP = First (most detailed) mip level.
				numMIPs = Number of mip levels.
				flags = Texture sampling mode. Default value UINT32_MAX uses
			  texture sampling settings from the texture.
			  - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
			    mode.
			  - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
			    sampling.
				lodMin = Lowest (most detailed) level of detail the sampler may use, in
			quarter-mip steps, relative to `_firstMip`.
				lodMax = Highest (least detailed) level of detail the sampler may use, in
			quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it
			unclamped.
			*/
			{q{void}, q{setTexture}, q{ubyte stage, UniformHandle sampler, TextureHandle handle, ushort firstLayer, ushort numLayers, ubyte firstMIP, ubyte numMIPs, uint flags=uint.max, ubyte lodMin=0, ubyte lodMax=ubyte.max}, ext: `C++`},
			
			/**
			Submit an empty primitive for rendering. Uniforms and draw state
			will be applied but no geometry will be submitted. Useful in cases
			when no other draw/compute primitive is submitted to view, but it's
			desired to execute clear view.
			
			Remarks:
			  These empty draw calls will sort before ordinary draw calls.
			
			Params:
				id = View id.
			*/
			{q{void}, q{touch}, q{ViewID id}, ext: `C++`},
			
			/**
			Submit primitive for rendering.
			Params:
				id = View id.
				program = Program.
				depth = Depth for sorting.
				flags = Discard or preserve states. See `BGFX_DISCARD_*`.
			*/
			{q{void}, q{submit}, q{ViewID id, ProgramHandle program, uint depth=0, ubyte flags=Discard.all}, ext: `C++`},
			
			/**
			Submit primitive with occlusion query for rendering.
			Params:
				id = View id.
				program = Program.
				occlusionQuery = Occlusion query.
				depth = Depth for sorting.
				flags = Discard or preserve states. See `BGFX_DISCARD_*`.
			*/
			{q{void}, q{submit}, q{ViewID id, ProgramHandle program, OcclusionQueryHandle occlusionQuery, uint depth=0, ubyte flags=Discard.all}, ext: `C++`},
			
			/**
			Submit primitive for rendering with index and instance data info from
			indirect buffer.
			
			Attention: Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
			
			Params:
				id = View id.
				program = Program.
				indirectHandle = Indirect buffer.
				start = First element in indirect buffer.
				num = Number of draws.
				depth = Depth for sorting.
				flags = Discard or preserve states. See `BGFX_DISCARD_*`.
			*/
			{q{void}, q{submit}, q{ViewID id, ProgramHandle program, IndirectBufferHandle indirectHandle, uint start=0, uint num=1, uint depth=0, ubyte flags=Discard.all}, ext: `C++`},
			
			/**
			Submit primitive for rendering with index and instance data info and
			draw count from indirect buffers.
			
			Attention: Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
			
			Params:
				id = View id.
				program = Program.
				indirectHandle = Indirect buffer.
				start = First element in indirect buffer.
				numHandle = Buffer for number of draws. Must be
			  created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.
				numIndex = Element in number buffer.
				numMax = Max number of draws.
				depth = Depth for sorting.
				flags = Discard or preserve states. See `BGFX_DISCARD_*`.
			*/
			{q{void}, q{submit}, q{ViewID id, ProgramHandle program, IndirectBufferHandle indirectHandle, uint start, IndexBufferHandle numHandle, uint numIndex=0, uint numMax=uint.max, uint depth=0, ubyte flags=Discard.all}, ext: `C++`},
			
			/**
			Set compute index buffer.
			Params:
				stage = Compute stage.
				handle = Index buffer handle.
				access = Buffer access. See `Access::Enum`.
				offset = Byte offset the shader's view of the buffer starts at.
			Must be a multiple of 256 bytes.
				size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
			*/
			{q{void}, q{setBuffer}, q{ubyte stage, IndexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++`},
			
			/**
			Set compute vertex buffer.
			Params:
				stage = Compute stage.
				handle = Vertex buffer handle.
				access = Buffer access. See `Access::Enum`.
				offset = Byte offset the shader's view of the buffer starts at.
			Must be a multiple of 256 bytes.
				size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
			*/
			{q{void}, q{setBuffer}, q{ubyte stage, VertexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++`},
			
			/**
			Set compute dynamic index buffer.
			Params:
				stage = Compute stage.
				handle = Dynamic index buffer handle.
				access = Buffer access. See `Access::Enum`.
				offset = Byte offset the shader's view of the buffer starts at.
			Must be a multiple of 256 bytes.
				size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
			*/
			{q{void}, q{setBuffer}, q{ubyte stage, DynamicIndexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++`},
			
			/**
			Set compute dynamic vertex buffer.
			Params:
				stage = Compute stage.
				handle = Dynamic vertex buffer handle.
				access = Buffer access. See `Access::Enum`.
				offset = Byte offset the shader's view of the buffer starts at.
			Must be a multiple of 256 bytes.
				size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
			*/
			{q{void}, q{setBuffer}, q{ubyte stage, DynamicVertexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++`},
			
			/**
			Set compute indirect buffer.
			Params:
				stage = Compute stage.
				handle = Indirect buffer handle.
				access = Buffer access. See `Access::Enum`.
			*/
			{q{void}, q{setBuffer}, q{ubyte stage, IndirectBufferHandle handle, bgfx.impl.Access.Enum access}, ext: `C++`},
			
			/**
			Set compute image from texture.
			Params:
				stage = Compute stage.
				handle = Texture handle.
				mip = Mip level.
				access = Image access. See `Access::Enum`.
				format = Texture format. See: `TextureFormat::Enum`.
			*/
			{q{void}, q{setImage}, q{ubyte stage, TextureHandle handle, ubyte mip, bgfx.impl.Access.Enum access, bgfx.impl.TextureFormat.Enum format=TextureFormat.count}, ext: `C++`},
			
			/**
			Set compute image stage for draw primitive, selecting a sub-range of the
			texture's array layers and mip levels.
			Params:
				stage = Compute stage.
				handle = Texture handle.
				firstLayer = First array layer.
				numLayers = Number of array layers.
				mip = Mip level.
				access = Image access. See `Access::Enum`.
				format = Texture format. See: `TextureFormat::Enum`.
			*/
			{q{void}, q{setImage}, q{ubyte stage, TextureHandle handle, ushort firstLayer, ushort numLayers, ubyte mip, bgfx.impl.Access.Enum access, bgfx.impl.TextureFormat.Enum format=TextureFormat.count}, ext: `C++`},
			
			/**
			Dispatch compute.
			Params:
				id = View id.
				program = Compute program.
				numX = Number of groups X.
				numY = Number of groups Y.
				numZ = Number of groups Z.
				flags = Discard or preserve states. See `BGFX_DISCARD_*`.
			*/
			{q{void}, q{dispatch}, q{ViewID id, ProgramHandle program, uint numX=1, uint numY=1, uint numZ=1, ubyte flags=Discard.all}, ext: `C++`},
			
			/**
			Dispatch compute indirect.
			Params:
				id = View id.
				program = Compute program.
				indirectHandle = Indirect buffer.
				start = First element in indirect buffer.
				num = Number of dispatches.
				flags = Discard or preserve states. See `BGFX_DISCARD_*`.
			*/
			{q{void}, q{dispatch}, q{ViewID id, ProgramHandle program, IndirectBufferHandle indirectHandle, uint start=0, uint num=1, ubyte flags=Discard.all}, ext: `C++`},
			
			/**
			Discard previously set state for draw or compute call.
			Params:
				flags = Discard or preserve states. See `BGFX_DISCARD_*`.
			*/
			{q{void}, q{discard}, q{ubyte flags=Discard.all}, ext: `C++`},
			
			/**
			Blit texture region between two textures.
			
			Remarks:
			  The copy covers the region the two sides have in common: each side gives
			  the origin it starts at, and the size is the smaller of the two extents.
			  A zero `width`, `height` or `depth` extends to the rest of that mip.
			
			  Blit is performed on GPU, and it is ordered within the view. In views, all
			  draw commands are executed after blit and compute commands.
			
			Attention: Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
			
			Attention: A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
			  be blitted whole: both sides start at the origin of mips of the same size, and
			  the copy covers the whole mip.
			
			Params:
				id = View id.
				dst = Destination texture region.
				src = Source texture region.
			*/
			{q{void}, q{blit}, q{ViewID id, ref const TextureRegion dst, ref const TextureRegion src}, ext: `C++`},
			
			/**
			Blit buffer region between two buffers.
			
			Remarks:
			  The source region gives the number of bytes copied, and the destination
			  region gives only the offset they land at. A zero `size` copies the rest of
			  the source buffer. `rowPitch` and `slicePitch` are unused.
			
			  Buffer blit is performed on GPU, and it is ordered within the view, same as
			  texture blit. In views, all draw commands are executed after blit and compute
			  commands.
			
			Attention: Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
			  `BGFX_BUFFER_DRAW_INDIRECT` flags.
			Attention: Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
			  `BGFX_BUFFER_DRAW_INDIRECT` flag.
			Attention: Source and destination buffer must be different.
			
			Params:
				id = View id.
				dst = Destination buffer region.
				src = Source buffer region.
			*/
			{q{void}, q{blit}, q{ViewID id, ref const BufferRegion dst, ref const BufferRegion src}, ext: `C++`},
			
			/**
			Blit texture region into buffer.
			
			Remarks:
			  The texture region gives the size of the copy. `BufferRegion::rowPitch` and
			  `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
			  them tightly. `BufferRegion::init` fills in the layout the backend copies
			  fastest, and bgfx repacks internally for any other layout.
			
			  Blit is performed on GPU, and it is ordered within the view, same as texture
			  blit. In views, all draw commands are executed after blit and compute commands.
			
			Attention: Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
			  `BGFX_BUFFER_DRAW_INDIRECT` flag.
			
			Params:
				id = View id.
				dst = Destination buffer region.
				src = Source texture region.
			*/
			{q{void}, q{blit}, q{ViewID id, ref const BufferRegion dst, ref const TextureRegion src}, ext: `C++`},
			
			/**
			Blit buffer contents into texture region.
			
			Remarks:
			  The texture region gives the size of the copy. `BufferRegion::rowPitch` and
			  `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
			  them tightly packed. `BufferRegion::init` fills in the layout the backend
			  copies fastest, and bgfx repacks internally for any other layout.
			
			  Blit is performed on GPU, and it is ordered within the view, same as texture
			  blit. In views, all draw commands are executed after blit and compute commands.
			
			Attention: Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
			  `BGFX_BUFFER_DRAW_INDIRECT` flags.
			Attention: Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
			
			Params:
				id = View id.
				dst = Destination texture region.
				src = Source buffer region.
			*/
			{q{void}, q{blit}, q{ViewID id, ref const TextureRegion dst, ref const BufferRegion src}, ext: `C++`},
		];
		return ret;
	}()));
}

mixin(joinFnBinds((){
	FnBind[] ret = [
		/**
		* Pack vertex attribute into vertex stream format.
		Params:
			input = Value to be packed into vertex stream.
			inputNormalised = `true` if input value is already normalized.
			attr = Attribute to pack.
			layout = Vertex stream layout.
			data = Destination vertex stream where data will be packed.
			index = Vertex index that will be modified.
		*/
		{q{void}, q{vertexPack}, q{const(float)* input, bool inputNormalised, bgfx.impl.Attrib.Enum attr, ref const VertexLayout layout, void* data, uint index=0}, ext: `C++, "bgfx"`},
		
		/**
		* Unpack vertex attribute from vertex stream format.
		Params:
			output = Result of unpacking.
			attr = Attribute to unpack.
			layout = Vertex stream layout.
			data = Source vertex stream from where data will be unpacked.
			index = Vertex index that will be unpacked.
		*/
		{q{void}, q{vertexUnpack}, q{float* output, bgfx.impl.Attrib.Enum attr, ref const VertexLayout layout, const(void)* data, uint index=0}, ext: `C++, "bgfx"`},
		
		/**
		* Converts vertex stream data from one vertex stream format to another.
		Params:
			dstLayout = Destination vertex stream layout.
			dstData = Destination vertex stream.
			srcLayout = Source vertex stream layout.
			srcData = Source vertex stream data.
			num = Number of vertices to convert from source to destination.
		*/
		{q{void}, q{vertexConvert}, q{ref const VertexLayout dstLayout, void* dstData, ref const VertexLayout srcLayout, const(void)* srcData, uint num=1}, ext: `C++, "bgfx"`},
		
		/**
		* Convert index buffer for use with different primitive topologies.
		Params:
			conversion = Conversion type, see `TopologyConvert::Enum`.
			dst = Destination index buffer. If this argument is NULL
		function will return number of indices after conversion.
			dstSize = Destination index buffer in bytes. It must be
		large enough to contain output indices. If destination size is
		insufficient index buffer will be truncated.
			indices = Source indices.
			numIndices = Number of input indices.
			index32 = Set to `true` if input indices are 32-bit.
		*/
		{q{uint}, q{topologyConvert}, q{bgfx.impl.TopologyConvert.Enum conversion, void* dst, uint dstSize, const(void)* indices, uint numIndices, bool index32}, ext: `C++, "bgfx"`},
		
		/**
		* Sort indices.
		Params:
			sort = Sort order, see `TopologySort::Enum`.
			dst = Destination index buffer.
			dstSize = Destination index buffer in bytes. It must be
		large enough to contain output indices. If destination size is
		insufficient index buffer will be truncated.
			dir = Direction (vector must be normalized).
			pos = Position.
			vertices = Pointer to first vertex represented as
		float x, y, z. Must contain at least number of vertices
		referencende by index buffer.
			stride = Vertex stride.
			indices = Source indices.
			numIndices = Number of input indices.
			index32 = Set to `true` if input indices are 32-bit.
		*/
		{q{void}, q{topologySortTriList}, q{bgfx.impl.TopologySort.Enum sort, void* dst, uint dstSize, const(float)* dir, const(float)* pos, const(void)* vertices, uint stride, const(void)* indices, uint numIndices, bool index32}, ext: `C++, "bgfx"`},
		
		/**
		* Returns supported backend API renderers.
		Params:
			max = Maximum number of elements in _enum array.
			enum_ = Array where supported renderers will be written.
		*/
		{q{ubyte}, q{getSupportedRenderers}, q{ubyte max=0, bgfx.impl.RendererType.Enum* enum_=null}, ext: `C++, "bgfx"`},
		
		/**
		* Returns name of renderer.
		Params:
			type = Renderer backend type. See: `bgfx::RendererType`
		*/
		{q{const(char)*}, q{getRendererName}, q{bgfx.impl.RendererType.Enum type}, ext: `C++, "bgfx"`},
		
		/**
		* Initialize the bgfx library.
		Params:
			init = Initialization parameters. See: `bgfx::Init` for more info.
		*/
		{q{bool}, q{init}, q{ref const Init init}, ext: `C++, "bgfx"`},
		
		/**
		* Shutdown bgfx library.
		*/
		{q{void}, q{shutdown}, q{}, ext: `C++, "bgfx"`},
		
		/**
		* Reset graphic settings and back-buffer size.
		* 
		* Attention: This call doesn’t change the window size, it just resizes
		*   the back-buffer. Your windowing code controls the window size.
		* 
		Params:
			flags = See: `BGFX_RESET_*` for more info.
		  - `BGFX_RESET_NONE` - No reset flags.
		  - `BGFX_RESET_VSYNC` - Enable V-Sync.
		  - `BGFX_RESET_MAXANISOTROPY` - Turn on/off max anisotropy.
		  - `BGFX_RESET_CAPTURE` - Begin screen capture.
		  - `BGFX_RESET_FLUSH_AFTER_RENDER` - Flush rendering after submitting to GPU.
		  - `BGFX_RESET_FLIP_AFTER_RENDER` - This flag  specifies where flip
		    occurs. Default behaviour is that flip occurs before rendering new
		    frame. This flag only has effect when `BGFX_CONFIG_MULTITHREADED=0`.
		  - `BGFX_RESET_LOW_LATENCY_ON` - Enable low latency mode (NVIDIA Reflex).
		    Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
		  - `BGFX_RESET_LOW_LATENCY_BOOST` - Enable low latency mode, and keep GPU
		    clocks high even when GPU is mostly idle. Availability depends on:
		    `BGFX_CAPS_LOW_LATENCY`. Set either `BGFX_RESET_LOW_LATENCY_ON` or
		    `BGFX_RESET_LOW_LATENCY_BOOST`, not both.
		Per-surface settings are not here. `BGFX_SWAP_CHAIN_*` flags belong
		on `SwapChain::flags`, and are ignored if passed here.
			swapChain = Main window swap chain. When `NULL` the main window is left
		untouched and only the device and frame globals above are
		applied, which is what an application driving its own swap
		chains wants. Otherwise the main window takes on this
		description: resize it, change its format, or change its
		per-surface flags. Fields left neutral keep their current
		value. A new `nwh` moves the main window to another native
		window: the renderer recreates the main swap chain for it and
		keeps the device, context and every GPU resource. `ndt` must
		stay what `bgfx::init` received.
		Must be `NULL` when `bgfx::init` created no main window.
		*/
		{q{void}, q{reset}, q{uint flags=Reset.none, const(SwapChain)* swapChain=null}, ext: `C++, "bgfx"`},
		
		/**
		* Advance to next frame. This is the main frame-advancement call on the
		* API thread (the thread from which `bgfx::init` was called).
		* 
		* **Multithreaded renderer** (`BGFX_CONFIG_MULTITHREADED=1`, default):
		* This call waits for the render thread to finish processing the previous
		* frame, then swaps internal submit/render buffers, signals the render
		* thread to begin processing the new frame via `bgfx::renderFrame`, and
		* returns immediately. The render thread and API thread then run in
		* parallel: the API thread builds the next frame while the render thread
		* executes GPU commands for the current frame.
		* 
		* **Single-threaded renderer** (`BGFX_CONFIG_MULTITHREADED=0`, or when
		* `bgfx::renderFrame` and `bgfx::init` are called from the same thread):
		* This call swaps internal buffers and performs frame rendering inline
		* (internally calls `bgfx::renderFrame`), then returns.
		* 
		* Remarks:
		*   Must be called from the API thread (the thread that called
		*   `bgfx::init`). In multithreaded mode, this call synchronizes with
		*   `bgfx::renderFrame` running on the render thread via semaphores:
		*   `bgfx::frame` waits for the render thread to finish, then posts a
		*   signal that `bgfx::renderFrame` waits on to begin the next frame.
		*   See also: `bgfx::renderFrame`.
		* 
		Params:
			flags = Frame flags. See: `BGFX_FRAME_*` for more info.
		  - `BGFX_FRAME_NONE` - No frame flag.
		  - `BGFX_FRAME_DEBUG_CAPTURE` - Capture frame with graphics debugger.
		  - `BGFX_FRAME_DISCARD` - Discard all draw calls.
		  - `BGFX_FRAME_FLUSH` - Execute all rendering commands
		    without presenting the backbuffer.
		*/
		{q{uint}, q{frame}, q{ubyte flags=BGFX_FRAME_NONE}, ext: `C++, "bgfx"`},
		
		/**
		* Returns current renderer backend API type.
		* 
		* Remarks:
		*   Library must be initialized.
		* 
		*/
		{q{RendererType}, q{getRendererType}, q{}, ext: `C++, "bgfx"`},
		
		/**
		* Returns renderer capabilities.
		* 
		* Remarks:
		*   Library must be initialized.
		* 
		*/
		{q{const(Caps)*}, q{getCaps}, q{}, ext: `C++, "bgfx"`},
		
		/**
		* Returns performance counters.
		* 
		* Attention: Pointer returned is valid until `bgfx::frame` is called.
		* 
		*/
		{q{const(Stats)*}, q{getStats}, q{}, ext: `C++, "bgfx"`},
		
		/**
		* Make reference to data to pass to bgfx. Unlike `bgfx::alloc`, this call
		* doesn't allocate memory for data. It just copies the _data pointer. You
		* can pass `ReleaseFn` function pointer to release this memory after it's
		* consumed, otherwise you must make sure _data is available for at least 2
		* `bgfx::frame` calls. `ReleaseFn` function must be able to be called
		* from any thread.
		* 
		* Attention: Data passed must be available for at least 2 `bgfx::frame` calls.
		* 
		Params:
			data = Pointer to data.
			size = Size of data.
			releaseFn = Callback function to release memory after use.
			userData = User data to be passed to callback function.
		*/
		{q{const(Memory)*}, q{makeRef}, q{const(void)* data, uint size, ReleaseFn releaseFn=null, void* userData=null}, ext: `C++, "bgfx"`},
		
		/**
		* Set debug flags.
		Params:
			debug_ = Available flags:
		  - `BGFX_DEBUG_IFH` - Infinitely fast hardware. When this flag is set
		    all rendering calls will be skipped. This is useful when profiling
		    to quickly assess potential bottlenecks between CPU and GPU.
		  - `BGFX_DEBUG_PROFILER` - Enable profiler.
		  - `BGFX_DEBUG_STATS` - Display internal statistics.
		  - `BGFX_DEBUG_TEXT` - Display debug text.
		  - `BGFX_DEBUG_WIREFRAME` - Wireframe rendering. All rendering
		    primitives will be rendered as lines.
			handle = Frame buffer the debug text and statistics are drawn on.
		Invalid handle selects the window bgfx was initialized with.
			scale = Debug text scale factor. 0 is the same as 1.
		*/
		{q{void}, q{setDebug}, q{uint debug_, FrameBufferHandle handle=invalidHandle!FrameBufferHandle, ubyte scale=0}, ext: `C++, "bgfx"`},
		
		/**
		* Clear internal debug text buffer.
		Params:
			attr = Background color.
			small = Default 8x16 or 8x8 font.
		*/
		{q{void}, q{dbgTextClear}, q{ubyte attr=0, bool small=false}, ext: `C++, "bgfx"`},
		
		/**
		* Print formatted data to internal debug text character-buffer (VGA-compatible text mode).
		Params:
			x = Position x from the left corner of the window.
			y = Position y from the top corner of the window.
			attr = Color palette. Where top 4-bits represent index of background, and bottom
		4-bits represent foreground color from standard VGA text palette (ANSI escape codes).
			format = `printf` style format.
		*/
		{q{void}, q{dbgTextPrintf}, q{ushort x, ushort y, ubyte attr, const(char)* format, ...}, ext: `C++, "bgfx"`},
		
		/**
		* Print formatted data from variable argument list to internal debug text character-buffer (VGA-compatible text mode).
		Params:
			x = Position x from the left corner of the window.
			y = Position y from the top corner of the window.
			attr = Color palette. Where top 4-bits represent index of background, and bottom
		4-bits represent foreground color from standard VGA text palette (ANSI escape codes).
			format = `printf` style format.
			argList = Variable arguments list for format string.
		*/
		{q{void}, q{dbgTextPrintfVargs}, q{ushort x, ushort y, ubyte attr, const(char)* format, va_list argList}, ext: `C++, "bgfx"`},
		
		/**
		* Draw image into internal debug text buffer.
		Params:
			x = Position x from the left corner of the window.
			y = Position y from the top corner of the window.
			width = Image width.
			height = Image height.
			data = Raw image data (character/attribute raw encoding).
			pitch = Image pitch in bytes.
		*/
		{q{void}, q{dbgTextImage}, q{ushort x, ushort y, ushort width, ushort height, const(void)* data, ushort pitch}, ext: `C++, "bgfx"`},
		
		/**
		* Create static index buffer.
		Params:
			mem = Index buffer data.
			flags = Buffer creation flags.
		  - `BGFX_BUFFER_NONE` - No flags.
		  - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
		  - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
		      is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
		  - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
		  - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
		      data is passed. If this flag is not specified, and more data is passed on update, the buffer
		      will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
		      buffers.
		  - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
		      index buffers.
		*/
		{q{IndexBufferHandle}, q{createIndexBuffer}, q{const(Memory)* mem, ushort flags=Buffer.none}, ext: `C++, "bgfx"`},
		
		/**
		* Read back contents of buffer.
		* 
		* Remarks:
		*   Read back is asynchronous, and the result is available at the returned frame.
		*   A zero `size` reads the rest of the buffer. `rowPitch` and `slicePitch` are
		*   unused.
		* 
		*   Read back is intended for reading GPU written (compute, or draw indirect) buffers
		*   back to the CPU. It's not intended to be used in the main render loop, since it
		*   stalls the GPU.
		* 
		* Attention: Buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
		*   `BGFX_BUFFER_DRAW_INDIRECT` flags.
		* 
		Params:
			src = Source buffer region.
			data = Destination buffer.
		*/
		{q{uint}, q{read}, q{ref const BufferRegion src, void* data}, ext: `C++, "bgfx"`},
		
		/**
		* Set static index buffer debug name.
		Params:
			handle = Static index buffer handle.
			name = Static index buffer name.
			len = Static index buffer name length (if length is INT32_MAX, it's expected
		that _name is zero terminated string.
		*/
		{q{void}, q{setName}, q{IndexBufferHandle handle, const(char)* name, int len=int.max}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy static index buffer.
		Params:
			handle = Static index buffer handle.
		*/
		{q{void}, q{destroy}, q{IndexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create vertex layout. Vertex layouts are used to describe the format of vertex data.
		Params:
			layout = Vertex layout.
		*/
		{q{VertexLayoutHandle}, q{createVertexLayout}, q{ref const VertexLayout layout}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy vertex layout.
		Params:
			layoutHandle = Vertex layout handle.
		*/
		{q{void}, q{destroy}, q{VertexLayoutHandle layoutHandle}, ext: `C++, "bgfx"`},
		
		/**
		* Create static vertex buffer.
		Params:
			mem = Vertex buffer data.
			layout = Vertex layout.
			flags = Buffer creation flags.
		 - `BGFX_BUFFER_NONE` - No flags.
		 - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
		 - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
		     is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
		 - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
		 - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
		     data is passed. If this flag is not specified, and more data is passed on update, the buffer
		     will be trimmed to fit the existing buffer size. This flag has effect only on dynamic buffers.
		 - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on index buffers.
		*/
		{q{VertexBufferHandle}, q{createVertexBuffer}, q{const(Memory)* mem, ref const VertexLayout layout, ushort flags=Buffer.none}, ext: `C++, "bgfx"`},
		
		/**
		* Set static vertex buffer debug name.
		Params:
			handle = Static vertex buffer handle.
			name = Static vertex buffer name.
			len = Static vertex buffer name length (if length is INT32_MAX, it's expected
		that _name is zero terminated string.
		*/
		{q{void}, q{setName}, q{VertexBufferHandle handle, const(char)* name, int len=int.max}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy static vertex buffer.
		Params:
			handle = Static vertex buffer handle.
		*/
		{q{void}, q{destroy}, q{VertexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create empty dynamic index buffer.
		Params:
			num = Number of indices.
			flags = Buffer creation flags.
		  - `BGFX_BUFFER_NONE` - No flags.
		  - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
		  - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
		      is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
		  - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
		  - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
		      data is passed. If this flag is not specified, and more data is passed on update, the buffer
		      will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
		      buffers.
		  - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
		      index buffers.
		*/
		{q{DynamicIndexBufferHandle}, q{createDynamicIndexBuffer}, q{uint num, ushort flags=Buffer.none}, ext: `C++, "bgfx"`},
		
		/**
		* Create a dynamic index buffer and initialize it.
		Params:
			mem = Index buffer data.
			flags = Buffer creation flags.
		  - `BGFX_BUFFER_NONE` - No flags.
		  - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
		  - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
		      is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
		  - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
		  - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
		      data is passed. If this flag is not specified, and more data is passed on update, the buffer
		      will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
		      buffers.
		  - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
		      index buffers.
		*/
		{q{DynamicIndexBufferHandle}, q{createDynamicIndexBuffer}, q{const(Memory)* mem, ushort flags=Buffer.none}, ext: `C++, "bgfx"`},
		
		/**
		* Update dynamic index buffer.
		Params:
			handle = Dynamic index buffer handle.
			startIndex = Start index.
			mem = Index buffer data.
		*/
		{q{void}, q{update}, q{DynamicIndexBufferHandle handle, uint startIndex, const(Memory)* mem}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy dynamic index buffer.
		Params:
			handle = Dynamic index buffer handle.
		*/
		{q{void}, q{destroy}, q{DynamicIndexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create empty dynamic vertex buffer.
		Params:
			num = Number of vertices.
			layout = Vertex layout.
			flags = Buffer creation flags.
		  - `BGFX_BUFFER_NONE` - No flags.
		  - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
		  - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
		      is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
		  - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
		  - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
		      data is passed. If this flag is not specified, and more data is passed on update, the buffer
		      will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
		      buffers.
		  - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
		      index buffers.
		*/
		{q{DynamicVertexBufferHandle}, q{createDynamicVertexBuffer}, q{uint num, ref const VertexLayout layout, ushort flags=Buffer.none}, ext: `C++, "bgfx"`},
		
		/**
		* Create dynamic vertex buffer and initialize it.
		Params:
			mem = Vertex buffer data.
			layout = Vertex layout.
			flags = Buffer creation flags.
		  - `BGFX_BUFFER_NONE` - No flags.
		  - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.
		  - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer
		      is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.
		  - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.
		  - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of
		      data is passed. If this flag is not specified, and more data is passed on update, the buffer
		      will be trimmed to fit the existing buffer size. This flag has effect only on dynamic
		      buffers.
		  - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on
		      index buffers.
		*/
		{q{DynamicVertexBufferHandle}, q{createDynamicVertexBuffer}, q{const(Memory)* mem, ref const VertexLayout layout, ushort flags=Buffer.none}, ext: `C++, "bgfx"`},
		
		/**
		* Update dynamic vertex buffer.
		Params:
			handle = Dynamic vertex buffer handle.
			startVertex = Start vertex.
			mem = Vertex buffer data.
		*/
		{q{void}, q{update}, q{DynamicVertexBufferHandle handle, uint startVertex, const(Memory)* mem}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy dynamic vertex buffer.
		Params:
			handle = Dynamic vertex buffer handle.
		*/
		{q{void}, q{destroy}, q{DynamicVertexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Returns number of requested or maximum available indices.
		Params:
			num = Number of required indices.
			index32 = Set to `true` if input indices will be 32-bit.
		*/
		{q{uint}, q{getAvailTransientIndexBuffer}, q{uint num, bool index32=false}, ext: `C++, "bgfx"`},
		
		/**
		* Returns number of requested or maximum available vertices.
		Params:
			num = Number of required vertices.
			layout = Vertex layout.
		*/
		{q{uint}, q{getAvailTransientVertexBuffer}, q{uint num, ref const VertexLayout layout}, ext: `C++, "bgfx"`},
		
		/**
		* Returns number of requested or maximum available instance buffer slots.
		Params:
			num = Number of required instances.
			stride = Stride per instance.
		*/
		{q{uint}, q{getAvailInstanceDataBuffer}, q{uint num, ushort stride}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate transient index buffer.
		* 
		Params:
			tib = TransientIndexBuffer structure will be filled, and will be valid
		for the duration of frame, and can be reused for multiple draw
		calls.
			num = Number of indices to allocate.
			index32 = Set to `true` if input indices will be 32-bit.
		*/
		{q{void}, q{allocTransientIndexBuffer}, q{TransientIndexBuffer* tib, uint num, bool index32=false}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate transient vertex buffer.
		Params:
			tvb = TransientVertexBuffer structure will be filled, and will be valid
		for the duration of frame, and can be reused for multiple draw
		calls.
			num = Number of vertices to allocate.
			layout = Vertex layout.
		*/
		{q{void}, q{allocTransientVertexBuffer}, q{TransientVertexBuffer* tvb, uint num, ref const VertexLayout layout}, ext: `C++, "bgfx"`},
		
		/**
		* Check for required space and allocate transient vertex and index
		* buffers. If both space requirements are satisfied function returns
		* true.
		* 
		Params:
			tvb = TransientVertexBuffer structure will be filled, and will be valid
		for the duration of frame, and can be reused for multiple draw
		calls.
			layout = Vertex layout.
			numVertices = Number of vertices to allocate.
			tib = TransientIndexBuffer structure will be filled, and will be valid
		for the duration of frame, and can be reused for multiple draw
		calls.
			numIndices = Number of indices to allocate.
			index32 = Set to `true` if input indices will be 32-bit.
		*/
		{q{bool}, q{allocTransientBuffers}, q{TransientVertexBuffer* tvb, ref const VertexLayout layout, uint numVertices, TransientIndexBuffer* tib, uint numIndices, bool index32=false}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate instance data buffer.
		Params:
			idb = InstanceDataBuffer structure will be filled, and will be valid
		for duration of frame, and can be reused for multiple draw
		calls.
			num = Number of instances.
			stride = Instance stride. Must be multiple of 16.
		*/
		{q{void}, q{allocInstanceDataBuffer}, q{InstanceDataBuffer* idb, uint num, ushort stride}, ext: `C++, "bgfx"`},
		
		/**
		* Create draw indirect buffer.
		Params:
			num = Number of indirect calls.
		*/
		{q{IndirectBufferHandle}, q{createIndirectBuffer}, q{uint num}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy draw indirect buffer.
		Params:
			handle = Indirect buffer handle.
		*/
		{q{void}, q{destroy}, q{IndirectBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create shader from memory buffer.
		* 
		* Remarks:
		*   Shader binary is obtained by compiling shader offline with shaderc command line tool.
		* 
		Params:
			mem = Shader binary.
		*/
		{q{ShaderHandle}, q{createShader}, q{const(Memory)* mem}, ext: `C++, "bgfx"`},
		
		/**
		* Returns the number of uniforms and uniform handles used inside a shader.
		* 
		* Remarks:
		*   Only non-predefined uniforms are returned.
		* 
		Params:
			handle = Shader handle.
			uniforms = UniformHandle array where data will be stored.
			max = Maximum capacity of array.
		*/
		{q{ushort}, q{getShaderUniforms}, q{ShaderHandle handle, UniformHandle* uniforms=null, ushort max=0}, ext: `C++, "bgfx"`},
		
		/**
		* Set shader debug name.
		Params:
			handle = Shader handle.
			name = Shader name.
			len = Shader name length (if length is INT32_MAX, it's expected
		that _name is zero terminated string).
		*/
		{q{void}, q{setName}, q{ShaderHandle handle, const(char)* name, int len=int.max}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy shader.
		* 
		* Remarks: Once a shader program is created with _handle,
		*   it is safe to destroy that shader.
		* 
		Params:
			handle = Shader handle.
		*/
		{q{void}, q{destroy}, q{ShaderHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create program with vertex and fragment shaders.
		Params:
			vsh = Vertex shader.
			fsh = Fragment shader.
			destroyShaders = If true, shaders will be destroyed when program is destroyed.
		*/
		{q{ProgramHandle}, q{createProgram}, q{ShaderHandle vsh, ShaderHandle fsh, bool destroyShaders=false}, ext: `C++, "bgfx"`},
		
		/**
		* Create program with compute shader.
		Params:
			csh = Compute shader.
			destroyShaders = If true, shaders will be destroyed when program is destroyed.
		*/
		{q{ProgramHandle}, q{createProgram}, q{ShaderHandle csh, bool destroyShaders=false}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy program.
		Params:
			handle = Program handle.
		*/
		{q{void}, q{destroy}, q{ProgramHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Validate texture parameters.
		Params:
			depth = Depth dimension of volume texture.
			cubeMap = Indicates that texture contains cubemap.
			numLayers = Number of layers in texture array.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture flags. See `BGFX_TEXTURE_*`.
		*/
		{q{bool}, q{isTextureValid}, q{ushort depth, bool cubeMap, ushort numLayers, bgfx.impl.TextureFormat.Enum format, c_uint64 flags}, ext: `C++, "bgfx"`},
		
		/**
		* Validate video codec parameters. Use to check whether the requested
		* combination of codec / bit depth / chroma / dimensions / DPB layout can
		* be hardware decoded on the current device. Coarse capability discovery
		* is `Caps::supported & BGFX_CAPS_VIDEO_DECODE` and `Caps::codecs[]`.
		Params:
			codec = Video codec. See: `VideoCodec::Enum`.
			chroma = Chroma subsampling. 0 = 4:2:0, 2 = 4:2:2, 4 = 4:4:4.
			bitDepth = Bit depth per component. 8, 10 or 12.
			codedWidth = Coded picture width (macroblock / CTU / superblock aligned).
			codedHeight = Coded picture height.
			maxDpbSlots = Maximum decoded picture buffer slot count.
			maxActiveReferences = Maximum number of reference frames active at once.
		*/
		{q{bool}, q{isVideoCodecValid}, q{bgfx.impl.VideoCodec.Enum codec, ubyte chroma, ubyte bitDepth, ushort codedWidth, ushort codedHeight, ubyte maxDpbSlots, ubyte maxActiveReferences}, ext: `C++, "bgfx"`},
		
		/**
		* Validate frame buffer parameters.
		Params:
			num = Number of attachments.
			attachment = Attachment texture info. See: `bgfx::Attachment`.
		*/
		{q{bool}, q{isFrameBufferValid}, q{ubyte num, const(Attachment)* attachment}, ext: `C++, "bgfx"`},
		
		/**
		* Calculate amount of memory required for texture.
		Params:
			info = Resulting texture info structure. See: `TextureInfo`.
			width = Width.
			height = Height.
			depth = Depth dimension of volume texture.
			cubeMap = Indicates that texture contains cubemap.
			hasMIPs = Indicates that texture contains full mip-map chain.
			numLayers = Number of layers in texture array.
			format = Texture format. See: `TextureFormat::Enum`.
		*/
		{q{void}, q{calcTextureSize}, q{ref TextureInfo info, ushort width, ushort height, ushort depth, bool cubeMap, bool hasMIPs, ushort numLayers, bgfx.impl.TextureFormat.Enum format}, ext: `C++, "bgfx"`},
		
		/**
		* Create texture from memory buffer.
		Params:
			mem = DDS, KTX or PVR texture binary data.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. Default texture sampling mode is linear, and wrap mode is repeat.
		- `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		  mode.
		- `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		  sampling.
			skip = Skip top level mips when parsing texture.
			info = When non-`NULL` is specified it returns parsed texture information.
		*/
		{q{TextureHandle}, q{createTexture}, q{const(Memory)* mem, c_uint64 flags=Texture.none|Sampler.none, ubyte skip=0, TextureInfo* info=null}, ext: `C++, "bgfx"`},
		
		/**
		* Create 2D texture.
		Params:
			width = Width.
			height = Height.
			hasMIPs = Indicates that texture contains full mip-map chain.
		Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
			numLayers = Number of layers in texture array.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. Default texture sampling mode is linear, and wrap mode is repeat.
		- `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		  mode.
		- `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		  sampling.
			mem = Texture data. If `_mem` is non-NULL, created texture will be immutable. If
		`_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than
		1, expected memory layout is texture and all mips together for each array element.
			external = Native API pointer to texture.
		*/
		{q{TextureHandle}, q{createTexture2D}, q{ushort width, ushort height, bool hasMIPs, ushort numLayers, bgfx.impl.TextureFormat.Enum format, c_uint64 flags=Texture.none|Sampler.none, const(Memory)* mem=null, c_uint64 external=0}, ext: `C++, "bgfx"`},
		
		/**
		* Create texture with size based on back-buffer ratio. Texture will maintain ratio
		* if back buffer resolution changes.
		Params:
			ratio = Texture size in respect to back-buffer size. See: `BackbufferRatio::Enum`.
			hasMIPs = Indicates that texture contains full mip-map chain.
		Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
			numLayers = Number of layers in texture array.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. Default texture sampling mode is linear, and wrap mode is repeat.
		- `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		  mode.
		- `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		  sampling.
		*/
		{q{TextureHandle}, q{createTexture2D}, q{bgfx.impl.BackbufferRatio.Enum ratio, bool hasMIPs, ushort numLayers, bgfx.impl.TextureFormat.Enum format, c_uint64 flags=Texture.none|Sampler.none}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate transient 2D texture. It's valid until `bgfx::frame` is called, and freed by
		* bgfx (never destroyed). Its content is undefined: the frame's first use must write all
		* of it (clear, blit, compute write).
		Params:
			width = Width.
			height = Height.
			hasMIPs = Indicates that texture contains full mip-map chain.
			numLayers = Number of layers in texture array.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST`
		is required, `BGFX_TEXTURE_READ_BACK` is not allowed.
		*/
		{q{TextureHandle}, q{allocTransientTexture2D}, q{ushort width, ushort height, bool hasMIPs, ushort numLayers, bgfx.impl.TextureFormat.Enum format, c_uint64 flags}, ext: `C++, "bgfx"`},
		
		/**
		* Create 3D texture.
		Params:
			width = Width.
			height = Height.
			depth = Depth.
			hasMIPs = Indicates that texture contains full mip-map chain.
		Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. Default texture sampling mode is linear, and wrap mode is repeat.
		- `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		  mode.
		- `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		  sampling.
			mem = Texture data. If `_mem` is non-NULL, created texture will be immutable. If
		`_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than
		1, expected memory layout is texture and all mips together for each array element.
			external = Native API pointer to texture.
		*/
		{q{TextureHandle}, q{createTexture3D}, q{ushort width, ushort height, ushort depth, bool hasMIPs, bgfx.impl.TextureFormat.Enum format, c_uint64 flags=Texture.none|Sampler.none, const(Memory)* mem=null, c_uint64 external=0}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate transient 3D texture. It's valid until `bgfx::frame` is called, and freed by
		* bgfx (never destroyed). Its content is undefined: the frame's first use must write all
		* of it (clear, blit, compute write).
		Params:
			width = Width.
			height = Height.
			depth = Depth.
			hasMIPs = Indicates that texture contains full mip-map chain.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST`
		is required, `BGFX_TEXTURE_READ_BACK` is not allowed.
		*/
		{q{TextureHandle}, q{allocTransientTexture3D}, q{ushort width, ushort height, ushort depth, bool hasMIPs, bgfx.impl.TextureFormat.Enum format, c_uint64 flags}, ext: `C++, "bgfx"`},
		
		/**
		* Create Cube texture.
		Params:
			size = Cube side size.
			hasMIPs = Indicates that texture contains full mip-map chain.
		Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.
			numLayers = Number of layers in texture array.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. Default texture sampling mode is linear, and wrap mode is repeat.
		- `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		  mode.
		- `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		  sampling.
			mem = Texture data. If `_mem` is non-NULL, created texture will be immutable. If
		`_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than
			external = Native API pointer to texture.
		*/
		{q{TextureHandle}, q{createTextureCube}, q{ushort size, bool hasMIPs, ushort numLayers, bgfx.impl.TextureFormat.Enum format, c_uint64 flags=Texture.none|Sampler.none, const(Memory)* mem=null, c_uint64 external=0}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate transient cube texture. It's valid until `bgfx::frame` is called, and freed by
		* bgfx (never destroyed). Its content is undefined: the frame's first use must write all
		* of it (clear, blit, compute write).
		Params:
			size = Cube side size.
			hasMIPs = Indicates that texture contains full mip-map chain.
			numLayers = Number of layers in texture array.
			format = Texture format. See: `TextureFormat::Enum`.
			flags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST`
		is required, `BGFX_TEXTURE_READ_BACK` is not allowed.
		*/
		{q{TextureHandle}, q{allocTransientTextureCube}, q{ushort size, bool hasMIPs, ushort numLayers, bgfx.impl.TextureFormat.Enum format, c_uint64 flags}, ext: `C++, "bgfx"`},
		
		/**
		* Update 2D texture.
		* 
		* Attention: It's valid to update only mutable texture. See `bgfx::createTexture2D` for more info.
		* 
		Params:
			handle = Texture handle.
			layer = Layer in texture array.
			mip = Mip level.
			x = X offset in texture.
			y = Y offset in texture.
			width = Width of texture block.
			height = Height of texture block.
			mem = Texture update data.
			pitch = Pitch of input image (bytes). When _pitch is set to
		UINT16_MAX, it will be calculated internally based on _width.
		*/
		{q{void}, q{updateTexture2D}, q{TextureHandle handle, ushort layer, ubyte mip, ushort x, ushort y, ushort width, ushort height, const(Memory)* mem, ushort pitch=ushort.max}, ext: `C++, "bgfx"`},
		
		/**
		* Update 3D texture.
		* 
		* Attention: It's valid to update only mutable texture. See `bgfx::createTexture3D` for more info.
		* 
		Params:
			handle = Texture handle.
			mip = Mip level.
			x = X offset in texture.
			y = Y offset in texture.
			z = Z offset in texture.
			width = Width of texture block.
			height = Height of texture block.
			depth = Depth of texture block.
			mem = Texture update data.
		*/
		{q{void}, q{updateTexture3D}, q{TextureHandle handle, ubyte mip, ushort x, ushort y, ushort z, ushort width, ushort height, ushort depth, const(Memory)* mem}, ext: `C++, "bgfx"`},
		
		/**
		* Update Cube texture.
		* 
		* Attention: It's valid to update only mutable texture. See `bgfx::createTextureCube` for more info.
		* 
		Params:
			handle = Texture handle.
			layer = Layer in texture array.
			side = Cubemap side `BGFX_CUBE_MAP_<POSITIVE or NEGATIVE>_<X, Y or Z>`,
		  where 0 is +X, 1 is -X, 2 is +Y, 3 is -Y, 4 is +Z, and 5 is -Z.
		                 +----------+
		                 |-z       2|
		                 | ^  +y    |
		                 | |        |    Unfolded cube:
		                 | +---->+x |
		      +----------+----------+----------+----------+
		      |+y       1|+y       4|+y       0|+y       5|
		      | ^  -x    | ^  +z    | ^  +x    | ^  -z    |
		      | |        | |        | |        | |        |
		      | +---->+z | +---->+x | +---->-z | +---->-x |
		      +----------+----------+----------+----------+
		                 |+z       3|
		                 | ^  -y    |
		                 | |        |
		                 | +---->+x |
		                 +----------+
			mip = Mip level.
			x = X offset in texture.
			y = Y offset in texture.
			width = Width of texture block.
			height = Height of texture block.
			mem = Texture update data.
			pitch = Pitch of input image (bytes). When _pitch is set to
		UINT16_MAX, it will be calculated internally based on _width.
		*/
		{q{void}, q{updateTextureCube}, q{TextureHandle handle, ushort layer, ubyte side, ubyte mip, ushort x, ushort y, ushort width, ushort height, const(Memory)* mem, ushort pitch=ushort.max}, ext: `C++, "bgfx"`},
		
		/**
		* Clear a texture subresource range to zero.
		* 
		Params:
			handle = Texture handle.
			mip = First mip level.
			numMIPs = Number of mip levels.
			layer = First array layer (or 3D depth slice base).
			numLayers = Number of layers.
		*/
		{q{void}, q{clear}, q{TextureHandle handle, ubyte mip=0, ubyte numMIPs=ubyte.max, ushort layer=0, ushort numLayers=ushort.max}, ext: `C++, "bgfx"`},
		
		/**
		* Read back texture content.
		* 
		* Remarks:
		*   Read back is asynchronous, and the result is available at the returned frame.
		*   `TextureRegion::z` selects cube face, 3D slice, or array layer. The region must
		*   cover the whole mip.
		* 
		*   Read back is not intended to be used in the main render loop, since it stalls
		*   the GPU.
		* 
		* Attention: Texture must be created with `BGFX_TEXTURE_READ_BACK` flag.
		*            It's a texture for CPU readback, and can't be a GPU resource
		*            at the same time. See `examples/30-picking`.
		* 
		Params:
			src = Source texture region.
			data = Destination buffer.
		*/
		{q{uint}, q{read}, q{ref const TextureRegion src, void* data}, ext: `C++, "bgfx"`},
		
		/**
		* Set texture debug name.
		Params:
			handle = Texture handle.
			name = Texture name.
			len = Texture name length (if length is INT32_MAX, it's expected
		that _name is zero terminated string.
		*/
		{q{void}, q{setName}, q{TextureHandle handle, const(char)* name, int len=int.max}, ext: `C++, "bgfx"`},
		
		/**
		* Returns texture direct access pointer.
		* 
		* Attention: Availability depends on: `BGFX_CAPS_TEXTURE_DIRECT_ACCESS`. This feature
		*   is available on GPUs that have unified memory architecture (UMA) support.
		* 
		Params:
			handle = Texture handle.
		*/
		{q{void*}, q{getDirectAccessPtr}, q{TextureHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy texture.
		Params:
			handle = Texture handle.
		*/
		{q{void}, q{destroy}, q{TextureHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create frame buffer (simple).
		Params:
			width = Texture width.
			height = Texture height.
			format = Texture format. See: `TextureFormat::Enum`.
			textureFlags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. Default texture sampling mode is linear, and wrap mode is repeat.
		- `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		  mode.
		- `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		  sampling.
		*/
		{q{FrameBufferHandle}, q{createFrameBuffer}, q{ushort width, ushort height, bgfx.impl.TextureFormat.Enum format, c_uint64 textureFlags=SamplerU.clamp|SamplerV.clamp}, ext: `C++, "bgfx"`},
		
		/**
		* Create frame buffer with size based on back-buffer ratio. Frame buffer will maintain ratio
		* if back buffer resolution changes.
		Params:
			ratio = Frame buffer size in respect to back-buffer size. See:
		`BackbufferRatio::Enum`.
			format = Texture format. See: `TextureFormat::Enum`.
			textureFlags = Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`)
		flags. Default texture sampling mode is linear, and wrap mode is repeat.
		- `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		  mode.
		- `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		  sampling.
		*/
		{q{FrameBufferHandle}, q{createFrameBuffer}, q{bgfx.impl.BackbufferRatio.Enum ratio, bgfx.impl.TextureFormat.Enum format, c_uint64 textureFlags=SamplerU.clamp|SamplerV.clamp}, ext: `C++, "bgfx"`},
		
		/**
		* Create MRT frame buffer from texture handles (simple).
		Params:
			num = Number of texture handles.
			handles = Texture attachments.
			destroyTexture = If true, textures will be destroyed when
		frame buffer is destroyed.
		*/
		{q{FrameBufferHandle}, q{createFrameBuffer}, q{ubyte num, const(TextureHandle)* handles, bool destroyTexture=false}, ext: `C++, "bgfx"`},
		
		/**
		* Create MRT frame buffer from texture handles with specific layer and
		* mip level.
		Params:
			num = Number of attachments.
			attachment = Attachment texture info. See: `bgfx::Attachment`.
			destroyTexture = If true, textures will be destroyed when
		frame buffer is destroyed.
		*/
		{q{FrameBufferHandle}, q{createFrameBuffer}, q{ubyte num, const(Attachment)* attachment, bool destroyTexture=false}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate transient MRT frame buffer from texture handles (simple). It's valid until
		* `bgfx::frame` is called, and freed by bgfx (never destroyed). Attachments can be
		* transient textures (`bgfx::allocTransientTexture2D`) allocated this frame, or textures;
		* textures are never destroyed with it.
		Params:
			num = Number of texture handles.
			handles = Texture attachments.
		*/
		{q{FrameBufferHandle}, q{allocTransientFrameBuffer}, q{ubyte num, const(TextureHandle)* handles}, ext: `C++, "bgfx"`},
		
		/**
		* Allocate transient MRT frame buffer from texture handles with specific layer and mip
		* level. It's valid until `bgfx::frame` is called, and freed by bgfx (never destroyed).
		* Attachments can be transient textures (`bgfx::allocTransientTexture2D`) allocated this
		* frame, or textures; textures are never destroyed with it.
		Params:
			num = Number of attachments.
			attachment = Attachment texture info. See: `bgfx::Attachment`.
		*/
		{q{FrameBufferHandle}, q{allocTransientFrameBuffer}, q{ubyte num, const(Attachment)* attachment}, ext: `C++, "bgfx"`},
		
		/**
		* Create a frame buffer for a window, from a full swap chain description.
		* 
		* Remarks:
		*   Frame buffer cannot be used for sampling.
		* 
		* Attention: Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
		* 
		Params:
			desc = Swap chain description. See: `bgfx::SwapChain`.
		*/
		{q{FrameBufferHandle}, q{createFrameBuffer}, q{ref const SwapChain desc}, ext: `C++, "bgfx"`},
		
		/**
		* Change a swap chain's size, format or per-surface flags, in place.
		* 
		* The frame buffer handle stays valid, so nothing that refers to it has to be
		* rebuilt. Pass `BGFX_INVALID_HANDLE` to address the window bgfx was
		* initialized with.
		* 
		* Attention: Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
		* 
		Params:
			handle = Window frame buffer handle. The window bgfx was initialized
		with is not addressed here; it is `bgfx::reset`'s swap chain.
			desc = Swap chain description. See: `bgfx::SwapChain`.
		*/
		{q{void}, q{updateSwapChain}, q{FrameBufferHandle handle, ref const SwapChain desc}, ext: `C++, "bgfx"`},
		
		/**
		* Set frame buffer debug name.
		Params:
			handle = Frame buffer handle.
			name = Frame buffer name.
			len = Frame buffer name length (if length is INT32_MAX, it's expected
		that _name is zero terminated string.
		*/
		{q{void}, q{setName}, q{FrameBufferHandle handle, const(char)* name, int len=int.max}, ext: `C++, "bgfx"`},
		
		/**
		* Obtain texture handle of frame buffer attachment.
		Params:
			handle = Frame buffer handle.
		*/
		{q{TextureHandle}, q{getTexture}, q{FrameBufferHandle handle, ubyte attachment=0}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy frame buffer.
		Params:
			handle = Frame buffer handle.
		*/
		{q{void}, q{destroy}, q{FrameBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create shader uniform parameter.
		* 
		* Remarks:
		*   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
		*      multiple times with the same uniform name. The library will always
		*      return the same handle, but the handle reference count will be
		*      incremented. This means that the same number of `bgfx::destroyUniform`
		*      must be called to properly destroy the uniform.
		* 
		*   2. Predefined uniforms (declared in `bgfx_shader.sh`):
		*      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
		*        view, in pixels.
		*      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
		*        width and height
		*      - `u_view mat4` - view matrix
		*      - `u_invView mat4` - inverted view matrix
		*      - `u_proj mat4` - projection matrix
		*      - `u_invProj mat4` - inverted projection matrix
		*      - `u_viewProj mat4` - concatenated view projection matrix
		*      - `u_invViewProj mat4` - concatenated inverted view projection matrix
		*      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
		*      - `u_modelView mat4` - concatenated model view matrix, only first
		*        model matrix from array is used.
		*      - `u_invModelView mat4` - inverted concatenated model view matrix.
		*      - `u_modelViewProj mat4` - concatenated model view projection matrix.
		*      - `u_alphaRef float` - alpha reference value for alpha test.
		* 
		Params:
			name = Uniform name in shader.
			type = Type of uniform (See: `bgfx::UniformType`).
			num = Number of elements in array.
		*/
		{q{UniformHandle}, q{createUniform}, q{const(char)* name, bgfx.impl.UniformType.Enum type, ushort num=1}, ext: `C++, "bgfx"`},
		
		/**
		* Create shader uniform parameter.
		* 
		* Remarks:
		*   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
		*      multiple times with the same uniform name. The library will always
		*      return the same handle, but the handle reference count will be
		*      incremented. This means that the same number of `bgfx::destroyUniform`
		*      must be called to properly destroy the uniform.
		* 
		*   2. Predefined uniforms (declared in `bgfx_shader.sh`):
		*      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
		*        view, in pixels.
		*      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
		*        width and height
		*      - `u_view mat4` - view matrix
		*      - `u_invView mat4` - inverted view matrix
		*      - `u_proj mat4` - projection matrix
		*      - `u_invProj mat4` - inverted projection matrix
		*      - `u_viewProj mat4` - concatenated view projection matrix
		*      - `u_invViewProj mat4` - concatenated inverted view projection matrix
		*      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
		*      - `u_modelView mat4` - concatenated model view matrix, only first
		*        model matrix from array is used.
		*      - `u_invModelView mat4` - inverted concatenated model view matrix.
		*      - `u_modelViewProj mat4` - concatenated model view projection matrix.
		*      - `u_alphaRef float` - alpha reference value for alpha test.
		* 
		Params:
			name = Uniform name in shader.
			freq = Uniform change frequency (See: `bgfx::UniformFreq`).
			type = Type of uniform (See: `bgfx::UniformType`).
			num = Number of elements in array.
		*/
		{q{UniformHandle}, q{createUniform}, q{const(char)* name, bgfx.impl.UniformFreq.Enum freq, bgfx.impl.UniformType.Enum type, ushort num=1}, ext: `C++, "bgfx"`},
		
		/**
		* Retrieve uniform info.
		Params:
			handle = Handle to uniform object.
			info = Uniform info.
		*/
		{q{void}, q{getUniformInfo}, q{UniformHandle handle, ref UniformInfo info}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy shader uniform parameter.
		Params:
			handle = Handle to uniform object.
		*/
		{q{void}, q{destroy}, q{UniformHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Create occlusion query. Occlusion queries allow the GPU to determine
		* if any pixels passed the depth test.
		*/
		{q{OcclusionQueryHandle}, q{createOcclusionQuery}, q{}, ext: `C++, "bgfx"`},
		
		/**
		* Retrieve occlusion query result from previous frame.
		Params:
			handle = Handle to occlusion query object.
			result = Number of pixels that passed test. This argument
		can be `NULL` if result of occlusion query is not needed.
		*/
		{q{OcclusionQueryResult}, q{getResult}, q{OcclusionQueryHandle handle, int* result=null}, ext: `C++, "bgfx"`},
		
		/**
		* Destroy occlusion query.
		Params:
			handle = Handle to occlusion query object.
		*/
		{q{void}, q{destroy}, q{OcclusionQueryHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Set palette color value.
		Params:
			index = Index into palette.
			rgba = RGBA floating point values.
		*/
		{q{void}, q{setPaletteColor}, q{ubyte index, const(float)* rgba}, ext: `C++, "bgfx"`},
		
		/**
		* Set palette color value.
		Params:
			index = Index into palette.
			r = Red value (RGBA floating point values)
			g = Green value (RGBA floating point values)
			b = Blue value (RGBA floating point values)
			a = Alpha value (RGBA floating point values)
		*/
		{q{void}, q{setPaletteColor}, q{ubyte index, float r, float g, float b, float a}, ext: `C++, "bgfx"`},
		
		/**
		* Set palette color value.
		Params:
			index = Index into palette.
			rgba = Packed 32-bit RGBA value.
		*/
		{q{void}, q{setPaletteColor}, q{ubyte index, uint rgba}, ext: `C++, "bgfx"`},
		
		/**
		* Set view name.
		* 
		* Remarks:
		*   This is debug only feature.
		* 
		*   In graphics debugger view name will appear as:
		* 
		*       "nnnnc <view name>"
		*        ^   ^ ^
		*        |   +--- compute (C)
		*        +------- view id
		* 
		Params:
			id = View id.
			name = View name.
			len = View name length (if length is INT32_MAX, it's expected
		that _name is zero terminated string.
		*/
		{q{void}, q{setViewName}, q{ViewID id, const(char)* name, int len=int.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set view rectangle. Draw primitive outside view will be clipped.
		Params:
			id = View id.
			x = Position x from the left corner of the window. Can be
		negative to place view origin outside of the window.
			y = Position y from the top corner of the window. Can be
		negative to place view origin outside of the window.
			width = Width of view port region.
			height = Height of view port region.
			minDepth = Viewport minimum depth (maps clip-space z=0).
			maxDepth = Viewport maximum depth (maps clip-space z=1).
		*/
		{q{void}, q{setViewRect}, q{ViewID id, short x, short y, ushort width, ushort height, float minDepth=0.0f, float maxDepth=1.0f}, ext: `C++, "bgfx"`},
		
		/**
		* Set view rectangle. Draw primitive outside view will be clipped.
		Params:
			id = View id.
			x = Position x from the left corner of the window. Can be
		negative to place view origin outside of the window.
			y = Position y from the top corner of the window. Can be
		negative to place view origin outside of the window.
			ratio = Width and height will be set in respect to back-buffer size.
		See: `BackbufferRatio::Enum`.
		*/
		{q{void}, q{setViewRect}, q{ViewID id, short x, short y, bgfx.impl.BackbufferRatio.Enum ratio}, ext: `C++, "bgfx"`},
		
		/**
		* Set view scissor. Draw primitive outside view will be clipped. When
		* _x, _y, _width and _height are set to 0, scissor will be disabled.
		Params:
			id = View id.
			x = Position x from the left corner of the window.
			y = Position y from the top corner of the window.
			width = Width of view scissor region.
			height = Height of view scissor region.
		*/
		{q{void}, q{setViewScissor}, q{ViewID id, ushort x=0, ushort y=0, ushort width=0, ushort height=0}, ext: `C++, "bgfx"`},
		
		/**
		* Set view depth bias. Applies to all draws in the view unless overridden per-draw
		* with `bgfx::setDepthControl`.
		Params:
			id = View id.
			constant = Constant depth bias.
			slopeScale = Slope-scaled depth bias.
			clamp = Depth bias clamp.
		*/
		{q{void}, q{setViewDepthBias}, q{ViewID id, int constant=0, float slopeScale=0.0f, float clamp=0.0f}, ext: `C++, "bgfx"`},
		
		/**
		* Set view multisample coverage mask. Combined with the per-draw mask set by
		* `bgfx::setSampleMask`, so a draw can narrow the view's mask but not widen it.
		Params:
			id = View id.
			mask = Sample coverage mask.
		*/
		{q{void}, q{setViewSampleMask}, q{ViewID id, uint mask=uint.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set view clear flags.
		Params:
			id = View id.
			flags = Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear
		operation. See: `BGFX_CLEAR_*`.
			rgba = Color clear value.
			depth = Depth clear value.
			stencil = Stencil clear value.
		*/
		{q{void}, q{setViewClear}, q{ViewID id, ushort flags, uint rgba=0x000000ff, float depth=1.0f, ubyte stencil=0}, ext: `C++, "bgfx"`},
		
		/**
		* Set view clear flags with different clear color for each
		* frame buffer texture. `bgfx::setPaletteColor` must be used to set up a
		* clear color palette. Frame buffer attachment with palette index set to
		* `UINT8_MAX` is not cleared.
		Params:
			id = View id.
			flags = Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear
		operation. See: `BGFX_CLEAR_*`.
			depth = Depth clear value.
			stencil = Stencil clear value.
			c0 = Palette index for frame buffer attachment 0.
			c1 = Palette index for frame buffer attachment 1.
			c2 = Palette index for frame buffer attachment 2.
			c3 = Palette index for frame buffer attachment 3.
			c4 = Palette index for frame buffer attachment 4.
			c5 = Palette index for frame buffer attachment 5.
			c6 = Palette index for frame buffer attachment 6.
			c7 = Palette index for frame buffer attachment 7.
		*/
		{q{void}, q{setViewClear}, q{ViewID id, ushort flags, float depth, ubyte stencil, ubyte c0=ubyte.max, ubyte c1=ubyte.max, ubyte c2=ubyte.max, ubyte c3=ubyte.max, ubyte c4=ubyte.max, ubyte c5=ubyte.max, ubyte c6=ubyte.max, ubyte c7=ubyte.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set view sorting mode.
		* 
		* Remarks:
		*   View mode must be set prior calling `bgfx::submit` for the view.
		* 
		Params:
			id = View id.
			mode = View sort mode. See `ViewMode::Enum`.
		*/
		{q{void}, q{setViewMode}, q{ViewID id, bgfx.impl.ViewMode.Enum mode=ViewMode.default_}, ext: `C++, "bgfx"`},
		
		/**
		* Set view frame buffer.
		* 
		* Remarks:
		*   Not persistent after `bgfx::reset` call.
		* 
		Params:
			id = View id.
			handle = Frame buffer handle. Passing `BGFX_INVALID_HANDLE` as
		frame buffer handle will draw primitives from this view into
		default back buffer.
		*/
		{q{void}, q{setViewFrameBuffer}, q{ViewID id, FrameBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Set view's view matrix and projection matrix,
		* all draw primitives in this view will use these two matrices.
		Params:
			id = View id.
			view = View matrix.
			proj = Projection matrix.
		*/
		{q{void}, q{setViewTransform}, q{ViewID id, const(void)* view, const(void)* proj}, ext: `C++, "bgfx"`},
		
		/**
		* Post submit view reordering. A view in `_order` that currently renders
		* outside the remapped range swaps places with the view it displaces, so the
		* order stays a permutation of all view ids.
		Params:
			id = First view id.
			num = Number of views to remap.
			order = View remap id table. Passing `NULL` will reset view ids
		to default state.
		*/
		{q{void}, q{setViewOrder}, q{ViewID id=0, ushort num=ushort.max, const(ViewID)* order=null}, ext: `C++, "bgfx"`},
		
		/**
		* Set view shading rate.
		* 
		* Attention: Availability depends on: `BGFX_CAPS_VARIABLE_RATE_SHADING`.
		* 
		Params:
			id = View id.
			shadingRate = Shading rate.
		*/
		{q{void}, q{setViewShadingRate}, q{ViewID id, bgfx.impl.ShadingRate.Enum shadingRate=ShadingRate.rate1x1}, ext: `C++, "bgfx"`},
		
		/**
		* Reset all view settings to default, including the view name.
		Params:
			id = _id View id.
		*/
		{q{void}, q{resetView}, q{ViewID id}, ext: `C++, "bgfx"`},
		
		/**
		* Begin submitting draw calls from thread. Obtains an encoder that can be
		* used to submit draw calls, compute dispatches, and state changes.
		* 
		* In multithreaded mode (`BGFX_CONFIG_MULTITHREADED=1`), multiple threads
		* can each obtain their own encoder and submit draw calls in parallel.
		* Each encoder writes into its own uniform buffer, so there is no
		* contention between threads. The maximum number of simultaneous encoders
		* is configured via `Limits.maxEncoders` in `bgfx::Init` (default: 8).
		* 
		* When called from the API thread (the thread that called `bgfx::init`)
		* with `_forceNewEncoder` set to `false`, the default internal encoder
		* (encoder 0) is returned. This is the same encoder used by the legacy
		* non-encoder API (`bgfx::setState`, `bgfx::submit`, etc.). When called
		* from a worker thread (or with `_forceNewEncoder` set to `true`), a new
		* encoder is allocated from the encoder pool.
		* 
		* Remarks:
		*   The returned `Encoder` pointer is valid until `bgfx::end` is called
		*   with it. All encoders must be ended before `bgfx::frame` is called.
		*   If `bgfx::frame` is called while encoders are still active, it will
		*   wait for them to finish. Returns `NULL` if no encoder slots are
		*   available (all `maxEncoders` slots are in use).
		*   See also: `bgfx::end`, `bgfx::frame`.
		* 
		Params:
			forceNewEncoder = Force allocation of a new encoder from the pool,
		even when called from the API thread.
		*/
		{q{Encoder*}, q{begin}, q{bool forceNewEncoder=false}, ext: `C++, "bgfx"`},
		
		/**
		* End submitting draw calls from thread. Returns the encoder obtained from
		* `bgfx::begin` back to the encoder pool.
		* 
		* After this call the `Encoder` pointer is no longer valid and must not
		* be used. The encoder's recorded draw calls and state changes are finalized
		* and will be included in the next frame when `bgfx::frame` is called.
		* 
		* Remarks:
		*   Must be called from the same thread that called `bgfx::begin` for
		*   this encoder. All encoders must be ended before `bgfx::frame` is
		*   called. The default encoder (encoder 0, used by the legacy API) is
		*   managed internally and does not need to be passed to `bgfx::end`;
		*   passing it is harmless but has no effect.
		*   See also: `bgfx::begin`, `bgfx::frame`.
		* 
		Params:
			encoder = Encoder.
		*/
		{q{void}, q{end}, q{Encoder* encoder}, ext: `C++, "bgfx"`},
		
		/**
		* Set shader uniform parameter for view.
		* 
		* Attention: Uniform must be created with `bgfx::UniformFreq::View` argument.
		* 
		Params:
			id = View id.
			handle = Uniform.
			value = Pointer to uniform data.
			num = Number of elements. Passing `UINT16_MAX` will
		use the _num passed on uniform creation.
		*/
		{q{void}, q{setViewUniform}, q{ViewID id, UniformHandle handle, const(void)* value, ushort num=1}, ext: `C++, "bgfx"`},
		
		/**
		* Set shader uniform parameter for frame.
		* 
		* Attention: Uniform must be created with `bgfx::UniformFreq::Frame` argument.
		* 
		Params:
			handle = Uniform.
			value = Pointer to uniform data.
			num = Number of elements. Passing `UINT16_MAX` will
		use the _num passed on uniform creation.
		*/
		{q{void}, q{setFrameUniform}, q{UniformHandle handle, const(void)* value, ushort num=1}, ext: `C++, "bgfx"`},
		
		/**
		* Request screen shot of window back buffer.
		* 
		* Remarks:
		*   `bgfx::CallbackI::screenShot` must be implemented.
		* Attention: Frame buffer handle must be created with OS' target native window handle.
		* 
		Params:
			handle = Frame buffer handle. If handle is `BGFX_INVALID_HANDLE` request will be
		made for main window back buffer.
			filePath = Will be passed to `bgfx::CallbackI::screenShot` callback.
		If the device is lost before the screenshot is taken,
		`bgfx::CallbackI::fatal` reports `Fatal::DeviceLost` in that frame
		and `screenShot` is not called for this request.
		*/
		{q{void}, q{requestScreenShot}, q{FrameBufferHandle handle, const(char)* filePath}, ext: `C++, "bgfx"`},
		
		/**
		* Render frame. Executes the actual GPU rendering work for one frame.
		* 
		* In the default **multithreaded** configuration, `bgfx::renderFrame` runs
		* on the **render thread** while `bgfx::frame` runs on the **API thread**.
		* Their interaction is as follows:
		* 
		*   1. The render thread calls `bgfx::renderFrame`, which blocks waiting
		*      for the API thread to signal that a new frame is ready.
		*   2. On the API thread, `bgfx::frame` finishes building the frame,
		*      swaps internal submit/render buffers, and signals the render thread.
		*   3. `bgfx::renderFrame` wakes up, executes pre-render commands,
		*      submits GPU draw calls, executes post-render commands, flips the
		*      back buffer, then signals back to the API thread that rendering
		*      is complete.
		*   4. The API thread's next `bgfx::frame` call waits for this completion
		*      signal before swapping buffers again.
		* 
		* This double-buffered semaphore handshake allows the API thread and
		* render thread to run in parallel, overlapping CPU frame building with
		* GPU rendering.
		* 
		* Attention: `bgfx::renderFrame` is a blocking call. It waits for
		*   `bgfx::frame` to be called from the API thread to process the frame.
		*   If a timeout value is passed, the call will return
		*   `RenderFrame::Timeout` even if `bgfx::frame` has not been called.
		*   A value of -1 (default) means wait indefinitely (up to
		*   `BGFX_CONFIG_API_SEMAPHORE_TIMEOUT`).
		* 
		* Warning: This call should only be used on platforms that don't allow
		*   creating a separate rendering thread. If it is called before
		*   `bgfx::init`, the internal render thread won't be created by the
		*   `bgfx::init` call, and the user is responsible for calling
		*   `bgfx::renderFrame` on the render thread each frame. If both
		*   `bgfx::renderFrame` and `bgfx::init` are called from the same
		*   thread, bgfx operates in single-threaded mode and `bgfx::frame`
		*   will internally invoke `bgfx::renderFrame` automatically.
		*   See also: `bgfx::frame`.
		* 
		Params:
			msecs = Timeout in milliseconds.
		*/
		{q{RenderFrame}, q{renderFrame}, q{int msecs=-1}, ext: `C++, "bgfx"`},
		
		/**
		* Bind a native window to a secondary swap chain created with a NULL nwh.
		* Pass NULL to detach and discard any pending presentation. Keep nwh NULL
		* in updateSwapChain. After a successful detach the old window can be released.
		* Detach before binding a different window. Rebinding the same window is a no-op.
		* 
		* Warning: Call only on the render thread between renderFrame calls, after
		*   the frame creating the swap chain has been processed.
		* 
		Params:
			handle = Window frame buffer handle.
			nwh = Native window handle or NULL to detach.
		*/
		{q{bool}, q{setSwapChainWindow}, q{FrameBufferHandle handle, void* nwh}, ext: `C++, "bgfx"`},
		
		/**
		* Get internal data for interop.
		* 
		* Attention: It's expected you understand some bgfx internals before you
		*   use this call.
		* 
		* Warning: Must be called only on render thread.
		* 
		*/
		{q{const(InternalData)*}, q{getInternalData}, q{}, ext: `C++, "bgfx"`},
		
		/**
		* Sets a debug marker. This allows you to group graphics calls together for easy browsing in
		* graphics debugging tools.
		Params:
			name = Marker name.
			len = Marker name length (if length is INT32_MAX, it's expected
		that _name is zero terminated string.
		*/
		{q{void}, q{setMarker}, q{const(char)* name, int len=int.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set render states for draw primitive.
		* 
		* Remarks:
		*   1. To set up more complex states use:
		*      `BGFX_STATE_ALPHA_REF(_ref)`,
		*      `BGFX_STATE_POINT_SIZE(_size)`,
		*      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
		*      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
		*      `BGFX_STATE_BLEND_EQUATION(_equation)`,
		*      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
		*   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
		*      equation is specified.
		* 
		Params:
			state = State flags. Default state for primitive type is
		  triangles. See: `BGFX_STATE_DEFAULT`.
		  - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.
		  - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.
		  - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.
		  - `BGFX_STATE_CULL_*` - Backface culling mode.
		  - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.
		  - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.
		  - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.
			rgba = Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and
		  `BGFX_STATE_BLEND_INV_FACTOR` blend modes.
		*/
		{q{void}, q{setState}, q{c_uint64 state, uint rgba=0}, ext: `C++, "bgfx"`},
		
		/**
		* Set condition for rendering.
		Params:
			handle = Occlusion query handle.
			visible = Render if occlusion query is visible.
		*/
		{q{void}, q{setCondition}, q{OcclusionQueryHandle handle, bool visible}, ext: `C++, "bgfx"`},
		
		/**
		* Set stencil test state.
		Params:
			fStencil = Front stencil state.
			bStencil = Back stencil state. If back is set to `BGFX_STENCIL_NONE`
		_fstencil is applied to both front and back facing primitives.
		*/
		{q{void}, q{setStencil}, q{uint fStencil, uint bStencil=Stencil.none}, ext: `C++, "bgfx"`},
		
		/**
		* Set multisample coverage mask for draw primitive. Samples whose bit is clear
		* in the mask are never written, regardless of the coverage the rasterizer
		* computes. Only has an effect when rendering to a multisampled target.
		Params:
			mask = Sample coverage mask.
		*/
		{q{void}, q{setSampleMask}, q{uint mask=uint.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set scissor for draw primitive.
		* 
		* Remarks:
		*   To scissor for all primitives in view see `bgfx::setViewScissor`.
		* 
		Params:
			x = Position x from the left corner of the window.
			y = Position y from the top corner of the window.
			width = Width of view scissor region.
			height = Height of view scissor region.
		*/
		{q{ushort}, q{setScissor}, q{ushort x, ushort y, ushort width, ushort height}, ext: `C++, "bgfx"`},
		
		/**
		* Set scissor from cache for draw primitive.
		* 
		* Remarks:
		*   To scissor for all primitives in view see `bgfx::setViewScissor`.
		* 
		Params:
			cache = Index in scissor cache.
		*/
		{q{void}, q{setScissor}, q{ushort cache=ushort.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set depth control (depth bias and depth clip) for draw primitive. Overrides the
		* view depth bias for this draw.
		Params:
			constant = Constant depth bias.
			slopeScale = Slope-scaled depth bias.
			clamp = Depth bias clamp.
			depthClamp = Disable depth clipping and clamp NDC depth to the [0,1] range instead.
		*/
		{q{ushort}, q{setDepthControl}, q{int constant, float slopeScale, float clamp=0.0f, bool depthClamp=false}, ext: `C++, "bgfx"`},
		
		/**
		* Set depth control from depth-control cache for draw primitive.
		Params:
			cache = Index in depth control cache.
		*/
		{q{void}, q{setDepthControl}, q{ushort cache=ushort.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set model matrix for draw primitive. If it is not called,
		* the model will be rendered with an identity model matrix.
		Params:
			mtx = Pointer to first matrix in array.
			num = Number of matrices in array.
		*/
		{q{uint}, q{setTransform}, q{const(void)* mtx, ushort num=1}, ext: `C++, "bgfx"`},
		
		/**
		*  Set model matrix from matrix cache for draw primitive.
		Params:
			cache = Index in matrix cache.
			num = Number of matrices from cache.
		*/
		{q{void}, q{setTransform}, q{uint cache, ushort num=1}, ext: `C++, "bgfx"`},
		
		/**
		* Reserve matrices in internal matrix cache.
		* 
		* Attention: Pointer returned can be modified until `bgfx::frame` is called.
		* 
		Params:
			transform = Pointer to `Transform` structure.
			num = Number of matrices.
		*/
		{q{uint}, q{allocTransform}, q{Transform* transform, ushort num}, ext: `C++, "bgfx"`},
		
		/**
		* Set shader uniform parameter for draw primitive.
		Params:
			handle = Uniform.
			value = Pointer to uniform data.
			num = Number of elements. Passing `UINT16_MAX` will
		use the _num passed on uniform creation.
		*/
		{q{void}, q{setUniform}, q{UniformHandle handle, const(void)* value, ushort num=1}, ext: `C++, "bgfx"`},
		
		/**
		* Set shader uniform parameter by reference. Unlike `bgfx::setUniform`, the data
		* is not copied immediately; the renderer reads it from `_value` at frame render
		* time. The pointer must remain valid and unchanged until the frame is rendered
		* (up to two `bgfx::frame` calls with multithreaded submission).
		Params:
			handle = Uniform.
			value = Pointer to uniform data. Must stay valid until the frame is rendered.
			num = Number of elements. Passing `UINT16_MAX` will
		use the _num passed on uniform creation.
		*/
		{q{void}, q{setUniformRef}, q{UniformHandle handle, const(void)* value, ushort num=ushort.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set index buffer for draw primitive.
		Params:
			handle = Index buffer.
		*/
		{q{void}, q{setIndexBuffer}, q{IndexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Set index buffer for draw primitive.
		Params:
			handle = Index buffer.
			firstIndex = First index to render.
			numIndices = Number of indices to render.
		*/
		{q{void}, q{setIndexBuffer}, q{IndexBufferHandle handle, uint firstIndex, uint numIndices}, ext: `C++, "bgfx"`},
		
		/**
		* Set index buffer for draw primitive.
		Params:
			handle = Dynamic index buffer.
		*/
		{q{void}, q{setIndexBuffer}, q{DynamicIndexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Set index buffer for draw primitive.
		Params:
			handle = Dynamic index buffer.
			firstIndex = First index to render.
			numIndices = Number of indices to render.
		*/
		{q{void}, q{setIndexBuffer}, q{DynamicIndexBufferHandle handle, uint firstIndex, uint numIndices}, ext: `C++, "bgfx"`},
		
		/**
		* Set index buffer for draw primitive.
		Params:
			tib = Transient index buffer.
		*/
		{q{void}, q{setIndexBuffer}, q{const(TransientIndexBuffer)* tib}, ext: `C++, "bgfx"`},
		
		/**
		* Set index buffer for draw primitive.
		Params:
			tib = Transient index buffer.
			firstIndex = First index to render.
			numIndices = Number of indices to render.
		*/
		{q{void}, q{setIndexBuffer}, q{const(TransientIndexBuffer)* tib, uint firstIndex, uint numIndices}, ext: `C++, "bgfx"`},
		
		/**
		* Set vertex buffer for draw primitive.
		Params:
			stream = Vertex stream.
			handle = Vertex buffer.
		*/
		{q{void}, q{setVertexBuffer}, q{ubyte stream, VertexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Set vertex buffer for draw primitive.
		Params:
			stream = Vertex stream.
			handle = Vertex buffer.
			startVertex = First vertex to render.
			numVertices = Number of vertices to render.
			layoutHandle = Vertex layout for aliasing vertex buffer. If invalid
		handle is used, vertex layout used for creation
		of vertex buffer will be used.
		*/
		{q{void}, q{setVertexBuffer}, q{ubyte stream, VertexBufferHandle handle, uint startVertex, uint numVertices, VertexLayoutHandle layoutHandle=invalidHandle!VertexLayoutHandle}, ext: `C++, "bgfx"`},
		
		/**
		* Set vertex buffer for draw primitive.
		Params:
			stream = Vertex stream.
			handle = Dynamic vertex buffer.
		*/
		{q{void}, q{setVertexBuffer}, q{ubyte stream, DynamicVertexBufferHandle handle}, ext: `C++, "bgfx"`},
		
		/**
		* Set vertex buffer for draw primitive.
		Params:
			stream = Vertex stream.
			handle = Dynamic vertex buffer.
			startVertex = First vertex to render.
			numVertices = Number of vertices to render.
			layoutHandle = Vertex layout for aliasing vertex buffer. If invalid
		handle is used, vertex layout used for creation
		of vertex buffer will be used.
		*/
		{q{void}, q{setVertexBuffer}, q{ubyte stream, DynamicVertexBufferHandle handle, uint startVertex, uint numVertices, VertexLayoutHandle layoutHandle=invalidHandle!VertexLayoutHandle}, ext: `C++, "bgfx"`},
		
		/**
		* Set vertex buffer for draw primitive.
		Params:
			stream = Vertex stream.
			tvb = Transient vertex buffer.
		*/
		{q{void}, q{setVertexBuffer}, q{ubyte stream, const(TransientVertexBuffer)* tvb}, ext: `C++, "bgfx"`},
		
		/**
		* Set vertex buffer for draw primitive.
		Params:
			stream = Vertex stream.
			tvb = Transient vertex buffer.
			startVertex = First vertex to render.
			numVertices = Number of vertices to render.
			layoutHandle = Vertex layout for aliasing vertex buffer. If invalid
		handle is used, vertex layout used for creation
		of vertex buffer will be used.
		*/
		{q{void}, q{setVertexBuffer}, q{ubyte stream, const(TransientVertexBuffer)* tvb, uint startVertex, uint numVertices, VertexLayoutHandle layoutHandle=invalidHandle!VertexLayoutHandle}, ext: `C++, "bgfx"`},
		
		/**
		* Set number of vertices for auto generated vertices use in conjunction
		* with gl_VertexID.
		* 
		* 
		Params:
			numVertices = Number of vertices.
		*/
		{q{void}, q{setVertexCount}, q{uint numVertices}, ext: `C++, "bgfx"`},
		
		/**
		* Set instance data buffer for draw primitive.
		Params:
			idb = Transient instance data buffer.
		*/
		{q{void}, q{setInstanceDataBuffer}, q{const(InstanceDataBuffer)* idb}, ext: `C++, "bgfx"`},
		
		/**
		* Set instance data buffer for draw primitive.
		Params:
			idb = Transient instance data buffer.
			start = First instance data.
			num = Number of data instances.
		*/
		{q{void}, q{setInstanceDataBuffer}, q{const(InstanceDataBuffer)* idb, uint start, uint num}, ext: `C++, "bgfx"`},
		
		/**
		* Set instance data buffer for draw primitive.
		Params:
			handle = Vertex buffer.
			startVertex = First instance data.
			num = Number of data instances.
		*/
		{q{void}, q{setInstanceDataBuffer}, q{VertexBufferHandle handle, uint startVertex, uint num}, ext: `C++, "bgfx"`},
		
		/**
		* Set instance data buffer for draw primitive.
		Params:
			handle = Dynamic vertex buffer.
			startVertex = First instance data.
			num = Number of data instances.
		*/
		{q{void}, q{setInstanceDataBuffer}, q{DynamicVertexBufferHandle handle, uint startVertex, uint num}, ext: `C++, "bgfx"`},
		
		/**
		* Set number of instances for auto generated instances use in conjunction
		* with gl_InstanceID.
		* 
		* 
		Params:
			numInstances = Number of instances.
		*/
		{q{void}, q{setInstanceCount}, q{uint numInstances}, ext: `C++, "bgfx"`},
		
		/**
		* Set texture stage for draw primitive.
		Params:
			stage = Texture unit.
			sampler = Program sampler.
			handle = Texture handle.
			flags = Texture sampling mode. Default value UINT32_MAX uses
		  texture sampling settings from the texture.
		  - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		    mode.
		  - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		    sampling.
		*/
		{q{void}, q{setTexture}, q{ubyte stage, UniformHandle sampler, TextureHandle handle, uint flags=uint.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set texture stage for draw primitive, selecting a sub-range of the
		* texture's array layers and mip levels.
		Params:
			stage = Texture unit.
			sampler = Program sampler.
			handle = Texture handle.
			firstLayer = First array layer.
			numLayers = Number of array layers.
			firstMIP = First (most detailed) mip level.
			numMIPs = Number of mip levels.
			flags = Texture sampling mode. Default value UINT32_MAX uses
		  texture sampling settings from the texture.
		  - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap
		    mode.
		  - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic
		    sampling.
			lodMin = Lowest (most detailed) level of detail the sampler may use, in
		quarter-mip steps, relative to `_firstMip`.
			lodMax = Highest (least detailed) level of detail the sampler may use, in
		quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it
		unclamped.
		*/
		{q{void}, q{setTexture}, q{ubyte stage, UniformHandle sampler, TextureHandle handle, ushort firstLayer, ushort numLayers, ubyte firstMIP, ubyte numMIPs, uint flags=uint.max, ubyte lodMin=0, ubyte lodMax=ubyte.max}, ext: `C++, "bgfx"`},
		
		/**
		* Submit an empty primitive for rendering. Uniforms and draw state
		* will be applied but no geometry will be submitted.
		* 
		* Remarks:
		*   These empty draw calls will sort before ordinary draw calls.
		* 
		Params:
			id = View id.
		*/
		{q{void}, q{touch}, q{ViewID id}, ext: `C++, "bgfx"`},
		
		/**
		* Submit primitive for rendering.
		Params:
			id = View id.
			program = Program.
			depth = Depth for sorting.
			flags = Which states to discard for next draw. See `BGFX_DISCARD_*`.
		*/
		{q{void}, q{submit}, q{ViewID id, ProgramHandle program, uint depth=0, ubyte flags=Discard.all}, ext: `C++, "bgfx"`},
		
		/**
		* Submit primitive with occlusion query for rendering.
		Params:
			id = View id.
			program = Program.
			occlusionQuery = Occlusion query.
			depth = Depth for sorting.
			flags = Which states to discard for next draw. See `BGFX_DISCARD_*`.
		*/
		{q{void}, q{submit}, q{ViewID id, ProgramHandle program, OcclusionQueryHandle occlusionQuery, uint depth=0, ubyte flags=Discard.all}, ext: `C++, "bgfx"`},
		
		/**
		* Submit primitive for rendering with index and instance data info from
		* indirect buffer.
		* 
		* Attention: Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
		* 
		Params:
			id = View id.
			program = Program.
			indirectHandle = Indirect buffer.
			start = First element in indirect buffer.
			num = Number of draws.
			depth = Depth for sorting.
			flags = Which states to discard for next draw. See `BGFX_DISCARD_*`.
		*/
		{q{void}, q{submit}, q{ViewID id, ProgramHandle program, IndirectBufferHandle indirectHandle, uint start=0, uint num=1, uint depth=0, ubyte flags=Discard.all}, ext: `C++, "bgfx"`},
		
		/**
		* Submit primitive for rendering with index and instance data info and
		* draw count from indirect buffers.
		* 
		* Attention: Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
		* 
		Params:
			id = View id.
			program = Program.
			indirectHandle = Indirect buffer.
			start = First element in indirect buffer.
			numHandle = Buffer for number of draws. Must be
		  created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.
			numIndex = Element in number buffer.
			numMax = Max number of draws.
			depth = Depth for sorting.
			flags = Which states to discard for next draw. See `BGFX_DISCARD_*`.
		*/
		{q{void}, q{submit}, q{ViewID id, ProgramHandle program, IndirectBufferHandle indirectHandle, uint start, IndexBufferHandle numHandle, uint numIndex=0, uint numMax=uint.max, uint depth=0, ubyte flags=Discard.all}, ext: `C++, "bgfx"`},
		
		/**
		* Set compute index buffer.
		Params:
			stage = Compute stage.
			handle = Index buffer handle.
			access = Buffer access. See `Access::Enum`.
			offset = Byte offset the shader's view of the buffer starts at.
		Must be a multiple of 256 bytes.
			size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		*/
		{q{void}, q{setBuffer}, q{ubyte stage, IndexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set compute vertex buffer.
		Params:
			stage = Compute stage.
			handle = Vertex buffer handle.
			access = Buffer access. See `Access::Enum`.
			offset = Byte offset the shader's view of the buffer starts at.
		Must be a multiple of 256 bytes.
			size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		*/
		{q{void}, q{setBuffer}, q{ubyte stage, VertexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set compute dynamic index buffer.
		Params:
			stage = Compute stage.
			handle = Dynamic index buffer handle.
			access = Buffer access. See `Access::Enum`.
			offset = Byte offset the shader's view of the buffer starts at.
		Must be a multiple of 256 bytes.
			size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		*/
		{q{void}, q{setBuffer}, q{ubyte stage, DynamicIndexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set compute dynamic vertex buffer.
		Params:
			stage = Compute stage.
			handle = Dynamic vertex buffer handle.
			access = Buffer access. See `Access::Enum`.
			offset = Byte offset the shader's view of the buffer starts at.
		Must be a multiple of 256 bytes.
			size = Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.
		*/
		{q{void}, q{setBuffer}, q{ubyte stage, DynamicVertexBufferHandle handle, bgfx.impl.Access.Enum access, uint offset=0, uint size=uint.max}, ext: `C++, "bgfx"`},
		
		/**
		* Set compute indirect buffer.
		Params:
			stage = Compute stage.
			handle = Indirect buffer handle.
			access = Buffer access. See `Access::Enum`.
		*/
		{q{void}, q{setBuffer}, q{ubyte stage, IndirectBufferHandle handle, bgfx.impl.Access.Enum access}, ext: `C++, "bgfx"`},
		
		/**
		* Set compute image from texture.
		Params:
			stage = Compute stage.
			handle = Texture handle.
			mip = Mip level.
			access = Image access. See `Access::Enum`.
			format = Texture format. See: `TextureFormat::Enum`.
		*/
		{q{void}, q{setImage}, q{ubyte stage, TextureHandle handle, ubyte mip, bgfx.impl.Access.Enum access, bgfx.impl.TextureFormat.Enum format=TextureFormat.count}, ext: `C++, "bgfx"`},
		
		/**
		* Set compute image stage for draw primitive, selecting a sub-range of the
		* texture's array layers and mip levels.
		Params:
			stage = Compute stage.
			handle = Texture handle.
			firstLayer = First array layer.
			numLayers = Number of array layers.
			mip = Mip level.
			access = Image access. See `Access::Enum`.
			format = Texture format. See: `TextureFormat::Enum`.
		*/
		{q{void}, q{setImage}, q{ubyte stage, TextureHandle handle, ushort firstLayer, ushort numLayers, ubyte mip, bgfx.impl.Access.Enum access, bgfx.impl.TextureFormat.Enum format=TextureFormat.count}, ext: `C++, "bgfx"`},
		
		/**
		* Dispatch compute.
		Params:
			id = View id.
			program = Compute program.
			numX = Number of groups X.
			numY = Number of groups Y.
			numZ = Number of groups Z.
			flags = Discard or preserve states. See `BGFX_DISCARD_*`.
		*/
		{q{void}, q{dispatch}, q{ViewID id, ProgramHandle program, uint numX=1, uint numY=1, uint numZ=1, ubyte flags=Discard.all}, ext: `C++, "bgfx"`},
		
		/**
		* Dispatch compute indirect.
		Params:
			id = View id.
			program = Compute program.
			indirectHandle = Indirect buffer.
			start = First element in indirect buffer.
			num = Number of dispatches.
			flags = Discard or preserve states. See `BGFX_DISCARD_*`.
		*/
		{q{void}, q{dispatch}, q{ViewID id, ProgramHandle program, IndirectBufferHandle indirectHandle, uint start=0, uint num=1, ubyte flags=Discard.all}, ext: `C++, "bgfx"`},
		
		/**
		* Discard previously set state for draw or compute call.
		Params:
			flags = Draw/compute states to discard.
		*/
		{q{void}, q{discard}, q{ubyte flags=Discard.all}, ext: `C++, "bgfx"`},
		
		/**
		* Blit texture region between two textures.
		* 
		* Remarks:
		*   The copy covers the region the two sides have in common: each side gives
		*   the origin it starts at, and the size is the smaller of the two extents.
		*   A zero `width`, `height` or `depth` extends to the rest of that mip.
		* 
		*   Blit is performed on GPU, and it is ordered within the view. In views, all
		*   draw commands are executed after blit and compute commands.
		* 
		* Attention: Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
		* 
		* Attention: A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
		*   be blitted whole: both sides start at the origin of mips of the same size, and
		*   the copy covers the whole mip.
		* 
		Params:
			id = View id.
			dst = Destination texture region.
			src = Source texture region.
		*/
		{q{void}, q{blit}, q{ViewID id, ref const TextureRegion dst, ref const TextureRegion src}, ext: `C++, "bgfx"`},
		
		/**
		* Blit buffer region between two buffers.
		* 
		* Remarks:
		*   The source region gives the number of bytes copied, and the destination
		*   region gives only the offset they land at. A zero `size` copies the rest of
		*   the source buffer. `rowPitch` and `slicePitch` are unused.
		* 
		*   Buffer blit is performed on GPU, and it is ordered within the view, same as
		*   texture blit. In views, all draw commands are executed after blit and compute
		*   commands.
		* 
		* Attention: Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
		*   `BGFX_BUFFER_DRAW_INDIRECT` flags.
		* Attention: Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
		*   `BGFX_BUFFER_DRAW_INDIRECT` flag.
		* Attention: Source and destination buffer must be different.
		* 
		Params:
			id = View id.
			dst = Destination buffer region.
			src = Source buffer region.
		*/
		{q{void}, q{blit}, q{ViewID id, ref const BufferRegion dst, ref const BufferRegion src}, ext: `C++, "bgfx"`},
		
		/**
		* Blit texture region into buffer.
		* 
		* Remarks:
		*   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
		*   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
		*   them tightly. `BufferRegion::init` fills in the layout the backend copies
		*   fastest, and bgfx repacks internally for any other layout.
		* 
		*   Blit is performed on GPU, and it is ordered within the view, same as texture
		*   blit. In views, all draw commands are executed after blit and compute commands.
		* 
		* Attention: Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
		*   `BGFX_BUFFER_DRAW_INDIRECT` flag.
		* 
		Params:
			id = View id.
			dst = Destination buffer region.
			src = Source texture region.
		*/
		{q{void}, q{blit}, q{ViewID id, ref const BufferRegion dst, ref const TextureRegion src}, ext: `C++, "bgfx"`},
		
		/**
		* Blit buffer contents into texture region.
		* 
		* Remarks:
		*   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
		*   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
		*   them tightly packed. `BufferRegion::init` fills in the layout the backend
		*   copies fastest, and bgfx repacks internally for any other layout.
		* 
		*   Blit is performed on GPU, and it is ordered within the view, same as texture
		*   blit. In views, all draw commands are executed after blit and compute commands.
		* 
		* Attention: Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
		*   `BGFX_BUFFER_DRAW_INDIRECT` flags.
		* Attention: Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
		* 
		Params:
			id = View id.
			dst = Destination texture region.
			src = Source buffer region.
		*/
		{q{void}, q{blit}, q{ViewID id, ref const TextureRegion dst, ref const BufferRegion src}, ext: `C++, "bgfx"`},
		
	];
	return ret;
}(), "SwapChain, Init.Limits, Init, TextureRegion, BufferRegion, Attachment, VertexLayout, Encoder, "));

static if(!staticBinding):
import bindbc.loader;

debug{
	mixin(makeDynloadFns("Bgfx", makeLibPaths(["bgfx-shared-libDebug", "bgfxDebug", "bgfx"]), [__MODULE__, "bgfx.impl"]));
}else{
	mixin(makeDynloadFns("Bgfx", makeLibPaths(["bgfx-shared-libRelease", "bgfxRelease", "bgfx"]), [__MODULE__, "bgfx.impl"]));
}
