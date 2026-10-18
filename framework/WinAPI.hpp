#pragma once
#include "framework.hpp"



// Whatever function is imported from the WinAPI (or passed to one of its functions) requires the standard calling convention.
//	Since the standard calling convention is different for each architecture, it is handled via macro.
#if defined COMPILED_FOR_X86
#	define WINAPI_CALL __stdcall
#elif defined COMPILED_FOR_X86_64
#	define WINAPI_CALL // the Windows x64 ABI supports only one calling convention
#else
#	error TODO
#endif


// Encapsulates Microsoft Windows API functionality.
namespace WinAPI {


	// 'NTSTATUS', which is used as return value in various kernel APIs.
	typedef SignedInt4B Status;


	// 'HANDLE'
	typedef struct KernelObject * Handle;
	Handle const invalidHandleValue = Handle(-1); // 'INVALID_HANDLE_VALUE'


	// 'HISTANCE' / 'HMODULE'
	typedef struct MSDOSHeader * ModuleHandle;


	// 'HWND'
	typedef struct KernelWindow * WindowHandle;


	// 'HICON'
	typedef struct KernelIcon * IconHandle;


	// 'HCURSOR'
	typedef IconHandle CursorHandle;


	// 'HBRUSH'
	typedef struct KernelBrush * BrushHandle;


	// 'HMENU'
	typedef struct KernelMenu * MenuHandle;


	// 'HDC'
	typedef struct KernelDeviceContext * DeviceContextHandle;


	// 'HMONITOR'
	typedef struct KernelMonitor * MonitorHandle;


	// 'CW_USEDEFAULT'
	SignedInt const defaultValue = 0x80000000;


	// MSDN — "COORD structure (Windows)"
	struct ConsoleCoordinate {
		SignedInt2B x;
		SignedInt2B y;
	};


	// MSDN — "POINT structure (Windows)"
	struct Point {
		SignedInt4B x;
		SignedInt4B y;
	};


	// MSDN — "RECT structure (Windows)"
	struct Rectangle {
		SignedInt4B left;
		SignedInt4B top;
		SignedInt4B right;
		SignedInt4B bottom;
	};


	// MSDN — "CREATESTRUCT structure (Windows)"
	struct WindowCreationParameters {
		void *				lpCreateParams;
		ModuleHandle		hInstance;
		MenuHandle			hMenu;
		WindowHandle		hwndParent;
		SignedInt4B			cy;
		SignedInt4B			cx;
		SignedInt4B			y;
		SignedInt4B			x;
		SignedInt4B			style;
		UTF16Unit const *	lpszName;
		UTF16Unit const *	lpszClass;
		UnsignedInt4B		dwExStyle;
	};


	// MSDN — "MINMAXINFO structure (Windows)"
	struct MinMaxInfo {
		Point ptReserved;
		Point ptMaxSize;
		Point ptMaxPosition;
		Point ptMinTrackSize;
		Point ptMaxTrackSize;
	};


	// 'WS_' constants
	namespace WindowStyles {
		UnsignedInt4B const overlapped			= 0x00000000;
		UnsignedInt4B const popup				= 0x80000000;
		UnsignedInt4B const child				= 0x40000000;
		UnsignedInt4B const minimize			= 0x20000000;
		UnsignedInt4B const visible				= 0x10000000;
		UnsignedInt4B const disabled			= 0x08000000;
		UnsignedInt4B const clipSiblings		= 0x04000000;
		UnsignedInt4B const clipChildren		= 0x02000000;
		UnsignedInt4B const maximize			= 0x01000000;
		UnsignedInt4B const caption				= 0x00C00000; // border | dialogFrame
		UnsignedInt4B const border				= 0x00800000;
		UnsignedInt4B const dialogFrame			= 0x00400000;
		UnsignedInt4B const verticalScrollBar	= 0x00200000;
		UnsignedInt4B const horizontalScrollBar	= 0x00100000;
		UnsignedInt4B const systemMenu			= 0x00080000;
		UnsignedInt4B const thickFrame			= 0x00040000;
		UnsignedInt4B const group				= 0x00020000;
		UnsignedInt4B const tabstop				= 0x00010000;
		UnsignedInt4B const minimizeBox			= 0x00020000;
		UnsignedInt4B const maximizeBox			= 0x00010000;

