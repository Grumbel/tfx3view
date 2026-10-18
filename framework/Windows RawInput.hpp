#pragma once
#include "WinAPI RawInput.hpp"



namespace Windows {


	namespace RawInput {


		enum UsageID : UnsignedInt2B {
			undefined							= 0x0000, // 'HID_USAGE_PAGE_UNDEFINED'
			// 'HID_USAGE_PAGE_GENERIC'
			generic_x							= 0x0130, // 'HID_USAGE_GENERIC_X'
			generic_y							= 0x0131, // 'HID_USAGE_GENERIC_Y'
			generic_z							= 0x0132, // 'HID_USAGE_GENERIC_Z'
			generic_rX							= 0x0133, // 'HID_USAGE_GENERIC_RX'
			generic_rY							= 0x0134, // 'HID_USAGE_GENERIC_RY'
			generic_rZ							= 0x0135, // 'HID_USAGE_GENERIC_RZ'
			generic_slider						= 0x0136, // 'HID_USAGE_GENERIC_SLIDER'
			generic_dial						= 0x0137, // 'HID_USAGE_GENERIC_DIAL'
			generic_wheel						= 0x0138, // 'HID_USAGE_GENERIC_WHEEL'
			generic_hatSwitch					= 0x0139, // 'HID_USAGE_GENERIC_HATSWITCH'
			generic_countedBuffer				= 0x013A, // 'HID_USAGE_GENERIC_COUNTED_BUFFER'
			generic_byteCount					= 0x013B, // 'HID_USAGE_GENERIC_BYTE_COUNT'
			generic_motionWakeup				= 0x013C, // 'HID_USAGE_GENERIC_MOTION_WAKEUP'
			generic_start						= 0x013D,
			generic_select						= 0x013E,
			generic_vX							= 0x0140, // 'HID_USAGE_GENERIC_VX'
			generic_vY							= 0x0141, // 'HID_USAGE_GENERIC_VY'
			generic_vZ							= 0x0142, // 'HID_USAGE_GENERIC_VZ'
			generic_vbrX						= 0x0143, // 'HID_USAGE_GENERIC_VBRX'
			generic_vbrY						= 0x0144, // 'HID_USAGE_GENERIC_VBRY'
			generic_vbrZ						= 0x0145, // 'HID_USAGE_GENERIC_VBRZ'
			generic_vNo							= 0x0146, // 'HID_USAGE_GENERIC_VNO'
			generic_featureNotification			= 0x0147,
			generic_resolutionMultiplier		= 0x0148,
			generic_systemControl				= 0x0180, // 'HID_USAGE_GENERIC_SYSTEM_CTL'
			generic_systemPowerDown				= 0x0181, // 'HID_USAGE_GENERIC_SYSCTL_POWER'
			generic_systemSleep					= 0x0182, // 'HID_USAGE_GENERIC_SYSCTL_SLEEP'
			generic_systemWakeUp				= 0x0183, // 'HID_USAGE_GENERIC_SYSCTL_WAKE'
			generic_systemContextMenu			= 0x0184, // 'HID_USAGE_GENERIC_SYSCTL_CONTEXT_MENU'
			generic_systemMainMenu				= 0x0185, // 'HID_USAGE_GENERIC_SYSCTL_MAIN_MENU'
			generic_systemAppMenu				= 0x0186, // 'HID_USAGE_GENERIC_SYSCTL_APP_MENU'
			generic_systemMenuHelp				= 0x0187, // 'HID_USAGE_GENERIC_SYSCTL_HELP_MENU'
			generic_systemMenuExit				= 0x0188, // 'HID_USAGE_GENERIC_SYSCTL_MENU_EXIT'
			generic_systemMenuSelect			= 0x0189, // 'HID_USAGE_GENERIC_SYSCTL_MENU_SELECT'
			generic_systemMenuRight				= 0x018A, // 'HID_USAGE_GENERIC_SYSCTL_MENU_RIGHT'
			generic_systemMenuLeft				= 0x018B, // 'HID_USAGE_GENERIC_SYSCTL_MENU_LEFT'
			generic_systemMenuUp				= 0x018C, // 'HID_USAGE_GENERIC_SYSCTL_MENU_UP'
			generic_systemMenuDown				= 0x018D, // 'HID_USAGE_GENERIC_SYSCTL_MENU_DOWN'
			generic_systemColdRestart			= 0x018E,
			generic_systemWarmRestart			= 0x018F,
			// 'HID_USAGE_PAGE_SIMULATION'
			simulation_aileron					= 0x02B0,
			simulation_aileronTrim				= 0x02B1,
			simulation_antiTorqueControl		= 0x02B2,
			simulation_autopilotEnable			= 0x02B3,
			simulation_chaffRelease				= 0x02B4,
			simulation_collectiveControl		= 0x02B5,
			simulation_diveBrake				= 0x02B6,
			simulation_electronicCountermeasures= 0x02B7,
			simulation_elevator					= 0x02B8,
			simulation_elevatorTrim				= 0x02B9,
			simulation_rudder					= 0x02BA, // 'HID_USAGE_SIMULATION_RUDDER'
			simulation_throttle					= 0x02BB, // 'HID_USAGE_SIMULATION_THROTTLE'
			simulation_flightCommunications		= 0x02BC,
			simulation_flareRelease				= 0x02BD,
			simulation_landingGear				= 0x02BE,
			simulation_toeBrake					= 0x02BF,
			simulation_trigger					= 0x02C0,
			simulation_weaponsArm				= 0x02C1,
			simulation_weaponsSelect			= 0x02C2,
			simulation_wingFlaps				= 0x02C3,
			simulation_accelerator				= 0x02C4,
			simulation_brake					= 0x02C5,
			simulation_clutch					= 0x02C6,
			simulation_shifter					= 0x02C7,
			simulation_steering					= 0x02C8,
			simulation_turretDirection			= 0x02C9,
			simulation_barrelElevation			= 0x02CA,
			simulation_divePlane				= 0x02CB,
			simulation_ballast					= 0x02CC,
			simulation_bicycleCrank				= 0x02CD,
			simulation_handleBars				= 0x02CE,
			simulation_frontBrake				= 0x02CF,
			simulation_rearBrake				= 0x02D0,
			// HID_USAGE_PAGE_KEYBOARD
			keyboard_noEvent					= 0x0700, // 'HID_USAGE_KEYBOARD_NOEVENT'
			keyboard_rollOver					= 0x0701, // 'HID_USAGE_KEYBOARD_ROLLOVER'
			keyboard_postFail					= 0x0702, // 'HID_USAGE_KEYBOARD_POSTFAIL'
			keyboard_undefined					= 0x0703, // 'HID_USAGE_KEYBOARD_UNDEFINED'
			keyboard_aA							= 0x0704, // 'HID_USAGE_KEYBOARD_aA'
			keyboard_bB							= 0x0705,
			keyboard_cC							= 0x0706,
			keyboard_dD							= 0x0707,
			keyboard_eE							= 0x0708,
			keyboard_fF							= 0x0709,
			keyboard_gG							= 0x070A,
			keyboard_hH							= 0x070B,
			keyboard_iI							= 0x070C,
			keyboard_jJ							= 0x070D,
			keyboard_kK							= 0x070E,
			keyboard_lL							= 0x070F,
			keyboard_mM							= 0x0710,
			keyboard_nN							= 0x0711,
			keyboard_oO							= 0x0712,
			keyboard_pP							= 0x0713,
			keyboard_qQ							= 0x0714,
			keyboard_rR							= 0x0715,
			keyboard_sS							= 0x0716,
			keyboard_tT							= 0x0717,
			keyboard_uU							= 0x0718,
			keyboard_vV							= 0x0719,
			keyboard_wW							= 0x071A,
			keyboard_xX							= 0x071B,
			keyboard_yY							= 0x071C,
			keyboard_zZ							= 0x071D, // 'HID_USAGE_KEYBOARD_zZ'
			keyboard_one						= 0x071E, // 'HID_USAGE_KEYBOARD_ONE'
			keyboard_two						= 0x071F,
			keyboard_three						= 0x0720,
			keyboard_four						= 0x0721,
			keyboard_five						= 0x0722,
			keyboard_six						= 0x0723,
			keyboard_seven						= 0x0724,
			keyboard_eight						= 0x0725,
			keyboard_nine						= 0x0726,
			keyboard_zero						= 0x0727, // 'HID_USAGE_KEYBOARD_ZERO'
			keyboard_leftControl				= 0x07E0, // 'HID_USAGE_KEYBOARD_LCTRL'
			keyboard_leftShift					= 0x07E1, // 'HID_USAGE_KEYBOARD_LSHFT'
			keyboard_leftAlt					= 0x07E2, // 'HID_USAGE_KEYBOARD_LALT'
			keyboard_leftGUI					= 0x07E3, // 'HID_USAGE_KEYBOARD_LGUI'
			keyboard_rightControl				= 0x07E4, // 'HID_USAGE_KEYBOARD_RCTRL'
			keyboard_rightShift					= 0x07E5, // 'HID_USAGE_KEYBOARD_RSHFT'
			keyboard_rightALT					= 0x07E6, // 'HID_USAGE_KEYBOARD_RGUI'
			keyboard_rightGUI					= 0x07E7, // 'HID_USAGE_KEYBOARD_RALT'
			keyboard_scrollLock					= 0x0747, // 'HID_USAGE_KEYBOARD_SCROLL_LOCK'
			keyboard_numberLock					= 0x0753, // 'HID_USAGE_KEYBOARD_NUM_LOCK'
			keyboard_capsLock					= 0x0739, // 'HID_USAGE_KEYBOARD_CAPS_LOCK'
			keyboard_f1							= 0x073A, // 'HID_USAGE_KEYBOARD_F1'
			keyboard_f2							= 0x073B,
			keyboard_f3							= 0x073C,
			keyboard_f4							= 0x073D,
			keyboard_f5							= 0x073E,
			keyboard_f6							= 0x073F,
			keyboard_f7							= 0x0740,
			keyboard_f8							= 0x0741,
			keyboard_f9							= 0x0742,
			keyboard_f10						= 0x0743,
			keyboard_f11						= 0x0744,
			keyboard_f12						= 0x0745, // 'HID_USAGE_KEYBOARD_F12'
			keyboard_return						= 0x0728, // 'HID_USAGE_KEYBOARD_RETURN'
			keyboard_escape						= 0x0729, // 'HID_USAGE_KEYBOARD_ESCAPE'
			keyboard_delete						= 0x072A, // 'HID_USAGE_KEYBOARD_DELETE'
			keyboard_printScreen				= 0x0746, // 'HID_USAGE_KEYBOARD_PRINT_SCREEN'
			// 'HID_USAGE_PAGE_BUTTON'
			button_1							= 0x0901,
			button_2							= 0x0902,
			button_3							= 0x0903,
			button_4							= 0x0904,
			button_5							= 0x0905,
			button_6							= 0x0906,
			button_7							= 0x0907,
			button_8							= 0x0908,
			button_9							= 0x0909,
			button_10							= 0x090A,
			button_11							= 0x090B,
			button_12							= 0x090C, // add more buttons if needed
		};

