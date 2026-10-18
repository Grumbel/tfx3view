namespace Math {


	// A vector in n-dimensional Euclidean space, expressed in Cartesian coordinates.
	// Actually implemented via template specialization because the components have to be named individually.
	template <
		typename	Scalar,
		Number		dimension
	> struct Vector;





	// A two-dimensional vector.
	template <
		typename Scalar
	> struct Vector<Scalar, 2> {
		Scalar x;
		Scalar y;

		// Computes the negated vector.
		Vector const operator - () const {
			Vector result = { -x, -y };
			return result;
		}

		static Vector const zero;
		static Vector const xAxis;
		static Vector const yAxis;
	};
#	if !defined COMPILED_BY_VISUAL_CPP
		template <> Vector<float, 2> const Vector<float, 2>::zero;
		template <> Vector<float, 2> const Vector<float, 2>::xAxis;
		template <> Vector<float, 2> const Vector<float, 2>::yAxis;

		template <> Vector<double, 2> const Vector<double, 2>::zero;
		template <> Vector<double, 2> const Vector<double, 2>::xAxis;
		template <> Vector<double, 2> const Vector<double, 2>::yAxis;
#	endif

	// Creates a two-dimensional vector from the two given Cartesian coordinates.
	template <
		typename Scalar
	> Vector<Scalar, 2> const vectorFromXY(
		Scalar const & x,
		Scalar const & y
	) {
		Vector<Scalar, 2> const result = { x, y };
		return result;
	}

	// Tests whether the two Cartesian coordinates of the given vector are all finite numbers.
	template <
		typename Scalar
	> bool isFinite(
		Vector<Scalar, 2> const & v
	) {
		return isFinite(v.x) && isFinite(v.y);
	}

	// Tests the given two-dimensional vectors for equality.
	template <
		typename Scalar
	> bool operator == (
		Vector<Scalar, 2> const &	a,
		Vector<Scalar, 2> const &	b
	) {
		return (a.x == b.x) && (a.y == b.y);
	}
	template <
		typename Scalar
	> bool operator != (
		Vector<Scalar, 2> const &	a,
		Vector<Scalar, 2> const &	b
	) {
		return !(a == b);
	}

	// Computes the sum of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator + (
		Vector<Scalar, 2> const &	summandA,
		Vector<Scalar, 2> const &	summandB
	) {
		Vector<Scalar, 2> const result = {
			summandA.x + summandB.x,
			summandA.y + summandB.y
		};
		return result;
	}

	// Computes the difference of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator - (
		Vector<Scalar, 2> const &	minuend,
		Vector<Scalar, 2> const &	subtrahend
	) {
		Vector<Scalar, 2> const result = {
			minuend.x - subtrahend.x,
			minuend.y - subtrahend.y
		};
		return result;
	}

	// Computes the product of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator * (
		Vector<Scalar, 2> const &	multiplicand,
		Vector<Scalar, 2> const &	multiplier
	) {
		Vector<Scalar, 2> const result = {
			multiplicand.x * multiplier.x,
			multiplicand.y * multiplier.y
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator * (
		Scalar const &				multiplicand,
		Vector<Scalar, 2> const &	multiplier
	) {
		Vector<Scalar, 2> const result = {
			multiplicand * multiplier.x,
			multiplicand * multiplier.y
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator * (
		Vector<Scalar, 2> const &	multiplicand,
		Scalar const &				multiplier
	) {
		Vector<Scalar, 2> const result = {
			multiplicand.x * multiplier,
			multiplicand.y * multiplier
		};
		return result;
	}

	// Computes the quotient of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator / (
		Vector<Scalar, 2> const &	dividend,
		Vector<Scalar, 2> const &	divisor
	) {
		Vector<Scalar, 2> const result = {
			dividend.x / divisor.x,
			dividend.y / divisor.y
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator / (
		Scalar const &				dividend,
		Vector<Scalar, 2> const &	divisor
	) {
		Vector<Scalar, 2> const result = {
			dividend / divisor.x,
			dividend / divisor.y
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator / (
		Vector<Scalar, 2> const &	dividend,
		Scalar const &				divisor
	) {
		Vector<Scalar, 2> const result = {
			dividend.x / divisor,
			dividend.y / divisor
		};
		return result;
	}

	// Computes the dot product of the two given vectors.
	template <
		typename Scalar
	> Scalar const dotProductOf(
		Vector<Scalar, 2> const & a,
		Vector<Scalar, 2> const & b
	) {
		return (a.x * b.x) + (a.y * b.y);
	}

	template <
		typename Scalar
	> Vector<Scalar, 2> const perpendicularOf(
		Vector<Scalar, 2> const & direction
	) {
		Vector<Scalar, 2> const result = { -direction.y, direction.x };
		return result;
	}










	// A three-dimensional vector.
	template <
		typename Scalar
	> struct Vector<Scalar, 3> {
		Scalar x;
		Scalar y;
		Scalar z;

		// Computes the negated vector.
		Vector const operator - () const {
			Vector result = { -x, -y, -z };
			return result;
		}

		static Vector const zero;
		static Vector const xAxis;
		static Vector const yAxis;
		static Vector const zAxis;
	};
#	if !defined COMPILED_BY_VISUAL_CPP
		template <> Vector<float, 3> const Vector<float, 3>::zero;
		template <> Vector<float, 3> const Vector<float, 3>::xAxis;
		template <> Vector<float, 3> const Vector<float, 3>::yAxis;
		template <> Vector<float, 3> const Vector<float, 3>::zAxis;

		template <> Vector<double, 3> const Vector<double, 3>::zero;
		template <> Vector<double, 3> const Vector<double, 3>::xAxis;
		template <> Vector<double, 3> const Vector<double, 3>::yAxis;
		template <> Vector<double, 3> const Vector<double, 3>::zAxis;
#	endif

	// Creates a three-dimensional vector from the three given Cartesian coordinates.
	template <
		typename Scalar
	> Vector<Scalar, 3> const vectorFromXYZ(
		Scalar const & x,
		Scalar const & y,
		Scalar const & z
	) {
		Vector<Scalar, 3> const result = { x, y, z };
		return result;
	}

	// Creates a three-dimensional vector from the two given Cartesian coordinates, interpreting Y as new Z.
	template <
		typename Scalar
	> Vector<Scalar, 3> const vectorFromX0Y(
		Vector<Scalar, 2> const & xy
	) {
		Vector<Scalar, 3> const result = { xy.x, Scalar(0), xy.y };
		return result;
	}

	// Creates a three-dimensional vector from the given four-dimensional vector by abandoning the w coordinate.
	template <
		typename Scalar
	> Vector<Scalar, 3> const vectorFromXYZ(
		Vector<Scalar, 4> const & xyz
	) {
		Vector<Scalar, 3> const result = { xyz.x, xyz.y, xyz.z };
		return result;
	}

	// Creates a three-dimensional vector from the two given Cartesian coordinates and sets the z coordinate to zero.
	template <
		typename Scalar
	> Vector<Scalar, 3> const vectorFromXY0(
		Scalar const & x,
		Scalar const & y
	) {
		Vector<Scalar, 3> const result = { x, y, Scalar(0) };
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> const vectorFromXY0(
		Vector<Scalar, 2> const & xy
	) {
		Vector<Scalar, 3> const result = { xy.x, xy.y, Scalar(0) };
		return result;
	}

	// Creates a two-dimensional vector from the given three-dimensional vector by omitting its z coordinate.
	template <
		typename Scalar
	> Vector<Scalar, 2> const vectorFromXY(
		Vector<Scalar, 3> const & xyz
	) {
		Vector<Scalar, 2> const result = { xyz.x, xyz.y };
		return result;
	}

	// Creates a two-dimensional vector from the given three-dimensional vector by omitting its y coordinate.
	template <
		typename Scalar
	> Vector<Scalar, 2> const vectorFromXZ(
		Vector<Scalar, 3> const & xyz
	) {
		Vector<Scalar, 2> const result = { xyz.x, xyz.z };
		return result;
	}

	// Tests whether the three Cartesian coordinates of the given vector are all finite numbers.
	template <
		typename Scalar
	> bool isFinite(
		Vector<Scalar, 3> const & v
	) {
		return isFinite(v.x) && isFinite(v.y) && isFinite(v.z);
	}

	// Tests the given three-dimensional vectors for equality.
	template <
		typename Scalar
	> bool operator == (
		Vector<Scalar, 3> const &	a,
		Vector<Scalar, 3> const &	b
	) {
		return (a.x == b.x) && (a.y == b.y) && (a.z == b.z);
	}
	template <
		typename Scalar
	> bool operator != (
		Vector<Scalar, 3> const &	a,
		Vector<Scalar, 3> const &	b
	) {
		return !(a == b);
	}

	// Computes the sum of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator + (
		Vector<Scalar, 3> const &	summandA,
		Vector<Scalar, 3> const &	summandB
	) {
		Vector<Scalar, 3> const result = {
			summandA.x + summandB.x,
			summandA.y + summandB.y,
			summandA.z + summandB.z
		};
		return result;
	}

	// Computes the difference of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator - (
		Vector<Scalar, 3> const &	minuend,
		Vector<Scalar, 3> const &	subtrahend
	) {
		Vector<Scalar, 3> const result = {
			minuend.x - subtrahend.x,
			minuend.y - subtrahend.y,
			minuend.z - subtrahend.z
		};
		return result;
	}

	// Computes the product of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator * (
		Vector<Scalar, 3> const &	multiplicand,
		Vector<Scalar, 3> const &	multiplier
	) {
		Vector<Scalar, 3> const result = {
			multiplicand.x * multiplier.x,
			multiplicand.y * multiplier.y,
			multiplicand.z * multiplier.z
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator * (
		Scalar const &				multiplicand,
		Vector<Scalar, 3> const &	multiplier
	) {
		Vector<Scalar, 3> const result = {
			multiplicand * multiplier.x,
			multiplicand * multiplier.y,
			multiplicand * multiplier.z
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator * (
		Vector<Scalar, 3> const &	multiplicand,
		Scalar const &				multiplier
	) {
		Vector<Scalar, 3> const result = {
			multiplicand.x * multiplier,
			multiplicand.y * multiplier,
			multiplicand.z * multiplier
		};
		return result;
	}

	// Computes the quotient of the given vectors by-component.
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator / (
		Vector<Scalar, 3> const &	dividend,
		Vector<Scalar, 3> const &	divisor
	) {
		// Reciprocal multiplication is not always as accurate as division is. For example:
		//		  3.0 / 3.0 != 3.0 * 0.333333333674275
		//				1.0 != 1.000000001022825
		// Therefore, we'll rely on exact arithmetic here. Notice that this does not necessarily sacrifice performance, as the
		//	compiler still optimizes "safe" divisions (e.g. by powers of two) to equivalent reciprocal multiplications.
		Vector<Scalar, 3> const result = {
			dividend.x / divisor.x,
			dividend.y / divisor.y,
			dividend.z / divisor.z
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator / (
		Scalar const &				dividend,
		Vector<Scalar, 3> const &	divisor
	) {
		Vector<Scalar, 3> const result = {
			dividend / divisor.x,
			dividend / divisor.y,
			dividend / divisor.z
		};
		return result;
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator / (
		Vector<Scalar, 3> const &	dividend,
		Scalar const &				divisor
	) {
		Vector<Scalar, 3> const result = {
			dividend.x / divisor,
			dividend.y / divisor,
			dividend.z / divisor
		};
		return result;
	}

	// Computes the dot product of the two given vectors.
	// (accuracy: 2 ULPs)
	template <
		typename Scalar
	> Scalar const dotProductOf(
		Vector<Scalar, 3> const & a,
		Vector<Scalar, 3> const & b
	) {
		return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
	}

	// Computes the right-handed cross product of the two given vectors.
	template <
		typename Scalar
	> Vector<Scalar, 3> const crossProductOf(
		Vector<Scalar, 3> const & a,
		Vector<Scalar, 3> const & b
	) {
		Vector<Scalar, 3> const result = {
			a.y * b.z - a.z * b.y,
			a.z * b.x - a.x * b.z,
			a.x * b.y - a.y * b.x
		};
		return result;
	}

	// Computes the squared length of the given vector. This is useful for certain algorithms which don't require the actual
	//	length but some weak ordered value — e.g. distance sorting, where d1 > d2 also means d1² > d2² and all square roots
	//	can be omitted.
	// • For the IEEE 754 binary32 version, the given vector's absolute must be below or equal to 1.8446744e19.
	// • For the IEEE 754 binary64 version, the given vector's absolute must be below or equal to 1.3407807929942598e154.
	// (Rationale: square root of the greatest finite value.)
	// accuracy: 2 ULPs
	template <
		typename	Scalar,
		Number		dimension
	> Scalar const squaredAbsoluteOf(
		Vector<Scalar, dimension> const & v
	) {
		auto const result = dotProductOf(v, v); // v.x² + v.y² + … equals v • v
		assert("domain error", isFinite(result));
		return result;
	}

	// Determines whether the vector is normalizable.
	// • For the IEEE 754 binary32 version, the given vector's absolute must be in the range of [8.131516e-20; 1.8446744e19].
	// • For the IEEE 754 binary64 version, the given vector's absolute must be in the range of [1.11875110968003096e-154;
	//		1.3407807929942598e154].
	// (Rationale: 0.75 times the square root of the smallest normalized value; square root of the greatest finite value.)
	template <
		Number dimension
	> bool isValidDirection( // IEEE 754 binary32 version
		Vector<float, dimension> const & v
	) {
		return isWithin(8.131516e-20f * 8.131516e-20f, squaredAbsoluteOf(v), 1.8446743e19f * 1.8446743e19f);
	}
	template <
		Number dimension
	> bool isValidDirection( // IEEE 754 binary64 version
		Vector<double, dimension> const & v
	) {
		return isWithin(1.11875110968003096e-154 * 1.11875110968003096e-154, squaredAbsoluteOf(v), 1.3407807929942598e154 * 1.3407807929942598e154);
	}

	// Computes the absolute of the given vector (which happens to be the length).
	// • For the IEEE 754 binary32 version, the given vector's absolute must be in the range of [1.0842022e-19; 1.8446744e19]
	//		or equal to zero.
	// • For the IEEE 754 binary64 version, the given vector's absolute must be in the range of [1.4916681462400413e-154;
	//		1.3407807929942598e154] or equal to zero.
	// (Rationale: square root of the smallest normalized value; square root of the greatest finite value.)
	// accuracy: 1 ULPs
	template <
		typename	Scalar,
		Number		dimension
	> Scalar const absoluteOf( // generic version
		Vector<Scalar, dimension> const & v
	) {
		return squareRootOf(squaredAbsoluteOf(v));
	}
	template <
		Number dimension
	> float absoluteOf( // IEEE 754 binary32 version
		Vector<float, dimension> const & v
	) {
		return squareRootOf(squaredAbsoluteOf(v));
	}
	template <
		Number dimension
	> double absoluteOf( // IEEE 754 binary64 version
		Vector<double, dimension> const & v
	) {
		return squareRootOf(squaredAbsoluteOf(v));
	}

	// Computes a normalized copy of the given vector.
	// • For the IEEE 754 binary32 version, the given vector's absolute must be in the range of [8.131516e-20; 1.8446744e19].
	// • For the IEEE 754 binary64 version, the given vector's absolute must be in the range of [1.11875110968003096e-154;
	//		1.3407807929942598e154].
	// (Rationale: 0.75 times the square root of the smallest normalized value; square root of the greatest finite value.)
	// accuracy: 2 ULPs per component
	template <
		typename	Scalar,
		Number		dimension
	> Vector<Scalar, dimension> const normalized( // generic version
		Vector<Scalar, dimension> const & v
	) {
		return v / absoluteOf(v);
	}
	template <
		Number dimension
	> Vector<float, dimension> const normalized( // IEEE 754 binary32 version
		Vector<float, dimension> const & v
	) {
		assert("domain error", isValidDirection(v));
		return v / absoluteOf(v);
	}
	template <
		Number dimension
	> Vector<double, dimension> const normalized( // IEEE 754 binary64 version
		Vector<double, dimension> const & v
	) {
		assert("domain error", isValidDirection(v));
		return v / absoluteOf(v);
	}

	// Computes a copy of the given vector scaled to the given length. The vector must be finite and non-zero; the desired
	//	length must be finite.
	template <
		typename	Scalar,
		Number		dimension
	> Vector<Scalar, dimension> const scaledToLength(
		Vector<Scalar, dimension> const &	v,
		Scalar const &						desiredLength
	) {
		assert("domain error", isFinite(v));
		assert("domain error", isFinite(desiredLength));
		assert("domain error", isValidDirection(v));
		return v * (desiredLength / absoluteOf(v));
	}

	// Computes the angle between the two given vectors. The vectors must be normalized.
	template <
		typename	Scalar,
		Number		dimension
	> Scalar const angleBetween(
		Vector<Scalar, dimension> const & a,
		Vector<Scalar, dimension> const & b
	) {
		assert("domain error", isWithin(Scalar(0.999999), absoluteOf(a), Scalar(1.0)));
		assert("domain error", isWithin(Scalar(0.999999), absoluteOf(b), Scalar(1.0)));
		return arcusCosineOf(dotProductOf(a, b));
	}

	// Interpolates linearly between the given vectors according to the given factor, where 0 denotes 'a' and 1 denotes 'b'.
	template <
		typename	Scalar,
		Number		dimension
	> Vector<Scalar, dimension> const interpolateLinearly(
		Vector<Scalar, dimension> const &	a,
		Scalar const &						factor,
		Vector<Scalar, dimension> const &	b
	) {
		return (b - a) * factor + a;
	}





	// A four-dimensional vector.
	template <
		typename Scalar
	> struct Vector<Scalar, 4> {
		Scalar x;
		Scalar y;
		Scalar z;
		Scalar w;

		// Computes the negated vector.
		Vector const operator - () const {
			Vector result = { -x, -y, -z, -w };
			return result;
		}

		static Vector const zero;
		static Vector const xAxis;
		static Vector const yAxis;
		static Vector const zAxis;
		static Vector const wAxis;
	};
#	if !defined COMPILED_BY_VISUAL_CPP
		template <> Vector<float, 4> const Vector<float, 4>::zero;
		template <> Vector<float, 4> const Vector<float, 4>::xAxis;
		template <> Vector<float, 4> const Vector<float, 4>::yAxis;
		template <> Vector<float, 4> const Vector<float, 4>::zAxis;
		template <> Vector<float, 4> const Vector<float, 4>::wAxis;

		template <> Vector<double, 4> const Vector<double, 4>::zero;
		template <> Vector<double, 4> const Vector<double, 4>::xAxis;
		template <> Vector<double, 4> const Vector<double, 4>::yAxis;
		template <> Vector<double, 4> const Vector<double, 4>::zAxis;
		template <> Vector<double, 4> const Vector<double, 4>::wAxis;
#	endif

	// Creates a four-dimensional vector from the four given Cartesian coordinates.
	template <
		typename Scalar
	> Vector<Scalar, 4> const vectorFromXYZW(
		Scalar const & x,
		Scalar const & y,
		Scalar const & z,
		Scalar const & w
	) {
		Vector<Scalar, 4> const result = { x, y, z, w };
		return result;
	}

	// Creates a four-dimensional vector from the three given Cartesian coordinates and a w component of zero; i.e. a direction.
	template <
		typename Scalar
	> Vector<Scalar, 4> const vectorFromXYZ0(
		Vector<Scalar, 3> const & xyz
	) {
		Vector<Scalar, 4> const result = { xyz.x, xyz.y, xyz.z, Scalar(0) };
		return result;
	}

	// Creates a four-dimensional vector from the three given Cartesian coordinates and a w component of one; i.e. a point.
	template <
		typename Scalar
	> Vector<Scalar, 4> const vectorFromXYZ1(
		Vector<Scalar, 3> const & xyz
	) {
		Vector<Scalar, 4> const result = { xyz.x, xyz.y, xyz.z, Scalar(1) };
		return result;
	}

	// Computes the dot product of the two given vectors.
	template <
		typename Scalar
	> Scalar const dotProductOf(
		Vector<Scalar, 4> const & a,
		Vector<Scalar, 4> const & b
	) {
		return (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
	}


} // namespace Math