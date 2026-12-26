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

MEMORY_TEST(No_Initialize_Destroy)
{


	// Initialize the memory system
	//Mem::Initialize();  <--- commented out on purpose

	// get info
	Mem::Code memResult;
	memResult = Mem::Destroy();

	MEMORY_CHECK(memResult == Mem::Code::ERROR_Mem_Not_Initialized);


}

// --- End of File ---
