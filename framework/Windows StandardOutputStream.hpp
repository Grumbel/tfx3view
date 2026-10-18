#pragma once
#include "Windows.hpp"

#include "output streams.hpp"


namespace Windows {


	// An output stream which is bound to the standard output/error streams.
	// Does not use exceptions, dynamic memory allocation or error signals. (If a stream cannot be created, where should the
	//	failure be written to? Also, this class is often used at program startup, before error handling mechanisms are
	//	initialized (as they rely on it).)
	class StandardOutputStream
		: public OutputStream
	{
	public:

		explicit StandardOutputStream(
			bool redirectToStdErr
		);

		// Appends the given output to the file stream and increases its size accordingly.
		void append(
			Range<Byte const> const & output
		) override;

	private:
		WinAPI::Handle myHandle;
	};


} // namespace Windows