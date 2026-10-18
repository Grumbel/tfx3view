#include "framework.hpp"

#include "internal/Visual C++ intrinsics.hpp" // SSE2 intrinsic functions

// Visual C++ intrinsic functions. On Clang and GCC, the '__builtin_' counterparts are used, so no declaration is required.
#if defined COMPILED_BY_VISUAL_CPP

	extern "C" {
		unsigned short __cdecl _byteswap_ushort(unsigned short);
		unsigned long __cdecl _byteswap_ulong(unsigned long);
		unsigned __int64 __cdecl _byteswap_uint64(unsigned __int64);
	}

	// Whatever function is imported from the WinAPI (or passed to one of its functions) requires the standard calling
	//	convention. Since the standard calling convention is different for each architecture, it is handled via macro.
#	if defined COMPILED_FOR_X86
#		define WINAPI_CALL __stdcall
#	elif defined COMPILED_FOR_X86_64
#		define WINAPI_CALL // the Windows x64 ABI supports only one calling convention
#	else
#		error TODO
#	endif

#elif defined COMPILED_BY_CLANG

	// Whatever function is imported from the WinAPI (or passed to one of its functions) requires the standard calling
	//	convention. Since the standard calling convention is different for each architecture, it is handled via macro.
#	if defined COMPILED_FOR_X86
#		define WINAPI_CALL __stdcall
#	elif defined COMPILED_FOR_X86_64
#		define WINAPI_CALL // the Windows x64 ABI supports only one calling convention
#	else
#		error TODO
#	endif

#else
#	error TODO
#endif

#pragma comment(lib, "User32.lib")
extern "C" SignedInt4B WINAPI_CALL MessageBoxA(
	void *					hWnd,
	ASCIICharacter const *	lpText,
	ASCIICharacter const *	lpCaption,
	UnsignedInt4B			uType
);


WONT_RETURN terminate();


// Operators for placement new / delete.
// Technically, they'd need to be included via <new>; defining them here breaks standard compliance:
//		"The placement overloads of operator new and operator delete that employ an additional void * parameter are […] also
//		 known as pointer placement. Their definitions by the Standard C++ library, which it is not permitted for a C++ program
//		 to replace or override, […]"
//	(http://en.wikipedia.org/wiki/Placement_syntax#Default_placement).
// We will break standard compliance here for two reasons:
//		1) Including <new> could cause a huge load of 3rd-party headers being included (i.e. the STL if compiled by Visual
//		   Studio 2010). I don't think any language feature should be hard-wired to the STL.
//		2) Visual C++ 2010 is buggy in that it inserts a needless 'nullptr' test after each placement new. A custom
//		   implementation can use the '__assume()' hint to eliminate this.

void * operator new(Size, void * address) NOEXCEPT {
	assert("new on null", nullptr != address); // work around VS 2010 bug causing needless 'nullptr' test
	return address;
}

void operator delete(void *, void *) NOEXCEPT {
}

void * operator new [] (Size, void * address) NOEXCEPT {
	assert("new on null", nullptr != address); // work around VS 2010 bug causing needless 'nullptr' test
	return address;
}

void operator delete [] (void *, void *) NOEXCEPT {
}


#if defined _DEBUG

