//---------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//---------------------------------------------------------------

#include "TestSupport.h"
#include "ArcspanMemory.h"
#include "Dog.h"

using namespace Arcspan::Core::Memory;

//---------------------------------------------------------------
// MACROS Test
//---------------------------------------------------------------
#define TEST_4_BYTE(ptr)      ( ((size_t)ptr & 0x03) == 0 )
#define TEST_8_BYTE(ptr)      ( ((size_t)ptr & 0x07) == 0 )
#define TEST_16_BYTE(ptr)     ( ((size_t)ptr & 0x0F) == 0 )
#define TEST_32_BYTE(ptr)     ( ((size_t)ptr & 0x1F) == 0 )
#define TEST_64_BYTE(ptr)     ( ((size_t)ptr & 0x3F) == 0 )
#define TEST_128_BYTE(ptr)    ( ((size_t)ptr & 0x7F) == 0 )
#define TEST_256_BYTE(ptr)    ( ((size_t)ptr & 0xFF) == 0 )

//---------------------------------------------------------------
// Test Files:
// Single step, set break points, but do not modify it
//---------------------------------------------------------------

MEMORY_TEST(test1_trackCheck)
{


	// Initialize the memory system
	Mem::Create();

	// create heap
	Mem::Code memResult;
	HeapNormal *heap_A;
	memResult = Mem::NormalHeap(heap_A, 100 * 1024, "HEAP_A");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::NORMAL);

	HeapNormal *heap_B;
	memResult = Mem::NormalHeap(heap_B, 50 * 1024, "HEAP_B");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_B);
	MEMORY_CHECK(heap_B->GetHeapType() == Heap::Type::NORMAL);

	HeapNormal *heap_C;
	memResult = Mem::NormalHeap(heap_C, 500 * 1024, "HEAP_C");
	MEMORY_CHECK(memResult == Mem::Code::OK);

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
	char *p8 = new( heap_B, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 15 * 1024 ];
	char *p9 = new( heap_C, Mem::Align::Byte_4, __FILE__, __LINE__ ) char[ 7 * 1024 ];

	MEMORY_CHECK(TEST_4_BYTE(p0));
	MEMORY_CHECK(TEST_4_BYTE(p1));
	MEMORY_CHECK(TEST_4_BYTE(p2));
	MEMORY_CHECK(TEST_4_BYTE(p3));
	MEMORY_CHECK(TEST_4_BYTE(p4));
	MEMORY_CHECK(TEST_4_BYTE(p5));
	MEMORY_CHECK(TEST_4_BYTE(p6));
	MEMORY_CHECK(TEST_4_BYTE(p7));
	MEMORY_CHECK(TEST_4_BYTE(p8));
	MEMORY_CHECK(TEST_4_BYTE(p9));

	Mem::Info info;

	Mem::GetInfo(info);

	// CHECK the global memory
	MEMORY_CHECK(info.CurrAllocIndex == 10);
	MEMORY_CHECK(info.CurrBytesUsed == ( 5 + 60 + 200 + 8 + 15 + 10 + 15 + 7 ) * 1024 + ( 200 + 300 ));
	MEMORY_CHECK(info.CurrHeapCount == 3);
	MEMORY_CHECK(info.CurrNumAlloc == 10);
	MEMORY_CHECK(info.PeakBytesUsed == ( 5 + 60 + 200 + 8 + 15 + 10 + 15 + 7 ) * 1024 + ( 200 + 300 ));
	MEMORY_CHECK(info.PeakHeapCount == 3);
	MEMORY_CHECK(info.PeakNumAlloc == 10);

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
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == ( 5 + 15 + 15 ) * 1024 + 200);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 4);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_B") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 5 + 15 + 15 ) * 1024 + 200);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 4);
	MEMORY_CHECK(HeapInfo.TotalSize == 50 * 1024);

	heap_C->GetInfo(HeapInfo);
	MEMORY_CHECK(HeapInfo.CurrBytesUsed == ( 200 + 8 + 7 ) * 1024);
	MEMORY_CHECK(HeapInfo.CurrNumAlloc == 3);
	MEMORY_CHECK(strcmp(HeapInfo.Name, "HEAP_C") == 0);
	MEMORY_CHECK(HeapInfo.PeakBytesUsed == ( 200 + 8 + 7 ) * 1024);
	MEMORY_CHECK(HeapInfo.PeakNumAlloc == 3);
	MEMORY_CHECK(HeapInfo.TotalSize == 500 * 1024);

	// walk the tracking block list per heap
	Block *Tcurr;
	Block *Tprev;

	// HEAP A------------------------------------------------------------
	Tprev = nullptr;
	Tcurr = heap_A->GetTrackingHead();
	MEMORY_CHECK(Tcurr != nullptr);

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 8);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() != nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == nullptr);
	MEMORY_CHECK(Tcurr->GetLineNum() == 64);

	Tprev = Tcurr;
	Tcurr = Tcurr->GetHeapNext();

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 4);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() != nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == Tprev);
	MEMORY_CHECK(Tcurr->GetLineNum() == 60);

	Tprev = Tcurr;
	Tcurr = Tcurr->GetHeapNext();

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 1);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() == nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == Tprev);
	MEMORY_CHECK(Tcurr->GetLineNum() == 57);

	// HEAP B--------------------------------------------------------------
	Tprev = nullptr;
	Tcurr = heap_B->GetTrackingHead();
	MEMORY_CHECK(Tcurr != nullptr);

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 9);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() != nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == nullptr);
	MEMORY_CHECK(Tcurr->GetLineNum() == 65);

	Tprev = Tcurr;
	Tcurr = Tcurr->GetHeapNext();

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 7);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() != nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == Tprev);
	MEMORY_CHECK(Tcurr->GetLineNum() == 63);

	Tprev = Tcurr;
	Tcurr = Tcurr->GetHeapNext();

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 3);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() != nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == Tprev);
	MEMORY_CHECK(Tcurr->GetLineNum() == 59);

	Tprev = Tcurr;
	Tcurr = Tcurr->GetHeapNext();

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 2);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() == nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == Tprev);
	MEMORY_CHECK(Tcurr->GetLineNum() == 58);

	// HEAP C-------------------------------------------------------------
	Tprev = nullptr;
	Tcurr = heap_C->GetTrackingHead();
	MEMORY_CHECK(Tcurr != nullptr);

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 10);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() != nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == nullptr);
	MEMORY_CHECK(Tcurr->GetLineNum() == 66);

	Tprev = Tcurr;
	Tcurr = Tcurr->GetHeapNext();

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 6);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() != nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == Tprev);
	MEMORY_CHECK(Tcurr->GetLineNum() == 62);

	Tprev = Tcurr;
	Tcurr = Tcurr->GetHeapNext();

	MEMORY_CHECK(Tcurr->GetAllocIndex() == 5);
	MEMORY_CHECK(strcmp(Tcurr->GetFileName(), "TrackCheck.cpp") == 0);
	MEMORY_CHECK(Tcurr->GetHeapNext() == nullptr);
	MEMORY_CHECK(Tcurr->GetHeapPrev() == Tprev);
	MEMORY_CHECK(Tcurr->GetLineNum() == 61);

	Mem::Destroy();


}

// --- End of File ---
