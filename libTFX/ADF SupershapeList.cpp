#include "libTFX.hpp"
#include "ShapeList.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "ADF Supershape.hpp"
#include "ADF ASC.hpp"
#include "ADF SupershapeList.hpp"

#include "../framework/Text.hpp"
#include "../framework/Memory.hpp"


namespace libTFX {


	namespace ADF {


		float computeVisibleRadiusInUnitsOf(
			Supershape const & supershape
		);


		// Constructor. Loads the supershape list according to the given .asc from the given file — e.g. if the given .asc is
		//	"red\clds1000.asc", then "red\clds1000.lst" must be passed.
		SupershapeList::SupershapeList(
			ASC const &					itsASC,
			ShapeList const &			SSInfo,
			Range<Byte const> const &	itsFile,
			FileSystem const &			files
		)
			: myEntries(Memory::reserveRange<Entry>(itsASC.numberOfSupershapes()))
		{
			// The .lst file format is:
			//		a: <ID>
			//		b: (<unknown> <index>)[number of supershapes]
			//		c: <number of strings - 1>
			//		d: (<string offset>)[number of strings]
			//		e: <string>[number of strings]

			struct StringEntry {
				UnsignedInt4B unknown;
				UnsignedInt4B index;
			};

			// For TFX3, the ID is always 'LST1', or 3154534C hexadecimally.
			if(0x3154534C != *reinterpret_cast<UnsignedInt4B const *>(itsFile.toBeginning)) {
				Exception::raise("invalid .lst: invalid ID");
			}

			auto const stringIndicesOffset = 4u;
			auto const numberOfStringsOffset = stringIndicesOffset + 8u * lengthOf(myEntries);
			auto const stringOffsetsOffset = numberOfStringsOffset + 4u;
			// Check if the expected number of supershapes from the .asc could match the file size.
			if(stringOffsetsOffset >= sizeOf(itsFile)) {
				Exception::raise("invalid .lst or unmatching .asc: unexpected end of file");
			}

			auto const toStringIndices = reinterpret_cast<StringEntry const *>(itsFile.toBeginning + stringIndicesOffset);
			auto const toNumberOfStrings = reinterpret_cast<UnsignedInt4B const *>(itsFile.toBeginning + numberOfStringsOffset);
			auto const toStringOffsets = reinterpret_cast<UnsignedInt4B const *>(itsFile.toBeginning + stringOffsetsOffset);

			auto const numberOfStrings = 1u + *toNumberOfStrings;

			auto const stringsOffset = stringOffsetsOffset + 4u * numberOfStrings;
			if(stringsOffset >= sizeOf(itsFile)) {
				Exception::raise("invalid .lst: unexpected end of file");
			}

			auto const toStrings = reinterpret_cast<ASCIICharacter const *>(itsFile.toBeginning + stringsOffset);

			auto toEntry = toBeginningOf(myEntries);
			auto toStringIndex = toStringIndices;
			for(; toEntry < toEndOf(myEntries); ++toEntry, ++toStringIndex) {
				auto const currentStringsIndex = toStringIndex->index;
				if(currentStringsIndex >= numberOfStrings) {
					Exception::raise("invalid .lst: invalid string index");
				}

				auto const currentStringsOffset = toStringOffsets[currentStringsIndex];
				if(stringsOffset + currentStringsOffset >= sizeOf(itsFile)) {
					Exception::raise("invalid .lst: unexpected end of file");
				}

				auto const supershapeName = Text::range(toStrings + currentStringsOffset);

				toEntry->toSupershapeOrNull = Supershape::tryToLoadFile(SSInfo, supershapeName, files);
				if(nullptr == toEntry->toSupershapeOrNull) {
					toEntry->visibleRadiusInUnits = 0.0f;
				} else {
					toEntry->toSupershapeOrNull->buildRenderGroups();
					toEntry->visibleRadiusInUnits = computeVisibleRadiusInUnitsOf(*toEntry->toSupershapeOrNull);
				}

			} // for each supershape
		}

		// Returns the number of supershapes in the list.
		Number SupershapeList::length() const {
			return lengthOf(myEntries);
		}

		// Returns a pointer to the supershape at the given index.
		SupershapeList::Entry const & SupershapeList::operator [] (
			UnsignedInt const index
		) const {
			return myEntries[index];
		}

		// Destructor. Releases all supershapes in the list.
		SupershapeList::~SupershapeList() NOEXCEPT {

			for(auto toEntry = toBeginningOf(myEntries); toEntry < toEndOf(myEntries); ++toEntry) {
				delete toEntry->toSupershapeOrNull;
			}

			Memory::release(myEntries.toBeginning);
		}


	} // namespace ADF


} // namespace libTFX
