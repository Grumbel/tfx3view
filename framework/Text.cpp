#include "Text.hpp"

// TODO!
extern "C" SignedInt4B __cdecl _gcvt_s(ASCIICharacter *, Number, double, SignedInt4B);

// Visual C++ intrinsic functions. On Clang and GCC, the '__builtin_' counterparts are used, so no declaration is required.
#if defined COMPILED_BY_VISUAL_CPP

	// Copied from <intrin.h>:
	extern "C" int __cdecl memcmp(void const *, void const *, size_t);
	extern "C" size_t __cdecl strlen(char const *);

#endif


namespace Text {

	// Returns the number of characters in the given, zero-terminated string.
	// (complexity: linear in length of string)
	Number lengthOf(
		ASCIICharacter const * const toZeroTerminatedASCIIString
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return strlen(toZeroTerminatedASCIIString);
#		elif defined COMPILED_BY_CLANG
			return __builtin_strlen(toZeroTerminatedASCIIString);
#		else
#			error TODO
#		endif
	}
	Number lengthOf(
		UTF16Unit const * const toZeroTerminatedUTF16String
	) {

		auto toCharacter = toZeroTerminatedUTF16String;
		while(L'\0' != *toCharacter) {
			++toCharacter;
		}

		return Number(toCharacter - toZeroTerminatedUTF16String);
	}

	// Creates a range from the given zero-terminated string.
	// (complexity: linear in length of string)
	Range<ASCIICharacter const> const range(
		ASCIICharacter const * const toZeroTerminatedASCIIString
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			Range<ASCIICharacter const> const result = {
				toZeroTerminatedASCIIString,
				toZeroTerminatedASCIIString + strlen(toZeroTerminatedASCIIString)
			};
#		elif defined COMPILED_BY_CLANG
			Range<ASCIICharacter const> const result = {
				toZeroTerminatedASCIIString,
				toZeroTerminatedASCIIString + __builtin_strlen(toZeroTerminatedASCIIString)
			};
#		else
#			error TODO
#		endif
		return result;
	}
	Range<UTF16Unit const> const range(
		UTF16Unit const * const toZeroTerminatedUTF16String
	) {
		Range<UTF16Unit const> const result = {
			toZeroTerminatedUTF16String,
			toZeroTerminatedUTF16String + lengthOf(toZeroTerminatedUTF16String)
		};

		return result;
	}

	// Creates a range from the given zero-terminated string.
	// (complexity: linear in length of string)
	Range<ASCIICharacter> const range(
		ASCIICharacter * const toZeroTerminatedASCIIString
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			Range<ASCIICharacter> const result = {
				toZeroTerminatedASCIIString,
				toZeroTerminatedASCIIString + strlen(toZeroTerminatedASCIIString)
			};
#		elif defined COMPILED_BY_CLANG
			Range<ASCIICharacter> const result = {
				toZeroTerminatedASCIIString,
				toZeroTerminatedASCIIString + __builtin_strlen(toZeroTerminatedASCIIString)
			};
#		else
#			error TODO
#		endif
		return result;
	}

	// (complexity: linear in length of string)
	Number copyZeroTerminated(
		ASCIICharacter *		toDestination,
		ASCIICharacter const *	toSource
	) {
		auto length = Number(-1); // to not count the terminating zero

		do {
			(*toDestination) = (*toSource);
			++toDestination;
			++length;
		} while('\0' != *toSource++);

		return length;
	}
	Number copyZeroTerminated(
		UTF16Unit *			toDestination,
		UTF16Unit const *	toSource
	) {
		auto length = Number(-1); // to not count the terminating zero

		do {
			(*toDestination) = (*toSource);
			++toDestination;
			++length;
		} while(L'\0' != *toSource++);

		return length;
	}

	bool isLowerCaseAlphabetical(
		ASCIICharacter const character
	) {
		return isWithin('a', character, 'z');
	}

	bool isUpperCaseAlphabetical(
		ASCIICharacter const character
	) {
		return isWithin('A', character, 'Z');
	}

