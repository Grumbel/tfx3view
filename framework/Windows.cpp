#include "Windows.hpp"



// Some flags which are required for the functions we use here, but nowhere else.
namespace WinAPI {


	// 'ES_' constants
	enum ThreadExecutionStateFlags : UnsignedInt4B {
		requiresAwayMode	= 0x80000040, // 'ES_AWAYMODE_REQUIRED' | 'ES_CONTINUOUS'
		continuous			= 0x80000000, // 'ES_CONTINUOUS'
		requiresSystem		= 0x00000001, // 'ES_SYSTEM_REQUIRED'
		requiresDisplay		= 0x00000002  // 'ES_DISPLAY_REQUIRED'
	};

	// 'FILE_MAP_' constants
	namespace FileMapRights {
		UnsignedInt4B const copy	= 0x00000001; // 'FILE_MAP_COPY'
		UnsignedInt4B const write	= 0x00000002; // 'FILE_MAP_WRITE'
		UnsignedInt4B const read	= 0x00000004; // 'FILE_MAP_READ'
		UnsignedInt4B const all		= 0x000F001F; // 'FILE_MAP_ALL_ACCESS'
		UnsignedInt4B const execute	= 0x00000020; // 'FILE_MAP_EXECUTE'
	}

	// 'PM_' constants
	namespace PeekMessageFlags {
		UnsignedInt4B const noRemove = 0; // 'PM_NOREMOVE'
		UnsignedInt4B const remove	 = 1; // 'PM_REMOVE'
		UnsignedInt4B const noYield	 = 2; // 'PM_NOYIELD'
	}

	// 'FILE_FLAG_' constants
	namespace FileCreationFlags {
		UnsignedInt4B const writeThrough		= 0x80000000; // 'FILE_FLAG_WRITE_THROUGH'
		UnsignedInt4B const overlapped			= 0x40000000; // 'FILE_FLAG_OVERLAPPED'
		UnsignedInt4B const noBuffering			= 0x20000000; // 'FILE_FLAG_NO_BUFFERING'
		UnsignedInt4B const randomAccess		= 0x10000000; // 'FILE_FLAG_RANDOM_ACCESS'
		UnsignedInt4B const sequentialScan		= 0x08000000; // 'FILE_FLAG_SEQUENTIAL_SCAN'
		UnsignedInt4B const deleteOnClose		= 0x04000000; // 'FILE_FLAG_DELETE_ON_CLOSE'
		UnsignedInt4B const backupSemantics		= 0x02000000; // 'FILE_FLAG_BACKUP_SEMANTICS'
		UnsignedInt4B const POSIXSemantics		= 0x01000000; // 'FILE_FLAG_POSIX_SEMANTICS'
		UnsignedInt4B const openReparsePoint	= 0x00200000; // 'FILE_FLAG_OPEN_REPARSE_POINT'
		UnsignedInt4B const openNoRecall		= 0x00100000; // 'FILE_FLAG_OPEN_NO_RECALL'
		UnsignedInt4B const firstPipeInstance	= 0x00080000; // 'FILE_FLAG_FIRST_PIPE_INSTANCE'
	}

	// 'PAGE_' constants
	enum PageProtection : UnsignedInt4B {
		noAccess			= 0x0001, // 'PAGE_NOACCESS'
		readOnly			= 0x0002, // 'PAGE_READONLY'
		readWrite			= 0x0004, // 'PAGE_READWRITE'
		writeCopy			= 0x0008, // 'PAGE_WRITECOPY'
		execute_			= 0x0010, // 'PAGE_EXECUTE'
		executeRead			= 0x0020, // 'PAGE_EXECUTE_READ'
		executeReadWrite	= 0x0040, // 'PAGE_EXECUTE_READWRITE'
		executeWriteCopy	= 0x0080, // 'PAGE_EXECUTE_WRITECOPY'
		guard				= 0x0100, // 'PAGE_GUARD'
		noCache				= 0x0200, // 'PAGE_NOCACHE'
		writeCombine		= 0x0400  // 'PAGE_WRITECOMBINE'
	};


} // namespace WinAPI


