#include "libTFX.hpp"
#include "ADF TXT.hpp"


namespace libTFX {


	namespace ADF {


		TXT const LEV_RED0600_TXT = {
			"redsea",		// load_world
			"red0600.ini",	// 3d_file
			"0600pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 } // !TODO! should be clds0600, but these don't exist
			}
		};

		TXT const LEV_RED0800_TXT = {
			"redsea",		// load_world
			"red0800.ini",	// 3d_file
			"0800pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 } // !TODO! should be clds0800, but these don't exist
			}
		};

		TXT const LEV_RED1000_TXT = {
			"redsea",		// load_world
			"red1000.ini",	// 3d_file
			"1000pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 }
			}
		};

		TXT const LEV_RED1200_TXT = {
			"redsea",		// load_world
			"red1200.ini",	// 3d_file
			"1200pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 } // !TODO! should be clds1200, but these don't exist
			}
		};

		TXT const LEV_RED1400_TXT = {
			"redsea",		// load_world
			"red1400.ini",	// 3d_file
			"1400pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 } // !TODO! should be clds1400, but these don't exist
			}
		};

		TXT const LEV_RED1600_TXT = {
			"redsea",		// load_world
			"red1600.ini",	// 3d_file
			"1600pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 } // !TODO! should be clds1600, but these don't exist
			}
		};

		TXT const LEV_RED1800_TXT = {
			"redsea",		// load_world
			"red1800.ini",	// 3d_file
			"1800pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 } // !TODO! should be clds1800, but these don't exist
			}
		};

		TXT const LEV_RED2000_TXT = {
			"redsea",		// load_world
			"red1800.ini",	// 3d_file
			"2000pal",		// loadpal
			{
				{ 15000, "clds1000", 00000, 95000 } // !TODO! should be clds2000, but these don't exist
			}
		};

		TXT const LEV_REDMOON_TXT = {
			"redsea",		// load_world
			"redmoon.ini",	// 3d_file
			"moonpal",		// loadpal
			{ } // no clouds
		};

		TXT const LEV_REDNOMO_TXT = {
			"redsea",		// load_world
			"rednomo.ini",	// 3d_file
			"nomopal",		// loadpal
			{ } // no clouds
		};

		TXT const LEV_REDNVG_TXT = {
			"redsea",		// load_world
			"rednomo.ini",	// 3d_file
			"nvgpal",		// loadpal
			{ } // no clouds
		};


	} // namespace ADF


} // namespace libTFX
