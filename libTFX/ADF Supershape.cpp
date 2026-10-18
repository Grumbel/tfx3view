#include "../framework/Text.hpp"
#include "../framework/Memory.hpp"
#include "../framework/output streams.hpp"
#include "../framework/RangeWithCapacity.hpp"

#include "libTFX.hpp"
#include "FileSystem.hpp"
#include "ADF Rasterizer.hpp"
#include "ADF INI.hpp"

#include "ADF Shape.hpp"
#include "ShapeList.hpp"
#include "ADF Supershape.hpp"



namespace libTFX {


	namespace ADF {


		float computeVisibleRadiusInUnitsOf(
			Supershape const & supershape
		) {
			assert("empty supershapes not allowed", hasAny(supershape.myObjects));

			float result = 0.0f;

			auto toObject = toBeginningOf(supershape.myObjects);
			auto toEndOfObjects = toEndOf(supershape.myObjects);
			do {
				auto const distanceBetweenCenterAndObject = absoluteOf(Math::vectorFrom(toObject->boundingSphere.center));
				auto const objectsRadius = toObject->boundingSphere.radius;

				result = maximumOf(result, distanceBetweenCenterAndObject + objectsRadius);

			} while(++toObject < toEndOfObjects);

			return result;
		}

		TFXVersion Supershape::tfxVersion() const {
			if(isWithin<UnsignedInt>(0u, myBlock1.tfxVersion, 3u)) {
				return TFXVersion::ef2000;
			} else if(isWithin<UnsignedInt>(28u, myBlock1.tfxVersion, 31u)) {
				return TFXVersion::adf;
			} else {
				UNREACHABLE; // version conflict
			}
		}

		void Supershape::loadBlock1(
			Range<Byte const> & remainingBytes
		) {
			if(sizeof(Block1) > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in block 1");
			}

			myBlock1 = *reinterpret_cast<Block1 const *>(remainingBytes.toBeginning);

			if(false == isWithin<Number>(1u, myBlock1.numberOfShapes, maximalNumberOfShapes)) {
				Exception::raise("invalid .ssd: too many shapes");
			}
			if(false == isWithin<UnsignedInt>(0u, myBlock1.tfxVersion, 3u) // TFX2
			&& false == isWithin<UnsignedInt>(28u, myBlock1.tfxVersion, 31u) // TFX3
			) {
				Exception::raise("invalid .ssd: unknown TFX version");
			}
			if(0xFFFF != myBlock1.unknownAlwaysFFFF) {
				Exception::raise("invalid .ssd: expected FFFF in block 1");
			}
			if(false == isWithin<Number>(1u, myBlock1.numberOfActions, maximalNumberOfActions)) {
				Exception::raise("invalid .ssd: too many pointers");
			}
			if(maximalNumberOfPositions < myBlock1.numberOfPositions) {
				Exception::raise("invalid .ssd: too many positions");
			}

			remainingBytes.toBeginning += sizeof(Block1);
		}

		void Supershape::loadBlock2(
			Range<Byte const> & remainingBytes
		) {
			if(sizeof(Block2) > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in block 2");
			}

			myBlock2 = *reinterpret_cast<Block2 const *>(remainingBytes.toBeginning);

			remainingBytes.toBeginning += sizeof(Block2);
		}

		void Supershape::loadBlock3(
			Range<Byte const> & remainingBytes
		) {
			if(sizeof(Position) * myBlock1.numberOfPositions > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in block 3");
			}
			auto const & filesBlock3 = range(
				reinterpret_cast<Position const *>(remainingBytes.toBeginning),
				reinterpret_cast<Position const *>(remainingBytes.toBeginning + sizeof(Position) * myBlock1.numberOfPositions)
			);

			Memory::copy(myBlock3, filesBlock3.toBeginning, filesBlock3.toEnd);

			remainingBytes.toBeginning = remainingBytes.toBeginning + sizeOf(filesBlock3);
		}

		void Supershape::loadBlock4(
			Range<Byte const> & remainingBytes
		) {
			// Read block 4.
			if(sizeof(Pointer) * myBlock1.numberOfActions > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in block 4");
			}
			auto const & filesBlock4 = range(
				reinterpret_cast<Pointer const *>(remainingBytes.toBeginning),
				reinterpret_cast<Pointer const *>(remainingBytes.toBeginning + sizeof(Pointer) * myBlock1.numberOfActions)
			);

			// Any offset in block 4 but the last must point to a valid location in the file.
			auto const greatestPossibleOffset = Number(remainingBytes.toEnd - remainingBytes.toBeginning);
			for(auto toPointer = toBeginningOf(filesBlock4); toPointer < toEndOf(filesBlock4) - 1u; ++toPointer) {
				if(2u * (1u + toPointer->offset) > greatestPossibleOffset) {
					Exception::raise("invalid .ssd: block 4 pointer out-of-range");
				}
				myBlock4[toPointer - filesBlock4.toBeginning] = *toPointer;
			}

			remainingBytes.toBeginning = remainingBytes.toBeginning + sizeOf(filesBlock4);
		}

		void Supershape::loadBlock5(
			Range<Byte const> & remainingBytes
		) {
			// We cannot trust the number of shapes written in block 1, as TFX3's "c17.ssd" lists the same shape twice. To find
			//	the actual number of shapes, we must search for the 0xFFFF value at the end of the block.
			myBlock1.numberOfShapes = 0u;

			if(4u > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in block 5");
			}

			// The block will always start with a 007A value.
			ShapeIndex const * toIndex = reinterpret_cast<ShapeIndex const *>(remainingBytes.toBeginning);
			if(toIndex->indexInShapeList != 0x007A) {
				Exception::raise("invalid .ssd: block 5 not beginning with 007A");
			}
			++toIndex;

			while(toIndex->indexInShapeList != 0xFFFF) {
				if(reinterpret_cast<Byte const *>(toIndex) + 2u >= remainingBytes.toEnd) {
					Exception::raise("invalid .ssd: block 5 not terminated by an FFFF index");
				}

				myBlock5[myBlock1.numberOfShapes] = *toIndex;
				++myBlock1.numberOfShapes;
				++toIndex;
			}

			remainingBytes.toBeginning = remainingBytes.toBeginning + sizeof(ShapeIndex) * (myBlock1.numberOfShapes + 2u);
		}

