#pragma once
#include <webgpu/webgpu_cpp.h>

struct GLFWwindow; // forward declaration: we only pass pointers, so the full type isn't needed here

struct Gpu
{
    wgpu::Instance instance;
    wgpu::Adapter adapter;
    wgpu::Device device;
    wgpu::SurfaceConfiguration config; // config.format is the surface format; render pipelines need it later
    wgpu::Surface surface;
};

GLFWwindow* initGLFW();
Gpu initWebGPU(GLFWwindow* window);

// Reconfigures the surface if the size changed. Returns false if there is nothing to draw into (0x0, minimized).
bool resizeSurface(Gpu& gpu, int width, int height);
