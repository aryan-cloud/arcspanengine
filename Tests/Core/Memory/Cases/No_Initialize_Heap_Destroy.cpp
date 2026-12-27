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

MEMORY_TEST(No_Initialize_Heap_Destroy)
{


	// Initialize the memory system
	//Mem::Initialize();  <--- commented out on purpose

	// Create a heap pointer (someday make it a handle)
	Heap *heap_A = (Heap *) 0x1; //  just for this test (bogus pointer)

	// create the heap by using the memory system
	Mem::Code memResult;
	memResult = Mem::RemoveHeap(heap_A);

	MEMORY_CHECK(memResult == Mem::Code::ERROR_Mem_Not_Initialized);


}


// ---  End of File ---------------
