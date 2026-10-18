#pragma once

#include "../framework/framework.hpp"
#include "../framework/Math.hpp"



// Common data structures of all games using DID's TFX engine.
namespace libTFX {


	// An enumeration of all programs using this engine.
	// Used to control version-specific behaviour (one example being different texture paths for each program).
	enum TFXVersion : UnsignedInt1B {

		// TFX (Tactical Fighter eXperiment)

		// The original TFX game, released by DID in 1993 (see http://en.wikipedia.org/wiki/TFX_(computer_game)).
		tfx,
		// "Inferno", released by DID in 1994 (see http://en.wikipedia.org/wiki/Inferno_(video_game)). Technically similar to
		//	TFX (shares 'did.dat' and the shape format).
		inferno,

		// TFX2

		// Initial DOS version (no patch / v2.02 patch / v2.04 patch), released by DID in 1995 (see
		//	http://en.wikipedia.org/wiki/EF2000_(computer_game)).
		ef2000,
		// Super EF2000 (the DOS version, ported to Windows 95, with the TACTCOM upgrade and TCP/IP multiplayer ability),
		//	released in 1996.
		sef2000,
		// EF2000 v2.0 (EF2000, the TACTCOM upgrade, Super EF2000, and the G+ patch all rolled together into one package for
		//	sale in the US), released in 1997.
		ef2000v2,

		// TFX3

		// "F-22: Air Dominance Fighter", released by DID in 1997 (see http://en.wikipedia.org/wiki/F-22:_Air_Dominance_Fighter).
		adf,
		// "F-22 Total Air War", released by DID in 1998 (see http://en.wikipedia.org/wiki/F-22_Total_Air_War).
		taw,

		// "Eurofighter Typhoon" (http://en.wikipedia.org/wiki/Eurofighter_Typhoon_(video_game)) has been removed from this list
		//	because it doesn't seem to use the TFX engine:
		//	• mikew states "[the engine] looks very different to TAW" (http://community.combatsim.com/topic/25920-taw-terrain-format/page__view__findpost__p__5128679).
		//	• The models are in some kind of XML format, as opposed to TFX' shape format.
		//	• The textures are Windows Bitmaps, as opposed to TFX' raw files.

		_number
	};


	// Another enumeration of all major releases using this engine.
	// Many branches (file paths and texture paths) depend on the major version only. These can be greatly simplified by using
	//	their own enumeration.
	enum TFXMajorVersion : UnsignedInt1B { // !RECONSIDER! 'enum class' when Visual Studio 2010 is abandoned
		tfx1,	// either the original TFX game or the similar "Inferno"
		tfx2,	// "EF2000" and its derivatives
		tfx3	// either "F-22: Air Dominance Fighter" or "F-22 Total Air War"
	};


	// Since the terrain used in TFX-based games is huge, we will use fixed-point coordinates here: Covering 2000 km with 32-bit
	//	IEEE 754 floating-point values (whose significand is 24 bits) would yield a precision of 0.12 m, while covering the same
	//	distance with 31-bit integers yields a precision of 0.001 m.
	// (31 bits must be used because vectors can be signed, i.e. they actually need to cover the doubled range.)
	// TFX uses eight feet as its internal unit. Therefore, a world coordinate is actually a fixed-point number with a precision
	//	of the 2048th of a foot.
	struct Coordinate;


	struct Length {
		SignedInt4B i21f11; // 21 bits of integer, 11 bits of fraction

		// Negates the length. Must be a member function due to C++ rules.
		Length const operator - () const {
			Length const result = { -i21f11 };
			return result;
		}

	};


	struct Coordinate {
		SignedInt4B i21f11; // 21 bits of integer, 11 bits of fraction

		// Returns the offset from the coordinate to the origin. Must be a member function due to C++ rules.
		Length const operator - () const {
			Length const result = { -i21f11 };
			return result;
		}

	};

	// Creates a length from the given value, in TFX units (eight feet). The value must be below 2²².
	Length const lengthInUnits(
		SignedInt4B const inUnits
	);

	// Expresses the given length as a floating-point number in TFX units (eight feet). Consider that a loss of precision
	//	might occur.
	float inUnits(
		Length const &
	);

	// Expresses the given length as an integer number in TFX units (eight feet), rounded towards negative infinity. The
	//	value will always be in the range of (-2²², 2²²).
	SignedInt4B truncatedToUnits(
		Length const &
	);

	// Expresses the given length as an integer number in TFX units (eight feet), rounded to nearest. The value will always
	//	be in the range of (-2²², 2²²).
	SignedInt4B roundedToUnits(
		Length const &
	);

	// Creates a coordinate from the given value, in TFX units (eight feet).
	Coordinate const coordinateInUnits(
		SignedInt4B
	);

	// Expresses the given coordinate as a floating-point number in TFX units (eight feet). Consider that a loss of
	//	precision might occur.
	float inUnits(
		Coordinate const &
	);

