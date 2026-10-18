#pragma once
#include "WinAPI.hpp"



namespace WinAPI {


	namespace RawInput {


		// Usage pages and per-page usages of HID devices. This content is oriented at USB.org's "HID Usage Tables", version
		//	1.12 (2004-10-28).
		enum UsagePage : UnsignedInt2B {
			undefined						= 0x00, // 'HID_USAGE_PAGE_UNDEFINED'
			genericDesktopControls			= 0x01, // 'HID_USAGE_PAGE_GENERIC'
			simulationControls				= 0x02, // 'HID_USAGE_PAGE_SIMULATION'
			virtualRealityControls			= 0x03, // 'HID_USAGE_PAGE_VR'
			sportControls					= 0x04, // 'HID_USAGE_PAGE_SPORT'
			gameControls					= 0x05, // 'HID_USAGE_PAGE_GAME'
			genericDeviceControls			= 0x06,
			keyboards						= 0x07, // 'HID_USAGE_PAGE_KEYBOARD'
			keypads							= keyboards,
			LEDs							= 0x08, // 'HID_USAGE_PAGE_LED'
			button							= 0x09, // 'HID_USAGE_PAGE_BUTTON'
			ordinal							= 0x0A, // 'HID_USAGE_PAGE_ORDINAL'
			telephony						= 0x0B, // 'HID_USAGE_PAGE_TELEPHONY'
			consumer						= 0x0C, // 'HID_USAGE_PAGE_CONSUMER'
			digitizer						= 0x0D, // 'HID_USAGE_PAGE_DIGITIZER'
			PID								= 0x0F,
			unicode							= 0x10, // 'HID_USAGE_PAGE_UNICODE'
			alphanumericDisplay				= 0x14, // 'HID_USAGE_PAGE_ALPHANUMERIC'
			medicalInstruments				= 0x40,
			monitors1						= 0x80,
			monitors2						= 0x81,
			monitors3						= 0x82,
			monitors4						= 0x83,
			power1							= 0x84,
			power2							= 0x85,
			power3							= 0x86,
			power4							= 0x87,
			barCodeScanner					= 0x8C,
			scale							= 0x8D,
			MagneticStripeReadingDevices	= 0x8E,
			cameraControl					= 0x90,
			arcade							= 0x91,
			_number
		};


