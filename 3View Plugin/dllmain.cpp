#include "../framework/framework.hpp"

#include "../framework/WinAPI.hpp"

#include "../framework/Windows.hpp"		// for the Window the rasterizer uses
#include "../framework/Graphics.hpp"	// color space conversion in the rasterizer
#include "../framework/D3D9.hpp"		// rasterizer objects

#include "../libTFX/libTFX.hpp"
#include "../libTFX/FileSystem.hpp"
#include "../libTFX/COL.hpp"
#include "../libTFX/ADF RAW.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "../libTFX/ADF Shape.hpp"
#include "../libTFX/ShapeList.hpp"

#include "../libTFX/ADF Supershape.hpp"

#include "../3View/ThreeView D3D9Rasterizer.hpp"

#include "../framework/Windows WindowWithContext.hpp"

#include "../3View/ThreeView Session.hpp"

#include "../3View/ThreeView ShapeSession.hpp"

#include "../3View/ThreeView SupershapeSession.hpp"

#include "../framework/Windows StandardOutputStream.hpp"


Windows::StandardOutputStream stdOut(false); // 'GetStdHandle()' resides in 'Kernel32.dll', safe for DLL initialization
Windows::StandardOutputStream stdErr(true);
ASCIIStreamWriter out(stdOut);
ASCIIStreamWriter errors(stdErr);


extern "C" {

	// Opens a session for viewing the .3 file at the given, zero-terminated UTF16 path.
	__declspec(dllexport) void * open3Session(
		UTF16Unit const * toFilesZeroTerminatedPath
	) {
		Windows::ReadablyMappedFile file(toFilesZeroTerminatedPath);
		return reinterpret_cast<void *>(new ThreeView::ShapeSession(file.range()));
	}

	// Closes the given .3 file session.
	__declspec(dllexport) void close3Session(
		void * toSession
	) {
		delete reinterpret_cast<ThreeView::ShapeSession *>(toSession);
	}

	// Processes input to the given .3 file session. If mouse and input keyboard should be considered, the parameter should be
	//	non-zero.
	// If the input causes the session to quit, 0 is returned and the session is now invalid. Otherwise, a non-zero value is
	//	returned.
	__declspec(dllexport) UnsignedInt4B process3SessionInput(
		void *			toSession,
		UnsignedInt4B	//considerKeyboardAndMouse
	) {
		if(reinterpret_cast<ThreeView::ShapeSession *>(toSession)->processWindowAndUserInput()) {
			return 1u;
		} else {
			close3Session(toSession);
			return 0u;
		}
	}

	// Draws the given .3 file session to its window.
	__declspec(dllexport) void draw3Session(
		void * toSession
	) {
		return reinterpret_cast<ThreeView::ShapeSession *>(toSession)->draw();
	}

	// Sets the parameter of the given index ([0, 18]) with the given value (truncated to 2 bytes) for the shape in the given
	//	session. If the index is invalid, the program breaks into the debugger (or crashes if no debugger is attached).
	__declspec(dllexport) void set3Parameter(
		void *			toSession,
		UnsignedInt4B	index,
		UnsignedInt4B	value
	) {
		auto & parameters = reinterpret_cast<ThreeView::ShapeSession *>(toSession)->parameters;
		if(index >= capacityOf(parameters.parameters)) {
			INVOKE_DEBUGGER();
		} else {
			parameters.parameters[index] = UnsignedInt2B(value);
		}
		return;
	}

} // extern "C"


extern "C" {

	// Opens a session for viewing the .ssd file at the given, zero-terminated UTF16 path.
	__declspec(dllexport) void * openSSDSession(
		UTF16Unit const * toFilesZeroTerminatedPath
	) {
		Windows::ReadablyMappedFile file(toFilesZeroTerminatedPath);
		return reinterpret_cast<void *>(new ThreeView::SupershapeSession(file.range()));
	}

	// Closes the given .ssd file session.
	__declspec(dllexport) void closeSSDSession(
		void * toSession
	) {
		delete reinterpret_cast<ThreeView::SupershapeSession *>(toSession);
	}

	// Processes input to the given .ssd file session. If mouse and input keyboard should be considered, the parameter should be
	//	non-zero.
	// If the input causes the session to quit, 0 is returned and the session is now invalid. Otherwise, a non-zero value is
	//	returned.
	__declspec(dllexport) UnsignedInt4B processSSDSessionInput(
		void *			toSession,
		UnsignedInt4B	//considerKeyboardAndMouse
	) {
		if(reinterpret_cast<ThreeView::SupershapeSession *>(toSession)->processWindowAndUserInput()) {
			return 1u;
		} else {
			closeSSDSession(toSession);
			return 0u;
		}
	}

	// Draws the given .ssd file session to its window.
	__declspec(dllexport) void drawSSDSession(
		void * toSession
	) {
		return reinterpret_cast<ThreeView::SupershapeSession *>(toSession)->draw();
	}

	// Sets the parameter of the given index ([0, 18]) with the given value (truncated to 2 bytes) for all shapes in the
	//	supershape in the given session. If the index is invalid, the program breaks into the debugger (or crashes if no
	//	debugger is attached).
	__declspec(dllexport) void setSSDParameter(
		void *			toSession,
		UnsignedInt4B	index,
		UnsignedInt4B	value
	) {
		auto & parameters = reinterpret_cast<ThreeView::SupershapeSession *>(toSession)->parameters;
		if(index >= capacityOf(parameters.parameters)) {
			INVOKE_DEBUGGER();
		} else {
			parameters.parameters[index] = UnsignedInt2B(value);
		}
		return;
	}

} // extern "C"


SignedInt4B WINAPI_CALL DllMain(
	WinAPI::Handle	,//hModule,
	UnsignedInt4B	ul_reason_for_call,
    void *			//lpReserved
) {
	switch(ul_reason_for_call) {
		case 1: // DLL_PROCESS_ATTACH
		case 2: // DLL_THREAD_ATTACH
		case 3: // DLL_THREAD_DETACH
		case 0: // DLL_PROCESS_DETACH
			break;
		default:
			__assume(false);
	}

	return 1;
}
