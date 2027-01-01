#pragma once 

#include <SDL3/SDL.h>

namespace HardLight
{
    class HLEngine; 

    class ASystem 
    {
    public:
        ASystem(HLEngine &hlEngine);
        virtual ~ASystem() = default;

        virtual bool Initialize();
        virtual void HandleEvent(SDL_Event& event);
        virtual void Render();
        virtual void Terminate(); 

    protected: 
        HLEngine &hlEngine;
    };
}