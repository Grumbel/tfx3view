#include "libTFX.hpp"
#include "ADF SupershapeList.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "ADF Supershape.hpp"
#include "ADF World.hpp"

#include "../framework/Memory.hpp"



namespace libTFX {


	namespace ADF {


		namespace { // local functions


			struct Header {
				UnsignedInt4B ID;
				UnsignedInt4B widthMarker;
				UnsignedInt4B width;
				UnsignedInt4B heightMarker;
				UnsignedInt4B height;
			};


			// Validates the header of the given file. Throws an exception if the header is invalid.
			INLINE_CODE // called just once
			void validateHeader(
				Range<Byte const> const & file
			) {
				if(sizeof(Header) > sizeOf(file)) {
					Exception::raise("invalid .env header (unexpected end of file)");
				}

				auto const & header(*reinterpret_cast<Header const *>(toBeginningOf(file)));
				if(0x31564E45 != header.ID) {
					Exception::raise("invalid .env header (invalid ID)");
				}
				if(0x45444957 != header.widthMarker) {
					Exception::raise("invalid .env header (invalid width marker)");
				}
				if(65536u < bigEndian(header.width)) {
					Exception::raise("invalid .env header (too wide)");
				}
				if(0x48474948 != header.heightMarker) {
					Exception::raise("invalid .env header (invalid height marker)");
				}
				if(65536u < bigEndian(header.height)) {
					Exception::raise("invalid .env header (too high)");
				}
				if((sizeof(header) + sizeof(UnsignedInt2B) * bigEndian(header.width) * bigEndian(header.height)) > sizeOf(file)) {
					Exception::raise("invalid .env header (unexpected end of file)");
				}
			}

		} // namespace


		// Constructor. Loads the given .env file and resolves it according to the given shape list.
		World::World(
			Range<Byte const> const &	itsFile,
			SupershapeList const &		itsTiles
		)
			: myWidthInTiles((validateHeader(itsFile), bigEndian(reinterpret_cast<Header const *>(itsFile.toBeginning)->width)))
			, myHeightInTiles(bigEndian(reinterpret_cast<Header const *>(itsFile.toBeginning)->height))
			, myTiles(Memory::reserveRange<Tile>(myWidthInTiles * myHeightInTiles))
		{
			// Resolve each tile's index and modify the order from column-major to row-major.
			auto const toIndices = reinterpret_cast<UnsignedInt2B const *>(itsFile.toBeginning + sizeof(Header));
			auto const numberOfTiles = itsTiles.length();
			for(auto x = 0u; x < myWidthInTiles; ++x) {
				for(auto y = 0u; y < myHeightInTiles; ++y) {
					auto & tile = myTiles[(myWidthInTiles - 1u - x) * myHeightInTiles + y];

					auto const currentTileIndex = toIndices[y * myWidthInTiles + x];
					if(0xFFFF == currentTileIndex) {
						tile.toSupershapeOrNull		= nullptr;
						tile.visibleRadiusInUnits	= 0.0f;
					} else {
						if(numberOfTiles <= currentTileIndex) {
							Exception::raise("invalid world (invalid supershape index)");
						}
						tile.toSupershapeOrNull = itsTiles[currentTileIndex].toSupershapeOrNull;
						tile.visibleRadiusInUnits = itsTiles[currentTileIndex].visibleRadiusInUnits;
					}

				} // for Y
			} // for X
		}

		World::Tile const & World::tileAt(
			UnsignedInt const indexWestToEast,
			UnsignedInt const indexSouthToNorth
		) const {
			assert("world access out-of-range", indexWestToEast < myWidthInTiles && indexSouthToNorth < myHeightInTiles);
			return myTiles[indexSouthToNorth * myWidthInTiles + indexWestToEast];
		}

		Length World::tileSidelength() const {
			return lengthInUnits(2048);
		}

		UnsignedInt World::widthInTiles() const {
			return myWidthInTiles;
		}

		UnsignedInt World::heightInTiles() const {
			return myHeightInTiles;
		}


		UnsignedInt8B roundedIntegerDivision(
			UnsignedInt8B const numerator,
			UnsignedInt8B const denominator
		) {
			return ((numerator - 1u) / denominator) + 1u;
		}
		SignedInt8B roundedIntegerDivision(
			SignedInt8B const numerator,
			SignedInt8B const denominator
		) {
			return ((numerator - 1) / denominator) + 1;
		}

