// Based on the PA3 interface by Ed Keenan (2025).
#ifndef HEAP_H
#define HEAP_H

#include "Mem.h"

#include <Windows.h>

namespace Arcspan::Core::Memory
{
    class Heap
    {
    public:
        enum class Type : size_t { NORMAL, FIXED };

        struct Info
        {
            static const uint32_t NameSize = 64;
            size_t TotalSize;
            size_t PeakNumAlloc;
            size_t CurrNumAlloc;
            size_t PeakBytesUsed;
            size_t CurrBytesUsed;
            char Name[NameSize];
        };

        void GetInfo(Info &info) const;
        Block *GetTrackingHead() const;
        Type GetHeapType() const;

        Heap(const Heap &) = delete;
        Heap &operator=(const Heap &) = delete;

        Heap *GetNextHeap();
        const Heap *GetNextHeap() const;
        const Heap *GetPreviousHeap() const;

    private:
        friend class Mem;
        friend class HeapNormal;
        friend class HeapFixed;

        Heap(HANDLE winHeap, size_t heapSize, const char *name, Type type);
        virtual ~Heap();

        void LinkAtHead(Heap *&head);
        void Unlink(Heap *&head);
        void Release(Block &block) noexcept;
        void ReleaseAll() noexcept;
        void TrackBlock(Block &block);
        virtual void RecycleBlock(void *storage) noexcept;

        struct HeapLinks
        {
            Heap *pNext;
            Heap *pPrev;
        };

        Block *pBlkHead;
        HeapLinks hLink;
        Type mType;
        HANDLE mWinHeapHandle;
        Info mInfo;
    };
}

#endif
