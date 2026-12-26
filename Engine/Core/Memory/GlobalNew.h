//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#ifndef GLOBAL_NEW_H
#define GLOBAL_NEW_H

#include "Mem.h"

#include <new>

// The standard global overloads are declared by <new>. The heap placement
// overloads live in the global namespace so new-expressions can find them.
void *operator new(size_t bytes, Arcspan::Core::Memory::HeapNormal *heap,
                   Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line);
void *operator new[](size_t bytes, Arcspan::Core::Memory::HeapNormal *heap,
                     Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line);
void operator delete(void *storage, Arcspan::Core::Memory::HeapNormal *heap,
                     Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line) noexcept;
void operator delete[](void *storage, Arcspan::Core::Memory::HeapNormal *heap,
                       Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line) noexcept;

void *operator new(size_t bytes, std::align_val_t required, Arcspan::Core::Memory::HeapNormal *heap,
                   Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line);
void *operator new[](size_t bytes, std::align_val_t required, Arcspan::Core::Memory::HeapNormal *heap,
                     Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line);
void operator delete(void *storage, std::align_val_t required, Arcspan::Core::Memory::HeapNormal *heap,
                     Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line) noexcept;
void operator delete[](void *storage, std::align_val_t required, Arcspan::Core::Memory::HeapNormal *heap,
                       Arcspan::Core::Memory::Mem::Align alignment, const char *file, size_t line) noexcept;

void *operator new(size_t bytes, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line);
void *operator new[](size_t bytes, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line);
void operator delete(void *storage, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line) noexcept;
void operator delete[](void *storage, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line) noexcept;

void *operator new(size_t bytes, std::align_val_t required, Arcspan::Core::Memory::HeapFixed *heap,
                   const char *file, size_t line);
void *operator new[](size_t bytes, std::align_val_t required, Arcspan::Core::Memory::HeapFixed *heap,
                     const char *file, size_t line);
void operator delete(void *storage, std::align_val_t required, Arcspan::Core::Memory::HeapFixed *heap,
                     const char *file, size_t line) noexcept;
void operator delete[](void *storage, std::align_val_t required, Arcspan::Core::Memory::HeapFixed *heap,
                       const char *file, size_t line) noexcept;

#endif
