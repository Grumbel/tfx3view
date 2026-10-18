#include "libTFX.hpp"
#include "ShapeList.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "ADF Supershape.hpp"
#include "ADF ASC.hpp"
#include "EF2000 SupershapeList.hpp"


#include "../framework/Text.hpp"
#include "../framework/Memory.hpp"


namespace libTFX {


	namespace ADF {


		float computeVisibleRadiusInUnitsOf(
			Supershape const & supershape
		);


	} // namespace ADF


	namespace EF2000 {


		// Constructor. Loads the supershape list using the given shape list.
		SupershapeList::SupershapeList(
			ShapeList const &	SSInfo,
			Range<Byte const>	remainingBytes,
			FileSystem const &	files
		)
			: myEntries(Memory::reserveRange<Entry[8]>(*reinterpret_cast<UnsignedInt2B const *>(remainingBytes.toBeginning)))
		{
			// The .dat file format is:
			//		<number of tiles>
			//		(<rotation> <number of variations> <zero-terminated name>[number of variations])[number of tiles]

			struct RotationAndCount {
				UnsignedInt2B rotation;
				UnsignedInt2B numberOfVariations;
			};

			// The number of tiles has already been read.
			remainingBytes.toBeginning += sizeof(UnsignedInt2B);

			// Read data for each tile.
			for(auto toTile = toBeginningOf(myEntries); toTile < toEndOf(myEntries); ++toTile) {

				if(sizeof(RotationAndCount) + 1u >= sizeOf(remainingBytes)) { // … and at least one character
					Exception::raise("invalid supershape list: unexpected end of file");
				}
				auto const & information = *reinterpret_cast<RotationAndCount const *>(remainingBytes.toBeginning);
				remainingBytes.toBeginning += sizeof(RotationAndCount);

				if(0u != (~0xC000 & information.rotation)) { // in 0000/4000/8000/C000, only the upper two bits are set
					Exception::raise("invalid supershape list: unexpected rotation");
				}
				if(false == isWithin<Number>(1u, information.numberOfVariations, capacityOf(*myEntries.toBeginning))) {
					Exception::raise("invalid supershape list: no or too many variations for an entry");
				}
				auto const rotation = information.rotation;

				// Load each variation. Consider there is always at least one of those.
				auto toVariation = toBeginningOf(*toTile);
				do {

					// Load the (zero-terminated) name of the tile variation. Consider not to read past the end of the file when
					//	trying to determine the zero-terminated string's length.
					auto const toBeginningOfSupershapeName = reinterpret_cast<ASCIICharacter const *>(remainingBytes.toBeginning);
					while('\0' != *remainingBytes.toBeginning) {
						if(remainingBytes.toBeginning == remainingBytes.toEnd) {
							Exception::raise("invalid supershape list: unexpected end of file");
						}
						++remainingBytes.toBeginning;
					}
					auto const supershapeName = range(
						toBeginningOfSupershapeName,
						reinterpret_cast<ASCIICharacter const *>(remainingBytes.toBeginning)
					);
					++remainingBytes.toBeginning; // skip the terminating zero

					// With the name, try to load the file. This yields 'nullptr' if the shape is not available.
					toVariation->toSupershapeOrNull = ADF::Supershape::tryToLoadFile(SSInfo, supershapeName, files);
					if(nullptr == toVariation->toSupershapeOrNull) {
						toVariation->visibleRadiusInUnits = 0.0f;
						continue;
					}

					auto & supershape = *toVariation->toSupershapeOrNull;

					// No matter how we rotate the supershape — its visible radius won't change, so compute it here.
					toVariation->visibleRadiusInUnits = computeVisibleRadiusInUnitsOf(supershape);

					// TODO: This is so absolutely ugly, but …
					auto const toEndOfBlock3 = toBeginningOf(supershape.myBlock3) + supershape.myBlock1.numberOfPositions;
					auto const toEndOfBlock6 = toBeginningOf(supershape.myBlock6) + supershape.myBlock1.numberOfPositions;
					auto const toEndOfObjects = toEndOf(supershape.myObjects);
					if(0x0000 == rotation) {

						// Nothing to do.

					} else if(0x4000 == rotation) {

						// Rotate 90°
						for(auto toPosition = toBeginningOf(supershape.myBlock3); toPosition < toEndOfBlock3; ++toPosition) {
							auto const oldX = toPosition->x;
							toPosition->x = -toPosition->z;
							toPosition->z = oldX;
						}
						for(auto toShape = toBeginningOf(supershape.myBlock6); toShape < toEndOfBlock6; ++toShape) {
							toShape->yaw = (toShape->yaw + 0x4000) & 0xFFFF;
						}
						static Math::Similarity<float, 3> const rotationAsSimilarity = { {
							{ 0.0f, 0.0f,-1.0f },
							{ 0.0f, 1.0f, 0.0f },
							{ 1.0f, 0.0f, 0.0f },
							{ 0.0f, 0.0f, 0.0f }
						} };
						for(auto toObject = toBeginningOf(supershape.myObjects); toObject < toEndOfObjects; ++toObject) {
							toObject->yaw = (toObject->yaw + 0x4000) & 0xFFFF;
							auto const oldX = toObject->xyz.x;
							toObject->xyz.x = -toObject->xyz.z;
							toObject->xyz.z = oldX;
							toObject->shapeToWorld = toObject->shapeToWorld + rotationAsSimilarity;
						}

					} else if(0x8000 == rotation) {

						// Rotate 180°
						for(auto toPosition = toBeginningOf(supershape.myBlock3); toPosition < toEndOfBlock3; ++toPosition) {
							toPosition->x = -toPosition->x;
							toPosition->z = -toPosition->z;
						}
						for(auto toShape = toBeginningOf(supershape.myBlock6); toShape < toEndOfBlock6; ++toShape) {
							toShape->yaw = (toShape->yaw + 0x8000) & 0xFFFF;
						}
						static Math::Similarity<float, 3> const rotationAsSimilarity = { {
							{-1.0f, 0.0f, 0.0f },
							{ 0.0f, 1.0f, 0.0f },
							{ 0.0f, 0.0f,-1.0f },
							{ 0.0f, 0.0f, 0.0f }
						} };
						for(auto toObject = toBeginningOf(supershape.myObjects); toObject < toEndOfObjects; ++toObject) {
							toObject->yaw = (toObject->yaw + 0x8000) & 0xFFFF;
							toObject->xyz.x = -toObject->xyz.x;
							toObject->xyz.z = -toObject->xyz.z;
							toObject->shapeToWorld = toObject->shapeToWorld + rotationAsSimilarity;
						}

					} else if(0xC000 == rotation) {

						// Rotate 270°
						for(auto toPosition = toBeginningOf(supershape.myBlock3); toPosition < toEndOfBlock3; ++toPosition) {
							auto const oldX = toPosition->x;
							toPosition->x = toPosition->z;
							toPosition->z = -oldX;
						}
						for(auto toShape = toBeginningOf(supershape.myBlock6); toShape < toEndOfBlock6; ++toShape) {
							toShape->yaw = (toShape->yaw + 0xC000) & 0xFFFF;
						}
						static Math::Similarity<float, 3> const rotationAsSimilarity = { {
							{ 0.0f, 0.0f, 1.0f },
							{ 0.0f, 1.0f, 0.0f },
							{-1.0f, 0.0f, 0.0f },
							{ 0.0f, 0.0f, 0.0f }
						} };
						for(auto toObject = toBeginningOf(supershape.myObjects); toObject < toEndOfObjects; ++toObject) {
							toObject->yaw = (toObject->yaw + 0xC000) & 0xFFFF;
							auto const oldX = toObject->xyz.x;
							toObject->xyz.x = toObject->xyz.z;
							toObject->xyz.z = -oldX;
							toObject->shapeToWorld = toObject->shapeToWorld + rotationAsSimilarity;
						}

					} else {
						UNREACHABLE;
					}

					supershape.buildRenderGroups();

				} while(++toVariation < toBeginningOf(*toTile) + information.numberOfVariations);

				// Zero the remaining variations.
				for(auto toVariation = toBeginningOf(*toTile) + information.numberOfVariations;
					toVariation < toEndOf(*toTile);
					++toVariation
				) {
					toVariation->toSupershapeOrNull = nullptr;
					toVariation->visibleRadiusInUnits = Math::Constants<float>::NaN;
				}

			} // for each tile
		}

		// Returns the number of supershapes in the list.
		Number SupershapeList::length() const {
			return lengthOf(myEntries);
		}

		// Returns a pointer to the supershape at the given index.
		SupershapeList::Entry const & SupershapeList::operator [] (
			UnsignedInt const index
		) const {
			return myEntries[index][0]; // TODO
		}

		// Destructor. Releases all supershapes in the list.
		SupershapeList::~SupershapeList() NOEXCEPT {
			for(auto toCurrentTile = toBeginningOf(myEntries); toCurrentTile < toEndOf(myEntries); ++toCurrentTile) {
				for(auto toVariation = toBeginningOf(*toCurrentTile); toVariation < toEndOf(*toCurrentTile); ++toVariation) {
					delete toVariation->toSupershapeOrNull;
				}
			}
			Memory::release(myEntries.toBeginning);
		}


	} // namespace EF2000


} // namespace libTFX
