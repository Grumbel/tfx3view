#include "libTFX.hpp"
#include "FileSystem.hpp"
#include "ADF Rasterizer.hpp"
#include "ADF INI.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "ADF Shape.hpp"
#include "ShapeList.hpp"

#include "../framework/Text.hpp"
#include "../framework/Memory.hpp"
#include "../framework/internal/Visual C++ intrinsics.hpp"


namespace libTFX {


	// Constructor. Loads the given .fn file and tries to load all shapes associated with it.
	ShapeList::ShapeList(
		Range<ASCIICharacter const>	itsFile,
		ADF::ThreeDFiles const &		threeDFilesPerTimeOfDay,
		FileSystem const &				files,
		ASCIIStreamWriter * const		toDiagnosticsOrNull
	)
		//	• .fn files are ASCII. There can be arbitrary whitespace in between individual tokens.
		//	• The first token in the file is the decimal number of shapes being listed in the file. If the number is missing, or
		//		if it is preceeded by whitespace, TFX crashes.
		//	• The second token is the first shape's identifier in double quotes (e.g. "HEAVENLY" for "3\heavenly.3").
		//	• There are as many shape identifiers in the file as given by the first token. If there are more identifiers in the
		//		file than declared in the first token, the remaining identifiers are not read. If there are less, the missing
		//		identifiers are zeroed (as indicated by TFX3 looking for empty names then).
		: myShapePointers(Memory::reserveRange<EF2000::Shape *>(Text::uInt4BfromDecimal(itsFile)))
	{
		// Read each shape identifier and try to load the associated .3 file.
		for(auto toShapePointer = toBeginningOf(myShapePointers);
			toShapePointer < toEndOf(myShapePointers) && itsFile.toBeginning < itsFile.toEnd;
			++toShapePointer
		) {
			Text::skipWhitespace(itsFile); // shape identifiers are divided by arbitrary whitespace
			auto const currentShapesIdentifier = Text::readIdentifier(itsFile);

			if(9u < lengthOf(currentShapesIdentifier)) {
				Exception::raise("shape list entry too long");
			}

			// Assemble the file path by prefixing "3\" and by appending ".3". Since the number of characters in the name is
			//	very short (<= 9, we just asserted that), 'rep movsb' can be used instead of a 'memcpy()' call.
			ASCIICharacter currentShapesPathBuffer[2 + 9 + 2];
			currentShapesPathBuffer[0] = '3';
			currentShapesPathBuffer[1] = '\\';
			__movsb(
				reinterpret_cast<UnsignedInt1B *>(currentShapesPathBuffer + 2u),
				reinterpret_cast<UnsignedInt1B const *>(currentShapesIdentifier.toBeginning),
				lengthOf(currentShapesIdentifier)
			);
			currentShapesPathBuffer[2u + lengthOf(currentShapesIdentifier) + 0u] = '.';
			currentShapesPathBuffer[2u + lengthOf(currentShapesIdentifier) + 1u] = '3';
			auto const currentShapesPath = range(currentShapesPathBuffer, 4u + lengthOf(currentShapesIdentifier));

			// There is a couple of shapes that cannot be loaded for various reasons; mostly because of flaws in the shape
			//	interpreter. To display the content anyway, shape loading failures will be caught and the corresponding shape
			//	is just skipped.
			try {
				*toShapePointer = new ADF::Shape(files[currentShapesPath], threeDFilesPerTimeOfDay, files, toDiagnosticsOrNull);
			} catch(...) {
				*toShapePointer = nullptr;
			}

		} // for each shape identifier
	}

	// Returns the number of shapes in the list.
	Number ShapeList::numberOfShapes() const {
		return lengthOf(myShapePointers);
	}

	// Returns a pointer to the shape at the given index, or 'nullptr' if the shape could not be loaded.
	ADF::Shape * ShapeList::operator [] (
		UnsignedInt const index
	) const {
		return myShapePointers[index];
	}

	// Destructor. Releases all shapes related to this list.
	ShapeList::~ShapeList() NOEXCEPT {

		for(auto toShapePointer = toBeginningOf(myShapePointers); toShapePointer < toEndOf(myShapePointers); ++toShapePointer) {
			delete *toShapePointer; // 'delete' can handle 'nullptr'
		}

	}


} // namespace libTFX
