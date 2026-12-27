#include "HeapFixed.h"
#include "HeapNormal.h"
#include "Block.h"

#include <bit>
#include <new>

namespace Arcspan::Core::Memory
{
    HeapFixed::HeapFixed(HANDLE winHeap, void *firstSlot, size_t count, size_t capacity,
                         size_t stride, size_t alignment, const char *name)
        : Heap(winHeap, count * capacity, name, Type::FIXED),
          freeHead(nullptr), overflow(nullptr), blockCapacity(capacity), slotAlignment(alignment)
    {
        auto *slot = static_cast<unsigned char *>(firstSlot);
        for (size_t remaining = count; remaining != 0; --remaining)
        {
            RecycleBlock(slot + (remaining - 1) * stride);
        }
    }

    void HeapFixed::SetOverflowHeap(Heap *heap)
    {
        if (heap == nullptr || heap->GetHeapType() == Type::NORMAL)
        {
            overflow = static_cast<HeapNormal *>(heap);
        }
    }

    Heap *HeapFixed::GetOverflowHeap() const
    {
        return overflow;
    }

    void *HeapFixed::Allocate(size_t bytes, const char *file, size_t line)
    {
        return Allocate(bytes, std::align_val_t{__STDCPP_DEFAULT_NEW_ALIGNMENT__}, file, line);
    }

    void *HeapFixed::Allocate(size_t bytes, std::align_val_t required, const char *file, size_t line)
    {
        const size_t alignment = static_cast<size_t>(required);
        if (!std::has_single_bit(alignment))
        {
            throw std::bad_alloc();
        }
        if (freeHead == nullptr || bytes > blockCapacity || alignment > slotAlignment)
        {
            if (overflow != nullptr)
            {
                return overflow->Allocate(bytes, Mem::Align::Default, required, file, line);
            }
            throw std::bad_alloc();
        }

        void *storage = freeHead;
        freeHead = freeHead->next;
        void *payload = static_cast<unsigned char *>(storage) + sizeof(Block);
        Block *block = ::new (storage) Block(*this, payload, blockCapacity, file, line);
        TrackBlock(*block);
        return payload;
    }

    void HeapFixed::RecycleBlock(void *storage) noexcept
    {
        freeHead = ::new (storage) FreeSlot{freeHead};
    }
}
