#include "ASystem.h"
#include "../HLEngine.h"

namespace HardLight
{
    ASystem::ASystem(HLEngine &hlEngine)
        : hlEngine(hlEngine)
    { }

    void ASystem::HandleEvent(SDL_Event& event)
    { }
}