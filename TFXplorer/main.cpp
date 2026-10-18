#include "../framework/framework.hpp"
#include "../framework/Windows StandardOutputStream.hpp"
#include "../framework/RangeWithCapacity.hpp"	// the rasterizer's job queue
#include "../framework/Graphics.hpp"			// color space conversion in the rasterizer
#include "../framework/Windows.hpp"				// for the Window the rasterizer uses
#include "../framework/D3D9.hpp"				// rasterizer objects

#include "../libTFX/libTFX.hpp"
#include "../libTFX/FileSystem.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"

#include "../libTFX/ADF Shape.hpp"
#include "../libTFX/ShapeList.hpp"
#include "../libTFX/ADF ASC.hpp"
#include "../libTFX/ADF SupershapeList.hpp"
#include "../libTFX/EF2000 SupershapeList.hpp"
#include "../libTFX/ADF World.hpp"
#include "../libTFX/EF2000 World.hpp"
#include "../libTFX/ADF TargetList.hpp"
#include "../libTFX/EF2000 TargetList.hpp"
#include "../libTFX/ADF Borders.hpp"

#include "../3View/ThreeView D3D9Rasterizer.hpp"		// 'myRasterizer'

#include "../framework/WinAPI RawInput.hpp"				// for 'WinAPI::RawInput::Map'

#include "../framework/Windows WindowWithContext.hpp"	// base class

#include "TFXplorer.hpp"
#include "TFX2Session.hpp"
#include "TFX3Session.hpp"



Windows::StandardOutputStream stdOut(false); // 'GetStdHandle()' resides in 'Kernel32.dll', safe for DLL initialization
Windows::StandardOutputStream stdErr(true);
ASCIIStreamWriter out(stdOut);
ASCIIStreamWriter errors(stdErr);

Windows::RawInput::HIDs theHIDs;


// Compilation date and time as a zero-terminated ASCII string in the format "YYYY-MM-DD hh:mm" (Seconds are useless because
//	there will not be any deployments within the same minute).
extern ASCIICharacter const buildDateAndTime[];


SignedInt main() {

	WinAPI::ConsoleCoordinate newSize = { 128, 512 };
	Windows::resizeConsole(Windows::getStdout(), newSize);

	// Initialize COM manually (XAudio 2 requires this) and apply some custom settings (e.g. disabling exception wrappers).
	COM::Client COMClient(
		COM::InitializationFlags::multithreaded  // we are aware of multi-threading and synchronize calls ourselves
	  | COM::InitializationFlags::disableOLE1DDE // DDE is so old it isn't even available at Windows Vista or later
	);

	try {

		out << "TFXplorer\n"
			"by Pjotr Krycztij "<< buildDateAndTime << "\n"
			"\n"
			"special thanks to:\n"
			"    mikew\n"
			"    DrKevDog\n"
			"    Home Fries\n"
			"    Wombat1940\n"
			"\n"
			"thanks to\n"
			"    Benjamin Haisch (RA decompression code)\n"
			"    ... and the COMBATSIM.COM community\n"
			"\n";

		libTFX::FileSystem files;
		if(libTFX::TFXMajorVersion::tfx3 == files.tfxMajorVersion()) {

			TFXplorer::TFX3Session session(files);

			out << "\n\n";

			session.run();

#			if defined _DEBUG // final code won't reach shutdown
				return 0;
#			endif

		} else if(libTFX::TFXMajorVersion::tfx2 == files.tfxMajorVersion()) {

			TFXplorer::TFX2Session session(files);

			out << "\n\n";

			session.run();

#			if defined _DEBUG // final code won't reach shutdown
				return 0;
#			endif

		} else {
			errors << "unknown TFX version; don't know what to explore\n";
			Windows::waitForStdIn();
			return 0xBAD1BAD1;
		}

	} catch(...) {
		errors << "\nThe program crashed. Check the above output for information on the error; then press any key to quit\n";
		Windows::waitForStdIn();
		return 0xDEADBABE;
	}
}
