#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;

namespace
{
    struct alignas(64) SlotValue
    {
        unsigned char bytes[64]{};
    };
}

MEMORY_TEST(FixedPoolAlignedReuse)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapFixed *heap = nullptr;
    MEMORY_CHECK(Mem::FixedHeap(heap, 3, 65, "reuse", std::align_val_t{64}) == Mem::Code::OK);
    auto *first = new (heap, __FILE__, __LINE__) SlotValue;
    auto *middle = new (heap, __FILE__, __LINE__) SlotValue;
    auto *last = new (heap, __FILE__, __LINE__) SlotValue;
    first->bytes[63] = 17;
    last->bytes[63] = 29;
    const auto middleAddress = reinterpret_cast<uintptr_t>(middle);
    delete middle;

    auto *reused = new (heap, __FILE__, __LINE__) SlotValue;
    MEMORY_CHECK(reinterpret_cast<uintptr_t>(reused) == middleAddress);
    MEMORY_CHECK(Arcspan::Testing::IsAligned(reused, 64));
    MEMORY_CHECK(first->bytes[63] == 17);
    MEMORY_CHECK(last->bytes[63] == 29);
    MEMORY_CHECK(heap->GetTrackingHead()->GetAllocSize() == 65);
    Heap::Info info{};
    heap->GetInfo(info);
    MEMORY_CHECK(info.CurrNumAlloc == 3);
    MEMORY_CHECK(info.PeakNumAlloc == 3);
    MEMORY_CHECK(info.CurrBytesUsed == 195);

    delete reused;
    delete first;
    delete last;
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
