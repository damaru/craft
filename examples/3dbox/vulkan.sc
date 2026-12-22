// vulkan.sc: Vulkan + GLFW adapter for the 3dbox demo.
//
// SAFETY BOUNDARY: every `unsafe` block, every foreign (extern "C") call and
// every raw-pointer dereference in this file lives here. The public API
// (App.create / App.frame / App.should_close / App.poll) is safe SafeC:
// handles are opaque `ptr` fields behind a Drop-owning `App`, all Vulkan
// results are checked into `VkErr`, and no caller ever touches a Vulkan
// struct directly. main.sc contains no `unsafe` at all.

use io = include(std/io.sc);
use math = include(std/math.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);

// ---------------------------------------------------------------------------
// Foreign declarations (hand-written subset; vulkan.h is not cinclude'd:
// it is full of macros and function pointers with no SafeC representation).
// ---------------------------------------------------------------------------

extern "C" {
    type VkInstance;
    type VkPhysicalDevice;
    type VkDevice;
    type VkQueue;
    type VkSurfaceKHR;
    type VkSwapchainKHR;
    type VkImage;
    type VkImageView;
    type VkDeviceMemory;
    type VkBuffer;
    type VkShaderModule;
    type VkDescriptorSetLayout;
    type VkDescriptorPool;
    type VkDescriptorSet;
    type VkPipelineLayout;
    type VkPipeline;
    type VkRenderPass;
    type VkFramebuffer;
    type VkCommandPool;
    type VkCommandBuffer;
    type VkSemaphore;
    type VkFence;

    type GLFWwindow;

    fn glfwInit() -> c_int;
    fn glfwTerminate() -> void;
    fn glfwWindowHint(hint: c_int, value: c_int) -> void;
    fn glfwCreateWindow(w: c_int, h: c_int, title: ptr const c_char, mon: ptr void, share: ptr void) -> ptr GLFWwindow;
    fn glfwDestroyWindow(window: ptr GLFWwindow) -> void;
    fn glfwWindowShouldClose(window: ptr GLFWwindow) -> c_int;
    fn glfwPollEvents() -> void;
    fn glfwSwapBuffers(window: ptr GLFWwindow) -> void;
    fn glfwGetRequiredInstanceExtensions(ext_count: ptr u32) -> ptr ptr const c_char;
    fn glfwCreateWindowSurface(instance: ptr VkInstance, window: ptr GLFWwindow, allocator: ptr void, surface: ptr ptr VkSurfaceKHR) -> c_int;

    fn vkCreateInstance(pCreateInfo: ptr const void, pAllocator: ptr void, pInstance: ptr ptr VkInstance) -> c_int;
    fn vkDestroyInstance(instance: ptr VkInstance, pAllocator: ptr void) -> void;
    fn vkEnumeratePhysicalDevices(instance: ptr VkInstance, pPhysicalDeviceCount: ptr u32, pPhysicalDevices: ptr ptr VkPhysicalDevice) -> c_int;
    fn vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice: ptr VkPhysicalDevice, pQueueFamilyPropertyCount: ptr u32, pQueueFamilyProperties: ptr void) -> void;
    fn vkGetPhysicalDeviceMemoryProperties(physicalDevice: ptr VkPhysicalDevice, pMemoryProperties: ptr void) -> c_int;
    fn vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice: ptr VkPhysicalDevice, queueFamilyIndex: u32, surface: ptr VkSurfaceKHR, pSupported: ptr u32) -> c_int;
    fn vkGetBufferMemoryRequirements(device: ptr VkDevice, buffer: ptr VkBuffer, pMemoryRequirements: ptr VkMemoryRequirements) -> void;
    fn vkGetImageMemoryRequirements(device: ptr VkDevice, image: ptr VkImage, pMemoryRequirements: ptr VkMemoryRequirements) -> void;
    fn vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice: ptr VkPhysicalDevice, surface: ptr VkSurfaceKHR, pSurfaceCapabilities: ptr void) -> c_int;
    fn vkCreateDevice(physicalDevice: ptr VkPhysicalDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pDevice: ptr ptr VkDevice) -> c_int;
    fn vkGetDeviceQueue(device: ptr VkDevice, queueFamilyIndex: u32, queueIndex: u32, pQueue: ptr ptr VkQueue) -> void;
    fn vkCreateSurfaceKHR(instance: ptr VkInstance, pCreateInfo: ptr const void, pAllocator: ptr void, pSurface: ptr ptr VkSurfaceKHR) -> c_int;
    fn vkDestroySurfaceKHR(instance: ptr VkInstance, surface: ptr VkSurfaceKHR, pAllocator: ptr void) -> void;
    fn vkCreateSwapchainKHR(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pSwapchain: ptr ptr VkSwapchainKHR) -> c_int;
    fn vkDestroySwapchainKHR(device: ptr VkDevice, swapchain: ptr VkSwapchainKHR, pAllocator: ptr void) -> void;
    fn vkGetSwapchainImagesKHR(device: ptr VkDevice, swapchain: ptr VkSwapchainKHR, pSwapchainImageCount: ptr u32, pSwapchainImages: ptr ptr VkImage) -> c_int;
    fn vkCreateImageView(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pImageView: ptr ptr VkImageView) -> c_int;
    fn vkDestroyImageView(device: ptr VkDevice, imageView: ptr VkImageView, pAllocator: ptr void) -> void;
    fn vkCreateImage(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pImage: ptr ptr VkImage) -> c_int;
    fn vkDestroyImage(device: ptr VkDevice, image: ptr VkImage, pAllocator: ptr void) -> void;
    fn vkAllocateMemory(device: ptr VkDevice, pAllocateInfo: ptr const void, pAllocator: ptr void, pMemory: ptr ptr VkDeviceMemory) -> c_int;
    fn vkFreeMemory(device: ptr VkDevice, memory: ptr VkDeviceMemory, pAllocator: ptr void) -> void;
    fn vkBindImageMemory(device: ptr VkDevice, image: ptr VkImage, memory: ptr VkDeviceMemory, memoryOffset: u64) -> c_int;
    fn vkBindBufferMemory(device: ptr VkDevice, buffer: ptr VkBuffer, memory: ptr VkDeviceMemory, memoryOffset: u64) -> c_int;
    fn vkCreateBuffer(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pBuffer: ptr ptr VkBuffer) -> c_int;
    fn vkDestroyBuffer(device: ptr VkDevice, buffer: ptr VkBuffer, pAllocator: ptr void) -> void;
    fn vkMapMemory(device: ptr VkDevice, memory: ptr VkDeviceMemory, offset: u64, size: u64, flags: u32, ppData: ptr ptr void) -> c_int;
    fn vkUnmapMemory(device: ptr VkDevice, memory: ptr VkDeviceMemory) -> void;
    fn vkCreateShaderModule(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pShaderModule: ptr ptr VkShaderModule) -> c_int;
    fn vkDestroyShaderModule(device: ptr VkDevice, shaderModule: ptr VkShaderModule, pAllocator: ptr void) -> void;
    fn vkCreateDescriptorSetLayout(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pSetLayout: ptr ptr VkDescriptorSetLayout) -> c_int;
    fn vkDestroyDescriptorSetLayout(device: ptr VkDevice, layout: ptr VkDescriptorSetLayout, pAllocator: ptr void) -> void;
    fn vkCreateDescriptorPool(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pPool: ptr ptr VkDescriptorPool) -> c_int;
    fn vkDestroyDescriptorPool(device: ptr VkDevice, pool: ptr VkDescriptorPool, pAllocator: ptr void) -> void;
    fn vkAllocateDescriptorSets(device: ptr VkDevice, pAllocateInfo: ptr const void, pSet: ptr ptr VkDescriptorSet) -> c_int;
    fn vkCreatePipelineLayout(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pLayout: ptr ptr VkPipelineLayout) -> c_int;
    fn vkDestroyPipelineLayout(device: ptr VkDevice, layout: ptr VkPipelineLayout, pAllocator: ptr void) -> void;
    fn vkCreateGraphicsPipelines(device: ptr VkDevice, pipelineCache: ptr void, createInfoCount: u32, pCreateInfos: ptr const void, pAllocator: ptr void, pPipelines: ptr ptr VkPipeline) -> c_int;
    fn vkDestroyPipeline(device: ptr VkDevice, pipeline: ptr VkPipeline, pAllocator: ptr void) -> void;
    fn vkCreateRenderPass(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pRenderPass: ptr ptr VkRenderPass) -> c_int;
    fn vkDestroyRenderPass(device: ptr VkDevice, renderPass: ptr VkRenderPass, pAllocator: ptr void) -> void;
    fn vkCreateFramebuffer(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pFramebuffer: ptr ptr VkFramebuffer) -> c_int;
    fn vkDestroyFramebuffer(device: ptr VkDevice, framebuffer: ptr VkFramebuffer, pAllocator: ptr void) -> void;
    fn vkCreateCommandPool(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pCommandPool: ptr ptr VkCommandPool) -> c_int;
    fn vkDestroyCommandPool(device: ptr VkDevice, commandPool: ptr VkCommandPool, pAllocator: ptr void) -> void;
    fn vkAllocateCommandBuffers(device: ptr VkDevice, pAllocateInfo: ptr const void, pCommandBuffers: ptr ptr VkCommandBuffer) -> c_int;
    fn vkCreateSemaphore(device: ptr VkDevice, pCreateInfo: ptr const void, pAllocator: ptr void, pSemaphore: ptr ptr VkSemaphore) -> c_int;
    fn vkDestroySemaphore(device: ptr VkDevice, semaphore: ptr VkSemaphore, pAllocator: ptr void) -> void;
    fn vkAcquireNextImageKHR(device: ptr VkDevice, swapchain: ptr VkSwapchainKHR, timeout: u64, semaphore: ptr VkSemaphore, fence: ptr void, pImageIndex: ptr u32) -> c_int;
    fn vkQueueSubmit(queue: ptr VkQueue, submitCount: u32, pSubmits: ptr const void, fence: ptr void) -> c_int;
    fn vkQueuePresentKHR(queue: ptr VkQueue, pPresentInfo: ptr const void) -> c_int;
    fn vkQueueWaitIdle(queue: ptr VkQueue) -> c_int;
    fn vkDeviceWaitIdle(device: ptr VkDevice) -> c_int;
    fn vkCmdBeginRenderPass(commandBuffer: ptr VkCommandBuffer, pBeginInfo: ptr const void, contents: u32) -> void;
    fn vkCmdEndRenderPass(commandBuffer: ptr VkCommandBuffer) -> void;
    fn vkCmdBindPipeline(commandBuffer: ptr VkCommandBuffer, pipelineBindPoint: u32, pipeline: ptr VkPipeline) -> void;
    fn vkCmdBindVertexBuffers(commandBuffer: ptr VkCommandBuffer, firstBinding: u32, bindingCount: u32, pBuffers: ptr const ptr VkBuffer, pOffsets: ptr const u64) -> void;
    fn vkCmdBindIndexBuffer(commandBuffer: ptr VkCommandBuffer, buffer: ptr VkBuffer, offset: u64, indexType: u32) -> void;
    fn vkCmdBindDescriptorSets(commandBuffer: ptr VkCommandBuffer, pipelineBindPoint: u32, layout: ptr VkPipelineLayout, firstSet: u32, descriptorSetCount: u32, pDescriptorSets: ptr const ptr VkDescriptorSet, pDynamicOffsets: ptr const u32) -> void;
    fn vkCmdDrawIndexed(commandBuffer: ptr VkCommandBuffer, indexCount: u32, instanceCount: u32, firstIndex: u32, vertexOffset: c_int, firstInstance: u32) -> void;
    fn vkCmdPipelineBarrier(commandBuffer: ptr VkCommandBuffer, srcStageMask: u32, dstStageMask: u32, dependencyFlags: u32, memoryBarrierCount: u32, pMemoryBarriers: ptr const void, bufferMemoryBarrierCount: u32, pBufferMemoryBarriers: ptr const void, imageMemoryBarrierCount: u32, pImageMemoryBarriers: ptr const void) -> void;
    fn vkBeginCommandBuffer(commandBuffer: ptr VkCommandBuffer, pBeginInfo: ptr const void) -> c_int;
    fn vkEndCommandBuffer(commandBuffer: ptr VkCommandBuffer) -> c_int;
    fn vkDestroyDevice(device: ptr VkDevice, pAllocator: ptr void) -> void;
    fn vkUpdateDescriptorSets(device: ptr VkDevice, updateCount: u32, pUpdates: ptr const void, resetCount: u32, pResets: ptr void) -> void;
    fn vkFreeCommandBuffers(device: ptr VkDevice, commandPool: ptr VkCommandPool, count: u32, pCommandBuffers: ptr const ptr VkCommandBuffer) -> void;
}

