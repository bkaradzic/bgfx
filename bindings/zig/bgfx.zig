// Copyright 2011-2026 Branimir Karadzic. All rights reserved.
// License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE


//
// AUTO GENERATED! DO NOT EDIT!
//


const std = @import("std");

pub const ViewId = u16;

pub const StateFlags = u64;
/// Enable R write.
pub const StateFlags_WriteR: StateFlags                 = 0x0000000000000001;

/// Enable G write.
pub const StateFlags_WriteG: StateFlags                 = 0x0000000000000002;

/// Enable B write.
pub const StateFlags_WriteB: StateFlags                 = 0x0000000000000004;

/// Enable alpha write.
pub const StateFlags_WriteA: StateFlags                 = 0x0000000000000008;

/// Enable depth write.
pub const StateFlags_WriteZ: StateFlags                 = 0x0000004000000000;

/// Enable RGB write.
pub const StateFlags_WriteRgb: StateFlags               = 0x0000000000000007;

/// Write all channels mask.
pub const StateFlags_WriteMask: StateFlags              = 0x000000400000000f;

/// Enable depth test, less.
pub const StateFlags_DepthTestLess: StateFlags          = 0x0000000000000010;

/// Enable depth test, less or equal.
pub const StateFlags_DepthTestLequal: StateFlags        = 0x0000000000000020;

/// Enable depth test, equal.
pub const StateFlags_DepthTestEqual: StateFlags         = 0x0000000000000030;

/// Enable depth test, greater or equal.
pub const StateFlags_DepthTestGequal: StateFlags        = 0x0000000000000040;

/// Enable depth test, greater.
pub const StateFlags_DepthTestGreater: StateFlags       = 0x0000000000000050;

/// Enable depth test, not equal.
pub const StateFlags_DepthTestNotequal: StateFlags      = 0x0000000000000060;

/// Enable depth test, never.
pub const StateFlags_DepthTestNever: StateFlags         = 0x0000000000000070;

/// Enable depth test, always.
pub const StateFlags_DepthTestAlways: StateFlags        = 0x0000000000000080;
pub const StateFlags_DepthTestShift: StateFlags         = 4;
pub const StateFlags_DepthTestMask: StateFlags          = 0x00000000000000f0;

/// 0, 0, 0, 0
pub const StateFlags_BlendZero: StateFlags              = 0x0000000000001000;

/// 1, 1, 1, 1
pub const StateFlags_BlendOne: StateFlags               = 0x0000000000002000;

/// Rs, Gs, Bs, As
pub const StateFlags_BlendSrcColor: StateFlags          = 0x0000000000003000;

/// 1-Rs, 1-Gs, 1-Bs, 1-As
pub const StateFlags_BlendInvSrcColor: StateFlags       = 0x0000000000004000;

/// As, As, As, As
pub const StateFlags_BlendSrcAlpha: StateFlags          = 0x0000000000005000;

/// 1-As, 1-As, 1-As, 1-As
pub const StateFlags_BlendInvSrcAlpha: StateFlags       = 0x0000000000006000;

/// Ad, Ad, Ad, Ad
pub const StateFlags_BlendDstAlpha: StateFlags          = 0x0000000000007000;

/// 1-Ad, 1-Ad, 1-Ad ,1-Ad
pub const StateFlags_BlendInvDstAlpha: StateFlags       = 0x0000000000008000;

/// Rd, Gd, Bd, Ad
pub const StateFlags_BlendDstColor: StateFlags          = 0x0000000000009000;

/// 1-Rd, 1-Gd, 1-Bd, 1-Ad
pub const StateFlags_BlendInvDstColor: StateFlags       = 0x000000000000a000;

/// f, f, f, 1; f = min(As, 1-Ad)
pub const StateFlags_BlendSrcAlphaSat: StateFlags       = 0x000000000000b000;

/// Blend factor
pub const StateFlags_BlendFactor: StateFlags            = 0x000000000000c000;

/// 1-Blend factor
pub const StateFlags_BlendInvFactor: StateFlags         = 0x000000000000d000;
pub const StateFlags_BlendShift: StateFlags             = 12;
pub const StateFlags_BlendMask: StateFlags              = 0x000000000ffff000;

/// Blend add: src + dst.
pub const StateFlags_BlendEquationAdd: StateFlags       = 0x0000000000000000;

/// Blend subtract: src - dst.
pub const StateFlags_BlendEquationSub: StateFlags       = 0x0000000010000000;

/// Blend reverse subtract: dst - src.
pub const StateFlags_BlendEquationRevsub: StateFlags    = 0x0000000020000000;

/// Blend min: min(src, dst).
pub const StateFlags_BlendEquationMin: StateFlags       = 0x0000000030000000;

/// Blend max: max(src, dst).
pub const StateFlags_BlendEquationMax: StateFlags       = 0x0000000040000000;
pub const StateFlags_BlendEquationShift: StateFlags     = 28;
pub const StateFlags_BlendEquationMask: StateFlags      = 0x00000003f0000000;

/// Cull clockwise triangles.
pub const StateFlags_CullCw: StateFlags                 = 0x0000001000000000;

/// Cull counter-clockwise triangles.
pub const StateFlags_CullCcw: StateFlags                = 0x0000002000000000;
pub const StateFlags_CullShift: StateFlags              = 36;
pub const StateFlags_CullMask: StateFlags               = 0x0000003000000000;
pub const StateFlags_AlphaRefShift: StateFlags          = 40;
pub const StateFlags_AlphaRefMask: StateFlags           = 0x0000ff0000000000;

/// Tristrip.
pub const StateFlags_PtTristrip: StateFlags             = 0x0001000000000000;

/// Lines.
pub const StateFlags_PtLines: StateFlags                = 0x0002000000000000;

/// Line strip.
pub const StateFlags_PtLinestrip: StateFlags            = 0x0003000000000000;

/// Points.
pub const StateFlags_PtPoints: StateFlags               = 0x0004000000000000;
pub const StateFlags_PtShift: StateFlags                = 48;
pub const StateFlags_PtMask: StateFlags                 = 0x0007000000000000;
pub const StateFlags_PointSizeShift: StateFlags         = 52;
pub const StateFlags_PointSizeMask: StateFlags          = 0x00f0000000000000;

/// Enable MSAA rasterization.
pub const StateFlags_Msaa: StateFlags                   = 0x0100000000000000;

/// Enable line AA rasterization.
pub const StateFlags_Lineaa: StateFlags                 = 0x0200000000000000;

/// Enable conservative rasterization.
pub const StateFlags_ConservativeRaster: StateFlags     = 0x0400000000000000;

/// No state.
pub const StateFlags_None: StateFlags                   = 0x0000000000000000;

/// Front counter-clockwise (default is clockwise).
pub const StateFlags_FrontCcw: StateFlags               = 0x0000008000000000;

/// Enable blend independent.
pub const StateFlags_BlendIndependent: StateFlags       = 0x0000000400000000;

/// Enable alpha to coverage.
pub const StateFlags_BlendAlphaToCoverage: StateFlags   = 0x0000000800000000;

/// Default state is write to RGB, alpha, and depth with depth test less enabled, with clockwise
/// culling and MSAA (when writing into MSAA frame buffer, otherwise this flag is ignored).
pub const StateFlags_Default: StateFlags                = 0x010000500000001f;
pub const StateFlags_Mask: StateFlags                   = 0xffffffffffffffff;
pub const StateFlags_ReservedShift: StateFlags          = 61;
pub const StateFlags_ReservedMask: StateFlags           = 0xe000000000000000;

pub const StencilFlags = u32;
pub const StencilFlags_FuncRefShift: StencilFlags           = 0;
pub const StencilFlags_FuncRefMask: StencilFlags            = 0x000000ff;
pub const StencilFlags_FuncRmaskShift: StencilFlags         = 8;
pub const StencilFlags_FuncRmaskMask: StencilFlags          = 0x0000ff00;

/// No stencil test.
pub const StencilFlags_None: StencilFlags                   = 0x0000ff00;

/// Stencil front or back mask.
pub const StencilFlags_Mask: StencilFlags                   = 0xffffffff;

/// Enable stencil test, less.
pub const StencilFlags_TestLess: StencilFlags               = 0x00010000;

/// Enable stencil test, less or equal.
pub const StencilFlags_TestLequal: StencilFlags             = 0x00020000;

/// Enable stencil test, equal.
pub const StencilFlags_TestEqual: StencilFlags              = 0x00030000;

/// Enable stencil test, greater or equal.
pub const StencilFlags_TestGequal: StencilFlags             = 0x00040000;

/// Enable stencil test, greater.
pub const StencilFlags_TestGreater: StencilFlags            = 0x00050000;

/// Enable stencil test, not equal.
pub const StencilFlags_TestNotequal: StencilFlags           = 0x00060000;

/// Enable stencil test, never.
pub const StencilFlags_TestNever: StencilFlags              = 0x00070000;

/// Enable stencil test, always.
pub const StencilFlags_TestAlways: StencilFlags             = 0x00080000;
pub const StencilFlags_TestShift: StencilFlags              = 16;
pub const StencilFlags_TestMask: StencilFlags               = 0x000f0000;

/// Zero.
pub const StencilFlags_OpFailSZero: StencilFlags            = 0x00000000;

/// Keep.
pub const StencilFlags_OpFailSKeep: StencilFlags            = 0x00100000;

/// Replace.
pub const StencilFlags_OpFailSReplace: StencilFlags         = 0x00200000;

/// Increment and wrap.
pub const StencilFlags_OpFailSIncr: StencilFlags            = 0x00300000;

/// Increment and clamp.
pub const StencilFlags_OpFailSIncrsat: StencilFlags         = 0x00400000;

/// Decrement and wrap.
pub const StencilFlags_OpFailSDecr: StencilFlags            = 0x00500000;

/// Decrement and clamp.
pub const StencilFlags_OpFailSDecrsat: StencilFlags         = 0x00600000;

/// Invert.
pub const StencilFlags_OpFailSInvert: StencilFlags          = 0x00700000;
pub const StencilFlags_OpFailSShift: StencilFlags           = 20;
pub const StencilFlags_OpFailSMask: StencilFlags            = 0x00f00000;

/// Zero.
pub const StencilFlags_OpFailZZero: StencilFlags            = 0x00000000;

/// Keep.
pub const StencilFlags_OpFailZKeep: StencilFlags            = 0x01000000;

/// Replace.
pub const StencilFlags_OpFailZReplace: StencilFlags         = 0x02000000;

/// Increment and wrap.
pub const StencilFlags_OpFailZIncr: StencilFlags            = 0x03000000;

/// Increment and clamp.
pub const StencilFlags_OpFailZIncrsat: StencilFlags         = 0x04000000;

/// Decrement and wrap.
pub const StencilFlags_OpFailZDecr: StencilFlags            = 0x05000000;

/// Decrement and clamp.
pub const StencilFlags_OpFailZDecrsat: StencilFlags         = 0x06000000;

/// Invert.
pub const StencilFlags_OpFailZInvert: StencilFlags          = 0x07000000;
pub const StencilFlags_OpFailZShift: StencilFlags           = 24;
pub const StencilFlags_OpFailZMask: StencilFlags            = 0x0f000000;

/// Zero.
pub const StencilFlags_OpPassZZero: StencilFlags            = 0x00000000;

/// Keep.
pub const StencilFlags_OpPassZKeep: StencilFlags            = 0x10000000;

/// Replace.
pub const StencilFlags_OpPassZReplace: StencilFlags         = 0x20000000;

/// Increment and wrap.
pub const StencilFlags_OpPassZIncr: StencilFlags            = 0x30000000;

/// Increment and clamp.
pub const StencilFlags_OpPassZIncrsat: StencilFlags         = 0x40000000;

/// Decrement and wrap.
pub const StencilFlags_OpPassZDecr: StencilFlags            = 0x50000000;

/// Decrement and clamp.
pub const StencilFlags_OpPassZDecrsat: StencilFlags         = 0x60000000;

/// Invert.
pub const StencilFlags_OpPassZInvert: StencilFlags          = 0x70000000;
pub const StencilFlags_OpPassZShift: StencilFlags           = 28;
pub const StencilFlags_OpPassZMask: StencilFlags            = 0xf0000000;

pub const ClearFlags = u16;
/// No clear flags.
pub const ClearFlags_None: ClearFlags                   = 0x0000;

/// Clear color.
pub const ClearFlags_Color: ClearFlags                  = 0x0001;

/// Clear depth.
pub const ClearFlags_Depth: ClearFlags                  = 0x0002;

/// Clear stencil.
pub const ClearFlags_Stencil: ClearFlags                = 0x0004;

/// Discard frame buffer attachment 0.
pub const ClearFlags_DiscardColor0: ClearFlags          = 0x0008;

/// Discard frame buffer attachment 1.
pub const ClearFlags_DiscardColor1: ClearFlags          = 0x0010;

/// Discard frame buffer attachment 2.
pub const ClearFlags_DiscardColor2: ClearFlags          = 0x0020;

/// Discard frame buffer attachment 3.
pub const ClearFlags_DiscardColor3: ClearFlags          = 0x0040;

/// Discard frame buffer attachment 4.
pub const ClearFlags_DiscardColor4: ClearFlags          = 0x0080;

/// Discard frame buffer attachment 5.
pub const ClearFlags_DiscardColor5: ClearFlags          = 0x0100;

/// Discard frame buffer attachment 6.
pub const ClearFlags_DiscardColor6: ClearFlags          = 0x0200;

/// Discard frame buffer attachment 7.
pub const ClearFlags_DiscardColor7: ClearFlags          = 0x0400;

/// Discard frame buffer depth attachment.
pub const ClearFlags_DiscardDepth: ClearFlags           = 0x0800;

/// Discard frame buffer stencil attachment.
pub const ClearFlags_DiscardStencil: ClearFlags         = 0x1000;
pub const ClearFlags_DiscardColorMask: ClearFlags       = 0x07f8;
pub const ClearFlags_DiscardMask: ClearFlags            = 0x1ff8;

pub const DiscardFlags = u32;
/// Preserve everything.
pub const DiscardFlags_None: DiscardFlags                   = 0x00000000;

/// Discard texture sampler and buffer bindings.
pub const DiscardFlags_Bindings: DiscardFlags               = 0x00000001;

/// Discard index buffer.
pub const DiscardFlags_IndexBuffer: DiscardFlags            = 0x00000002;

/// Discard instance data.
pub const DiscardFlags_InstanceData: DiscardFlags           = 0x00000004;

/// Discard state and uniform bindings.
pub const DiscardFlags_State: DiscardFlags                  = 0x00000008;

/// Discard transform.
pub const DiscardFlags_Transform: DiscardFlags              = 0x00000010;

/// Discard vertex streams.
pub const DiscardFlags_VertexStreams: DiscardFlags          = 0x00000020;

/// Discard all states.
pub const DiscardFlags_All: DiscardFlags                    = 0x000000ff;

pub const DebugFlags = u32;
/// No debug.
pub const DebugFlags_None: DebugFlags                   = 0x00000000;

/// Enable wireframe for all primitives.
pub const DebugFlags_Wireframe: DebugFlags              = 0x00000001;

/// Enable infinitely fast hardware test. No draw calls will be submitted to driver.
/// It's useful when profiling to quickly assess bottleneck between CPU and GPU.
pub const DebugFlags_Ifh: DebugFlags                    = 0x00000002;

/// Enable statistics display.
pub const DebugFlags_Stats: DebugFlags                  = 0x00000004;

/// Enable debug text display.
pub const DebugFlags_Text: DebugFlags                   = 0x00000008;

/// Enable profiler. This causes per-view statistics to be collected, available through `bgfx::Stats::ViewStats`. This is unrelated to the profiler functions in `bgfx::CallbackI`.
pub const DebugFlags_Profiler: DebugFlags               = 0x00000010;

pub const DiagnosticFlags = u32;
/// No diagnostics.
pub const DiagnosticFlags_None: DiagnosticFlags                   = 0x00000000;

/// Report informational debug layer messages, not only warnings and errors.
/// Requires `Init::debug`.
pub const DiagnosticFlags_Verbose: DiagnosticFlags                = 0x00000001;

/// Enable GPU-based validation (D3D12 GPU-based validation, Vulkan GPU-assisted
/// validation). Requires `Init::debug`.
pub const DiagnosticFlags_GpuValidation: DiagnosticFlags          = 0x00000002;

/// Enable queue synchronization validation (D3D12 synchronized command queue
/// validation, Vulkan synchronization validation). Requires `Init::debug`.
pub const DiagnosticFlags_SyncValidation: DiagnosticFlags         = 0x00000004;

/// Wait for the GPU to finish each submitted command buffer before recording
/// the next one.
pub const DiagnosticFlags_Serialize: DiagnosticFlags              = 0x00000008;

/// Check that the type of every fragment shader output a draw call writes matches
/// the frame buffer attachment it's written to. Requires `Init::debug`.
pub const DiagnosticFlags_DrawValidation: DiagnosticFlags         = 0x00000010;

pub const BufferFlags = u16;
pub const BufferFlags_None: BufferFlags                   = 0x0000;

/// Buffer will be read by shader.
pub const BufferFlags_ComputeRead: BufferFlags            = 0x0100;

/// Buffer will be used for writing.
pub const BufferFlags_ComputeWrite: BufferFlags           = 0x0200;

/// Buffer will be used for storing draw indirect commands.
pub const BufferFlags_DrawIndirect: BufferFlags           = 0x0400;

/// Allow dynamic index/vertex buffer resize during update.
pub const BufferFlags_AllowResize: BufferFlags            = 0x0800;

/// Index buffer contains 32-bit indices.
pub const BufferFlags_Index32: BufferFlags                = 0x1000;
pub const BufferFlags_ComputeReadWrite: BufferFlags       = 0x0300;

pub const TextureFlags = u64;
pub const TextureFlags_None: TextureFlags                   = 0x0000000000000000;

/// Texture will be used for MSAA sampling.
pub const TextureFlags_MsaaSample: TextureFlags             = 0x0000000800000000;

/// Render target no MSAA.
pub const TextureFlags_Rt: TextureFlags                     = 0x0000001000000000;

/// Texture will be used for compute write.
pub const TextureFlags_ComputeWrite: TextureFlags           = 0x0000100000000000;

/// Sample texture as sRGB.
pub const TextureFlags_Srgb: TextureFlags                   = 0x0000200000000000;

/// Texture will be used as blit destination.
pub const TextureFlags_BlitDst: TextureFlags                = 0x0000400000000000;

/// Texture will be used for read back from GPU.
pub const TextureFlags_ReadBack: TextureFlags               = 0x0000800000000000;

/// Render target's contents are kept only within a render pass:
/// not loaded, not stored (a multisampled one is still resolved).
/// Its memory is not allocated where the renderer can do without it.
pub const TextureFlags_RtTransient: TextureFlags            = 0x0000010000000000;

/// Texture is shared with other device or other process.
pub const TextureFlags_ExternalShared: TextureFlags         = 0x0001000000000000;

/// Texture may be sampled and rendered with either sRGB-ness,
/// not just the one implied by its format. Every bind and
/// attachment must then state the encoding it wants (see
/// `BGFX_SAMPLER_SRGB`, `BGFX_ATTACHMENT_SRGB`). Costs nothing
/// until used, but may disable texture compression on some
/// hardware.
pub const TextureFlags_SrgbMutable: TextureFlags            = 0x0040000000000000;
pub const TextureFlags_ReservedShift: TextureFlags          = 60;
pub const TextureFlags_ReservedMask: TextureFlags           = 0xf000000000000000;

/// Render target MSAAx2 mode.
pub const TextureFlags_RtMsaaX2: TextureFlags               = 0x0000002000000000;

/// Render target MSAAx4 mode.
pub const TextureFlags_RtMsaaX4: TextureFlags               = 0x0000003000000000;

/// Render target MSAAx8 mode.
pub const TextureFlags_RtMsaaX8: TextureFlags               = 0x0000004000000000;

/// Render target MSAAx16 mode.
pub const TextureFlags_RtMsaaX16: TextureFlags              = 0x0000005000000000;
pub const TextureFlags_RtMsaaShift: TextureFlags            = 36;
pub const TextureFlags_RtMsaaMask: TextureFlags             = 0x0000007000000000;

/// Render target will be used for writing
pub const TextureFlags_RtWriteOnly: TextureFlags            = 0x0000008000000000;
pub const TextureFlags_RtShift: TextureFlags                = 36;
pub const TextureFlags_RtMask: TextureFlags                 = 0x000000f000000000;
pub const TextureFlags_MipCountShift: TextureFlags          = 49;
pub const TextureFlags_MipCountMask: TextureFlags           = 0x003e000000000000;

pub const SamplerFlags = u32;
/// Wrap U mode: Mirror
pub const SamplerFlags_UMirror: SamplerFlags                = 0x00000001;

/// Wrap U mode: Clamp
pub const SamplerFlags_UClamp: SamplerFlags                 = 0x00000002;

/// Wrap U mode: Border
pub const SamplerFlags_UBorder: SamplerFlags                = 0x00000003;
pub const SamplerFlags_UShift: SamplerFlags                 = 0;
pub const SamplerFlags_UMask: SamplerFlags                  = 0x00000003;

/// Wrap V mode: Mirror
pub const SamplerFlags_VMirror: SamplerFlags                = 0x00000004;

/// Wrap V mode: Clamp
pub const SamplerFlags_VClamp: SamplerFlags                 = 0x00000008;

/// Wrap V mode: Border
pub const SamplerFlags_VBorder: SamplerFlags                = 0x0000000c;
pub const SamplerFlags_VShift: SamplerFlags                 = 2;
pub const SamplerFlags_VMask: SamplerFlags                  = 0x0000000c;

/// Wrap W mode: Mirror
pub const SamplerFlags_WMirror: SamplerFlags                = 0x00000010;

/// Wrap W mode: Clamp
pub const SamplerFlags_WClamp: SamplerFlags                 = 0x00000020;

/// Wrap W mode: Border
pub const SamplerFlags_WBorder: SamplerFlags                = 0x00000030;
pub const SamplerFlags_WShift: SamplerFlags                 = 4;
pub const SamplerFlags_WMask: SamplerFlags                  = 0x00000030;

/// Min sampling mode: Point
pub const SamplerFlags_MinPoint: SamplerFlags               = 0x00000040;

/// Min sampling mode: Anisotropic
pub const SamplerFlags_MinAnisotropic: SamplerFlags         = 0x00000080;
pub const SamplerFlags_MinShift: SamplerFlags               = 6;
pub const SamplerFlags_MinMask: SamplerFlags                = 0x000000c0;

/// Mag sampling mode: Point
pub const SamplerFlags_MagPoint: SamplerFlags               = 0x00000100;

/// Mag sampling mode: Anisotropic
pub const SamplerFlags_MagAnisotropic: SamplerFlags         = 0x00000200;
pub const SamplerFlags_MagShift: SamplerFlags               = 8;
pub const SamplerFlags_MagMask: SamplerFlags                = 0x00000300;

/// Mip sampling mode: Point
pub const SamplerFlags_MipPoint: SamplerFlags               = 0x00000400;
pub const SamplerFlags_MipShift: SamplerFlags               = 10;
pub const SamplerFlags_MipMask: SamplerFlags                = 0x00000400;

/// Compare when sampling depth texture: less.
pub const SamplerFlags_CompareLess: SamplerFlags            = 0x00010000;

/// Compare when sampling depth texture: less or equal.
pub const SamplerFlags_CompareLequal: SamplerFlags          = 0x00020000;

/// Compare when sampling depth texture: equal.
pub const SamplerFlags_CompareEqual: SamplerFlags           = 0x00030000;

/// Compare when sampling depth texture: greater or equal.
pub const SamplerFlags_CompareGequal: SamplerFlags          = 0x00040000;

/// Compare when sampling depth texture: greater.
pub const SamplerFlags_CompareGreater: SamplerFlags         = 0x00050000;

/// Compare when sampling depth texture: not equal.
pub const SamplerFlags_CompareNotequal: SamplerFlags        = 0x00060000;

/// Compare when sampling depth texture: never.
pub const SamplerFlags_CompareNever: SamplerFlags           = 0x00070000;

/// Compare when sampling depth texture: always.
pub const SamplerFlags_CompareAlways: SamplerFlags          = 0x00080000;
pub const SamplerFlags_CompareShift: SamplerFlags           = 16;
pub const SamplerFlags_CompareMask: SamplerFlags            = 0x000f0000;
pub const SamplerFlags_BorderColorShift: SamplerFlags       = 24;
pub const SamplerFlags_BorderColorMask: SamplerFlags        = 0x0f000000;
pub const SamplerFlags_ReservedShift: SamplerFlags          = 28;
pub const SamplerFlags_ReservedMask: SamplerFlags           = 0xf0000000;
pub const SamplerFlags_None: SamplerFlags                   = 0x00000000;

/// Sample stencil instead of depth.
pub const SamplerFlags_SampleStencil: SamplerFlags          = 0x00100000;

/// Sample with sRGB conversion; absence of this flag samples
/// without it. Only affects textures created
/// `BGFX_TEXTURE_SRGB_MUTABLE`, which must state the encoding
/// explicitly on every bind; ignored for any other texture.
pub const SamplerFlags_Srgb: SamplerFlags                   = 0x00200000;
pub const SamplerFlags_Point: SamplerFlags                  = 0x00000540;
pub const SamplerFlags_UvwMirror: SamplerFlags              = 0x00000015;
pub const SamplerFlags_UvwClamp: SamplerFlags               = 0x0000002a;
pub const SamplerFlags_UvwBorder: SamplerFlags              = 0x0000003f;
pub const SamplerFlags_BitsMask: SamplerFlags               = 0x000f07ff;

pub const ResetFlags = u32;
/// Enable 2x MSAA.
pub const ResetFlags_MsaaX2: ResetFlags                 = 0x00000010;

/// Enable 4x MSAA.
pub const ResetFlags_MsaaX4: ResetFlags                 = 0x00000020;

/// Enable 8x MSAA.
pub const ResetFlags_MsaaX8: ResetFlags                 = 0x00000030;

/// Enable 16x MSAA.
pub const ResetFlags_MsaaX16: ResetFlags                = 0x00000040;
pub const ResetFlags_MsaaShift: ResetFlags              = 4;
pub const ResetFlags_MsaaMask: ResetFlags               = 0x00000070;

/// No reset flags.
pub const ResetFlags_None: ResetFlags                   = 0x00000000;

/// Not supported yet.
pub const ResetFlags_Fullscreen: ResetFlags             = 0x00000001;

/// Enable V-Sync.
pub const ResetFlags_Vsync: ResetFlags                  = 0x00000080;

/// Turn on/off max anisotropy.
pub const ResetFlags_Maxanisotropy: ResetFlags          = 0x00000100;

/// Begin screen capture.
pub const ResetFlags_Capture: ResetFlags                = 0x00000200;

/// Flush rendering after submitting to GPU.
pub const ResetFlags_FlushAfterRender: ResetFlags       = 0x00002000;

/// This flag specifies where flip occurs. Default behaviour is that flip occurs
/// before rendering new frame. This flag only has effect when `BGFX_CONFIG_MULTITHREADED=0`.
pub const ResetFlags_FlipAfterRender: ResetFlags        = 0x00004000;

/// Enable sRGB backbuffer.
pub const ResetFlags_SrgbBackbuffer: ResetFlags         = 0x00008000;

/// Enable HDR10 rendering.
pub const ResetFlags_Hdr10: ResetFlags                  = 0x00010000;

/// Enable HiDPI rendering.
pub const ResetFlags_Hidpi: ResetFlags                  = 0x00020000;

/// Suspend rendering.
pub const ResetFlags_Suspend: ResetFlags                = 0x00080000;

/// Transparent backbuffer. Availability depends on: `BGFX_CAPS_TRANSPARENT_BACKBUFFER`.
pub const ResetFlags_TransparentBackbuffer: ResetFlags  = 0x00100000;

/// Enable low latency mode (NVIDIA Reflex). Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
pub const ResetFlags_LowLatencyOn: ResetFlags           = 0x00000400;

/// Enable low latency mode, and keep GPU clocks high even when GPU is mostly idle. Availability depends on: `BGFX_CAPS_LOW_LATENCY`.
pub const ResetFlags_LowLatencyBoost: ResetFlags        = 0x00000800;
pub const ResetFlags_LowLatencyShift: ResetFlags        = 10;
pub const ResetFlags_LowLatencyMask: ResetFlags         = 0x00000c00;
pub const ResetFlags_FullscreenShift: ResetFlags        = 0;
pub const ResetFlags_FullscreenMask: ResetFlags         = 0x00000001;
pub const ResetFlags_ReservedShift: ResetFlags          = 31;
pub const ResetFlags_ReservedMask: ResetFlags           = 0x80000000;

pub const SwapChainFlags = u32;
/// Enable 2x MSAA.
pub const SwapChainFlags_MsaaX2: SwapChainFlags                 = 0x00000010;

/// Enable 4x MSAA.
pub const SwapChainFlags_MsaaX4: SwapChainFlags                 = 0x00000020;

/// Enable 8x MSAA.
pub const SwapChainFlags_MsaaX8: SwapChainFlags                 = 0x00000030;

/// Enable 16x MSAA.
pub const SwapChainFlags_MsaaX16: SwapChainFlags                = 0x00000040;
pub const SwapChainFlags_MsaaShift: SwapChainFlags              = 4;
pub const SwapChainFlags_MsaaMask: SwapChainFlags               = 0x00000070;

