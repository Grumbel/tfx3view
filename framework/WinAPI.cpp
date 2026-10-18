#include "framework.hpp"



namespace WinAPI {


	// MSDN — "MEMORYSTATUSEX structure (Windows)"
	struct MemoryStatus {
		UnsignedInt4B dwLength;
		UnsignedInt4B dwMemoryLoad;
		UnsignedInt8B ullTotalPhys;
		UnsignedInt8B ullAvailPhys;
		UnsignedInt8B ullTotalPageFile;
		UnsignedInt8B ullAvailPageFile;
		UnsignedInt8B ullTotalVirtual;
		UnsignedInt8B ullAvailVirtual;
		UnsignedInt8B ullAvailExtendedVirtual;
	};


	// Extracts the two least significand bytes from the given integer value. Equals 'GET_X_LPARAM'.
	UnsignedInt2B bytes0And1Of(
		UnsignedInt4B const value
	) {
		return value & 0xFFFF;
	}
	SignedInt2B bytes0And1Of(
		SignedInt4B const value
	) {
		return value & 0xFFFF;
	}
	UnsignedInt2B bytes0And1Of(
		UnsignedInt8B const value
	) {
		return value & 0xFFFF;
	}
	SignedInt2B bytes0And1Of(
		SignedInt8B const value
	) {
		return value & 0xFFFF;
	}

	// Extracts the 3rd and 4th least significand bytes from the given integer value. Equals 'GET_Y_LPARAM'.
	UnsignedInt2B bytes2And3Of(
		UnsignedInt4B const value
	) {
		return (value >> 16) & 0xFFFF;
	}
	SignedInt2B bytes2And3Of(
		SignedInt4B const value
	) {
		return SignedInt2B(bytes2And3Of(UnsignedInt4B(value)));
	}
	UnsignedInt2B bytes2And3Of(
		UnsignedInt8B const value
	) {
		return (value >> 16) & 0xFFFF;
	}
	SignedInt2B bytes2And3Of(
		SignedInt8B const value
	) {
		return SignedInt2B(bytes2And3Of(UnsignedInt8B(value)));
	}


} // namespace WinAPI
