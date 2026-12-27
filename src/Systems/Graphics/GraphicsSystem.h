#pragma once

#include "../ASystem.h"
#include <SDL3/SDL_video.h>

namespace HardLight
{
    class HLEngine; 

    class GraphicsSystem : public ASystem
    {
    public:
        GraphicsSystem(HLEngine &hlEngine);

        bool Initialize() override;
        void Terminate() override;
    
    private:
        SDL_Window *window;
    };
}