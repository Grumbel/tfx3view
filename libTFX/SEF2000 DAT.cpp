#include "../framework/framework.hpp"

#include "EF2000 DAT.hpp"
#include "SEF2000 DAT.hpp"


namespace libTFX {


	namespace SEF2000 {


		namespace DAT {


			Hash computeHashOf(
				Path const & path
			) {
				assert("invalid path", 15 >= path.length);
				Number const length = path.length;

				UnsignedInt1B v3 = 0;
				SignedInt2B v5 = 0;
				UnsignedInt1B bitmap = 0;

				auto character = path.data[0];
				if(0 < length) {
					UnsignedInt i = 0;
					do {
						if((0 < i) && (character != '_')) {
							bitmap <<= 1;
							if(character < path.data[i]) {
								bitmap |= 1;
							}
						}
						character = path.data[i];
						if('_' == character) {
							v3 = UnsignedInt1B(v3 - i);
						} else {
							v5 = (v5 & 0xFF00) | ((character + v5) & 0xFF);
							v5 = (v5 & 0xFF) | ((((v5 >> 8) & 0xFF) + v5) << 8);
							v3 = character ^ UnsignedInt1B(2 * v3);
						}
					}
					while(++i < length);
				}
				return (v3 << 8) | ((v5 & 0xFF00) << 8) | ((v5 & 0xF) << 24) | ((length & 0xF) << 28) | bitmap;
			}


		} // namespace DAT


	} // namespace SEF2000


} // namespace libTFX
