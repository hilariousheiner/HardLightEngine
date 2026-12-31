#include "VulkanManager.h"
#include "vulkan/vulkan.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>

#include <ranges>
#include <limits>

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

    void VulkanManager::SetSDLWindow(SDL_Window* window)
    {   
        VkSurfaceKHR surfaceHandle;

        if (!SDL_Vulkan_CreateSurface(window, *this->instance, nullptr, &surfaceHandle)) 
        {
             SDL_Log("SDL_Vulkan_CreateSurface failed: %s", SDL_GetError());
        }

        this->surface = vk::raii::SurfaceKHR(this->instance, surfaceHandle);

        int width, height;
		SDL_GetWindowSizeInPixels(window, &width, &height);
        this->drawableSize = vk::Extent2D();
        this->drawableSize.setWidth(static_cast<uint32_t>(width));
        this->drawableSize.setHeight(static_cast<uint32_t>(height));

        this->pickPhysicalDevice();
        this->createLogicalDevice();
        this->createSwapChain();
        this->createImageViews();
    }

    void VulkanManager::createImageViews()
    {
        assert(this->swapChainImageViews.empty());

		vk::ImageViewCreateInfo imageViewCreateInfo
        {
            .viewType         = vk::ImageViewType::e2D,
		    .format           = swapChainSurfaceFormat.format,
		    .subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1}
        };

		for (auto &image : this->swapChainImages)
		{
			imageViewCreateInfo.image = image;
			this->swapChainImageViews.emplace_back(this->device, imageViewCreateInfo);
		}
    }

    static uint32_t chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const &surfaceCapabilities)
	{
		uint32_t minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
		if ((0 < surfaceCapabilities.maxImageCount) && (surfaceCapabilities.maxImageCount < minImageCount))
		{
			minImageCount = surfaceCapabilities.maxImageCount;
		}
		return minImageCount;
	}

	static vk::SurfaceFormatKHR chooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const &availableFormats)
	{
		assert(!availableFormats.empty());
		const auto formatIt = std::ranges::find_if(
		    availableFormats,
		    [](const auto &format) { return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; });
		return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
	}

	static vk::PresentModeKHR chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const &availablePresentModes)
	{
		assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) { return presentMode == vk::PresentModeKHR::eFifo; }));
		return std::ranges::any_of(availablePresentModes,
		                           [](const vk::PresentModeKHR value) { return vk::PresentModeKHR::eMailbox == value; }) ?
		           vk::PresentModeKHR::eMailbox :
		           vk::PresentModeKHR::eFifo;
	}

    vk::Extent2D VulkanManager::chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities)
    {
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return capabilities.currentExtent;
		}

		return 
        {
		    std::clamp<uint32_t>(this->drawableSize.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
		    std::clamp<uint32_t>(this->drawableSize.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
        };
    }

    void VulkanManager::createSwapChain()
    {
        vk::SurfaceCapabilitiesKHR surfaceCapabilities = this->physicalDevice.getSurfaceCapabilitiesKHR(*(this->surface));
		this->swapChainExtent = this->chooseSwapExtent(surfaceCapabilities);
		uint32_t minImageCount = chooseSwapMinImageCount(surfaceCapabilities);

		std::vector<vk::SurfaceFormatKHR> availableFormats = this->physicalDevice.getSurfaceFormatsKHR(*(this->surface));
		this->swapChainSurfaceFormat = chooseSwapSurfaceFormat(availableFormats);

		std::vector<vk::PresentModeKHR> availablePresentModes = this->physicalDevice.getSurfacePresentModesKHR(*(this->surface));
		vk::PresentModeKHR presentMode = chooseSwapPresentMode(availablePresentModes);

		vk::SwapchainCreateInfoKHR swapChainCreateInfo
        {
            .surface          = *surface,                                           
            .minImageCount    = minImageCount,
		    .imageFormat      = swapChainSurfaceFormat.format,
		    .imageColorSpace  = swapChainSurfaceFormat.colorSpace,
		    .imageExtent      = swapChainExtent,
		    .imageArrayLayers = 1,
		    .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment,
		    .imageSharingMode = vk::SharingMode::eExclusive,
		    .preTransform     = surfaceCapabilities.currentTransform,
		    .compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque,
		    .presentMode      = presentMode,
		    .clipped          = true
        };

		this->swapChain       = vk::raii::SwapchainKHR(this->device, swapChainCreateInfo);
		this->swapChainImages = swapChain.getImages();
    } 
        

    void VulkanManager::createLogicalDevice()
    {
        /*find the index of the first queue family that supports graphics
		std::vector<vk::QueueFamilyProperties> queueFamilyProperties = this->physicalDevice.getQueueFamilyProperties();

		// get the first index into queueFamilyProperties which supports graphics
		auto graphicsQueueFamilyProperty = std::ranges::find_if(queueFamilyProperties, [](auto const &qfp) { return (qfp.queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0); });
		assert(graphicsQueueFamilyProperty != queueFamilyProperties.end() && "No graphics queue family found!");

		auto graphicsIndex = static_cast<uint32_t>(std::distance(queueFamilyProperties.begin(), graphicsQueueFamilyProperty));
        */

        std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

		// get the first index into queueFamilyProperties which supports both graphics and present
		uint32_t queueIndex = ~0;
		for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++)
		{
			if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
			    physicalDevice.getSurfaceSupportKHR(qfpIndex, *surface))
			{
				// found a queue family that supports both graphics and present
				queueIndex = qfpIndex;
				break;
			}
		}
		if (queueIndex == ~0)
		{
			throw std::runtime_error("Could not find a queue for graphics and present -> terminating");
		}

		// query for Vulkan 1.3 features
		vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features,
		                   vk::PhysicalDeviceVulkan13Features,
		                   vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
		    featureChain = 
            {
		        {},                                    // vk::PhysicalDeviceFeatures2
		        {.shaderDrawParameters = true},        // vk::PhysicalDeviceVulkan11Features
		        {.dynamicRendering = true},            // vk::PhysicalDeviceVulkan13Features
		        {.extendedDynamicState = true}         // vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
		    };

		// create a Device
		float queuePriority = 0.5f;
		vk::DeviceQueueCreateInfo deviceQueueCreateInfo
        {
            .queueFamilyIndex = queueIndex, 
            .queueCount = 1, 
            .pQueuePriorities = &queuePriority
        };
		vk::DeviceCreateInfo deviceCreateInfo
        {
            .pNext                   = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
		    .queueCreateInfoCount    = 1,
		    .pQueueCreateInfos       = &deviceQueueCreateInfo,
		    .enabledExtensionCount   = static_cast<uint32_t>(requiredDeviceExtension.size()),
		    .ppEnabledExtensionNames = requiredDeviceExtension.data()};

		this->device        = vk::raii::Device(physicalDevice, deviceCreateInfo);
		this->graphicsQueue = vk::raii::Queue(device, queueIndex, 0);
    }

    bool VulkanManager::pickPhysicalDevice()
    {
        auto physicalDevices = this->instance.enumeratePhysicalDevices();
        
        if (physicalDevices.empty())
        {
            //throw std::runtime_error("failed to find GPUs with Vulkan support!");
            SDL_Log("Failed to find GPUs with Vulkan support!");
            return false;
        }

        for (auto physicalDeviceIt : physicalDevices)
        {
            if(this->isDeviceSuitable(physicalDeviceIt))
            {
                this->physicalDevice = physicalDeviceIt;    
                break;
            }
        }

        if(this->physicalDevice == nullptr)
        {
            SDL_Log("Failed to find suitable GPU!");
            return false;
        }

        return true;
    }

    bool VulkanManager::isDeviceSuitable(vk::raii::PhysicalDevice const & physicalDevice)
    {
        // Check if the physicalDevice supports the Vulkan 1.3 API version
		bool supportsVulkan1_3 = physicalDevice.getProperties().apiVersion >= vk::ApiVersion13;

		// Check if any of the queue families support graphics operations
		auto queueFamilies    = physicalDevice.getQueueFamilyProperties();
		bool supportsGraphics = std::ranges::any_of(queueFamilies, [](auto const &qfp) { return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics); });

		// Check if all required physicalDevice extensions are available
		auto availableDeviceExtensions = physicalDevice.enumerateDeviceExtensionProperties();
		bool supportsAllRequiredExtensions =
		    std::ranges::all_of(this->requiredDeviceExtension,
		                        [&availableDeviceExtensions](auto const &requiredDeviceExtension) {
			                        return std::ranges::any_of(availableDeviceExtensions,
			                                                   [requiredDeviceExtension](auto const &availableDeviceExtension) { return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0; });
		                        });

		// Check if the physicalDevice supports the required features
		auto features                 = physicalDevice.template getFeatures2<vk::PhysicalDeviceFeatures2,
		                                                                     vk::PhysicalDeviceVulkan11Features,
		                                                                     vk::PhysicalDeviceVulkan13Features,
		                                                                     vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
		bool supportsRequiredFeatures = features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
		                                features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
		                                features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;

		// Return true if the physicalDevice meets all the criteria
		return supportsVulkan1_3 && supportsGraphics && supportsAllRequiredExtensions && supportsRequiredFeatures;
    }
}