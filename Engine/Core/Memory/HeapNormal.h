// Based on the PA3 interface by Ed Keenan (2025).
#ifndef HEAP_NORMAL_H
#define HEAP_NORMAL_H

#include "Heap.h"

namespace Arcspan::Core::Memory
{
    class HeapNormal : public Heap
    {
    public:
        HeapNormal(HANDLE winHeap, size_t heapSize, const char *name);
        void *Allocate(size_t bytes, Mem::Align alignment, const char *file, size_t line);
    };
}

#endif
