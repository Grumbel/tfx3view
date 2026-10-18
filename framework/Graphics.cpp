#include "Graphics.hpp"

#include "Math.hpp" // "Math::raisedToPower()" for gamma correction


namespace Graphics {

	// Converts the given 5-bit unsigned normalized value to an 8-bit unsigned normalized value with bias.
	UnsignedInt1B _5to8(
		UnsignedInt1B const value
	) {
		// 'Bias': If we just multiplied by 8, the old maximum (31) would not be mapped to the new maximum (248 instead of 255).
		//	Therefore, the 'new' least significand bits must be padded with a copy of the most significand bits.
		return UnsignedInt1B((value << 3u) | (value >> 2u));
	}

	// Converts the given 6-bit unsigned normalized value to an 8-bit unsigned normalized value with bias.
	UnsignedInt1B _6to8(
		UnsignedInt1B const value
	) {
		// 'Bias': If we just multiplied by 4, the old maximum (63) would not be mapped to the new maximum (252 instead of 255).
		//	Therefore, the 'new' least significand bits must be padded with a copy of the most significand bits.
		return UnsignedInt1B((value << 2u) | (value >> 4u));
	}

	// Converts the given 8-bit unsigned normalized luminance in sRGB color space to a linear color space luminance.
	// Required to compute gamma-correct premultiplied alpha.
	float linearFromSRGB(
		UnsignedInt1B const sRGBValue
	) {
//		auto const sRGBValue = rawSRGBValue / 255.0f;
		// See Jason Summers (for ImageWorsener) — "A close look at the sRGB formula".
//		if(0.0404482362771082f >= sRGBValue) {
//			return sRGBValue / 12.92f;
//		} else {
//			return Math::raisedToPower((sRGBValue + 0.055f) / 1.055f, 2.4f);
//		}

		static float const sRGBToLinearTable[] = {
			0.0f,	 		0.00030352699f,	0.00060705398f,	0.00091058097f,	0.0012141080f,	0.0015176350f,	0.0018211619f,	0.0021246888f,
			0.0024282159f,	0.0027317430f,	0.0030352699f,	0.0033465356f,	0.0036765069f,	0.0040247170f,	0.0043914421f,	0.0047769533f,
			0.0051815170f,	0.0056053917f,	0.0060488326f,	0.0065120910f,	0.0069954102f,	0.0074990317f,	0.0080231922f,	0.0085681248f,
			0.0091340570f,	0.0097212177f,	0.010329823f,	0.010960094f,	0.011612245f,	0.012286487f,	0.012983031f,	0.013702081f,
			0.014443844f,	0.015208514f,	0.015996292f,	0.016807375f,	0.017641952f,	0.018500218f,	0.019382361f,	0.020288562f,
			0.021219010f,	0.022173883f,	0.023153365f,	0.024157630f,	0.025186857f,	0.026241222f,	0.027320892f,	0.028426038f,
			0.029556833f,	0.030713441f,	0.031896029f,	0.033104762f,	0.034339808f,	0.035601314f,	0.036889445f,	0.038204364f,
			0.039546236f,	0.040915199f,	0.042311411f,	0.043735027f,	0.045186203f,	0.046665084f,	0.048171822f,	0.049706563f,
			0.051269468f,	0.052860655f,	0.054480281f,	0.056128494f,	0.057805434f,	0.059511241f,	0.061246071f,	0.063010029f,
			0.064803280f,	0.066625953f,	0.068478182f,	0.070360109f,	0.072271861f,	0.074213579f,	0.076185390f,	0.078187428f,
			0.080219828f,	0.082282715f,	0.084376216f,	0.086500466f,	0.088655606f,	0.090841733f,	0.093058981f,	0.095307484f,
			0.097587362f,	0.099898741f,	0.10224175f,	0.10461649f,	0.10702311f,	0.10946172f,	0.11193243f,	0.11443538f,
			0.11697067f,	0.11953843f,	0.12213880f,	0.12477184f,	0.12743770f,	0.13013649f,	0.13286833f,	0.13563335f,
			0.13843162f,	0.14126331f,	0.14412849f,	0.14702728f,	0.14995980f,	0.15292616f,	0.15592647f,	0.15896086f,
			0.16202940f,	0.16513222f,	0.16826940f,	0.17144109f,	0.17464739f,	0.17788841f,	0.18116423f,	0.18447499f,
			0.18782076f,	0.19120167f,	0.19461781f,	0.19806930f,	0.20155624f,	0.20507871f,	0.20863685f,	0.21223073f,
			0.21586053f,	0.21952623f,	0.22322798f,	0.22696589f,	0.23074007f,	0.23455065f,	0.23839766f,	0.24228120f,
			0.24620140f,	0.25015837f,	0.25415218f,	0.25818291f,	0.26225072f,	0.26635566f,	0.27049786f,	0.27467737f,
			0.27889434f,	0.28314880f,	0.28744090f,	0.29177070f,	0.29613832f,	0.30054384f,	0.30498737f,	0.30946895f,
			0.31398875f,	0.31854683f,	0.32314324f,	0.32777813f,	0.33245158f,	0.33716366f,	0.34191445f,	0.34670410f,
			0.35153270f,	0.35640025f,	0.36130688f,	0.36625269f,	0.37123778f,	0.37626222f,	0.38132611f,	0.38642952f,
			0.39157256f,	0.39675531f,	0.40197787f,	0.40724030f,	0.41254270f,	0.41788515f,	0.42326775f,	0.42869055f,
			0.43415371f,	0.43965724f,	0.44520125f,	0.45078585f,	0.45641106f,	0.46207705f,	0.46778384f,	0.47353154f,
			0.47932023f,	0.48514998f,	0.49102089f,	0.49693304f,	0.50288659f,	0.50888145f,	0.51491779f,	0.52099568f,
			0.52711523f,	0.53327650f,	0.53947961f,	0.54572457f,	0.55201149f,	0.55834049f,	0.56471163f,	0.57112491f,
			0.57758051f,	0.58407849f,	0.59061891f,	0.59720188f,	0.60382742f,	0.61049563f,	0.61720663f,	0.62396044f,
			0.63075721f,	0.63759696f,	0.64447975f,	0.65140569f,	0.65837485f,	0.66538733f,	0.67244321f,	0.67954254f,
			0.68668544f,	0.69387192f,	0.70110202f,	0.70837593f,	0.71569365f,	0.72305524f,	0.73046088f,	0.73791057f,
			0.74540436f,	0.75294232f,	0.76052463f,	0.76815128f,	0.77582234f,	0.78353792f,	0.79129803f,	0.79910284f,
			0.80695236f,	0.81484669f,	0.82278585f,	0.83076996f,	0.83879912f,	0.84687328f,	0.85499269f,	0.86315727f,
			0.87136722f,	0.87962234f,	0.88792318f,	0.89626938f,	0.90466136f,	0.91309869f,	0.92158204f,	0.93011087f,
			0.93868589f,	0.94730657f,	0.95597351f,	0.96468627f,	0.97344548f,	0.98225057f,	0.99110222f,	1.0000000f
		};
		static_assert(256 == sizeof sRGBToLinearTable / sizeof sRGBToLinearTable[0], "forgot a table entry");

		return sRGBToLinearTable[sRGBValue];
	}