// ---------------------------------------------------------------------------
// Constants (VkResult / enum values, from <vulkan_core.h>).
// ---------------------------------------------------------------------------

const VK_SUCCESS: c_int = 0;
const VK_STRUCTURE_TYPE_APPLICATION_INFO: c_int = 0;
const VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO: c_int = 1;
const VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO: c_int = 25;
const VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO: c_int = 3;
const VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO: c_int = 2;
const VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO: c_int = 16;
const VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO: c_int = 18;
const VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO: c_int = 28;
const VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO: c_int = 19;
const VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO: c_int = 20;
const VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO: c_int = 22;
const VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO: c_int = 23;
const VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO: c_int = 24;
const VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO: c_int = 26;
const VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO: c_int = 30;
const VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO: c_int = 32;
const VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO: c_int = 33;
const VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO: c_int = 38;
const VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO: c_int = 37;
const VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO: c_int = 39;
const VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO: c_int = 40;
const VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO: c_int = 42;
const VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO: c_int = 14;
const VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO: c_int = 5;
const VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO: c_int = 12;
const VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO: c_int = 15;
const VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO: c_int = 9;
const VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR: c_int = 1000001000;
const VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO: c_int = 34;
const VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET: c_int = 35;
const VK_STRUCTURE_TYPE_SUBMIT_INFO: c_int = 4;
const VK_STRUCTURE_TYPE_PRESENT_INFO_KHR: c_int = 1000001001;
const VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO: c_int = 43;
const VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER: c_int = 45;
const VK_STRUCTURE_TYPE_MEMORY_MAP_INFO: c_int = 1000271000;

const VK_API_VERSION_1_0: u32 = 0x400000;
const VK_QUEUE_GRAPHICS_BIT: u32 = 1;
const VK_FORMAT_B8G8R8A8_SRGB: u32 = 50;
const VK_FORMAT_D16_UNORM: u32 = 124;
const VK_FORMAT_R32G32B32_SFLOAT: u32 = 106;
const VK_FORMAT_R32G32B32A32_SFLOAT: u32 = 109;
const VK_COLOR_SPACE_SRGB_NONLINEAR_KHR: u32 = 0;
const VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR: u32 = 1;
const VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR: u32 = 1;
const VK_IMAGE_TILING_OPTIMAL: u32 = 0;
const VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT: u32 = 16;
const VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT: u32 = 32;
const VK_IMAGE_LAYOUT_UNDEFINED: u32 = 0;
const VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL: u32 = 2;
const VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: u32 = 1000001002;
const VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL: u32 = 3;
const VK_IMAGE_ASPECT_COLOR_BIT: u32 = 1;
const VK_IMAGE_ASPECT_DEPTH_BIT: u32 = 2;
const VK_IMAGE_VIEW_TYPE_2D: u32 = 1;
const VK_IMAGE_TYPE_2D: u32 = 1;
const VK_SAMPLE_COUNT_1_BIT: u32 = 1;
const VK_SHARING_MODE_EXCLUSIVE: u32 = 0;
const VK_ATTACHMENT_LOAD_OP_CLEAR: u32 = 1;
const VK_ATTACHMENT_STORE_OP_STORE: u32 = 0;
const VK_ATTACHMENT_STORE_OP_DONT_CARE: u32 = 1;
const VK_ATTACHMENT_LOAD_OP_DONT_CARE: u32 = 2;
const VK_PIPELINE_BIND_POINT_GRAPHICS: u32 = 0;
const VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: u32 = 3;
const VK_VERTEX_INPUT_RATE_VERTEX: u32 = 0;
const VK_POLYGON_MODE_FILL: u32 = 0;
const VK_CULL_MODE_NONE: u32 = 0;
const VK_FRONT_FACE_COUNTER_CLOCKWISE: u32 = 0;
const VK_COMPARE_OP_LESS: u32 = 1;
const VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER: u32 = 6;
const VK_SHADER_STAGE_VERTEX_BIT: u32 = 1;
const VK_SHADER_STAGE_FRAGMENT_BIT: u32 = 16;
const VK_BUFFER_USAGE_VERTEX_BUFFER_BIT: u32 = 128;
const VK_BUFFER_USAGE_INDEX_BUFFER_BIT: u32 = 64;
const VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT: u32 = 16;
const VK_INDEX_TYPE_UINT32: u32 = 1;
const VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT: u32 = 2;
const VK_MEMORY_PROPERTY_HOST_COHERENT_BIT: u32 = 4;
const VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT: u32 = 1;
const VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT: u32 = 1024;
const VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT: u32 = 256;
const VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT: u32 = 1024;
const GLFW_CLIENT_API: c_int = 0x00022001;
const GLFW_NO_API: c_int = 0;
const VK_MAX_SWAPCHAIN_IMAGES: usize = 16;
const VK_MAX_VERTICES: usize = 24;
const VK_MAX_INDICES: usize = 36;

// ---------------------------------------------------------------------------
// Errors.
// ---------------------------------------------------------------------------

pub struct VkErr {
    pub code: c_int,
}

pub fn VkErr.message(self: &VkErr) -> str(static) {
    if self.code == 0 { return "success"; }
    if self.code == -1 { return "invalid argument / no suitable device"; }
    if self.code == -2 { return "no graphics+present queue family"; }
    if self.code == -3 { return "CString conversion failed"; }
    if self.code == -4 { return "could not read shader file"; }
    if self.code == -5 { return "no suitable Vulkan memory type"; }
    if self.code == 1 { return "out of host memory"; }
    if self.code == 2 { return "out of device memory"; }
    if self.code == 3 { return "initialization failed"; }
    if self.code == 4 { return "device lost"; }
    if self.code == 5 { return "layer not present"; }
    if self.code == 6 { return "extension not present"; }
    if self.code == 7 { return "incompatible driver"; }
    if self.code == 8 { return "incompatible layer"; }
    if self.code == 9 { return "validation failed"; }
    if self.code == 10 { return "too many concurrent surface present swaps"; }
    if self.code == 11 { return "timeout"; }
    if self.code == 1000001000 { return "swapchain out of date"; }
    if self.code == 1000001001 { return "swapchain suboptimal"; }
    if self.code == -1000000001 { return "extension not present (window surface creation failed: GPU/WSI driver unavailable in this session)"; }
    return "unknown Vulkan error";
}

fn vk_ok(r: c_int) -> bool { return r == VK_SUCCESS; }

// ---------------------------------------------------------------------------
// Mirrored Vulkan structs (field order is part of the C ABI).
// ---------------------------------------------------------------------------

pub struct VkExtent2D {
    pub width: u32,
    pub height: u32,
}

pub struct VkExtent3D {
    pub width: u32,
    pub height: u32,
    pub depth: u32,
}

pub struct VkOffset2D {
    pub x: c_int,
    pub y: c_int,
}

pub struct VkApplicationInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub pApplicationName: ptr const c_char,
    pub applicationVersion: u32,
    pub pEngineName: ptr const c_char,
    pub engineVersion: u32,
    pub apiVersion: u32,
}

pub struct VkInstanceCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub pApplicationInfo: ptr const VkApplicationInfo,
    pub enabledLayerCount: u32,
    pub ppEnabledLayerNames: ptr ptr const u8,
    pub enabledExtensionCount: u32,
    pub ppEnabledExtensionNames: ptr ptr const u8,
}

