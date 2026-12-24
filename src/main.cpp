#include "HLEngine.h"

int main(int argc, char* argv[])
{
    HardLight::HLEngine hlEngine; 

    if(!hlEngine.Init())
    {
        return 1;
    }
    hlEngine.Run();
    hlEngine.Quit();
    return 0;
}