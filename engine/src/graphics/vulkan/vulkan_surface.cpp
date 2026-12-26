//! @file vulkan_surface.cpp
//! @copyright 2026 Taisei Hasegawa

#include "vulkan_surface.hpp"

#include <cstdio>

namespace sunny {

VulkanSurface::~VulkanSurface() {
    if (surface_ != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance_, surface_, nullptr);
    }
    if (instance_ != VK_NULL_HANDLE) {
        vkDestroyInstance(instance_, nullptr);
    }
}

bool VulkanSurface::Initialize(HINSTANCE application, HWND window) {
    VkApplicationInfo application_info{};
    application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    application_info.pEngineName = "Sunny Engine";
    application_info.apiVersion = VK_API_VERSION_1_0;

    const char* extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &application_info;
    instance_info.enabledExtensionCount = 2;
    instance_info.ppEnabledExtensionNames = extensions;
    const VkResult instance_result = vkCreateInstance(&instance_info, nullptr, &instance_);
    if (instance_result != VK_SUCCESS) {
        std::fprintf(stderr, "vkCreateInstance failed (%d).\n", instance_result);
        return false;
    }

    VkWin32SurfaceCreateInfoKHR surface_info{};
    surface_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    surface_info.hinstance = application;
    surface_info.hwnd = window;
    const VkResult surface_result = vkCreateWin32SurfaceKHR(instance_, &surface_info, nullptr, &surface_);
    if (surface_result != VK_SUCCESS) {
        std::fprintf(stderr, "vkCreateWin32SurfaceKHR failed (%d).\n", surface_result);
        return false;
    }
    return true;
}

}  // namespace sunny
