#pragma once

#include "Arcspan/File.h"

namespace Arcspan
{
    class FileSystem
    {
    public:
        explicit FileSystem(const std::filesystem::path& baseDirectory);

        [[nodiscard]] const std::filesystem::path& GetBaseDirectory() const noexcept;
        // Joins a relative path to the base directory for this instance.
        [[nodiscard]] File Open(const std::filesystem::path& relativePath, File::Mode mode) const;

    private:
        std::filesystem::path baseDirectory;
    };
}
