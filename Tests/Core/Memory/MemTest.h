//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#ifndef MEM_TEST_H
#define MEM_TEST_H

#include "Mem.h"

namespace Arcspan::Core::Memory
{

	class MemTest : public Mem
	{
	public:
		// Needed for Testings (Not for Customers)
		static Heap *DebugGetHeapHead(void);

		MemTest() = default;
		MemTest(const MemTest &in) = delete;
		MemTest &operator = (const MemTest &in) = delete;
		MemTest(MemTest &&) = delete;
		MemTest &operator = (MemTest &&) = delete;
		~MemTest() = default;

	};

}

#endif

// --- End of File ---