extern "C" { // in "Kernel32.lib", always linked

	// System:

	SignedInt4B WINAPI_CALL QueryPerformanceFrequency(
		UnsignedInt8B * lpFrequency
	);

	// Processes:

	UTF16Unit const * WINAPI_CALL GetCommandLineW();

	WinAPI::Handle WINAPI_CALL GetCurrentProcess();

	SignedInt4B WINAPI_CALL SetCurrentDirectoryW(
		UTF16Unit const * lpPathName
	);

	WONT_RETURN WINAPI_CALL ExitProcess(
		UnsignedInt4B uExitCode
	);

	SignedInt4B WINAPI_CALL TerminateProcess(
		WinAPI::Handle	hProcess,
		UnsignedInt4B	uExitCode
	);

	// Threads:

	UnsignedInt4B WINAPI_CALL SetThreadExecutionState(
		UnsignedInt4B
	);

	// Files:

	WinAPI::Handle WINAPI_CALL GetStdHandle(
		UnsignedInt4B nStdHandle
	);

	SignedInt4B WINAPI_CALL GetFileSizeEx(
		WinAPI::Handle	hFile,
		SignedInt8B *	lpFileSize
	);

	UnsignedInt4B WINAPI_CALL GetFileAttributesW(
		UTF16Unit const * lpFileName
	);

	WinAPI::Handle WINAPI_CALL CreateFileW(
		UTF16Unit const *	lpFileName,
		UnsignedInt4B		dwDesiredAccess,
		UnsignedInt4B		dwShareMode,
		void *				lpSecurityAttributes, // TODO
		UnsignedInt4B		dwCreationDisposition,
		UnsignedInt4B		dwFlagsAndAttributes,
		WinAPI::Handle		hTemplateFile
	);

	UnsignedInt4B WINAPI_CALL ReadFile(
		WinAPI::Handle	hFile,
		void const *	lpBuffer,
		UnsignedInt4B	nNumberOfBytesToRead,
		UnsignedInt4B *	lpNumberOfBytesRead,
		void *			lpOverlapped // TODO
	);

	// Memory:

	WinAPI::Handle WINAPI_CALL GetProcessHeap();

	void * WINAPI_CALL HeapAlloc(
		WinAPI::Handle	hHeap,
		UnsignedInt4B	dwFlags,
		Size			dwBytes
	);

	void * WINAPI_CALL HeapReAlloc(
		WinAPI::Handle	hHeap,
		UnsignedInt4B	dwFlags,
		void *			lpMem,
		Size			dwBytes
	);

	SignedInt4B WINAPI_CALL HeapFree(
		WinAPI::Handle	hHeap,
		UnsignedInt4B	dwFlags,
		void *			lpMem
	);

	// Memory-Mapped Files:

	WinAPI::Handle WINAPI_CALL CreateFileMappingW(
		WinAPI::Handle		hFile,
		void *				lpFileMappingAttributes, // TODO
		UnsignedInt4B		flProtect,
		UnsignedInt4B		dwMaximumSizeHigh,
		UnsignedInt4B		dwMaximumSizeLow,
		UTF16Unit const *	lpName
	);

	void * WINAPI_CALL MapViewOfFile(
		WinAPI::Handle	hFileMappingObject,
		UnsignedInt4B	dwDesiredAccess,
		UnsignedInt4B	dwFileOffsetHigh,
		UnsignedInt4B	dwFileOffsetLow,
		Size			dwNumberOfBytesToMap
	);

	SignedInt4B WINAPI_CALL UnmapViewOfFile(
		void const * lpBaseAddress
	);

	// Console:

	SignedInt4B WINAPI_CALL SetConsoleScreenBufferSize(
		WinAPI::Handle				hConsoleOutput,
		WinAPI::ConsoleCoordinate	dwSize
	);

	// Time:

	SignedInt4B WINAPI_CALL QueryPerformanceCounter(
		UnsignedInt8B * lpPerformanceCount
	);

	SignedInt4B WINAPI_CALL CloseHandle(
		WinAPI::Handle hObject
	);

} // extern "C"


