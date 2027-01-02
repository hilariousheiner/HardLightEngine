#include "HLEngine.h"
#include "Managers/VulkanManager.h"

#include <memory>

namespace  HardLight
{
    bool HLEngine::Initialize()
    {   
        this->graphicsSystem = std::make_unique<GraphicsSystem>(*this); 
        this->inputsSystem = std::make_unique<InputsSystem>(*this);
        this->soundsSystem = std::make_unique<SoundsSystem>(*this);
   
        this->graphicsSystem->Initialize();
        this->soundsSystem->Initialize();
        
        this->running = true;
        return true;
    }

    VulkanManager* HLEngine::GetVulkanManager()
    {
        return &this->vulkanManager;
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

            this->graphicsSystem->Render();
        }        
    }

    void HLEngine::Terminate()
    {
        this->vulkanManager.WaitIdle();
        this->graphicsSystem->Terminate();
        this->soundsSystem->Terminate();
        SDL_Quit();
    }

    void HLEngine::Quit()
    {
        this->running = false;
    }
}