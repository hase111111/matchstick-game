//! @file sprite_renderer.cpp
//! @copyright 2026 Taisei Hasegawa

#include "sprite_renderer.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>

#include "core/integer_types.hpp"
#include "graphics/canvas_viewport.hpp"
#include "staging_buffer.hpp"
#include "transform.hpp"

namespace sunny {
namespace {

constexpr VkFormat texture_format = VK_FORMAT_R8G8B8A8_SRGB;
constexpr uint32 vertex_code[]{
#include "sprite_vert.inc"
};
constexpr uint32 fragment_code[]{
#include "sprite_frag.inc"
};

constexpr VkShaderStageFlags transform_stages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

bool Check(VkResult result, const char* operation) {
  if (result == VK_SUCCESS) {
    return true;
  }
  std::fprintf(stderr, "%s failed (%d).\n", operation, result);
  return false;
}

bool Allocate(VkPhysicalDevice physical, VkDevice device, const VkMemoryRequirements& requirements,
        VkMemoryPropertyFlags flags, VkDeviceMemory& memory) {
  VkPhysicalDeviceMemoryProperties properties{};
  vkGetPhysicalDeviceMemoryProperties(physical, &properties);
  for (uint32 index = 0; index < properties.memoryTypeCount; ++index) {
    if ((requirements.memoryTypeBits & (1u << index)) &&
      (properties.memoryTypes[index].propertyFlags & flags) == flags) {
      VkMemoryAllocateInfo info{};
      info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
      info.allocationSize = requirements.size;
      info.memoryTypeIndex = index;
      return Check(vkAllocateMemory(device, &info, nullptr, &memory), "Allocating sprite memory");
    }
  }
  std::fputs("No compatible memory type for the sprite texture.\n", stderr);
  return false;
}

}  // namespace

bool SpriteRenderer::Initialize(VkPhysicalDevice physical, VkDevice device, VkQueue queue,
                                VkCommandBuffer commands) {
  device_ = device;
  constexpr uint8 white[]{255, 255, 255, 255};
  return CreateDescriptors() &&
         CreateTexture(physical, queue, commands, {1, 1, white}, nearest_sampler_, white_);
}

bool SpriteRenderer::Prepare(VkPhysicalDevice physical, VkQueue queue, VkCommandBuffer commands,
                             std::span<const DrawCommand> draws) {
  // プレゼンターが直前の描画の完了を待ってから呼び出す。
  for (auto it = textures_.begin(); it != textures_.end();) {
    if (it->second.source.expired()) {
      DestroyTexture(it->second);
      it = textures_.erase(it);
    } else {
      ++it;
    }
  }
  for (const DrawCommand& draw : draws) {
    const auto* texture = std::get_if<TextureDraw>(&draw);
    if (!texture) {
      continue;
    }
    auto [it, inserted] = textures_.try_emplace(texture->image.get());
    if (inserted) {
      it->second.source = texture->image;
      const auto sampler = texture->filter == TextureFilter::kLinear ? linear_sampler_ : nearest_sampler_;
      if (!CreateTexture(physical, queue, commands, texture->image->View(), sampler, it->second)) {
        DestroyTexture(it->second);
        textures_.erase(it);
        return false;
      }
    }
  }
  return true;
}

bool SpriteRenderer::Upload(VkPhysicalDevice physical, VkQueue queue, VkCommandBuffer commands,
                            const TextureView& source, Texture& texture) {
  texture.size = {source.width, source.height};
  StagingBuffer staging{device_};
  VkBufferCreateInfo buffer_info{};
  buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  buffer_info.size = source.pixels.size();
  buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  if (!Check(vkCreateBuffer(device_, &buffer_info, nullptr, &staging.buffer), "Creating texture staging buffer")) {
    return false;
  }
  VkMemoryRequirements requirements{};
  vkGetBufferMemoryRequirements(device_, staging.buffer, &requirements);
  if (!Allocate(physical, device_, requirements,
          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging.memory) ||
    !Check(vkBindBufferMemory(device_, staging.buffer, staging.memory, 0), "Binding staging buffer memory")) {
    return false;
  }
  void* pixels = nullptr;
  if (!Check(vkMapMemory(device_, staging.memory, 0, buffer_info.size, 0, &pixels), "Mapping texture staging buffer")) {
    return false;
  }
  std::memcpy(pixels, source.pixels.data(), source.pixels.size());
  vkUnmapMemory(device_, staging.memory);

  VkImageCreateInfo image_info{};
  image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  image_info.imageType = VK_IMAGE_TYPE_2D;
  image_info.format = texture_format;
  image_info.extent = {source.width, source.height, 1};
  image_info.mipLevels = 1;
  image_info.arrayLayers = 1;
  image_info.samples = VK_SAMPLE_COUNT_1_BIT;
  image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
  image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
  image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  if (!Check(vkCreateImage(device_, &image_info, nullptr, &texture.image), "Creating sprite texture")) {
    return false;
  }
  vkGetImageMemoryRequirements(device_, texture.image, &requirements);
  if (!Allocate(physical, device_, requirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, texture.memory) ||
      !Check(vkBindImageMemory(device_, texture.image, texture.memory, 0), "Binding sprite texture memory")) {
    return false;
  }

  VkCommandBufferBeginInfo begin{};
  begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  if (!Check(vkResetCommandBuffer(commands, 0), "Resetting texture upload commands") ||
      !Check(vkBeginCommandBuffer(commands, &begin), "Beginning texture upload")) {
    return false;
  }
  VkImageMemoryBarrier barrier{};
  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.image = texture.image;
  barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdPipelineBarrier(commands, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
             0, 0, nullptr, 0, nullptr, 1, &barrier);
  VkBufferImageCopy copy{};
  copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  copy.imageExtent = image_info.extent;
  vkCmdCopyBufferToImage(commands, staging.buffer, texture.image, barrier.newLayout, 1, &copy);

  barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
  barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  vkCmdPipelineBarrier(commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
             0, 0, nullptr, 0, nullptr, 1, &barrier);
  if (!Check(vkEndCommandBuffer(commands), "Ending texture upload commands")) {
    return false;
  }
  VkSubmitInfo submit{};
  submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submit.commandBufferCount = 1;
  submit.pCommandBuffers = &commands;
  return Check(vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE), "Submitting texture upload") &&
       Check(vkQueueWaitIdle(queue), "Waiting for texture upload");
}

