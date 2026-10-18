namespace Math {


	// A point in n-dimensional Euclidean space, expressed in Cartesian coordinates.
	// Actually implemented via template specialization because the components have to be named individually.
	template <
		typename	Scalar,
		Number		dimension
	> struct Point;




	// A point in two-dimensional space.
	template <
		typename Scalar
	> struct Point<Scalar, 2> {
		Scalar x;
		Scalar y;

		static Point const zero;
		static Point const xAxis;
		static Point const yAxis;
	};
#	if !defined COMPILED_BY_VISUAL_CPP
		template <> Point<float, 2> const Point<float, 2>::zero;
		template <> Point<float, 2> const Point<float, 2>::xAxis;
		template <> Point<float, 2> const Point<float, 2>::yAxis;

		template <> Point<double, 2> const Point<double, 2>::zero;
		template <> Point<double, 2> const Point<double, 2>::xAxis;
		template <> Point<double, 2> const Point<double, 2>::yAxis;
#	endif

	// Creates a two-dimensional point from the two given Cartesian coordinates.
	template <
		typename Scalar
	> Point<Scalar, 2> const pointFromXY(
		Scalar const & x,
		Scalar const & y
	) {
		Point<Scalar, 2> const result = { x, y };
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 2> const pointFromXY(
		Point<Scalar, 3> const & xyz
	) {
		Point<Scalar, 2> const result = { xyz.x, xyz.y };
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 2> const pointFromXZ(
		Point<Scalar, 3> const & xyz
	) {
		Point<Scalar, 2> const result = { xyz.x, xyz.z };
		return result;
	}

	// Tests whether the two Cartesian coordinates of the given point are all finite numbers.
	template <
		typename Scalar
	> bool isFinite(
		Point<Scalar, 2> const & v
	) {
		return isFinite(v.x) && isFinite(v.y);
	}

	// Tests the given two-dimensional points for equality.
	template <
		typename Scalar
	> bool operator == (
		Point<Scalar, 2> const &	a,
		Point<Scalar, 2> const &	b
	) {
		return (a.x == b.x) && (a.y == b.y);
	}
	template <
		typename Scalar
	> bool operator != (
		Point<Scalar, 2> const &	a,
		Point<Scalar, 2> const &	b
	) {
		return (a.x != b.x) || (a.y != b.y);
	}

	// Computes the given point displaced by the given vector.
	template <
		typename Scalar
	> Point<Scalar, 2> const operator + (
		Point<Scalar, 2> const &	point,
		Vector<Scalar, 2> const &	offset
	) {
		Point<Scalar, 2> const result = {
			point.x + offset.x,
			point.y + offset.y
		};
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 2> const operator + (
		Vector<Scalar, 2> const &	offset,
		Point<Scalar, 2> const &	point
	) {
		Point<Scalar, 2> const result = {
			point.x + offset.x,
			point.y + offset.y
		};
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 2> const operator - (
		Point<Scalar, 2> const &	point,
		Vector<Scalar, 2> const &	offset
	) {
		Point<Scalar, 2> const result = {
			point.x - offset.x,
			point.y - offset.y
		};
		return result;
	}

	// Computes the vector from 'b' to 'a'.
	template <
		typename Scalar
	> Vector<Scalar, 2> const operator - (
		Point<Scalar, 2> const & a,
		Point<Scalar, 2> const & b
	) {
		Vector<Scalar, 2> const result = {
			a.x - b.x,
			a.y - b.y
		};
		return result;
	}










	// A point in three-dimensional space.
	template <
		typename Scalar
	> struct Point<Scalar, 3> {
		Scalar x;
		Scalar y;
		Scalar z;

		static Point const zero;
		static Point const xAxis;
		static Point const yAxis;
		static Point const zAxis;
	};
#	if !defined COMPILED_BY_VISUAL_CPP
		template <> Point<float, 3> const Point<float, 3>::zero;
		template <> Point<float, 3> const Point<float, 3>::xAxis;
		template <> Point<float, 3> const Point<float, 3>::yAxis;
		template <> Point<float, 3> const Point<float, 3>::zAxis;

		template <> Point<double, 3> const Point<double, 3>::zero;
		template <> Point<double, 3> const Point<double, 3>::xAxis;
		template <> Point<double, 3> const Point<double, 3>::yAxis;
		template <> Point<double, 3> const Point<double, 3>::zAxis;
#	endif

	// Creates a three-dimensional point from the three given Cartesian coordinates.
	template <
		typename Scalar
	> Point<Scalar, 3> const pointFromXYZ(
		Scalar const & x,
		Scalar const & y,
		Scalar const & z
	) {
		Point<Scalar, 3> const result = { x, y, z };
		return result;
	}

	// Creates a three-dimensional point from the given four-dimensional point by abandoning the w coordinate.
	template <
		typename Scalar
	> Point<Scalar, 3> const pointFromXYZ(
		Point<Scalar, 4> const & xyz
	) {
		Point<Scalar, 3> const result = { xyz.x, xyz.y, xyz.z };
		return result;
	}

	// Creates a three-dimensional point from the two given Cartesian coordinates and sets the z coordinate to zero.
	template <
		typename Scalar
	> Point<Scalar, 3> const pointFromXY0(
		Scalar const & x,
		Scalar const & y
	) {
		Point<Scalar, 3> const result = { x, y, Scalar(0) };
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 3> const pointFromXY0(
		Point<Scalar, 2> const & xy
	) {
		Point<Scalar, 3> const result = { xy.x, xy.y, Scalar(0) };
		return result;
	}

	// Tests whether the three Cartesian coordinates of the given point are all finite numbers.
	template <
		typename Scalar
	> bool isFinite(
		Point<Scalar, 3> const & v
	) {
		return isFinite(v.x) && isFinite(v.y) && isFinite(v.z);
	}

	// Tests the given three-dimensional points for equality.
	template <
		typename Scalar
	> bool operator == (
		Point<Scalar, 3> const &	a,
		Point<Scalar, 3> const &	b
	) {
		return (a.x == b.x) && (a.y == b.y) && (a.z == b.z);
	}
	template <
		typename Scalar
	> bool operator != (
		Point<Scalar, 3> const &	a,
		Point<Scalar, 3> const &	b
	) {
		return (a.x != b.x) && (a.y != b.y) && (a.z != b.z);
	}

	// Displaces the given point by the given vector.
	template <
		typename Scalar
	> Point<Scalar, 3> const operator + (
		Point<Scalar, 3> const &	point,
		Vector<Scalar, 3> const &	vector
	) {
		Point<Scalar, 3> const result = {
			point.x + vector.x,
			point.y + vector.y,
			point.z + vector.z
		};
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 3> const operator + (
		Vector<Scalar, 3> const &	vector,
		Point<Scalar, 3> const &	point
	) {
		Point<Scalar, 3> const result = {
			point.x + vector.x,
			point.y + vector.y,
			point.z + vector.z
		};
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 3> const operator - (
		Point<Scalar, 3> const &	point,
		Vector<Scalar, 3> const &	vector
	) {
		Point<Scalar, 3> const result = {
			point.x - vector.x,
			point.y - vector.y,
			point.z - vector.z
		};
		return result;
	}

	// Computes the vector from 'b' to 'a'.
	template <
		typename Scalar
	> Vector<Scalar, 3> const operator - (
		Point<Scalar, 3> const & a,
		Point<Scalar, 3> const & b
	) {
		Vector<Scalar, 3> const result = {
			a.x - b.x,
			a.y - b.y,
			a.z - b.z
		};
		return result;
	}

	// Computes the squared distance between the two given points.
	template <
		typename	Scalar,
		Number		dimension
	> Scalar const squaredDistanceBetween(
		Point<Scalar, dimension> const & a,
		Point<Scalar, dimension> const & b
	) {
		return squaredAbsoluteOf(b - a);
	}

	// Computes the distance between the two given points.
	template <
		typename	Scalar,
		Number		dimension
	> Scalar const distanceBetween(
		Point<Scalar, dimension> const & a,
		Point<Scalar, dimension> const & b
	) {
		return absoluteOf(b - a);
	}

	// Interpolates linearly between the given points according to the given factor, where 0 denotes 'a' and 1 denotes 'b'.
	template <
		typename	Scalar,
		Number		dimension
	> Point<Scalar, dimension> const interpolateLinearly(
		Point<Scalar, dimension> const &	a,
		Scalar const &						factor,
		Point<Scalar, dimension> const &	b
	) {
		return (b - a) * factor + a;
	}





	// A point in four-dimensional space.
	template <
		typename Scalar
	> struct Point<Scalar, 4> {
		Scalar x;
		Scalar y;
		Scalar z;
		Scalar w;

		static Point const zero;
		static Point const xAxis;
		static Point const yAxis;
		static Point const zAxis;
		static Point const wAxis;
	};

	// Creates a four-dimensional point from the four given Cartesian coordinates.
	template <
		typename Scalar
	> Point<Scalar, 4> const pointFromXYZW(
		Scalar const & x,
		Scalar const & y,
		Scalar const & z,
		Scalar const & w
	) {
		Point<Scalar, 4> const result = { x, y, z, w };
		return result;
	}

	// Creates a four-dimensional point from the three given Cartesian coordinates and a W coordinate of 1.
	template <
		typename Scalar
	> Point<Scalar, 4> const pointFromXYZ1(
		Scalar const & x,
		Scalar const & y,
		Scalar const & z
	) {
		Point<Scalar, 4> const result = { x, y, z, Scalar(1) };
		return result;
	}
	template <
		typename Scalar
	> Point<Scalar, 4> const pointFromXYZ1(
		Point<Scalar, 3> const & xyz
	) {
		Point<Scalar, 4> const result = { xyz.x, xyz.y, xyz.z, Scalar(1) };
		return result;
	}

	// Creates a four-dimensional point from the three given Cartesian coordinates and a w component of one.
	template <
		typename Scalar
	> Point<Scalar, 4> const pointFromXYZ1(
		Vector<Scalar, 3> const & xyz
	) {
		Point<Scalar, 4> const result = { xyz.x, xyz.y, xyz.z, Scalar(1) };
		return result;
	}


} // namespace Math