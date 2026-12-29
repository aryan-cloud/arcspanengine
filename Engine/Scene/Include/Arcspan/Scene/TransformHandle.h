#pragma once

#include <cstdint>
#include <limits>

namespace Arcspan::Scene
{
    class TransformHierarchy;

    // Copyable identifier scoped to the hierarchy that issued it.
    class TransformHandle final
    {
    public:
        constexpr TransformHandle() noexcept = default;
        constexpr bool operator==(const TransformHandle&) const noexcept = default;
        // Indicates that a handle was issued. Use hierarchy.isValid() to check lifetime.
        explicit constexpr operator bool() const noexcept { return _owner != 0; }

    private:
        friend class TransformHierarchy;
        static constexpr auto invalidIndex = std::numeric_limits<std::uint32_t>::max();

        constexpr TransformHandle(std::uint64_t owner, std::uint32_t index, std::uint32_t generation) noexcept
            : _owner(owner), _index(index), _generation(generation) {}

        std::uint64_t _owner = 0;
        std::uint32_t _index = invalidIndex;
        std::uint32_t _generation = 0;
    };
}