	// Converts the given linear color space luminance to an 8-bit unsigned normalized luminance in sRGB color space.
	// Required to compute gamma-correct premultiplied alpha.
	UnsignedInt1B sRGBFromLinear(
		float linearValue
	) {
		// Clamp the value to the range of [0, 1].
		linearValue = 0.0f > linearValue ? 0.0f : linearValue;
		linearValue = 1.0f < linearValue ? 1.0f : linearValue;

		// See Jason Summers (for ImageWorsener) — "A close look at the sRGB formula".
		if(0.00313066844250063f >= linearValue) {
			return UnsignedInt1B(rounded(float(255.0 * 12.92) * linearValue));
		} else {
			// Modify the constants of the sRGB formula to automatically scale to [0, 255] instead of [0, 1].
			auto const sRGBValue = float(255.0 * 1.055) * Math::raisedToPower(linearValue, float(1.0 / 2.4)) - float(255.0 * 0.055);
			return UnsignedInt1B(rounded(sRGBValue));
		}
	}

	// Converts the given linear color space luminance to an 8-bit unsigned luminance in the square root space.
	// Very handy for shaders: Instead of a full sRGB-to-linear transformation (with conditional branches and exponentation),
	//	the linear value can be computed with a simple square.
	UnsignedInt1B squareRootFromLinear(
		float linearValue
	) {
		// Clamp the value to the range of [0, 1].
		linearValue = 0.0f > linearValue ? 0.0f : linearValue;
		linearValue = 1.0f < linearValue ? 1.0f : linearValue;

		return UnsignedInt1B(rounded(255.0f * Math::squareRootOf(linearValue)));
	}


