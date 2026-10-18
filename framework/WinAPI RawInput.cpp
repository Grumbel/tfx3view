#include "WinAPI RawInput.hpp"



#pragma comment(lib, "User32.lib")
extern "C" {

	UnsignedInt4B WINAPI_CALL GetRawInputData(
		WinAPI::RawInput::Handle	hRawInput,
		UnsignedInt4B				uiCommand,
		void *						pData,
		UnsignedInt4B *				pcbSize,
		UnsignedInt4B				cbSizeHeader
	);

	SignedInt4B WINAPI_CALL RegisterRawInputDevices(
		WinAPI::RawInput::Device const *	pRawInputDevices,
		UnsignedInt4B						uiNumDevices,
		UnsignedInt4B						cbSize
	);

} // extern "C"



namespace WinAPI {


	namespace RawInput {


		// Tries to listen to the given devices. Returns 'true' on success. The according window will then start receiving
		//	'WM_INPUT' messages.
		bool tryToListenTo(
			Device const * const toBeginning,
			Device const * const toEnd
		) {
			assert("invalid device list", toEnd >= toBeginning);

			return 0 != RegisterRawInputDevices(toBeginning, UnsignedInt4B(toEnd - toBeginning), sizeof *toBeginning);
		}

		// Retrieves the header of a block of raw input.
		WinAPI::RawInput::Header const headerOf(
			WinAPI::RawInput::Handle const handle
		) {
			WinAPI::RawInput::Header result;

			// '0x10000005' corresponds to 'RID_HEADER'.
			auto headerSizeForAPI = UnsignedInt4B(sizeof result);
			auto const retrievedSize = GetRawInputData(handle, 0x10000005, &result, &headerSizeForAPI, sizeof result);
			assert("RawInput error", sizeof result == retrievedSize);

			return result;
		}

		// Retrieves a block of raw input from the given handle.
		WinAPI::RawInput::RawInput const rawInputOf(
			WinAPI::RawInput::Handle const handle
		) {
			WinAPI::RawInput::RawInput result;

			// '0x10000003' corresponds to 'RID_INPUT'.
			auto inputSizeForAPI = UnsignedInt4B(sizeof result);
			auto const retrievedSize = GetRawInputData(handle, 0x10000003, &result, &inputSizeForAPI, sizeof(Header));
			assert("RawInput error", UnsignedInt4B(-1) != retrievedSize);

			return result;
		}



	} // namespace RawInput


} // namespace WinAPI