	bool isAlphabetical(
		ASCIICharacter const character
	) {
		return isLowerCaseAlphabetical(character) || isUpperCaseAlphabetical(character);
	}

	bool isDecimalDigit(
		ASCIICharacter const character
	) {
		return isWithin('0', character, '9');
	}

	ASCIICharacter toDcimalDigit(
		UnsignedInt const number
	) {
		assert("invalid decimal digit", isWithin(0u, number, 9u));
		return ASCIICharacter('0' + number);
	}

	UnsignedInt decimalDigitToNumber(
		ASCIICharacter const character
	) {
		assert("invalid decimal digit", isWithin('0', character, '9'));
		return character - '0';
	}

	ASCIICharacter toHexadecimalDigit(
		UnsignedInt const number
	) {
		assert("invalid hexadecimal digit", isWithin(0u, number, 15u));
		return "0123456789ABCDEF"[number];
	}

	bool isWhitespace(
		ASCIICharacter const character
	) {
		// The first 32 characters of the ASCII are all either non-printable (e.g. ACK, ESC) or printable whitespace (e.g. TAB);
		//	the 33rd character is the space character. All of these count as whitespace.
		return 32u >= UnsignedInt(character);
	}

	bool isWhitespaceButNotLineBreak(
		ASCIICharacter const character
	) {
		// The first 32 characters of the ASCII are all either non-printable (e.g. ACK, ESC) or printable whitespace (e.g. TAB);
		//	the 33rd character is the space character. All of these count as whitespace.
		return 32u >= UnsignedInt(character) && '\n' != character;
	}

	// Returns the upper case version of the given character.
	ASCIICharacter upperCase(
		ASCIICharacter const character
	) {
		return isWithin('a', character, 'z') ? (character - 32) : character;
	}
	UTF16Unit upperCase(
		UTF16Unit const character
	) {
		return isWithin(L'a', character, L'z') ? (character - 32) : character;
	}

	// Returns the lower case version of the given character.
	ASCIICharacter lowerCase(
		ASCIICharacter const character
	) {
		return isWithin('A', character, 'Z') ? (character + 32) : character;
	}
	UTF16Unit lowerCase(
		UTF16Unit const character
	) {
		return isWithin(L'A', character, L'Z') ? (character + 32) : character;
	}

	// Determines whether the given strings equal.
	// (complexity: linear in length of shorter string)
	bool equal(
		Range<ASCIICharacter const> const & a,
		Range<ASCIICharacter const> const & b
	) {
		if(sizeOf(a) != sizeOf(b)) {
			return false;
		}

#		if defined COMPILED_BY_VISUAL_CPP
			return 0 == memcmp(a.toBeginning, b.toBeginning, sizeOf(a));
#		elif defined COMPILED_BY_CLANG
			return 0 == __builtin_memcmp(a.toBeginning, b.toBeginning, sizeOf(a));
#		else
#			error TODO
#		endif
	}

	// Determines whether the given strings equal.
	// (complexity: linear in length of shorter string)
	bool equal(
		Range<UTF16Unit const> const & a,
		Range<UTF16Unit const> const & b
	) {
		if(sizeOf(a) != sizeOf(b)) {
			return false;
		}

#		if defined COMPILED_BY_VISUAL_CPP
			return 0 == memcmp(a.toBeginning, b.toBeginning, sizeOf(a));
#		elif defined COMPILED_BY_CLANG
			return 0 == __builtin_memcmp(a.toBeginning, b.toBeginning, sizeOf(a));
#		else
#			error TODO
#		endif
	}

	// Determines whether the given strings equal without case sensitivity.
	// (complexity: linear in length of shorter string)
	bool equalCaseInsensitive(
		Range<ASCIICharacter const> const & a,
		Range<ASCIICharacter const> const & b
	) {
		if(sizeOf(a) != sizeOf(b)) {
			return false;
		}

		for(auto toA = a.toBeginning, toB = b.toBeginning; toA < a.toEnd; ++toA, ++toB) {
			if(lowerCase(*toA) != lowerCase(*toB)) {
				return false;
			}
		}
		return true;
	}