	// Expresses the given coordinate as a floating-point number in meters. Consider that a loss of precision might occur.
	float inMeters(
		Coordinate const &
	);

	// Expresses the given coordinate as an integer number in TFX units (eight feet), rounded towards negative infinity.
	//	The value will always be below 2²².
	SignedInt4B truncatedToUnits(
		Coordinate const &
	);

	// Expresses the given coordinate as an integer number in TFX units (eight feet), rounded to nearest. The value will
	//	always be below 2²².
	SignedInt4B roundedToUnits(
		Coordinate const &
	);

	Length const absoluteOf(
		Length const &
	);

	Length const operator + (
		Length const &,
		Length const &
	);

	Length const operator - (
		Length const &,
		Length const &
	);

	Length const operator * (
		SignedInt4B const &,
		Length const &
	);

	Length const operator * (
		Length const &,
		SignedInt4B const &
	);

	Length const operator / (
		Length const &,
		SignedInt4B const &
	);

	Length const operator - (
		Coordinate const &,
		Coordinate const &
	);

	Coordinate const operator + (
		Coordinate const &,
		Length const &
	);

	Coordinate const operator - (
		Coordinate const &,
		Length const &
	);

	Length const operator - ( // TODO necessary?
		Length const &,
		Coordinate const &
	);

	SignedInt4B operator / (
		Coordinate const &,
		Length const &
	);

	Coordinate const operator % (
		Coordinate const &,
		Length const &
	);

	// A point in three-dimensional Euclidean space, expressed in right-handed Cartesian coordinates. There is one caveat:
	//	Since the coordinate system is right-handed, but everything takes place above the ground, the Y coordinate must
	//	always be considered a negative number.
	struct Point3D {
		Coordinate x;
		Coordinate y;
		Coordinate z;

		static Point3D const zero;
	};

	struct Vector3D {
		Length x;
		Length y;
		Length z;
	};

	// Returns a point from the three given integer coordinates, in TFX scenario units (eight feet).
	Point3D const pointFromXYZInUnits(
		SignedInt4B,
		SignedInt4B,
		SignedInt4B
	);

	// Returns a point from the three given coordinates, in TFX scenario units (eight feet).
	Point3D const pointFromXYZInUnits(
		float,
		float,
		float
	);
	Point3D const pointFromUnits(
		Math::Point<float, 3> const &
	);

	// Returns a point from the three given coordinates.
	Point3D const pointFromXYZ(
		Coordinate const &,
		Coordinate const &,
		Coordinate const &
	);

	// Returns a vector from the three given integer components, in TFX scenarion units (eight feet).
	Vector3D const vectorFromXYZInUnits(
		SignedInt4B,
		SignedInt4B,
		SignedInt4B
	);

	// Returns a vector from the three given integer components, in TFX scenarion units (eight feet).
	Vector3D const vectorFromXYZInUnits(
		float,
		float,
		float
	);

	Vector3D const operator - (
		Point3D const &,
		Point3D const &
	);

	Point3D const operator + (
		Point3D const &,
		Vector3D const &
	);

	Vector3D const operator * (
		Vector3D const &,
		SignedInt4B
	);

	Vector3D const operator / (
		Vector3D const &,
		SignedInt4B
	);

	Math::Point<float, 3> const inUnits(
		Point3D const &
	);

	Math::Vector<float, 3> const inUnits(
		Vector3D const &
	);


	// Bounding spheres which are commonly used for physics. In contrast to bounding spheres for rendering, these are using
	//	fixed-point numbers. They don't store the radius, but the squared radius, because most geometric computations are more
	//	efficient in computing squared distances.
	struct BoundingSphere3D {
		Point3D			center;
		UnsignedInt8B	squaredRadius_i42f22;
	};


	// Data structures as used in EF2000.
	namespace EF2000 {


		// TODO: Verify order!
		enum TimeOfDay {
			clearNight,
			cloudyNight,
			rainyNight,
			clearTwilight,
			cloudyTwilight,
			rainyTwilight, // TODO: Does this exist?
			clearDay,
			cloudyDay, // TODO: Does this exist?
			rainyDay,
			_number
		};


	} // namespace EF2000


	// Data structures as used in F-22: Air Dominance Fighter.
	namespace ADF {


		// ADF uses a fixed number of times of day. There are eight day times (6:00–22:00, two-hour intervals each) and one
		//	night time (22:00–6:00 with or without Moon). Each time of day uses an individual level file, and often an
		//	individual set of palettes and textures.
		// With the exception of 'heavenly.3', which draws the Sun, Moon and Stars, ADF does not use the values presented here
		//	directly as shape parameters — the values are somehow shifted and used to assemble a bit mask. See the according
		//	instructions (e.g. 003F) in the .3 processor for details.
		enum TimeOfDay {
			_0600to0800,
			_0800to1000,
			_1000to1200,
			_1200to1400,
			_1400to1600,
			_1600to1800,
			_1800to2000,
			_2000to2200,
			moonlitNight,
			moonlessNight,
			_number
		};
		ASCIICharacter const *asString(
			TimeOfDay
		);


