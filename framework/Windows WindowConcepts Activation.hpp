namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a default constructor; and
		//	• a static 'wmBeingActivated()' handler for the 'WinAPI::MessageType::windowBeingActivated' message.
		// There is no need to handle window destruction as Windows will always deactivate an active window before it is being
		//	destroyed.
		namespace Activation {


			// Ignores any activation or deactivation.
			template <
				typename Context
			> class Ignore {
			protected:

				static INLINE_CODE SignedAddress wmBeingActivated(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// Tracks activation and deactivation, and offers 'isActive()' to check the state.
			template <
				typename Context
			> class Track {
			public:

				// Whether the window has focus. Consider that this does not necessarily mean input focus.
				bool isActive() const {
#					if defined _DEBUG
						auto const handle = static_cast<Context const *>(this)->handle();
						assert("activation concept and Win32 API out-of-sync", myIsActive == Windows::isActive(handle));
#					endif

					return myIsActive;
				}

			protected:

				static INLINE_CODE SignedAddress wmBeingActivated(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// See MSDN — "WM_ACTIVATE message (Windows)".

					auto & context = lookUpUserDataAs<Context>(hWnd);
					auto const command = WinAPI::bytes0And1Of(wParam);
					if(0u == command) { // 'WA_INACTIVE'?

						context.myIsActive = false;

					} else if(2u >= command) { // 'WA_ACTIVE' or 'WA_CLICKACTIVE'?

						context.myIsActive = true;

					}

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			private:
				bool myIsActive;
			};


			// Tracks activation and deactivation; offers 'isActive()' to check the state; calls the context's 'onActivate()'
			//	and 'onDeactivate()'.
			template <
				typename Context
			> class TrackAndDispatch {
			public:

				// Whether the window has focus. Consider that this does not necessarily mean input focus.
				bool isActive() const {
#					if defined _DEBUG
						auto const handle = static_cast<Context const *>(this)->handle();
						assert("activation concept and Win32 API out-of-sync", myIsActive == Windows::isActive(handle));
#					endif

					return myIsActive;
				}

			protected:

				static INLINE_CODE SignedAddress wmBeingActivated(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// See MSDN — "WM_ACTIVATE message (Windows)".

					STATIC_ASSERT_METHOD_EXISTS(Context, onActivate);
					STATIC_ASSERT_METHOD_EXISTS(Context, onDeactivate);

					auto & context = lookUpUserDataAs<Context>(hWnd);
					auto const command = WinAPI::bytes0And1Of(wParam);
					if(0u == command) { // 'WA_INACTIVE'?

						context.myIsActive = false;
						context.onDeactivate();

					} else if(2u >= command) { // 'WA_ACTIVE' or 'WA_CLICKACTIVE'?

						context.myIsActive = true;
						context.onActivate();

					}

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			private:
				bool myIsActive;
			};


		} // namespace Activation


	} // namespace WindowConcepts


} // namespace Windows