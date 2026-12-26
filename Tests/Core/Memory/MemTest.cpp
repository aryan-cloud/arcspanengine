//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#include "MemTest.h"

#include <cassert>

namespace Arcspan::Core::Memory
{
	Heap *MemTest::DebugGetHeapHead()
	{
		MemTest *pMemTest = (MemTest *) Mem::psMem;
		assert(pMemTest->mInitialized == true);
		return (Heap *) pMemTest->poHead;
	}

}

// --- End of File ---