#	include "Text.hpp"

	// in "Kernel32.lib", always linked
	extern "C" void WINAPI_CALL OutputDebugStringA(
		ASCIICharacter const * toZeroTerminatedString
	);

	bool shouldIgnoreAssertion(
		char const * const	toMessage,
		char const * const	toSourceFilesName,
		int const			sourceFilesLine
	) {
		ASCIICharacter textBuffer[32768];

		// First, print a message to the debugger's output window, because this will never fail. Mind the format:
		//		<filename> (<line number>): assertion violated:
		//			<message>
		//	because this will enable Visual C++ users to double-click the assertion text and immediately open the corresponding
		//	source file. See MSBuild Team Blog — "MSBuild / Visual Studio aware error messages and message formats".
		auto text = Text::format(range(toBeginningOf(textBuffer), toEndOf(textBuffer) - 1u),
			"\n"
			"%s (%u): assertion violated:\n"
			"    %s\n\n",
			toSourceFilesName, unsigned(sourceFilesLine), toMessage
		);
		(*text.toEnd) = '\0'; // must be zero-terminated for WinAPI
		OutputDebugStringA(textBuffer);


		// Show the message box.
		text = Text::format(range(toBeginningOf(textBuffer), toEndOf(textBuffer) - 1u),
			"in %s (%u):\n"
			"\n"
			"%s\n"
			"\n"
			"(press 'retry' to debug)",
			toSourceFilesName, unsigned(sourceFilesLine), toMessage
		);
		(*text.toEnd) = '\0'; // must be zero-terminated for WinAPI

		switch(MessageBoxA(
			nullptr,
			textBuffer,
			"debug assertion failed",
			  0x00000002 // 'MB_ABORTRETRYIGNORE'
			| 0x00000010 // 'MB_ICONERROR'
			| 0x00010000 // 'MB_SETFOREGROUND'
			| 0x00002000 // 'MB_TASKMODAL' — deactivate all other windows on the thread
		)) {

			case 3: // 'IDABORT'
				terminate();

			case 4: // 'IDRETRY'
				return false; // break into the debugger

			case 5: // 'IDIGNORE'
				return true; // proceed

			default:
				// If the process is shutting down, Windows won't allow any new windows. This will make the message box fail,
				//	and in this case the best option is to break into the debugger (and NOT abort like MFC's 'ASSERT()' does!).
				return false;
		}
	}

#endif // defined _DEBUG


// Compilation date and time as a zero-terminated ASCII string in the format "YYYY-MM-DD hh:mm" (Seconds are useless because
//	there will not be any deployments within the same minute). Can be used by the application.
#if defined COMPILED_BY_VISUAL_CPP
	// Visual C++ has several problems regarding '__DATE__' and '__TIME__'. The strings are usually not statically evaluated
	//	until they are copied. Then, they are still not constant expressions. Any variable using them is evaluated statically
	//	only in the very first indirection. This makes dedicated code necessary.
	// Tested with Visual C++ 2012 for x64.

	// Force static evaluation by copying the literals:
	namespace {
		ASCIICharacter const time[] = __TIME__;
		ASCIICharacter const date[] = __DATE__;
	}

	extern ASCIICharacter const buildDateAndTime[] = {
		// YYYY
		date[ 7],
		date[ 8],
		date[ 9],
		date[10],
		'-',
		// Literals are evaluated statically only for the first indirection — i.e., the comparison must take place right here.
		//	The first character of month is '0' for October, November, and December.
		(date[0] == 'O' || date[0] == 'N' || date[0] == 'D') ? '1' : '0',
		//	The second character is
		//		'1' for January (don't confuse with June or Juli) or November;
		//		'2' for February or December;
		//		'3' for March (don't confuse with May);
		//		…
		((date[0] == 'J' && date[1] == 'a') || date[0] == 'N')	? '1' :
		(date[0] == 'F' || date[0] == 'D')						? '2' :
		(date[0] == 'M' && date[1] == 'a' && date[2] == 'r')	? '3' :
		(date[0] == 'A' && date[1] == 'p')						? '4' :
		(date[0] == 'M' && date[1] == 'a' && date[2] == 'y')	? '5' :
		(date[0] == 'J' && date[1] == 'u' && date[2] == 'n')	? '6' :
		(date[0] == 'J' && date[1] == 'u' && date[2] == 'l')	? '7' :
		(date[0] == 'A' && date[1] == 'u')						? '8' :
		(date[0] == 'S')										? '9' :
																  '0',
		'-',
		// DD
		' ' == date[4] ? '0' : date[4],
		date[5],
		' ',
		// hh
		time[0],
		time[1],
		':',
		// mm
		time[3],
		time[4],
		'\0'
	};

