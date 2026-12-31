#include "InputsSystem.h"

#include "../../HLEngine.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_oldnames.h>
#include <SDL3/SDL_gamepad.h>

namespace HardLight
{
    InputsSystem::InputsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { 
        SDL_InitSubSystem(SDL_INIT_EVENTS | SDL_INIT_GAMEPAD);

        this->pickGamepad();

        if(this->gamepad == nullptr)
        {
            SDL_Log("no gamepad found");
        }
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
        case SDL_EVENT_GAMEPAD_ADDED:
            if(this->gamepad == nullptr)
            {
                this->gamepad = SDL_OpenGamepad(event.gdevice.which);
                SDL_Log("gamepad added");
            }
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if(this->gamepad != nullptr && SDL_GetGamepadID(this->gamepad) == event.gdevice.which)
            {
                SDL_CloseGamepad(this->gamepad);
                this->gamepad = nullptr;
                SDL_Log("gamepad removed");
            }
            break;
        default:
            break;
        }
    }

    void InputsSystem::pickGamepad()
    {
        this->gamepad = nullptr;

        int count = 0;
        SDL_JoystickID* joysticks = SDL_GetGamepads(&count);

        for (int i = 0; i < count; i++)
        {
            if (SDL_IsGamepad(joysticks[i]))
            {
                gamepad = SDL_OpenGamepad(joysticks[i]);
                if (gamepad)
                {
                    break;
                }
            }
        }
        SDL_free(joysticks);
    }
}