		// The kinds of textures ADF uses.
		enum TextureType {

			// "red****\*.tm" file, 256×192 8-byte indexed pixels; always 49,152 B. There are two interpretations:
			//	• The first color is fully transparent; the other colors are looked up in the current color palette. Used for
			//		almost all solid meshes, instrument displays and for terrain.
			//	• The colors are interpreted as transparency levels according to their pixel's values:
			//		  0–31: Full transparency (0) to opaque black (31). Used for shadows and particles.
			//		 32–63: Full transparency (32) to opaque white (63). Used for clouds and particles.
			// In the original ADF, this reinterpretation was done by simply changing the active color palette.
			i8_256x192,

			// "agp\*.raw" file; 64×64 r8g8b8 texels in sRGB color space; always 12,288 B. Unused in the original game, but
			//	designed for high-fidelity effects (e.g. explosions).
			r8g8b8_64x64,

			// "agp\*.raw" file; 64×64 r8g8b8c8 texels in sRGB color space with linear alpha; always 16,384 B. Used for blending
			//	effects (e.g. missile trails) if true color textures are available.
			b8g8r8c8_64x64,

			// "agp\*.raw" file; 128×128 r8g8b8 texels in sRGB color space; always 49,152 B. Used for additive blending of light
			//	(e.g. glare) if true color textures are available.
			r8g8b8_128x128,

			// "agp\*.raw" file; 256×256 r8g8b8 texels in sRGB color space; always 196,608 B. Unused in the original game, but
			//	designed to be used for texture augmentation.
			r8g8b8_256x256,

			// "agp\*.raw" file; 512×256 r8g8b8 texels in sRGB color space; always 393,216 B. Unused in the original game, but
			//	designed for high-fidelity sky backgrounds.
			r8g8b8_512x256,

			// "agp\*.raw" file; 512×512 r8g8b8 texels in sRGB color space; always 786,432 B. Unused in the original game, but
			//	designed for high-fidelity sky backgrounds.
			r8g8b8_512x512,

			_number_____ // for allocation & verification
		};


		// Enumerates all nationalities used in the game.
		enum Nationality {
			neutral,	// no voice file present, but necessary because there is neutral airspace and civil planes
			US,
			UK,
			French,
			Russian,
			Chinese,
			Saudi,
			Yemeni,
			Egyptian,
			Sudanese,
			Ethiopian,
			Eritrean,
			Djiboutian,	// no voice file present, but nontheless necessary — probably the voice file "Djibouti" can be used
			Somalian,
			_number_
		};
		ASCIICharacter const * asString(
			Nationality
		);


