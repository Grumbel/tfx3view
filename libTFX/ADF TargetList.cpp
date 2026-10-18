#include "../framework/Text.hpp"
#include "../framework/Memory.hpp"
#include "libTFX.hpp"
#include "ADF TargetList.hpp"


namespace libTFX {


	namespace ADF {


		// Loads the target list from the given file.
		TargetList::TargetList(
			Range<ASCIICharacter const> remainingText
		)
			// First, count the number of line breaks in the file. This will give an upper limit on the number of entries we
			//	must expect.
			// This does not have to be exact — if too many entries are allocated, the end of the resulting range is just moved
			//	towards the beginning until it matches. This will waste a few bytes, but simplifies parsing, too.
			: myEntries(Memory::reserveRange<Target>(Text::countLinesIn(remainingText)))
		{
			myEntries.toEnd = myEntries.toBeginning; // 'toEnd' will be used to track the current writing position

			do {
				Text::skipWhitespace(remainingText);

				// There are basically four choices for each line to begin with:
				//	1) Not beginning at all because this is the end of the file.
				if(isEmpty(remainingText)) {
					break;
				}

				//	2) Beginning with a digit. This indicates there is a target entry following on this line (common case).
				else if(Text::isDecimalDigit(*remainingText.toBeginning)) {

					// The format of a target entry is:
					//	<color> <x> <z> <rotation> <target name> <comment (optional)> <line break>

					// <color> is a decimal digit in the range of [0, 255].
					if(255u < Text::uInt2BfromDecimal(remainingText)) {
						Exception::raise("invalid .trg: color out-of-range");
					}
					Text::skipWhitespace(remainingText);

					// <x> is a decimal digit in the range of [0, 399].
					myEntries.toEnd->xTile = Text::uInt2BfromDecimal(remainingText);
					if(399u < myEntries.toEnd->xTile) {
						Exception::raise("invalid .trg: x coordinate out-of-range");
					}
					Text::skipWhitespace(remainingText);

					// <z> is a decimal digit in the range of [0, 399].
					if(isEmpty(remainingText)) {
						Exception::raise("invalid .trg: unexpected end of file");
					}
					myEntries.toEnd->zTile = Text::uInt2BfromDecimal(remainingText);
					if(399u < myEntries.toEnd->zTile) {
						Exception::raise("invalid .trg: z coordinate out-of-range");
					}
					Text::skipWhitespace(remainingText);

					// <rotation> is a decimal digit. For TFX2, its range was [0, 359]; but in TFX3, only zero appears.
					if(isEmpty(remainingText)) {
						Exception::raise("invalid .trg: unexpected end of file");
					}
					if(0u != Text::uInt2BfromDecimal(remainingText)) {
						Exception::raise("invalid .trg: z coordinate out-of-range");
					}
					Text::skipWhitespace(remainingText);

					// <target name> is a string of up to 29 characters, enclosed in double quotes.
					if(isEmpty(remainingText)) {
						Exception::raise("invalid .trg: unexpected end of file");
					}
					auto identifier = Text::readIdentifier(remainingText);
					if(lengthOf(identifier) >= capacityOf(myEntries.toEnd->zeroTerminatedName)) { // consider the terminating zero
						Exception::raise("invalid .trg: target name too long");
					}
					// Copy the identifier to the shape name.
					auto toCharacter = toBeginningOf(myEntries.toEnd->zeroTerminatedName);
					while(hasAny(identifier)) {
						*toCharacter = *identifier.toBeginning;
						++toCharacter;
						++identifier.toBeginning;
					}
					// Zero the remaining characters. This is not actually needed for more than one, but it might simplify
					//	parsing and searching the data later.
					while(toCharacter < toEndOf(myEntries.toEnd->zeroTerminatedName)) {
						*toCharacter = '\0';
						++toCharacter;
					}
					Text::skipWhitespaceButNotLineBreaks(remainingText);

					if(isEmpty(remainingText)) {
						Exception::raise("invalid .trg: unexpected end of file");
					} else if('\n' == *remainingText.toBeginning) {
						++remainingText.toBeginning;
						++myEntries.toEnd;
					} else if(';' == *remainingText.toBeginning) {
						// A comment is always terminated by a line break, so this is the same as completing the current
						//	entry.
						Text::skipLine(remainingText);
						++myEntries.toEnd;
					} else {
						Exception::raise("invalid .trg: expected comment or line break after target name");
					}

				}

				// 3) Beginning with "ref". This indicates a region name.
				else if('r' == *remainingText.toBeginning) {
					Text::skipLine(remainingText); // TODO: Handle this gracefully!
				}

				// 4) Beginning with a semicolon. This indicates a comment line.
				else if(';' == *remainingText.toBeginning) {
					Text::skipLine(remainingText);
				}

				else {
					Exception::raise("invalid .trg: expected a comment or target coordinates");
				}

			} while(hasAny(remainingText));
		}

		Target const * TargetList::toBeginning() const {
			return myEntries.toBeginning;
		}
		Target const * TargetList::toEnd() const {
			return myEntries.toEnd;
		}

		TargetList::~TargetList() NOEXCEPT {
			Memory::release(myEntries.toBeginning);
		}


	} // namespace ADF


} // namespace libTFX
