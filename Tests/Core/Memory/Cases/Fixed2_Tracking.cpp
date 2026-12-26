//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#include "TestSupport.h"
#include "ArcspanMemory.h"
#include "Dog.h"
using namespace Arcspan::Core::Memory;
//--------------------------------------------------------------------------
// MACROS Test
//--------------------------------------------------------------------------
#define TEST_4_BYTE(ptr)      ( ((size_t)ptr & 0x3) == 0 )
#define TEST_8_BYTE(ptr)      ( ((size_t)ptr & 0x7) == 0 )
#define TEST_16_BYTE(ptr)     ( ((size_t)ptr & 0xF) == 0 )
#define TEST_32_BYTE(ptr)     ( ((size_t)ptr & 0x1F) == 0 )
#define TEST_64_BYTE(ptr)     ( ((size_t)ptr & 0x3F) == 0 )
#define TEST_128_BYTE(ptr)    ( ((size_t)ptr & 0x7F) == 0 )
#define TEST_256_BYTE(ptr)    ( ((size_t)ptr & 0xFF) == 0 )

//---------------------------------------------------------------------------
// Test Files:
// Single step, set break points, but do not modify it
//---------------------------------------------------------------------------

MEMORY_TEST(Fixed2_Tracking)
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

	// create heap
	HeapFixed *heap_A;
	Mem::Code memResult;
	memResult = Mem::FixedHeap(heap_A, 100, sizeof(Dog), "HEAP_A_FIXBLOCK");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::FIXED);

	Mem::Info info;

	Dog *pA0 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA1 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA2 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA3 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA4 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA5 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA6 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA7 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA8 = new( heap_A, __FILE__, __LINE__ ) Dog();
	Dog *pA9 = new( heap_A, __FILE__, __LINE__ ) Dog();

	MEMORY_CHECK(TEST_4_BYTE(pA0));
	MEMORY_CHECK(TEST_4_BYTE(pA1));
	MEMORY_CHECK(TEST_4_BYTE(pA2));
	MEMORY_CHECK(TEST_4_BYTE(pA3));
	MEMORY_CHECK(TEST_4_BYTE(pA4));
	MEMORY_CHECK(TEST_4_BYTE(pA5));
	MEMORY_CHECK(TEST_4_BYTE(pA6));
	MEMORY_CHECK(TEST_4_BYTE(pA7));
	MEMORY_CHECK(TEST_4_BYTE(pA8));
	MEMORY_CHECK(TEST_4_BYTE(pA9));

	// datum - pA0
	MEMORY_CHECK(pA0);

	// Make sure they are next to each other
	MEMORY_CHECK((size_t) pA1 == ( (size_t) pA0 + ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA2 == ( (size_t) pA0 + 2 * ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA3 == ( (size_t) pA0 + 3 * ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA4 == ( (size_t) pA0 + 4 * ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA5 == ( (size_t) pA0 + 5 * ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA6 == ( (size_t) pA0 + 6 * ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA7 == ( (size_t) pA0 + 7 * ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA8 == ( (size_t) pA0 + 8 * ( sizeof(Dog) + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA9 == ( (size_t) pA0 + 9 * ( sizeof(Dog) + sizeof(Block) ) ));

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 10);
	MEMORY_CHECK(info.CurrBytesUsed == 10 * sizeof(Dog));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 10);
	MEMORY_CHECK(info.PeakBytesUsed == 10 * sizeof(Dog));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 10);

	delete pA0;
	delete pA8;
	delete pA3;
	delete pA7;
	delete pA5;
	delete pA9;

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 10);
	MEMORY_CHECK(info.CurrBytesUsed == 4 * sizeof(Dog));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 4);
	MEMORY_CHECK(info.PeakBytesUsed == 10 * sizeof(Dog));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 10);

	// OK, now all 5 allocations are created, now look at track info from heap.
	Block *t0 = Mem::DebugGetGlobalTrackingHead();

	MEMORY_CHECK(t0 != nullptr);
	MEMORY_CHECK(t0->GetAllocIndex() == 7);
	MEMORY_CHECK(strcmp(t0->GetFileName(), "Fixed2_Tracking.cpp") == 0);
	MEMORY_CHECK(t0->GetLineNum() == 63);
	MEMORY_CHECK(t0->GetGlobalPrev() == nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() != nullptr);

	Block *t1 = t0->GetGlobalNext();

	MEMORY_CHECK(t1 != nullptr);
	MEMORY_CHECK(t1->GetAllocIndex() == 5);
	MEMORY_CHECK(strcmp(t1->GetFileName(), "Fixed2_Tracking.cpp") == 0);
	MEMORY_CHECK(t1->GetLineNum() == 61);
	MEMORY_CHECK(t1->GetGlobalPrev() == t0);
	MEMORY_CHECK(t1->GetGlobalNext() != nullptr);
	MEMORY_CHECK(t0->GetGlobalNext() == t1);

	Block *t2 = t1->GetGlobalNext();

	MEMORY_CHECK(t2 != nullptr);
	MEMORY_CHECK(t2->GetAllocIndex() == 3);
	MEMORY_CHECK(strcmp(t2->GetFileName(), "Fixed2_Tracking.cpp") == 0);
	MEMORY_CHECK(t2->GetLineNum() == 59);
	MEMORY_CHECK(t2->GetGlobalPrev() == t1);
	MEMORY_CHECK(t2->GetGlobalNext() != nullptr);
	MEMORY_CHECK(t1->GetGlobalNext() == t2);

	Block *t3 = t2->GetGlobalNext();

	MEMORY_CHECK(t3 != nullptr);
	MEMORY_CHECK(t3->GetAllocIndex() == 2);
	MEMORY_CHECK(strcmp(t3->GetFileName(), "Fixed2_Tracking.cpp") == 0);
	MEMORY_CHECK(t3->GetLineNum() == 58);
	MEMORY_CHECK(t3->GetGlobalPrev() == t2);
	MEMORY_CHECK(t3->GetGlobalNext() == nullptr);
	MEMORY_CHECK(t2->GetGlobalNext() == t3);

	Mem::Destroy();


}

// --- End of File ---
