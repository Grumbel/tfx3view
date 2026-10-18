#include "Text.hpp"

#include "Memory.hpp"

#include "Windows RawInput.hpp"

#include "Windows Registry.hpp"

#include "output streams.hpp" // 'out' and 'errors'

#include "Math.hpp" // NaN for button states


namespace WinAPI {


	namespace RawInput {


		enum ReportType;


		// The device-specific protocol which is used to extract usages from the raw device report. The actual layout of this
		//	structure is Windows-internal; it is always passed around by pointer.
		// The documentation calls this "preparsed data".
		struct ReportProtocol; // 'PHIDP_PREPARSED_DATA'


		struct Attributes; // 'HIDD_ATTRIBUTES'


		// According to "HID Usage Tables", v 1.11, chapter 3.3:
		//		"NOTE In many cases the coordinate system assumes that the values can vary both positively and
		//		 negatively from zero (0)."
		// The size is defined by the device's input report protocol, but 4 B is the upper bound.
		typedef SignedInt4B LogicalValue;
		typedef SignedInt4B PhysicalValue;


		struct UsageState; // 'HIDP_DATA'


		struct Capabilities; // 'HIDP_CAPS'


		struct ButtonClass; // 'HIDP_BUTTON_CAPS'


		struct AxisClass; // 'HIDP_VALUE_CAPS'


		enum DeviceInfoType : UnsignedInt4B { // !RECONSIDER! 'enum class' when Visual Studio 2010 is abandoned
			preparsedData	= 0x20000005,	// 'RIDI_PREPARSEDDATA'
			path			= 0x20000007,	// 'RIDI_DEVICENAME'
			info			= 0x2000000b	// 'RIDI_DEVICEINFO'
		};


		struct DeviceListEntry { // 'RAWINPUTDEVICELIST'
			DeviceHandle	hDevice;
			Type			dwType;
		};


		// Return codes.
		namespace Status {
			WinAPI::Status const success					= 0x00110000; // 'HIDP_STATUS_SUCCESS'
			WinAPI::Status const null						= 0x80110001; // 'HIDP_STATUS_NULL'
			WinAPI::Status const invalidPreparsedData		= 0xC0110001; // 'HIDP_STATUS_INVALID_PREPARSED_DATA'
			WinAPI::Status const invalidReportType			= 0xC0110002; // 'HIDP_STATUS_INVALID_REPORT_TYPE'
			WinAPI::Status const invalidReportLength		= 0xC0110003; // 'HIDP_STATUS_INVALID_REPORT_LENGTH'
			WinAPI::Status const usageNotFound				= 0xC0110004; // 'HIDP_STATUS_USAGE_NOT_FOUND'
			WinAPI::Status const valueOutOfRange			= 0xC0110005; // 'HIDP_STATUS_VALUE_OUT_OF_RANGE'
			WinAPI::Status const badLogValues				= 0xC0110006; // 'HIDP_STATUS_BAD_LOG_PHY_VALUES'
			WinAPI::Status const bufferTooSmall				= 0xC0110007; // 'HIDP_STATUS_BUFFER_TOO_SMALL'
			WinAPI::Status const internalError				= 0xC0110008; // 'HIDP_STATUS_INTERNAL_ERROR'
			WinAPI::Status const I8042TranslationUnknown	= 0xC0110009; // 'HIDP_STATUS_I8042_TRANS_UNKNOWN'
			WinAPI::Status const incompatibleReportID		= 0xC011000A; // 'HIDP_STATUS_INCOMPATIBLE_REPORT_ID'
			WinAPI::Status const notValueArray				= 0xC011000B; // 'HIDP_STATUS_NOT_VALUE_ARRAY'
			WinAPI::Status const isValueArray				= 0xC011000C; // 'HIDP_STATUS_IS_VALUE_ARRAY'
			WinAPI::Status const dataIndexNotFound			= 0xC011000D; // 'HIDP_STATUS_DATA_INDEX_NOT_FOUND'
			WinAPI::Status const dataIndexOutOfRange		= 0xC011000E; // 'HIDP_STATUS_DATA_INDEX_OUT_OF_RANGE'
			WinAPI::Status const buttonNotPressed			= 0xC011000F; // 'HIDP_STATUS_BUTTON_NOT_PRESSED'
			WinAPI::Status const statusReportDoesNotExist	= 0xC0110010; // 'HIDP_STATUS_REPORT_DOES_NOT_EXIST'
			WinAPI::Status const notImplemented				= 0xC0110020; // 'HIDP_STATUS_NOT_IMPLEMENTED'
		}


		// 'HIDP_REPORT_TYPE'
		enum ReportType {
			input,	// 'HidP_Input'
			output,	// 'HidP_Output'
			feature	// 'HidP_Feature'
		};


		// 'HIDD_ATTRIBUTES'
		struct Attributes {
			UnsignedInt4B Size;
			UnsignedInt2B VendorID;
			UnsignedInt2B ProductID;
			UnsignedInt2B VersionNumber;
		};


		// 'HIDP_DATA'
		// Data interface for 'HidP_GetData()' and 'HidP_SetData'.
		struct UsageState {
			UnsignedInt2B	index;
			UnsignedInt2B	padding;
			union {
				UnsignedInt4B	axisValue;
				UnsignedInt1B	buttonValue;
			};
		};


		// 'HIDP_CAPS'
		struct Capabilities {
			Usage			Usage;
			UsagePage		UsagePage;
			UnsignedInt2B	InputReportByteLength;
			UnsignedInt2B	OutputReportByteLength;
			UnsignedInt2B	FeatureReportByteLength;
			UnsignedInt2B	Reserved[17];
			UnsignedInt2B	NumberLinkCollectionNodes;
			UnsignedInt2B	NumberInputButtonCaps;
			UnsignedInt2B	NumberInputValueCaps;
			UnsignedInt2B	NumberInputDataIndices;
			UnsignedInt2B	NumberOutputButtonCaps;
			UnsignedInt2B	NumberOutputValueCaps;
			UnsignedInt2B	NumberOutputDataIndices;
			UnsignedInt2B	NumberFeatureButtonCaps;
			UnsignedInt2B	NumberFeatureValueCaps;
			UnsignedInt2B	NumberFeatureDataIndices;
		};


		// 'HIDP_BUTTON_CAPS'
		// The HID API groups buttons with common properties to classes. A joystick, for example, might define one class for
		//	ordinary binary buttons and another class for hat switches.
		struct ButtonClass {
			UsagePage		UsagePage;
			UnsignedInt1B	ReportID;
			UnsignedInt1B	IsAlias;
			UnsignedInt2B	BitField;
			UnsignedInt2B	LinkCollection;
			UnsignedInt2B	LinkUsage;
			UnsignedInt2B	LinkUsagePage;
			UnsignedInt1B	IsRange;
			UnsignedInt1B	IsStringRange;
			UnsignedInt1B	IsDesignatorRange;
			UnsignedInt1B	IsAbsolute;
			UnsignedInt4B	Reserved[10];
			union {
				struct {
					Usage			UsageMin;
					Usage			UsageMax; // inclusive
					UnsignedInt2B	StringMin;
					UnsignedInt2B	StringMax;
					UnsignedInt2B	DesignatorMin;
					UnsignedInt2B	DesignatorMax;
					UnsignedInt2B	DataIndexMin;
					UnsignedInt2B	DataIndexMax;
				} Range;
				struct  {
					Usage			Usage;
					UnsignedInt2B	Reserved1;
					UnsignedInt2B	StringIndex;
					UnsignedInt2B	Reserved2;
					UnsignedInt2B	DesignatorIndex;
					UnsignedInt2B	Reserved3;
					UnsignedInt2B	DataIndex;
					UnsignedInt2B	Reserved4;
				} NotRange;
			};
		};


