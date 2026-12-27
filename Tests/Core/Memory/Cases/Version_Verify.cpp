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

MEMORY_TEST(Version_verify)
{


	MEMORY_CHECK(Mem::MAJOR_VERSION == 8);
	MEMORY_CHECK(Mem::MINOR_VERSION == 0);


}

// ---  End of File ---------------