#pragma comment(lib, "User32.lib")
extern "C" {

	SignedInt4B WINAPI_CALL IsWindowVisible(
		WinAPI::WindowHandle hWnd
	);

	SignedInt4B WINAPI_CALL IsIconic(
		WinAPI::WindowHandle hWnd
	);

	SignedInt4B WINAPI_CALL IsZoomed(
		WinAPI::WindowHandle hWnd
	);

	WinAPI::WindowHandle WINAPI_CALL GetActiveWindow();

	SignedInt4B WINAPI_CALL GetClientRect(
		WinAPI::WindowHandle	hWnd,
		WinAPI::Rectangle *		lpRect
	);

#	if defined COMPILED_FOR_X86

		SignedAddress WINAPI_CALL SetWindowLongW(
			WinAPI::WindowHandle	hWnd,
			SignedInt4B				nIndex,
			SignedAddress			dwNewLong
		);

		SignedAddress WINAPI_CALL GetWindowLongW(
			WinAPI::WindowHandle	hWnd,
			SignedInt4B				nIndex
		);

#	elif defined COMPILED_FOR_X86_64

		SignedAddress WINAPI_CALL SetWindowLongPtrW(
			WinAPI::WindowHandle	hWnd,
			SignedInt4B				nIndex,
			SignedAddress			dwNewLong
		);

		SignedAddress WINAPI_CALL GetWindowLongPtrW(
			WinAPI::WindowHandle	hWnd,
			SignedInt4B				nIndex
		);

#	endif

	UnsignedInt4B WINAPI_CALL GetMessagePos();

	SignedInt2B WINAPI_CALL GetKeyState(
		SignedInt4B nVirtKey
	);

	SignedInt4B WINAPI_CALL ClientToScreen(
		WinAPI::WindowHandle,
		WinAPI::Point *
	);

	SignedInt4B WINAPI_CALL SetCursorPos(
		int X,
		int Y
	);

	SignedInt4B WINAPI_CALL SystemParametersInfoW(
		UnsignedInt4B	uiAction,
		UnsignedInt4B	uiParam,
		void *			pvParam,
		UnsignedInt4B	fWinIni
	);

	SignedInt4B WINAPI_CALL GetSystemMetrics(
		SignedInt4B nIndex
	);

	void WINAPI_CALL PostQuitMessage(
		SignedInt4B nExitCode
	);

} // extern "C"

#pragma comment(lib, "User32.lib")
extern "C" {

	SignedAddress WINAPI_CALL DefWindowProcW(
		WinAPI::WindowHandle	hWnd,
		WinAPI::MessageType		Msg,
		UnsignedAddress			wParam,
		SignedAddress			lParam
	);

	SignedInt4B WINAPI_CALL SetWindowTextW(
		WinAPI::WindowHandle	hWnd,
		UTF16Unit const *		lpString
	);

	SignedInt4B WINAPI_CALL DestroyWindow(
		WinAPI::WindowHandle hWnd
	);

	SignedInt4B WINAPI_CALL GetMessageW(
		WinAPI::Message *		lpMsg,
		WinAPI::WindowHandle	hWnd,
		UnsignedInt4B			wMsgFilterMin,
		UnsignedInt4B			wMsgFilterMax
	);

	SignedInt4B WINAPI_CALL PeekMessageW(
		WinAPI::Message *		lpMsg,
		WinAPI::WindowHandle	hWnd,
		UnsignedInt4B			wMsgFilterMin,
		UnsignedInt4B			wMsgFilterMax,
		UnsignedInt4B			wRemoveMsg
	);

	SignedAddress WINAPI_CALL DispatchMessageW(
		WinAPI::Message const * lpMsg
	);

	SignedInt4B WINAPI_CALL InvalidateRect(
		WinAPI::WindowHandle		hWnd,
		WinAPI::Rectangle const *	lpRect,
		SignedInt4B					bErase
	);

} // extern "C"


