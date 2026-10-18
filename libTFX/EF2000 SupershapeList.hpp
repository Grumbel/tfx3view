namespace libTFX {


	class FileSystem;
	class ShapeList;


	namespace ADF {


		class Supershape;


	} // namespace ADF


	namespace EF2000 {


		// A list of supershapes. Stored in .dat files; referenced by worlds (through .4ev and .4e2 files).
		// TFX3 internally calls this a "shape list", but we don't want to confuse it with the shape lists in .fn files.
		//	• In TFX2, there are two .dat files (one for each world):
		//		— "lev\norway.dat"
		//		— "lev\cloud400.dat"
		class SupershapeList
			: NonCopyAssignable
		{
		public:

			// Constructor. Loads the supershape list using the given shape list.
			SupershapeList(
				ShapeList const &	SSInfo,
				Range<Byte const> itsFile,
				FileSystem const &	files
			);

			// Returns the number of supershapes in the list.
			Number length() const;

			struct Entry {
				// Pointer to the supershape, or 'nullptr', if the shape could not be loaded.
				ADF::Supershape *	toSupershapeOrNull;
				// The maximal distance of any visible part of the supershape from its origin, in TFX units (eight feet). This
				//	value is requested heavily by the world, which needs it for culling. Caching it here will save 160,000
				//	indirections (and therefore, probable cache misses) when building up the world.
				float				visibleRadiusInUnits;
			};

			// Returns a pointer to the supershape at the given index.
			Entry const & operator [] (
				UnsignedInt index
			) const;

			// Destructor. Releases all supershapes in the list.
			~SupershapeList() NOEXCEPT;

		private:
			// For each supershape, eight variations are stored. (The maximum number for EF2000 is seven, but eight is "more
			//	even".) These are later used for randomization of terrain tiles.
			Range<Entry[8]> myEntries;
		};


	} // namespace EF2000


} // namespace libTFX