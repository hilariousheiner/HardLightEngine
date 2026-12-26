#include "SoundsSystem.h"

#include "../../HLEngine.h"
#include <SDL3/SDL_init.h>

#include <cmath>

namespace  HardLight
{
    constexpr float FREQUENCY = 440.0f;
    constexpr float AMPLITUDE = 0.2f;

    static void audioCallback(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount);

    SoundsSystem::SoundsSystem(HLEngine &hlEngine)
        : ASystem(hlEngine)
    { 
        SDL_InitSubSystem(SDL_INIT_AUDIO);
    }

    bool SoundsSystem::Initialize()
    {
        const SDL_AudioSpec spec = 
        {
            SDL_AUDIO_F32,
            1,
            this->SampleRate
        };

        this->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,audioCallback, this);

        if (!this->stream)
        {
            SDL_Log("Audio initialization failed: %s", SDL_GetError());
            return false;
        }

        SDL_ResumeAudioStreamDevice(this->stream);
        return true;
    }

    void SoundsSystem::Terminate()
    {
        if(this->stream)
        {
            SDL_DestroyAudioStream(this->stream);
        }
    }

    void SoundsSystem::GenerateSamples(float* buffer, int sampleCount)
    {
        const double phaseIncrement = 2.0 * M_PI * FREQUENCY / this->SampleRate;

        for (int i = 0; i < sampleCount; i++)
        {
            buffer[i] = AMPLITUDE * std::sin(this->phase);

            this->phase += phaseIncrement;

            if (this->phase >= 2.0 * M_PI) 
            {
                this->phase -= 2.0 * M_PI;
            }
        }       
    }

    static void audioCallback(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount)
    {
        SoundsSystem* soundsSystem = static_cast<SoundsSystem*>(userdata);

        // Number of float samples requested.
        int sampleCount = additional_amount / sizeof(float);

        float* buffer = new float[sampleCount];

        soundsSystem->GenerateSamples(buffer, sampleCount);

        SDL_PutAudioStreamData(stream, buffer, sampleCount * sizeof(float));

        delete[] buffer;
    }
}