/// No swap chain flags.
pub const SwapChainFlags_None: SwapChainFlags                   = 0x00000000;

/// Not supported yet.
pub const SwapChainFlags_Fullscreen: SwapChainFlags             = 0x00000001;

/// Enable sRGB backbuffer.
pub const SwapChainFlags_SrgbBackbuffer: SwapChainFlags         = 0x00008000;

/// Enable HDR10 rendering.
pub const SwapChainFlags_Hdr10: SwapChainFlags                  = 0x00010000;

/// Enable HiDPI rendering.
pub const SwapChainFlags_Hidpi: SwapChainFlags                  = 0x00020000;

/// Transparent backbuffer. Availability depends on: `BGFX_CAPS_TRANSPARENT_BACKBUFFER`.
pub const SwapChainFlags_TransparentBackbuffer: SwapChainFlags  = 0x00100000;
pub const SwapChainFlags_FullscreenShift: SwapChainFlags        = 0;
pub const SwapChainFlags_FullscreenMask: SwapChainFlags         = 0x00000001;

pub const CapsFlags = u64;
/// Blend independent is supported.
pub const CapsFlags_BlendIndependent: CapsFlags       = 0x0000000000000001;

/// Compute shaders are supported.
pub const CapsFlags_Compute: CapsFlags                = 0x0000000000000002;

/// Conservative rasterization is supported.
pub const CapsFlags_ConservativeRaster: CapsFlags     = 0x0000000000000004;

/// Draw indirect is supported.
pub const CapsFlags_DrawIndirect: CapsFlags           = 0x0000000000000008;

/// Draw indirect with indirect count is supported.
pub const CapsFlags_DrawIndirectCount: CapsFlags      = 0x0000000000000010;

/// Fragment ordering is available in fragment shader.
pub const CapsFlags_FragmentOrdering: CapsFlags       = 0x0000000000000020;

/// Graphics debugger is present.
pub const CapsFlags_GraphicsDebugger: CapsFlags       = 0x0000000000000040;

/// HDR10 rendering is supported.
pub const CapsFlags_Hdr10: CapsFlags                  = 0x0000000000000080;

/// Image Read/Write is supported.
pub const CapsFlags_ImageRw: CapsFlags                = 0x0000000000000100;

/// 32-bit indices are supported.
pub const CapsFlags_Index32: CapsFlags                = 0x0000000000000200;

/// Low latency mode (NVIDIA Reflex) is supported.
pub const CapsFlags_LowLatency: CapsFlags             = 0x0000000000000400;

/// PrimitiveID is available in fragment shader.
pub const CapsFlags_PrimitiveId: CapsFlags            = 0x0000000000000800;

/// Renderer is on separate thread.
pub const CapsFlags_RendererMultithreaded: CapsFlags  = 0x0000000000001000;

/// 16-bit floats are supported in shaders.
pub const CapsFlags_ShaderF16: CapsFlags              = 0x0000000000002000;

/// Multiple windows are supported.
pub const CapsFlags_SwapChain: CapsFlags              = 0x0000000000004000;

/// Transient textures whose uses don't overlap share memory.
pub const CapsFlags_TextureAliasing: CapsFlags        = 0x0000000000008000;

/// Cubemap texture array is supported.
pub const CapsFlags_TextureCubeArray: CapsFlags       = 0x0000000000010000;

/// CPU direct access to GPU texture memory.
pub const CapsFlags_TextureDirectAccess: CapsFlags    = 0x0000000000020000;

/// External texture is supported.
pub const CapsFlags_TextureExternal: CapsFlags        = 0x0000000000040000;

/// External shared texture is supported.
pub const CapsFlags_TextureExternalShared: CapsFlags  = 0x0000000000080000;

/// Transparent back buffer supported.
pub const CapsFlags_TransparentBackbuffer: CapsFlags  = 0x0000000000100000;

/// Variable Rate Shading
pub const CapsFlags_VariableRateShading: CapsFlags    = 0x0000000000200000;

/// Vertex attribute 10_10_10_2 is supported.
pub const CapsFlags_VertexAttribUint10: CapsFlags     = 0x0000000000400000;

/// Hardware video decode is supported.
pub const CapsFlags_VideoDecode: CapsFlags            = 0x0000000000800000;

/// Viewport layer is available in vertex shader.
pub const CapsFlags_ViewportLayerArray: CapsFlags     = 0x0000000001000000;

pub const CapsFormatFlags = u32;
/// Texture format is not supported.
pub const CapsFormatFlags_TextureNone: CapsFormatFlags            = 0x00000000;

/// Texture format is supported.
pub const CapsFormatFlags_Texture2D: CapsFormatFlags              = 0x00000001;

/// Texture as sRGB format is supported.
pub const CapsFormatFlags_Texture2DSrgb: CapsFormatFlags          = 0x00000002;

/// Texture format is emulated.
pub const CapsFormatFlags_Texture2DEmulated: CapsFormatFlags      = 0x00000004;

/// Texture format is supported.
pub const CapsFormatFlags_Texture3D: CapsFormatFlags              = 0x00000008;

/// Texture as sRGB format is supported.
pub const CapsFormatFlags_Texture3DSrgb: CapsFormatFlags          = 0x00000010;

/// Texture format is emulated.
pub const CapsFormatFlags_Texture3DEmulated: CapsFormatFlags      = 0x00000020;

/// Texture format is supported.
pub const CapsFormatFlags_TextureCube: CapsFormatFlags            = 0x00000040;

/// Texture as sRGB format is supported.
pub const CapsFormatFlags_TextureCubeSrgb: CapsFormatFlags        = 0x00000080;

/// Texture format is emulated.
pub const CapsFormatFlags_TextureCubeEmulated: CapsFormatFlags    = 0x00000100;

/// Texture format can be used from vertex shader.
pub const CapsFormatFlags_TextureVertex: CapsFormatFlags          = 0x00000200;

/// Texture format can be used as image and read from.
pub const CapsFormatFlags_TextureImageRead: CapsFormatFlags       = 0x00000400;

/// Texture format can be used as image and written to.
pub const CapsFormatFlags_TextureImageWrite: CapsFormatFlags      = 0x00000800;

/// Texture format can be used as frame buffer.
pub const CapsFormatFlags_TextureFramebuffer: CapsFormatFlags     = 0x00001000;

/// Texture can be sampled as MSAA.
pub const CapsFormatFlags_TextureMsaa: CapsFormatFlags            = 0x00002000;

/// Texture format supports auto-generated mips.
pub const CapsFormatFlags_TextureMipAutogen: CapsFormatFlags      = 0x00004000;

/// Texture format can be used as back buffer format.
pub const CapsFormatFlags_TextureBackbuffer: CapsFormatFlags      = 0x00008000;

/// Texture format can be used as video decode destination.
pub const CapsFormatFlags_TextureVideoDecodeDst: CapsFormatFlags  = 0x00010000;

/// Texture format can be used as MSAA frame buffer with 2 samples.
pub const CapsFormatFlags_TextureFramebufferMsaaX2: CapsFormatFlags = 0x00020000;

/// Texture format can be used as MSAA frame buffer with 4 samples.
pub const CapsFormatFlags_TextureFramebufferMsaaX4: CapsFormatFlags = 0x00040000;

/// Texture format can be used as MSAA frame buffer with 8 samples.
pub const CapsFormatFlags_TextureFramebufferMsaaX8: CapsFormatFlags = 0x00080000;

/// Texture format can be used as MSAA frame buffer with 16 samples.
pub const CapsFormatFlags_TextureFramebufferMsaaX16: CapsFormatFlags = 0x00100000;

/// Texture format can be used as MSAA frame buffer with any sample count.
pub const CapsFormatFlags_TextureFramebufferMsaa: CapsFormatFlags = 0x001e0000;

pub const CapsVideoCodecFlags = u32;
/// Video codec is not supported.
pub const CapsVideoCodecFlags_None: CapsVideoCodecFlags                   = 0x00000000;

/// 8-bit sample depth is supported.
pub const CapsVideoCodecFlags_Bit8: CapsVideoCodecFlags                   = 0x00000001;

/// 10-bit sample depth is supported.
pub const CapsVideoCodecFlags_Bit10: CapsVideoCodecFlags                  = 0x00000002;

/// 12-bit sample depth is supported.
pub const CapsVideoCodecFlags_Bit12: CapsVideoCodecFlags                  = 0x00000004;

/// 4:2:0 chroma subsampling is supported.
pub const CapsVideoCodecFlags_Chroma420: CapsVideoCodecFlags              = 0x00000008;

/// 4:2:2 chroma subsampling is supported.
pub const CapsVideoCodecFlags_Chroma422: CapsVideoCodecFlags              = 0x00000010;

/// 4:4:4 chroma subsampling is supported.
pub const CapsVideoCodecFlags_Chroma444: CapsVideoCodecFlags              = 0x00000020;

pub const VideoDecoderInitFlags = u32;
/// No flags.
pub const VideoDecoderInitFlags_None: VideoDecoderInitFlags                   = 0x00000000;

/// Cache submitted access units in driver-managed memory keyed by `ptsUs` so the
/// presentation clock can revisit / loop without re-streaming. The cache is
/// unbounded: the app picks the total cache size implicitly by choosing how
/// many access units to submit. Without this flag access units are decoded once
/// and dropped (streaming default).
pub const VideoDecoderInitFlags_Retain: VideoDecoderInitFlags                 = 0x00000001;

pub const VideoDecodeFrameFlags = u32;
/// No flags.
pub const VideoDecodeFrameFlags_None: VideoDecodeFrameFlags                   = 0x00000000;

/// First batch after a position change. The first access unit must be a clean IDR.
/// Driver flushes its DPB, queued access units, and reorder pool before decoding;
/// subsequent `presentationTimeUs` values may land anywhere (monotonicity is only
/// required between non-`Set` ticks).
pub const VideoDecodeFrameFlags_Set: VideoDecodeFrameFlags                    = 0x00000001;

/// Skip the picker dispatch for this call. Useful while bulk-loading access units
/// so the displayed picture isn't churned mid-load.
pub const VideoDecodeFrameFlags_NoBlit: VideoDecodeFrameFlags                 = 0x00000002;

/// Marks the last access unit of the clip; permits eager pre-decode in idle time
/// and lets the picker emit the final frame without lookahead stalling.
pub const VideoDecodeFrameFlags_Final: VideoDecodeFrameFlags                  = 0x00000004;

/// When `presentationTimeUs` runs past the highest cached `ptsUs`, the picker
/// wraps modulo the cached pts range. Without this flag the picker freezes on
/// the last displayable picture.
pub const VideoDecodeFrameFlags_Loop: VideoDecodeFrameFlags                   = 0x00000008;

pub const AttachmentFlags = u32;
/// No attachment flags.
pub const AttachmentFlags_None: AttachmentFlags                   = 0x00000000;

/// Auto-generate mip maps on resolve.
pub const AttachmentFlags_AutoGenMips: AttachmentFlags            = 0x00000001;

/// Bind the depth aspect read-only (read-only depth-stencil view) so the
/// attachment can be sampled as a texture in the same pass.
pub const AttachmentFlags_ReadOnlyDepth: AttachmentFlags          = 0x00000002;

/// Bind the stencil aspect read-only.
pub const AttachmentFlags_ReadOnlyStencil: AttachmentFlags        = 0x00000004;

/// Render with sRGB conversion; absence of this flag renders without
/// it. Only affects textures created `BGFX_TEXTURE_SRGB_MUTABLE`,
/// which must state the encoding explicitly on every attachment;
/// ignored for any other texture.
pub const AttachmentFlags_Srgb: AttachmentFlags                   = 0x00000008;

pub const PciIdFlags = u16;
/// Autoselect adapter.
pub const PciIdFlags_None: PciIdFlags                   = 0x0000;

/// Software rasterizer.
pub const PciIdFlags_SoftwareRasterizer: PciIdFlags     = 0x0001;

/// AMD adapter.
pub const PciIdFlags_Amd: PciIdFlags                    = 0x1002;

/// Apple adapter.
pub const PciIdFlags_Apple: PciIdFlags                  = 0x106b;

/// ARM adapter.
pub const PciIdFlags_Arm: PciIdFlags                    = 0x13b5;

/// Google adapter.
pub const PciIdFlags_Google: PciIdFlags                 = 0x1ae0;

/// Imagination adapter.
pub const PciIdFlags_Imagination: PciIdFlags            = 0x1010;

/// Intel adapter.
pub const PciIdFlags_Intel: PciIdFlags                  = 0x8086;

/// Microsoft adapter.
pub const PciIdFlags_Microsoft: PciIdFlags              = 0x1414;

/// NVIDIA adapter.
pub const PciIdFlags_Nvidia: PciIdFlags                 = 0x10de;

/// Qualcomm adapter.
pub const PciIdFlags_Qualcomm: PciIdFlags               = 0x5143;

pub const CubeMapFlags = u32;
/// Cubemap +x.
pub const CubeMapFlags_PositiveX: CubeMapFlags              = 0x00000000;

/// Cubemap -x.
pub const CubeMapFlags_NegativeX: CubeMapFlags              = 0x00000001;

/// Cubemap +y.
pub const CubeMapFlags_PositiveY: CubeMapFlags              = 0x00000002;

/// Cubemap -y.
pub const CubeMapFlags_NegativeY: CubeMapFlags              = 0x00000003;

/// Cubemap +z.
pub const CubeMapFlags_PositiveZ: CubeMapFlags              = 0x00000004;

/// Cubemap -z.
pub const CubeMapFlags_NegativeZ: CubeMapFlags              = 0x00000005;

pub const FrameFlags = u32;
/// No frame flags.
pub const FrameFlags_None: FrameFlags                   = 0x00000000;

/// Capture frame with graphics debugger.
pub const FrameFlags_DebugCapture: FrameFlags           = 0x00000001;

/// Discard all draw calls.
pub const FrameFlags_Discard: FrameFlags                = 0x00000002;

/// Execute all rendering commands without presenting the backbuffer.
pub const FrameFlags_Flush: FrameFlags                  = 0x00000004;

pub const Fatal = enum(c_int) {
    DebugCheck,
    InvalidShader,
    UnableToInitialize,
    UnableToCreateTexture,
    DeviceLost,

    Count
};

pub const RendererType = enum(c_int) {
    /// No rendering.
    Noop,

    /// AGC
    Agc,

    /// Direct3D 11.0
    Direct3D11,

    /// Direct3D 12.0
    Direct3D12,

    /// GNM
    Gnm,

    /// Metal
    Metal,

    /// NVN
    Nvn,

    /// OpenGL ES 3.0+
    OpenGLES,

    /// OpenGL 4.3+
    OpenGL,

    /// Vulkan
    Vulkan,

    /// WebGPU
    WebGPU,

    Count
};

pub const Access = enum(c_int) {
    /// Read.
    Read,

    /// Write.
    Write,

    /// Read and write.
    ReadWrite,

    Count
};

pub const Attrib = enum(c_int) {
    /// a_position
    Position,

    /// a_normal
    Normal,

    /// a_tangent
    Tangent,

    /// a_bitangent
    Bitangent,

    /// a_color0
    Color0,

    /// a_color1
    Color1,

    /// a_color2
    Color2,

    /// a_color3
    Color3,

    /// a_indices
    Indices,

    /// a_weight
    Weight,

    /// a_texcoord0
    TexCoord0,

    /// a_texcoord1
    TexCoord1,

    /// a_texcoord2
    TexCoord2,

    /// a_texcoord3
    TexCoord3,

    /// a_texcoord4
    TexCoord4,

    /// a_texcoord5
    TexCoord5,

    /// a_texcoord6
    TexCoord6,

    /// a_texcoord7
    TexCoord7,

    /// a_texcoord8
    TexCoord8,

    /// a_texcoord9
    TexCoord9,

    /// a_texcoord10
    TexCoord10,

    /// a_texcoord11
    TexCoord11,

    /// a_texcoord12
    TexCoord12,

    /// a_texcoord13
    TexCoord13,

    /// a_texcoord14
    TexCoord14,

    /// a_texcoord15
    TexCoord15,

    Count
};

pub const AttribType = enum(c_int) {
    /// Int8
    Int8,

    /// Uint8
    Uint8,

    /// Uint10, availability depends on: `BGFX_CAPS_VERTEX_ATTRIB_UINT10`.
    Uint10,

    /// Int16
    Int16,

    /// Uint16
    Uint16,

    /// Half.
    Half,

    /// Float
    Float,

    /// Int32
    Int32,

    /// Uint32
    Uint32,

    Count
};

pub const TextureFormat = enum(c_int) {
    /// Block Compression 1. 5-bit R, 6-bit G, 5-bit B, 1-bit A. 4 BPP.
    BC1,

    /// Block Compression 2. 5-bit R, 6-bit G, 5-bit B, 4-bit explicit A. 8 BPP.
    BC2,

    /// Block Compression 3. 5-bit R, 6-bit G, 5-bit B, 8-bit interpolated A. 8 BPP.
    BC3,

    /// Block Compression 4. Single 8-bit red channel, unsigned normalized. 4 BPP.
    BC4,

    /// Block Compression 4. Single 8-bit red channel, signed normalized. 4 BPP.
    BC4S,

    /// Block Compression 5. Two 8-bit channels (RG), unsigned normalized. 8 BPP.
    BC5,

    /// Block Compression 5. Two 8-bit channels (RG), signed normalized. 8 BPP.
    BC5S,

    /// Block Compression 6H. Three 16-bit floating-point channels (RGB), HDR. 8 BPP.
    BC6H,

    /// Block Compression 6H. Three 16-bit unsigned floating-point channels (RGB), HDR. 8 BPP.
    BC6HU,

    /// RGB 4-7 bits per color channel, 0-8 bits alpha. Block Compression 7. High-quality RGBA, 4-7 bits per color, 0-8 bits alpha. 8 BPP.
    BC7,

    /// Ericsson Texture Compression 1. 8-bit per channel RGB. 4 BPP.
    ETC1,

    /// Ericsson Texture Compression 2. 8-bit per channel RGB. 4 BPP.
    ETC2,

    /// Ericsson Texture Compression 2 with full alpha. 8-bit per channel RGBA. 8 BPP.
    ETC2A,

    /// Ericsson Texture Compression 2 with 1-bit punch-through alpha. 4 BPP.
    ETC2A1,

    /// ETC2 Alpha Compression, single 11-bit red channel, unsigned normalized. 4 BPP.
    EACR11,

    /// ETC2 Alpha Compression, single 11-bit red channel, signed normalized. 4 BPP.
    EACR11S,

    /// ETC2 Alpha Compression, two 11-bit channels (RG), unsigned normalized. 8 BPP.
    EACRG11,

    /// ETC2 Alpha Compression, two 11-bit channels (RG), signed normalized. 8 BPP.
    EACRG11S,

    /// PowerVR Texture Compression v1. 3-channel RGB. 2 BPP.
    PTC12,

    /// PowerVR Texture Compression v1. 3-channel RGB. 4 BPP.
    PTC14,

    /// PowerVR Texture Compression v1. 4-channel RGBA. 2 BPP.
    PTC12A,

    /// PowerVR Texture Compression v1. 4-channel RGBA. 4 BPP.
    PTC14A,

    /// PowerVR Texture Compression v2. 4-channel RGBA. 2 BPP.
    PTC22,

    /// PowerVR Texture Compression v2. 4-channel RGBA. 4 BPP.
    PTC24,

    /// AMD Texture Compression. 3-channel RGB. 4 BPP.
    ATC,

    /// AMD Texture Compression with explicit alpha. 4-channel RGBA. 8 BPP.
    ATCE,

    /// AMD Texture Compression with interpolated alpha. 4-channel RGBA. 8 BPP.
    ATCI,

    /// Adaptive Scalable Texture Compression, 4x4 block, RGBA. 8.00 BPP.
    ASTC4x4,

    /// Adaptive Scalable Texture Compression, 5x4 block, RGBA. 6.40 BPP.
    ASTC5x4,

    /// Adaptive Scalable Texture Compression, 5x5 block, RGBA. 5.12 BPP.
    ASTC5x5,

    /// Adaptive Scalable Texture Compression, 6x5 block, RGBA. 4.27 BPP.
    ASTC6x5,

    /// Adaptive Scalable Texture Compression, 6x6 block, RGBA. 3.56 BPP.
    ASTC6x6,

    /// Adaptive Scalable Texture Compression, 8x5 block, RGBA. 3.20 BPP.
    ASTC8x5,

    /// Adaptive Scalable Texture Compression, 8x6 block, RGBA. 2.67 BPP.
    ASTC8x6,

    /// Adaptive Scalable Texture Compression, 8x8 block, RGBA. 2.00 BPP.
    ASTC8x8,

    /// Adaptive Scalable Texture Compression, 10x5 block, RGBA. 2.56 BPP.
    ASTC10x5,

    /// Adaptive Scalable Texture Compression, 10x6 block, RGBA. 2.13 BPP.
    ASTC10x6,

    /// Adaptive Scalable Texture Compression, 10x8 block, RGBA. 1.60 BPP.
    ASTC10x8,

    /// Adaptive Scalable Texture Compression, 10x10 block, RGBA. 1.28 BPP.
    ASTC10x10,

    /// Adaptive Scalable Texture Compression, 12x10 block, RGBA. 1.07 BPP.
    ASTC12x10,

    /// Adaptive Scalable Texture Compression, 12x12 block, RGBA. 0.89 BPP.
    ASTC12x12,

    /// Compressed formats above.
    Unknown,

    /// 1-bit single-channel red. Monochrome, 1-bit per pixel. 1 BPP.
    R1,

    /// 8-bit single-channel alpha, unsigned normalized. 8 BPP.
    A8,

    /// 8-bit single-channel red, unsigned normalized. 8 BPP.
    R8,

    /// 8-bit single-channel red, signed integer. 8 BPP.
    R8I,

    /// 8-bit single-channel red, unsigned integer. 8 BPP.
    R8U,

    /// 8-bit single-channel red, signed normalized. 8 BPP.
    R8S,

    /// 16-bit single-channel red, unsigned normalized. 16 BPP.
    R16,

    /// 16-bit single-channel red, signed integer. 16 BPP.
    R16I,

    /// 16-bit single-channel red, unsigned integer. 16 BPP.
    R16U,

    /// 16-bit single-channel red, half-precision floating point. 16 BPP.
    R16F,

    /// 16-bit single-channel red, signed normalized. 16 BPP.
    R16S,

    /// 32-bit single-channel red, signed integer. 32 BPP.
    R32I,

    /// 32-bit single-channel red, unsigned integer. 32 BPP.
    R32U,

    /// 32-bit single-channel red, full-precision floating point. 32 BPP.
    R32F,

    /// Two 8-bit channels (red, green), unsigned normalized. 16 BPP.
    RG8,

    /// Two 8-bit channels (red, green), signed integer. 16 BPP.
    RG8I,

    /// Two 8-bit channels (red, green), unsigned integer. 16 BPP.
    RG8U,

    /// Two 8-bit channels (red, green), signed normalized. 16 BPP.
    RG8S,

    /// Two 16-bit channels (red, green), unsigned normalized. 32 BPP.
    RG16,

    /// Two 16-bit channels (red, green), signed integer. 32 BPP.
    RG16I,

    /// Two 16-bit channels (red, green), unsigned integer. 32 BPP.
    RG16U,

    /// Two 16-bit channels (red, green), half-precision floating point. 32 BPP.
    RG16F,

    /// Two 16-bit channels (red, green), signed normalized. 32 BPP.
    RG16S,

    /// Two 32-bit channels (red, green), signed integer. 64 BPP.
    RG32I,

    /// Two 32-bit channels (red, green), unsigned integer. 64 BPP.
    RG32U,

    /// Two 32-bit channels (red, green), full-precision floating point. 64 BPP.
    RG32F,

    /// Three 8-bit channels (red, green, blue), unsigned normalized. 24 BPP.
    RGB8,

    /// Three 8-bit channels (red, green, blue), signed integer. 24 BPP.
    RGB8I,

    /// Three 8-bit channels (red, green, blue), unsigned integer. 24 BPP.
    RGB8U,

    /// Three 8-bit channels (red, green, blue), signed normalized. 24 BPP.
    RGB8S,

    /// Shared-exponent RGB. 9 bits per RGB channel with a shared 5-bit exponent, floating point. 32 BPP.
    RGB9E5F,

    /// Four 8-bit channels (blue, green, red, alpha), unsigned normalized. BGRA byte order. 32 BPP.
    BGRA8,

    /// Four 8-bit channels (red, green, blue, alpha), unsigned normalized. 32 BPP.
    RGBA8,

    /// Four 8-bit channels (red, green, blue, alpha), signed integer. 32 BPP.
    RGBA8I,

    /// Four 8-bit channels (red, green, blue, alpha), unsigned integer. 32 BPP.
    RGBA8U,

    /// Four 8-bit channels (red, green, blue, alpha), signed normalized. 32 BPP.
    RGBA8S,

    /// Four 16-bit channels (red, green, blue, alpha), unsigned normalized. 64 BPP.
    RGBA16,

    /// Four 16-bit channels (red, green, blue, alpha), signed integer. 64 BPP.
    RGBA16I,

    /// Four 16-bit channels (red, green, blue, alpha), unsigned integer. 64 BPP.
    RGBA16U,

    /// Four 16-bit channels (red, green, blue, alpha), half-precision floating point. 64 BPP.
    RGBA16F,

    /// Four 16-bit channels (red, green, blue, alpha), signed normalized. 64 BPP.
    RGBA16S,

    /// Four 32-bit channels (red, green, blue, alpha), signed integer. 128 BPP.
    RGBA32I,

    /// Four 32-bit channels (red, green, blue, alpha), unsigned integer. 128 BPP.
    RGBA32U,

    /// Four 32-bit channels (red, green, blue, alpha), full-precision floating point. 128 BPP.
    RGBA32F,

    /// Packed 16-bit, 5-bit blue, 6-bit green, 5-bit red. BGR byte order, unsigned normalized. 16 BPP.
    B5G6R5,

    /// Packed 16-bit, 5-bit red, 6-bit green, 5-bit blue. RGB byte order, unsigned normalized. 16 BPP.
    R5G6B5,

    /// Packed 16-bit, 4-bit per channel (blue, green, red, alpha). BGRA byte order, unsigned normalized. 16 BPP.
    BGRA4,

    /// Packed 16-bit, 4-bit per channel (red, green, blue, alpha), unsigned normalized. 16 BPP.
    RGBA4,

    /// Packed 16-bit, 5-bit blue, 5-bit green, 5-bit red, 1-bit alpha. BGRA byte order, unsigned normalized. 16 BPP.
    BGR5A1,

    /// Packed 16-bit, 5-bit red, 5-bit green, 5-bit blue, 1-bit alpha, unsigned normalized. 16 BPP.
    RGB5A1,

    /// Packed 32-bit, 10-bit red, 10-bit green, 10-bit blue, 2-bit alpha, unsigned normalized. 32 BPP.
    RGB10A2,

    /// Packed 32-bit, 10-bit red, 10-bit green, 10-bit blue, 2-bit alpha, unsigned integer. 32 BPP.
    RGB10A2U,

    /// Packed 32-bit, 11-bit red, 11-bit green, 10-bit blue, unsigned floating point. No alpha. 32 BPP.
    RG11B10F,

    /// Depth formats below.
    UnknownDepth,

    /// 16-bit depth, unsigned normalized. 16 BPP.
    D16,

    /// 24-bit depth, unsigned normalized (stored as 32-bit with 8 bits unused). 32 BPP.
    D24,

    /// 24-bit depth, unsigned normalized, with 8-bit stencil. 32 BPP.
    D24S8,

    /// 32-bit depth, unsigned normalized. 32 BPP.
    D32,

    /// 16-bit depth, floating point. 16 BPP.
    D16F,

    /// 24-bit depth, floating point (stored as 32-bit). 32 BPP.
    D24F,

    /// 32-bit depth, floating point. 32 BPP.
    D32F,

    /// 32-bit depth, floating point, with 8-bit stencil (stored as 64-bit). 64 BPP.
    D32FS8,

    /// 8-bit stencil only, no depth. 8 BPP.
    D0S8,

    Count
};

pub const UniformType = enum(c_int) {
    /// Sampler.
    Sampler,

    /// Reserved, do not use.
    End,

    /// 4 floats vector.
    Vec4,

    /// 3x3 matrix.
    Mat3,

    /// 4x4 matrix.
    Mat4,

    Count
};

pub const UniformFreq = enum(c_int) {
    /// Changing per draw call.
    Draw,

    /// Changing per view.
    View,

    /// Changing per frame.
    Frame,

    Count
};

pub const ColorSpace = enum(c_int) {
    /// sRGB: BT.709 primaries, sRGB transfer function.
    Srgb,

    /// Display P3: P3 primaries, D65 white point, sRGB transfer function.
    DisplayP3,

    /// scRGB: BT.709 primaries, linear. 1.0 is SDR white, values above it are
    /// brighter (HDR), values below 0.0 are colors outside of BT.709 gamut.
    /// Needs floating point color format (`TextureFormat::RGBA16F`).
    ScRgb,

    /// HDR10: BT.2020 primaries, SMPTE ST 2084 (PQ) transfer function. 1.0 is
    /// 10000 cd/m^2. Needs at least 10-bit color format (`TextureFormat::RGB10A2`).
    Bt2100Pq,

    /// HLG: BT.2020 primaries, ARIB STD-B67 (HLG) transfer function. Needs at
    /// least 10-bit color format (`TextureFormat::RGB10A2`).
    Bt2100Hlg,

    Count
};

