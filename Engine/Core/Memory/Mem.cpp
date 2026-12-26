#include "Mem.h"
#include "HeapNormal.h"
#include "HeapFixed.h"
#include "Block.h"

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <memory>

namespace
{
    using Arcspan::Core::Memory::Block;

    // Mix high address bits into the low bits to spread strongly aligned payloads.
    size_t StartingIndex(const void *address, size_t mask) noexcept
    {
        size_t hash = reinterpret_cast<uintptr_t>(address);
        hash ^= hash >> 16;
        hash *= 0x9e3779b1U;
        hash ^= hash >> 16;
        return hash & mask;
    }

    size_t FindIndexSlot(Block *const *entries, size_t capacity, const void *address) noexcept
    {
        const size_t mask = capacity - 1;
        size_t slot = StartingIndex(address, mask);
        while (entries[slot] != nullptr && entries[slot]->GetUserBlock() != address)
        {
            slot = (slot + 1) & mask;
        }
        return slot;
    }
}

namespace Arcspan::Core::Memory
{
    Mem *Mem::psMem = nullptr;

    Mem::Mem()
        : poHead(nullptr), pGlobalHead(nullptr), mInfo{}, mInitialized(true), padding{}
    {
    }

    Mem::~Mem()
    {
        std::free(allocationIndex);
    }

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
        return FixedHeap(heap, count, bytesPerBlock, name, std::align_val_t{__STDCPP_DEFAULT_NEW_ALIGNMENT__});
    }

    Mem::Code Mem::FixedHeap(HeapFixed *&heap, unsigned int count, int bytesPerBlock, const char *name,
                             std::align_val_t alignment)
    {
        heap = nullptr;
        if (psMem == nullptr)
        {
            return Code::ERROR_Mem_Not_Initialized;
        }
        const size_t requested = static_cast<size_t>(alignment);
        if (count == 0 || bytesPerBlock <= 0 || !std::has_single_bit(requested))
        {
            return Code::ERROR_Heap_Create;
        }

        const size_t capacity = static_cast<size_t>(bytesPerBlock);
        const size_t boundary = std::max({requested, alignof(Block), size_t{__STDCPP_DEFAULT_NEW_ALIGNMENT__}});
        const size_t slotMask = boundary - 1;
        if (capacity > SIZE_MAX - sizeof(Block) - slotMask)
        {
            return Code::ERROR_Heap_Create;
        }
        const size_t stride = (sizeof(Block) + capacity + slotMask) & ~slotMask;
        if (count > (SIZE_MAX - slotMask - HeapFixed::FreeHeapExtra) / stride)
        {
            return Code::ERROR_Heap_Create;
        }

        const size_t poolSize = stride * count + slotMask;
        HANDLE winHeap = HeapCreate(0, poolSize + HeapFixed::FreeHeapExtra, 0);
        if (winHeap == nullptr)
        {
            return Code::ERROR_Heap_Create;
        }

        void *pool = HeapAlloc(winHeap, 0, poolSize);
        if (pool != nullptr)
        {
            // The header sits directly before the aligned payload. Rounding the combined
            // slot size keeps both the header and payload aligned in every slot.
            void *afterHeader = static_cast<unsigned char *>(pool) + sizeof(Block);
            size_t space = poolSize - sizeof(Block);
            void *payload = std::align(boundary, capacity, afterHeader, space);
            void *firstSlot = static_cast<unsigned char *>(payload) - sizeof(Block);
            heap = new (std::nothrow) HeapFixed(winHeap, firstSlot, count, capacity, stride, boundary, name);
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
        if (psMem == nullptr || address == nullptr)
        {
            return nullptr;
        }
        const Mem &memory = *psMem;
        if (memory.indexAvailable)
        {
            if (memory.allocationIndex == nullptr)
            {
                return nullptr;
            }
            return memory.allocationIndex[FindIndexSlot(memory.allocationIndex, memory.indexCapacity, address)];
        }
        for (Block *block = memory.pGlobalHead; block != nullptr; block = block->GetGlobalNext())
        {
            if (block->GetUserBlock() == address)
            {
                return block;
            }
        }
        return nullptr;
    }

    bool Mem::GrowAllocationIndex() noexcept
    {
        constexpr size_t initialCapacity = 64;
        if (indexCapacity > SIZE_MAX / sizeof(Block *) / 2)
        {
            return false;
        }
        const size_t capacity = indexCapacity == 0 ? initialCapacity : indexCapacity * 2;
        // CRT allocation bypasses the global new/delete replacements.
        auto **entries = static_cast<Block **>(std::malloc(capacity * sizeof(Block *)));
        if (entries == nullptr)
        {
            return false;
        }
        std::fill_n(entries, capacity, nullptr);
        for (Block *block = pGlobalHead; block != nullptr; block = block->GetGlobalNext())
        {
            entries[FindIndexSlot(entries, capacity, block->GetUserBlock())] = block;
        }
        std::free(allocationIndex);
        allocationIndex = entries;
        indexCapacity = capacity;
        return true;
    }

    void Mem::Track(Block &block) noexcept
    {
        Mem &memory = *psMem;
        Info &info = memory.mInfo;
        if (memory.indexAvailable)
        {
            if (info.CurrNumAlloc >= memory.indexCapacity / 2 && !memory.GrowAllocationIndex())
            {
                // The tracking lists still own every allocation if the optional index cannot grow.
                std::free(memory.allocationIndex);
                memory.allocationIndex = nullptr;
                memory.indexCapacity = 0;
                memory.indexAvailable = false;
            }
            else
            {
                Block **entries = memory.allocationIndex;
                entries[FindIndexSlot(entries, memory.indexCapacity, block.GetUserBlock())] = &block;
            }
        }
        block.LinkGlobal(memory.pGlobalHead, ++info.CurrAllocIndex);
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

    void Mem::Untrack(Block &block) noexcept
    {
        Mem &memory = *psMem;
        if (Block **entries = memory.allocationIndex)
        {
            const size_t capacity = memory.indexCapacity;
            const size_t mask = capacity - 1;
            size_t hole = FindIndexSlot(entries, capacity, block.GetUserBlock());
            entries[hole] = nullptr;

            // Move an entry back only if its original probe path crosses the hole.
            // The mask measures forward distance even when the cluster wraps around.
            for (size_t slot = (hole + 1) & mask; entries[slot] != nullptr; slot = (slot + 1) & mask)
            {
                const size_t start = StartingIndex(entries[slot]->GetUserBlock(), mask);
                if (((hole - start) & mask) < ((slot - start) & mask))
                {
                    entries[hole] = entries[slot];
                    entries[slot] = nullptr;
                    hole = slot;
                }
            }
        }
        block.UnlinkGlobal(memory.pGlobalHead);
        --memory.mInfo.CurrNumAlloc;
        memory.mInfo.CurrBytesUsed -= block.GetAllocSize();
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