		// Enumerates all flight names and airport names used in the game.
		enum Name {
			unknown, // required for hostile / unidentified aircraft
			Magic,		// (US/UK/FR) E3
			Carpet,		// (US/UK/FR) E8
			Texaco,		// (US/UK/FR) KC135
			MobilBlack,
			Rescue,
			Sandy,
			Slip,		// (US/UK/FR) GALAXY
			Riley,		// (US/UK/FR) C17
			Herky,		// (US/UK/FR) C130J
			Load,		// (US/UK/FR) V22
			Jink,		// (US/UK/FR) EC130
			Capon,		// (US/UK/FR) AURORA, DARKSTAR, GLOBALHAWK, U2S
			Bama,		// (US/UK/FR) RC135
			Indian,		// (US/UK/FR) APACHE, COMANCHE, STALLION
			Jolley,		// (US/UK/FR) BLACKHAWK, CHINOOK, COBRA
			Tiger,		// (ARABS) RAFALE; (US/UK/FR) RAFALE
			Coca,		// (ARABS) MIRAGE; (US/UK/FR) MIRAGE
			Ghost,		// (US/UK/FR) F117A
			Amber,		// (US/UK/FR) F15E
			Beast,		// (US/UK/FR) A10
			Raid,		// (US/UK/FR) B2
			Striker,	// (US/UK/FR) JSF
			Voodoo,		// (US/UK/FR) TORNADO
			Bullet,		// (US/UK/FR) AV8
			Archer,		// (US/UK/FR) HAWK
			Echo,		// (US/UK/FR) EF2000
			Blackace,	// (US/UK/FR) F14
			Eagle,		// (US/UK/FR) F15C
			Blade,		// (US/UK/FR) BLADE
			Combat,		// (US/UK/FR) F18E
			Wolf,		// (US/UK/FR) F22
			Iron,
			Spad,
			Shazam,		// (ARABS) E3, A50
			AlItneen,	// (ARABS) IL78R, KC135, SU34
			AsSabt,
			AlJuma,		// (ARABS) ANT70, C130J, C17, GALAXY, IL76MF, V22
			AlArbia,	// (ARABS) DARKSTAR, EC130, GLOBALHAWK, MIG25R, MIG27R, MYA17, TU300, U2S
			Shurta,		// (ARABS) APACHE, COBRA, COMANCHE, MI24, MI26, MI28, KA50, STALLION
			Maktab,		// (ARABS) BLACKHAWK, CHINOOK, MI40
			Shar,		// (ARABS) F15E, SU30
			Ashraa,		// (ARABS) A10, SU25
			Itneen,
			Sabaa,		// (ARABS) JSF, MIG27
			Wahid,		// (ARABS) TORNADO
			Khamsa,
			Arbaa,		// (ARABS) HAWK
			Alfeen,		// (ARABS) EF2000
			Khamas,		// (ARABS) AV8, F15C
			Tamanta,	// (ARABS) F18E
			Mumtaz,		// (ARABS) F22
			Ghaali,		// (ARABS) SU35
			Kwayyis,	// (ARABS) SU27
			Khalaz,		// (ARABS) MIG21, MIG29M, MIG35, MIG31
			Sitta,		// (ARABS) F16, F16U
				// NO SOUND FILES FOUND FOR THESE
			// Nikita,	// (RUSSIA) SU35, SU37
			// Yuri,	// (RUSSIA) SU27
			// Rasputin,// (RUSSIA) MIG21
			// Petravich,// (RUSSIA) MIG29M, MIG35
			// Ivan,	// (RUSSIA) MIG31
			// Kara,	// (RUSSIA) MIG27
			// Ivana,	// (RUSSIA) SU25
			// Zhukov,	// (RUSSIA) SU30
			// Molot,	// (RUSSIA) SU34
			// Vladimir,// (RUSSIA) MIG25R
			// Hohot,	// (RUSSIA) MIG27R; (CHINA) MIG27R
			// Dubna,	// (RUSSIA) MYA17, TU300
			// Gorki,	// (RUSSIA) MI24, MI26, MI28
			// Kursk,	// (RUSSIA) KA50, MI40
			// Kazan,	// (RUSSIA) IL76MF
			// Luga,	// (RUSSIA) ANT70
			// Moscow,	// (RUSSIA) A50
			// Kiev,	// (RUSSIA) IL78R
			// Zhouzhi,	// (CHINA) SU35, SU37
			// Tianshui,// (CHINA) SU27
			// Urad,	// (CHINA) SU25
			// Youqi,	// (CHINA) SU30
			// Bayan,	// (CHINA) SU34
			// Datong,	// (CHINA) MYA17, TU300
			// Harbin,	// (CHINA) KA50, MI24, MI26, MI28
			// Jilin,	// (CHINA) MI40
			// Fushin,	// (CHINA) IL76MF
			// Fuxin,	// (CHINA) ANT70
			// Bejing,	// (CHINA) A50
			// Xian,	// (CHINA) IL78R
			_airportBase,

			// REPUBLIC OF DJIBOUTI

			// Djibouti-Ambouli International Airport, Djibouti, Republic of Djibouti.
			DjiboutiAmbouliInternational = _airportBase, // http://en.wikipedia.org/wiki/Djibouti-Ambouli_International_Airport
			// Obock Airport, Obock, Republic of Djibouti.
			Obock,							// http://en.wikipedia.org/wiki/Obock_Airport
			// Tadjoura Airport ("West Tadjourah" in TAW), Tadjoura, Republic of Djibouti.
			Tadjoura,						// http://en.wikipedia.org/wiki/Tadjoura_Airport
			// Chabelley Airport ("Chabellei" in TAW), Chabelley, Republic of Djibouti.
			Chabelley,						// http://en.wikipedia.org/wiki/Chabelley_Airport
			// "Hayablei" in TAW. Doesn't exist; but there's a town "Hayabley" with a nearby airport: Balbala Airport, Balbala,
			//	Republic of Djibouti.
			Hayabley,
			// "Fagal" in TAW. Doesn't exist; but near Fagal is Herkale Airport, Herkale, Republic of Djibouti.
			Herkale,						// http://en.wikipedia.org/wiki/Herkale_Airport
			// Dikhil Airport, Dikhil, Republic of Djibouti.
			Dikhil,							// http://en.wikipedia.org/wiki/Dikhil_Airport
			// Hurghada International Airport, Hurghada, Republic of Djibouti.
			HurghadaInternational,			// http://en.wikipedia.org/wiki/Hurghada_International_Airport
			_lastDjibouti = HurghadaInternational,

			// ARAB REPUBLIC OF EGYPT

