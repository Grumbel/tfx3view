namespace Math {


	// A similarity transformation in Euclidean space, which preserves angles and length ratios (e.g. translation, rotation,
	//	reflection and scaling, but not shearing).
	// The exact implementation is highly dependent on the dimensionality of the similarity, and is therefore implemented
	//	through template specialization.
	template <
		typename	Scalar,
		Number		dimension
	> struct Similarity;


	template <
		typename	Scalar
	> struct Similarity<Scalar, 3> {
		Vector<Scalar, 3> columns[4]; // x axis; y axis; z axis; offset

		static Similarity const identity;
	};
#	if !defined COMPILED_BY_VISUAL_CPP
		template <> Similarity<float, 3> const Similarity<float, 3>::identity;
		template <> Similarity<double, 3> const Similarity<double, 3>::identity;
#	endif

	// Creates a similarity which presents a rotation about the given unit quaternion.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const similarityFrom(
		Quaternion<Scalar> const & q
	) {
		// See http://en.wikipedia.org/wiki/Quaternions_and_spatial_rotation#Conversion_to_and_from_the_matrix_representation.
		Similarity<Scalar, 3> const result = { {
			{
				squared(q.w) + squared(q.i) - squared(q.j) - squared(q.k),
				doubled(q.i * q.j + q.w * q.k),
				doubled(q.i * q.k - q.j * q.w)
			}, {
				doubled(q.i * q.j - q.w * q.k),
				squared(q.w) - squared(q.i) + squared(q.j) - squared(q.k),
				doubled(q.j * q.k + q.w * q.i)
			}, {
				doubled(q.i * q.k + q.w * q.j),
				doubled(q.j * q.k - q.w * q.i),
				squared(q.w) - squared(q.i) - squared(q.j) + squared(q.k)
			},
			{ Scalar(0), Scalar(0), Scalar(0) }
		} };

		return result;
	}

	// Creates a similarity which presents a rotation about the given unit quaternion.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const similarityFrom(
		RigidMotion<Scalar, 3> const & m
	) {
		// See http://en.wikipedia.org/wiki/Quaternions_and_spatial_rotation#Conversion_to_and_from_the_matrix_representation.
		Similarity<Scalar, 3> const result = { {
			{
				squared(m.rotation.w) + squared(m.rotation.i) - squared(m.rotation.j) - squared(m.rotation.k),
				doubled(m.rotation.i * m.rotation.j + m.rotation.w * m.rotation.k),
				doubled(m.rotation.i * m.rotation.k - m.rotation.j * m.rotation.w)
			}, {
				doubled(m.rotation.i * m.rotation.j - m.rotation.w * m.rotation.k),
				squared(m.rotation.w) - squared(m.rotation.i) + squared(m.rotation.j) - squared(m.rotation.k),
				doubled(m.rotation.j * m.rotation.k + m.rotation.w * m.rotation.i)
			}, {
				doubled(m.rotation.i * m.rotation.k + m.rotation.w * m.rotation.j),
				doubled(m.rotation.j * m.rotation.k - m.rotation.w * m.rotation.i),
				squared(m.rotation.w) - squared(m.rotation.i) - squared(m.rotation.j) + squared(m.rotation.k)
			},
			m.offset
		} };
		return result;
	}


	namespace Similarities {


		// Creates a similarity which transformation to the given three-dimensional coordinate system.
		template <
			typename Scalar
		> Similarity<Scalar, 3> const coordinateSystem(
			Vector<Scalar, 3> const & xAxis,
			Vector<Scalar, 3> const & yAxis,
			Vector<Scalar, 3> const & zAxis,
			Vector<Scalar, 3> const & offset
		) {
			Similarity<Scalar, 3> const result = { {
				xAxis,
				yAxis,
				zAxis,
				offset
			} };
			return result;
		}

		// Creates uniform scaling by the given scale factor (http://en.wikipedia.org/wiki/Scaling_(geometry)). The scale factor
		//	must be a finite number.
		template <
			typename Scalar
		> Similarity<Scalar, 3> const scaling(
			Scalar const & scaleFactor
		) {
			assert("invalid scaling", isFinite(scaleFactor));

			// Identity matrix, multiplied by the scale factor:
			Similarity<Scalar, 3> const result = { {
				{ scaleFactor, Scalar(0), Scalar(0) }, // f 0 0
				{ Scalar(0), scaleFactor, Scalar(0) }, // 0 f 0
				{ Scalar(0), Scalar(0), scaleFactor }, // 0 0 f
				{ Scalar(0), Scalar(0), Scalar(0)   }  // 0 0 0
			} };

			return result;
		}
		template <
			typename Scalar
		> Similarity<Scalar, 3> const scaling(
			Vector<Scalar, 3> const & scaleFactors
		) {
			assert("invalid scaling", isFinite(scaleFactors));

			// Identity matrix, multiplied by the scale factors:
			Similarity<Scalar, 3> const result = { {
				{ scaleFactors.x, Scalar(0), Scalar(0) }, // f.x  0   0
				{ Scalar(0), scaleFactors.y, Scalar(0) }, //  0  f.y  0
				{ Scalar(0), Scalar(0), scaleFactors.z }, //  0   0  f.z
				{ Scalar(0), Scalar(0), Scalar(0)	   }  //  0   0   0
			} };

			return result;
		}

		// Creates a translation by the given offset. The offset must be a finite vector.
		template <
			typename Scalar
		> Similarity<Scalar, 3> const translation(
			Vector<Scalar, 3> const & offset
		) {
			assert("invalid translation", isFinite(offset));

			Similarity<Scalar, 3> const result = { {
				{ Scalar(1), Scalar(0), Scalar(0) }, // 1 0 0
				{ Scalar(0), Scalar(1), Scalar(0) }, // 0 1 0
				{ Scalar(0), Scalar(0), Scalar(1) }, // 0 0 1
				offset								 // x y z
			} };

			return result;
		}

		// Creates a right-handed rotation about the given axis by the given angle. The angle must be a number in the range of
		//	[-2³², 2³²] for reasons of floating-point accuracy.
		template <
			typename Scalar
		> Similarity<Scalar, 3> const rotationAbout(
			Vector<Scalar, 3> const &	axis,
			Scalar const &				angle
		) {
			assert("invalid rotation angle", isFinite(angle) && isWithin(Scalar(-4294967296), angle, Scalar(4294967296)));

			auto const cosineAndSine = cosineAndSineOf(angle);
			auto const t = Scalar(1) - cosineAndSine.cosine;

			auto const tx = t * axis.x;
			auto const ty = t * axis.y;
			auto const tz = t * axis.z;

			auto const xy = tx * axis.y;
			auto const xz = tx * axis.z;
			auto const yz = ty * axis.z;

			auto const xs = axis.x * cosineAndSine.sine;
			auto const ys = axis.y * cosineAndSine.sine;
			auto const zs = axis.z * cosineAndSine.sine;

			Similarity<Scalar, 3> const result = { {
				{
					tx * axis.x + cosineAndSine.cosine,
					xy + zs,
					xz - ys
				}, {
					xy - zs,
					ty * axis.y + cosineAndSine.cosine,
					yz + xs
				}, {
					xz + ys,
					yz - xs,
					tz * axis.z + cosineAndSine.cosine
				},
				{ Scalar(0), Scalar(0), Scalar(0) }
			} };

			return result;
		}

		// Creates a right-handed rotation about the X axis by the given angle. The angle must be a number in the range of
		//	[-2³², 2³²] for reasons of floating-point accuracy.
		template <
			typename Scalar
		> Similarity<Scalar, 3> const rotationAboutXAxis(
			Scalar const & angle
		) {
			assert("invalid rotation angle", isFinite(angle) && isWithin(Scalar(-4294967296), angle, Scalar(4294967296)));

			// See http://en.wikipedia.org/wiki/Rotation_matrix.
			auto const cosineAndSine = cosineAndSineOf(angle);
			Similarity<Scalar, 3> const result = { {
				{ Scalar(1), Scalar(0),				Scalar(0)			 }, // 1   0   0
				{ Scalar(0), cosineAndSine.cosine,	cosineAndSine.sine	 },	// 0  cos sin
				{ Scalar(0), -cosineAndSine.sine,	cosineAndSine.cosine },	// 0 -sin cos
				{ Scalar(0), Scalar(0),				Scalar(0)			 }  // 0   0   0
			} };

			return result;
		}

		// Creates a right-handed rotation about the Y axis by the given angle. The angle must be a number in the range of
		//	[-2³², 2³²] for reasons of floating-point accuracy.
		template <
			typename Scalar
		> Similarity<Scalar, 3> const rotationAboutYAxis(
			Scalar const & angle
		) {
			assert("invalid rotation angle", isFinite(angle) && isWithin(Scalar(-4294967296), angle, Scalar(4294967296)));

			// See http://en.wikipedia.org/wiki/Rotation_matrix.
			auto const cosineAndSine = cosineAndSineOf(angle);
			Similarity<Scalar, 3> const result = { {
				{ cosineAndSine.cosine,	Scalar(0), -cosineAndSine.sine	}, // cos 0 -sin
				{ Scalar(0),			Scalar(1), Scalar(0)			}, //  0  1  0
				{ cosineAndSine.sine,	Scalar(0), cosineAndSine.cosine	}, // sin 0 cos
				{ Scalar(0),			Scalar(0), Scalar(0)			}  //  0  0  0
			} };

			return result;
		}

		// Creates a right-handed rotation about the Z axis by the given angle. The angle must be a number in the range of
		//	[-2³², 2³²] for reasons of floating-point accuracy.
		template <
			typename Scalar
		> Similarity<Scalar, 3> const rotationAboutZAxis(
			Scalar const & angle
		) {
			assert("invalid rotation angle", isFinite(angle) && isWithin(Scalar(-4294967296), angle, Scalar(4294967296)));

			// See http://en.wikipedia.org/wiki/Rotation_matrix.
			auto const cosineAndSine = cosineAndSineOf(angle);
			Similarity<Scalar, 3> const result = { {
				{ cosineAndSine.cosine,	cosineAndSine.sine,		Scalar(0) }, // cos sin  0
				{ -cosineAndSine.sine,	cosineAndSine.cosine,	Scalar(0) }, //-sin cos  0
				{ Scalar(0),			Scalar(0),				Scalar(1) }, //  0   0   1
				{ Scalar(0),			Scalar(0),				Scalar(0) }  //  0   0   0
			} };

			return result;
		}

		// Creates a similarity which represents the inverse of a rotation of the given angle about the X axis followed by a
		//	rotation of the given angle about the X axis.
		// This is the common rotation in first-person view, e.g. for ego shooters, where the X and Y angle is the polar
		//	rotation of the viewer.
		Similarity<float, 3> const rotationOfPolarViewer(
			Angle const & x,
			Angle const & y
		);

		template <
			typename Scalar
		> Similarity<Scalar, 3> const rollPitchYaw(
			Scalar const & rollAngle,
			Scalar const & pitchAngle,
			Scalar const & yawAngle
		) {
			//		cos(r) -sin(r) 0		1	 0		 0			cos(p) 0 sin(p)
			//		sin(r) cos(r)  0	×	0  cos(y) -sin(y)	×	   0   1   0
			//		  0		 0	   1		0  sin(y) cos(y)	   -sin(p) 0 cos(p)
			// equals
			//		cos(r)	-sin(r) × cos(y)   -sin(r) × -sin(y)		cos(p) 0 sin(p)
			//		sin(r)	 cos(r) × cos(y)	cos(r) × -sin(y)	×	   0   1   0
			//		  0				  sin(y)			  cos(y)	   -sin(p) 0 cos(p)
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

			Similarity<Scalar, 3> const result = { {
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
				{ Scalar(0), Scalar(0), Scalar(0) }
			} };

			return result;
		}
		Similarity<float, 3> const rollPitchYaw(
			Angle const rollAngle,
			Angle const pitchAngle,
			Angle const yawAngle
		);

	} // namespace Similarities


	// Combines the given similarities — 'a' first, then 'b'.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const operator + (
		Similarity<Scalar, 3> const & a,
		Similarity<Scalar, 3> const & b
	) {
		// 'a' and 'b' are flipped: multiplying matrices performs transformations right-to-left, but similarity transformations
		//	are performed in left-to-right order because of them being matrices being an implementation detail.
		Similarity<Scalar, 3> const result = { {
			{
				b.columns[0].x * a.columns[0].x + b.columns[1].x * a.columns[0].y + b.columns[2].x * a.columns[0].z,
				b.columns[0].y * a.columns[0].x + b.columns[1].y * a.columns[0].y + b.columns[2].y * a.columns[0].z,
				b.columns[0].z * a.columns[0].x + b.columns[1].z * a.columns[0].y + b.columns[2].z * a.columns[0].z
			}, {
				b.columns[0].x * a.columns[1].x + b.columns[1].x * a.columns[1].y + b.columns[2].x * a.columns[1].z,
				b.columns[0].y * a.columns[1].x + b.columns[1].y * a.columns[1].y + b.columns[2].y * a.columns[1].z,
				b.columns[0].z * a.columns[1].x + b.columns[1].z * a.columns[1].y + b.columns[2].z * a.columns[1].z
			}, {
				b.columns[0].x * a.columns[2].x + b.columns[1].x * a.columns[2].y + b.columns[2].x * a.columns[2].z,
				b.columns[0].y * a.columns[2].x + b.columns[1].y * a.columns[2].y + b.columns[2].y * a.columns[2].z,
				b.columns[0].z * a.columns[2].x + b.columns[1].z * a.columns[2].y + b.columns[2].z * a.columns[2].z
			}, { // parantheses for less data dependencies
				(b.columns[0].x * a.columns[3].x + b.columns[1].x * a.columns[3].y) + (b.columns[2].x * a.columns[3].z + b.columns[3].x),
				(b.columns[0].y * a.columns[3].x + b.columns[1].y * a.columns[3].y) + (b.columns[2].y * a.columns[3].z + b.columns[3].y),
				(b.columns[0].z * a.columns[3].x + b.columns[1].z * a.columns[3].y) + (b.columns[2].z * a.columns[3].z + b.columns[3].z)
			}
		} };
		return result;
	}

	// Combines the given similarity with the given rigid motion — 'a' first, then 'b'.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const operator + (
		Similarity<Scalar, 3> const &	a,
		RigidMotion<Scalar, 3> const &	b
	) {
		// See http://en.wikipedia.org/wiki/Quaternions_and_spatial_rotation#Conversion_to_and_from_the_matrix_representation.
		Math::Vector<float, 3> const bColumns[3] = {
			{
				squared(b.rotation.w) + squared(b.rotation.i) - squared(b.rotation.j) - squared(b.rotation.k),
				doubled(b.rotation.i * b.rotation.j + b.rotation.w * b.rotation.k),
				doubled(b.rotation.i * b.rotation.k - b.rotation.j * b.rotation.w)
			}, {
				doubled(b.rotation.i * b.rotation.j - b.rotation.w * b.rotation.k),
				squared(b.rotation.w) - squared(b.rotation.i) + squared(b.rotation.j) - squared(b.rotation.k),
				doubled(b.rotation.j * b.rotation.k + b.rotation.w * b.rotation.i)
			}, {
				doubled(b.rotation.i * b.rotation.k + b.rotation.w * b.rotation.j),
				doubled(b.rotation.j * b.rotation.k - b.rotation.w * b.rotation.i),
				squared(b.rotation.w) - squared(b.rotation.i) - squared(b.rotation.j) + squared(b.rotation.k)
			}
		};

		// 'a' and 'b' are flipped: multiplying matrices performs transformations right-to-left, but similarity transformations
		//	are performed in left-to-right order because of them being matrices being an implementation detail.
		Similarity<Scalar, 3> const result = { {
			{
				bColumns[0].x * a.columns[0].x + bColumns[1].x * a.columns[0].y + bColumns[2].x * a.columns[0].z,
				bColumns[0].y * a.columns[0].x + bColumns[1].y * a.columns[0].y + bColumns[2].y * a.columns[0].z,
				bColumns[0].z * a.columns[0].x + bColumns[1].z * a.columns[0].y + bColumns[2].z * a.columns[0].z
			}, {
				bColumns[0].x * a.columns[1].x + bColumns[1].x * a.columns[1].y + bColumns[2].x * a.columns[1].z,
				bColumns[0].y * a.columns[1].x + bColumns[1].y * a.columns[1].y + bColumns[2].y * a.columns[1].z,
				bColumns[0].z * a.columns[1].x + bColumns[1].z * a.columns[1].y + bColumns[2].z * a.columns[1].z
			}, {
				bColumns[0].x * a.columns[2].x + bColumns[1].x * a.columns[2].y + bColumns[2].x * a.columns[2].z,
				bColumns[0].y * a.columns[2].x + bColumns[1].y * a.columns[2].y + bColumns[2].y * a.columns[2].z,
				bColumns[0].z * a.columns[2].x + bColumns[1].z * a.columns[2].y + bColumns[2].z * a.columns[2].z
			}, { // parantheses for less data dependencies
				(bColumns[0].x * a.columns[3].x + bColumns[1].x * a.columns[3].y) + (bColumns[2].x * a.columns[3].z + b.offset.x),
				(bColumns[0].y * a.columns[3].x + bColumns[1].y * a.columns[3].y) + (bColumns[2].y * a.columns[3].z + b.offset.y),
				(bColumns[0].z * a.columns[3].x + bColumns[1].z * a.columns[3].y) + (bColumns[2].z * a.columns[3].z + b.offset.z)
			}
		} };
		return result;
	}

	// Equals "a + scaling(b)". The scale factor must be a finite number.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const scaled(
		Similarity<Scalar, 3> const &	a,
		Scalar const &					scaleFactor
	) {
		assert("invalid scaling", isFinite(scaleFactor));

		//	a0x a0y a0z 0		s 0 0 0
		//	a1x	a1y	a1z 0		0 s 0 0
		//	a2x	a2y	a2z 0	×	0 0 s 0
		//	a3x	a3y	a3z 1		0 0 0 1
		// equals
		//	a0x s + a0y 0 + a0z 0 + 0 0		a0x 0 + a0y s + a0z 0 + 0 0		a0x 0 + a0y 0 + a0z s + 0 0		-/-
		//	a1x s + a1y 0 + a1z 0 + 0 0		a1x 0 + a1y s + a1z 0 + 0 0		a1x 0 + a1y 0 + a1z s + 0 0		-/-
		//	a2x s + a2y 0 + a2z 0 + 0 0		a2x 0 + a2y s + a2z 0 + 0 0		a2x 0 + a2y 0 + a2z s + 0 0		-/-
		//	a3x s + a3y 0 + a3z 0 + 1 0		a3x 0 + a3y s + a3z 0 + 1 0		a3x 0 + a3y 0 + a3z s + 1 0		-/-
		// equals
		//	a0x s	a0y s	a0z s	-/-
		//	a1x s	a1y s	a1z s	-/-
		//	a2x s	a2y s	a2z s	-/-
		//	a3x s	a3y s	a3z s	-/-
		Similarity<Scalar, 3> const result = { {
			a.columns[0] * scaleFactor,
			a.columns[1] * scaleFactor,
			a.columns[2] * scaleFactor,
			a.columns[3] * scaleFactor
		} };

		return result;
	}

	// Equals "b + translation(offset)". The offset must be a finite vector.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const translated(
		Similarity<Scalar, 3> const &	a,
		Vector<Scalar, 3> const &		offset
	) {
		assert("invalid translation", isFinite(offset));

		Similarity<Scalar, 3> const result = { {
			a.columns[0],
			a.columns[1],
			a.columns[2],
			a.columns[3] + offset
		} };

		return result;
	}

	// Equals "translation(offset) + b". The offset must be a finite vector.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const preTranslated(
		Vector<Scalar, 3> const &		offset,
		Similarity<Scalar, 3> const &	b
	) {
		assert("invalid translation", isFinite(offset));

		//	1 0 0 0		b0x b0y b0z 0
		//	0 1 0 0		b1x b1y b1z 0
		//	0 0 1 0	 ×	b2x b2y b2z 0
		//	x y z 1		b3x b3y b3z 1
		// equals
		//	1 b0x + 0 b1x + 0 b2x + 0 b3x	1 b0y + 0 b1y + 0 b2y + 0 b3y	1 b0z + 0 b1z + 0 b2z + 0 b3z	-/-
		//	0 b0x + 1 b1x + 0 b2x + 0 b3x	0 b0y + 1 b1y + 0 b2y + 0 b3y	0 b0z + 1 b1z + 0 b2z + 0 b3z	-/-
		//	0 b0x + 0 b1x + 1 b2x + 0 b3x	0 b0y + 0 b1y + 1 b2y + 0 b3y	0 b0z + 0 b1z + 1 b2z + 0 b3z	-/-
		//	x b0x + y b1x + z b2x + 1 b3x	x b0y + y b1y + z b2y + 1 b3y	x b0z + y b1z + z b2z + 1 b3z	-/-
		// equals
		//	b0x								b0y								b0z
		//	b1x								b1y								b1z
		//	b2x								b2y								b2z
		//	x b0x + y b1x + z b2x + b3x		x b0y + y b1y + z b2y + b3y		x b0z + y b1z + z b2z + b3z
		Similarity<Scalar, 3> const result = { {
			b.columns[0],
			b.columns[1],
			b.columns[2],
			{
				offset.x * b.columns[0].x + offset.y * b.columns[1].x + offset.z * b.columns[2].x + b.columns[3].x,
				offset.x * b.columns[0].y + offset.y * b.columns[1].y + offset.z * b.columns[2].y + b.columns[3].y,
				offset.x * b.columns[0].z + offset.y * b.columns[1].z + offset.z * b.columns[2].z + b.columns[3].z
			}
		} };

		return result;
	}

	// Computes the inverse of the given similarity; i.e. inverse scaling, inverse rotation, and inverse translation.
	template <
		typename Scalar
	> Similarity<Scalar, 3> const inverted(
		Similarity<Scalar, 3> const & s
	) {
		Similarity<Scalar, 3> result;

		auto const squaredXLength = squaredAbsoluteOf(s.columns[0]);
		auto const squaredYLength = squaredAbsoluteOf(s.columns[1]);
		auto const squaredZLength = squaredAbsoluteOf(s.columns[2]);

		// Columns 0–2: rotation and scaling.
		//	• Rotation can be inverted by transposing the 3×3 matrix.
		//	• Scaling can be inverted by dividing each column by its squared length. (Dividing by length only, on the other
		//	  hand, would be normalization.)
		result.columns[0].x = s.columns[0].x / squaredXLength;
		result.columns[0].y = s.columns[1].x / squaredYLength;
		result.columns[0].z = s.columns[2].x / squaredZLength;

		result.columns[1].x = s.columns[0].y / squaredXLength;
		result.columns[1].y = s.columns[1].y / squaredYLength;
		result.columns[1].z = s.columns[2].y / squaredZLength;

		result.columns[2].x = s.columns[0].z / squaredXLength;
		result.columns[2].y = s.columns[1].z / squaredYLength;
		result.columns[2].z = s.columns[2].z / squaredZLength;

		// Column 3: translation.
		result.columns[3].x = -(s.columns[3].x * result.columns[0].x + s.columns[3].y * result.columns[1].x + s.columns[3].z * result.columns[2].x);
		result.columns[3].y = -(s.columns[3].x * result.columns[0].y + s.columns[3].y * result.columns[1].y + s.columns[3].z * result.columns[2].y);
		result.columns[3].z = -(s.columns[3].x * result.columns[0].z + s.columns[3].y * result.columns[1].z + s.columns[3].z * result.columns[2].z);

		return result;
	}

	// Rotates, scales and mirrors the given vector using the given similarity transformation.
	template <
		typename Scalar
	> Vector<Scalar, 3> const transformed(
		Vector<Scalar, 3> const &		d,
		Similarity<Scalar, 3> const &	s
	) {
		Vector<Scalar, 3> const result = {
			s.columns[0].x * d.x + s.columns[1].x * d.y + s.columns[2].x * d.z,
			s.columns[0].y * d.x + s.columns[1].y * d.y + s.columns[2].y * d.z,
			s.columns[0].z * d.x + s.columns[1].z * d.y + s.columns[2].z * d.z
		};
		return result;
	}

	// Transforms the given point using the given similarity transformation.
	template <
		typename Scalar
	> Point<Scalar, 3> const transformed(
		Point<Scalar, 3> const &		p,
		Similarity<Scalar, 3> const &	s
	) {
		Point<Scalar, 3> const result = { // parantheses for less data dependencies
			(s.columns[0].x * p.x + s.columns[1].x * p.y) + (s.columns[2].x * p.z + s.columns[3].x),
			(s.columns[0].y * p.x + s.columns[1].y * p.y) + (s.columns[2].y * p.z + s.columns[3].y),
			(s.columns[0].z * p.x + s.columns[1].z * p.y) + (s.columns[2].z * p.z + s.columns[3].z)
		};
		return result;
	}

	// Returns the local X axis of the given similarity transformation.
	template <
		typename Scalar
	> Vector<Scalar, 3> const & xAxisOf(
		Similarity<Scalar, 3> const & transformation
	) {
		return transformation.columns[0];
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> & xAxisOf(
		Similarity<Scalar, 3> & transformation
	) {
		return transformation.columns[0];
	}

	// Returns the local Y axis of the given similarity transformation.
	template <
		typename Scalar
	> Vector<Scalar, 3> const & yAxisOf(
		Similarity<Scalar, 3> const & transformation
	) {
		return transformation.columns[1];
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> & yAxisOf(
		Similarity<Scalar, 3> & transformation
	) {
		return transformation.columns[1];
	}

	// Returns the local Z axis of the given similarity transformation.
	template <
		typename Scalar
	> Vector<Scalar, 3> const & zAxisOf(
		Similarity<Scalar, 3> const & transformation
	) {
		return transformation.columns[2];
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> & zAxisOf(
		Similarity<Scalar, 3> & transformation
	) {
		return transformation.columns[2];
	}

	// Returns the position of the given similarity transformation's origin.
	template <
		typename Scalar
	> Vector<Scalar, 3> const & originOf(
		Similarity<Scalar, 3> const & transformation
	) {
		return transformation.columns[3];
	}
	template <
		typename Scalar
	> Vector<Scalar, 3> & originOf(
		Similarity<Scalar, 3> & transformation
	) {
		return transformation.columns[3];
	}


} // namespace Math