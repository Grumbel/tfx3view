namespace libTFX {


	namespace EF2000 {


		// A list of names for towns, airfields, and other strategical targets. The accuracy of the coordinates is one tile, so
		//	this list certainly is not used for actual AI attacks but for waypoint planning and user interface.
		class TargetList
			: NonCopyAssignable
		{
		public:

			// Loads the target list from the given file.
			explicit TargetList(
				Range<ASCIICharacter const> file
			);

			Target const * toBeginning() const;
			Target const * toEnd() const;

			~TargetList() NOEXCEPT;

		private:
			Range<Target> myEntries;
		};


	} // namespace EF2000


} // namespace libTFX