		UnsignedInt4B const tiled				= overlapped;
		UnsignedInt4B const iconic				= minimize;
		UnsignedInt4B const sizeBox				= thickFrame;

		UnsignedInt4B const tiledWindow			= overlapped;
		UnsignedInt4B const overlappedWindow	= overlapped | caption | systemMenu | thickFrame | minimizeBox | maximizeBox;
		UnsignedInt4B const popupWindow			= popup | border | systemMenu;
		UnsignedInt4B const childWindow			= child;
	}

	// 'WM_' constants
	enum MessageType : UnsignedInt4B {
		// application lifetime
		quitThread					= 0x0012, // 'WM_QUIT'
		powerStateTransition		= 0x0218, // 'WM_POWERBROADCAST'
		// window lifetime
		windowCreationBegins		= 0x0081, // 'WM_NCCREATE'
		windowCreationFinished		= 0x0001, // 'WM_CREATE'
		windowDestructionBegins		= 0x0002, // 'WM_DESTROY'
		windowDestructionFinished	= 0x0082, // 'WM_NCDESTROY'
		// window moving & resizing
		checkProposedWindowSize		= 0x0024, // 'WM_GETMINMAXINFO'
		windowPositionChanged		= 0x0047, // 'WM_WINDOWPOSCHANGED'
		windowSizeChanged			= 0x0005, // 'WM_SIZE'
		userFrameSizingBegins		= 0x0231, // 'WM_ENTERSIZEMOVE'
		userFrameSizingFinished		= 0x0232, // 'WM_EXITSIZEMOVE'
		// window focus & visualization
		windowBeingActivated		= 0x0006, // 'WM_ACTIVATE'
		windowBackgroundObsolete	= 0x0014, // 'WM_ERASEBKGND'
		windowClientAreaObsolete	= 0x000F, // 'WM_PAINT'
		// input
		mouseMoved					= 0x0200, // 'WM_MOUSEMOVE'
		leftMouseButtonDown			= 0x0201, // 'WM_LBUTTONDOWN'
		leftMouseButtonUp			= 0x0202, // 'WM_LBUTTONUP'
		rightMouseButtonDown		= 0x0204, // 'WM_RBUTTONDOWN'
		rightMouseButtonUp			= 0x0205, // 'WM_RBUTTONUP'
		middleMouseButtonDown		= 0x0207, // 'WM_MBUTTONDOWN'
		middleMouseButtonUp			= 0x0208, // 'WM_MBUTTONUP'
		mouseWheelMoved				= 0x020A, // 'WM_MOUSEWHEEL'
		keyDown						= 0x0100, // 'WM_KEYDOWN'
		keyUp						= 0x0101, // 'WM_KEYUP'
		rawInput					= 0x00FF, // 'WM_INPUT'
	};


	// MSDN — "MSG structure (Windows)"
	struct Message {
		Handle			hwnd;
		MessageType		message;
		UnsignedAddress	wParam;
		SignedAddress	lParam;
		UnsignedInt4B	time;
		Point			pt;
	};


	// 'WNDPROC', see MSDN — "WindowProc callback function (Windows)"
	typedef SignedAddress (WINAPI_CALL WindowProcedure)(WindowHandle, MessageType, UnsignedAddress, SignedAddress);


	// MSDN — "WNDCLASSEX structure (Windows)"
	struct WindowClassExtended {
		UnsignedInt4B		cbSize;
		UnsignedInt4B		style;
		WindowProcedure *	lpfnWndProc;
		SignedInt4B			cbClsExtra;
		SignedInt4B			cbWndExtra;
		ModuleHandle		hInstance;
		IconHandle			hIcon;
		CursorHandle		hCursor;
		BrushHandle			hbrBackground;
		UTF16Unit const *	lpszMenuName;
		UTF16Unit const *	lpszClassName;
		IconHandle			hIconSm;
	};


	// 'PBT_' constants
	enum PowerStateTransition {
		transition				= 0x000A, // 'PBT_APMPOWERSTATUSCHANGE'
		isResuming				= 0x0012, // 'PBT_APMRESUMEAUTOMATIC'
		userAlsoResumed			= 0x0007, // 'PBT_APMRESUMESUSPEND'
		isSuspending			= 0x0004, // 'PBT_APMSUSPEND'
		powerSettingHasChanged	= 0x8013  // 'PBT_POWERSETTINGCHANGE'
	};


