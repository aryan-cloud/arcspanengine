#include "HeapFixed.h"
#include "HeapNormal.h"
#include "Block.h"

#include <cstring>
#include <new>

namespace Arcspan::Core::Memory
{
    HeapFixed::HeapFixed(HANDLE winHeap, void *pool, size_t count, size_t capacity,
                         size_t stride, const char *name)
        : Heap(winHeap, count * capacity, name, Type::FIXED),
          freeHead(nullptr), overflow(nullptr), blockCapacity(capacity)
    {
        unsigned char *firstSlot = static_cast<unsigned char *>(pool);
        for (size_t remaining = count; remaining != 0; --remaining)
        {
            RecycleBlock(firstSlot + (remaining - 1) * stride);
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
        if (freeHead == nullptr || bytes > blockCapacity)
        {
            if (overflow != nullptr)
            {
                return overflow->Allocate(bytes, Mem::Align::Default, file, line);
            }
            throw std::bad_alloc();
        }

        void *storage = freeHead;
        // Slot addresses may only be four-byte aligned, even with eight-byte pointers.
        std::memcpy(&freeHead, storage, sizeof(freeHead));
        void *payload = static_cast<unsigned char *>(storage) + sizeof(Block);
        Block *block = ::new (storage) Block(*this, payload, blockCapacity, file, line);
        TrackBlock(*block);
        return payload;
    }

    void HeapFixed::RecycleBlock(void *storage) noexcept
    {
        std::memcpy(storage, &freeHead, sizeof(freeHead));
        freeHead = storage;
    }
}
