namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a constructor without any arguments, and
		//	• a static 'wmRepaint()' handler for the 'WinAPI::MessageType::repaintClientArea' message.
		namespace Painting {


			// Performs system default painting only.
			template <
				typename Context
			> class Ignore {
			protected:

				Ignore() {
					return;
				}

				static INLINE_CODE SignedAddress wmRepaintClientArea(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// Offers 'markClientAreaDirty()'. Calls the context's 'repaint()'.
			template <
				typename Context
			> class Dispatch {
			public:

				void markClientAreaDirty() {
					Windows::markClientAreaObsolete(static_cast<Context *>(this)->handle());
				}

			protected:

				Dispatch() {
					return;
				}

				static INLINE_CODE SignedAddress wmRepaintClientArea(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, repaint);

					auto & context = lookUpUserDataAs<Context>(hWnd);
					context.repaint();

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


		} // namespace Painting


	} // namespace WindowConcepts


} // namespace Windows