pub struct VkDeviceQueueCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub queueFamilyIndex: u32,
    pub queueCount: u32,
    pub pQueuePriorities: ptr const f32,
}

pub struct VkDeviceCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub queueCreateInfoCount: u32,
    pub pQueueCreateInfos: ptr const VkDeviceQueueCreateInfo,
    pub enabledLayerCount: u32,
    pub ppEnabledLayerNames: ptr ptr const u8,
    pub enabledExtensionCount: u32,
    pub ppEnabledExtensionNames: ptr ptr const u8,
    pub pEnabledFeatures: ptr const void,
}

pub struct VkSurfaceCapabilitiesKHR {
    pub minImageCount: u32,
    pub maxImageCount: u32,
    pub currentExtent: VkExtent2D,
    pub minImageExtent: VkExtent2D,
    pub maxImageExtent: VkExtent2D,
    pub maxImageArrayLayers: u32,
    pub supportedTransforms: u32,
    pub currentTransform: u32,
    pub supportedCompositeAlpha: u32,
    pub supportedUsageFlags: u32,
}

pub struct VkSwapchainCreateInfoKHR {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub surface: ptr VkSurfaceKHR,
    pub minImageCount: u32,
    pub imageFormat: u32,
    pub imageColorSpace: u32,
    pub imageExtent: VkExtent2D,
    pub imageArrayLayers: u32,
    pub imageUsage: u32,
    pub imageSharingMode: u32,
    pub queueFamilyIndexCount: u32,
    pub pQueueFamilyIndices: ptr const u32,
    pub preTransform: u32,
    pub compositeAlpha: u32,
    pub presentMode: u32,
    pub clipped: u32,
    pub oldSwapchain: ptr VkSwapchainKHR,
}

pub struct VkImageCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub imageType: u32,
    pub format: u32,
    pub extent: VkExtent3D,
    pub mipLevels: u32,
    pub arrayLayers: u32,
    pub samples: u32,
    pub tiling: u32,
    pub usage: u32,
    pub sharingMode: u32,
    pub queueFamilyIndexCount: u32,
    pub pQueueFamilyIndices: ptr const u32,
    pub initialLayout: u32,
}

pub struct VkMemoryType {
    pub propertyFlags: u32,
    pub heapIndex: u32,
}

pub struct VkMemoryHeap {
    pub size: u64,
    pub flags: u32,
}

pub struct VkMemoryAllocateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub allocationSize: u64,
    pub memoryTypeIndex: u32,
}

pub struct VkMemoryRequirements {
    pub size: u64,
    pub alignment: u64,
    pub memoryTypeBits: u32,
}

pub struct VkBufferCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub size: u64,
    pub usage: u32,
    pub sharingMode: u32,
    pub queueFamilyIndexCount: u32,
    pub pQueueFamilyIndices: ptr const u32,
}

pub struct VkShaderModuleCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub codeSize: usize,
    pub pCode: ptr const u32,
}

pub struct VkPipelineShaderStageCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub stage: u32,
    pub module: ptr VkShaderModule,
    pub pName: ptr const c_char,
    pub pSpecializationInfo: ptr void,
}

pub struct VkVertexInputBindingDescription {
    pub binding: u32,
    pub stride: u32,
    pub inputRate: u32,
}

pub struct VkVertexInputAttributeDescription {
    pub location: u32,
    pub binding: u32,
    pub format: u32,
    pub offset: u32,
}

pub struct VkPipelineVertexInputStateCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub vertexBindingDescriptionCount: u32,
    pub pVertexBindingDescriptions: ptr const VkVertexInputBindingDescription,
    pub vertexAttributeDescriptionCount: u32,
    pub pVertexAttributeDescriptions: ptr const VkVertexInputAttributeDescription,
}

pub struct VkPipelineInputAssemblyStateCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub topology: u32,
    pub primitiveRestartEnable: u32,
}

pub struct VkViewport {
    pub x: f32,
    pub y: f32,
    pub width: f32,
    pub height: f32,
    pub minDepth: f32,
    pub maxDepth: f32,
}

pub struct VkRect2D {
    pub offset: VkOffset2D,
    pub extent: VkExtent2D,
}

pub struct VkPipelineViewportStateCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub viewportCount: u32,
    pub pViewports: ptr const VkViewport,
    pub scissorCount: u32,
    pub pScissors: ptr const VkRect2D,
}

pub struct VkPipelineRasterizationStateCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub depthClampEnable: u32,
    pub rasterizerDiscardEnable: u32,
    pub polygonMode: u32,
    pub cullMode: u32,
    pub frontFace: u32,
    pub depthBiasEnable: u32,
    pub depthBiasConstantFactor: f32,
    pub depthBiasClamp: f32,
    pub depthBiasSlopeFactor: f32,
    pub lineWidth: f32,
}

pub struct VkPipelineMultisampleStateCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub rasterizationSamples: u32,
    pub sampleShadingEnable: u32,
    pub minSampleShading: f32,
    pub sampleMask: ptr void,
    pub alphaToCoverageEnable: u32,
    pub alphaToOneEnable: u32,
}

pub struct VkPipelineColorBlendAttachmentState {
    pub blendEnable: u32,
    pub srcColorBlendFactor: u32,
    pub dstColorBlendFactor: u32,
    pub colorBlendOp: u32,
    pub srcAlphaBlendFactor: u32,
    pub dstAlphaBlendFactor: u32,
    pub alphaBlendOp: u32,
    pub colorWriteMask: u32,
}

pub struct VkPipelineColorBlendStateCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub logicOpEnable: u32,
    pub logicOp: u32,
    pub attachmentCount: u32,
    pub pAttachments: ptr const VkPipelineColorBlendAttachmentState,
    pub blendConstants: [4]f32,
}

pub struct VkStencilOpState {
    pub failOp: u32,
    pub passOp: u32,
    pub depthFailOp: u32,
    pub compareOp: u32,
    pub compareMask: u32,
    pub writeMask: u32,
    pub reference: u32,
}

pub struct VkPipelineDepthStencilStateCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub depthTestEnable: u32,
    pub depthWriteEnable: u32,
    pub depthCompareOp: u32,
    pub depthBoundsTestEnable: u32,
    pub stencilTestEnable: u32,
    pub front: VkStencilOpState,
    pub back: VkStencilOpState,
    pub minDepthBounds: f32,
    pub maxDepthBounds: f32,
}

pub struct VkDescriptorSetLayoutBinding {
    pub binding: u32,
    pub descriptorType: u32,
    pub descriptorCount: u32,
    pub stageFlags: u32,
    pub pImmutableSamplers: ptr void,
}

pub struct VkDescriptorSetLayoutCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub bindingCount: u32,
    pub pBindings: ptr const VkDescriptorSetLayoutBinding,
}

pub struct VkPipelineLayoutCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub setLayoutCount: u32,
    pub pSetLayouts: ptr const ptr VkDescriptorSetLayout,
    pub pushConstantRangeCount: u32,
    pub pPushConstantRanges: ptr void,
}

pub struct VkDescriptorPoolSize {
    pub dtype: u32,
    pub descriptorCount: u32,
}

pub struct VkDescriptorPoolCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub maxSets: u32,
    pub poolSizeCount: u32,
    pub pPoolSizes: ptr const VkDescriptorPoolSize,
}

pub struct VkDescriptorBufferInfo {
    pub buffer: ptr VkBuffer,
    pub offset: u64,
    pub range: u64,
}

pub struct VkWriteDescriptorSet {
    pub sType: c_int,
    pub pNext: ptr void,
    pub dstSet: ptr VkDescriptorSet,
    pub dstBinding: u32,
    pub dstArrayElement: u32,
    pub descriptorCount: u32,
    pub descriptorType: u32,
    pub pImageInfo: ptr void,
    pub pBufferInfo: ptr const VkDescriptorBufferInfo,
    pub pTexelBufferView: ptr void,
}

pub struct VkDescriptorSetAllocateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub descriptorPool: ptr VkDescriptorPool,
    pub descriptorSetCount: u32,
    pub pSetLayouts: ptr const ptr VkDescriptorSetLayout,
}

pub struct VkGraphicsPipelineCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub stageCount: u32,
    pub pStages: ptr const VkPipelineShaderStageCreateInfo,
    pub pVertexInputState: ptr const VkPipelineVertexInputStateCreateInfo,
    pub pInputAssemblyState: ptr const VkPipelineInputAssemblyStateCreateInfo,
    pub pTessellationState: ptr void,
    pub pViewportState: ptr const VkPipelineViewportStateCreateInfo,
    pub pRasterizationState: ptr const VkPipelineRasterizationStateCreateInfo,
    pub pMultisampleState: ptr const VkPipelineMultisampleStateCreateInfo,
    pub pDepthStencilState: ptr const VkPipelineDepthStencilStateCreateInfo,
    pub pColorBlendState: ptr const VkPipelineColorBlendStateCreateInfo,
    pub pDynamicState: ptr void,
    pub layout: ptr VkPipelineLayout,
    pub renderPass: ptr VkRenderPass,
    pub subpass: u32,
    pub basePipelineHandle: ptr void,
    pub basePipelineIndex: c_int,
}

pub struct VkAttachmentDescription {
    pub flags: u32,
    pub format: u32,
    pub samples: u32,
    pub loadOp: u32,
    pub storeOp: u32,
    pub stencilLoadOp: u32,
    pub stencilStoreOp: u32,
    pub initialLayout: u32,
    pub finalLayout: u32,
}

pub struct VkAttachmentReference {
    pub attachment: u32,
    pub layout: u32,
}

pub struct VkSubpassDescription {
    pub flags: u32,
    pub pipelineBindPoint: u32,
    pub inputAttachmentCount: u32,
    pub pInputAttachments: ptr void,
    pub colorAttachmentCount: u32,
    pub pColorAttachments: ptr const VkAttachmentReference,
    pub pResolveAttachments: ptr void,
    pub depthStencilAttachment: ptr const VkAttachmentReference,
    pub preserveAttachmentCount: u32,
    pub pPreserveAttachments: ptr void,
}

