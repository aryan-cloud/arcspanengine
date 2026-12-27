//-----------------------------------------------------------------------------
// Copyright 2025, Ed Keenan, all rights reserved.
//-----------------------------------------------------------------------------

// --------------------------------
// ---      DO NOT MODIFY       ---
// --------------------------------

#ifndef DOG_H
#define DOG_H

class Dog final
{
public:
	//constructors
	Dog();
	Dog(int inA, int inB, int inC);
	Dog(const Dog &inDog);
	Dog &operator = (const Dog &inDog);
	Dog(Dog &&) = delete;
	Dog &operator = (Dog &&) = delete;
	~Dog();

private:
	int a;
	int b;
	int c;
};

#endif

// ---  End of File ---
