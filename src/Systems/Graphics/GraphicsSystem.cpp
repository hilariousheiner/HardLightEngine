#include "GraphicsSystem.h"

#include "../../HLEngine.h"

#include <iostream>

namespace HardLight
{
    GraphicsSystem::GraphicsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { 
        SDL_Init(SDL_INIT_VIDEO);
    }

    bool GraphicsSystem::Initialize()
    {
        this->window = SDL_CreateWindow("HardLight Engine",800,600,SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN);

        if (!this->window)
        {
            std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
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