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

        void SetSDLWindow(SDL_Window* window);

    private:
        bool pickPhysicalDevice();
        bool isDeviceSuitable(vk::raii::PhysicalDevice const & physicalDevice);
        
        void createLogicalDevice();
        
        void createSwapChain(); 
        vk::Extent2D chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities);

        void createImageViews();

        void createGraphicsPipeline();
        [[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<char> &code) const;

        vk::raii::Context context;
        vk::raii::Instance instance = nullptr;
        vk::raii::PhysicalDevice physicalDevice = nullptr;
        vk::raii::Device device = nullptr;
        vk::raii::Queue graphicsQueue = nullptr;
        vk::raii::SurfaceKHR surface = nullptr;
        vk::Extent2D drawableSize;

        vk::raii::SwapchainKHR swapChain = nullptr;
        std::vector<vk::Image> swapChainImages;
        vk::SurfaceFormatKHR swapChainSurfaceFormat;
        vk::Extent2D swapChainExtent;
        std::vector<vk::raii::ImageView> swapChainImageViews;

        vk::raii::PipelineLayout pipelineLayout = nullptr;
        vk::raii::Pipeline graphicsPipeline = nullptr;
        
        std::vector<const char *> requiredDeviceExtension = 
        {
	        vk::KHRSwapchainExtensionName,
            vk::KHRAccelerationStructureExtensionName,
            vk::KHRRayQueryExtensionName
        };
    };
}