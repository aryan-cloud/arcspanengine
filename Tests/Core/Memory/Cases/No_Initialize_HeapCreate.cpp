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

MEMORY_TEST(No_Initialize_HeapCreate)
{

	// Initialize the memory system
	//Mem::Initialize();  <--- commented out on purpose

	// Create a heap pointer (someday make it a handle)
	HeapNormal *heap_A;

	// create the heap by using the memory system
	Mem::Code memResult;
	memResult = Mem::NormalHeap(heap_A, 2 * 1024 * 1024, "HEAP_A");

	MEMORY_CHECK(memResult == Mem::Code::ERROR_Mem_Not_Initialized);

	MEMORY_CHECK(heap_A == nullptr);


}


// ---  End of File ---------------