	// Moves the given range's beginning to the first non-whitespace character, or to the end. Any white space, control
	//	characters or line breaks will be skipped.
	void skipWhitespace(
		Range<ASCIICharacter const> & text
	) {
		while(text.toBeginning < text.toEnd && isWhitespace(*text.toBeginning)) {
			++text.toBeginning;
		}
	}

	// Moves the given range's beginning to the first non-whitespace character, line break, or to the end. Any white space or
	//	control characters will be skipped.
	void skipWhitespaceButNotLineBreaks(
		Range<ASCIICharacter const> & text
	) {
		while(text.toBeginning < text.toEnd && isWhitespaceButNotLineBreak(*text.toBeginning)) {
			++text.toBeginning;
		}
	}

	// Moves the given range's beginning to behind the current line.
	// Useful for parsers to skip single-line comments.
	void skipLine(
		Range<ASCIICharacter const> & text
	) {
		while(text.toBeginning < text.toEnd && '\n' != *text.toBeginning) {
			++text.toBeginning;
		}
	}

	// Reads an identifier, enclosed in double quotes. The identifier is returned (without double quotes) after having moved
	//	'text's beginning to behind the closing double quotes.
	// No whitespace is skipped before the identifier is read. If no double quote is found at the initial position or if it
	//	is incomplete, a syntax error is raised.
	Range<ASCIICharacter const> const readIdentifier(
		Range<ASCIICharacter const> & text
	) {
		if('\"' != *text.toBeginning || 2u > lengthOf(text)) {
			throw Text::SyntaxError("expected an identifier in double quotes");
		}
		++text.toBeginning; // skip the double quote

		auto const toIdentifiersBeginning = text.toBeginning;
		while('"' != *text.toBeginning) {

			if(text.toBeginning >= text.toEnd) {
				throw Text::SyntaxError("unexpected end of text in identifier");
			}

			++text.toBeginning;
		} // while not end of text and not end of identifier
		auto const toIdentifiersEnd = text.toBeginning;

		++text.toBeginning; // skip the double quote

		return ::range(toIdentifiersBeginning, toIdentifiersEnd);
	}

	// Counts the lines of text in the given range.
	// Useful for parsers: error messages typically require a line where the error occured. Instead of complicating the parser
	//	by keeping track of the current line, it will just keep track of the current text position. Only if an error occurs, the
	//	number of lines from the beginning of the text to the current position is counted to print an error message.
	// (complexity: linear in length of text)
	Number countLinesIn(
		Range<ASCIICharacter const> const & text
	) {
		if(isEmpty(text)) {
			return 0; // empty text does not occupy any lines
		}

		// The number of lines is often requested in two cases:
		//	1) An error occurred while parsing and the parser needs to count the number of lines until the current position.
		//	2) A script file (e.g. INI) is pre-parsed to allocate resources according to the number of lines in it.
		// Case 1) will have the text at the current position cached, because it has just been parsed. In case 2), it is useful
		//	to keep the beginning of the text in cache because it will be interpreted right after this function returned.
		// Therefore, some cache misses can be saved by actually parsing the text back-to-front.
		Number result = 1u; // non-empty text occupies at least one line
		auto toCharacter = toEndOf(text) - 1u;
		do {
			if('\n' == *toCharacter) {
				++result;
			}
		} while(--toCharacter != toBeginningOf(text));

		return result;
	}

	// Converts the given ASCII string to a UTF-16 string.
	// (complexity: linear in length of string)
	void toUTF16(
		Range<ASCIICharacter const> const &	source,
		Range<UTF16Unit> const &			destination
	) {
		assert("insufficient space for ASCII to UTF-16 conversion", lengthOf(destination) >= lengthOf(source));

		// ASCII to UTF16 conversion is very easy: just zero-extend the character value to 16 bits. It is, however, important
		//	that there are only ASCII characters (i.e. 7-bit characters) in the source string.
		auto toSource = source.toBeginning;
		auto toDestination = destination.toBeginning;
		while(toSource < source.toEnd) {
			assert("non-ASCII character in ASCII to UTF-16 conversion", 128u > UnsignedInt1B(*toSource));
			*(toDestination++) = UTF16Unit(*(toSource++));
		}

	}

