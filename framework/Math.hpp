#pragma once
#include "framework.hpp"


namespace Math {


	template <
		typename Type
	> struct Constants;

	template <> struct Constants<float> {
		static float const smallest;
		static float const greatest;
		static float const squareRootOfSmallest;
		static float const squareRootOfGreatest;
		static float const positiveInfinity;
		static float const negativeInfinity;
		static float const NaN;
		static float const pi;
	};

	template <> struct Constants<double> {
		static double const smallest;
		static double const greatest;
		static double const squareRootOfSmallest;
		static double const squareRootOfGreatest;
		static double const positiveInfinity;
		static double const negativeInfinity;
		static double const NaN;
		static double const pi;
	};

	// Tests whether the given value is Not a Number.
	bool isNaN(
		float
	);
	bool isNaN(
		double
	);

	// Tests whether the given value is a number.
	bool isNumber(
		float
	);
	bool isNumber(
		double
	);

	// Tests whether the given value is a finite number. Returns false if the value is positive or negative infinity, or Not a
	//	Number.
	bool isFinite(
		UnsignedInt4B
	);
	bool isFinite(
		SignedInt4B
	);
	bool isFinite(
		float
	);
	bool isFinite(
		double
	);

	// Computes the absolute of the given value.
	float absoluteOf(
		float
	);
	double absoluteOf(
		double
	);
	UnsignedInt1B absoluteOf(
		SignedInt1B
	);
	UnsignedInt2B absoluteOf(
		SignedInt2B
	);
	UnsignedInt4B absoluteOf(
		SignedInt4B
	);
	UnsignedInt8B absoluteOf(
		SignedInt8B
	);

	// Computes the doubled value.
	float doubled(
		float
	);
	double doubled(
		double
	);
	SignedInt4B doubled(
		SignedInt4B
	);
	UnsignedInt4B doubled(
		UnsignedInt4B
	);
	UnsignedInt8B doubled(
		UnsignedInt8B
	);

	// Computes a linear interpolation between the two given scalars according to the given factor, where 0 denotes a and 1
	//	denotes b.
	float interpolateLinearly(
		float a,
		float factor,
		float b
	);
	double interpolateLinearly(
		double a,
		double factor,
		double b
	);

	// Computes the natural logarithm of the given value. The value must be greater than zero.
	float naturalLogarithmOf(
		float
	);
	double naturalLogarithmOf(
		double
	);

	// Computes the base 2 logarithm of the given value. The value must be greater than zero.
	float base2LogarithmOf(
		float
	);
	double base2LogarithmOf(
		double
	);

	// Computes the given base raised to the given power.
	float raisedToPower(
		float base,
		float exponent
	);
	double raisedToPower(
		double base,
		double exponent
	);

	// Computes e raised to the given power.
	float eRaisedToPower(
		float
	);
	double eRaisedToPower(
		double
	);

	// Computes the base raised to the given power. Optimized for integer powers.
	// (complexity: logarithmic in magnitude of exponent)
	float raisedToPower(
		float		currentBase,
		SignedInt	exponent
	);
	double raisedToPower(
		double		currentBase,
		SignedInt	exponent
	);

	// Computes the squared value.
	UnsignedInt2B squared(
		SignedInt1B
	);
	UnsignedInt4B squared(
		UnsignedInt4B
	);
	UnsignedInt8B squared(
		SignedInt4B
	);
	float squared(
		float
	);
	double squared(
		double
	);

	// Computes the square root of the given value. For any negative number (except negative zero), this is NaN.
	float squareRootOf(
		float const & // pass by reference: saves one useless "xorps"
	);
	double squareRootOf(
		double const & // pass by reference: saves one useless "xorpd"
	);


