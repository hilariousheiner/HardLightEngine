#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>

namespace HardLight
{
    class HLEngine
    {
    public:
        bool Initialize();
        void MainLoop();
        void Terminate();

    private:
        SDL_Window *window;
        bool running = false;
    };
}