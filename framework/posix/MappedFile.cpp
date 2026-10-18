#include "../framework.hpp"
#include "MappedFile.hpp"
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstring>

namespace POSIX {

	bool isFileExistent(NativeCodeUnit const * path) {
		struct stat st;
		return 0 == ::stat(path, &st) && S_ISREG(st.st_mode);
	}

	static void raiseWithPath(char const * what, NativeCodeUnit const * path) {
		char buf[512];
		int err = errno;
		std::snprintf(
			buf, sizeof buf,
			"%s: %s (%s)",
			what,
			path ? path : "(null)",
			err ? std::strerror(err) : "unknown error"
		);
		Exception::raise(buf);
	}

	ReadablyMappedFile::ReadablyMappedFile(NativeCodeUnit const * path)
		: myAddress(nullptr), mySize(0), myFd(-1), myRange() {
		myFd = ::open(path, O_RDONLY);
		if (myFd < 0) raiseWithPath("cannot open file", path);
		struct stat st;
		if (0 != ::fstat(myFd, &st) || st.st_size < 0) {
			::close(myFd); myFd = -1;
			raiseWithPath("cannot stat file", path);
		}
		mySize = static_cast<Size>(st.st_size);
		if (0 == mySize) {
			myRange = Range<Byte const>{ static_cast<Byte const *>(nullptr), static_cast<Byte const *>(nullptr) };
			return;
		}
		myAddress = ::mmap(nullptr, mySize, PROT_READ, MAP_PRIVATE, myFd, 0);
		if (MAP_FAILED == myAddress) {
			myAddress = nullptr; ::close(myFd); myFd = -1;
			raiseWithPath("cannot mmap file", path);
		}
		{
			auto const toBegin = static_cast<Byte const *>(myAddress);
			myRange = Range<Byte const>{ toBegin, toBegin + mySize };
		}
	}

	ReadablyMappedFile::~ReadablyMappedFile() NOEXCEPT {
		if (myAddress && mySize) { ::munmap(myAddress, mySize); myAddress = nullptr; }
		if (myFd >= 0) { ::close(myFd); myFd = -1; }
	}
}