#pragma comment(lib, "Comdlg32.lib")
extern "C" {

	struct OPENFILENAME {
		UnsignedInt4B			lStructSize;
		WinAPI::WindowHandle	hwndOwner;
		WinAPI::ModuleHandle	hInstance;
		UTF16Unit const *		lpstrFilter;
		UTF16Unit *				lpstrCustomFilter;
		UnsignedInt4B			nMaxCustFilter;
		UnsignedInt4B			nFilterIndex;
		UTF16Unit *				lpstrFile;
		UnsignedInt4B			nMaxFile;
		UTF16Unit *				lpstrFileTitle;
		UnsignedInt4B			nMaxFileTitle;
		UTF16Unit const *		lpstrInitialDir;
		UTF16Unit const *		lpstrTitle;
		UnsignedInt4B			Flags;
		UnsignedInt2B			nFileOffset;
		UnsignedInt2B			nFileExtension;
		UTF16Unit const *		lpstrDefExt;
		UnsignedAddress			lCustData;
		void *					lpfnHook;
		UTF16Unit const *		lpTemplateName;
		void *					pvReserved;
		UnsignedInt4B			dwReserved;
		UnsignedInt4B			FlagsEx;
	};
	SignedInt4B WINAPI_CALL GetSaveFileNameW(
		OPENFILENAME * lpofn
	);

} // extern "C"


// Visual C++ intrinsic functions. On Clang and GCC, the '__builtin_' counterparts are used, so no declaration is required.
#if defined COMPILED_BY_VISUAL_CPP

	// Copied from <intrin.h>:
	extern "C" UnsignedInt8B __rdtsc();

#endif


namespace Windows {


	namespace {


		// Constant for the run-time of the process, so we can store it globally to save kernel calls in allocation routines.
		// The function resides in 'Kernel32.dll', so it's safe to be called even upon DLL initialization.
		auto const processHeapsHandle = GetProcessHeap();


	} // namespace


	// Reserves memory of the given size, in bytes. The content of the memory will be undefined. If no memory is available,
	//	'nullptr' is returned.
	void * tryToReserve(
		Size const size
	) {
		return HeapAlloc(processHeapsHandle, 0, size);
	}

	// Reallocates the given block of memory to the given size. The memory block must have been allocated previously. Any new
	//	content will be undefined. If no memory is available, the original address is untouched and 'nullptr' is returned.
	void * tryToReallocate(
		void * const	previousAddress,
		Size const		newSize
	) {
		return HeapReAlloc(processHeapsHandle, 0, previousAddress, newSize);
	}

	// Releases reserved memory at the given address.
	void release(
		void const * const address
	) {
		assert("Null pointers cannot be freed", nullptr != address);

		HeapFree(processHeapsHandle, 0, const_cast<void *>(address));

	}


	WindowDimensions const clientDimensionsOf(
		WinAPI::WindowHandle const window
	) {
		WindowDimensions result;

		WinAPI::Rectangle clientDimensions;
		GetClientRect(window, &clientDimensions);

		assert("GetClientRect() error", 0 == clientDimensions.top);
		assert("GetClientRect() error", 0 == clientDimensions.left);
		result.widthInPixels  = clientDimensions.right;
		result.heightInPixels = clientDimensions.bottom;

		return result;
	}

	bool operator != (
		WindowDimensions const & a,
		WindowDimensions const & b
	) {
		return a.widthInPixels != b.widthInPixels || a.heightInPixels != b.heightInPixels;
	}

	bool isVisible(
		WinAPI::WindowHandle const window
	) {
		return 0 != IsWindowVisible(window);
	}

	bool isMinimized(
		WinAPI::WindowHandle const window
	) {
		return 0 != IsIconic(window);
	}

	bool isMaximized(
		WinAPI::WindowHandle const window
	) {
		return 0 != IsZoomed(window);
	}

	bool isActive(
		WinAPI::WindowHandle const window
	) {
		return window == GetActiveWindow();
	}

	// Changes the window value of the 'GWLP_USERDATA' index. This function should be used only by the window class, see
	//	The Old New Thing — "The bonus window bytes at GWLP_USERDATA".
	void setUserDataOf(
		WinAPI::WindowHandle const	windowHandle,
		SignedAddress const			newValue
	) {
#		if defined COMPILED_FOR_X86
			SetWindowLongW(windowHandle, -21, newValue);
#		elif defined COMPILED_FOR_X86_64
			SetWindowLongPtrW(windowHandle, -21, newValue);
#		else
#			error TODO
#		endif
	}

