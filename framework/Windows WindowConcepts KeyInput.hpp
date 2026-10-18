namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a default constructor;
		//	• a static 'wmKeyDown()' handler for the 'WinAPI::MessageType::keyDown' message; and
		//	• a static 'wmKeyUp()' handler for the 'WinAPI::MessageType::keyUp' message.
		namespace KeyInput {


			// Ignores keyboard input altogether.
			template <
				typename Context
			> class Ignore {
			protected:

				static INLINE_CODE SignedAddress wmKeyDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmKeyUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// Calls the context's 'onKeyDown()' and 'onKeyUp' for non-system keys.
			template <
				typename Context
			> class DispatchDownRepeatAndUp {
			protected:

				static INLINE_CODE SignedAddress wmKeyDown(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// Has a non-system key been pressed? See MSDN — "WM_KEYDOWN message (Windows)".

					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyDown);
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyRepeat);
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyUp);
					assert("invalid WM_KEYDOWN wparam", 255u >= wParam);

					// Bit 30: "The previous key state. The value is 1 if the key is down before the message is sent, or it is
					//	zero if the key is up."
					auto & context = lookUpUserDataAs<Context>(hWnd);
					if(0u == (0x40000000 & lParam)) {
						context.onKeyDown(WinAPI::VirtualKeyCode(wParam & 0xFF));
					}
					context.onKeyRepeat(WinAPI::VirtualKeyCode(wParam & 0xFF));

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE SignedAddress wmKeyUp(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// Has a non-system key been pressed? See MSDN — "WM_KEYDOWN message (Windows)".

					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyDown);
					STATIC_ASSERT_METHOD_EXISTS(Context, onKeyUp);
					assert("invalid WM_KEYDOWN wparam", 255u >= wParam);

					lookUpUserDataAs<Context>(hWnd).onKeyUp(WinAPI::VirtualKeyCode(wParam & 0xFF));

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


		} // namespace KeyInput


	} // namespace WindowConcepts


} // namespace Windows