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

MEMORY_TEST(fixed_overflow2)
{


	// Initialize the memory system
	Mem::Create();

	// create heap
	HeapFixed *heap_A;
	Mem::Code memResult;
	memResult = Mem::FixedHeap(heap_A, 10, 512, "HEAP_A_FIXBLOCK");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::FIXED);

	// create heap
	HeapNormal *heap_Overflow;
	memResult = Mem::NormalHeap(heap_Overflow, 200 * 1024, "HEAP_OVERFLOW");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_Overflow);
	MEMORY_CHECK(heap_Overflow->GetHeapType() == Heap::Type::NORMAL);

	// Set overflow
	heap_A->SetOverflowHeap(heap_Overflow);
	MEMORY_CHECK(heap_Overflow == heap_A->GetOverflowHeap());

	Mem::Info info;

	char *pA0 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA1 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA2 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA3 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA4 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA5 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA6 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA7 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA8 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pA9 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];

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
	MEMORY_CHECK((size_t) pA1 == ( (size_t) pA0 + ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA2 == ( (size_t) pA0 + 2 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA3 == ( (size_t) pA0 + 3 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA4 == ( (size_t) pA0 + 4 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA5 == ( (size_t) pA0 + 5 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA6 == ( (size_t) pA0 + 6 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA7 == ( (size_t) pA0 + 7 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA8 == ( (size_t) pA0 + 8 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pA9 == ( (size_t) pA0 + 9 * ( 512 + sizeof(Block) ) ));

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 10);
	MEMORY_CHECK(info.CurrBytesUsed == 10 * ( 512 ));
	MEMORY_CHECK(info.CurrHeapCount == 2);
	MEMORY_CHECK(info.CurrNumAlloc == 10);
	MEMORY_CHECK(info.PeakBytesUsed == 10 * ( 512 ));
	MEMORY_CHECK(info.PeakHeapCount == 2);
	MEMORY_CHECK(info.PeakNumAlloc == 10);

	char *pB0 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];

	MEMORY_CHECK(TEST_4_BYTE(pA0));

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 11);
	MEMORY_CHECK(info.CurrBytesUsed == 11 * ( 512 ));
	MEMORY_CHECK(info.CurrHeapCount == 2);
	MEMORY_CHECK(info.CurrNumAlloc == 11);
	MEMORY_CHECK(info.PeakBytesUsed == 11 * ( 512 ));
	MEMORY_CHECK(info.PeakHeapCount == 2);
	MEMORY_CHECK(info.PeakNumAlloc == 11);

	// Check the overflow heap...
	Heap *pTmp = nullptr;
	memResult = Mem::GetHeapByAddr(pTmp, pB0);
	MEMORY_CHECK(memResult == Mem::Code::OK);
	MEMORY_CHECK(pTmp != nullptr);

	Heap::Info heapInfo;
	pTmp->GetInfo(heapInfo);

	MEMORY_CHECK(strcmp(heapInfo.Name, "HEAP_OVERFLOW") == 0);

	delete pB0;
	delete pA1;
	delete pA5;

	Mem::GetInfo(info);
	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 11);
	MEMORY_CHECK(info.CurrBytesUsed == 8 * ( 512 ));
	MEMORY_CHECK(info.CurrHeapCount == 2);
	MEMORY_CHECK(info.CurrNumAlloc == 8);
	MEMORY_CHECK(info.PeakBytesUsed == 11 * ( 512 ));
	MEMORY_CHECK(info.PeakHeapCount == 2);
	MEMORY_CHECK(info.PeakNumAlloc == 11);

	char *pC0 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pC1 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pC2 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];
	char *pC3 = new( heap_A, __FILE__, __LINE__ ) char[ 512 ];

	MEMORY_CHECK(TEST_4_BYTE(pC0));
	MEMORY_CHECK(TEST_4_BYTE(pC1));
	MEMORY_CHECK(TEST_4_BYTE(pC2));
	MEMORY_CHECK(TEST_4_BYTE(pC3));

	MEMORY_CHECK((size_t) pC0 == ( (size_t) pA0 + 5 * ( 512 + sizeof(Block) ) ));
	MEMORY_CHECK((size_t) pC1 == ( (size_t) pA0 + 1 * ( 512 + sizeof(Block) ) ));

	memResult = Mem::GetHeapByAddr(pTmp, pC2);
	MEMORY_CHECK(memResult == Mem::Code::OK);
	MEMORY_CHECK(pTmp != nullptr);

	MEMORY_CHECK(pTmp == heap_Overflow);

	memResult = Mem::GetHeapByAddr(pTmp, pC3);
	MEMORY_CHECK(memResult == Mem::Code::OK);
	MEMORY_CHECK(pTmp != nullptr);

	MEMORY_CHECK(pTmp == heap_Overflow);

	Mem::GetInfo(info);
	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 15);
	MEMORY_CHECK(info.CurrBytesUsed == 12 * ( 512 ));
	MEMORY_CHECK(info.CurrHeapCount == 2);
	MEMORY_CHECK(info.CurrNumAlloc == 12);
	MEMORY_CHECK(info.PeakBytesUsed == 12 * ( 512 ));
	MEMORY_CHECK(info.PeakHeapCount == 2);
	MEMORY_CHECK(info.PeakNumAlloc == 12);

	Mem::Destroy();


}

// --- End of File ---
