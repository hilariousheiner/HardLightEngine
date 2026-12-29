#include "VulkanManager.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_vulkan.h>

namespace HardLight
{
    VulkanManager::VulkanManager()
    {
        SDL_InitSubSystem(SDL_INIT_VIDEO);

        SDL_Vulkan_LoadLibrary(nullptr);

        // Get required extensions from SDL
        Uint32 extensionCount = 0;
        const char* const* extensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);

        if (!extensions)
        {
            SDL_Log("Failed to get Vulkan extensions: %s", SDL_GetError());
        }

        constexpr vk::ApplicationInfo appInfo
        {
            .pApplicationName   = "HardLight Engine",
            .applicationVersion = VK_MAKE_VERSION( 0, 1, 0 ),
            .pEngineName        = "HardLight",
            .engineVersion      = VK_MAKE_VERSION( 0, 1, 0 ),
            .apiVersion         = vk::ApiVersion14
        };

        vk::InstanceCreateInfo createInfo
        {
            .pApplicationInfo = &appInfo,   
            .enabledExtensionCount = extensionCount,
            .ppEnabledExtensionNames = extensions
        };

        this->instance = vk::raii::Instance(this->context, createInfo);
    }
}