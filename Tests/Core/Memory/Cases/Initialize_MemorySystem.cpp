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


MEMORY_TEST(Initialize_MemorySystem)
{

	// Initialize the memory system
	Mem::Create();

	// Test the mem Info structures
	Mem::Info mem_Info;

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 0);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 0);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	Mem::Destroy();


}


// ---  End of File ---------------
