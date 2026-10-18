#pragma once
#include "../output streams.hpp"
namespace POSIX {
	class StandardOutputStream : public OutputStream {
	public:
		explicit StandardOutputStream(bool redirectToStdErr);
		void append(Range<Byte const> const & output) override;
	private:
		int myFd;
	};
}