	// Retrieves the window value of the 'GWLP_USERDATA' index. This function should be used only by the window class, see
	//	The Old New Thing — "The bonus window bytes at GWLP_USERDATA".
	SignedAddress getUserDataOf(
		WinAPI::WindowHandle const windowHandle
	) {
#		if defined COMPILED_FOR_X86
			return GetWindowLongW(windowHandle, -21);
#		elif defined COMPILED_FOR_X86_64
			return GetWindowLongPtrW(windowHandle, -21);
#		else
#			error TODO
#		endif
	}

	// Asks Windows to repaint the given window on the next occasion.
	void markClientAreaObsolete(
		WinAPI::WindowHandle const window
	) {
		InvalidateRect(window, nullptr, 1);
	}

	// Changes the given window's text. For ordinary windows, this is the title bar. For controls, this is the text.
	void setTextOf(
		WinAPI::WindowHandle const	windowHandle,
		UTF16Unit const * const		toNewZeroTerminatedText
	) {
		SetWindowTextW(windowHandle, toNewZeroTerminatedText);
	}

	// Destroys the given window.
	void destroy(
		WinAPI::WindowHandle const windowHandle
	) {
		DestroyWindow(windowHandle);
	}

	// Checks if messages for any windows are queued; processes them; and returns. If the application is asked to quit, 'false'
	//	is returned, and 'true' otherwise.
	// This function should be called even if an application creates only one window. See The Old New Thing — "The dangers of
	//	filtering window messages".
	bool pollForWindowUpdates() {

		// Use non-blocking calls to process all queued messages. Use the 'noYield' flag so Windows does not consider this
		//	thread idle, possibly messing up our precious timing.
		WinAPI::Message currentMessage;
		while(0 != PeekMessageW(&currentMessage, nullptr,
			0, 0,
			WinAPI::PeekMessageFlags::remove | WinAPI::PeekMessageFlags::noYield
		)) {

			if(WinAPI::MessageType::quitThread == currentMessage.message) {
				return false;
			}

			// No need to call 'TranslateMessage()' — we don't use keyboard accelerators anyway.
			DispatchMessageW(&currentMessage);
		}

		return true;
	}

	// Waits until a message for any window is queued; processes it; and returns. If the application is asked to quit, 'false'
	//	is returned, and 'true' otherwise.
	// This function should be called even if an application creates only one window. See The Old New Thing — "The dangers of
	//	filtering window messages".
	bool waitForWindowUpdates() {

		// Use a blocking call so the thread is only alerted on actual input. Consider that zero is returned if the quit
		//	message is retrieved.
		WinAPI::Message currentMessage;
		auto const messageState = GetMessageW(&currentMessage, nullptr, 0, 0);
		if(0 == messageState) {

			return false; // 'WinAPI::MessageType::quitThread' received

		} else if(-1 == messageState) {

			// This will never happen. See The Old New Thing — "When will GetMessage return -1?":
			//		"If your parameters are exactly
			//			• a valid pointer to a valid MSG structure,
			//			• a null window handle,
			//			• no starting message range filter,
			//			• no ending message range filter,
			//		 then Get­Message will not fail with -1."
			// So let's just pretend nothing happened, except when there's a programmer around.
#			if defined _DEBUG
				UNREACHABLE;
#			else
				return true; // proceed
#			endif

		} else {

			// No need to call 'TranslateMessage()' — we don't use keyboard accelerators anyway.
			DispatchMessageW(&currentMessage);
			return true; // proceed

		}
	}

	bool wasKeyPressedAtCurrentMessage(
		WinAPI::VirtualKeyCode const virtualKeyCode
	) {
		return 0 != (GetKeyState(virtualKeyCode) & 0x8000);
	}

	bool wasKeyToggledAtCurrentMessage(
		WinAPI::VirtualKeyCode const virtualKeyCode
	) {
		return 0 != (GetKeyState(virtualKeyCode) & 0x0001);
	}

	// Returns the position of the cursor at the current message, in pixels relative to the top-left corner of the primary
	//	screen.
	WinAPI::ScreenPosition const cursorPositionOnScreenAtCurrentMessage() {

		auto const packedPosition = GetMessagePos();
		WinAPI::ScreenPosition const result = {
			SignedInt2B(WinAPI::bytes0And1Of(packedPosition)),
			SignedInt2B(WinAPI::bytes2And3Of(packedPosition))
		};

		return result;
	}

