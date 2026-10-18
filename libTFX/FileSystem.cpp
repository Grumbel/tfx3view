#include "../framework/Text.hpp"

#include "../framework/output streams.hpp" // 'out' and 'errors'
#include "../framework/platform.hpp"

#include "libTFX.hpp"
#include "FileSystem.hpp"

#include "EF2000 DAT.hpp"
#include "SEF2000 DAT.hpp"
#include "EF2000v2 DAT.hpp"
#include "ADF DAT.hpp"
#include "TAW DAT.hpp"



namespace libTFX {


	namespace {

		TFXMajorVersion majorVersionFrom(
			TFXVersion const version
		) {
			assert("invalid parameter", TFXVersion::_number > version);

			if(TFXVersion::adf <= version) {
				return TFXMajorVersion::tfx3;
			} else if(TFXVersion::ef2000 <= version) {
				// ef2000, sef2000, ef2000v2 all share TFX2 paths (3\\init3d.txt)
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
		// Optional patch archive — only try if present (avoids noisy open errors).
		if(Platform::isFileExistent(N("did1st.dat"))) {
			try {
				myToPatchArchiveOrNull = new TAW::DATFile(N("did1st.dat"));
				out << "using patch archive did1st.dat\n";
			} catch(...) {
				out << "warning: did1st.dat present but could not be loaded; ignoring patches\n";
				myToPatchArchiveOrNull = nullptr;
			}
		}

		if(Platform::isFileExistent(N("did.dat"))) {
			try {
				auto const toNewArchive = new TAW::DATFile(N("did.dat"));
				myVersion = toNewArchive->tfxVersion();
				myMajorVersion = majorVersionFrom(myVersion);
				myToArchiveOrNull = toNewArchive;
				out << "using archive did.dat\n";
				return;
			} catch(...) {
				out << "warning: did.dat present but could not be loaded; falling back to extracted files\n";
			}
		} else {
			out << "did.dat not found in current directory; looking for extracted game files\n";
		}

		// Usually, the .dat file stores the TFX version, too, which is crucial for decisions like what palettes to load. If the
		//	.dat could not be loaded or is not desired to be loaded, we must use our own heuristics to identify the version.

		// "lev/norway.asc" exists in TFX2, only.
		if(Platform::isFileExistent(N("lev/norway.asc"))) {
			myVersion = TFXVersion::ef2000;
			myMajorVersion = TFXMajorVersion::tfx2;
			out << "detected EF2000-style tree (lev/norway.asc)\n";
		}

		// "lev/redsea.asc" exists in TFX3 only.
		// TODO: Differentiate between ADF and TAW without 'did1st.dat'.
		else if(Platform::isFileExistent(N("lev/redsea.asc"))) {

			// 'did1st.dat' exists in ADF only.
			if(nullptr != myToPatchArchiveOrNull) {
				myVersion = TFXVersion::adf;
				out << "detected F-22 ADF-style tree (lev/redsea.asc + did1st.dat)\n";
			} else {
				myVersion = TFXVersion::taw;
				out << "detected F-22 TAW-style tree (lev/redsea.asc)\n";
			}
			myMajorVersion = TFXMajorVersion::tfx3;

		}
		// Extracted shapes alone: allow opening .3 if 3/ exists (still need INI tables for textures).
		else if(Platform::isFileExistent(N("3/init3d.txt"))) {
			myVersion = TFXVersion::ef2000;
			myMajorVersion = TFXMajorVersion::tfx2;
			out << "detected EF2000 extracted shapes (3/init3d.txt)\n";
		}
		else if(Platform::isFileExistent(N("3/red1200.ini"))) {
			myVersion = TFXVersion::taw;
			myMajorVersion = TFXMajorVersion::tfx3;
			out << "detected TAW extracted shapes (3/red1200.ini)\n";
		}
		else {
			myVersion = TFXVersion::tfx;
			myMajorVersion = TFXMajorVersion::tfx1;
			out << "warning: could not detect game version — no did.dat, lev/, or 3/*.ini in the current directory\n"
			       "         run 3view from the game PROGRAM directory, or extract data with tfxdat first\n";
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
				for (; i < lengthOf(filesPath); ++i) {
					NativeCodeUnit c = static_cast<NativeCodeUnit>(filesPath.toBeginning[i]);
					if (c == '\\') c = '/';
					filesPathNative[i] = c;
				}
				filesPathNative[i] = N('\0');
			}
#endif

			try {
				// TODO: memory leak; think about management
				auto toFile = new Platform::ReadablyMappedFile(filesPathNative);
				return toFile->range();
			} catch(...) {
				out << "file not found in archive or on disk: ";
				out.append(filesPath);
				out << "\n";
				throw;
			}
		}
	}


} // namespace libTFX
