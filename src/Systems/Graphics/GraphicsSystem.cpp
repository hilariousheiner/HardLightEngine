#include "GraphicsSystem.h"

#include "../../HLEngine.h"

namespace HardLight
{
    GraphicsSystem::GraphicsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { 
        SDL_Init(SDL_INIT_VIDEO);
    }
    
    bool GraphicsSystem::Initialize()
    {
        this->window = SDL_CreateWindow("HardLight Engine",GraphicsSystem::Width,GraphicsSystem::Height,SDL_WINDOW_VULKAN);

        if (!this->window)
        {
            SDL_Log("Window creation failed: %s", SDL_GetError());
            return false;
        }
        return true;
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