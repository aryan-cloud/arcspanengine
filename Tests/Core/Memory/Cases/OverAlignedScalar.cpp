#include "ArcspanMemory.h"
#include "TestSupport.h"

using namespace Arcspan::Core::Memory;
using Arcspan::Testing::IsAligned;

namespace
{
    template <size_t Alignment>
    struct alignas(Alignment) Value
    {
        unsigned char bytes[Alignment]{};
    };

    template <size_t Alignment>
    void TestScalar(HeapNormal *heap)
    {
        auto *ordinary = new Value<Alignment>;
        auto *tracked = new (heap, Mem::Align::Byte_4, __FILE__, __LINE__) Value<Alignment>;
        MEMORY_CHECK(IsAligned(ordinary, Alignment));
        MEMORY_CHECK(IsAligned(tracked, Alignment));

        Heap *owner = nullptr;
        MEMORY_CHECK(Mem::GetHeapByAddr(owner, ordinary) == Mem::Code::ERROR_Invalid_Addr);
        MEMORY_CHECK(Mem::GetHeapByAddr(owner, tracked) == Mem::Code::OK);
        MEMORY_CHECK(owner == heap);
        MEMORY_CHECK(heap->GetTrackingHead()->GetAllocSize() == sizeof(Value<Alignment>));
        delete ordinary;
        delete tracked;
        MEMORY_CHECK(heap->GetTrackingHead() == nullptr);
    }
}

static_assert(noexcept(::operator delete(nullptr, static_cast<HeapNormal *>(nullptr),
                                         Mem::Align::Default, nullptr, 0)));
static_assert(noexcept(::operator delete[](nullptr, std::align_val_t{64},
                                           static_cast<HeapFixed *>(nullptr), nullptr, 0)));

MEMORY_TEST(OverAlignedScalar)
{
    MEMORY_CHECK(Mem::Create() == Mem::Code::OK);
    HeapNormal *heap = nullptr;
    MEMORY_CHECK(Mem::NormalHeap(heap, 4096, "scalar") == Mem::Code::OK);
    TestScalar<32>(heap);
    TestScalar<64>(heap);
    TestScalar<128>(heap);
    TestScalar<256>(heap);

    auto *strongerHint = new (heap, Mem::Align::Byte_256, __FILE__, __LINE__) Value<32>;
    MEMORY_CHECK(IsAligned(strongerHint, 256));
    delete strongerHint;
    MEMORY_CHECK(Mem::Destroy() == Mem::Code::OK);
}