		enum Usage : UnsignedInt2B {
			generic_pointer					= 0x01, // 'HID_USAGE_GENERIC_POINTER'
			generic_mouse					= 0x02, // 'HID_USAGE_GENERIC_MOUSE'
			generic_joystick				= 0x04, // 'HID_USAGE_GENERIC_JOYSTICK'
			generic_gamePad					= 0x05, // 'HID_USAGE_GENERIC_GAMEPAD'
			generic_keyboard				= 0x06, // 'HID_USAGE_GENERIC_KEYBOARD'
			generic_keypad					= 0x07, // 'HID_USAGE_GENERIC_KEYPAD'
			generic_multiAxisController		= 0x08,
			generic_tabletPCSystemControls	= 0x09,
			generic_x						= 0x30, // 'HID_USAGE_GENERIC_X'
			generic_y						= 0x31, // 'HID_USAGE_GENERIC_Y'
			generic_z						= 0x32, // 'HID_USAGE_GENERIC_Z'
			generic_rX						= 0x33, // 'HID_USAGE_GENERIC_RX'
			generic_rY						= 0x34, // 'HID_USAGE_GENERIC_RY'
			generic_rZ						= 0x35, // 'HID_USAGE_GENERIC_RZ'
			generic_slider					= 0x36, // 'HID_USAGE_GENERIC_SLIDER'
			generic_dial					= 0x37, // 'HID_USAGE_GENERIC_DIAL'
			generic_wheel					= 0x38, // 'HID_USAGE_GENERIC_WHEEL'
			generic_hatSwitch				= 0x39, // 'HID_USAGE_GENERIC_HATSWITCH'
			generic_countedBuffer			= 0x3A, // 'HID_USAGE_GENERIC_COUNTED_BUFFER'
			generic_byteCount				= 0x3B, // 'HID_USAGE_GENERIC_BYTE_COUNT'
			generic_motionWakeup			= 0x3C, // 'HID_USAGE_GENERIC_MOTION_WAKEUP'
			generic_start					= 0x3D,
			generic_select					= 0x3E,
			generic_vX						= 0x40, // 'HID_USAGE_GENERIC_VX'
			generic_vY						= 0x41, // 'HID_USAGE_GENERIC_VY'
			generic_vZ						= 0x42, // 'HID_USAGE_GENERIC_VZ'
			generic_vbrX					= 0x43, // 'HID_USAGE_GENERIC_VBRX'
			generic_vbrY					= 0x44, // 'HID_USAGE_GENERIC_VBRY'
			generic_vbrZ					= 0x45, // 'HID_USAGE_GENERIC_VBRZ'
			generic_vNo						= 0x46, // 'HID_USAGE_GENERIC_VNO'
			generic_featureNotification		= 0x47,
			generic_resolutionMultiplier	= 0x48,
			generic_systemControl			= 0x80, // 'HID_USAGE_GENERIC_SYSTEM_CTL'
			generic_systemPowerDown			= 0x81, // 'HID_USAGE_GENERIC_SYSCTL_POWER'
			generic_systemSleep				= 0x82, // 'HID_USAGE_GENERIC_SYSCTL_SLEEP'
			generic_systemWakeUp			= 0x83, // 'HID_USAGE_GENERIC_SYSCTL_WAKE'
			generic_systemContextMenu		= 0x84, // 'HID_USAGE_GENERIC_SYSCTL_CONTEXT_MENU'
			generic_systemMainMenu			= 0x85, // 'HID_USAGE_GENERIC_SYSCTL_MAIN_MENU'
			generic_systemAppMenu			= 0x86, // 'HID_USAGE_GENERIC_SYSCTL_APP_MENU'
			generic_systemMenuHelp			= 0x87, // 'HID_USAGE_GENERIC_SYSCTL_HELP_MENU'
			generic_systemMenuExit			= 0x88, // 'HID_USAGE_GENERIC_SYSCTL_MENU_EXIT'
			generic_systemMenuSelect		= 0x89, // 'HID_USAGE_GENERIC_SYSCTL_MENU_SELECT'
			generic_systemMenuRight			= 0x8A, // 'HID_USAGE_GENERIC_SYSCTL_MENU_RIGHT'
			generic_systemMenuLeft			= 0x8B, // 'HID_USAGE_GENERIC_SYSCTL_MENU_LEFT'
			generic_systemMenuUp			= 0x8C, // 'HID_USAGE_GENERIC_SYSCTL_MENU_UP'
			generic_systemMenuDown			= 0x8D, // 'HID_USAGE_GENERIC_SYSCTL_MENU_DOWN'
			generic_systemColdRestart		= 0x8E,
			generic_systemWarmRestart		= 0x8F,

			simulation_flightSimulationDevice		= 0x01,
			simulation_automobileSImulationDevice	= 0x02,
			simulation_tankSimulationDevice			= 0x03,
			simulation_spaceshipSimulationDevice	= 0x04,
			simulation_submarineSimulationDevice	= 0x05,
			simulation_sailingSimulationDevice		= 0x06,
			simulation_motorcycleSimulationDevice	= 0x07,
			simulation_sportsSimulationDevice		= 0x08,
			simulation_airplaneSimulationDevice		= 0x09,
			simulation_helicopterSimulationDevice	= 0x0A,
			simulation_magicCarpetSimulationDevice	= 0x0B,
			simulation_bicycleSimulationDevice		= 0x0C,
			simulation_flightControlStick			= 0x20,
			simulation_flightStick					= 0x21,
			simulation_cyclicControl				= 0x22,
			simulation_cyclicTrim					= 0x23,
			simulation_flightYoke					= 0x24,
			simulation_trackControl					= 0x25,
			simulation_aileron						= 0xB0,
			simulation_aileronTrim					= 0xB1,
			simulation_antiTorqueControl			= 0xB2,
			simulation_autopilotEnable				= 0xB3,
			simulation_chaffRelease					= 0xB4,
			simulation_collectiveControl			= 0xB5,
			simulation_diveBrake					= 0xB6,
			simulation_electronicCountermeasures	= 0xB7,
			simulation_elevator						= 0xB8,
			simulation_elevatorTrim					= 0xB9,
			simulation_rudder						= 0xBA, // 'HID_USAGE_SIMULATION_RUDDER'
			simulation_throttle						= 0xBB, // 'HID_USAGE_SIMULATION_THROTTLE'
			simulation_flightCommunications			= 0xBC,
			simulation_flareRelease					= 0xBD,
			simulation_landingGear					= 0xBE,
			simulation_toeBrake						= 0xBF,
			simulation_trigger						= 0xC0,
			simulation_weaponsArm					= 0xC1,
			simulation_weaponsSelect				= 0xC2,
			simulation_wingFlaps					= 0xC3,
			simulation_accelerator					= 0xC4,
			simulation_brake						= 0xC5,
			simulation_clutch						= 0xC6,
			simulation_shifter						= 0xC7,
			simulation_steering						= 0xC8,
			simulation_turretDirection				= 0xC9,
			simulation_barrelElevation				= 0xCA,
			simulation_divePlane					= 0xCB,
			simulation_ballast						= 0xCC,
			simulation_bicycleCrank					= 0xCD,
			simulation_handleBars					= 0xCE,
			simulation_frontBrake					= 0xCF,
			simulation_rearBrake					= 0xD0,

