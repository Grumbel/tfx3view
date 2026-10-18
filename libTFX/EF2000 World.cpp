#include "libTFX.hpp"
#include "EF2000 SupershapeList.hpp"
#include "EF2000 World.hpp"

#include "../framework/Memory.hpp"


namespace libTFX {


	namespace EF2000 {


		// Constructor. Loads the given .4ev and .4e2 files and resolves them according to the given shape list.
		World::World(
			Range<Byte const> const &	its4ev,
			Range<Byte const> const &	its4e2,
			SupershapeList const &		itsTiles
		) {
			if(400u * 400u != sizeOf(its4ev) || 400u * 400u != sizeOf(its4e2)) {
				Exception::raise("invalid world (wrong file size)");
			}

			// Resolve each tile's index and modify the order from column-major to row-major.
			for(auto x = 0u; x < 400u; ++x) {
				for(auto y = 0u; y < 400u; ++y) {
					auto & tile = myTiles[(400u - 1u - x) * 400u + y];

					auto const currentTileIndex = UnsignedInt2B((its4e2[y * 400u + x]) << 8u | its4ev[y * 400u + x]);
					if(0xFFFF == currentTileIndex) {
						tile.toSupershapeOrNull		= nullptr;
						tile.visibleRadiusInUnits	= 0.0f;
					} else {
						if(itsTiles.length() > currentTileIndex) {
							tile.toSupershapeOrNull		= itsTiles[currentTileIndex].toSupershapeOrNull;
							tile.visibleRadiusInUnits	= itsTiles[currentTileIndex].visibleRadiusInUnits;
						} else {
							Exception::raise("invalid world (invalid supershape index)");
						}
					}

				} // for Y
			} // for X
		}

		// Returns a pointer to the tile at the given position. If the tile could not be loaded, 'nullptr' is returned.
		World::Tile const & World::tileAt(
			UnsignedInt2B const indexWestToEast,
			UnsignedInt2B const indexSouthToNorth
		) const {
			assert("world access out-of-range", indexWestToEast < 400u && indexSouthToNorth < 400u);
			return myTiles[indexSouthToNorth * 400u + indexWestToEast];
		}

		Length World::tileSidelength() const {
			return lengthInUnits(2048);
		}

		UnsignedInt World::widthInTiles() const {
			return 400u;
		}

		UnsignedInt World::heightInTiles() const {
			return 400u;
		}


	} // namespace EF2000


} // namespace libTFX
