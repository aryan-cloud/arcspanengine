#pragma once

#include "Arcspan/GraphicsCapabilities.h"

#include <memory>

namespace Arcspan
{
    class GraphicsDevice
    {
    public:
        GraphicsDevice();
        ~GraphicsDevice();

        GraphicsDevice(const GraphicsDevice&) = delete;
        GraphicsDevice& operator=(const GraphicsDevice&) = delete;

        [[nodiscard]] const GraphicsCapabilities& GetCapabilities() const noexcept;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
