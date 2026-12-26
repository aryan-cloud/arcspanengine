//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#include "TestSupport.h"
#include "ArcspanMemory.h"
#include "MemTest.h"
#include "HeapTest.h"

using namespace Arcspan::Core::Memory;

//---------------------------------------------------------------------------
// Test Files:
// Single step, set break points, but do not modify it
//---------------------------------------------------------------------------

MEMORY_TEST(Add4Heaps_RemoveAllHeaps)
{


	// Initialize the memory system
	Mem::Create();

	// Test the mem Info structures
	Mem::Info mem_Info;

	// Yes it works.
	Mem::GetInfo(mem_Info);

	// create the heap by using the memory system
	Mem::Code memResult;
	HeapNormal *heap_A;
	memResult = Mem::NormalHeap(heap_A, 1 * 1024 * 1024, "HEAP_A");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::NORMAL);

	// create the heap by using the memory system
	HeapNormal *heap_B;
	memResult = Mem::NormalHeap(heap_B, 2 * 1024 * 1024, "HEAP_B");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_B);
	MEMORY_CHECK(heap_B->GetHeapType() == Heap::Type::NORMAL);

	// create the heap by using the memory system
	HeapNormal *heap_C;
	memResult = Mem::NormalHeap(heap_C, 3 * 1024 * 1024, "HEAP_C");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_C);
	MEMORY_CHECK(heap_C->GetHeapType() == Heap::Type::NORMAL);

	// create the heap by using the memory system
	HeapNormal *heap_D;
	memResult = Mem::NormalHeap(heap_D, 4 * 1024 * 1024, "HEAP_D");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_D);
	MEMORY_CHECK(heap_D->GetHeapType() == Heap::Type::NORMAL);

	// Get the stats
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 4);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 4);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	// Now walk through the heaps, make sure there is 4 of them
	Heap *hTmp;

	// get the head
	hTmp = MemTest::DebugGetHeapHead();

	MEMORY_CHECK(hTmp != nullptr);

	MEMORY_CHECK(hTmp == heap_D);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == heap_C);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == nullptr);

	hTmp = ((HeapTest *)hTmp)->DebugGetNext();

	MEMORY_CHECK(hTmp == heap_C);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == heap_B);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == heap_D);

	hTmp = ((HeapTest *)hTmp)->DebugGetNext();

	MEMORY_CHECK(hTmp == heap_B);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == heap_A);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == heap_C);

	hTmp = ((HeapTest *)hTmp)->DebugGetNext();

	MEMORY_CHECK(hTmp == heap_A);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == nullptr);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == heap_B);

	// Now remove last -----------------------------------------------------------
	Mem::RemoveHeap(heap_A);

	// Get the stats
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 3);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 4);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	// Now walk through the heaps, make sure there is 3 of them

	// get the head
	hTmp = MemTest::DebugGetHeapHead();

	MEMORY_CHECK(hTmp != nullptr);

	MEMORY_CHECK(hTmp == heap_D);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == heap_C);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == nullptr);

	hTmp = ((HeapTest *)hTmp)->DebugGetNext();

	MEMORY_CHECK(hTmp == heap_C);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == heap_B);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == heap_D);

	hTmp = ((HeapTest *)hTmp)->DebugGetNext();

	MEMORY_CHECK(hTmp == heap_B);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == nullptr);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == heap_C);

	// Now remove last  ------------------------------------------------
	Mem::RemoveHeap(heap_B);

	// Get the stats
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 2);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 4);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	// Now walk through the heaps, make sure there is 2 of them

	// get the head
	hTmp = MemTest::DebugGetHeapHead();

	MEMORY_CHECK(hTmp != nullptr);

	MEMORY_CHECK(hTmp == heap_D);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == heap_C);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == nullptr);

	hTmp = ((HeapTest *)hTmp)->DebugGetNext();

	MEMORY_CHECK(hTmp == heap_C);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == nullptr);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == heap_D);

	// Now remove last------------------------------------------------
	Mem::RemoveHeap(heap_C);

	// Get the stats
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 4);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	// Now walk through the heaps, make sure there is 1 of them

	// get the head
	hTmp = MemTest::DebugGetHeapHead();

	MEMORY_CHECK(hTmp != nullptr);

	MEMORY_CHECK(hTmp == heap_D);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetNext() == nullptr);
	MEMORY_CHECK(((HeapTest *)hTmp)->DebugGetPrev() == nullptr);

	// Now remove last------------------------------------------------
	Mem::RemoveHeap(heap_D);

	// Get the stats
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 0);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 0);
	MEMORY_CHECK(mem_Info.PeakHeapCount == 4);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 0);

	// Now walk through the heaps, make sure there is 1 of them

	// get the head
	hTmp = MemTest::DebugGetHeapHead();

	MEMORY_CHECK(hTmp == nullptr);

	Mem::Destroy();


}

// --- End of File ---
