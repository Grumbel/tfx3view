namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a default constructor;
		//	• a static 'wmLeftMouseButtonDown()' handler for the 'WinAPI::MessageType::leftMouseButtonDown' message;
		//	• a static 'wmLeftMouseButtonUp()' handler for the 'WinAPI::MessageType::leftMouseButtonUp' message;
		//	• a static 'wmMiddleMouseButtonDown()' handler for the 'WinAPI::MessageType::middleMouseButtonDown' message;
		//	• a static 'wmMiddleMouseButtonUp()' handler for the 'WinAPI::MessageType::middleMouseButtonUp' message;
		//	• a static 'wmRightMouseButtonDown()' handler for the 'WinAPI::MessageType::rightMouseButtonDown' message; and
		//	• a static 'wmRightMouseButtonUp()' handler for the 'WinAPI::MessageType::rightMouseButtonUp' message.
		namespace MouseKeyInput {


			// Ignores mouse keys altogether.
			template <
				typename Context
			> class Ignore {
			protected:

				static INLINE_CODE SignedAddress wmLeftMouseButtonDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmLeftMouseButtonUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmMiddleMouseButtonDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmMiddleMouseButtonUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmRightMouseButtonDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmRightMouseButtonUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// Dispatches mouse buttons like keyboard buttons to the context's 'onKeyDown()' and 'onKeyUp()', with the according
			//	virtual key codes.
			template <
				typename Context
			> class DispatchAsKeyboard {
			protected:

				static INLINE_CODE SignedAddress wmLeftMouseButtonDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyDown);

					lookUpUserDataAs<Context>(hWnd).onKeyDown(WinAPI::VirtualKeyCode::leftMouseButton);

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmLeftMouseButtonUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyUp);

					lookUpUserDataAs<Context>(hWnd).onKeyUp(WinAPI::VirtualKeyCode::leftMouseButton);

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmMiddleMouseButtonDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyDown);

					lookUpUserDataAs<Context>(hWnd).onKeyDown(WinAPI::VirtualKeyCode::middleMouseButton);

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmMiddleMouseButtonUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyUp);

					lookUpUserDataAs<Context>(hWnd).onKeyUp(WinAPI::VirtualKeyCode::middleMouseButton);

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmRightMouseButtonDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyDown);

					lookUpUserDataAs<Context>(hWnd).onKeyDown(WinAPI::VirtualKeyCode::rightMouseButton);

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmRightMouseButtonUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyUp);

					lookUpUserDataAs<Context>(hWnd).onKeyUp(WinAPI::VirtualKeyCode::rightMouseButton);

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


		} // namespace MouseKeyInput


	} // namespace WindowConcepts


} // namespace Windows