		void Supershape::loadBlock6(
			Range<Byte const> & remainingBytes
		) {
			auto toBlock6 = toBeginningOf(myBlock6);
			auto toObject = toBeginningOf(myObjects);
			auto toEndOfObjects = toBeginningOf(myObjects) + myBlock1.numberOfShapes;
			do {

				// The next 2-byte value decides what kind of object follows.
				if(2u > sizeOf(remainingBytes)) {
					Exception::raise("invalid .ssd: unexpected end of file in block 6");
				}
				auto const type = *reinterpret_cast<UnsignedInt2B const *>(remainingBytes.toBeginning);
				remainingBytes.toBeginning += sizeof(UnsignedInt2B);

				if(0x0003 == type) {

					// Read the simple transformation descriptor.
					if(sizeof(SimpleTransformation) > sizeOf(remainingBytes)) {
						Exception::raise("invalid .ssd: unexpected end of file in block 6");
					}
					auto const & objectInformation = *reinterpret_cast<SimpleTransformation const *>(remainingBytes.toBeginning);
					remainingBytes.toBeginning += sizeof(SimpleTransformation);

					toObject->indexInShapeList	= objectInformation.indexInShapeList;
					toBlock6->indexInShapeList	= objectInformation.indexInShapeList;
					toBlock6->scale				= 1;
					toBlock6->yaw				= 0u;
					toBlock6->pitch				= 0u;
					toBlock6->roll				= 0u;

				} else if(0x0005 == type) {

					// Read the complex transformation descriptor.
					if(sizeof(ComplexTransformation) > sizeOf(remainingBytes)) {
						Exception::raise("invalid .ssd: unexpected end of file in block 6");
					}
					auto const & objectInformation = *reinterpret_cast<ComplexTransformation const *>(remainingBytes.toBeginning);
					remainingBytes.toBeginning += sizeof(ComplexTransformation);

					assert("invalid supershape", 0 != objectInformation.scale);

					toObject->indexInShapeList	= objectInformation.indexInShapeList;
					toBlock6->indexInShapeList	= objectInformation.indexInShapeList;
					toBlock6->scale				= objectInformation.scale;
					toBlock6->yaw				= objectInformation.yaw;
					toBlock6->pitch				= objectInformation.pitch;
					toBlock6->roll				= objectInformation.roll;

				} else {
					Exception::raise("invalid .ssd: unexpected object type in block 6");
				}

			} while(++toBlock6, ++toObject < toEndOfObjects);
		}

		void Supershape::loadBlock7(
			Byte const *			toFilesBeginning,
			Range<Byte const> &	remainingBytes
		) {
			assert("invalid file pointer", toFilesBeginning <= remainingBytes.toBeginning);
			assert("invalid file pointer", remainingBytes.toBeginning <= remainingBytes.toEnd);

			if(sizeof(UnsignedInt2B) > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in block 7");
			}

			Number const numberOfProperties = *reinterpret_cast<UnsignedInt2B const *>(remainingBytes.toEnd - 2u);
			Size const sizeOfProperties = numberOfProperties * sizeof(PropertyPointer) + sizeof(UnsignedInt2B);
			if(sizeOfProperties > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: too many ssinfo.lab entries");
			}

			auto const properties = reinterpreted<PropertyPointer const>(range(
				remainingBytes.toEnd - sizeOfProperties,
				remainingBytes.toEnd - 2u
			));

			Size const sizeOfFile = remainingBytes.toEnd - toFilesBeginning;
			for(auto toProperty = properties.toBeginning; toProperty < properties.toEnd; ++toProperty) {
				if(sizeOfFile <= toProperty->fileOffsetInBytes) {
					Exception::raise("invalid .ssd: property offset out-of-range");
				}
				switch(toProperty->ID) { // TODO: actually load 'ssinfo.lab' and count the properties
					case  0: // 0
					case  1: // COLLISION_BOXES
					case  2: // LOCAL_GLOBALS
					case  3: // VIEW_DIST
					case  4: // NB_SMOKE
					case  5: // SMOKE_INFO
					case  6: // SMOKE0_VAL
					case  7: // SMOKE1_VAL
					case  8: // SMOKE2_VAL
					case  9: // SMOKE3_VAL
					case 10: // SMOKE4_VAL
					case 11: // SFXFLAGS
					case 12: // SFXFREQS
					case 13: // SFXPOS
					case 14: // SFXINFO
					case 15: // PYLONS
					case 16: // COLS_CAM1
						break; // TODO: not yet implemented
					case 17: // COLLISION_TRIANGLES
						loadCollisionTriangles(range(toFilesBeginning + toProperty->fileOffsetInBytes, remainingBytes.toEnd));
						break;
					case 18: // TERRAIN
					case 19: // WATER
					case 20: // CLOUD_BOXES
					case 21: // TARGET_AREA_DATA
					case 22: // TARGETS
					case 23: // NB_ROUTES
					case 24: // ROUTES
					case 25: // CENTRE_GRAVITY
					case 26: // SMOKE5_VAL
					case 27: // SMOKE6_VAL
					case 28: // SMOKE7_VAL
					case 29: // SMOKE8_VAL
					case 30: // BOMB_BAY_VAL
					case 31: // SFXVOLS
					case 32: // CAMERA_NUMBERS
					case 33: // CAMERA_POS
					case 34: // FLYBY
					case 35: // ENGINES
					case 36: // AIRFIELD_TYPE
					case 37: // AIRFIELD_ALTITUDE
					case 38: // TURRET_NUM
					case 39: // TURRET_LAUNCH_POS
					case 40: // ROTATION_SEM
					case 41: // RELOAD
					case 42: // MOBILE_CAPACITY
					case 43: // CANOPY_VAL
						break; // TODO: not yet implemented
					default:
						Exception::raise("invalid .ssd: property ID not found in 'ssinfo.lab'");
				}
			}
		}

