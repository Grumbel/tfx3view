namespace libTFX {


	namespace ADF {
		// TODO: actually implement these files; call them 3D files (just as TFX does)


		// .txt files are the core scripts of levels. They decide what texture set to load, where to place the Sun, the Moon and
		//	cloud layers, and so on.
		//	• In TFX3, there are twelve .txt files:
		//		— "lev\red0600.txt" (06:00–08:00)
		//		— "lev\red0800.txt" (08:00–10:00)
		//		— "lev\red1000.txt" (10:00–12:00)
		//		— "lev\red1200.txt" (12:00–14:00)
		//		— "lev\red1400.txt" (14:00–16:00)
		//		— "lev\red1600.txt" (16:00–18:00)
		//		— "lev\red1800.txt" (18:00–20:00)
		//		— "lev\red2000.txt" (20:00–22:00)
		//		— "lev\redmoon.txt" (22:00–06:00 moonlit)
		//		— "lev\rednomo.txt" (22:00–06:00 moonless)
		//		— "lev\rednvg.txt"  (22:00–06:00 with night vision goggles)
		//		— "lev\rednvg2.txt" (?)
		//	• In EF2000, there are seven .txt files:
		//		— "lev\pd_cr.txt"
		//		— "lev\pd_rn.txt"
		//		— "lev\pn_cd.txt"
		//		— "lev\pn_cr.txt"
		//		— "lev\pn_rn.txt"
		//		— "lev\pt_cd.txt"
		//		— "lev\pt_cr.txt"
		struct TXT {
			// The name of the "lev\*.asc", "lev\*.lst" and "lev\*.env" file to use as environment.
			ASCIICharacter	load_world[8 + 1]; // length limit guessed
			// The name of the "3\*" file to use as texture list. This actually uses the file extension, so we must use a full
			//	string here.
			ASCIICharacter	_3d_file[16 + 1];
			// The name of the "colours\*.col" file to use as color palette.
			ASCIICharacter	colorPaletteIdentifier[8 + 1];

			struct CloudLayer {
				UnsignedInt		heightInFeet;
				ASCIICharacter	identifier[8 + 1];
				UnsignedInt		unknown0;
				UnsignedInt		unknown1;
			};
			CloudLayer		clouds[1];
		};


		extern TXT const LEV_RED0600_TXT;

		extern TXT const LEV_RED0800_TXT;

		extern TXT const LEV_RED1000_TXT;

		extern TXT const LEV_RED1200_TXT;

		extern TXT const LEV_RED1400_TXT;

		extern TXT const LEV_RED1600_TXT;

		extern TXT const LEV_RED1800_TXT;

		extern TXT const LEV_RED2000_TXT;

		extern TXT const LEV_REDMOON_TXT;

		extern TXT const LEV_REDNOMO_TXT;

		extern TXT const LEV_REDNVG_TXT;


	} // namespace ADF


} // namespace libTFX