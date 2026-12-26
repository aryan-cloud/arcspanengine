// Based on the PA3 interface by Ed Keenan (2025).
#ifndef HEAP_FIXED_H
#define HEAP_FIXED_H

#include "Heap.h"

namespace Arcspan::Core::Memory
{
    class HeapFixed final : public Heap
    {
    public:
        void SetOverflowHeap(Heap *heap);
        Heap *GetOverflowHeap() const;
        void *Allocate(size_t bytes, const char *file, size_t line);
        void *Allocate(size_t bytes, std::align_val_t required, const char *file, size_t line);

    private:
        friend class Mem;

        static const uint32_t FreeHeapExtra = 4 * 1024;

        HeapFixed(HANDLE winHeap, void *firstSlot, size_t count, size_t capacity,
                  size_t stride, size_t alignment, const char *name);
        ~HeapFixed() override = default;

        struct FreeSlot
        {
            FreeSlot *next;
        };

        void RecycleBlock(void *storage) noexcept override;

        FreeSlot *freeHead;
        HeapNormal *overflow;
        size_t blockCapacity;
        size_t slotAlignment;
    };
}

#endif
