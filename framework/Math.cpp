#include "Math.hpp"

#include "internal/Visual C++ intrinsics.hpp" // '_mm_sqrt_ss()', …


// Visual C++ intrinsic functions. On Clang and GCC, the '__builtin_' counterparts are used, so no declaration is required.
#if defined COMPILED_BY_VISUAL_CPP

	// Copied from <Math.h>:
	extern "C" {
		double __cdecl cos(double);
		double __cdecl exp(double);
		double __cdecl log(double);
		double __cdecl pow(double, double);
		double __cdecl sin(double);
		double __cdecl tan(double);
		double __cdecl acos(double);
		double __cdecl asin(double);
		double __cdecl atan2(double, double);
	}

#endif


namespace Math {

#	if defined COMPILED_BY_VISUAL_CPP
		// Visual C++ won't optimize symbolic constants properly. Therefore, any constant needs to be hard-coded and written out
		//	explicitly. For special values like NaN and infinity, this may cause floating-point overruns. Since this is well
		//	desired, the according warning 4056 is disabled.
#		pragma warning(push)
#		pragma warning(disable: 4056)
#	endif

	float const Constants<float>::smallest				= 1.17549436e-38f;	// 0x00800000
	float const Constants<float>::greatest				= 1.0842022e-19f;	// 0x20000000
	float const Constants<float>::squareRootOfSmallest	= 3.4028234e38f;	// 0x7F7FFFFF
	float const Constants<float>::squareRootOfGreatest	= 1.8446744e19f;	// 0x5F800000
	float const Constants<float>::positiveInfinity		= 3.4028234e38f *  2.0f;
	float const Constants<float>::negativeInfinity		= 3.4028234e38f * -2.0f;
	float const Constants<float>::NaN					= 3.4028234e38f *  2.0f * 0.0f;
	float const Constants<float>::pi					= 3.1415926535f;

	double const Constants<double>::smallest				= 2.2250738585072014e-308;	// 0x0010000000000000
	double const Constants<double>::greatest				= 1.4916681462400413e-154;	// 0x2000000000000000
	double const Constants<double>::squareRootOfSmallest	= 1.7976931348623157e308;	// 0x7FEFFFFFFFFFFFFF
	double const Constants<double>::squareRootOfGreatest	= 1.3407807929942598e154;	// 0x5FF0000000000000
	double const Constants<double>::positiveInfinity		= 1.7976931348623157e308 *  2.0;
	double const Constants<double>::negativeInfinity		= 1.7976931348623157e308 * -2.0;
	double const Constants<double>::NaN						= 1.7976931348623157e308 *  2.0 * 0.0;
	double const Constants<double>::pi						= 3.1415926535897932384626433832795;

#	if defined COMPILED_BY_VISUAL_CPP
#		pragma warning(pop)
#	endif


	namespace {

		// Visual C++ won't optimize "log(0.0f)" and "sqrt(-1.0f)" in all cases, so we'll have to define special floating-point
		//	values ourselves using 'reinterpret_cast<>()' on bit patterns.
		namespace BinaryFloat4B {
			UnsignedInt4B const exponentMask	= 0x7F800000;
			UnsignedInt4B const fractionMask	= 0x007FFFFF;
		}


		// Visual C++ won't optimize "log(0.0)" and "sqrt(-1.0)" in all cases, so we'll have to define special floating-point
		//	values ourselves using 'reinterpret_cast<>()' on bit patterns.
		namespace BinaryFloat8B {
			UnsignedInt8B const exponentMask	= 0x7FF0000000000000ull;
			UnsignedInt8B const fractionMask	= 0x000FFFFFFFFFFFFFull;
		}

	} // namespace


	// Tests whether the given value is Not a Number.
	bool isNaN(
		float const value
	) {
		return value != value; // any NaN comparison returns false, even NaN to itself
	}
	bool isNaN(
		double const value
	) {
		return value != value; // any NaN comparison returns false, even NaN to itself
	}

	// Tests whether the given value is a number.
	bool isNumber(
		float const value
	) {
		return value == value; // any NaN comparison returns false, even NaN to itself
	}
	bool isNumber(
		double const value
	) {
		return value == value; // any NaN comparison returns false, even NaN to itself
	}

	// Tests whether the given value is a finite number. Returns false if the value is positive or negative infinity, or Not a
	//	Number.
	bool isFinite(
		SignedInt4B const
	) {
		return true; // there are no infinities in integers
	}
	bool isFinite(
		UnsignedInt4B const
	) {
		return true; // there are no infinities in integers
	}
	bool isFinite(
		float const value
	) {
		// The trivial approach. Sadly, it causes a lot of overhead (dumping the FPU status words etc).
		//	return negativeInfinity < value && positiveInfinity > value;

		// The Windows CRT approach. Requires a float-to-double conversion, is not inlined and called by indirection.
		//	return 0 != _finite(value);

		// Homebrew:
		//	— If the number is infinite, then the exponent is all ones and the significand is zero.
		//	— If the number is Not a Number, then the exponent is all ones and the significand is non-zero.
		//	— The sign bit has no effect on the result and is omitted.
		// Fast with Visual C++; with GCC, you might want to use 'union' instead of 'reinterpret_cast' because of strict
		//	aliasing rules.
		return BinaryFloat4B::exponentMask > (reinterpret_cast<UnsignedInt4B const &>(value) & (BinaryFloat4B::exponentMask | BinaryFloat4B::fractionMask));
	}
	bool isFinite(
		double const value
	) {
		return BinaryFloat8B::exponentMask > (reinterpret_cast<UnsignedInt8B const &>(value) & (BinaryFloat8B::exponentMask | BinaryFloat8B::fractionMask));
	}

