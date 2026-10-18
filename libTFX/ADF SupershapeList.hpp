namespace libTFX {


	class FileSystem;
	class ShapeList;


	namespace ADF {


		class ASC;
		class Supershape;


		// A list of supershapes. Stored in .lst files; referenced by worlds (through .env files).
		// TFX3 internally calls this a "shape list", but we don't want to confuse it with the shape lists in .fn files.
		//	• In TFX3, there are two .lst files (one for each world):
		//		— "levredsea.lst"
		//		— "levclds1000.lst"
		class SupershapeList
			: NonCopyAssignable
		{
		public:

			// Constructor. Loads the supershape list according to the given .asc from the given file — e.g. if the given .asc
			//	is "redclds1000.asc", then "redclds1000.lst" must be passed.
			SupershapeList(
				ASC const &					itsASC,
				ShapeList const &			SSInfo,
				Range<Byte const> const &	itsFile,
				FileSystem const &			files
			);

			// Returns the number of supershapes in the list.
			Number length() const;

			struct Entry {
				// Pointer to the supershape, or 'nullptr', if the shape could not be loaded.
				Supershape *	toSupershapeOrNull;
				// The maximal distance of any visible part of the supershape from its origin, in TFX units (eight feet). This
				//	value is requested heavily by the world, which needs it for culling. Caching it here will save 160,000
				//	indirections (and therefore, probable cache misses) when building up the world.
				float			visibleRadiusInUnits;
			};

			// Returns a pointer to the supershape at the given index.
			Entry const & operator [] (
				UnsignedInt index
			) const;

			// Destructor. Releases all supershapes in the list.
			~SupershapeList() NOEXCEPT;

		private:
			Range<Entry> myEntries;
		};


	} // namespace ADF


} // namespace libTFX