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
  VulkanPresenter(const VulkanSurface& surface, VkExtent2D canvas)
    : surface_(surface), canvas_(canvas) {}
  ~VulkanPresenter();
  VulkanPresenter(const VulkanPresenter&) = delete;
  VulkanPresenter& operator=(const VulkanPresenter&) = delete;

  bool Initialize();
  bool Draw(VkExtent2D size, std::span<const DrawCommand> draws);
  uint64 presented_frames() const { return presented_frames_; }

private:
  struct Frame {
    VkImageView view{};
    VkFramebuffer framebuffer{};
    VkSemaphore rendered{};
  };

  bool create_swapchain(VkExtent2D size);
  void destroy_swapchain();
  void record_frame(const Frame& frame, std::span<const DrawCommand> draws) const;

  const VulkanSurface& surface_;
  VkExtent2D canvas_;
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
  VkExtent2D extent_{};
  VkExtent2D requested_size_{};
  uint64 presented_frames_{};
  std::vector<Frame> frames_;
};

}  // namespace sunny
