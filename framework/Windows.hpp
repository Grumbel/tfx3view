#pragma once
#include "WinAPI.hpp"


namespace Windows {


	// Reserves memory of the given size, in bytes. The content of the memory will be undefined. If no memory is available,
	//	'nullptr' is returned.
	void * tryToReserve(
		Size
	);

	// Reallocates the given block of memory to the given size. The memory block must have been allocated previously. Any new
	//	content will be undefined. If no memory is available, the original address is untouched and 'nullptr' is returned.
	void * tryToReallocate(
		void *	previousAddress,
		Size	newSize
	);

	// Releases reserved memory at the given address.
	void release(
		void const *
	);


	struct WindowDimensions {
		UnsignedInt widthInPixels;
		UnsignedInt heightInPixels;
	};

	WindowDimensions const clientDimensionsOf(
		WinAPI::WindowHandle
	);

	bool operator != (
		WindowDimensions const &,
		WindowDimensions const &
	);


	// Windows has several distinct window states:
	//	• The show state: Whether the window is visible, maximized, minimized, or invisible. Under normal circumstances, this
	//	  can be determined using 'IsWindowVisible()', 'IsZoomed()', and 'IsIconic()'.
	//	• The active state: Whether the window is the active window. This can be checked using 'GetActiveWindow()'.
	//	• The input state: Whether the window has input focus. This can be checked using 'GetFocus()'.
	// A window can be visible but may at the same time not be active, and it can also be active but not have input focus.
	//	Therefore, these states must remain seperated.

	enum ShowState {
		invisible,
		minimized,
		normal,
		maximized
	};

	bool isVisible(
		WinAPI::WindowHandle
	);

	bool isMinimized(
		WinAPI::WindowHandle
	);

	bool isMaximized(
		WinAPI::WindowHandle
	);

	bool isActive(
		WinAPI::WindowHandle
	);

	// Changes the window value of the 'GWLP_USERDATA' index. This function should be used only by the window class, see
	//	The Old New Thing — "The bonus window bytes at GWLP_USERDATA".
	void setUserDataOf(
		WinAPI::WindowHandle,
		SignedAddress
	);

	// Retrieves the window value of the 'GWLP_USERDATA' index. This function should be used only by the window class, see
	//	The Old New Thing — "The bonus window bytes at GWLP_USERDATA".
	SignedAddress getUserDataOf(
		WinAPI::WindowHandle
	);

	// Asks Windows to repaint the given window on the next occasion.
	void markClientAreaObsolete(
		WinAPI::WindowHandle
	);

	// Changes the given window's text. For ordinary windows, this is the title bar. For controls, this is the text.
	void setTextOf(
		WinAPI::WindowHandle,
		UTF16Unit const *
	);

	// Destroys the given window.
	void destroy(
		WinAPI::WindowHandle
	);

	// Checks if messages for any windows are queued; processes them; and returns. If the application is asked to quit, 'false'
	//	is returned; 'true' otherwise.
	// This function should be called even if an application creates only one window. See The Old New Thing — "The dangers of
	//	filtering window messages".
	bool pollForWindowUpdates();

	// Waits until a message for any window is queued; processes it; and returns. If the application is asked to quit, 'false'
	//	is returned; 'true' otherwise.
	// This function should be called even if an application creates only one window. See The Old New Thing — "The dangers of
	//	filtering window messages".
	bool waitForWindowUpdates();

	bool wasKeyPressedAtCurrentMessage(
		WinAPI::VirtualKeyCode
	);

	bool wasKeyToggledAtCurrentMessage(
		WinAPI::VirtualKeyCode
	);

	// Returns the position of the cursor at the current message, in pixels relative to the top-left corner of the primary
	//	screen.
	WinAPI::ScreenPosition const cursorPositionOnScreenAtCurrentMessage();

	// Converts the given client-area coordinate to a screen coordinate.
	WinAPI::ScreenPosition const onScreen(
		WinAPI::WindowHandle const,
		WinAPI::Point
	);

	void cursorPositionOnScreenIs(
		WinAPI::ScreenPosition const &
	);

	SignedAddress defaultWindowProcedure(
		WinAPI::WindowHandle	hWnd,
		WinAPI::MessageType		Msg,
		UnsignedAddress			wParam,
		SignedAddress			lParam
	);

	// Asks the current thread's message loop to quit.
	void quitMessageLoop();

	UTF16Unit const * commandLine();

	void processWorkingDirectoryIs(
		UTF16Unit const * toItsZeroTerminatedPath
	);

	bool isFileExistent(
		UTF16Unit const * toItsZeroTerminatedPath
	);