pub struct VkRenderPassCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub attachmentCount: u32,
    pub pAttachments: ptr const VkAttachmentDescription,
    pub subpassCount: u32,
    pub pSubpasses: ptr const VkSubpassDescription,
    pub dependencyCount: u32,
    pub pDependencies: ptr void,
}

pub struct VkComponentMapping {
    pub r: u32,
    pub g: u32,
    pub b: u32,
    pub a: u32,
}

pub struct VkImageViewCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub image: ptr VkImage,
    pub viewType: u32,
    pub format: u32,
    pub components: VkComponentMapping,
    pub subresourceRange: VkImageSubresourceRange,
}

pub struct VkImageSubresourceRange {
    pub aspectMask: u32,
    pub baseMipLevel: u32,
    pub levelCount: u32,
    pub baseArrayLayer: u32,
    pub layerCount: u32,
}

pub struct VkFramebufferCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub renderPass: ptr VkRenderPass,
    pub attachmentCount: u32,
    pub pAttachments: ptr const ptr VkImageView,
    pub width: u32,
    pub height: u32,
    pub layers: u32,
}

pub struct VkCommandPoolCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub queueFamilyIndex: u32,
}

pub struct VkCommandBufferAllocateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub commandPool: ptr VkCommandPool,
    pub level: u32,
    pub commandBufferCount: u32,
}

pub struct VkCommandBufferBeginInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
    pub pInheritanceInfo: ptr void,
}

pub struct VkSemaphoreCreateInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub flags: u32,
}

pub struct VkSubmitInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub waitSemaphoreCount: u32,
    pub pWaitSemaphores: ptr const ptr VkSemaphore,
    pub pWaitDstStageMask: ptr const u32,
    pub commandBufferCount: u32,
    pub pCommandBuffers: ptr const ptr VkCommandBuffer,
    pub signalSemaphoreCount: u32,
    pub pSignalSemaphores: ptr const ptr VkSemaphore,
}

pub struct VkPresentInfoKHR {
    pub sType: c_int,
    pub pNext: ptr void,
    pub waitSemaphoreCount: u32,
    pub pWaitSemaphores: ptr const ptr VkSemaphore,
    pub swapchainCount: u32,
    pub pSwapchains: ptr const ptr VkSwapchainKHR,
    pub pImageIndices: ptr const u32,
    pub pResults: ptr void,
}

// VkClearValue is a union (16 bytes): color as 4 floats, or depth/stencil in the
// first 8 bytes. The color view covers both; depth goes in color[0].
pub struct VkClearValue {
    pub color: [4]f32,
}

pub struct VkRenderPassBeginInfo {
    pub sType: c_int,
    pub pNext: ptr void,
    pub renderPass: ptr VkRenderPass,
    pub framebuffer: ptr VkFramebuffer,
    pub renderArea: VkRect2D,
    pub clearValueCount: u32,
    pub pClearValues: ptr const VkClearValue,
}

pub struct VkImageMemoryBarrier {
    pub sType: c_int,
    pub pNext: ptr void,
    pub srcAccessMask: u32,
    pub dstAccessMask: u32,
    pub oldLayout: u32,
    pub newLayout: u32,
    pub srcQueueFamilyIndex: u32,
    pub dstQueueFamilyIndex: u32,
    pub image: ptr VkImage,
    pub subresourceRange: VkImageSubresourceRange,
}

// ---------------------------------------------------------------------------
// Owned application state. Every field is an opaque handle; Drop destroys
// everything in reverse creation order.
// ---------------------------------------------------------------------------

pub struct App {
    window: ptr GLFWwindow,
    instance: ptr VkInstance,
    physical: ptr VkPhysicalDevice,
    surface: ptr VkSurfaceKHR,
    device: ptr VkDevice,
    queue: ptr VkQueue,
    queue_family: u32,
    swapchain: ptr VkSwapchainKHR,
    image_count: u32,
    images: [VK_MAX_SWAPCHAIN_IMAGES]ptr void,
    image_views: [VK_MAX_SWAPCHAIN_IMAGES]ptr void,
    framebuffers: [VK_MAX_SWAPCHAIN_IMAGES]ptr void,
    depth_image: ptr VkImage,
    depth_memory: ptr VkDeviceMemory,
    depth_view: ptr VkImageView,
    vertex_buffer: ptr VkBuffer,
    vertex_memory: ptr VkDeviceMemory,
    index_buffer: ptr VkBuffer,
    index_memory: ptr VkDeviceMemory,
    uniform_buffer: ptr VkBuffer,
    uniform_memory: ptr VkDeviceMemory,
    vert_module: ptr VkShaderModule,
    frag_module: ptr VkShaderModule,
    descriptor_layout: ptr VkDescriptorSetLayout,
    descriptor_pool: ptr VkDescriptorPool,
    descriptor_set: ptr VkDescriptorSet,
    pipeline_layout: ptr VkPipelineLayout,
    render_pass: ptr VkRenderPass,
    pipeline: ptr VkPipeline,
    command_pool: ptr VkCommandPool,
    command_buffer: ptr VkCommandBuffer,
    image_available: ptr VkSemaphore,
    render_finished: ptr VkSemaphore,
    width: u32,
    height: u32,
}

fn app_zero() -> App {
    return App {
        window: null,
        instance: null,
        physical: null,
        surface: null,
        device: null,
        queue: null,
        queue_family: 0,
        swapchain: null,
        image_count: 0,
        images: [null, null, null, null, null, null, null, null, null, null, null, null, null, null, null, null],
        image_views: [null, null, null, null, null, null, null, null, null, null, null, null, null, null, null, null],
        framebuffers: [null, null, null, null, null, null, null, null, null, null, null, null, null, null, null, null],
        depth_image: null,
        depth_memory: null,
        depth_view: null,
        vertex_buffer: null,
        vertex_memory: null,
        index_buffer: null,
        index_memory: null,
        uniform_buffer: null,
        uniform_memory: null,
        vert_module: null,
        frag_module: null,
        descriptor_layout: null,
        descriptor_pool: null,
        descriptor_set: null,
        pipeline_layout: null,
        render_pass: null,
        pipeline: null,
        command_pool: null,
        command_buffer: null,
        image_available: null,
        render_finished: null,
        width: 0,
        height: 0,
    };
}

fn find_memory_type(props: &VkMemoryTypeProps, type_bits: u32, required: u32) -> Result(u32, VkErr) {
    var i: u32 = 0;
    while i < props.type_count {
        if (type_bits & ((1 as u32) << i)) != 0 && (props.types[i].propertyFlags & required) == required {
            return Ok(i);
        }
        i = i + 1;
    }
    return Err(VkErr { code: -5 });
}

pub struct VkMemoryTypeProps {
    pub type_count: u32,
    pub types: [32]VkMemoryType,
}

// Raw VkPhysicalDeviceMemoryProperties is read through a byte buffer so the
// adapter never has to mirror VkPhysicalDeviceLimits / VkPhysicalDeviceFeatures
// (hundreds of fields, version-dependent). The buffer is oversized on purpose.
const MEM_PROPS_BUF: usize = 4096;

fn read_memory_props(physical: ptr VkPhysicalDevice, buf: ptr u8) -> VkMemoryTypeProps {
    var out: VkMemoryTypeProps = VkMemoryTypeProps {
        type_count: 0,
        types: [VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }, VkMemoryType { propertyFlags: 0, heapIndex: 0 }],
    };
    unsafe {
        vkGetPhysicalDeviceMemoryProperties(physical, buf as ptr void);
        // Layout: u32 memoryTypeCount, 32 x VkMemoryType, u32 memoryHeapCount, 16 x VkMemoryHeap.
        const n: u32 = *(buf as ptr u32);
        out.type_count = n;
        var i: u32 = 0;
        while i < n && i < 32 {
            const base: usize = 4 + (i as usize) * 8;
            out.types[i] = VkMemoryType { propertyFlags: *((buf as ptr u32) + base / 4), heapIndex: *((buf as ptr u32) + (base + 4) / 4) };
            i = i + 1;
        }
    }
    return out;
}

