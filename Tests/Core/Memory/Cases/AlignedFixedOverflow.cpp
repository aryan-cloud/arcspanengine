#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;
using Arcspan::Testing::IsAligned;

namespace
{
    struct alignas(64) LocalValue { unsigned char bytes[64]{}; };
    struct alignas(128) OverflowValue { unsigned char bytes[128]{}; };
}

MEMORY_TEST(AlignedFixedOverflow)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *normal = nullptr;
    HeapFixed *fixed = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "overflow") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(fixed, 1, 129, "fixed", std::align_val_t{64}) == Mem::Code::OK);
    fixed->SetOverflowHeap(normal);

    auto *tooAligned = new (fixed, __FILE__, __LINE__) OverflowValue;
    MEMORY_CHECK(IsAligned(tooAligned, 128));
    MEMORY_CHECK(normal->GetTrackingHead()->GetUserBlock() == tooAligned);
    MEMORY_CHECK(fixed->GetTrackingHead() == nullptr);

    auto *local = new (fixed, __FILE__, __LINE__) LocalValue;
    auto *full = new (fixed, __FILE__, __LINE__) LocalValue;
    MEMORY_CHECK(IsAligned(local, 64));
    MEMORY_CHECK(IsAligned(full, 64));
    MEMORY_CHECK(fixed->GetTrackingHead()->GetUserBlock() == local);
    MEMORY_CHECK(normal->GetTrackingHead()->GetUserBlock() == full);

    Mem::Info info{};
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrNumAlloc == 3);
    MEMORY_CHECK(info.CurrBytesUsed == 129 + sizeof(LocalValue) + sizeof(OverflowValue));
    delete full;
    delete tooAligned;
    MEMORY_CHECK(normal->GetTrackingHead() == nullptr);
    MEMORY_CHECK(fixed->GetTrackingHead()->GetUserBlock() == local);
    delete local;
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrBytesUsed == 0);
    MEMORY_CHECK(info.PeakNumAlloc == 3);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
