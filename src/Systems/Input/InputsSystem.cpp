#include "InputsSystem.h"

#include "../../HLEngine.h"

#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_oldnames.h>

namespace HardLight
{
    InputsSystem::InputsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { 
        SDL_InitSubSystem(SDL_INIT_EVENTS | SDL_INIT_GAMEPAD);
    }

    void InputsSystem::HandleEvent(SDL_Event& event)
    {
        switch(event.type)
        {
        case SDL_EVENT_KEY_DOWN:
            if(event.key.key == SDLK_ESCAPE)
            {
                this->hlEngine.Quit();
            }
            break;
        default:
            break;
        }
    }
}