fn create_buffer(app: ^App, size: u64, usage: u32, host_visible: bool, out_buf: ptr ptr VkBuffer, out_mem: ptr ptr VkDeviceMemory) -> Result(void, VkErr) {
    var create: VkBufferCreateInfo = VkBufferCreateInfo {
        sType: VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, pNext: null, flags: 0, size: size,
        usage: usage, sharingMode: VK_SHARING_MODE_EXCLUSIVE, queueFamilyIndexCount: 0, pQueueFamilyIndices: null,
    };
    var buffer: ptr VkBuffer = null;
    var r: c_int = 0;
    unsafe { r = vkCreateBuffer(app.device, ^create as ptr const void, null, out_buf); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    unsafe { buffer = *out_buf; }
    var req: VkMemoryRequirements = VkMemoryRequirements { size: 0, alignment: 0, memoryTypeBits: 0 };
    unsafe { vkGetBufferMemoryRequirements(app.device, buffer, ^req as ptr VkMemoryRequirements); }
    var props: [MEM_PROPS_BUF]u8;
    const mem_props: VkMemoryTypeProps = read_memory_props(app.physical, raw_ptr(props));
    const want: u32 = if host_visible { VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT } else { VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT };
    const idx: u32 = match find_memory_type(&mem_props, req.memoryTypeBits, want) {
        Ok(v) => { v }
        Err(e) => { return Err(e); }
    };
    var alloc: VkMemoryAllocateInfo = VkMemoryAllocateInfo {
        sType: VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, pNext: null, allocationSize: req.size, memoryTypeIndex: idx,
    };
    unsafe { r = vkAllocateMemory(app.device, ^alloc as ptr const void, null, out_mem); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    unsafe { r = vkBindBufferMemory(app.device, buffer, *out_mem, 0); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    return Ok();
}

fn return_ok(v: u32) -> u32 { return v; }

fn write_f32_array(app: ^App, mem: ptr VkDeviceMemory, data: []f32) -> Result(void, VkErr) {
    var p: ptr void = null;
    var r: c_int = 0;
    unsafe { r = vkMapMemory(app.device, mem, 0, data.len as u64 * 4, 0, ^p as ptr ptr void); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    unsafe {
        const pf: ptr f32 = p as ptr f32;
        var i: usize = 0;
        while i < data.len { pf[i] = data[i]; i = i + 1; }
        vkUnmapMemory(app.device, mem);
    }
    return Ok();
}

fn create_image(app: ^App, format: u32, usage: u32, out_image: ptr ptr VkImage, out_mem: ptr ptr VkDeviceMemory) -> Result(void, VkErr) {
    var create: VkImageCreateInfo = VkImageCreateInfo {
        sType: VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, pNext: null, flags: 0, imageType: VK_IMAGE_TYPE_2D,
        format: format, extent: VkExtent3D { width: app.width, height: app.height, depth: 1 },
        mipLevels: 1, arrayLayers: 1, samples: VK_SAMPLE_COUNT_1_BIT, tiling: VK_IMAGE_TILING_OPTIMAL,
        usage: usage, sharingMode: VK_SHARING_MODE_EXCLUSIVE, queueFamilyIndexCount: 0,
        pQueueFamilyIndices: null, initialLayout: VK_IMAGE_LAYOUT_UNDEFINED,
    };
    var image: ptr VkImage = null;
    var r: c_int = 0;
    unsafe { r = vkCreateImage(app.device, ^create as ptr const void, null, out_image); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    unsafe { image = *out_image; }
    var req: VkMemoryRequirements = VkMemoryRequirements { size: 0, alignment: 0, memoryTypeBits: 0 };
    unsafe { vkGetImageMemoryRequirements(app.device, image, ^req as ptr VkMemoryRequirements); }
    var props: [MEM_PROPS_BUF]u8;
    const mem_props: VkMemoryTypeProps = read_memory_props(app.physical, raw_ptr(props));
    const idx: u32 = match find_memory_type(&mem_props, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
        Ok(v) => { v }
        Err(e) => { return Err(e); }
    };
    var alloc: VkMemoryAllocateInfo = VkMemoryAllocateInfo {
        sType: VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, pNext: null, allocationSize: req.size, memoryTypeIndex: idx,
    };
    unsafe { r = vkAllocateMemory(app.device, ^alloc as ptr const void, null, out_mem); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    unsafe { r = vkBindImageMemory(app.device, image, *out_mem, 0); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    return Ok();
}

fn create_shader_module(app: ^App, path: str, out: ptr ptr VkShaderModule) -> Result(void, VkErr) {
    var bytes: vec.Vec(u8) = vec.Vec.new();
    match io.read_file_bytes(path) {
        Ok(v) => { bytes = v; }
        Err(e) => { return Err(VkErr { code: -4 }); }
    }
    const slice: []u8 = bytes.as_slice();
    var create: VkShaderModuleCreateInfo = VkShaderModuleCreateInfo {
        sType: VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, pNext: null, flags: 0,
        codeSize: slice.len, pCode: null,
    };
    var r: c_int = 0;
    unsafe {
        create.pCode = raw_ptr(slice) as ptr const u32;
        r = vkCreateShaderModule(app.device, ^create as ptr const void, null, out);
    }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    return Ok();
}

fn return_ok_vec(v: vec.Vec(u8)) -> vec.Vec(u8) { return v; }

fn write_u32_array(app: ^App, mem: ptr VkDeviceMemory, data: []u32) -> Result(void, VkErr) {
    var p: ptr void = null;
    var r: c_int = 0;
    unsafe { r = vkMapMemory(app.device, mem, 0, data.len as u64 * 4, 0, ^p as ptr ptr void); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    unsafe {
        const pu: ptr u32 = p as ptr u32;
        var i: usize = 0;
        while i < data.len { pu[i] = data[i]; i = i + 1; }
        vkUnmapMemory(app.device, mem);
    }
    return Ok();
}

fn make_cstr(s: str) -> Result(text.CString, VkErr) {
    match text.CString.from_str(s) {
        Ok(v) => { return Ok(v); }
        Err(e) => { return Err(VkErr { code: -3 }); }
    }
}

// ---------------------------------------------------------------------------
// Safe public API.
// ---------------------------------------------------------------------------

pub fn App.create(vert_path: str, frag_path: str, vertices: []f32, indices: []u32) -> Result(App, VkErr) {
    if vertices.len != 144 || indices.len != 36 { return Err(VkErr { code: -1 }); }
    var app: App = app_zero();
    app.width = 800;
    app.height = 600;

    var r: c_int = 0;
    unsafe { r = glfwInit(); }
    if r == 0 { return Err(VkErr { code: -1 }); }

    const title: text.CString = match make_cstr("SafeC 3D Box") {
        Ok(v) => { v }
        Err(e) => { return Err(e); }
    };
    // GLFW defaults to creating an OpenGL/EGL context; a Vulkan demo needs none,
    // and on Wayland with a broken EGL stack that context breaks the surface.
    unsafe {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        app.window = glfwCreateWindow(800, 600, title.as_ptr(), null, null);
    }
    if app.window == null { return Err(VkErr { code: -1 }); }

    var ext_count: u32 = 0;
    var exts: ptr ptr const c_char = null;
    unsafe { exts = glfwGetRequiredInstanceExtensions(^ext_count as ptr u32); }
    var app_info: VkApplicationInfo = VkApplicationInfo {
        sType: VK_STRUCTURE_TYPE_APPLICATION_INFO, pNext: null, pApplicationName: title.as_ptr(),
        applicationVersion: 1, pEngineName: null, engineVersion: 1, apiVersion: VK_API_VERSION_1_0,
    };
    var inst_create: VkInstanceCreateInfo = VkInstanceCreateInfo {
        sType: VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, pNext: null, flags: 0,
        pApplicationInfo: ^app_info as ptr const VkApplicationInfo,
        enabledLayerCount: 0, ppEnabledLayerNames: null,
        enabledExtensionCount: ext_count, ppEnabledExtensionNames: null,
    };
    unsafe {
        inst_create.ppEnabledExtensionNames = exts as ptr ptr const u8;
        r = vkCreateInstance(^inst_create as ptr const void, null, ^app.instance as ptr ptr VkInstance);
    }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    unsafe { r = glfwCreateWindowSurface(app.instance, app.window, null, ^app.surface as ptr ptr VkSurfaceKHR); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var phys_count: u32 = 0;
    var phys_list: [4]ptr void;
    unsafe {
        r = vkEnumeratePhysicalDevices(app.instance, ^phys_count as ptr u32, null);
        if vk_ok(r) { r = vkEnumeratePhysicalDevices(app.instance, ^phys_count as ptr u32, raw_ptr(phys_list) as ptr ptr VkPhysicalDevice); }
    }
    if !vk_ok(r) || phys_count == 0 { return Err(VkErr { code: r }); }
    unsafe { app.physical = phys_list[0] as ptr VkPhysicalDevice; }

    // Pick the first queue family with graphics + present support.
    var fam_count: u32 = 0;
    var fam_buf: [8 * 28]u8;
    var found_family: bool = false;
    unsafe {
        vkGetPhysicalDeviceQueueFamilyProperties(app.physical, ^fam_count as ptr u32, null);
        if fam_count > 8 { fam_count = 8; }
        if fam_count > 0 {
            vkGetPhysicalDeviceQueueFamilyProperties(app.physical, ^fam_count as ptr u32, raw_ptr(fam_buf) as ptr void);
        }
        var fam: u32 = 0;
        while fam < fam_count {
            const base: usize = (fam as usize) * 28;
            const flags: u32 = *(raw_ptr(fam_buf) as ptr u32 + (base / 4));
            const count: u32 = *(raw_ptr(fam_buf) as ptr u32 + (base / 4 + 1));
            if (flags & VK_QUEUE_GRAPHICS_BIT) != 0 && count > 0 {
                var supported: u32 = 0;
                r = vkGetPhysicalDeviceSurfaceSupportKHR(app.physical, fam, app.surface, ^supported as ptr u32);
                if vk_ok(r) && supported != 0 { app.queue_family = fam; found_family = true; break; }
            }
            fam = fam + 1;
        }
    }
    if !found_family { return Err(VkErr { code: -2 }); }

    var priority: [1]f32 = [1.0];
    var queue_create: VkDeviceQueueCreateInfo = VkDeviceQueueCreateInfo {
        sType: VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, pNext: null, flags: 0,
        queueFamilyIndex: app.queue_family, queueCount: 1, pQueuePriorities: raw_ptr(priority),
    };
    var features: [64]u8;
    var dev_create: VkDeviceCreateInfo = VkDeviceCreateInfo {
        sType: VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, pNext: null, flags: 0,
        queueCreateInfoCount: 1, pQueueCreateInfos: ^queue_create as ptr const VkDeviceQueueCreateInfo,
        enabledLayerCount: 0, ppEnabledLayerNames: null,
        enabledExtensionCount: 1, ppEnabledExtensionNames: null, pEnabledFeatures: null,
    };
    const ext_name: text.CString = match make_cstr("VK_KHR_swapchain") {
        Ok(v) => { v }
        Err(e) => { return Err(e); }
    };
    var ext_arr: [1]ptr const c_char = [ext_name.as_ptr()];
    unsafe {
        dev_create.ppEnabledExtensionNames = raw_ptr(ext_arr) as ptr ptr const u8;
        r = vkCreateDevice(app.physical, ^dev_create as ptr const void, null, ^app.device as ptr ptr VkDevice);
    }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    unsafe { vkGetDeviceQueue(app.device, app.queue_family, 0, ^app.queue as ptr ptr VkQueue); }

    var caps: VkSurfaceCapabilitiesKHR = VkSurfaceCapabilitiesKHR {
        minImageCount: 0, maxImageCount: 0,
        currentExtent: VkExtent2D { width: 800, height: 600 },
        minImageExtent: VkExtent2D { width: 0, height: 0 },
        maxImageExtent: VkExtent2D { width: 0, height: 0 },
        maxImageArrayLayers: 0, supportedTransforms: 0, currentTransform: 0,
        supportedCompositeAlpha: 0, supportedUsageFlags: 0,
    };
    unsafe { r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(app.physical, app.surface, ^caps as ptr void); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    if caps.currentExtent.width == 0xFFFFFFFF {
        app.width = 800;
        app.height = 600;
        if app.width < caps.minImageExtent.width { app.width = caps.minImageExtent.width; }
        if app.width > caps.maxImageExtent.width { app.width = caps.maxImageExtent.width; }
        if app.height < caps.minImageExtent.height { app.height = caps.minImageExtent.height; }
        if app.height > caps.maxImageExtent.height { app.height = caps.maxImageExtent.height; }
    } else {
        app.width = caps.currentExtent.width;
        app.height = caps.currentExtent.height;
    }
    var image_count: u32 = caps.minImageCount + 1;
    if caps.maxImageCount > 0 && image_count > caps.maxImageCount { image_count = caps.maxImageCount; }
    if image_count > VK_MAX_SWAPCHAIN_IMAGES as u32 { image_count = VK_MAX_SWAPCHAIN_IMAGES as u32; }
    unsafe { glfwPollEvents(); glfwPollEvents(); }
    var swap_create: VkSwapchainCreateInfoKHR = VkSwapchainCreateInfoKHR {
        sType: VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, pNext: null, flags: 0,
        surface: app.surface, minImageCount: image_count,
        imageFormat: VK_FORMAT_B8G8R8A8_SRGB, imageColorSpace: VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        imageExtent: VkExtent2D { width: app.width, height: app.height }, imageArrayLayers: 1,
        imageUsage: VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, imageSharingMode: VK_SHARING_MODE_EXCLUSIVE,
        queueFamilyIndexCount: 0, pQueueFamilyIndices: null,
        preTransform: VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR, compositeAlpha: VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        presentMode: 0, clipped: 1, oldSwapchain: null,
    };
    unsafe { r = vkCreateSwapchainKHR(app.device, ^swap_create as ptr const void, null, ^app.swapchain as ptr ptr VkSwapchainKHR); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    var got: u32 = 0;
    unsafe {
        r = vkGetSwapchainImagesKHR(app.device, app.swapchain, ^got as ptr u32, null);
        if vk_ok(r) { r = vkGetSwapchainImagesKHR(app.device, app.swapchain, ^got as ptr u32, raw_ptr(app.images) as ptr ptr VkImage); }
    }
    if !vk_ok(r) || got == 0 { return Err(VkErr { code: r }); }
    app.image_count = got;

    var i: u32 = 0;
    while i < app.image_count {
        var img: ptr VkImage = null;
        unsafe { img = app.images[i] as ptr VkImage; }
        var view_create: VkImageViewCreateInfo = VkImageViewCreateInfo {
            sType: VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, pNext: null, flags: 0, image: img,
            viewType: VK_IMAGE_VIEW_TYPE_2D, format: VK_FORMAT_B8G8R8A8_SRGB,
            components: VkComponentMapping { r: 0, g: 0, b: 0, a: 0 },
            subresourceRange: VkImageSubresourceRange { aspectMask: VK_IMAGE_ASPECT_COLOR_BIT, baseMipLevel: 0, levelCount: 1, baseArrayLayer: 0, layerCount: 1 },
        };
        unsafe { r = vkCreateImageView(app.device, ^view_create as ptr const void, null, ^app.image_views[i] as ptr ptr VkImageView); }
        if !vk_ok(r) { return Err(VkErr { code: r }); }
        i = i + 1;
    }

    var depth_image: ptr VkImage = null;
    var depth_memory: ptr VkDeviceMemory = null;
    match create_image(^app, VK_FORMAT_D16_UNORM, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, ^depth_image as ptr ptr VkImage, ^depth_memory as ptr ptr VkDeviceMemory) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    app.depth_image = depth_image;
    app.depth_memory = depth_memory;
    var depth_view_create: VkImageViewCreateInfo = VkImageViewCreateInfo {
        sType: VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, pNext: null, flags: 0, image: app.depth_image,
        viewType: VK_IMAGE_VIEW_TYPE_2D, format: VK_FORMAT_D16_UNORM,
        components: VkComponentMapping { r: 0, g: 0, b: 0, a: 0 },
        subresourceRange: VkImageSubresourceRange { aspectMask: VK_IMAGE_ASPECT_DEPTH_BIT, baseMipLevel: 0, levelCount: 1, baseArrayLayer: 0, layerCount: 1 },
    };
    unsafe { r = vkCreateImageView(app.device, ^depth_view_create as ptr const void, null, ^app.depth_view as ptr ptr VkImageView); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var vb: ptr VkBuffer = null;
    var vmem0: ptr VkDeviceMemory = null;
    match create_buffer(^app, vertices.len as u64 * 4, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true, ^vb as ptr ptr VkBuffer, ^vmem0 as ptr ptr VkDeviceMemory) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    app.vertex_buffer = vb;
    app.vertex_memory = vmem0;
    const vmem: ptr VkDeviceMemory = app.vertex_memory;
    match write_f32_array(^app, vmem, vertices) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }

    var ib: ptr VkBuffer = null;
    var imem0: ptr VkDeviceMemory = null;
    match create_buffer(^app, indices.len as u64 * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true, ^ib as ptr ptr VkBuffer, ^imem0 as ptr ptr VkDeviceMemory) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    app.index_buffer = ib;
    app.index_memory = imem0;
    const imem: ptr VkDeviceMemory = app.index_memory;
    match write_u32_array(^app, imem, indices) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }

    var ub: ptr VkBuffer = null;
    var umem: ptr VkDeviceMemory = null;
    match create_buffer(^app, 256, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true, ^ub as ptr ptr VkBuffer, ^umem as ptr ptr VkDeviceMemory) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    app.uniform_buffer = ub;
    app.uniform_memory = umem;

    var vm: ptr VkShaderModule = null;
    match create_shader_module(^app, vert_path, ^vm as ptr ptr VkShaderModule) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    app.vert_module = vm;
    var fm: ptr VkShaderModule = null;
    match create_shader_module(^app, frag_path, ^fm as ptr ptr VkShaderModule) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    app.frag_module = fm;

    var binding: VkDescriptorSetLayoutBinding = VkDescriptorSetLayoutBinding {
        binding: 0, descriptorType: VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, descriptorCount: 1,
        stageFlags: VK_SHADER_STAGE_VERTEX_BIT, pImmutableSamplers: null,
    };
    var layout_create: VkDescriptorSetLayoutCreateInfo = VkDescriptorSetLayoutCreateInfo {
        sType: VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, pNext: null, flags: 0,
        bindingCount: 1, pBindings: ^binding as ptr const VkDescriptorSetLayoutBinding,
    };
    unsafe { r = vkCreateDescriptorSetLayout(app.device, ^layout_create as ptr const void, null, ^app.descriptor_layout as ptr ptr VkDescriptorSetLayout); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var pool_size: VkDescriptorPoolSize = VkDescriptorPoolSize { dtype: VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, descriptorCount: 1 };
    var pool_create: VkDescriptorPoolCreateInfo = VkDescriptorPoolCreateInfo {
        sType: VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, pNext: null, flags: 0,
        maxSets: 1, poolSizeCount: 1, pPoolSizes: ^pool_size as ptr const VkDescriptorPoolSize,
    };
    unsafe { r = vkCreateDescriptorPool(app.device, ^pool_create as ptr const void, null, ^app.descriptor_pool as ptr ptr VkDescriptorPool); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var set_layouts: [1]ptr void;
    unsafe { set_layouts[0] = app.descriptor_layout as ptr void; }
    var set_layouts_p: ptr const ptr VkDescriptorSetLayout;
    unsafe { set_layouts_p = raw_ptr(set_layouts) as ptr const ptr VkDescriptorSetLayout; }
    var set_alloc: VkDescriptorSetAllocateInfo = VkDescriptorSetAllocateInfo {
        sType: VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, pNext: null,
        descriptorPool: app.descriptor_pool, descriptorSetCount: 1, pSetLayouts: set_layouts_p,
    };
    unsafe { r = vkAllocateDescriptorSets(app.device, ^set_alloc as ptr const void, ^app.descriptor_set as ptr ptr VkDescriptorSet); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var buf_info: VkDescriptorBufferInfo = VkDescriptorBufferInfo { buffer: app.uniform_buffer, offset: 0, range: 256 };
    var write: VkWriteDescriptorSet = VkWriteDescriptorSet {
        sType: VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, pNext: null, dstSet: app.descriptor_set,
        dstBinding: 0, dstArrayElement: 0, descriptorCount: 1,
        descriptorType: VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, pBufferInfo: ^buf_info as ptr const VkDescriptorBufferInfo,
        pImageInfo: null, pTexelBufferView: null,
    };
    unsafe { vkUpdateDescriptorSets(app.device, 1, ^write as ptr const void, 0, null); }

    var pl_layouts: [1]ptr void;
    unsafe { pl_layouts[0] = app.descriptor_layout as ptr void; }
    var pl_layouts_p: ptr const ptr VkDescriptorSetLayout;
    unsafe { pl_layouts_p = raw_ptr(pl_layouts) as ptr const ptr VkDescriptorSetLayout; }
    var pl_create: VkPipelineLayoutCreateInfo = VkPipelineLayoutCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, pNext: null, flags: 0,
        setLayoutCount: 1, pSetLayouts: pl_layouts_p, pushConstantRangeCount: 0, pPushConstantRanges: null,
    };
    unsafe { r = vkCreatePipelineLayout(app.device, ^pl_create as ptr const void, null, ^app.pipeline_layout as ptr ptr VkPipelineLayout); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var attachments: [2]VkAttachmentDescription = [
        VkAttachmentDescription { flags: 0, format: VK_FORMAT_B8G8R8A8_SRGB, samples: VK_SAMPLE_COUNT_1_BIT, loadOp: VK_ATTACHMENT_LOAD_OP_CLEAR, storeOp: VK_ATTACHMENT_STORE_OP_STORE, stencilLoadOp: VK_ATTACHMENT_LOAD_OP_DONT_CARE, stencilStoreOp: VK_ATTACHMENT_STORE_OP_DONT_CARE, initialLayout: VK_IMAGE_LAYOUT_UNDEFINED, finalLayout: VK_IMAGE_LAYOUT_PRESENT_SRC_KHR },
        VkAttachmentDescription { flags: 0, format: VK_FORMAT_D16_UNORM, samples: VK_SAMPLE_COUNT_1_BIT, loadOp: VK_ATTACHMENT_LOAD_OP_CLEAR, storeOp: VK_ATTACHMENT_STORE_OP_DONT_CARE, stencilLoadOp: VK_ATTACHMENT_LOAD_OP_DONT_CARE, stencilStoreOp: VK_ATTACHMENT_STORE_OP_DONT_CARE, initialLayout: VK_IMAGE_LAYOUT_UNDEFINED, finalLayout: VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL },
    ];
    var color_ref: VkAttachmentReference = VkAttachmentReference { attachment: 0, layout: VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    var depth_ref: VkAttachmentReference = VkAttachmentReference { attachment: 1, layout: VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    var subpass: VkSubpassDescription = VkSubpassDescription {
        flags: 0, pipelineBindPoint: VK_PIPELINE_BIND_POINT_GRAPHICS, inputAttachmentCount: 0, pInputAttachments: null,
        colorAttachmentCount: 1, pColorAttachments: ^color_ref as ptr const VkAttachmentReference, pResolveAttachments: null,
        depthStencilAttachment: ^depth_ref as ptr const VkAttachmentReference, preserveAttachmentCount: 0, pPreserveAttachments: null,
    };
    var rp_create: VkRenderPassCreateInfo = VkRenderPassCreateInfo {
        sType: VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, pNext: null, flags: 0,
        attachmentCount: 2, pAttachments: raw_ptr(attachments), subpassCount: 1, pSubpasses: ^subpass as ptr const VkSubpassDescription,
        dependencyCount: 0, pDependencies: null,
    };
    unsafe { r = vkCreateRenderPass(app.device, ^rp_create as ptr const void, null, ^app.render_pass as ptr ptr VkRenderPass); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var main_name: text.CString = match make_cstr("main") {
        Ok(v) => { v }
        Err(e) => { return Err(e); }
    };
    var stages: [2]VkPipelineShaderStageCreateInfo = [
        VkPipelineShaderStageCreateInfo { sType: VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, pNext: null, flags: 0, stage: VK_SHADER_STAGE_VERTEX_BIT, module: app.vert_module, pName: main_name.as_ptr(), pSpecializationInfo: null },
        VkPipelineShaderStageCreateInfo { sType: VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, pNext: null, flags: 0, stage: VK_SHADER_STAGE_FRAGMENT_BIT, module: app.frag_module, pName: main_name.as_ptr(), pSpecializationInfo: null },
    ];
    var vb_desc: VkVertexInputBindingDescription = VkVertexInputBindingDescription { binding: 0, stride: 24, inputRate: VK_VERTEX_INPUT_RATE_VERTEX };
    var va_desc: [2]VkVertexInputAttributeDescription = [
        VkVertexInputAttributeDescription { location: 0, binding: 0, format: VK_FORMAT_R32G32B32_SFLOAT, offset: 0 },
        VkVertexInputAttributeDescription { location: 1, binding: 0, format: VK_FORMAT_R32G32B32_SFLOAT, offset: 12 },
    ];
    var vi_state: VkPipelineVertexInputStateCreateInfo = VkPipelineVertexInputStateCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, pNext: null, flags: 0,
        vertexBindingDescriptionCount: 1, pVertexBindingDescriptions: ^vb_desc as ptr const VkVertexInputBindingDescription,
        vertexAttributeDescriptionCount: 2, pVertexAttributeDescriptions: raw_ptr(va_desc),
    };
    var ia_state: VkPipelineInputAssemblyStateCreateInfo = VkPipelineInputAssemblyStateCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, pNext: null, flags: 0,
        topology: VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, primitiveRestartEnable: 0,
    };
    var viewport: VkViewport = VkViewport { x: 0.0, y: 0.0, width: app.width as f32, height: app.height as f32, minDepth: 0.0, maxDepth: 1.0 };
    var scissor: VkRect2D = VkRect2D { offset: VkOffset2D { x: 0, y: 0 }, extent: VkExtent2D { width: app.width, height: app.height } };
    var vp_state: VkPipelineViewportStateCreateInfo = VkPipelineViewportStateCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, pNext: null, flags: 0,
        viewportCount: 1, pViewports: ^viewport as ptr const VkViewport,
        scissorCount: 1, pScissors: ^scissor as ptr const VkRect2D,
    };
    var raster: VkPipelineRasterizationStateCreateInfo = VkPipelineRasterizationStateCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, pNext: null, flags: 0,
        depthClampEnable: 0, rasterizerDiscardEnable: 0, polygonMode: VK_POLYGON_MODE_FILL,
        cullMode: VK_CULL_MODE_NONE, frontFace: VK_FRONT_FACE_COUNTER_CLOCKWISE,
        depthBiasEnable: 0, depthBiasConstantFactor: 0.0, depthBiasClamp: 0.0, depthBiasSlopeFactor: 0.0, lineWidth: 1.0,
    };
    var ms_state: VkPipelineMultisampleStateCreateInfo = VkPipelineMultisampleStateCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, pNext: null, flags: 0,
        rasterizationSamples: VK_SAMPLE_COUNT_1_BIT, sampleShadingEnable: 0, minSampleShading: 0.0,
        sampleMask: null, alphaToCoverageEnable: 0, alphaToOneEnable: 0,
    };
    var blend_attach: VkPipelineColorBlendAttachmentState = VkPipelineColorBlendAttachmentState {
        blendEnable: 0, srcColorBlendFactor: 0, dstColorBlendFactor: 0, colorBlendOp: 0,
        srcAlphaBlendFactor: 0, dstAlphaBlendFactor: 0, alphaBlendOp: 0, colorWriteMask: 15,
    };
    var blend_state: VkPipelineColorBlendStateCreateInfo = VkPipelineColorBlendStateCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, pNext: null, flags: 0,
        logicOpEnable: 0, logicOp: 0, attachmentCount: 1, pAttachments: ^blend_attach as ptr const VkPipelineColorBlendAttachmentState,
        blendConstants: [1.0, 1.0, 1.0, 1.0],
    };
    var stencil_zero: VkStencilOpState = VkStencilOpState { failOp: 0, passOp: 0, depthFailOp: 0, compareOp: 0, compareMask: 0, writeMask: 0, reference: 0 };
    var ds_state: VkPipelineDepthStencilStateCreateInfo = VkPipelineDepthStencilStateCreateInfo {
        sType: VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, pNext: null, flags: 0,
        depthTestEnable: 1, depthWriteEnable: 1, depthCompareOp: VK_COMPARE_OP_LESS,
        depthBoundsTestEnable: 0, stencilTestEnable: 0, front: stencil_zero, back: stencil_zero,
        minDepthBounds: 0.0, maxDepthBounds: 1.0,
    };
    var stages_p: ptr const VkPipelineShaderStageCreateInfo;
    unsafe { stages_p = raw_ptr(stages) as ptr const VkPipelineShaderStageCreateInfo; }
    var pipe_create: VkGraphicsPipelineCreateInfo = VkGraphicsPipelineCreateInfo {
        sType: VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, pNext: null, flags: 0,
        stageCount: 2, pStages: stages_p,
        pVertexInputState: ^vi_state as ptr const VkPipelineVertexInputStateCreateInfo,
        pInputAssemblyState: ^ia_state as ptr const VkPipelineInputAssemblyStateCreateInfo,
        pTessellationState: null, pViewportState: ^vp_state as ptr const VkPipelineViewportStateCreateInfo,
        pRasterizationState: ^raster as ptr const VkPipelineRasterizationStateCreateInfo,
        pMultisampleState: ^ms_state as ptr const VkPipelineMultisampleStateCreateInfo,
        pDepthStencilState: ^ds_state as ptr const VkPipelineDepthStencilStateCreateInfo,
        pColorBlendState: ^blend_state as ptr const VkPipelineColorBlendStateCreateInfo,
        pDynamicState: null, layout: app.pipeline_layout, renderPass: app.render_pass,
        subpass: 0, basePipelineHandle: null, basePipelineIndex: -1,
    };
    unsafe { r = vkCreateGraphicsPipelines(app.device, null, 1, ^pipe_create as ptr const void, null, ^app.pipeline as ptr ptr VkPipeline); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var i2: u32 = 0;
    while i2 < app.image_count {
        var iv: ptr VkImageView = null;
        unsafe { iv = app.image_views[i2 as usize] as ptr VkImageView; }
        var fb_attach: [2]ptr void;
        unsafe { fb_attach[0] = iv as ptr void; fb_attach[1] = app.depth_view as ptr void; }
        var fb_attach_p: ptr const ptr VkImageView;
        unsafe { fb_attach_p = raw_ptr(fb_attach) as ptr const ptr VkImageView; }
        var fb_create: VkFramebufferCreateInfo = VkFramebufferCreateInfo {
            sType: VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, pNext: null, flags: 0, renderPass: app.render_pass,
            attachmentCount: 2, pAttachments: fb_attach_p,
            width: app.width, height: app.height, layers: 1,
        };
        unsafe { r = vkCreateFramebuffer(app.device, ^fb_create as ptr const void, null, ^app.framebuffers[i2] as ptr ptr VkFramebuffer); }
        if !vk_ok(r) { return Err(VkErr { code: r }); }
        i2 = i2 + 1;
    }

    var cmd_pool_create: VkCommandPoolCreateInfo = VkCommandPoolCreateInfo {
        sType: VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, pNext: null, flags: 2, queueFamilyIndex: app.queue_family,
    };
    unsafe { r = vkCreateCommandPool(app.device, ^cmd_pool_create as ptr const void, null, ^app.command_pool as ptr ptr VkCommandPool); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    var cb_alloc: VkCommandBufferAllocateInfo = VkCommandBufferAllocateInfo {
        sType: VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, pNext: null, commandPool: app.command_pool,
        level: 0, commandBufferCount: 1,
    };
    unsafe { r = vkAllocateCommandBuffers(app.device, ^cb_alloc as ptr const void, ^app.command_buffer as ptr ptr VkCommandBuffer); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var sem_create: VkSemaphoreCreateInfo = VkSemaphoreCreateInfo { sType: VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, pNext: null, flags: 0 };
    unsafe {
        r = vkCreateSemaphore(app.device, ^sem_create as ptr const void, null, ^app.image_available as ptr ptr VkSemaphore);
        if vk_ok(r) { r = vkCreateSemaphore(app.device, ^sem_create as ptr const void, null, ^app.render_finished as ptr ptr VkSemaphore); }
    }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    return Ok(app);
}

fn return_ok_cstr(v: text.CString) -> text.CString { return v; }

pub fn App.should_close(self: &App) -> bool {
    var r: c_int = 0;
    unsafe { r = glfwWindowShouldClose(self.window); }
    return r != 0;
}

pub fn poll_events() -> void {
    unsafe { glfwPollEvents(); }
}

pub fn App.frame(self: ^App, mvp: [16]f32) -> Result(void, VkErr) {
    // Single command buffer, uniform buffer and semaphore set: wait for the
    // previous frame before rewriting the UBO or acquiring the next image.
    var r: c_int = 0;
    unsafe { r = vkQueueWaitIdle(self.queue); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }
    match write_f32_array(self, self.uniform_memory, mvp[0..16]) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    var image_index: u32 = 0;
    unsafe { r = vkAcquireNextImageKHR(self.device, self.swapchain, u64.max_value(), self.image_available, null, ^image_index as ptr u32); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var begin: VkCommandBufferBeginInfo = VkCommandBufferBeginInfo {
        sType: VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, pNext: null, flags: 0, pInheritanceInfo: null,
    };
    unsafe { r = vkBeginCommandBuffer(self.command_buffer, ^begin as ptr const void); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var barrier: VkImageMemoryBarrier = VkImageMemoryBarrier {
        sType: VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, pNext: null, srcAccessMask: 0,
        dstAccessMask: VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        oldLayout: VK_IMAGE_LAYOUT_UNDEFINED, newLayout: VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        srcQueueFamilyIndex: 0xFFFFFFFF, dstQueueFamilyIndex: 0xFFFFFFFF,
        image: self.depth_image,
        subresourceRange: VkImageSubresourceRange { aspectMask: VK_IMAGE_ASPECT_DEPTH_BIT, baseMipLevel: 0, levelCount: 1, baseArrayLayer: 0, layerCount: 1 },
    };
    unsafe {
        vkCmdPipelineBarrier(self.command_buffer, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, null, 0, null, 1, ^barrier as ptr const void);
    }

    var clear: [2]VkClearValue = [
        VkClearValue { color: [0.1, 0.1, 0.2, 1.0] },
        VkClearValue { color: [1.0, 0.0, 0.0, 0.0] },
    ];
    var fb: ptr VkFramebuffer = null;
    unsafe { fb = self.framebuffers[image_index as usize] as ptr VkFramebuffer; }
    var rp_begin: VkRenderPassBeginInfo = VkRenderPassBeginInfo {
        sType: VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, pNext: null, renderPass: self.render_pass,
        framebuffer: fb,
        renderArea: VkRect2D { offset: VkOffset2D { x: 0, y: 0 }, extent: VkExtent2D { width: self.width, height: self.height } },
        clearValueCount: 2, pClearValues: raw_ptr(clear),
    };
    unsafe {
        vkCmdBeginRenderPass(self.command_buffer, ^rp_begin as ptr const void, 0);
        vkCmdBindPipeline(self.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, self.pipeline);
        var vbs: [1]ptr void;
        unsafe { vbs[0] = self.vertex_buffer as ptr void; }
        var vbo: [1]u64 = [0];
        vkCmdBindVertexBuffers(self.command_buffer, 0, 1, raw_ptr(vbs) as ptr const ptr VkBuffer, raw_ptr(vbo));
        vkCmdBindIndexBuffer(self.command_buffer, self.index_buffer, 0, VK_INDEX_TYPE_UINT32);
        var sets: [1]ptr void;
        unsafe { sets[0] = self.descriptor_set as ptr void; }
        vkCmdBindDescriptorSets(self.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, self.pipeline_layout, 0, 1, raw_ptr(sets) as ptr const ptr VkDescriptorSet, null);
        vkCmdDrawIndexed(self.command_buffer, 36, 1, 0, 0, 0);
        vkCmdEndRenderPass(self.command_buffer);
        r = vkEndCommandBuffer(self.command_buffer);
    }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var wait_sems: [1]ptr void;
    unsafe { wait_sems[0] = self.image_available as ptr void; }
    var wait_stage: [1]u32 = [VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT];
    var cbs: [1]ptr void;
    unsafe { cbs[0] = self.command_buffer as ptr void; }
    var signal_sems: [1]ptr void;
    unsafe { signal_sems[0] = self.render_finished as ptr void; }
    var ws_p: ptr const ptr VkSemaphore;
    var cbs_p: ptr const ptr VkCommandBuffer;
    var ss_p: ptr const ptr VkSemaphore;
    unsafe {
        ws_p = raw_ptr(wait_sems) as ptr const ptr VkSemaphore;
        cbs_p = raw_ptr(cbs) as ptr const ptr VkCommandBuffer;
        ss_p = raw_ptr(signal_sems) as ptr const ptr VkSemaphore;
    }
    var submit: VkSubmitInfo = VkSubmitInfo {
        sType: VK_STRUCTURE_TYPE_SUBMIT_INFO, pNext: null,
        waitSemaphoreCount: 1, pWaitSemaphores: ws_p, pWaitDstStageMask: raw_ptr(wait_stage),
        commandBufferCount: 1, pCommandBuffers: cbs_p,
        signalSemaphoreCount: 1, pSignalSemaphores: ss_p,
    };
    unsafe { r = vkQueueSubmit(self.queue, 1, ^submit as ptr const void, null); }
    if !vk_ok(r) { return Err(VkErr { code: r }); }

    var present_sems: [1]ptr void;
    unsafe { present_sems[0] = self.render_finished as ptr void; }
    var swapchains: [1]ptr void;
    unsafe { swapchains[0] = self.swapchain as ptr void; }
    var present_indices: [1]u32 = [image_index];
    var ps_p: ptr const ptr VkSemaphore;
    var sw_p: ptr const ptr VkSwapchainKHR;
    unsafe {
        ps_p = raw_ptr(present_sems) as ptr const ptr VkSemaphore;
        sw_p = raw_ptr(swapchains) as ptr const ptr VkSwapchainKHR;
    }
    var present: VkPresentInfoKHR = VkPresentInfoKHR {
        sType: VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, pNext: null,
        waitSemaphoreCount: 1, pWaitSemaphores: ps_p,
        swapchainCount: 1, pSwapchains: sw_p,
        pImageIndices: raw_ptr(present_indices), pResults: null,
    };
    unsafe { r = vkQueuePresentKHR(self.queue, ^present as ptr const void); }
    if !vk_ok(r) && r != 1000001001 { return Err(VkErr { code: r }); }
    return Ok();
}

pub fn app_drop(self: ^App) -> void {
    unsafe {
        if self.command_buffer != null { vkFreeCommandBuffers(self.device, self.command_pool, 1, ^self.command_buffer as ptr const ptr VkCommandBuffer); }
        if self.command_pool != null { vkDestroyCommandPool(self.device, self.command_pool, null); }
        if self.pipeline != null { vkDestroyPipeline(self.device, self.pipeline, null); }
        if self.render_pass != null { vkDestroyRenderPass(self.device, self.render_pass, null); }
        if self.pipeline_layout != null { vkDestroyPipelineLayout(self.device, self.pipeline_layout, null); }
        if self.descriptor_pool != null { vkDestroyDescriptorPool(self.device, self.descriptor_pool, null); }
        if self.descriptor_layout != null { vkDestroyDescriptorSetLayout(self.device, self.descriptor_layout, null); }
        if self.frag_module != null { vkDestroyShaderModule(self.device, self.frag_module, null); }
        if self.vert_module != null { vkDestroyShaderModule(self.device, self.vert_module, null); }
        if self.uniform_buffer != null { vkDestroyBuffer(self.device, self.uniform_buffer, null); }
        if self.uniform_memory != null { vkFreeMemory(self.device, self.uniform_memory, null); }
        if self.index_buffer != null { vkDestroyBuffer(self.device, self.index_buffer, null); }
        if self.index_memory != null { vkFreeMemory(self.device, self.index_memory, null); }
        if self.vertex_buffer != null { vkDestroyBuffer(self.device, self.vertex_buffer, null); }
        if self.vertex_memory != null { vkFreeMemory(self.device, self.vertex_memory, null); }
        if self.depth_view != null { vkDestroyImageView(self.device, self.depth_view, null); }
        if self.depth_image != null { vkDestroyImage(self.device, self.depth_image, null); }
        if self.depth_memory != null { vkFreeMemory(self.device, self.depth_memory, null); }
        var i: u32 = 0;
        while i < self.image_count {
            if self.framebuffers[i as usize] != null { vkDestroyFramebuffer(self.device, self.framebuffers[i as usize] as ptr VkFramebuffer, null); }
            if self.image_views[i as usize] != null { vkDestroyImageView(self.device, self.image_views[i as usize] as ptr VkImageView, null); }
            i = i + 1;
        }
        if self.swapchain != null { vkDestroySwapchainKHR(self.device, self.swapchain, null); }
        if self.image_available != null { vkDestroySemaphore(self.device, self.image_available, null); }
        if self.render_finished != null { vkDestroySemaphore(self.device, self.render_finished, null); }
        if self.device != null { vkDestroyDevice(self.device, null); }
        if self.surface != null { vkDestroySurfaceKHR(self.instance, self.surface, null); }
        if self.instance != null { vkDestroyInstance(self.instance, null); }
        if self.window != null { glfwDestroyWindow(self.window); }
        glfwTerminate();
    }
}

satisfy Drop(App) { const drop = app_drop; }
