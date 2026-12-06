#include "gpu.hpp"
#include <exception>
#include <iostream>

int main()
{
    try
    {
        Gpu gpu = initWebGPU();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