	// Computes the absolute of the given value.
	float absoluteOf(
		float const value
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			// • Copy the value to an XMM register using '_mm_set_ss()'.
			// • Create the mask { 0x7FFFFFFF 0x7FFFFFFF 0x7FFFFFFF 0x7FFFFFFF }. This is static data. Consider endianness.
			// • Compute the absolute using '_mm_and_ps()'.
			// • Extract the result using '_mm_cvtss_f32()'.
			static __m128i const mask = {
				0xFF, 0xFF, 0xFF, 0x7F,
				0xFF, 0xFF, 0xFF, 0x7F,
				0xFF, 0xFF, 0xFF, 0x7F,
				0xFF, 0xFF, 0xFF, 0x7F
			};
			return _mm_cvtss_f32(_mm_and_ps(_mm_set_ss(value), reinterpret_cast<__m128 const &>(mask)));
#		elif defined COMPILED_BY_CLANG
			return __builtin_fabsf(value);
#		else
#			error TODO
#		endif
	}
	double absoluteOf(
		double const value
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			// • Copy the value to an XMM register using '_mm_set_sd()'.
			// • Create the mask { 0x7FFFFFFFFFFFFFFF 0x7FFFFFFFFFFFFFFF }. This is static data. Consider endianness.
			// • Compute the absolute using '_mm_and_pd()'.
			// • Extract the result using '_mm_cvtsd_f64()'.
			static __m128i const mask = {
				0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F,
				0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F
			};
			return _mm_cvtsd_f64(_mm_and_pd(_mm_set_sd(value), reinterpret_cast<__m128d const &>(mask)));
#		elif defined COMPILED_BY_CLANG
			return __builtin_fabs(value);
#		else
#			error TODO
#		endif
	}
	UnsignedInt1B absoluteOf(
		SignedInt1B const value
	) {
		// See Sean Eron Anderson — "Bit Twiddling Hacks", "Compute the integer absolute value (abs) without branching".
		return (value + (value >> 7)) ^ (value >> 7);
	}
	UnsignedInt2B absoluteOf(
		SignedInt2B const value
	) {
		// See Sean Eron Anderson — "Bit Twiddling Hacks", "Compute the integer absolute value (abs) without branching".
		return (value + (value >> 15)) ^ (value >> 15);
	}
	UnsignedInt4B absoluteOf(
		SignedInt4B const value
	) {
		// See Sean Eron Anderson — "Bit Twiddling Hacks", "Compute the integer absolute value (abs) without branching".
		return (value + (value >> 31)) ^ (value >> 31);
	}
	UnsignedInt8B absoluteOf(
		SignedInt8B const value
	) {
		// See Sean Eron Anderson — "Bit Twiddling Hacks", "Compute the integer absolute value (abs) without branching".
		return (value + (value >> 63)) ^ (value >> 63);
	}

	// Computes the doubled value.
	float doubled(
		float const value
	) {
		return value + value; // three times as fast as a multiplication by 2, and it will also avoid cache pollution
	}
	double doubled(
		double const value
	) {
		return value + value;
	}
	SignedInt4B doubled(
		SignedInt4B const value
	) {
		return value + value;
	}
	UnsignedInt4B doubled(
		UnsignedInt4B const value
	) {
		return value + value;
	}
	UnsignedInt8B doubled(
		UnsignedInt8B const value
	) {
		return value + value;
	}

	// Interpolates linearly between the given scalars according to the given factor, where 0 denotes a and 1 denotes b.
	float interpolateLinearly(
		float const a,
		float const factor,
		float const b
	) {
		return (b - a) * factor + a;
	}
	double interpolateLinearly(
		double const a,
		double const factor,
		double const b
	) {
		return (b - a) * factor + a;
	}

	// Computes the natural logarithm of the given value. The value must be greater than zero.
	float naturalLogarithmOf(
		float const value
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return float(log(value)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_logf(value);
#		else
#			error TODO
#		endif
	}
	double naturalLogarithmOf(
		double const value
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return log(value);
#		elif defined COMPILED_BY_CLANG
			return __builtin_log(value);
#		else
#			error TODO
#		endif
	}

	// Computes the base 2 logarithm of the given value. The value must be greater than zero.
	float base2LogarithmOf(
		float value
	) {
		return float(base2LogarithmOf(double(value))); // TODO
	}
	double base2LogarithmOf(
		double value
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return log(value) / 0.69314718055994530941723212145818; // log2(x) = logN(x) ÷ logN(2)
#		elif defined COMPILED_BY_CLANG
			return __builtin_log(value) / 0.69314718055994530941723212145818; // log2(x) = logN(x) ÷ logN(2)
#		else
#			error TODO
#		endif
	}

	// Computes the given base raised to the given power.
	float raisedToPower(
		float const base,
		float const exponent
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return float(pow(base, exponent)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_powf(base, exponent);
#		else
#			error TODO
#		endif
	}
	double raisedToPower(
		double const base,
		double const exponent
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return pow(base, exponent);
#		elif defined COMPILED_BY_CLANG
			return __builtin_pow(base, exponent);
#		else
#			error TODO
#		endif
	}

	// Computes e raised to the given power.
	float eRaisedToPower(
		float const exponent
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return float(exp(exponent)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_expf(exponent);
#		else
#			error TODO
#		endif
	}
	double eRaisedToPower(
		double const exponent
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return exp(exponent);
#		elif defined COMPILED_BY_CLANG
			return __builtin_exp(exponent);
#		else
#			error TODO
#		endif
	}

	// Computes the base raised to the given power. Optimized for integer powers.
	// (complexity: logarithmic in magnitude of exponent)
	float raisedToPower(
		float			currentBase,
		SignedInt const	exponent
	) {
		auto result = 1.0f;
		auto currentBinaryExponent = absoluteOf(exponent);

		raise:

			if(0u < (currentBinaryExponent & 1u)) {
				result = result * currentBase;
			}
			currentBinaryExponent = currentBinaryExponent >> 1u;
			if(0u < currentBinaryExponent) {
				currentBase = squared(currentBase);
				goto raise;
			}

		return (0 <= exponent) ? result : (1.0f / result);
	}
	double raisedToPower(
		double			currentBase,
		SignedInt const	exponent
	) {
		auto result = 1.0;
		auto currentBinaryExponent = absoluteOf(exponent);

		raise:

			if(0u < (currentBinaryExponent & 1u)) {
				result = result * currentBase;
			}
			currentBinaryExponent = currentBinaryExponent >> 1u;
			if(0u < currentBinaryExponent) {
				currentBase = squared(currentBase);
				goto raise;
			}

		return (0 <= exponent) ? result : (1.0 / result);
	}

	// Computes the squared value.
	UnsignedInt2B squared(
		SignedInt1B const value
	) {
		// 2^8 • 2^8 == 2^16. Therefore, the operands must be converted to 16-bit numbers. The result of the multiplication is
		//	always unsigned.
		return UnsignedInt2B(SignedInt2B(value) * SignedInt2B(value));
	}
	UnsignedInt4B squared(
		UnsignedInt4B const value
	) {
		return value * value;
	}
	UnsignedInt8B squared(
		SignedInt4B const value
	) {
		return UnsignedInt8B(SignedInt8B(value) * SignedInt8B(value));
	}
	float squared(
		float const value
	) {
		return value * value;
	}
	double squared(
		double const value
	) {
		return value * value;
	}

	// Computes the square root of the given value. For any negative number (except negative zero), this is NaN.
	float squareRootOf(
		float const & value // pass by reference: saves one useless 'xorps'
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			// • Copy the value to an XMM register using '_mm_set_ss()'.
			// • Compute the square root using '_mm_sqrt_ss()'.
			// • Extract the result using '_mm_cvtss_f32()'.
			return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value)));
#		elif defined COMPILED_BY_CLANG
			// TODO: Really correct?
			__m128 const v = { 0.0f, 0.0f, 0.0f, value };
			return __builtin_ia32_sqrtss(v)[3];
#		else
#			error TODO
#		endif
	}
	double squareRootOf(
		double const & value // pass by reference: saves one useless 'xorpd'
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			// • Copy the value to an XMM register using '_mm_set_sd()'.
			// • A second register is required to pass a dummy value. Use 'mm_setzero_pd()' to zero it, breaking dependencies.
			// • Compute the square root using '_mm_sqrt_sd()'.
			// • Extract the result using '_mm_cvtsd_f64()'.
			return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_setzero_pd(), _mm_set_sd(value)));
