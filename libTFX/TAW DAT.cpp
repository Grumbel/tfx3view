#include "libTFX.hpp"
#include "FileSystem.hpp"

#include "../framework/platform.hpp"
#include "../framework/Memory.hpp"
#include "../framework/output streams.hpp" // 'out' and 'errors'

#include "EF2000 DAT.hpp"
#include "SEF2000 DAT.hpp"
#include "EF2000v2 DAT.hpp"
#include "ADF DAT.hpp"
#include "TAW DAT.hpp"

#include "../framework/Text.hpp"
#include <cstdio>
#include "../framework/algorithms/binaryFind.hpp"


namespace libTFX {


	namespace TAW {


		namespace DAT {


			Hash computeHashOf(
				Path const &		path,
				UnsignedInt const	seed
			) {
				// By mikew (http://community.combatsim.com/topic/25920-taw-terrain-format/page__view__findpost__p__5126864).
				assert("path too long", 15u >= path.length);
				UnsignedInt const length = path.length;

				UnsignedInt i = 0;
				UnsignedInt bitmap = 0;
				UnsignedInt temp = 0;
				UnsignedInt1B previousCharacter = 0;
				while(i < length) {
					auto const character = path.data[i];
					if('_' == character) {
						temp -= i;
					} else {
						if(0 < i) {
							bitmap <<= 1;
							if(previousCharacter < character) {
								bitmap |= 1;
							}
							temp = ((seed * temp) + character) % 0xFFFFB;
						} else {
							temp = character;
						}
					}
					previousCharacter = character;
					++i;
				}
				return ((length & 0xF) << 28) ^ (temp << 8) ^ (bitmap & 0xFF);
			}


		} // namespace DAT


