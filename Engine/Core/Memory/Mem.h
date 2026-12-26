// Based on the PA3 interface by Ed Keenan (2025).
#ifndef MEM_H
#define MEM_H

#include <cstddef>
#include <cstdint>

namespace Arcspan::Core::Memory
{
    class Heap;
    class HeapFixed;
    class HeapNormal;
    class Block;

    class Mem
    {
    public:
        static const uint32_t MAJOR_VERSION = 8;
        static const uint32_t MINOR_VERSION = 0;

        enum class Align : uint32_t
        {
            Byte_4, Byte_8, Byte_16, Byte_32, Byte_64, Byte_128, Byte_256,
            Default = Byte_4
        };

        enum class Code : uint32_t
        {
            OK, ERROR_Heap_Create, ERROR_Illegal_Heap,
            ERROR_Mem_Not_Initialized, ERROR_Invalid_Addr
        };

        struct Info
        {
            size_t CurrAllocIndex;
            size_t PeakHeapCount;
            size_t CurrHeapCount;
            size_t PeakNumAlloc;
            size_t CurrNumAlloc;
            size_t PeakBytesUsed;
            size_t CurrBytesUsed;
        };

        static Code Create();
        static Code Destroy();
        static Code NormalHeap(HeapNormal *&heap, unsigned int heapSize, const char *name);
        static Code FixedHeap(HeapFixed *&heap, unsigned int numBlocks, int bytesPerBlock, const char *name);
        static Code RemoveHeap(Heap *heap);
        static Code GetInfo(Info &info);
        static Code GetHeapByAddr(Heap *&heap, void *address);
        static Block *DebugGetGlobalTrackingHead();

        // Used by heap allocation and the global delete overloads.
        static void Track(Block &block);
        static void Untrack(Block &block);
        static bool ReleaseIfTracked(void *address) noexcept;

    protected:
        Mem();
        ~Mem();
        Mem(const Mem &) = delete;
        Mem &operator=(const Mem &) = delete;

        static Mem *psMem;
        Heap *poHead;
        Block *pGlobalHead;
        Info mInfo;
        bool mInitialized;
        unsigned char padding[sizeof(size_t) - sizeof(bool)];

    private:
        void AddHeap(Heap &heap);
        void ClearOverflowHeap(const Heap *heap);
        static Block *FindBlock(const void *address) noexcept;
    };
}

#endif
