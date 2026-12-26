#pragma once 

#include "../ASystem.h"

namespace  HardLight
{
    class HLEngine;

    class SoundsSystem : public ASystem
    {
    public:
        SoundsSystem(HLEngine &hlEngine);
    };
}