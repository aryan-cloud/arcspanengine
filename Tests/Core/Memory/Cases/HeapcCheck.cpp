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

MEMORY_TEST(test1_heapcCheck)
{


	// Initialize the memory system
	Mem::Create();

	// create heap
	Mem::Code memReturn;
	HeapNormal *heap_A;
	HeapNormal *heap_B;
	HeapNormal *heap_C;

	memReturn = Mem::NormalHeap(heap_A, 100 * 1024, "HEAP_A");
	MEMORY_CHECK(memReturn == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::NORMAL);

	memReturn = Mem::NormalHeap(heap_B, 50 * 1024, "HEAP_B");
	MEMORY_CHECK(memReturn == Mem::Code::OK);

	MEMORY_CHECK(heap_B);
	MEMORY_CHECK(heap_B->GetHeapType() == Heap::Type::NORMAL);

	memReturn = Mem::NormalHeap(heap_C, 500 * 1024, "HEAP_C");
	MEMORY_CHECK(memReturn == Mem::Code::OK);

	MEMORY_CHECK(heap_C);
	MEMORY_CHECK(heap_C->GetHeapType() == Heap::Type::NORMAL);

	char *p0 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 300 ];
	char *p1 = new( heap_B, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 200 ];
	char *p2 = new( heap_B, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 5 * 1024 ];
	char *p3 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 60 * 1024 ];
	char *p4 = new( heap_C, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 200 * 1024 ];
	char *p5 = new( heap_C, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 8 * 1024 ];
	char *p6 = new( heap_B, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 15 * 1024 ];
	char *p7 = new( heap_A, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 10 * 1024 ];

	MEMORY_CHECK(TEST_4_BYTE(p0));
	MEMORY_CHECK(TEST_4_BYTE(p1));
	MEMORY_CHECK(TEST_4_BYTE(p2));
	MEMORY_CHECK(TEST_4_BYTE(p3));
	MEMORY_CHECK(TEST_4_BYTE(p4));
	MEMORY_CHECK(TEST_4_BYTE(p5));
	MEMORY_CHECK(TEST_4_BYTE(p6));
	MEMORY_CHECK(TEST_4_BYTE(p7));

	Mem::Info info;
	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 8);
	MEMORY_CHECK(info.CurrBytesUsed == ( 5 + 60 + 200 + 8 + 15 + 10 ) * 1024 + ( 200 + 300 ));
	MEMORY_CHECK(info.CurrHeapCount == 3);
	MEMORY_CHECK(info.CurrNumAlloc == 8);
	MEMORY_CHECK(info.PeakBytesUsed == ( 5 + 60 + 200 + 8 + 15 + 10 ) * 1024 + ( 200 + 300 ));
	MEMORY_CHECK(info.PeakHeapCount == 3);
	MEMORY_CHECK(info.PeakNumAlloc == 8);

	// CHECK the memory of each HEAP
	Heap::Info HeapInfo;

	heap_A->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == ( 60 + 10 ) * 1024 + 300);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 3);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_A") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 60 + 10 ) * 1024 + 300);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 3);
	MEMORY_CHECK(HeapInfo.TotalSize == 100 * 1024);

	heap_B->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == ( 5 + 15 ) * 1024 + 200);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 3);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_B") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 5 + 15 ) * 1024 + 200);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 3);
	MEMORY_CHECK(HeapInfo.TotalSize == 50 * 1024);

	heap_C->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == ( 200 + 8 ) * 1024);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 2);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_C") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 200 + 8 ) * 1024);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 2);
	MEMORY_CHECK(HeapInfo.TotalSize == 500 * 1024);

	delete[] p0;
	delete[] p1;
	delete[] p2;
	delete[] p3;
	delete[] p4;
	delete[] p5;
	delete[] p6;
	delete[] p7;

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 8);
	MEMORY_CHECK(info.CurrBytesUsed == 0);
	MEMORY_CHECK(info.CurrHeapCount == 3);
	MEMORY_CHECK(info.CurrNumAlloc == 0);
	MEMORY_CHECK(info.PeakBytesUsed == ( 5 + 60 + 200 + 8 + 15 + 10 ) * 1024 + ( 200 + 300 ));
	MEMORY_CHECK(info.PeakHeapCount == 3);
	MEMORY_CHECK(info.PeakNumAlloc == 8);

	// CHECK the memory of each HEAP

	heap_A->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == 0);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 0);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_A") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 60 + 10 ) * 1024 + 300);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 3);
	MEMORY_CHECK(HeapInfo.TotalSize == 100 * 1024);

	heap_B->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == 0);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 0);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_B") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 5 + 15 ) * 1024 + 200);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 3);
	MEMORY_CHECK(HeapInfo.TotalSize == 50 * 1024);

	heap_C->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == 0);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 0);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_C") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 200 + 8 ) * 1024);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 2);
	MEMORY_CHECK(HeapInfo.TotalSize == 500 * 1024);

	Mem::RemoveHeap(heap_A);
	Mem::RemoveHeap(heap_B);
	Mem::RemoveHeap(heap_C);

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 8);
	MEMORY_CHECK(info.CurrBytesUsed == 0);
	MEMORY_CHECK(info.CurrHeapCount == 0);
	MEMORY_CHECK(info.CurrNumAlloc == 0);
	MEMORY_CHECK(info.PeakBytesUsed == ( 5 + 60 + 200 + 8 + 15 + 10 ) * 1024 + ( 200 + 300 ));
	MEMORY_CHECK(info.PeakHeapCount == 3);
	MEMORY_CHECK(info.PeakNumAlloc == 8);

	Mem::Destroy();


}

// --- End of File ---