			// Luxor International Airport, Luxor, Arab Republic of Egypt.
			LuxorInternational,				// http://en.wikipedia.org/wiki/Luxor_International_Airport
			// Aswan International Airport, Aswan, Arab Republic of Egypt.
			AswanInternational,				// http://en.wikipedia.org/wiki/Aswan_International_Airport
			// Abu Simbel Airport, Abu Simbel temples, Arab Republic of Egypt.
			AbuSimbel,						// http://en.wikipedia.org/wiki/Abu_Simbel_Airport
			// Assiut Airport ("Asyut" in TAW), Asyut, Arab Republic of Egypt.
			Assiut,							// http://en.wikipedia.org/wiki/Assiut_Airport
			// "El Kharga" in TAW; probably New Valley Airport, El-Kharga', Arab Republic of Egypt.
			NewValley,
			// Wadi Abu Shihat Airport (military), Arab Republic of Egypt.
			WadiAbuShihat,
			// Bir Abu Rahal Airport (military), Arab Republic of Egypt.
			BirAbuRahal,
			// "Mina' Baranis" in TAW (no information found).
			MinaBaranis,
			// "Ash Sharma" in TAW (no information found).
			AshSharma,
			_lastEgyptian = AshSharma,

			// KINGDOM OF SAUDI ARABIA

			// Yanbu Airport ("Yanbu' al Bahr" in TAW), Yanbu' al Bahr, Kingdom of Saudi Arabia.
			Yanbu,
			// King Abdulaziz International Airport, Jeddah, Kingdom of Saudi Arabia.
			KingAbdulazizInternational,		// http://en.wikipedia.org/wiki/King_Abdulaziz_International_Airport
			// Old Jeddah Airport, Jeddah, Kingdom of Saudi Arabia.
			OldJeddah,
			// Al-Madinah Airport, Medina, Kingdom of Saudi Arabia.
			AlMadinah,
			// Mecca East Airport, Mecca, Kingdom of Saudi Arabia.
			MeccaEast,
			// Ta'if Regional Airport 1 ("Taif" in TAW), Ta'if, Kingdom of Saudi Arabia.
			TaifRegional1,					// http://en.wikipedia.org/wiki/Ta%E2%80%99if_Regional_Airport
			// Ta'if Regional Airport 2 ("Taif" in TAW), Ta'if, Kingdom of Saudi Arabia.
			TaifRegional2,					// http://en.wikipedia.org/wiki/Ta%E2%80%99if_Regional_Airport
			// Abha Regional Airport ("Khamis Mushayt" in TAW), Khamis Mushait, Kingdom of Saudi Arabia.
			AbhaRegional,					// http://en.wikipedia.org/wiki/Abha_Regional_Airport
			// Jizan Regional Airport ("Jizan" in TAW), Jizan, Kingdom of Saudi Arabia.
			JizanRegional,					// http://en.wikipedia.org/wiki/Jizan_Regional_Airport
			// Riyadh Military Airport, Riyadh, Kingdom of Saudi Arabia.
			RiyadhMilitary,
			// King Khalid International Airport, Riyadh, Kingdom of Saudi Arabia.
			KingKhalidInternational,		// http://en.wikipedia.org/wiki/King_Khalid_International_Airport
			// "Ban Ban" in TAW, Riyadh area, Kingdom of Saudi Arabia.
			BanBan,
			// "Abdul Aziz" in TAW, Kingdom of Saudi Arabia.
			AbdulAziz,
			// "Thumaha" in TAW, Riyadh area, Kingdom of Saudi Arabia.
			Thumaha,
			// "Riyadh-240" in TAW, Riyadh area, Kingdom of Saudi Arabia.
			Riyadh240,
			// "Riyadh-320" in TAW, Riyadh area, Kingdom of Saudi Arabia.
			Riyadh320,
			// Prince Sultan Air Base ("Al Kharj-1" in TAW), Al Kharj, Kingdom of Saudi Arabia.
			PrinceSultan,					// http://en.wikipedia.org/wiki/Prince_Sultan_Air_Base
			// Al Kharj East ("Al Kharj-2" in TAW), Al Kharj, Kingdom of Saudi Arabia.
			AlKharjEast,
			// King Khalid Military City Airport 1, King Khalid Military City, Kingdom of Saudi Arabia.
			KingKhalidMilitaryCity1,		// http://en.wikipedia.org/wiki/King_Khalid_Military_City
			// King Khalid Military City Airport 2, King Khalid Military City, Kingdom of Saudi Arabia.
			KingKhalidMilitaryCity2,		// http://en.wikipedia.org/wiki/King_Khalid_Military_City
			// Qassim Regional Airport ("Buraydah" in TAw), Buraidah, Kingdom of Saudi Arabia.
			QassimRegional,					// http://en.wikipedia.org/wiki/Qassim_Regional_Airport
			// Sharurah Domestic Airport ("Ash Sharawrah" in TAW), Sharurah, Kingdom of Saudi Arabia.
			SharurahDomestic,				// http://en.wikipedia.org/wiki/Sharurah_Domestic_Airport
			// Abha Regional Airport ("Abha" in TAW), Abha, Kingdom of Saudi Arabia. !TODO! again?!
			AbhaRegional2,					// http://en.wikipedia.org/wiki/Abha_Regional_Airport
			// Bisha Domestic Airport ("Bisha" in TAW), Bisha, Kingdom of Saudi Arabia.
			BishaDomestic,					// http://en.wikipedia.org/wiki/Bisha_Domestic_Airport
			_lastSaudiArabian = BishaDomestic,