bool SpriteRenderer::CreateDescriptors() {
  VkSamplerCreateInfo sampler_info{};
  sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  sampler_info.magFilter = VK_FILTER_NEAREST;
  sampler_info.minFilter = VK_FILTER_NEAREST;
  sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  if (!Check(vkCreateSampler(device_, &sampler_info, nullptr, &nearest_sampler_), "Creating nearest sampler")) {
    return false;
  }
  sampler_info.magFilter = VK_FILTER_LINEAR;
  sampler_info.minFilter = VK_FILTER_LINEAR;
  if (!Check(vkCreateSampler(device_, &sampler_info, nullptr, &linear_sampler_), "Creating linear sampler")) {
    return false;
  }
  VkDescriptorSetLayoutBinding binding{};
  binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  binding.descriptorCount = 1;
  binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
  VkDescriptorSetLayoutCreateInfo layout_info{};
  layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  layout_info.bindingCount = 1;
  layout_info.pBindings = &binding;
  if (!Check(vkCreateDescriptorSetLayout(device_, &layout_info, nullptr, &descriptor_layout_), "Creating sprite descriptor layout")) {
    return false;
  }
  const VkPushConstantRange constants{transform_stages, 0, sizeof(Transform)};
  VkPipelineLayoutCreateInfo pipeline_info{};
  pipeline_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  pipeline_info.setLayoutCount = 1;
  pipeline_info.pSetLayouts = &descriptor_layout_;
  pipeline_info.pushConstantRangeCount = 1;
  pipeline_info.pPushConstantRanges = &constants;
  return Check(vkCreatePipelineLayout(device_, &pipeline_info, nullptr, &pipeline_layout_), "Creating sprite pipeline layout");
}