	// Floating-point numbers for angles have various disadvantages:
	//	• Non-uniform accuracy. For binary32, the accuracy at 0° is about one 10^70th of a degree, but at 180° degrees it's
	//	  just a 100,000th. If angles are constantly added up, this will eventually lead to absorption.
	//	• Their range is too wide. Most transcendental functions spend lots of time wrapping angles to a range of [0, 2pi).
	// Therefore, angles are stored as four-byte unsigned integers, where 0 represents 0° and 2³² - 1 represents 360 - 1 ÷ 2³²°.
	//	The advantages are:
	//	• Uniform accuracy (almost the 12 millionth of a degree in any direction).
	//	• Automatic wraparounds upon addition. (The C++ standard guarantees 2's complement wraparound for unsigned integers.)
	//	• Quick detection of the quadrant / octant / etc by checking the most significand bits. (This is where transcendental
	//	  functions spend lots of time for floating-point numbers).
	struct Angle {
		UnsignedInt4B unorm;
	};

	// Creates an angle from the given value, in degrees.
	Angle const angleFromDegrees(
		float
	);
	Angle const angleFromDegrees(
		double
	);

	// Creates an angle from the given value, in radians.
	Angle const angleFromRadians(
		float
	);
	Angle const angleFromRadians(
		double
	);

	Angle const operator + (
		Angle const & a,
		Angle const & b
	);

	// Rounds the given angle to the next integer, in degrees.
	UnsignedInt roundedToDegrees(
		Angle const &
	);

	// Rounds the given angle to radians, represented as a floating-point number.
	double inRadians(
		Angle const &
	);


	// Computes the sine of the given angle.
	float sineOf(
		float
	);
	double sineOf(
		double
	);

	// Computes the cosine of the given angle.
	float cosineOf(
		float
	);
	double cosineOf(
		double
	);

	// Computes the cosine and the sine of the given angle altogether.
	template <
		typename Scalar
	> struct CosineAndSine {
		Scalar cosine;
		Scalar sine;
	};
	CosineAndSine<float> const cosineAndSineOf(
		float
	);
	CosineAndSine<double> const cosineAndSineOf(
		double
	);
	CosineAndSine<float> const cosineAndSineOf(
		Angle // pass by value: 4 % faster
	);

	// Computes the tangent of the given angle.
	float tangentOf(
		float
	);
	double tangentOf(
		double
	);
	float tangentOf(
		Angle
	);

	// Computes an angle to the given sine. The sine must be in the range of [-1; 1].
	float arcusSineOf(
		float
	);
	double arcusSineOf(
		double
	);

	// Computes an angle to the given cosine. The sine must be in the range of [-1; 1].
	float arcusCosineOf(
		float
	);
	double arcusCosineOf(
		double
	);

	// Computes an angle to the given tangent.
	Angle const arcusTangentOf(
		float
	);
	Angle const arcusTangentOf(
		double
	);

	// Computes the polar angle of the two given cartesian coordinates (this can be considered "atan2()" with reversed
	//	parameters). The given parameters must not both be zero.
	Angle const polarAngleOf(
		float x,
		float y
	);
	double polarAngleOf(
		double x,
		double y
	);

	// A pseudorandom number generator very similar to the Mersenne twister. This is, however, a simplified version with a
	//	period of (2^800)-1. See http://de.wikipedia.org/wiki/Mersenne-Twister#TT800 (German).
	class TT800 {
	public:

		// The execution context of this generator. POD, so it can be written to and read from files.
		struct Context {
			UnsignedInt4B state[25];
			UnsignedInt4B index; // 0 <= x < capacityOf(state)
		};

		TT800();

		explicit TT800(
			Context const &
		);

		// Returns the current four-byte pseudorandom number without generating a new number.
		UnsignedInt4B current() const;

		// Generates the next four-byte pseudorandom number.
		UnsignedInt4B next();

	private:
		Context myContext;
	};


} // namespace Math


#include "internal/Math Vector.hpp"


#include "internal/Math Point.hpp"


namespace Math {


