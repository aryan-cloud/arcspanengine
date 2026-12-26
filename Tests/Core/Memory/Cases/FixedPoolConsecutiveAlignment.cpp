#include "ArcspanMemory.h"
#include "TestSupport.h"

#include <array>

using namespace Arcspan::Core::Memory;
using Arcspan::Testing::IsAligned;

namespace
{
    void CheckPool(int capacity, size_t alignment)
    {
        HeapFixed *heap = nullptr;
        MEMORY_CHECK(Mem::FixedHeap(heap, 4, capacity, "odd capacity", std::align_val_t{alignment}) == Mem::Code::OK);
        std::array<void *, 4> payloads{};
        const size_t bytes = static_cast<size_t>(capacity);
        const size_t stride = ((sizeof(Block) + bytes + alignment - 1) / alignment) * alignment;
        for (size_t i = 0; i < payloads.size(); ++i)
        {
            void *payload = heap->Allocate(bytes, std::align_val_t{alignment}, __FILE__, __LINE__);
            payloads[i] = payload;
            MEMORY_CHECK(IsAligned(payload, alignment));
            MEMORY_CHECK(IsAligned(heap->GetTrackingHead(), alignof(Block)));
            std::memset(payload, static_cast<int>(i + 1), bytes);
        }
        for (size_t i = 0; i < payloads.size(); ++i)
        {
            auto *payload = static_cast<unsigned char *>(payloads[i]);
            MEMORY_CHECK(reinterpret_cast<uintptr_t>(payload) - reinterpret_cast<uintptr_t>(payloads.front()) == i * stride);
            for (size_t byte = 0; byte < bytes; ++byte)
            {
                MEMORY_CHECK(payload[byte] == i + 1);
            }
        }

        Heap::Info info{};
        heap->GetInfo(info);
        MEMORY_CHECK(info.TotalSize == 4 * bytes);
        MEMORY_CHECK(info.CurrBytesUsed == info.TotalSize);
        MEMORY_CHECK(info.CurrNumAlloc == 4);
        for (void *payload : payloads)
        {
            ::operator delete(payload, std::align_val_t{alignment});
        }
        heap->GetInfo(info);
        MEMORY_CHECK(info.CurrBytesUsed == 0);
        MEMORY_CHECK(info.PeakBytesUsed == info.TotalSize);
        MEMORY_CHECK(Mem::RemoveHeap(heap) == Mem::Code::OK);
    }
}

MEMORY_TEST(FixedPoolConsecutiveAlignment)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    constexpr std::array capacities{1, 3, 17, 63, 257};
    for (int capacity : capacities)
    {
        CheckPool(capacity, __STDCPP_DEFAULT_NEW_ALIGNMENT__);
        CheckPool(capacity, 64);
    }
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