		void Supershape::loadCollisionTriangles(
			Range<Byte const> remainingBytes
		) {
			if(sizeof(UnsignedInt2B) > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in 'COLLISION_TRIANGLES' property");
			}

			auto const numberOfCollisionTriangles = *reinterpret_cast<UnsignedInt2B const *>(remainingBytes.toBeginning);
			if(capacityOf(myCollisionTriangles.triangles) < numberOfCollisionTriangles) {
				Exception::raise("invalid .ssd: too many 'COLLISION_TRIANGLES'");
			}
			remainingBytes.toBeginning += sizeof(UnsignedInt2B);

			if(numberOfCollisionTriangles * sizeof(RawCollisionTriangle) > sizeOf(remainingBytes)) {
				Exception::raise("invalid .ssd: unexpected end of file in 'COLLISION_TRIANGLES' property");
			}
			auto const triangles = reinterpreted<RawCollisionTriangle const>(range(
				remainingBytes.toBeginning,
				remainingBytes.toBeginning + numberOfCollisionTriangles * sizeof(RawCollisionTriangle)
			));

			auto toTriangle		 = toBeginningOf(triangles);
			auto toMyTriangle	 = toBeginningOf(myCollisionTriangles.triangles);
			auto toMyBoundingBox = toBeginningOf(myCollisionTriangles.boundingBoxes);
			for(; toTriangle < toEndOf(triangles); ++toTriangle, ++toMyTriangle, ++toMyBoundingBox) {

				if(toTriangle->vertices[0] == toTriangle->vertices[1]
				|| toTriangle->vertices[1] == toTriangle->vertices[2]
				|| toTriangle->vertices[0] == toTriangle->vertices[2]
				) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (degenerated triangle)");
				}

				if(toTriangle->xMinimum > toTriangle->xMaximum
				|| toTriangle->yMinimum > toTriangle->yMaximum
				|| toTriangle->zMinimum > toTriangle->zMaximum
				) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (degenerated bounding box)");
				}

				if(false == isWithin(toTriangle->xMinimum, toTriangle->vertices[0].x, toTriangle->xMaximum)
				|| false == isWithin(toTriangle->yMinimum, toTriangle->vertices[0].y, toTriangle->yMaximum)
				|| false == isWithin(toTriangle->zMinimum, toTriangle->vertices[0].z, toTriangle->zMaximum)
				) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (vertex [0] out-of-bounding box)");
				}

				if(false == isWithin(toTriangle->xMinimum, toTriangle->vertices[1].x, toTriangle->xMaximum)
				|| false == isWithin(toTriangle->yMinimum, toTriangle->vertices[1].y, toTriangle->yMaximum)
				|| false == isWithin(toTriangle->zMinimum, toTriangle->vertices[1].z, toTriangle->zMaximum)
				) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (vertex [1] out-of-bounding box)");
				}

				if(false == isWithin(toTriangle->xMinimum, toTriangle->vertices[2].x, toTriangle->xMaximum)
				|| false == isWithin(toTriangle->yMinimum, toTriangle->vertices[2].y, toTriangle->yMaximum)
				|| false == isWithin(toTriangle->zMinimum, toTriangle->vertices[2].z, toTriangle->zMaximum)
				) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (vertex [2] out-of-bounding box)");
				}

				// Check if the triangle's normal is normalized.
				auto const squaredLength = UnsignedInt8B(Math::squared(toTriangle->normal.x))
										 + UnsignedInt8B(Math::squared(toTriangle->normal.y))
										 + UnsignedInt8B(Math::squared(toTriangle->normal.z));
				if(false == isWithin(
					UnsignedInt8B(1072602613), // 0.999f * 32767.0f * 32767.0f
					squaredLength,
					UnsignedInt8B(1073783657)  // 0.0001f * 32767.0f * 32767.0f
				)) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (normal not normalized)");
				}

				if(0x0000 != toTriangle->zero[0] || 0x0000 != toTriangle->zero[1]) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (zero padding not zero)");
				}

				if(0x0000 != toTriangle->zeroTerminator) {
					Exception::raise("invalid .ssd: invalid 'COLLISION_TRIANGLES' triangle (non-zero terminator)");
				}

				toMyBoundingBox->xMinimum = toTriangle->xMinimum;
				toMyBoundingBox->xMaximum = toTriangle->xMaximum;
				toMyBoundingBox->yMinimum = toTriangle->yMinimum;
				toMyBoundingBox->yMaximum = toTriangle->yMaximum;
				toMyBoundingBox->zMinimum = toTriangle->zMinimum;
				toMyBoundingBox->zMaximum = toTriangle->zMaximum;

				toMyTriangle->vertexA	= toTriangle->vertices[0];
				// Swap the triangle edges. This simplifies collision physics, as many coefficients now become positive.
				toMyTriangle->aToB		= toTriangle->vertices[2] - toTriangle->vertices[0];
				toMyTriangle->aToC		= toTriangle->vertices[1] - toTriangle->vertices[0];
				toMyTriangle->normal	= toTriangle->normal;
			}

			myCollisionTriangles.boundingBoxes.toEnd = toMyBoundingBox;
		}

		Supershape::Supershape(
			Range<Byte const> const &	itsFile,
			ShapeList const &			SSInfo
		)
