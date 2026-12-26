// Based on the PA3 interface by Ed Keenan (2025).
#ifndef HEAP_FIXED_H
#define HEAP_FIXED_H

#include "Heap.h"

namespace Arcspan::Core::Memory
{
    class HeapFixed : public Heap
    {
    public:
        static const uint32_t FreeHeapExtra = 4 * 1024;

        HeapFixed(HANDLE winHeap, void *pool, size_t count, size_t capacity,
                  size_t stride, const char *name);

        void SetOverflowHeap(Heap *heap);
        Heap *GetOverflowHeap() const;
        void *Allocate(size_t bytes, const char *file, size_t line);

    private:
        void RecycleBlock(void *storage) noexcept override;

        void *freeHead;
        HeapNormal *overflow;
        size_t blockCapacity;
    };
}

#endif
