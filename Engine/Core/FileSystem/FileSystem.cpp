#include "Arcspan/FileSystem.h"

#include <stdexcept>

namespace Arcspan
{
    FileSystem::FileSystem(const std::filesystem::path& directory)
    {
        using Path = std::filesystem::path;
        if (directory.empty() || directory.native().find(Path::value_type{}) != Path::string_type::npos)
        {
            throw std::invalid_argument("File-system base directory must be a nonempty path without embedded nulls");
        }
        baseDirectory = std::filesystem::absolute(directory);
    }

    const std::filesystem::path& FileSystem::GetBaseDirectory() const noexcept
    {
        return baseDirectory;
    }

    File FileSystem::Open(const std::filesystem::path& relativePath, File::Mode mode) const
    {
        if (relativePath.empty() || relativePath.has_root_path())
        {
            throw std::invalid_argument("FileSystem::Open requires a nonempty relative path");
        }

        const auto normalized = relativePath.lexically_normal();
        if (normalized.has_root_path())
        {
            throw std::invalid_argument("Normalized path must remain relative");
        }

        for (const auto& component : normalized)
        {
            if (component == std::filesystem::path(".."))
            {
                throw std::invalid_argument("FileSystem::Open path escapes its base directory");
            }
        }

        // This is lexical validation only; symbolic links and Windows junctions
        // can still redirect the resolved path outside the base directory.
        return File::Open(baseDirectory / normalized, mode);
    }
}