	// Creates a three-dimensional vector from the given three-dimensional point.
	template <
		typename Scalar
	> Vector<Scalar, 3> const vectorFrom(
		Point<Scalar, 3> const & xyz
	) {
		Vector<Scalar, 3> const result = { xyz.x, xyz.y, xyz.z };
		return result;
	}

	// Creates a three-dimensional point from the given three-dimensional vector.
	template <
		typename Scalar
	> Point<Scalar, 3> const pointFrom(
		Vector<Scalar, 3> const & xyz
	) {
		Point<Scalar, 3> const result = { xyz.x, xyz.y, xyz.z };
		return result;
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
	);


} // namespace Math


#include "internal/Math Quaternion.hpp"


#include "internal/Math RigidMotion.hpp"


#include "internal/Math Similarity.hpp"


namespace Math {


	// A row-major 4×4 matrix which can be used for affine and projective transformations in three-dimensional Euclidean space.
	//	The typical layout is:
	//		x axis 0
	//		y axis 0
	//		z axis 0
	//		offset 1
	// Such matrices are heavily used in 3D rendering.
	template <
		typename Scalar
	> struct Matrix4x4 {
		Vector<Scalar, 4> rows[4];

		static Matrix4x4 const identity;
	};

	// Computes the product of the two given matrices.
	template <
		typename Scalar
	> Matrix4x4<Scalar> const operator * (
		Matrix4x4<Scalar> const & a,
		Matrix4x4<Scalar> const & b
	) {
		Matrix4x4<Scalar> const result = { {
			{
				a.rows[0].x * b.rows[0].x + a.rows[0].y * b.rows[1].x + a.rows[0].z * b.rows[2].x + a.rows[0].w * b.rows[3].x,
				a.rows[0].x * b.rows[0].y + a.rows[0].y * b.rows[1].y + a.rows[0].z * b.rows[2].y + a.rows[0].w * b.rows[3].y,
				a.rows[0].x * b.rows[0].z + a.rows[0].y * b.rows[1].z + a.rows[0].z * b.rows[2].z + a.rows[0].w * b.rows[3].z,
				a.rows[0].x * b.rows[0].w + a.rows[0].y * b.rows[1].w + a.rows[0].z * b.rows[2].w + a.rows[0].w * b.rows[3].w
			}, {
				a.rows[1].x * b.rows[0].x + a.rows[1].y * b.rows[1].x + a.rows[1].z * b.rows[2].x + a.rows[1].w * b.rows[3].x,
				a.rows[1].x * b.rows[0].y + a.rows[1].y * b.rows[1].y + a.rows[1].z * b.rows[2].y + a.rows[1].w * b.rows[3].y,
				a.rows[1].x * b.rows[0].z + a.rows[1].y * b.rows[1].z + a.rows[1].z * b.rows[2].z + a.rows[1].w * b.rows[3].z,
				a.rows[1].x * b.rows[0].w + a.rows[1].y * b.rows[1].w + a.rows[1].z * b.rows[2].w + a.rows[1].w * b.rows[3].w
			}, {
				a.rows[2].x * b.rows[0].x + a.rows[2].y * b.rows[1].x + a.rows[2].z * b.rows[2].x + a.rows[2].w * b.rows[3].x,
				a.rows[2].x * b.rows[0].y + a.rows[2].y * b.rows[1].y + a.rows[2].z * b.rows[2].y + a.rows[2].w * b.rows[3].y,
				a.rows[2].x * b.rows[0].z + a.rows[2].y * b.rows[1].z + a.rows[2].z * b.rows[2].z + a.rows[2].w * b.rows[3].z,
				a.rows[2].x * b.rows[0].w + a.rows[2].y * b.rows[1].w + a.rows[2].z * b.rows[2].w + a.rows[2].w * b.rows[3].w
			}, {
				a.rows[3].x * b.rows[0].x + a.rows[3].y * b.rows[1].x + a.rows[3].z * b.rows[2].x + a.rows[3].w * b.rows[3].x,
				a.rows[3].x * b.rows[0].y + a.rows[3].y * b.rows[1].y + a.rows[3].z * b.rows[2].y + a.rows[3].w * b.rows[3].y,
				a.rows[3].x * b.rows[0].z + a.rows[3].y * b.rows[1].z + a.rows[3].z * b.rows[2].z + a.rows[3].w * b.rows[3].z,
				a.rows[3].x * b.rows[0].w + a.rows[3].y * b.rows[1].w + a.rows[3].z * b.rows[2].w + a.rows[3].w * b.rows[3].w
			}
		} };
		return result;
	}


