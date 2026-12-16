/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_RENDERER_VK_H_HEADER_GUARD
#define BGFX_RENDERER_VK_H_HEADER_GUARD

#if BX_PLATFORM_ANDROID
#	define VK_USE_PLATFORM_ANDROID_KHR
#	define VK_IMPORT_INSTANCE_PLATFORM VK_IMPORT_INSTANCE_ANDROID
#	define VK_IMPORT_DEVICE_PLATFORM   VK_IMPORT_DEVICE_ANDROID
#elif BX_PLATFORM_LINUX
#	define VK_USE_PLATFORM_WAYLAND_KHR
#	define VK_USE_PLATFORM_XLIB_KHR
#	define VK_USE_PLATFORM_XCB_KHR
#	define VK_IMPORT_INSTANCE_PLATFORM VK_IMPORT_INSTANCE_LINUX
#	define VK_IMPORT_DEVICE_PLATFORM
#elif BX_PLATFORM_WINDOWS
#	define VK_USE_PLATFORM_WIN32_KHR
#	define VK_IMPORT_INSTANCE_PLATFORM VK_IMPORT_INSTANCE_WINDOWS
#	define VK_IMPORT_DEVICE_PLATFORM
#elif BX_PLATFORM_OSX
#	define VK_USE_PLATFORM_MACOS_MVK
#	define VK_IMPORT_INSTANCE_PLATFORM VK_IMPORT_INSTANCE_MACOS
#	define VK_IMPORT_DEVICE_PLATFORM
#elif BX_PLATFORM_NX
# define VK_USE_PLATFORM_VI_NN
#	define VK_IMPORT_INSTANCE_PLATFORM VK_IMPORT_INSTANCE_NX
#	define VK_IMPORT_DEVICE_PLATFORM
#else
#	define VK_IMPORT_INSTANCE_PLATFORM
#	define VK_IMPORT_DEVICE_PLATFORM
#endif // BX_PLATFORM_*

#define VK_NO_STDDEF_H
#define VK_NO_STDINT_H
#define VK_NO_PROTOTYPES
//#define VK_USE_64_BIT_PTR_DEFINES 0
#include <vulkan-local/vulkan.h>
#include <vulkan-local/vulkan_beta.h>

// vulkan.h pulls X11 crap...
#if defined(None)
#	undef None
#endif // defined(None)

#if defined(Success)
#	undef Success
#endif // defined(Success)

#if defined(Status)
#	undef Status
#endif // defined(Status)

#include "renderer.h"
#include "debug_renderdoc.h"

#define VK_IMPORT                                                          \
			VK_IMPORT_FUNC(false, vkCreateInstance);                       \
			VK_IMPORT_FUNC(false, vkGetInstanceProcAddr);                  \
			VK_IMPORT_FUNC(false, vkGetDeviceProcAddr);                    \
			VK_IMPORT_FUNC(false, vkEnumerateInstanceExtensionProperties); \
			VK_IMPORT_FUNC(false, vkEnumerateInstanceLayerProperties);     \
			/* 1.1 */                                                      \
			VK_IMPORT_FUNC(true,  vkEnumerateInstanceVersion);             \

#define VK_IMPORT_INSTANCE_ANDROID                                     \
			/* VK_KHR_android_surface */                               \
			VK_IMPORT_INSTANCE_FUNC(true,  vkCreateAndroidSurfaceKHR); \

#define VK_IMPORT_DEVICE_ANDROID                                                      \
			/* VK_ANDROID_external_memory_android_hardware_buffer */                  \
			VK_IMPORT_DEVICE_FUNC(true, vkGetAndroidHardwareBufferPropertiesANDROID); \

#define VK_IMPORT_INSTANCE_LINUX                                                              \
			/* VK_KHR_wayland_surface */                                                      \
			VK_IMPORT_INSTANCE_FUNC(true,  vkCreateWaylandSurfaceKHR);                        \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceWaylandPresentationSupportKHR); \
			/* VK_KHR_xlib_surface */                                                         \
			VK_IMPORT_INSTANCE_FUNC(true,  vkCreateXlibSurfaceKHR);                           \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceXlibPresentationSupportKHR);    \
			/* VK_KHR_xcb_surface */                                                          \
			VK_IMPORT_INSTANCE_FUNC(true,  vkCreateXcbSurfaceKHR);                            \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceXcbPresentationSupportKHR);     \

#define VK_IMPORT_INSTANCE_WINDOWS                                                          \
			/* VK_KHR_win32_surface */                                                      \
			VK_IMPORT_INSTANCE_FUNC(true,  vkCreateWin32SurfaceKHR);                        \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceWin32PresentationSupportKHR); \

#define VK_IMPORT_INSTANCE_MACOS                                     \
			/* VK_MVK_macos_surface */                               \
			VK_IMPORT_INSTANCE_FUNC(true,  vkCreateMacOSSurfaceMVK); \

#define VK_IMPORT_INSTANCE_NX \
			/* VK_NN_vi_surface */                              \
			VK_IMPORT_INSTANCE_FUNC(true, vkCreateViSurfaceNN); \

