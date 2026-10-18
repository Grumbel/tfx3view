namespace Math {


	template <
		typename Scalar
	> struct Quaternion {
		Scalar w;
		Scalar i;
		Scalar j;
		Scalar k;

		static Quaternion const zero;
		static Quaternion const identity;
	};
#	if !defined COMPILED_BY_VISUAL_CPP
		template <> Quaternion<float> const Quaternion<float>::zero;
		template <> Quaternion<float> const Quaternion<float>::identity;

		template <> Quaternion<double> const Quaternion<double>::zero;
		template <> Quaternion<double> const Quaternion<double>::identity;
#	endif

	// Creates a quaternion which represents a rotation of the given angle about the given axis. The axis should be normalized.
	template <
		typename Scalar
	> Quaternion<Scalar> const quaternionRotationAboutAxis(
		Vector<Scalar, 3> const &	axis,
		Scalar const &				angle
	) {
		assert("invalid rotation angle", isFinite(angle));

		auto const sineAndCosine = cosineAndSineOf(angle / Scalar(2));

		Quaternion<Scalar> const result = {
			sineAndCosine.cosine,
			sineAndCosine.sine * axis.x,
			sineAndCosine.sine * axis.y,
			sineAndCosine.sine * axis.z
		};
		return result;
	}

	// Creates a quaternion which represents a rotation of the given angle about the X axis.
	template <
		typename Scalar
	> Quaternion<Scalar> const quaternionRotationAboutXAxis(
		Scalar const & angle
	) {
		assert("invalid rotation angle", isFinite(angle));

		auto const sineAndCosine = cosineAndSineOf(angle / Scalar(2));

		Quaternion<Scalar> const result = {
			sineAndCosine.cosine,
			sineAndCosine.sine,
			Scalar(0),
			Scalar(0)
		};
		return result;
	}

	// Creates a quaternion which represents a rotation of the given angle about the Y axis.
	template <
		typename Scalar
	> Quaternion<Scalar> const quaternionRotationAboutYAxis(
		Scalar const & angle
	) {
		assert("invalid rotation angle", isFinite(angle));

		auto const sineAndCosine = cosineAndSineOf(angle / Scalar(2));

		Quaternion<Scalar> const result = {
			sineAndCosine.cosine,
			Scalar(0),
			sineAndCosine.sine,
			Scalar(0)
		};
		return result;
	}

	// Creates a quaternion which represents a rotation of the given angle about the Z axis.
	template <
		typename Scalar
	> Quaternion<Scalar> const quaternionRotationAboutZAxis(
		Scalar const & angle
	) {
		assert("invalid rotation angle", isFinite(angle));

		auto const sineAndCosine = cosineAndSineOf(angle / Scalar(2));

		Quaternion<Scalar> const result = {
			sineAndCosine.cosine,
			Scalar(0),
			Scalar(0),
			sineAndCosine.sine
		};
		return result;
	}

	// Creates a quaternion which represents the inverse of a rotation of the given angle about the X axis followed by a
	//	rotation of the given angle about the X axis.
	// This is the common rotation in first-person view, e.g. for ego shooters, where the X and Y angle is the polar rotation of
	//	the viewer.
	Quaternion<float> const quaternionFromPolarViewer(
		Angle const & upDown,
		Angle const & leftRight
	);

	template <
		typename Scalar
	> Quaternion<Scalar> const quaternionFromYawPitchRoll(
		Scalar const & roll,
		Scalar const & pitch,
		Scalar const & yaw
	) {
		auto const rollCS	= Math::cosineAndSineOf( roll * 0.5f);
		auto const pitchCS	= Math::cosineAndSineOf(pitch * 0.5f);
		auto const yawCS	= Math::cosineAndSineOf(  yaw * 0.5f);

		Math::Quaternion<float> const result = {
			pitchCS.sine   * yawCS.sine   * rollCS.sine   + pitchCS.cosine * yawCS.cosine * rollCS.cosine,
			pitchCS.cosine * yawCS.sine   * rollCS.sine   + pitchCS.sine   * yawCS.cosine * rollCS.cosine,
			pitchCS.cosine * yawCS.sine   * rollCS.cosine - pitchCS.sine   * yawCS.cosine * rollCS.sine,
			pitchCS.cosine * yawCS.cosine * rollCS.sine	  - pitchCS.sine   * yawCS.sine   * rollCS.cosine
		};

		return result;
	}

	// Tests whether the given quaternion is a finite number.
	template <
		typename Scalar
	> bool isFinite(
		Quaternion<Scalar> const & q
	) {
		return isFinite(q.w) && isFinite(q.i) && isFinite(q.j) && isFinite(q.k);
	}

	// Returns the new X axis of the given rotation in the source coordinate system.
	template <
		typename Scalar
	> Vector<Scalar, 3> const xAxisOf(
		Quaternion<Scalar> const & q
	) {
		Vector<Scalar, 3> const result = {
			squared(q.w) + squared(q.i) - squared(q.j) - squared(q.k),
			doubled(q.i * q.j + q.w * q.k),
			doubled(q.i * q.k - q.j * q.w)
		};
		return result;
	};

	// Returns the new Y axis of the given rotation in the source coordinate system.
	template <
		typename Scalar
	> Vector<Scalar, 3> const yAxisOf(
		Quaternion<Scalar> const & q
	) {
		Vector<Scalar, 3> const result = {
			doubled(q.i * q.j - q.w * q.k),
			squared(q.w) - squared(q.i) + squared(q.j) - squared(q.k),
			doubled(q.j * q.k + q.w * q.i)
		};
		return result;
	};

	// Returns the new Z axis of the given rotation in the source coordinate system.
	template <
		typename Scalar
	> Vector<Scalar, 3> const zAxisOf(
		Quaternion<Scalar> const & q
	) {
		Vector<Scalar, 3> const result = {
			doubled(q.i * q.k + q.w * q.j),
			doubled(q.j * q.k - q.w * q.i),
			squared(q.w) - squared(q.i) - squared(q.j) + squared(q.k)
		};
		return result;
	};

	// Tests the given quaternions for equality.
	template <
		typename Scalar
	> bool operator == (
		Quaternion<Scalar> const & a,
		Quaternion<Scalar> const & b
	) {
		return (a.w == b.w) && (a.i == b.i) && (a.j == b.j) && (a.k == b.k);
	}
	template <
		typename Scalar
	> bool operator != (
		Quaternion<Scalar> const & a,
		Quaternion<Scalar> const & b
	) {
		return (a.w != b.w) || (a.i != b.i) || (a.j != b.j) || (a.k != b.k);
	}

	// Returns the inverse (or the conjugate) of the given quaternion.
	template <
		typename Scalar
	> Quaternion<Scalar> const inverted(
		Quaternion<Scalar> const & quaternion
	) {
		Quaternion<Scalar> const result = {
			-quaternion.w,
			 quaternion.i,
			 quaternion.j,
			 quaternion.k
		};
		return result;
	}

	// Returns the negation of the given quaternion. It will represent the same rotation but with different values, which is
	//	useful for compression (see Crytek's "Spherical Skinning with Dual-Quaternions and QTangents").
	template <
		typename Scalar
	> Quaternion<Scalar> const negated(
		Quaternion<Scalar> const & quaternion
	) {
		Quaternion<Scalar> const result = {
			-quaternion.w,
			-quaternion.i,
			-quaternion.j,
			-quaternion.k
		};
		return result;
	}

	// Returns the sum of the two given quaternions.
	template <
		typename Scalar
	> Quaternion<Scalar> const operator + (
		Quaternion<Scalar> const & a,
		Quaternion<Scalar> const & b
	) {
		Quaternion<Scalar> const result = {
			a.w + b.w,
			a.i + b.i,
			a.j + b.j,
			a.k + b.k
		};
		return result;
	}

	// Returns the product of the two given quaternions.
	template <
		typename Scalar
	> Quaternion<Scalar> const operator * (
		Quaternion<Scalar> const & a,
		Quaternion<Scalar> const & b
	) {
		Quaternion<Scalar> const result = {
			a.w * b.w - a.i * b.i - a.j * b.j - a.k * b.k,
			a.w * b.i + a.i * b.w + a.j * b.k - a.k * b.j,
			a.w * b.j - a.i * b.k + a.j * b.w + a.k * b.i,
			a.w * b.k + a.i * b.j - a.j * b.i + a.k * b.w
		};
		return result;
	}

	// Returns the absolute of the given quaternion.
	template <
		typename Scalar
	> Scalar absoluteOf(
		Quaternion<Scalar> const & q
	) {
		return squareRootOf(squared(q.w) + squared(q.i) + squared(q.j) + squared(q.k));
	}

	// Computes the normalization of the given quaternion. The quaternion must be finite and non-zero.
	template <
		typename Scalar
	> Quaternion<Scalar> const normalized(
		Quaternion<Scalar> const & q
	) {
		assert("domain error", isFinite(q));
		assert("domain error", (Quaternion<Scalar>::zero != q));

		auto const absolute = absoluteOf(q);
		Quaternion<Scalar> const result = {
			q.w / absolute,
			q.i / absolute,
			q.j / absolute,
			q.k / absolute
		};

		return result;
	}

	// Rotates the given vector using the given quaternion.
	template <
		typename Scalar
	> Vector<Scalar, 3> const rotated(
		Vector<Scalar, 3> const &	vector,
		Quaternion<Scalar> const &	rotation
	) {
		assert("invalid rotation angle", isFinite(rotation));
		assert("degenerated quaternion", (Quaternion<Scalar>::zero != rotation));

		// See Eric Brown, Physics For Games — "Quaternion Tricks".

		auto const x1 = rotation.j * vector.z - rotation.k * vector.y;
		auto const y1 = rotation.k * vector.x - rotation.i * vector.z;
		auto const z1 = rotation.i * vector.y - rotation.j * vector.x;

		auto const x2 = rotation.w * x1 + rotation.j * z1 - rotation.k * y1;
		auto const y2 = rotation.w * y1 + rotation.k * x1 - rotation.i * z1;
		auto const z2 = rotation.w * z1 + rotation.i * y1 - rotation.j * x1;

		Vector<Scalar, 3> const result = {
			vector.x + doubled(x2),
			vector.y + doubled(y2),
			vector.z + doubled(z2)
		};

		return result;
	}

	// Rotates the given point using the given quaternion.
	template <
		typename Scalar
	> Point<Scalar, 3> const rotated(
		Point<Scalar, 3> const &	point,
		Quaternion<Scalar> const &	rotation
	) {
		return Math::pointFrom(rotated(Math::vectorFrom(point), rotation));
	}

} // namespace Math