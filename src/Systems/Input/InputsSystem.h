#pragma once 

#include "../ASystem.h"

namespace HardLight
{
    class HLEngine;

    class InputsSystem : public ASystem
    {
    public:
        InputsSystem(HLEngine &hlEngine);

        void HandleEvent(SDL_Event &event);

    private:
        void pickGamepad();
        
        SDL_Gamepad *gamepad = nullptr;
    };
} 