#else

	extern ASCIICharacter const buildDateAndTime[] = {
		// YYYY
		__DATE__[ 7],
		__DATE__[ 8],
		__DATE__[ 9],
		__DATE__[10],
		'-',
		//	The first character of month is '0' for October, November, and December.
		(__DATE__[0] == 'O' || __DATE__[0] == 'N' || __DATE__[0] == 'D') ? '1' : '0',
		//	The second character is
		//		'1' for January (don't confuse with June or Juli) or November;
		//		'2' for February or December;
		//		'3' for March (don't confuse with May);
		//		…
		((__DATE__[0] == 'J' && __DATE__[1] == 'a') || __DATE__[0] == 'N')	? '1' :
		(__DATE__[0] == 'F' || __DATE__[0] == 'D')							? '2' :
		(__DATE__[0] == 'M' && __DATE__[1] == 'a' && __DATE__[2] == 'r')	? '3' :
		(__DATE__[0] == 'A' && __DATE__[1] == 'p')							? '4' :
		(__DATE__[0] == 'M' && __DATE__[1] == 'a' && __DATE__[2] == 'y')	? '5' :
		(__DATE__[0] == 'J' && __DATE__[1] == 'u' && __DATE__[2] == 'n')	? '6' :
		(__DATE__[0] == 'J' && __DATE__[1] == 'u' && __DATE__[2] == 'l')	? '7' :
		(__DATE__[0] == 'A' && __DATE__[1] == 'u')							? '8' :
		(__DATE__[0] == 'S')												? '9' :
																			  '0',
		'-',
		// DD
		' ' == __DATE__[4] ? '0' : __DATE__[4],
		__DATE__[5],
		' ',
		// hh
		__TIME__[0],
		__TIME__[1],
		':',
		// mm
		__TIME__[3],
		__TIME__[4],
		'\0'
	};

#endif


bool isWithin(
	UnsignedInt1B const lowerLimit,
	UnsignedInt1B const value,
	UnsignedInt1B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

	// This works because standard C++ wraps unsigned integer overruns with 2's complement.
	return (value - lowerLimit) <= (upperLimit - lowerLimit);
}

bool isWithin(
	UnsignedInt2B const lowerLimit,
	UnsignedInt2B const value,
	UnsignedInt2B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

	// This works because standard C++ wraps unsigned integer overruns with 2's complement.
	return (value - lowerLimit) <= (upperLimit - lowerLimit);
}

bool isWithin(
	UnsignedInt4B const lowerLimit,
	UnsignedInt4B const value,
	UnsignedInt4B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

	// This works because standard C++ wraps unsigned integer overruns with 2's complement.
	return (value - lowerLimit) <= (upperLimit - lowerLimit);
}

bool isWithin(
	UnsignedInt8B const lowerLimit,
	UnsignedInt8B const value,
	UnsignedInt8B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

	// This works because standard C++ wraps unsigned integer overruns with 2's complement.
	return (value - lowerLimit) <= (upperLimit - lowerLimit);
}

bool isWithin(
	SignedInt1B const lowerLimit,
	SignedInt1B const value,
	SignedInt1B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

#	if defined COMPILED_BY_VISUAL_CPP
		// This hack works with Visual C++ because signed integer overruns will be treated with 2's complement. This is not
		//	backed by the C++ standard.
		return UnsignedInt1B(value - lowerLimit) <= UnsignedInt1B(upperLimit - lowerLimit);
#	else
		return lowerLimit <= value && value <= upperLimit;
#	endif
}

bool isWithin(
	SignedInt2B const lowerLimit,
	SignedInt2B const value,
	SignedInt2B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

#	if defined COMPILED_BY_VISUAL_CPP
		// This hack works with Visual C++ because signed integer overruns will be treated with 2's complement. This is not
		//	backed by the C++ standard.
		return UnsignedInt2B(value - lowerLimit) <= UnsignedInt2B(upperLimit - lowerLimit);
#	else
		return lowerLimit <= value && value <= upperLimit;
#	endif
}

bool isWithin(
	SignedInt4B const lowerLimit,
	SignedInt4B const value,
	SignedInt4B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

#	if defined COMPILED_BY_VISUAL_CPP
		// This hack works with Visual C++ because signed integer overruns will be treated with 2's complement. This is not
		//	backed by the C++ standard.
		return UnsignedInt4B(value - lowerLimit) <= UnsignedInt4B(upperLimit - lowerLimit);
#	else
		return lowerLimit <= value && value <= upperLimit;
#	endif
}

bool isWithin(
	SignedInt8B const lowerLimit,
	SignedInt8B const value,
	SignedInt8B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

#	if defined COMPILED_BY_VISUAL_CPP
		// This hack works with Visual C++ because signed integer overruns will be treated with 2's complement. This is not
		//	backed by the C++ standard.
		return UnsignedInt8B(value - lowerLimit) <= UnsignedInt8B(upperLimit - lowerLimit);
#	else
		return lowerLimit <= value && value <= upperLimit;
#	endif
}