		// Computes a terrain collision for the given line segment.
		// The line segment must not be longer than 2048 units.
		TerrainCollision const terrainCollision(
			World const &		world,
			Point3D const &		origin,
			Vector3D const &	direction_i11f11
		) {
			TerrainCollision result;
			result.isValid = false;
			result.relativeDistance_i0f11 = 0x7FFFFFFF; // to suppress Visual C++'s "potentially uninitialized variable" warning

			auto const tileSidelength = world.tileSidelength();

			// What tiles must be tested for collision can be determined using a simple bounding rectangle test: If the bounding
			//	rectangle of the line segment intersects a tile's area, it must be tested.
			auto const endPoint = origin + direction_i11f11;
			Coordinate const minimumX = { minimumOf(origin.x.i21f11, endPoint.x.i21f11) };
			Coordinate const maximumX = { maximumOf(origin.x.i21f11, endPoint.x.i21f11) };
			Coordinate const minimumZ = { minimumOf(origin.z.i21f11, endPoint.z.i21f11) };
			Coordinate const maximumZ = { maximumOf(origin.z.i21f11, endPoint.z.i21f11) };

			auto const minimalTileIndexX = minimumX / tileSidelength;
			auto const maximalTileIndexX = maximumX / tileSidelength;
			auto const minimalTileIndexZ = minimumZ / tileSidelength;
			auto const maximalTileIndexZ = maximumZ / tileSidelength;

			// Loop over all tiles in the line segment's bounding rectangle. Consider that there will always be at least one
			//	tile hit, so 'do { } while()' can be used instead of 'for() { }'.
			auto tileIndexZ = minimalTileIndexZ;
			do {

				auto tileIndexX = minimalTileIndexX;
				do {
					auto const & tile = world.tileAt(tileIndexX, tileIndexZ);

					// Skip empty tiles. This may happen at the outer edges of the terrain, or if a tile failed to load.
					if(nullptr == tile.toSupershapeOrNull) {
						continue;
					}

					// Transform the line from world space coordinates to tile space coordinates.
					Point3D const originInTileSpace = {
						origin.x - tileIndexX * tileSidelength - tileSidelength / 2,
						origin.y,
						origin.z - tileIndexZ * tileSidelength - tileSidelength / 2
					};
					auto const collision = distanceToCollision(*tile.toSupershapeOrNull, originInTileSpace, direction_i11f11);

					if(collision.isValid) {
						if(false == result.isValid || collision.relativeDistance_i0f11 < result.relativeDistance_i0f11) {
							result = collision;
						}
					}

				} while(++tileIndexX <= maximalTileIndexX);

			} while(++tileIndexZ <= maximalTileIndexZ);

			return result;
		}

