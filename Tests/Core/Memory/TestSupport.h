#pragma once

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
}

#define MEMORY_TEST(name) \
    static void name(); \
    static const ::Arcspan::Testing::TestCase registration_##name{#name, &name}; \
    static void name()

#define MEMORY_CHECK(expression) \
    ::Arcspan::Testing::Check(static_cast<bool>(expression), #expression, __FILE__, __LINE__)