#		elif defined COMPILED_BY_CLANG
			// TODO: Really correct?
			__m128d const v = { 0.0, value };
			return __builtin_ia32_sqrtsd(v)[1];
#		else
#			error TODO
#		endif
	}

	// Creates an angle from the given value, in degrees.
	Angle const angleFromDegrees(
		float const degrees
	) {
		Angle const result = {
			UnsignedInt4B(0.5f + degrees * 11930464.711111111111111111111111f) // degrees ÷ 360 × 2³²
		};
		return result;
	}
	Angle const angleFromDegrees(
		double const degrees
	) {
		Angle const result = {
			UnsignedInt4B(0.5 + degrees * 11930464.711111111111111111111111) // degrees ÷ 360 × 2³²
		};
		return result;
	}

	// Creates an angle from the given value, in radians.
	Angle const angleFromRadians(
		float const radians
	) {
		Angle const result = {
			UnsignedInt4B(0.5f + radians * 683565275.57643158978229477811035f) // radians ÷ 2 ÷ pi × 2³²
		};
		return result;
	}
	Angle const angleFromRadians(
		double const radians
	) {
		Angle const result = {
			UnsignedInt4B(0.5 + radians * 683565275.57643158978229477811035) // radians ÷ 2 ÷ pi × 2³²
		};
		return result;
	}

	Angle const operator + (
		Angle const & a,
		Angle const & b
	) {
		Angle const result = { a.unorm + b.unorm };
		return result;
	}

	// Rounds the given angle to the next integer, in degrees.
	UnsignedInt roundedToDegrees(
		Angle const & angle
	) {
		// The correct conversion would be
		//		rounded(angle / 2³² * 360)
		//	or
		//		rounded(angle / 11930464.7111…)
		// The costly integer-float-integer roundtrip can be saved if the divisor is directly rounded to the nearest integer. In
		//	this case, the maximal error is about the 100,000th of a degree, which is perfectly tolerable.
		return (angle.unorm + (11930465u / 2u)) / 11930465u;
	}

	// Rounds the given angle to radians, represented as a floating-point number in the range of [-pi, pi).
	double toRadians(
		Angle const & angle
	) {
		return double(SignedInt4B(angle.unorm)) * 1.4629180792671596810513378043098e-9; // • pi ÷ 2³¹
	}

	// Computes the sine of the given angle.
	float sineOf(
		float const angle
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return float(sin(angle)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_sinf(angle);
#		else
#			error TODO
#		endif
	}
	double sineOf(
		double const angle
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return sin(angle);
#		elif defined COMPILED_BY_CLANG
			return __builtin_sin(angle);
#		else
#			error TODO
#		endif
	}

	// Computes the cosine of the given angle.
	float cosineOf(
		float const angle
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return float(cos(angle)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_cosf(angle);
#		else
#			error TODO
#		endif
	}
	double cosineOf(
		double const angle
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return cos(angle);
#		elif defined COMPILED_BY_CLANG
			return __builtin_cos(angle);
#		else
#			error TODO
#		endif
	}

	// Computes the sine and the cosine of the given angle altogether.
	CosineAndSine<float> const cosineAndSineOf(
		float const angle
	) {
		CosineAndSine<float> const result = {
			cosineOf(angle),
			sineOf(angle)
		};
		return result;
	}
	CosineAndSine<double> const cosineAndSineOf(
		double const angle
	) {
		CosineAndSine<double> const result = {
			cosineOf(angle),
			sineOf(angle)
		};
		return result;
	}
	CosineAndSine<float> const cosineAndSineOf(
		Angle angle // pass by value: 4 % faster
	) {
		CosineAndSine<float> result;

		// Start with a sine approximation. This is more efficient than a cosine approximation — cosine is all positive over
		//	[-pi/2, +pi/2], so the approximation would need to be negated after range reduction. Since sine is negative for
		//	[-pi/2, 0] and positive for [0, +pi/2], negative sectors can be computed without overhead.

		// The sine approximation here is taken from http://lol.zoy.org/blog/2011/12/21/better-function-approximations and
		//	http://lol.zoy.org/blog/2011/9/17/playing-with-the-cpu-pipeline. It is exact to 12 digits for [-pi/2, +pi/2].

		// For [-pi/2, pi/2], the approximation can be used directly. For (pi/2, 3/2pi), the according angle is negated and
		//	shifted back by pi (i.e. 0x80000000 minus unsigned normalized angle).
		UnsignedInt4B sinUNorm;
		if(0x40000000 <= angle.unorm && 0xC0000000 > angle.unorm) {
			sinUNorm = 0x80000000 - angle.unorm;
		} else {
			sinUNorm = angle.unorm;
		}

		// Cosine is computed as sine shifted by pi/2 (0x40000000 as unsigned normalized angle). It is shifted in exactly the
		//	same way, but to avoid data dependencies, the quadrant of the sine angle is used for branching.
		UnsignedInt4B cosUNorm;
		if(0x80000000 <= angle.unorm) {
			cosUNorm = 0x40000000 + angle.unorm;
		} else {
			cosUNorm = 0x40000000 - angle.unorm;
		}

		// We know the angle is in a certain small range. Before converting to a floating-point number, convert to a signed
		//	integer — in contrast to an unsigned integer, these can be converted to floating-point in hardware.
		auto const sx = double(SignedInt4B(sinUNorm));
		auto const cx = double(SignedInt4B(cosUNorm));

		// When converting the angle to a floating-point number, one must multiply by (2 pi) / 2³². This multiplication can be
		//	saved by applying it to the constant factors.
		// Gather all constants in the same memory block, which is aligned on a cache line boundary and does not exceed cache
		//	line size. Since constants will always be read from read-only memory (even trivial ones like 1.0), this will make
		//	them consume just a single cache line. If they were scattered all over the read-only section, the CPU would in worst
		//	case be touching one cache line per constant.
		ALIGNAS(64) static struct {
			double a0;
			double a1; // -1.666666666640169148537065260055e-1  * 3.1308338546629715204060346522109e-27
			double a2; //  8.333333316490113523036717102793e-3  * 6.7003892866059294987769581698842e-45
			double a3; // -1.984126600659171392655484413285e-4  * 1.4339699478207029913663242067659e-62
			double a4; //  2.755690114917374804474016589137e-6  * 3.0688811101817481779794040453891e-80
			double a5; // -2.502845227292692953118686710787e-8  * 6.5678024025144678446613914998034e-98
			double a6; //  1.538730635926417598443354215485e-10 * 1.4055946401885921624309340128322e-115
			double padding;
		} const constants = {
			 1.4629180792671596810513378043098e-9,
			-5.218056424355326540518689143791e-28,
			 5.5836577275526616254281114471759e-47,
			-2.8451779180169008034005793100212e-66,
			 8.4568853391845024057023404189569e-86,
			-1.6438192896934818124147706229392e-105,
			 2.16283153455215654880174036432e-125,
		};

		auto const sx2 = sx * sx;
		auto const sx3 = sx2 * sx;
		auto const sx4 = sx2 * sx2;
		auto const sx8 = sx4 * sx4;
		auto const sx9 = sx8 * sx;
		auto const sA = sx3 * (constants.a1 + sx2 * (constants.a2 + sx2 * constants.a3));
		auto const sB = constants.a4 + sx2 * (constants.a5 + sx2 * constants.a6);
		auto const sC = constants.a0 * sx;
		auto const sine = sA + sC + sx9 * sB;
		result.sine = float(sine);

		auto const cx2 = cx * cx;
		auto const cx3 = cx2 * cx;
		auto const cx4 = cx2 * cx2;
		auto const cx8 = cx4 * cx4;
		auto const cx9 = cx8 * cx;
		auto const cA = cx3 * (constants.a1 + cx2 * (constants.a2 + cx2 * constants.a3));
		auto const cB = constants.a4 + cx2 * (constants.a5 + cx2 * constants.a6);
		auto const cC = constants.a0 * cx;
		auto const cosine = cA + cC + cx9 * cB;
		result.cosine = float(cosine);

		return result;

		// The above code is actually perfect for vectorization, but for some reason I'm not aware of, this actually doubled the
		//	function's execution time. Some day …
		//		static __m128d const va0 = {  1.4629180792671596810513378043098e-9  ,  1.4629180792671596810513378043098e-9   };
		//		static __m128d const va1 = { -5.218056424355326540518689143791e-28  , -5.218056424355326540518689143791e-28   };
		//		static __m128d const va2 = {  5.5836577275526616254281114471759e-47 ,  5.5836577275526616254281114471759e-47  };
		//		static __m128d const va3 = { -2.8451779180169008034005793100212e-66 , -2.8451779180169008034005793100212e-66  };
		//		static __m128d const va4 = {  8.4568853391845024057023404189569e-86 ,  8.4568853391845024057023404189569e-86  };
		//		static __m128d const va5 = { -1.6438192896934818124147706229392e-105, -1.6438192896934818124147706229392e-105 };
		//		static __m128d const va6 = {  2.16283153455215654880174036432e-125  ,  2.16283153455215654880174036432e-125   };
		//
		//		union {
		//			__m128					asSSERegister;
		//			CosineAndSine<float>	asCosineAndSine;
		//		} result;
		//		auto const unsignedNormalized = _mm_set_epi32(0, 0, sinUNorm, cosUNorm);
		//		auto const vx = _mm_cvtepi32_pd(unsignedNormalized);
		//		auto const vx² = _mm_mul_pd(vx, vx);
		//		auto const vx3 = _mm_mul_pd(vx², vx);
		//		auto const vx4 = _mm_mul_pd(vx², vx²);
		//		auto const vx8 = _mm_mul_pd(vx4, vx4);
		//		auto const vx9 = _mm_mul_pd(vx8, vx);
		//		auto const vA = _mm_mul_pd(vx3, _mm_add_pd(va1, _mm_mul_pd(vx², _mm_add_pd(va2, _mm_mul_pd(vx², va3)))));
		//		auto const vB = _mm_add_pd(va4, _mm_mul_pd(vx², _mm_add_pd(va5, _mm_mul_pd(vx², va6))));
		//		auto const vC = _mm_mul_pd(va0, vx);
		//		auto const resultAsDouble = _mm_add_pd(vA, _mm_add_pd(vC, _mm_mul_pd(vx9, vB)));
		//		result.asSSERegister = _mm_cvtpd_ps(resultAsDouble);
		//
		//		return result.asCosineAndSine;
	}

	// Computes the tangent of the given angle.
	float tangentOf(
		float const angle
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return float(tan(angle)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_tanf(angle);
#		else
#			error TODO
#		endif
	}
	double tangentOf(
		double const angle
	) {
#		if defined COMPILED_BY_VISUAL_CPP
			return tan(angle);
#		elif defined COMPILED_BY_CLANG
			return __builtin_tan(angle);
#		else
#			error TODO
#		endif
	}
	float tangentOf(
		Angle angle
	) {
		// Tangent can be divided into four sectors:
		//		• 0: [  0°,  45°[
		//		• 1: [ 45°,  90°[
		//		• 2: [ 90°, 135°[ (inversion of sector 1)
		//		• 3: [135°, 180°[ (inversion of sector 0)
		//	At 180°, the function repeats.
		// Since the angle is given as an unsigned normalized integer, and each sector is exactly the 8th of the overall range,
		//	the sector can be determined from bits 30 and 29 (mask 0x60000000):
		//		• 0x00000000: 0
		//		• 0x20000000: 1
		//		• 0x40000000: 2
		//		• 0x60000000: 3
		auto const sectorID = angle.unorm & 0x60000000;

		// Modulate the range to 180° only AFTER the sector is determined. This will hopefully break any dependency of branching
		//	on modified angle, thus suppress mispredictions.
		angle.unorm = angle.unorm & 0x7FFFFFFF;

		// Sector 0 is computed via Green, Robin — "Faster Math Functions", pg. 15:
		//
		//					0.999999986 x - 0.0958010197 x³
		//		tan(x) = ————————————————————————————————————
		//				1 - 0.429135022 x² + 0.00971659383 x²²
		//
		// Sector 1 is computed by a similar term, but with numerator and denominator flipped after assigning
		//
		//		x = pi/2 - x
		//
		//				1 - 0.429135022 x² + 0.00971659383 x²²
		//		tan(x) = ————————————————————————————————————
		//					0.999999986 x - 0.0958010197 x³
		//
		// To save a few cycles, the polynomial is converted to Horner Form (although its full potential requires multiply-add
		//	hardware):
		//
		//				   (-0.0958010197 x² + 0.999999986) x
		//		tan(x) = ——————————————————————————————————————
		//				(-0.00971659383 x² - 0.429135022) x² + 1
		//
		// When converting the angle to a floating-point number, one must multiply by (2 pi) / 2³². This multiplication can be
		//	saved by applying it to the constant factors:
		//
		//				   (-2.9993707578799427148695747771533e-28 x² + 1.4629180587863065713111022695911e-9) x
		//		tan(x) = ————————————————————————————————————————————————————————————————————————————————————————
		//				(-4.4503490744640484968825016740227e-38 x² - 9.1840443709068308636681822066321e-19) x² + 1
		//
		// Gather all constants in the same memory block, which is aligned on a cache line boundary and does not exceed cache
		//	line size. Since constants will always be read from read-only memory (even trivial ones like 1.0), this will make
		//	them consume just a single cache line. If they were scattered all over the read-only section, the CPU would in worst
		//	case be touching one cache line per constant.
		ALIGNAS(64) static struct {
			double one; //  1.0
			double a;	 //  0.999999986   * 1.4629180792671596810513378043098e-9,
			double b;	 // -0.429135022   * 2.1401293066467156958511258973014e-18,
			double c;	 // -0.0958010197  * 3.1308338546629715204060346522108e-27,
			double d;	 //  0.00971659383 * 4.5801534491681520631005954830806e-36
			double padding[3];
		} const constants = {
			 1.0,
			 1.4629180587863065713111022695911e-9,
			-9.1840443709068308636681822066321e-19,
			-2.9993707578799427148695747771533e-28,
			 4.4503490744640484968825016740227e-38
		};

		// Adjust x for the computation according to the angle's sector.
		if(0x00000000 == sectorID) {
			;
		} else if(0x20000000 == sectorID || 0x40000000 == sectorID) {
			angle.unorm = 0x40000000 - angle.unorm;
		} else { assert("binary logic broke", 0x60000000 == sectorID);
			angle.unorm = angle.unorm - 0x80000000;
		}

		auto const x = double(SignedInt4B(angle.unorm));
		auto const xSquared = x * x;
		auto const termA = (constants.c * xSquared + constants.a) * x;
		auto const termB = (constants.d * xSquared + constants.b) * xSquared + constants.one;

		// Perform final division:
		if(0x00000000 == sectorID || 0x60000000 == sectorID) {
			return float(termA / termB);
		} else { assert("binary logic broke", 0x20000000 == sectorID || 0x40000000 == sectorID);
			return float(termB / termA);
		}
	}

	// Computes an angle to the given sine. The sine must be in the range of [-1; 1].
	float arcusSineOf(
		float const sine
	) {
		assert("domain error", isWithin(-1.0f, sine, 1.0f));
#		if defined COMPILED_BY_VISUAL_CPP
			return float(asin(sine)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_asinf(sine);
#		else
#			error TODO
#		endif
	}
	double arcusSineOf(
		double const sine
	) {
		assert("domain error", isWithin(-1.0, sine, 1.0));
#		if defined COMPILED_BY_VISUAL_CPP
			return asin(sine);
#		elif defined COMPILED_BY_CLANG
			return __builtin_asin(sine);
#		else
#			error TODO
#		endif
	}

	// Computes an angle to the given cosine. The sine must be in the range of [-1; 1].
	float arcusCosineOf(
		float const cosine
	) {
		assert("domain error", isWithin(-1.0f, cosine, 1.0f));
#		if defined COMPILED_BY_VISUAL_CPP
			return float(acos(cosine)); // TODO
#		elif defined COMPILED_BY_CLANG
			return __builtin_acosf(cosine);
#		else
#			error TODO
#		endif
	}
	double arcusCosineOf(
		double const cosine
	) {
		assert("domain error", isWithin(-1.0, cosine, 1.0));
#		if defined COMPILED_BY_VISUAL_CPP
			return acos(cosine);
#		elif defined COMPILED_BY_CLANG
			return __builtin_acos(cosine);
#		else
#			error TODO
#		endif
	}

	// Computes an angle to the given tangent.
	Angle const arcusTangentOf(
		float tangent
	) {
		// This code is copied from Jack Ganssle — "A Guide to Approximations". It should be accurate to about 13.7 decimal
		//	digits; quick tests revealed an accuracy of 0.34 ULPs.
		Angle result;

		// 1st step of range reduction: sgn(atan(x)) == sgn(x), so:
		//	• store the sign of the input;
		//	• compute the absolute value; and
		//	• restore the sign after the approximation
		// The input will then be in the range of [0, ).
		// TODO: These three steps can be performed perfectly in one cycle each via SSE2 bitwise operations.
		bool const wasSigned = 0.0f > tangent;
		tangent = Math::absoluteOf(tangent);

		// 2nd step of range reduction: pi/2 - atan(1/x) == atan(x), so reduce the input range to [0, 1] by processing its
		//	reciprocal if necessary.
		// 3rd step of range reduction: reduce to [0, pi/12].
		// 0.57735026918962573 == tan(pi/6).
		double x;
		bool wasInverted;
		bool wasReduced;
		if(1.0f < tangent) {
			wasInverted = true;
			if(3.73205090f > tangent) { // 1 ÷ tan(pi/12)
				wasReduced = true;
				x = (1.0 / double(tangent) - 0.57735026918962573) / (1.0 + 0.57735026918962573 / double(tangent)); // reduce to under tan(pi/12)
			} else {
				wasReduced = false;
				x = 1.0 / double(tangent);
			}
		} else {
			wasInverted = false;
			if(0.267949194f < tangent) { // tan(pi/12)
				wasReduced = true;
				x = (double(tangent) - 0.57735026918962573) / (1.0 + 0.57735026918962573 * double(tangent)); // reduce to under tan(pi/12)
			} else {
				wasReduced = false;
				x = double(tangent);
			}
		}

		auto const x2 = squared(x);
		result.unorm = UnsignedInt4B(
			(x * (33290360365.527439 + x2 * (33858783399.572529 + x2 * 6429643994.1655121)))
			   / (48.701070044049963 + x2 * (65.766316390895625 + x2 * (21.587934067020264 + x2)))
		);

		if(wasReduced) {
			result.unorm = result.unorm + 357913941u; // + pi/6
		}
		if(wasInverted) {
			result.unorm = 0x40000000 - result.unorm; // pi/2 - x — correct for 1/x if we did that
		}
		if(wasSigned) {
			result.unorm = 0x00000000 - result.unorm;
		}

		return result;
	}
	Angle const arcusTangentOf(
		double tangent
	) {
		// This code is copied from Jack Ganssle — "A Guide to Approximations". It should be accurate to about 13.7 decimal
		//	digits; quick tests revealed an accuracy of 0.34 ULPs.
		Angle result;

		// 1st step of range reduction: sgn(atan(x)) == sgn(x), so:
		//	• store the sign of the input;
		//	• compute the absolute value; and
		//	• restore the sign after the approximation
		// The input will then be in the range of [0, ).
		// TODO: These three steps can be performed perfectly in one cycle each via SSE2 bitwise operations.
		bool const wasSigned = 0.0 > tangent;
		tangent = Math::absoluteOf(tangent);

		// 2nd step of range reduction: pi/2 - atan(1/x) == atan(x), so reduce the input range to [0, 1] by processing its
		//	reciprocal if necessary.
		// 3rd step of range reduction: reduce to [0, pi/12].
		// 0.57735026918962573 == tan(pi/6).
		double x;
		bool wasInverted;
		bool wasReduced;
		if(1.0f < tangent) {
			wasInverted = true;
			if(3.7320508075688772 > tangent) { // 1 ÷ tan(pi/12)
				wasReduced = true;
				x = (1.0 / tangent - 0.57735026918962573) / (1.0 + 0.57735026918962573 / tangent); // reduce to under tan(pi/12)
			} else {
				wasReduced = false;
				x = 1.0 / tangent;
			}
		} else {
			wasInverted = false;
			if(0.26794919243112270 < tangent) { // tan(pi/12)
				wasReduced = true;
				x = (tangent - 0.57735026918962573) / (1.0 + 0.57735026918962573 * tangent); // reduce to under tan(pi/12)
			} else {
				wasReduced = false;
				x = tangent;
			}
		}

		auto const x2 = squared(x);
		result.unorm = UnsignedInt4B(
			(x * (33290360365.527439 + x2 * (33858783399.572529 + x2 * 6429643994.1655121)))
			   / (48.701070044049963 + x2 * (65.766316390895625 + x2 * (21.587934067020264 + x2)))
		);

		if(wasReduced) {
			result.unorm = result.unorm + 357913941u; // + pi/6
		}
		if(wasInverted) {
			result.unorm = 0x40000000 - result.unorm; // pi/2 - x — correct for 1/x if we did that
		}
		if(wasSigned) {
			result.unorm = 0x00000000 - result.unorm;
		}

		return result;
	}

	// Computes the polar angle of the two given cartesian coordinates in the range of [-pi, pi] (this can be considered
	//	'atan2()' with reversed parameters). The given parameters must not both be zero.
	Angle const polarAngleOf(
		float const x,
		float const y
	) {
		assert("domain error", false == isNaN(x)); // infinities are allowed here
		assert("domain error", false == isNaN(y)); // infinities are allowed here
		assert("domain error", 0.0f != x || 0.0f != y);

		Angle result;

		// See http://en.wikipedia.org/wiki/Atan2#Definition.
			   if(0.0f < x) {

			result = arcusTangentOf(y / x);

		} else if(0.0f > x) {

			// The definition says for this case:
			//		atan(x / y) + pi	| y >= 0
			//		atan(x / y) - pi		| y < 0
			//	but since the angle is an unsigned integer, and pi equals 0x80000000:
			//		angle + 0x80000000 == angle - 0x80000000
			//	and therefore, the branch can be omitted.
			result.unorm = arcusTangentOf(y / x).unorm + 0x80000000;

		} else { // 0.0f == x
				   if(0.0f < y) {
				result.unorm = 0x40000000;
			} else if(0.0f > y) {
				result.unorm = 0xC0000000;
			} else { // 0.0f == y
				UNREACHABLE;
			}
		}

		// auto const control = angleFromRadians(polarAngleOf(x, y));
		return result;
	}
	// TODO: Are infinities really allowed?
	// TODO: Should the output be clamped to the range of [-pi, pi) to prevent ambiguous results?
	double polarAngleOf(
		double const x,
		double const y
	) {
		assert("domain error", false == isNaN(x)); // infinities are allowed here
		assert("domain error", false == isNaN(y)); // infinities are allowed here
		assert("domain error", 0.0 != x || 0.0 != y);
#		if defined COMPILED_BY_VISUAL_CPP
			return atan2(y, x);
#		elif defined COMPILED_BY_CLANG
			return __builtin_atan2(y, x);
#		else
#			error TODO
#		endif
	}

	// Creates a quaternion which represents the inverse of a rotation of the given angle about the X axis followed by a
	//	rotation of the given angle about the X axis.
	// This is the common rotation in first-person view, e.g. for ego shooters, where the X and Y angle is the polar rotation of
	//	the viewer.
	Quaternion<float> const quaternionFromPolarViewer(
		Angle const & upDown,
		Angle const & leftRight
	) {
		//		1) rotate about the Y axis by -leftRight
		//		2) rotate about the X axis by -upDown
		// Consider that for quaternions, a•b means first rotating by 'b', then rotating by 'a'. So, the order has to be
		//	flipped, but the angles remain negated:
		//
		//		cos(x/2)	cos(y/2)
		//		sin(x/2)  •	   0
		//		   0		sin(y/2)
		//		   0		   0
		//
		Angle const negatedHalfUpDown = { 0 - upDown.unorm / 2u };
		Angle const negatedHalfLeftRight = { 0 - leftRight.unorm / 2u };
		auto const x = cosineAndSineOf(negatedHalfUpDown);
		auto const y = cosineAndSineOf(negatedHalfLeftRight);
		Math::Quaternion<float> const result = {
			x.cosine * y.cosine,
			x.sine   * y.cosine,
			x.cosine * y.sine  ,
			x.sine   * y.sine
		};

		return result;
	}


	namespace Similarities {


		// Creates a similarity which represents the inverse of a rotation of the given angle about the X axis followed by a
		//	rotation of the given angle about the X axis.
		// This is the common rotation in first-person view, e.g. for ego shooters, where the X and Y angle is the polar
		//	rotation of the viewer.
		Similarity<float, 3> const rotationOfPolarViewer(
			Angle const & x,
			Angle const & y
		) {
			// Do not negate the angles but instead transpose the matrices.
			auto const cosineAndSineX = cosineAndSineOf(x);
			auto const cosineAndSineY = cosineAndSineOf(y);
			Similarity<float, 3> const result = { {
				{
					cosineAndSineY.cosine,
					cosineAndSineX.sine * cosineAndSineY.sine,
					cosineAndSineX.cosine * cosineAndSineY.sine
				}, {
					0.0f,
					cosineAndSineX.cosine,
					-cosineAndSineX.sine
				}, {
					-cosineAndSineY.sine,
					cosineAndSineX.sine * cosineAndSineY.cosine,
					cosineAndSineX.cosine * cosineAndSineY.cosine
				},
				{ 0.0f, 0.0f, 0.0f }
			} };

			return result;
		}


	} // namespace Similarities


	TT800::TT800() {
		// The original implementation initialized the index to 26 to trigger a status update on the very first call. However,
		//	this initialization code has been removed from the number generator itself and is executed in this constructor, so
		//	the status bytes are ready to go when the constructor has finished.
		myContext.state[ 0] = 0x00b506d3;
		myContext.state[ 1] = 0x9cb1f9f9;
		myContext.state[ 2] = 0xb32e8e1a;
		myContext.state[ 3] = 0x61bb684b;
		myContext.state[ 4] = 0x3ba91f83;
		myContext.state[ 5] = 0x6606166d;
		myContext.state[ 6] = 0xae775cd4;
		myContext.state[ 7] = 0xc1d66a59;
		myContext.state[ 8] = 0x6e3f8600;
		myContext.state[ 9] = 0x1e965080;
		myContext.state[10] = 0xa0d6d569;
		myContext.state[11] = 0x082fb834;
		myContext.state[12] = 0x4ecd78f0;
		myContext.state[13] = 0x176dc7cb;
		myContext.state[14] = 0x0f0169b6;
		myContext.state[15] = 0x69c9d28c;
		myContext.state[16] = 0xa30614a8;
		myContext.state[17] = 0x8cf98a56;
		myContext.state[18] = 0x5322f5c6;
		myContext.state[19] = 0xbbe2d704;
		myContext.state[20] = 0xfbe7f82c;
		myContext.state[21] = 0xbb432d9a;
		myContext.state[22] = 0x1d479cd8;
		myContext.state[23] = 0xf4b8312b;
		myContext.state[24] = 0x35989a32;
		myContext.index = 0;
	}

	TT800::TT800(
		Context const & context
	)
		: myContext(context)
	{
		assert("invalid TT800 context", capacityOf(context.state) > context.index);
	}

	// Returns the current four-byte pseudorandom number without generating a new number.
	UnsignedInt4B TT800::current() const {
		assert("TT800 context manipulated in an invalid way", capacityOf(myContext.state) > myContext.index);

		auto e = myContext.state[myContext.index];
		e ^= (e <<  7) & 0x2b5b2500;
		e ^= (e << 15) & 0xdb8b0000;
		e ^= (e >> 16);
		return e;
	}

	// Generates the next four-byte pseudorandom number.
	UnsignedInt4B TT800::next() {
		assert("TT800 context manipulated in an invalid way", capacityOf(myContext.state) > myContext.index);

		// Compute the next number. Consider that the status words have to be updated after N numbers.
		if(capacityOf(myContext.state) <= ++myContext.index) {

			UnsignedInt const M = 7u;
			UnsignedInt const N = UnsignedInt(capacityOf(myContext.state));
			UnsignedInt4B const A[2] = { 0, 0x8ebfd028 };

			UnsignedInt k = 0u;
			while(k < (N - M)) {
				myContext.state[k] = myContext.state[k + M] ^ (myContext.state[k] >> 1) ^ A[myContext.state[k] & 1];
				++k;
			}
			while(k < N) {
				myContext.state[k] = myContext.state[k + (M - N)] ^ (myContext.state[k] >> 1) ^ A[myContext.state[k] & 1];
				++k;
			}

			myContext.index = 0;
		}

		return current();
	}

	// Assume geometry being projected onto a screen perspectively along the negative Z axis. The field of view is given as
	//	slope. The screen is not squared, so the slope applies either to its width or to its height, whichever is dominant.
	// This function will return the direction from the coordinate origin to a pixel on the screen. The result is not
	//	normalized.
	Vector<float, 3> const directionOfPerspectivePixel(
		UnsignedInt const	xFromLeftInPixels,
		UnsignedInt const	yFromTopInPixels,
		UnsignedInt const	screenWidthInPixels,
		UnsignedInt const	screenHeightInPixels,
		UnsignedInt const	dominantDimensionInPixels,
		float const			slope
	) {
		// Move the origin from the upper left to the center, inverting the Y axis.
		auto const centeredX = SignedInt(xFromLeftInPixels) - SignedInt(screenWidthInPixels  / 2);
		auto const centeredY = SignedInt(screenHeightInPixels / 2) - SignedInt(yFromTopInPixels);

		auto scale = 1.0f / (slope * float(dominantDimensionInPixels / 2));

		Vector<float, 3> const result = {
			centeredX * scale,
			centeredY * scale,
			-1.0f
		};

		return result;
	}


	template <> Vector<float, 2> const Vector<float, 2>::zero = { 0.0f, 0.0f };
	template <> Vector<float, 2> const Vector<float, 2>::xAxis = { 1.0f, 0.0f };
	template <> Vector<float, 2> const Vector<float, 2>::yAxis = { 0.0f, 1.0f };

	template <> Vector<double, 2> const Vector<double, 2>::zero = { 0.0, 0.0 };
	template <> Vector<double, 2> const Vector<double, 2>::xAxis = { 1.0, 0.0 };
	template <> Vector<double, 2> const Vector<double, 2>::yAxis = { 0.0, 1.0 };

	template <> Vector<float, 3> const Vector<float, 3>::zero = { 0.0f, 0.0f, 0.0f };
	template <> Vector<float, 3> const Vector<float, 3>::xAxis = { 1.0f, 0.0f, 0.0f };
	template <> Vector<float, 3> const Vector<float, 3>::yAxis = { 0.0f, 1.0f, 0.0f };
	template <> Vector<float, 3> const Vector<float, 3>::zAxis = { 0.0f, 0.0f, 1.0f };

	template <> Vector<double, 3> const Vector<double, 3>::zero = { 0.0, 0.0, 0.0 };
	template <> Vector<double, 3> const Vector<double, 3>::xAxis = { 1.0, 0.0, 0.0 };
	template <> Vector<double, 3> const Vector<double, 3>::yAxis = { 0.0, 1.0, 0.0 };
	template <> Vector<double, 3> const Vector<double, 3>::zAxis = { 0.0, 0.0, 1.0 };

	template <> Vector<float, 4> const Vector<float, 4>::zero = { 0.0f, 0.0f, 0.0f, 0.0f };
	template <> Vector<float, 4> const Vector<float, 4>::xAxis = { 1.0f, 0.0f, 0.0f, 0.0f };
	template <> Vector<float, 4> const Vector<float, 4>::yAxis = { 0.0f, 1.0f, 0.0f, 0.0f };
	template <> Vector<float, 4> const Vector<float, 4>::zAxis = { 0.0f, 0.0f, 1.0f, 0.0f };
	template <> Vector<float, 4> const Vector<float, 4>::wAxis = { 0.0f, 0.0f, 0.0f, 1.0f };

	template <> Vector<double, 4> const Vector<double, 4>::zero = { 0.0, 0.0, 0.0, 0.0 };
	template <> Vector<double, 4> const Vector<double, 4>::xAxis = { 1.0, 0.0, 0.0, 0.0 };
	template <> Vector<double, 4> const Vector<double, 4>::yAxis = { 0.0, 1.0, 0.0, 0.0 };
	template <> Vector<double, 4> const Vector<double, 4>::zAxis = { 0.0, 0.0, 1.0, 0.0 };
	template <> Vector<double, 4> const Vector<double, 4>::wAxis = { 0.0, 0.0, 0.0, 1.0 };

	template <> Point<SignedInt4B, 2> const Point<SignedInt4B, 2>::zero = { 0, 0 };

	template <> Point<float, 3> const Point<float, 3>::zero = { 0.0f, 0.0f, 0.0f };

	template <> Quaternion<float> const Quaternion<float>::identity = { 1.0f, 0.0f, 0.0f, 0.0f };
	template <> Quaternion<float> const Quaternion<float>::zero = { 0.0f, 0.0f, 0.0f, 0.0f };

	template <> Quaternion<double> const Quaternion<double>::identity = { 1.0, 0.0, 0.0, 0.0 };
	template <> Quaternion<double> const Quaternion<double>::zero = { 0.0, 0.0, 0.0, 0.0 };

	template <> Sphere<float, 3> const Sphere<float, 3>::zero = { { 0.0f, 0.0f, 0.0f }, 0.0f };

	template <> Similarity<float, 3> const Similarity<float, 3>::identity = { {
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, 0.0f, 0.0f }
	} };


	namespace Similarities {


		Similarity<float, 3> const rollPitchYaw(
			Angle const rollAngle,
			Angle const pitchAngle,
			Angle const yawAngle
		) {
			//		cos(r) -sin(r) 0		1	 0		 0			cos(p) 0 sin(p)
			//		sin(r) cos(r)  0	×	0  cos(y) -sin(y)	×	   0   1   0
			//		  0		 0	   1		0  sin(y) cos(y)	   -sin(p) 0 cos(p)
			// equals
			//		cos(r)	-sin(r) × cos(y)   -sin(r) × -sin(y)			cos(p) 0 sin(p)
			//		sin(r)	 cos(r) × cos(y)	cos(r) × -sin(y)		×	   0   1   0
			//		  0				  sin(y)			  cos(y)		   -sin(p) 0 cos(p)
			// equals
			//		cos(r) × cos(p) +-sin(r) × -sin(y) × -sin(p)   -sin(r) × cos(y)   cos(r) × sin(p) +-sin(r) × -sin(y) × cos(p)
			//		sin(r) × cos(p) + cos(r) × -sin(y) × -sin(p)	cos(r) × cos(y)   sin(r) × sin(p) + cos(r) × -sin(y) × cos(p)
			//									cos(y) × -sin(p)			 sin(y)								  cos(y) × cos(p)
			// simplified to
			//		cos(r) × cos(p) - sin(r) × sin(y) × sin(p)	 -sin(r) × cos(y)	 cos(r) × sin(p) + sin(r) × sin(y) × cos(p)
			//		sin(r) × cos(p) + cos(r) × sin(y) × sin(p)	  cos(r) × cos(y)	 sin(r) × sin(p) - cos(r) × sin(y) × cos(p)
			//								   cos(y) × -sin(p)			   sin(y)								cos(y) × cos(p)
			auto const roll	 = cosineAndSineOf(rollAngle);
			auto const pitch = cosineAndSineOf(pitchAngle);
			auto const yaw	 = cosineAndSineOf(yawAngle);

			Similarity<float, 3> const result = { {
				{
					roll.cosine * yaw.cosine - roll.sine * pitch.sine * yaw.sine,
					roll.sine * -pitch.cosine,
					roll.cosine * yaw.sine + roll.sine * pitch.sine * yaw.cosine
				}, {
					roll.sine * yaw.cosine + roll.cosine * pitch.sine * yaw.sine,
					roll.cosine * pitch.cosine,
					roll.sine * yaw.sine - roll.cosine * pitch.sine * yaw.cosine
				}, {
					-pitch.cosine * yaw.sine,
					pitch.sine,
					pitch.cosine * yaw.cosine
				},
				Vector<float, 3>::zero
			} };

			return result;
		}


	} // namespace Similarities


	template <> Matrix4x4<float> const Matrix4x4<float>::identity = { {
		{ 1.0f, 0.0f, 0.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f, 0.0f },
		{ 0.0f, 0.0f, 0.0f, 1.0f }
	} };


	// Returns a sphere which encloses the two given spheres.
	Sphere<float, 3> const merged(
		Sphere<float, 3> const & a,
		Sphere<float, 3> const & b
	) {
		assert("invalid sphere", isFinite(a.center));
		assert("invalid sphere", isFinite(a.radius) && 0.0f <= a.radius);
		assert("invalid sphere", isFinite(b.center));
		assert("invalid sphere", isFinite(b.radius) && 0.0f <= b.radius);

		// The general case is, the two spheres are not so close to each other that a valid direction can be computed from
		//	between them.
		auto const squaredDistance = squaredDistanceBetween(a.center, b.center);
		assert("spheres cannot be merged; too far away", squared(1.8446744e19f) >= squaredDistance);
		if(squared(8.131516e-20f) <= squaredDistance) {

			auto const distance = squareRootOf(squaredDistance);
			if(a.radius >= distance + b.radius) {
				return a;
			} else if(b.radius >= distance + a.radius) {
				return b;
			}

			auto const aToB = (b.center - a.center) / distance;
			auto const asExtreme = a.center - (a.radius * aToB);
			auto const bsExtreme = b.center + (b.radius * aToB);
			return sphereFromCenterAndRadius(
				interpolateLinearly(asExtreme, 0.5f, bsExtreme),
				a.radius + distance + b.radius
			);

		} else {
			// The two spheres are so close together that the new sphere cannot be determined exactly.
			return sphereFromCenterAndRadius(a.center, maximumOf(a.radius, b.radius) + 8.131516e-20f);
		}
	}


} // namespace Math
