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
MEMORY_TEST(Add4Allocs_RemoveAll_TrackingThroughHeap_Global)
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
	Mem::Code memResult;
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

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 4 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 4);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 4 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 4);

	// OK, now all 4 allocations are created, now look at track info from heap.
	Block *t0 = Mem::DebugGetGlobalTrackingHead();

	MEMORY_CHECK(t0 != nullptr);
	MEMORY_CHECK(t0->GetAllocIndex() == 4);
	MEMORY_CHECK(strcmp(t0->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t0->GetLineNum() == 73);
	MEMORY_CHECK(t0->GetGlobalPrev() == nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() != nullptr);

	Block *t1 = t0->GetGlobalNext();

	MEMORY_CHECK(t1 != nullptr);
	MEMORY_CHECK(t1->GetAllocIndex() == 3);
	MEMORY_CHECK(strcmp(t1->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t1->GetLineNum() == 72);
	MEMORY_CHECK(t1->GetGlobalPrev() == t0);
	MEMORY_CHECK(t1->GetGlobalNext() != nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() == t1);

	Block *t2 = t1->GetGlobalNext();

	MEMORY_CHECK(t2 != nullptr);
	MEMORY_CHECK(t2->GetAllocIndex() == 2);
	MEMORY_CHECK(strcmp(t2->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t2->GetLineNum() == 71);
	MEMORY_CHECK(t2->GetGlobalPrev() == t1);
	MEMORY_CHECK(t2->GetGlobalNext() != nullptr);
	MEMORY_CHECK(t1->GetGlobalNext() == t2);

	Block *t3 = t2->GetGlobalNext();

	MEMORY_CHECK(t3 != nullptr);
	MEMORY_CHECK(t3->GetAllocIndex() == 1);
	MEMORY_CHECK(strcmp(t3->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t3->GetLineNum() == 70);
	MEMORY_CHECK(t3->GetGlobalPrev() == t2);
	MEMORY_CHECK(t3->GetGlobalNext() == nullptr);
	MEMORY_CHECK(t2->GetGlobalNext() == t3);

	// Now remove the last one --------------------------------------------

	delete p0;

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 3 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 3);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 4 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 4);

	// OK, now all 4 allocations are created 1 deleted, now look at track info from heap.
	t0 = Mem::DebugGetGlobalTrackingHead();

	MEMORY_CHECK(t0 != nullptr);
	MEMORY_CHECK(t0->GetAllocIndex() == 4);
	MEMORY_CHECK(strcmp(t0->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t0->GetLineNum() == 73);
	MEMORY_CHECK(t0->GetGlobalPrev() == nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() != nullptr);

	t1 = t0->GetGlobalNext();

	MEMORY_CHECK(t1 != nullptr);
	MEMORY_CHECK(t1->GetAllocIndex() == 3);
	MEMORY_CHECK(strcmp(t1->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t1->GetLineNum() == 72);
	MEMORY_CHECK(t1->GetGlobalPrev() == t0);
	MEMORY_CHECK(t1->GetGlobalNext() != nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() == t1);

	t2 = t1->GetGlobalNext();

	MEMORY_CHECK(t2 != nullptr);
	MEMORY_CHECK(t2->GetAllocIndex() == 2);
	MEMORY_CHECK(strcmp(t2->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t2->GetLineNum() == 71);
	MEMORY_CHECK(t2->GetGlobalPrev() == t1);
	MEMORY_CHECK(t2->GetGlobalNext() == nullptr);
	MEMORY_CHECK(t1->GetGlobalNext() == t2);

	t3 = t2->GetGlobalNext();

	MEMORY_CHECK(t3 == nullptr);


	// Now remove the last one --------------------------------------------

	delete p1;

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 2 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 2);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 4 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 4);

	// OK, now all 4 allocations are created 1 deleted, now look at track info from heap.
	t0 = Mem::DebugGetGlobalTrackingHead();

	MEMORY_CHECK(t0 != 0);
	MEMORY_CHECK(t0->GetAllocIndex() == 4);
	MEMORY_CHECK(strcmp(t0->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t0->GetLineNum() == 73);
	MEMORY_CHECK(t0->GetGlobalPrev() == nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() != nullptr);

	t1 = t0->GetGlobalNext();

	MEMORY_CHECK(t1 != nullptr);
	MEMORY_CHECK(t1->GetAllocIndex() == 3);
	MEMORY_CHECK(strcmp(t1->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t1->GetLineNum() == 72);
	MEMORY_CHECK(t1->GetGlobalPrev() == t0);
	MEMORY_CHECK(t1->GetGlobalNext() == nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() == t1);

	t2 = t1->GetGlobalNext();

	MEMORY_CHECK(t2 == nullptr);

	// Now remove the last one --------------------------------------------

	delete p2;

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 1 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 1);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 4 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 4);

	// OK, now all 4 allocations are created 1 deleted, now look at track info from heap.
	t0 = Mem::DebugGetGlobalTrackingHead();

	MEMORY_CHECK(t0 != nullptr);
	MEMORY_CHECK(t0->GetAllocIndex() == 4);
	MEMORY_CHECK(strcmp(t0->GetFileName(), "Add4Allocs_RemoveAll_TrackingThroughHeap_Global.cpp") == 0);
	MEMORY_CHECK(t0->GetLineNum() == 73);
	MEMORY_CHECK(t0->GetGlobalPrev() == nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() == nullptr);

	t1 = t0->GetGlobalNext();

	MEMORY_CHECK(t1 == nullptr);

	// Now remove the last one --------------------------------------------

	delete p3;

	// Yes it works.
	Mem::GetInfo(mem_Info);

	MEMORY_CHECK(mem_Info.CurrBytesUsed == 0);
	MEMORY_CHECK(mem_Info.CurrHeapCount == 1);
	MEMORY_CHECK(mem_Info.CurrNumAlloc == 0);
	MEMORY_CHECK(mem_Info.PeakBytesUsed == 4 * sizeof(Dog));
	MEMORY_CHECK(mem_Info.PeakHeapCount == 1);
	MEMORY_CHECK(mem_Info.PeakNumAlloc == 4);

	// OK, now all 4 allocations are created 1 deleted, now look at track info from heap.
	t0 = Mem::DebugGetGlobalTrackingHead();

	MEMORY_CHECK(t0 == nullptr);

	Mem::Destroy();


}

// --- End of File ---
