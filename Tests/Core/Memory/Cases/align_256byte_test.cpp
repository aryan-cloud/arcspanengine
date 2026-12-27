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

MEMORY_TEST(align_256byte_check)
{


	// Initialize the memory system
	Mem::Create();

	// create heap
	Mem::Code  memResult;
	HeapNormal *heap_A;
	memResult = Mem::NormalHeap(heap_A, 100 * 1024, "HEAP_A");
	MEMORY_CHECK(memResult == Mem::Code::OK);

	MEMORY_CHECK(heap_A);
	MEMORY_CHECK(heap_A->GetHeapType() == Heap::Type::NORMAL);

	Dog *p0 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) Dog();
	Dog *p1 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) Dog();
	Dog *p2 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) Dog();
	Dog *p3 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) Dog();
	Dog *p4 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) Dog();
	Dog *p5 = new( heap_A, Mem::Align::Byte_256, __FILE__, __LINE__ ) Dog();

	MEMORY_CHECK(p0 != nullptr);
	MEMORY_CHECK(p1 != nullptr);
	MEMORY_CHECK(p2 != nullptr);
	MEMORY_CHECK(p3 != nullptr);
	MEMORY_CHECK(p4 != nullptr);
	MEMORY_CHECK(p5 != nullptr);

	MEMORY_CHECK(TEST_256_BYTE(p0));
	MEMORY_CHECK(TEST_256_BYTE(p1));
	MEMORY_CHECK(TEST_256_BYTE(p2));
	MEMORY_CHECK(TEST_256_BYTE(p3));
	MEMORY_CHECK(TEST_256_BYTE(p4));
	MEMORY_CHECK(TEST_256_BYTE(p5));

	delete p0;
	delete p1;
	delete p2;
	delete p3;
	delete p4;
	delete p5;

	Mem::Destroy();


}

// --- End of File ---
