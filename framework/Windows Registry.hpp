#pragma once
#include "WinAPI.hpp"


namespace Windows {


	namespace Registry {


		typedef struct KernelHive * HiveHandle; // 'HKEY'
		HiveHandle const HKEY_CLASSES_ROOT	= HiveHandle(0x80000000);
		HiveHandle const HKEY_CURRENT_USER	= HiveHandle(0x80000001);
		HiveHandle const HKEY_LOCAL_MACHINE	= HiveHandle(0x80000002);
		HiveHandle const HKEY_USERS			= HiveHandle(0x80000003);


		typedef struct KernelKey * KeyHandle; // 'HKEY'


		// Tries to open the given key for reading. If the key cannot be found, 'nullptr' is returned. Otherwise, the key must
		//	be closed with 'close()'.
		KeyHandle tryToOpenKeyForReading(
			HiveHandle			itsHive,
			UTF16Unit const *	itsPath
		);

		void close(
			KeyHandle
		);

		// Tries to read the given key as a UTF16 string. Returns 'true' if successful. The string is not necessarily null-
		//	-terminated.
		bool tryToReadValue(
			KeyHandle			itsKey,
			UTF16Unit const *	itsName,
			UTF16Unit *			toResult,
			Number				capacity
		);
		template <
			Number capacity
		> bool tryToReadValue(
			KeyHandle const			itsKey,
			UTF16Unit const * const	itsName,
			UTF16Unit (&			result)[capacity]
		) {
			return tryToReadValue(itsKey, itsName, result, capacity);
		}

		// Tries to read the given key as binary data. Returns 'true' if successful.
		bool tryToReadValue(
			KeyHandle			itsKey,
			UTF16Unit const *	itsName,
			void *				toResult,
			Number				requiredSize
		);
		template <
			typename Type
		> bool tryToReadValue(
			KeyHandle const			itsKey,
			UTF16Unit const * const	itsName,
			Type &					result
		) {
			return tryToReadValue(itsKey, itsName, &result, sizeof result);
		}


	} // namespace Registry


} // namespace Windows
