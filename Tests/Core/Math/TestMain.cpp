#include "TestSupport.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>

namespace
{
    const Arcspan::Math::Testing::TestCase* firstTest = nullptr;
    std::size_t checkCount = 0;

    struct CheckFailure {};
}

namespace Arcspan::Math::Testing
{
    TestCase::TestCase(const char* name, void (*run)()) noexcept
        : name(name), run(run), next(firstTest)
    {
        firstTest = this;
    }

    void Check(bool passed, const char* expression, const char* file, int line)
    {
        ++checkCount;
        if (!passed)
        {
            std::fprintf(stderr, "%s:%d: check failed: %s\n", file, line, expression);
            throw CheckFailure{};
        }
    }
}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::fprintf(stderr, "Usage: ArcspanMathTests <case-name>\n");
        return EXIT_FAILURE;
    }

    const Arcspan::Math::Testing::TestCase* test = firstTest;
    while (test != nullptr && std::strcmp(test->name, argv[1]) != 0)
    {
        test = test->next;
    }
    if (test == nullptr)
    {
        std::fprintf(stderr, "Unknown math test: %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    try
    {
        test->run();
    }
    catch (const CheckFailure&)
    {
        return EXIT_FAILURE;
    }
    catch (const std::exception& exception)
    {
        std::fprintf(stderr, "%s: %s\n", test->name, exception.what());
        return EXIT_FAILURE;
    }

    std::printf("%s passed (%zu checks)\n", test->name, checkCount);
    return EXIT_SUCCESS;
}
