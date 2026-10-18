namespace Math {


	// A rigid motion in Euclidean space (also called direct isometry), which preserves angles, lengths and orientation (e.g.
	//	rotation and translation, but not scaling, shearing or reflection) as they are essential for rigid body kinematics.
	// Limiting mappings to motions and abstracting their representation allows a wide range of optimizations; e.g. a 2D motion
	//	could be expressed as three scalars (x offset, y offset and rotation angle about z axis) instead of a 3×3 matrix of nine
	//	scalars.
	// The exact implementation is highly dependent on the dimensionality of the motion, and is therefore implemented through
	//	template specialization.
	template <
		typename	Scalar,
		Number		dimension
	> struct RigidMotion;


	template <
		typename Scalar
	> struct RigidMotion<Scalar, 2> {
		// The common approach would be a homogeneous 3×3 matrix, which would introduce a lot of redundancy:
		//	• First of all, the 3rd column can be removed because it is always (0, 0, 1).
		//	• Then, the 1st and 2nd row will hold rotation coefficients:
		//			cos(a)	sin(a)
		//			-sin(a)	cos(a)
		//		These can be reduced to two scalars holding cosine and sine.
		//	• Ultimatively, cosine and sine could be replaced by a single scalar holding the rotation angle. This would,
		//		however, mean that cosine and sine would have to be computed just-in-time upon chaining and transforming, which
		//		would be very costly. Instead, space will be traded off for time here.
		Scalar				cosine;
		Scalar				sine;
		Vector<Scalar, 2>	offset;
	};


	namespace RigidMotions {

		// Creates a rotation in two-dimensional Euclidean space of the given angle about the z axis.
		template <
			typename Scalar
		> RigidMotion<Scalar, 2> const rotationAboutZAxis2D(
			Scalar const & angle
		) {
			RigidMotion<Scalar, 2> const result = {
				cosineAndSineOf(angle).cosine,
				cosineAndSineOf(angle).sine,
				Vector<Scalar, 2>::zero
			};
			return result;
		}

		// Creates a translation in two-dimensional Euclidean space of the given offset.
		template <
			typename Scalar
		> RigidMotion<Scalar, 2> const translation(
			Vector<Scalar, 2> const & offset
		) {
			RigidMotion<Scalar, 2> const result = {
				Scalar(1), // == cos(0)
				Scalar(0), // == sin(0)
				offset
			};
			return result;
		}


	} // namespace RigidMotions


	// Combines the given rigid motions — 'a' first, then 'b'.
	template <
		typename Scalar
	> RigidMotion<Scalar, 2> const operator + (
		RigidMotion<Scalar, 2> const & a,
		RigidMotion<Scalar, 2> const & b
	) {
		// Assume both motions being represented by matrices:
		//		cos(a)	sin(a)	0		cos(b)	sin(b)	0
		//		-sin(a)	cos(a)	0	×	-sin(b)	cos(b)	0
		//		offA.x	offA.y	1		offB.x	offB.y	1
		//	The resulting matrix would then be:
		//		cos(a) * cos(b) + sin(a) * -sin(b) + 0 * offB.x		cos(a) * sin(b) + sin(a) * cos(b) + 0 * offB.y		cos(a) * 0 + sin(a) * 0 + 0 * 1
		//		-sin(a) * cos(b) + cos(a) * -sin(b) + 0 * offB.x	-sin(a) * sin(b) + cos(a) * cos(b) + 0 * offB.y		-sin(a) * 0 + cos(a) * 0 + 0 * 1
		//		offA.x * cos(b) + offA.y * -sin(b) + 1 * offB.x		offA.x * sin(b) + offA.y * cos(b) + 1 * offB.y		offA.x * 0 + offA.y * 0 + 1 * 1
		//	simplified:
		//		cos(a) * cos(b) + sin(a) * -sin(b) 				cos(a) * sin(b) + sin(a) * cos(b)				0
		//		-sin(a) * cos(b) + cos(a) * -sin(b)				-sin(a) * sin(b) + cos(a) * cos(b)				0
		//		offA.x * cos(b) + offA.y * -sin(b) + offB.x		offA.x * sin(b) + offA.y * cos(b) + offB.y		1
		//	The values we're interested in can be found at the following positions:
		//		• Cosine of new rotation: 1st row, 1st column.
		//		• Sine of new rotation: 1st row, 2nd column.
		//		• New offset: 3rd row, 1st & 2nd column.
		RigidMotion<Scalar, 2> const result = {
			a.cosine * b.cosine - a.sine * b.sine,
			a.cosine * b.sine + a.sine * b.cosine,
			{
				a.offset.x * b.cosine - a.offset.y * b.sine + b.offset.x,
				a.offset.x * b.sine + a.offset.y * b.cosine + b.offset.y
			}
		};
		return result;
	}

	// Fixes invalid states which might occur due to floating-point deviation. Should be called once in a while after intensive
	//	chaining of transformations.
	template <
		typename Scalar
	> RigidMotion<Scalar, 2> const normalized(
		RigidMotion<Scalar, 2> const & motion
	) {
		// Cosine and sine may have come out of sync.
		auto const angle = polarAngleOf(motion.cosine, motion.sine);
		RigidMotion<Scalar, 2> const result = {
			cosineAndSineOf(angle).cosine,
			cosineAndSineOf(angle).sine,
			motion.offset // there is nothing we can fix about the offset
		};
		return result;
	}

	// Rotates the given vector using the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 2> const transformed(
		Vector<Scalar, 2> const &		vector,
		RigidMotion<Scalar, 2> const &	motion
	) {
		// Assume a matrix was built from the motion:
		//		cos(a)	sin(a)
		//		-sin(a)	cos(a)
		//	and the vector was multiplied by it:
		//		cos(a)	sin(a)	×	x	y
		//		-sin(a)	cos(a)
		//	The resulting vector would then be:
		//		x * cos(a) - y * sin(a)
		//		x * sin(a) + y * cos(a)
		Vector<Scalar, 2> const result = {
			vector.x * motion.cosine - vector.y * motion.sine,
			vector.x * motion.sine	 + vector.y * motion.cosine
		};
		return result;
	}

	// Transforms the given point with the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 2> const transformed(
		Point<Scalar, 2> const &		point,
		RigidMotion<Scalar, 2> const &	motion
	) {
		// Assume a matrix was built from the motion:
		//		cos(a)	sin(a)
		//		-sin(a)	cos(a)
		//		off.x	off.y
		//	and the vector was multiplied by it:
		//		cos(a)	sin(a)
		//		-sin(a)	cos(a)	×	x	y	1
		//		off.x	off.y
		//	The resulting vector would then be:
		//		x * cos(a) - y * sin(a) + 1 * off.x
		//		x * sin(a) + y * cos(a) + 1 * off.y
		Vector<Scalar, 2> const result = {
			point.x * motion.cosine - point.y * motion.sine	  + motion.offset.x,
			point.x * motion.sine	+ point.y * motion.cosine + motion.offset.y
		};
		return result;
	}

	// Computes the x axis of the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 2> const xAxisOf(
		RigidMotion<Scalar, 2> const & motion
	) {
		// Assume a rotation matrix was built from the motion:
		//		cos(a)	sin(a)
		//		-sin(a)	cos(a)
		// The 1st row is the local x axis; the 2nd row is the local y axis.
		Vector<Scalar, 2> const result = { motion.cosine, motion.sine };
		return result;
	}

	// Computes the y axis of the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 2> const yAxisOf(
		RigidMotion<Scalar, 2> const & motion
	) {
		// Assume a rotation matrix was built from the motion:
		//		cos(a)	sin(a)
		//		-sin(a)	cos(a)
		// The 1st row is the local x axis; the 2nd row is the local y axis.
		Vector<Scalar, 2> const result = { -motion.sine, motion.cosine };
		return result;
	}


	template <
		typename Scalar
	> struct RigidMotion<Scalar, 3> {
		Quaternion<Scalar>	rotation;
		Vector<Scalar, 3>	offset;
	};


	namespace RigidMotions {


		// Creates a rotation in three-dimensional Euclidean space by the given angle about the given axis. The axis should be
		//	normalized.
		template <
			typename Scalar
		> RigidMotion<Scalar, 3> const rotationAboutAxis(
			Vector<Scalar, 3> const &	axis,
			Scalar const &				angle
		) {
			RigidMotion<Scalar, 3> const result = {
				quaternionRotationAboutAxis(axis, angle),
				{ Scalar(0), Scalar(0), Scalar(0) }
			};
			return result;
		}
		template <
			typename Scalar
		> RigidMotion<Scalar, 3> const rotationAboutXAxis(
			Scalar const & angle
		) {
			RigidMotion<Scalar, 3> const result = {
				quaternionRotationAboutXAxis(angle),
				{ Scalar(0), Scalar(0), Scalar(0) }
			};
			return result;
		}
		template <
			typename Scalar
		> RigidMotion<Scalar, 3> const rotationAboutYAxis(
			Scalar const & angle
		) {
			RigidMotion<Scalar, 3> const result = {
				quaternionRotationAboutYAxis(angle),
				{ Scalar(0), Scalar(0), Scalar(0) }
			};
			return result;
		}
		template <
			typename Scalar
		> RigidMotion<Scalar, 3> const rotationAboutZAxis(
			Scalar const & angle
		) {
			RigidMotion<Scalar, 3> const result = {
				quaternionRotationAboutZAxis(angle),
				{ Scalar(0), Scalar(0), Scalar(0) }
			};
			return result;
		}

		// Creates a translation in three-dimensional Euclidean space of the given offset.
		template <
			typename Scalar
		> RigidMotion<Scalar, 3> const translation(
			Vector<Scalar, 3> const & offset
		) {
			RigidMotion<Scalar, 3> const result = {
				{ Scalar(1), Scalar(0), Scalar(0), Scalar(0) },
				offset
			};
			return result;
		}


	} // namespace RigidMotions

	template <
		typename Scalar
	> RigidMotion<Scalar, 3> const rigidMotionFrom(
		Quaternion<Scalar> const & rotation
	) {
		RigidMotion<Scalar, 3> const result = {
			rotation,
			{ Scalar(0), Scalar(0), Scalar(0) }
		};
		return result;
	}

	// Combines the given rigid motions — 'a' first, then 'b'.
	template <
		typename Scalar
	> RigidMotion<Scalar, 3> const operator + (
		RigidMotion<Scalar, 3> const & a,
		RigidMotion<Scalar, 3> const & b
	) {
		RigidMotion<Scalar, 3> const result = {
			b.rotation * a.rotation,
			rotated(a.offset, a.rotation) + b.offset
		};
		return result;
	}
	template <
		typename Scalar
	> RigidMotion<Scalar, 3> const operator + (
		Quaternion<Scalar> const &		a,
		RigidMotion<Scalar, 3> const &	b
	) {
		RigidMotion<Scalar, 3> const result = {
			b.rotation * a,
			b.offset
		};
		return result;
	}

	// Equals "RigidMotions::translation(offset) + b". The offset must be a finite vector.
	template <
		typename Scalar
	> RigidMotion<Scalar, 3> const preTranslated(
		Vector<Scalar, 3> const &		offset,
		RigidMotion<Scalar, 3> const &	b
	) {
		assert("invalid translation", isFinite(offset));

		RigidMotion<Scalar, 3> const result = {
			b.rotation,
			rotated(offset, b.rotation) + b.offset
		};
		return result;
	}

	// Fixes invalid states which might occur due to floating-point deviation. Should be called once in a while after intensive
	//	chaining of transformations.
	template <
		typename Scalar
	> RigidMotion<Scalar, 3> const normalized(
		RigidMotion<Scalar, 3> const & motion
	) {
		// If the motion is already infinite or NaN, it cannot be normalized any more.
		assert("degenerated rigid motion", isFinite(motion.rotation));
		assert("degenerated rigid motion", isFinite(motion.offset));

		// The quaternion may have become denormalized.
		RigidMotion<Scalar, 3> const result = {
			normalized(motion.rotation),
			motion.offset
		};

		return result;
	}


	// Rotates the given vector using the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 3> const transformed(
		Vector<Scalar, 3> const &		vector,
		RigidMotion<Scalar, 3> const &	motion
	) {
		return rotated(vector, motion.rotation);
	}

	// Transforms the given point with the given rigid motion.
	template <
		typename Scalar
	> Point<Scalar, 3> const transformed(
		Point<Scalar, 3> const &		point,
		RigidMotion<Scalar, 3> const &	motion
	) {
		return pointFrom(rotated(vectorFrom(point), motion.rotation)) + motion.offset;
	}

	// Computes the x axis of the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 3> const xAxisOf(
		RigidMotion<Scalar, 3> const & motion
	) {
		return xAxisOf(motion.rotation);
	}

	// Computes the y axis of the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 3> const yAxisOf(
		RigidMotion<Scalar, 3> const & motion
	) {
		return yAxisOf(motion.rotation);
	}

	// Computes the z axis of the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 3> const zAxisOf(
		RigidMotion<Scalar, 3> const & motion
	) {
		return zAxisOf(motion.rotation);
	}

	// Computes the new origin of the given rigid motion.
	template <
		typename Scalar
	> Vector<Scalar, 3> const originOf(
		RigidMotion<Scalar, 3> const & motion
	) {
		return motion.offset;
	}


} // namespace Math