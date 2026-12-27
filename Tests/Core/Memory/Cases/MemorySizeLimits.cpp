#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;

MEMORY_TEST(MemorySizeLimits)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapFixed *fixed = nullptr;
    MEMORY_CHECK(Mem::FixedHeap(fixed, 2, 23, "invalid", std::align_val_t{24}) == Mem::Code::ERROR_Heap_Create);
    MEMORY_CHECK(fixed == nullptr);
    constexpr auto tooLarge = std::align_val_t{SIZE_MAX / 2 + 1};
    MEMORY_CHECK(Mem::FixedHeap(fixed, 2, 23, "overflow", tooLarge) == Mem::Code::ERROR_Heap_Create);
    MEMORY_CHECK(fixed == nullptr);

    HeapNormal *normal = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "limits") == Mem::Code::OK);
    bool failed = false;
    try
    {
        normal->Allocate(SIZE_MAX, Mem::Align::Byte_256, __FILE__, __LINE__);
    }
    catch (const std::bad_alloc&)
    {
        failed = true;
    }
    MEMORY_CHECK(failed);
    MEMORY_CHECK(normal->GetTrackingHead() == nullptr);
    Mem::Info info{};
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrHeapCount == 1);
    MEMORY_CHECK(info.CurrAllocIndex == 0);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