		// An object is allowed to travel up to 16 units in a particular direction per tick. This is sufficient to represent
		//	speeds of 20,000 km/h at 60 ticks per second.
		// Collisions are allowed only if the bounding boxes of the triangle and the ray touch.
		TerrainCollision const distanceToCollision(
			Supershape const &	tile,
			Point3D const &		originInTileSpace_i12f11,
			Vector3D const &	directionInObjectSpace_i6f11
		) {
			TerrainCollision result;
			result.isValid = false;
			result.relativeDistance_i0f11 = 0x7FFFFFFF; // to suppress Visual C++'s "potentially uninitialized variable" warning

			// Test all collision triangles in the superobject for collision.
			auto toTriangle = toBeginningOf(tile.myCollisionTriangles.triangles);
			auto const toEndOfBoundingBoxes = toEndOf(tile.myCollisionTriangles.boundingBoxes);
			for(auto toBoundingBox = toBeginningOf(tile.myCollisionTriangles.boundingBoxes);
				toBoundingBox < toEndOfBoundingBoxes;
				++toTriangle, ++toBoundingBox
			) {
				// The algorithm can be found in "Geometric Tools for Computer Graphics" (Philip J. Schneider & David H. Eberly,
				//	2003), pg. 485.
				// It has been adjusted in many ways to make it compatible to fixed-point math:
				//		• There is no point in testing the backsides of triangles (as this would mean the ray spawned in solid
				//		  terrain space, i.e. under the ground). Therefore, 'tmp' is known always to be zero or positive.
				//		• SSD files do not allow triangles of zero size. Therefore, 'tmp' is also known not to be zero.
				//		• With this knowledge, all U and V comparisons can be freed of divisions:
				//			— "if(u < 0.0 || u > 1.0)" becomes "if(false == isWithin(0, utmp, tmp))"
				//			— "if(v < 0.0 || v > 1.0)" becomes "if(false == isWithin(0, vtmp, tmp))"
				//			— etc
				//		• Knowing SSD files do not allow triangle coordinates of more than 1024 units (which makes the greatest
				//		  triangle-triangle distance 2048, and the greatest triangle-ray distance 2048+16), the required fixed-
				//		  -point precision can be computed for any intermediate value.
				Math::Point<SignedInt2B, 3> const &  v0_i12	   = toTriangle->vertexA;
				Math::Vector<SignedInt2B, 3> const & v0To1_i11 = toTriangle->aToB;
				Math::Vector<SignedInt2B, 3> const & v0To2_i11 = toTriangle->aToC;

				// 'p' from the original source, with the cross product resolved.
				Math::Vector<SignedInt4B, 3> const p_i17f11 = {
					directionInObjectSpace_i6f11.y.i21f11 * v0To2_i11.z - directionInObjectSpace_i6f11.z.i21f11 * v0To2_i11.y,
					directionInObjectSpace_i6f11.z.i21f11 * v0To2_i11.x - directionInObjectSpace_i6f11.x.i21f11 * v0To2_i11.z,
					directionInObjectSpace_i6f11.x.i21f11 * v0To2_i11.y - directionInObjectSpace_i6f11.y.i21f11 * v0To2_i11.x
				};

				// 'tmp' from the original source, but without the useless reciprocal. This value is always positive non-zero
				//	for triangles facing the ray.
				auto const tmp_i30f11 = SignedInt8B(p_i17f11.x) * v0To1_i11.x
									  + SignedInt8B(p_i17f11.y) * v0To1_i11.y
									  + SignedInt8B(p_i17f11.z) * v0To1_i11.z;
				if(tmp_i30f11 <= 0) {
					continue; // skip triangles which are facing away
				}

				Math::Vector<SignedInt4B, 3> const s_i12f11 = {
					originInTileSpace_i12f11.x.i21f11 - (v0_i12.x << 11),
					originInTileSpace_i12f11.y.i21f11 - (v0_i12.y << 11),
					originInTileSpace_i12f11.z.i21f11 - (v0_i12.z << 11)
				};
				auto const u_i31f22  = SignedInt8B(s_i12f11.x) * p_i17f11.x
									+ SignedInt8B(s_i12f11.y) * p_i17f11.y
									+ SignedInt8B(s_i12f11.z) * p_i17f11.z;
				if(u_i31f22 < 0 || u_i31f22 > tmp_i30f11 << 11) {
					continue;
				}

				Math::Vector<SignedInt8B, 3> const q_i25f11 = {
					SignedInt8B(s_i12f11.y) * v0To1_i11.z - SignedInt8B(s_i12f11.z) * v0To1_i11.y,
					SignedInt8B(s_i12f11.z) * v0To1_i11.x - SignedInt8B(s_i12f11.x) * v0To1_i11.z,
					SignedInt8B(s_i12f11.x) * v0To1_i11.y - SignedInt8B(s_i12f11.y) * v0To1_i11.x
				};
				auto const v_i36f22 = directionInObjectSpace_i6f11.x.i21f11 * q_i25f11.x
									+ directionInObjectSpace_i6f11.y.i21f11 * q_i25f11.y
									+ directionInObjectSpace_i6f11.z.i21f11 * q_i25f11.z;
				if(v_i36f22 < 0 || v_i36f22 > tmp_i30f11 << 11) {
					continue;
				}

				if(u_i31f22 + v_i36f22 > tmp_i30f11 << 11) {
					continue;
				}

				// 't' from the original source, but without the useless division.
				auto const t_i38f11 = q_i25f11.x * v0To2_i11.x + q_i25f11.y * v0To2_i11.y + q_i25f11.z * v0To2_i11.z;
				if(t_i38f11 < 0 || tmp_i30f11 < t_i38f11) {
					continue;
				}

				// It is known that both 'dist' and 'tmp' are positive. Instead of using a costly signed integer division, an
				//	unsigned integer division can be used here.
				auto const relativeDistance_i0f11 = SignedInt4B(roundedIntegerDivision(
					UnsignedInt8B(t_i38f11 << 11),
					UnsignedInt8B(tmp_i30f11)
				));

				// A ray hitting more than one triangle of the same tile is the rarest case, but if it does, the first collision
				//	must be chosen.
				if(false == result.isValid || relativeDistance_i0f11 < result.relativeDistance_i0f11) {

					result.offset.x.i21f11 = (relativeDistance_i0f11 * directionInObjectSpace_i6f11.x.i21f11) >> 11;
					result.offset.y.i21f11 = (relativeDistance_i0f11 * directionInObjectSpace_i6f11.y.i21f11) >> 11;
					result.offset.z.i21f11 = (relativeDistance_i0f11 * directionInObjectSpace_i6f11.z.i21f11) >> 11;

					// TFX stores its COLLISION_TRIANGLES' normals as signed 16-bit integers. Their magnitude of 15 bits must be
					//	shifted to 11 bits.
					// TODO: Precompute!
					result.normal.x.i21f11 = toTriangle->normal.x >> 4;
					result.normal.y.i21f11 = toTriangle->normal.y >> 4;
					result.normal.z.i21f11 = toTriangle->normal.z >> 4;

					result.relativeDistance_i0f11 = relativeDistance_i0f11;

					result.isValid = true;
				}
			}

			return result;
		}

