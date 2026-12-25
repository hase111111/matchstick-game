#pragma once

#include "surface.hpp"
#include "sprite_renderer.hpp"

#include <vector>

namespace sunny {

class VulkanPresenter {
public:
  VulkanPresenter(const VulkanSurface& surface, VkExtent2D canvas, const SpriteScene& scene)
    : surface_(surface), canvas_(canvas), scene_(scene) {}
  ~VulkanPresenter();
  VulkanPresenter(const VulkanPresenter&) = delete;
  VulkanPresenter& operator=(const VulkanPresenter&) = delete;

  bool initialize();
  bool load_textures(std::span<const TextureView> textures);
  bool draw(VkExtent2D size);
  uint64_t presented_frames() const { return presented_frames_; }

private:
  struct Frame {
    VkImageView view{};
    VkFramebuffer framebuffer{};
    VkSemaphore rendered{};
  };

  bool create_swapchain(VkExtent2D size);
  void destroy_swapchain();
  void record_frame(const Frame& frame) const;

  const VulkanSurface& surface_;
  VkExtent2D canvas_;
  const SpriteScene& scene_;
  SpriteRenderer sprites_;
  VkPhysicalDevice physical_device_{};
  uint32_t queue_family_{};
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
  uint64_t presented_frames_{};
  std::vector<Frame> frames_;
};

}  // namespace sunny
