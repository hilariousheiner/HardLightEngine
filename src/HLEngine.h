#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>

namespace  HardLight
{
    class HLEngine
    {
    public:
        bool Init();
        void Run();
        void Quit();

    private:
        SDL_Window *window;
        bool running = false;
    };
}