#pragma once
#include <webgpu/webgpu_cpp.h>

struct Gpu
{
    wgpu::Instance instance;
    wgpu::Adapter adapter;
    wgpu::Device device;
};

Gpu initWebGPU();