		// Constructor. Loads all files from the given .dat decompressed into memory.
		DATFile::DATFile(
			NativeCodeUnit const * const toZeroTerminatedFilename
		)
			: myFile(toZeroTerminatedFilename)
		{
			auto const file = myFile.range();

			using namespace DAT;
			out << "\n"
				   "trying to load .dat file ...\n";

			auto const toFilesBeginning = toBeginningOf(file);

			if(sizeof(ArchiveHeader) > sizeOf(file)) {
				Exception::raise("invalid .dat header (too small)");
			}
			// The archive header gives the offset to the names directory.
			UnsignedInt4B namesDirectoryOffsetInBytes;
			{
				auto const & header = *reinterpret_cast<ArchiveHeader const *>(toFilesBeginning);

				// Identify the .dat version and configure the hash functions accordingly.
				// ArchiveHeader::Version stores a 4-byte tag at offset 8 of the file.
				//   EF2000v2 (US package) obfuscates the tag: 1 ^ 0x35812B85
				//   ADF / TAW use plain 2 / 3
				//   Original EF2000 / TACTCOM / Super EF2000 (European DOS) often use plain 1
				if(ArchiveHeader::Version::EF2000v2 == header.version) {
					out << "identified an EF2000 v2.0 (U.S.) .dat file\n";
					myTFXVersion = TFXVersion::ef2000v2;
					myHashSeed = 36u;
				} else if(ArchiveHeader::Version::ADF == header.version) {
					out << "identified an F-22 Air Dominance Fighter .dat file\n";
					myTFXVersion = TFXVersion::adf;
					myHashSeed = 52u;
				} else if(ArchiveHeader::Version::TAW == header.version) {
					out << "identified an F-22 Total Air War .dat file\n";
					myTFXVersion = TFXVersion::taw;
					myHashSeed = 83u;
				} else if(1u == static_cast<UnsignedInt4B>(header.version)) {
					// Plain version tag 1: some EF2000 packages store an explicit tag.
					out << "identified an EF2000 DOS .dat file (version tag 1)\n";
					myTFXVersion = TFXVersion::ef2000;
					myHashSeed = 36u;
				} else {
					// Original EF2000 DOS / TACTCOM: 8-byte header only (offset + two u16).
					// Bytes at offset 8 are the start of the first payload, NOT a version tag
					// (e.g. 0x00003693 in European EF2000). Accept if the names directory looks sane.
					UnsignedInt4B const probeOffset = header.namesDirectoryOffsetInBytes;
					bool looksLikeEF2000DOS = false;
					if(probeOffset + sizeof(Directory) <= sizeOf(file)) {
						auto const & dir = *reinterpret_cast<Directory const *>(toFilesBeginning + probeOffset);
						UnsignedInt const nFiles = dir.numberOfFiles;
						UnsignedInt const nDirs = dir.numberOfDirectoryNames;
						UnsignedInt const nExts = dir.numberOfFileExtensions;
						UnsignedInt const dSize = dir.dataSizeInBytes;
						Size const entriesBytes = Size(nFiles) * sizeof(FileEntry);
						if(0u < nFiles && nFiles <= maximalNumberOfFiles
							&& nDirs <= maximalNumberOfDirectories
							&& nExts <= maximalNumberOfFileExtensions
							&& probeOffset + sizeof(Directory) + dSize + entriesBytes <= sizeOf(file)
							&& dSize >= nDirs + nExts
						) {
							looksLikeEF2000DOS = true;
						}
					}
					if(looksLikeEF2000DOS) {
						out << "identified an EF2000 DOS .dat file (no version tag; "
						       "names directory offset " << probeOffset << ")\n";
						myTFXVersion = TFXVersion::ef2000;
						myHashSeed = 36u;
					} else {
						char buf[192];
						std::snprintf(
							buf, sizeof buf,
							"unidentified .dat file (bytes at +8 = 0x%08X; "
							"expected version 1/2/3 or EF2000v2 0x%08X, "
							"or a valid names directory for EF2000 DOS)",
							static_cast<UnsignedInt4B>(header.version),
							static_cast<UnsignedInt4B>(ArchiveHeader::Version::EF2000v2)
						);
						Exception::raise(buf);
					}
				}

				if(TFXVersion::ef2000v2 == myTFXVersion) {
					namesDirectoryOffsetInBytes = EF2000v2::DAT::deobfuscated(header.namesDirectoryOffsetInBytes);
				} else {
					namesDirectoryOffsetInBytes = header.namesDirectoryOffsetInBytes;
				}

				// Load the names directory offset.
				if(namesDirectoryOffsetInBytes + sizeof(Directory) > sizeOf(file)) {
					Exception::raise("invalid .dat header (directory offset out of range)");
				}

			}

			// The header points to the names directory.
			out << "loading .dat directory\n";
			Number numberOfFiles;
			Size dataSizeInBytes;
			{
				auto const toDirectoryData = toFilesBeginning + namesDirectoryOffsetInBytes;
				auto const & directory = *reinterpret_cast<Directory const *>(toDirectoryData);

				UnsignedInt2B numberOfDirectoryNames;
				UnsignedInt2B numberOfFileExtensions;
				if(TFXVersion::ef2000v2 == myTFXVersion) {
					numberOfFiles			= EF2000v2::DAT::deobfuscated(directory.numberOfFiles);
					numberOfDirectoryNames	= EF2000v2::DAT::deobfuscated(directory.numberOfDirectoryNames);
					numberOfFileExtensions	= EF2000v2::DAT::deobfuscated(directory.numberOfFileExtensions);
					dataSizeInBytes			= EF2000v2::DAT::deobfuscated(directory.dataSizeInBytes);
				} else {
					numberOfFiles			= directory.numberOfFiles;
					numberOfDirectoryNames	= directory.numberOfDirectoryNames;
					numberOfFileExtensions	= directory.numberOfFileExtensions;
					dataSizeInBytes			= directory.dataSizeInBytes;
				}

				if(maximalNumberOfFiles < numberOfFiles) {
					Exception::raise("invalid .dat directory (too many files)");
				}
				if(maximalNumberOfDirectories < numberOfDirectoryNames) {
					Exception::raise("invalid .dat directory (too many directory names)");
				}
				if(maximalNumberOfFileExtensions < numberOfFileExtensions) {
					Exception::raise("invalid .dat directory (too many file extensions)");
				}
				if(namesDirectoryOffsetInBytes + sizeof(Directory) + dataSizeInBytes + numberOfFiles * sizeof(FileEntry) > sizeOf(file)) {
					Exception::raise("invalid .dat directory (file index out of range)");
				}

				// Read all directory names. These are written one after another. First, there is one byte with the name's
				//	length; then, its characters follow.
				ASCIICharacter const * toCurrentCharacter = reinterpret_cast<ASCIICharacter const *>(toDirectoryData + sizeof(Directory));
				out << "loading " << numberOfDirectoryNames << " directory names\n";
				{
					auto const	lastDirectoryNamesLength = capacityOf(*myDirectoryNames); // to assert descending order
					auto		toName = toBeginningOf(myDirectoryNames);
					auto const	toEndOfDirectoryNames = toBeginningOf(myDirectoryNames) + numberOfDirectoryNames;
					for(; toName < toEndOfDirectoryNames; ++toName) {

						// Read the name's length.
						Number const length = Number(*toCurrentCharacter);
						if(lastDirectoryNamesLength < length || 0 == length) {
							Exception::raise("invalid .dat directory (directory name too long or not sorted)");
						}
						++toCurrentCharacter; // skip the length byte
						// Read the name.
						auto		toCurrentNameCharacter	= toBeginningOf(*toName);
						auto const	toEndOfName				= toBeginningOf(*toName) + length;
						auto const	toEndOfNamesCapacity	= toEndOf(*toName);
						if(TFXVersion::ef2000v2 == myTFXVersion) {
							do {
								(*toCurrentNameCharacter) = EF2000v2::DAT::deobfuscated(*toCurrentCharacter);
								++toCurrentNameCharacter;
								++toCurrentCharacter;
							} while(toCurrentNameCharacter < toEndOfName);
						} else {
							do {
								(*toCurrentNameCharacter) = *toCurrentCharacter;
								++toCurrentNameCharacter;
								++toCurrentCharacter;
							} while(toCurrentNameCharacter < toEndOfName);
						}
						// Zero the remaining characters of the name.
						do {
							(*toCurrentNameCharacter) = '\0';
							++toCurrentNameCharacter;
						} while(toCurrentNameCharacter < toEndOfNamesCapacity);

					} // for each directory name

					// Zero the remaining directory names.
					Memory::zero(range(toName, toEndOf(myDirectoryNames)));
				} {
					out << "loading " << numberOfFileExtensions << " file extensions\n";

					// Read all file extensions. These are written in the same way as the directory names.
					auto const	lastFileExtensionsLength	= capacityOf(*myFileExtensions);
					auto		toExtension					= toBeginningOf(myFileExtensions);
					auto const	toEndOfFileExtensions		= toBeginningOf(myFileExtensions) + numberOfFileExtensions;
					for(; toExtension < toEndOfFileExtensions; ++toExtension) {

						// Read the file extension's length.
						Number const length = Number(*toCurrentCharacter);
						if(lastFileExtensionsLength < length || 0 == length) {
							Exception::raise("invalid .dat directory (file extension too long or not sorted)");
						}
						++toCurrentCharacter; // skip the length byte
						// Read the extension.
						auto		toCurrentExtensionCharacter = toBeginningOf(*toExtension);
						auto const	toEndOfExtension			= toBeginningOf(*toExtension) + length;
						auto const	toEndOfExtensionsCapacity	= toEndOf(*toExtension);
						if(TFXVersion::ef2000v2 == myTFXVersion) {
							do {
								(*toCurrentExtensionCharacter) = EF2000v2::DAT::deobfuscated(*toCurrentCharacter);
								++toCurrentExtensionCharacter;
								++toCurrentCharacter;
							} while(toCurrentExtensionCharacter < toEndOfExtension);
						} else {
							do {
								(*toCurrentExtensionCharacter) = *toCurrentCharacter;
								++toCurrentExtensionCharacter;
								++toCurrentCharacter;
							} while(toCurrentExtensionCharacter < toEndOfExtension);
						}
						// Zero the remaining characters of the extension.
						do {
							(*toCurrentExtensionCharacter) = '\0';
							++toCurrentExtensionCharacter;
						} while(toCurrentExtensionCharacter < toEndOfExtensionsCapacity);

					} // for each file extension

					// Zero the remaining file extensions.
					Memory::zero(range(toExtension, toEndOf(myFileExtensions)));
				}
			}

			// The names directory is followed by the file list.
			out << "extracting " << numberOfFiles << " files\n";
			{
				// Load (and possibly decompress) each entry.
				auto		toEntry		 = reinterpret_cast<FileEntry const *>(toFilesBeginning + namesDirectoryOffsetInBytes + sizeof(Directory) + dataSizeInBytes);
				Hash		lastHash	 = 0x80000000; // to assert descending order
				auto		toHash		 = toBeginningOf(myFileHashes);
				auto		toFile		 = toBeginningOf(myFiles);
				auto const	toEndOfFiles = toBeginningOf(myFiles) + numberOfFiles;
				for(; toFile < toEndOfFiles; ++toFile, ++toHash, ++toEntry) {

					auto const hash			 = toEntry->hash;
					auto const offsetInBytes = toEntry->offsetInBytes;
					auto const sizeInBytes	 = toEntry->sizeInBytes;

					if(lastHash > hash) {
						Exception::raise("invalid .dat file entry (hash not sorted)");
					}
					if(namesDirectoryOffsetInBytes < offsetInBytes + sizeInBytes) {
						Exception::raise("invalid .dat file entry (offset out of range)");
					}

					(*toHash) = lastHash = hash;
					auto const rawData = range(toFilesBeginning + offsetInBytes, sizeInBytes);

					// If the file is RA-compressed, extract its data to a newly allocated block of memory.
					Number const fileIndex = toFile - toBeginningOf(myFiles);
					if(sizeof(RA::Header) < sizeInBytes && 'R' == rawData.toBeginning[0] && 'A' == rawData.toBeginning[1]) {

						auto const & RAHeader = *reinterpret_cast<RA::Header const *>(rawData.toBeginning);
						if(512u != RAHeader.versionAlways512) {
							out << "attention: potentially invalid RA block\n";
						}
						auto const data = Memory::reserveRange<Byte>(RAHeader.decompressedSizeInBytes);
						RA::decompress(data, rawData);
						(*toFile) = data;
						myFileOwned[fileIndex] = true;

					} else { // Otherwise, use the mapped memory directly.

						(*toFile) = rawData;
						myFileOwned[fileIndex] = false;

					}
				} // for each file entry
				myNumberOfFiles = numberOfFiles;

				// Zero the remaining file entries.
				Memory::zero(range(toHash, toEndOf(myFileHashes)));
				Memory::zero(range(toFile, toEndOf(myFiles)));
				for(Number i = numberOfFiles; i < maximalNumberOfFiles; ++i) {
					myFileOwned[i] = false;
				}
			}

			out << ".dat loaded successfully\n"
				   "\n";
		}