	// Converts the given client-area coordinate to a screen coordinate.
	WinAPI::ScreenPosition const onScreen(
		WinAPI::WindowHandle const	window,
		WinAPI::Point				clientAreaCoordinate
	) {

		ClientToScreen(window, &clientAreaCoordinate);

		WinAPI::ScreenPosition const result = {
			SignedInt2B(clientAreaCoordinate.x),
			SignedInt2B(clientAreaCoordinate.y)
		};
		return result;
	}

	void cursorPositionOnScreenIs(
		WinAPI::ScreenPosition const & position
	) {
		SetCursorPos(position.x, position.y);
	}

	SignedAddress defaultWindowProcedure(
		WinAPI::WindowHandle	hWnd,
		WinAPI::MessageType		Msg,
		UnsignedAddress			wParam,
		SignedAddress			lParam
	) {
		return DefWindowProcW(hWnd, Msg, wParam, lParam);
	}

	// Asks the current thread's message loop to quit.
	void quitMessageLoop() {
		return PostQuitMessage(0);
	}

	UTF16Unit const * commandLine() {
		auto const result = GetCommandLineW();
		assert("Windows f***ed up", nullptr != result);
		return result;
	}

	void processWorkingDirectoryIs(
		UTF16Unit const * const toItsZeroTerminatedPath
	) {
		if(0 == SetCurrentDirectoryW(toItsZeroTerminatedPath)) {
			Exception::raise("could not set working directory");
		}
	}

	bool isFileExistent(
		UTF16Unit const * const toItsZeroTerminatedPath
	) {
		// 'PathFileExistsW()' would be the function to use here, but unfortunately, it's in Shlwapi.dll and I don't want to
		//	depend on 438 KiB of code just for a function which effectively redirects to 'GetFileAttributesW()'.
		return UnsignedInt4B(-1) != GetFileAttributesW(toItsZeroTerminatedPath);
	}

	UnsignedInt8B performanceCounterFrequency() {
		// The result of this function will be used in divisions, and if the frequency could not be determined for whatever
		//	reason, I don't want the program to crash due to division by zero.
		// (Note that 'QueryPerformanceFrequency()' is effectively fail-safe as long as the destination is aligned to 8 bytes.)
		UnsignedInt8B ticksPerSecond = 1u;

		auto const state = QueryPerformanceFrequency(&ticksPerSecond);
		assert("high-performance counter not available", 0 != state);

		return ticksPerSecond;
	}

	// Returns the current value of the high-performance counter.
	UnsignedInt8B performanceCounter() {

		// 'QueryPerformanceCounter()' is effectively fail-safe as long as the destination is aligned to 8 bytes.
		UnsignedInt8B result;

		auto const state = QueryPerformanceCounter(&result);
		assert("high-performance counter broken", 0 != state);

		return result;
	}

	// Returns the CPU's internal time stamp counter.
	UnsignedInt8B cpuCounter() {
#		if defined COMPILED_BY_VISUAL_CPP
			return __rdtsc();
#		elif defined COMPILED_BY_CLANG
			return __builtin_readcyclecounter();
#		else
#			error TODO
#		endif
	}


	namespace SystemMetrics {

		// "The minimum tracking width/height of a window, in pixels. The user cannot drag the window frame to a size smaller
		//	than these dimensions."
		UnsignedInt4B getMinimumBorderWidthInPixels() {
			return GetSystemMetrics(34); // 'SM_CXMINTRACK'
		}
		UnsignedInt4B getMinimumBorderHeightInPixels() {
			return GetSystemMetrics(35); // 'SM_CYMINTRACK'
		}

	} // namespace SystemMetrics


	// Returns a multiplier for the mouse speed (which can be customized through the mouse Control Panel application) at the
	//	current moment. The value is in the range of 1 (slowest) to 20 (fastest). In case of a failure, the default of 10 is
	//	returned.
	UnsignedInt4B tryToGetCurrentMouseSpeedMultiplier() {
		UnsignedInt4B result;

		// The value can be retrieved by 'SystemParametersInfo()' with the 'SPI_GETMOUSESPEED' (0x0070) parameter:
		//
		//		"an integer that receives a value which ranges between 1 (slowest) and 20 (fastest). A value of 10 is the
		//		 default. The value can be set by an end-user using the mouse control panel application"
		//
		if(0 == SystemParametersInfoW(0x0070, 0, &result, 0)) {
			return 10;
		}

		return result;
	}

