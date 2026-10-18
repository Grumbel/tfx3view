#if defined COMPILED_BY_VISUAL_CPP

	// Copied from <xmmintrin.h> (Visual C++ SSE intrinsics header):
	union __declspec(intrin_type align(16)) __m128 {
		float			m128_f32[4];
		UnsignedInt1B	m128_u8[16];
		UnsignedInt2B	m128_u16[8];
		UnsignedInt4B	m128_u32[4];
		UnsignedInt8B	m128_u64[2];
		SignedInt1B		m128_i8[16];
		SignedInt2B		m128_i16[8];
		SignedInt4B		m128_i32[4];
		SignedInt8B		m128_i64[2];
	 };


	// Copied from <emmintrin.h> (Visual C++ SSE2 intrinsics header):
	union __declspec(intrin_type align(16)) __m128i {
		UnsignedInt1B	m128i_u8[16];
		UnsignedInt2B	m128i_u16[8];
		UnsignedInt4B	m128i_u32[4];
		UnsignedInt8B	m128i_u64[2];
		SignedInt1B		m128i_i8[16];
		SignedInt2B		m128i_i16[8];
		SignedInt4B		m128i_i32[4];
		SignedInt8B		m128i_i64[2];
	};


	// Copied from <emmintrin.h> (Visual C++ SSE2 intrinsics header):
	struct __declspec(intrin_type align(16)) __m128d {
		double m128d_f64[2];
	};


	// Visual C++ compiler intrinsics; exact linkage unknown.
	extern "C" {

		__m128d _mm_setzero_pd();
		__m128 _mm_set_ss(float);
		__m128d _mm_set_sd(double);

		__m128 _mm_loadu_ps(float const *);
		void _mm_storeu_ps(float *, __m128);

		__m128d _mm_set1_pd(double);

		__m128i _mm_set_epi32(int i3, int i2, int i1, int i0);

		__m128d _mm_cvtepi32_pd (__m128i);
		__m128 _mm_cvtpd_ps(__m128d);

		float _mm_cvtss_f32(__m128);
		double _mm_cvtsd_f64(__m128d);

		int _mm_cvt_ss2si(__m128);
		int _mm_cvtt_ss2si(__m128);

		__m128 _mm_min_ss(__m128, __m128);
		__m128d _mm_min_sd(__m128d, __m128d);

		__m128 _mm_max_ss(__m128, __m128);
		__m128d _mm_max_sd(__m128d, __m128d);

		__m128d _mm_mul_pd(__m128d, __m128d);
		__m128d _mm_add_pd(__m128d, __m128d);

		__m128 _mm_sqrt_ss(__m128);
		__m128d _mm_sqrt_sd(__m128d, __m128d);

		__m128 _mm_and_ps(__m128, __m128);
		__m128d _mm_and_pd(__m128d, __m128d);

		// Copied from <intrin.h>:
		UnsignedInt8B	__emulu(unsigned int, unsigned int);
		void			__movsb(unsigned char *, unsigned char const *, Size);
		void			__movsw(unsigned short *, unsigned short const *, Size);
		void			__movsd(unsigned long *, unsigned long const *, Size);
		void			__movsq(unsigned long long *, unsigned long long const *, Size);
		void			__stosb(unsigned char *, unsigned char, Size);
		void			__stosw(unsigned short *, unsigned short, Size);
		void			__stosd(unsigned long *, unsigned long, Size);
		void			__stosq(unsigned long long *, unsigned long long, Size);

	} // extern "C"

#elif defined COMPILED_BY_CLANG

	// A 16-byte (128-bit) vector of four IEEE 754 binary32s. Must be aligned to 16 octets (the declaration syntax implies
	//	this).
	typedef float __m128 __attribute__((vector_size(16)));

	// A 16-byte (128-bit) vector of two IEEE 754 binary64s. Must be aligned to 16 octets (the declaration syntax implies this).
	typedef double __m128d __attribute__((vector_size(16)));

	// A 16-byte (128-bit) vector of four integers. Must be aligned to 16 octets (the declaration syntax implies this).
	typedef int __m128i __attribute((vector_size(16)));

	inline void __movsb(
		UnsignedInt1B *			toDestination,
		UnsignedInt1B const *	toSource,
		Number					number
	) {
		while(0 != number) {
			*toDestination = *toSource;
			++toDestination;
			++toSource;
			--number;
		}
	}
	inline void __movsw(
		UnsignedInt2B *			toDestination,
		UnsignedInt2B const *	toSource,
		Number					number
	) {
		while(0 != number) {
			*toDestination = *toSource;
			++toDestination;
			++toSource;
			--number;
		}
	}
	inline void __movsd(
		UnsignedInt4B *			toDestination,
		UnsignedInt4B const *	toSource,
		Number					number
	) {
		while(0 != number) {
			*toDestination = *toSource;
			++toDestination;
			++toSource;
			--number;
		}
	}
	inline void __movsq(
		UnsignedInt8B *			toDestination,
		UnsignedInt8B const *	toSource,
		Number					number
	) {
		while(0 != number) {
			*toDestination = *toSource;
			++toDestination;
			++toSource;
			--number;
		}
	}

	inline void __stosb(
		UnsignedInt1B *		toDestination,
		UnsignedInt1B const	value,
		Number				number
	) {
		while(0 != number) {
			*toDestination = value;
			++toDestination;
			--number;
		}
	}

#else
#	error TODO
#endif