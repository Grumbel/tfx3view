namespace libTFX {


	namespace TAW {


		class DATFile;


	} // namespace TAW


	// The virtual file system all TFX releases use.
	//	• By default, all files are loaded from the compressed 'did.dat' file.
	//	• If this file cannot be found, the files are looked up in the program directory.
	class FileSystem {
	public:

		// Constructor. Tries to load 'did.dat'.
		FileSystem();

		// Returns the TFX version, determined by the virtual file system.
		TFXVersion tfxVersion() const;

		// Returns the major version of the given TFX version:
		//		• 1 for TFX and Inferno;
		//		• 2 for any EF2000 version; and
		//		• 3 for ADF / TAW.
		// Most branches in the program (e.g. file paths, color palette indices) differ for major versions only. Offering this
		//	method simplifies these branches greatly.
		TFXMajorVersion tfxMajorVersion() const;

		// Returns the file at the given path.
		Range<Byte const> const operator [] (
			ASCIICharacter const * const toZeroTerminatedPath
		) const;
		Range<Byte const> const operator [] (
			Range<ASCIICharacter const> const & filesPath
		) const;

	private:
		// Points to 'did1st.dat' if it could be found and loaded; to Null otherwise. The actual instance depends on the version
		//	of the file system.
		// 'did1st.dat' is probably used for quick patches, as it allows to override files without re-compiling hundreds of MiB
		//	of data in the actual 'did.dat'.
		TAW::DATFile const *	myToPatchArchiveOrNull;
		// Points to 'did.dat' if it could be found and loaded; to Null otherwise. The actual instance depends on the version of
		//	the file system.
		TAW::DATFile const *	myToArchiveOrNull;
		TFXVersion				myVersion;
		TFXMajorVersion			myMajorVersion;
	};


} // namespace libTFX