			// SOMALI REPUBLIC

			// Berbera Airport 1, Berbera, Somali Republic.
			Berbera1,						// http://en.wikipedia.org/wiki/Berbera_Airport
			// Berbera Airport 2, Berbera, Somali Republic.
			Berbera2,						// http://en.wikipedia.org/wiki/Berbera_Airport
			// Hargeisa International Airport ("Hargeysa" in TAW), Hargeisa, Somali Republic.
			HargeisaInternational,			// http://en.wikipedia.org/wiki/Hargeisa_International_Airport
			// "Shilmale" in TAW, Shilmale Plain area, Somali Republic.
			Shilmale,
			// Burao Airport ("Burco" in TAW), Burao, Somali Republic.
			Burao,							// http://en.wikipedia.org/wiki/Burao_Airport
			// "Anaibo" in TAW, Somali Republic.
			Anaibo,
			_lastSomalian = Anaibo,

			// REPUBLIC OF SUDAN

			// Port Sudan New International Airport ("Bur Sudan" in TAW), Port Sudan, Republic of Sudan.
			PortSudanNewInternational,		// http://en.wikipedia.org/wiki/Port_Sudan_New_International_Airport
			// Dongola Airport ("Dunqulah" in TAW), Dongola, Republic of Sudan.
			Dongola,						// http://en.wikipedia.org/wiki/Dongola_Airport
			// Atbara Airport, Atbara, Republic of Sudan.
			Atbara,							// http://en.wikipedia.org/wiki/Atbara_Airport
			// Ad-Dabbah Airport ("Atbarah" in TAW), Ad-Dabbah, Republic of Sudan.
			AdDabbah,
			// Omdurman Airport ("Umm Durman" in TAW), Omdurman, Republic of Sudan.
			Omdurman,						// http://en.wikipedia.org/wiki/Omdurman#Airport
			// Khartoum International Airport ("Khartum" in TAW), Khartoum, Republic of Sudan.
			KhartoumInternational,			// http://en.wikipedia.org/wiki/Khartoum_International_Airport
			// Kassala Airport, Kassala, Republic of Sudan.
			Kassala,						// http://en.wikipedia.org/wiki/Kassala_Airport
			// Wad Medani Airport ("Wad Madani" in TAW), Wad Medani, Republic of Sudan.
			WadMedani,						// http://en.wikipedia.org/wiki/Wad_Medani_Airport
			// Kusti Domestic Airport, Kusti, Republic of Sudan.
			KustiDomestic,
			// El Obeid Airport ("Al-Ubayyd" in TAW), El Obeid, Republic of Sudan.
			ElObeid,						// http://en.wikipedia.org/wiki/El_Obeid_Airport
			// "Oyo" in TAW, Oyo area, Republic of Sudan.
			Oyo,
			// Sennar Airport ("Sannar" in TAW), Sennar, Republic of Sudan.
			Sennar,							// http://en.wikipedia.org/wiki/Sennar_Airport
			// Damazin Airport ("Ed Damazin" in TAW), Damazin, Republic of Sudan.
			Damazin,						// http://en.wikipedia.org/wiki/Damazin_Airport
			// "Aroma" in TAW, Kassala area, Republic of Sudan.
			Aroma,
			// "Mitatib" in TAW, Kassala area, Republic of Sudan.
			Mitatib,
			// "Aqiq" in TAW. There is an Al-Aqiq airport in Al-Baha, Kingdom of Saudi Arabia. However, this object here
			//	seems to denote an airport in Sudan's Gulf of Aqiq area and I found no information on it.
			AlAqiq,
			// Wadi Halfa Airport, Wadi Halfa, Republic of Sudan.
			WadiHalfa,						// http://en.wikipedia.org/wiki/Wadi_Halfa_Airport
			// Merowe Airport, Merowe, Republic of Sudan.
			Merowe,							// http://en.wikipedia.org/wiki/Merowe_Airport
			_lastSudanese = Merowe,

			// REPUBLIC OF YEMEN