		// 'HIDP_VALUE_CAPS'
		// The HID API groups axes with common properties to classes. A joystick, for example, might define one class for the X
		//	and Y axes, and another class for the throttle axis.
		struct AxisClass {
			UsagePage		UsagePage;
			UnsignedInt1B	ReportID;
			UnsignedInt1B	IsAlias;
			UnsignedInt2B	BitField;
			UnsignedInt2B	LinkCollection;
			UnsignedInt2B	LinkUsage;
			UnsignedInt2B	LinkUsagePage;
			UnsignedInt1B	IsRange;
			UnsignedInt1B	IsStringRange;
			UnsignedInt1B	IsDesignatorRange;
			UnsignedInt1B	IsAbsolute;
			UnsignedInt1B	HasNull;
			UnsignedInt1B	Reserved;
			UnsignedInt2B	BitSize;
			UnsignedInt2B	ReportCount;
			UnsignedInt2B	Reserved2[5];
			UnsignedInt4B	UnitsExp;
			UnsignedInt4B	Units;
			LogicalValue	LogicalMin;
			LogicalValue	LogicalMax;
			PhysicalValue	PhysicalMin;
			PhysicalValue	PhysicalMax;
			union {
				struct {
					Usage			UsageMin;
					Usage			UsageMax;
					UnsignedInt2B	StringMin;
					UnsignedInt2B	StringMax;
					UnsignedInt2B	DesignatorMin;
					UnsignedInt2B	DesignatorMax;
					UnsignedInt2B	DataIndexMin;
					UnsignedInt2B	DataIndexMax;
				} Range;
				struct {
					Usage			Usage;
					UnsignedInt2B	Reserved1;
					UnsignedInt2B	StringIndex;
					UnsignedInt2B	Reserved2;
					UnsignedInt2B	DesignatorIndex;
					UnsignedInt2B	Reserved3;
					UnsignedInt2B	DataIndex;
					UnsignedInt2B	Reserved4;
				} NotRange;
			};
		};


	} // namespace RawInput


} // namespace WinAPI


extern "C" { // in "Kernel32.lib", always linked

	WinAPI::Handle WINAPI_CALL CreateFileW(
		UTF16Unit const *	lpFileName,
		UnsignedInt4B		dwDesiredAccess,
		UnsignedInt4B		dwShareMode,
		void *				lpSecurityAttributes, // TODO
		UnsignedInt4B		dwCreationDisposition,
		UnsignedInt4B		dwFlagsAndAttributes,
		WinAPI::Handle		hTemplateFile
	);

	SignedInt4B WINAPI_CALL CloseHandle(
		WinAPI::Handle hObject
	);

} // extern "C"


#pragma comment(lib, "User32.lib")
extern "C" {

	UnsignedInt4B WINAPI_CALL GetRawInputDeviceList(
		WinAPI::RawInput::DeviceListEntry *	pRawInputDeviceList,
		UnsignedInt4B *						puiNumDevices,
		UnsignedInt4B						cbSize
	);

	UnsignedInt4B WINAPI_CALL GetRawInputDeviceInfoW(
		WinAPI::RawInput::DeviceHandle		hDevice,
		WinAPI::RawInput::DeviceInfoType	uiCommand,
		void *								pData,
		UnsignedInt4B *						pcbSize
	);

	UnsignedInt4B WINAPI_CALL GetRawInputData(
		WinAPI::RawInput::Handle	hRawInput,
		UnsignedInt4B				uiCommand,
		void *						pData,
		UnsignedInt4B *				pcbSize,
		UnsignedInt4B				cbSizeHeader
	);

} // extern "C"


#pragma comment(lib, "hid.lib")
extern "C" {

	WinAPI::Status WINAPI_CALL HidP_GetCaps(
		WinAPI::RawInput::ReportProtocol const *	PreparsedData,
		WinAPI::RawInput::Capabilities *			Capabilities
	);

	WinAPI::Status WINAPI_CALL HidP_GetButtonCaps(
		WinAPI::RawInput::ReportType				ReportType,
		WinAPI::RawInput::ButtonClass *				ButtonCaps,
		UnsignedInt2B *								ButtonCapsLength,
		WinAPI::RawInput::ReportProtocol const *	PreparsedData
	);

	WinAPI::Status WINAPI_CALL HidP_GetValueCaps(
		WinAPI::RawInput::ReportType				ReportType,
		WinAPI::RawInput::AxisClass *				ValueCaps,
		UnsignedInt2B *								ValueCapsLength,
		WinAPI::RawInput::ReportProtocol const *	PreparsedData
	);

	SignedInt4B WINAPI_CALL HidD_GetAttributes(
		WinAPI::Handle					HidDeviceObject,
		WinAPI::RawInput::Attributes *	Attributes
	);

	SignedInt4B WINAPI_CALL HidD_GetManufacturerString(
		WinAPI::Handle	HidDeviceObject,
		UTF16Unit *		Buffer,
		UnsignedInt4B	BufferLength
	);

	SignedInt4B WINAPI_CALL HidD_GetProductString(
		WinAPI::Handle	HidDeviceObject,
		UTF16Unit *		Buffer,
		UnsignedInt4B	BufferLength
	);

	SignedInt4B WINAPI_CALL HidD_GetPreparsedData(
		WinAPI::Handle								HidDeviceObject,
		WinAPI::RawInput::ReportProtocol const * *	PreparsedData
	);

	SignedInt4B WINAPI_CALL HidD_FreePreparsedData(
		WinAPI::RawInput::ReportProtocol const * PreparsedData
	);

	WinAPI::Status WINAPI_CALL HidP_GetData(
		WinAPI::RawInput::ReportType				ReportType,
		WinAPI::RawInput::UsageState *				DataList,
		UnsignedInt4B *								DataLength,
		WinAPI::RawInput::ReportProtocol const *	PreparsedData,
		Byte *										Report,
		UnsignedInt4B								ReportLength
	);

} // extern "C"


extern Windows::RawInput::HIDs theHIDs;


// Some helpers for Microsoft's DirectInput API to make Raw Input more usable.
namespace DInput {


	// Calibration data for an axis like it is written to the registry.
	struct AxisCalibration {
		WinAPI::RawInput::LogicalValue logicalMin;
		WinAPI::RawInput::LogicalValue logicalCenter;
		WinAPI::RawInput::LogicalValue logicalMax;
	};


	// Mapping data for an axis or button like it is written to the registry. Also known as 'DIOBJECTATTRIBUTES'
	//	(MSDN — DIOBJECTATTRIBUTES structure (Windows Drivers).
	struct Mapping {
		UnsignedInt4B				dwFlags;
		WinAPI::RawInput::UsagePage	usagePage;
		WinAPI::RawInput::Usage		usage;
	};


} // namespace DInput


