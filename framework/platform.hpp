#pragma once

// Thin platform abstraction so libTFX and the rest of the tree can avoid
// hard-wiring Windows:: types. Include this instead of Windows.hpp where
// only mapped files / CPU counters / path existence are needed.

#include "framework.hpp"

#if defined(COMPILED_FOR_WINDOWS)
#	include "Windows.hpp"
namespace Platform {
	using ReadablyMappedFile = Windows::ReadablyMappedFile;
	inline bool isFileExistent(NativeCodeUnit const * path) {
		return Windows::isFileExistent(path);
	}
	inline UnsignedInt8B cpuCounter() {
		return Windows::cpuCounter();
	}
}
#elif defined(COMPILED_FOR_LINUX)
#	include "posix/MappedFile.hpp"
#	include <chrono>
namespace Platform {
	using ReadablyMappedFile = POSIX::ReadablyMappedFile;
	inline bool isFileExistent(NativeCodeUnit const * path) {
		return POSIX::isFileExistent(path);
	}
	inline UnsignedInt8B cpuCounter() {
		using clock = std::chrono::high_resolution_clock;
		return static_cast<UnsignedInt8B>(
			std::chrono::duration_cast<std::chrono::nanoseconds>(
				clock::now().time_since_epoch()
			).count()
		);
	}
}
#else
#	error define COMPILED_FOR_WINDOWS or COMPILED_FOR_LINUX
#endif
