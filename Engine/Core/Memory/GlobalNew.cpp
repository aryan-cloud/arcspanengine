#include "ArcspanMemory.h"

#include <cstdlib>
#include <new>

namespace
{
    void *AllocateDefault(size_t bytes)
    {
        const size_t size = bytes == 0 ? 1 : bytes;
        for (;;)
        {
            void *storage = malloc(size);
            if (storage != nullptr)
            {
                return storage;
            }

            std::new_handler handler = std::get_new_handler();
            if (handler == nullptr)
            {
                throw std::bad_alloc();
            }
            handler();
        }
    }

    void Release(void *storage) noexcept
    {
        if (storage != nullptr && !Arcspan::Core::Memory::Mem::ReleaseIfTracked(storage))
        {
            free(storage);
        }
    }
}

void *operator new(size_t bytes, Arcspan::Core::Memory::HeapNormal *heap, Arcspan::Core::Memory::Mem::Align alignment,
                   const char *file, size_t line)
{
    if (heap == nullptr)
    {
        throw std::bad_alloc();
    }
    return heap->Allocate(bytes, alignment, file, line);
}

void *operator new[](size_t bytes, Arcspan::Core::Memory::HeapNormal *heap, Arcspan::Core::Memory::Mem::Align alignment,
                     const char *file, size_t line)
{
    return ::operator new(bytes, heap, alignment, file, line);
}

void operator delete(void *storage, Arcspan::Core::Memory::HeapNormal *, Arcspan::Core::Memory::Mem::Align, const char *, size_t)
{
    Release(storage);
}

void operator delete[](void *storage, Arcspan::Core::Memory::HeapNormal *, Arcspan::Core::Memory::Mem::Align, const char *, size_t)
{
    Release(storage);
}

void *operator new(size_t bytes, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line)
{
    if (heap == nullptr)
    {
        throw std::bad_alloc();
    }
    return heap->Allocate(bytes, file, line);
}

void *operator new[](size_t bytes, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line)
{
    return ::operator new(bytes, heap, file, line);
}

void operator delete(void *storage, Arcspan::Core::Memory::HeapFixed *, const char *, size_t)
{
    Release(storage);
}

void operator delete[](void *storage, Arcspan::Core::Memory::HeapFixed *, const char *, size_t)
{
    Release(storage);
}

void *operator new(size_t bytes)
{
    return AllocateDefault(bytes);
}

void *operator new[](size_t bytes)
{
    return AllocateDefault(bytes);
}

void operator delete(void *storage) noexcept
{
    Release(storage);
}

void operator delete[](void *storage) noexcept
{
    Release(storage);
}

void operator delete(void *storage, size_t) noexcept
{
    Release(storage);
}

void operator delete[](void *storage, size_t) noexcept
{
    Release(storage);
}
