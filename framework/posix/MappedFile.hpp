#pragma once
#include "../framework.hpp"
#include "../RangeWithCapacity.hpp"
namespace POSIX {
	class ReadablyMappedFile {
	public:
		explicit ReadablyMappedFile(NativeCodeUnit const * zeroTerminatedPath);
		~ReadablyMappedFile() NOEXCEPT;
		ReadablyMappedFile(ReadablyMappedFile const &) = delete;
		ReadablyMappedFile & operator=(ReadablyMappedFile const &) = delete;
		Range<Byte const> const & range() const { return myRange; }
	private:
		void * myAddress;
		Size mySize;
		int myFd;
		Range<Byte const> myRange;
	};
	bool isFileExistent(NativeCodeUnit const * zeroTerminatedPath);
}
