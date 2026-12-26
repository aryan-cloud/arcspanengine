//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#include "TestSupport.h"
#include "ArcspanMemory.h"
#include "Dog.h"

using namespace Arcspan::Core::Memory;

//---------------------------------------------------------------------------
// Test Files:
// Single step, set break points, but do not modify it
//---------------------------------------------------------------------------

MEMORY_TEST(allocate_5_from_heap)
{


	// Initialize the memory system
	Mem::Create();

	// Test the mem Info structures
	Mem::Info mem_Info;

	// Yes it works.
	Mem::GetInfo(mem_Info);

	// validate it
	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 0);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 0);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	// Create a heap pointer (someday make it a handle)
	HeapNormal *heap_A;

	// create the heap by using the memory system
	Mem::Code  memResult;
	memResult = Mem::NormalHeap(heap_A, 2 * 1024 * 1024, "HEAP_A");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::NORMAL);

	// Test the heap Info structures
	Heap::Info heapA_Info;

	// Yes it works.
	heap_A->GetInfo(heapA_Info);

	MEMORY_CHECK(heapA_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(heapA_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(strcmp(heapA_Info.Name, "HEAP_A") == 0);
	MEMORY_CHECK(heapA_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(heapA_Info.PeakNumAlloc == 0);
	MEMORY_CHECK(heapA_Info.TotalSize == 2 * 1024 * 1024);

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	// OK at this point, we have a heap create, so let's allocate from it.

	Dog *p0 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) Dog();
	Dog *p1 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) Dog();
	Dog *p2 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) Dog();
	Dog *p3 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) Dog();
	Dog *p4 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) Dog();

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 5 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 5);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 5 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 5);

	delete p0;
	delete p3;
	delete p2;
	delete p1;
	delete p4;

	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 5 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 5);

	Mem::Destroy();


}

// --- End of File ---