// Returns the minimum of the given objects.
float minimumOf(
	float const & a,
	float const & b
) {
#	if defined COMPILED_BY_VISUAL_CPP
		// Branchless minimum:
		// • Copy both values to XMM registers using '_mm_set_ss()'.
		// • Compute the minimum using '_mm_min_ss()'.
		// • Extract the result using '_mm_cvtss_f32()'.
		return _mm_cvtss_f32(_mm_min_ss(_mm_set_ss(a), _mm_set_ss(b)));
#	elif defined COMPILED_BY_CLANG
		// Branchless maximum:
		//	• Copy each value to a float vector. Since Intel is little endian, the scalar maximum will operate on the fourth
		//	  (the low) value, not on the first. Initialize the remaining scalar to zero, which will be faster than swizzling
		//	  and is also a known dependency breaking operation.
		//	• Compute the maximum using the MINSS instruction.
		//	• Return the scalar component containg the final result.
		// TODO: Really correct?
		__m128 const va = { 0.0f, 0.0f, 0.0f, a };
		__m128 const vb = { 0.0f, 0.0f, 0.0f, b };
		return __builtin_ia32_minss(va, vb)[3];
#	else
#		error TODO
#	endif
}
double minimumOf(
	double const & a,
	double const & b
) {
#	if defined COMPILED_BY_VISUAL_CPP
		// Branchless minimum:
		// • Copy both values to XMM registers using '_mm_set_sd()'.
		// • Compute the minimum using '_mm_min_sd()'.
		// • Extract the result using '_mm_cvtsd_f64()'.
		return _mm_cvtsd_f64(_mm_min_sd(_mm_set_sd(a), _mm_set_sd(b)));
#	elif defined COMPILED_BY_CLANG
		// Branchless maximum:
		//	• Copy each value to a double vector. Since Intel is little endian, the scalar maximum will operate on the second
		//	  (the low) value, not on the first. Initialize the remaining scalar to zero, which will be faster than swizzling
		//	  and is also a known dependency breaking operation.
		//	• Compute the maximum using the MINSD instruction.
		//	• Return the scalar component containg the final result.
		// TODO: Really correct?
		__m128d const va = { 0.0, a };
		__m128d const vb = { 0.0, b };
		return __builtin_ia32_minsd(va, vb)[1];
#	else
#		error TODO
#	endif
}

// Returns the minimum of the given objects.
float maximumOf(
	float const & a,
	float const & b
) {
#	if defined COMPILED_BY_VISUAL_CPP
		// Branchless maximum:
		// • Copy both values to XMM registers using '_mm_set_ss()'.
		// • Compute the maximum using '_mm_max_ss()'.
		// • Extract the result using '_mm_cvtss_f32()'.
		// In Benchmarks, this branchless version performs 30 % worse than the traditional approach. The overall performance of
		//	the terrain renderer, however, is 1 % better (probably du to code locality).
		return _mm_cvtss_f32(_mm_max_ss(_mm_set_ss(a), _mm_set_ss(b)));
#	elif defined COMPILED_BY_CLANG
		// Branchless maximum:
		//	• Copy each value to a float vector. Since Intel is little endian, the scalar maximum will operate on the fourth
		//	  (the low) value, not on the first. Initialize the remaining scalar to zero, which will be faster than swizzling
		//	  and is also a known dependency breaking operation.
		//	• Compute the maximum using the MAXSS instruction.
		//	• Return the scalar component containg the final result.
		// TODO: Really correct?
		__m128 const va = { 0.0f, 0.0f, 0.0f, a };
		__m128 const vb = { 0.0f, 0.0f, 0.0f, b };
		return __builtin_ia32_maxss(va, vb)[3];
#	else
#		error TODO
#	endif
}
double maximumOf(
	double const & a,
	double const & b
) {
#	if defined COMPILED_BY_VISUAL_CPP
		// Branchless maximum:
		//	• Copy both values to XMM registers using '_mm_set_sd()'.
		//	• Compute the maximum using '_mm_max_sd()'.
		//	• Extract the result using '_mm_cvtsd_f64()'.
		// In Benchmarks, this branchless version performs 30 % worse than the traditional approach. The overall performance of
		//	the terrain renderer, however, is 1 % better (probably du to code locality).
		return _mm_cvtsd_f64(_mm_max_sd(_mm_set_sd(a), _mm_set_sd(b)));
#	elif defined COMPILED_BY_CLANG
		// Branchless maximum:
		//	• Copy each value to a double vector. Since Intel is little endian, the scalar maximum will operate on the second
		//	  (the low) value, not on the first. Initialize the remaining scalar to zero, which will be faster than swizzling
		//	  and is also a known dependency breaking operation.
		//	• Compute the maximum using the MAXSD instruction.
		//	• Return the scalar component containg the final result.
		// TODO: Really correct?
		__m128d const va = { 0.0, a };
		__m128d const vb = { 0.0, b };
		return __builtin_ia32_maxsd(va, vb)[1];
#	else
#		error TODO
#	endif
}