		// Returns the TFX version, determined by the virtual file system.
		TFXVersion DATFile::tfxVersion() const {
			return myTFXVersion;
		}

		// Returns the file of the given name. If the file cannot be found, an exception is thrown.
		// (complexity: logarithmic in number of files)
		Range<Byte const> const DATFile::operator [] (
			Range<ASCIICharacter const> const & name
		) const {
			auto const path = pathFromString(name);
			// Original / Super EF2000 (DOS) use the SEF2000 hash; ADF/TAW/EF2000v2 use the seeded TAW hash.
			DAT::Hash requestedHash;
			if(TFXVersion::ef2000 == myTFXVersion) {
				// ADF::Path and EF2000::Path share the same layout (length + ≤15 data bytes).
				EF2000::DAT::Path efPath = {};
				efPath.length = path.length;
				for(Number i = 0; i < path.length && i < 15u; ++i) {
					efPath.data[i] = path.data[i];
				}
				requestedHash = SEF2000::DAT::computeHashOf(efPath);
			} else {
				requestedHash = DAT::computeHashOf(path, myHashSeed);
			}

			// Perform a binary search for the hash in the array. This will, however, also return the suggested insertion
			//	position even if the hash does not yet exist.
			auto const toFirstHash = toBeginningOf(myFileHashes);
			auto const toEndOfHashes = toBeginningOf(myFileHashes) + myNumberOfFiles;
			auto const toAssumedPosition = Algorithms::binaryFind(toFirstHash, requestedHash, toEndOfHashes);
			if(toAssumedPosition >= toEndOfHashes || *toAssumedPosition != requestedHash) {
				throw Exception(); // file not found
			}

			// Look up the actual file data at the same index.
			Number const filesIndex = toAssumedPosition - toFirstHash;
			assert(".dat entry uninitialized?!", nullptr != myFiles[filesIndex].toBeginning);
			return myFiles[filesIndex];
		}

