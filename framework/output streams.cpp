#include "framework.hpp"

#include "output streams.hpp"

#include "Text.hpp"



// Visual C++ intrinsic functions. On Clang and GCC, the '__builtin_' counterparts are used, so no declaration is required.
#if defined COMPILED_BY_VISUAL_CPP

	// Copied from <intrin.h>:
	extern "C" Number __cdecl strlen(char const *);

#endif


OutputStream::~OutputStream() NOEXCEPT {
}


// An output stream which will save its input nowhere. Simplifies the implementation of stream writers, because there is no need
//	for a zombie state any more.
class NullStream
	: public OutputStream
{
public:

	void append(
		Range<Byte const> const &
	) override {
	}

};

ASCIIStreamWriter::ASCIIStreamWriter(
	OutputStream & itsStream
)
	: myToStream(&itsStream)
{
}

OutputStream & ASCIIStreamWriter::bindTo(
	OutputStream & newStream
) {
	auto const toPreviousStream = myToStream;
	myToStream = &newStream;
	return *toPreviousStream;
}

void ASCIIStreamWriter::append(
	Range<ASCIICharacter const> const & output
) {
	assert("invalid output stream bound", nullptr != myToStream);

	return myToStream->append(reinterpreted<Byte const>(output));
}

// Example: log << "oh hai!";
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &				stream,
	ASCIICharacter const * const	toZeroTerminatedString
) {
#	if defined COMPILED_BY_VISUAL_CPP
		stream.append(range(toZeroTerminatedString, strlen(toZeroTerminatedString)));
#	elif defined(COMPILED_BY_CLANG) || defined(COMPILED_BY_GCC)
		stream.append(range(toZeroTerminatedString, __builtin_strlen(toZeroTerminatedString)));
#	else
#		error TODO
#	endif
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &					stream,
	Range<ASCIICharacter const> const &	text
) {
	stream.append(text);
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &				stream,
	Range<UTF16Unit const> const &	text
) {
	auto const * toUnit = text.toBeginning;
	while(toUnit < text.toEnd) {
		auto const output = (128u > *toUnit) ? ASCIICharacter(*toUnit) : ASCIICharacter('?');
		stream << output;
		++toUnit;
	}
	return stream;
}

// Example: log << '!';
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &		stream,
	ASCIICharacter const	ASCIICharacter
) {
	stream.append(range(&ASCIICharacter, &ASCIICharacter + 1));
	return stream;
}

// Example: log << u"oh hai!";
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	UTF16Unit const *	toZeroTerminatedString
) {
	while(L'\0' != *toZeroTerminatedString) {
		stream << ((128u > *toZeroTerminatedString) ? ASCIICharacter(*toZeroTerminatedString) : '?');
		++toZeroTerminatedString;
	}
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	UnsignedInt1B const	number
) {
	ASCIICharacter resultingText[sizeof "255"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	UnsignedInt2B const	number
) {
	ASCIICharacter resultingText[sizeof "65536"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	UnsignedInt4B const	number
) {
	ASCIICharacter resultingText[sizeof "4294967295"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	UnsignedInt8B const	number
) {
	ASCIICharacter resultingText[sizeof "18446744073709551615"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	SignedInt1B const	number
) {
	ASCIICharacter resultingText[sizeof "-128"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	SignedInt2B const	number
) {
	ASCIICharacter resultingText[sizeof "-32768"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	SignedInt4B const	number
) {
	ASCIICharacter resultingText[sizeof "-2147483648"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	SignedInt8B const	number
) {
	ASCIICharacter resultingText[sizeof "-9223372036854775808"];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	double const		number
) {
	ASCIICharacter resultingText[349];
	stream.append(Text::toDecimalString(number, toBeginningOf(resultingText)));
	return stream;
}


// Prints the given string to "errors" and then throws 'Exception'.
// Using a static, non-inline function to throw guarantees minimal overhead at normal execution, at the cost of few additional
//	cycles if an exception is actually thrown.
// static // instance-independent
#if defined(COMPILED_BY_VISUAL_CPP)
__declspec(noinline noreturn)
#elif defined(COMPILED_BY_CLANG) || defined(COMPILED_BY_GCC)
__attribute__((noinline, noreturn))
#endif
void Exception::raise(
	ASCIICharacter const * const toErrorAsZeroTerminatedString
) {
	assert("invalid exception text", nullptr != toErrorAsZeroTerminatedString);

	errors << toErrorAsZeroTerminatedString << '\n';
	throw Exception();
}


ASCIIStreamWriter & operator << (ASCIIStreamWriter & stream, long number) {
	return stream << static_cast<SignedInt8B>(number);
}
ASCIIStreamWriter & operator << (ASCIIStreamWriter & stream, unsigned long number) {
	return stream << static_cast<UnsignedInt8B>(number);
}
