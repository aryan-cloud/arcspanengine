#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;

MEMORY_TEST(MemoryHeapCleanup)
{
    auto *ordinary = new int(73);
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *normal = nullptr;
    HeapFixed *fixed = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "cleanup overflow") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(fixed, 1, 17, "cleanup pool", std::align_val_t{64}) == Mem::Code::OK);
    fixed->SetOverflowHeap(normal);

    void *local = fixed->Allocate(11, std::align_val_t{64}, __FILE__, __LINE__);
    void *overflow = fixed->Allocate(11, std::align_val_t{64}, __FILE__, __LINE__);
    MEMORY_CHECK(normal->GetTrackingHead()->GetUserBlock() == overflow);
    MEMORY_CHECK(Mem::RemoveHeap(normal) == Mem::Code::OK);
    MEMORY_CHECK(fixed->GetOverflowHeap() == nullptr);
    MEMORY_CHECK(Mem::DebugGetGlobalTrackingHead()->GetUserBlock() == local);

    bool failed = false;
    try
    {
        fixed->Allocate(11, std::align_val_t{64}, __FILE__, __LINE__);
    }
    catch (const std::bad_alloc&)
    {
        failed = true;
    }
    MEMORY_CHECK(failed);

    Mem::Info info{};
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrHeapCount == 1);
    MEMORY_CHECK(info.CurrNumAlloc == 1);
    MEMORY_CHECK(info.CurrBytesUsed == 17);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
    MEMORY_CHECK(Mem::DebugGetGlobalTrackingHead() == nullptr);

    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrAllocIndex == 0);
    MEMORY_CHECK(info.CurrHeapCount == 0);
    MEMORY_CHECK(*ordinary == 73);
    delete ordinary;
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
