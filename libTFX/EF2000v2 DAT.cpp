#include "../framework/framework.hpp"


namespace libTFX {


	namespace EF2000v2 {


		namespace DAT {


			// Many important values in EF2000 are obfuscated to hide the structure of the file. These functions compute the
			//	original values.
			// In fact, the obfuscation is just an XOR with the magic value 0x35812B85.
			ASCIICharacter deobfuscated(
				ASCIICharacter const value
			) {
				return ASCIICharacter(UnsignedInt1B(value) ^ 0x85);
			}
			UnsignedInt2B deobfuscated(
				UnsignedInt2B const value
			) {
				return value ^ 0x2B85;
			}
			UnsignedInt4B deobfuscated(
				UnsignedInt4B const value
			) {
				return value ^ 0x35812B85;
			}


		} // namespace DAT


	} // namespace EF2000v2


} // namespace libTFX
