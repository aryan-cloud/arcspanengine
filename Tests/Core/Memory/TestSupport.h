#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Arcspan::Testing
{
    struct TestCase
    {
        TestCase(const char* name, void (*run)()) noexcept;

        const char* name;
        void (*run)();
        const TestCase* next;
    };

    void Check(bool passed, const char* expression, const char* file, int line);

    constexpr std::size_t DefaultFixedSlotStride(std::size_t capacity, std::size_t headerSize)
    {
        constexpr std::size_t alignment = __STDCPP_DEFAULT_NEW_ALIGNMENT__;
        return ((headerSize + capacity + alignment - 1) / alignment) * alignment;
    }

    inline bool IsAligned(const void* address, std::size_t alignment)
    {
        return reinterpret_cast<std::uintptr_t>(address) % alignment == 0;
    }
}

#define MEMORY_TEST(name) \
    static void name(); \
    static const ::Arcspan::Testing::TestCase registration_##name{#name, &name}; \
    static void name()

#define MEMORY_CHECK(expression) \
    ::Arcspan::Testing::Check(static_cast<bool>(expression), #expression, __FILE__, __LINE__)
