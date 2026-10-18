#include "Windows RawInput.hpp"


namespace Windows {


	namespace RawInput {


		enum FunctionSwitch {
			none	= 0,
			alt		= 1,
			control	= 2,
			shift	= 4
		};


		// Where does input come from? Keyboard, mouse, HID? Which key, which axis?
		struct Source {
			WinAPI::RawInput::Type		type;
			union {
				struct {
					WinAPI::VirtualKeyCode	virtualKeyCode;
					FunctionSwitch			functionSwitch;
				}						asKeyboard;
				struct {
					UnsignedInt1B			xOrYOrWheel;
				}						asMouse;
				struct {
					UsageID					usageID;
					HIDState const *		toHID;
				}						asHID;
			};

#			if defined _DEBUG
				void assertIsValid() const {
					switch(type) {
						case WinAPI::RawInput::Type::keyboard:
							break;
						case WinAPI::RawInput::Type::mouse:
							assert("bad input source", 3 > asMouse.xOrYOrWheel);
							break;
						case WinAPI::RawInput::Type::hid:
							assert("bad input source", nullptr != asHID.toHID);
							break;
						default:
							UNREACHABLE;
					}
				}
#			endif

		};


		// Maps a discrete source of input to a command, e.g. "if ESC key: abort".
		template <
			typename CommandID // number, enumeration, pointer — whatever you like
		> struct DiscreteMapping {
			Windows::RawInput::Source	source;
			CommandID					command;
		};


		// Processes the 'on key down' ("keyboard make") event for the given discrete command map:
		//		• If the event triggers a command, a pointer to the command returned;
		//		• otherwise, 'nullptr' is returned.
		template <
			typename CommandID
		> CommandID const * onKeyDown(
			WinAPI::VirtualKeyCode const				pressedVirtualKey,
			DiscreteMapping<CommandID> const *			toBegin,
			DiscreteMapping<CommandID> const * const	toEnd
		) {
			// TODO: not that fine maybe
			auto const functionSwitch
				= (wasKeyPressedAtCurrentMessage(WinAPI::VirtualKeyCode::alt    ) ? RawInput::FunctionSwitch::alt     : 0)
				| (wasKeyPressedAtCurrentMessage(WinAPI::VirtualKeyCode::control) ? RawInput::FunctionSwitch::control : 0)
				| (wasKeyPressedAtCurrentMessage(WinAPI::VirtualKeyCode::shift  ) ? RawInput::FunctionSwitch::shift	  : 0);

			while(toBegin < toEnd) {

				if(WinAPI::RawInput::Type::keyboard == toBegin->source.type
				&& pressedVirtualKey == toBegin->source.asKeyboard.virtualKeyCode
				&& functionSwitch == toBegin->source.asKeyboard.functionSwitch
				) {
					return &toBegin->command;
				}

				++toBegin;
			}

			return nullptr;
		}


		// Maps a continuous (polled) source of input to a command, e.g. "while W key: move forward by 0.1".
		// The command is not given explicitly in the structure, but is implied where the class is used.
		struct ContinuousMapping {
			Source	source;
			float	factor;
			bool	invert;

#			if defined _DEBUG
				void assertIsValid() const {
					assert("bad command source", isWithin(-1000.0f, factor, 1000.0f));
					source.assertIsValid();
				}
#			endif

		};


	} // namespace RawInput


	namespace WindowConcepts {


		// Any concept in this namespace must offer:
		//	• a default constructor; and
		//	• a static 'wmRawInput()' handler for the 'WinAPI::MessageType::rawInput' message.
		namespace RawInput {