	// Can advise the operating system not to enter standby mode.
	void setThreadExecutionState(
		bool const resetTimers,
		bool const requireSystem,
		bool const requireDisplay
	) {
		SetThreadExecutionState(
			(resetTimers ? WinAPI::ThreadExecutionStateFlags::continuous : 0u)
		  | (requireSystem ? WinAPI::ThreadExecutionStateFlags::requiresSystem : 0u)
		  | (requireDisplay ? WinAPI::ThreadExecutionStateFlags::requiresDisplay : 0u)
		);
	}

	// Exits the calling process normally, performing regular cleanup and detaching DLLs.
	WONT_RETURN exitProcess(
		UnsignedInt4B const exitCode
	) {
		ExitProcess(exitCode);
	}

	// Terminates the calling process immediately without any cleanup or DLL detaching.
	WONT_RETURN terminateProcess(
		UnsignedInt4B const exitCode
	) {
		// I'm always a little concerned about COM objects leaking, but apparently, Microsoft Outlook 2007 also uses
		//	'TerminateProcess()' for quick shutdown, so it should be safe. In no way it should be less safe than terminating a
		//	process with Task Manager.
		TerminateProcess(GetCurrentProcess(), exitCode);
		UNREACHABLE;
	}

	// Returns a symbolic handle (must not be closed) to stdin.
	WinAPI::Handle getStdin() {
		return GetStdHandle(UnsignedInt4B(-10));
	}

	// Returns a symbolic handle (must not be closed) to stdout.
	WinAPI::Handle getStdout() {
		return GetStdHandle(UnsignedInt4B(-11));
	}

	// Returns a symbolic handle (must not be closed) to stderr.
	WinAPI::Handle getStderr() {
		return GetStdHandle(UnsignedInt4B(-12));
	}

	void resizeConsole(
		WinAPI::Handle const			console,
		WinAPI::ConsoleCoordinate const	newSize
	) {
		SetConsoleScreenBufferSize(console, newSize);
	}

	// Waits for the user to enter something to stdin. Most commonly used for "press any key to continue" in console programs.
	void waitForStdIn() {

		// stdin can be acquired using Win32's 'GetStdHandle()'. The returned handle is not a duplicate, and therefore, it must
		//	not be closed (see The Old New Thing — "What are the conventions for managing standard handles?").
		auto const inputHandle = getStdin();

		// 'WaitForSingleObject()' is useless here because it will also return for focus events or mouse movement. Instead,
		//	'ReadFile()' is used, which returns on ENTER.
		// Consider: The user might produce arbitrary input before hitting ENTER (even if he doesn't, ENTER will still produce
		//	*two* characters — carriage return and line feed!). All of the input must be discarded, possibly in multiple calls
		//	to 'ReadFile()', to not pollute console input of subsequent calls!
		Byte buffer;
		UnsignedInt4B numberOfBytesRead;
		do {
			ReadFile(inputHandle, &buffer, 1, &numberOfBytesRead, nullptr);
		} while('\n' != buffer);

	}

	// Shows a dialog asking the user for a path to save a file to.
	//		'true' indicates the user has chosen a path which was then written to 'path'.
	//		'false' indicates the user having aborted the dialog; 'path' remains untouched.
	// Example for filters:
	//		UTF16("Bitmaps\0*.BMP\0")		Bitmaps (*.BMP)
	// The default file extension is applied only if the user doesn't type one.
	bool askUserForSavePath(
		WinAPI::WindowHandle const	parentWindowsHandleIfModalOrNull,
		UTF16Unit					(&path)[65536],
		UTF16Unit const * const		filters,
		UTF16Unit const * const		toDefaultExtensionWithoutDot
	) {
		OPENFILENAME filePathSelection = {
			sizeof filePathSelection,
			// Specify an owner window. This will make the dialogue modal; i.e., the user must finish it
			//	before returning to the program.
			parentWindowsHandleIfModalOrNull,
			// The dialogue is not loaded from an external module, so no instance handle needs to be passed.
			nullptr,
			filters,
			nullptr, 0u,					// do not allow customized filters
			0u,								// select the first filter
			path, UnsignedInt4B(capacityOf(path)),
			nullptr, 0u,					// do not provide the stand-alone file name
			nullptr,						// default directory
			nullptr,						// default title bar for the dialogue
			// Prompt a warning if the users tries to overwrite an existing file. Do not allow overwriting
			//	read-only files or invalid paths.
			0x00000002 | 0x00008000,		// OFN_OVERWRITEPROMPT | OFN_NOREADONLYRETURN
			0u,	0u,							// do not provide a file extension
			toDefaultExtensionWithoutDot,	// default file extension to apply if the user doesn't type one
			0u, nullptr, nullptr,			// do not use hooks
			nullptr, 0u, 0u					// reserved
		};

		return 0 != GetSaveFileNameW(&filePathSelection);
	}


