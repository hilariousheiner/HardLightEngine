#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>

#include <memory>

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

    private:
        SDL_Window *window;
        bool running = false;

        std::unique_ptr<GraphicsSystem> graphicsSystem;
        std::unique_ptr<InputsSystem> inputsSystem;
        std::unique_ptr<SoundsSystem> soundsSystem;
    };
}