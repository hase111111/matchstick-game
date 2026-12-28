//! @file vulkan_presenter.cpp
//! @copyright 2026 Taisei Hasegawa

#include "vulkan_presenter.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>

namespace sunny {
namespace {

constexpr uint64_t wait_forever = std::numeric_limits<uint64_t>::max();
constexpr VkImageUsageFlags kMultisampleUsage =
    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;

bool check(VkResult result, const char* operation) {
  if (result == VK_SUCCESS) {
    return true;
  }
  std::fprintf(stderr, "%s failed (%d).\n", operation, result);
  return false;
}

bool supports_swapchain(VkPhysicalDevice device) {
  uint32_t count = 0;
  if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr) != VK_SUCCESS) {
    return false;
  }
  std::vector<VkExtensionProperties> extensions(count);
  if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, extensions.data()) != VK_SUCCESS) {
    return false;
  }
  return std::any_of(extensions.begin(), extensions.end(), [](const auto& extension) {
    return std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0;
  });
}

}  // namespace

VulkanPresenter::~VulkanPresenter() {
  if (device_) {
    vkDeviceWaitIdle(device_);
    destroy_swapchain();
    sprites_.Shutdown();
    vkDestroyFence(device_, submitted_, nullptr);
    vkDestroySemaphore(device_, acquired_, nullptr);
    vkDestroyCommandPool(device_, pool_, nullptr);
    vkDestroyDevice(device_, nullptr);
  }
}

bool VulkanPresenter::Initialize() {
  uint32_t count = 0;
  if (!check(vkEnumeratePhysicalDevices(surface_.instance(), &count, nullptr), "Enumerating GPUs")) {
    return false;
  }
  std::vector<VkPhysicalDevice> devices(count);
  if (!check(vkEnumeratePhysicalDevices(surface_.instance(), &count, devices.data()), "Reading GPUs")) {
    return false;
  }
  for (VkPhysicalDevice candidate : devices) {
    if (!supports_swapchain(candidate)) {
      continue;
    }
    uint32_t families_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families_count, nullptr);
    std::vector<VkQueueFamilyProperties> families(families_count);
    vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families_count, families.data());
    for (uint32_t index = 0; index < families_count; ++index) {
      VkBool32 can_present = VK_FALSE;
      if ((families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
        vkGetPhysicalDeviceSurfaceSupportKHR(candidate, index, surface_.handle(), &can_present) == VK_SUCCESS &&
        can_present) {
        physical_device_ = candidate;
        queue_family_ = index;
        break;
      }
    }
    if (physical_device_) {
      break;
    }
  }
  if (!physical_device_) {
    std::fputs("No Vulkan GPU has a shared graphics and presentation queue.\n", stderr);
    return false;
  }

  const float priority = 1.0f;
  VkDeviceQueueCreateInfo queue_info{};
  queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  queue_info.queueFamilyIndex = queue_family_;
  queue_info.queueCount = 1;
  queue_info.pQueuePriorities = &priority;
  const char* extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
  VkDeviceCreateInfo device_info{};
  device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  device_info.queueCreateInfoCount = 1;
  device_info.pQueueCreateInfos = &queue_info;
  device_info.enabledExtensionCount = 1;
  device_info.ppEnabledExtensionNames = &extension;
  if (!check(vkCreateDevice(physical_device_, &device_info, nullptr, &device_), "Creating Vulkan device")) {
    return false;
  }
  vkGetDeviceQueue(device_, queue_family_, 0, &queue_);

  VkCommandPoolCreateInfo pool_info{};
  pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  pool_info.queueFamilyIndex = queue_family_;
  if (!check(vkCreateCommandPool(device_, &pool_info, nullptr, &pool_), "Creating command pool")) {
    return false;
  }
  VkCommandBufferAllocateInfo command_info{};
  command_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  command_info.commandPool = pool_;
  command_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  command_info.commandBufferCount = 1;
  VkSemaphoreCreateInfo semaphore_info{};
  semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  VkFenceCreateInfo fence_info{};
  fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;
  return check(vkAllocateCommandBuffers(device_, &command_info, &commands_), "Allocating command buffer") &&
       check(vkCreateSemaphore(device_, &semaphore_info, nullptr, &acquired_), "Creating acquire semaphore") &&
       check(vkCreateFence(device_, &fence_info, nullptr, &submitted_), "Creating submit fence") &&
       sprites_.Initialize(physical_device_, device_, queue_, commands_);
}

