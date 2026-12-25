#include "HLEngine.h"

int main(int argc, char* argv[])
{
    HardLight::HLEngine hlEngine; 

    if(!hlEngine.Initialize())
    {
        return 1;
    }
    hlEngine.MainLoop();
    hlEngine.Terminate();
    return 0;
}