	namespace {


		// Maps the file at the given, zero-terminated path for reading. If the file is empty, the result is an empty range.
		//	Otherwise, the beginning of the result is the base address which is required to unmap the file.
		INLINE_CODE // called just once
		Range<Byte const> const mapForReading(
			UTF16Unit const * const toItsZeroTerminatedPath
		) {
			Range<Byte const> result;

			// The general procedure is:
			//		1) Open the file;
			//		2) obtain the file's size;
			//		3) create the file mapping object;
			//		4) map the file to memory.
			// There is no need to carry the handles through the rest of the program:
			//
			//		"To fully close a file mapping object, […] call the UnmapViewOfFile function and then […] the CloseHandle
			//		 function. These functions can be called in any order."
			//			(MSDN — "CreateFileMappingNuma function (Windows)")
			//
			// Therefore, once the file mapping object is created, the file is closed. Once the file is mapped, the file mapping
			//	object is closed. (This will also save error handling code because in the case of an error, these objects needed
			//	to be closed anyway.)

			// 1) Open the file.
			auto const filesHandle = CreateFileW(
				toItsZeroTerminatedPath,
				WinAPI::GenericRights::read,
				WinAPI::ShareMode::read,
				nullptr,
				WinAPI::CreationDispostion::openExisting,
				WinAPI::FileCreationFlags::sequentialScan,
				nullptr
			);
			if(WinAPI::invalidHandleValue != filesHandle) {

				// 2) Obtain the file's size. MSDN supposes:
				//
				//		"To obtain the size of a view, use the VirtualQueryEx function."
				//			("MapViewOfFileEx function (Windows)")
				//
				// This will, however, return the size of the file map rounded to memory page boundaries. It is crucial for most
				//	file parsers to use the actual file size instead; so 'GetFileSizeEx()' must be used here.
				SignedInt8B size;
				if(0 != GetFileSizeEx(filesHandle, &size)) {

					// 3) Create the file mapping object. This fails if the file is empty.
					auto const fileMapsHandle = CreateFileMappingW(filesHandle, nullptr, WinAPI::PageProtection::readOnly, 0u, 0u, nullptr);
					CloseHandle(filesHandle);
					if(nullptr != fileMapsHandle) {

						// 4) Map the file to memory.
						result.toBeginning = reinterpret_cast<Byte *>(MapViewOfFile(fileMapsHandle, WinAPI::FileMapRights::read, 0u, 0u, 0u));
						CloseHandle(fileMapsHandle);
						if(nullptr != result.toBeginning) {

							result.toEnd = result.toBeginning + size;
							return result;

						}

					} else { // Empty file?

						result.toBeginning = nullptr;
						result.toEnd = nullptr;
						return result;

					}
				}
			}
			throw Exception();
		}


	} // namespace


	ReadablyMappedFile::ReadablyMappedFile(
		UTF16Unit const * const toItsZeroTerminatedPath
	)
		: myRange(mapForReading(toItsZeroTerminatedPath))
	{
	}

	Range<Byte const> const & ReadablyMappedFile::range() const {
		return myRange;
	}

	ReadablyMappedFile::~ReadablyMappedFile() NOEXCEPT {

		// Files of size zero must not be unmapped.
		if(nullptr != myRange.toBeginning) {
			UnmapViewOfFile(myRange.toBeginning);
		}

	}


} // namespace Windows
