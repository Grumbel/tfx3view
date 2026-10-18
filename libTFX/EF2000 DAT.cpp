#include "../framework/framework.hpp"

#include "EF2000 DAT.hpp"

#include "../framework/internal/Visual C++ intrinsics.hpp" // intrinsics to optimize RA decompression



namespace {


	// This decompression algorithm has been developed by Benjamin Haisch (john_doe@techie.com) in 2006. According to the
	//	original documentation (published in XeNTaX Forum — "Request for inclusion of TAW in the list of games", pg. 6, offline
	//	as of 2011),
	//
	//		"You may use this code freely as long as you give me credit for it".
	//
	// According to john_doe, the compression method used is "basically an LZ77-based algorithm with Huffman"
	//	(http://forum.xentax.com/viewtopic.php?p=17623#p17623). A little more specific:
	//
	//		"Essentially it reads a byte as bitbuffer, and reads bits from this. If all 8 bits are used, it reads another byte.
	//		 Depending on the bits it does more processing. In the end, it's one of two modes:
	//			1. copy raw bytes from the input to the output
	//			2. copy a number bytes from some offset in the output to the current offset into the output
	//		 The copy counts, lengths and offsets are calculated via the tables (lengthTable etc.)"
	//
	//	(http://forum.xentax.com/viewtopic.php?p=17649#p17649).
	struct Context {
		UnsignedInt1B			countTables[2][512];
		UnsignedInt1B			lengthTables[2][512];
		UnsignedInt1B			offsetTables[2][32];
		UnsignedInt1B const *	input;
		Number					bitsLeft;
		UnsignedInt1B			bitBuffer;
	};

	// called 204,068,081 times in TFX3
	INLINE_CODE // called just once
	UnsignedInt getBit(
		Context & context
	) {
		if(0u == context.bitsLeft) {
			context.bitBuffer = *context.input;
			++context.input;
			context.bitsLeft = 8u;
		}
		UnsignedInt const bit = (context.bitBuffer & 0x80) >> 7u;
		context.bitBuffer = Byte(0xFF & (context.bitBuffer << 1u));
		--context.bitsLeft;
		return bit;
	}
	bool getBool(
		Context & context
	) {
		if(0u == context.bitsLeft) {
			context.bitBuffer = *context.input;
			++context.input;
			context.bitsLeft = 8u;
		}
		UnsignedInt const bit = (context.bitBuffer & 0x80);
		context.bitBuffer = Byte(0xFF & (context.bitBuffer << 1u));
		--context.bitsLeft;
		return 0u != bit;
	}

	UnsignedInt loadBits( // called 1,114,656 times for 6,135,498 bits in TFX3
		Context &	context,
		Number		numberOfRequestedBits
	) {
		UnsignedInt value = 0u;
		singleBufferExtraction: // repeated 24,485,344 times in TFX3

			if(0u == context.bitsLeft) { // 56 % probability
				context.bitBuffer = *context.input;
				++context.input;
				context.bitsLeft = 8u;
			}

			if(numberOfRequestedBits > context.bitsLeft) { // 50 % probability in TFX3

				value = (value << context.bitsLeft) | (context.bitBuffer >> (8u - context.bitsLeft));
				numberOfRequestedBits = numberOfRequestedBits - context.bitsLeft;
				context.bitBuffer = 0;
				context.bitsLeft = 0;
				goto singleBufferExtraction; // read the remaining bits from the next buffered byte

			} else { // 50 % probability in TFX3

				value = (value << numberOfRequestedBits) | (context.bitBuffer >> (8u - numberOfRequestedBits));
				context.bitBuffer = Byte(0xFF & (context.bitBuffer << numberOfRequestedBits));
				context.bitsLeft = context.bitsLeft - numberOfRequestedBits;
				return value; // no bits left

			}
	}

	void loadTable(
		Context &		context,
		UnsignedInt1B *	table1,
		UnsignedInt1B *	table2
	) {
		UnsignedInt count = 2u * (*context.input);
		++context.input;
		assert("invalid table length", 0u < count);
		UnsignedInt len1 = 1u + loadBits(context, 3u);
		UnsignedInt len2 = 1u + loadBits(context, 3u);
		do { // reached 1,044,248 times in TFX3

			UnsignedInt value;
			if(true == getBool(context)) { // 53 % probability in TFX3

				value = loadBits(context, len2);
				*table2 = UnsignedInt1B(value);
				value = 0u;

			} else { // 47 % probability in TFX3

				value = loadBits(context, len1);

			}
			*table1 = UnsignedInt1B(value);
			++table1;
			++table2;
			--count;
		} while(0u < count);
	}