			keyboard_noEvent		= 0x00, // 'HID_USAGE_KEYBOARD_NOEVENT'
			keyboard_rollOver		= 0x01, // 'HID_USAGE_KEYBOARD_ROLLOVER'
			keyboard_postFail		= 0x02, // 'HID_USAGE_KEYBOARD_POSTFAIL'
			keyboard_undefined		= 0x03, // 'HID_USAGE_KEYBOARD_UNDEFINED'
			keyboard_aA				= 0x04, // 'HID_USAGE_KEYBOARD_aA'
			keyboard_bB				= 0x05,
			keyboard_cC				= 0x06,
			keyboard_dD				= 0x07,
			keyboard_eE				= 0x08,
			keyboard_fF				= 0x09,
			keyboard_gG				= 0x0A,
			keyboard_hH				= 0x0B,
			keyboard_iI				= 0x0C,
			keyboard_jJ				= 0x0D,
			keyboard_kK				= 0x0E,
			keyboard_lL				= 0x0F,
			keyboard_mM				= 0x10,
			keyboard_nN				= 0x11,
			keyboard_oO				= 0x12,
			keyboard_pP				= 0x13,
			keyboard_qQ				= 0x14,
			keyboard_rR				= 0x15,
			keyboard_sS				= 0x16,
			keyboard_tT				= 0x17,
			keyboard_uU				= 0x18,
			keyboard_vV				= 0x19,
			keyboard_wW				= 0x1A,
			keyboard_xX				= 0x1B,
			keyboard_yY				= 0x1C,
			keyboard_zZ				= 0x1D, // 'HID_USAGE_KEYBOARD_zZ'
			keyboard_one			= 0x1E, // 'HID_USAGE_KEYBOARD_ONE'
			keyboard_two			= 0x1F,
			keyboard_three			= 0x20,
			keyboard_four			= 0x21,
			keyboard_five			= 0x22,
			keyboard_six			= 0x23,
			keyboard_seven			= 0x24,
			keyboard_eight			= 0x25,
			keyboard_nine			= 0x26,
			keyboard_zero			= 0x27, // 'HID_USAGE_KEYBOARD_ZERO'
			keyboard_leftControl	= 0xE0, // 'HID_USAGE_KEYBOARD_LCTRL'
			keyboard_leftShift		= 0xE1, // 'HID_USAGE_KEYBOARD_LSHFT'
			keyboard_leftAlt		= 0xE2, // 'HID_USAGE_KEYBOARD_LALT'
			keyboard_leftGUI		= 0xE3, // 'HID_USAGE_KEYBOARD_LGUI'
			keyboard_rightControl	= 0xE4, // 'HID_USAGE_KEYBOARD_RCTRL'
			keyboard_rightShift		= 0xE5, // 'HID_USAGE_KEYBOARD_RSHFT'
			keyboard_rightALT		= 0xE6, // 'HID_USAGE_KEYBOARD_RGUI'
			keyboard_rightGUI		= 0xE7, // 'HID_USAGE_KEYBOARD_RALT'
			keyboard_scrollLock		= 0x47, // 'HID_USAGE_KEYBOARD_SCROLL_LOCK'
			keyboard_numberLock		= 0x53, // 'HID_USAGE_KEYBOARD_NUM_LOCK'
			keyboard_capsLock		= 0x39, // 'HID_USAGE_KEYBOARD_CAPS_LOCK'
			keyboard_f1				= 0x3A, // 'HID_USAGE_KEYBOARD_F1'
			keyboard_f2				= 0x3B,
			keyboard_f3				= 0x3C,
			keyboard_f4				= 0x3D,
			keyboard_f5				= 0x3E,
			keyboard_f6				= 0x3F,
			keyboard_f7				= 0x40,
			keyboard_f8				= 0x41,
			keyboard_f9				= 0x42,
			keyboard_f10			= 0x43,
			keyboard_f11			= 0x44,
			keyboard_f12			= 0x45, // 'HID_USAGE_KEYBOARD_F12'
			keyboard_return			= 0x28, // 'HID_USAGE_KEYBOARD_RETURN'
			keyboard_escape			= 0x29, // 'HID_USAGE_KEYBOARD_ESCAPE'
			keyboard_delete			= 0x2A, // 'HID_USAGE_KEYBOARD_DELETE'
			keyboard_printScreen	= 0x46, // 'HID_USAGE_KEYBOARD_PRINT_SCREEN'

