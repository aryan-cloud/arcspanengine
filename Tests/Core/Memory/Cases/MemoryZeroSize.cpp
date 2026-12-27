#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;
using Arcspan::Testing::IsAligned;

MEMORY_TEST(MemoryZeroSize)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *normal = nullptr;
    HeapFixed *fixed = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "zero") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(fixed, 1, 3, "zero pool", std::align_val_t{128}) == Mem::Code::OK);
    const auto aligned = std::align_val_t{128};

    void *ordinary = ::operator new(0);
    void *ordinaryAligned = ::operator new[](0, aligned, std::nothrow);
    void *first = ::operator new(0, aligned, normal, Mem::Align::Default, __FILE__, __LINE__);
    void *second = ::operator new[](0, aligned, normal, Mem::Align::Default, __FILE__, __LINE__);
    void *pooled = ::operator new(0, aligned, fixed, __FILE__, __LINE__);
    MEMORY_CHECK(ordinary != nullptr);
    MEMORY_CHECK(ordinaryAligned != nullptr && IsAligned(ordinaryAligned, 128));
    MEMORY_CHECK(first != second);
    MEMORY_CHECK(IsAligned(first, 128) && IsAligned(second, 128) && IsAligned(pooled, 128));

    Mem::Info info{};
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrNumAlloc == 3);
    MEMORY_CHECK(info.CurrBytesUsed == 3);
    MEMORY_CHECK(normal->GetTrackingHead()->GetAllocSize() == 0);
    MEMORY_CHECK(fixed->GetTrackingHead()->GetAllocSize() == 3);

    ::operator delete(ordinary, size_t{0});
    ::operator delete[](ordinaryAligned, aligned);
    ::operator delete(first, aligned);
    ::operator delete[](second, size_t{0}, aligned);
    ::operator delete(pooled, size_t{0}, aligned);
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrNumAlloc == 0);
    MEMORY_CHECK(info.CurrBytesUsed == 0);
    MEMORY_CHECK(info.PeakBytesUsed == 3);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