	namespace {

		// Converts the given unsigned integer number to a string. The string must be of sufficient room; a pointer to the end
		//	of the written number is returned.
		// 'highestPowerOfTen' is the largest power of ten that has influence on the result, e.g. 100 for numbers up to 255.
		template <
			typename				UnsignedInteger,
			UnsignedInteger const	highestPowerOfTen
		> ASCIICharacter * formatUnsignedInteger(
			UnsignedInteger			value,
			ASCIICharacter * const	toDestination
		) {
			assert("invalid output buffer", nullptr != toDestination);

			// Handle the case that nothing would be written if the number was zero.
			if(0u == value) {
				*toDestination = '0';
				return toDestination + 1;
			}

			auto * toCharacter = toDestination;

			// Iterate through all relevant powers of ten.
			for(auto currentBase = highestPowerOfTen; currentBase > 0u; currentBase /= 10u) {
				auto const currentDigit = value / currentBase;

				// If at least one digit has already been written or if the current digit is non-zero, write it.
				if((toCharacter > toDestination) || (0u < currentDigit)) {
					*(toCharacter++) = ASCIICharacter('0' + currentDigit);
					value %= currentBase; // (result is recycled from the division a few lines above)
				} // if number must be printed

			} // for each base

			return toCharacter;
		}


	} // namespace