	// Returns the frequency of the high-performance counter in Hz.
	UnsignedInt8B performanceCounterFrequency();

	// Returns the current value of the high-performance counter.
	UnsignedInt8B performanceCounter();

	// Returns the CPU's internal time stamp counter. See http://en.wikipedia.org/wiki/Time_Stamp_Counter.
	UnsignedInt8B cpuCounter();


	namespace SystemMetrics {

		// "The minimum tracking width/height of a window, in pixels. The user cannot drag the window frame to a size smaller
		//	than these dimensions."
		UnsignedInt4B getMinimumBorderWidthInPixels();
		UnsignedInt4B getMinimumBorderHeightInPixels();

	} // namespace SystemMetrics


	// Returns a multiplier for the mouse speed (which can be customized through the mouse Control Panel application) at the
	//	current moment. The value is in the range of 1 (slowest) to 20 (fastest). In case of a failure, the default of 10 is
	//	returned.
	UnsignedInt4B tryToGetCurrentMouseSpeedMultiplier();

	// Can advise the operating system not to enter standby mode.
	void setThreadExecutionState(
		bool resetTimers,
		bool requireSystem,
		bool requireDisplay
	);

	// Exits the calling process normally, performing regular cleanup and detaching DLLs.
	WONT_RETURN exitProcess(
		UnsignedInt4B exitCode
	);

	// Terminates the calling process immediately without any cleanup or DLL detaching.
	WONT_RETURN terminateProcess(
		UnsignedInt4B exitCode
	);

	// Returns a symbolic handle (must not be closed) to stdin.
	WinAPI::Handle getStdin();

	// Returns a symbolic handle (must not be closed) to stdout.
	WinAPI::Handle getStdout();

	// Returns a symbolic handle (must not be closed) to stderr.
	WinAPI::Handle getStderr();

	void resizeConsole(
		WinAPI::Handle				console,
		WinAPI::ConsoleCoordinate	newSize
	);

	// Waits for the user to enter something to stdin. Most commonly used for "press any key to continue" in console programs.
	void waitForStdIn();

	// Shows a dialog asking the user for a path to save a file to.
	//		'true' indicates the user has chosen a path which was then written to 'path'.
	//		'false' indicates the user having aborted the dialog; 'path' remains untouched.
	// Example for filters:
	//		UTF16("Bitmaps\0*.BMP\0")		Bitmaps (*.BMP)
	// The default file extension is applied only if the user doesn't type one.
	bool askUserForSavePath(
		WinAPI::WindowHandle	parentWindowsHandleIfModalOrNull,
		UTF16Unit				(&path)[65536],
		UTF16Unit const *		filters,
		UTF16Unit const *		toZeroTerminatedDefaultExtensionWithoutDot
	);


	// A file, mapped into the process' memory for reading. See http://en.wikipedia.org/wiki/Memory-mapped_file.
	class ReadablyMappedFile
		: NonCopyAssignable
	{
	public:

		// Maps the file at the given, zero-terminated path for reading. The beginning of the result is the base address
		//	which is required to unmap the file.
		explicit ReadablyMappedFile(
			UTF16Unit const * toItsZeroTerminatedPath
		);

		Range<Byte const> const & range() const;

		~ReadablyMappedFile() NOEXCEPT;

	private:
		// The default way of using WinAPI's memory-mapped files is:
		//		1) open the file using 'CreateFile()'
		//		2) create a file mapping object using 'CreateFileMapping()'
		//		3) map the file using 'MapViewOfFile()'
		//		4) use the map
		//		5) unmap the file using 'UnmapViewOfFile()'
		//		6) release the file mapping object using 'CloseHandle()'
		//		7) release the file using 'CloseHandle()'
		//	Since Visual C++ does not support delegating constructors, this would require either nested classes (i.e. lots of
		//	overhead) or named constructors with 'friend' access to the class (i.e. move semantics).
		// There is, however, an easier way to go:
		//
		//		"To fully close a file mapping object, […] call the UnmapViewOfFile function and then […] the CloseHandle
		//		 function. These functions can be called in any order."
		//			(MSDN — "CreateFileMappingNuma function (Windows)")
		//
		//	I.e. once the file mapping object is created, the file can be closed. Once the file is mapped, the file mapping
		//	object can be closed. All three objects will be released eventually when the file is unmapped.
		// Being able to handle the map using its base address alone, all initialization can be moved to a seperate function,
		//	and the resulting pointer can directly be used to initialize the class. This saves not only lots of lines of code,
		//	but almost 3 KiB of c'tors, d'tors, and exception handlers, too.
		Range<Byte const> myRange;
	};


} // namespace Windows