			button_1	= 0x01,
			button_2	= 0x02,
			button_3	= 0x03,
			button_4	= 0x04,
			button_5	= 0x05,
			button_6	= 0x06,
			button_7	= 0x07,
			button_8	= 0x08,
			button_9	= 0x09,
			button_10	= 0x0A,
			button_11	= 0x0B,
			button_12	= 0x0C,
			// add more buttons if needed

		};


		// The handle of one or more blocks of raw input.
		typedef struct KernelRawInput * Handle; // 'HRAWINPUT'


		namespace DeviceFlags {
			UnsignedInt4B const remove			= 0x00000001; // 'RIDEV_REMOVE'
			UnsignedInt4B const exclude			= 0x00000010; // 'RIDEV_EXCLUDE'
			UnsignedInt4B const pageOnly		= 0x00000020; // 'RIDEV_PAGEONLY'
			UnsignedInt4B const noLegacy		= 0x00000030; // 'RIDEV_NOLEGACY'
			UnsignedInt4B const inputSink		= 0x00000100; // 'RIDEV_INPUTSINK'
			UnsignedInt4B const captureMouse	= 0x00000200 | noLegacy; // 'RIDEV_CAPTUREMOUSE'
			UnsignedInt4B const noHotKeys		= 0x00000200; // 'RIDEV_NOHOTKEYS'
			UnsignedInt4B const applicationKeys	= 0x00000400; // 'RIDEV_APPKEYS'
		}


		// 'RAWINPUTDEVICE'
		struct Device {
			UsagePage		usUsagePage;
			Usage			usUsage;
			UnsignedInt4B	dwFlags;
			WindowHandle	hwndTarget;
		};

		// Tries to listen to the given devices. Returns 'true' on success. The according window will then start receiving
		//	'WM_INPUT' messages.
		bool tryToListenTo(
			Device const * toBeginning,
			Device const * toEnd
		);


		// 'HANDLE'
		typedef struct KernelDevice * DeviceHandle;


		// 'RIM_*' constants
		enum Type : UnsignedInt4B { // !RECONSIDER! 'enum class' when Visual Studio 2010 is abandoned
			mouse		= 0,
			keyboard	= 1,
			hid			= 2
		};


		// 'RAWINPUTHEADER'
		struct Header {
			Type			dwType;
			UnsignedInt4B	dwSize;
			DeviceHandle	hDevice;
			UnsignedAddress	wParam;
		};

		// Retrieves the header of a block of raw input.
		Header const headerOf(
			Handle
		);


		// 'RAWMOUSE'
		struct MouseInput {

