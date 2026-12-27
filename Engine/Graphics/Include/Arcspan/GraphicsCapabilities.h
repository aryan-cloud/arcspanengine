#pragma once

#include <cstdint>
#include <string>

namespace Arcspan
{
    struct GraphicsVersion
    {
        unsigned int Major = 0;
        unsigned int Minor = 0;
    };

    struct GraphicsCapabilities
    {
        std::string GpuName;
        std::uint32_t VendorId = 0;
        std::uint32_t DeviceId = 0;
        std::uint64_t DedicatedVideoMemoryBytes = 0;
        std::uint64_t SharedSystemMemoryBytes = 0;
        GraphicsVersion FeatureLevel;
        GraphicsVersion ShaderModel;

        // An optional capability with tier zero is unsupported.
        GraphicsVersion RayTracingTier;
        unsigned int MeshShaderTier = 0;
        unsigned int VariableRateShadingTier = 0;
    };
}
