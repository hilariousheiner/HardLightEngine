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
                
        void Render() override;
        
        void Terminate() override;

    private:
        static constexpr uint32_t Width = 800;
        static constexpr uint32_t Height = 600;

        SDL_Window *window;
    };
}