			// Saadah Airport ("Sa'dah" in TAW), Sa'dah, Republic of Yemen.
			Saadah,
			// Sana'a International Airport ("San'a" in TAW), Sana'a, Republic of Yemen.
			SanaaInternational,				// http://en.wikipedia.org/wiki/Sana%27a_International_Airport
			// Hodeida International Airport ("Al Hudaydah" in TAW), Hodeida, Republic of Yemen.
			HodeidaInternational,			// http://en.wikipedia.org/wiki/Hodeida_International_Airport
			// "Barim" in TAW, located on Perim Island, Republic of Yemen. Does not actually exist; but in case of a war, Yemen
			//	would certainly erect an improvised airport there.
			Perim,
			// Ta'izz International Airport, Ta'izz, Republic of Yemen.
			Taizz,							// http://en.wikipedia.org/wiki/Ta%27izz_International_Airport
			// Aden International Airport ("Aden" in TAW), Aden, Republic of Yemen.
			AdenInternational,				// http://en.wikipedia.org/wiki/Aden_International_Airport
			// Madinat al-Sha'b ("Madinat Ash Shab" in TAW), Aden area, Republic of Yemen.
			MadinatAlShab,
			// Zamakh, Republic of Yemen.
			Zamakh,
			// Mukeiras Airport ("Mukayris" in TAW), Republic of Yemen.
			Mukeiras,
			// Lawdar Airport, Lawdar, Republic of Yemen.
			Lawdar,
			// Ma'rib Airport ("Harib" in TAW), Ma'rib, Republic of Yemen.
			Marib,
			// Beihan Airport ("Bayhan al Qisab" in TAW), Beihan, Republic of Yemen.
			Beihan,
			// Ataq Airport, Ataq, Republic of Yemen.
			Ataq,
			// Al'Anad Airport, Al'Anad, Republic of Yemen.
			AlAnad,
			// "Haynin" in TAW, Republic of Yemen.
			Haynin,
			// "Hisn al'Abr" in TAW, Republic of Yemen.
			HisnAlAbr,
			// Wadi Balul ("Balul" in TAW), Republic of Yemen.
			Balul,
			_lastYemeni = Balul,

			// STATE OF ERITREA

			// Assab International Airport ("Aseb" in TAW), Assab, State of Eritrea.
			Assab,
			// Teseney Airport 1, Teseney, State of Eritrea.
			Teseney1,
			// Teseney Airport 2, Teseney, State of Eritrea.
			Teseney2,
			// Asmara International Airport ("Asmera" in TAW), Asmara, State of Eritrea.
			AsmaraInternational,			// http://en.wikipedia.org/wiki/Asmara_International_Airport
			// Massawa International Airport ("Mitsiwa" in TAW), Massawa, State of Eritrea.
			MassawaInternational,			// http://en.wikipedia.org/wiki/Massawa_International_Airport
			// "Mersa Gulbub" in TAW, State of Eritrea.
			MersaGulbub,
			// Agordat Airport ("Akordat" in TAW), Agordat, State of Eritrea.
			Agordat,
			_lastEritrean = Agordat,

			// FEDERAL DEMOCRATIC REPUBLIC OF ETHIOPIA

			// "Serba" in TAW, Federal Democratic Republic of Ethiopia.
			Serba,
			// Dallol Airport ("Dalol" in TAW), Dallol, Federal Democratic Republic of Ethiopia.
			Dallol,							// http://en.wikipedia.org/wiki/Dallol,_Ethiopia
			// Gondar Airport ("Gonder" in TAW), Gondar, Federal Democratic Republic of Ethiopia.
			Gondar,							// http://en.wikipedia.org/wiki/Gondar_Airport
			// Alula Aba Airport ("Mekele" in TAW), Mek'ele, Federal Democratic Republic of Ethiopia.
			AlulaAba,						// http://en.wikipedia.org/wiki/Alula_Aba_Airport
			// Asosa Airport, Asosa, Federal Democratic Republic of Ethiopia.
			Asosa,							// http://en.wikipedia.org/wiki/Asosa_Airport
			// Lalibela Airport, Lalibela, Federal Democratic Republic of Ethiopia.
			Lalibela,						// http://en.wikipedia.org/wiki/Lalibela_Airport
			// Bahir Dar Airport, Bahir Dar, Federal Democratic Republic of Ethiopia.
			BahirDar,						// http://en.wikipedia.org/wiki/Bahir_Dar_Airport
			// Humera Airport, Humera, Federal Democratic Republic of Ethiopia.
			Humera,
			// "Asaitia" in TFX3. There is no such airport, but there is a region called "Asiatia" in north east Ethiopia. At
			//	least one airport — "Tendaho" (ICAO code 'HATO') — can be found there.
			Asaitia1,
			Asaitia2,
			Asaitia3,

			_lastEthiopian = Humera,

			_number__
		};

		// Returns the nationality of the airport of the given name.
		Nationality nationalityOfAirport(
			Name airportsName
		);


