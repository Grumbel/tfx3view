#pragma once

// Interface for anything that writes data as a stream of bytes; e.g. for files or consoles.
class ABSTRACT_BASE OutputStream {
public:

	// Appends the given data to the stream.
	virtual void append(
		Range<Byte const> const &
	) = 0;

protected:

	~OutputStream() NOEXCEPT; // !RECONSIDER! declare 'default' in C++11

};


// Writes ASCII text to a stream.
class ASCIIStreamWriter {
public:

	explicit ASCIIStreamWriter(
		OutputStream &
	);

	OutputStream & bindTo(
		OutputStream &
	);

	void append(
		Range<ASCIICharacter const> const &
	);

private:
	// Must not be 'nullptr'. If output is to be disabled, use a Null output stream.
	OutputStream * myToStream;
};

// Example: log << "oh hai!";
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	ASCIICharacter const * toZeroTerminatedString
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	Range<ASCIICharacter const> const &
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	Range<UTF16Unit const> const &
);

// Example: log << '!';
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	ASCIICharacter
);

// Example: log << u"oh hai!";
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	UTF16Unit const * toZeroTerminatedString
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	UnsignedInt1B
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	UnsignedInt2B
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	UnsignedInt4B
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	UnsignedInt8B
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	SignedInt1B
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	SignedInt2B
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	SignedInt4B
);

ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	SignedInt8B
);

// ptrdiff_t / ssize_t on LP64 Linux are 'long'; disambiguate from the fixed-width overloads.
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	long				number
);
ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &	stream,
	unsigned long		number
);


ASCIIStreamWriter & operator << (
	ASCIIStreamWriter &,
	double
);

// The standard streams, used by the framework for basic input / output. Must be instantiated by the actual application, e.g.
//	as 'NullStream' or as 'WinAPI::StandardOutputStream'.
extern ASCIIStreamWriter out;
extern ASCIIStreamWriter errors;