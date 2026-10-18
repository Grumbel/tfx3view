#include "../framework/framework.hpp"
#include "ADF ASC.hpp"

#include "../framework/Text.hpp"


namespace libTFX {


	namespace ADF {


		// Constructor. Loads the given .asc file.
		ASC::ASC(
			Range<ASCIICharacter const> itsFile
		)
			: myNumberOfSupershapes(Text::uInt4BfromDecimal(itsFile))
		{
			// TODO: load the other stuff
		}

		// Returns the number of supershapes in the .lst file of the same name.
		Number ASC::numberOfSupershapes() const {
			return myNumberOfSupershapes;
		}


	} // namespace ADF


} // namespace libTFX