	// Converts the given integer number to a string of decimal digits. The destination provided must be large enough to store
	//	the result. There is no terminating zero; a pointer to the end of the written number is returned.
	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt1B const	number,
		ASCIICharacter		toDestination[sizeof "255"]
	) {
		// Perform the conversion using the native integer type, which is the fastest.
		return ::range(toDestination, formatUnsignedInteger<UnsignedInt, 100u>(number, toDestination));
	}

	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt2B const	number,
		ASCIICharacter		toDestination[sizeof "65536"]
	) {
		// Perform the conversion using the native integer type, which is the fastest.
		static_assert(sizeof(UnsignedInt) >= sizeof(UnsignedInt2B), "native integer type too small");
		return ::range(toDestination, formatUnsignedInteger<UnsignedInt, 10000u>(number, toDestination));
	}

	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt4B const	number,
		ASCIICharacter		toDestination[sizeof "4294967295"]
	) {
		// Perform the conversion using the native integer type, which is the fastest.
		static_assert(sizeof(UnsignedInt) >= sizeof(UnsignedInt4B), "native integer type too small");
		return ::range(toDestination, formatUnsignedInteger<UnsignedInt, 1000000000u>(number, toDestination));
	}

	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt8B const	number,
		ASCIICharacter		toDestination[sizeof "18446744073709551615"]
	) {
		return ::range(toDestination, formatUnsignedInteger<UnsignedInt8B, 10000000000000000000ull>(number, toDestination));
	}

	Range<ASCIICharacter> const toDecimalString(
		SignedInt1B const	number,
		ASCIICharacter		toDestination[sizeof "-128"]
	) {
		auto const isNegative = 0 > number;
		if(isNegative) {
			toDestination[0] = '-';
			++toDestination;
		}

		// Perform the conversion using the native integer type, which is the fastest. This also simplifies handling -128, which
		//	would remain -128 if it was negated due to two's complement representation.
		return ::range(
			toDestination,
			formatUnsignedInteger<UnsignedInt, 100u>(isNegative ? 0u - UnsignedInt(number) : UnsignedInt(number), toDestination)
		);
	}

	Range<ASCIICharacter> const toDecimalString(
		SignedInt2B const	number,
		ASCIICharacter		toDestination[sizeof "-32768"]
	) {
		auto const isNegative = 0 > number;
		if(isNegative) {
			toDestination[0] = '-';
			++toDestination;
		}

		// Perform the conversion using the native integer type, which is the fastest. This also simplifies handling -32768,
		//	which would remain -32768 if it was negated due to two's complement representation.
		return ::range(
			toDestination,
			formatUnsignedInteger<UnsignedInt, 10000u>(isNegative ? 0u - UnsignedInt(number) : UnsignedInt(number), toDestination)
		);
	}

	Range<ASCIICharacter> const toDecimalString(
		SignedInt4B const	number,
		ASCIICharacter		toDestination[sizeof "-2147483648"]
	) {
		// -2147483648 must be handled seperately, as it would remain -2147483647 if it was negated due to two's complement
		//	representation.
		if(-2147483647 - 1 == number) {
			toDestination[ 0] = '-';
			toDestination[ 1] = '2';
			toDestination[ 2] = '1';
			toDestination[ 3] = '4';
			toDestination[ 4] = '7';
			toDestination[ 5] = '4';
			toDestination[ 6] = '8';
			toDestination[ 7] = '3';
			toDestination[ 8] = '6';
			toDestination[ 9] = '4';
			toDestination[10] = '8';
			return ::range(toDestination, toDestination + 11);
		}

		auto const isNegative = 0 > number;
		if(isNegative) {
			toDestination[0] = '-';
			++toDestination;
		}

		return ::range(
			toDestination,
			formatUnsignedInteger<UnsignedInt, 1000000000u>(isNegative ? 0u - UnsignedInt(number) : UnsignedInt(number), toDestination)
		);
	}

	Range<ASCIICharacter> const toDecimalString(
		SignedInt8B const	number,
		ASCIICharacter		toDestination[sizeof "-9223372036854775808"]
	) {
		// -9223372036854775808 must be handled seperately, as it would remain -9223372036854775808 if it was negated due to two's
		//	complement representation.
		if(-9223372036854775807ll - 1 == number) {
			toDestination[ 0] = '-';
			toDestination[ 1] = '9';
			toDestination[ 2] = '2';
			toDestination[ 3] = '2';
			toDestination[ 4] = '3';
			toDestination[ 5] = '3';
			toDestination[ 6] = '7';
			toDestination[ 7] = '2';
			toDestination[ 8] = '0';
			toDestination[ 9] = '3';
			toDestination[10] = '6';
			toDestination[11] = '8';
			toDestination[12] = '5';
			toDestination[13] = '4';
			toDestination[14] = '7';
			toDestination[15] = '7';
			toDestination[16] = '5';
			toDestination[17] = '8';
			toDestination[18] = '0';
			toDestination[19] = '8';
			return ::range(toDestination, 20u);
		}

		auto const isNegative = 0 > number;
		if(isNegative) {
			toDestination[0] = '-';
			++toDestination;
		}

		return ::range(
			toDestination,
			formatUnsignedInteger<UnsignedInt8B, 1000000000000000000ull>(isNegative ? 0ull - UnsignedInt8B(number) : UnsignedInt8B(number), toDestination)
		);
	}

	// Convertes the given integer to a string of hexadecimal digits with zero padding. The destination provided must be large
	//	enough to store the result. There is no terminating zero; a pointer to the end of the written number is returned.
	Range<ASCIICharacter> const toHexadecimalZeroPaddedString(
		UnsignedInt2B const number,
		ASCIICharacter		toDestination[sizeof "FFFF"]
	) {
		toDestination[0] = toHexadecimalDigit((number & 0xF000) >> 12u);
		toDestination[1] = toHexadecimalDigit((number & 0x0F00) >>  8u);
		toDestination[2] = toHexadecimalDigit((number & 0x00F0) >>  4u);
		toDestination[3] = toHexadecimalDigit((number & 0x000F) >>  0u);

		return ::range(
			toDestination,
			toDestination + 4
		);
	}
	Range<UTF16Unit> const toHexadecimalZeroPaddedString(
		UnsignedInt2B const number,
		UTF16Unit			toDestination[sizeof "FFFF"]
	) {
		toDestination[0] = UTF16Unit(toHexadecimalDigit((number & 0xF000) >> 12u));
		toDestination[1] = UTF16Unit(toHexadecimalDigit((number & 0x0F00) >>  8u));
		toDestination[2] = UTF16Unit(toHexadecimalDigit((number & 0x00F0) >>  4u));
		toDestination[3] = UTF16Unit(toHexadecimalDigit((number & 0x000F) >>  0u));

		return ::range(
			toDestination,
			toDestination + 4
		);
	}

	// TODO: Make own implementation!
	Range<ASCIICharacter> const toDecimalString(
		double const	number,
		ASCIICharacter	toDestination[349]
	) {
		_gcvt_s(toDestination, 349, number, 6);
		return range(toDestination);
	}

	// Converts the given decimal string range to an 8-byte unsigned number. After the function has returned, the given range's
	//	beginning will be either at its end or at the first character that was not recognized as part of the number.
	// If no number is found at the initial position, a syntax error is raised.
	UnsignedInt8B uInt8BfromDecimal(
		Range<ASCIICharacter const> & string
	) {
		UnsignedInt8B result = 0u;
		if(string.toBeginning >= string.toEnd || false == isDecimalDigit(*string.toBeginning)) {
			throw Text::SyntaxError("expected a decimal number");
		}

		while((string.toBeginning < string.toEnd) && isDecimalDigit(*string.toBeginning)) {
			result = 10u * result + decimalDigitToNumber(*string.toBeginning);
			++string.toBeginning;
		}

		return result;
	}
	UnsignedInt4B uInt4BfromDecimal(
		Range<ASCIICharacter const> & string
	) {
		return UnsignedInt4B(uInt8BfromDecimal(string)); // on x86-64, this will cause exactly the same code being emitted
	}
	UnsignedInt2B uInt2BfromDecimal(
		Range<ASCIICharacter const> & string
	) {
		return UnsignedInt2B(uInt8BfromDecimal(string)); // on x86-64, this will cause exactly the same code being emitted
	}

	namespace {

		double const NaN = 1.7976931348623157e308 * 2.0 * 0.0;

		// Computes 10 raised to the given power. Optimized for integer powers.
		// (complexity: logarithmic in magnitude of exponent)
		double tenRaisedToPower(
			SignedInt const	exponent
		) {
			auto result = 1.0;
			auto currentBase = 10.0;
			auto currentBinaryExponent = exponent >= 0 ? exponent : -exponent;

			raise:

				if(0u < (currentBinaryExponent & 1u)) {
					result = result * currentBase;
				}
				currentBinaryExponent = currentBinaryExponent >> 1u;
				if(0u < currentBinaryExponent) {
					currentBase = currentBase * currentBase;
					goto raise;
				}

			return (0 <= exponent) ? result : (1.0 / result);
		}

	}

	// Converts the given string range to an IEEE 754 binary64 floating-point number, or returns NaN if not successful. After
	//	the function has returned, the given range's beginning will be either at its end or at the first character that was not
	//	recognized as part of the number.
	// The lexical format of a floating-point number is
	//		[sign] [digits] [.digits] [ {d|D|e|E}[sign]digits ]
	//	where
	//		'sign' is {+|-}; and
	//		'digits' is a string of decimal digits.
	double float8BFromDecimal(
		Range<ASCIICharacter const> & string
	) {
		assert("invalid string", string.toBeginning <= string.toEnd);

		// Empty strings aren't valid numbers.
		if(string.toBeginning == string.toEnd) {
			return NaN;
		}

		// The floating-point number is read as a tuple:
		//	• One bool determines the sign of the result.
		bool isPositive;
		//	• One signed integer serves as decimal exponent. Since IEEE 754 binary64s have an exponent of 11 bits, up to 308
		//	  decimal digits are representable. One additional digit is required to round to zero or to infinity. Therefore, the
		//	  exponent will be in the range of [-309, 309].
		SignedInt exponent = 0;
		//	• One unsigned integer serves as significand. Since IEEE 754 binary64s have a significand of 52+1 bits, up to 16
		//	  decimal digits must be represetable and one additional digit is required for correct rounding; i.e. the
		//	  significand is a 64-bit integer in the range of [0, 99999999999999999]. Any additional digits are ignored in the
		//	  significand but considered in the exponent.
		UnsignedInt8B significand = 0;

		// Determine the sign and skip the according character, if present.
		if('-' == *string.toBeginning) {
			isPositive = false;
			++string.toBeginning;
		} else if('+' == *string.toBeginning) {
			isPositive = true;
			++string.toBeginning;
		} else {
			isPositive = true; // no sign is implicitly positive
		}
		if(string.toBeginning == string.toEnd) { // Just a sign with no value?
			return NaN;
		}

		// Read the number's integer part. Consider that digits before the decimal point are optional — ".1" would be a valid
		//	number.
		bool const hasDigitsBeforeDecimalPoint = isDecimalDigit(*string.toBeginning);
		if(hasDigitsBeforeDecimalPoint) {
			do {
				if(9999999999999999ull >= significand) {
					significand = 10 * significand + decimalDigitToNumber(*string.toBeginning);
				} else {
					++exponent;
				}
				++string.toBeginning;
			} while(string.toBeginning < string.toEnd && isDecimalDigit(*string.toBeginning));
		} else {
			// If there are no digits in the integer part, then there must at least be a decimal point. Otherwise, the string is
			//	not a valid number.
			if('.' != *string.toBeginning) {
				return NaN;
			}
		}

		// Read the number's optional fraction.
		if(string.toBeginning < string.toEnd && '.' == *string.toBeginning) {
			++string.toBeginning; // skip the decimal point

			// "If no digits appear before the decimal point, at least one must appear after the decimal point."
			if(false == hasDigitsBeforeDecimalPoint) {
				if(string.toBeginning >= string.toEnd || !isDecimalDigit(*string.toBeginning)) {
					return NaN;
				}
			}
			while(string.toBeginning < string.toEnd && isDecimalDigit(*string.toBeginning)) {
				if(9999999999999999ull >= significand) {
					significand = 10 * significand + decimalDigitToNumber(*string.toBeginning);
					--exponent;
				}
				++string.toBeginning;
			}
		}

		// Read the number's optional exponent.
		if(string.toBeginning < string.toEnd && (
			'e' == *string.toBeginning || 'E' == *string.toBeginning || 'd' == *string.toBeginning || 'D' == *string.toBeginning
		)) {
			++string.toBeginning; // skip the 'd', 'D', 'e', or 'E'

			// The exponent must not be empty.
			if(string.toBeginning == string.toEnd) {
				return NaN;
			}

			// Determine the sign and skip the according character, if present.
			bool isExponentPositive;
			if('-' == *string.toBeginning) {
				isExponentPositive = false;
				++string.toBeginning;
			} else if('+' == *string.toBeginning) {
				isExponentPositive = true;
				++string.toBeginning;
			} else {
				isExponentPositive = true; // no sign is implicitly positive
			}

			// Consider: The exponent must not run over or under. Since the binary exponent of a binary64 is eleven bits, the
			//	decimal exponent is in the range of [-308, +308]. Therefore, any value outside of this range is zero or infinity
			//	anyway, and the value of the trailing digits is irrelevant and can be skipped.
			SignedInt newExponent = 0;

			// There must be at least one digit in the exponent.
			if(string.toBeginning == string.toEnd || !isDecimalDigit(*string.toBeginning)) {
				return NaN;
			}

			do {
				if(isWithin(-308, newExponent, 308)) {
					newExponent = 10 * newExponent + SignedInt(decimalDigitToNumber(*string.toBeginning));
				}
				++string.toBeginning;
			} while(string.toBeginning < string.toEnd && isDecimalDigit(*string.toBeginning));

			if(false == isExponentPositive) {
				newExponent = -newExponent;
			}

			exponent = exponent + newExponent;
		}

		// TODO: Find an arbitrary-precision integer math solution here
		auto const absolute = double(significand) * tenRaisedToPower(exponent);
		return isPositive ? absolute : -absolute;
	}

} // namespace Text
