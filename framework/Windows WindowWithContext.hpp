#pragma once
#include "Windows.hpp"



#pragma comment(lib, "User32.lib")
extern "C" {


	UnsignedInt2B WINAPI_CALL RegisterClassExW(
		WinAPI::WindowClassExtended const *
	);

	SignedInt4B WINAPI_CALL UnregisterClassW(
		UTF16Unit const *		lpClassName,
		WinAPI::ModuleHandle	hInstance
	);

	WinAPI::WindowHandle WINAPI_CALL CreateWindowExW(
		UnsignedInt4B			dwExStyle,
		UTF16Unit const *		lpClassName,
		UTF16Unit const *		lpWindowName,
		UnsignedInt4B			dwStyle,
		SignedInt4B				X,
		SignedInt4B				Y,
		SignedInt4B				nWidth,
		SignedInt4B				nHeight,
		WinAPI::WindowHandle	hWndParent,
		WinAPI::MenuHandle		hMenu,
		WinAPI::ModuleHandle	hInstance,
		void *					lpParam
	);


} // extern "C"



// Static inheritance is not checked by the compiler (though run-time inheritance is — oh the irony!), so we help ourselves with
//	some nasty macros.
#if defined COMPILED_BY_VISUAL_CPP
#	define STATIC_ASSERT_METHOD_EXISTS(className, methodName) \
		__if_not_exists(className::methodName) { \
			static_assert(false, #className" must implement "#methodName"()"); \
		}
#elif defined COMPILED_BY_CLANG
#	define STATIC_ASSERT_METHOD_EXISTS(className, methodName) // TODO
#else
#	error TODO
#endif


namespace Windows {


	namespace WindowConcepts {
		// Any concept should offer:
		//	• One or more 'static' functions to process messages of a certain type, in a 'protected' block. The functions should
		//	  be 'static' so there is no need to request a context if no functionality is implemented, avoiding needless global
		//	  side-effects. They should be 'protected' so the user of the window cannot call them.
		//	• Additional state information on the window, if requested. For example, a concept which tracks the mouse should
		//	  offer inspectors for the mouse position.
		//	• Any members the concept requires internally, in a 'private' block.


		// Nearly every dispatcher requires the context of the window. This function will look up the user data stored in the
		//	window, cast it to the given type, and invoke the debugger if this fails for any reason.
		template <
			typename Context
		> Context & lookUpUserDataAs(
			WinAPI::WindowHandle const window
		) {
			auto const toContext = reinterpret_cast<Context *>(getUserDataOf(window));
			assert("someone messed with a window's user data", nullptr != toContext);
			return *toContext;
		}


	} // namespace WindowConcepts


} // namespace Windows


#include "Windows WindowConcepts Activation.hpp"
#include "Windows WindowConcepts CursorMovement.hpp"
#include "Windows WindowConcepts KeyInput.hpp"
#include "Windows WindowConcepts MouseKeyInput.hpp"
#include "Windows WindowConcepts Power Management.hpp"
#include "Windows WindowConcepts RawInput.hpp"
#include "Windows WindowConcepts Scrolling.hpp"
#include "Windows WindowConcepts Size.hpp"
#include "Windows WindowConcepts Painting.hpp"


namespace Windows {


	// Base class for any window with custom context, i.e., for any window associated with class instances.
	// This class is in charge of dispatching WinAPI messages to user code:
	//	• It provides the WinAPI window class where each instance must be registered, and the according window procedure.
	//	• It manages the user pointer in the WinAPI window, which connects the WinAPI handle to a C++ class instance.
	//	• It dispatches incoming WinAPI messages to methods of the C++ class instance (and performs lightweight computation for
	//	  easier access to parameters).
	//	• It updates the underlying, implementation-agnostic window interface according to the WinAPI messages it receives in
	//	  its window procedure.
	// In being a template, this dispatching can be solved at compile-time (by instantiating a template'd window procedure)
	//	rather than at run-time (as in MFC).
	template <
		typename					Context,
		template <typename> class	ItsActivationConcept,
		template <typename> class	ItsSizeConcept,
		template <typename>	class	ItsCursorMovementConcept,
		template <typename> class	ItsScrollingConcept,
		template <typename> class	ItsMouseKeyConcept,
		template <typename> class	ItsKeyboardConcept,
		template <typename> class	ItsRawInputConcept,
		template <typename> class	ItsPowerManagementConcept,
		template <typename> class	ItsPaintingConcept,
		UTF16Unit const *			toZeroTerminatedClassName
	> class WindowWithContext
		: protected ItsActivationConcept<Context>
		, protected ItsSizeConcept<Context>
		, protected ItsCursorMovementConcept<Context>
		, protected ItsScrollingConcept<Context>
		, protected ItsMouseKeyConcept<Context>
		, protected ItsKeyboardConcept<Context>
		, protected ItsRawInputConcept<Context>
		, protected ItsPowerManagementConcept<Context>
		, protected ItsPaintingConcept<Context>
	{
	public:

		// Whether the window object associated with this context has not yet been closed.
		bool isOpen() const {
			return nullptr != myHandle;
		}

		// Returns the window's WinAPI handle. The window object must be open.
		WinAPI::WindowHandle handle() const {
			assert("the window has already been destroyed; use 'isOpen()'", nullptr != myHandle);

			return myHandle;
		}

		void titleIs(
			UTF16Unit const * const toItsNewZeroTerminatedTitle
		) {
			assert("invalid window title specified", nullptr != toItsNewZeroTerminatedTitle);

			setTextOf(myHandle, toItsNewZeroTerminatedTitle);
		}

	protected:

		// Creates the window at the default position.
		explicit WindowWithContext(
			UTF16Unit const * const toItsZeroTerminatedTitle
		)
			: myHandle(nullptr)
			, myIsDelegationAllowed(false)
		{
			// Make the window class being registered before the first window is created and unregistered before the module is
			//	unloaded.
			static Class myClass;

			assert("invalid window title specified", nullptr != toItsZeroTerminatedTitle);
			myHandle = CreateWindowExW(
				0u,
				toZeroTerminatedClassName,
				toItsZeroTerminatedTitle,
				WinAPI::WindowStyles::overlappedWindow | WinAPI::WindowStyles::visible,
				WinAPI::defaultValue,
				1,	// (SW_SHOWNORMAL) "If an overlapped window is created with the WS_VISIBLE style bit set and the x parameter
					//	is set to CW_USEDEFAULT, then the y parameter determines how the window is shown."
				WinAPI::defaultValue,
				WinAPI::defaultValue,
				nullptr,
				nullptr,
				reinterpret_cast<WinAPI::ModuleHandle>(&__ImageBase),
				static_cast<Context *>(this) // the context implementation must derive from this template
			);
			if(nullptr == myHandle) {
				// Such failures are possible due to module linking problems, or even due to the message loop intentionally
				//	aborting construction.
				Exception::raise("CreateWindowExW() failed");
			}

			myIsDelegationAllowed = true;
		}

		~WindowWithContext() NOEXCEPT {

			// The derived context class has been destroyed at this point and its methods must not be called any more.
			myIsDelegationAllowed = false;

			if(nullptr != myHandle) { // Still open?
				destroy(myHandle);
			}
		}

	private:
		typedef ItsCursorMovementConcept<Context>	CursorMovementConcept;
		typedef ItsScrollingConcept<Context>		ScrollingConcept;
		typedef ItsActivationConcept<Context>		ActivationConcept;
		typedef ItsSizeConcept<Context>				SizeConcept;
		typedef ItsKeyboardConcept<Context>			KeyboardConcept;
		typedef ItsMouseKeyConcept<Context>			MouseKeyConcept;
		typedef ItsRawInputConcept<Context>			RawInputConcept;
		typedef ItsPowerManagementConcept<Context>	PowerManagementConcept;
		typedef ItsPaintingConcept<Context>			PaintingConcept;
		friend CursorMovementConcept;
		friend ScrollingConcept;
		friend ActivationConcept;
		friend SizeConcept;
		friend KeyboardConcept;
		friend MouseKeyConcept;
		friend RawInputConcept;
		friend PowerManagementConcept;
		friend PaintingConcept;

		// Any window belongs to a window class. The window class defines the logic associated with a window. It must be
		//	registered before the first window of the class is being created, and it should be released before the creating
		//	module is unloaded (see The Old New Thing — "Don't forget to unregister your window classes when your DLL shuts down
		//	dynamically").
		// This class is instantiated only once: Statically in the window constructor. This will cause its constructor being run
		//	once before the first window is created, and its destructor being run once when the module is unloaded.
		class Class {
		public:

			// Registers the window class.
			Class() {

				static WinAPI::WindowClassExtended const classDescription = {
					UnsignedInt4B(sizeof classDescription),					// cbSize
					0,														// style — no specific style desired
					&windowProcedure,										// lpfnWndProc
					0,														// cbClsExtra
					0,														// cbWndExtra
					reinterpret_cast<WinAPI::ModuleHandle>(&__ImageBase),	// hInstance — this module's handle
					nullptr,												// hIcon
					nullptr,												// hCursor
					nullptr,												// hbrBackground
					nullptr,												// lpszMenuName
					toZeroTerminatedClassName,								// lpszClassName
					nullptr													// hIconSm
				};

				// The 'ATOM' returned by 'RegisterClassExW()' could be stored and passed to the windows created from this
				//	class, but this is not really good for anything. See The Old New Thing — "What's the atom returned by
				//	RegisterClass useful for?".
				if(0u == RegisterClassExW(&classDescription)) {
					UNREACHABLE; // no way 'RegisterClassExW()' can fail but for programming errors
				}
			}

			// Unregisters the window class.
			~Class() NOEXCEPT {
				UnregisterClassW(toZeroTerminatedClassName, reinterpret_cast<WinAPI::ModuleHandle>(&__ImageBase));
			}

		};

		// The procedure associated with windows of this class.
		static SignedAddress WINAPI_CALL windowProcedure(
			WinAPI::WindowHandle		hWnd,
			WinAPI::MessageType const	uMsg,
			UnsignedAddress const		wParam,
			SignedAddress const			lParam
		) {
			switch(uMsg) {

				// Is the window being created?
				case WinAPI::MessageType::windowCreationBegins: {
					// See MSDN — "WM_NCCREATE message (Windows)".

					// Bake the instance handle given as the last parameter via 'CreateWindowEx' into the window.
					auto const & parameters = *reinterpret_cast<WinAPI::WindowCreationParameters const *>(lParam);
					auto const toContext = reinterpret_cast<Context *>(parameters.lpCreateParams);
					assert("the window context class requires a context", nullptr != toContext);
					setUserDataOf(hWnd, reinterpret_cast<SignedAddress>(toContext));

					SizeConcept::wmWindowCreationBegins(parameters);

				} break; // call the default window procedure

				// Is the window being destroyed?
				case WinAPI::MessageType::windowDestructionBegins: {
					// See MSDN — "WM_DESTROY message (Windows)".

					auto const toContext = reinterpret_cast<Context *>(getUserDataOf(hWnd));
					assert("someone messed with a window's user data", nullptr != toContext);

					toContext->myHandle = nullptr; // mark the window as closed

				} break; // call the default window procedure

				// Activation:
				case WinAPI::MessageType::windowBeingActivated:
					return ActivationConcept::wmBeingActivated(hWnd, uMsg, wParam, lParam);

				// Resizing:
				case WinAPI::MessageType::checkProposedWindowSize:
					return SizeConcept::wmCheckProposedSize(hWnd, uMsg, wParam, lParam);
				case WinAPI::MessageType::windowSizeChanged:
					return SizeConcept::wmWindowSizeChanged(hWnd, uMsg, wParam, lParam);

				// Cursor movement:
				case WinAPI::MessageType::mouseMoved:
					return CursorMovementConcept::wmMouseMoved(hWnd, uMsg, wParam, lParam);

				// Scroll wheel movement:
				case WinAPI::MessageType::mouseWheelMoved:
					return ScrollingConcept::wmScrolled(hWnd, uMsg, wParam, lParam);

				// Mouse buttons:
				case WinAPI::MessageType::leftMouseButtonDown:
					return MouseKeyConcept::wmLeftMouseButtonDown(hWnd, uMsg, wParam, lParam);
				case WinAPI::MessageType::leftMouseButtonUp:
					return MouseKeyConcept::wmLeftMouseButtonUp(hWnd, uMsg, wParam, lParam);
				case WinAPI::MessageType::middleMouseButtonDown:
					return MouseKeyConcept::wmMiddleMouseButtonDown(hWnd, uMsg, wParam, lParam);
				case WinAPI::MessageType::middleMouseButtonUp:
					return MouseKeyConcept::wmMiddleMouseButtonUp(hWnd, uMsg, wParam, lParam);
				case WinAPI::MessageType::rightMouseButtonDown:
					return MouseKeyConcept::wmRightMouseButtonDown(hWnd, uMsg, wParam, lParam);
				case WinAPI::MessageType::rightMouseButtonUp:
					return MouseKeyConcept::wmRightMouseButtonUp(hWnd, uMsg, wParam, lParam);

				// Keys:
				case WinAPI::MessageType::keyDown:
					return KeyboardConcept::wmKeyDown(hWnd, uMsg, wParam, lParam);
				case WinAPI::MessageType::keyUp:
					return KeyboardConcept::wmKeyUp(hWnd, uMsg, wParam, lParam);

				// Raw Input:
				case WinAPI::MessageType::rawInput:
					return RawInputConcept::wmRawInput(hWnd, uMsg, wParam, lParam);

				// Power management:
				case WinAPI::MessageType::powerStateTransition:
					return PowerManagementConcept::wmPowerEvent(hWnd, uMsg, wParam, lParam);

				case WinAPI::MessageType::windowClientAreaObsolete:
					return PaintingConcept::wmRepaintClientArea(hWnd, uMsg, wParam, lParam);

				default:
					break;
			}

			// Call default handling for any unprocessed messages.
			return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
		}

		// Prevent instances from being copied.
		WindowWithContext(WindowWithContext const &);
		WindowWithContext & operator = (WindowWithContext const &);

		// The handle to the window this context belongs to. This is used as a hint whether the window is open: It will be
		//	'nullptr' before the window is fully created and after its destruction begins.
		WinAPI::WindowHandle	myHandle;
		// The window procedure will be executed already on window creation for some specific notifications, notably size
		//	changes. These are designed to delegate to user code; but at that time, the deriving class is not yet initialized.
		//	This flag is used to forbid delegation to derived methods on construction and destruction.
		bool					myIsDelegationAllowed;
	};


} // namespace Windows