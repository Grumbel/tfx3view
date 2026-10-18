namespace Formats {


	namespace BMP {


#		pragma pack(push, 1)

		struct FileHeader {
			UnsignedInt2B	bfType;
			UnsignedInt4B	bfSize;
			UnsignedInt2B	bfReserved[2];
			UnsignedInt4B	bfOffBits;
		};

		struct Header {
			UnsignedInt4B	biSize;
			UnsignedInt4B	biWidth;
			SignedInt4B		biHeight;
			UnsignedInt2B	biPlanes;
			UnsignedInt2B	biBitCount;
			UnsignedInt4B	biCompression;
			UnsignedInt4B	biSizeImage;
			SignedInt4B		biXPelsPerMeter;
			SignedInt4B		biYPelsPerMeter;
			UnsignedInt4B	biClrUsed;
			UnsignedInt4B	biClrImportant;
		};

		struct Headers {
			FileHeader	file;
			Header		info;
		};

		struct BGR24 {
			UnsignedInt1B b;
			UnsignedInt1B g;
			UnsignedInt1B r;
		};

#		pragma pack(pop)


		// A collection of pixels:
		//	• 32-bit RGBC in sRGB color space
		//	• origin at the bottom left
		//	• no padding
		struct Pixels_r8g8b8c8_sRGB {
			UnsignedInt4B	width;
			UnsignedInt4B	height;
			Graphics::RGBC	pixels[];
		};

		// Tries to load the given BMP file. On success, returns a pointer to its pixels which must later be released via
		//	'Memory::release()'.
		// In case of an error, 'nullptr' is returned.
		Pixels_r8g8b8c8_sRGB * tryToLoad(
			Range<Byte const> file
		);

		void tryToSave(
			Pixels_r8g8b8c8_sRGB const &	pixels,
			UTF16Unit const * const			toZeroTerminatedPath
		);


	} // namespace BMP


} // namespace Formats