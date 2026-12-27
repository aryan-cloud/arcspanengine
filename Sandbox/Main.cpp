#include "Arcspan/GraphicsDevice.h"
#include "Arcspan/Window.h"

#include <cstdlib>
#include <exception>
#include <format>
#include <iostream>
#include <string>

namespace
{
    std::string FormatTier(unsigned int tier)
    {
        return tier == 0 ? "Unsupported" : std::format("Tier {}", tier);
    }

    void PrintCapabilities(const Arcspan::GraphicsCapabilities& capabilities)
    {
        constexpr double BytesPerMiB = 1024.0 * 1024.0;
        const auto rayTracing = capabilities.RayTracingTier;
        std::cout << std::format(
            "GPU             {}\n"
            "Vendor ID       0x{:04X}\n"
            "Device ID       0x{:04X}\n"
            "Dedicated VRAM  {:.0f} MiB\n"
            "Shared memory   {:.0f} MiB\n"
            "Feature level   {}.{}\n"
            "Shader model    {}.{}\n"
            "Ray tracing     {}\n"
            "Mesh shaders    {}\n"
            "VRS             {}\n",
            capabilities.GpuName, capabilities.VendorId, capabilities.DeviceId,
            static_cast<double>(capabilities.DedicatedVideoMemoryBytes) / BytesPerMiB,
            static_cast<double>(capabilities.SharedSystemMemoryBytes) / BytesPerMiB,
            capabilities.FeatureLevel.Major, capabilities.FeatureLevel.Minor,
            capabilities.ShaderModel.Major, capabilities.ShaderModel.Minor,
            rayTracing.Major == 0 ? "Unsupported" : std::format("Tier {}.{}", rayTracing.Major, rayTracing.Minor),
            FormatTier(capabilities.MeshShaderTier), FormatTier(capabilities.VariableRateShadingTier)) << std::flush;
    }
}

int main()
{
    try
    {
        Arcspan::Window window("Arcspan Engine", 1280, 720);
        const Arcspan::GraphicsDevice device;
        PrintCapabilities(device.GetCapabilities());

        while (window.ProcessEvents())
        {
        }
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Arcspan Sandbox failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
