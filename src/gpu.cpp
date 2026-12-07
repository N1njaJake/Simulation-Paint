#include "gpu.hpp"
#include <webgpu/webgpu_cpp_print.h>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h> // glfwGetWin32Window, and <windows.h> for GetModuleHandle

GLFWwindow* initGLFW() {
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); // no OpenGL, we use WebGPU
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Simulation Paint", nullptr, nullptr);
    if (!window) {
        glfwTerminate(); // glfwInit succeeded, so undo it before bailing out
        throw std::runtime_error("Failed to create window");
    }
    return window;
}

Gpu initWebGPU(GLFWwindow* window) {
    Gpu gpu;
    // 1. Instance, with waiting enabled
    wgpu::InstanceFeatureName features[] = { wgpu::InstanceFeatureName::TimedWaitAny };
    wgpu::InstanceDescriptor instanceDesc{};
    instanceDesc.requiredFeatureCount = std::size(features);
    instanceDesc.requiredFeatures = features;
    gpu.instance = wgpu::CreateInstance(&instanceDesc);
    if (!gpu.instance) throw std::runtime_error("Failed to create instance");

    // 2. Surface for the window. Created before the adapter so we can ask for one that can present to it.
    wgpu::SurfaceSourceWindowsHWND hwndSource{};
    hwndSource.hwnd = glfwGetWin32Window(window);
    hwndSource.hinstance = GetModuleHandle(nullptr);
    wgpu::SurfaceDescriptor surfaceDesc{};
    surfaceDesc.nextInChain = &hwndSource;
    gpu.surface = gpu.instance.CreateSurface(&surfaceDesc);
    if (!gpu.surface) throw std::runtime_error("Failed to create surface");

    // 3. Adapter: ask for the fast GPU that can draw to our surface, then wait for the answer
    wgpu::RequestAdapterOptions adapterOpts{};
    adapterOpts.powerPreference = wgpu::PowerPreference::HighPerformance;
    adapterOpts.compatibleSurface = gpu.surface;

    wgpu::Future adapterFuture = gpu.instance.RequestAdapter(
        &adapterOpts, wgpu::CallbackMode::WaitAnyOnly,
        [&](wgpu::RequestAdapterStatus status, wgpu::Adapter result, wgpu::StringView message) {
            if (status != wgpu::RequestAdapterStatus::Success) {
                std::cerr << "Adapter failed: " << std::string_view(message) << "\n";
                return;
            }
            gpu.adapter = std::move(result);
        });
    if (gpu.instance.WaitAny(adapterFuture, UINT64_MAX) != wgpu::WaitStatus::Success)
        throw std::runtime_error("Waiting for adapter failed");
    if (!gpu.adapter) throw std::runtime_error("Failed to get adapter");

    wgpu::AdapterInfo info;
    gpu.adapter.GetInfo(&info);
    std::cout << "GPU: " << std::string_view(info.device) << "\n";
    std::cout << "Backend: " << info.backendType << "\n";

    // 4. Device, with error printing
    wgpu::DeviceDescriptor deviceDesc{};
    deviceDesc.SetUncapturedErrorCallback(
        [](const wgpu::Device&, wgpu::ErrorType type, wgpu::StringView message) {
            std::cerr << "WebGPU error (" << type << "): " << std::string_view(message) << "\n";
        });
    deviceDesc.SetDeviceLostCallback(
        wgpu::CallbackMode::AllowSpontaneous,
        [](const wgpu::Device&, wgpu::DeviceLostReason reason, wgpu::StringView message) {
            // Destroyed / CallbackCancelled happen on normal shutdown, not worth printing.
            if (reason == wgpu::DeviceLostReason::Destroyed ||
                reason == wgpu::DeviceLostReason::CallbackCancelled) return;
            std::cerr << "Device lost (" << reason << "): " << std::string_view(message) << "\n";
        });

    wgpu::Future deviceFuture = gpu.adapter.RequestDevice(
        &deviceDesc, wgpu::CallbackMode::WaitAnyOnly,
        [&](wgpu::RequestDeviceStatus status, wgpu::Device result, wgpu::StringView message) {
            if (status != wgpu::RequestDeviceStatus::Success) {
                std::cerr << "Device failed: " << std::string_view(message) << "\n";
                return;
            }
            gpu.device = std::move(result);
        });
    if (gpu.instance.WaitAny(deviceFuture, UINT64_MAX) != wgpu::WaitStatus::Success)
        throw std::runtime_error("Waiting for device failed");
    if (!gpu.device) throw std::runtime_error("Failed to get device");

    // 5. Configure the surface: pick a format and match the window's size in pixels
    wgpu::SurfaceCapabilities caps;
    if (gpu.surface.GetCapabilities(gpu.adapter, &caps) != wgpu::Status::Success)
        throw std::runtime_error("Failed to get surface capabilities");
    if (caps.formatCount == 0) throw std::runtime_error("Surface supports no formats");

    gpu.config.device = gpu.device;
    gpu.config.format = caps.formats[0];
    gpu.config.presentMode = wgpu::PresentMode::Fifo; // vsync

    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height); // pixels, not screen coordinates
    resizeSurface(gpu, width, height);

    std::cout << "Device ready\n";
    return gpu;
}

bool resizeSurface(Gpu& gpu, int width, int height) {
    if (width <= 0 || height <= 0) return false; // a surface can't be 0x0

    uint32_t w = static_cast<uint32_t>(width);
    uint32_t h = static_cast<uint32_t>(height);
    if (w != gpu.config.width || h != gpu.config.height) {
        gpu.config.width = w;
        gpu.config.height = h;
        gpu.surface.Configure(&gpu.config);
    }
    return true;
}
