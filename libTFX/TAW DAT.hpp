#pragma once

#include "../framework/platform.hpp"
#include "EF2000 DAT.hpp"
#include "ADF DAT.hpp"

namespace libTFX {


	namespace TAW {


		namespace DAT {


			namespace RA = ADF::DAT::RA;


			using ADF::DAT::Hash;


			using ADF::DAT::ArchiveHeader;


			using ADF::DAT::Directory;


			using ADF::DAT::FileEntry;


			using ADF::DAT::Path;


			// The seed for the has function has varied over time, probably for fine-tuning or collision avoidance:
			//	��36 for EF2000 v2.0
			//	��52 for F-22: Air Dominance Fighter
			//	��83 for F-22 Total Air War
			Hash computeHashOf(
				Path const &	path,
				UnsignedInt		seed
			);


		} // namespace DAT


		class DATFile
			: NonCopyAssignable
		{
		public:

			// Constructor. Loads all files from the given .dat decompressed into memory.
			explicit DATFile(
				NativeCodeUnit const * toZeroTerminatedFilename
			);

			// Returns the TFX version, determined by the virtual file system.
			TFXVersion tfxVersion() const;

			// Returns the file of the given name. If the file cannot be found, an exception is thrown.
			// (complexity: logarithmic in number of files)
			Range<Byte const> const operator [] (
				Range<ASCIICharacter const> const & name
			) const;

			// Number of entries loaded from the archive.
			Number numberOfFiles() const { return myNumberOfFiles; }

			// Hash of the entry at the given index (0 .. numberOfFiles()-1).
			DAT::Hash hashAt(Number index) const;

			// Decompressed payload of the entry at the given index.
			Range<Byte const> const fileAt(Number index) const;

			// Directory name table (null-terminated strings; empty slots are all-zero).
			Number numberOfDirectoryNames() const;
			ASCIICharacter const * directoryNameAt(Number index) const;

			// Extension table (null-terminated; includes leading '.').
			Number numberOfFileExtensions() const;
			ASCIICharacter const * fileExtensionAt(Number index) const;

			// Destructor. Releases all files from the .dat file.
			~DATFile() NOEXCEPT;

		private:

			// Interprets the given string as a directory name. The string must end after the last backslash; e.g.:
			//		french\supergui\foo.pcx
			//		^begin			^end
			INLINE_CODE // called just once
			UnsignedInt1B findDirectoryID(
				Range<ASCIICharacter const> const & string
			) const;

			// Interprets the given string as a file extension. The string must begin at the dot; e.g.:
			//		french\supergui\foo.pcx
			//					  begin^   ^end
			INLINE_CODE // called just once
			UnsignedInt1B findExtensionID(
				Range<ASCIICharacter const> const & string
			) const;

			// Computes a TAW path from the given ASCII string. It can then be used as input of the hash function.
			INLINE_CODE // called just once
			DAT::Path const pathFromString(
				Range<ASCIICharacter const> const & string
			) const;

			// The directory names are hashed into a single byte, and zero byte would terminate the hash routine, so there
			//	cannot be more than 255.
			static Number const maximalNumberOfDirectories		= 255u;
			// The file extensions are hashed into a single byte, and a zero byte would terminate the hash routine, so there
			//	cannot be more than 256.
			static Number const maximalNumberOfFileExtensions	= 255u;
			// The number of files is stored as a two-byte integer, so there cannot be more than 65535. The actual number is
			//	somewhere between 3460 (for TFX) and 12588 (for TAW).
			static Number const maximalNumberOfFiles			= 16384u;

			Platform::ReadablyMappedFile const	myFile;
			// The TFX version the .dat file is configured for; determined by file header. Affects bit flipping and hash seed.
			TFXVersion							myTFXVersion;
			// A constant multiplier for any hash in the file; differs for every TFX release. Probably used to compensate for
			//	hash collisions or to fine-tune hash performance.
			UnsignedInt							myHashSeed;
			// The longest directory name ever encountered in TFX3 is 31 characters (including a terminating zero); but 32 is
			//	easier to handle. The names are sorted in descending order by their length (this is the same behaviour as in
			//	the binary format) and remaining space (which must be at least one entry) is filled with zeroes, which
			//	allows quick searching.
			ASCIICharacter						myDirectoryNames[maximalNumberOfDirectories + 1][32];
			// File extensions have a length of four characters at most; but since terminating zeroes are required, they are
			//	padded to six characters and stored in the same way as the directory names.
			ASCIICharacter						myFileExtensions[maximalNumberOfFileExtensions + 1][6];
			// A lists of all files in the repository, sorted by their hash in ascending order.
			Number								myNumberOfFiles;
			DAT::Hash							myFileHashes[maximalNumberOfFiles];
			Range<Byte const>					myFiles[maximalNumberOfFiles];
			// True if myFiles[i] was allocated (RA decompress); false if it aliases myFile mmap.
			bool								myFileOwned[maximalNumberOfFiles];
		};


	} // namespace TAW


} // namespace libTFX