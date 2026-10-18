namespace libTFX {


	namespace ADF {


		// The content of an .asc file. Gives the number of objects in the .lst file of the same name and has some unknown
		//	purpose, probably linking the supershapes to their source code. Nontheless, the file is important to find out the
		//	total number of objects in the game.
		//	• In EF2000, there are two .asc files:
		//		— "lev\cloud400.asc",  which contains information on the supershapes used for the clouds
		//		— "lev\norway.asc", which contains information on the supershapes used for the terrain
		//	• In TAW, there are two .asc files (one for each .lst):
		//		— "lev\clds1000.asc", which contains information on the supershapes used for the clouds
		//		— "lev\redsea.asc", which contains information on the supershapes used for the terrain
		class ASC
			: NonCopyAssignable
		{
		public:

			// Constructor. Loads the given .asc file.
			explicit ASC(
				Range<ASCIICharacter const> itsFile
			);

			// Returns the number of supershapes in the .lst file of the same name.
			Number numberOfSupershapes() const;

		private:
			Number const myNumberOfSupershapes;
		};


	} // namespace ADF


} // namespace libTFX