	// Creates a BGRC color from the given components.
	BGRC const BGRCFrom(
		UnsignedInt1B const blue,
		UnsignedInt1B const green,
		UnsignedInt1B const red,
		UnsignedInt1B const coverage
	) {
		BGRC const result = {
			blue,
			green,
			red,
			coverage
		};
		return result;
	}

	// Returns a copy of the given sRGB color at half coverage, computed in linear color space.
	BGRC const semiTransparent(
		BGRC const color
	) {
		// sRGB => linear => ÷ 2 => sRGB
		static UnsignedInt1B const halfSRGBValues[256] = {
			  0u,   0u,   1u,   2u,   2u,   3u,   3u,   4u,   4u,   5u,   5u,   6u,   6u,   7u,   7u,   8u,
			  9u,   9u,  10u,  11u,  11u,  12u,  13u,  14u,  14u,  15u,  16u,  17u,  17u,  18u,  19u,  20u,
			 20u,  21u,  22u,  23u,  23u,  24u,  25u,  26u,  26u,  27u,  28u,  29u,  29u,  30u,  31u,  32u,
			 32u,  33u,  34u,  35u,  35u,  36u,  37u,  38u,  38u,  39u,  40u,  41u,  41u,  42u,  43u,  44u,
			 44u,  45u,  46u,  47u,  47u,  48u,  49u,  50u,  50u,  51u,  52u,  53u,  53u,  54u,  55u,  56u,
			 56u,  57u,  58u,  59u,  59u,  60u,  61u,  62u,  62u,  63u,  64u,  65u,  65u,  66u,  67u,  68u,
			 68u,  69u,  70u,  71u,  71u,  72u,  73u,  74u,  74u,  75u,  76u,  77u,  77u,  78u,  79u,  80u,
			 80u,  81u,  82u,  83u,  83u,  84u,  85u,  86u,  86u,  87u,  88u,  89u,  89u,  90u,  91u,  92u,
			 92u,  93u,  94u,  95u,  95u,  96u,  97u,  98u,  98u,  99u, 100u, 101u, 101u, 102u, 103u, 104u,
			104u, 105u, 106u, 107u, 107u, 108u, 109u, 110u, 110u, 111u, 112u, 113u, 113u, 114u, 115u, 116u,
			116u, 117u, 118u, 119u, 119u, 120u, 121u, 122u, 122u, 123u, 124u, 125u, 125u, 126u, 127u, 128u,
			128u, 129u, 130u, 131u, 131u, 132u, 133u, 134u, 134u, 135u, 136u, 137u, 137u, 138u, 139u, 140u,
			140u, 141u, 142u, 143u, 143u, 144u, 145u, 146u, 146u, 147u, 148u, 149u, 149u, 150u, 151u, 152u,
			152u, 153u, 154u, 155u, 155u, 156u, 157u, 158u, 158u, 159u, 160u, 161u, 161u, 162u, 163u, 164u,
			164u, 165u, 166u, 167u, 167u, 168u, 169u, 170u, 170u, 171u, 172u, 173u, 173u, 174u, 175u, 176u,
			176u, 177u, 178u, 179u, 179u, 180u, 181u, 182u, 182u, 183u, 184u, 185u, 185u, 186u, 187u, 188u
		};

		return BGRCFrom(
			halfSRGBValues[color.b],
			halfSRGBValues[color.g],
			halfSRGBValues[color.r],
			color.c / 2u
		);
	}

	RGBC const RGBC::transparent = { 0, 0, 0, 0 };

	RGBCLinear const RGBCLinear::transparent = { 0.0f, 0.0f, 0.0f, 0.0f };

} // namespace Graphics