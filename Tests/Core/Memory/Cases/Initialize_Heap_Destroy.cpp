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

MEMORY_TEST(Initialize_Heap_Destroy)
{


	// Initialize the memory system
	Mem::Create();

	// Create a heap pointer (someday make it a handle)
	HeapNormal *heap_A;

	// create the heap by using the memory system
	Mem::Code memResult;
	memResult = Mem::NormalHeap(heap_A, 2 * 1024 * 1024, "HEAP_A");
	MEMORY_CHECK(memResult == Mem::Code::OK);
	MEMORY_CHECK(heap_A != nullptr);

	memResult = Mem::RemoveHeap(heap_A);
	MEMORY_CHECK(memResult == Mem::Code::OK);

	Mem::Destroy();


}

// --- End of File ---