		// Destructor. Releases all files from the .dat file.
		DATFile::~DATFile() NOEXCEPT {

			for(Number i = 0; i < myNumberOfFiles; ++i) {
				if(myFileOwned[i] && nullptr != myFiles[i].toBeginning) {
					Memory::release(const_cast<Byte *>(myFiles[i].toBeginning));
					myFiles[i] = Range<Byte const>{};
					myFileOwned[i] = false;
				}
			}

		}

		// Interprets the given string as a directory name. The string must end after the last backslash; e.g.:
		//		french\supergui\foo.pcx
		//		^begin			^end
		UnsignedInt1B DATFile::findDirectoryID(
			Range<ASCIICharacter const> const & string
		) const {
			// Since the names are stored in descending order by their length, and any remaining space is filled with zeroes,
			//	the position can be found quite quickly: Find the string length n; then iterate through the strings until the
			//	n'th character is zero. This skips all candidates which would be too long.
			Number const length = lengthOf(string);
			if(capacityOf(*myDirectoryNames) > length) { // don't even try with too long names
				for(Number currentValue = 0u; currentValue < capacityOf(myDirectoryNames); ++currentValue) {
					if('\0' != myDirectoryNames[currentValue][length]) {
						continue;
					}
					if(Memory::equals(myDirectoryNames[currentValue], toBeginningOf(string), length * sizeof(ASCIICharacter))) {
						// The correct index has been found. EF2000 and TAW add 0x30 (which corresponds to '0' in ASCII) to that
						//	value�� probably to make the value more suitable for hashing or for debugging. Although this implies
						//	there might be no more than 225 directories possible, we will not exclude the case of overruns here.
						return UnsignedInt1B(('0' + currentValue) & 0xFF);
					}
				}
			}
			Exception::raise("unrecognized .dat directory");
		}

