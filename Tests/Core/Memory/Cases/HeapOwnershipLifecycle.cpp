#include "ArcspanMemory.h"
#include "TestSupport.h"

#include <type_traits>

using namespace Arcspan::Core::Memory;

namespace
{
    template<class T, class... Args>
    concept PubliclyNewable = requires(Args... args) { ::new T(args...); };

    static_assert(std::has_virtual_destructor_v<Heap>);
    static_assert(!std::is_destructible_v<Heap>);
    static_assert(!std::is_destructible_v<HeapNormal>);
    static_assert(!std::is_destructible_v<HeapFixed>);

    static_assert(!PubliclyNewable<Heap, HANDLE, size_t, const char *, Heap::Type>);
    static_assert(!PubliclyNewable<HeapNormal, HANDLE, size_t, const char *>);
    static_assert(!PubliclyNewable<HeapFixed, HANDLE, void *, size_t, size_t, size_t, size_t, const char *>);
}

MEMORY_TEST(HeapOwnershipLifecycle)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *normal = nullptr;
    HeapFixed *removed = nullptr;
    HeapFixed *remaining = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "normal") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(removed, 1, 17, "removed pool") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(remaining, 2, 23, "remaining pool") == Mem::Code::OK);
    removed->SetOverflowHeap(normal);
    remaining->SetOverflowHeap(normal);

    normal->Allocate(29, Mem::Align::Default, __FILE__, __LINE__);
    removed->Allocate(7, __FILE__, __LINE__);
    void *remainingBlock = remaining->Allocate(9, __FILE__, __LINE__);
    void *overflowBlock = removed->Allocate(11, __FILE__, __LINE__);
    MEMORY_CHECK(normal->GetTrackingHead()->GetUserBlock() == overflowBlock);

    Mem::Info info{};
    MEMORY_CHECK(Mem::RemoveHeap(removed) == Mem::Code::OK);
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrHeapCount == 2);
    MEMORY_CHECK(info.CurrNumAlloc == 3);
    MEMORY_CHECK(info.CurrBytesUsed == 29 + 23 + 11);
    MEMORY_CHECK(info.PeakBytesUsed == 29 + 17 + 23 + 11);
    MEMORY_CHECK(remaining->GetNextHeap() == normal);
    MEMORY_CHECK(normal->GetPreviousHeap() == remaining);
    MEMORY_CHECK(normal->GetTrackingHead()->GetUserBlock() == overflowBlock);

    MEMORY_CHECK(Mem::RemoveHeap(normal) == Mem::Code::OK);
    MEMORY_CHECK(remaining->GetOverflowHeap() == nullptr);
    MEMORY_CHECK(remaining->GetNextHeap() == nullptr);
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrHeapCount == 1);
    MEMORY_CHECK(info.CurrNumAlloc == 1);
    MEMORY_CHECK(info.CurrBytesUsed == 23);
    MEMORY_CHECK(Mem::DebugGetGlobalTrackingHead()->GetUserBlock() == remainingBlock);
    MEMORY_CHECK(Mem::ReleaseIfTracked(remainingBlock));
    MEMORY_CHECK(Mem::DebugGetGlobalTrackingHead() == nullptr);

    HeapNormal *newNormal = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(newNormal, 4096, "new normal") == Mem::Code::OK);
    remaining->SetOverflowHeap(newNormal);
    newNormal->Allocate(19, Mem::Align::Default, __FILE__, __LINE__);
    remaining->Allocate(5, __FILE__, __LINE__);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
    MEMORY_CHECK(Mem::DebugGetGlobalTrackingHead() == nullptr);
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::ERROR_Mem_Not_Initialized);

    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrHeapCount == 0);
    MEMORY_CHECK(info.CurrAllocIndex == 0);
    MEMORY_CHECK(info.PeakNumAlloc == 0);
    HeapNormal *reinitialized = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(reinitialized, 4096, "reinitialized") == Mem::Code::OK);
    void *fresh = reinitialized->Allocate(13, Mem::Align::Default, __FILE__, __LINE__);
    MEMORY_CHECK(reinitialized->GetTrackingHead()->GetAllocIndex() == 1);
    MEMORY_CHECK(Mem::ReleaseIfTracked(fresh));
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
