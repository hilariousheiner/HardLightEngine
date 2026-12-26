#pragma once 

#include "../ASystem.h"

namespace  HardLight
{
    class HLEngine;

    class SoundsSystem : public ASystem
    {
    public:
        SoundsSystem(HLEngine &hlEngine);
    
        void GenerateSamples(float* buffer, int sampleCount);

    private:
        double phase = 0.0;
    };
}