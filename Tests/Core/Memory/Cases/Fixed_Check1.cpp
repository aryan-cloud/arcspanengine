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

MEMORY_TEST(fixed_check1)
{


	// Initialize the memory system
	Mem::Create();

	// create heap
	HeapFixed *heap_A;
	Mem::Code memResult;
	memResult = Mem::FixedHeap(heap_A, 100, 200, "HEAP_A_FIXBLOCK");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::FIXED);

	Mem::Info info;

	char *pA0 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA1 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA2 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA3 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA4 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA5 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA6 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA7 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA8 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pA9 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];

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
	MEMORY_CHECK((size_t) pA1 == ( (size_t) pA0 + ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA2 == ( (size_t) pA0 + 2 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA3 == ( (size_t) pA0 + 3 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA4 == ( (size_t) pA0 + 4 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA5 == ( (size_t) pA0 + 5 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA6 == ( (size_t) pA0 + 6 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA7 == ( (size_t) pA0 + 7 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA8 == ( (size_t) pA0 + 8 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA9 == ( (size_t) pA0 + 9 * ( 200 + sizeof(Block) ) ));


	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 10);
	MEMORY_CHECK(info.CurrBytesUsed == 10 * ( 200 ));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 10);
	MEMORY_CHECK(info.PeakBytesUsed == 10 * ( 200 ));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 10);

	delete pA2;
	delete pA4;
	delete pA5;
	delete pA7;

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 10);
	MEMORY_CHECK(info.CurrBytesUsed == 6 * ( 200 ));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 6);
	MEMORY_CHECK(info.PeakBytesUsed == 10 * ( 200 ));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 10);

	char *pB0 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB1 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB2 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB3 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB4 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB5 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB6 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB7 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB8 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pB9 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];

	MEMORY_CHECK(TEST_4_BYTE(pB0));
	MEMORY_CHECK(TEST_4_BYTE(pB1));
	MEMORY_CHECK(TEST_4_BYTE(pB2));
	MEMORY_CHECK(TEST_4_BYTE(pB3));
	MEMORY_CHECK(TEST_4_BYTE(pB4));
	MEMORY_CHECK(TEST_4_BYTE(pB5));
	MEMORY_CHECK(TEST_4_BYTE(pB6));
	MEMORY_CHECK(TEST_4_BYTE(pB7));
	MEMORY_CHECK(TEST_4_BYTE(pB8));
	MEMORY_CHECK(TEST_4_BYTE(pB9));

	// datum - pA0
	MEMORY_CHECK(pA0);

	// Make sure they are next to each other
	MEMORY_CHECK((size_t) pB0 == ( (size_t) pA0 + 7 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB1 == ( (size_t) pA0 + 5 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB2 == ( (size_t) pA0 + 4 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB3 == ( (size_t) pA0 + 2 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB4 == ( (size_t) pA0 + 10 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB5 == ( (size_t) pA0 + 11 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB6 == ( (size_t) pA0 + 12 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB7 == ( (size_t) pA0 + 13 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB8 == ( (size_t) pA0 + 14 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pB9 == ( (size_t) pA0 + 15 * ( 200 + sizeof(Block) ) ));

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 20);
	MEMORY_CHECK(info.CurrBytesUsed == 16 * ( 200 ));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 16);
	MEMORY_CHECK(info.PeakBytesUsed == 16 * ( 200 ));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 16);

	delete pB2;
	delete pB4;
	delete pB5;
	delete pB6;

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 20);
	MEMORY_CHECK(info.CurrBytesUsed == 12 * ( 200 ));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 12);
	MEMORY_CHECK(info.PeakBytesUsed == 16 * ( 200 ));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 16);

	char *pC0 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pC1 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pC2 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pC3 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];
	char *pC4 = new( heap_A, __FILE__, __LINE__ ) char[ 200 ];

	MEMORY_CHECK(TEST_4_BYTE(pC0));
	MEMORY_CHECK(TEST_4_BYTE(pC1));
	MEMORY_CHECK(TEST_4_BYTE(pC2));
	MEMORY_CHECK(TEST_4_BYTE(pC3));
	MEMORY_CHECK(TEST_4_BYTE(pC4));

	// datum - pA0
	MEMORY_CHECK(pA0);

	// Make sure they are next to each other
	MEMORY_CHECK((size_t) pC0 == ( (size_t) pA0 + 12 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pC1 == ( (size_t) pA0 + 11 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pC2 == ( (size_t) pA0 + 10 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pC3 == ( (size_t) pA0 + 4 * ( 200 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pC4 == ( (size_t) pA0 + 16 * ( 200 + sizeof(Block) ) ));

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 25);
	MEMORY_CHECK(info.CurrBytesUsed == 17 * ( 200 ));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 17);
	MEMORY_CHECK(info.PeakBytesUsed == 17 * ( 200 ));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 17);

	Mem::Destroy();


}

// --- End of File ---
