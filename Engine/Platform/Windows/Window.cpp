#include "Arcspan/Window.h"

#include <Windows.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>

namespace
{
    constexpr wchar_t WindowClassName[] = L"Arcspan.Window";
    constexpr DWORD WindowStyle = WS_OVERLAPPEDWINDOW;

    [[noreturn]] void ThrowWindowsError(const char* operation)
    {
        const auto error = static_cast<int>(GetLastError());
        throw std::system_error(error, std::system_category(), operation);
    }

    std::wstring ToWideTitle(std::string_view title)
    {
        if (title.empty())
        {
            return {};
        }
        if (title.size() > std::numeric_limits<int>::max() || title.find('\0') != std::string_view::npos)
        {
            throw std::invalid_argument("Window title must be UTF-8 text without embedded nulls");
        }

        const auto size = static_cast<int>(title.size());
        const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, title.data(), size, nullptr, 0);
        if (length == 0)
        {
            ThrowWindowsError("Convert UTF-8 window title");
        }

        std::wstring wideTitle(static_cast<std::size_t>(length), L'\0');
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, title.data(), size, wideTitle.data(), length) == 0)
        {
            ThrowWindowsError("Convert UTF-8 window title");
        }
        return wideTitle;
    }

    class WindowClass
    {
    public:
        explicit WindowClass(WNDPROC procedure) : instance(GetModuleHandleW(nullptr))
        {
            if (!instance)
            {
                ThrowWindowsError("Get the window module handle");
            }
            WNDCLASSEXW description{};
            description.cbSize = sizeof(description);
            description.lpfnWndProc = procedure;
            description.hInstance = instance;
            description.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            description.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
            description.lpszClassName = WindowClassName;
            if (!RegisterClassExW(&description))
            {
                ThrowWindowsError("Register the Arcspan window class");
            }
        }

        ~WindowClass() { UnregisterClassW(WindowClassName, instance); }

        const HINSTANCE instance;
    };
}

namespace Arcspan
{
    struct Window::Impl
    {
        Impl(std::string_view title, int clientWidth, int clientHeight)
        {
            if (clientWidth <= 0 || clientHeight <= 0)
            {
                throw std::invalid_argument("Window client dimensions must be positive");
            }

            RECT frame{};
            if (!AdjustWindowRectEx(&frame, WindowStyle, FALSE, 0))
            {
                ThrowWindowsError("Calculate the Arcspan window frame size");
            }
            const auto outerWidth = static_cast<std::int64_t>(clientWidth) + frame.right - frame.left;
            const auto outerHeight = static_cast<std::int64_t>(clientHeight) + frame.bottom - frame.top;
            if (outerWidth > std::numeric_limits<int>::max() || outerHeight > std::numeric_limits<int>::max())
            {
                throw std::invalid_argument("Window dimensions exceed Win32 limits");
            }

            const std::wstring wideTitle = ToWideTitle(title);
            static const WindowClass windowClass(WindowProcedure);
            if (!CreateWindowExW(0, WindowClassName, wideTitle.c_str(), WindowStyle, CW_USEDEFAULT, CW_USEDEFAULT,
                                 static_cast<int>(outerWidth), static_cast<int>(outerHeight), nullptr, nullptr,
                                 windowClass.instance, this))
            {
                ThrowWindowsError("Create the Arcspan window");
            }

            UpdateClientSize();
            ShowWindow(handle, SW_SHOW);
        }

        ~Impl()
        {
            if (handle)
            {
                DestroyWindow(handle);
            }
        }

        void UpdateClientSize() noexcept
        {
            RECT client{};
            if (GetClientRect(handle, &client))
            {
                width = client.right - client.left;
                height = client.bottom - client.top;
            }
        }

        static LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) noexcept
        {
            auto* state = reinterpret_cast<Impl*>(GetWindowLongPtrW(window, GWLP_USERDATA));
            if (message == WM_NCCREATE)
            {
                const auto* creation = reinterpret_cast<const CREATESTRUCTW*>(lParam);
                state = static_cast<Impl*>(creation->lpCreateParams);
                SetLastError(ERROR_SUCCESS);
                if (SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state)) == 0 &&
                    GetLastError() != ERROR_SUCCESS)
                {
                    return FALSE;
                }
                state->handle = window;
            }

            if (state && message == WM_SIZE)
            {
                if (wParam == SIZE_MINIMIZED)
                {
                    state->width = 0;
                    state->height = 0;
                }
                else
                {
                    state->UpdateClientSize();
                }
            }
            if (state && message == WM_NCDESTROY)
            {
                SetWindowLongPtrW(window, GWLP_USERDATA, 0);
                state->handle = nullptr;
                state->width = 0;
                state->height = 0;
                if (state->waitingForMessage)
                {
                    // A sent close can destroy the window inside GetMessage without a queued message.
                    PostThreadMessageW(GetCurrentThreadId(), WM_NULL, 0, 0);
                }
            }
            return DefWindowProcW(window, message, wParam, lParam);
        }

        HWND handle = nullptr;
        int width = 0;
        int height = 0;
        bool waitingForMessage = false;
    };

    Window::Window(std::string_view utf8Title, int clientWidth, int clientHeight)
        : impl(std::make_unique<Impl>(utf8Title, clientWidth, clientHeight))
    {
    }

    Window::~Window() = default;

    bool Window::ProcessEvents()
    {
        if (!impl->handle)
        {
            return false;
        }

        MSG message{};
        impl->waitingForMessage = true;
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        impl->waitingForMessage = false;
        if (result == -1)
        {
            ThrowWindowsError("Read a Win32 window message");
        }
        if (result == 0)
        {
            return false;
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);
        return impl->handle != nullptr;
    }

    int Window::GetClientWidth() const noexcept { return impl->width; }
    int Window::GetClientHeight() const noexcept { return impl->height; }
}