		Length const elevationAt(
			World const &	world,
			Point3D const &	position
		) {
			libTFX::Length result = { 0x10000000 }; // TODO: Find a meaningful error code!

			// Try to find the supershape of the tile that is closest to the viewer.
			auto const   terrainTileSidelength = world.tileSidelength();
			auto const & terrainTileBelow = world.tileAt(
				UnsignedInt2B(position.x / terrainTileSidelength),
				UnsignedInt2B(position.z / terrainTileSidelength)
			);

			// If there is no supershape in the tile (this may happen at the outer edges of the terrain, or when there were
			//	errors loading), then there cannot be a collision.
			if(nullptr == terrainTileBelow.toSupershapeOrNull) {
				return result;
			}
			auto const & supershapeBelow = *terrainTileBelow.toSupershapeOrNull;

			// All the rest will be computed in the tile's local coordinate system.
			auto const positionInTileSpace = libTFX::pointFromXYZ(
				position.x % terrainTileSidelength - terrainTileSidelength / 2,
				position.y,
				position.z % terrainTileSidelength - terrainTileSidelength / 2
			);

			// Skip the bounding sphere test: The point is above the tile, and a terrain tile always covers its entire area.

			// Test all collision triangles in the superobject for collision.
			auto toTriangle = toBeginningOf(supershapeBelow.myCollisionTriangles.triangles);
			auto const toEndOfBoundingBoxes = toEndOf(supershapeBelow.myCollisionTriangles.boundingBoxes);
			for(auto toBoundingBox = toBeginningOf(supershapeBelow.myCollisionTriangles.boundingBoxes);
				toBoundingBox < toEndOfBoundingBoxes;
				++toTriangle, ++toBoundingBox
			) {
				// Check the triangle's bounding box. Since the line is infinite in Y direction, this can be reduced to a
				//	bounding rectangle test on the X Z plane.
				auto const & box = *toBoundingBox;
				if(false == isWithin<SignedInt>(box.xMinimum, roundedToUnits(positionInTileSpace.x), box.xMaximum)
				|| false == isWithin<SignedInt>(box.zMinimum, roundedToUnits(positionInTileSpace.z), box.zMaximum)
				) {
					continue;
				}

				// The algorithm can be found in "Geometric Tools for Computer Graphics" (Philip J. Schneider & David H. Eberly,
				//	2003), pg. 485.
				// It has been adjusted in many ways to make it compatible to fixed-point math:
				//		• The ray origin is always (point.x, 0, point.y). The 0 in the Y component has been propagated to
				//		  simplify several dot products.
				//		• The ray direction is always the positive Y axis. This has been propagated, too; and some dot products
				//		  therefore disappeared completely.
				//		• Because of this, the variable 'tmp' is known always to be zero or negative.
				//		• SSD files do not allow triangles of zero size. Therefore, 'tmp' is also known not to be zero.
				//		• With this knowledge, all U and V comparisons could be freed of divisions:
				//			— "if(u < 0.0 || u > 1.0)" became "if(false == isWithin(tmp, utmp, 0))"
				//			— "if(v < 0.0 || v > 1.0)" became "if(false == isWithin(tmp, vtmp, 0))"
				//			— etc
				//		• Knowing SSD files do not allow triangle coordinates of more than 32767 units, the required fixed-point
				//		  precision can be computed for any intermediate value in the calculation.
				auto const & triangle = *toTriangle;
				// The distance to the ground is measured, so downfacing triangles don't contribute much. (These exist, for
				//	example, for the bottom of bridges.)
				if(triangle.normal.y <= 0) { // Y inverted!
					continue;
				}

				Math::Point<SignedInt4B, 3> const lineOrigin_i21f11 = {
					positionInTileSpace.x.i21f11,
					0,
					positionInTileSpace.z.i21f11
				};

				Math::Point<SignedInt2B, 3> const &  v0_i12	   = triangle.vertexA;
				Math::Vector<SignedInt2B, 3> const & v0To1_i11 = triangle.aToB;
				Math::Vector<SignedInt2B, 3> const & v0To2_i11 = triangle.aToC;

				// 'p' from the original source, with the cross product resolved.
				Math::Vector<SignedInt2B, 3> const p_i12 = { v0To2_i11.z, 0, -v0To2_i11.x };

				// 'tmp' from the original source, with the dot product resolved, but without the useless reciprocal.
				SignedInt4B const tmp_i25 = p_i12.x * v0To1_i11.x + p_i12.z * v0To1_i11.z;

				// 's' from the original source, with the cross product resolved.
				Math::Vector<SignedInt4B, 3> const s_i21f11 = {
					lineOrigin_i21f11.x - (SignedInt4B(v0_i12.x) << 11),
										- (SignedInt4B(v0_i12.y) << 11),
					lineOrigin_i21f11.z - (SignedInt4B(v0_i12.z) << 11)
				};

				// 'u' from the original source, with the dot product resolved, but without the division — not in the range of
				//	[0, 1] but [0, tmp].
				SignedInt8B const u_i34f11 = SignedInt8B(s_i21f11.x) * SignedInt8B(p_i12.x)
										   + SignedInt8B(s_i21f11.z) * SignedInt8B(p_i12.z);
				if(false == isWithin(SignedInt8B(0), u_i34f11, SignedInt8B(tmp_i25) << 11)) {
					continue;
				}

				// 'q' from the original source, with the cross product resolved.
				Math::Vector<SignedInt8B, 3> const q_i34f11 = {
					SignedInt8B(s_i21f11.y) * SignedInt8B(v0To1_i11.z) - SignedInt8B(s_i21f11.z) * SignedInt8B(v0To1_i11.y),
					SignedInt8B(s_i21f11.z) * SignedInt8B(v0To1_i11.x) - SignedInt8B(s_i21f11.x) * SignedInt8B(v0To1_i11.z),
					SignedInt8B(s_i21f11.x) * SignedInt8B(v0To1_i11.y) - SignedInt8B(s_i21f11.y) * SignedInt8B(v0To1_i11.x)
				};

				// 'u' from the original source, with the dot product resolved, but without the division — not in the range of
				//	[0, 1] but [tmp, 0].
				auto const & v_i34f11 = q_i34f11.y;
				if(false == isWithin(SignedInt8B(0), v_i34f11, SignedInt8B(tmp_i25) << 11)) {
					continue;
				}

				if((u_i34f11 + v_i34f11) > SignedInt8B(tmp_i25) << 11) {
					continue;
				}

				// 't' from the original source. The dot product is resolved, and because the line direction equals the Y axis,
				//	this equals the height that is to be computed.
				auto const numerator_i58f11 = SignedInt8B(v0To2_i11.x) * q_i34f11.x
											+ SignedInt8B(v0To2_i11.y) * q_i34f11.y
											+ SignedInt8B(v0To2_i11.z) * q_i34f11.z;
				auto const t_i22f11 = SignedInt4B(roundedIntegerDivision(numerator_i58f11, tmp_i25));

				// An elevation could be determined, but it is not necessary the highest. Keep on searching for higher points.
				//	(But consider: Y points down the ground, so the higher point has the lower Y coordinate!)
				result.i21f11 = minimumOf(result.i21f11, t_i22f11);
			}

			return result;
		}


	} // namespace ADF


} // namespace libTFX