void VulkanPresenter::destroy_swapchain() {
  sprites_.DestroyPipeline();
  for (const Frame& frame : frames_) {
    vkDestroyFramebuffer(device_, frame.framebuffer, nullptr);
    vkDestroyImageView(device_, frame.view, nullptr);
    vkDestroySemaphore(device_, frame.rendered, nullptr);
  }
  frames_.clear();
  vkDestroyImageView(device_, multisample_view_, nullptr);
  vkDestroyImage(device_, multisample_color_, nullptr);
  vkFreeMemory(device_, multisample_memory_, nullptr);
  multisample_view_ = VK_NULL_HANDLE;
  multisample_color_ = VK_NULL_HANDLE;
  multisample_memory_ = VK_NULL_HANDLE;
  vkDestroyRenderPass(device_, render_pass_, nullptr);
  render_pass_ = VK_NULL_HANDLE;
  vkDestroySwapchainKHR(device_, swapchain_, nullptr);
  swapchain_ = VK_NULL_HANDLE;
}

bool VulkanPresenter::create_multisample_color(VkFormat format) {
  VkImageCreateInfo image{};
  image.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  image.imageType = VK_IMAGE_TYPE_2D;
  image.format = format;
  image.extent = {extent_.width, extent_.height, 1};
  image.mipLevels = 1;
  image.arrayLayers = 1;
  image.samples = VK_SAMPLE_COUNT_4_BIT;
  image.tiling = VK_IMAGE_TILING_OPTIMAL;
  image.usage = kMultisampleUsage;
  image.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  if (!check(vkCreateImage(device_, &image, nullptr, &multisample_color_), "Creating 4x MSAA image")) {
    return false;
  }

  VkMemoryRequirements requirements{};
  vkGetImageMemoryRequirements(device_, multisample_color_, &requirements);
  VkPhysicalDeviceMemoryProperties memory{};
  vkGetPhysicalDeviceMemoryProperties(physical_device_, &memory);
  for (uint32_t index = 0; index < memory.memoryTypeCount; ++index) {
    if (!(requirements.memoryTypeBits & (1u << index)) ||
        !(memory.memoryTypes[index].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
      continue;
    }
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = index;
    if (!check(vkAllocateMemory(device_, &allocation, nullptr, &multisample_memory_), "Allocating 4x MSAA image") ||
        !check(vkBindImageMemory(device_, multisample_color_, multisample_memory_, 0), "Binding 4x MSAA image")) {
      return false;
    }
    VkImageViewCreateInfo view{};
    view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view.image = multisample_color_;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = format;
    view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    return check(vkCreateImageView(device_, &view, nullptr, &multisample_view_), "Creating 4x MSAA view");
  }
  std::fputs("No device-local memory type for the 4x MSAA image.\n", stderr);
  return false;
}

bool VulkanPresenter::create_swapchain(VkExtent2D size) {
  VkSurfaceCapabilitiesKHR capabilities{};
  const VkSurfaceKHR surface = surface_.handle();
  const VkResult capability_result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
    physical_device_, surface, &capabilities
  );
  if (capability_result == VK_ERROR_OUT_OF_DATE_KHR) {
    return true;
  }
  if (!check(capability_result, "Querying surface capabilities")) {
    return false;
  }
  extent_ = capabilities.currentExtent;
  if (extent_.width == std::numeric_limits<uint32_t>::max()) {
    extent_.width = std::clamp(size.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    extent_.height = std::clamp(size.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
  }
  if (extent_.width == 0 || extent_.height == 0) {
    return true;
  }
  uint32_t count = 0;
  if (!check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device_, surface, &count, nullptr), "Counting surface formats") ||
    count == 0) {
    return false;
  }
  std::vector<VkSurfaceFormatKHR> formats(count);
  if (!check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device_, surface, &count, formats.data()), "Reading surface formats")) {
    return false;
  }
  VkSurfaceFormatKHR format = formats.front();
  for (const auto& candidate : formats) {
    if (candidate.format == VK_FORMAT_B8G8R8A8_SRGB && candidate.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      format = candidate;
      break;
    }
  }
  if (format.format == VK_FORMAT_UNDEFINED) {
    format.format = VK_FORMAT_B8G8R8A8_SRGB;
  }

  uint32_t image_count = capabilities.minImageCount + 1;
  if (capabilities.maxImageCount != 0) {
    image_count = std::min(image_count, capabilities.maxImageCount);
  }
  VkCompositeAlphaFlagBitsKHR alpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  for (const auto mode : {VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
               VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR}) {
    if (capabilities.supportedCompositeAlpha & mode) {
      alpha = mode;
      break;
    }
  }
  VkSwapchainCreateInfoKHR swapchain_info{};
  swapchain_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  swapchain_info.surface = surface;
  swapchain_info.minImageCount = image_count;
  swapchain_info.imageFormat = format.format;
  swapchain_info.imageColorSpace = format.colorSpace;
  swapchain_info.imageExtent = extent_;
  swapchain_info.imageArrayLayers = 1;
  swapchain_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  swapchain_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  swapchain_info.preTransform = capabilities.currentTransform;
  swapchain_info.compositeAlpha = alpha;
  swapchain_info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
  swapchain_info.clipped = VK_TRUE;
  const VkResult create_result = vkCreateSwapchainKHR(device_, &swapchain_info, nullptr, &swapchain_);
  if (create_result == VK_ERROR_OUT_OF_DATE_KHR) {
    return true;
  }
  if (!check(create_result, "Creating swapchain")) {
    return false;
  }
  requested_size_ = size;

  bool multisampled = false;
  if (msaa_4x_) {
    VkImageFormatProperties support{};
    const VkResult result = vkGetPhysicalDeviceImageFormatProperties(
        physical_device_, format.format, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
        kMultisampleUsage, 0, &support);
    if (result != VK_ERROR_FORMAT_NOT_SUPPORTED && !check(result, "Querying 4x MSAA image support")) {
      return false;
    }
    multisampled = result == VK_SUCCESS && (support.sampleCounts & VK_SAMPLE_COUNT_4_BIT) &&
                   extent_.width <= support.maxExtent.width && extent_.height <= support.maxExtent.height;
    if (multisampled && !create_multisample_color(format.format)) {
      return false;
    }
  }

  VkAttachmentDescription attachments[2]{};
  auto& attachment = attachments[0];
  attachment.format = format.format;
  attachment.samples = VK_SAMPLE_COUNT_1_BIT;
  attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  if (multisampled) {
    attachments[1] = attachment;
    attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.samples = VK_SAMPLE_COUNT_4_BIT;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  }
  const VkAttachmentReference color{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  const VkAttachmentReference resolve{1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = 1;
  subpass.pColorAttachments = &color;
  subpass.pResolveAttachments = multisampled ? &resolve : nullptr;
  VkSubpassDependency dependency{};
  dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
  dependency.dstSubpass = 0;
  dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  VkRenderPassCreateInfo pass_info{};
  pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  pass_info.attachmentCount = multisampled ? 2 : 1;
  pass_info.pAttachments = attachments;
  pass_info.subpassCount = 1;
  pass_info.pSubpasses = &subpass;
  pass_info.dependencyCount = 1;
  pass_info.pDependencies = &dependency;
  if (!check(vkCreateRenderPass(device_, &pass_info, nullptr, &render_pass_), "Creating render pass") ||
    !check(vkGetSwapchainImagesKHR(device_, swapchain_, &count, nullptr), "Counting swapchain images")) {
    return false;
  }
  std::vector<VkImage> images(count);
  if (!check(vkGetSwapchainImagesKHR(device_, swapchain_, &count, images.data()), "Reading swapchain images")) {
    return false;
  }
  frames_.resize(count);
  for (uint32_t index = 0; index < count; ++index) {
    Frame& frame = frames_[index];
    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = images[index];
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = format.format;
    view_info.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (!check(vkCreateImageView(device_, &view_info, nullptr, &frame.view), "Creating image view")) {
      return false;
    }
    VkFramebufferCreateInfo framebuffer_info{};
    framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebuffer_info.renderPass = render_pass_;
    // フレームごとにフェンスを待つため、MSAA の描画先はフレームバッファ間で共有できる。
    const VkImageView views[]{multisampled ? multisample_view_ : frame.view, frame.view};
    framebuffer_info.attachmentCount = pass_info.attachmentCount;
    framebuffer_info.pAttachments = views;
    framebuffer_info.width = extent_.width;
    framebuffer_info.height = extent_.height;
    framebuffer_info.layers = 1;
    VkSemaphoreCreateInfo semaphore_info{};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    if (!check(vkCreateFramebuffer(device_, &framebuffer_info, nullptr, &frame.framebuffer), "Creating framebuffer") ||
      !check(vkCreateSemaphore(device_, &semaphore_info, nullptr, &frame.rendered), "Creating presentation semaphore")) {
      return false;
    }
  }
  return sprites_.CreatePipeline(render_pass_, attachment.samples);
}

void VulkanPresenter::record_frame(const Frame& frame, std::span<const DrawCommand> draws) const {
  VkClearValue background{};
  background.color = {{0.02f, 0.04f, 0.08f, 1.0f}};
  VkRenderPassBeginInfo pass{};
  pass.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  pass.renderPass = render_pass_;
  pass.framebuffer = frame.framebuffer;
  pass.renderArea.extent = extent_;
  pass.clearValueCount = 1;
  pass.pClearValues = &background;
  vkCmdBeginRenderPass(commands_, &pass, VK_SUBPASS_CONTENTS_INLINE);

  sprites_.Record(commands_, extent_, canvas_, draws);
  vkCmdEndRenderPass(commands_);
}

bool VulkanPresenter::Draw(VkExtent2D size, std::span<const DrawCommand> draws) {
  if (size.width == 0 || size.height == 0) {
    return true;
  }
  if (!swapchain_ || size.width != requested_size_.width || size.height != requested_size_.height) {
    if (!check(vkDeviceWaitIdle(device_), "Waiting before swapchain recreation")) {
      return false;
    }
    destroy_swapchain();
    if (!create_swapchain(size)) {
      return false;
    }
    if (!swapchain_) {
      return true;
    }
  }
  if (!check(vkWaitForFences(device_, 1, &submitted_, VK_TRUE, wait_forever), "Waiting for previous frame")) {
    return false;
  }
  if (!sprites_.Prepare(physical_device_, queue_, commands_, draws)) {
    return false;
  }
  uint32_t index = 0;
  const VkResult acquired = vkAcquireNextImageKHR(device_, swapchain_, wait_forever, acquired_, VK_NULL_HANDLE, &index);
  if (acquired == VK_ERROR_OUT_OF_DATE_KHR) {
    requested_size_ = {};
    return true;
  }
  if (acquired != VK_SUBOPTIMAL_KHR && !check(acquired, "Acquiring swapchain image")) {
    return false;
  }

  VkCommandBufferBeginInfo begin{};
  begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  if (!check(vkResetCommandBuffer(commands_, 0), "Resetting command buffer") ||
    !check(vkBeginCommandBuffer(commands_, &begin), "Beginning command buffer")) {
    return false;
  }
  const Frame& frame = frames_[index];
  record_frame(frame, draws);
  if (!check(vkEndCommandBuffer(commands_), "Ending command buffer") ||
    !check(vkResetFences(device_, 1, &submitted_), "Resetting submit fence")) {
    return false;
  }
  const VkPipelineStageFlags stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo submit{};
  submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submit.waitSemaphoreCount = 1;
  submit.pWaitSemaphores = &acquired_;
  submit.pWaitDstStageMask = &stage;
  submit.commandBufferCount = 1;
  submit.pCommandBuffers = &commands_;
  submit.signalSemaphoreCount = 1;
  submit.pSignalSemaphores = &frame.rendered;
  if (!check(vkQueueSubmit(queue_, 1, &submit, submitted_), "Submitting frame")) {
    return false;
  }
  VkPresentInfoKHR present{};
  present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  present.waitSemaphoreCount = 1;
  present.pWaitSemaphores = &frame.rendered;
  present.swapchainCount = 1;
  present.pSwapchains = &swapchain_;
  present.pImageIndices = &index;
  const VkResult presented = vkQueuePresentKHR(queue_, &present);
  if (presented == VK_SUCCESS || presented == VK_SUBOPTIMAL_KHR) {
    ++presented_frames_;
  }
  if (presented == VK_ERROR_OUT_OF_DATE_KHR || presented == VK_SUBOPTIMAL_KHR) {
    requested_size_ = {};
    return true;
  }
  if (acquired == VK_SUBOPTIMAL_KHR) {
    requested_size_ = {};
  }
  return check(presented, "Presenting frame");
}

}  // namespace sunny
