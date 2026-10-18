namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a default constructor, and
		//	• a static 'wmMouseMoved()' handler for the 'WinAPI::MessageType::mouseMoved' message.
		namespace CursorMovement {


			// Ignores any mouse movement.
			template <
				typename Context
			> class Ignore {
			protected:

				static INLINE_CODE SignedAddress wmMouseMoved(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// Calls the context's 'onCursorMoved()' with relative movement in pixels.
			template <
				typename Context
			> class DispatchDelta {
			protected:

				DispatchDelta() {
					myLastCursorPositionOnClientArea.x = -32768;
					myLastCursorPositionOnClientArea.y = -32768;
				}

				static INLINE_CODE SignedAddress wmMouseMoved(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// See MSDN — "WM_MOUSEMOVE message (Windows)".

					STATIC_ASSERT_METHOD_EXISTS(Context, onCursorMoved);

					WinAPI::ScreenPosition const newCursorPositionOnClientArea = {
						WinAPI::bytes0And1Of(lParam),
						WinAPI::bytes2And3Of(lParam)
					};

					auto & context = lookUpUserDataAs<Context>(hWnd);
					if(-32768 == context.myLastCursorPositionOnClientArea.x) { // Had the cursor left the client area?
						context.onCursorMoved(0, 0);
						// TODO: Generate a mouse tracking event so we are informed when it leaves again.
					} else {
						context.onCursorMoved(
							newCursorPositionOnClientArea.x - context.myLastCursorPositionOnClientArea.x,
							newCursorPositionOnClientArea.y - context.myLastCursorPositionOnClientArea.y
						);
					}

					context.myLastCursorPositionOnClientArea = newCursorPositionOnClientArea;

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			private:
				// The last known cursor position on the client area, or -32768/-32768 if the cursor has left the window.
				WinAPI::ScreenPosition myLastCursorPositionOnClientArea;
			};


			// Calls the context's 'onCursorMoved()' with absolute movement in pixels.
			template <
				typename Context
			> class TrackAndDispatchAbsolute {
			protected:

				TrackAndDispatchAbsolute() {
				}

				static INLINE_CODE SignedAddress wmMouseMoved(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// See MSDN — "WM_MOUSEMOVE message (Windows)".

					STATIC_ASSERT_METHOD_EXISTS(Context, onCursorMoved);

					WinAPI::ScreenPosition const newCursorPositionOnClientArea = {
						WinAPI::bytes0And1Of(lParam),
						WinAPI::bytes2And3Of(lParam)
					};

					auto & context = lookUpUserDataAs<Context>(hWnd);

					context.onCursorMoved(newCursorPositionOnClientArea.x, newCursorPositionOnClientArea.y);
					context.myCurrentCursorPositionOnWindow = newCursorPositionOnClientArea;

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				WinAPI::ScreenPosition const & cursorPositionOnWindow() const {
					return myCurrentCursorPositionOnWindow;
				}

			private:
				WinAPI::ScreenPosition myCurrentCursorPositionOnWindow;
			};


		} // namespace CursorMovement


	} // namespace WindowConcepts


} // namespace Windows