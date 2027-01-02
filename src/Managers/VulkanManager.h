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
        void SetShader(const std::vector<uint32_t>& code);

        void Render();

        void WaitIdle();

    private:
        bool pickPhysicalDevice();
        bool isDeviceSuitable(vk::raii::PhysicalDevice const & physicalDevice);
        
        void createLogicalDevice();
        
        void createSwapChain(); 
        vk::Extent2D chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities);

        void createImageViews();

        void createGraphicsPipeline(const std::vector<uint32_t> &code);
        [[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<uint32_t> &code) const;

        void createCommandPool();
        void createCommandBuffer(); 
        void recordCommandBuffer(uint32_t imageIndex);
        void transitionImageLayout(uint32_t imageIndex, vk::ImageLayout old_layout, vk::ImageLayout new_layout, vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask, vk::PipelineStageFlags2 src_stage_mask, vk::PipelineStageFlags2 dst_stage_mask);

        void createSyncObjects();

        vk::raii::Context context;
        vk::raii::Instance instance = nullptr;
        vk::raii::PhysicalDevice physicalDevice = nullptr;
        vk::raii::Device device = nullptr;
        vk::raii::Queue graphicsQueue = nullptr;
        uint32_t queueIndex = ~0;
        vk::raii::SurfaceKHR surface = nullptr;
        vk::Extent2D drawableSize;

        vk::raii::SwapchainKHR swapChain = nullptr;
        std::vector<vk::Image> swapChainImages;
        vk::SurfaceFormatKHR swapChainSurfaceFormat;
        vk::Extent2D swapChainExtent;
        std::vector<vk::raii::ImageView> swapChainImageViews;

        vk::raii::PipelineLayout pipelineLayout = nullptr;
        vk::raii::Pipeline graphicsPipeline = nullptr;
        
        vk::raii::CommandPool commandPool = nullptr;
        vk::raii::CommandBuffer commandBuffer = nullptr;
        
        vk::raii::Semaphore presentCompleteSemaphore = nullptr;
        vk::raii::Semaphore renderFinishedSemaphore  = nullptr;
        vk::raii::Fence drawFence = nullptr;

        std::vector<const char *> requiredDeviceExtension = 
        {
	        vk::KHRSwapchainExtensionName,
            vk::KHRAccelerationStructureExtensionName,
            vk::KHRRayQueryExtensionName
        };
    };
}