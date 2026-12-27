#include "HLEngine.h"

#include <iostream>
#include <memory>

namespace  HardLight
{
    bool HLEngine::Initialize()
    {   
        this->graphicsSystem = std::make_unique<GraphicsSystem>(*this); 
        this->inputsSystem = std::make_unique<InputsSystem>(*this);
        this->soundsSystem = std::make_unique<SoundsSystem>(*this);
   
        this->soundsSystem->Initialize();

        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
            return false;
        }

        this->window = SDL_CreateWindow("HardLight Engine",800,600,SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN);

        if (!this->window)
        {
            std::cerr << "Window creation failed: " << SDL_GetError() << '\n';

            SDL_Quit();
            return false;
        }
        
        this->running = true;
        return true;
    }

    void HLEngine::MainLoop()
    {
        SDL_Event event;

        while (this->running)
        {
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_EVENT_QUIT)
                {
                    this->Quit();
                }
                this->inputsSystem->HandleEvent(event);
            }
        }        
    }

    void HLEngine::Terminate()
    {
        this->soundsSystem->Terminate();

        if (this->window)
        {
            SDL_DestroyWindow(this->window);
            this->window = nullptr;
        }
        SDL_Quit();
    }

    void HLEngine::Quit()
    {
        this->running = false;
    }
}