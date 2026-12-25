#pragma once 

namespace HardLight
{
    class HLEngine; 

    class ASystem 
    {
    public:
        ASystem(HLEngine &hlEngine);
        virtual ~ASystem() = default;
    
    protected: 
        HLEngine &hlEngine;
    };
}