#include "InputsSystem.h"

#include "../../HLEngine.h"

namespace HardLight
{
    InputsSystem::InputsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { 
        SDL_InitSubSystem(SDL_INIT_EVENTS | SDL_INIT_GAMEPAD);
    }
}