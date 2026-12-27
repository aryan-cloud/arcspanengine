#include "Block.h"

#include <cstring>

namespace Arcspan::Core::Memory
{
    Block::Block(Heap &heap, void *userBlock, size_t bytes, const char *file, size_t line)
        : heapLinks{}, globalLinks{}, owner(&heap), payload(userBlock),
          lineNumber(line), allocationIndex(0), allocationSize(bytes), fileName{}
    {
        if (file != nullptr)
        {
            const char *baseName = file;
            for (const char *character = file; *character != '\0'; ++character)
            {
                if (*character == '\\' || *character == '/')
                {
                    baseName = character + 1;
                }
            }
            strncpy_s(fileName, baseName, _TRUNCATE);
        }
    }

    Block *Block::GetHeapNext() const { return heapLinks.next; }
    Block *Block::GetHeapPrev() const { return heapLinks.prev; }
    Block *Block::GetGlobalNext() const { return globalLinks.next; }
    Block *Block::GetGlobalPrev() const { return globalLinks.prev; }
    const char *Block::GetFileName() const { return fileName; }
    size_t Block::GetLineNum() const { return lineNumber; }
    size_t Block::GetAllocIndex() const { return allocationIndex; }
    size_t Block::GetAllocSize() const { return allocationSize; }
    Heap *Block::GetHeap() const { return owner; }
    void *Block::GetUserBlock() const { return payload; }

    void Block::LinkHeap(Block *&head)
    {
        LinkFront(head, &Block::heapLinks);
    }

    void Block::LinkGlobal(Block *&head, size_t index)
    {
        allocationIndex = index;
        LinkFront(head, &Block::globalLinks);
    }

    void Block::UnlinkHeap(Block *&head)
    {
        Unlink(head, &Block::heapLinks);
    }

    void Block::UnlinkGlobal(Block *&head)
    {
        Unlink(head, &Block::globalLinks);
    }

    void Block::LinkFront(Block *&head, Links Block::*channel)
    {
        Links &links = this->*channel;
        links.prev = nullptr;
        links.next = head;
        if (head != nullptr)
        {
            (head->*channel).prev = this;
        }
        head = this;
    }

    void Block::Unlink(Block *&head, Links Block::*channel)
    {
        Links &links = this->*channel;
        if (links.prev != nullptr)
        {
            (links.prev->*channel).next = links.next;
        }
        else
        {
            head = links.next;
        }

        if (links.next != nullptr)
        {
            (links.next->*channel).prev = links.prev;
        }
        links = {};
    }
}
