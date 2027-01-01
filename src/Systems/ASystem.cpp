#include "ASystem.h"

#include "../HLEngine.h"

namespace HardLight
{
    ASystem::ASystem(HLEngine &hlEngine)
        : hlEngine(hlEngine)
    { }

    bool ASystem::Initialize() { return true; }
    void ASystem::HandleEvent(SDL_Event& event) {}
    void ASystem::Render() {}        
    void ASystem::Terminate() {}
}