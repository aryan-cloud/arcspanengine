// Adapted from the PA4 file wrapper by Ed Keenan (2025).
#include "Arcspan/File.h"

#include <Windows.h>

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <system_error>

namespace
{
    [[noreturn]] void ThrowWindowsError(const char* operation)
    {
        const int error = static_cast<int>(GetLastError());
        throw std::system_error(error, std::system_category(), operation);
    }

    HANDLE RequireOpen(HANDLE handle, const char* operation)
    {
        if (!handle)
        {
            throw std::system_error(std::make_error_code(std::errc::bad_file_descriptor), operation);
        }
        return handle;
    }

    DWORD TransferSize(std::size_t remaining)
    {
        return static_cast<DWORD>(std::min(remaining, std::size_t{std::numeric_limits<DWORD>::max()}));
    }

    std::uint64_t SetPosition(HANDLE handle, std::int64_t offset, DWORD origin, const char* operation)
    {
        LARGE_INTEGER distance{};
        distance.QuadPart = offset;
        LARGE_INTEGER position{};
        if (!SetFilePointerEx(RequireOpen(handle, operation), distance, &position, origin))
        {
            ThrowWindowsError(operation);
        }
        return static_cast<std::uint64_t>(position.QuadPart);
    }
}

namespace Arcspan
{
    File::File(void* nativeHandle) noexcept : handle(nativeHandle) {}

    void File::HandleDeleter::operator()(void* nativeHandle) const noexcept
    {
        CloseHandle(nativeHandle);
    }

    File File::Open(const std::filesystem::path& path, Mode mode)
    {
        if (path.empty() || path.native().find(L'\0') != std::wstring::npos)
        {
            throw std::invalid_argument("File path must be nonempty and contain no embedded nulls");
        }

        DWORD access = 0;
        DWORD disposition = 0;
        switch (mode)
        {
        case Mode::Read:
            access = GENERIC_READ;
            disposition = OPEN_EXISTING;
            break;
        case Mode::Write:
            access = GENERIC_WRITE;
            disposition = CREATE_ALWAYS;
            break;
        case Mode::ReadWrite:
            access = GENERIC_READ | GENERIC_WRITE;
            disposition = OPEN_ALWAYS;
            break;
        default:
            throw std::invalid_argument("Invalid file open mode");
        }

        const HANDLE opened = CreateFileW(path.c_str(), access, FILE_SHARE_READ, nullptr, disposition,
                                         FILE_ATTRIBUTE_NORMAL, nullptr);
        if (opened == INVALID_HANDLE_VALUE)
        {
            const int error = static_cast<int>(GetLastError());
            throw std::filesystem::filesystem_error("Open file", path, {error, std::system_category()});
        }
        return File(opened);
    }

    bool File::IsOpen() const noexcept { return handle != nullptr; }
    void File::Close() noexcept { handle.reset(); }

    std::size_t File::Read(std::span<std::byte> destination)
    {
        const HANDLE opened = RequireOpen(handle.get(), "Read file");
        std::size_t total = 0;
        while (!destination.empty())
        {
            const DWORD requested = TransferSize(destination.size());
            DWORD read = 0;
            if (!ReadFile(opened, destination.data(), requested, &read, nullptr))
            {
                ThrowWindowsError("Read file");
            }
            total += read;
            if (read < requested)
            {
                break;
            }
            destination = destination.subspan(read);
        }
        return total;
    }

    void File::ReadExact(std::span<std::byte> destination)
    {
        if (Read(destination) != destination.size())
        {
            throw std::runtime_error("Reached end of file before reading the requested bytes");
        }
    }

    void File::Write(std::span<const std::byte> source)
    {
        const HANDLE opened = RequireOpen(handle.get(), "Write file");
        while (!source.empty())
        {
            const DWORD requested = TransferSize(source.size());
            DWORD written = 0;
            if (!WriteFile(opened, source.data(), requested, &written, nullptr))
            {
                ThrowWindowsError("Write file");
            }
            if (written == 0)
            {
                throw std::system_error(std::make_error_code(std::errc::io_error), "Write file made no progress");
            }
            source = source.subspan(written);
        }
    }

    std::uint64_t File::Seek(std::int64_t offset, SeekOrigin origin)
    {
        DWORD method = 0;
        switch (origin)
        {
        case SeekOrigin::Begin:
            if (offset < 0)
            {
                throw std::system_error(std::make_error_code(std::errc::invalid_argument), "Seek file");
            }
            method = FILE_BEGIN;
            break;
        case SeekOrigin::Current: method = FILE_CURRENT; break;
        case SeekOrigin::End: method = FILE_END; break;
        default: throw std::invalid_argument("Invalid file seek origin");
        }
        return SetPosition(handle.get(), offset, method, "Seek file");
    }

    std::uint64_t File::Tell() const
    {
        return SetPosition(handle.get(), 0, FILE_CURRENT, "Query file position");
    }

    void File::Flush()
    {
        if (!FlushFileBuffers(RequireOpen(handle.get(), "Flush file")))
        {
            ThrowWindowsError("Flush file");
        }
    }
}