bool SpriteRenderer::CreateTexture(VkPhysicalDevice physical, VkQueue queue, VkCommandBuffer commands,
                                   TextureView source, VkSampler sampler, Texture& texture) {
  VkPhysicalDeviceProperties properties{};
  vkGetPhysicalDeviceProperties(physical, &properties);
  const auto limit = properties.limits.maxImageDimension2D;
  const uint64 pixels = static_cast<uint64>(source.width) * source.height;
  if (pixels == 0 || source.width > limit || source.height > limit ||
      pixels > std::numeric_limits<std::size_t>::max() / 4 || source.pixels.size() != pixels * 4) {
    std::fputs("Invalid RGBA8 sprite texture dimensions or pixel size.\n", stderr);
    return false;
  }
  if (!Upload(physical, queue, commands, source, texture)) {
    return false;
  }
  VkImageViewCreateInfo view{};
  view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  view.image = texture.image;
  view.viewType = VK_IMAGE_VIEW_TYPE_2D;
  view.format = texture_format;
  view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  const VkDescriptorPoolSize pool_size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
  VkDescriptorPoolCreateInfo pool{};
  pool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  pool.maxSets = 1;
  pool.poolSizeCount = 1;
  pool.pPoolSizes = &pool_size;
  if (!Check(vkCreateImageView(device_, &view, nullptr, &texture.view), "Creating texture view") ||
      !Check(vkCreateDescriptorPool(device_, &pool, nullptr, &texture.pool), "Creating texture descriptor pool")) {
    return false;
  }
  VkDescriptorSetAllocateInfo alloc{};
  alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  alloc.descriptorPool = texture.pool;
  alloc.descriptorSetCount = 1;
  alloc.pSetLayouts = &descriptor_layout_;
  if (!Check(vkAllocateDescriptorSets(device_, &alloc, &texture.descriptor), "Allocating texture descriptor")) {
    return false;
  }
  const VkDescriptorImageInfo image{sampler, texture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet write{};
  write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstSet = texture.descriptor;
  write.descriptorCount = 1;
  write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  write.pImageInfo = &image;
  vkUpdateDescriptorSets(device_, 1, &write, 0, nullptr);
  return true;
}

bool SpriteRenderer::CreatePipeline(VkRenderPass pass, VkSampleCountFlagBits sample_count) {
  VkShaderModuleCreateInfo shader{};
  shader.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  shader.codeSize = sizeof(vertex_code);
  shader.pCode = vertex_code;
  VkShaderModule vertex{};
  if (!Check(vkCreateShaderModule(device_, &shader, nullptr, &vertex), "Creating sprite vertex shader")) {
    return false;
  }
  shader.codeSize = sizeof(fragment_code);
  shader.pCode = fragment_code;
  VkShaderModule fragment{};
  bool success = Check(vkCreateShaderModule(device_, &shader, nullptr, &fragment), "Creating sprite fragment shader");
  if (success) {
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertex;
    stages[0].pName = "main";
    stages[1] = stages[0];
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragment;
    VkPipelineVertexInputStateCreateInfo vertex_input{};
    vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    VkPipelineInputAssemblyStateCreateInfo assembly{};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    VkPipelineViewportStateCreateInfo viewport{};
    viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo samples{};
    samples.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    samples.rasterizationSamples = sample_count;
    VkPipelineColorBlendAttachmentState blend{};
    blend.blendEnable = VK_TRUE;
    blend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend.colorBlendOp = VK_BLEND_OP_ADD;
    blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend.alphaBlendOp = VK_BLEND_OP_ADD;
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                 VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo color{};
    color.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color.attachmentCount = 1;
    color.pAttachments = &blend;
    const VkDynamicState states[]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{};
    dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = states;
    VkGraphicsPipelineCreateInfo pipeline{};
    pipeline.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline.stageCount = 2;
    pipeline.pStages = stages;
    pipeline.pVertexInputState = &vertex_input;
    pipeline.pInputAssemblyState = &assembly;
    pipeline.pViewportState = &viewport;
    pipeline.pRasterizationState = &raster;
    pipeline.pMultisampleState = &samples;
    pipeline.pColorBlendState = &color;
    pipeline.pDynamicState = &dynamic;
    pipeline.layout = pipeline_layout_;
    pipeline.renderPass = pass;
    success = Check(vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &pipeline, nullptr, &pipeline_),
            "Creating sprite graphics pipeline");
  }
  vkDestroyShaderModule(device_, fragment, nullptr);
  vkDestroyShaderModule(device_, vertex, nullptr);
  return success;
}

