#pragma once
#include "framework.hpp"


namespace Graphics {


	// Converts the given 5-bit unsigned normalized value to an 8-bit unsigned normalized value with bias.
	UnsignedInt1B _5to8(
		UnsignedInt1B
	);

	// Converts the given 6-bit unsigned normalized value to an 8-bit unsigned normalized value with bias.
	UnsignedInt1B _6to8(
		UnsignedInt1B
	);

	// Converts the given 8-bit unsigned normalized luminance in sRGB color space to a linear color space luminance.
	// Required to compute gamma-correct premultiplied alpha.
	float linearFromSRGB(
		UnsignedInt1B
	);

	// Converts the given linear color space luminance to an 8-bit unsigned normalized luminance in sRGB color space.
	// Required to compute gamma-correct premultiplied alpha.
	UnsignedInt1B sRGBFromLinear(
		float
	);

	// Converts the given linear color space luminance to an 8-bit unsigned luminance in the square root space.
	// Very handy for shaders: Instead of a full sRGB-to-linear transformation (with conditional branches and exponentation),
	//	the linear value can be computed with a simple square.
	UnsignedInt1B squareRootFromLinear(
		float
	);


	// A color in sRGB color space with a coverage value. Can be rendered as 'D3DFMT_A8R8G8B8' in Direct3D 9.
	// Upon blending, 1 - C serves as multiplier, and RGB as the summand.
	struct BGRC {
		UnsignedInt1B b;
		UnsignedInt1B g;
		UnsignedInt1B r;
		UnsignedInt1B c;
	};

	// Creates a BGRC color from the given components.
	BGRC const BGRCFrom(
		UnsignedInt1B blue,
		UnsignedInt1B green,
		UnsignedInt1B red,
		UnsignedInt1B coverage
	);

	// Returns a copy of the given sRGB color at half coverage, computed in linear color space.
	BGRC const semiTransparent(
		BGRC
	);


	// A color in sRGB color space with a coverage value. Can be rendered as 'DXGI_FORMAT_R8G8B8A8_UINT_SRGB' in Direct3D 10.
	// Upon blending, 1 - C serves as multiplier, and RGB as the summand.
	struct RGBC {
		UnsignedInt1B r;
		UnsignedInt1B g;
		UnsignedInt1B b;
		UnsignedInt1B c;

		static RGBC const transparent;
	};


	// A color in linear color space with a coverage value. Can be accessed as 'DXGI_FORMAT_R32G32B32A32' in Direct3D 11.
	// Upon blending, 1 - C serves as multiplier, and RGB as the summand.
	struct RGBCLinear {
		float r;
		float g;
		float b;
		float c;

		static RGBCLinear const transparent;
	};


} // namespace Graphics