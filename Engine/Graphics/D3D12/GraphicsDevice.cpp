#include "Arcspan/GraphicsDevice.h"

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <cstdio>
#include <format>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <utility>

namespace
{
    using Microsoft::WRL::ComPtr;
    using Arcspan::GraphicsCapabilities;
    using Arcspan::GraphicsVersion;

    constexpr auto MinimumFeatureLevel = D3D_FEATURE_LEVEL_11_0;
    constexpr UINT NvidiaVendorId = 0x10DE;

    void CheckResult(HRESULT result, std::string_view operation)
    {
        if (FAILED(result))
        {
            throw std::runtime_error(std::format("{} failed (HRESULT 0x{:08X})", operation,
                                                 static_cast<unsigned long>(result)));
        }
    }

    void EnableDebugLayer()
    {
#ifdef _DEBUG
        // Enabling the layer after device creation can remove existing devices.
        static const HRESULT status = [] {
            ComPtr<ID3D12Debug> debug;
            const HRESULT result = D3D12GetDebugInterface(IID_PPV_ARGS(&debug));
            if (SUCCEEDED(result))
            {
                debug->EnableDebugLayer();
            }
            return result;
        }();
        if (FAILED(status))
        {
            std::fprintf(stderr, "D3D12 debug layer unavailable (HRESULT 0x%08lX). Install Windows Graphics Tools.\n",
                         static_cast<unsigned long>(status));
        }
#endif
    }

