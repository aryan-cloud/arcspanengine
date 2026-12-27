#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;
using Arcspan::Testing::IsAligned;

namespace
{
    struct alignas(256) Item
    {
        static inline int live = 0;
        unsigned char bytes[256]{};

        Item() { ++live; }
        ~Item() { --live; }
    };

    void CheckArray(Item *items, Heap *expected)
    {
        for (int i = 0; i < 3; ++i)
        {
            MEMORY_CHECK(IsAligned(&items[i], alignof(Item)));
            items[i].bytes[255] = static_cast<unsigned char>(i);
        }
        Heap *owner = nullptr;
        MEMORY_CHECK(Mem::GetHeapByAddr(owner, &items[2]) ==
                     (expected ? Mem::Code::OK : Mem::Code::ERROR_Invalid_Addr));
        MEMORY_CHECK(owner == expected);
    }
}

MEMORY_TEST(OverAlignedArray)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *normal = nullptr;
    HeapFixed *fixed = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(normal, 4096, "array") == Mem::Code::OK);
    MEMORY_CHECK(Mem::FixedHeap(fixed, 1, 2049, "array pool", std::align_val_t{256}) == Mem::Code::OK);

    auto *ordinary = new Item[3];
    auto *normalItems = new (normal, Mem::Align::Default, __FILE__, __LINE__) Item[3];
    auto *fixedItems = new (fixed, __FILE__, __LINE__) Item[3];
    CheckArray(ordinary, nullptr);
    CheckArray(normalItems, normal);
    CheckArray(fixedItems, fixed);
    MEMORY_CHECK(Item::live == 9);
    MEMORY_CHECK(fixed->GetTrackingHead()->GetAllocSize() == 2049);

    delete[] fixedItems;
    MEMORY_CHECK(Item::live == 6);
    MEMORY_CHECK(fixed->GetTrackingHead() == nullptr);
    delete[] normalItems;
    MEMORY_CHECK(Item::live == 3);
    MEMORY_CHECK(normal->GetTrackingHead() == nullptr);
    delete[] ordinary;
    MEMORY_CHECK(Item::live == 0);
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