	template <
		typename Scalar
	> Matrix4x4<Scalar> const operator + (
		Similarity<Scalar, 3> const &	a,
		Matrix4x4<Scalar> const &		b
	) {
		Matrix4x4<Scalar> const result = { {
			{
				b.rows[0].x * a.columns[0].x + b.rows[0].y * a.columns[0].y + b.rows[0].z * a.columns[0].z,
				b.rows[0].x * a.columns[1].x + b.rows[0].y * a.columns[1].y + b.rows[0].z * a.columns[1].z,
				b.rows[0].x * a.columns[2].x + b.rows[0].y * a.columns[2].y + b.rows[0].z * a.columns[2].z,
				b.rows[0].x * a.columns[3].x + b.rows[0].y * a.columns[3].y + b.rows[0].z * a.columns[3].z + b.rows[0].w
			}, {
				b.rows[1].x * a.columns[0].x + b.rows[1].y * a.columns[0].y + b.rows[1].z * a.columns[0].z,
				b.rows[1].x * a.columns[1].x + b.rows[1].y * a.columns[1].y + b.rows[1].z * a.columns[1].z,
				b.rows[1].x * a.columns[2].x + b.rows[1].y * a.columns[2].y + b.rows[1].z * a.columns[2].z,
				b.rows[1].x * a.columns[3].x + b.rows[1].y * a.columns[3].y + b.rows[1].z * a.columns[3].z + b.rows[1].w
			}, {
				b.rows[2].x * a.columns[0].x + b.rows[2].y * a.columns[0].y + b.rows[2].z * a.columns[0].z,
				b.rows[2].x * a.columns[1].x + b.rows[2].y * a.columns[1].y + b.rows[2].z * a.columns[1].z,
				b.rows[2].x * a.columns[2].x + b.rows[2].y * a.columns[2].y + b.rows[2].z * a.columns[2].z,
				b.rows[2].x * a.columns[3].x + b.rows[2].y * a.columns[3].y + b.rows[2].z * a.columns[3].z + b.rows[2].w
			}, {
				b.rows[3].x * a.columns[0].x + b.rows[3].y * a.columns[0].y + b.rows[3].z * a.columns[0].z,
				b.rows[3].x * a.columns[1].x + b.rows[3].y * a.columns[1].y + b.rows[3].z * a.columns[1].z,
				b.rows[3].x * a.columns[2].x + b.rows[3].y * a.columns[2].y + b.rows[3].z * a.columns[2].z,
				b.rows[3].x * a.columns[3].x + b.rows[3].y * a.columns[3].y + b.rows[3].z * a.columns[3].z + b.rows[3].w
			}
		} };
		return result;
	}

	template <
		typename Scalar
	> Matrix4x4<Scalar> const transposed(
		Matrix4x4<Scalar> const & matrix
	) {
		Matrix4x4<Scalar> const result = { {
			{ matrix.rows[0].x, matrix.rows[1].x, matrix.rows[2].x, matrix.rows[3].x },
			{ matrix.rows[0].y, matrix.rows[1].y, matrix.rows[2].y, matrix.rows[3].y },
			{ matrix.rows[0].z, matrix.rows[1].z, matrix.rows[2].z, matrix.rows[3].z },
			{ matrix.rows[0].w, matrix.rows[1].w, matrix.rows[2].w, matrix.rows[3].w }
		} };
		return result;
	}


