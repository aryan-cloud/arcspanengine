#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>

namespace Arcspan
{
    class File
    {
    public:
        // Write creates or truncates a file. ReadWrite creates without truncating.
        enum class Mode { Read, Write, ReadWrite };
        enum class SeekOrigin { Begin, Current, End };

        File() noexcept = default;
        File(File&&) noexcept = default;
        File& operator=(File&&) noexcept = default;

        File(const File&) = delete;
        File& operator=(const File&) = delete;

        [[nodiscard]] static File Open(const std::filesystem::path& path, Mode mode);
        [[nodiscard]] bool IsOpen() const noexcept;
        void Close() noexcept;

        // Reads up to the requested size, returning zero at EOF.
        [[nodiscard]] std::size_t Read(std::span<std::byte> destination);
        // Throws if EOF arrives before the destination is filled.
        void ReadExact(std::span<std::byte> destination);
        void Write(std::span<const std::byte> source);
        [[nodiscard]] std::uint64_t Seek(std::int64_t offset, SeekOrigin origin = SeekOrigin::Begin);
        [[nodiscard]] std::uint64_t Tell() const;
        void Flush();

    private:
        struct HandleDeleter
        {
            void operator()(void* handle) const noexcept;
        };

        explicit File(void* nativeHandle) noexcept;

        std::unique_ptr<void, HandleDeleter> handle;
    };
}
