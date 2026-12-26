//! @file vulkan_surface.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <vulkan/vulkan.h>
#include <windows.h>

namespace sunny {

class VulkanSurface {
public:
    VulkanSurface() = default;
    ~VulkanSurface();
    VulkanSurface(const VulkanSurface&) = delete;
    VulkanSurface& operator=(const VulkanSurface&) = delete;

    bool Initialize(HINSTANCE application, HWND window);
    VkInstance instance() const { return instance_; }
    VkSurfaceKHR handle() const { return surface_; }

private:
    VkInstance instance_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
};

}  // namespace sunny