//			: myIdentifier(itsID)
			: myBlock1()
			, myBlock2()
			, myBlock3()
			, myBlock4()
			, myBlock5()
			, myBlock6()
			, myObjects()
			, myRenderObjectBuffer()
			, myRenderGroupBuffer()
		{
			auto remainingBytes = itsFile;

			loadBlock1(remainingBytes);

			if(TFXVersion::adf <= tfxVersion()) {
				loadBlock2(remainingBytes);
			}

			if(0u < myBlock1.numberOfPositions) {
				loadBlock3(remainingBytes);
			}

			// Store block 4's address. This is required to later resolve block 4's pointers, which are offsets relative to that
			//	address.
			auto const toBlock4 = remainingBytes.toBeginning;
			loadBlock4(remainingBytes);

			auto const nextWord = *reinterpret_cast<UnsignedInt2B const *>(remainingBytes.toBeginning);
			if(0x007A == nextWord) {
				loadBlock5(remainingBytes);
			}

			loadBlock6(remainingBytes);

			loadBlock7(itsFile.toBeginning, remainingBytes);

			loadBlock4Pointer1(range(toBlock4 + 2u * (myBlock4[1].offset + 1u), remainingBytes.toEnd));

			assert("empty supershapes not allowed", hasAny(myObjects));
			auto toBoundingSphere = toBeginningOf(myObjectBoundingSpheres);
			auto toObject = toBeginningOf(myObjects);
			auto const toEndOfObjects = toEndOf(myObjects);
			do {

				if(SSInfo.numberOfShapes() > toObject->indexInShapeList) {
					toObject->toShapeOrNull = SSInfo[toObject->indexInShapeList];
				} else {
					Exception::raise("too few entries in ssinfo.fn");
				}
				if(nullptr == toObject->toShapeOrNull) {
					continue;
				}

				// Consider the logical radius is the minimal radius of the bounding cube. To get the actual *sphere* radius, it
				//	must be multiplied by the square root of three (1² + 1² + 1²).
				float radiusInUnits = 1.732f * float(toObject->toShapeOrNull->logicalRadius());

				Math::Similarity<float, 3> shapeToWorld;

				// First, rotate the shape. Most of TFX's shapes (especially those in landscapes) are not rotated at all, so a
				//	few hundred cycles per shape can be saved here.
				if(0u == toObject->roll && 0u == toObject->yaw && 0u == toObject->pitch) {
					shapeToWorld = Math::Similarity<float, 3>::identity;
				} else {
					// Angles are given as normalized integers in the range of [0, 65535]. 'rollPitchYaw()' expects its angles
					//	as normalized integers in the range of [0, 2³² - 1], which equals a multiplication by 65536, which
					//	equals a left-shift by 16 bits.
					Math::Angle const roll  = {      (toObject->roll  << 16u) };
					Math::Angle const pitch = {      (toObject->pitch << 16u) };
					Math::Angle const yaw   = { 0u - (toObject->yaw   << 16u) };
					shapeToWorld = Math::Similarities::rollPitchYaw(roll, pitch, yaw);
				}

				// Then, scale the shape. Most of TFX's shapes are not scaled at all (usually, the 0030 instructions in the
				//	shapes take care of correct scaling), so a few cycles can be saved here.
				if(1 != toObject->scale) {
					auto const scaleFactor = (0 < toObject->scale)
											? float(toObject->scale)
											: -1.0f / float(toObject->scale);
					shapeToWorld.columns[0].x	*= scaleFactor;
					shapeToWorld.columns[0].y	*= scaleFactor;
					shapeToWorld.columns[0].z	*= scaleFactor;
					shapeToWorld.columns[1].x	*= scaleFactor;
					shapeToWorld.columns[1].y	*= scaleFactor;
					shapeToWorld.columns[1].z	*= scaleFactor;
					shapeToWorld.columns[2].x	*= scaleFactor;
					shapeToWorld.columns[2].y	*= scaleFactor;
					shapeToWorld.columns[2].z	*= scaleFactor;
					radiusInUnits				*= scaleFactor;
				}

				// Translate the shape to the destined position.
				shapeToWorld.columns[3].x = float(toObject->xyz.x);
				shapeToWorld.columns[3].y = float(toObject->xyz.y);
				shapeToWorld.columns[3].z = float(toObject->xyz.z);

				toObject->shapeToWorld = shapeToWorld;

				toObject->boundingSphere = sphereFromCenterAndRadius(
					pointFrom(originOf(shapeToWorld)),
					radiusInUnits
				);
				toBoundingSphere->center = pointFromUnits(
					toObject->boundingSphere.center
				);
				toBoundingSphere->squaredRadius_i42f22 = Math::squared(
					rounded(toObject->boundingSphere.radius)
				) << 22;

			} while(++toBoundingSphere, ++toObject < toEndOfObjects);
		}

		void Supershape::loadBlock4Pointer1(
			Range<Byte const> block
		) {
			// Two bytes of the block are loaded. Depending on the value, more information is loaded (mostly transformation
			//	information like scaling, rotation and offset). This is repeated until the value equals zero, which marks
			//	the end of the block.
			assert("block4[1] must be at least 2 B long", 2u <= lengthOf(block));

			readNext:
				auto const ID = *reinterpret_cast<UnsignedInt2B const *>(block.toBeginning);
				block.toBeginning += 2u;

				switch(ID) {

					case 0x0000: {
						// The block is complete.
						return;
					}

					case 0x0001:
					case 0x003C:
					case 0x005B: {

						struct Unknown {
							UnsignedInt2B unknown[1];
						};
						if(sizeof(Unknown) + 2u > sizeOf(block)) {
							Exception::raise("invalid .ssd: unexpected end of file");
						}
						auto const & information = *reinterpret_cast<Unknown const *>(block.toBeginning);
						UNUSED(information);
						block.toBeginning += sizeof(Unknown);

					} goto readNext;

					case 0x006B:
					case 0x000B:
					case 0x0083:
					case 0x0084: {

						struct Unknown {
							UnsignedInt2B unknown[2];
						};
						if(sizeof(Unknown) + 2u > sizeOf(block)) {
							Exception::raise("invalid .ssd: unexpected end of file");
						}
						auto const & information = *reinterpret_cast<Unknown const *>(block.toBeginning);
						UNUSED(information);
						block.toBeginning += sizeof(Unknown);

					} goto readNext;

					case 0x0025:
					case 0x003A:
					case 0x007C: {

						struct Unknown {
							UnsignedInt2B unknown[3];
						};
						if(sizeof(Unknown) + 2u > sizeOf(block)) {
							Exception::raise("invalid .ssd: unexpected end of file");
						}
						auto const & information = *reinterpret_cast<Unknown const *>(block.toBeginning);
						UNUSED(information);
						block.toBeginning += sizeof(Unknown);

					} goto readNext;

					case 0x0053: {

						struct Unknown {
							UnsignedInt2B unknown[8];
						};
						if(sizeof(Unknown) + 2u > sizeOf(block)) {
							Exception::raise("invalid .ssd: unexpected end of file");
						}
						auto const & information = *reinterpret_cast<Unknown const *>(block.toBeginning);
						UNUSED(information);
						block.toBeginning += sizeof(Unknown);

					} goto readNext;

					case 0x0085: {

						struct Unknown {
							UnsignedInt2B unknown[9];
						};
						if(sizeof(Unknown) + 2u > sizeOf(block)) {
							Exception::raise("invalid .ssd: unexpected end of file");
						}
						auto const & information = *reinterpret_cast<Unknown const *>(block.toBeginning);
						UNUSED(information);
						block.toBeginning += sizeof(Unknown);

					} goto readNext;

					// 0007 <shape index>
					// Instantiates the given shape (from block 6) as an object at the center of the supershape.
					// This opcode is frequently used in TFX2 terrain tiles to instantiate the main shape.
					case 0x0007: {
						struct CenteredObject {
							UnsignedInt2B shapeIndex;
						};

						if(4u > sizeOf(block)) {
							Exception::raise("invalid .ssd: unexpected end of file");
						}
						auto const & information = *reinterpret_cast<CenteredObject const *>(block.toBeginning);
						block.toBeginning += sizeof(CenteredObject);

						if(myBlock1.numberOfShapes <= information.shapeIndex) {
							Exception::raise("invalid .ssd: block 4 pointer 1 opcode 0007: shape index out-of-range");
						}
						auto & newObject = *myObjects.toEnd;
						newObject.indexInShapeList	= myBlock6[information.shapeIndex].indexInShapeList;
						newObject.scale				= myBlock6[information.shapeIndex].scale;
						newObject.yaw				= myBlock6[information.shapeIndex].yaw;
						newObject.pitch				= myBlock6[information.shapeIndex].pitch;
						newObject.roll				= myBlock6[information.shapeIndex].roll;
						newObject.xyz.x				=
						newObject.xyz.y				=
						newObject.xyz.z				= 0;
						++myObjects.toEnd;
					} goto readNext;

					// 0008 <shape index> <position index>
					// Instantiates the given shape (from block 6) as an object at the given position (from block 3).
					// This opcode is heavily used in TFX2 airfields to clone objects.
					case 0x0008: {
						struct OffsetObject {
							UnsignedInt2B shapeIndex;
							UnsignedInt2B positionIndex;
						};

						if(6u > sizeOf(block)) {
							Exception::raise("invalid .ssd: unexpected end of file");
						}
						auto const & information = *reinterpret_cast<OffsetObject const *>(block.toBeginning);
						block.toBeginning += sizeof(OffsetObject);

						if(myBlock1.numberOfShapes <= information.shapeIndex) {
							Exception::raise("invalid .ssd: block 4 pointer 1 opcode 0008: shape index out-of-range");
						}
						if(maximalNumberOfPositions <= information.positionIndex) {
							Exception::raise("invalid .ssd: block 4 pointer 1 opcode 0008: position index out-of-range");
						}
						auto & newObject = *myObjects.toEnd;
						newObject.indexInShapeList	= myBlock6[information.shapeIndex].indexInShapeList;
						newObject.scale				= myBlock6[information.shapeIndex].scale;
						newObject.yaw				= myBlock6[information.shapeIndex].yaw;
						newObject.pitch				= myBlock6[information.shapeIndex].pitch;
						newObject.roll				= myBlock6[information.shapeIndex].roll;
						newObject.xyz				= myBlock3[information.positionIndex];
						++myObjects.toEnd;
					} goto readNext;

					default:
						UNREACHABLE;

				} // switch ID

/*
                op=='6b00' or op=='0b00'or op=='8400' or op=='8300' or op=='0800':
                    b6t+=temp[i:i+12]
                    i+=12
                    tempb.append(b6t)
                elif op=='2500' or op=='3a00' or op=='7c00':
                    b6t+=temp[i:i+16]
                    i+=16
                    tempb.append(b6t)
                elif op=='5300':
                    b6t+=temp[i:i+36]
                    i+=36
                    tempb.append(b6t)
                elif op=='8500':
                    b6t+=temp[i:i+40]
                    i+=40
                    tempb.append(b6t)
                elif op=='1300':
                    hops=temp[i+4:i+8]
                    if hops=='1100': #most Block7s
                        b6t+=temp[i:i+8]
                        i+=8
                        tempb.append(b6t)
                    elif hops=='1200': #rare cases fx_flak and fx_flare
                        b6t+=temp[i:i+20]
                        i+=20
                        tempb.append(b6t)
                    else:
                        print 'Help!'
                elif op=='1400' or op=='1600'or op=='1b00' or op=='8600' or op=='1a00' \
                    or op=='1800' or op=='1500'or op=='1900' or op=='1700' or op=='9000' \
                    or op=='8700' or op=='8900'or op=='8800' or op=='9300' or op=='8c00' \
                    or op=='9100' or op=='9200'or op=='8b00' or op=='8a00':
                    hops=temp[i+8:i+12] #length given in third word
                    hop=int(hops[0:2],16)+int(hops[2:4],16)*256
                    hop=hop*4 + 8 #convert to number of characters
                    b6t+=temp[i:i+hop]
                    i+=hop
                    tempb.append(b6t)
                elif op=='0a00':
                    hops=temp[i+8:i+12] #length given in third word
                    hop=int(hops[0:2],16)+int(hops[2:4],16)*256
                    if hops=='0100':
                        hop=hop*4 + 8 #convert to number of characters
                    else:
                        hop=hop*4 + 12 #convert to number of characters
                    b6t+=temp[i:i+hop]
                    i+=hop
                    tempb.append(b6t)
                else: #give up if we don't recognise opcode and format to 50 chars per line
#                        print name,op,hop
                    tempb=[]
                    if len(preblocks[d])>50:
                        numchunks=len(preblocks[d])/50
                        remchunks=len(preblocks[d])-(numchunks*50)
                        f=0
                        while f<numchunks:
                            temp=preblocks[d]
                            tempa=temp[f*50:f*50+50]
                            tempb.append(tempa)
                            f+=1
                        if remchunks!=0:
                            tempa=temp[numchunks*50:numchunks*50+remchunks]
                            tempb.append(tempa)
                    else:
                        tempb.append(preblocks[d])
                    tempb.append(";Formatting aborted due to opcode :"+op)
                    i+=1000000
            self.blocks.append(tempb)   */
		}

		// Sorts this supershape's objects into render groups according to their priority.
		void Supershape::buildRenderGroups() {
			assert("empty supershapes not allowed", hasAny(myObjects));
			assert("render group built twice", isEmpty(myRenderGroupBuffer));

			// Sort all objects by their shape's rendering priority in descending order. The resulting list will contain terrain
			//	right at the beginning; then terrain detail; and finally buildings.
			// At the same time, any information that is needless to the renderer is omitted — e.g. objects without shapes
			//	assigned; rotation angles (which are replaced with a transformation matrix); etc.

			// Writing through attributes is slow due to aliasing; cache the attribute in a local.
			auto toEndOfRenderObjects = toBeginningOf(myRenderObjectBuffer);
			auto const toEndOfObjects = toEndOf(myObjects);

			// Multiple objects with the same priority might occur. Therefore, a list of flags serves as information if an
			//	object of specific priority has already been sorted. Objects which are not renderable (e.g. because their shapes
			//	could not be loaded) are marked as already sorted so they are skipped quickly.
			bool isProcessed[maximalNumberOfShapes];
			{
				auto toObject = toBeginningOf(myObjects);
				auto toProcessedFlag = toBeginningOf(isProcessed);
				do {
					if(nullptr == toObject->toShapeOrNull) {
						*toProcessedFlag = true;
					} else {
						*toProcessedFlag = false;
					}
				} while(++toProcessedFlag, ++toObject < toEndOfObjects);
			}

			// Sort by priority: Just iterate the object array over and over until all entries in 'isProcessed' are 'true'. In
			//	each pass, copy the object of highest priority which has not yet been processed. (This is almost O(n²), but it's
			//	okay for so few objects.)
			for(;;) {
				SignedInt	highestPriority					 = -32767; // lowest possible
				Object *	toObjectOfHighestPriority		 = nullptr;
				bool *		toProcessedFlagOfHighestPriority = nullptr;
				auto		toObject						 = toBeginningOf(myObjects);
				auto		toProcessedFlag					 = toBeginningOf(isProcessed);
				do {
					if(*toProcessedFlag) {
						continue;
					}
					auto const priority = toObject->toShapeOrNull->renderingPriority();
					if(priority >= highestPriority) {
						highestPriority					 = priority;
						toObjectOfHighestPriority		 = toObject;
						toProcessedFlagOfHighestPriority = toProcessedFlag;
					}
				} while(++toProcessedFlag, ++toObject < toEndOfObjects);

				if(nullptr == toObjectOfHighestPriority) { // All objects processed?
					break;
				}

				// Gather anything the renderer needs.
				toEndOfRenderObjects->toShape		 = toObjectOfHighestPriority->toShapeOrNull;
				toEndOfRenderObjects->shapeToWorld	 = toObjectOfHighestPriority->shapeToWorld;
				toEndOfRenderObjects->boundingSphere = toObjectOfHighestPriority->boundingSphere;

				// Proceed to the next entry.
				*toProcessedFlagOfHighestPriority = true;
				++toEndOfRenderObjects;
			}

			// Now that all objects are sorted by priority, find the beginning and the end of groups.
			// TODO: All this could be done in the loop above, too.
			auto toGroupsBeginning = toBeginningOf(myRenderObjectBuffer);
			do {
				auto const groupsPriority = toGroupsBeginning->toShape->renderingPriority();

				// The end of the group is at least one object apart from its beginning. It is either the end of the render
				//	object list or the first object with a different priority.
				auto toGroupsEnd = toGroupsBeginning;
				do {
					++toGroupsEnd;
				} while(toGroupsEnd < toEndOfRenderObjects &&
					toGroupsEnd->toShape->renderingPriority() == groupsPriority
				);

				// Complete the group and proceed to the next.
				myRenderGroupBuffer.toEnd->toBeginning	= toGroupsBeginning;
				myRenderGroupBuffer.toEnd->toEnd		= toGroupsEnd;
				++myRenderGroupBuffer.toEnd;
				toGroupsBeginning = toGroupsEnd;
			} while(toGroupsBeginning != toEndOfRenderObjects);
		}

		Range<Supershape::RenderObject const> const * Supershape::toBeginningOfRenderGroups() const {
			assert("empty supershapes not allowed", hasAny(myRenderGroupBuffer));
			return toBeginningOf(myRenderGroupBuffer);
		}
		Range<Supershape::RenderObject const> const * Supershape::toEndOfRenderGroups() const {
			return toEndOf(myRenderGroupBuffer);
		}

		Supershape * Supershape::tryToLoadFile(
			ShapeList const &					SSInfo,
			Range<ASCIICharacter const> const &	itsName,
			FileSystem const &					files
		) {
			try {
				ASCIICharacter pathBuffer[32];
				auto const path = Text::format(range(pathBuffer), "ss\\%s.ssd", toBeginningOf(itsName));
				auto const file = files[path];
				return new Supershape(file, SSInfo);
			} catch(Exception const &) {
				return nullptr;
			}
		}

		// The given pointer is filled and incremented with the dependencies in rasterizing each visible shape in the
		//	supershape, with the correct level of detail in correct rendering order.
		// The caller must allocate space for 'maximalNumberOfShapes' shape rasterize jobs before calling this function.
		//	Consider that some or all shapes may be ignored because of distance.
		// If you suspect the supershape not to be entirely on-screen, use 'preparePartlyCulledRasterization()' instead.
		void Supershape::prepareEntireRasterization(
			ShapeRasterizeJob * &				toJobsToBeFilled,
			TimeOfDay const						timeOfDay,
			ShapeParameters const &				parameters,
			Math::Similarity<float, 3> const &	worldToView,
			float const							distanceScale,
			Math::Vector<float, 3> const &		viewerSpaceOffset
		) const {
			// TFX groups its objects in priority classes upon rendering. Each object's shape has a priority assigned, which is
			//	high for terrain (the very first thing to draw) and decreases with roads and buildings. Eventually, planes have
			//	lowest priority.
			// This is, however not sufficient to provide back-to-front rendering: For example, all buildings on a terrain tile
			//	will have the same priority — we call this a 'group' here. The objects of a group need to be rendered according
			//	to their distance from the viewer.
			auto toGroup = toBeginningOfRenderGroups();
			auto const toEndOfGroups = toEndOfRenderGroups();
			do { // supershapes cannot be empty, so there must always be at least one render group

				// Many (most!) groups have only one supershape in them; no sorting is necessary then.
				if(lengthEquals(*toGroup, 1u)) {

					auto const & object = *toGroup->toBeginning;

					auto const objectToView = translated(object.shapeToWorld, viewerSpaceOffset) + worldToView;

					// TFX uses the Z coordinate of the model's origin in viewer space to determine the level of detail. (The Z
					//	coordinate of the model's origin equals the Z coordinate of the word-to-view matrix' translation in the
					//	3rd row.)
					// This is, however, not very accurate (and slow at large fields of view); so the actual distance will be used
					//	here instead.
					// The upper 16 bits of the result will just be cropped. This will cause culling bugs when objects are far
					//	away (at 0x10001 units, objects will be drawn like they were one unit close). Testing implied that this
					//	happens only in extreme heights (100 km and above), so we can safely ignore it here.
					auto const viewersDistance = SignedInt2B(0xFFFF & rounded(
						distanceScale * absoluteOf(originOf(objectToView))
					));

					object.toShape->prepareRasterization(
						toJobsToBeFilled,
						parameters, viewersDistance, timeOfDay,
						objectToView
					);

				} else {

					// First, build up an unsorted list of render jobs. Consider that the number of render jobs might be
					//	significandly lower than the number of objects in the group (possibly zero) due to distance culling.
					struct RenderJob {
						Math::Similarity<float, 3>	objectToView;
						RenderObject const *		toObject;
						float						distance;
					} renderJobBuffer[maximalNumberOfShapes];
					auto toEndOfRenderJobs = toBeginningOf(renderJobBuffer);

					// For each job, compute the final transformation and the distance. Using the squared distance would be
					//	senseless here because the actual distance is required as a shape rasterization parameter (LOD
					//	selection).
					assert("render groups must not be empty", toEndOf(*toGroup) > toBeginningOf(*toGroup));
					auto toJob = toBeginningOf(*toGroup);
					do {
						toEndOfRenderJobs->toObject		= toJob;
						toEndOfRenderJobs->objectToView	= translated(toJob->shapeToWorld, viewerSpaceOffset) + worldToView;
						// TFX uses the Z coordinate of the model's origin in viewer space to determine the level of detail.
						//	(The Z coordinate of the model's origin equals the Z coordinate of the word-to-view matrix'
						//	translation in the 3rd row.)
						// This is, however, not very accurate (and slow at large fields of view); so the actual distance will
						//	be used here instead.
						toEndOfRenderJobs->distance		= absoluteOf(originOf(toEndOfRenderJobs->objectToView));
					} while(++toEndOfRenderJobs, ++toJob < toEndOf(*toGroup));

					// Now write the jobs back-to-front:
					// The job list is searched for the object with the greatest distance. This job is written. Then, its
					//	distance is set to zero so the job is not considered again in subsequent passes.
					// Using the job list's size instead of its length is a micro optimization; it saves an integer division in
					//	the loop condition.
					auto sizeOfRemainingJobs = sizeOf(*toGroup);
					do {

						auto		greatestDistance	= 0.0f;
						RenderJob *	toFarthestJob		= nullptr;
						auto		toJob				= toBeginningOf(renderJobBuffer);
						do {
							if(toJob->distance > greatestDistance) {
								greatestDistance = toJob->distance;
								toFarthestJob = toJob;
							}
						} while(++toJob < toEndOfRenderJobs);

						auto const viewersDistance = SignedInt2B(0xFFFF & rounded(
							distanceScale * toFarthestJob->distance
						));

						toFarthestJob->toObject->toShape->prepareRasterization(
							toJobsToBeFilled,
							parameters, viewersDistance, timeOfDay,
							toFarthestJob->objectToView
						);

						toFarthestJob->distance = 0.0f; // do not consider again

						sizeOfRemainingJobs -= sizeof(*toGroup->toBeginning);
					} while(0u < sizeOfRemainingJobs);

				} // else must sort objects

			} while(++toGroup < toEndOfGroups);
		}

		// The given pointer is filled and incremented with the dependencies in rasterizing each visible shape in the
		//	supershape, with the correct level of detail in correct rendering order.
		// The caller must allocate space for 'maximalNumberOfShapes' shape rasterize jobs before calling this function.
		//	Consider that some or all shapes may be ignored because of distance.
		// If you suspect the supershape to be entirely on-screen, use 'prepareEntireRasterization()' instead.
		void Supershape::preparePartlyCulledRasterization(
			ShapeRasterizeJob * &				toJobsToBeFilled,
			TimeOfDay const						timeOfDay,
			ShapeParameters const &				parameters,
			Math::Similarity<float, 3> const &	worldToView,
			float const							distanceScale,
			Math::Vector<float, 3> const &		viewerSpaceOffset,
			Math::Frustum3D<float> const &		frustum
		) const {
			// TFX groups its objects in priority classes upon rendering. Each object's shape has a priority assigned, which is
			//	high for terrain (the very first thing to draw) and decreases with roads and buildings. Eventually, planes have
			//	lowest priority.
			// This is, however not sufficient to provide back-to-front rendering: For example, all buildings on a terrain tile
			//	will have the same priority — we call this a 'group' here. The objects of a group need to be rendered according
			//	to their distance from the viewer.
			auto toGroup = toBeginningOfRenderGroups();
			auto const toEndOfGroups = toEndOfRenderGroups();
			do { // supershapes cannot be empty, so there must always be at least one render group

				// Many (most!) groups have only one supershape in them; no sorting is necessary then.
				if(lengthEquals(*toGroup, 1u)) {

					auto const & object = *toGroup->toBeginning;

					auto const objectToView = translated(object.shapeToWorld, viewerSpaceOffset) + worldToView;

					auto const viewersDistance = SignedInt2B(0xFFFF & rounded(
						distanceScale * absoluteOf(originOf(objectToView))
					));

					if(Math::FrustumClassification::invisible != frustum.classify(
						pointFrom(originOf(objectToView)),
						object.boundingSphere.radius
					)) {

						object.toShape->prepareRasterization(
							toJobsToBeFilled,
							parameters, viewersDistance, timeOfDay,
							objectToView
						);

					}

				} else {

					// First, build up an unsorted list of render jobs. Consider that the number of render jobs might be
					//	significandly lower than the number of objects in the group (possibly zero) due to frustum and distance
					//	culling.
					struct RenderJob {
						Math::Similarity<float, 3>	objectToView;
						RenderObject const *		toObject;
						float						distance;
					} renderJobBuffer[maximalNumberOfShapes];
					auto toEndOfRenderJobs = toBeginningOf(renderJobBuffer);

					// For each job, compute the final transformation (which is required already here for frustum culling) and
					//	the distance. Using the squared distance would be senseless here because the actual distance is required
					//	as a shape rasterization parameter (LOD selection).
					assert("render groups must not be empty", toEndOf(*toGroup) > toBeginningOf(*toGroup));
					auto toJob = toBeginningOf(*toGroup);
					do {
						auto const objectToView = translated(toJob->shapeToWorld, viewerSpaceOffset) + worldToView;
						if(Math::FrustumClassification::invisible != frustum.classify(
							pointFrom(originOf(objectToView)),
							toJob->boundingSphere.radius
						)) {
							toEndOfRenderJobs->toObject		= toJob;
							toEndOfRenderJobs->objectToView	= objectToView;
							toEndOfRenderJobs->distance		= absoluteOf(originOf(toEndOfRenderJobs->objectToView));
							++toEndOfRenderJobs;
						}
					} while(++toJob < toEndOf(*toGroup));

					// Now write the jobs back-to-front:
					// The job list is searched for the object with the greatest distance. This job is written. Then, its
					//	distance is set to zero so the job is not considered again in subsequent passes.
					// The job list may be empty if all shapes in it have been culled.
					for(auto toJobCount = toBeginningOf(renderJobBuffer); toJobCount < toEndOfRenderJobs; ++toJobCount) {
						auto		greatestDistance	= 0.0f;
						RenderJob *	toFarthestJob		= nullptr;
						auto		toJob				= toBeginningOf(renderJobBuffer);
						do {
							if(toJob->distance > greatestDistance) {
								greatestDistance = toJob->distance;
								toFarthestJob = toJob;
							}
						} while(++toJob < toEndOfRenderJobs);

						auto const viewersDistance = SignedInt2B(0xFFFF & rounded(
							distanceScale * toFarthestJob->distance
						));

						toFarthestJob->toObject->toShape->prepareRasterization(
							toJobsToBeFilled,
							parameters, viewersDistance, timeOfDay,
							toFarthestJob->objectToView
						);

						toFarthestJob->distance = 0.0f; // do not consider again

					} // for each remaining render job

				} // else must sort objects

			} while(++toGroup < toEndOfGroups);
		}


	} // namespace ADF


} // namespace libTFX
