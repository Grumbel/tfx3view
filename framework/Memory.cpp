#include "framework.hpp"

#include "Memory.hpp"

#if defined(COMPILED_FOR_WINDOWS)
#	include "Windows.hpp"
#elif defined(COMPILED_FOR_LINUX)
#	include <cstdlib>
#	include <cstring>
#endif

#include "output streams.hpp" // 'errors'



#if defined COMPILED_BY_VISUAL_CPP
	// Visual C++ intrinsic functions. On Clang and GCC, the '__builtin_' counterparts are used, so no declaration is required.

	// From <intrin.h>:
	extern "C" void * __cdecl memset(void *, int, size_t);
	extern "C" int __cdecl memcmp(void const *, void const *, size_t);

	// From <cstring>:
	extern "C" void * __cdecl memmove(void * _Dst, void const * _Src, size_t _Size);

#endif


void * operator new (
	Size const size
) {
	return Memory::reserve(size);
}

void * operator new[] (
	Size const size
) {
	return Memory::reserve(size);
}

void operator delete (
	void * const address
) {
	// C++' operator delete must be able to handle 'nullptr'. See � 5.3.5, clause 2:
	//		"In the first alternative (delete object), the value of the operand of delete may be a null pointer value"
	// 'Memory::release()', however, does not allow this; so this case is caught here.
	if(nullptr != address) {
		Memory::release(address);
	}
}

void operator delete[] (
	void * address // CAUTION: MUST NOT BE DECLARED 'const'; VISUAL C++ 2010 WOULDN'T ACCEPT IT THEN!
) {
	// C++' operator delete must be able to handle 'nullptr'. See � 5.3.5, clause 2:
	//		"In the second alternative (delete array), the value of the operand of delete may be a null pointer value"
	// 'Memory::release()', however, does not allow this; so this case is caught here.
	if(nullptr != address) {
		Memory::release(address);
	}
}

void operator delete (
	void * address,
	Size
) {
	if(nullptr != address) {
		Memory::release(address);
	}
}

void operator delete[] (
	void * address,
	Size
) {
	if(nullptr != address) {
		Memory::release(address);
	}
}

namespace Memory {

	// Default constructor. Prints "error: bad allocation request" to 'errors'.
	BadAllocationException::BadAllocationException() { // !RECONSIDER! Declare "= default" in C++0x
		errors << "bad allocation request\n";
	}

	// Reserves memory of the given size, in bytes. The content of the memory will be undefined.
	void * reserve(Size const size) {
#if defined(COMPILED_FOR_WINDOWS)
		if(auto const toNewMemory = Windows::tryToReserve(size)) return toNewMemory;
		throw BadAllocationException();
#elif defined(COMPILED_FOR_LINUX)
		if (void * p = std::malloc(size ? size : 1)) return p;
		throw BadAllocationException();
#else
#	error unsupported platform
#endif
	}

	// Reallocates the given block of memory to the given size. The memory block must have been allocated previously. Any new
	//	content will be undefined.
	void * reallocate(void * const previousAddress, Size const newSize) {
#if defined(COMPILED_FOR_WINDOWS)
		if(auto const toNewMemory = Windows::tryToReallocate(previousAddress, newSize)) return toNewMemory;
		throw BadAllocationException();
#elif defined(COMPILED_FOR_LINUX)
		if (void * p = std::realloc(previousAddress, newSize ? newSize : 1)) return p;
		throw BadAllocationException();
#else
#	error unsupported platform
#endif
	}

	// Releases reserved memory at the given address.
	void release(void const * address) {
#if defined(COMPILED_FOR_WINDOWS)
		return Windows::release(address);
#elif defined(COMPILED_FOR_LINUX)
		std::free(const_cast<void *>(address));
#else
#	error unsupported platform
#endif
	}

	// Compares the given memory regions for equality.
	bool equals(
		void const * toA,
		void const * toB,
		Size		 size
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return 0 == memcmp(toA, toB, size);
#		elif defined(COMPILED_BY_CLANG) || defined(COMPILED_BY_GCC)
			return 0 == __builtin_memcmp(toA, toB, size);
#		else
#			error unsupported compiler
#		endif
	}

	// Copies memory from the given source range to the given destination.
	// (complexity: linear in size)
	void copy(
		Byte * const		toDestination,
		Byte const * const	toSourcesBeginning,
		Byte const * const	toSourcesEnd
	) {
		assert("invalid copy range", toSourcesBeginning <= toSourcesEnd); // zero copying is allowed; negative copying isn't
#		if defined COMPILED_BY_VISUAL_CPP
			memmove(toDestination, toSourcesBeginning, toSourcesEnd - toSourcesBeginning);
#		elif defined(COMPILED_BY_CLANG) || defined(COMPILED_BY_GCC)
			__builtin_memmove(toDestination, toSourcesBeginning, toSourcesEnd - toSourcesBeginning);
#		else
#			error unsupported compiler
#		endif
	}

	// Zeroes the given range of memory.
	// (complexity: linear in length of region)
	void zero(
		Byte * toRegionsBeginning,
		Byte * toRegionsEnd
	) {
		assert("invalid zero range", toRegionsBeginning <= toRegionsEnd);
#		if defined COMPILED_BY_VISUAL_CPP
			memset(toRegionsBeginning, 0, toRegionsEnd - toRegionsBeginning);
#		elif defined(COMPILED_BY_CLANG) || defined(COMPILED_BY_GCC)
			__builtin_memset(toRegionsBeginning, 0, toRegionsEnd - toRegionsBeginning);
#		else
#			error unsupported compiler
#		endif
	}


} // namespace Memory
