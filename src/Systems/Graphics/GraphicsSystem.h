#pragma once

#include "../ASystem.h"

namespace HardLight
{
    class HLEngine; 

    class GraphicsSystem : public ASystem
    {
    public:
        GraphicsSystem(HLEngine &hlEngine);
    };
}