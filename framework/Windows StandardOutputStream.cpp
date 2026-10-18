#include "Windows StandardOutputStream.hpp"


extern "C" { // in "Kernel32.lib", always linked

	SignedInt4B WINAPI_CALL WriteFile(
		WinAPI::Handle	hFile,
		void const *	lpBuffer,
		UnsignedInt4B	nNumberOfBytesToWrite,
		UnsignedInt4B *	lpNumberOfBytesWritten,
		void *			lpOverlapped // TODO
	);

} // extern "C"


namespace Windows {


	StandardOutputStream::StandardOutputStream(
		bool const redirectToStdErr
	)
		: myHandle(redirectToStdErr ? Windows::getStderr() : Windows::getStdout())
	{
		assert("invalid std stream", WinAPI::invalidHandleValue != myHandle);
	}

	// Appends the given output to the file stream and increases its size accordingly.
	void StandardOutputStream::append(
		Range<Byte const> const & output
	) {
		assert("invalid std stream", WinAPI::invalidHandleValue != myHandle);
		assert("std output too long", 0x7FFFFFFF >= sizeOf(output));
		assert("invalid std output", nullptr != output.toBeginning);

		UnsignedInt4B writtenSize = 0u;
		WriteFile(myHandle, toBeginningOf(output), UnsignedInt4B(sizeOf(output)), &writtenSize, nullptr);
	}


} // namespace Windows
