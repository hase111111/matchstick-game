#pragma once

#include <sunny/sprite.hpp>
#include <vulkan/vulkan.h>

#include <vector>

namespace sunny {

struct SpriteScene {
  std::span<const Sprite> sprites;
  std::span<const Triangle> triangles;
};

class SpriteRenderer {
public:
  bool Initialize(VkPhysicalDevice physical, VkDevice device, VkQueue queue,
                  VkCommandBuffer commands, std::span<const TextureView> textures);
  bool CreatePipeline(VkRenderPass pass);
  void DestroyPipeline();
  void Shutdown();
  void Record(VkCommandBuffer commands, VkExtent2D extent, VkExtent2D canvas,
              const SpriteScene& scene) const;

private:
  struct Texture {
    VkExtent2D size{};
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
    VkDescriptorSet descriptor{};
  };

  bool Upload(VkPhysicalDevice physical, VkQueue queue, VkCommandBuffer commands,
              const TextureView& source, Texture& texture);
  bool CreateDescriptors();

  VkDevice device_{};
  std::vector<Texture> textures_;
  VkSampler sampler_{};
  VkDescriptorSetLayout descriptor_layout_{};
  VkDescriptorPool descriptors_{};
  VkPipelineLayout pipeline_layout_{};
  VkPipeline pipeline_{};
};

}  // namespace sunny