			// The mouse indicator flags.
			struct Flags {
				static UnsignedInt2B const relativeMovement			= 0x0000; // 'MOUSE_MOVE_RELATIVE'
				static UnsignedInt2B const absoluteMovement			= 0x0001; // 'MOUSE_MOVE_ABSOLUTE'
				static UnsignedInt2B const virtualDesktopCoordinates= 0x0002; // 'MOUSE_VIRTUAL_DESKTOP
				static UnsignedInt2B const attributesChanged		= 0x0004; // 'MOUSE_ATTRIBUTES_CHANGED'
				static UnsignedInt2B const noncoalesced				= 0x0008; // 'MOUSE_MOVE_NOCOALESCE' (Vista or higher)
			};
			UnsignedInt2B usFlags;

			// The transition state of the mouse buttons.
			struct ButtonFlags {
				static UnsignedInt2B const leftMouseButtonDown		= 0x0001; // 'RI_MOUSE_LEFT_BUTTON_DOWN'
				static UnsignedInt2B const leftMouseButtonUp		= 0x0002; // 'RI_MOUSE_LEFT_BUTTON_UP'
				static UnsignedInt2B const rightMouseButtonDown		= 0x0004; // 'RI_MOUSE_RIGHT_BUTTON_DOWN'
				static UnsignedInt2B const rightMouseButtonUp		= 0x0008; // 'RI_MOUSE_RIGHT_BUTTON_UP'
				static UnsignedInt2B const middleMouseButtonDown	= 0x0010; // 'RI_MOUSE_MIDDLE_BUTTON_DOWN'
				static UnsignedInt2B const middleMouseButtonUp		= 0x0020; // 'RI_MOUSE_MIDDLE_BUTTON_UP'
				static UnsignedInt2B const mouseButton4Down			= 0x0040; // 'RI_MOUSE_BUTTON_4_DOWN'
				static UnsignedInt2B const mouseButton4Up			= 0x0080; // 'RI_MOUSE_BUTTON_4_UP'
				static UnsignedInt2B const mouseButton5Down			= 0x0100; // 'RI_MOUSE_BUTTON_5_DOWN'
				static UnsignedInt2B const mouseButton5Up			= 0x0200; // 'RI_MOUSE_BUTTON_5_UP'
				static UnsignedInt2B const mouseWheelMoved			= 0x0400; // 'RI_MOUSE_WHEEL'
			};
			UnsignedInt2B _unusedPadding;
			UnsignedInt2B usButtonFlags;
			UnsignedInt2B usButtonData; // signed mouse wheel delta if 'usFlags & Flags::mouseWheelMoved'

			// The raw state of the mouse buttons.
			UnsignedInt4B	ulRawButtons;
			// The signed relative or absolute motion in the X direction.
			SignedInt4B		lLastX;
			// The signed relative or absolute motion in the Y direction.
			SignedInt4B		lLastY;
			// Device-specific additional information for the event.
			UnsignedInt4B	ulExtraInformation;
		};


		// 'RAWKEYBOARD'
		struct KeyboardInput {

			// The "make" scan code (key depression).
			static UnsignedInt2B const overrunMakeCode = 0xFF;
			UnsignedInt2B MakeCode;

			// The flags field indicates a "break" (key release) and other miscellaneous scan code information.
			enum Flags : UnsignedInt2B { // !RECONSIDER! 'enum class' when Visual Studio 2010 is abandoned
				make			= 0x00,
				break_			= 0x01,
				E0				= 0x02,
				E1				= 0x04,
				termsrvSetLED	= 0x08,
				termsrvShadow	= 0x10
			};
			UnsignedInt2B flags;
			UnsignedInt2B Reserved;

			// Windows message compatible information.
			UnsignedInt2B VKey;
			UnsignedInt4B Message;

			// Device-specific additional information for the event.
			UnsignedInt4B ExtraInformation;
		};


		// 'RAWHID'
		struct HIDInput {
			UnsignedInt4B	dwSizeHid;    // byte size of each report
			UnsignedInt4B	dwCount;      // number of input packed
			Byte			bRawData[];
		};


		// 'RAWINPUT'
		struct RawInput {
			Header		header;
			union {
				MouseInput		mouse;
				KeyboardInput	keyboard;
				HIDInput		hid;
			}			data;
		};

		// Retrieves a block of raw input from the given handle.
		RawInput const rawInputOf(
			Handle
		);


	} // namespace RawInput


} // namespace WinAPI