namespace Windows {


	namespace RawInput {


		UsageID usageIdFrom(
			WinAPI::RawInput::UsagePage const	page,
			WinAPI::RawInput::Usage const		usage
		) {
			// Some HIDs will actually report very large usage ranges. These are in regions like 0xFF00 though and can safely be
			//	truncated.
			return Windows::RawInput::UsageID(((page << 8u) | usage) & 0xFFFF);
		}

		WinAPI::RawInput::UsagePage usagePageOf(
			UsageID const id
		) {
			return WinAPI::RawInput::UsagePage((id >> 8u) & 0xFF);
		}

		WinAPI::RawInput::Usage usageOf(
			UsageID const id
		) {
			return WinAPI::RawInput::Usage(id & 0xFF);
		}

		UnsignedInt4B const roundedUpTo8(
			UnsignedInt4B const value
		) {
			return (value + 7u) & ~7u;
		}

		UnsignedInt8B const roundedUpTo8(
			UnsignedInt8B const value
		) {
			return (value + 7u) & ~7ull;
		}


		struct HID {


			struct Axis {
				// Uniquely identifies this axis.
				UsageID							ID;
				// Index of the axis in the input report.
				UnsignedInt2B					index;
				// (Inclusive) range of the values reported by the HID. Any valid value which can ever be received will be in
				//	this range. If a value is outside, it must be interpreted as "not set" (widely used for hat switches).
				WinAPI::RawInput::LogicalValue	logicalMinimum;
				WinAPI::RawInput::LogicalValue	logicalMaximum;
				// The calibrated (inclusive) range, read from DInput registry data. Equals the logical range if uncalibrated.
				//	Any value outside of this range but within the logical range must be saturated to -1 or +1.
				WinAPI::RawInput::LogicalValue	logicalCalibratedMinimum;
				WinAPI::RawInput::LogicalValue	logicalCalibratedMaximum;
				// (Inclusive) range of the center and dead zones. Any value within this range must be considered zero.
				WinAPI::RawInput::LogicalValue	logicalCenterMinimum;
				WinAPI::RawInput::LogicalValue	logicalCenterMaximum;
				// The physical minimum as reported by the HID.
				float							physicalMinimum;
				float							physicalRange;
				// The driver assigns names to some axes for use with DInput. We will store then because "combined pedals" is
				//	much more clear to the user than "generic/rZ" would be.
				UTF16Unit						name[32];
			};


			struct Button {
				// Uniquely identifies this axis or button.
				UsageID			ID;
				// Index of the button in the input report.
				UnsignedInt2B	index;
				// The driver assigns names to some buttons for use with DInput. We will store then because "pause" is much more
				//	to the user than "buttons/11" would be.
				UTF16Unit		name[32];
			};


			explicit HID(
				WinAPI::RawInput::DeviceHandle itsHandle
			);

			~HID() NOEXCEPT;

			// Raw input's device handle. Used to uniquely identify the input device. Cannot be passed to the HID API.
			WinAPI::RawInput::DeviceHandle			rawInputHandle;
			// Windows' device handle. Required for force feedback, calibration, and device properties.
			WinAPI::Handle							ntHandle;
			// The device's name (assembled from its manuacturer string and its product string) as a zero-terminated UTF-16
			//	string. Useful for options and calibration, where the user must know not only which button he presses but also
			//	on which device. MSDN states a maximum length of 127 characters for the manufacturer and product string each, so
			//	255 should suffice for anything.
			UTF16Unit								name[255];
			// The device's OEM name, which is the vendor ID and product ID in the format "VID_xxxx&PID_xxxx".
			UTF16Unit								oemName[17];
			// The HID's input report protocol. It is referred to as "preparsed data" by the RawInput API and by the HID API.
			//	Passing it to the HID API is absolutely crucial to retrieve input in a device-independent way.
			WinAPI::RawInput::ReportProtocol const *toInputReportProtocol;
			// Any state, e.g. which buttons are currently pressed, can be read from the input report. (All reports of a
			//	specific device are of the same size.) The input report can be found in the state.
			Number									sizeOfInputReport;
			Range<Axis>								axes;
			Range<Button>							buttons;
		};


		class HIDState
			: NonCopyAssignable
		{
		public:


			struct Value {
				float relativeValue;
				float physicalMinimum;
				float physicalRange;
			};


			explicit HIDState(
				HID &
			);

			WinAPI::RawInput::DeviceHandle rawInputHandle() const {
				return myHID.rawInputHandle;
			}

			// Checks if the HID has an axis or a button of the given usage page and usage.
			bool has(
				UsageID
			) const;

			// Returns the value at the given usage page and usage. If the value is currently active, it is positive or zero.
			Value const value(
				UsageID
			) const;

			// The maximal number of changed values possible for the HID. Equals the total number of axes and buttons.
			Number changeMaximum() const;

			void update(
				WinAPI::RawInput::Handle,
				HIDStates::InputChange * &
			);

			~HIDState() NOEXCEPT;

		private:
			HID &								myHID;
			// 'GetRawInputData()' needs some place to write the input report to. The size is constant (found in the HID's
			//	capabilites), so instead of allocating a buffer on every input event, it is allocated here.
			Range<Byte>							myInputReportScratch;
			// 'Hidp_GetData()' needs some place to write axis and button states to. Since an upper bound is easily calculated
			//	(it's the total number of axes and buttons in the HID), scratch buffer is allocated here.
			Range<WinAPI::RawInput::UsageState>	myStateScratch;
			// The latest state of all axes and buttons in the HID, sorted by their data index in the HID report. Data indices
			//	are "zero-based" and "unique" (MSDN — "Data Indices (Windows Drivers)") and I pray for them to be continuous,
			//	too!
			struct State {
				// Usage page and usage of the axis or button. Required to query a specific value.
				UsageID							id;
				// The latest logical value of the axis or button.
				WinAPI::RawInput::LogicalValue	value;
				// If the value is from an axis, then this is a pointer to its calibration data in the HID. For buttons, it is
				//	'nullptr' (because these have no calibration).
				HID::Axis *						toAxisPropertiesOrNull;
			};
			Range<State>						myStates;
		};


