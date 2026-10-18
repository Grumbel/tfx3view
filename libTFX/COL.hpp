namespace libTFX {


	// .col files are used to store color palettes, and can be found in the "colours\" folder.
	// The size of a .col file is always 768 B, and it contains a palette of 256 RGB colors.
	// Strings in the TAW executable suggest the following hard-coded palettes:
	//		\mp_col\drone.col			grey palette
	//		\mp_col\att_pat.col			att_pat palette
	//		\mp_col\hei_pal.col			hei_pal palette
	//		\mp_col\acmi2.col			acmi palette
	//		\mp_col\tree.col			tree palette
	//		\mp_col\wep_load.col		weapons palette
	//		\mp_col\fuzzpal.col			awacs fuzzy palette
	//		\mp_col\atc.col				atc palette
	//		\mp_col\1400pal.col			1400pal.col palette
	//		\pcx\multipla\gridpic.pcx	multipla.pcx palette
	//		\pcx\misc\panel.pcx			panel.pcx palette
	//		\pcx\misc\killloss.pcx		killloss.pcx palette
	namespace COL {


		// A color in sRGB color space as TFX uses it in its palettes. Individual channels are in the range of [0, 63].
		struct RGB {
			UnsignedInt1B r;
			UnsignedInt1B g;
			UnsignedInt1B b;
		};


		typedef RGB Palette[256];


	} // namespace COL


} // namespace libTFX