			// Ignores raw input altogether.
			template <
				typename Context
			> class Ignore {
			protected:

				static INLINE_CODE SignedAddress wmRawInput(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


			// The Win32 API is event-driven. Simulators and other real-time systems, on the other hand, inherently prefer
			//	polling. This makes it necessary to save certain state — for example, to not lose keyboard input. Consider:
			//		• A key is pressed.
			//		• That key is released.
			//		• The simulation performs an iteration and checks if the key is pressed.
			// Without any saved state, keystrokes would have effect on the simulation only if they took longer than a whole
			//	iteration. This is not desired, and therefore, some state must be stored until polling is complete.
			//
			// Since the Win32 API is an asynchroneous system, each of its threads has its own current keyboard and mouse state
			//	which corresponds to the beginning of the thread's message queue. Furthermore, because each thread can be
			//	responsible for feeding many windows, but only one of them is active at a time, the current keyboard and mouse
			//	state will differ for each window. Therefore, the preferred solution is storing keyboard and mouse state for
			//	each window individually.
			//
			// A window using this concept is automatically invoked for
			//		• mouse movement (with sub-pixel accuracy)
			//		• mouse wheel scrolling
			//		• mouse keys being pressed and released
			//		• keyboard keys being pressed and released
			//		• HID buttons being pressed and released
			//		• HID axes being moved.
			//
			template <
				typename Context
			> class DispatchAndBuffer {
			protected:
				// The state of each key on the keyboard, sorted by virtual key codes.
				struct KeyState {
					bool							isCurrentlyDown : 1; // at the end of this windows' message queue
					bool							wasDown			: 1; // at some moment since the last polling
				}								myKeyboardState[256];
				// Raw Input has no sense of the mouse's DPI. According to StackOverflow — "How I can get the “pointer
				//	resolution” (or mouse DPI) on Windows?", Windows hasn't either:
				//
				//		"High DPI mouses actually move the pointer faster so Windows lets the user adjust the mouse sensitivity
				//		 in Control Panel."
				//
				//		"People with high DPI mice have to turn down their mouse sensitivity in Windows and in games that use
				//		 raw input so that the cursor doesn't fly all over the place."
				//
				// To compensate this, we need to mind the mouse sensitivity, too.
				SignedInt4B						myMouseSpeedMultiplier;
				// Accumulated mouse movement for the current frame multiplied by sensitivity.
				SignedInt4B						myMouseAxisDeltas[3];
				Windows::RawInput::HIDStates	myHIDStates;

				DispatchAndBuffer()
					: myKeyboardState() // zero
					, myMouseSpeedMultiplier(SignedInt4B(tryToGetCurrentMouseSpeedMultiplier()))
					, myMouseAxisDeltas() // zero
					, myHIDStates()
				{
				}

				static SignedAddress wmRawInput(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, wmKeyDown);
					STATIC_ASSERT_METHOD_EXISTS(Context, wmKeyUp);
					STATIC_ASSERT_METHOD_EXISTS(Context, onRawCursorMoved);
					STATIC_ASSERT_METHOD_EXISTS(Context, onHIDAxisChange);
					STATIC_ASSERT_METHOD_EXISTS(Context, onHIDButtonDown);
					STATIC_ASSERT_METHOD_EXISTS(Context, onHIDButtonUp);

					auto const toContext = reinterpret_cast<Context *>(getUserDataOf(hWnd));
					assert("someone messed with a window's user data", nullptr != toContext);

					// Retrieve the header of the input data. It will tell which device sent the input, and therefore, what kind
					//	of buffer must be provided for the actual input.
					auto const header = headerOf(WinAPI::RawInput::Handle(lParam));
					if(WinAPI::RawInput::Type::mouse == header.dwType) {
						auto const input = rawInputOf(WinAPI::RawInput::Handle(lParam));

						// Absolute coordinates seem not to occur; the flag may be a side-effect of the structure being bit-
						//	-compatible with other Windows cursor structures. Even MSDN samples ignore it, see "Taking Advantage
						//	of High-Definition Mouse Movement".
						assert("Absolute mouse coordinates never occured to me!", 0 == input.data.mouse.usFlags);
						// The relative mouse movement might be zero if, for example, a button has been clicked without moving
						//	the mouse. We don't want to trigger a mouse event then.
						if(0 != input.data.mouse.lLastX || 0 != input.data.mouse.lLastY) {
							auto const deltaX = input.data.mouse.lLastX * toContext->myMouseSpeedMultiplier;
							auto const deltaY = input.data.mouse.lLastY * toContext->myMouseSpeedMultiplier;
							toContext->myMouseAxisDeltas[0] += deltaX;
							toContext->myMouseAxisDeltas[1] += deltaY;
							toContext->onRawCursorMoved(deltaX, deltaY);
						}

						// Scroll wheel:
						if(0 != (input.data.mouse.usButtonFlags & WinAPI::RawInput::MouseInput::ButtonFlags::mouseWheelMoved)) {
							// "If usButtonFlags is RI_MOUSE_WHEEL, this member is a signed value that specifies the wheel delta."
							auto const delta = -SignedInt2B(input.data.mouse.usButtonData);
							toContext->myMouseAxisDeltas[2] += delta;
							toContext->onScrolled(delta);
						}

						// Left mouse button:
						if(0 != (input.data.mouse.usButtonFlags & WinAPI::RawInput::MouseInput::ButtonFlags::leftMouseButtonDown)) {
							toContext->myKeyboardState[WinAPI::VirtualKeyCode::leftMouseButton].wasDown = true;
							toContext->myKeyboardState[WinAPI::VirtualKeyCode::leftMouseButton].isCurrentlyDown = true;
							toContext->onKeyDown(WinAPI::VirtualKeyCode::leftMouseButton);
						} else if(0 != (input.data.mouse.usButtonFlags & WinAPI::RawInput::MouseInput::ButtonFlags::leftMouseButtonUp)) {
							toContext->myKeyboardState[WinAPI::VirtualKeyCode::leftMouseButton].isCurrentlyDown = false;
							toContext->onKeyUp(WinAPI::VirtualKeyCode::leftMouseButton);
						}

						// Right mouse button:
						if(0 != (input.data.mouse.usButtonFlags & WinAPI::RawInput::MouseInput::ButtonFlags::rightMouseButtonDown)) {
							toContext->myKeyboardState[WinAPI::VirtualKeyCode::rightMouseButton].wasDown = true;
							toContext->myKeyboardState[WinAPI::VirtualKeyCode::rightMouseButton].isCurrentlyDown = true;
							toContext->onKeyDown(WinAPI::VirtualKeyCode::rightMouseButton);
						} else if(0 != (input.data.mouse.usButtonFlags & WinAPI::RawInput::MouseInput::ButtonFlags::rightMouseButtonUp)) {
							toContext->myKeyboardState[WinAPI::VirtualKeyCode::rightMouseButton].isCurrentlyDown = false;
							toContext->onKeyUp(WinAPI::VirtualKeyCode::rightMouseButton);
						}

					} else if(WinAPI::RawInput::Type::keyboard == header.dwType) {
						auto const input = rawInputOf(WinAPI::RawInput::Handle(lParam));

						auto const virtualKeyCode = WinAPI::VirtualKeyCode(input.data.keyboard.VKey & 0xFF);

						if(0 == (input.data.keyboard.flags & 0x1)) { // Pressed?

							// These messages will come in with keyboard repeat rate. There is no way to find out whether the
							//	key is pressed for the first time or repeated without involving previous state.
							if(false == toContext->myKeyboardState[virtualKeyCode].isCurrentlyDown) {
								toContext->myKeyboardState[virtualKeyCode].wasDown = true;
								toContext->myKeyboardState[virtualKeyCode].isCurrentlyDown = true;
								toContext->onKeyDown(virtualKeyCode);
							}

						} else { // Released?

							// Keep the key triggered — otherwise, keys were only triggered when pressed for longer than a
							//	single frame!
							toContext->myKeyboardState[virtualKeyCode].isCurrentlyDown = false;
							toContext->onKeyUp(virtualKeyCode);

						}

					} else if(WinAPI::RawInput::Type::hid == header.dwType) {

						toContext->myHIDStates.update(header.hDevice, WinAPI::RawInput::Handle(lParam));
						toContext->myHIDStates.dispatch(*toContext);

					}

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

				// Evaluates buffered input according to the given command map. The resulting values will be written to the
				//	given array (with NaN for unused values).
				void finishInputPolling(
					UnsignedInt1B const * const							toBeginningOfNumberOfSourcesPerCommand,
					UnsignedInt1B const * const							toEndOfNumberOfSourcesPerCommand,
					Windows::RawInput::ContinuousMapping const * const	toSources,
					Windows::RawInput::ContinuousMapping const * const	toEndOfSources,
					float * const										toValuePerCommand
				) {
					float rawValuePerSource[256];

					// For debug builds: Verify the given arrays are valid.
#					if defined _DEBUG
					{
						auto const expectedNumberOfSources = UnsignedAddress(toEndOfSources - toSources);
						UnsignedAddress actualNumberOfSources = 0;
						for(auto toCount = toBeginningOfNumberOfSourcesPerCommand; toCount < toEndOfNumberOfSourcesPerCommand; ++toCount) {
							actualNumberOfSources += *toCount;
						}
						assert("malformed command list for polling", expectedNumberOfSources == actualNumberOfSources);
						assert("malformed command list for polling", capacityOf(rawValuePerSource) >= actualNumberOfSources);
					}
#					endif

					// We may need to check many keys for whether ALT, CRTL, or SHIFT was pressed simultaneously. Fetch those
					//	states.
					auto const functionSwitch
						= (myKeyboardState[WinAPI::VirtualKeyCode::alt	  ].wasDown ? Windows::RawInput::FunctionSwitch::alt     : 0)
						| (myKeyboardState[WinAPI::VirtualKeyCode::control].wasDown ? Windows::RawInput::FunctionSwitch::control : 0)
						| (myKeyboardState[WinAPI::VirtualKeyCode::shift  ].wasDown ? Windows::RawInput::FunctionSwitch::shift   : 0);

					//	1) For all command sources, read raw input.
					{
						auto toRawValue = toBeginningOf(rawValuePerSource);
						for(auto toSource = toSources; toSource < toEndOfSources; ++toSource, ++toRawValue) {
							switch(toSource->source.type) {
								case WinAPI::RawInput::Type::keyboard:
									if(myKeyboardState[toSource->source.asKeyboard.virtualKeyCode].wasDown
									&& functionSwitch == toSource->source.asKeyboard.functionSwitch
									) {
										*toRawValue = 1.0f;
									} else {
										*toRawValue = Math::Constants<float>::NaN;
									}
									break;
								case WinAPI::RawInput::Type::mouse:
									if(0 != myMouseAxisDeltas[toSource->source.asMouse.xOrYOrWheel]) {
										*toRawValue = float(myMouseAxisDeltas[toSource->source.asMouse.xOrYOrWheel]);
									} else {
										*toRawValue = Math::Constants<float>::NaN;
									}
									break;
								case WinAPI::RawInput::Type::hid:
									*toRawValue = myHIDStates.value(toSource->source.asHID.toHID, toSource->source.asHID.usageID).relativeValue;
									break;
								default:
									UNREACHABLE;
							}
						}
					}

					//	2) For all commands, check if there is valid raw input from any of its sources.
					{
						auto toRawValue = toBeginningOf(rawValuePerSource);
						auto toCommand = toValuePerCommand;
						for(auto toNumberOfSources = toBeginningOfNumberOfSourcesPerCommand;
							toNumberOfSources < toEndOfNumberOfSourcesPerCommand;
							++toNumberOfSources
						) {
							auto const toEndOfRawValues = toRawValue + *toNumberOfSources;
							while(toRawValue < toEndOfRawValues) {
								if(Math::isNumber(*toRawValue)) {
									//	3) If so, filter input from the first valid source for the new value. Otherwise, invalidate the entry.
									Number const sourceIndex = toRawValue - toBeginningOf(rawValuePerSource);
									auto const & source = toSources[sourceIndex];
									if(source.invert) {
										*toCommand = source.factor * (1.0f - *toRawValue);
									} else {
										*toCommand = source.factor * *toRawValue;
									}
									goto found;
								}
								++toRawValue;
							}
							// nothing found; unset
							*toCommand = Math::Constants<float>::NaN;

							found:
								toRawValue = toEndOfRawValues;
								++toCommand;
								continue;
						}
					}

					// 3) Clear keyboard state and accumulated deltas for the next frame.
					finishInputPolling();
				}

				void finishInputPolling() {
					for(auto toKey = toBeginningOf(myKeyboardState); toKey < toEndOf(myKeyboardState); ++toKey) {
						toKey->wasDown = toKey->isCurrentlyDown;
					}
					for(auto toDelta = toBeginningOf(myMouseAxisDeltas); toDelta < toEndOf(myMouseAxisDeltas); ++toDelta) {
						*toDelta = 0;
					}
				}

			};


			template <
				typename Context
			> class DispatchMouseDelta {
			protected:

				DispatchMouseDelta() {
				}

				static SignedAddress wmRawInput(
					WinAPI::WindowHandle const	hWnd,
					WinAPI::MessageType const	uMsg,
					UnsignedAddress const		wParam,
					SignedAddress const			lParam
				) {
					STATIC_ASSERT_METHOD_EXISTS(Context, onRawCursorMoved);

					auto const toContext = reinterpret_cast<Context *>(getUserDataOf(hWnd));
					assert("someone messed with a window's user data", nullptr != toContext);

					// Retrieve the header of the input data. It will tell which device sent the input, and therefore, what kind
					//	of buffer must be provided for the actual input.
					auto const header = headerOf(WinAPI::RawInput::Handle(lParam));
					if(WinAPI::RawInput::Type::mouse == header.dwType) {
						auto const input = rawInputOf(WinAPI::RawInput::Handle(lParam));

						// Absolute coordinates seem not to occur; the flag may be a side-effect of the structure being bit-
						//	-compatible with other Windows cursor structures. Even MSDN samples ignore it, see MSDN on
						//	"Taking Advantage of High-Definition Mouse Movement".
						assert("Absolute mouse coordinates never occured to me!", 0 == input.data.mouse.usFlags);
						// Raw Input has no sense of the mouse's DPI. According to StackOverflow — "How I can get the
						//	“pointer resolution” (or mouse DPI) on Windows?", Windows hasn't either:
						//
						//		"High DPI mouses actually move the pointer faster so Windows lets the user adjust the mouse
						//		 sensitivity in Control Panel."
						//
						//		"People with high DPI mice have to turn down their mouse sensitivity in Windows and in games
						//		 that use raw input so that the cursor doesn't fly all over the place."
						//
						// To compensate this, we need to mind the mouse sensitivity, too.
						// Consider that no (0, 0) deltas are ever sent by Raw Input.
						static SignedInt4B const myMouseSpeedMultiplier = SignedInt4B(Windows::tryToGetCurrentMouseSpeedMultiplier());
						toContext->onRawCursorMoved(
							input.data.mouse.lLastX * myMouseSpeedMultiplier,
							input.data.mouse.lLastY * myMouseSpeedMultiplier
						);

					}

					return defaultWindowProcedure(hWnd, uMsg, wParam, lParam);
				}

			};


		} // namespace RawInput


	} // namespace WindowConcepts


} // namespace Windows