void SpriteRenderer::Record(VkCommandBuffer commands, VkExtent2D extent, VkExtent2D canvas,
                            std::span<const DrawCommand> draws) const {
  const auto fit = FitCanvas(extent.width, extent.height, canvas.width, canvas.height);
  const VkViewport viewport{fit.x, fit.y, fit.width, fit.height, 0, 1};
  const VkRect2D scissor{{0, 0}, extent};
  vkCmdSetViewport(commands, 0, 1, &viewport);
  vkCmdSetScissor(commands, 0, 1, &scissor);
  vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
  const float canvas_width = static_cast<float>(canvas.width);
  const float canvas_height = static_cast<float>(canvas.height);
  for (const DrawCommand& draw : draws) {
    if (const auto* command = std::get_if<TriangleDraw>(&draw)) {
      vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_layout_,
                              0, 1, &white_.descriptor, 0, nullptr);
      Transform transform{};
      transform.canvas[0] = canvas_width;
      transform.canvas[1] = canvas_height;
      const auto& triangle = command->triangle;
      const Vector2 points[]{triangle.a, triangle.b, triangle.c};
      for (std::size_t index = 0; index < 3; ++index) {
        transform.vertices[index][0] = points[index].x;
        transform.vertices[index][1] = points[index].y;
      }
      transform.solid = 1;
      transform.tint[0] = command->color.red;
      transform.tint[1] = command->color.green;
      transform.tint[2] = command->color.blue;
      transform.tint[3] = command->color.alpha;
      vkCmdPushConstants(commands, pipeline_layout_, transform_stages, 0, sizeof(transform), &transform);
      vkCmdDraw(commands, 3, 1, 0, 0);
      continue;
    }

    const auto& image = std::get<TextureDraw>(draw);
    const auto& placement = image.placement;
    const Texture& texture = textures_.at(image.image.get());
    vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_layout_,
                            0, 1, &texture.descriptor, 0, nullptr);
    const Transform transform{
      {placement.x, placement.y},
      {texture.size.width * placement.scale_x, texture.size.height * placement.scale_y},
      {canvas_width, canvas_height},
      placement.rotation_radians, std::clamp(placement.opacity, 0.0f, 1.0f),
      {}, 0, {},
    };
    vkCmdPushConstants(commands, pipeline_layout_, transform_stages, 0, sizeof(transform), &transform);
    vkCmdDraw(commands, 4, 1, 0, 0);
  }
}

void SpriteRenderer::DestroyPipeline() {
  if (pipeline_) {
    vkDestroyPipeline(device_, pipeline_, nullptr);
    pipeline_ = VK_NULL_HANDLE;
  }
}

void SpriteRenderer::DestroyTexture(const Texture& texture) {
  vkDestroyDescriptorPool(device_, texture.pool, nullptr);
  vkDestroyImageView(device_, texture.view, nullptr);
  vkDestroyImage(device_, texture.image, nullptr);
  vkFreeMemory(device_, texture.memory, nullptr);
}

void SpriteRenderer::Shutdown() {
  if (device_) {
    for (const auto& entry : textures_) {
      DestroyTexture(entry.second);
    }
    DestroyTexture(white_);
    vkDestroyPipelineLayout(device_, pipeline_layout_, nullptr);
    vkDestroyDescriptorSetLayout(device_, descriptor_layout_, nullptr);
    vkDestroySampler(device_, linear_sampler_, nullptr);
    vkDestroySampler(device_, nearest_sampler_, nullptr);
  }
}

}  // namespace sunny
