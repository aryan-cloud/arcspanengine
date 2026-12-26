#include "ArcspanMemory.h"
#include "TestSupport.h"

#include <array>

using namespace Arcspan::Core::Memory;

MEMORY_TEST(MemoryOwnershipIndex)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *normal = nullptr;
    HeapFixed *fixed = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "index normal") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(fixed, 96, 19, "index pool", std::align_val_t{64}) == Mem::Code::OK);
    std::array<void *, 192> payloads{};
    for (size_t i = 0; i < payloads.size(); i += 2)
    {
        payloads[i] = ::operator new(8, normal, Mem::Align::Default, __FILE__, __LINE__);
        payloads[i + 1] = ::operator new[](11, std::align_val_t{64}, fixed, __FILE__, __LINE__);
    }

    // Exercise misses while the exact-address index contains many tracked blocks.
    int *ordinary = new int(27);
    void *aligned = ::operator new(128, std::align_val_t{128});
    Heap *owner = nullptr;
    MEMORY_CHECK(Mem::GetHeapByAddr(owner, ordinary) == Mem::Code::ERROR_Invalid_Addr);
    MEMORY_CHECK(Mem::GetHeapByAddr(owner, aligned) == Mem::Code::ERROR_Invalid_Addr);
    MEMORY_CHECK(*ordinary == 27);
    delete ordinary;
    ::operator delete(aligned, size_t{128}, std::align_val_t{128});

    Mem::Info info{};
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrNumAlloc == payloads.size());
    MEMORY_CHECK(info.CurrBytesUsed == 96 * (8 + 19));

    for (size_t i = 0; i < payloads.size(); i += 2)
    {
        ::operator delete(payloads[i], size_t{8});
    }
    MEMORY_CHECK(normal->GetTrackingHead() == nullptr);
    for (size_t i = 1; i < payloads.size(); i += 4)
    {
        ::operator delete[](payloads[i], std::align_val_t{64});
        payloads[i] = ::operator new[](11, std::align_val_t{64}, fixed, __FILE__, __LINE__);
    }
    for (size_t end = payloads.size(); end != 0; end -= 2)
    {
        ::operator delete[](payloads[end - 1], size_t{11}, std::align_val_t{64});
    }

    MEMORY_CHECK(fixed->GetTrackingHead() == nullptr);
    MEMORY_CHECK(Mem::DebugGetGlobalTrackingHead() == nullptr);
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrNumAlloc == 0);
    MEMORY_CHECK(info.CurrBytesUsed == 0);
    MEMORY_CHECK(info.PeakNumAlloc == payloads.size());
    MEMORY_CHECK(info.PeakBytesUsed == 96 * (8 + 19));
    MEMORY_CHECK(info.CurrAllocIndex == 240);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
