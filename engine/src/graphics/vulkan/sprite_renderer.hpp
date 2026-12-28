//! @file sprite_renderer.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <vulkan/vulkan.h>

#include <unordered_map>

#include "graphics/draw_context.hpp"

namespace sunny {

class SpriteRenderer {
public:
  bool Initialize(VkPhysicalDevice physical, VkDevice device, VkQueue queue,
                  VkCommandBuffer commands);
  bool Prepare(VkPhysicalDevice physical, VkQueue queue, VkCommandBuffer commands,
               std::span<const DrawCommand> draws);
  bool CreatePipeline(VkRenderPass pass, VkSampleCountFlagBits sample_count);
  void DestroyPipeline();
  void Shutdown();
  void Record(VkCommandBuffer commands, VkExtent2D extent, VkExtent2D canvas,
              std::span<const DrawCommand> draws) const;

private:
  struct Texture {
    std::weak_ptr<const PngImage> source;
    VkExtent2D size{};
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
    VkDescriptorPool pool{};
    VkDescriptorSet descriptor{};
  };

  bool Upload(VkPhysicalDevice physical, VkQueue queue, VkCommandBuffer commands,
              const TextureView& source, Texture& texture);
  bool CreateDescriptors();
  bool CreateTexture(VkPhysicalDevice physical, VkQueue queue, VkCommandBuffer commands,
                      TextureView source, VkSampler sampler, Texture& texture);
  void DestroyTexture(const Texture& texture);

  VkDevice device_{};
  std::unordered_map<const PngImage*, Texture> textures_;
  Texture white_;
  VkSampler nearest_sampler_{};
  VkSampler linear_sampler_{};
  VkDescriptorSetLayout descriptor_layout_{};
  VkPipelineLayout pipeline_layout_{};
  VkPipeline pipeline_{};
};

}  // namespace sunny
