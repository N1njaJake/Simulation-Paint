#include "gpu.hpp"
#include <exception>
#include <iostream>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

int main()
{
    GLFWwindow* window = nullptr;
    Gpu gpu;
    try
    {
        window = initGLFW();
        gpu = initWebGPU(window);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    }

    while (!glfwWindowShouldClose(window))
    {
        //check for inputs
        glfwPollEvents();

        //resize handling
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (!resizeSurface(gpu, width, height)) continue; // minimized: skip the frame

        //get blank frame from surface and create a view for rendering
        wgpu::SurfaceTexture frame;
        gpu.surface.GetCurrentTexture(&frame);

        using Status = wgpu::SurfaceGetCurrentTextureStatus;
        if (frame.status == Status::Timeout) continue;   // no texture ready yet, try next frame
        if (frame.status == Status::Outdated)            // surface no longer matches the window
        {
            gpu.surface.Configure(&gpu.config);
            continue;
        }
        if (frame.status != Status::SuccessOptimal && frame.status != Status::SuccessSuboptimal)
        {
            std::cerr << "Surface lost or errored, stopping\n"; // Lost / Error: not recoverable here
            break;
        }

        wgpu::TextureView view = frame.texture.CreateView();

        //render pass descriptor
        wgpu::RenderPassColorAttachment color{};
        color.view = view;
        color.loadOp = wgpu::LoadOp::Clear;
        color.storeOp = wgpu::StoreOp::Store;
        color.clearValue = {0.1, 0.2, 0.3, 1.0};

        wgpu::RenderPassDescriptor pass{};
        pass.colorAttachmentCount = 1;
        pass.colorAttachments = &color;

        //create gpu instructions and submit them to the queue
        wgpu::CommandEncoder encoder = gpu.device.CreateCommandEncoder();
        encoder.BeginRenderPass(&pass).End();
        wgpu::CommandBuffer commands = encoder.Finish();
        gpu.device.GetQueue().Submit(1, &commands);

        //present the frame and process events
        gpu.surface.Present();
        gpu.instance.ProcessEvents();
    }

    gpu = {}; // release the surface (and the rest of WebGPU) before the window it belongs to
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
