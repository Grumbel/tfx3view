#pragma once
#include "framework.hpp"


namespace Text {

	// Returns the number of characters in the given zero-terminated string.
	// (complexity: linear in length of shorter string)
	Number lengthOf(
		ASCIICharacter const * toZeroTerminatedString
	);
	Number lengthOf(
		UTF16Unit const * toZeroTerminatedString
	);

	// Creates a range from the given zero-terminated string.
	// (complexity: linear in length of string)
	Range<ASCIICharacter const> const range(
		ASCIICharacter const * const toZeroTerminatedASCIIString
	);
	Range<UTF16Unit const> const range(
		UTF16Unit const * const toZeroTerminatedUTF16String
	);

	// Creates a range from the given zero-terminated string.
	// (complexity: linear in length of string)
	Range<ASCIICharacter> const range(
		ASCIICharacter * const toZeroTerminatedASCIIString
	);

	// (complexity: linear in length of string)
	Number copyZeroTerminated(
		ASCIICharacter *,
		ASCIICharacter const *
	);
	Number copyZeroTerminated(
		UTF16Unit *,
		UTF16Unit const *
	);

	bool isLowerCaseAlphabetical(
		ASCIICharacter
	);

	bool isUpperCaseAlphabetical(
		ASCIICharacter
	);

	bool isAlphabetical(
		ASCIICharacter
	);

	bool isDecimalDigit(
		ASCIICharacter
	);

	ASCIICharacter toDcimalDigit(
		UnsignedInt
	);

	UnsignedInt decimalDigitToNumber(
		ASCIICharacter
	);

	ASCIICharacter toHexadecimalDigit(
		UnsignedInt
	);

	bool isWhitespace(
		ASCIICharacter
	);

	bool isWhitespaceButNotLineBreak(
		ASCIICharacter
	);

	// Returns the upper case version of the given character.
	ASCIICharacter upperCase(
		ASCIICharacter
	);
	UTF16Unit upperCase(
		UTF16Unit
	);

	// Returns the lower case version of the given character.
	ASCIICharacter lowerCase(
		ASCIICharacter
	);
	UTF16Unit lowerCase(
		UTF16Unit
	);

	// Determines whether the given strings equal.
	// (complexity: linear in length of shorter string)
	bool equal(
		Range<ASCIICharacter const> const & a,
		Range<ASCIICharacter const> const & b
	);

	// Determines whether the given strings equal.
	// (complexity: linear in length of shorter string)
	bool equal(
		Range<UTF16Unit const> const & a,
		Range<UTF16Unit const> const & b
	);

	// Determines whether the given strings equal without case sensitivity.
	// (complexity: linear in length of shorter string)
	bool equalCaseInsensitive(
		Range<ASCIICharacter const> const & a,
		Range<ASCIICharacter const> const & b
	);

	// Syntax errors are described as zero-terminated strings.
	typedef ASCIICharacter const * SyntaxError;

	// Moves the given range's beginning to the first non-whitespace character, or to the end. Any white space, control
	//	characters or line breaks will be skipped.
	void skipWhitespace(
		Range<ASCIICharacter const> & text
	);

	// Moves the given range's beginning to the first non-whitespace character, line break, or to the end. Any white space or
	//	control characters will be skipped.
	void skipWhitespaceButNotLineBreaks(
		Range<ASCIICharacter const> & text
	);

	// Moves the given range's beginning to behind the current line.
	// Useful for parsers to skip single-line comments.
	void skipLine(
		Range<ASCIICharacter const> & text
	);

	// Reads an identifier, enclosed in double quotes. The identifier is returned (without double quotes) after having moved
	//	'text's beginning to behind the closing double quotes.
	// No whitespace is skipped before the identifier is read. If no double quote is found at the initial position or if it
	//	is incomplete, a syntax error is raised.
	Range<ASCIICharacter const> const readIdentifier(
		Range<ASCIICharacter const> & text
	);

	// Counts the lines of text in the given range.
	// Useful for parsers: error messages typically require a line where the error occured. Instead of complicating the parser
	//	by keeping track of the current line, it will just keep track of the current text position. Only if an error occurs, the
	//	number of lines from the beginning of the text to the current position is counted to print an error message.
	// (complexity: linear in length of text)
	Number countLinesIn(
		Range<ASCIICharacter const> const & text
	);

	// Converts the given ASCII string to a UTF-16 string.
	void toUTF16(
		Range<ASCIICharacter const> const &	source,
		Range<UTF16Unit> const &			destination
	);

	// Converts the given integer number to a string of decimal digits. The destination provided must be large enough to store
	//	the result. There is no terminating zero; a pointer to the end of the written number is returned.
	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt1B	number,
		ASCIICharacter	toDestination[sizeof "255"]
	);
	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt2B	number,
		ASCIICharacter	toDestination[sizeof "65536"]
	);
	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt4B	number,
		ASCIICharacter	toDestination[sizeof "4294967295"]
	);
	Range<ASCIICharacter> const toDecimalString(
		UnsignedInt8B	number,
		ASCIICharacter	toDestination[sizeof "18446744073709551615"]
	);
	Range<ASCIICharacter> const toDecimalString(
		SignedInt1B		number,
		ASCIICharacter	toDestination[sizeof "-128"]
	);
	Range<ASCIICharacter> const toDecimalString(
		SignedInt2B		number,
		ASCIICharacter	toDestination[sizeof "-32768"]
	);
	Range<ASCIICharacter> const toDecimalString(
		SignedInt4B		number,
		ASCIICharacter	toDestination[sizeof "-2147483648"]
	);
	Range<ASCIICharacter> const toDecimalString(
		SignedInt8B		number,
		ASCIICharacter	toDestination[sizeof "-9223372036854775808"]
	);

	// Convertes the given integer to a string of hexadecimal digits with zero padding. The destination provided must be large
	//	enough to store the result. There is no terminating zero; a pointer to the end of the written number is returned.
	Range<ASCIICharacter> const toHexadecimalZeroPaddedString(
		UnsignedInt2B	number,
		ASCIICharacter	toDestination[sizeof "FFFF"]
	);
	Range<UTF16Unit> const toHexadecimalZeroPaddedString(
		UnsignedInt2B	number,
		UTF16Unit		toDestination[sizeof "FFFF"]
	);

	// TODO
	Range<ASCIICharacter> const toDecimalString(
		double			number,
		ASCIICharacter	toDestination[349]
	);

	// Formats the given string in the same way 'sprintf()' would. Returns the range of characters that has been formatted.
	Range<ASCIICharacter> const format(
		Range<ASCIICharacter> const &	destination,
		ASCIICharacter const *			toFormat,
		...
	);

	// Converts the given decimal string range to an 8-byte unsigned number. After the function has returned, the given range's
	//	beginning will be either at its end or at the first character that was not recognized as part of the number.
	// If no number is found at the initial position, a syntax error is raised.
	UnsignedInt8B uInt8BfromDecimal(
		Range<ASCIICharacter const> &
	);
	UnsignedInt4B uInt4BfromDecimal(
		Range<ASCIICharacter const> &
	);
	UnsignedInt2B uInt2BfromDecimal(
		Range<ASCIICharacter const> &
	);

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
	);

} // namespace Text