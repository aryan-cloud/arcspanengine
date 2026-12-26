#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;

namespace
{
    struct ConstructionFailed {};

    struct alignas(128) Item
    {
        static inline int live = 0;
        static inline int untilThrow = 0;
        static inline uintptr_t failedAddress = 0;
        unsigned char bytes[128]{};

        Item()
        {
            if (untilThrow-- == 0)
            {
                failedAddress = reinterpret_cast<uintptr_t>(this);
                throw ConstructionFailed{};
            }
            ++live;
        }

        ~Item() { --live; }
    };

    struct SmallItem
    {
        SmallItem() { throw ConstructionFailed{}; }
    };

    void ExpectConstructionFailure(int after, auto allocate)
    {
        Item::untilThrow = after;
        bool caught = false;
        try
        {
            allocate();
        }
        catch (const ConstructionFailed&)
        {
            caught = true;
        }
        MEMORY_CHECK(caught);
        MEMORY_CHECK(Item::live == 0);
    }

    void CheckReleased(const Heap *heap, size_t expectedPeak)
    {
        Heap::Info info{};
        heap->GetInfo(info);
        MEMORY_CHECK(heap->GetTrackingHead() == nullptr);
        MEMORY_CHECK(info.CurrNumAlloc == 0);
        MEMORY_CHECK(info.CurrBytesUsed == 0);
        MEMORY_CHECK(info.PeakBytesUsed == expectedPeak);
    }
}

MEMORY_TEST(MemoryConstructorExceptions)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *normal = nullptr;
    HeapFixed *fixed = nullptr;
    HeapFixed *overflowSource = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "throwing") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(fixed, 1, 1025, "throwing pool", std::align_val_t{128}) == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(overflowSource, 1, 64, "small pool") == Mem::Code::OK);
    overflowSource->SetOverflowHeap(normal);

    ExpectConstructionFailure(0, [&] { delete new (fixed, __FILE__, __LINE__) Item; });
    CheckReleased(fixed, 1025);
    const auto firstSlot = Item::failedAddress;
    ExpectConstructionFailure(0, [&] { delete new (fixed, __FILE__, __LINE__) Item; });
    MEMORY_CHECK(Item::failedAddress == firstSlot);
    ExpectConstructionFailure(1, [&] { delete[] new (fixed, __FILE__, __LINE__) Item[3]; });
    CheckReleased(fixed, 1025);

    ExpectConstructionFailure(0, [&] { delete new (overflowSource, __FILE__, __LINE__) Item; });
    CheckReleased(overflowSource, 0);
    CheckReleased(normal, sizeof(Item));
    ExpectConstructionFailure(1, [&] { delete[] new (normal, Mem::Align::Default, __FILE__, __LINE__) Item[3]; });
    MEMORY_CHECK(normal->GetTrackingHead() == nullptr);
    ExpectConstructionFailure(0, [&] { delete new (normal, Mem::Align::Default, __FILE__, __LINE__) SmallItem; });
    ExpectConstructionFailure(0, [&] { delete new (fixed, __FILE__, __LINE__) SmallItem; });
    ExpectConstructionFailure(0, [] { delete new Item; });
    ExpectConstructionFailure(1, [] { delete[] new (std::nothrow) Item[3]; });

    Mem::Info info{};
    MEMORY_CHECK(Mem::GetInfo(info) == Mem::Code::OK);
    MEMORY_CHECK(info.CurrNumAlloc == 0);
    MEMORY_CHECK(info.CurrBytesUsed == 0);
    MEMORY_CHECK(info.CurrAllocIndex == 7);
    MEMORY_CHECK(Mem::DebugGetGlobalTrackingHead() == nullptr);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
