#include <iostream>
#include <webgpu/webgpu_cpp.h>

int main()
{
    wgpu::Instance instance = wgpu::CreateInstance();
    std::cout << (instance ? "Dawn works" : "Instance creation failed") << "\n";
}