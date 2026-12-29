#pragma once 

#include <SDL3/SDL_vulkan.h>

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

namespace HardLight
{
    class VulkanManager
    {
    public: 
        VulkanManager();
        
    private:
        vk::raii::Context context;
        vk::raii::Instance instance = nullptr;
    };
}