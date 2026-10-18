namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a constructor without any arguments, and
		//	• a static 'wmScrolled()' handler for the 'WinAPI::MessageType::mouseWheelMoved' message.
		namespace Scrolling {


			// Ignores any scrolling.
			template <
				typename Context
			> class Ignore {
			protected:

				static INLINE_CODE SignedAddress wmScrolled(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// Calls the context's 'onScrolled()' with relative movement.
			template <
				typename Context
			> class DispatchDelta {
			protected:

				static INLINE_CODE SignedAddress wmScrolled(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// See MSDN — "WM_MOUSEWHEEL message (Windows)".

					STATIC_ASSERT_METHOD_EXISTS(Context, onScrolled);

					// 'wParam' is a signed 4-byte value (NOT 8-byte on 64-bit systems!) but declared as unsigned, a signed
					//	shift is required here.
					lookUpUserDataAs<Context>(hWnd).onScrolled(SignedInt4B(wParam) / -65536);

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


		} // namespace Scrolling


	} // namespace WindowConcepts


} // namespace Windows