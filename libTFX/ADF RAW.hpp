namespace libTFX {


	namespace ADF {


		// .raw files are used to store true-color RGBC textures for special effects (e.g. flare) if hardware acceleration (AGP)
		//	is availabe, and can be found in the "agp\" folder (TFX3).
		namespace RAW {


			// A color in sRGB color space as TFX3 uses it in its .raw files. Individual channels are in the range of [0, 255].
			struct RGB {
				UnsignedInt1B r;
				UnsignedInt1B g;
				UnsignedInt1B b;
			};


			// A color in sRGB color space with a coverage channel as TFX3 uses it in its .raw files. Individual channels are in
			//	the range of [0, 255].
			struct BGRC {
				UnsignedInt1B b;
				UnsignedInt1B g;
				UnsignedInt1B r;
				UnsignedInt1B c;
			};

			// 4 KiB .raw files are not yet decoded; will contain either 32×32 RGBC or 64×64 monochrome.


			// 12 KiB .raw files contain 64×64 r8g8b8 texels in sRGB color space. Unused in the original game, but designed for
			//	high-fidelity effects (e.g. explosions).
			typedef RGB RAW12KiB[64][64];


			// 16 KiB .raw files contain 64×64 r8g8b8c8 texels in sRGB color space with linear alpha. Used for blending effects
			// (e.g. missile trails).
			typedef BGRC RAW16KiB[64][64];


			// 48 KiB .raw files contain 128×128 r8g8b8 texels in sRGB color space. Used for additive blending of light (e.g.
			//	glare).
			typedef RGB RAW48KiB[128][128];


			// 192 KiB .raw files contain 256×256 r8g8b8 texels in sRGB color space. Unused in the original game, but designed
			//	to be used for texture augmentation.
			typedef RGB RAW192KiB[256][256];


			// 384 KiB .raw files contain 512×256 r8g8b8 texels in sRGB color space. Unused in the original game, but designed
			//	for high-fidelity sky backgrounds.
			typedef RGB RAW384KiB[256][512]; // 256 lines of 512 pixels each


			// 768 KiB .raw files contain 512×512 r8g8b8 texels in sRGB color space. Unused in the original game, but designed
			//	for high-fidelity sky backgrounds.
			typedef RGB RAW768KiB[512][512];


		} // namespace RAW


	} // namespace ADF


} // namespace libTFX