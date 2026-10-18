namespace Math {


	// A ray (i.e. a part of a line which is finite in one direction) in n-dimensional Euclidean space.
	// See http://en.wikipedia.org/wiki/Line_(geometry)#Ray.
	template <
		typename	Scalar,
		Number		dimension
	> struct Ray {
		Point<Scalar, dimension>	origin;
		Vector<Scalar, dimension>	direction; // Not necessarily normalized!
	};

	// Creates a ray from the given origin and the given direction.
	template <
		typename	Scalar,
		Number		dimension
	> Ray<Scalar, dimension> const rayFromOriginAndDirection(
		Point<Scalar, dimension> const &	origin,
		Vector<Scalar, dimension> const &	direction
	) {
		Ray<Scalar, dimension> const result = { origin, direction };
		return result;
	}

	// Normalizes the given ray's direction.
	template <
		typename	Scalar,
		Number		dimension
	> Ray<Scalar, dimension> const normalized(
		Ray<Scalar, dimension> const & ray
	) {
		Ray<Scalar, dimension> const result = {
			ray.origin
			normalized(ray.direction)
		};
		return result;
	}


} // namespace Math