		// Enumerates all planes used in the game.
		enum PlaneModel {
			ufo,		// UFO
			// civil
			Boeing737,	// Boeing 737
			Boeing747,	// Boeing 747
			Learjet,	// Learjet
			// U.S.
			AV8B,		// McDonnell Douglas AV-8B "Harrier II"
			A10,		// Fairchild Republic A-10 "Thunderbolt II"
			F14,		// Grumman F-14 "Tomcat"
			F15C,		// McDonnell Douglas F-15C "Eagle"
			F15E,		// McDonnell Douglas F-15E "Strike Eagle"
			F16,		// General Dynamics F-16 "Fighting Falcon"
			F16XL,		// General Dynamics F-16XL
			F18E,		// Boeing F/A-18E "Super Hornet"
			F22,		// Lockheed Martin F-22 "Raptor"
			F35,		// Lockheed Martin F-35 "Lightning II"
			F117,		// Lockheed F-117 "Nighthawk"
			B2,			// Northrop Grumman B-2 "Spirit"
			U2,			// Lockheed U-2 "Dragon Lady"
			E3,			// Boeing E-3 "Sentry"
			C5,			// Lockheed C-5 "Galaxy"
			E8,			// E-8 Joint STARS
			C17,		// Boeing C-17 "Globemaster III"
			C130J,		// Lockheed Martin C-130J "Super Hercules"
			EC130H,		// Lockheed EC-130H "Compass Call"
			KC135,		// Boeing KC-135 "Stratotanker"
			RC135,		// Boeing RC-135
			Aurora,
			decoyDrone,
			RQ3,		// Lockheed Martin RQ-3 "DarkStar"
			RQ4,		// Northrop Grumman RQ-4 "Global Hawk"
			AH1,		// Bell AH-1 "SuperCobra"
			V22,		// Bell-Boeing V-22 "Osprey"
			CH47,		// Boeing CH-47 "Chinook"
			CH53,		// Sikorsky CH-53 "Sea Stallion"
			UH60,		// Sikorsky UH-60 "Black Hawk"
			AH64,		// Boeing AH-64 "Apache"
			RAH66,		// Boeing/Sikorsky RAH-66 "Comanche"
			// European
			Tornado,	// Panavia Tornado
			Hawk,		// BAE Systems Hawk
			Mirage2000,	// Dassault Mirage 2000
			Rafale,		// Dassault Rafale
			Typhoon,	// Eurofighter Typhoon
			// Russian/Soviet
			MiG21,		// Mikoyan-Gurevich MiG-21 "Fishbed"
			MiG25R,		// Mikoyan-Gurevich MiG-25R "Foxbat-B"
			MiG27,		// Mikoyan MiG-27 "Flogger-D/J"
			MiG29M,		// Mikoyan MiG-29M "Fulcrum-E"
			MiG31,		// Mikoyan MiG-31 "Foxhound"
			MiG35,		// Mikoyan MiG-35 "Fulcrum-F"
			Su25,		// Sukhoi Su-25 "Frogfoot"
			Su27,		// Sukhoi Su-27 "Flanker"
			Su30,		// Sukhoi Su-30 "Flanker-C"
			Su34,		// Sukhoi Su-34 "Fullback"
			Su35,		// Sukhoi Su-35 "Flanker-E"
			Su37,		// Sukhoi Su-37 "Flanker-F"
			M17,		// Myasishchev M-17 "Mystic-A"
			A50,		// Beriev A-50 "Shmel" / "Mainstay"
			Il76,		// Ilyushin Il-76 "Candid"
			Il78,		// Ilyushin Il-78 "Midas"
			An225,		// Antonow An-225 "Mrija" / "Cossack"
			Tu300,		// Tu-300 "Korshun"
			Mi24,		// Mil Mi-24 "Hind"
			Mi26,		// Mil Mi-26 "Halo"
			Mi28,		// Mil Mi-28 "Havoc"
			Mi40,		// Mil Mi-40
			Ka50,		// Kamov Ka-50 "Black Shark" / "Hokum A"
			_number___
		};


		// Enumerates all missions implemented in this game.
		enum MissionType {
			unknownMission,
			CAP,				// combat air patrol
			HVAPatrol,			// high-value asset patrol
			RESCAP,				// rescue combat air patrol
			CAS,				// close air support
			BAI,				// battlefield air interdiction
			longRangeIntercept,	// long-range air intercept
			intercept,			// short-range air intercept
			SEAD,				// suppression of enemy air defense
			interdiction,
			airfieldDenial,
			mobileStrike,
			AWACPatrol,			// airborne early warning and control patrol
			refuelPatrol,
			JSTARPatrol,		// joint surveillance target attack radar patrol
			ABC3Patrol,			// airborne battlefield command and control center patrol
			ELINTPatrol,		// electronic intelligence patrol
			HVAA,				// high-value asset attack
			shipKill,
			baseCapture,
			ferry,
			reconnaissance,
			DECAP,				// defense combat air patrol
			supplyEscort,
			_number____
		};


		UnsignedInt const maxUnitsPerFlight = 4;


		struct Waypoint {
			Point3D position;
		};


	} // namespace ADF


	struct PrintedCompassAngle {
		ASCIICharacter digits[3];
	};
	PrintedCompassAngle const compassAngleToDigits(
		Math::Angle const
	);


	struct Target {
		UnsignedInt2B	xTile, zTile;
		UnsignedInt2B	rot;							// 0…359 for TFX2; always zero for TFX3
//		ASCIICharacter	zeroTerminatedShapename[13];	// currently useless
		ASCIICharacter	zeroTerminatedName[30];			// longest name: "King Abdul Aziz international" in TFX3
//		UnsignedInt1B	color;							// commented out for some reason
	};


} // namespace libTFX
