#include "SoundsSystem.h"

#include "../../HLEngine.h"
#include <SDL3/SDL_init.h>

namespace  HardLight
{
    SoundsSystem::SoundsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { 
        SDL_InitSubSystem(SDL_INIT_AUDIO);
    }
}