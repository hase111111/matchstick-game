//! @file vulkan_presenter.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <vector>

#include "core/integer_types.hpp"
#include "sprite_renderer.hpp"
#include "vulkan_surface.hpp"

namespace sunny {

class VulkanPresenter {
public:
  VulkanPresenter(const VulkanSurface& surface, VkExtent2D canvas, bool msaa_4x)
    : surface_(surface), canvas_(canvas), msaa_4x_(msaa_4x) {}
  ~VulkanPresenter();
  VulkanPresenter(const VulkanPresenter&) = delete;
  VulkanPresenter& operator=(const VulkanPresenter&) = delete;

  bool Initialize();
  bool Draw(VkExtent2D size, std::span<const DrawCommand> draws);
  uint64 presented_frames() const { return presented_frames_; }
  bool uses_4x_msaa() const { return multisample_view_ != VK_NULL_HANDLE; }

private:
  struct Frame {
    VkImageView view{};
    VkFramebuffer framebuffer{};
    VkSemaphore rendered{};
  };

  bool create_swapchain(VkExtent2D size);
  bool create_multisample_color(VkFormat format);
  void destroy_swapchain();
  void record_frame(const Frame& frame, std::span<const DrawCommand> draws) const;

  const VulkanSurface& surface_;
  VkExtent2D canvas_;
  bool msaa_4x_;
  SpriteRenderer sprites_;
  VkPhysicalDevice physical_device_{};
  uint32 queue_family_{};
  VkDevice device_{};
  VkQueue queue_{};
  VkCommandPool pool_{};
  VkCommandBuffer commands_{};
  VkSemaphore acquired_{};
  VkFence submitted_{};
  VkSwapchainKHR swapchain_{};
  VkRenderPass render_pass_{};
  VkImage multisample_color_{};
  VkDeviceMemory multisample_memory_{};
  VkImageView multisample_view_{};
  VkExtent2D extent_{};
  VkExtent2D requested_size_{};
  uint64 presented_frames_{};
  std::vector<Frame> frames_;
};

}  // namespace sunny
