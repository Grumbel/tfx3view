namespace libTFX {


	namespace EF2000 {


		// .dat files serve as the engine's main storage and always appear as 'did.dat' in the main folder. Almost all static
		//	files are encoded there (probably to improve locality, because often, thousands of individual files are referenced).
		//	Some of them are compressed, others aren't.
		namespace DAT {


			// The compression method used in .dat files. We just call it 'RA', because that's the ID in the header of the
			//	compressed data.
			namespace RA {


				// Header of an RA-compressed file, according to http://forum.xentax.com/viewtopic.php?p=17649#p17649.
				struct Header {
					UnsignedInt2B	id;					// always 'RA' (0x4152 in little endian)
					UnsignedInt2B	versionAlways512;	// always 512 (not 2; probably confused endianness)
					UnsignedInt4B	decompressedSizeInBytes;
					UnsignedInt2B	_;					// unknown (unused in decompressor code)
					UnsignedInt2B	checksum;
				};


				void decompress(
					Range<Byte> const &	destination,
					Range<Byte const> const &		source
				);


			} // namespace RA


			// Hash of a file path: a four-byte signed integer. (The entries in .dat files are sorted by their hashes in
			//	ascending order; i.e., the entries start with 0x80000000, pass 0x00000000 and end with 0x7FFFFFFF — so they are
			//	definitely signed.)
			typedef SignedInt4B Hash;


			// A path as EF2000 uses it to address its files: One byte for the directory's index in the .dat; the lower-case
			//	filename; and one byte for the file extension's index in the .dat.
			// File names may be as long as 14 lower-case characters, although no names with more then eight characters could be
			//	found yet. The original algorithm seems to clamp the total length of the path to 15 characters, abandoning the
			//	extension.
			// Furthermore, the original implementation implies paths with zero length — probably to signal invalid data.
			struct Path {
				//	  1 (for the directory ID, if the directory is not the root directory)
				//	+ length of filename; clamped to 14
				//  + 1 (for the extension ID, if the file has an extension and there is enough room for its ID).
				UnsignedInt1B length;
				UnsignedInt1B data[15];

				// The maximal length of an EF2000 path, in characters, is:
				//	  14 characters for the directory;
				//	+  1 backslash;
				//	+ 13 characters for the file name;
				//	+  1 dot;
				//	+  3 characters for the file extension.
				static Number const maximalASCIILength = 14u + 1u + 13u + 1u + 3u;
			};


		} // namespace DAT


	} // namespace EF2000


} // namespace libTFX