pub const BackbufferRatio = enum(c_int) {
    /// Equal to the main window's backbuffer.
    Equal,

    /// One half size of the main window's backbuffer.
    Half,

    /// One quarter size of the main window's backbuffer.
    Quarter,

    /// One eighth size of the main window's backbuffer.
    Eighth,

    /// One sixteenth size of the main window's backbuffer.
    Sixteenth,

    /// Double size of the main window's backbuffer.
    Double,

    Count
};

pub const OcclusionQueryResult = enum(c_int) {
    /// Query failed test.
    Invisible,

    /// Query passed test.
    Visible,

    /// Query result is not available yet.
    NoResult,

    Count
};

pub const VideoCodec = enum(c_int) {
    /// H.264 / AVC.
    H264,

    /// H.265 / HEVC.
    H265,

    /// AV1.
    AV1,

    Count
};

pub const Topology = enum(c_int) {
    /// Triangle list.
    TriList,

    /// Triangle strip.
    TriStrip,

    /// Line list.
    LineList,

    /// Line strip.
    LineStrip,

    /// Point list.
    PointList,

    Count
};

pub const TopologyConvert = enum(c_int) {
    /// Flip winding order of triangle list.
    TriListFlipWinding,

    /// Flip winding order of triangle strip.
    TriStripFlipWinding,

    /// Convert triangle list to line list.
    TriListToLineList,

    /// Convert triangle strip to triangle list.
    TriStripToTriList,

    /// Convert line strip to line list.
    LineStripToLineList,

    Count
};

pub const TopologySort = enum(c_int) {
    DirectionFrontToBackMin,
    DirectionFrontToBackAvg,
    DirectionFrontToBackMax,
    DirectionBackToFrontMin,
    DirectionBackToFrontAvg,
    DirectionBackToFrontMax,
    DistanceFrontToBackMin,
    DistanceFrontToBackAvg,
    DistanceFrontToBackMax,
    DistanceBackToFrontMin,
    DistanceBackToFrontAvg,
    DistanceBackToFrontMax,

    Count
};

pub const ViewMode = enum(c_int) {
    /// Default sort order.
    Default,

    /// Sort in the same order in which submit calls were called.
    Sequential,

    /// Sort draw call depth in ascending order.
    DepthAscending,

    /// Sort draw call depth in descending order.
    DepthDescending,

    Count
};

pub const ViewStatsType = enum(c_int) {
    /// Blits submitted to the view.
    Blit,

    /// Compute dispatches submitted to the view.
    Compute,

    /// Draw calls submitted to the view.
    Draw,

    Count
};

pub const MemoryType = enum(c_int) {
    /// Textures, not render targets.
    Texture,

    /// Render target and depth stencil textures, their samples and resolved copies.
    RenderTarget,

    /// Vertex, index, dynamic, compute, indirect and transient buffers.
    Buffer,

    /// Uniform (constant) buffers.
    UniformBuffer,

    /// Upload and read back memory.
    Staging,

    /// Swap chains' back buffers.
    SwapChain,

    /// Descriptor heaps, query heaps, scratch, allocators' free and cached memory, and other renderer internals.
    Internal,

    Count
};

pub const ShadingRate = enum(c_int) {
    /// 1x1
    Rate1x1,

    /// 1x2
    Rate1x2,

    /// 2x1
    Rate2x1,

    /// 2x2
    Rate2x2,

    /// 2x4
    Rate2x4,

    /// 4x2
    Rate4x2,

    /// 4x4
    Rate4x4,

    Count
};

pub const NativeWindowHandleType = enum(c_int) {
    /// Platform default handle type (X11 on Linux).
    Default,

    /// Wayland.
    Wayland,

    Count
};

pub const RenderFrame = enum(c_int) {
    /// Renderer context is not created yet.
    NoContext,

    /// Renderer context is created and rendering.
    Render,

    /// Renderer context wait for main thread signal timed out without rendering.
    Timeout,

    /// Renderer context is getting destroyed.
    Exiting,

    Count
};

pub const Caps = extern struct {
    pub const GPU = extern struct {
        vendorId: u16,
        deviceId: u16,
    };

    pub const Limits = extern struct {
        maxDrawCalls: u32,
        maxBlits: u32,
        maxTextureSize: u32,
        maxTextureLayers: u32,
        maxViews: u32,
        maxFrameBuffers: u32,
        maxFBAttachments: u32,
        maxPrograms: u32,
        maxShaders: u32,
        maxTextures: u32,
        maxTextureSamplers: u32,
        maxComputeBindings: u32,
        maxVertexLayouts: u32,
        maxVertexStreams: u32,
        maxVertexAttributes: u32,
        maxInstanceData: u32,
        maxIndexBuffers: u32,
        maxVertexBuffers: u32,
        maxDynamicIndexBuffers: u32,
        maxDynamicVertexBuffers: u32,
        maxUniforms: u32,
        maxOcclusionQueries: u32,
        maxEncoders: u32,
        minResourceCbSize: u32,
        minTransientVbSize: u32,
        minTransientIbSize: u32,
        minUniformBufferSize: u32,
        minUniformCacheSize: u32,
        blitRowPitchAlign: u32,
        blitOffsetAlign: u32,
    };

        rendererType: RendererType,
        supported: u64,
        vendorId: u16,
        deviceId: u16,
        homogeneousDepth: bool,
        originBottomLeft: bool,
        numGPUs: u8,
        gpu: [4]GPU,
        limits: Limits,
        colorSpace: [5]bool,
        formats: [105]u32,
        codecs: [3]u32,
    };

    pub const InternalData = extern struct {
        caps: [*c]const Caps,
        context: ?*anyopaque,
        queue: ?*anyopaque,
    };

    pub const PlatformData = extern struct {
        context: ?*anyopaque,
        queue: ?*anyopaque,
        type: NativeWindowHandleType,
    };

    pub const SwapChain = extern struct {
        nwh: ?*anyopaque,
        ndt: ?*anyopaque,
        width: u32,
        height: u32,
        flags: u32,
        formatColor: TextureFormat,
        colorSpace: ColorSpace,
        formatDepthStencil: TextureFormat,
        depth: TextureHandle,
        numBackBuffers: u8,
        maxFrameLatency: u8,
    };

