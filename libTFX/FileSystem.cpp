#include "../framework/Text.hpp"

#include "../framework/output streams.hpp" // 'out' and 'errors'
#if defined(COMPILED_FOR_WINDOWS)
#	include "../framework/Windows.hpp"
#	define PLATFORM_isFileExistent PLATFORM_isFileExistent
#	define PLATFORM_ReadablyMappedFile PLATFORM_ReadablyMappedFile
#elif defined(COMPILED_FOR_LINUX)
#	include "../framework/posix/MappedFile.hpp"
#	define PLATFORM_isFileExistent POSIX::isFileExistent
#	define PLATFORM_ReadablyMappedFile POSIX::ReadablyMappedFile
#else
#	error unsupported platform for FileSystem
#endif

#include "libTFX.hpp"
#include "FileSystem.hpp"

#include "EF2000 DAT.hpp"
#include "SEF2000 DAT.hpp"
#include "EF2000v2 DAT.hpp"
#include "ADF DAT.hpp"
#include "TAW DAT.hpp"



namespace libTFX {


	namespace {

		TFXMajorVersion const majorVersionFrom(
			TFXVersion const version
		) {
			assert("invalid parameter", TFXVersion::_number > version);

			if(TFXVersion::adf <= version) {
				return TFXMajorVersion::tfx3;
			} else if(TFXVersion::sef2000 <= version) {
				return TFXMajorVersion::tfx2;
			} else {
				return TFXMajorVersion::tfx1;
			}
		}

	} // namespace


	// Constructor. Tries to load 'did.dat'.
	FileSystem::FileSystem()
		: myToPatchArchiveOrNull(nullptr)
		, myToArchiveOrNull(nullptr)
	{
		try {
			auto const toNewPatchArchive = new TAW::DATFile(N("did1st.dat"));
			myToPatchArchiveOrNull = toNewPatchArchive;
		} catch(...) {
			out << "did1st.dat not opened; no patches will be considered\n";
		}

		try {
			auto const toNewArchive = new TAW::DATFile(N("did.dat"));
			myVersion = toNewArchive->tfxVersion();
			myMajorVersion = majorVersionFrom(myVersion);
			myToArchiveOrNull = toNewArchive;
			return;
		} catch(...) {
			out << "did.dat not opened; loading extracted files\n";
		}

		// Usually, the .dat file stores the TFX version, too, which is crucial for decisions like what palettes to load. If the
		//	.dat could not be loaded or is not desired to be loaded, we must use our own heuristics to identify the version.

		// "lev\norway.asc" exists in TFX2, only.
		if(PLATFORM_isFileExistent(UTF16("lev\\norway.asc"))) {
			myVersion = TFXVersion::ef2000;
			myMajorVersion = TFXMajorVersion::tfx2;
		}

		// "lev\redsea.asc" exists in TFX3 only.
		// TODO: Differentiate between ADF and TAW without 'did1st.dat'.
		else if(PLATFORM_isFileExistent(UTF16("lev\\redsea.asc"))) {

			// 'did1st.dat' exists in ADF only.
			if(nullptr != myToPatchArchiveOrNull) {
				myVersion = TFXVersion::adf;
			} else {
				myVersion = TFXVersion::taw;
			}
			myMajorVersion = TFXMajorVersion::tfx3;

		}

		else {
			myVersion = TFXVersion::tfx;
			myMajorVersion = TFXMajorVersion::tfx1;
		}
	}

	// Returns the TFX version, determined by the virtual file system.
	TFXVersion FileSystem::tfxVersion() const {
		return myVersion;
	}

	// Returns the major version of the given TFX version:
	//		��1 for TFX and Inferno;
	//		��2 for any EF2000 version; and
	//		��3 for ADF / TAW.
	// Most branches in the program (e.g. file paths, color palette indices) differ for major versions only. Offering this
	//	method simplifies these branches greatly.
	TFXMajorVersion FileSystem::tfxMajorVersion() const {
		return myMajorVersion;
	}

	// Returns the file at the given path.
	Range<Byte const> const FileSystem::operator [] (
		ASCIICharacter const * const toZeroTerminatedPath
	) const {
		return operator [] (Text::range(toZeroTerminatedPath));
	}
	Range<Byte const> const FileSystem::operator [] (
		Range<ASCIICharacter const> const & filesPath
	) const {

		// Try to find the file in 'did1st.dat', if it has been loaded.
		if(nullptr != myToPatchArchiveOrNull) {
			try {
				return (*myToPatchArchiveOrNull)[filesPath];
			} catch(...) {
				// Only few files are present in the archive, so there's no need to warn.
			}
		}

		// Try to finde the file in 'did.dat', if it has been loaded.
		if(nullptr != myToArchiveOrNull) {
			try {
				return (*myToArchiveOrNull)[filesPath];
			} catch(...) {
				// If playing with extracted did.dat (e.g. with TAW 2.0), not a single file will be found in the archive. Any
				//	here flooded the output window.
			}
		}

		// Try to find the extracted file.
		{
			if(TAW::DAT::Path::maximalASCIILength < lengthOf(filesPath)) {
				Exception::raise("invalid file path (too long)");
			}

			NativeCodeUnit filesPathNative[TAW::DAT::Path::maximalASCIILength + 1u];
#if defined(COMPILED_FOR_WINDOWS)
			Text::toUTF16(filesPath, range(filesPathNative));
			filesPathNative[lengthOf(filesPath)] = N('\0');
#else
			{
				Number i = 0;
				for (; i < lengthOf(filesPath); ++i)
					filesPathNative[i] = static_cast<NativeCodeUnit>(filesPath.toBeginning[i]);
				filesPathNative[i] = N('\0');
			}
#endif

			try {
				// TODO: memory leak; think about management
				auto toFile = new PLATFORM_ReadablyMappedFile(filesPathNative);
				return toFile->range();
			} catch(...) {
				out << "file " << filesPath << " not found\n";
				throw;
			}
		}
	}


} // namespace libTFX
