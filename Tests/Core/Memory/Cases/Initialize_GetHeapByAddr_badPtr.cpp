//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#include "TestSupport.h"
#include "ArcspanMemory.h"

using namespace Arcspan::Core::Memory;

//---------------------------------------------------------------------------
// Test Files:
// Single step, set break points, but do not modify it
//---------------------------------------------------------------------------

MEMORY_TEST(Initialize_GetHeapByAddr_badPtr)
{


	// Initialize the memory system
	Mem::Create();

	// Create a heap pointer (someday make it a handle)
	Heap *heap_A = nullptr;

	// create the heap by using the memory system
	Mem::Code memResult;
	memResult = Mem::GetHeapByAddr(heap_A, (void *) 0x1);

	MEMORY_CHECK(memResult == Mem::Code::ERROR_Invalid_Addr);

	Mem::Destroy();


}

// --- End of File ---
