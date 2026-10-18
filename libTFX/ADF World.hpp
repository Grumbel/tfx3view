namespace libTFX {


	namespace ADF {


		// Worlds are two-dimensional arrays of references to tile supershapes in the according shape list, and can be found as
		//	.env files in the "lev\" folder (TFX3).
		//	• In TFX3, there are two .env files:
		//		— "lev\redsea.env", which contains the terrain
		//		— "lev\clds1000.env", which contains the clouds
		class World
			: NonCopyAssignable
		{
			// .env files are binary files of the format:
			//		<ID>
			//		<width marker>
			//		<width>
			//		<height marker>
			//		<height>
			//		<tile indices>
			// <ID> is always the four-byte string "ENV1" (31564E45 hexadecimally), although analysis of TAW's executable
			//		implies there may also be an "ENV2" format.
			// <width marker> is always the four-byte string "WIDE" (45444957 hexadecimally).
			// <width> is a four-byte big-endian unsigned integer.
			// <height marker> is always the four-byte string "HIGH" (48474948 hexadecimally).
			// <width> is a four-byte big-endian unsigned integer.
			// <tile indices> is an array of two-byte little-endian unsigned integers which are used as indices to the shape
			//		list (.lst) of the same name. The array is 2D column-major — there are <width> columns (North-to-South),
			//		each holding <height> indices (West-to-East). FFFF is used if there is no tile; this is useful for cloud
			//		layers (which do not cover the entire sky).
		public:

			// Constructor. Loads the given .env file and resolves it according to the given shape list.
			World(
				Range<Byte const> const &	itsFile,
				SupershapeList const &		itsTiles
			);

			// Constructor. Loads the given .4ev and .4e2 files and resolves them according to the given shape list.
			World(
				Range<Byte const> const &	its4ev,
				Range<Byte const> const &	its4e2,
				SupershapeList const &		itsTiles
			);

			struct Tile {
				// A pointer to the supershape associated with the tile; or 'nullptr', if the supershape could not be loaded.
				Supershape *	toSupershapeOrNull;
				// The maximal distance of any visible part of the tile's supershape from its origin, in TFX units (eight feet).
				// This is the very first value we want to know whenever we try to draw a tile, because it is used for culling.
				//	Placing it here (and not in the supershape) saves one indirection (and therefore cache misses for tiles
				//	which are not visible anyway).
				float			visibleRadiusInUnits;
			};

			Tile const & tileAt(
				UnsignedInt indexWestToEast,
				UnsignedInt indexSouthToNorth
			) const;

			Length tileSidelength() const;

			UnsignedInt widthInTiles() const;

			UnsignedInt heightInTiles() const;

		private:
			UnsignedInt const	myWidthInTiles;
			UnsignedInt const	myHeightInTiles;
			// Each tile, in row-major order (West-to-East, North-to-South).
			Range<Tile> const	myTiles;
		};


		Length const elevationAt(
			World const &	world,
			Point3D const &	position
		);

		struct TerrainCollision {
			Vector3D	offset;
			Vector3D	normal;
			SignedInt4B	relativeDistance_i0f11;
			bool		isValid;
		};

		TerrainCollision const distanceToCollision(
			Supershape const &	object,
			Point3D const &		originInObjectSpace,
			Vector3D const &	directionInObjectSpace
		);

		TerrainCollision const terrainCollision(
			World const &		world,
			Point3D const &		origin,
			Vector3D const &	direction_i11f11
		);


	} // namespace ADF


} // namespace libTFX