// Clamps the given value to the given range.
SignedInt4B clamped(
	SignedInt4B const lowerLimit,
	SignedInt4B const value,
	SignedInt4B const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

	if(value < lowerLimit) {
		return lowerLimit;
	} else if(upperLimit < value) {
		return upperLimit;
	} else {
		return value;
	}
}
float clamped(
	float const lowerLimit,
	float const value,
	float const upperLimit
) {
	assert("invalid limits", lowerLimit <= upperLimit);

	return minimumOf(maximumOf(lowerLimit, value), upperLimit);
}

// Rounds the given IEEE754 single-precision floating-point number to a four-byte signed integer. Over- and underruns are
//	undefined.
SignedInt4B rounded(
	float const & value
) {
#	if defined COMPILED_BY_VISUAL_CPP
		// High-performance rounding:
		// • Copy the value to an XMM register using '_mm_set_ss()'.
		// • Perform the conversion using '_mm_cvt_ss2si()'.
		// In case of an over- or underrun, the signed integer maximum or minimum is returned.
		return _mm_cvt_ss2si(_mm_set_ss(value));
#	elif defined COMPILED_BY_CLANG
		// TODO: Is this correct?
		__m128 const v = { 0.0f, 0.0f, 0.0f, value };
		return __builtin_ia32_cvtss2si(v);
#	else
#		error TODO
#	endif
}

// Truncates the given IEEE754 single-precision floating-point number to a four-byte signed integer. Over- and underruns are
//	undefined.
SignedInt4B truncated(
	float const & value
) {
#	if defined COMPILED_BY_VISUAL_CPP
		// High-performance truncation:
		// • Copy the value to an XMM register using '_mm_set_ss()'.
		// • Perform the conversion using '_mm_cvtt_ss2si()'.
		// In case of an over- or underrun, the signed integer maximum or minimum is returned.
		return _mm_cvtt_ss2si(_mm_set_ss(value));
#	elif defined COMPILED_BY_CLANG
		// TODO: '__builtin_ia32_cvttss2si()' does not seem to be supported :(
		return SignedInt4B(value);
#	else
#		error TODO
#	endif
}

// Swaps the endianness of the given value.
UnsignedInt2B bigEndian(
	UnsignedInt1B const value
) {
	return value;
}
UnsignedInt2B bigEndian(
	UnsignedInt2B const value
) {
#	if defined COMPILED_BY_VISUAL_CPP
		return _byteswap_ushort(value);
#	elif defined COMPILED_BY_CLANG
		// Clang does not provide '__builtin_bswap16()' for consistency with GCC. The following instructions should generate a
		//	single swap operation on x86, though:
		return (value >> 8u) | (value << 8u);
#	else
#		error TODO
#	endif
}
UnsignedInt4B bigEndian(
	UnsignedInt4B const value
) {
#	if defined COMPILED_BY_VISUAL_CPP
		return _byteswap_ulong(value);
#	elif defined COMPILED_BY_CLANG
		return __builtin_bswap32(value);
#	else
#		error TODO
#	endif
}
UnsignedInt8B bigEndian(
	UnsignedInt8B const value
) {
#	if defined COMPILED_BY_VISUAL_CPP
		return _byteswap_uint64(value);
#	elif defined COMPILED_BY_CLANG
		return __builtin_bswap64(value);
#	else
#		error TODO
#	endif
}


NonCopyAssignable::NonCopyAssignable() {
}


// Override the C run-time library:
#if defined COMPILED_BY_VISUAL_CPP
#	include "internal/Visual C++ run-time library.hpp"
#	if defined COMPILED_TO_EXECUTABLE
#		include "internal/Visual C++ EXE.hpp"
#	elif defined COMPILED_TO_DYNAMIC_LIBRARY
		// TODO
#	else
#		error TODO
#	endif
#elif defined COMPILED_BY_CLANG
	// No custom CRT written yet.
#else
#	error TODO
#endif
