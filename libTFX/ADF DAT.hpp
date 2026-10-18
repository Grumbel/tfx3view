namespace libTFX {


	namespace ADF {


		namespace DAT {


			namespace RA = EF2000::DAT::RA;


			using EF2000::DAT::Hash;


			// According to XentaxWiki — "Total Air War DAT"
			struct ArchiveHeader {

				enum Version : UnsignedInt4B { // !RECONSIDER! 'enum class' when Visual Studio 2010 is abandoned
					// EF2000 v2.0 (EF2000, the TACTCOM upgrade, Super EF2000, and the G+ patch all rolled together into one
					//	package for sale in the US).
					EF2000v2	= 0x00000001 ^ 0x35812B85,
					// F-22: Air Dominance Fighter.
					ADF			= 0x00000002,
					// F-22 Total Air War.
					TAW			= 0x00000003
				};

				// Offset of the names directory, in bytes. For EF2000 v2.0 (U.S.), this value is obfuscated.
				UnsignedInt4B	namesDirectoryOffsetInBytes;
				UnsignedInt2B	unknown[2];
				Version			version;
			};


			// According to XentaxWiki — "Total Air War DAT"
			struct Directory {
				UnsignedInt2B	numberOfFiles;
				UnsignedInt2B	numberOfDirectoryNames;
				UnsignedInt2B	numberOfFileExtensions;
				UnsignedInt2B	dataSizeInBytes;
			};


			// According to XentaxWiki — "Total Air War DAT"
			struct FileEntry {
				Hash			hash;
				UnsignedInt4B	offsetInBytes;
				UnsignedInt4B	sizeInBytes;
			};


			// A path as ADF uses it to address its files: One byte for the directory's index in the .dat; the lower-case
			//	filename; and one byte for the file extension's index in the .dat.
			// File names may be as long as 14 lower-case characters, although no names with more then eight characters could be
			//	found yet. The original algorithm seems to clamp the total length of the path to 15 characters, abandoning the
			//	extension.
			// Furthermore, the original implementation implies paths with zero length — probably to signal invalid data.
			struct Path {
				UnsignedInt1B length;
				//	  1 (for the directory ID, if the directory is not the root directory)
				//	+ length of filename; clamped to 14
				//  + 1 (for the extension ID, if the file has an extension and there is enough room for its ID).
				UnsignedInt1B data[1u + 14u + 1u];

				// The maximal length of a TAW path, in characters, is:
				//	  30 characters for the directory;
				//	+  1 backslash;
				//	+ 13 characters for the file name;
				//	+  1 dot;
				//	+  3 characters for the file extension.
				static Number const maximalASCIILength = 30u + 1u + 13u + 1u + 3u;
			};


		} // namespace DAT


	} // namespace ADF


} // namespace libTFX