	// 'GENERIC_' constants
	namespace GenericRights {
		UnsignedInt4B const read	= 0x80000000; // 'GENERIC_READ'
		UnsignedInt4B const write	= 0x40000000; // 'GENERIC_WRITE'
		UnsignedInt4B const execute	= 0x20000000; // 'GENERIC_EXECUTE'
		UnsignedInt4B const all		= 0x10000000; // 'GENERIC_ALL'
	}


	// 'FILE_SHARE_' constants
	namespace ShareMode {
		UnsignedInt4B const read	= 0x00000001; // 'FILE_SHARE_READ'
		UnsignedInt4B const write	= 0x00000002; // 'FILE_SHARE_WRITE'
		UnsignedInt4B const delete_	= 0x00000004; // 'FILE_SHARE_DELETE'
	}


	// 'CREATE_', 'OPEN_' and 'TRUNCATE_' constants
	enum CreationDispostion : UnsignedInt4B {
		createNew		= 1, // 'CREATE_NEW'
		createAlways	= 2, // 'CREATE_ALWAYS'
		openExisting	= 3, // 'OPEN_EXISTING'
		openAlways		= 4, // 'OPEN_ALWAYS'
		truncateExisting= 5  // 'TRUNCATE_EXISTING'
	};


	// A position on the screen, in pixels, with the coordinate center in the top left corner.
	// Must be signed in order to process mouse movement deltas and such.
	struct ScreenPosition {
		SignedInt2B x;
		SignedInt2B y;
	};


	// Extracts the two least significand bytes from the given integer value. Same as 'GET_X_LPARAM'.
	UnsignedInt2B bytes0And1Of(
		UnsignedInt4B
	);
	SignedInt2B bytes0And1Of(
		SignedInt4B
	);
	UnsignedInt2B bytes0And1Of(
		UnsignedInt8B
	);
	SignedInt2B bytes0And1Of(
		SignedInt8B
	);

	// Extracts the 3rd and 4th least significand bytes from the given integer value. Same as 'GET_Y_LPARAM'.
	UnsignedInt2B bytes2And3Of(
		UnsignedInt4B
	);
	SignedInt2B bytes2And3Of(
		SignedInt4B
	);
	UnsignedInt2B bytes2And3Of(
		UnsignedInt8B
	);
	SignedInt2B bytes2And3Of(
		SignedInt8B
	);


