#include "GraphicsSystem.h"

#include "../../HLEngine.h"

namespace HardLight
{
    GraphicsSystem::GraphicsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { }

    bool GraphicsSystem::Initialize()
    {
        this->window = SDL_CreateWindow("HardLight Engine",GraphicsSystem::Width,GraphicsSystem::Height,SDL_WINDOW_VULKAN);

        if (!this->window)
        {
            SDL_Log("Window creation failed: %s", SDL_GetError());
            return false;
        }

        this->hlEngine.GetVulkanManager()->SetSDLWindow(this->window);
        return true;
    }

    void GraphicsSystem::Render()
    {
        this->hlEngine.GetVulkanManager()->Render();
    }

    void GraphicsSystem::Terminate()
    {
        if (this->window)
        {
            SDL_DestroyWindow(this->window);
            this->window = nullptr;
        }
    }
}