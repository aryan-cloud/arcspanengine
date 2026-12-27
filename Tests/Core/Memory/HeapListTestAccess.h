#pragma once

#include "Mem.h"

#include <cassert>

namespace Arcspan::Testing
{
    struct HeapListTestAccess
    {
        static const Core::Memory::Heap *Head() noexcept
        {
            const auto *manager = Core::Memory::Mem::psMem;
            assert(manager != nullptr);
            return manager == nullptr ? nullptr : manager->poHead;
        }
    };
}