	// Transforms the given direction by the given matrix.
	template <
		typename Scalar
	> Vector<Scalar, 3> const transformed(
		Vector<Scalar, 3> const & direction,
		Matrix4x4<Scalar> const & transformation
	) {
		Vector<Scalar, 3> const result = {
			direction.x * transformation.rows[0].x + direction.y * transformation.rows[1].x + direction.z * transformation.rows[2].x,
			direction.x * transformation.rows[0].y + direction.y * transformation.rows[1].y + direction.z * transformation.rows[2].y,
			direction.x * transformation.rows[0].z + direction.y * transformation.rows[1].z + direction.z * transformation.rows[2].z
		};
		return result;
	}

	// Transforms the given point by the given matrix.
	template <
		typename Scalar
	> Point<Scalar, 3> const transformed(
		Point<Scalar, 3> const &	point,
		Matrix4x4<Scalar> const &	transformation
	) {
		Point<Scalar, 3> const result = {
			point.x * transformation.rows[0].x + point.y * transformation.rows[1].x + point.z * transformation.rows[2].x + transformation.rows[3].x,
			point.x * transformation.rows[0].y + point.y * transformation.rows[1].y + point.z * transformation.rows[2].y + transformation.rows[3].y,
			point.x * transformation.rows[0].z + point.y * transformation.rows[1].z + point.z * transformation.rows[2].z + transformation.rows[3].z
		};
		return result;
	}


} // namespace Math



namespace Math {

	template <
		typename	Scalar,
		Number		dimension
	> struct Sphere {
		Point<Scalar, dimension>	center;
		Scalar						radius;

		static Sphere<Scalar, dimension> const zero;
	};

	template <
		typename	Scalar,
		Number		dimension
	> Sphere<Scalar, dimension> const sphereFromCenterAndRadius(
		Point<Scalar, dimension> const &	center,
		Scalar const &						radius
	) {
		assert("invalid sphere", isFinite(center));
		assert("invalid sphere", isFinite(radius) && Scalar(0) <= radius); // TODO: scalar-dependent lower bound

		Sphere<Scalar, dimension> const result = {
			center,
			radius
		};
		return result;
	}

	// Returns a sphere which encloses the two given spheres.
	Sphere<float, 3> const merged(
		Sphere<float, 3> const & a,
		Sphere<float, 3> const & b
	);

	template <
		typename	Scalar,
		Number		dimension
	> bool areColliding(
		Point<Scalar, dimension> const		point,
		Sphere<Scalar, dimension> const &	sphere
	) {
		assert("invalid sphere", isFinite(sphere.radius) && Scalar(0) <= sphere.radius); // TODO: scalar-dependent lower bound

		return distanceBetween(sphere.center, point) < sphere.radius;
	}

	enum FrustumClassification {
		invisible,
		partlyVisible,
		visible
	};

