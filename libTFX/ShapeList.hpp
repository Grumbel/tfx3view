class ASCIIStreamWriter;


namespace libTFX {


	class FileSystem;


	namespace ADF {


		class Shape;


		class ThreeDFiles;


	}


	// .fn files are lists of all shapes referenced through TFX's supershapes, and can be found in the "ss\" folder. All
	//	supershapes will look up their shapes through indices to such a list.
	//		• TFX's 'did.dat' could not yet be decoded, but .fn appears in its file extension list.
	//		• TFX2 has one .fn file:
	//			— "ss\ssinfo.fn"
	//		• TFX3 has one .fn file:
	//			— "ss\ssinfo.fn"
	class ShapeList
		: NonCopyAssignable
	{
	public:

		// Constructor. Loads the given .fn file and tries to load all shapes associated with it.
		ShapeList(
			Range<ASCIICharacter const>	itsFile,
			ADF::ThreeDFiles const &	threeDFilesPerTimeOfDay,
			FileSystem const &			files,
			ASCIIStreamWriter * const	toDiagnosticsOrNull
		);

		// Returns the number of shapes in the list.
		Number numberOfShapes() const;

		// Returns a pointer to the shape at the given index, or 'nullptr' if the shape could not be loaded.
		ADF::Shape * operator [] (
			UnsignedInt index
		) const;

		// Destructor. Releases all shapes related to this list.
		~ShapeList() NOEXCEPT;

	private:
		// Pointers to each shape in the list. If a shape could not be loaded, the according entry is 'nullptr'.
		Range<ADF::Shape *> const myShapePointers;
	};


} // namespace libTFX