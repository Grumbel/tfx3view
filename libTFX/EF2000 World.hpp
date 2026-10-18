namespace libTFX {


	namespace EF2000 {


		// Worlds are two-dimensional arrays of references to tile supershapes in the according shape list. Worlds are assembled
		//	from two files: The .4ev file with the lower bytes of each index, and the .4e2 file with their upper bytes. Both are
		//	160,000 B in size, for they describe 400×400 tiles.
		class World
			: NonCopyAssignable
		{
		public:

			// Constructor. Loads the given .4ev and .4e2 files and resolves them according to the given shape list.
			World(
				Range<Byte const> const &	its4ev,
				Range<Byte const> const &	its4e2,
				SupershapeList const &		itsTiles
			);

			struct Tile {
				// A pointer to the supershape associated with the tile; or 'nullptr', if the supershape could not be loaded.
				ADF::Supershape *	toSupershapeOrNull;
				// The maximal distance of any visible part of the tile's supershape from its origin, in TFX units (eight feet).
				// This is the very first value we want to know whenever we try to draw a tile, because it is used for culling.
				//	Placing it here (and not in the supershape) saves one indirection (and therefore cache misses for tiles
				//	which are not visible anyway).
				float				visibleRadiusInUnits;
			};

			// Returns a pointer to the tile at the given position. If the tile could not be loaded or if the index is
			//	out-of-range, 'nullptr' is returned.
			Tile const & tileAt(
				UnsignedInt2B indexWestToEast,
				UnsignedInt2B indexSouthToNorth
			) const;

			Length tileSidelength() const;

			UnsignedInt widthInTiles() const;

			UnsignedInt heightInTiles() const;

		private:
			// Each tile, in row-major order (West-to-East, North-to-South).
			Tile myTiles[400u * 400u];
		};


	} // namespace EF2000


} // namespace libTFX