	// An infinite view frustum which is located at the coordinate origin and looks towards the negative Z axis.
	template <
		typename Scalar
	> class Frustum3D {
	public:

		Frustum3D(
			Scalar const & tangentOfHalfFieldOfView,
			Scalar const & widthInArbitraryUnit,
			Scalar const & heightInSameUnit
		) {
			// If seen from above, the vector from the origin to the right screen border lies exactly on the right frustum
			//	plane:
			//
			//		xZoom = widthInArbitraryUnit / (tangentOfHalfFieldOfView * heightInSameUnit)
			//		x = xZoom
			//		y = 0
			//		z = 1
			//
			// Rotating it 90° about the Y axis gives the normal of the plane. Since the rotation is about a world axis, it can
			//	be realized by swapping the X and Z components while negating one of the values:
			//
			//		x = 1
			//		y = 0
			//		z = -xZoom
			//
			// The resulting vector needs to be normalized, where the following steps can be skipped:
			//		• negating the first term (because its square will be positive again);
			//		• dividing the Y component (because it equals zero);
			//		• computing the square of 1.
			auto const xZoom = widthInArbitraryUnit / (tangentOfHalfFieldOfView * heightInSameUnit);
			auto const rightPlanesLength = squareRootOf(squared(xZoom) + Scalar(1));
			myRightPlanesNormal.x = Scalar(1) / rightPlanesLength;
			myRightPlanesNormal.y = Scalar(0);
			myRightPlanesNormal.z = -xZoom / rightPlanesLength;

			// The same goes for the upper border if seen from the right (consider that the Y axis is flipped):
			//
			//		yZoom = 1 / tangentOfHalfFieldOfView
			//		x = 0
			//		y = 1
			//		z = -yZoom
			auto const yZoom = Scalar(-1) / tangentOfHalfFieldOfView;
			auto const upperPlanesLength = squareRootOf(squared(yZoom) + Scalar(1));
			myUpperPlanesNormal.x = Scalar(0);
			myUpperPlanesNormal.y = Scalar(1) / upperPlanesLength;
			myUpperPlanesNormal.z = yZoom / upperPlanesLength;
		}

		FrustumClassification const classify(
			Math::Point<float, 3> const &	sphereInViewSpace_center,
			float const						sphereInViewSpace_radius
		) const {

			// If the sphere is behind the viewer, it is invisible. This should be tested first, because
			//	a) it sorts out 50 % of the scene; and
			//	b) no computation has to be made to determine this case.
			if(-sphereInViewSpace_radius >= sphereInViewSpace_center.z) {
				return FrustumClassification::invisible;
			}

			// Then test for the four frustum planes. Since they are symmetrical, there is no need to compare the point to four
			//	planes – its absolute value can be compared to only two planes.
			auto const sphereInViewSpace_center_x = absoluteOf(sphereInViewSpace_center.x);
			auto const sphereInViewSpace_center_y = absoluteOf(sphereInViewSpace_center.y);
			// This is actually "distanceBetween(sphereInViewSpace_center, planeFromNormalForm(normal, 0))". Visual C++ does not
			//	resolve it completely, and resolving by hand saves quite a lot of instructions.
			// Furthermore, the right plane's normal's Y component is always zero. It can safely be ignored in the dot product.
			// The upper plane's X component is always zero, too. It can also be safely ignored in the dot product.
			auto const distanceFromXPlanes = myRightPlanesNormal.x * sphereInViewSpace_center_x + myRightPlanesNormal.z * sphereInViewSpace_center.z;
			auto const distanceFromYPlanes = myUpperPlanesNormal.y * sphereInViewSpace_center_y + myUpperPlanesNormal.z * sphereInViewSpace_center.z;
			if(sphereInViewSpace_radius <= distanceFromXPlanes || sphereInViewSpace_radius <= distanceFromYPlanes) {
				return FrustumClassification::invisible;
			}

			// Some part of the sphere is in the frustum; test if it is completely inside.
			if(sphereInViewSpace_radius < sphereInViewSpace_center.z
			&& -sphereInViewSpace_radius > distanceFromXPlanes
			&& -sphereInViewSpace_radius > distanceFromYPlanes
			) {
				return FrustumClassification::visible;
			}

			// Only parts of the sphere are visible. This is not a desired case, because it causes hierarchical culling to
			//	perform further tests.
			return FrustumClassification::partlyVisible;
		}

	private:
		// All bounding planes pass through the coordinate origin, so their distance from the origin is zero and they need not
		//	to be saved.
		// The left plane is just the mirrored right plane, so its normal does not need to be saved.
		// The lower plane is just the mirrored upper plane, so its normal does not need to be saved either.
		Vector<Scalar, 3> myRightPlanesNormal;
		Vector<Scalar, 3> myUpperPlanesNormal;
	};

} // namespace Math