#define VK_IMPORT_INSTANCE                                                             \
			VK_IMPORT_INSTANCE_FUNC(false, vkDestroyInstance);                         \
			VK_IMPORT_INSTANCE_FUNC(false, vkEnumeratePhysicalDevices);                \
			VK_IMPORT_INSTANCE_FUNC(false, vkEnumerateDeviceExtensionProperties);      \
			VK_IMPORT_INSTANCE_FUNC(false, vkEnumerateDeviceLayerProperties);          \
			VK_IMPORT_INSTANCE_FUNC(false, vkGetPhysicalDeviceProperties);             \
			VK_IMPORT_INSTANCE_FUNC(false, vkGetPhysicalDeviceFormatProperties);       \
			VK_IMPORT_INSTANCE_FUNC(false, vkGetPhysicalDeviceFeatures);               \
			VK_IMPORT_INSTANCE_FUNC(false, vkGetPhysicalDeviceImageFormatProperties);  \
			VK_IMPORT_INSTANCE_FUNC(false, vkGetPhysicalDeviceMemoryProperties);       \
			VK_IMPORT_INSTANCE_FUNC(false, vkGetPhysicalDeviceQueueFamilyProperties);  \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceQueueFamilyProperties2KHR); \
			VK_IMPORT_INSTANCE_FUNC(false, vkCreateDevice);                            \
			VK_IMPORT_INSTANCE_FUNC(false, vkDestroyDevice);                           \
			/* VK_KHR_surface */                                                       \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceSurfaceCapabilitiesKHR); \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceSurfaceFormatsKHR);      \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceSurfacePresentModesKHR); \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceSurfaceSupportKHR);      \
			VK_IMPORT_INSTANCE_FUNC(true,  vkDestroySurfaceKHR);                       \
			/* VK_KHR_get_surface_capabilities2 */                                     \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceSurfaceCapabilities2KHR); \
			/* VK_KHR_get_physical_device_properties2 */                               \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceProperties2KHR);         \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceFeatures2KHR);           \
			VK_IMPORT_INSTANCE_FUNC(true,  vkGetPhysicalDeviceMemoryProperties2KHR);   \
			/* VK_EXT_debug_report */                                                  \
			VK_IMPORT_INSTANCE_FUNC(true,  vkCreateDebugReportCallbackEXT);            \
			VK_IMPORT_INSTANCE_FUNC(true,  vkDestroyDebugReportCallbackEXT);           \
			/* VK_KHR_fragment_shading_rate */                                         \
			VK_IMPORT_INSTANCE_FUNC(true, vkGetPhysicalDeviceFragmentShadingRatesKHR); \
			/* VK_KHR_video_queue */                                                   \
			VK_IMPORT_INSTANCE_FUNC(true, vkGetPhysicalDeviceVideoCapabilitiesKHR);    \
			VK_IMPORT_INSTANCE_FUNC(true, vkGetPhysicalDeviceVideoFormatPropertiesKHR);\
			VK_IMPORT_INSTANCE_PLATFORM

#define VK_IMPORT_DEVICE                                                              \
			VK_IMPORT_DEVICE_FUNC(false, vkGetDeviceQueue);                           \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateFence);                              \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyFence);                             \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateSemaphore);                          \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroySemaphore);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkResetFences);                              \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateCommandPool);                        \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyCommandPool);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkResetCommandPool);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkAllocateCommandBuffers);                   \
			VK_IMPORT_DEVICE_FUNC(false, vkFreeCommandBuffers);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkGetBufferMemoryRequirements);              \
			VK_IMPORT_DEVICE_FUNC(false, vkGetImageMemoryRequirements);               \
			VK_IMPORT_DEVICE_FUNC(false, vkGetImageSubresourceLayout);                \
			VK_IMPORT_DEVICE_FUNC(false, vkAllocateMemory);                           \
			VK_IMPORT_DEVICE_FUNC(false, vkFreeMemory);                               \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateImage);                              \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyImage);                             \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateImageView);                          \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyImageView);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateBuffer);                             \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyBuffer);                            \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateFramebuffer);                        \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyFramebuffer);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateRenderPass);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyRenderPass);                        \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateShaderModule);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyShaderModule);                      \
			VK_IMPORT_DEVICE_FUNC(false, vkCreatePipelineCache);                      \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyPipelineCache);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkGetPipelineCacheData);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkMergePipelineCaches);                      \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateGraphicsPipelines);                  \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateComputePipelines);                   \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyPipeline);                          \
			VK_IMPORT_DEVICE_FUNC(false, vkCreatePipelineLayout);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyPipelineLayout);                    \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateSampler);                            \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroySampler);                           \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateDescriptorSetLayout);                \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyDescriptorSetLayout);               \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateDescriptorPool);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyDescriptorPool);                    \
			VK_IMPORT_DEVICE_FUNC(false, vkResetDescriptorPool);                      \
			VK_IMPORT_DEVICE_FUNC(false, vkAllocateDescriptorSets);                   \
			VK_IMPORT_DEVICE_FUNC(false, vkFreeDescriptorSets);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkUpdateDescriptorSets);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkCreateQueryPool);                          \
			VK_IMPORT_DEVICE_FUNC(false, vkDestroyQueryPool);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkQueueSubmit);                              \
			VK_IMPORT_DEVICE_FUNC(false, vkQueueWaitIdle);                            \
			VK_IMPORT_DEVICE_FUNC(false, vkDeviceWaitIdle);                           \
			VK_IMPORT_DEVICE_FUNC(false, vkWaitForFences);                            \
			VK_IMPORT_DEVICE_FUNC(false, vkBeginCommandBuffer);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkEndCommandBuffer);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdPipelineBarrier);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdBeginRenderPass);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdEndRenderPass);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdSetViewport);                           \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdDraw);                                  \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdDrawIndexed);                           \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdDrawIndirect);                          \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdDrawIndexedIndirect);                   \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdDispatch);                              \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdDispatchIndirect);                      \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdPushConstants);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdBindPipeline);                          \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdSetStencilReference);                   \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdSetStencilCompareMask);                 \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdSetStencilWriteMask);                   \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdSetBlendConstants);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdSetScissor);                            \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdBindDescriptorSets);                    \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdBindIndexBuffer);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdBindVertexBuffers);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdClearColorImage);                       \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdClearDepthStencilImage);                \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdClearAttachments);                      \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdResolveImage);                          \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdCopyBuffer);                            \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdCopyBufferToImage);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdCopyImage);                             \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdCopyImageToBuffer);                     \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdBlitImage);                             \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdResetQueryPool);                        \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdWriteTimestamp);                        \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdBeginQuery);                            \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdEndQuery);                              \
			VK_IMPORT_DEVICE_FUNC(false, vkCmdCopyQueryPoolResults);                  \
			VK_IMPORT_DEVICE_FUNC(false, vkGetQueryPoolResults);                      \
			VK_IMPORT_DEVICE_FUNC(false, vkMapMemory);                                \
			VK_IMPORT_DEVICE_FUNC(false, vkUnmapMemory);                              \
			VK_IMPORT_DEVICE_FUNC(false, vkFlushMappedMemoryRanges);                  \
			VK_IMPORT_DEVICE_FUNC(false, vkInvalidateMappedMemoryRanges);             \
			VK_IMPORT_DEVICE_FUNC(false, vkBindBufferMemory);                         \
			VK_IMPORT_DEVICE_FUNC(false, vkBindImageMemory);                          \
			/* VK_KHR_swapchain */                                                    \
			VK_IMPORT_DEVICE_FUNC(true,  vkCreateSwapchainKHR);                       \
			VK_IMPORT_DEVICE_FUNC(true,  vkDestroySwapchainKHR);                      \
			VK_IMPORT_DEVICE_FUNC(true,  vkGetSwapchainImagesKHR);                    \
			VK_IMPORT_DEVICE_FUNC(true,  vkAcquireNextImageKHR);                      \
			VK_IMPORT_DEVICE_FUNC(true,  vkQueuePresentKHR);                          \
			/* VK_EXT_debug_utils */                                                  \
			VK_IMPORT_DEVICE_FUNC(true,  vkSetDebugUtilsObjectNameEXT);               \
			VK_IMPORT_DEVICE_FUNC(true,  vkCmdBeginDebugUtilsLabelEXT);               \
			VK_IMPORT_DEVICE_FUNC(true,  vkCmdEndDebugUtilsLabelEXT);                 \
			VK_IMPORT_DEVICE_FUNC(true,  vkCmdInsertDebugUtilsLabelEXT);              \
			/* VK_KHR_create_renderpass2 */                                           \
			VK_IMPORT_DEVICE_FUNC(true,  vkCreateRenderPass2KHR);                     \
			/* VK_KHR_draw_indirect_count */                                          \
			VK_IMPORT_DEVICE_FUNC(true,  vkCmdDrawIndirectCountKHR);                  \
			VK_IMPORT_DEVICE_FUNC(true,  vkCmdDrawIndexedIndirectCountKHR);           \
			/* VK_KHR_fragment_shading_rate */                                        \
			VK_IMPORT_DEVICE_FUNC(true, vkCmdSetFragmentShadingRateKHR);              \
			/* VK_NV_low_latency2 */                                                  \
			VK_IMPORT_DEVICE_FUNC(true,  vkSetLatencySleepModeNV);                    \
			VK_IMPORT_DEVICE_FUNC(true,  vkLatencySleepNV);                           \
			VK_IMPORT_DEVICE_FUNC(true,  vkSetLatencyMarkerNV);                       \
			VK_IMPORT_DEVICE_FUNC(true,  vkGetLatencyTimingsNV);                      \
			/* 1.1 */                                                                 \
			VK_IMPORT_DEVICE_FUNC(true,  vkCreateSamplerYcbcrConversion);             \
			VK_IMPORT_DEVICE_FUNC(true,  vkDestroySamplerYcbcrConversion);            \
			/* 1.2 */                                                                 \
			VK_IMPORT_DEVICE_FUNC(true,  vkWaitSemaphores);                           \
			/* VK_KHR_video_queue / VK_KHR_video_decode_queue */                      \
			VK_IMPORT_DEVICE_FUNC(true, vkCmdBeginVideoCodingKHR);                    \
			VK_IMPORT_DEVICE_FUNC(true, vkCmdEndVideoCodingKHR);                      \
			VK_IMPORT_DEVICE_FUNC(true, vkCmdControlVideoCodingKHR);                  \
			VK_IMPORT_DEVICE_FUNC(true, vkCreateVideoSessionKHR);                     \
			VK_IMPORT_DEVICE_FUNC(true, vkDestroyVideoSessionKHR);                    \
			VK_IMPORT_DEVICE_FUNC(true, vkGetVideoSessionMemoryRequirementsKHR);      \
			VK_IMPORT_DEVICE_FUNC(true, vkBindVideoSessionMemoryKHR);                 \
			VK_IMPORT_DEVICE_FUNC(true, vkCreateVideoSessionParametersKHR);           \
			VK_IMPORT_DEVICE_FUNC(true, vkDestroyVideoSessionParametersKHR);          \
			VK_IMPORT_DEVICE_FUNC(true, vkUpdateVideoSessionParametersKHR);           \
			/* VK_KHR_video_decode_queue */                                           \
			VK_IMPORT_DEVICE_FUNC(true, vkCmdDecodeVideoKHR);                         \
			VK_IMPORT_DEVICE_PLATFORM