pub const Init = extern struct {
    pub const Limits = extern struct {
        maxEncoders: u16,
        numDrawCalls: u32,
        numDrawCallPeakFrames: u32,
        minViews: u32,
        minResourceCbSize: u32,
        minTransientVbSize: u32,
        minTransientIbSize: u32,
        minUniformBufferSize: u32,
        minUniformCacheSize: u32,
        numTransientKeepFrames: u32,
    };

        type: RendererType,
        backendType: RendererType,
        vendorId: u16,
        deviceId: u16,
        capabilities: u64,
        debug: bool,
        diagnostics: u32,
        profile: bool,
        fallback: bool,
        videoDecode: bool,
        platformData: PlatformData,
        swapChain: SwapChain,
        reset: u32,
        limits: Limits,
        callback: ?*anyopaque,
        allocator: ?*anyopaque,
    };

    pub const Memory = extern struct {
        data: [*c]u8,
        size: u32,
    };

    pub const TransientIndexBuffer = extern struct {
        data: [*c]u8,
        size: u32,
        startIndex: u32,
        handle: IndexBufferHandle,
        isIndex16: bool,
    };

    pub const TransientVertexBuffer = extern struct {
        data: [*c]u8,
        size: u32,
        startVertex: u32,
        stride: u16,
        handle: VertexBufferHandle,
        layoutHandle: VertexLayoutHandle,
    };

    pub const InstanceDataBuffer = extern struct {
        data: [*c]u8,
        size: u32,
        offset: u32,
        num: u32,
        stride: u16,
        handle: VertexBufferHandle,
    };

    pub const TextureRegion = extern struct {
        handle: TextureHandle,
        mip: u8,
        x: u16,
        y: u16,
        z: u16,
        width: u16,
        height: u16,
        depth: u16,
        /// Fill in the region of a plain 2D texture. `mip`, `z` and `depth` are left
        /// at zero, which addresses mip 0 of the only slice a 2D texture has.
        /// <param name="_handle">Texture handle.</param>
        /// <param name="_x">X position of the region.</param>
        /// <param name="_y">Y position of the region.</param>
        /// <param name="_width">Width of the region. 0 uses the rest of the mip from `_x`.</param>
        /// <param name="_height">Height of the region. 0 uses the rest of the mip from `_y`.</param>
        pub inline fn init(self: *TextureRegion, _handle: TextureHandle, _x: u16, _y: u16, _width: u16, _height: u16) void {
            return bgfx_texture_region_init(self, _handle, _x, _y, _width, _height);
        }
    };

    pub const BufferRegion = extern struct {
        handle: BufferHandle,
        offset: u32,
        size: u32,
        rowPitch: u32,
        slicePitch: u32,
        /// Fill `rowPitch`, `slicePitch` and `size` with the layout the backend copies
        /// fastest for `_texture`, and round `offset` up to `Caps::Limits::blitOffsetAlign`.
        /// `handle` is left untouched, so `size` can be used to create the buffer the
        /// region will point at.
        /// <param name="_texture">Texture region the buffer is copied to or from.</param>
        pub inline fn initTexture(self: *BufferRegion, _texture: [*c]const TextureRegion) void {
            return bgfx_buffer_region_init_texture(self, _texture);
        }
        /// Fill in the region a blit between two buffers copies. `rowPitch` and
        /// `slicePitch` are left at zero, since neither end of such a blit is a
        /// texture.
        /// <param name="_handle">Buffer handle.</param>
        /// <param name="_offset">Byte offset into the buffer.</param>
        /// <param name="_size">Number of bytes. 0 uses the rest of the buffer.</param>
        pub inline fn initBuffer(self: *BufferRegion, _handle: BufferHandle, _offset: u32, _size: u32) void {
            return bgfx_buffer_region_init_buffer(self, _handle, _offset, _size);
        }
    };

    pub const TextureInfo = extern struct {
        format: TextureFormat,
        storageSize: u32,
        width: u16,
        height: u16,
        depth: u16,
        numLayers: u16,
        numMips: u8,
        bitsPerPixel: u8,
        cubeMap: bool,
    };

    pub const VideoDecoderInit = extern struct {
        magic: u32,
        codec: VideoCodec,
        parameterSets: [*c]const u8,
        parameterSetsSize: u32,
        cachedAuBytes: u32,
        flags: u8,
    };

    pub const VideoDecoderAu = extern struct {
        size: u32,
        ptsUs: i64,
    };

    pub const VideoDecoderFrame = extern struct {
        magic: u32,
        bitstream: [*c]const u8,
        aus: [*c]const VideoDecoderAu,
        numAus: u32,
        presentationTimeUs: i64,
        flags: u8,
    };

    pub const UniformInfo = extern struct {
        name: [256]u8,
        type: UniformType,
        num: u16,
    };

    pub const Attachment = extern struct {
        access: Access,
        handle: TextureHandle,
        mip: u16,
        layer: u16,
        numLayers: u16,
        flags: u8,
        /// Init attachment.
        /// <param name="_handle">Render target texture handle.</param>
        /// <param name="_access">Access. See `Access::Enum`.</param>
        /// <param name="_layer">Cubemap side or depth layer/slice to use.</param>
        /// <param name="_numLayers">Number of texture layer/slice(s) in array to use.</param>
        /// <param name="_mip">Mip level.</param>
        /// <param name="_flags">Attachment flags. See: `BGFX_ATTACHMENT_*`</param>
        pub inline fn init(self: *Attachment, _handle: TextureHandle, _access: Access, _layer: u16, _numLayers: u16, _mip: u16, _flags: u8) void {
            return bgfx_attachment_init(self, _handle, _access, _layer, _numLayers, _mip, _flags);
        }
    };

    pub const Transform = extern struct {
        data: [*c]f32,
        num: u16,
    };

    pub const ViewStats = extern struct {
        name: [256]u8,
        view: ViewId,
        type: ViewStatsType,
        cpuTimeBegin: i64,
        cpuTimeEnd: i64,
        gpuTimeBegin: i64,
        gpuTimeEnd: i64,
        gpuFrameNum: u32,
        numCalls: u32,
    };

    pub const EncoderStats = extern struct {
        cpuTimeBegin: i64,
        cpuTimeEnd: i64,
    };

    pub const Stats = extern struct {
        cpuTimeFrame: i64,
        cpuTimeBegin: i64,
        cpuTimeEnd: i64,
        cpuTimerFreq: i64,
        gpuTimeBegin: i64,
        gpuTimeEnd: i64,
        gpuTimerFreq: i64,
        waitRender: i64,
        waitSubmit: i64,
        latencySleep: i64,
        latencyTotal: i64,
        latencySimulation: i64,
        latencyRenderSubmit: i64,
        latencyPresent: i64,
        latencyQueue: i64,
        latencyGpu: i64,
        numDraw: u32,
        numCompute: u32,
        numBlit: u32,
        numBlitRepack: u32,
        numDrawCallsPeak: u32,
        maxGpuLatency: u32,
        gpuFrameNum: u32,
        numDynamicIndexBuffers: u16,
        numDynamicVertexBuffers: u16,
        numFrameBuffers: u16,
        numIndexBuffers: u16,
        numOcclusionQueries: u16,
        numPrograms: u16,
        numShaders: u16,
        numTextures: u16,
        numUniforms: u16,
        numVertexBuffers: u16,
        numVertexLayouts: u16,
        textureMemoryUsed: i64,
        rtMemoryUsed: i64,
        transientVbUsed: i32,
        transientIbUsed: i32,
        numPrims: [5]u32,
        gpuMemoryMax: i64,
        gpuMemoryUsed: i64,
        width: u16,
        height: u16,
        textWidth: u16,
        textHeight: u16,
        numViewStats: u16,
        viewStats: [*c]ViewStats,
        numEncoders: u8,
        encoderStats: [*c]EncoderStats,
        transientTextureMemoryUsed: i64,
        transientTextureMemoryAliased: i64,
        memoryUsed: [7]i64,
    };

    pub const VertexLayout = extern struct {
        hash: u32,
        stride: u16,
        offset: [26]u16,
        attributes: [26]u16,
        /// Start VertexLayout.
        /// <param name="_rendererType">Renderer backend type. See: `bgfx::RendererType`</param>
        pub inline fn begin(self: *VertexLayout, _rendererType: RendererType) *VertexLayout {
            return bgfx_vertex_layout_begin(self, _rendererType);
        }
        /// Add attribute to VertexLayout.
        /// 
        /// @remarks Must be called between begin/end.
        /// 
        /// <param name="_attrib">Attribute semantics. See: `bgfx::Attrib`</param>
        /// <param name="_num">Number of elements 1, 2, 3 or 4.</param>
        /// <param name="_type">Element type.</param>
        /// <param name="_normalized">When using fixed point AttribType (f.e. Uint8) value will be normalized for vertex shader usage. When normalized is set to true, AttribType::Uint8 value in range 0-255 will be in range 0.0-1.0 in vertex shader.</param>
        /// <param name="_asInt">Packaging rule for vertexPack, vertexUnpack, and vertexConvert for AttribType::Uint8 and AttribType::Int16. Unpacking code must be implemented inside vertex shader.</param>
        pub inline fn add(self: *VertexLayout, _attrib: Attrib, _num: u8, _type: AttribType, _normalized: bool, _asInt: bool) *VertexLayout {
            return bgfx_vertex_layout_add(self, _attrib, _num, _type, _normalized, _asInt);
        }
        /// Decode attribute.
        /// <param name="_attrib">Attribute semantics. See: `bgfx::Attrib`</param>
        /// <param name="_num">Number of elements.</param>
        /// <param name="_type">Element type.</param>
        /// <param name="_normalized">Attribute is normalized.</param>
        /// <param name="_asInt">Attribute is packed as int.</param>
        pub inline fn decode(self: *const VertexLayout, _attrib: Attrib, _num: [*c]u8 , _type: [*c]AttribType, _normalized: [*c]bool, _asInt: [*c]bool) void {
            return bgfx_vertex_layout_decode(self, _attrib, _num, _type, _normalized, _asInt);
        }
        /// Skip `_num` bytes in vertex stream.
        /// <param name="_num">Number of bytes to skip.</param>
        pub inline fn skip(self: *VertexLayout, _num: u8) *VertexLayout {
            return bgfx_vertex_layout_skip(self, _num);
        }
        /// End VertexLayout.
        pub inline fn end(self: *VertexLayout) void {
            return bgfx_vertex_layout_end(self);
        }
    };

    pub const Encoder = opaque {
        /// Sets a debug marker. This allows you to group graphics calls together for easy browsing in
        /// graphics debugging tools.
        /// <param name="_name">Marker name.</param>
        /// <param name="_len">Marker name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
        pub inline fn setMarker(self: ?*Encoder, _name: [*c]const u8, _len: i32) void {
            return bgfx_encoder_set_marker(self, _name, _len);
        }
        /// Set render states for draw primitive.
        /// 
        /// @remarks
        ///   1. To set up more complex states use:
        ///      `BGFX_STATE_ALPHA_REF(_ref)`,
        ///      `BGFX_STATE_POINT_SIZE(_size)`,
        ///      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
        ///      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
        ///      `BGFX_STATE_BLEND_EQUATION(_equation)`,
        ///      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
        ///   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
        ///      equation is specified.
        /// 
        /// <param name="_state">State flags. Default state for primitive type is   triangles. See: `BGFX_STATE_DEFAULT`.   - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.   - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.   - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.   - `BGFX_STATE_CULL_*` - Backface culling mode.   - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.   - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.   - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.</param>
        /// <param name="_rgba">Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and   `BGFX_STATE_BLEND_INV_FACTOR` blend modes.</param>
        pub inline fn setState(self: ?*Encoder, _state: u64, _rgba: u32) void {
            return bgfx_encoder_set_state(self, _state, _rgba);
        }
        /// Set condition for rendering.
        /// <param name="_handle">Occlusion query handle.</param>
        /// <param name="_visible">Render if occlusion query is visible.</param>
        pub inline fn setCondition(self: ?*Encoder, _handle: OcclusionQueryHandle, _visible: bool) void {
            return bgfx_encoder_set_condition(self, _handle, _visible);
        }
        /// Set stencil test state.
        /// <param name="_fstencil">Front stencil state.</param>
        /// <param name="_bstencil">Back stencil state. If back is set to `BGFX_STENCIL_NONE` _fstencil is applied to both front and back facing primitives.</param>
        pub inline fn setStencil(self: ?*Encoder, _fstencil: u32, _bstencil: u32) void {
            return bgfx_encoder_set_stencil(self, _fstencil, _bstencil);
        }
        /// Set multisample coverage mask for draw primitive. Samples whose bit is clear
        /// in the mask are never written, regardless of the coverage the rasterizer
        /// computes. Only has an effect when rendering to a multisampled target.
        /// <param name="_mask">Sample coverage mask.</param>
        pub inline fn setSampleMask(self: ?*Encoder, _mask: u32) void {
            return bgfx_encoder_set_sample_mask(self, _mask);
        }
        /// Set scissor for draw primitive.
        /// 
        /// @remark
        ///   To scissor for all primitives in view see `bgfx::setViewScissor`.
        /// 
        /// <param name="_x">Position x from the left corner of the window.</param>
        /// <param name="_y">Position y from the top corner of the window.</param>
        /// <param name="_width">Width of view scissor region.</param>
        /// <param name="_height">Height of view scissor region.</param>
        pub inline fn setScissor(self: ?*Encoder, _x: u16, _y: u16, _width: u16, _height: u16) u16 {
            return bgfx_encoder_set_scissor(self, _x, _y, _width, _height);
        }
        /// Set scissor from cache for draw primitive.
        /// 
        /// @remark
        ///   To scissor for all primitives in view see `bgfx::setViewScissor`.
        /// 
        /// <param name="_cache">Index in scissor cache.</param>
        pub inline fn setScissorCached(self: ?*Encoder, _cache: u16) void {
            return bgfx_encoder_set_scissor_cached(self, _cache);
        }
        /// Set depth control (depth bias and depth clip) for draw primitive. Overrides the
        /// view depth bias for this draw.
        /// <param name="_constant">Constant depth bias.</param>
        /// <param name="_slopeScale">Slope-scaled depth bias.</param>
        /// <param name="_clamp">Depth bias clamp.</param>
        /// <param name="_depthClamp">Disable depth clipping and clamp NDC depth to the [0,1] range instead.</param>
        pub inline fn setDepthControl(self: ?*Encoder, _constant: i32, _slopeScale: f32, _clamp: f32, _depthClamp: bool) u16 {
            return bgfx_encoder_set_depth_control(self, _constant, _slopeScale, _clamp, _depthClamp);
        }
        /// Set depth control from depth-control cache for draw primitive.
        /// <param name="_cache">Index in depth control cache.</param>
        pub inline fn setDepthControlCached(self: ?*Encoder, _cache: u16) void {
            return bgfx_encoder_set_depth_control_cached(self, _cache);
        }
        /// Set model matrix for draw primitive. If it is not called,
        /// the model will be rendered with an identity model matrix.
        /// <param name="_mtx">Pointer to first matrix in array.</param>
        /// <param name="_num">Number of matrices in array.</param>
        pub inline fn setTransform(self: ?*Encoder, _mtx: ?*const anyopaque, _num: u16) u32 {
            return bgfx_encoder_set_transform(self, _mtx, _num);
        }
        ///  Set model matrix from matrix cache for draw primitive.
        /// <param name="_cache">Index in matrix cache.</param>
        /// <param name="_num">Number of matrices from cache.</param>
        pub inline fn setTransformCached(self: ?*Encoder, _cache: u32, _num: u16) void {
            return bgfx_encoder_set_transform_cached(self, _cache, _num);
        }
        /// Reserve matrices in internal matrix cache.
        /// 
        /// @attention Pointer returned can be modified until `bgfx::frame` is called.
        /// 
        /// <param name="_transform">Pointer to `Transform` structure.</param>
        /// <param name="_num">Number of matrices.</param>
        pub inline fn allocTransform(self: ?*Encoder, _transform: [*c]Transform, _num: u16) u32 {
            return bgfx_encoder_alloc_transform(self, _transform, _num);
        }
        /// Set shader uniform parameter for draw primitive.
        /// <param name="_handle">Uniform.</param>
        /// <param name="_value">Pointer to uniform data.</param>
        /// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
        pub inline fn setUniform(self: ?*Encoder, _handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void {
            return bgfx_encoder_set_uniform(self, _handle, _value, _num);
        }
        /// Set shader uniform parameter by reference. Unlike `Encoder::setUniform`, the data
        /// is not copied immediately; the renderer reads it from `_value` at frame render
        /// time. The pointer must remain valid and unchanged until the frame is rendered
        /// (up to two `bgfx::frame` calls with multithreaded submission).
        /// <param name="_handle">Uniform.</param>
        /// <param name="_value">Pointer to uniform data. Must stay valid until the frame is rendered.</param>
        /// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
        pub inline fn setUniformRef(self: ?*Encoder, _handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void {
            return bgfx_encoder_set_uniform_ref(self, _handle, _value, _num);
        }
        /// Set index buffer for draw primitive.
        /// <param name="_handle">Index buffer.</param>
        /// <param name="_firstIndex">First index to render.</param>
        /// <param name="_numIndices">Number of indices to render.</param>
        pub inline fn setIndexBuffer(self: ?*Encoder, _handle: IndexBufferHandle, _firstIndex: u32, _numIndices: u32) void {
            return bgfx_encoder_set_index_buffer(self, _handle, _firstIndex, _numIndices);
        }
        /// Set index buffer for draw primitive.
        /// <param name="_handle">Dynamic index buffer.</param>
        /// <param name="_firstIndex">First index to render.</param>
        /// <param name="_numIndices">Number of indices to render.</param>
        pub inline fn setDynamicIndexBuffer(self: ?*Encoder, _handle: DynamicIndexBufferHandle, _firstIndex: u32, _numIndices: u32) void {
            return bgfx_encoder_set_dynamic_index_buffer(self, _handle, _firstIndex, _numIndices);
        }
        /// Set index buffer for draw primitive.
        /// <param name="_tib">Transient index buffer.</param>
        /// <param name="_firstIndex">First index to render.</param>
        /// <param name="_numIndices">Number of indices to render.</param>
        pub inline fn setTransientIndexBuffer(self: ?*Encoder, _tib: [*c]const TransientIndexBuffer, _firstIndex: u32, _numIndices: u32) void {
            return bgfx_encoder_set_transient_index_buffer(self, _tib, _firstIndex, _numIndices);
        }
        /// Set vertex buffer for draw primitive.
        /// <param name="_stream">Vertex stream.</param>
        /// <param name="_handle">Vertex buffer.</param>
        /// <param name="_startVertex">First vertex to render.</param>
        /// <param name="_numVertices">Number of vertices to render.</param>
        pub inline fn setVertexBuffer(self: ?*Encoder, _stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32) void {
            return bgfx_encoder_set_vertex_buffer(self, _stream, _handle, _startVertex, _numVertices);
        }
        /// Set vertex buffer for draw primitive.
        /// <param name="_stream">Vertex stream.</param>
        /// <param name="_handle">Vertex buffer.</param>
        /// <param name="_startVertex">First vertex to render.</param>
        /// <param name="_numVertices">Number of vertices to render.</param>
        /// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
        pub inline fn setVertexBufferWithLayout(self: ?*Encoder, _stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void {
            return bgfx_encoder_set_vertex_buffer_with_layout(self, _stream, _handle, _startVertex, _numVertices, _layoutHandle);
        }
        /// Set vertex buffer for draw primitive.
        /// <param name="_stream">Vertex stream.</param>
        /// <param name="_handle">Dynamic vertex buffer.</param>
        /// <param name="_startVertex">First vertex to render.</param>
        /// <param name="_numVertices">Number of vertices to render.</param>
        pub inline fn setDynamicVertexBuffer(self: ?*Encoder, _stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32) void {
            return bgfx_encoder_set_dynamic_vertex_buffer(self, _stream, _handle, _startVertex, _numVertices);
        }
        /// Set vertex buffer for draw primitive.
        /// <param name="_stream">Vertex stream.</param>
        /// <param name="_handle">Dynamic vertex buffer.</param>
        /// <param name="_startVertex">First vertex to render.</param>
        /// <param name="_numVertices">Number of vertices to render.</param>
        /// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
        pub inline fn setDynamicVertexBufferWithLayout(self: ?*Encoder, _stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void {
            return bgfx_encoder_set_dynamic_vertex_buffer_with_layout(self, _stream, _handle, _startVertex, _numVertices, _layoutHandle);
        }
        /// Set vertex buffer for draw primitive.
        /// <param name="_stream">Vertex stream.</param>
        /// <param name="_tvb">Transient vertex buffer.</param>
        /// <param name="_startVertex">First vertex to render.</param>
        /// <param name="_numVertices">Number of vertices to render.</param>
        pub inline fn setTransientVertexBuffer(self: ?*Encoder, _stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32) void {
            return bgfx_encoder_set_transient_vertex_buffer(self, _stream, _tvb, _startVertex, _numVertices);
        }
        /// Set vertex buffer for draw primitive.
        /// <param name="_stream">Vertex stream.</param>
        /// <param name="_tvb">Transient vertex buffer.</param>
        /// <param name="_startVertex">First vertex to render.</param>
        /// <param name="_numVertices">Number of vertices to render.</param>
        /// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
        pub inline fn setTransientVertexBufferWithLayout(self: ?*Encoder, _stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void {
            return bgfx_encoder_set_transient_vertex_buffer_with_layout(self, _stream, _tvb, _startVertex, _numVertices, _layoutHandle);
        }
        /// Set number of vertices for auto generated vertices use in conjunction
        /// with gl_VertexID.
        /// 
        /// 
        /// <param name="_numVertices">Number of vertices.</param>
        pub inline fn setVertexCount(self: ?*Encoder, _numVertices: u32) void {
            return bgfx_encoder_set_vertex_count(self, _numVertices);
        }
        /// Set instance data buffer for draw primitive.
        /// <param name="_idb">Transient instance data buffer.</param>
        /// <param name="_start">First instance data.</param>
        /// <param name="_num">Number of data instances.</param>
        pub inline fn setInstanceDataBuffer(self: ?*Encoder, _idb: [*c]const InstanceDataBuffer, _start: u32, _num: u32) void {
            return bgfx_encoder_set_instance_data_buffer(self, _idb, _start, _num);
        }
        /// Set instance data buffer for draw primitive.
        /// <param name="_handle">Vertex buffer.</param>
        /// <param name="_startVertex">First instance data.</param>
        /// <param name="_num">Number of data instances.</param>
        pub inline fn setInstanceDataFromVertexBuffer(self: ?*Encoder, _handle: VertexBufferHandle, _startVertex: u32, _num: u32) void {
            return bgfx_encoder_set_instance_data_from_vertex_buffer(self, _handle, _startVertex, _num);
        }
        /// Set instance data buffer for draw primitive.
        /// <param name="_handle">Dynamic vertex buffer.</param>
        /// <param name="_startVertex">First instance data.</param>
        /// <param name="_num">Number of data instances.</param>
        pub inline fn setInstanceDataFromDynamicVertexBuffer(self: ?*Encoder, _handle: DynamicVertexBufferHandle, _startVertex: u32, _num: u32) void {
            return bgfx_encoder_set_instance_data_from_dynamic_vertex_buffer(self, _handle, _startVertex, _num);
        }
        /// Set number of instances for auto generated instances use in conjunction
        /// with gl_InstanceID.
        /// 
        /// 
        /// <param name="_numInstances">Number of instances.</param>
        pub inline fn setInstanceCount(self: ?*Encoder, _numInstances: u32) void {
            return bgfx_encoder_set_instance_count(self, _numInstances);
        }
        /// Set texture stage for draw primitive.
        /// <param name="_stage">Texture unit.</param>
        /// <param name="_sampler">Program sampler.</param>
        /// <param name="_handle">Texture handle.</param>
        /// <param name="_flags">Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.</param>
        pub inline fn setTexture(self: ?*Encoder, _stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _flags: u32) void {
            return bgfx_encoder_set_texture(self, _stage, _sampler, _handle, _flags);
        }
        /// Set texture stage for draw primitive, selecting a sub-range of the
        /// texture's array layers and mip levels.
        /// <param name="_stage">Texture unit.</param>
        /// <param name="_sampler">Program sampler.</param>
        /// <param name="_handle">Texture handle.</param>
        /// <param name="_firstLayer">First array layer.</param>
        /// <param name="_numLayers">Number of array layers.</param>
        /// <param name="_firstMip">First (most detailed) mip level.</param>
        /// <param name="_numMips">Number of mip levels.</param>
        /// <param name="_flags">Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.</param>
        /// <param name="_lodMin">Lowest (most detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`.</param>
        /// <param name="_lodMax">Highest (least detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it unclamped.</param>
        pub inline fn setTextureView(self: ?*Encoder, _stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _firstMip: u8, _numMips: u8, _flags: u32, _lodMin: u8, _lodMax: u8) void {
            return bgfx_encoder_set_texture_view(self, _stage, _sampler, _handle, _firstLayer, _numLayers, _firstMip, _numMips, _flags, _lodMin, _lodMax);
        }
        /// Submit an empty primitive for rendering. Uniforms and draw state
        /// will be applied but no geometry will be submitted. Useful in cases
        /// when no other draw/compute primitive is submitted to view, but it's
        /// desired to execute clear view.
        /// 
        /// @remark
        ///   These empty draw calls will sort before ordinary draw calls.
        /// 
        /// <param name="_id">View id.</param>
        pub inline fn touch(self: ?*Encoder, _id: ViewId) void {
            return bgfx_encoder_touch(self, _id);
        }
        /// Submit primitive for rendering.
        /// <param name="_id">View id.</param>
        /// <param name="_program">Program.</param>
        /// <param name="_depth">Depth for sorting.</param>
        /// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
        pub inline fn submit(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _depth: u32, _flags: u8) void {
            return bgfx_encoder_submit(self, _id, _program, _depth, _flags);
        }
        /// Submit primitive with occlusion query for rendering.
        /// <param name="_id">View id.</param>
        /// <param name="_program">Program.</param>
        /// <param name="_occlusionQuery">Occlusion query.</param>
        /// <param name="_depth">Depth for sorting.</param>
        /// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
        pub inline fn submitOcclusionQuery(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _occlusionQuery: OcclusionQueryHandle, _depth: u32, _flags: u8) void {
            return bgfx_encoder_submit_occlusion_query(self, _id, _program, _occlusionQuery, _depth, _flags);
        }
        /// Submit primitive for rendering with index and instance data info from
        /// indirect buffer.
        /// 
        /// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
        /// 
        /// <param name="_id">View id.</param>
        /// <param name="_program">Program.</param>
        /// <param name="_indirectHandle">Indirect buffer.</param>
        /// <param name="_start">First element in indirect buffer.</param>
        /// <param name="_num">Number of draws.</param>
        /// <param name="_depth">Depth for sorting.</param>
        /// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
        pub inline fn submitIndirect(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _depth: u32, _flags: u8) void {
            return bgfx_encoder_submit_indirect(self, _id, _program, _indirectHandle, _start, _num, _depth, _flags);
        }
        /// Submit primitive for rendering with index and instance data info and
        /// draw count from indirect buffers.
        /// 
        /// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
        /// 
        /// <param name="_id">View id.</param>
        /// <param name="_program">Program.</param>
        /// <param name="_indirectHandle">Indirect buffer.</param>
        /// <param name="_start">First element in indirect buffer.</param>
        /// <param name="_numHandle">Buffer for number of draws. Must be   created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.</param>
        /// <param name="_numIndex">Element in number buffer.</param>
        /// <param name="_numMax">Max number of draws.</param>
        /// <param name="_depth">Depth for sorting.</param>
        /// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
        pub inline fn submitIndirectCount(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _numHandle: IndexBufferHandle, _numIndex: u32, _numMax: u32, _depth: u32, _flags: u8) void {
            return bgfx_encoder_submit_indirect_count(self, _id, _program, _indirectHandle, _start, _numHandle, _numIndex, _numMax, _depth, _flags);
        }
        /// Set compute index buffer.
        /// <param name="_stage">Compute stage.</param>
        /// <param name="_handle">Index buffer handle.</param>
        /// <param name="_access">Buffer access. See `Access::Enum`.</param>
        /// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
        /// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
        pub inline fn setComputeIndexBuffer(self: ?*Encoder, _stage: u8, _handle: IndexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
            return bgfx_encoder_set_compute_index_buffer(self, _stage, _handle, _access, _offset, _size);
        }
        /// Set compute vertex buffer.
        /// <param name="_stage">Compute stage.</param>
        /// <param name="_handle">Vertex buffer handle.</param>
        /// <param name="_access">Buffer access. See `Access::Enum`.</param>
        /// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
        /// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
        pub inline fn setComputeVertexBuffer(self: ?*Encoder, _stage: u8, _handle: VertexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
            return bgfx_encoder_set_compute_vertex_buffer(self, _stage, _handle, _access, _offset, _size);
        }
        /// Set compute dynamic index buffer.
        /// <param name="_stage">Compute stage.</param>
        /// <param name="_handle">Dynamic index buffer handle.</param>
        /// <param name="_access">Buffer access. See `Access::Enum`.</param>
        /// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
        /// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
        pub inline fn setComputeDynamicIndexBuffer(self: ?*Encoder, _stage: u8, _handle: DynamicIndexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
            return bgfx_encoder_set_compute_dynamic_index_buffer(self, _stage, _handle, _access, _offset, _size);
        }
        /// Set compute dynamic vertex buffer.
        /// <param name="_stage">Compute stage.</param>
        /// <param name="_handle">Dynamic vertex buffer handle.</param>
        /// <param name="_access">Buffer access. See `Access::Enum`.</param>
        /// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
        /// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
        pub inline fn setComputeDynamicVertexBuffer(self: ?*Encoder, _stage: u8, _handle: DynamicVertexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
            return bgfx_encoder_set_compute_dynamic_vertex_buffer(self, _stage, _handle, _access, _offset, _size);
        }
        /// Set compute indirect buffer.
        /// <param name="_stage">Compute stage.</param>
        /// <param name="_handle">Indirect buffer handle.</param>
        /// <param name="_access">Buffer access. See `Access::Enum`.</param>
        pub inline fn setComputeIndirectBuffer(self: ?*Encoder, _stage: u8, _handle: IndirectBufferHandle, _access: Access) void {
            return bgfx_encoder_set_compute_indirect_buffer(self, _stage, _handle, _access);
        }
        /// Set compute image from texture.
        /// <param name="_stage">Compute stage.</param>
        /// <param name="_handle">Texture handle.</param>
        /// <param name="_mip">Mip level.</param>
        /// <param name="_access">Image access. See `Access::Enum`.</param>
        /// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
        pub inline fn setImage(self: ?*Encoder, _stage: u8, _handle: TextureHandle, _mip: u8, _access: Access, _format: TextureFormat) void {
            return bgfx_encoder_set_image(self, _stage, _handle, _mip, _access, _format);
        }
        /// Set compute image stage for draw primitive, selecting a sub-range of the
        /// texture's array layers and mip levels.
        /// <param name="_stage">Compute stage.</param>
        /// <param name="_handle">Texture handle.</param>
        /// <param name="_firstLayer">First array layer.</param>
        /// <param name="_numLayers">Number of array layers.</param>
        /// <param name="_mip">Mip level.</param>
        /// <param name="_access">Image access. See `Access::Enum`.</param>
        /// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
        pub inline fn setImageView(self: ?*Encoder, _stage: u8, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _mip: u8, _access: Access, _format: TextureFormat) void {
            return bgfx_encoder_set_image_view(self, _stage, _handle, _firstLayer, _numLayers, _mip, _access, _format);
        }
        /// Dispatch compute.
        /// <param name="_id">View id.</param>
        /// <param name="_program">Compute program.</param>
        /// <param name="_numX">Number of groups X.</param>
        /// <param name="_numY">Number of groups Y.</param>
        /// <param name="_numZ">Number of groups Z.</param>
        /// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
        pub inline fn dispatch(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _numX: u32, _numY: u32, _numZ: u32, _flags: u8) void {
            return bgfx_encoder_dispatch(self, _id, _program, _numX, _numY, _numZ, _flags);
        }
        /// Dispatch compute indirect.
        /// <param name="_id">View id.</param>
        /// <param name="_program">Compute program.</param>
        /// <param name="_indirectHandle">Indirect buffer.</param>
        /// <param name="_start">First element in indirect buffer.</param>
        /// <param name="_num">Number of dispatches.</param>
        /// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
        pub inline fn dispatchIndirect(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _flags: u8) void {
            return bgfx_encoder_dispatch_indirect(self, _id, _program, _indirectHandle, _start, _num, _flags);
        }
        /// Discard previously set state for draw or compute call.
        /// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
        pub inline fn discard(self: ?*Encoder, _flags: u8) void {
            return bgfx_encoder_discard(self, _flags);
        }
        /// Blit texture region between two textures.
        /// 
        /// @remarks
        ///   The copy covers the region the two sides have in common: each side gives
        ///   the origin it starts at, and the size is the smaller of the two extents.
        ///   A zero `width`, `height` or `depth` extends to the rest of that mip.
        /// 
        ///   Blit is performed on GPU, and it is ordered within the view. In views, all
        ///   draw commands are executed after blit and compute commands.
        /// 
        /// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
        /// 
        /// @attention A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
        ///   be blitted whole: both sides start at the origin of mips of the same size, and
        ///   the copy covers the whole mip.
        /// 
        /// <param name="_id">View id.</param>
        /// <param name="_dst">Destination texture region.</param>
        /// <param name="_src">Source texture region.</param>
        pub inline fn blit(self: ?*Encoder, _id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const TextureRegion) void {
            return bgfx_encoder_blit(self, _id, _dst, _src);
        }
        /// Blit buffer region between two buffers.
        /// 
        /// @remarks
        ///   The source region gives the number of bytes copied, and the destination
        ///   region gives only the offset they land at. A zero `size` copies the rest of
        ///   the source buffer. `rowPitch` and `slicePitch` are unused.
        /// 
        ///   Buffer blit is performed on GPU, and it is ordered within the view, same as
        ///   texture blit. In views, all draw commands are executed after blit and compute
        ///   commands.
        /// 
        /// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
        ///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
        /// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
        ///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
        /// @attention Source and destination buffer must be different.
        /// 
        /// <param name="_id">View id.</param>
        /// <param name="_dst">Destination buffer region.</param>
        /// <param name="_src">Source buffer region.</param>
        pub inline fn blitBuffer(self: ?*Encoder, _id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const BufferRegion) void {
            return bgfx_encoder_blit_buffer(self, _id, _dst, _src);
        }
        /// Blit texture region into buffer.
        /// 
        /// @remarks
        ///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
        ///   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
        ///   them tightly. `BufferRegion::init` fills in the layout the backend copies
        ///   fastest, and bgfx repacks internally for any other layout.
        /// 
        ///   Blit is performed on GPU, and it is ordered within the view, same as texture
        ///   blit. In views, all draw commands are executed after blit and compute commands.
        /// 
        /// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
        ///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
        /// 
        /// <param name="_id">View id.</param>
        /// <param name="_dst">Destination buffer region.</param>
        /// <param name="_src">Source texture region.</param>
        pub inline fn blitToBuffer(self: ?*Encoder, _id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const TextureRegion) void {
            return bgfx_encoder_blit_to_buffer(self, _id, _dst, _src);
        }
        /// Blit buffer contents into texture region.
        /// 
        /// @remarks
        ///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
        ///   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
        ///   them tightly packed. `BufferRegion::init` fills in the layout the backend
        ///   copies fastest, and bgfx repacks internally for any other layout.
        /// 
        ///   Blit is performed on GPU, and it is ordered within the view, same as texture
        ///   blit. In views, all draw commands are executed after blit and compute commands.
        /// 
        /// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
        ///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
        /// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
        /// 
        /// <param name="_id">View id.</param>
        /// <param name="_dst">Destination texture region.</param>
        /// <param name="_src">Source buffer region.</param>
        pub inline fn blitFromBuffer(self: ?*Encoder, _id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const BufferRegion) void {
            return bgfx_encoder_blit_from_buffer(self, _id, _dst, _src);
        }
    };

pub const DynamicIndexBufferHandle = extern struct {
    idx: c_ushort,
};

pub const DynamicVertexBufferHandle = extern struct {
    idx: c_ushort,
};

pub const FrameBufferHandle = extern struct {
    idx: c_ushort,
};

pub const IndexBufferHandle = extern struct {
    idx: c_ushort,
};

pub const IndirectBufferHandle = extern struct {
    idx: c_ushort,
};

pub const OcclusionQueryHandle = extern struct {
    idx: c_ushort,
};

pub const ProgramHandle = extern struct {
    idx: c_ushort,
};

pub const ShaderHandle = extern struct {
    idx: c_ushort,
};

pub const TextureHandle = extern struct {
    idx: c_ushort,
};

pub const UniformHandle = extern struct {
    idx: c_ushort,
};

pub const VertexBufferHandle = extern struct {
    idx: c_ushort,
};

pub const VertexLayoutHandle = extern struct {
    idx: c_ushort,
};

pub const BufferHandle = extern struct {
    idx: c_ushort,
    type: c_ushort,
};


/// Fill in the region of a plain 2D texture. `mip`, `z` and `depth` are left
/// at zero, which addresses mip 0 of the only slice a 2D texture has.
/// <param name="_handle">Texture handle.</param>
/// <param name="_x">X position of the region.</param>
/// <param name="_y">Y position of the region.</param>
/// <param name="_width">Width of the region. 0 uses the rest of the mip from `_x`.</param>
/// <param name="_height">Height of the region. 0 uses the rest of the mip from `_y`.</param>
extern fn bgfx_texture_region_init(self: [*c]TextureRegion, _handle: TextureHandle, _x: u16, _y: u16, _width: u16, _height: u16) void;

/// Fill `rowPitch`, `slicePitch` and `size` with the layout the backend copies
/// fastest for `_texture`, and round `offset` up to `Caps::Limits::blitOffsetAlign`.
/// `handle` is left untouched, so `size` can be used to create the buffer the
/// region will point at.
/// <param name="_texture">Texture region the buffer is copied to or from.</param>
extern fn bgfx_buffer_region_init_texture(self: [*c]BufferRegion, _texture: [*c]const TextureRegion) void;

/// Fill in the region a blit between two buffers copies. `rowPitch` and
/// `slicePitch` are left at zero, since neither end of such a blit is a
/// texture.
/// <param name="_handle">Buffer handle.</param>
/// <param name="_offset">Byte offset into the buffer.</param>
/// <param name="_size">Number of bytes. 0 uses the rest of the buffer.</param>
extern fn bgfx_buffer_region_init_buffer(self: [*c]BufferRegion, _handle: BufferHandle, _offset: u32, _size: u32) void;

/// Init attachment.
/// <param name="_handle">Render target texture handle.</param>
/// <param name="_access">Access. See `Access::Enum`.</param>
/// <param name="_layer">Cubemap side or depth layer/slice to use.</param>
/// <param name="_numLayers">Number of texture layer/slice(s) in array to use.</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_flags">Attachment flags. See: `BGFX_ATTACHMENT_*`</param>
extern fn bgfx_attachment_init(self: [*c]Attachment, _handle: TextureHandle, _access: Access, _layer: u16, _numLayers: u16, _mip: u16, _flags: u8) void;

/// Start VertexLayout.
/// <param name="_rendererType">Renderer backend type. See: `bgfx::RendererType`</param>
extern fn bgfx_vertex_layout_begin(self: [*c]VertexLayout, _rendererType: RendererType) [*c]VertexLayout;

/// Add attribute to VertexLayout.
/// 
/// @remarks Must be called between begin/end.
/// 
/// <param name="_attrib">Attribute semantics. See: `bgfx::Attrib`</param>
/// <param name="_num">Number of elements 1, 2, 3 or 4.</param>
/// <param name="_type">Element type.</param>
/// <param name="_normalized">When using fixed point AttribType (f.e. Uint8) value will be normalized for vertex shader usage. When normalized is set to true, AttribType::Uint8 value in range 0-255 will be in range 0.0-1.0 in vertex shader.</param>
/// <param name="_asInt">Packaging rule for vertexPack, vertexUnpack, and vertexConvert for AttribType::Uint8 and AttribType::Int16. Unpacking code must be implemented inside vertex shader.</param>
extern fn bgfx_vertex_layout_add(self: [*c]VertexLayout, _attrib: Attrib, _num: u8, _type: AttribType, _normalized: bool, _asInt: bool) [*c]VertexLayout;

/// Decode attribute.
/// <param name="_attrib">Attribute semantics. See: `bgfx::Attrib`</param>
/// <param name="_num">Number of elements.</param>
/// <param name="_type">Element type.</param>
/// <param name="_normalized">Attribute is normalized.</param>
/// <param name="_asInt">Attribute is packed as int.</param>
extern fn bgfx_vertex_layout_decode(self: [*c]const VertexLayout, _attrib: Attrib, _num: [*c]u8 , _type: [*c]AttribType, _normalized: [*c]bool, _asInt: [*c]bool) void;

/// Skip `_num` bytes in vertex stream.
/// <param name="_num">Number of bytes to skip.</param>
extern fn bgfx_vertex_layout_skip(self: [*c]VertexLayout, _num: u8) [*c]VertexLayout;

/// End VertexLayout.
extern fn bgfx_vertex_layout_end(self: [*c]VertexLayout) void;

/// Pack vertex attribute into vertex stream format.
/// <param name="_input">Value to be packed into vertex stream.</param>
/// <param name="_inputNormalized">`true` if input value is already normalized.</param>
/// <param name="_attr">Attribute to pack.</param>
/// <param name="_layout">Vertex stream layout.</param>
/// <param name="_data">Destination vertex stream where data will be packed.</param>
/// <param name="_index">Vertex index that will be modified.</param>
pub inline fn vertexPack(_input: [4]f32, _inputNormalized: bool, _attr: Attrib, _layout: [*c]const VertexLayout, _data: ?*anyopaque, _index: u32) void {
    return bgfx_vertex_pack(_input, _inputNormalized, _attr, _layout, _data, _index);
}
extern fn bgfx_vertex_pack(_input: [4]f32, _inputNormalized: bool, _attr: Attrib, _layout: [*c]const VertexLayout, _data: ?*anyopaque, _index: u32) void;

/// Unpack vertex attribute from vertex stream format.
/// <param name="_output">Result of unpacking.</param>
/// <param name="_attr">Attribute to unpack.</param>
/// <param name="_layout">Vertex stream layout.</param>
/// <param name="_data">Source vertex stream from where data will be unpacked.</param>
/// <param name="_index">Vertex index that will be unpacked.</param>
pub inline fn vertexUnpack(_output: [4]f32, _attr: Attrib, _layout: [*c]const VertexLayout, _data: ?*const anyopaque, _index: u32) void {
    return bgfx_vertex_unpack(_output, _attr, _layout, _data, _index);
}
extern fn bgfx_vertex_unpack(_output: [4]f32, _attr: Attrib, _layout: [*c]const VertexLayout, _data: ?*const anyopaque, _index: u32) void;

/// Converts vertex stream data from one vertex stream format to another.
/// <param name="_dstLayout">Destination vertex stream layout.</param>
/// <param name="_dstData">Destination vertex stream.</param>
/// <param name="_srcLayout">Source vertex stream layout.</param>
/// <param name="_srcData">Source vertex stream data.</param>
/// <param name="_num">Number of vertices to convert from source to destination.</param>
pub inline fn vertexConvert(_dstLayout: [*c]const VertexLayout, _dstData: ?*anyopaque, _srcLayout: [*c]const VertexLayout, _srcData: ?*const anyopaque, _num: u32) void {
    return bgfx_vertex_convert(_dstLayout, _dstData, _srcLayout, _srcData, _num);
}
extern fn bgfx_vertex_convert(_dstLayout: [*c]const VertexLayout, _dstData: ?*anyopaque, _srcLayout: [*c]const VertexLayout, _srcData: ?*const anyopaque, _num: u32) void;

/// Convert index buffer for use with different primitive topologies.
/// <param name="_conversion">Conversion type, see `TopologyConvert::Enum`.</param>
/// <param name="_dst">Destination index buffer. If this argument is NULL function will return number of indices after conversion.</param>
/// <param name="_dstSize">Destination index buffer in bytes. It must be large enough to contain output indices. If destination size is insufficient index buffer will be truncated.</param>
/// <param name="_indices">Source indices.</param>
/// <param name="_numIndices">Number of input indices.</param>
/// <param name="_index32">Set to `true` if input indices are 32-bit.</param>
pub inline fn topologyConvert(_conversion: TopologyConvert, _dst: ?*anyopaque, _dstSize: u32, _indices: ?*const anyopaque, _numIndices: u32, _index32: bool) u32 {
    return bgfx_topology_convert(_conversion, _dst, _dstSize, _indices, _numIndices, _index32);
}
extern fn bgfx_topology_convert(_conversion: TopologyConvert, _dst: ?*anyopaque, _dstSize: u32, _indices: ?*const anyopaque, _numIndices: u32, _index32: bool) u32;

/// Sort indices.
/// <param name="_sort">Sort order, see `TopologySort::Enum`.</param>
/// <param name="_dst">Destination index buffer.</param>
/// <param name="_dstSize">Destination index buffer in bytes. It must be large enough to contain output indices. If destination size is insufficient index buffer will be truncated.</param>
/// <param name="_dir">Direction (vector must be normalized).</param>
/// <param name="_pos">Position.</param>
/// <param name="_vertices">Pointer to first vertex represented as float x, y, z. Must contain at least number of vertices referencende by index buffer.</param>
/// <param name="_stride">Vertex stride.</param>
/// <param name="_indices">Source indices.</param>
/// <param name="_numIndices">Number of input indices.</param>
/// <param name="_index32">Set to `true` if input indices are 32-bit.</param>
pub inline fn topologySortTriList(_sort: TopologySort, _dst: ?*anyopaque, _dstSize: u32, _dir: [3]f32, _pos: [3]f32, _vertices: ?*const anyopaque, _stride: u32, _indices: ?*const anyopaque, _numIndices: u32, _index32: bool) void {
    return bgfx_topology_sort_tri_list(_sort, _dst, _dstSize, _dir, _pos, _vertices, _stride, _indices, _numIndices, _index32);
}
extern fn bgfx_topology_sort_tri_list(_sort: TopologySort, _dst: ?*anyopaque, _dstSize: u32, _dir: [3]f32, _pos: [3]f32, _vertices: ?*const anyopaque, _stride: u32, _indices: ?*const anyopaque, _numIndices: u32, _index32: bool) void;

/// Returns supported backend API renderers.
/// <param name="_max">Maximum number of elements in _enum array.</param>
/// <param name="_enum">Array where supported renderers will be written.</param>
pub inline fn getSupportedRenderers(_max: u8, _enum: [*c]RendererType) u8 {
    return bgfx_get_supported_renderers(_max, _enum);
}
extern fn bgfx_get_supported_renderers(_max: u8, _enum: [*c]RendererType) u8;

/// Returns name of renderer.
/// <param name="_type">Renderer backend type. See: `bgfx::RendererType`</param>
pub inline fn getRendererName(_type: RendererType) [*c]const u8 {
    return bgfx_get_renderer_name(_type);
}
extern fn bgfx_get_renderer_name(_type: RendererType) [*c]const u8;

/// Fill bgfx::Init struct with default values, before using it to initialize the library.
/// <param name="_init">Pointer to structure to be initialized. See: `bgfx::Init` for more info.</param>
pub inline fn initCtor(_init: [*c]Init) void {
    return bgfx_init_ctor(_init);
}
extern fn bgfx_init_ctor(_init: [*c]Init) void;

/// Initialize the bgfx library.
/// <param name="_init">Initialization parameters. See: `bgfx::Init` for more info.</param>
pub inline fn init(_init: [*c]const Init) bool {
    return bgfx_init(_init);
}
extern fn bgfx_init(_init: [*c]const Init) bool;

/// Shutdown bgfx library.
pub inline fn shutdown() void {
    return bgfx_shutdown();
}
extern fn bgfx_shutdown() void;

/// Reset graphic settings and back-buffer size.
/// 
/// @attention This call doesn’t change the window size, it just resizes
///   the back-buffer. Your windowing code controls the window size.
/// 
/// <param name="_flags">See: `BGFX_RESET_*` for more info.   - `BGFX_RESET_NONE` - No reset flags.   - `BGFX_RESET_VSYNC` - Enable V-Sync.   - `BGFX_RESET_MAXANISOTROPY` - Turn on/off max anisotropy.   - `BGFX_RESET_CAPTURE` - Begin screen capture.   - `BGFX_RESET_FLUSH_AFTER_RENDER` - Flush rendering after submitting to GPU.   - `BGFX_RESET_FLIP_AFTER_RENDER` - This flag  specifies where flip     occurs. Default behaviour is that flip occurs before rendering new     frame. This flag only has effect when `BGFX_CONFIG_MULTITHREADED=0`.   - `BGFX_RESET_LOW_LATENCY_ON` - Enable low latency mode (NVIDIA Reflex).     Availability depends on: `BGFX_CAPS_LOW_LATENCY`.   - `BGFX_RESET_LOW_LATENCY_BOOST` - Enable low latency mode, and keep GPU     clocks high even when GPU is mostly idle. Availability depends on:     `BGFX_CAPS_LOW_LATENCY`. Set either `BGFX_RESET_LOW_LATENCY_ON` or     `BGFX_RESET_LOW_LATENCY_BOOST`, not both. Per-surface settings are not here. `BGFX_SWAP_CHAIN_*` flags belong on `SwapChain::flags`, and are ignored if passed here.</param>
/// <param name="_swapChain">Main window swap chain. When `NULL` the main window is left untouched and only the device and frame globals above are applied, which is what an application driving its own swap chains wants. Otherwise the main window takes on this description: resize it, change its format, or change its per-surface flags. Fields left neutral keep their current value. A new `nwh` moves the main window to another native window: the renderer recreates the main swap chain for it and keeps the device, context and every GPU resource. `ndt` must stay what `bgfx::init` received. Must be `NULL` when `bgfx::init` created no main window.</param>
pub inline fn reset(_flags: u32, _swapChain: [*c]const SwapChain) void {
    return bgfx_reset(_flags, _swapChain);
}
extern fn bgfx_reset(_flags: u32, _swapChain: [*c]const SwapChain) void;

/// Advance to next frame. This is the main frame-advancement call on the
/// API thread (the thread from which `bgfx::init` was called).
/// 
/// **Multithreaded renderer** (`BGFX_CONFIG_MULTITHREADED=1`, default):
/// This call waits for the render thread to finish processing the previous
/// frame, then swaps internal submit/render buffers, signals the render
/// thread to begin processing the new frame via `bgfx::renderFrame`, and
/// returns immediately. The render thread and API thread then run in
/// parallel: the API thread builds the next frame while the render thread
/// executes GPU commands for the current frame.
/// 
/// **Single-threaded renderer** (`BGFX_CONFIG_MULTITHREADED=0`, or when
/// `bgfx::renderFrame` and `bgfx::init` are called from the same thread):
/// This call swaps internal buffers and performs frame rendering inline
/// (internally calls `bgfx::renderFrame`), then returns.
/// 
/// @remarks
///   Must be called from the API thread (the thread that called
///   `bgfx::init`). In multithreaded mode, this call synchronizes with
///   `bgfx::renderFrame` running on the render thread via semaphores:
///   `bgfx::frame` waits for the render thread to finish, then posts a
///   signal that `bgfx::renderFrame` waits on to begin the next frame.
///   See also: `bgfx::renderFrame`.
/// 
/// <param name="_flags">Frame flags. See: `BGFX_FRAME_*` for more info.   - `BGFX_FRAME_NONE` - No frame flag.   - `BGFX_FRAME_DEBUG_CAPTURE` - Capture frame with graphics debugger.   - `BGFX_FRAME_DISCARD` - Discard all draw calls.   - `BGFX_FRAME_FLUSH` - Execute all rendering commands     without presenting the backbuffer.</param>
pub inline fn frame(_flags: u8) u32 {
    return bgfx_frame(_flags);
}
extern fn bgfx_frame(_flags: u8) u32;

/// Returns current renderer backend API type.
/// 
/// @remarks
///   Library must be initialized.
/// 
pub inline fn getRendererType() RendererType {
    return bgfx_get_renderer_type();
}
extern fn bgfx_get_renderer_type() RendererType;

/// Returns renderer capabilities.
/// 
/// @remarks
///   Library must be initialized.
/// 
pub inline fn getCaps() [*c]const Caps {
    return bgfx_get_caps();
}
extern fn bgfx_get_caps() [*c]const Caps;

/// Returns performance counters.
/// 
/// @attention Pointer returned is valid until `bgfx::frame` is called.
/// 
pub inline fn getStats() [*c]const Stats {
    return bgfx_get_stats();
}
extern fn bgfx_get_stats() [*c]const Stats;

/// Allocate buffer to pass to bgfx calls. Data will be freed inside bgfx.
/// <param name="_size">Size to allocate.</param>
pub inline fn alloc(_size: u32) [*c]const Memory {
    return bgfx_alloc(_size);
}
extern fn bgfx_alloc(_size: u32) [*c]const Memory;

/// Allocate buffer and copy data into it. Data will be freed inside bgfx.
/// <param name="_data">Pointer to data to be copied.</param>
/// <param name="_size">Size of data to be copied.</param>
pub inline fn copy(_data: ?*const anyopaque, _size: u32) [*c]const Memory {
    return bgfx_copy(_data, _size);
}
extern fn bgfx_copy(_data: ?*const anyopaque, _size: u32) [*c]const Memory;

/// Make reference to data to pass to bgfx. Unlike `bgfx::alloc`, this call
/// doesn't allocate memory for data. It just copies the _data pointer. You
/// can pass `ReleaseFn` function pointer to release this memory after it's
/// consumed, otherwise you must make sure _data is available for at least 2
/// `bgfx::frame` calls. `ReleaseFn` function must be able to be called
/// from any thread.
/// 
/// @attention Data passed must be available for at least 2 `bgfx::frame` calls.
/// 
/// <param name="_data">Pointer to data.</param>
/// <param name="_size">Size of data.</param>
pub inline fn makeRef(_data: ?*const anyopaque, _size: u32) [*c]const Memory {
    return bgfx_make_ref(_data, _size);
}
extern fn bgfx_make_ref(_data: ?*const anyopaque, _size: u32) [*c]const Memory;

/// Make reference to data to pass to bgfx. Unlike `bgfx::alloc`, this call
/// doesn't allocate memory for data. It just copies the _data pointer. You
/// can pass `ReleaseFn` function pointer to release this memory after it's
/// consumed, otherwise you must make sure _data is available for at least 2
/// `bgfx::frame` calls. `ReleaseFn` function must be able to be called
/// from any thread.
/// 
/// @attention Data passed must be available for at least 2 `bgfx::frame` calls.
/// 
/// <param name="_data">Pointer to data.</param>
/// <param name="_size">Size of data.</param>
/// <param name="_releaseFn">Callback function to release memory after use.</param>
/// <param name="_userData">User data to be passed to callback function.</param>
pub inline fn makeRefRelease(_data: ?*const anyopaque, _size: u32, _releaseFn: ?*anyopaque, _userData: ?*anyopaque) [*c]const Memory {
    return bgfx_make_ref_release(_data, _size, _releaseFn, _userData);
}
extern fn bgfx_make_ref_release(_data: ?*const anyopaque, _size: u32, _releaseFn: ?*anyopaque, _userData: ?*anyopaque) [*c]const Memory;

/// Set debug flags.
/// <param name="_debug">Available flags:   - `BGFX_DEBUG_IFH` - Infinitely fast hardware. When this flag is set     all rendering calls will be skipped. This is useful when profiling     to quickly assess potential bottlenecks between CPU and GPU.   - `BGFX_DEBUG_PROFILER` - Enable profiler.   - `BGFX_DEBUG_STATS` - Display internal statistics.   - `BGFX_DEBUG_TEXT` - Display debug text.   - `BGFX_DEBUG_WIREFRAME` - Wireframe rendering. All rendering     primitives will be rendered as lines.</param>
/// <param name="_handle">Frame buffer the debug text and statistics are drawn on. Invalid handle selects the window bgfx was initialized with.</param>
/// <param name="_scale">Debug text scale factor. 0 is the same as 1.</param>
pub inline fn setDebug(_debug: u32, _handle: FrameBufferHandle, _scale: u8) void {
    return bgfx_set_debug(_debug, _handle, _scale);
}
extern fn bgfx_set_debug(_debug: u32, _handle: FrameBufferHandle, _scale: u8) void;

/// Clear internal debug text buffer.
/// <param name="_attr">Background color.</param>
/// <param name="_small">Default 8x16 or 8x8 font.</param>
pub inline fn dbgTextClear(_attr: u8, _small: bool) void {
    return bgfx_dbg_text_clear(_attr, _small);
}
extern fn bgfx_dbg_text_clear(_attr: u8, _small: bool) void;

/// Draw image into internal debug text buffer.
/// <param name="_x">Position x from the left corner of the window.</param>
/// <param name="_y">Position y from the top corner of the window.</param>
/// <param name="_width">Image width.</param>
/// <param name="_height">Image height.</param>
/// <param name="_data">Raw image data (character/attribute raw encoding).</param>
/// <param name="_pitch">Image pitch in bytes.</param>
pub inline fn dbgTextImage(_x: u16, _y: u16, _width: u16, _height: u16, _data: ?*const anyopaque, _pitch: u16) void {
    return bgfx_dbg_text_image(_x, _y, _width, _height, _data, _pitch);
}
extern fn bgfx_dbg_text_image(_x: u16, _y: u16, _width: u16, _height: u16, _data: ?*const anyopaque, _pitch: u16) void;

/// Create static index buffer.
/// <param name="_mem">Index buffer data.</param>
/// <param name="_flags">Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.</param>
pub inline fn createIndexBuffer(_mem: [*c]const Memory, _flags: u16) IndexBufferHandle {
    return bgfx_create_index_buffer(_mem, _flags);
}
extern fn bgfx_create_index_buffer(_mem: [*c]const Memory, _flags: u16) IndexBufferHandle;

/// Read back contents of buffer.
/// 
/// @remarks
///   Read back is asynchronous, and the result is available at the returned frame.
///   A zero `size` reads the rest of the buffer. `rowPitch` and `slicePitch` are
///   unused.
/// 
///   Read back is intended for reading GPU written (compute, or draw indirect) buffers
///   back to the CPU. It's not intended to be used in the main render loop, since it
///   stalls the GPU.
/// 
/// @attention Buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
/// 
/// <param name="_src">Source buffer region.</param>
/// <param name="_data">Destination buffer.</param>
pub inline fn readBuffer(_src: [*c]const BufferRegion, _data: ?*anyopaque) u32 {
    return bgfx_read_buffer(_src, _data);
}
extern fn bgfx_read_buffer(_src: [*c]const BufferRegion, _data: ?*anyopaque) u32;

/// Set static index buffer debug name.
/// <param name="_handle">Static index buffer handle.</param>
/// <param name="_name">Static index buffer name.</param>
/// <param name="_len">Static index buffer name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
pub inline fn setIndexBufferName(_handle: IndexBufferHandle, _name: [*c]const u8, _len: i32) void {
    return bgfx_set_index_buffer_name(_handle, _name, _len);
}
extern fn bgfx_set_index_buffer_name(_handle: IndexBufferHandle, _name: [*c]const u8, _len: i32) void;

/// Destroy static index buffer.
/// <param name="_handle">Static index buffer handle.</param>
pub inline fn destroyIndexBuffer(_handle: IndexBufferHandle) void {
    return bgfx_destroy_index_buffer(_handle);
}
extern fn bgfx_destroy_index_buffer(_handle: IndexBufferHandle) void;

/// Create vertex layout. Vertex layouts are used to describe the format of vertex data.
/// <param name="_layout">Vertex layout.</param>
pub inline fn createVertexLayout(_layout: [*c]const VertexLayout) VertexLayoutHandle {
    return bgfx_create_vertex_layout(_layout);
}
extern fn bgfx_create_vertex_layout(_layout: [*c]const VertexLayout) VertexLayoutHandle;

/// Destroy vertex layout.
/// <param name="_layoutHandle">Vertex layout handle.</param>
pub inline fn destroyVertexLayout(_layoutHandle: VertexLayoutHandle) void {
    return bgfx_destroy_vertex_layout(_layoutHandle);
}
extern fn bgfx_destroy_vertex_layout(_layoutHandle: VertexLayoutHandle) void;

/// Create static vertex buffer.
/// <param name="_mem">Vertex buffer data.</param>
/// <param name="_layout">Vertex layout.</param>
/// <param name="_flags">Buffer creation flags.  - `BGFX_BUFFER_NONE` - No flags.  - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.  - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer      is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.  - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.  - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of      data is passed. If this flag is not specified, and more data is passed on update, the buffer      will be trimmed to fit the existing buffer size. This flag has effect only on dynamic buffers.  - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on index buffers.</param>
pub inline fn createVertexBuffer(_mem: [*c]const Memory, _layout: [*c]const VertexLayout, _flags: u16) VertexBufferHandle {
    return bgfx_create_vertex_buffer(_mem, _layout, _flags);
}
extern fn bgfx_create_vertex_buffer(_mem: [*c]const Memory, _layout: [*c]const VertexLayout, _flags: u16) VertexBufferHandle;

/// Set static vertex buffer debug name.
/// <param name="_handle">Static vertex buffer handle.</param>
/// <param name="_name">Static vertex buffer name.</param>
/// <param name="_len">Static vertex buffer name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
pub inline fn setVertexBufferName(_handle: VertexBufferHandle, _name: [*c]const u8, _len: i32) void {
    return bgfx_set_vertex_buffer_name(_handle, _name, _len);
}
extern fn bgfx_set_vertex_buffer_name(_handle: VertexBufferHandle, _name: [*c]const u8, _len: i32) void;

/// Destroy static vertex buffer.
/// <param name="_handle">Static vertex buffer handle.</param>
pub inline fn destroyVertexBuffer(_handle: VertexBufferHandle) void {
    return bgfx_destroy_vertex_buffer(_handle);
}
extern fn bgfx_destroy_vertex_buffer(_handle: VertexBufferHandle) void;

/// Create empty dynamic index buffer.
/// <param name="_num">Number of indices.</param>
/// <param name="_flags">Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.</param>
pub inline fn createDynamicIndexBuffer(_num: u32, _flags: u16) DynamicIndexBufferHandle {
    return bgfx_create_dynamic_index_buffer(_num, _flags);
}
extern fn bgfx_create_dynamic_index_buffer(_num: u32, _flags: u16) DynamicIndexBufferHandle;

/// Create a dynamic index buffer and initialize it.
/// <param name="_mem">Index buffer data.</param>
/// <param name="_flags">Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.</param>
pub inline fn createDynamicIndexBufferMem(_mem: [*c]const Memory, _flags: u16) DynamicIndexBufferHandle {
    return bgfx_create_dynamic_index_buffer_mem(_mem, _flags);
}
extern fn bgfx_create_dynamic_index_buffer_mem(_mem: [*c]const Memory, _flags: u16) DynamicIndexBufferHandle;

/// Update dynamic index buffer.
/// <param name="_handle">Dynamic index buffer handle.</param>
/// <param name="_startIndex">Start index.</param>
/// <param name="_mem">Index buffer data.</param>
pub inline fn updateDynamicIndexBuffer(_handle: DynamicIndexBufferHandle, _startIndex: u32, _mem: [*c]const Memory) void {
    return bgfx_update_dynamic_index_buffer(_handle, _startIndex, _mem);
}
extern fn bgfx_update_dynamic_index_buffer(_handle: DynamicIndexBufferHandle, _startIndex: u32, _mem: [*c]const Memory) void;

/// Destroy dynamic index buffer.
/// <param name="_handle">Dynamic index buffer handle.</param>
pub inline fn destroyDynamicIndexBuffer(_handle: DynamicIndexBufferHandle) void {
    return bgfx_destroy_dynamic_index_buffer(_handle);
}
extern fn bgfx_destroy_dynamic_index_buffer(_handle: DynamicIndexBufferHandle) void;

/// Create empty dynamic vertex buffer.
/// <param name="_num">Number of vertices.</param>
/// <param name="_layout">Vertex layout.</param>
/// <param name="_flags">Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.</param>
pub inline fn createDynamicVertexBuffer(_num: u32, _layout: [*c]const VertexLayout, _flags: u16) DynamicVertexBufferHandle {
    return bgfx_create_dynamic_vertex_buffer(_num, _layout, _flags);
}
extern fn bgfx_create_dynamic_vertex_buffer(_num: u32, _layout: [*c]const VertexLayout, _flags: u16) DynamicVertexBufferHandle;

/// Create dynamic vertex buffer and initialize it.
/// <param name="_mem">Vertex buffer data.</param>
/// <param name="_layout">Vertex layout.</param>
/// <param name="_flags">Buffer creation flags.   - `BGFX_BUFFER_NONE` - No flags.   - `BGFX_BUFFER_COMPUTE_READ` - Buffer will be read from by compute shader.   - `BGFX_BUFFER_COMPUTE_WRITE` - Buffer will be written into by compute shader. When buffer       is created with `BGFX_BUFFER_COMPUTE_WRITE` flag it cannot be updated from CPU.   - `BGFX_BUFFER_COMPUTE_READ_WRITE` - Buffer will be used for read/write by compute shader.   - `BGFX_BUFFER_ALLOW_RESIZE` - Buffer will resize on buffer update if a different amount of       data is passed. If this flag is not specified, and more data is passed on update, the buffer       will be trimmed to fit the existing buffer size. This flag has effect only on dynamic       buffers.   - `BGFX_BUFFER_INDEX32` - Buffer is using 32-bit indices. This flag has effect only on       index buffers.</param>
pub inline fn createDynamicVertexBufferMem(_mem: [*c]const Memory, _layout: [*c]const VertexLayout, _flags: u16) DynamicVertexBufferHandle {
    return bgfx_create_dynamic_vertex_buffer_mem(_mem, _layout, _flags);
}
extern fn bgfx_create_dynamic_vertex_buffer_mem(_mem: [*c]const Memory, _layout: [*c]const VertexLayout, _flags: u16) DynamicVertexBufferHandle;

/// Update dynamic vertex buffer.
/// <param name="_handle">Dynamic vertex buffer handle.</param>
/// <param name="_startVertex">Start vertex.</param>
/// <param name="_mem">Vertex buffer data.</param>
pub inline fn updateDynamicVertexBuffer(_handle: DynamicVertexBufferHandle, _startVertex: u32, _mem: [*c]const Memory) void {
    return bgfx_update_dynamic_vertex_buffer(_handle, _startVertex, _mem);
}
extern fn bgfx_update_dynamic_vertex_buffer(_handle: DynamicVertexBufferHandle, _startVertex: u32, _mem: [*c]const Memory) void;

/// Destroy dynamic vertex buffer.
/// <param name="_handle">Dynamic vertex buffer handle.</param>
pub inline fn destroyDynamicVertexBuffer(_handle: DynamicVertexBufferHandle) void {
    return bgfx_destroy_dynamic_vertex_buffer(_handle);
}
extern fn bgfx_destroy_dynamic_vertex_buffer(_handle: DynamicVertexBufferHandle) void;

/// Returns number of requested or maximum available indices.
/// <param name="_num">Number of required indices.</param>
/// <param name="_index32">Set to `true` if input indices will be 32-bit.</param>
pub inline fn getAvailTransientIndexBuffer(_num: u32, _index32: bool) u32 {
    return bgfx_get_avail_transient_index_buffer(_num, _index32);
}
extern fn bgfx_get_avail_transient_index_buffer(_num: u32, _index32: bool) u32;

/// Returns number of requested or maximum available vertices.
/// <param name="_num">Number of required vertices.</param>
/// <param name="_layout">Vertex layout.</param>
pub inline fn getAvailTransientVertexBuffer(_num: u32, _layout: [*c]const VertexLayout) u32 {
    return bgfx_get_avail_transient_vertex_buffer(_num, _layout);
}
extern fn bgfx_get_avail_transient_vertex_buffer(_num: u32, _layout: [*c]const VertexLayout) u32;

/// Returns number of requested or maximum available instance buffer slots.
/// <param name="_num">Number of required instances.</param>
/// <param name="_stride">Stride per instance.</param>
pub inline fn getAvailInstanceDataBuffer(_num: u32, _stride: u16) u32 {
    return bgfx_get_avail_instance_data_buffer(_num, _stride);
}
extern fn bgfx_get_avail_instance_data_buffer(_num: u32, _stride: u16) u32;

/// Allocate transient index buffer.
/// 
/// <param name="_tib">TransientIndexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.</param>
/// <param name="_num">Number of indices to allocate.</param>
/// <param name="_index32">Set to `true` if input indices will be 32-bit.</param>
pub inline fn allocTransientIndexBuffer(_tib: [*c]TransientIndexBuffer, _num: u32, _index32: bool) void {
    return bgfx_alloc_transient_index_buffer(_tib, _num, _index32);
}
extern fn bgfx_alloc_transient_index_buffer(_tib: [*c]TransientIndexBuffer, _num: u32, _index32: bool) void;

/// Allocate transient vertex buffer.
/// <param name="_tvb">TransientVertexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.</param>
/// <param name="_num">Number of vertices to allocate.</param>
/// <param name="_layout">Vertex layout.</param>
pub inline fn allocTransientVertexBuffer(_tvb: [*c]TransientVertexBuffer, _num: u32, _layout: [*c]const VertexLayout) void {
    return bgfx_alloc_transient_vertex_buffer(_tvb, _num, _layout);
}
extern fn bgfx_alloc_transient_vertex_buffer(_tvb: [*c]TransientVertexBuffer, _num: u32, _layout: [*c]const VertexLayout) void;

/// Check for required space and allocate transient vertex and index
/// buffers. If both space requirements are satisfied function returns
/// true.
/// 
/// <param name="_tvb">TransientVertexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.</param>
/// <param name="_layout">Vertex layout.</param>
/// <param name="_numVertices">Number of vertices to allocate.</param>
/// <param name="_tib">TransientIndexBuffer structure will be filled, and will be valid for the duration of frame, and can be reused for multiple draw calls.</param>
/// <param name="_numIndices">Number of indices to allocate.</param>
/// <param name="_index32">Set to `true` if input indices will be 32-bit.</param>
pub inline fn allocTransientBuffers(_tvb: [*c]TransientVertexBuffer, _layout: [*c]const VertexLayout, _numVertices: u32, _tib: [*c]TransientIndexBuffer, _numIndices: u32, _index32: bool) bool {
    return bgfx_alloc_transient_buffers(_tvb, _layout, _numVertices, _tib, _numIndices, _index32);
}
extern fn bgfx_alloc_transient_buffers(_tvb: [*c]TransientVertexBuffer, _layout: [*c]const VertexLayout, _numVertices: u32, _tib: [*c]TransientIndexBuffer, _numIndices: u32, _index32: bool) bool;

/// Allocate instance data buffer.
/// <param name="_idb">InstanceDataBuffer structure will be filled, and will be valid for duration of frame, and can be reused for multiple draw calls.</param>
/// <param name="_num">Number of instances.</param>
/// <param name="_stride">Instance stride. Must be multiple of 16.</param>
pub inline fn allocInstanceDataBuffer(_idb: [*c]InstanceDataBuffer, _num: u32, _stride: u16) void {
    return bgfx_alloc_instance_data_buffer(_idb, _num, _stride);
}
extern fn bgfx_alloc_instance_data_buffer(_idb: [*c]InstanceDataBuffer, _num: u32, _stride: u16) void;

/// Create draw indirect buffer.
/// <param name="_num">Number of indirect calls.</param>
pub inline fn createIndirectBuffer(_num: u32) IndirectBufferHandle {
    return bgfx_create_indirect_buffer(_num);
}
extern fn bgfx_create_indirect_buffer(_num: u32) IndirectBufferHandle;

/// Destroy draw indirect buffer.
/// <param name="_handle">Indirect buffer handle.</param>
pub inline fn destroyIndirectBuffer(_handle: IndirectBufferHandle) void {
    return bgfx_destroy_indirect_buffer(_handle);
}
extern fn bgfx_destroy_indirect_buffer(_handle: IndirectBufferHandle) void;

/// Create shader from memory buffer.
/// 
/// @remarks
///   Shader binary is obtained by compiling shader offline with shaderc command line tool.
/// 
/// <param name="_mem">Shader binary.</param>
pub inline fn createShader(_mem: [*c]const Memory) ShaderHandle {
    return bgfx_create_shader(_mem);
}
extern fn bgfx_create_shader(_mem: [*c]const Memory) ShaderHandle;

/// Returns the number of uniforms and uniform handles used inside a shader.
/// 
/// @remarks
///   Only non-predefined uniforms are returned.
/// 
/// <param name="_handle">Shader handle.</param>
/// <param name="_uniforms">UniformHandle array where data will be stored.</param>
/// <param name="_max">Maximum capacity of array.</param>
pub inline fn getShaderUniforms(_handle: ShaderHandle, _uniforms: [*c]UniformHandle, _max: u16) u16 {
    return bgfx_get_shader_uniforms(_handle, _uniforms, _max);
}
extern fn bgfx_get_shader_uniforms(_handle: ShaderHandle, _uniforms: [*c]UniformHandle, _max: u16) u16;

/// Set shader debug name.
/// <param name="_handle">Shader handle.</param>
/// <param name="_name">Shader name.</param>
/// <param name="_len">Shader name length (if length is INT32_MAX, it's expected that _name is zero terminated string).</param>
pub inline fn setShaderName(_handle: ShaderHandle, _name: [*c]const u8, _len: i32) void {
    return bgfx_set_shader_name(_handle, _name, _len);
}
extern fn bgfx_set_shader_name(_handle: ShaderHandle, _name: [*c]const u8, _len: i32) void;

/// Destroy shader.
/// 
/// @remark Once a shader program is created with _handle,
///   it is safe to destroy that shader.
/// 
/// <param name="_handle">Shader handle.</param>
pub inline fn destroyShader(_handle: ShaderHandle) void {
    return bgfx_destroy_shader(_handle);
}
extern fn bgfx_destroy_shader(_handle: ShaderHandle) void;

/// Create program with vertex and fragment shaders.
/// <param name="_vsh">Vertex shader.</param>
/// <param name="_fsh">Fragment shader.</param>
/// <param name="_destroyShaders">If true, shaders will be destroyed when program is destroyed.</param>
pub inline fn createProgram(_vsh: ShaderHandle, _fsh: ShaderHandle, _destroyShaders: bool) ProgramHandle {
    return bgfx_create_program(_vsh, _fsh, _destroyShaders);
}
extern fn bgfx_create_program(_vsh: ShaderHandle, _fsh: ShaderHandle, _destroyShaders: bool) ProgramHandle;

/// Create program with compute shader.
/// <param name="_csh">Compute shader.</param>
/// <param name="_destroyShaders">If true, shaders will be destroyed when program is destroyed.</param>
pub inline fn createComputeProgram(_csh: ShaderHandle, _destroyShaders: bool) ProgramHandle {
    return bgfx_create_compute_program(_csh, _destroyShaders);
}
extern fn bgfx_create_compute_program(_csh: ShaderHandle, _destroyShaders: bool) ProgramHandle;

/// Destroy program.
/// <param name="_handle">Program handle.</param>
pub inline fn destroyProgram(_handle: ProgramHandle) void {
    return bgfx_destroy_program(_handle);
}
extern fn bgfx_destroy_program(_handle: ProgramHandle) void;

/// Validate texture parameters.
/// <param name="_depth">Depth dimension of volume texture.</param>
/// <param name="_cubeMap">Indicates that texture contains cubemap.</param>
/// <param name="_numLayers">Number of layers in texture array.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture flags. See `BGFX_TEXTURE_*`.</param>
pub inline fn isTextureValid(_depth: u16, _cubeMap: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) bool {
    return bgfx_is_texture_valid(_depth, _cubeMap, _numLayers, _format, _flags);
}
extern fn bgfx_is_texture_valid(_depth: u16, _cubeMap: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) bool;

/// Validate video codec parameters. Use to check whether the requested
/// combination of codec / bit depth / chroma / dimensions / DPB layout can
/// be hardware decoded on the current device. Coarse capability discovery
/// is `Caps::supported & BGFX_CAPS_VIDEO_DECODE` and `Caps::codecs[]`.
/// <param name="_codec">Video codec. See: `VideoCodec::Enum`.</param>
/// <param name="_chroma">Chroma subsampling. 0 = 4:2:0, 2 = 4:2:2, 4 = 4:4:4.</param>
/// <param name="_bitDepth">Bit depth per component. 8, 10 or 12.</param>
/// <param name="_codedWidth">Coded picture width (macroblock / CTU / superblock aligned).</param>
/// <param name="_codedHeight">Coded picture height.</param>
/// <param name="_maxDpbSlots">Maximum decoded picture buffer slot count.</param>
/// <param name="_maxActiveReferences">Maximum number of reference frames active at once.</param>
pub inline fn isVideoCodecValid(_codec: VideoCodec, _chroma: u8, _bitDepth: u8, _codedWidth: u16, _codedHeight: u16, _maxDpbSlots: u8, _maxActiveReferences: u8) bool {
    return bgfx_is_video_codec_valid(_codec, _chroma, _bitDepth, _codedWidth, _codedHeight, _maxDpbSlots, _maxActiveReferences);
}
extern fn bgfx_is_video_codec_valid(_codec: VideoCodec, _chroma: u8, _bitDepth: u8, _codedWidth: u16, _codedHeight: u16, _maxDpbSlots: u8, _maxActiveReferences: u8) bool;

/// Validate frame buffer parameters.
/// <param name="_num">Number of attachments.</param>
/// <param name="_attachment">Attachment texture info. See: `bgfx::Attachment`.</param>
pub inline fn isFrameBufferValid(_num: u8, _attachment: [*c]const Attachment) bool {
    return bgfx_is_frame_buffer_valid(_num, _attachment);
}
extern fn bgfx_is_frame_buffer_valid(_num: u8, _attachment: [*c]const Attachment) bool;

/// Calculate amount of memory required for texture.
/// <param name="_info">Resulting texture info structure. See: `TextureInfo`.</param>
/// <param name="_width">Width.</param>
/// <param name="_height">Height.</param>
/// <param name="_depth">Depth dimension of volume texture.</param>
/// <param name="_cubeMap">Indicates that texture contains cubemap.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain.</param>
/// <param name="_numLayers">Number of layers in texture array.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
pub inline fn calcTextureSize(_info: [*c]TextureInfo, _width: u16, _height: u16, _depth: u16, _cubeMap: bool, _hasMips: bool, _numLayers: u16, _format: TextureFormat) void {
    return bgfx_calc_texture_size(_info, _width, _height, _depth, _cubeMap, _hasMips, _numLayers, _format);
}
extern fn bgfx_calc_texture_size(_info: [*c]TextureInfo, _width: u16, _height: u16, _depth: u16, _cubeMap: bool, _hasMips: bool, _numLayers: u16, _format: TextureFormat) void;

/// Create texture from memory buffer.
/// <param name="_mem">DDS, KTX or PVR texture binary data.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.</param>
/// <param name="_skip">Skip top level mips when parsing texture.</param>
/// <param name="_info">When non-`NULL` is specified it returns parsed texture information.</param>
pub inline fn createTexture(_mem: [*c]const Memory, _flags: u64, _skip: u8, _info: [*c]TextureInfo) TextureHandle {
    return bgfx_create_texture(_mem, _flags, _skip, _info);
}
extern fn bgfx_create_texture(_mem: [*c]const Memory, _flags: u64, _skip: u8, _info: [*c]TextureInfo) TextureHandle;

/// Create 2D texture.
/// <param name="_width">Width.</param>
/// <param name="_height">Height.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.</param>
/// <param name="_numLayers">Number of layers in texture array.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.</param>
/// <param name="_mem">Texture data. If `_mem` is non-NULL, created texture will be immutable. If `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than 1, expected memory layout is texture and all mips together for each array element.</param>
/// <param name="_external">Native API pointer to texture.</param>
pub inline fn createTexture2D(_width: u16, _height: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64, _mem: [*c]const Memory, _external: u64) TextureHandle {
    return bgfx_create_texture_2d(_width, _height, _hasMips, _numLayers, _format, _flags, _mem, _external);
}
extern fn bgfx_create_texture_2d(_width: u16, _height: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64, _mem: [*c]const Memory, _external: u64) TextureHandle;

/// Create texture with size based on back-buffer ratio. Texture will maintain ratio
/// if back buffer resolution changes.
/// <param name="_ratio">Texture size in respect to back-buffer size. See: `BackbufferRatio::Enum`.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.</param>
/// <param name="_numLayers">Number of layers in texture array.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.</param>
pub inline fn createTexture2DScaled(_ratio: BackbufferRatio, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) TextureHandle {
    return bgfx_create_texture_2d_scaled(_ratio, _hasMips, _numLayers, _format, _flags);
}
extern fn bgfx_create_texture_2d_scaled(_ratio: BackbufferRatio, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) TextureHandle;

/// Allocate transient 2D texture. It's valid until `bgfx::frame` is called, and freed by
/// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
/// of it (clear, blit, compute write).
/// <param name="_width">Width.</param>
/// <param name="_height">Height.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain.</param>
/// <param name="_numLayers">Number of layers in texture array.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST` is required, `BGFX_TEXTURE_READ_BACK` is not allowed.</param>
pub inline fn allocTransientTexture2D(_width: u16, _height: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) TextureHandle {
    return bgfx_alloc_transient_texture_2d(_width, _height, _hasMips, _numLayers, _format, _flags);
}
extern fn bgfx_alloc_transient_texture_2d(_width: u16, _height: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) TextureHandle;

/// Create 3D texture.
/// <param name="_width">Width.</param>
/// <param name="_height">Height.</param>
/// <param name="_depth">Depth.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.</param>
/// <param name="_mem">Texture data. If `_mem` is non-NULL, created texture will be immutable. If `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than 1, expected memory layout is texture and all mips together for each array element.</param>
/// <param name="_external">Native API pointer to texture.</param>
pub inline fn createTexture3D(_width: u16, _height: u16, _depth: u16, _hasMips: bool, _format: TextureFormat, _flags: u64, _mem: [*c]const Memory, _external: u64) TextureHandle {
    return bgfx_create_texture_3d(_width, _height, _depth, _hasMips, _format, _flags, _mem, _external);
}
extern fn bgfx_create_texture_3d(_width: u16, _height: u16, _depth: u16, _hasMips: bool, _format: TextureFormat, _flags: u64, _mem: [*c]const Memory, _external: u64) TextureHandle;

/// Allocate transient 3D texture. It's valid until `bgfx::frame` is called, and freed by
/// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
/// of it (clear, blit, compute write).
/// <param name="_width">Width.</param>
/// <param name="_height">Height.</param>
/// <param name="_depth">Depth.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST` is required, `BGFX_TEXTURE_READ_BACK` is not allowed.</param>
pub inline fn allocTransientTexture3D(_width: u16, _height: u16, _depth: u16, _hasMips: bool, _format: TextureFormat, _flags: u64) TextureHandle {
    return bgfx_alloc_transient_texture_3d(_width, _height, _depth, _hasMips, _format, _flags);
}
extern fn bgfx_alloc_transient_texture_3d(_width: u16, _height: u16, _depth: u16, _hasMips: bool, _format: TextureFormat, _flags: u64) TextureHandle;

/// Create Cube texture.
/// <param name="_size">Cube side size.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain. Ignored when `BGFX_TEXTURE_MIP_COUNT` is set in _flags.</param>
/// <param name="_numLayers">Number of layers in texture array.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.</param>
/// <param name="_mem">Texture data. If `_mem` is non-NULL, created texture will be immutable. If `_mem` is NULL content of the texture is uninitialized. When `_numLayers` is more than</param>
/// <param name="_external">Native API pointer to texture.</param>
pub inline fn createTextureCube(_size: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64, _mem: [*c]const Memory, _external: u64) TextureHandle {
    return bgfx_create_texture_cube(_size, _hasMips, _numLayers, _format, _flags, _mem, _external);
}
extern fn bgfx_create_texture_cube(_size: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64, _mem: [*c]const Memory, _external: u64) TextureHandle;

/// Allocate transient cube texture. It's valid until `bgfx::frame` is called, and freed by
/// bgfx (never destroyed). Its content is undefined: the frame's first use must write all
/// of it (clear, blit, compute write).
/// <param name="_size">Cube side size.</param>
/// <param name="_hasMips">Indicates that texture contains full mip-map chain.</param>
/// <param name="_numLayers">Number of layers in texture array.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_flags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. One of `BGFX_TEXTURE_RT*`, `BGFX_TEXTURE_COMPUTE_WRITE` or `BGFX_TEXTURE_BLIT_DST` is required, `BGFX_TEXTURE_READ_BACK` is not allowed.</param>
pub inline fn allocTransientTextureCube(_size: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) TextureHandle {
    return bgfx_alloc_transient_texture_cube(_size, _hasMips, _numLayers, _format, _flags);
}
extern fn bgfx_alloc_transient_texture_cube(_size: u16, _hasMips: bool, _numLayers: u16, _format: TextureFormat, _flags: u64) TextureHandle;

/// Update 2D texture.
/// 
/// @attention It's valid to update only mutable texture. See `bgfx::createTexture2D` for more info.
/// 
/// <param name="_handle">Texture handle.</param>
/// <param name="_layer">Layer in texture array.</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_x">X offset in texture.</param>
/// <param name="_y">Y offset in texture.</param>
/// <param name="_width">Width of texture block.</param>
/// <param name="_height">Height of texture block.</param>
/// <param name="_mem">Texture update data.</param>
/// <param name="_pitch">Pitch of input image (bytes). When _pitch is set to UINT16_MAX, it will be calculated internally based on _width.</param>
pub inline fn updateTexture2D(_handle: TextureHandle, _layer: u16, _mip: u8, _x: u16, _y: u16, _width: u16, _height: u16, _mem: [*c]const Memory, _pitch: u16) void {
    return bgfx_update_texture_2d(_handle, _layer, _mip, _x, _y, _width, _height, _mem, _pitch);
}
extern fn bgfx_update_texture_2d(_handle: TextureHandle, _layer: u16, _mip: u8, _x: u16, _y: u16, _width: u16, _height: u16, _mem: [*c]const Memory, _pitch: u16) void;

/// Update 3D texture.
/// 
/// @attention It's valid to update only mutable texture. See `bgfx::createTexture3D` for more info.
/// 
/// <param name="_handle">Texture handle.</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_x">X offset in texture.</param>
/// <param name="_y">Y offset in texture.</param>
/// <param name="_z">Z offset in texture.</param>
/// <param name="_width">Width of texture block.</param>
/// <param name="_height">Height of texture block.</param>
/// <param name="_depth">Depth of texture block.</param>
/// <param name="_mem">Texture update data.</param>
pub inline fn updateTexture3D(_handle: TextureHandle, _mip: u8, _x: u16, _y: u16, _z: u16, _width: u16, _height: u16, _depth: u16, _mem: [*c]const Memory) void {
    return bgfx_update_texture_3d(_handle, _mip, _x, _y, _z, _width, _height, _depth, _mem);
}
extern fn bgfx_update_texture_3d(_handle: TextureHandle, _mip: u8, _x: u16, _y: u16, _z: u16, _width: u16, _height: u16, _depth: u16, _mem: [*c]const Memory) void;

/// Update Cube texture.
/// 
/// @attention It's valid to update only mutable texture. See `bgfx::createTextureCube` for more info.
/// 
/// <param name="_handle">Texture handle.</param>
/// <param name="_layer">Layer in texture array.</param>
/// <param name="_side">Cubemap side `BGFX_CUBE_MAP_<POSITIVE or NEGATIVE>_<X, Y or Z>`,   where 0 is +X, 1 is -X, 2 is +Y, 3 is -Y, 4 is +Z, and 5 is -Z.                  +----------+                  |-z       2|                  | ^  +y    |                  | |        |    Unfolded cube:                  | +---->+x |       +----------+----------+----------+----------+       |+y       1|+y       4|+y       0|+y       5|       | ^  -x    | ^  +z    | ^  +x    | ^  -z    |       | |        | |        | |        | |        |       | +---->+z | +---->+x | +---->-z | +---->-x |       +----------+----------+----------+----------+                  |+z       3|                  | ^  -y    |                  | |        |                  | +---->+x |                  +----------+</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_x">X offset in texture.</param>
/// <param name="_y">Y offset in texture.</param>
/// <param name="_width">Width of texture block.</param>
/// <param name="_height">Height of texture block.</param>
/// <param name="_mem">Texture update data.</param>
/// <param name="_pitch">Pitch of input image (bytes). When _pitch is set to UINT16_MAX, it will be calculated internally based on _width.</param>
pub inline fn updateTextureCube(_handle: TextureHandle, _layer: u16, _side: u8, _mip: u8, _x: u16, _y: u16, _width: u16, _height: u16, _mem: [*c]const Memory, _pitch: u16) void {
    return bgfx_update_texture_cube(_handle, _layer, _side, _mip, _x, _y, _width, _height, _mem, _pitch);
}
extern fn bgfx_update_texture_cube(_handle: TextureHandle, _layer: u16, _side: u8, _mip: u8, _x: u16, _y: u16, _width: u16, _height: u16, _mem: [*c]const Memory, _pitch: u16) void;

/// Clear a texture subresource range to zero.
/// 
/// <param name="_handle">Texture handle.</param>
/// <param name="_mip">First mip level.</param>
/// <param name="_numMips">Number of mip levels.</param>
/// <param name="_layer">First array layer (or 3D depth slice base).</param>
/// <param name="_numLayers">Number of layers.</param>
pub inline fn clearTexture(_handle: TextureHandle, _mip: u8, _numMips: u8, _layer: u16, _numLayers: u16) void {
    return bgfx_clear_texture(_handle, _mip, _numMips, _layer, _numLayers);
}
extern fn bgfx_clear_texture(_handle: TextureHandle, _mip: u8, _numMips: u8, _layer: u16, _numLayers: u16) void;

/// Read back texture content.
/// 
/// @remarks
///   Read back is asynchronous, and the result is available at the returned frame.
///   `TextureRegion::z` selects cube face, 3D slice, or array layer. The region must
///   cover the whole mip.
/// 
///   Read back is not intended to be used in the main render loop, since it stalls
///   the GPU.
/// 
/// @attention Texture must be created with `BGFX_TEXTURE_READ_BACK` flag.
///            It's a texture for CPU readback, and can't be a GPU resource
///            at the same time. See `examples/30-picking`.
/// 
/// <param name="_src">Source texture region.</param>
/// <param name="_data">Destination buffer.</param>
pub inline fn readTexture(_src: [*c]const TextureRegion, _data: ?*anyopaque) u32 {
    return bgfx_read_texture(_src, _data);
}
extern fn bgfx_read_texture(_src: [*c]const TextureRegion, _data: ?*anyopaque) u32;

/// Set texture debug name.
/// <param name="_handle">Texture handle.</param>
/// <param name="_name">Texture name.</param>
/// <param name="_len">Texture name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
pub inline fn setTextureName(_handle: TextureHandle, _name: [*c]const u8, _len: i32) void {
    return bgfx_set_texture_name(_handle, _name, _len);
}
extern fn bgfx_set_texture_name(_handle: TextureHandle, _name: [*c]const u8, _len: i32) void;

/// Returns texture direct access pointer.
/// 
/// @attention Availability depends on: `BGFX_CAPS_TEXTURE_DIRECT_ACCESS`. This feature
///   is available on GPUs that have unified memory architecture (UMA) support.
/// 
/// <param name="_handle">Texture handle.</param>
pub inline fn getDirectAccessPtr(_handle: TextureHandle) ?*anyopaque {
    return bgfx_get_direct_access_ptr(_handle);
}
extern fn bgfx_get_direct_access_ptr(_handle: TextureHandle) ?*anyopaque;

/// Destroy texture.
/// <param name="_handle">Texture handle.</param>
pub inline fn destroyTexture(_handle: TextureHandle) void {
    return bgfx_destroy_texture(_handle);
}
extern fn bgfx_destroy_texture(_handle: TextureHandle) void;

/// Create frame buffer (simple).
/// <param name="_width">Texture width.</param>
/// <param name="_height">Texture height.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_textureFlags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.</param>
pub inline fn createFrameBuffer(_width: u16, _height: u16, _format: TextureFormat, _textureFlags: u64) FrameBufferHandle {
    return bgfx_create_frame_buffer(_width, _height, _format, _textureFlags);
}
extern fn bgfx_create_frame_buffer(_width: u16, _height: u16, _format: TextureFormat, _textureFlags: u64) FrameBufferHandle;

/// Create frame buffer with size based on back-buffer ratio. Frame buffer will maintain ratio
/// if back buffer resolution changes.
/// <param name="_ratio">Frame buffer size in respect to back-buffer size. See: `BackbufferRatio::Enum`.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
/// <param name="_textureFlags">Texture creation (see `BGFX_TEXTURE_*`.), and sampler (see `BGFX_SAMPLER_*`) flags. Default texture sampling mode is linear, and wrap mode is repeat. - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap   mode. - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic   sampling.</param>
pub inline fn createFrameBufferScaled(_ratio: BackbufferRatio, _format: TextureFormat, _textureFlags: u64) FrameBufferHandle {
    return bgfx_create_frame_buffer_scaled(_ratio, _format, _textureFlags);
}
extern fn bgfx_create_frame_buffer_scaled(_ratio: BackbufferRatio, _format: TextureFormat, _textureFlags: u64) FrameBufferHandle;

/// Create MRT frame buffer from texture handles (simple).
/// <param name="_num">Number of texture handles.</param>
/// <param name="_handles">Texture attachments.</param>
/// <param name="_destroyTexture">If true, textures will be destroyed when frame buffer is destroyed.</param>
pub inline fn createFrameBufferFromHandles(_num: u8, _handles: [*c]const TextureHandle, _destroyTexture: bool) FrameBufferHandle {
    return bgfx_create_frame_buffer_from_handles(_num, _handles, _destroyTexture);
}
extern fn bgfx_create_frame_buffer_from_handles(_num: u8, _handles: [*c]const TextureHandle, _destroyTexture: bool) FrameBufferHandle;

/// Create MRT frame buffer from texture handles with specific layer and
/// mip level.
/// <param name="_num">Number of attachments.</param>
/// <param name="_attachment">Attachment texture info. See: `bgfx::Attachment`.</param>
/// <param name="_destroyTexture">If true, textures will be destroyed when frame buffer is destroyed.</param>
pub inline fn createFrameBufferFromAttachment(_num: u8, _attachment: [*c]const Attachment, _destroyTexture: bool) FrameBufferHandle {
    return bgfx_create_frame_buffer_from_attachment(_num, _attachment, _destroyTexture);
}
extern fn bgfx_create_frame_buffer_from_attachment(_num: u8, _attachment: [*c]const Attachment, _destroyTexture: bool) FrameBufferHandle;

/// Allocate transient MRT frame buffer from texture handles (simple). It's valid until
/// `bgfx::frame` is called, and freed by bgfx (never destroyed). Attachments can be
/// transient textures (`bgfx::allocTransientTexture2D`) allocated this frame, or textures;
/// textures are never destroyed with it.
/// <param name="_num">Number of texture handles.</param>
/// <param name="_handles">Texture attachments.</param>
pub inline fn allocTransientFrameBufferFromHandles(_num: u8, _handles: [*c]const TextureHandle) FrameBufferHandle {
    return bgfx_alloc_transient_frame_buffer_from_handles(_num, _handles);
}
extern fn bgfx_alloc_transient_frame_buffer_from_handles(_num: u8, _handles: [*c]const TextureHandle) FrameBufferHandle;

/// Allocate transient MRT frame buffer from texture handles with specific layer and mip
/// level. It's valid until `bgfx::frame` is called, and freed by bgfx (never destroyed).
/// Attachments can be transient textures (`bgfx::allocTransientTexture2D`) allocated this
/// frame, or textures; textures are never destroyed with it.
/// <param name="_num">Number of attachments.</param>
/// <param name="_attachment">Attachment texture info. See: `bgfx::Attachment`.</param>
pub inline fn allocTransientFrameBufferFromAttachment(_num: u8, _attachment: [*c]const Attachment) FrameBufferHandle {
    return bgfx_alloc_transient_frame_buffer_from_attachment(_num, _attachment);
}
extern fn bgfx_alloc_transient_frame_buffer_from_attachment(_num: u8, _attachment: [*c]const Attachment) FrameBufferHandle;

/// Create a frame buffer for a window, from a full swap chain description.
/// 
/// @remarks
///   Frame buffer cannot be used for sampling.
/// 
/// @attention Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
/// 
/// <param name="_desc">Swap chain description. See: `bgfx::SwapChain`.</param>
pub inline fn createFrameBufferFromSwapChain(_desc: [*c]const SwapChain) FrameBufferHandle {
    return bgfx_create_frame_buffer_from_swap_chain(_desc);
}
extern fn bgfx_create_frame_buffer_from_swap_chain(_desc: [*c]const SwapChain) FrameBufferHandle;

/// Change a swap chain's size, format or per-surface flags, in place.
/// 
/// The frame buffer handle stays valid, so nothing that refers to it has to be
/// rebuilt. Pass `BGFX_INVALID_HANDLE` to address the window bgfx was
/// initialized with.
/// 
/// @attention Availability depends on: `BGFX_CAPS_SWAP_CHAIN`.
/// 
/// <param name="_handle">Window frame buffer handle. The window bgfx was initialized with is not addressed here; it is `bgfx::reset`'s swap chain.</param>
/// <param name="_desc">Swap chain description. See: `bgfx::SwapChain`.</param>
pub inline fn updateSwapChain(_handle: FrameBufferHandle, _desc: [*c]const SwapChain) void {
    return bgfx_update_swap_chain(_handle, _desc);
}
extern fn bgfx_update_swap_chain(_handle: FrameBufferHandle, _desc: [*c]const SwapChain) void;

/// Set frame buffer debug name.
/// <param name="_handle">Frame buffer handle.</param>
/// <param name="_name">Frame buffer name.</param>
/// <param name="_len">Frame buffer name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
pub inline fn setFrameBufferName(_handle: FrameBufferHandle, _name: [*c]const u8, _len: i32) void {
    return bgfx_set_frame_buffer_name(_handle, _name, _len);
}
extern fn bgfx_set_frame_buffer_name(_handle: FrameBufferHandle, _name: [*c]const u8, _len: i32) void;

/// Obtain texture handle of frame buffer attachment.
/// <param name="_handle">Frame buffer handle.</param>
pub inline fn getTexture(_handle: FrameBufferHandle, _attachment: u8) TextureHandle {
    return bgfx_get_texture(_handle, _attachment);
}
extern fn bgfx_get_texture(_handle: FrameBufferHandle, _attachment: u8) TextureHandle;

/// Destroy frame buffer.
/// <param name="_handle">Frame buffer handle.</param>
pub inline fn destroyFrameBuffer(_handle: FrameBufferHandle) void {
    return bgfx_destroy_frame_buffer(_handle);
}
extern fn bgfx_destroy_frame_buffer(_handle: FrameBufferHandle) void;

/// Create shader uniform parameter.
/// 
/// @remarks
///   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
///      multiple times with the same uniform name. The library will always
///      return the same handle, but the handle reference count will be
///      incremented. This means that the same number of `bgfx::destroyUniform`
///      must be called to properly destroy the uniform.
/// 
///   2. Predefined uniforms (declared in `bgfx_shader.sh`):
///      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
///        view, in pixels.
///      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
///        width and height
///      - `u_view mat4` - view matrix
///      - `u_invView mat4` - inverted view matrix
///      - `u_proj mat4` - projection matrix
///      - `u_invProj mat4` - inverted projection matrix
///      - `u_viewProj mat4` - concatenated view projection matrix
///      - `u_invViewProj mat4` - concatenated inverted view projection matrix
///      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
///      - `u_modelView mat4` - concatenated model view matrix, only first
///        model matrix from array is used.
///      - `u_invModelView mat4` - inverted concatenated model view matrix.
///      - `u_modelViewProj mat4` - concatenated model view projection matrix.
///      - `u_alphaRef float` - alpha reference value for alpha test.
/// 
/// <param name="_name">Uniform name in shader.</param>
/// <param name="_type">Type of uniform (See: `bgfx::UniformType`).</param>
/// <param name="_num">Number of elements in array.</param>
pub inline fn createUniform(_name: [*c]const u8, _type: UniformType, _num: u16) UniformHandle {
    return bgfx_create_uniform(_name, _type, _num);
}
extern fn bgfx_create_uniform(_name: [*c]const u8, _type: UniformType, _num: u16) UniformHandle;

/// Create shader uniform parameter.
/// 
/// @remarks
///   1. Uniform names are unique. It's valid to call `bgfx::createUniform`
///      multiple times with the same uniform name. The library will always
///      return the same handle, but the handle reference count will be
///      incremented. This means that the same number of `bgfx::destroyUniform`
///      must be called to properly destroy the uniform.
/// 
///   2. Predefined uniforms (declared in `bgfx_shader.sh`):
///      - `u_viewRect vec4(x, y, width, height)` - view rectangle for current
///        view, in pixels.
///      - `u_viewTexel vec4(1.0/width, 1.0/height, undef, undef)` - inverse
///        width and height
///      - `u_view mat4` - view matrix
///      - `u_invView mat4` - inverted view matrix
///      - `u_proj mat4` - projection matrix
///      - `u_invProj mat4` - inverted projection matrix
///      - `u_viewProj mat4` - concatenated view projection matrix
///      - `u_invViewProj mat4` - concatenated inverted view projection matrix
///      - `u_model mat4[BGFX_CONFIG_MAX_BONES]` - array of model matrices.
///      - `u_modelView mat4` - concatenated model view matrix, only first
///        model matrix from array is used.
///      - `u_invModelView mat4` - inverted concatenated model view matrix.
///      - `u_modelViewProj mat4` - concatenated model view projection matrix.
///      - `u_alphaRef float` - alpha reference value for alpha test.
/// 
/// <param name="_name">Uniform name in shader.</param>
/// <param name="_freq">Uniform change frequency (See: `bgfx::UniformFreq`).</param>
/// <param name="_type">Type of uniform (See: `bgfx::UniformType`).</param>
/// <param name="_num">Number of elements in array.</param>
pub inline fn createUniformWithFreq(_name: [*c]const u8, _freq: UniformFreq, _type: UniformType, _num: u16) UniformHandle {
    return bgfx_create_uniform_with_freq(_name, _freq, _type, _num);
}
extern fn bgfx_create_uniform_with_freq(_name: [*c]const u8, _freq: UniformFreq, _type: UniformType, _num: u16) UniformHandle;

/// Retrieve uniform info.
/// <param name="_handle">Handle to uniform object.</param>
/// <param name="_info">Uniform info.</param>
pub inline fn getUniformInfo(_handle: UniformHandle, _info: [*c]UniformInfo) void {
    return bgfx_get_uniform_info(_handle, _info);
}
extern fn bgfx_get_uniform_info(_handle: UniformHandle, _info: [*c]UniformInfo) void;

/// Destroy shader uniform parameter.
/// <param name="_handle">Handle to uniform object.</param>
pub inline fn destroyUniform(_handle: UniformHandle) void {
    return bgfx_destroy_uniform(_handle);
}
extern fn bgfx_destroy_uniform(_handle: UniformHandle) void;

/// Create occlusion query. Occlusion queries allow the GPU to determine
/// if any pixels passed the depth test.
pub inline fn createOcclusionQuery() OcclusionQueryHandle {
    return bgfx_create_occlusion_query();
}
extern fn bgfx_create_occlusion_query() OcclusionQueryHandle;

/// Retrieve occlusion query result from previous frame.
/// <param name="_handle">Handle to occlusion query object.</param>
/// <param name="_result">Number of pixels that passed test. This argument can be `NULL` if result of occlusion query is not needed.</param>
pub inline fn getResult(_handle: OcclusionQueryHandle, _result: [*c]i32) OcclusionQueryResult {
    return bgfx_get_result(_handle, _result);
}
extern fn bgfx_get_result(_handle: OcclusionQueryHandle, _result: [*c]i32) OcclusionQueryResult;

/// Destroy occlusion query.
/// <param name="_handle">Handle to occlusion query object.</param>
pub inline fn destroyOcclusionQuery(_handle: OcclusionQueryHandle) void {
    return bgfx_destroy_occlusion_query(_handle);
}
extern fn bgfx_destroy_occlusion_query(_handle: OcclusionQueryHandle) void;

/// Set palette color value.
/// <param name="_index">Index into palette.</param>
/// <param name="_rgba">RGBA floating point values.</param>
pub inline fn setPaletteColor(_index: u8, _rgba: [4]f32) void {
    return bgfx_set_palette_color(_index, _rgba);
}
extern fn bgfx_set_palette_color(_index: u8, _rgba: [4]f32) void;

/// Set palette color value.
/// <param name="_index">Index into palette.</param>
/// <param name="_r">Red value (RGBA floating point values)</param>
/// <param name="_g">Green value (RGBA floating point values)</param>
/// <param name="_b">Blue value (RGBA floating point values)</param>
/// <param name="_a">Alpha value (RGBA floating point values)</param>
pub inline fn setPaletteColorRgba32f(_index: u8, _r: f32, _g: f32, _b: f32, _a: f32) void {
    return bgfx_set_palette_color_rgba32f(_index, _r, _g, _b, _a);
}
extern fn bgfx_set_palette_color_rgba32f(_index: u8, _r: f32, _g: f32, _b: f32, _a: f32) void;

/// Set palette color value.
/// <param name="_index">Index into palette.</param>
/// <param name="_rgba">Packed 32-bit RGBA value.</param>
pub inline fn setPaletteColorRgba8(_index: u8, _rgba: u32) void {
    return bgfx_set_palette_color_rgba8(_index, _rgba);
}
extern fn bgfx_set_palette_color_rgba8(_index: u8, _rgba: u32) void;

/// Set view name.
/// 
/// @remarks
///   This is debug only feature.
/// 
///   In graphics debugger view name will appear as:
/// 
///       "nnnnc <view name>"
///        ^   ^ ^
///        |   +--- compute (C)
///        +------- view id
/// 
/// <param name="_id">View id.</param>
/// <param name="_name">View name.</param>
/// <param name="_len">View name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
pub inline fn setViewName(_id: ViewId, _name: [*c]const u8, _len: i32) void {
    return bgfx_set_view_name(_id, _name, _len);
}
extern fn bgfx_set_view_name(_id: ViewId, _name: [*c]const u8, _len: i32) void;

/// Set view rectangle. Draw primitive outside view will be clipped.
/// <param name="_id">View id.</param>
/// <param name="_x">Position x from the left corner of the window. Can be negative to place view origin outside of the window.</param>
/// <param name="_y">Position y from the top corner of the window. Can be negative to place view origin outside of the window.</param>
/// <param name="_width">Width of view port region.</param>
/// <param name="_height">Height of view port region.</param>
/// <param name="_minDepth">Viewport minimum depth (maps clip-space z=0).</param>
/// <param name="_maxDepth">Viewport maximum depth (maps clip-space z=1).</param>
pub inline fn setViewRect(_id: ViewId, _x: i16, _y: i16, _width: u16, _height: u16, _minDepth: f32, _maxDepth: f32) void {
    return bgfx_set_view_rect(_id, _x, _y, _width, _height, _minDepth, _maxDepth);
}
extern fn bgfx_set_view_rect(_id: ViewId, _x: i16, _y: i16, _width: u16, _height: u16, _minDepth: f32, _maxDepth: f32) void;

/// Set view rectangle. Draw primitive outside view will be clipped.
/// <param name="_id">View id.</param>
/// <param name="_x">Position x from the left corner of the window. Can be negative to place view origin outside of the window.</param>
/// <param name="_y">Position y from the top corner of the window. Can be negative to place view origin outside of the window.</param>
/// <param name="_ratio">Width and height will be set in respect to back-buffer size. See: `BackbufferRatio::Enum`.</param>
pub inline fn setViewRectRatio(_id: ViewId, _x: i16, _y: i16, _ratio: BackbufferRatio) void {
    return bgfx_set_view_rect_ratio(_id, _x, _y, _ratio);
}
extern fn bgfx_set_view_rect_ratio(_id: ViewId, _x: i16, _y: i16, _ratio: BackbufferRatio) void;

/// Set view scissor. Draw primitive outside view will be clipped. When
/// _x, _y, _width and _height are set to 0, scissor will be disabled.
/// <param name="_id">View id.</param>
/// <param name="_x">Position x from the left corner of the window.</param>
/// <param name="_y">Position y from the top corner of the window.</param>
/// <param name="_width">Width of view scissor region.</param>
/// <param name="_height">Height of view scissor region.</param>
pub inline fn setViewScissor(_id: ViewId, _x: u16, _y: u16, _width: u16, _height: u16) void {
    return bgfx_set_view_scissor(_id, _x, _y, _width, _height);
}
extern fn bgfx_set_view_scissor(_id: ViewId, _x: u16, _y: u16, _width: u16, _height: u16) void;

/// Set view depth bias. Applies to all draws in the view unless overridden per-draw
/// with `bgfx::setDepthControl`.
/// <param name="_id">View id.</param>
/// <param name="_constant">Constant depth bias.</param>
/// <param name="_slopeScale">Slope-scaled depth bias.</param>
/// <param name="_clamp">Depth bias clamp.</param>
pub inline fn setViewDepthBias(_id: ViewId, _constant: i32, _slopeScale: f32, _clamp: f32) void {
    return bgfx_set_view_depth_bias(_id, _constant, _slopeScale, _clamp);
}
extern fn bgfx_set_view_depth_bias(_id: ViewId, _constant: i32, _slopeScale: f32, _clamp: f32) void;

/// Set view multisample coverage mask. Combined with the per-draw mask set by
/// `bgfx::setSampleMask`, so a draw can narrow the view's mask but not widen it.
/// <param name="_id">View id.</param>
/// <param name="_mask">Sample coverage mask.</param>
pub inline fn setViewSampleMask(_id: ViewId, _mask: u32) void {
    return bgfx_set_view_sample_mask(_id, _mask);
}
extern fn bgfx_set_view_sample_mask(_id: ViewId, _mask: u32) void;

/// Set view clear flags.
/// <param name="_id">View id.</param>
/// <param name="_flags">Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear operation. See: `BGFX_CLEAR_*`.</param>
/// <param name="_rgba">Color clear value.</param>
/// <param name="_depth">Depth clear value.</param>
/// <param name="_stencil">Stencil clear value.</param>
pub inline fn setViewClear(_id: ViewId, _flags: u16, _rgba: u32, _depth: f32, _stencil: u8) void {
    return bgfx_set_view_clear(_id, _flags, _rgba, _depth, _stencil);
}
extern fn bgfx_set_view_clear(_id: ViewId, _flags: u16, _rgba: u32, _depth: f32, _stencil: u8) void;

/// Set view clear flags with different clear color for each
/// frame buffer texture. `bgfx::setPaletteColor` must be used to set up a
/// clear color palette. Frame buffer attachment with palette index set to
/// `UINT8_MAX` is not cleared.
/// <param name="_id">View id.</param>
/// <param name="_flags">Clear flags. Use `BGFX_CLEAR_NONE` to remove any clear operation. See: `BGFX_CLEAR_*`.</param>
/// <param name="_depth">Depth clear value.</param>
/// <param name="_stencil">Stencil clear value.</param>
/// <param name="_c0">Palette index for frame buffer attachment 0.</param>
/// <param name="_c1">Palette index for frame buffer attachment 1.</param>
/// <param name="_c2">Palette index for frame buffer attachment 2.</param>
/// <param name="_c3">Palette index for frame buffer attachment 3.</param>
/// <param name="_c4">Palette index for frame buffer attachment 4.</param>
/// <param name="_c5">Palette index for frame buffer attachment 5.</param>
/// <param name="_c6">Palette index for frame buffer attachment 6.</param>
/// <param name="_c7">Palette index for frame buffer attachment 7.</param>
pub inline fn setViewClearMrt(_id: ViewId, _flags: u16, _depth: f32, _stencil: u8, _c0: u8, _c1: u8, _c2: u8, _c3: u8, _c4: u8, _c5: u8, _c6: u8, _c7: u8) void {
    return bgfx_set_view_clear_mrt(_id, _flags, _depth, _stencil, _c0, _c1, _c2, _c3, _c4, _c5, _c6, _c7);
}
extern fn bgfx_set_view_clear_mrt(_id: ViewId, _flags: u16, _depth: f32, _stencil: u8, _c0: u8, _c1: u8, _c2: u8, _c3: u8, _c4: u8, _c5: u8, _c6: u8, _c7: u8) void;

/// Set view sorting mode.
/// 
/// @remarks
///   View mode must be set prior calling `bgfx::submit` for the view.
/// 
/// <param name="_id">View id.</param>
/// <param name="_mode">View sort mode. See `ViewMode::Enum`.</param>
pub inline fn setViewMode(_id: ViewId, _mode: ViewMode) void {
    return bgfx_set_view_mode(_id, _mode);
}
extern fn bgfx_set_view_mode(_id: ViewId, _mode: ViewMode) void;

/// Set view frame buffer.
/// 
/// @remarks
///   Not persistent after `bgfx::reset` call.
/// 
/// <param name="_id">View id.</param>
/// <param name="_handle">Frame buffer handle. Passing `BGFX_INVALID_HANDLE` as frame buffer handle will draw primitives from this view into default back buffer.</param>
pub inline fn setViewFrameBuffer(_id: ViewId, _handle: FrameBufferHandle) void {
    return bgfx_set_view_frame_buffer(_id, _handle);
}
extern fn bgfx_set_view_frame_buffer(_id: ViewId, _handle: FrameBufferHandle) void;

/// Set view's view matrix and projection matrix,
/// all draw primitives in this view will use these two matrices.
/// <param name="_id">View id.</param>
/// <param name="_view">View matrix.</param>
/// <param name="_proj">Projection matrix.</param>
pub inline fn setViewTransform(_id: ViewId, _view: ?*const anyopaque, _proj: ?*const anyopaque) void {
    return bgfx_set_view_transform(_id, _view, _proj);
}
extern fn bgfx_set_view_transform(_id: ViewId, _view: ?*const anyopaque, _proj: ?*const anyopaque) void;

/// Post submit view reordering. A view in `_order` that currently renders
/// outside the remapped range swaps places with the view it displaces, so the
/// order stays a permutation of all view ids.
/// <param name="_id">First view id.</param>
/// <param name="_num">Number of views to remap.</param>
/// <param name="_order">View remap id table. Passing `NULL` will reset view ids to default state.</param>
pub inline fn setViewOrder(_id: ViewId, _num: u16, _order: [*c]const ViewId) void {
    return bgfx_set_view_order(_id, _num, _order);
}
extern fn bgfx_set_view_order(_id: ViewId, _num: u16, _order: [*c]const ViewId) void;

/// Set view shading rate.
/// 
/// @attention Availability depends on: `BGFX_CAPS_VARIABLE_RATE_SHADING`.
/// 
/// <param name="_id">View id.</param>
/// <param name="_shadingRate">Shading rate.</param>
pub inline fn setViewShadingRate(_id: ViewId, _shadingRate: ShadingRate) void {
    return bgfx_set_view_shading_rate(_id, _shadingRate);
}
extern fn bgfx_set_view_shading_rate(_id: ViewId, _shadingRate: ShadingRate) void;

/// Reset all view settings to default, including the view name.
/// <param name="_id">_id View id.</param>
pub inline fn resetView(_id: ViewId) void {
    return bgfx_reset_view(_id);
}
extern fn bgfx_reset_view(_id: ViewId) void;

/// Begin submitting draw calls from thread. Obtains an encoder that can be
/// used to submit draw calls, compute dispatches, and state changes.
/// 
/// In multithreaded mode (`BGFX_CONFIG_MULTITHREADED=1`), multiple threads
/// can each obtain their own encoder and submit draw calls in parallel.
/// Each encoder writes into its own uniform buffer, so there is no
/// contention between threads. The maximum number of simultaneous encoders
/// is configured via `Limits.maxEncoders` in `bgfx::Init` (default: 8).
/// 
/// When called from the API thread (the thread that called `bgfx::init`)
/// with `_forceNewEncoder` set to `false`, the default internal encoder
/// (encoder 0) is returned. This is the same encoder used by the legacy
/// non-encoder API (`bgfx::setState`, `bgfx::submit`, etc.). When called
/// from a worker thread (or with `_forceNewEncoder` set to `true`), a new
/// encoder is allocated from the encoder pool.
/// 
/// @remarks
///   The returned `Encoder` pointer is valid until `bgfx::end` is called
///   with it. All encoders must be ended before `bgfx::frame` is called.
///   If `bgfx::frame` is called while encoders are still active, it will
///   wait for them to finish. Returns `NULL` if no encoder slots are
///   available (all `maxEncoders` slots are in use).
///   See also: `bgfx::end`, `bgfx::frame`.
/// 
/// <param name="_forceNewEncoder">Force allocation of a new encoder from the pool, even when called from the API thread.</param>
pub inline fn encoderBegin(_forceNewEncoder: bool) ?*Encoder {
    return bgfx_encoder_begin(_forceNewEncoder);
}
extern fn bgfx_encoder_begin(_forceNewEncoder: bool) ?*Encoder;

/// End submitting draw calls from thread. Returns the encoder obtained from
/// `bgfx::begin` back to the encoder pool.
/// 
/// After this call the `Encoder` pointer is no longer valid and must not
/// be used. The encoder's recorded draw calls and state changes are finalized
/// and will be included in the next frame when `bgfx::frame` is called.
/// 
/// @remarks
///   Must be called from the same thread that called `bgfx::begin` for
///   this encoder. All encoders must be ended before `bgfx::frame` is
///   called. The default encoder (encoder 0, used by the legacy API) is
///   managed internally and does not need to be passed to `bgfx::end`;
///   passing it is harmless but has no effect.
///   See also: `bgfx::begin`, `bgfx::frame`.
/// 
/// <param name="_encoder">Encoder.</param>
pub inline fn encoderEnd(_encoder: ?*Encoder) void {
    return bgfx_encoder_end(_encoder);
}
extern fn bgfx_encoder_end(_encoder: ?*Encoder) void;

/// Sets a debug marker. This allows you to group graphics calls together for easy browsing in
/// graphics debugging tools.
/// <param name="_name">Marker name.</param>
/// <param name="_len">Marker name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
extern fn bgfx_encoder_set_marker(self: ?*Encoder, _name: [*c]const u8, _len: i32) void;

/// Set render states for draw primitive.
/// 
/// @remarks
///   1. To set up more complex states use:
///      `BGFX_STATE_ALPHA_REF(_ref)`,
///      `BGFX_STATE_POINT_SIZE(_size)`,
///      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
///      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
///      `BGFX_STATE_BLEND_EQUATION(_equation)`,
///      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
///   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
///      equation is specified.
/// 
/// <param name="_state">State flags. Default state for primitive type is   triangles. See: `BGFX_STATE_DEFAULT`.   - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.   - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.   - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.   - `BGFX_STATE_CULL_*` - Backface culling mode.   - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.   - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.   - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.</param>
/// <param name="_rgba">Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and   `BGFX_STATE_BLEND_INV_FACTOR` blend modes.</param>
extern fn bgfx_encoder_set_state(self: ?*Encoder, _state: u64, _rgba: u32) void;

/// Set condition for rendering.
/// <param name="_handle">Occlusion query handle.</param>
/// <param name="_visible">Render if occlusion query is visible.</param>
extern fn bgfx_encoder_set_condition(self: ?*Encoder, _handle: OcclusionQueryHandle, _visible: bool) void;

/// Set stencil test state.
/// <param name="_fstencil">Front stencil state.</param>
/// <param name="_bstencil">Back stencil state. If back is set to `BGFX_STENCIL_NONE` _fstencil is applied to both front and back facing primitives.</param>
extern fn bgfx_encoder_set_stencil(self: ?*Encoder, _fstencil: u32, _bstencil: u32) void;

/// Set multisample coverage mask for draw primitive. Samples whose bit is clear
/// in the mask are never written, regardless of the coverage the rasterizer
/// computes. Only has an effect when rendering to a multisampled target.
/// <param name="_mask">Sample coverage mask.</param>
extern fn bgfx_encoder_set_sample_mask(self: ?*Encoder, _mask: u32) void;

/// Set scissor for draw primitive.
/// 
/// @remark
///   To scissor for all primitives in view see `bgfx::setViewScissor`.
/// 
/// <param name="_x">Position x from the left corner of the window.</param>
/// <param name="_y">Position y from the top corner of the window.</param>
/// <param name="_width">Width of view scissor region.</param>
/// <param name="_height">Height of view scissor region.</param>
extern fn bgfx_encoder_set_scissor(self: ?*Encoder, _x: u16, _y: u16, _width: u16, _height: u16) u16;

/// Set scissor from cache for draw primitive.
/// 
/// @remark
///   To scissor for all primitives in view see `bgfx::setViewScissor`.
/// 
/// <param name="_cache">Index in scissor cache.</param>
extern fn bgfx_encoder_set_scissor_cached(self: ?*Encoder, _cache: u16) void;

/// Set depth control (depth bias and depth clip) for draw primitive. Overrides the
/// view depth bias for this draw.
/// <param name="_constant">Constant depth bias.</param>
/// <param name="_slopeScale">Slope-scaled depth bias.</param>
/// <param name="_clamp">Depth bias clamp.</param>
/// <param name="_depthClamp">Disable depth clipping and clamp NDC depth to the [0,1] range instead.</param>
extern fn bgfx_encoder_set_depth_control(self: ?*Encoder, _constant: i32, _slopeScale: f32, _clamp: f32, _depthClamp: bool) u16;

/// Set depth control from depth-control cache for draw primitive.
/// <param name="_cache">Index in depth control cache.</param>
extern fn bgfx_encoder_set_depth_control_cached(self: ?*Encoder, _cache: u16) void;

/// Set model matrix for draw primitive. If it is not called,
/// the model will be rendered with an identity model matrix.
/// <param name="_mtx">Pointer to first matrix in array.</param>
/// <param name="_num">Number of matrices in array.</param>
extern fn bgfx_encoder_set_transform(self: ?*Encoder, _mtx: ?*const anyopaque, _num: u16) u32;

///  Set model matrix from matrix cache for draw primitive.
/// <param name="_cache">Index in matrix cache.</param>
/// <param name="_num">Number of matrices from cache.</param>
extern fn bgfx_encoder_set_transform_cached(self: ?*Encoder, _cache: u32, _num: u16) void;

/// Reserve matrices in internal matrix cache.
/// 
/// @attention Pointer returned can be modified until `bgfx::frame` is called.
/// 
/// <param name="_transform">Pointer to `Transform` structure.</param>
/// <param name="_num">Number of matrices.</param>
extern fn bgfx_encoder_alloc_transform(self: ?*Encoder, _transform: [*c]Transform, _num: u16) u32;

/// Set shader uniform parameter for draw primitive.
/// <param name="_handle">Uniform.</param>
/// <param name="_value">Pointer to uniform data.</param>
/// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
extern fn bgfx_encoder_set_uniform(self: ?*Encoder, _handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void;

/// Set shader uniform parameter by reference. Unlike `Encoder::setUniform`, the data
/// is not copied immediately; the renderer reads it from `_value` at frame render
/// time. The pointer must remain valid and unchanged until the frame is rendered
/// (up to two `bgfx::frame` calls with multithreaded submission).
/// <param name="_handle">Uniform.</param>
/// <param name="_value">Pointer to uniform data. Must stay valid until the frame is rendered.</param>
/// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
extern fn bgfx_encoder_set_uniform_ref(self: ?*Encoder, _handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void;

/// Set shader uniform parameter for view.
/// 
/// @attention Uniform must be created with `bgfx::UniformFreq::View` argument.
/// 
/// <param name="_id">View id.</param>
/// <param name="_handle">Uniform.</param>
/// <param name="_value">Pointer to uniform data.</param>
/// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
pub inline fn setViewUniform(_id: ViewId, _handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void {
    return bgfx_set_view_uniform(_id, _handle, _value, _num);
}
extern fn bgfx_set_view_uniform(_id: ViewId, _handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void;

/// Set shader uniform parameter for frame.
/// 
/// @attention Uniform must be created with `bgfx::UniformFreq::Frame` argument.
/// 
/// <param name="_handle">Uniform.</param>
/// <param name="_value">Pointer to uniform data.</param>
/// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
pub inline fn setFrameUniform(_handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void {
    return bgfx_set_frame_uniform(_handle, _value, _num);
}
extern fn bgfx_set_frame_uniform(_handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void;

/// Set index buffer for draw primitive.
/// <param name="_handle">Index buffer.</param>
/// <param name="_firstIndex">First index to render.</param>
/// <param name="_numIndices">Number of indices to render.</param>
extern fn bgfx_encoder_set_index_buffer(self: ?*Encoder, _handle: IndexBufferHandle, _firstIndex: u32, _numIndices: u32) void;

/// Set index buffer for draw primitive.
/// <param name="_handle">Dynamic index buffer.</param>
/// <param name="_firstIndex">First index to render.</param>
/// <param name="_numIndices">Number of indices to render.</param>
extern fn bgfx_encoder_set_dynamic_index_buffer(self: ?*Encoder, _handle: DynamicIndexBufferHandle, _firstIndex: u32, _numIndices: u32) void;

/// Set index buffer for draw primitive.
/// <param name="_tib">Transient index buffer.</param>
/// <param name="_firstIndex">First index to render.</param>
/// <param name="_numIndices">Number of indices to render.</param>
extern fn bgfx_encoder_set_transient_index_buffer(self: ?*Encoder, _tib: [*c]const TransientIndexBuffer, _firstIndex: u32, _numIndices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
extern fn bgfx_encoder_set_vertex_buffer(self: ?*Encoder, _stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
/// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
extern fn bgfx_encoder_set_vertex_buffer_with_layout(self: ?*Encoder, _stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Dynamic vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
extern fn bgfx_encoder_set_dynamic_vertex_buffer(self: ?*Encoder, _stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Dynamic vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
/// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
extern fn bgfx_encoder_set_dynamic_vertex_buffer_with_layout(self: ?*Encoder, _stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_tvb">Transient vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
extern fn bgfx_encoder_set_transient_vertex_buffer(self: ?*Encoder, _stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_tvb">Transient vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
/// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
extern fn bgfx_encoder_set_transient_vertex_buffer_with_layout(self: ?*Encoder, _stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void;

/// Set number of vertices for auto generated vertices use in conjunction
/// with gl_VertexID.
/// 
/// 
/// <param name="_numVertices">Number of vertices.</param>
extern fn bgfx_encoder_set_vertex_count(self: ?*Encoder, _numVertices: u32) void;

/// Set instance data buffer for draw primitive.
/// <param name="_idb">Transient instance data buffer.</param>
/// <param name="_start">First instance data.</param>
/// <param name="_num">Number of data instances.</param>
extern fn bgfx_encoder_set_instance_data_buffer(self: ?*Encoder, _idb: [*c]const InstanceDataBuffer, _start: u32, _num: u32) void;

/// Set instance data buffer for draw primitive.
/// <param name="_handle">Vertex buffer.</param>
/// <param name="_startVertex">First instance data.</param>
/// <param name="_num">Number of data instances.</param>
extern fn bgfx_encoder_set_instance_data_from_vertex_buffer(self: ?*Encoder, _handle: VertexBufferHandle, _startVertex: u32, _num: u32) void;

/// Set instance data buffer for draw primitive.
/// <param name="_handle">Dynamic vertex buffer.</param>
/// <param name="_startVertex">First instance data.</param>
/// <param name="_num">Number of data instances.</param>
extern fn bgfx_encoder_set_instance_data_from_dynamic_vertex_buffer(self: ?*Encoder, _handle: DynamicVertexBufferHandle, _startVertex: u32, _num: u32) void;

/// Set number of instances for auto generated instances use in conjunction
/// with gl_InstanceID.
/// 
/// 
/// <param name="_numInstances">Number of instances.</param>
extern fn bgfx_encoder_set_instance_count(self: ?*Encoder, _numInstances: u32) void;

/// Set texture stage for draw primitive.
/// <param name="_stage">Texture unit.</param>
/// <param name="_sampler">Program sampler.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_flags">Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.</param>
extern fn bgfx_encoder_set_texture(self: ?*Encoder, _stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _flags: u32) void;

/// Set texture stage for draw primitive, selecting a sub-range of the
/// texture's array layers and mip levels.
/// <param name="_stage">Texture unit.</param>
/// <param name="_sampler">Program sampler.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_firstLayer">First array layer.</param>
/// <param name="_numLayers">Number of array layers.</param>
/// <param name="_firstMip">First (most detailed) mip level.</param>
/// <param name="_numMips">Number of mip levels.</param>
/// <param name="_flags">Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.</param>
/// <param name="_lodMin">Lowest (most detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`.</param>
/// <param name="_lodMax">Highest (least detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it unclamped.</param>
extern fn bgfx_encoder_set_texture_view(self: ?*Encoder, _stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _firstMip: u8, _numMips: u8, _flags: u32, _lodMin: u8, _lodMax: u8) void;

/// Submit an empty primitive for rendering. Uniforms and draw state
/// will be applied but no geometry will be submitted. Useful in cases
/// when no other draw/compute primitive is submitted to view, but it's
/// desired to execute clear view.
/// 
/// @remark
///   These empty draw calls will sort before ordinary draw calls.
/// 
/// <param name="_id">View id.</param>
extern fn bgfx_encoder_touch(self: ?*Encoder, _id: ViewId) void;

/// Submit primitive for rendering.
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
extern fn bgfx_encoder_submit(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _depth: u32, _flags: u8) void;

/// Submit primitive with occlusion query for rendering.
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_occlusionQuery">Occlusion query.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
extern fn bgfx_encoder_submit_occlusion_query(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _occlusionQuery: OcclusionQueryHandle, _depth: u32, _flags: u8) void;

/// Submit primitive for rendering with index and instance data info from
/// indirect buffer.
/// 
/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
/// 
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_indirectHandle">Indirect buffer.</param>
/// <param name="_start">First element in indirect buffer.</param>
/// <param name="_num">Number of draws.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
extern fn bgfx_encoder_submit_indirect(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _depth: u32, _flags: u8) void;

/// Submit primitive for rendering with index and instance data info and
/// draw count from indirect buffers.
/// 
/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
/// 
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_indirectHandle">Indirect buffer.</param>
/// <param name="_start">First element in indirect buffer.</param>
/// <param name="_numHandle">Buffer for number of draws. Must be   created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.</param>
/// <param name="_numIndex">Element in number buffer.</param>
/// <param name="_numMax">Max number of draws.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
extern fn bgfx_encoder_submit_indirect_count(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _numHandle: IndexBufferHandle, _numIndex: u32, _numMax: u32, _depth: u32, _flags: u8) void;

/// Set compute index buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Index buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
extern fn bgfx_encoder_set_compute_index_buffer(self: ?*Encoder, _stage: u8, _handle: IndexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute vertex buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Vertex buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
extern fn bgfx_encoder_set_compute_vertex_buffer(self: ?*Encoder, _stage: u8, _handle: VertexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute dynamic index buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Dynamic index buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
extern fn bgfx_encoder_set_compute_dynamic_index_buffer(self: ?*Encoder, _stage: u8, _handle: DynamicIndexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute dynamic vertex buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Dynamic vertex buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
extern fn bgfx_encoder_set_compute_dynamic_vertex_buffer(self: ?*Encoder, _stage: u8, _handle: DynamicVertexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute indirect buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Indirect buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
extern fn bgfx_encoder_set_compute_indirect_buffer(self: ?*Encoder, _stage: u8, _handle: IndirectBufferHandle, _access: Access) void;

/// Set compute image from texture.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_access">Image access. See `Access::Enum`.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
extern fn bgfx_encoder_set_image(self: ?*Encoder, _stage: u8, _handle: TextureHandle, _mip: u8, _access: Access, _format: TextureFormat) void;

/// Set compute image stage for draw primitive, selecting a sub-range of the
/// texture's array layers and mip levels.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_firstLayer">First array layer.</param>
/// <param name="_numLayers">Number of array layers.</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_access">Image access. See `Access::Enum`.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
extern fn bgfx_encoder_set_image_view(self: ?*Encoder, _stage: u8, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _mip: u8, _access: Access, _format: TextureFormat) void;

/// Dispatch compute.
/// <param name="_id">View id.</param>
/// <param name="_program">Compute program.</param>
/// <param name="_numX">Number of groups X.</param>
/// <param name="_numY">Number of groups Y.</param>
/// <param name="_numZ">Number of groups Z.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
extern fn bgfx_encoder_dispatch(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _numX: u32, _numY: u32, _numZ: u32, _flags: u8) void;

/// Dispatch compute indirect.
/// <param name="_id">View id.</param>
/// <param name="_program">Compute program.</param>
/// <param name="_indirectHandle">Indirect buffer.</param>
/// <param name="_start">First element in indirect buffer.</param>
/// <param name="_num">Number of dispatches.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
extern fn bgfx_encoder_dispatch_indirect(self: ?*Encoder, _id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _flags: u8) void;

/// Discard previously set state for draw or compute call.
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
extern fn bgfx_encoder_discard(self: ?*Encoder, _flags: u8) void;

/// Blit texture region between two textures.
/// 
/// @remarks
///   The copy covers the region the two sides have in common: each side gives
///   the origin it starts at, and the size is the smaller of the two extents.
///   A zero `width`, `height` or `depth` extends to the rest of that mip.
/// 
///   Blit is performed on GPU, and it is ordered within the view. In views, all
///   draw commands are executed after blit and compute commands.
/// 
/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
/// 
/// @attention A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
///   be blitted whole: both sides start at the origin of mips of the same size, and
///   the copy covers the whole mip.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination texture region.</param>
/// <param name="_src">Source texture region.</param>
extern fn bgfx_encoder_blit(self: ?*Encoder, _id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const TextureRegion) void;

/// Blit buffer region between two buffers.
/// 
/// @remarks
///   The source region gives the number of bytes copied, and the destination
///   region gives only the offset they land at. A zero `size` copies the rest of
///   the source buffer. `rowPitch` and `slicePitch` are unused.
/// 
///   Buffer blit is performed on GPU, and it is ordered within the view, same as
///   texture blit. In views, all draw commands are executed after blit and compute
///   commands.
/// 
/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
/// @attention Source and destination buffer must be different.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination buffer region.</param>
/// <param name="_src">Source buffer region.</param>
extern fn bgfx_encoder_blit_buffer(self: ?*Encoder, _id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const BufferRegion) void;

/// Blit texture region into buffer.
/// 
/// @remarks
///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
///   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
///   them tightly. `BufferRegion::init` fills in the layout the backend copies
///   fastest, and bgfx repacks internally for any other layout.
/// 
///   Blit is performed on GPU, and it is ordered within the view, same as texture
///   blit. In views, all draw commands are executed after blit and compute commands.
/// 
/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination buffer region.</param>
/// <param name="_src">Source texture region.</param>
extern fn bgfx_encoder_blit_to_buffer(self: ?*Encoder, _id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const TextureRegion) void;

/// Blit buffer contents into texture region.
/// 
/// @remarks
///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
///   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
///   them tightly packed. `BufferRegion::init` fills in the layout the backend
///   copies fastest, and bgfx repacks internally for any other layout.
/// 
///   Blit is performed on GPU, and it is ordered within the view, same as texture
///   blit. In views, all draw commands are executed after blit and compute commands.
/// 
/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination texture region.</param>
/// <param name="_src">Source buffer region.</param>
extern fn bgfx_encoder_blit_from_buffer(self: ?*Encoder, _id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const BufferRegion) void;

/// Request screen shot of window back buffer.
/// 
/// @remarks
///   `bgfx::CallbackI::screenShot` must be implemented.
/// @attention Frame buffer handle must be created with OS' target native window handle.
/// 
/// <param name="_handle">Frame buffer handle. If handle is `BGFX_INVALID_HANDLE` request will be made for main window back buffer.</param>
/// <param name="_filePath">Will be passed to `bgfx::CallbackI::screenShot` callback. If the device is lost before the screenshot is taken, `bgfx::CallbackI::fatal` reports `Fatal::DeviceLost` in that frame and `screenShot` is not called for this request.</param>
pub inline fn requestScreenShot(_handle: FrameBufferHandle, _filePath: [*c]const u8) void {
    return bgfx_request_screen_shot(_handle, _filePath);
}
extern fn bgfx_request_screen_shot(_handle: FrameBufferHandle, _filePath: [*c]const u8) void;

/// Render frame. Executes the actual GPU rendering work for one frame.
/// 
/// In the default **multithreaded** configuration, `bgfx::renderFrame` runs
/// on the **render thread** while `bgfx::frame` runs on the **API thread**.
/// Their interaction is as follows:
/// 
///   1. The render thread calls `bgfx::renderFrame`, which blocks waiting
///      for the API thread to signal that a new frame is ready.
///   2. On the API thread, `bgfx::frame` finishes building the frame,
///      swaps internal submit/render buffers, and signals the render thread.
///   3. `bgfx::renderFrame` wakes up, executes pre-render commands,
///      submits GPU draw calls, executes post-render commands, flips the
///      back buffer, then signals back to the API thread that rendering
///      is complete.
///   4. The API thread's next `bgfx::frame` call waits for this completion
///      signal before swapping buffers again.
/// 
/// This double-buffered semaphore handshake allows the API thread and
/// render thread to run in parallel, overlapping CPU frame building with
/// GPU rendering.
/// 
/// @attention `bgfx::renderFrame` is a blocking call. It waits for
///   `bgfx::frame` to be called from the API thread to process the frame.
///   If a timeout value is passed, the call will return
///   `RenderFrame::Timeout` even if `bgfx::frame` has not been called.
///   A value of -1 (default) means wait indefinitely (up to
///   `BGFX_CONFIG_API_SEMAPHORE_TIMEOUT`).
/// 
/// @warning This call should only be used on platforms that don't allow
///   creating a separate rendering thread. If it is called before
///   `bgfx::init`, the internal render thread won't be created by the
///   `bgfx::init` call, and the user is responsible for calling
///   `bgfx::renderFrame` on the render thread each frame. If both
///   `bgfx::renderFrame` and `bgfx::init` are called from the same
///   thread, bgfx operates in single-threaded mode and `bgfx::frame`
///   will internally invoke `bgfx::renderFrame` automatically.
///   See also: `bgfx::frame`.
/// 
/// <param name="_msecs">Timeout in milliseconds.</param>
pub inline fn renderFrame(_msecs: i32) RenderFrame {
    return bgfx_render_frame(_msecs);
}
extern fn bgfx_render_frame(_msecs: i32) RenderFrame;

/// Bind a native window to a secondary swap chain created with a NULL nwh.
/// Pass NULL to detach and discard any pending presentation. Keep nwh NULL
/// in updateSwapChain. After a successful detach the old window can be released.
/// Detach before binding a different window. Rebinding the same window is a no-op.
/// 
/// @warning Call only on the render thread between renderFrame calls, after
///   the frame creating the swap chain has been processed.
/// 
/// <param name="_handle">Window frame buffer handle.</param>
/// <param name="_nwh">Native window handle or NULL to detach.</param>
pub inline fn setSwapChainWindow(_handle: FrameBufferHandle, _nwh: ?*anyopaque) bool {
    return bgfx_set_swap_chain_window(_handle, _nwh);
}
extern fn bgfx_set_swap_chain_window(_handle: FrameBufferHandle, _nwh: ?*anyopaque) bool;

/// Get internal data for interop.
/// 
/// @attention It's expected you understand some bgfx internals before you
///   use this call.
/// 
/// @warning Must be called only on render thread.
/// 
pub inline fn getInternalData() [*c]const InternalData {
    return bgfx_get_internal_data();
}
extern fn bgfx_get_internal_data() [*c]const InternalData;

/// Sets a debug marker. This allows you to group graphics calls together for easy browsing in
/// graphics debugging tools.
/// <param name="_name">Marker name.</param>
/// <param name="_len">Marker name length (if length is INT32_MAX, it's expected that _name is zero terminated string.</param>
pub inline fn setMarker(_name: [*c]const u8, _len: i32) void {
    return bgfx_set_marker(_name, _len);
}
extern fn bgfx_set_marker(_name: [*c]const u8, _len: i32) void;

/// Set render states for draw primitive.
/// 
/// @remarks
///   1. To set up more complex states use:
///      `BGFX_STATE_ALPHA_REF(_ref)`,
///      `BGFX_STATE_POINT_SIZE(_size)`,
///      `BGFX_STATE_BLEND_FUNC(_src, _dst)`,
///      `BGFX_STATE_BLEND_FUNC_SEPARATE(_srcRGB, _dstRGB, _srcA, _dstA)`,
///      `BGFX_STATE_BLEND_EQUATION(_equation)`,
///      `BGFX_STATE_BLEND_EQUATION_SEPARATE(_equationRGB, _equationA)`
///   2. `BGFX_STATE_BLEND_EQUATION_ADD` is set when no other blend
///      equation is specified.
/// 
/// <param name="_state">State flags. Default state for primitive type is   triangles. See: `BGFX_STATE_DEFAULT`.   - `BGFX_STATE_DEPTH_TEST_*` - Depth test function.   - `BGFX_STATE_BLEND_*` - See remark 1 about BGFX_STATE_BLEND_FUNC.   - `BGFX_STATE_BLEND_EQUATION_*` - See remark 2.   - `BGFX_STATE_CULL_*` - Backface culling mode.   - `BGFX_STATE_WRITE_*` - Enable R, G, B, A or Z write.   - `BGFX_STATE_MSAA` - Enable hardware multisample antialiasing.   - `BGFX_STATE_PT_[TRISTRIP/LINES/POINTS]` - Primitive type.</param>
/// <param name="_rgba">Sets blend factor used by `BGFX_STATE_BLEND_FACTOR` and   `BGFX_STATE_BLEND_INV_FACTOR` blend modes.</param>
pub inline fn setState(_state: u64, _rgba: u32) void {
    return bgfx_set_state(_state, _rgba);
}
extern fn bgfx_set_state(_state: u64, _rgba: u32) void;

/// Set condition for rendering.
/// <param name="_handle">Occlusion query handle.</param>
/// <param name="_visible">Render if occlusion query is visible.</param>
pub inline fn setCondition(_handle: OcclusionQueryHandle, _visible: bool) void {
    return bgfx_set_condition(_handle, _visible);
}
extern fn bgfx_set_condition(_handle: OcclusionQueryHandle, _visible: bool) void;

/// Set stencil test state.
/// <param name="_fstencil">Front stencil state.</param>
/// <param name="_bstencil">Back stencil state. If back is set to `BGFX_STENCIL_NONE` _fstencil is applied to both front and back facing primitives.</param>
pub inline fn setStencil(_fstencil: u32, _bstencil: u32) void {
    return bgfx_set_stencil(_fstencil, _bstencil);
}
extern fn bgfx_set_stencil(_fstencil: u32, _bstencil: u32) void;

/// Set multisample coverage mask for draw primitive. Samples whose bit is clear
/// in the mask are never written, regardless of the coverage the rasterizer
/// computes. Only has an effect when rendering to a multisampled target.
/// <param name="_mask">Sample coverage mask.</param>
pub inline fn setSampleMask(_mask: u32) void {
    return bgfx_set_sample_mask(_mask);
}
extern fn bgfx_set_sample_mask(_mask: u32) void;

/// Set scissor for draw primitive.
/// 
/// @remark
///   To scissor for all primitives in view see `bgfx::setViewScissor`.
/// 
/// <param name="_x">Position x from the left corner of the window.</param>
/// <param name="_y">Position y from the top corner of the window.</param>
/// <param name="_width">Width of view scissor region.</param>
/// <param name="_height">Height of view scissor region.</param>
pub inline fn setScissor(_x: u16, _y: u16, _width: u16, _height: u16) u16 {
    return bgfx_set_scissor(_x, _y, _width, _height);
}
extern fn bgfx_set_scissor(_x: u16, _y: u16, _width: u16, _height: u16) u16;

/// Set scissor from cache for draw primitive.
/// 
/// @remark
///   To scissor for all primitives in view see `bgfx::setViewScissor`.
/// 
/// <param name="_cache">Index in scissor cache.</param>
pub inline fn setScissorCached(_cache: u16) void {
    return bgfx_set_scissor_cached(_cache);
}
extern fn bgfx_set_scissor_cached(_cache: u16) void;

/// Set depth control (depth bias and depth clip) for draw primitive. Overrides the
/// view depth bias for this draw.
/// <param name="_constant">Constant depth bias.</param>
/// <param name="_slopeScale">Slope-scaled depth bias.</param>
/// <param name="_clamp">Depth bias clamp.</param>
/// <param name="_depthClamp">Disable depth clipping and clamp NDC depth to the [0,1] range instead.</param>
pub inline fn setDepthControl(_constant: i32, _slopeScale: f32, _clamp: f32, _depthClamp: bool) u16 {
    return bgfx_set_depth_control(_constant, _slopeScale, _clamp, _depthClamp);
}
extern fn bgfx_set_depth_control(_constant: i32, _slopeScale: f32, _clamp: f32, _depthClamp: bool) u16;

/// Set depth control from depth-control cache for draw primitive.
/// <param name="_cache">Index in depth control cache.</param>
pub inline fn setDepthControlCached(_cache: u16) void {
    return bgfx_set_depth_control_cached(_cache);
}
extern fn bgfx_set_depth_control_cached(_cache: u16) void;

/// Set model matrix for draw primitive. If it is not called,
/// the model will be rendered with an identity model matrix.
/// <param name="_mtx">Pointer to first matrix in array.</param>
/// <param name="_num">Number of matrices in array.</param>
pub inline fn setTransform(_mtx: ?*const anyopaque, _num: u16) u32 {
    return bgfx_set_transform(_mtx, _num);
}
extern fn bgfx_set_transform(_mtx: ?*const anyopaque, _num: u16) u32;

///  Set model matrix from matrix cache for draw primitive.
/// <param name="_cache">Index in matrix cache.</param>
/// <param name="_num">Number of matrices from cache.</param>
pub inline fn setTransformCached(_cache: u32, _num: u16) void {
    return bgfx_set_transform_cached(_cache, _num);
}
extern fn bgfx_set_transform_cached(_cache: u32, _num: u16) void;

/// Reserve matrices in internal matrix cache.
/// 
/// @attention Pointer returned can be modified until `bgfx::frame` is called.
/// 
/// <param name="_transform">Pointer to `Transform` structure.</param>
/// <param name="_num">Number of matrices.</param>
pub inline fn allocTransform(_transform: [*c]Transform, _num: u16) u32 {
    return bgfx_alloc_transform(_transform, _num);
}
extern fn bgfx_alloc_transform(_transform: [*c]Transform, _num: u16) u32;

/// Set shader uniform parameter for draw primitive.
/// <param name="_handle">Uniform.</param>
/// <param name="_value">Pointer to uniform data.</param>
/// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
pub inline fn setUniform(_handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void {
    return bgfx_set_uniform(_handle, _value, _num);
}
extern fn bgfx_set_uniform(_handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void;

/// Set shader uniform parameter by reference. Unlike `bgfx::setUniform`, the data
/// is not copied immediately; the renderer reads it from `_value` at frame render
/// time. The pointer must remain valid and unchanged until the frame is rendered
/// (up to two `bgfx::frame` calls with multithreaded submission).
/// <param name="_handle">Uniform.</param>
/// <param name="_value">Pointer to uniform data. Must stay valid until the frame is rendered.</param>
/// <param name="_num">Number of elements. Passing `UINT16_MAX` will use the _num passed on uniform creation.</param>
pub inline fn setUniformRef(_handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void {
    return bgfx_set_uniform_ref(_handle, _value, _num);
}
extern fn bgfx_set_uniform_ref(_handle: UniformHandle, _value: ?*const anyopaque, _num: u16) void;

/// Set index buffer for draw primitive.
/// <param name="_handle">Index buffer.</param>
/// <param name="_firstIndex">First index to render.</param>
/// <param name="_numIndices">Number of indices to render.</param>
pub inline fn setIndexBuffer(_handle: IndexBufferHandle, _firstIndex: u32, _numIndices: u32) void {
    return bgfx_set_index_buffer(_handle, _firstIndex, _numIndices);
}
extern fn bgfx_set_index_buffer(_handle: IndexBufferHandle, _firstIndex: u32, _numIndices: u32) void;

/// Set index buffer for draw primitive.
/// <param name="_handle">Dynamic index buffer.</param>
/// <param name="_firstIndex">First index to render.</param>
/// <param name="_numIndices">Number of indices to render.</param>
pub inline fn setDynamicIndexBuffer(_handle: DynamicIndexBufferHandle, _firstIndex: u32, _numIndices: u32) void {
    return bgfx_set_dynamic_index_buffer(_handle, _firstIndex, _numIndices);
}
extern fn bgfx_set_dynamic_index_buffer(_handle: DynamicIndexBufferHandle, _firstIndex: u32, _numIndices: u32) void;

/// Set index buffer for draw primitive.
/// <param name="_tib">Transient index buffer.</param>
/// <param name="_firstIndex">First index to render.</param>
/// <param name="_numIndices">Number of indices to render.</param>
pub inline fn setTransientIndexBuffer(_tib: [*c]const TransientIndexBuffer, _firstIndex: u32, _numIndices: u32) void {
    return bgfx_set_transient_index_buffer(_tib, _firstIndex, _numIndices);
}
extern fn bgfx_set_transient_index_buffer(_tib: [*c]const TransientIndexBuffer, _firstIndex: u32, _numIndices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
pub inline fn setVertexBuffer(_stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32) void {
    return bgfx_set_vertex_buffer(_stream, _handle, _startVertex, _numVertices);
}
extern fn bgfx_set_vertex_buffer(_stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
/// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
pub inline fn setVertexBufferWithLayout(_stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void {
    return bgfx_set_vertex_buffer_with_layout(_stream, _handle, _startVertex, _numVertices, _layoutHandle);
}
extern fn bgfx_set_vertex_buffer_with_layout(_stream: u8, _handle: VertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Dynamic vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
pub inline fn setDynamicVertexBuffer(_stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32) void {
    return bgfx_set_dynamic_vertex_buffer(_stream, _handle, _startVertex, _numVertices);
}
extern fn bgfx_set_dynamic_vertex_buffer(_stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_handle">Dynamic vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
/// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
pub inline fn setDynamicVertexBufferWithLayout(_stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void {
    return bgfx_set_dynamic_vertex_buffer_with_layout(_stream, _handle, _startVertex, _numVertices, _layoutHandle);
}
extern fn bgfx_set_dynamic_vertex_buffer_with_layout(_stream: u8, _handle: DynamicVertexBufferHandle, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_tvb">Transient vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
pub inline fn setTransientVertexBuffer(_stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32) void {
    return bgfx_set_transient_vertex_buffer(_stream, _tvb, _startVertex, _numVertices);
}
extern fn bgfx_set_transient_vertex_buffer(_stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32) void;

/// Set vertex buffer for draw primitive.
/// <param name="_stream">Vertex stream.</param>
/// <param name="_tvb">Transient vertex buffer.</param>
/// <param name="_startVertex">First vertex to render.</param>
/// <param name="_numVertices">Number of vertices to render.</param>
/// <param name="_layoutHandle">Vertex layout for aliasing vertex buffer. If invalid handle is used, vertex layout used for creation of vertex buffer will be used.</param>
pub inline fn setTransientVertexBufferWithLayout(_stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void {
    return bgfx_set_transient_vertex_buffer_with_layout(_stream, _tvb, _startVertex, _numVertices, _layoutHandle);
}
extern fn bgfx_set_transient_vertex_buffer_with_layout(_stream: u8, _tvb: [*c]const TransientVertexBuffer, _startVertex: u32, _numVertices: u32, _layoutHandle: VertexLayoutHandle) void;

/// Set number of vertices for auto generated vertices use in conjunction
/// with gl_VertexID.
/// 
/// 
/// <param name="_numVertices">Number of vertices.</param>
pub inline fn setVertexCount(_numVertices: u32) void {
    return bgfx_set_vertex_count(_numVertices);
}
extern fn bgfx_set_vertex_count(_numVertices: u32) void;

/// Set instance data buffer for draw primitive.
/// <param name="_idb">Transient instance data buffer.</param>
/// <param name="_start">First instance data.</param>
/// <param name="_num">Number of data instances.</param>
pub inline fn setInstanceDataBuffer(_idb: [*c]const InstanceDataBuffer, _start: u32, _num: u32) void {
    return bgfx_set_instance_data_buffer(_idb, _start, _num);
}
extern fn bgfx_set_instance_data_buffer(_idb: [*c]const InstanceDataBuffer, _start: u32, _num: u32) void;

/// Set instance data buffer for draw primitive.
/// <param name="_handle">Vertex buffer.</param>
/// <param name="_startVertex">First instance data.</param>
/// <param name="_num">Number of data instances.</param>
pub inline fn setInstanceDataFromVertexBuffer(_handle: VertexBufferHandle, _startVertex: u32, _num: u32) void {
    return bgfx_set_instance_data_from_vertex_buffer(_handle, _startVertex, _num);
}
extern fn bgfx_set_instance_data_from_vertex_buffer(_handle: VertexBufferHandle, _startVertex: u32, _num: u32) void;

/// Set instance data buffer for draw primitive.
/// <param name="_handle">Dynamic vertex buffer.</param>
/// <param name="_startVertex">First instance data.</param>
/// <param name="_num">Number of data instances.</param>
pub inline fn setInstanceDataFromDynamicVertexBuffer(_handle: DynamicVertexBufferHandle, _startVertex: u32, _num: u32) void {
    return bgfx_set_instance_data_from_dynamic_vertex_buffer(_handle, _startVertex, _num);
}
extern fn bgfx_set_instance_data_from_dynamic_vertex_buffer(_handle: DynamicVertexBufferHandle, _startVertex: u32, _num: u32) void;

/// Set number of instances for auto generated instances use in conjunction
/// with gl_InstanceID.
/// 
/// 
/// <param name="_numInstances">Number of instances.</param>
pub inline fn setInstanceCount(_numInstances: u32) void {
    return bgfx_set_instance_count(_numInstances);
}
extern fn bgfx_set_instance_count(_numInstances: u32) void;

/// Set texture stage for draw primitive.
/// <param name="_stage">Texture unit.</param>
/// <param name="_sampler">Program sampler.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_flags">Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.</param>
pub inline fn setTexture(_stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _flags: u32) void {
    return bgfx_set_texture(_stage, _sampler, _handle, _flags);
}
extern fn bgfx_set_texture(_stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _flags: u32) void;

/// Set texture stage for draw primitive, selecting a sub-range of the
/// texture's array layers and mip levels.
/// <param name="_stage">Texture unit.</param>
/// <param name="_sampler">Program sampler.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_firstLayer">First array layer.</param>
/// <param name="_numLayers">Number of array layers.</param>
/// <param name="_firstMip">First (most detailed) mip level.</param>
/// <param name="_numMips">Number of mip levels.</param>
/// <param name="_flags">Texture sampling mode. Default value UINT32_MAX uses   texture sampling settings from the texture.   - `BGFX_SAMPLER_[U/V/W]_[MIRROR/CLAMP]` - Mirror or clamp to edge wrap     mode.   - `BGFX_SAMPLER_[MIN/MAG/MIP]_[POINT/ANISOTROPIC]` - Point or anisotropic     sampling.</param>
/// <param name="_lodMin">Lowest (most detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`.</param>
/// <param name="_lodMax">Highest (least detailed) level of detail the sampler may use, in quarter-mip steps, relative to `_firstMip`. `UINT8_MAX` leaves it unclamped.</param>
pub inline fn setTextureView(_stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _firstMip: u8, _numMips: u8, _flags: u32, _lodMin: u8, _lodMax: u8) void {
    return bgfx_set_texture_view(_stage, _sampler, _handle, _firstLayer, _numLayers, _firstMip, _numMips, _flags, _lodMin, _lodMax);
}
extern fn bgfx_set_texture_view(_stage: u8, _sampler: UniformHandle, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _firstMip: u8, _numMips: u8, _flags: u32, _lodMin: u8, _lodMax: u8) void;

/// Submit an empty primitive for rendering. Uniforms and draw state
/// will be applied but no geometry will be submitted.
/// 
/// @remark
///   These empty draw calls will sort before ordinary draw calls.
/// 
/// <param name="_id">View id.</param>
pub inline fn touch(_id: ViewId) void {
    return bgfx_touch(_id);
}
extern fn bgfx_touch(_id: ViewId) void;

/// Submit primitive for rendering.
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Which states to discard for next draw. See `BGFX_DISCARD_*`.</param>
pub inline fn submit(_id: ViewId, _program: ProgramHandle, _depth: u32, _flags: u8) void {
    return bgfx_submit(_id, _program, _depth, _flags);
}
extern fn bgfx_submit(_id: ViewId, _program: ProgramHandle, _depth: u32, _flags: u8) void;

/// Submit primitive with occlusion query for rendering.
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_occlusionQuery">Occlusion query.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Which states to discard for next draw. See `BGFX_DISCARD_*`.</param>
pub inline fn submitOcclusionQuery(_id: ViewId, _program: ProgramHandle, _occlusionQuery: OcclusionQueryHandle, _depth: u32, _flags: u8) void {
    return bgfx_submit_occlusion_query(_id, _program, _occlusionQuery, _depth, _flags);
}
extern fn bgfx_submit_occlusion_query(_id: ViewId, _program: ProgramHandle, _occlusionQuery: OcclusionQueryHandle, _depth: u32, _flags: u8) void;

/// Submit primitive for rendering with index and instance data info from
/// indirect buffer.
/// 
/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT`.
/// 
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_indirectHandle">Indirect buffer.</param>
/// <param name="_start">First element in indirect buffer.</param>
/// <param name="_num">Number of draws.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Which states to discard for next draw. See `BGFX_DISCARD_*`.</param>
pub inline fn submitIndirect(_id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _depth: u32, _flags: u8) void {
    return bgfx_submit_indirect(_id, _program, _indirectHandle, _start, _num, _depth, _flags);
}
extern fn bgfx_submit_indirect(_id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _depth: u32, _flags: u8) void;

/// Submit primitive for rendering with index and instance data info and
/// draw count from indirect buffers.
/// 
/// @attention Availability depends on: `BGFX_CAPS_DRAW_INDIRECT_COUNT`.
/// 
/// <param name="_id">View id.</param>
/// <param name="_program">Program.</param>
/// <param name="_indirectHandle">Indirect buffer.</param>
/// <param name="_start">First element in indirect buffer.</param>
/// <param name="_numHandle">Buffer for number of draws. Must be   created with `BGFX_BUFFER_INDEX32` and `BGFX_BUFFER_DRAW_INDIRECT`.</param>
/// <param name="_numIndex">Element in number buffer.</param>
/// <param name="_numMax">Max number of draws.</param>
/// <param name="_depth">Depth for sorting.</param>
/// <param name="_flags">Which states to discard for next draw. See `BGFX_DISCARD_*`.</param>
pub inline fn submitIndirectCount(_id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _numHandle: IndexBufferHandle, _numIndex: u32, _numMax: u32, _depth: u32, _flags: u8) void {
    return bgfx_submit_indirect_count(_id, _program, _indirectHandle, _start, _numHandle, _numIndex, _numMax, _depth, _flags);
}
extern fn bgfx_submit_indirect_count(_id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _numHandle: IndexBufferHandle, _numIndex: u32, _numMax: u32, _depth: u32, _flags: u8) void;

/// Set compute index buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Index buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
pub inline fn setComputeIndexBuffer(_stage: u8, _handle: IndexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
    return bgfx_set_compute_index_buffer(_stage, _handle, _access, _offset, _size);
}
extern fn bgfx_set_compute_index_buffer(_stage: u8, _handle: IndexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute vertex buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Vertex buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
pub inline fn setComputeVertexBuffer(_stage: u8, _handle: VertexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
    return bgfx_set_compute_vertex_buffer(_stage, _handle, _access, _offset, _size);
}
extern fn bgfx_set_compute_vertex_buffer(_stage: u8, _handle: VertexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute dynamic index buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Dynamic index buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
pub inline fn setComputeDynamicIndexBuffer(_stage: u8, _handle: DynamicIndexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
    return bgfx_set_compute_dynamic_index_buffer(_stage, _handle, _access, _offset, _size);
}
extern fn bgfx_set_compute_dynamic_index_buffer(_stage: u8, _handle: DynamicIndexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute dynamic vertex buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Dynamic vertex buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
/// <param name="_offset">Byte offset the shader's view of the buffer starts at. Must be a multiple of 256 bytes.</param>
/// <param name="_size">Bytes bound from the offset, `UINT32_MAX` for the rest of the buffer.</param>
pub inline fn setComputeDynamicVertexBuffer(_stage: u8, _handle: DynamicVertexBufferHandle, _access: Access, _offset: u32, _size: u32) void {
    return bgfx_set_compute_dynamic_vertex_buffer(_stage, _handle, _access, _offset, _size);
}
extern fn bgfx_set_compute_dynamic_vertex_buffer(_stage: u8, _handle: DynamicVertexBufferHandle, _access: Access, _offset: u32, _size: u32) void;

/// Set compute indirect buffer.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Indirect buffer handle.</param>
/// <param name="_access">Buffer access. See `Access::Enum`.</param>
pub inline fn setComputeIndirectBuffer(_stage: u8, _handle: IndirectBufferHandle, _access: Access) void {
    return bgfx_set_compute_indirect_buffer(_stage, _handle, _access);
}
extern fn bgfx_set_compute_indirect_buffer(_stage: u8, _handle: IndirectBufferHandle, _access: Access) void;

/// Set compute image from texture.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_access">Image access. See `Access::Enum`.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
pub inline fn setImage(_stage: u8, _handle: TextureHandle, _mip: u8, _access: Access, _format: TextureFormat) void {
    return bgfx_set_image(_stage, _handle, _mip, _access, _format);
}
extern fn bgfx_set_image(_stage: u8, _handle: TextureHandle, _mip: u8, _access: Access, _format: TextureFormat) void;

/// Set compute image stage for draw primitive, selecting a sub-range of the
/// texture's array layers and mip levels.
/// <param name="_stage">Compute stage.</param>
/// <param name="_handle">Texture handle.</param>
/// <param name="_firstLayer">First array layer.</param>
/// <param name="_numLayers">Number of array layers.</param>
/// <param name="_mip">Mip level.</param>
/// <param name="_access">Image access. See `Access::Enum`.</param>
/// <param name="_format">Texture format. See: `TextureFormat::Enum`.</param>
pub inline fn setImageView(_stage: u8, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _mip: u8, _access: Access, _format: TextureFormat) void {
    return bgfx_set_image_view(_stage, _handle, _firstLayer, _numLayers, _mip, _access, _format);
}
extern fn bgfx_set_image_view(_stage: u8, _handle: TextureHandle, _firstLayer: u16, _numLayers: u16, _mip: u8, _access: Access, _format: TextureFormat) void;

/// Dispatch compute.
/// <param name="_id">View id.</param>
/// <param name="_program">Compute program.</param>
/// <param name="_numX">Number of groups X.</param>
/// <param name="_numY">Number of groups Y.</param>
/// <param name="_numZ">Number of groups Z.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
pub inline fn dispatch(_id: ViewId, _program: ProgramHandle, _numX: u32, _numY: u32, _numZ: u32, _flags: u8) void {
    return bgfx_dispatch(_id, _program, _numX, _numY, _numZ, _flags);
}
extern fn bgfx_dispatch(_id: ViewId, _program: ProgramHandle, _numX: u32, _numY: u32, _numZ: u32, _flags: u8) void;

/// Dispatch compute indirect.
/// <param name="_id">View id.</param>
/// <param name="_program">Compute program.</param>
/// <param name="_indirectHandle">Indirect buffer.</param>
/// <param name="_start">First element in indirect buffer.</param>
/// <param name="_num">Number of dispatches.</param>
/// <param name="_flags">Discard or preserve states. See `BGFX_DISCARD_*`.</param>
pub inline fn dispatchIndirect(_id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _flags: u8) void {
    return bgfx_dispatch_indirect(_id, _program, _indirectHandle, _start, _num, _flags);
}
extern fn bgfx_dispatch_indirect(_id: ViewId, _program: ProgramHandle, _indirectHandle: IndirectBufferHandle, _start: u32, _num: u32, _flags: u8) void;

/// Discard previously set state for draw or compute call.
/// <param name="_flags">Draw/compute states to discard.</param>
pub inline fn discard(_flags: u8) void {
    return bgfx_discard(_flags);
}
extern fn bgfx_discard(_flags: u8) void;

/// Blit texture region between two textures.
/// 
/// @remarks
///   The copy covers the region the two sides have in common: each side gives
///   the origin it starts at, and the size is the smaller of the two extents.
///   A zero `width`, `height` or `depth` extends to the rest of that mip.
/// 
///   Blit is performed on GPU, and it is ordered within the view. In views, all
///   draw commands are executed after blit and compute commands.
/// 
/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
/// 
/// @attention A depth texture, or one created with `BGFX_TEXTURE_MSAA_SAMPLE`, can only
///   be blitted whole: both sides start at the origin of mips of the same size, and
///   the copy covers the whole mip.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination texture region.</param>
/// <param name="_src">Source texture region.</param>
pub inline fn blit(_id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const TextureRegion) void {
    return bgfx_blit(_id, _dst, _src);
}
extern fn bgfx_blit(_id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const TextureRegion) void;

/// Blit buffer region between two buffers.
/// 
/// @remarks
///   The source region gives the number of bytes copied, and the destination
///   region gives only the offset they land at. A zero `size` copies the rest of
///   the source buffer. `rowPitch` and `slicePitch` are unused.
/// 
///   Buffer blit is performed on GPU, and it is ordered within the view, same as
///   texture blit. In views, all draw commands are executed after blit and compute
///   commands.
/// 
/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
/// @attention Source and destination buffer must be different.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination buffer region.</param>
/// <param name="_src">Source buffer region.</param>
pub inline fn blitBuffer(_id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const BufferRegion) void {
    return bgfx_blit_buffer(_id, _dst, _src);
}
extern fn bgfx_blit_buffer(_id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const BufferRegion) void;

/// Blit texture region into buffer.
/// 
/// @remarks
///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
///   `slicePitch` choose how the texels are laid out in the buffer, and 0 packs
///   them tightly. `BufferRegion::init` fills in the layout the backend copies
///   fastest, and bgfx repacks internally for any other layout.
/// 
///   Blit is performed on GPU, and it is ordered within the view, same as texture
///   blit. In views, all draw commands are executed after blit and compute commands.
/// 
/// @attention Destination buffer must be created with `BGFX_BUFFER_COMPUTE_WRITE`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flag.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination buffer region.</param>
/// <param name="_src">Source texture region.</param>
pub inline fn blitToBuffer(_id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const TextureRegion) void {
    return bgfx_blit_to_buffer(_id, _dst, _src);
}
extern fn bgfx_blit_to_buffer(_id: ViewId, _dst: [*c]const BufferRegion, _src: [*c]const TextureRegion) void;

/// Blit buffer contents into texture region.
/// 
/// @remarks
///   The texture region gives the size of the copy. `BufferRegion::rowPitch` and
///   `slicePitch` describe how the texels are laid out in the buffer, and 0 reads
///   them tightly packed. `BufferRegion::init` fills in the layout the backend
///   copies fastest, and bgfx repacks internally for any other layout.
/// 
///   Blit is performed on GPU, and it is ordered within the view, same as texture
///   blit. In views, all draw commands are executed after blit and compute commands.
/// 
/// @attention Source buffer must be created with one of `BGFX_BUFFER_COMPUTE_*`, or
///   `BGFX_BUFFER_DRAW_INDIRECT` flags.
/// @attention Destination texture must be created with `BGFX_TEXTURE_BLIT_DST` flag.
/// 
/// <param name="_id">View id.</param>
/// <param name="_dst">Destination texture region.</param>
/// <param name="_src">Source buffer region.</param>
pub inline fn blitFromBuffer(_id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const BufferRegion) void {
    return bgfx_blit_from_buffer(_id, _dst, _src);
}
extern fn bgfx_blit_from_buffer(_id: ViewId, _dst: [*c]const TextureRegion, _src: [*c]const BufferRegion) void;


