#include "GlobalNew.h"

#include "HeapFixed.h"
#include "HeapNormal.h"

#include <bit>
#include <cstdlib>
#include <malloc.h>

using Arcspan::Core::Memory::HeapFixed;
using Arcspan::Core::Memory::HeapNormal;
using Arcspan::Core::Memory::Mem;

namespace
{
    void *AllocateDefault(size_t bytes, size_t alignment = 0)
    {
        const size_t size = bytes == 0 ? 1 : bytes;
        for (;;)
        {
            void *storage = alignment == 0 ? std::malloc(size) : _aligned_malloc(size, alignment);
            if (storage != nullptr)
            {
                return storage;
            }

            const std::new_handler handler = std::get_new_handler();
            if (handler == nullptr)
            {
                throw std::bad_alloc();
            }
            handler();
        }
    }
}

void *operator new(size_t bytes, HeapNormal *heap, Mem::Align alignment, const char *file, size_t line)
{
    return ::operator new(bytes, std::align_val_t{__STDCPP_DEFAULT_NEW_ALIGNMENT__}, heap, alignment, file, line);
}

void *operator new[](size_t bytes, HeapNormal *heap, Mem::Align alignment, const char *file, size_t line)
{
    return ::operator new(bytes, heap, alignment, file, line);
}

void operator delete(void *storage, HeapNormal *, Mem::Align, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void operator delete[](void *storage, HeapNormal *, Mem::Align, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void *operator new(size_t bytes, std::align_val_t required, HeapNormal *heap, Mem::Align alignment,
                   const char *file, size_t line)
{
    if (heap == nullptr)
    {
        throw std::bad_alloc();
    }
    return heap->Allocate(bytes, alignment, required, file, line);
}

void *operator new[](size_t bytes, std::align_val_t required, HeapNormal *heap, Mem::Align alignment,
                     const char *file, size_t line)
{
    return ::operator new(bytes, required, heap, alignment, file, line);
}

void operator delete(void *storage, std::align_val_t, HeapNormal *, Mem::Align, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void operator delete[](void *storage, std::align_val_t, HeapNormal *, Mem::Align, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void *operator new(size_t bytes, HeapFixed *heap, const char *file, size_t line)
{
    return ::operator new(bytes, std::align_val_t{__STDCPP_DEFAULT_NEW_ALIGNMENT__}, heap, file, line);
}

void *operator new[](size_t bytes, HeapFixed *heap, const char *file, size_t line)
{
    return ::operator new(bytes, heap, file, line);
}

void operator delete(void *storage, HeapFixed *, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void operator delete[](void *storage, HeapFixed *, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void *operator new(size_t bytes, std::align_val_t required, HeapFixed *heap, const char *file, size_t line)
{
    if (heap == nullptr)
    {
        throw std::bad_alloc();
    }
    return heap->Allocate(bytes, required, file, line);
}

void *operator new[](size_t bytes, std::align_val_t required, HeapFixed *heap, const char *file, size_t line)
{
    return ::operator new(bytes, required, heap, file, line);
}

void operator delete(void *storage, std::align_val_t, HeapFixed *, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void operator delete[](void *storage, std::align_val_t, HeapFixed *, const char *, size_t) noexcept
{
    Mem::ReleaseIfTracked(storage);
}

void *operator new(size_t bytes)
{
    return AllocateDefault(bytes);
}

void *operator new[](size_t bytes)
{
    return ::operator new(bytes);
}

void operator delete(void *storage) noexcept
{
    if (storage != nullptr && !Mem::ReleaseIfTracked(storage))
    {
        std::free(storage);
    }
}

void operator delete[](void *storage) noexcept
{
    ::operator delete(storage);
}

void operator delete(void *storage, size_t) noexcept
{
    ::operator delete(storage);
}

void operator delete[](void *storage, size_t) noexcept
{
    ::operator delete[](storage);
}

void *operator new(size_t bytes, std::align_val_t alignment)
{
    const auto boundary = static_cast<size_t>(alignment);
    if (!std::has_single_bit(boundary))
    {
        throw std::bad_alloc();
    }
    return AllocateDefault(bytes, boundary);
}

void *operator new[](size_t bytes, std::align_val_t alignment)
{
    return ::operator new(bytes, alignment);
}

void operator delete(void *storage, std::align_val_t) noexcept
{
    if (storage != nullptr && !Mem::ReleaseIfTracked(storage))
    {
        _aligned_free(storage);
    }
}

void operator delete[](void *storage, std::align_val_t alignment) noexcept
{
    ::operator delete(storage, alignment);
}

void operator delete(void *storage, size_t, std::align_val_t alignment) noexcept
{
    ::operator delete(storage, alignment);
}

void operator delete[](void *storage, size_t, std::align_val_t alignment) noexcept
{
    ::operator delete[](storage, alignment);
}