	template <
		Number tableLength
	> UnsignedInt loadValue(
		Context &			context,
		UnsignedInt1B const	tables[2][tableLength]
	) {
		UnsignedInt   index;
		UnsignedInt1B value = 0u;

		do { // reached 94,698,618 times in TFX3
			index = (value << 1u) | getBit(context);
			value = tables[0][index];
		} while(0u != value);

		return tables[1][index];
	}

	UnsignedInt loadCount(
		Context & context
	) {
		return loadValue(context, context.countTables);
	}

	INLINE_CODE // called just once
	UnsignedInt loadLength(
		Context & context
	) {
		UnsignedInt length = loadValue(context, context.lengthTables);
		if(255u == length) { // 0.1 % probability

			UnsignedInt len_hi = loadBits(context, 2u);
			UnsignedInt len_lo = *context.input;
			++context.input;
			length = ((len_hi << 8u) | len_lo) + 255u;

		}
		return length;
	}

	INLINE_CODE // called just once
	SignedInt loadOffset(
		Context & context
	) {
		SignedInt offset = loadValue(context, context.offsetTables);
		if(2u <= offset) { // reached 11,220,982 times
			UnsignedInt bitcount = offset - 1u;
			offset = (1u << bitcount) | loadBits(context, bitcount);
		}
		return ~offset;
	}

	Size decompressData(
		Byte const *	toInputsBeginning,
		Byte *			toOutputsBeginning
	) {
		Byte * toOutput = toOutputsBeginning;

		Context context;
		context.input		= toInputsBeginning + 13u;
		// Initialize the buffer with one first bit read.
		context.bitsLeft	= 7;
		context.bitBuffer	= 0xFF & ((*(toInputsBeginning + 12u)) << 1u);

		do { // 9,781 times in TFX3

			UnsignedInt blocksize = reinterpret_cast<UnsignedInt2B const &>(*context.input);
			context.input += 2u;

			/* load tables */
			loadTable(context, context.lengthTables[0], context.lengthTables[1]);
			loadTable(context, context.countTables[0], context.countTables[1]);
			loadTable(context, context.offsetTables[0], context.offsetTables[1]);

			/* process the block */
			while(0u < blocksize) { // reached 11,410,713 times in TFX3

				auto const copyCount = loadCount(context);
				// !MODIFICATION! Was "memcpy()" before; but since most copy counts are small, 'rep movsb' is used instead.
				__movsb(toOutput, context.input, copyCount);
				context.input += copyCount;
				toOutput += copyCount;
				auto const length = loadLength(context);
				if(0u < length) { // > 99 % probability in TFX3
					auto const offset = loadOffset(context);

					/* don't use memcpy here because source and dest can overlap */
					// The loop can be simplified to a single 'rep movsb' instruction. Although this is only advicable for
					//	counts up to three bytes, it is still faster than a manual copy loop (overall performance improved by
					//	5 %).
					__movsb(toOutput, toOutput + offset, length);
					toOutput += length;

				}
				--blocksize;
			}

		} while(true == getBool(context));

		return toOutput - toOutputsBeginning;
	}


} // namespace



namespace libTFX {


	namespace EF2000 {


		namespace DAT {


			namespace RA {


				void decompress(
					Range<Byte> const &			destination,
					Range<Byte const> const &	source
				) {
					assert("invalid RA decompression destination", nullptr != destination.toBeginning);
					assert("invalid RA decompression destination", destination.toBeginning <= destination.toEnd);
					assert("invalid RA decompression source", nullptr != source.toBeginning);
					assert("invalid RA decompression source", source.toBeginning <= source.toEnd);

					Size const expectedDecompressedSize = destination.toEnd - destination.toBeginning;
					Size const decompressedSize = decompressData(source.toBeginning, destination.toBeginning);

					if(decompressedSize != expectedDecompressedSize) {
						Exception::raise("damaged RA compression");
					}
				}


			} // namespace RA


		} // namespace DAT


	} // namespace EF2000


} // namespace libTFX
