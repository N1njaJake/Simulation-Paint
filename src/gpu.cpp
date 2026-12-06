#include "gpu.hpp"
#include <webgpu/webgpu_cpp_print.h>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>

Gpu initWebGPU() {
    Gpu gpu;
    // 1. Instance, with waiting enabled
    wgpu::InstanceFeatureName features[] = { wgpu::InstanceFeatureName::TimedWaitAny };
    wgpu::InstanceDescriptor instanceDesc{};
    instanceDesc.requiredFeatureCount = std::size(features);
    instanceDesc.requiredFeatures = features;
    gpu.instance = wgpu::CreateInstance(&instanceDesc);
    if (!gpu.instance) throw std::runtime_error("Failed to create instance");

    // 2. Adapter: ask for the fast GPU, then wait for the answer
    wgpu::RequestAdapterOptions adapterOpts{};
    adapterOpts.powerPreference = wgpu::PowerPreference::HighPerformance;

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

    // 3. Device, with error printing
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

    std::cout << "Device ready\n";
    return gpu;
}