		// Interprets the given string as a file extension. The string must begin at the dot; e.g.:
		//		french\supergui\foo.pcx
		//					  begin^   ^end
		UnsignedInt1B DATFile::findExtensionID(
			Range<ASCIICharacter const> const & string
		) const {
			// Pretty much the same as "findDirectoryID()".
			Number const length = lengthOf(string);
			if(capacityOf(*myFileExtensions) > length) { // don't even try with too long names
				for(Number currentValue = 0u; currentValue < capacityOf(myFileExtensions); ++currentValue) {
					if('\0' != myFileExtensions[currentValue][length]) {
						continue;
					}
					if(Memory::equals(myFileExtensions[currentValue], toBeginningOf(string), length * sizeof(ASCIICharacter))) {
						return UnsignedInt1B(('A' + currentValue) & 0xFF); // add 0x41
					}
				}
			}
			Exception::raise("unrecognized .dat file extension");
		}

		// Computes a TAW path from the given ASCII string. It can then be used as input of the hash function.
		DAT::Path const DATFile::pathFromString(
			Range<ASCIICharacter const> const & string
		) const {
			DAT::Path result = { }; // zero initialization

			auto const pathsLength = lengthOf(string);
			if(DAT::Path::maximalASCIILength < pathsLength) {
				Exception::raise("cannot create .dat path from string (too long)");
			}

			// The string must be converted to lower case characters. At the same time, the position of
			//		��the file name; i.e. one behind the last backslash in the string
			//		��the file extension; at the last dot in the string
			//	can be extracted.
			ASCIICharacter lowerCasePath[DAT::Path::maximalASCIILength];
			auto toFilenamesBeginning	= toBeginningOf(lowerCasePath);
			auto toExtensionsBeginning	= toBeginningOf(lowerCasePath);
			for(Number index = 0u; index < pathsLength; ++index) {
				lowerCasePath[index] = Text::lowerCase(string[index]);
				if('\\' == lowerCasePath[index]) {
					toFilenamesBeginning = toBeginningOf(lowerCasePath) + index + 1u; // begins after the backslash
					toExtensionsBeginning = toFilenamesBeginning; // ignore dots in directory names
				} else if('.' == lowerCasePath[index]) {
					toExtensionsBeginning = toBeginningOf(lowerCasePath) + index;
				}
			}

			auto const hasDirectory = toFilenamesBeginning > toBeginningOf(lowerCasePath);
			auto const toDirectorysBeginning = toBeginningOf(lowerCasePath);
			auto const toDirectorysEnd = hasDirectory ? toFilenamesBeginning : toBeginningOf(lowerCasePath);

			auto const hasExtension = toExtensionsBeginning > toFilenamesBeginning;
			auto const toFilenamesEnd = hasExtension ? toExtensionsBeginning : toBeginningOf(lowerCasePath) + pathsLength;
			auto const toExtensionsEnd = hasExtension ? toBeginningOf(lowerCasePath) + pathsLength : toFilenamesBeginning;

			if(hasDirectory) {
				result.data[result.length] = findDirectoryID(range(toDirectorysBeginning, toDirectorysEnd));
				++result.length;
			}

			// Up to 15 subsequent bytes: the lower-case filename.
			Number const filenamesLength = (toFilenamesEnd - toFilenamesBeginning);
			Number const allowedLength = minimumOf(filenamesLength, Number(15 - result.length));
			for(Number index = 0u; index < allowedLength; ++index) {
				assert("expected lower case filename", false == isWithin('A', toFilenamesBeginning[index], 'Z'));
				result.data[result.length] = UnsignedInt1B(toFilenamesBeginning[index]);
				++result.length;
			}

			// EF2000's original algorithm clamps the path to 15 bytes; the extension is abandoned if the filename exceeded the
			//	14th byte.
			if(hasExtension && 15u > result.length) {
				result.data[result.length] = findExtensionID(range(toExtensionsBeginning, toExtensionsEnd));
				++result.length;
			}

			return result;
		}


		DAT::Hash DATFile::hashAt(Number const index) const {
			assert("file index out of range", index < myNumberOfFiles);
			return myFileHashes[index];
		}

		Range<Byte const> const DATFile::fileAt(Number const index) const {
			assert("file index out of range", index < myNumberOfFiles);
			return myFiles[index];
		}

		Number DATFile::numberOfDirectoryNames() const {
			Number n = 0;
			for (; n < maximalNumberOfDirectories; ++n) {
				if ('\0' == myDirectoryNames[n][0]) break;
			}
			return n;
		}

		ASCIICharacter const * DATFile::directoryNameAt(Number const index) const {
			assert("directory index out of range", index < maximalNumberOfDirectories);
			return myDirectoryNames[index];
		}

		Number DATFile::numberOfFileExtensions() const {
			Number n = 0;
			for (; n < maximalNumberOfFileExtensions; ++n) {
				if ('\0' == myFileExtensions[n][0]) break;
			}
			return n;
		}

		ASCIICharacter const * DATFile::fileExtensionAt(Number const index) const {
			assert("extension index out of range", index < maximalNumberOfFileExtensions);
			return myFileExtensions[index];
		}


	} // namespace TAW


} // namespace libTFX
