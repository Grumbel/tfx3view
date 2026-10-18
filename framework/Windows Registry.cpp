#include "Windows Registry.hpp"



enum KeyRights : UnsignedInt4B {
	read  = 0x00020019, // KEY_READ
	write = 0x00020006	// KEY_WRITE
};


enum ValueType : UnsignedInt4B {
	none,						// 'REG_NONE'
	utf16,						// 'REG_SZ'
	utf16ToExpand,				// 'REG_EXPAND_SZ'
	binary,						// 'REG_BINARY'
	unsignedInt4B,				// 'REG_DWORD', 'REG_DWORD_LITTLE_ENDIAN'
	unsignedInt4BBigEndian,		// 'REG_DWORD_BIG_ENDIAN'
	link,						// 'REG_LINK'
	doubleZeroTerminatedUTF16,	// 'REG_MULTI_SZ'
	resourceList,				// 'REG_RESOURCE_LIST'
	fullResourceDescriptor,		// 'REG_FULL_RESOURCE_DESCRIPTOR'
	resourceRequirementsList,	// 'REG_RESOURCE_REQUIREMENTS_LIST'
	unsignedInt8B				// 'REG_QWORD', 'REG_QWORD_LITTLE_ENDIAN'
};



#pragma comment(lib, "Advapi32.lib")
extern "C" {

	UnsignedInt4B WINAPI_CALL RegOpenKeyExW(
		Windows::Registry::HiveHandle	hKey,
		UTF16Unit const *				lpSubKey,
		UnsignedInt4B					ulOptions,
		KeyRights						samDesired,
		Windows::Registry::KeyHandle *	phkResult
	);

	UnsignedInt4B WINAPI_CALL RegQueryValueExW(
		Windows::Registry::KeyHandle	hKey,
		UTF16Unit const *				lpValueName,
		UnsignedInt4B *					lpReserved,
		ValueType *						lpType,
		void *							lpData,
		UnsignedInt4B *					lpcbData
	);

	UnsignedInt4B WINAPI_CALL RegCloseKey(
		Windows::Registry::KeyHandle hKey
	);

}


namespace Windows {


	namespace Registry {


		// Tries to open the given key for reading. If the key cannot be found, 'nullptr' is returned. Otherwise, the key must
		//	be closed with 'close()'.
		KeyHandle tryToOpenKeyForReading(
			HiveHandle const		itsHive,
			UTF16Unit const * const	itsPath
		) {
			KeyHandle result;
			if(0 == RegOpenKeyExW(itsHive, itsPath, 0u, KeyRights::read, &result)) {
				return result;
			} else {
				return nullptr;
			}
		}

		void close(
			KeyHandle const key
		) {
			RegCloseKey(key);
		}

		// Tries to read the given key as a UTF16 string. Returns 'true' if successful. The string is not necessarily null-
		//	-terminated.
		bool tryToReadValue(
			KeyHandle const			itsKey,
			UTF16Unit const * const	itsName,
			UTF16Unit * const		toResult,
			Number const			capacity
		) {
			auto type = ValueType::none;
			UnsignedInt4B size = 0;
			RegQueryValueExW(itsKey, itsName, nullptr, &type, nullptr, &size);
			if(ValueType::utf16 == type && sizeof(UTF16Unit) * capacity >= size) {
				RegQueryValueExW(itsKey, itsName, nullptr, nullptr, toResult, &size);
				return true;
			} else {
				return false;
			}
		}

		// Tries to read the given key as binary data. Returns 'true' if successful.
		bool tryToReadValue(
			KeyHandle const			itsKey,
			UTF16Unit const * const	itsName,
			void * const			toResult,
			Number const			requiredSize
		) {
			auto type = ValueType::none;
			UnsignedInt4B size = 0;
			RegQueryValueExW(itsKey, itsName, nullptr, &type, nullptr, &size);
			if(ValueType::binary == type && requiredSize == size) {
				RegQueryValueExW(itsKey, itsName, nullptr, nullptr, toResult, &size);
				return true;
			} else {
				return false;
			}
		}


	} // namespace Registry


} // namespace Windows
