#include "HeapNormal.h"
#include "Block.h"

#include <cstring>
#include <new>

namespace Arcspan::Core::Memory
{
    Heap::Heap(HANDLE winHeap, size_t heapSize, const char *name, Type type)
        : pBlkHead(nullptr), hLink{}, mType(type), mWinHeapHandle(winHeap), mInfo{}
    {
        mInfo.TotalSize = heapSize;
        if (name != nullptr)
        {
            strncpy_s(mInfo.Name, name, _TRUNCATE);
        }
    }

    Heap::~Heap()
    {
        HeapDestroy(mWinHeapHandle);
    }

    void Heap::GetInfo(Info &info) const
    {
        info = mInfo;
    }

    Block *Heap::GetTrackingHead() const
    {
        return pBlkHead;
    }

    Heap::Type Heap::GetHeapType() const
    {
        return mType;
    }

    Heap *Heap::GetNextHeap() const
    {
        return hLink.pNext;
    }

    void Heap::LinkAtHead(Heap *&head)
    {
        hLink.pNext = head;
        hLink.pPrev = nullptr;
        if (head != nullptr)
        {
            head->hLink.pPrev = this;
        }
        head = this;
    }

    void Heap::Unlink(Heap *&head)
    {
        if (hLink.pPrev != nullptr)
        {
            hLink.pPrev->hLink.pNext = hLink.pNext;
        }
        else
        {
            head = hLink.pNext;
        }

        if (hLink.pNext != nullptr)
        {
            hLink.pNext->hLink.pPrev = hLink.pPrev;
        }
        hLink = {};
    }

    HeapNormal::HeapNormal(HANDLE winHeap, size_t heapSize, const char *name)
        : Heap(winHeap, heapSize, name, Type::NORMAL)
    {
    }

    void Heap::TrackBlock(Block &block)
    {
        block.LinkHeap(pBlkHead);
        ++mInfo.CurrNumAlloc;
        mInfo.CurrBytesUsed += block.GetAllocSize();
        if (mInfo.PeakNumAlloc < mInfo.CurrNumAlloc)
        {
            mInfo.PeakNumAlloc = mInfo.CurrNumAlloc;
        }
        if (mInfo.PeakBytesUsed < mInfo.CurrBytesUsed)
        {
            mInfo.PeakBytesUsed = mInfo.CurrBytesUsed;
        }
        Mem::Track(block);
    }

    void Heap::Release(Block &block) noexcept
    {
        Mem::Untrack(block);
        block.UnlinkHeap(pBlkHead);
        --mInfo.CurrNumAlloc;
        mInfo.CurrBytesUsed -= block.GetAllocSize();
        void *storage = &block;
        block.~Block();
        RecycleBlock(storage);
    }

    void Heap::ReleaseAll() noexcept
    {
        while (pBlkHead != nullptr)
        {
            Release(*pBlkHead);
        }
    }

    void Heap::RecycleBlock(void *storage) noexcept
    {
        HeapFree(mWinHeapHandle, 0, storage);
    }

    void *HeapNormal::Allocate(size_t bytes, Mem::Align alignment, const char *file, size_t line)
    {
        const uint32_t shift = static_cast<uint32_t>(alignment);
        if (shift > static_cast<uint32_t>(Mem::Align::Byte_256))
        {
            throw std::bad_alloc();
        }

        size_t boundary = size_t(4) << shift;
        if (boundary < alignof(void *))
        {
            boundary = alignof(void *);
        }
        const size_t mask = boundary - 1;
        const size_t overhead = sizeof(Block) + mask;
        const size_t payloadBytes = bytes == 0 ? 1 : bytes;
        if (payloadBytes > SIZE_MAX - overhead)
        {
            throw std::bad_alloc();
        }

        void *storage = HeapAlloc(mWinHeapHandle, 0, overhead + payloadBytes);
        if (storage == nullptr)
        {
            throw std::bad_alloc();
        }

        const uintptr_t afterHeader = reinterpret_cast<uintptr_t>(storage) + sizeof(Block);
        void *payload = reinterpret_cast<void *>((afterHeader + mask) & ~mask);
        Block *block = ::new (storage) Block(*this, payload, bytes, file, line);
        TrackBlock(*block);
        return payload;
    }
}
