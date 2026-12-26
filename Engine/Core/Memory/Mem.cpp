#include "Mem.h"
#include "HeapNormal.h"
#include "HeapFixed.h"
#include "Block.h"

#include <new>

namespace Arcspan::Core::Memory
{
    Mem *Mem::psMem = nullptr;

    Mem::Mem()
        : poHead(nullptr), pGlobalHead(nullptr), mInfo{}, mInitialized(true), padding{}
    {
    }

    Mem::~Mem() = default;

    Mem::Code Mem::Create()
    {
        if (psMem != nullptr)
        {
            return Code::OK;
        }

        psMem = new (std::nothrow) Mem();
        return psMem != nullptr ? Code::OK : Code::ERROR_Heap_Create;
    }

    Mem::Code Mem::Destroy()
    {
        if (psMem == nullptr)
        {
            return Code::ERROR_Mem_Not_Initialized;
        }

        Mem *memory = psMem;
        while (memory->poHead != nullptr)
        {
            RemoveHeap(memory->poHead);
        }
        psMem = nullptr;
        delete memory;
        return Code::OK;
    }

    Mem::Code Mem::GetInfo(Info &info)
    {
        info = {};
        if (psMem == nullptr)
        {
            return Code::ERROR_Mem_Not_Initialized;
        }

        info = psMem->mInfo;
        return Code::OK;
    }

    Mem::Code Mem::NormalHeap(HeapNormal *&heap, unsigned int heapSize, const char *name)
    {
        heap = nullptr;
        if (psMem == nullptr)
        {
            return Code::ERROR_Mem_Not_Initialized;
        }
        if (heapSize == 0)
        {
            return Code::ERROR_Heap_Create;
        }

        HANDLE winHeap = HeapCreate(0, heapSize, 0);
        if (winHeap == nullptr)
        {
            return Code::ERROR_Heap_Create;
        }

        heap = new (std::nothrow) HeapNormal(winHeap, heapSize, name);
        if (heap == nullptr)
        {
            HeapDestroy(winHeap);
            return Code::ERROR_Heap_Create;
        }

        psMem->AddHeap(*heap);
        return Code::OK;
    }

    Mem::Code Mem::FixedHeap(HeapFixed *&heap, unsigned int count, int bytesPerBlock, const char *name)
    {
        heap = nullptr;
        if (psMem == nullptr)
        {
            return Code::ERROR_Mem_Not_Initialized;
        }
        if (count == 0 || bytesPerBlock <= 0)
        {
            return Code::ERROR_Heap_Create;
        }

        const size_t capacity = static_cast<size_t>(bytesPerBlock);
        const size_t slotMask = alignof(Block) - 1;
        const size_t stride = (sizeof(Block) + capacity + slotMask) & ~slotMask;
        if (count > (SIZE_MAX - HeapFixed::FreeHeapExtra) / stride)
        {
            return Code::ERROR_Heap_Create;
        }

        const size_t poolSize = stride * count;
        HANDLE winHeap = HeapCreate(0, poolSize + HeapFixed::FreeHeapExtra, 0);
        if (winHeap == nullptr)
        {
            return Code::ERROR_Heap_Create;
        }

        void *pool = HeapAlloc(winHeap, 0, poolSize);
        if (pool != nullptr)
        {
            heap = new (std::nothrow) HeapFixed(winHeap, pool, count, capacity, stride, name);
        }
        if (heap == nullptr)
        {
            HeapDestroy(winHeap);
            return Code::ERROR_Heap_Create;
        }

        psMem->AddHeap(*heap);
        return Code::OK;
    }

    Mem::Code Mem::RemoveHeap(Heap *heap)
    {
        if (psMem == nullptr)
        {
            return Code::ERROR_Mem_Not_Initialized;
        }

        for (Heap *current = psMem->poHead; current != nullptr; current = current->GetNextHeap())
        {
            if (current == heap)
            {
                current->ReleaseAll();
                current->Unlink(psMem->poHead);
                --psMem->mInfo.CurrHeapCount;
                if (current->GetHeapType() == Heap::Type::NORMAL)
                {
                    psMem->ClearOverflowHeap(current);
                }
                delete current;
                return Code::OK;
            }
        }
        return Code::ERROR_Illegal_Heap;
    }

    Mem::Code Mem::GetHeapByAddr(Heap *&heap, void *address)
    {
        heap = nullptr;
        if (psMem == nullptr)
        {
            return Code::ERROR_Mem_Not_Initialized;
        }

        const uintptr_t target = reinterpret_cast<uintptr_t>(address);
        for (Block *block = psMem->pGlobalHead; block != nullptr; block = block->GetGlobalNext())
        {
            const uintptr_t start = reinterpret_cast<uintptr_t>(block->GetUserBlock());
            if (target == start || (target > start && target - start < block->GetAllocSize()))
            {
                heap = block->GetHeap();
                return Code::OK;
            }
        }
        return Code::ERROR_Invalid_Addr;
    }

    Block *Mem::DebugGetGlobalTrackingHead()
    {
        return psMem == nullptr ? nullptr : psMem->pGlobalHead;
    }

    void Mem::AddHeap(Heap &heap)
    {
        heap.LinkAtHead(poHead);
        ++mInfo.CurrHeapCount;
        if (mInfo.PeakHeapCount < mInfo.CurrHeapCount)
        {
            mInfo.PeakHeapCount = mInfo.CurrHeapCount;
        }
    }

    void Mem::ClearOverflowHeap(const Heap *heap)
    {
        for (Heap *current = poHead; current != nullptr; current = current->GetNextHeap())
        {
            if (current->GetHeapType() == Heap::Type::FIXED)
            {
                HeapFixed *fixedHeap = static_cast<HeapFixed *>(current);
                if (fixedHeap->GetOverflowHeap() == heap)
                {
                    fixedHeap->SetOverflowHeap(nullptr);
                }
            }
        }
    }

    Block *Mem::FindBlock(const void *address) noexcept
    {
        for (Block *block = DebugGetGlobalTrackingHead(); block != nullptr; block = block->GetGlobalNext())
        {
            if (block->GetUserBlock() == address)
            {
                return block;
            }
        }
        return nullptr;
    }

    void Mem::Track(Block &block)
    {
        Info &info = psMem->mInfo;
        block.LinkGlobal(psMem->pGlobalHead, ++info.CurrAllocIndex);
        ++info.CurrNumAlloc;
        info.CurrBytesUsed += block.GetAllocSize();
        if (info.PeakNumAlloc < info.CurrNumAlloc)
        {
            info.PeakNumAlloc = info.CurrNumAlloc;
        }
        if (info.PeakBytesUsed < info.CurrBytesUsed)
        {
            info.PeakBytesUsed = info.CurrBytesUsed;
        }
    }

    void Mem::Untrack(Block &block)
    {
        block.UnlinkGlobal(psMem->pGlobalHead);
        --psMem->mInfo.CurrNumAlloc;
        psMem->mInfo.CurrBytesUsed -= block.GetAllocSize();
    }

    bool Mem::ReleaseIfTracked(void *address) noexcept
    {
        Block *block = FindBlock(address);
        if (block == nullptr)
        {
            return false;
        }

        block->GetHeap()->Release(*block);
        return true;
    }
}
