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


MEMORY_TEST(No_Initialize_MemorySystem)
{

	// Initialize the memory system
	//Mem::Initialize(); --> commented out on purpose

	// Test the mem Info structures
	Mem::Info mem_Info;

	// get info
	Mem::Code memResult;
	memResult = Mem::GetInfo(mem_Info);

	MEMORY_CHECK(memResult == Mem::Code::ERROR_Mem_Not_Initialized);


}



// ---  End of File ---------------