		HID::HID(
			WinAPI::RawInput::DeviceHandle const itsHandle
		)
			: rawInputHandle(itsHandle)
		{
			// Local arrays to keep intermediate data before they're baken into a common memory block. Capacity is 65535 because
			//	the actual number is given as a two-byte unsigned int.
			WinAPI::RawInput::ButtonClass buttonClassBuffer[65535];
			WinAPI::RawInput::AxisClass axisClassBuffer[65535];

			// Request the HID's system path. Altough paths may theoretically be of unlimited length, we can determine a
			//	maximal length: 'CreateFileA()' has a length limit of 260 characters ('MAX_PATH'), and the device's path must
			//	not exceed it. Since we use the wide-character function 'GetRawInputDeviceInfoW()' to retrieve the path, it
			//	might be prefixed with "\\?\", which makes additional four characters.
			UTF16Unit pathBuffer[260 + 4];
			auto pathsLength = UnsignedInt4B(capacityOf(pathBuffer));
			pathsLength = GetRawInputDeviceInfoW(itsHandle, WinAPI::RawInput::DeviceInfoType::path, pathBuffer, &pathsLength);
			if(capacityOf(pathBuffer) < pathsLength) { // negative numbers wrap to > 0x80000000 unsigned
				Exception::raise("invalid HID: could not retrieve its path");
			}

			// There is a pitfall on Windows XP: For some devices, not a device path will be returned (prefixed "\\?\"), but a
			//	native path (prefixed "\??\"). It can easily be changed to a device path by altering the second character to
			//	'\'. See StackOverflow — "GetRawInputDeviceInfo returns wrong syntax of USB HID device name in Windows XP".
			pathBuffer[1] = L'\\';

			// The path can then be used to open a handle to the device.
			ntHandle = CreateFileW(
				pathBuffer,
				0u,
				WinAPI::ShareMode::read | WinAPI::ShareMode::write, // Devices *must* be available to other processes!
				nullptr,
				WinAPI::CreationDispostion::openExisting, // of course only existing devices can be opened
				0u, nullptr
			);
			if(WinAPI::invalidHandleValue == ntHandle) {
				Exception::raise("invalid HID: could not open its handle");
			}

			// Assemble the device's name from its manufacturer string and its product string. This should be done first so if
			//	anything goes wrong we'll at least know the name of the device.
			if(0 == HidD_GetManufacturerString(ntHandle, name, UnsignedInt4B(capacityOf(name)))) {
				auto const toErrorString = UTF16("(unknown)");
				Memory::copy(name, toErrorString, toErrorString + 10u);
			} else {
				auto manufacturerLength = Text::lengthOf(name);
				name[manufacturerLength++] = ' '; // seperate product from manufacturer
				HidD_GetProductString(ntHandle, name + manufacturerLength, UnsignedInt4B(capacityOf(name) - manufacturerLength));
			}
			out << "recognized HID \"" << name << "\"\n";

			try {

				// The input report protocol is allocated by the HID API. We need to call 'HidD_FreePreparsedData()' to release
				//	it again.
				if(0 == HidD_GetPreparsedData(ntHandle, &toInputReportProtocol)) {
					Exception::raise("invalid HID: no input report protocol");
				}

				try {

					// Retrieve the HID's capabilities. These will tell us the size of each input report we receive as well as
					//	information on the number of buttons and axes.
					WinAPI::RawInput::Capabilities capabilities;
					if(WinAPI::RawInput::Status::success != HidP_GetCaps(toInputReportProtocol, &capabilities)) {
						Exception::raise("invalid HID: no capabilities");
					}

					// We will receive the input report from Raw Input, so we must consider the raw input header and the raw
					//	input HID information overhead.
					sizeOfInputReport = sizeof(WinAPI::RawInput::Header) + sizeof(WinAPI::RawInput::HIDInput) + capabilities.InputReportByteLength;

					// Retrieve all of the HID's button classes in a local buffer.
					auto const buttonClasses = range(buttonClassBuffer, capabilities.NumberInputButtonCaps);
					if(WinAPI::RawInput::Status::success != HidP_GetButtonCaps(
						WinAPI::RawInput::ReportType::input,
						buttonClasses.toBeginning, &capabilities.NumberInputButtonCaps,
						toInputReportProtocol
					)) {
						Exception::raise("invalid HID: could not retrieve its button classes");
					}

					// Count the total number of buttons. At the same time, make all classes ranges — this will make iterations
					//	easier.
					Number numberOfButtons = 0;
					for(auto toClass = buttonClasses.toBeginning; toClass < buttonClasses.toEnd; ++toClass) {
						if(toClass->IsRange) {
							numberOfButtons += toClass->Range.UsageMax - toClass->Range.UsageMin + 1u; // inclusive range
						} else {
							toClass->Range.UsageMin =
							toClass->Range.UsageMax = toClass->NotRange.Usage;
							toClass->Range.DataIndexMin =
							toClass->Range.DataIndexMax = toClass->NotRange.DataIndex;
							toClass->IsRange = 1;
							++numberOfButtons;
						}
					}

					// Do the same for the axis classes.
					auto const axisClasses = range(axisClassBuffer, capabilities.NumberInputValueCaps);
					if(WinAPI::RawInput::Status::success != HidP_GetValueCaps(
						WinAPI::RawInput::ReportType::input,
						axisClasses.toBeginning, &capabilities.NumberInputValueCaps,
						toInputReportProtocol
					)) {
						Exception::raise("invalid HID: could not retrieve its axis classes");
					}

					// Count the total number of axes. At the same time, make all classes ranges — this will make iterations
					//	easier.
					Number numberOfAxes = 0;
					for(auto toClass = axisClasses.toBeginning; toClass < axisClasses.toEnd; ++toClass) {
						if(toClass->IsRange) {
							numberOfAxes += toClass->Range.UsageMax - toClass->Range.UsageMin + 1u; // inclusive range
						} else {
							toClass->Range.UsageMin =
							toClass->Range.UsageMax = toClass->NotRange.Usage;
							toClass->Range.DataIndexMin =
							toClass->Range.DataIndexMax = toClass->NotRange.DataIndex;
							toClass->IsRange = 1;
							++numberOfAxes;
						}
					}

					// Allocate the final block of memory which will store all the data over run-time. Align individual sections
					//	because you never know if one of the HID API functions is sensitive to alignment.
					auto const data = Memory::reserveRange<Byte>(
						  roundedUpTo8(numberOfAxes * sizeof(Axis))
						+ roundedUpTo8(numberOfButtons * sizeof(Button))
					);
					axes = range(
						reinterpret_cast<Axis *>(data.toBeginning),
						numberOfAxes
					);
					buttons = range(
						reinterpret_cast<Button *>(data.toBeginning + roundedUpTo8(numberOfAxes * sizeof(Axis))),
						numberOfButtons
					);

					// Apply DirectInput mapping and calibration:

					// According to MSDN — "Special Case Mappings (Windows Drivers)", DirectInput maps the HID's axes to its
					//	internal default axis set, which is:
					//		X	Y	Z	rX	rY	rZ	slider
					// No need for a second slider:
					//	"As you can see, there is no differentiation between slider 0 and slider 1 in the DirectInput
					//	 interfaces. This means that, when overriding axis 6 or 7, you always override the first available
					//	 slider. If slider 0 is not yet defined as an axis and you map an axis to 7, slider 0 is overridden."
					struct MappingAndCalibration {
						RawInput::UsageID		usage; // undefined usage page if unused
						bool					isCalibrated;
						DInput::AxisCalibration	calibration;
						UTF16Unit				name[32];
					} dInputAxisMapping[7] = { };
					for(auto toClass = axisClasses.toBeginning; toClass < axisClasses.toEnd; ++toClass) {
						if(WinAPI::RawInput::UsagePage::genericDesktopControls != toClass->UsagePage) {
							continue;
						}

						auto const lastUsage  = toClass->Range.UsageMax;
						UnsignedInt2B currentUsage = toClass->Range.UsageMin;
						do {

							MappingAndCalibration * toHit;
							switch(currentUsage) {
								case WinAPI::RawInput::Usage::generic_x:		toHit = &dInputAxisMapping[0]; goto assign;
								case WinAPI::RawInput::Usage::generic_y:		toHit = &dInputAxisMapping[1]; goto assign;
								case WinAPI::RawInput::Usage::generic_z:		toHit = &dInputAxisMapping[2]; goto assign;
								case WinAPI::RawInput::Usage::generic_rX:		toHit = &dInputAxisMapping[3]; goto assign;
								case WinAPI::RawInput::Usage::generic_rY:		toHit = &dInputAxisMapping[4]; goto assign;
								case WinAPI::RawInput::Usage::generic_rZ:		toHit = &dInputAxisMapping[5]; goto assign;
								case WinAPI::RawInput::Usage::generic_slider:	toHit = &dInputAxisMapping[6]; goto assign;
								default: goto next;
							}
							assign:
								toHit->usage = usageIdFrom(
									WinAPI::RawInput::UsagePage::genericDesktopControls,
									WinAPI::RawInput::Usage(currentUsage)
								);
							next:
								continue;
						} while(++currentUsage <= lastUsage);
					}

					// Furthermore, buttons can also be mapped. According to Wikipedia, DInput supports up to 128 buttons, but
					//	most controllers only have eight.
					struct Mapping {
						UsageID		usage;
						UTF16Unit	name[32];
					} dInputButtonMapping[128] = { }; // Zero Initialization; i.e., undefined usage page if unused

					// These mappings can be overridden by the 'Attributes' registry value. See "To perform an axis override" in
					//	MSDN — "Special Case Mappings (Windows Drivers)". To find the key, the device's vendor ID and product ID
					//	are required.
					WinAPI::RawInput::Attributes vendorAndProductID;
					if(0 != HidD_GetAttributes(ntHandle, &vendorAndProductID)) {

						oemName[0] = 'V', oemName[1] = 'I', oemName[2] = 'D', oemName[3] = '_';
						Text::toHexadecimalZeroPaddedString(vendorAndProductID.VendorID , oemName +  4);
						oemName[8] = '&', oemName[9] = 'P', oemName[10] = 'I', oemName[11] = 'D', oemName[12] = '_';
						Text::toHexadecimalZeroPaddedString(vendorAndProductID.ProductID, oemName + 13);

						UTF16Unit path[128] = UTF16("System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\")
											  UTF16("Joystick\\OEM\\VID_????&PID_????\\Axes\\?");
						Text::toHexadecimalZeroPaddedString(vendorAndProductID.VendorID , path + 84);
						Text::toHexadecimalZeroPaddedString(vendorAndProductID.ProductID, path + 93);

						for(Number i = 0; i < capacityOf(dInputAxisMapping); ++i) {
							path[103] = UTF16Unit('0' + i);

							auto const key = tryToOpenKeyForReading(Windows::Registry::HKEY_CURRENT_USER, path);
							if(nullptr == key) {
								continue;
							}

							// The key's implicit value is the name the driver has assigned to the axis, e.g. "hat switch" or
							//	"combined pedals". We can use this as user help in the calibration screen.
							tryToReadValue(key, UTF16(""), dInputAxisMapping[i].name);
							// The name array has been zeroed upon initialization; no need to append a terminating zero.

							DInput::Mapping mapping;
							if(tryToReadValue(key, UTF16("Attributes"), mapping)) {
								if(WinAPI::RawInput::UsagePage::_number > mapping.usagePage) {
									dInputAxisMapping[i].usage = usageIdFrom(mapping.usagePage, mapping.usage);
								}
								out << "overriding axis " << ASCIICharacter('0' + i) << '\n';
							}

							close(key);
						} // for each axis

						// Repeat for buttons.
						Text::copyZeroTerminated(path + 98, UTF16("Buttons\\???"));
						for(Number i = 0u; i < capacityOf(dInputButtonMapping); ++i) {
							if(i >= 100) {
								path[106] = UTF16Unit('0' + i / 100u);
								path[107] = UTF16Unit('0' + i % 100u / 10u);
								path[108] = UTF16Unit('0' + i % 10u);
								path[109] = UTF16Unit('\0');
							} else if(i >= 10u) {
								path[106] = UTF16Unit('0' + i / 10u);
								path[107] = UTF16Unit('0' + i % 10u);
								path[108] = UTF16Unit('\0');
							} else {
								path[106] = UTF16Unit('0' + i);
								path[107] = UTF16Unit('\0');
							}

							// Try to open the key.
							auto const key = tryToOpenKeyForReading(Windows::Registry::HKEY_CURRENT_USER, path);
							if(nullptr == key) {
								continue;
							}

							tryToReadValue(key, UTF16(""), dInputButtonMapping[i].name);
							// The name array has been zeroed upon initialization; no need to append a terminating zero.

							DInput::Mapping	mapping;
							if(tryToReadValue(key, UTF16("Attributes"), mapping)) {
								if(WinAPI::RawInput::UsagePage::_number > mapping.usagePage) {
									dInputButtonMapping[i].usage = usageIdFrom(mapping.usagePage, mapping.usage);
								}
								out << "overriding button " << UnsignedInt1B(i) << '\n';
							}

							close(key);
						} // for each axis

						// If there is no Z axis in the controller, DirectInput maps the slider to Z.
						if(UsageID::undefined == dInputAxisMapping[2].usage) {
							out << "slider is Z\n";
							dInputAxisMapping[2] = dInputAxisMapping[6];
							dInputAxisMapping[6].usage = UsageID::undefined;
						}

						// Now that we know how DirectInput adresses its axes, we can apply its calibration which is also stored
						//	in the registry.
						Text::copyZeroTerminated(path,
							UTF16("System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\DirectInput\\")
							UTF16("VID_????&PID_????\\Calibration\\0\\Type\\Axes\\?")
						);
						Text::toHexadecimalZeroPaddedString(vendorAndProductID.VendorID , path + 83);
						Text::toHexadecimalZeroPaddedString(vendorAndProductID.ProductID, path + 92);

						for(Number i = 0; i < capacityOf(dInputAxisMapping); ++i) {
							path[121] = UTF16Unit('0' + i);

							// Try to open the key …
							if(auto const key = tryToOpenKeyForReading(Windows::Registry::HKEY_CURRENT_USER, path)) {
								// … and read the according value, which must be of the expected type and size.
								if(tryToReadValue(key, UTF16("Calibration"), dInputAxisMapping[i].calibration)) {
									dInputAxisMapping[i].isCalibrated = true;
								}
								close(key);
							}

						} // for each axis

					}

					// Write the axis properties to the final memory block.
					auto toAxis = axes.toBeginning;
					for(auto toClass = axisClasses.toBeginning; toClass < axisClasses.toEnd; ++toClass) {

						UnsignedInt2B currentUsage = toClass->Range.UsageMin;
						UnsignedInt2B currentIndex = toClass->Range.DataIndexMin;
						auto const lastUsage = toClass->Range.UsageMax;
						do {

							// Calibrate to defaults.
							auto				calibratedMinimum	= toClass->LogicalMin;
							auto				calibratedMaximum	= toClass->LogicalMax;
							auto				calibratedCenter	= toClass->LogicalMin - 1; // not set
							UTF16Unit const *	toName				= UTF16("");
							auto const			id					= usageIdFrom(
																		toClass->UsagePage,
																		WinAPI::RawInput::Usage(currentUsage)
																	);

							// Check if DInput has overridden the calibration.
							for(auto toMapping = toBeginningOf(dInputAxisMapping); toMapping < toEndOf(dInputAxisMapping); ++toMapping) {
								if(id == toMapping->usage) {
									toName				= toBeginningOf(toMapping->name);
									if(toMapping->isCalibrated) {
										calibratedMinimum	= toMapping->calibration.logicalMin;
										calibratedCenter	= toMapping->calibration.logicalCenter;
										calibratedMaximum	= toMapping->calibration.logicalMax;
									}

									// Optimization: Do not consider this calibration for other axes.
									toMapping->usage = UsageID::undefined;
									break;
								}
							}

							toAxis->ID							= id;
							toAxis->index						= currentIndex;
							toAxis->logicalMinimum				= toClass->LogicalMin;
							toAxis->logicalMaximum				= toClass->LogicalMax;
							toAxis->logicalCalibratedMinimum	= calibratedMinimum;
							toAxis->logicalCalibratedMaximum	= calibratedMaximum;
							toAxis->logicalCenterMinimum		= calibratedCenter;
							toAxis->logicalCenterMaximum		= calibratedCenter;
							toAxis->physicalMinimum				= float(toClass->PhysicalMin);
							toAxis->physicalRange				= float(toClass->PhysicalMax - toClass->PhysicalMin);
							Text::copyZeroTerminated(toAxis->name, toName);

							++toAxis;
							++currentUsage;
							++currentIndex;
						} while(currentUsage <= lastUsage);
					}

					// Write the button properties to the final memory block.
					auto toButton = buttons.toBeginning;
					for(auto toClass = buttonClasses.toBeginning; toClass < buttonClasses.toEnd; ++toClass) {

						UnsignedInt2B currentUsage = toClass->Range.UsageMin;
						UnsignedInt2B currentIndex = toClass->Range.DataIndexMin;
						auto const lastUsage = toClass->Range.UsageMax;
						do {

							// Check if DInput has overridden the button.
							UTF16Unit const *	toName = UTF16("");
							auto const			id = usageIdFrom(
													toClass->UsagePage,
													WinAPI::RawInput::Usage(currentUsage)
												);
							for(auto toMapping = toBeginningOf(dInputButtonMapping);
								toMapping < toEndOf(dInputButtonMapping);
								++toMapping
							) {
								if(id == toMapping->usage) {
									toName = toBeginningOf(toMapping->name);

									// Optimization: Do not consider this calibration for other axes.
									toMapping->usage = UsageID::undefined;
									break;
								}
							}

							toButton->ID	= id;
							toButton->index	= currentIndex;
							Text::copyZeroTerminated(toButton->name, toName);

							++toButton;
							++currentUsage;
							++currentIndex;
						} while(currentUsage <= lastUsage);

					} // for each button class

					// Print information on the attached devices. This will hopefully help if HID problems are encountered.
					for(auto toAxis = axes.toBeginning; toAxis < axes.toEnd; ++toAxis) {
						// axis 0131: 0-124-131-255

						ASCIICharacter usageAsString[] = "axis XXXX (XXXX)";
						Text::toHexadecimalZeroPaddedString(toAxis->ID, usageAsString + 5);
						Text::toHexadecimalZeroPaddedString(toAxis->index, usageAsString + 11);
						out << range(toBeginningOf(usageAsString), toEndOf(usageAsString) - 1u);

						if(L'\0' != toAxis->name[0]) {
							out << " (" << toAxis->name << "): ";
						} else {
							out << ": ";
						}

						out << toAxis->logicalMinimum << '-';
						if(toAxis->logicalCenterMinimum >= toAxis->logicalMinimum) {
							out << toAxis->logicalCenterMinimum << '-'
								<< toAxis->logicalCenterMaximum << '-';
						}
						out << toAxis->logicalMaximum << '\n';
					}
					for(auto toButton = buttons.toBeginning; toButton < buttons.toEnd; ++toButton) {
						// button 0901

						ASCIICharacter usageAsString[] = "button XXXX (XXXX)";
						Text::toHexadecimalZeroPaddedString(toButton->ID, usageAsString + 7);
						Text::toHexadecimalZeroPaddedString(toButton->index, usageAsString + 13);
						out << range(toBeginningOf(usageAsString), toEndOf(usageAsString) - 1u);

						if(L'\0' != toButton->name[0]) {
							out << " (" << toButton->name << ")\n";
						} else {
							out << '\n';
						}

					}

				} catch(...) {
					HidD_FreePreparsedData(toInputReportProtocol);
					throw;
				}

			} catch(...) {
				CloseHandle(ntHandle);
				throw;
			}
		}

		HID::~HID() NOEXCEPT {

			HidD_FreePreparsedData(toInputReportProtocol);

			// Release the whole memory block at once.
			Memory::release(axes.toBeginning);

			CloseHandle(ntHandle);

		}

		HIDState::HIDState(
			HID & itsHID
		)
			: myHID(itsHID)
		{
			auto const numberOfStates			= lengthOf(itsHID.axes) + lengthOf(itsHID.buttons);
			// Reserve room for the axes and buttons the HID offers, and for its input report.
			auto const sizeOfInputReportBuffer	= roundedUpTo8(itsHID.sizeOfInputReport);
			auto const sizeOfStateBuffer		= roundedUpTo8(sizeof(WinAPI::RawInput::UsageState) * numberOfStates);
			auto const sizeOfStates				= roundedUpTo8(sizeof(State) * numberOfStates);
			auto const toPool = reinterpret_cast<Byte *>(Memory::reserve(sizeOfInputReportBuffer + sizeOfStateBuffer + sizeOfStates));

			myInputReportScratch = range(toPool, toPool + itsHID.sizeOfInputReport);
			myStateScratch		 = range(reinterpret_cast<WinAPI::RawInput::UsageState *>(toPool + sizeOfInputReportBuffer), numberOfStates);
			myStates			 = range(reinterpret_cast<State *>(toPool + sizeOfInputReportBuffer + sizeOfStateBuffer), numberOfStates);

			// Connect each axis of the HID to the according state at its data index.
			for(auto toAxis = itsHID.axes.toBeginning; toAxis < itsHID.axes.toEnd; ++toAxis) {
				assert("HID axis data index out-of-range", toAxis->index < numberOfStates);
				auto & state = myStates[toAxis->index];

				state.id					 = toAxis->ID;
				state.toAxisPropertiesOrNull = toAxis; // "It's an axis!"
				state.value					 = toAxis->logicalMinimum - 1; // "not set"
			}

			for(auto toButton = itsHID.buttons.toBeginning; toButton < itsHID.buttons.toEnd; ++toButton) {
				assert("HID button data index out-of-range", toButton->index < numberOfStates);
				auto & state = myStates[toButton->index];

				state.id					 = toButton->ID;
				state.toAxisPropertiesOrNull = nullptr; // "It's a button!"
				state.value					 = 0;
			}

		}

		void HIDState::update(
			WinAPI::RawInput::Handle const	rawInput,
			HIDStates::InputChange * &		toChangeBuffer
		) {
			// Use the HID's pre-allocated buffer to retrieve the input report of the raw input.
			auto inputSize = UnsignedInt4B(sizeOf(myInputReportScratch));
			GetRawInputData(rawInput, 0x10000003, myInputReportScratch.toBeginning, &inputSize, sizeof(WinAPI::RawInput::Header));
			if(0u == inputSize) {
				return;
			}
			auto & input = *reinterpret_cast<WinAPI::RawInput::RawInput *>(myInputReportScratch.toBeginning);

			// Get all axis values from the input report as well as all buttons which are ON.
			auto numberOfValues = UnsignedInt4B(lengthOf(myStateScratch));
			if(WinAPI::RawInput::Status::success != HidP_GetData(
				WinAPI::RawInput::ReportType::input, myStateScratch.toBeginning, &numberOfValues,
				myHID.toInputReportProtocol, input.data.hid.bRawData, input.data.hid.dwSizeHid
			)) {
				return;
			}

			// Copy the values to the internal buffer.
			UnsignedInt expectedIndex = 0;
			auto const toEndOfStates = myStateScratch.toBeginning + numberOfValues;
			for(auto toState = myStateScratch.toBeginning; toState < toEndOfStates; ++toState, ++expectedIndex) {
				assert("HID state data index out-of-range", toState->index < lengthOf(myStates));
				assert("HID state data not in ascending order", toState->index >= expectedIndex);

				// Consider: Whenever there is a value missing, this means a button is up and we must assume its value being
				//	zero.
				while(expectedIndex < toState->index) {
					assert("I assumed only non-set buttons are skipped in input reports!", nullptr == myStates[expectedIndex].toAxisPropertiesOrNull);

					if(0 != myStates[expectedIndex].value) { // Previously down?
						toChangeBuffer->toHID	= this;
						toChangeBuffer->usage	= myStates[expectedIndex].id;
						toChangeBuffer->type	= HIDStates::InputChange::Type::buttonUp;
						++toChangeBuffer;

						myStates[expectedIndex].value = 0; // now it's up
					}

					++expectedIndex;
				}

				if(nullptr == myStates[toState->index].toAxisPropertiesOrNull) { // Button?

					if(0 == myStates[toState->index].value) { // Previously up?
						toChangeBuffer->toHID	= this;
						toChangeBuffer->usage	= myStates[toState->index].id;
						toChangeBuffer->type	= HIDStates::InputChange::Type::buttonDown;
						++toChangeBuffer;

						myStates[toState->index].value = 1; // now it's down
					}

				} else { // Axis?

					if(WinAPI::RawInput::LogicalValue(toState->axisValue) != myStates[toState->index].value) { // Moved?
						toChangeBuffer->toHID	= this;
						toChangeBuffer->usage	= myStates[toState->index].id;
						toChangeBuffer->type	= HIDStates::InputChange::Type::axisChange;
						++toChangeBuffer;

						myStates[toState->index].value = WinAPI::RawInput::LogicalValue(toState->axisValue);
					}

				}

			}
			// All indices which are missing at the end of the buffer also indicate buttons which are up.
			for(auto toButton = myStates.toBeginning + expectedIndex; toButton < myStates.toEnd; ++toButton) {
				assert("I assumed only non-set buttons are skipped in input reports!", nullptr == toButton->toAxisPropertiesOrNull);

				if(0 != toButton->value) { // Previously down?
					toChangeBuffer->toHID	= this;
					toChangeBuffer->usage	= toButton->id;
					toChangeBuffer->type	= HIDStates::InputChange::Type::buttonUp;
					++toChangeBuffer;

					toButton->value = 0;
				}

			}
		}

		bool HIDState::has(
			UsageID const usage
		) const {

			for(auto toButtonOrAxis = myStates.toBeginning; toButtonOrAxis < myStates.toEnd; ++toButtonOrAxis) {
				if(usage == toButtonOrAxis->id) {
					return true;
				}
			}

			return false;
		}

		// Returns the value at the given usage page and usage. If the value is currently active, it is positive or zero.
		HIDState::Value const HIDState::value(
			UsageID const usage
		) const {
			Value result;

			// Try to find the according axis.
			for(auto toButtonOrAxis = myStates.toBeginning; toButtonOrAxis < myStates.toEnd; ++toButtonOrAxis) {
				if(usage != toButtonOrAxis->id) {
					continue;
				}

				if(nullptr == toButtonOrAxis->toAxisPropertiesOrNull) { // Button?

					result.relativeValue = (0 == toButtonOrAxis->value) ? 0.0f : 1.0f;

				} else { // Axis?

					// Fetch all relevant data to compute the relative value.
					auto const & axis = *toButtonOrAxis->toAxisPropertiesOrNull;
					auto const rawValue				= toButtonOrAxis->value;
					auto const logicalMinimum		= axis.logicalMinimum;
					auto const logicalMaximum		= axis.logicalMaximum;
					auto const saturationMinimum	= axis.logicalCalibratedMinimum;
					auto const saturationMaximum	= axis.logicalCalibratedMaximum;
					auto const logicalCenterMinimum	= axis.logicalCenterMinimum;
					auto const logicalCenterMaximum	= axis.logicalCenterMaximum;

					if(isWithin(logicalMinimum, rawValue, logicalMaximum)) { // Pressed?

						if(logicalCenterMinimum >= logicalMinimum) { // Has calibrated center?
							if(rawValue <= saturationMinimum) {
								result.relativeValue = 0.0f;
							} else if(rawValue >= saturationMaximum) {
								result.relativeValue = 1.0f;
							} else if(rawValue <= logicalCenterMinimum) {
								result.relativeValue = 0.5f * float(rawValue - saturationMinimum) / float(logicalCenterMinimum - saturationMinimum);
							} else if(rawValue >= logicalCenterMaximum) {
								result.relativeValue = 0.5f + 0.5f * float(rawValue - logicalCenterMaximum) / float(saturationMaximum - logicalCenterMaximum);
							} else {
								result.relativeValue = 0.5f;
							}
						} else {
							// Some axes (e.g. hat switches) don't use a calibrated center. Choosing an arbitrary center and
							//	using the above formula would be destructive then, because those axes often have an even number
							//	of states and choosing a center would distort the values. This is extreme for hat switches with
							//	only four or eight states.
							if(rawValue <= saturationMinimum) {
								result.relativeValue = 0.0f;
							} else if(rawValue >= saturationMaximum) {
								result.relativeValue = 1.0f;
							} else {
								result.relativeValue = float(rawValue - saturationMinimum) / float(saturationMaximum - saturationMinimum);
							}
						}

					} else {
						// Some axes have a "not set" state where the current value is outside of logical range — hat switches, for
						//	example, report such a value in their default position. We will signal it as NaN.
						result.relativeValue = Math::Constants<float>::NaN;
					}

					result.physicalMinimum	= axis.physicalMinimum;
					result.physicalRange	= axis.physicalRange;
					return result;

				}

			} // for each button or axis

			// The requested axis or button was not found.
			result.relativeValue	= Math::Constants<float>::NaN;
			result.physicalMinimum	= Math::Constants<float>::NaN;
			result.physicalRange	= Math::Constants<float>::NaN;
			return result;
		}

		Number HIDState::changeMaximum() const {
			return lengthOf(myStates);
		}

		HIDState::~HIDState() NOEXCEPT {
			Memory::release(myInputReportScratch.toBeginning); // the entire memory pool begins here
		}


		// Enumerates all HIDs attached to the system and prepares their input processing.
		HIDs::HIDs()
			: myHIDs() // Default Initialization for POD is Zero Initialization
		{
			// Enumerate all attached HIDs. This is done by calling 'GetRawInputDeviceList()' twice: once to retrieve the
			//	number of attached devices; then again to fill a local buffer with the devices' types and handles.
			WinAPI::RawInput::DeviceListEntry HIDDescriptors[256];
			UnsignedInt4B expectedNumberOfHIDs = 0u;
			if(0 != GetRawInputDeviceList(nullptr, &expectedNumberOfHIDs, sizeof *HIDDescriptors)) {
				errors << "no HIDs attached to the system or no HID input available\n";
				return;
			} else if(capacityOf(HIDDescriptors) < expectedNumberOfHIDs) {
				errors << "too many HIDs attached to the system\n";
				return;
			}
			if(expectedNumberOfHIDs != GetRawInputDeviceList(HIDDescriptors, &expectedNumberOfHIDs, sizeof *HIDDescriptors)) {
				errors << "no HID input available\n";
				return;
			}

			// Allocate a buffer large enough to hold any attached HIDs. It may not be filled completely with new HIDs, as
			//	some of them will be of the wrong type (keyboards and mice are handled differently) or invalid.
			myHIDs = range(reinterpret_cast<HID *>(Memory::reserve(sizeof(HID) * expectedNumberOfHIDs)), 0);
			for(auto toHIDDescriptor = toBeginningOf(HIDDescriptors);
				toHIDDescriptor < toBeginningOf(HIDDescriptors) + expectedNumberOfHIDs;
				++toHIDDescriptor
			) {
				// Interpret HIDs only; keyboards and mice are handled differently by the RawInput API.
				if(WinAPI::RawInput::Type::hid == toHIDDescriptor->dwType) {
					try {
						new (myHIDs.toEnd) HID(toHIDDescriptor->hDevice);
						++myHIDs.toEnd;
					} catch(...) {
						// If an error occurred, just proceed with the next device.
					}
				}
			}

			if(isEmpty(myHIDs)) {

				out << "no HIDs connected\n\n";

			} else if(sizeof(HID) == sizeOf(myHIDs)) {

				out << "\njust one HID connected\n\n";

			} else { // More than one HID?

				// Windows allows to choose a preferred device. This is saved in "HKEY_CURRENT_USER\System\CurrentControlSet
				//	\Control\MediaResources\Joystick\DINPUT.DLL\CurrentJoystickSettings\Joystick1OEMName" and has the format
				//	"VID_xxxx&PID_xxxx".
				if(auto const key = tryToOpenKeyForReading(
					Windows::Registry::HKEY_CURRENT_USER,
					UTF16("System\\CurrentControlSet\\Control\\MediaResources\\Joystick\\DINPUT.DLL\\CurrentJoystickSettings")
				)) {
					UTF16Unit primaryJoysticksOEMName[sizeof "VID_xxxx&PID_xxxx"];
					if(Windows::Registry::tryToReadValue(key, UTF16("Joystick1OEMName"), primaryJoysticksOEMName)) {
						primaryJoysticksOEMName[17] = L'\0';
						out << "\npreferred HID is " << primaryJoysticksOEMName;

						// Search all HIDs for this preferred device.
						for(auto toHID = myHIDs.toBeginning; toHID < myHIDs.toEnd; ++toHID) {
							if(Memory::equals(toHID->oemName, primaryJoysticksOEMName, 17 * sizeof(UTF16Unit))) {
								out << " (" << toHID->name << ")\n\n";

								// If this device is not already the foremost, swap it to the front.
								if(toHID != myHIDs.toBeginning) {
									Byte buffer[sizeof *toHID];
									Memory::copy(*reinterpret_cast<HID *>(buffer), *myHIDs.toBeginning);
									Memory::copy(*myHIDs.toBeginning, *toHID);
									Memory::copy(*toHID, *reinterpret_cast<HID *>(buffer));
									goto found; // there is no second preferred HID
								}

							}
						} // for each HID

						out << " (not connected)\n\n";
					}
					found:
						close(key);
				}
			}
		}

		HID const * HIDs::toBeginning() const {
			return myHIDs.toBeginning;
		}
		HID const * HIDs::toEnd() const {
			return myHIDs.toEnd;
		}

		HIDs::~HIDs() NOEXCEPT {
			for(auto toHID = myHIDs.toBeginning; toHID < myHIDs.toEnd; ++toHID) {
				toHID->~HID();
			}
			Memory::release(myHIDs.toBeginning);
		}


		HIDStates::HIDStates()
			: myHIDs(Memory::reserveRange<HIDState>(lengthOf(theHIDs.myHIDs)))
		{
			// Initialize each HID state with the according HID.
			auto toHID			 = toBeginningOf(theHIDs.myHIDs);
			Number changeMaximum = 0u;
			for(auto toState = toBeginningOf(myHIDs); toState < toEndOf(myHIDs); ++toState, ++toHID) {
				new (toState) HIDState(*toHID);
				changeMaximum = maximumOf(changeMaximum, toState->changeMaximum());
			}

			myLatestInputChanges = Memory::reserveRange<InputChange>(changeMaximum);
		}

		// Returns the first device to offer a control of the given usage page and usage, or 'nullptr' if none of the HIDs
		//	supports it.
		HIDState const * HIDStates::have(
			UsageID const usage
		) const {

			for(auto toHID = myHIDs.toBeginning; toHID < myHIDs.toEnd; ++toHID) {
				if(toHID->has(usage)) {
					return toHID;
				}
			}

			return nullptr;
		}

		// Returns the value of given usage by the given HID.
		// Before calling this function, you must have verified that the HID implements the usage via 'have()'.
		HIDStates::Value const HIDStates::value(
			HIDState const * const	toHID,
			UsageID const			usage
		) const {
			Value result;

			auto const hidResult = toHID->value(usage);
			result.relativeValue	= hidResult.relativeValue;
			result.physicalMinimum	= hidResult.physicalMinimum;
			result.physicalRange	= hidResult.physicalRange;

			return result;
		}

		// Informs the given device of raw input.
		// The raw input handle is passed as 'lParam' in the 'rawInput' message.
		// The device handle can be found in the raw input header of that structure.
		void HIDStates::update(
			WinAPI::RawInput::DeviceHandle const	device,
			WinAPI::RawInput::Handle const			rawInput
		) {

			for(auto toHID = myHIDs.toBeginning; toHID < myHIDs.toEnd; ++toHID) {
				if(toHID->rawInputHandle() == device) {

					// Clear previous input changes.
					myLatestInputChanges.toEnd = myLatestInputChanges.toBeginning;

					return toHID->update(rawInput, myLatestInputChanges.toEnd);
				}
			}

			// HID not found. May have been hot-plugged. Ignore for now.
		}

		HIDStates::~HIDStates() NOEXCEPT {
			for(auto toHID = myHIDs.toBeginning; toHID < myHIDs.toEnd; ++toHID) {
				toHID->~HIDState();
			}
			Memory::release(myHIDs.toBeginning);
		}


	} // namespace RawInput


} // namespace WinAPI
