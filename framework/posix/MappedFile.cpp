#include "../framework.hpp"
#include "MappedFile.hpp"
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
namespace POSIX {
	bool isFileExistent(NativeCodeUnit const * path) {
		struct stat st;
		return 0 == ::stat(path, &st) && S_ISREG(st.st_mode);
	}
	ReadablyMappedFile::ReadablyMappedFile(NativeCodeUnit const * path)
		: myAddress(nullptr), mySize(0), myFd(-1), myRange() {
		myFd = ::open(path, O_RDONLY);
		if (myFd < 0) Exception::raise("failed to open file");
		struct stat st;
		if (0 != ::fstat(myFd, &st) || st.st_size < 0) {
			::close(myFd); myFd = -1;
			Exception::raise("failed to stat file");
		}
		mySize = static_cast<Size>(st.st_size);
		if (0 == mySize) {
			myRange = Range<Byte const>{ static_cast<Byte const *>(nullptr), static_cast<Byte const *>(nullptr) };
			return;
		}
		myAddress = ::mmap(nullptr, mySize, PROT_READ, MAP_PRIVATE, myFd, 0);
		if (MAP_FAILED == myAddress) {
			myAddress = nullptr; ::close(myFd); myFd = -1;
			Exception::raise("failed to mmap file");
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