    ComPtr<IDXGIFactory6> CreateFactory()
    {
        ComPtr<IDXGIFactory6> factory;
        CheckResult(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)), "Create the DXGI 1.6 factory");
        return factory;
    }

    struct SelectedAdapter
    {
        ComPtr<IDXGIAdapter1> Adapter;
        DXGI_ADAPTER_DESC1 Description{};
    };

    SelectedAdapter SelectAdapter(IDXGIFactory6& factory)
    {
        SelectedAdapter fallback;
        for (UINT index = 0;; ++index)
        {
            ComPtr<IDXGIAdapter1> adapter;
            const HRESULT result = factory.EnumAdapterByGpuPreference(index, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                                      IID_PPV_ARGS(&adapter));
            if (result == DXGI_ERROR_NOT_FOUND)
            {
                break;
            }
            CheckResult(result, "Enumerate high-performance DXGI adapters");

            DXGI_ADAPTER_DESC1 description{};
            CheckResult(adapter->GetDesc1(&description), "Read the DXGI adapter description");
            // A null device output probes support without creating an ID3D12Device.
            if ((description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0 ||
                FAILED(D3D12CreateDevice(adapter.Get(), MinimumFeatureLevel, __uuidof(ID3D12Device), nullptr)))
            {
                continue;
            }

            if (description.VendorId == NvidiaVendorId && description.DedicatedVideoMemory > 0)
            {
                return {std::move(adapter), description};
            }
            if (!fallback.Adapter)
            {
                fallback = {std::move(adapter), description};
            }
        }

        if (!fallback.Adapter)
        {
            throw std::runtime_error("No hardware adapter supports Direct3D 12 feature level 11.0");
        }
        return fallback;
    }

    ComPtr<ID3D12Device> CreateDevice(IDXGIAdapter1& adapter)
    {
        ComPtr<ID3D12Device> device;
        CheckResult(D3D12CreateDevice(&adapter, MinimumFeatureLevel, IID_PPV_ARGS(&device)),
                    "Create the Direct3D 12 device");
        return device;
    }

    std::string ToUtf8(std::wstring_view text)
    {
        if (text.empty())
        {
            return {};
        }
        // DXGI adapter descriptions have at most 128 wide characters.
        const int size = static_cast<int>(text.size());
        const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), size, nullptr, 0,
                                               nullptr, nullptr);
        if (!length)
        {
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Convert GPU name");
        }
        std::string utf8(static_cast<std::size_t>(length), '\0');
        if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), size, utf8.data(), length,
                                 nullptr, nullptr))
        {
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Convert GPU name");
        }
        return utf8;
    }

    GraphicsVersion QueryShaderModel(ID3D12Device& device)
    {
        auto requested = D3D_HIGHEST_SHADER_MODEL;
        for (;;)
        {
            D3D12_FEATURE_DATA_SHADER_MODEL support{requested};
            const HRESULT result = device.CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &support, sizeof(support));
            if (SUCCEEDED(result))
            {
                const auto model = static_cast<unsigned int>(support.HighestShaderModel);
                return {model >> 4, model & 0xF};
            }

            // Older runtimes reject shader model values they do not recognize.
            if (result != E_INVALIDARG || requested == D3D_SHADER_MODEL_5_1)
            {
                CheckResult(result, "Query the Direct3D shader model");
            }
            requested = requested == D3D_SHADER_MODEL_6_0
                ? D3D_SHADER_MODEL_5_1
                : static_cast<D3D_SHADER_MODEL>(requested - 1);
        }
    }

    GraphicsCapabilities QueryCapabilities(ID3D12Device& device, const DXGI_ADAPTER_DESC1& description)
    {
        GraphicsCapabilities capabilities;
        capabilities.GpuName = ToUtf8(description.Description);
        capabilities.VendorId = description.VendorId;
        capabilities.DeviceId = description.DeviceId;
        capabilities.DedicatedVideoMemoryBytes = description.DedicatedVideoMemory;
        capabilities.SharedSystemMemoryBytes = description.SharedSystemMemory;

        constexpr D3D_FEATURE_LEVEL levels[] = {
            D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0,
            D3D_FEATURE_LEVEL_11_1, MinimumFeatureLevel
        };
        D3D12_FEATURE_DATA_FEATURE_LEVELS featureLevels{static_cast<UINT>(std::size(levels)), levels, {}};
        CheckResult(device.CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &featureLevels, sizeof(featureLevels)),
                    "Query the Direct3D feature level");
        const auto level = static_cast<unsigned int>(featureLevels.MaxSupportedFeatureLevel);
        capabilities.FeatureLevel = {level >> 12, (level >> 8) & 0xF};
        capabilities.ShaderModel = QueryShaderModel(device);

        D3D12_FEATURE_DATA_D3D12_OPTIONS5 rayTracing{};
        if (SUCCEEDED(device.CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &rayTracing, sizeof(rayTracing))))
        {
            const auto tier = static_cast<unsigned int>(rayTracing.RaytracingTier);
            capabilities.RayTracingTier = {tier / 10, tier % 10};
        }
        D3D12_FEATURE_DATA_D3D12_OPTIONS7 meshShaders{};
        if (SUCCEEDED(device.CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &meshShaders, sizeof(meshShaders))))
        {
            capabilities.MeshShaderTier = static_cast<unsigned int>(meshShaders.MeshShaderTier) / 10;
        }
        D3D12_FEATURE_DATA_D3D12_OPTIONS6 variableRateShading{};
        if (SUCCEEDED(device.CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS6, &variableRateShading,
                                                 sizeof(variableRateShading))))
        {
            capabilities.VariableRateShadingTier = static_cast<unsigned int>(variableRateShading.VariableShadingRateTier);
        }
        return capabilities;
    }
}

namespace Arcspan
{
    struct GraphicsDevice::Impl
    {
        Impl()
        {
            EnableDebugLayer();
            const auto factory = CreateFactory();
            const auto adapter = SelectAdapter(*factory.Get());
            device = CreateDevice(*adapter.Adapter.Get());
            capabilities = QueryCapabilities(*device.Get(), adapter.Description);
        }

        ComPtr<ID3D12Device> device;
        GraphicsCapabilities capabilities;
    };

    GraphicsDevice::GraphicsDevice() : impl(std::make_unique<Impl>()) {}
    GraphicsDevice::~GraphicsDevice() = default;

    const GraphicsCapabilities& GraphicsDevice::GetCapabilities() const noexcept
    {
        return impl->capabilities;
    }
}
