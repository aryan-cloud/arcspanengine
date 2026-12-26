//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#ifndef HEAP_TEST_H
#define HEAP_TEST_H

#include "Heap.h"

namespace Arcspan::Core::Memory
{
	class HeapTest : public Heap
	{
	public:
		HeapTest() = delete;
		HeapTest(const HeapTest &) = delete;
		HeapTest &operator = (const HeapTest &tmp) = delete;
		HeapTest(HeapTest &&) = delete;
		HeapTest &operator = (HeapTest &&) = delete;
		virtual ~HeapTest() = default;

		// Needed for Testings (Not for Customers)
		Heap *DebugGetNext() const;
		Heap *DebugGetPrev() const;
	};
}

#endif

// --- End of File ---
