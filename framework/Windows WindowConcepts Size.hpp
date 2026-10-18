namespace Windows {


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a constructor without any arguments, and
		//	• a static 'wmCheckProposedSize()' handler for the 'WinAPI::MessageType::checkProposedWindowSize' message; and
		//	• a static 'wmWindowSizeChanged()' handler for the 'WinAPI::MessageType::windowSizeChanged' message.
		namespace Size {


			// Offers 'showState()' and 'clientDimensions()'. Calls the context's 'correctProposedWindowSize()', 'onMinimize()',
			//	and 'onRestoreOrResize()'.
			template <
				typename Context
			> class DispatchAndTrack {
			public:

				ShowState showState() const {
#					if defined _DEBUG
						auto const handle = static_cast<Context const *>(this)->handle();
						bool const isMinimized = Windows::isMinimized(handle);
						bool const isMaximized = Windows::isMaximized(handle);
						bool const isVisible = Windows::isVisible(handle);
						if(ShowState::minimized == myShowState) {
							assert("size concept out-of-sync with Win32 API", true == isMinimized && false == isMaximized && true == isVisible);
						} else if(ShowState::maximized == myShowState) {
							assert("size concept out-of-sync with Win32 API", false == isMinimized && true == isMaximized && true == isVisible);
						} else if(ShowState::normal == myShowState) {
							assert("size concept out-of-sync with Win32 API", false == isMinimized && false == isMaximized && true == isVisible);
						} else {
							assert("size concept out-of-sync with Win32 API", false == isMinimized && false == isMaximized && false == isVisible);
						}
#					endif
					return myShowState;
				}

				WindowDimensions const & clientDimensions() const {
					return myClientDimensions;
				}

			protected:

				DispatchAndTrack()
					: myShowState(ShowState::invisible)
					, myClientDimensions() // Default Initialization for POD is Zero Initialization
				{
				}

				static INLINE_CODE SignedAddress wmCheckProposedSize(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// See MSDN — "MINMAXINFO structure (Windows)" and "WM_GETMINMAXINFO message (Windows)".

					STATIC_ASSERT_METHOD_EXISTS(Context, correctProposedWindowSize);
					assert("invalid 'WM_GETMINMAXINFO' lParam", nullptr != reinterpret_cast<WinAPI::MinMaxInfo *>(lParam));

					// This is the very first message ever sent to a window, so it is well possible no context is set yet. In
					//	this case, just return the default window procedure.
					auto const toContextOrNull = reinterpret_cast<Context *>(getUserDataOf(hWnd));
					if(nullptr == toContextOrNull) {
						return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
					}

					toContextOrNull->correctProposedWindowSize(*reinterpret_cast<WinAPI::MinMaxInfo *>(lParam));

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				static INLINE_CODE void wmWindowCreationBegins(
					WinAPI::WindowCreationParameters const & parameters
				) {
					// See MSDN — "WM_NCCREATE message (Windows)".

					auto const toContext = reinterpret_cast<Context *>(parameters.lpCreateParams);
					assert("the window context class requires a context", nullptr != toContext);

					toContext->myClientDimensions.widthInPixels  = UnsignedInt4B(parameters.cx);
					toContext->myClientDimensions.heightInPixels = UnsignedInt4B(parameters.cy);

				}

				static INLINE_CODE SignedAddress wmWindowSizeChanged(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					// See MSDN — "WM_SIZE message (Windows)". Sent in a modal loop; normal window activity resumes when sizing
					//	is finished.

					STATIC_ASSERT_METHOD_EXISTS(Context, onRestoreOrResize);
					STATIC_ASSERT_METHOD_EXISTS(Context, onMinimize);
					STATIC_ASSERT_METHOD_EXISTS(Context, onMaximize);

					auto & context = lookUpUserDataAs<Context>(hWnd);
					auto const oldClientDimensions = context.myClientDimensions;
					switch(wParam) {

						case 0u: // 'SIZE_RESTORED'
							context.myClientDimensions.widthInPixels  = WinAPI::bytes0And1Of(UnsignedAddress(lParam));
							context.myClientDimensions.heightInPixels = WinAPI::bytes2And3Of(UnsignedAddress(lParam));
							context.myShowState = ShowState::normal;
							if(context.myIsDelegationAllowed) {
								context.onRestoreOrResize(oldClientDimensions);
							}
							break;

						case 1u: // 'SIZE_MINIMIZED'
							context.onMinimize();
							context.myShowState = ShowState::minimized;
							break;

						case 2u: // 'SIZE_MAXIMIZED'
							context.myClientDimensions.widthInPixels  = WinAPI::bytes0And1Of(UnsignedAddress(lParam));
							context.myClientDimensions.heightInPixels = WinAPI::bytes2And3Of(UnsignedAddress(lParam));
							context.myShowState = ShowState::maximized;
							if(context.myIsDelegationAllowed) {
								context.onMaximize(oldClientDimensions);
							}
							break;

						case 3u: // 'SIZE_MAXSHOW'
						case 4u: // 'SIZE_MAXHIDE'
							break;

#						if defined _DEBUG
							// Microsoft has extended the window manager. In debug builds, we'd like to know about the new
							//	message type. In release builds, just pass it on to the default window procedure and hope that
							//	it works.
							default:
								UNREACHABLE;
#						endif
					}

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			private:
				ShowState			myShowState;
				// The same as what 'GetClientRect()' returns. Since these values are automatically received by the window procedure,
				//	they are cached locally instead of going through the WinAPI every time they're needed.
				WindowDimensions	myClientDimensions;
			};


		} // namespace Size


	} // namespace WindowConcepts


} // namespace Windows