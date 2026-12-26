//! @file staging_buffer.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <vulkan/vulkan.h>

namespace sunny {

struct StagingBuffer {
  VkDevice device;
  VkBuffer buffer{};
  VkDeviceMemory memory{};

  ~StagingBuffer() {
    vkDestroyBuffer(device, buffer, nullptr);
    vkFreeMemory(device, memory, nullptr);
  }
};

}  // namespace sunny
