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

        virtual void HandleEvent(SDL_Event& event);
    protected: 
        HLEngine &hlEngine;
    };
}