#define VK_DESTROY                                \
			VK_DESTROY_FUNC(Buffer);              \
			VK_DESTROY_FUNC(CommandPool);         \
			VK_DESTROY_FUNC(DescriptorPool);      \
			VK_DESTROY_FUNC(DescriptorSetLayout); \
			VK_DESTROY_FUNC(Fence);               \
			VK_DESTROY_FUNC(Framebuffer);         \
			VK_DESTROY_FUNC(Image);               \
			VK_DESTROY_FUNC(ImageView);           \
			VK_DESTROY_FUNC(Pipeline);            \
			VK_DESTROY_FUNC(PipelineCache);       \
			VK_DESTROY_FUNC(PipelineLayout);      \
			VK_DESTROY_FUNC(QueryPool);           \
			VK_DESTROY_FUNC(RenderPass);          \
			VK_DESTROY_FUNC(Sampler);             \
			VK_DESTROY_FUNC(Semaphore);           \
			VK_DESTROY_FUNC(ShaderModule);        \
			VK_DESTROY_FUNC(SwapchainKHR);        \

#define _VK_CHECK(_check, _call)                                                                              \
				BX_MACRO_BLOCK_BEGIN                                                                          \
					/*BX_TRACE(#_call);*/                                                                     \
					VkResult vkresult = _call;                                                                \
					_check(VK_SUCCESS == vkresult, #_call "; VK error %d: %s", vkresult, getName(vkresult) ); \
				BX_MACRO_BLOCK_END

#if BGFX_CONFIG_DEBUG
#	define VK_CHECK(_call)   _VK_CHECK(BX_ASSERT, _call)
#	define VK_CHECK_W(_call) _VK_CHECK(BX_WARN, _call)
#else
#	define VK_CHECK(_call)   _call
#	define VK_CHECK_W(_call) _call
#endif // BGFX_CONFIG_DEBUG

#if BGFX_CONFIG_DEBUG_ANNOTATION
#	define BGFX_VK_BEGIN_DEBUG_UTILS_LABEL(_name, _abgr)         \
		BX_MACRO_BLOCK_BEGIN                                     \
			VkDebugUtilsLabelEXT dul;                            \
			dul.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT; \
			dul.pNext = NULL;                                    \
			dul.pLabelName = _name;                              \
			dul.color[0] = ((_abgr >> 24) & 0xff) / 255.0f;      \
			dul.color[1] = ((_abgr >> 16) & 0xff) / 255.0f;      \
			dul.color[2] = ((_abgr >> 8)  & 0xff) / 255.0f;      \
			dul.color[3] = ((_abgr >> 0)  & 0xff) / 255.0f;      \
			vkCmdBeginDebugUtilsLabelEXT(m_commandBuffer, &dul); \
		BX_MACRO_BLOCK_END

#	define BGFX_VK_END_DEBUG_UTILS_LABEL()               \
		BX_MACRO_BLOCK_BEGIN                             \
			vkCmdEndDebugUtilsLabelEXT(m_commandBuffer); \
		BX_MACRO_BLOCK_END
#else
#	define BGFX_VK_BEGIN_DEBUG_UTILS_LABEL(_view, _abgr) BX_UNUSED(_view, _abgr)
#	define BGFX_VK_END_DEBUG_UTILS_LABEL() BX_NOOP()
#endif // BGFX_CONFIG_DEBUG_ANNOTATION

#define BGFX_VK_PROFILER_BEGIN(_view, _abgr)              \
	BX_MACRO_BLOCK_BEGIN                                  \
		BGFX_VK_BEGIN_DEBUG_UTILS_LABEL(viewName, _abgr); \
		BGFX_PROFILER_BEGIN(viewName, _abgr);             \
	BX_MACRO_BLOCK_END

#define BGFX_VK_PROFILER_BEGIN_LITERAL(_name, _abgr)   \
	BX_MACRO_BLOCK_BEGIN                               \
		BGFX_VK_BEGIN_DEBUG_UTILS_LABEL(_name, _abgr); \
		BGFX_PROFILER_BEGIN_LITERAL("" _name, _abgr);  \
	BX_MACRO_BLOCK_END

#define BGFX_VK_PROFILER_END()           \
	BX_MACRO_BLOCK_BEGIN                 \
		BGFX_PROFILER_END();             \
		BGFX_VK_END_DEBUG_UTILS_LABEL(); \
	BX_MACRO_BLOCK_END

namespace bgfx { namespace vk
{

#define VK_IMPORT_FUNC(_optional, _func) extern PFN_##_func _func
#define VK_IMPORT_INSTANCE_FUNC VK_IMPORT_FUNC
#define VK_IMPORT_DEVICE_FUNC   VK_IMPORT_FUNC
VK_IMPORT
VK_IMPORT_INSTANCE
VK_IMPORT_DEVICE
#undef VK_IMPORT_DEVICE_FUNC
#undef VK_IMPORT_INSTANCE_FUNC
#undef VK_IMPORT_FUNC


#define VK_DESTROY_FUNC(_name)                                   \
	struct Vk##_name                                             \
	{                                                            \
		::Vk##_name vk;                                          \
		Vk##_name() {}                                           \
		Vk##_name(::Vk##_name _vk) : vk(_vk) {}                  \
		operator ::Vk##_name() { return vk; }                    \
		operator ::Vk##_name() const { return vk; }              \
		::Vk##_name* operator &() { return &vk; }                \
		const ::Vk##_name* operator &() const { return &vk; }    \
	};                                                           \
	static_assert(sizeof(::Vk##_name) == sizeof(Vk##_name) );    \
	void vkDestroy(Vk##_name&);                                  \
	void release(Vk##_name&)
VK_DESTROY
VK_DESTROY_FUNC(DeviceMemory);
VK_DESTROY_FUNC(SurfaceKHR);
VK_DESTROY_FUNC(DescriptorSet);
#undef VK_DESTROY_FUNC

	void setImageMemoryBarrier(
		  VkCommandBuffer _commandBuffer
		, VkImage _image
		, VkImageAspectFlags _aspectMask
		, VkImageLayout _oldLayout
		, VkImageLayout _newLayout
		, uint32_t _baseMipLevel = 0
		, uint32_t _levelCount = VK_REMAINING_MIP_LEVELS
		, uint32_t _baseArrayLayer = 0
		, uint32_t _layerCount = VK_REMAINING_ARRAY_LAYERS
		);

	template<typename Ty>
	void release(Ty)
	{
	}

	struct DeviceMemoryAllocationVK {
		static constexpr uint32_t kDedicated = UINT32_MAX;

		DeviceMemoryAllocationVK()
			: mem(VK_NULL_HANDLE)
			, offset(0)
			, size(0)
			, memoryTypeIndex(0)
			, blockIdx(kDedicated)
			, slabIdx(0)
			, memoryType(MemoryType::Internal)
			, data(NULL)
		{
		}

		VkDeviceMemory mem;
		uint32_t offset;
		uint32_t size;
		int32_t memoryTypeIndex;
		uint32_t blockIdx;
		uint16_t slabIdx;
		MemoryType::Enum memoryType;
		uint8_t* data;
	};

	struct MemoryKindVK
	{
		enum Enum
		{
			Buffer,
			Image,
			Host,

			Count
		};
	};

	struct MemoryAllocatorVK
	{
		static constexpr uint32_t kMinSlabSize  = 8<<20;
		static constexpr uint32_t kMaxSlabSize  = 64<<20;
		static constexpr uint32_t kMaxBlockSize = kMaxSlabSize/4;
		static constexpr uint32_t kMinFreeSize  = 2*kMinSlabSize;
		static constexpr uint32_t kMinBlockSize = 256;
		static constexpr uint32_t kSlabShift    = 32;
		static constexpr uint16_t kMaxSlabs     = 256;

		using Allocator = bx::TwoLevelSegregatedFitAllocatorT<kMinBlockSize, false>;

		struct Slab
		{
			VkDeviceMemory     mem;
			uint8_t*           data;
			uint32_t           size;
			int32_t            memoryTypeIndex;
			MemoryKindVK::Enum kind;
		};

		MemoryAllocatorVK();

		void shutdown();
		VkResult alloc(const VkMemoryRequirements& _requirements, int32_t _memoryTypeIndex, MemoryKindVK::Enum _kind, MemoryType::Enum _type, DeviceMemoryAllocationVK* _alloc);
		void free(const DeviceMemoryAllocationVK& _alloc);
		uint64_t getFree(uint32_t _memoryTypeBits) const;

		VkResult addSlab(Allocator& _allocator, uint32_t _size, int32_t _memoryTypeIndex, MemoryKindVK::Enum _kind);
		void removeSlab(uint16_t _slabIdx);

		Allocator* m_allocator[VK_MAX_MEMORY_TYPES][MemoryKindVK::Count];
		uint8_t m_numSlabs[VK_MAX_MEMORY_TYPES][MemoryKindVK::Count];
		bool m_persistentMap;
		Slab m_slab[kMaxSlabs];
		bx::HandleAllocT<kMaxSlabs> m_slabHandle;
	};

	struct MemoryLruVK
	{
		MemoryLruVK()
			: entries()
			, lru()
			, totalSizeCached(0)
		{
		}

		static constexpr uint16_t kMaxEntries = 1 << 10;
		DeviceMemoryAllocationVK entries[kMaxEntries];
		bx::HandleAllocLruT<kMaxEntries> lru;
		uint64_t totalSizeCached;

		void recycle(DeviceMemoryAllocationVK &_alloc);
		bool find(uint32_t _size, int32_t _memoryTypeIndex, DeviceMemoryAllocationVK *_alloc);
		void evictAll();
		uint64_t getCached(uint32_t _memoryTypeBits) const;
	};

	struct TransientStagingVK
	{
		VkBuffer m_buffer;
		DeviceMemoryAllocationVK m_deviceMem;
		TransientStaging* m_staging = NULL;
	};

	struct StagingBufferVK
	{
		VkBuffer m_buffer;
		DeviceMemoryAllocationVK m_deviceMem;

		uint8_t* m_data;
		uint32_t m_size;
		uint32_t m_offset;
		bool     m_isFromScratch;
	};

	struct StagingScratchBufferVK
	{
		StagingScratchBufferVK()
		{
		}

		~StagingScratchBufferVK()
		{
		}

		void create(uint32_t _size, uint32_t _count, VkBufferUsageFlags _usage, uint32_t align, MemoryType::Enum _type);
		void createUniform(uint32_t _size, uint32_t _count);
		void createStaging(uint32_t _size);
		void destroy();
		uint32_t alloc(uint32_t _size, uint32_t _minAlign);
		uint32_t write(const void* _data, uint32_t _size, uint32_t _minAlign = 1);
		void flush(bool _reset = true);

		VkBuffer m_buffer;
		DeviceMemoryAllocationVK m_deviceMem;

		uint8_t* m_data;
		uint32_t m_size;
		uint32_t m_chunkPos;
		uint32_t m_align;
	};

	struct ChunkedScratchBufferOffset
	{
		VkBuffer buffer;
		uint32_t offsets[2];
	};

	struct ChunkVK
	{
		VkBuffer buffer;
		DeviceMemoryAllocationVK deviceMem;
		uint8_t* data;
	};

	struct ChunkedScratchBufferVK : ChunkedScratchBufferT<ChunkedScratchBufferVK, VkBuffer, ChunkVK>
	{
		void createUniform(uint32_t _chunkSize, uint32_t _numChunks);

		void createChunk(ChunkVK& _chunk);
		void destroyChunk(ChunkVK& _chunk);
		void flushChunk(ChunkVK& _chunk, uint32_t _size);
		uint32_t currentFrameInFlight() const;

		VkBufferUsageFlags m_usage;
	};

	struct BufferVK
	{
		BufferVK()
			: m_buffer(VK_NULL_HANDLE)
			, m_deviceMem()
			, m_size(0)
			, m_flags(BGFX_BUFFER_NONE)
			, m_dynamic(false)
			, m_copyEpoch(0)
			, m_copyBegin(0)
			, m_copyEnd(0)
		{
		}

		void create(VkCommandBuffer _commandBuffer, uint32_t _size, void* _data, uint16_t _flags, bool _vertex, uint32_t _stride = 0);
		void update(VkCommandBuffer _commandBuffer, uint32_t _offset, uint32_t _size, void* _data, bool _discard = false);
		void copy(VkCommandBuffer _commandBuffer, VkBuffer _src, uint32_t _srcOffset, uint32_t _offset, uint32_t _size);
		void destroy();

		VkBuffer m_buffer;
		DeviceMemoryAllocationVK m_deviceMem;
		uint32_t m_size;
		uint16_t m_flags;
		bool m_dynamic;
		uint32_t m_copyEpoch;
		uint32_t m_copyBegin;
		uint32_t m_copyEnd;
	};

	typedef BufferVK IndexBufferVK;

	struct MsaaSamplerVK
	{
		uint16_t Count;
		VkSampleCountFlagBits Sample;
	};

	struct VertexBufferVK : public BufferVK
	{
		void create(VkCommandBuffer _commandBuffer, uint32_t _size, void* _data, VertexLayoutHandle _layoutHandle, uint16_t _flags);

		VertexLayoutHandle m_layoutHandle;
	};

	struct BindType
	{
		enum Enum
		{
			Buffer,
			Image,
			Sampler,

			Count
		};
	};

	struct BindInfo
	{
		UniformHandle uniformHandle = BGFX_INVALID_HANDLE;
		BindType::Enum type;
		uint32_t binding;
		uint32_t samplerBinding;
		uint32_t index;
	};

	struct TextureBindInfo
	{
		VkImageViewType type;
		bool msaa;
	};

	struct ShaderVK
	{
		ShaderVK()
			: m_module(VK_NULL_HANDLE)
			, m_constantBuffer(NULL)
			, m_hash(0)
			, m_numUniforms(0)
			, m_numPredefined(0)
			, m_uniformBinding(0)
			, m_numBindings(0)
			, m_oldBindingModel(false)
		{
		}

		void create(const Memory* _mem);
		void destroy();

		VkShaderModule m_module;
		UniformBuffer* m_constantBuffer;

		PredefinedUniform m_predefined[PredefinedUniform::Count];
		uint16_t m_attrMask[Attrib::Count];
		uint8_t m_attrRemap[Attrib::Count];

		uint32_t m_hash;
		uint16_t m_numUniforms;
		uint16_t m_size;
		uint8_t m_numPredefined;
		uint8_t m_numAttrs;
		uint8_t m_instanceLocation[BGFX_CONFIG_MAX_INSTANCE_DATA_COUNT];

		BindInfo m_bindInfo[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];

		TextureBindInfo m_textures[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];
		uint8_t m_numTextures;

		uint32_t m_uniformBinding;
		uint16_t m_numBindings;
		VkDescriptorSetLayoutBinding m_bindings[2 * BGFX_CONFIG_MAX_TEXTURE_SAMPLERS + 1];

		bool m_oldBindingModel;
	};

	struct PipelineRequestVK
	{
		uint32_t            m_hash;
		uint64_t            m_state;
		uint64_t            m_stencil;
		uint32_t            m_rgba;
		uint32_t            m_sampleMask;
		int32_t             m_depthBias;
		float               m_slopeScale;
		float               m_biasClamp;
		FrameBufferHandle   m_fbh;
		ProgramHandle       m_program;
		uint8_t             m_numStreams;
		uint8_t             m_numInstanceData;
		bool                m_depthClamp;
		bool                m_compute;
		const VertexLayout* m_layouts[BGFX_CONFIG_MAX_VERTEX_STREAMS];
		void*               m_cachedData;
		uint32_t            m_cachedSize;
		VkPipelineCache     m_cache;
		VkPipeline          m_pipeline;
		VkResult            m_result;
	};

	struct ProgramVK
	{
		ProgramVK()
			: m_vsh(NULL)
			, m_fsh(NULL)
			, m_descriptorSetLayout(VK_NULL_HANDLE)
			, m_pipelineLayout(VK_NULL_HANDLE)
		{
		}

		void create(const ShaderVK* _vsh, const ShaderVK* _fsh);
		void destroy();

		const ShaderVK* m_vsh;
		const ShaderVK* m_fsh;

		BindInfo m_bindInfo[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];

		TextureBindInfo m_textures[BGFX_CONFIG_MAX_TEXTURE_SAMPLERS];
		uint8_t m_numTextures;
		uint32_t m_msaaMask;

		PredefinedUniform m_predefined[PredefinedUniform::Count * 2];
		uint8_t m_numPredefined;

		VkDescriptorSetLayout m_descriptorSetLayout;
		VkPipelineLayout m_pipelineLayout;
	};

	struct TimerQueryVK
	{
		TimerQueryVK()
			: m_query(kMinTimerQueries)
			, m_control(kMinTimerQueries)
		{
		}

		VkResult init();
		void shutdown();
		VkResult create();
		void resize(uint32_t _size);
		uint32_t begin(uint32_t _resultIdx, uint32_t _frameNum);
		void end(uint32_t _idx);
		bool update();

		struct Result
		{
			void reset()
			{
				m_begin    = 0;
				m_end      = 0;
				m_pending  = 0;
				m_frameNum = 0;
			}

			uint64_t m_begin;
			uint64_t m_end;
			uint32_t m_pending;
			uint32_t m_frameNum;
		};

		struct Query
		{
			uint32_t m_resultIdx;
			uint32_t m_frameNum;
			uint64_t m_completed;
			bool     m_ready;
		};

		uint64_t m_frequency;

		TimerResultT<Result> m_result;
		TimerQueryArrayT<Query> m_query;

		VkBuffer m_readback;
		DeviceMemoryAllocationVK m_readbackMemory;
		VkQueryPool m_queryPool;
		const uint64_t* m_queryResult;
		bx::RingBufferControl m_control;
	};

	struct OcclusionQueryVK
	{
		OcclusionQueryVK()
			: m_numQueryPools(0)
			, m_control(BX_COUNTOF(m_handle) )
		{
		}

		VkResult init();
		void shutdown();
		void begin(OcclusionQueryHandle _handle);
		void end();
		void reset(uint32_t _frameInFlight, VkCommandBuffer _commandBuffer);
		void flush(Frame* _render);
		void invalidate(OcclusionQueryHandle _handle);

		OcclusionQueryHandle m_handle[BGFX_CONFIG_MAX_OCCLUSION_QUERIES];
		uint32_t m_result[BGFX_CONFIG_MAX_OCCLUSION_QUERIES];
		uint8_t  m_frameInFlight[BGFX_CONFIG_MAX_OCCLUSION_QUERIES];
		bool     m_ready[BGFX_CONFIG_MAX_OCCLUSION_QUERIES];

		VkQueryPool m_queryPool[BGFX_CONFIG_MAX_FRAME_LATENCY];
		uint32_t m_numQueryPools;
		bx::RingBufferControl m_control;
	};

	struct ReadbackVK
	{
		void create(VkImage _image, uint32_t _width, uint32_t _height, TextureFormat::Enum _format);
		void destroy();
		uint32_t pitch(uint8_t _mip = 0) const;
		uint32_t stagingSize(VkImageAspectFlags _aspect, uint8_t _mip = 0) const;
		void copyImageToBuffer(VkCommandBuffer _commandBuffer, VkBuffer _buffer, VkImageLayout _layout, VkImageAspectFlags _aspect, uint16_t _layer = 0, uint8_t _mip = 0, uint16_t _slice = 0) const;
		void readback(const DeviceMemoryAllocationVK& _memory, void* _data, VkImageAspectFlags _aspect, uint8_t _mip = 0) const;

		VkImage  m_image;
		uint32_t m_width;
		uint32_t m_height;
		TextureFormat::Enum  m_format;
	};

	struct VideoDecoderVK;

	struct TransientTextureVK
	{
		static constexpr uint32_t kMaxName = 64;

		VkImageCreateInfo ici;
		VkImageCreateInfo resolveIci;
		uint64_t          size;
		uint64_t          alignment;
		uint64_t          resolveOffset;
		uint64_t          offset;
		uint32_t          memoryTypeBits;
		uint32_t          heapGeneration;
		uint32_t          activeFrame;
		uint16_t          last;
		bool              hasResolve;
		bool              bound;
		char              name[kMaxName];
	};

	struct TextureVK
	{
		TextureVK()
			: m_directAccessPtr(NULL)
			, m_flags(0)
			, m_sampler({ 1, VK_SAMPLE_COUNT_1_BIT })
			, m_format(VK_FORMAT_UNDEFINED)
			, m_aspectFlags(VK_IMAGE_ASPECT_NONE)
			, m_textureImage(VK_NULL_HANDLE)
			, m_textureDeviceMem()
			, m_currentImageLayout(VK_IMAGE_LAYOUT_UNDEFINED)
			, m_singleMsaaImage(VK_NULL_HANDLE)
			, m_singleMsaaDeviceMem()
			, m_currentSingleMsaaImageLayout(VK_IMAGE_LAYOUT_UNDEFINED)
			, m_videoDecoder(NULL)
			, m_transient(NULL)
		{
		}

		void* create(VkCommandBuffer _commandBuffer, const Memory* _mem, uint64_t _flags, uint8_t _skip, uint64_t _external);
		// internal render target
		VkResult create(VkCommandBuffer _commandBuffer, uint32_t _width, uint32_t _height, uint64_t _flags, VkFormat _format);

		void destroy();

		void update(VkCommandBuffer _commandBuffer, uint8_t _side, uint8_t _mip, const Rect& _rect, uint16_t _z, uint16_t _depth, uint16_t _pitch, const Memory* _mem);
		void clear(VkCommandBuffer _commandBuffer, uint8_t _mip, uint8_t _numMips, uint16_t _layer, uint16_t _numLayers);
		void resolve(VkCommandBuffer _commandBuffer, uint8_t _resolve, uint32_t _layer, uint32_t _numLayers, uint32_t _mip, const Rect& _rect, bool _resolved = false);

		void copyBufferToTexture(VkCommandBuffer _commandBuffer, VkBuffer _stagingBuffer, uint32_t _bufferImageCopyCount, VkBufferImageCopy* _bufferImageCopy);
		void setState(VkCommandBuffer _commandBuffer, VkImageLayout _newImageLayout, bool _singleMsaaImage = false);

		void transientInit(const VkImageCreateInfo& _ici, const VkMemoryRequirements& _requirements);
		void transientInitResolve(const VkImageCreateInfo& _ici, const VkMemoryRequirements& _requirements);
		void transientBind(VkDeviceMemory _memory, uint64_t _offset, uint32_t _heapGeneration);
		void transientUnbind();
		void transientFallback();

		VkResult createView(uint32_t _layer, uint32_t _numLayers, uint32_t _mip, uint32_t _numMips, VkImageViewType _type, VkImageAspectFlags _aspectMask, bool _renderTarget, ::VkImageView* _view, VkFormat _format = VK_FORMAT_UNDEFINED, bool _msaa = false) const;

		VkFormat getViewFormat(uint32_t _flags, uint32_t _bit) const;

		void resolveRenderPass(VkCommandBuffer _commandBuffer, VkFormat _format, uint32_t _layer, uint32_t _numLayers, uint32_t _mip, const Rect& _rect);

		void*    m_directAccessPtr;
		uint64_t m_flags;
		uint32_t m_width;
		uint32_t m_height;
		uint32_t m_depth;
		uint32_t m_numLayers;
		uint32_t m_numSides;
		uint8_t  m_requestedFormat;
		uint8_t  m_textureFormat;
		uint8_t  m_numMips;

		MsaaSamplerVK m_sampler;

		VkImageViewType    m_type;
		VkFormat           m_format;
		VkComponentMapping m_components;
		VkImageAspectFlags m_aspectFlags;

		VkImage                  m_textureImage;
		DeviceMemoryAllocationVK m_textureDeviceMem;
		VkImageLayout            m_currentImageLayout;

		VkImage                  m_singleMsaaImage;
		DeviceMemoryAllocationVK m_singleMsaaDeviceMem;
		VkImageLayout            m_currentSingleMsaaImageLayout;

		VkImageLayout m_sampledLayout;

		ReadbackVK m_readback;
		VideoDecoderVK* m_videoDecoder;
		TransientTextureVK* m_transient;

	private:
		VkResult createImages(VkCommandBuffer _commandBuffer, MemoryType::Enum _memoryType, uint64_t _external = 0);
		static VkImageAspectFlags getAspectMask(VkFormat _format);
	};

	constexpr uint32_t kMaxBackBuffers = bx::max(BGFX_CONFIG_MAX_BACK_BUFFERS, 10);

	struct SwapChainVK
	{
		SwapChainVK()
			: m_nwh(NULL)
			, m_vsync(false)
			, m_presentModeSwitch(false)
			, m_surface(VK_NULL_HANDLE)
			, m_swapChain(VK_NULL_HANDLE)
			, m_backBufferMemory(0)
			, m_backBufferColorIdx(0)
			, m_lastImageRenderedSemaphore(VK_NULL_HANDLE)
			, m_lastImageAcquiredSemaphore(VK_NULL_HANDLE)
			, m_needPresent(false)
			, m_needToRecreateSwapchain(false)
			, m_needToRecreateSurface(false)
			, m_backBufferDepthStencilImageView(VK_NULL_HANDLE)
			, m_depthStencilFormat(VK_FORMAT_UNDEFINED)
			, m_depthStencilAspect(0)
			, m_backBufferColorMsaaImageView(VK_NULL_HANDLE)
		{
		}

		VkResult create(VkCommandBuffer _commandBuffer, void* _nwh, const SwapChain& _desc);

		void destroy();

		void update(VkCommandBuffer _commandBuffer, void* _nwh, const SwapChain& _desc);

		VkResult createSurface();
		VkResult createSwapChain();
		VkResult createAttachments(VkCommandBuffer _commandBuffer);
		VkResult createFrameBuffer();

		void releaseSurface();
		void releaseSwapChain();
		void releaseAttachments();
		void releaseFrameBuffer();

		uint32_t findPresentMode(bool _vsync);
		bool isPresentModeCompatible(VkPresentModeKHR _presentMode, VkPresentModeKHR _with);
		bool getPresentScaling(const VkSurfaceCapabilitiesKHR& _surfaceCapabilities, VkExtent2D& _extent, VkSwapchainPresentScalingCreateInfoEXT* _scalingInfo);
		TextureFormat::Enum findSurfaceFormat(TextureFormat::Enum _format, VkColorSpaceKHR _colorSpace, bool _srgb);

		bool acquire(VkCommandBuffer _commandBuffer, bool _block = true);
		void present();

		void transitionImage(VkCommandBuffer _commandBuffer);

		bool hasDepthStencil() const { return VK_NULL_HANDLE != m_backBufferDepthStencilImageView; }

		bool isLowLatency() const;

		VkQueue m_queue;
		VkSwapchainCreateInfoKHR m_sci;

		void* m_nwh;
		SwapChain m_desc;

		bool m_vsync;
		bool m_presentModeSwitch;

		TextureFormat::Enum m_colorFormat;
		TextureFormat::Enum m_depthFormat;

		uint32_t m_presentModeWithVSyncIdx;
		uint32_t m_presentModeWithoutVSyncIdx;

		VkSurfaceKHR   m_surface;
		VkSwapchainKHR m_swapChain;
		uint32_t       m_numSwapChainImages;
		int64_t        m_backBufferMemory;
		VkImageLayout  m_backBufferColorImageLayout[kMaxBackBuffers];
		VkImage        m_backBufferColorImage[kMaxBackBuffers];
		VkImageView    m_backBufferColorImageView[kMaxBackBuffers];
		VkFramebuffer  m_backBufferFrameBuffer[kMaxBackBuffers];
		VkFence        m_backBufferFence[kMaxBackBuffers];
		uint32_t       m_backBufferColorIdx;

		VkSemaphore m_presentDoneSemaphore[kMaxBackBuffers];
		VkSemaphore m_renderDoneSemaphore[kMaxBackBuffers];
		uint32_t    m_currentSemaphore;

		VkSemaphore m_lastImageRenderedSemaphore;
		VkSemaphore m_lastImageAcquiredSemaphore;

		bool m_needPresent;
		bool m_needToRecreateSwapchain;
		bool m_needToRecreateSurface;

		TextureVK   m_backBufferDepthStencil;
		VkImageView m_backBufferDepthStencilImageView;
		VkFormat           m_depthStencilFormat;
		VkImageAspectFlags m_depthStencilAspect;

		TextureVK     m_backBufferColorMsaa;
		VkImageView   m_backBufferColorMsaaImageView;
		MsaaSamplerVK m_sampler;

		bool m_supportsReadback;
		bool m_supportsManualResolve;
	};

	struct FrameBufferVK
	{
		FrameBufferVK()
			: m_depth({ kInvalidHandle })
			, m_width(0)
			, m_height(0)
			, m_denseIdx(kInvalidHandle)
			, m_num(0)
			, m_numTh(0)
			, m_nwh(NULL)
			, m_needPresent(false)
			, m_needResolve(false)
			, m_resolved(0)
			, m_framebuffer(VK_NULL_HANDLE)
			, m_currentFramebuffer(VK_NULL_HANDLE)
			, m_numResolveFramebuffers(0)
		{
			m_resolveArea.clear();

			for (uint32_t ii = 0; ii < BX_COUNTOF(m_resolveImageViews); ++ii)
			{
				m_resolveImageViews[ii] = VK_NULL_HANDLE;
			}
		}

		void create(uint8_t _num, const Attachment* _attachment);
		VkResult create(uint16_t _denseIdx, const SwapChain& _desc);
		uint16_t destroy();

		void update(VkCommandBuffer _commandBuffer, const SwapChain& _desc);

		void preReset();
		void postReset();

		VkRenderPass getRenderPass(uint16_t _clearFlags, uint16_t _resolve = 0) const;

		VkFramebuffer getFramebuffer(uint16_t _resolve);

		void resolve();

		bool acquire(VkCommandBuffer _commandBuffer, bool _block = true);
		void present();

		void markDirty() { m_needResolve = true; }

		bool isRenderable() const;

		bool isSwapChain() const
		{
			return NULL != m_nwh;
		}

		TextureHandle m_texture[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		TextureHandle m_depth;
		uint32_t m_width;
		uint32_t m_height;
		uint16_t m_denseIdx;
		uint8_t  m_num;
		uint8_t  m_numTh;
		Attachment m_attachment[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		Rect m_resolveArea;

		SwapChainVK m_swapChain;
		void* m_nwh;
		bool  m_needPresent;
		bool  m_needResolve;
		uint16_t m_resolved;

		VkImageView   m_textureImageViews[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		VkFramebuffer m_framebuffer;
		VkRenderPass  m_renderPass;
		uint32_t      m_renderPassHashKey;
		MsaaSamplerVK m_sampler;

		VkFramebuffer m_currentFramebuffer;

		struct ResolveFramebuffer
		{
			VkFramebuffer m_framebuffer;
			uint16_t      m_resolve;
		};

		VkImageView        m_resolveImageViews[BGFX_CONFIG_MAX_FRAME_BUFFER_ATTACHMENTS];
		ResolveFramebuffer m_resolveFramebuffer[4];
		uint8_t            m_numResolveFramebuffers;
	};

	struct CommandQueueVK
	{
		CommandQueueVK()
		{
			setAllocatorHandle(m_release, g_allocatorHandle);
			setAllocatorHandle(m_recycleAllocs, g_allocatorHandle);
			setAllocatorHandle(m_transientStaging, g_allocatorHandle);
			setAllocatorHandle(m_releaseCallback, g_allocatorHandle);
		}

		VkResult init(uint32_t _queueFamily, VkQueue _queue);
		VkResult reset();
		void shutdown();

		VkResult alloc(VkCommandBuffer* _outCommandBuffer);
		void addWaitSemaphore(VkSemaphore _semaphore, VkPipelineStageFlags _waitStage);
		void addSwapChain(SwapChainVK& _swapChain);
		void kick(bool _wait = false);
		void finish(bool _finishAll = false);

		void release(uint64_t _handle, VkObjectType _type);
		void recycleMemory(DeviceMemoryAllocationVK _mem);
		void releaseTransientStaging(TransientStaging* _staging);
		void release(void (*_fn)(void*), void* _userData);
		void consume();

		void addExternal(TextureHandle _handle);
		void removeExternal(TextureHandle _handle);

		uint32_t m_queueFamily;
		VkQueue  m_queue;

		uint32_t m_currentFrameInFlight;
		uint32_t m_consumeIndex;

		VkCommandBuffer m_activeCommandBuffer;

		VkFence m_currentFence;
		VkFence m_completedFence;

		uint64_t m_submitted;

		struct CommandList
		{
			VkCommandPool m_commandPool = VK_NULL_HANDLE;
			VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
			VkFence m_fence = VK_NULL_HANDLE;
		};

		CommandList m_commandList[BGFX_CONFIG_MAX_FRAME_LATENCY];

		uint32_t             m_numWaitSemaphores;
		VkSemaphore          m_waitSemaphores[BGFX_CONFIG_MAX_FRAME_BUFFERS];
		VkPipelineStageFlags m_waitSemaphoreStages[BGFX_CONFIG_MAX_FRAME_BUFFERS];
		uint32_t             m_numSignalSemaphores;
		VkSemaphore          m_signalSemaphores[BGFX_CONFIG_MAX_FRAME_BUFFERS];

		struct Resource
		{
			VkObjectType m_type;
			uint64_t m_handle;
		};

		struct Callback
		{
			void (*m_fn)(void*);
			void* m_userData;
		};

		using ResourceArray = bx::ArrayT<Resource>;
		ResourceArray m_release[BGFX_CONFIG_MAX_FRAME_LATENCY];
		bx::ArrayT<DeviceMemoryAllocationVK> m_recycleAllocs[BGFX_CONFIG_MAX_FRAME_LATENCY];
		bx::ArrayT<TransientStaging*> m_transientStaging[BGFX_CONFIG_MAX_FRAME_LATENCY];
		bx::ArrayT<Callback> m_releaseCallback[BGFX_CONFIG_MAX_FRAME_LATENCY];
		using ExternalTextureArray = bx::ArrayT<TextureHandle>;
		ExternalTextureArray m_external{g_allocatorHandle};

	private:
		template<typename Ty>
		void destroy(uint64_t _handle)
		{
			typedef decltype(Ty::vk) vk_t;
			Ty obj = vk_t(_handle);
			vkDestroy(obj);
		}
	};

} /* namespace bgfx */ } // namespace vk

#endif // BGFX_RENDERER_VK_H_HEADER_GUARD
