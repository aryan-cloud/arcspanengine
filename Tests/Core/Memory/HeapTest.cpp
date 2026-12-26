//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#include "HeapTest.h"

namespace Arcspan::Core::Memory
{
	Heap *HeapTest::DebugGetNext() const
	{
		return (Heap *) this->hLink.pNext;
	};

	Heap *HeapTest::DebugGetPrev() const
	{
		return (Heap *) this->hLink.pPrev;
	};
}

// --- End of File ---