	// Enumerates the codes of all virtual keys, including the mouse's. See MSDN — "Virtual-Key Codes (Windows)".
	enum VirtualKeyCode : UnsignedInt1B {
		leftMouseButton		= 0x01,	// 'VK_LBUTTON'
		rightMouseButton	= 0x02,	// 'VK_RBUTTON'
		middleMouseButton	= 0x04,	// 'VK_MBUTTON'
		x1MouseButton		= 0x05,	// 'VK_XBUTTON1'
		x2MouseButton		= 0x06,	// 'VK_XBUTTON2'
		backspace			= 0x08,	// 'VK_BACK'
		tab					= 0x09,	// 'VK_TAB'
		clear				= 0x0C,	// 'VK_CLEAR'
		enter				= 0x0D,	// 'VK_RETURN'
		shift				= 0x10,	// 'VK_SHIFT'
		control				= 0x11,	// 'VK_CONTROL'
		alt					= 0x12,	// 'VK_MENU'
		pause				= 0x13,	// 'VK_PAUSE'
		capsLock			= 0x14,	// 'VK_CAPITAL'
		escape				= 0x1B,	// 'VK_ESCAPE'
		spaceBar			= 0x20,	// 'VK_SPACE'
		pageUp				= 0x21,	// 'VK_PRIOR'
		pageDown			= 0x22,	// 'VK_NEXT'
		end					= 0x23,	// 'VK_END'
		home				= 0x24,	// 'VK_HOME'
		leftArrow			= 0x25,	// 'VK_LEFT'
		upArrow				= 0x26,	// 'VK_UP'
		rightArrow			= 0x27,	// 'VK_RIGHT'
		downArrow			= 0x28,	// 'VK_DOWN'
		select				= 0x29,	// 'VK_SELECT'
		print				= 0x2A,	// 'VK_PRINT'
		execute				= 0x2B,	// 'VK_EXECUTE'
		printScreen			= 0x2C,	// 'VK_SNAPSHOT'
		insert				= 0x2D,	// 'VK_INSERT'
		Delete				= 0x2E,	// 'VK_DELETE'
		help				= 0x2F,	// 'VK_HELP'
		_0					= '0',
		_1					= '1',
		_2					= '2',
		_3					= '3',
		_4					= '4',
		_5					= '5',
		_6					= '6',
		_7					= '7',
		_8					= '8',
		_9					= '9',
		a					= 'A',
		b					= 'B',
		c					= 'C',
		d					= 'D',
		e					= 'E',
		f					= 'F',
		g					= 'G',
		h					= 'H',
		i					= 'I',
		j					= 'J',
		k					= 'K',
		l					= 'L',
		m					= 'M',
		n					= 'N',
		o					= 'O',
		p					= 'P',
		q					= 'Q',
		r					= 'R',
		s					= 'S',
		t					= 'T',
		u					= 'U',
		v					= 'V',
		w					= 'W',
		x					= 'X',
		y					= 'Y',
		z					= 'Z',
		leftWindows			= 0x5B,	// 'VK_LWIN'
		rightWindows		= 0x5C,	// 'VK_RWIN'
		applications		= 0x5D,	// 'VK_APPS'
		sleep				= 0x5F,	// 'VK_SLEEP'
		numpad0				= 0x60,	// 'VK_NUMPAD0'
		numpad1				= 0x61,	// 'VK_NUMPAD1'
		numpad2				= 0x62,	// 'VK_NUMPAD2'
		numpad3				= 0x63,	// 'VK_NUMPAD3'
		numpad4				= 0x64,	// 'VK_NUMPAD4'
		numpad5				= 0x65,	// 'VK_NUMPAD5'
		numpad6				= 0x66,	// 'VK_NUMPAD6'
		numpad7				= 0x67,	// 'VK_NUMPAD7'
		numpad8				= 0x68,	// 'VK_NUMPAD8'
		numpad9				= 0x69,	// 'VK_NUMPAD9'
		numpadMultiply		= 0x6A,	// 'VK_MULTIPLY'
		numpadAdd			= 0x6B,	// 'VK_ADD'
		seperator			= 0x6C,	// 'VK_SEPARATOR'
		numpadSubtract		= 0x6D,	// 'VK_SUBTRACT'
		numpadDecimal		= 0x6E,	// 'VK_DECIMAL'
		numpadDivide		= 0x6F,	// 'VK_DIVIDE'
		f1					= 0x70,	// 'VK_F1'
		f2					= 0x71,	// 'VK_F2'
		f3					= 0x72,	// 'VK_F3'
		f4					= 0x73,	// 'VK_F4'
		f5					= 0x74,	// 'VK_F5'
		f6					= 0x75,	// 'VK_F6'
		f7					= 0x76,	// 'VK_F7'
		f8					= 0x77,	// 'VK_F8'
		f9					= 0x78,	// 'VK_F9'
		f10					= 0x79,	// 'VK_F10'
		f11					= 0x7A,	// 'VK_F11'
		f12					= 0x7B,	// 'VK_F12'
		numLock				= 0x90,	// 'VK_NUMLOCK'
		scrollLock			= 0x91,	// 'VK_SCROLL'
		numpadEquals		= 0x92,	// 'VK_OEM_NEC_EQUAL'
		oem1				= 0xBA, // 'VK_OEM_1'
		plus				= 0xBB,	// 'VK_OEM_PLUS'
		comma				= 0xBC,	// 'VK_OEM_COMMA'
		minus				= 0xBD,	// 'VK_OEM_MINUS'
		period				= 0xBE	// 'VK_OEM_PERIOD'
	};


} // namespace WinAPI


// The header of the current module (dll, exe). See The Old New Thing — "Accessing the current module's HINSTANCE from a static
//	library".
extern "C" WinAPI::MSDOSHeader __ImageBase;