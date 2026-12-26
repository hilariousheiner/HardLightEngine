#pragma once 

#include "../ASystem.h"

namespace  HardLight
{
    class HLEngine;

    class SoundsSystem : public ASystem
    {
    public:
        SoundsSystem(HLEngine &hlEngine);
    
        bool Initialize() override;
        void Terminate() override;

        void GenerateSamples(float* buffer, int sampleCount);

        static constexpr int SampleRate = 48000;
    private:
        SDL_AudioStream* stream;
        double phase = 0.0;
    };
}