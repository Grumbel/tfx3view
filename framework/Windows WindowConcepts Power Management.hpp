namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a default constructor; and
		//	• a static 'wmPowerEvent()' handler for the 'WinAPI::MessageType::powerStateTransition' message.
		namespace PowerManagement {


			// Ignores power management altogether.
			template <
				typename Context
			> class Ignore {
			protected:

				static INLINE_CODE SignedAddress wmPowerEvent(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// If the system is suspended to stand-by, the window context's 'onPowerSuspend()' is called. Upon resuming,
			//	'onPowerResume()' is called.
			template <
				typename Context
			> class DispatchSuspendAndResume {
			protected:

				// A power state transition occurred, e.g. the system resumes from stand-by. For each event, this message may
				//	arrive multiply (e.g. for resume from stand-by: 1. "transition"; 2. "resume"; 3. "caused by user").
				//	See MSDN — "WM_POWERBROADCAST message (Windows)".
				static INLINE_CODE SignedAddress wmPowerEvent(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onPowerSuspend);
					STATIC_ASSERT_METHOD_EXISTS(Context, onPowerResume);

					auto & context = lookUpUserDataAs<Context>(hWnd);
					if(WinAPI::PowerStateTransition::isSuspending == wParam) {

						context.onPowerSuspend();

					} else if(WinAPI::PowerStateTransition::isResuming == wParam) {

						context.onPowerResume();

					}

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


		} // namespace PowerManagement


	} // namespace WindowConcepts


} // namespace Windows