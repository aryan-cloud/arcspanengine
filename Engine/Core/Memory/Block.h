// Based on the PA3 interface by Ed Keenan (2025).
#ifndef BLOCK_H
#define BLOCK_H

#include <cstddef>
#include <cstdint>

namespace Arcspan::Core::Memory
{
    class Heap;

    // Fixed pool slots can start on a four-byte boundary in an x64 build.
    #pragma pack(push, 4)
    class Block
    {
    public:
        static const uint32_t NameSize = 64;

        Block(Heap &heap, void *userBlock, size_t bytes, const char *file, size_t line);
        Block(const Block &) = delete;
        Block &operator=(const Block &) = delete;

        Block *GetHeapNext() const;
        Block *GetHeapPrev() const;
        Block *GetGlobalNext() const;
        Block *GetGlobalPrev() const;
        const char *GetFileName() const;
        size_t GetLineNum() const;
        size_t GetAllocIndex() const;
        size_t GetAllocSize() const;
        Heap *GetHeap() const;
        void *GetUserBlock() const;

        void LinkHeap(Block *&head);
        void LinkGlobal(Block *&head, size_t index);
        void UnlinkHeap(Block *&head);
        void UnlinkGlobal(Block *&head);

    private:
        struct Links
        {
            Block *next;
            Block *prev;
        };

        void LinkFront(Block *&head, Links Block::*channel);
        void Unlink(Block *&head, Links Block::*channel);

        Links heapLinks;
        Links globalLinks;
        Heap *owner;
        void *payload;
        size_t lineNumber;
        size_t allocationIndex;
        size_t allocationSize;
        char fileName[NameSize];
    };
    #pragma pack(pop)
}

#endif
