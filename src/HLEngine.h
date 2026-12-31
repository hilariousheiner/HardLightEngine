#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>

#include <memory>

#include "Managers/VulkanManager.h"

#include "Systems/Graphics/GraphicsSystem.h"
#include "Systems/Input/InputsSystem.h"
#include "Systems/Sound/SoundsSystem.h"

namespace HardLight
{
    class HLEngine
    {
    public:
        bool Initialize();
        void MainLoop();
        void Terminate();

        void Quit();

        VulkanManager* GetVulkanManager();
    private:
        bool running = false;

        VulkanManager vulkanManager;
        std::unique_ptr<GraphicsSystem> graphicsSystem;
        std::unique_ptr<InputsSystem> inputsSystem;
        std::unique_ptr<SoundsSystem> soundsSystem;
    };
}