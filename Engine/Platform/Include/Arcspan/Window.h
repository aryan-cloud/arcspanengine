#pragma once

#include <memory>
#include <string_view>

namespace Arcspan
{
    class Window
    {
    public:
        Window(std::string_view utf8Title, int clientWidth, int clientHeight);
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        // Call on the creating thread. Waits for a message when idle.
        [[nodiscard]] bool ProcessEvents();
        [[nodiscard]] int GetClientWidth() const noexcept;
        [[nodiscard]] int GetClientHeight() const noexcept;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
