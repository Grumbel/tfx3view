#include "../framework.hpp"
#include "StandardOutputStream.hpp"
#include <unistd.h>
namespace POSIX {
	StandardOutputStream::StandardOutputStream(bool redirectToStdErr)
		: myFd(redirectToStdErr ? 2 : 1) {}
	void StandardOutputStream::append(Range<Byte const> const & output) {
		if (0 == lengthOf(output)) return;
		Byte const * p = output.toBeginning;
		Size remaining = lengthOf(output);
		while (remaining > 0) {
			ssize_t n = ::write(myFd, p, remaining);
			if (n <= 0) break;
			p += n;
			remaining -= static_cast<Size>(n);
		}
	}
}
