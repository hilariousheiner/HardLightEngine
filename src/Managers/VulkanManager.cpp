#include "VulkanManager.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>

#include <SDL3/SDL_log.h>
#include <algorithm>
#include <limits>

#include <fstream>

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
        
        this->createGraphicsPipeline();

		this->createCommandPool();
		this->createCommandBuffer();

		this->createSyncObjects();
    }

    void VulkanManager::Render()
	{   
		vk::Result fenceResult = this->device.waitForFences(*(this->drawFence), vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
		{
			throw std::runtime_error("failed to wait for fence!");
		}
		this->device.resetFences(*(this->drawFence));

		auto [result, imageIndex] = this->swapChain.acquireNextImage(UINT64_MAX, *(this->presentCompleteSemaphore), nullptr);
		
		this->recordCommandBuffer(imageIndex);

		this->graphicsQueue.waitIdle();

		vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
		const vk::SubmitInfo  submitInfo
		{
			.waitSemaphoreCount   = 1,                       
			.pWaitSemaphores      = &*presentCompleteSemaphore,
		    .pWaitDstStageMask    = &waitDestinationStageMask,
		    .commandBufferCount   = 1,
		    .pCommandBuffers      = &*commandBuffer,
		    .signalSemaphoreCount = 1,
		    .pSignalSemaphores    = &*renderFinishedSemaphore
		};
		this->graphicsQueue.submit(submitInfo, *(this->drawFence));

		const vk::PresentInfoKHR presentInfoKHR
		{
			.waitSemaphoreCount = 1, 
			.pWaitSemaphores = &*renderFinishedSemaphore, 
			.swapchainCount = 1, 
			.pSwapchains = &*swapChain, 
			.pImageIndices = &imageIndex
		};

		result = this->graphicsQueue.presentKHR(presentInfoKHR);
		switch (result)
		{
		case vk::Result::eSuccess:
			break;
		case vk::Result::eSuboptimalKHR:
			SDL_Log("vk::Queue::presentKHR returned vk::Result::eSuboptimalKHR !\n");
			break;
		default:
			break;        // an unexpected result is returned!
		}
	}	

	
    void VulkanManager::WaitIdle()
	{
		this->device.waitIdle();
	}

    void VulkanManager::createSyncObjects()
	{
 		this->presentCompleteSemaphore = vk::raii::Semaphore(this->device, vk::SemaphoreCreateInfo());
  		this->renderFinishedSemaphore  = vk::raii::Semaphore(this->device, vk::SemaphoreCreateInfo());
  		this->drawFence = vk::raii::Fence(this->device, {.flags = vk::FenceCreateFlagBits::eSignaled});
	}

	void VulkanManager::createCommandPool()
	{
		vk::CommandPoolCreateInfo poolInfo
		{
			.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,                               
			.queueFamilyIndex = this->queueIndex
		};
		this->commandPool = vk::raii::CommandPool(this->device, poolInfo);
	}
	void VulkanManager::createCommandBuffer()
	{
		vk::CommandBufferAllocateInfo allocInfo
		{
			.commandPool = this->commandPool, 
			.level = vk::CommandBufferLevel::ePrimary, 
			.commandBufferCount = 1
		};
		this->commandBuffer = std::move(vk::raii::CommandBuffers(this->device, allocInfo).front());
	}
    void VulkanManager::recordCommandBuffer(uint32_t imageIndex)
	{
		this->commandBuffer.begin({});

		// Before starting rendering, transition the swapchain image to vk::ImageLayout::eColorAttachmentOptimal
		this->transitionImageLayout(
		    imageIndex,
		    vk::ImageLayout::eUndefined,
		    vk::ImageLayout::eColorAttachmentOptimal,
		    {},                                                        // srcAccessMask (no need to wait for previous operations)
		    vk::AccessFlagBits2::eColorAttachmentWrite,                // dstAccessMask
		    vk::PipelineStageFlagBits2::eColorAttachmentOutput,        // srcStage
		    vk::PipelineStageFlagBits2::eColorAttachmentOutput         // dstStage
		);

		vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
		vk::RenderingAttachmentInfo attachmentInfo = 
		{
		    .imageView   = this->swapChainImageViews[imageIndex],
		    .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		    .loadOp      = vk::AttachmentLoadOp::eClear,
		    .storeOp     = vk::AttachmentStoreOp::eStore,
		    .clearValue  = clearColor
		};
		vk::RenderingInfo renderingInfo = 
		{
		    .renderArea           = {.offset = {0, 0}, .extent = this->swapChainExtent},
		    .layerCount           = 1,
		    .colorAttachmentCount = 1,
		    .pColorAttachments    = &attachmentInfo};

		this->commandBuffer.beginRendering(renderingInfo);
		this->commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *(this->graphicsPipeline));
		this->commandBuffer.setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(this->swapChainExtent.width), static_cast<float>(this->swapChainExtent.height), 0.0f, 1.0f));
		this->commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), this->swapChainExtent));
		this->commandBuffer.draw(3, 1, 0, 0);
		this->commandBuffer.endRendering();

		// After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
		this->transitionImageLayout(
		    imageIndex,
		    vk::ImageLayout::eColorAttachmentOptimal,
		    vk::ImageLayout::ePresentSrcKHR,
		    vk::AccessFlagBits2::eColorAttachmentWrite,                // srcAccessMask
		    {},                                                        // dstAccessMask
		    vk::PipelineStageFlagBits2::eColorAttachmentOutput,        // srcStage
		    vk::PipelineStageFlagBits2::eBottomOfPipe                  // dstStage
		);
		commandBuffer.end();
	}
	
    void VulkanManager::transitionImageLayout(uint32_t imageIndex, vk::ImageLayout old_layout, vk::ImageLayout new_layout, vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask, vk::PipelineStageFlags2 src_stage_mask, vk::PipelineStageFlags2 dst_stage_mask)
	{
		vk::ImageMemoryBarrier2 barrier = 
		{
			.srcStageMask        = src_stage_mask,
		    .srcAccessMask       = src_access_mask,
		    .dstStageMask        = dst_stage_mask,
		    .dstAccessMask       = dst_access_mask,
		    .oldLayout           = old_layout,
		    .newLayout           = new_layout,
		    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		    .image               = this->swapChainImages[imageIndex],
		    .subresourceRange    = 
			{
		    	.aspectMask     = vk::ImageAspectFlagBits::eColor,
		        .baseMipLevel   = 0,
		        .levelCount     = 1,
		        .baseArrayLayer = 0,
		        .layerCount     = 1
			}
		};

		vk::DependencyInfo dependency_info = 
		{
		    .dependencyFlags         = {},
		    .imageMemoryBarrierCount = 1,
		    .pImageMemoryBarriers    = &barrier
		};

    	this->commandBuffer.pipelineBarrier2(dependency_info);
	}

	static std::vector<char> readFile(const std::string& filename) 
	{
    	std::ifstream file(filename, std::ios::ate | std::ios::binary);
		if (!file.is_open())
		{
			throw std::runtime_error("failed to open file!");
		}
		std::vector<char> buffer(file.tellg());
		file.seekg(0, std::ios::beg);
		file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
		file.close();
		return buffer;
	}
    void VulkanManager::createGraphicsPipeline()
    {
		vk::raii::ShaderModule shaderModule = this->createShaderModule(readFile("slang.spv"));

		vk::PipelineShaderStageCreateInfo vertShaderStageInfo{.stage = vk::ShaderStageFlagBits::eVertex, .module = shaderModule, .pName = "vertMain"};
		vk::PipelineShaderStageCreateInfo fragShaderStageInfo{.stage = vk::ShaderStageFlagBits::eFragment, .module = shaderModule, .pName = "fragMain"};
		vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

		vk::PipelineVertexInputStateCreateInfo vertexInputInfo;
		vk::PipelineInputAssemblyStateCreateInfo inputAssembly{.topology = vk::PrimitiveTopology::eTriangleList};
		vk::PipelineViewportStateCreateInfo viewportState{.viewportCount = 1, .scissorCount = 1};

		vk::PipelineRasterizationStateCreateInfo rasterizer
		{
			.depthClampEnable        = vk::False,
		    .rasterizerDiscardEnable = vk::False,
		    .polygonMode             = vk::PolygonMode::eFill,
		    .cullMode                = vk::CullModeFlagBits::eBack,
		    .frontFace               = vk::FrontFace::eClockwise,
		    .depthBiasEnable         = vk::False,
		    .lineWidth               = 1.0f
		};

		vk::PipelineMultisampleStateCreateInfo multisampling
		{
			.rasterizationSamples = vk::SampleCountFlagBits::e1, 
			.sampleShadingEnable = vk::False
		};

		vk::PipelineColorBlendAttachmentState colorBlendAttachment
		{
		    .blendEnable    = vk::False,
		    .colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
		};
		vk::PipelineColorBlendStateCreateInfo colorBlending
		{
		    .logicOpEnable = vk::False, 
			.logicOp = vk::LogicOp::eCopy, 
			.attachmentCount = 1, 
			.pAttachments = &colorBlendAttachment
		};

		std::vector<vk::DynamicState> dynamicStates = 
		{
			vk::DynamicState::eViewport, vk::DynamicState::eScissor
		};
		vk::PipelineDynamicStateCreateInfo dynamicState
		{
			.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()), 
			.pDynamicStates = dynamicStates.data()
		};

		vk::PipelineLayoutCreateInfo pipelineLayoutInfo
		{
			.setLayoutCount = 0, 
			.pushConstantRangeCount = 0
		};
		this->pipelineLayout = vk::raii::PipelineLayout(this->device, pipelineLayoutInfo);

		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = 
		{
		    {
				.stageCount          = 2,
		     	.pStages             = shaderStages,
		     	.pVertexInputState   = &vertexInputInfo,
		     	.pInputAssemblyState = &inputAssembly,
		     	.pViewportState      = &viewportState,
		     	.pRasterizationState = &rasterizer,
		     	.pMultisampleState   = &multisampling,
		     	.pColorBlendState    = &colorBlending,
		     	.pDynamicState       = &dynamicState,
		     	.layout              = pipelineLayout,
		     	.renderPass          = nullptr
			},
		    {
				.colorAttachmentCount = 1, 
				.pColorAttachmentFormats = &swapChainSurfaceFormat.format
			}
		};

		this->graphicsPipeline = vk::raii::Pipeline(this->device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
    }
	[[nodiscard]] vk::raii::ShaderModule VulkanManager::createShaderModule(const std::vector<char> &code) const
	{
		vk::ShaderModuleCreateInfo createInfo
		{
			.codeSize = code.size() * sizeof(char), 
			.pCode = reinterpret_cast<const uint32_t *>(code.data())
		};
		vk::raii::ShaderModule shaderModule{this->device, createInfo};

		return shaderModule;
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
        std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

		// get the first index into queueFamilyProperties which supports both graphics and present
		for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++)
		{
			if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
			    physicalDevice.getSurfaceSupportKHR(qfpIndex, *surface))
			{
				// found a queue family that supports both graphics and present
				this->queueIndex = qfpIndex;
				break;
			}
		}
		if (this->queueIndex == ~0)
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
            .queueFamilyIndex = this->queueIndex, 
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
		this->graphicsQueue = vk::raii::Queue(device, this->queueIndex, 0);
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