		UsageID usageIdFrom(
			WinAPI::RawInput::UsagePage,
			WinAPI::RawInput::Usage
		);

		WinAPI::RawInput::UsagePage usagePageOf(
			UsageID
		);

		WinAPI::RawInput::Usage usageOf(
			UsageID
		);


		struct HID;


		class HIDState;


		class HIDs {
		friend class HIDStates;
		public:

			// Enumerates all HIDs attached to the system and prepares their input processing.
			HIDs();

			HID const * toBeginning() const;
			HID const * toEnd() const;

			~HIDs() NOEXCEPT;

		private:
			Range<HID> myHIDs;
		};



		class HIDStates
			: NonCopyAssignable
		{
		public:

			HIDStates();

			// Returns the first device to offer a control of the given usage page and usage, or 'nullptr' if none of the HIDs
			//	supports it.
			HIDState const * have(
				UsageID
			) const;

			struct Value {
				float relativeValue;
				float physicalMinimum;
				float physicalRange;
			};
			// Returns the value of given usage by the given HID.
			// Before calling this function, you must have verified that the HID implements the usage via 'have()'.
			Value const value(
				HIDState const *,
				UsageID
			) const;

			// Informs the given device of raw input.
			// The raw input handle is passed as 'lParam' in the 'rawInput' message.
			// The device handle can be found in the raw input header of that structure.
			void update(
				WinAPI::RawInput::DeviceHandle,
				WinAPI::RawInput::Handle
			);

			template <
				typename Listener
			> void dispatch(
				Listener & listener
			) {
				for(auto toChange = myLatestInputChanges.toBeginning; toChange < myLatestInputChanges.toEnd; ++toChange) {
					if(InputChange::Type::axisChange == toChange->type) {
						listener.onHIDAxisChange(toChange->toHID, toChange->usage);
					} else if(InputChange::Type::buttonDown == toChange->type) {
						listener.onHIDButtonDown(toChange->toHID, toChange->usage);
					} else if(InputChange::Type::buttonUp == toChange->type) {
						listener.onHIDButtonUp(toChange->toHID, toChange->usage);
					} else {
						UNREACHABLE;
					}
				}
			}

			~HIDStates() NOEXCEPT;

			struct InputChange {

				enum Type {
					axisChange,
					buttonDown,
					buttonUp
				};

				HIDState const * toHID;
				Type			 type;
				UsageID			 usage;
			};

		private:
			Range<HIDState>		myHIDs;
			// Buffers all input changes of the last HID update.
			Range<InputChange>	myLatestInputChanges;
		};


	} // namespace RawInput


} // namespace Windows