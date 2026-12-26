#ifndef ARCSPAN_MEMORY_H
#define ARCSPAN_MEMORY_H

#include "HeapNormal.h"
#include "HeapFixed.h"
#include "Block.h"
#include "GlobalNew.h"

void *operator new[](size_t bytes, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line);
void operator delete[](void *storage, Arcspan::Core::Memory::HeapFixed *heap, const char *file, size_t line);

#endif
