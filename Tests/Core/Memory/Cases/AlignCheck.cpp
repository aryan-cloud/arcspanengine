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

#define TEST_4_BYTE(ptr)      ( ((size_t)ptr & 0x03) == 0 )
#define TEST_8_BYTE(ptr)      ( ((size_t)ptr & 0x07) == 0 )
#define TEST_16_BYTE(ptr)     ( ((size_t)ptr & 0x0F) == 0 )
#define TEST_32_BYTE(ptr)     ( ((size_t)ptr & 0x1F) == 0 )
#define TEST_64_BYTE(ptr)     ( ((size_t)ptr & 0x3F) == 0 )
#define TEST_128_BYTE(ptr)    ( ((size_t)ptr & 0x7F) == 0 )
#define TEST_256_BYTE(ptr)    ( ((size_t)ptr & 0xFF) == 0 )

//---------------------------------------------------------------------------
// Test Files:
// Single step, set break points, but do not modify it
//---------------------------------------------------------------------------

MEMORY_TEST(AlignCheck)
{


	// Initialize the memory system
	Mem::Create();

	// create heap
	Mem::Code memResult;

	HeapNormal *heap_A;
	memResult = Mem::NormalHeap(heap_A, 50 * 1024, "HEAP_A");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::NORMAL);

	char *p0 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 200 ];
	char *p1 = new( heap_A, Mem::Align::Byte_16, __FILE__, __LINE__ ) char[ 200 ];
	char *p2 = new( heap_A, Mem::Align::Byte_16, __FILE__, __LINE__ ) char[ 200 ];
	char *p3 = new( heap_A, Mem::Align::Byte_16, __FILE__, __LINE__ ) char[ 200 ];
	char *p4 = new( heap_A, Mem::Align::Byte_64, __FILE__, __LINE__ ) char[ 200 ];
	char *p5 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 200 ];
	char *p6 = new( heap_A, Mem::Align::Byte_64, __FILE__, __LINE__ ) char[ 200 ];
	char *p7 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 200 ];
	char *p8 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) char[ 200 ];
	char *p9 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) char[ 200 ];

	MEMORY_CHECK(TEST_4_BYTE(p0));
	MEMORY_CHECK(TEST_16_BYTE(p1));
	MEMORY_CHECK(TEST_16_BYTE(p2));
	MEMORY_CHECK(TEST_16_BYTE(p3));
	MEMORY_CHECK(TEST_64_BYTE(p4));
	MEMORY_CHECK(TEST_4_BYTE(p5));
	MEMORY_CHECK(TEST_64_BYTE(p6));
	MEMORY_CHECK(TEST_4_BYTE(p7));
	MEMORY_CHECK(TEST_256_BYTE(p8));
	MEMORY_CHECK(TEST_256_BYTE(p9));

	Mem::Info info;
	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 10);
	MEMORY_CHECK(info.CurrBytesUsed == 10 * ( 200 ));
	MEMORY_CHECK(info.CurrHeapCount == 1);
	MEMORY_CHECK(info.CurrNumAlloc == 10);
	MEMORY_CHECK(info.PeakBytesUsed == 10 * ( 200 ));
	MEMORY_CHECK(info.PeakHeapCount == 1);
	MEMORY_CHECK(info.PeakNumAlloc == 10);

	// CHECK the memory of each HEAP
	Heap::Info HeapInfo;

	heap_A->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == 10 * ( 200 ));
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 10);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_A") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == 200 * ( 10 ));
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 10);
	MEMORY_CHECK(HeapInfo.TotalSize == 50 * 1024);

	Mem::Destroy();


}

// --- End of File ---
