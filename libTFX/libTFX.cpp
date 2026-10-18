#include "../framework/platform.hpp"
#include "libTFX.hpp"
#include "FileSystem.hpp"
#include "ADF Rasterizer.hpp"
#include "ADF INI.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "ADF Shape.hpp"

#include "../framework/Text.hpp"


namespace libTFX {


	namespace ADF {


		ASCIICharacter const * asString(
			TimeOfDay const timeOfDay
		) {
			switch(timeOfDay) {
				case TimeOfDay::_0600to0800:	return "06:00-08:00";
				case TimeOfDay::_0800to1000:	return "08:00-10:00";
				case TimeOfDay::_1000to1200:	return "10:00-12:00";
				case TimeOfDay::_1200to1400:	return "12:00-14:00";
				case TimeOfDay::_1400to1600:	return "14:00-16:00";
				case TimeOfDay::_1600to1800:	return "16:00-18:00";
				case TimeOfDay::_1800to2000:	return "18:00-20:00";
				case TimeOfDay::_2000to2200:	return "20:00-22:00";
				case TimeOfDay::moonlitNight:	return "22:00-06:00 moonlit";
				case TimeOfDay::moonlessNight:	return "22:00-06:00 moonless";
				default: UNREACHABLE;
			}
		}

		ASCIICharacter const * asString(
			Nationality const nationality
		) {
			switch(nationality) {
				case Nationality::neutral:		return "neutral";
				case Nationality::US:			return "US";
				case Nationality::UK:			return "UK";
				case Nationality::French:		return "French";
				case Nationality::Russian:		return "Russian";
				case Nationality::Chinese:		return "Chinese";
				case Nationality::Saudi:		return "Saudi";
				case Nationality::Yemeni:		return "Yemeni";
				case Nationality::Egyptian:		return "Egyptian";
				case Nationality::Sudanese:		return "Sudanese";
				case Nationality::Ethiopian:	return "Ethiopian";
				case Nationality::Eritrean:		return "Eritrean";
				case Nationality::Djiboutian:	return "Djiboutian";
				case Nationality::Somalian:		return "Somalian";
				default: UNREACHABLE;
			}
		}

		// Returns the nationality of the airport of the given name.
		Nationality nationalityOfAirport(
			Name const airportsName
		) {
			// You are trying to resolve a non-airport name.
			assert("invalid airport name", Name::_airportBase <= airportsName);
			assert("invalid airport name", Name::_number__ > airportsName);
			static_assert(Name::_lastDjibouti < Name::_lastEgyptian, "re-order the if-else clauses");
			static_assert(Name::_lastEgyptian < Name::_lastSaudiArabian, "re-order the if-else clauses");
			static_assert(Name::_lastSaudiArabian < Name::_lastSomalian, "re-order the if-else clauses");
			static_assert(Name::_lastSomalian < Name::_lastSudanese, "re-order the if-else clauses");
			static_assert(Name::_lastSudanese < Name::_lastYemeni, "re-order the if-else clauses");
			static_assert(Name::_lastYemeni < Name::_lastEritrean, "re-order the if-else clauses");
			static_assert(Name::_lastEritrean < Name::_lastEthiopian, "re-order the if-else clauses");

			if(Name::_lastDjibouti >= airportsName) {
				return Nationality::US;
			} else if(Name::_lastEgyptian >= airportsName) {
				return Nationality::Egyptian;
			} else if(Name::_lastSaudiArabian >= airportsName) {
				return Nationality::Saudi;
			} else if(Name::_lastSomalian >= airportsName) {
				return Nationality::Somalian;
			} else if(Name::_lastSudanese >= airportsName) {
				return Nationality::Sudanese;
			} else if(Name::_lastYemeni >= airportsName) {
				return Nationality::Yemeni;
			} else if(Name::_lastEritrean >= airportsName) {
				return Nationality::Eritrean;
			} else if(Name::_lastEthiopian >= airportsName) {
				return Nationality::Ethiopian;
			} else {
				return Nationality::US;
			}
		}

		Rasterizer::TextureIdentifier const Rasterizer::TextureIdentifier::from(
			Range<ASCIICharacter const> const & name
		) {
			assert("texture identifier too long", 8u >= lengthOf(name));

			TextureIdentifier result = { }; // Default Initialization for POD is Zero Initialization

			// Shapes usually define their textures in uppercase characters, while 3d files define them in lowercase
			//	characters�� meaning the same texture may appear more than once in the cache because the ID comparison resolves
			//	not equal. This is not desired; therefore, the name is converted to uppercase characters.
			auto const length = minimumOf(lengthOf(name), Number(8));
			for(Number i = 0u; length > i; ++i) {
				result.asCharacters[i] = Text::lowerCase(ASCIICharacter(name[i] & 0x7F));
			}

			return result;
		}

		// Checks whether the identifier is empty.
		bool Rasterizer::TextureIdentifier::isEmpty() const {
			return 0u == asInteger;
		}


		template <
			bool printDebugOutput
		> void rasterize(
			Rasterizer &					rasterizer,					// uniform out
			ShapeRasterizeJob const *		toNextJob,					// in
			ShapeRasterizeJob const * const	toEndOfJobs,				// in
			ThreeDFiles &					threeDFilesPerTimeOfDay,	// uniform in
			TimeOfDay const					timeOfDay					// uniform in
		) {
			assert("There must be shapes to rasterize!", toNextJob < toEndOfJobs);
			assert("invalid time of day", libTFX::ADF::TimeOfDay::_number > timeOfDay);

			auto & threeDFile = threeDFilesPerTimeOfDay[timeOfDay];

			// TAW does not differentiate moonlit nights from moonless nights, and starts counting its times of day at 8:00. We,
			//	on the other hand, treat moonlit nights as a seperate time of day, and count from 6:00.
			// This table converts our time of day to the time of day TAW's shapes use internally.
			static UnsignedInt1B const internalTimesOfDay[] = { 8u, 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 7u };
			static_assert(libTFX::ADF::TimeOfDay::_number == sizeof internalTimesOfDay / sizeof *internalTimesOfDay, "forgot a time of day");
			auto const internalTimeOfDay = internalTimesOfDay[timeOfDay];

			do {
				rasterizer.nextShape();

				threeDFile.globaltextures[0] = toNextJob->defaultTexture;
				executeBytecode<printDebugOutput>(
					toNextJob->bytecode.toBeginning,
					toNextJob->bytecode.toEnd,
					toNextJob->viewersDistanceInUnits,
					internalTimeOfDay,
					toNextJob->parameters,
					rasterizer,
					toNextJob->objectToView
				);
			} while(++toNextJob < toEndOfJobs);
		}
		// Instantiate the function so the linker can find it.
		template void rasterize<false>(
			Rasterizer &					rasterizer,					// uniform out
			ShapeRasterizeJob const *		toNextJob,					// in
			ShapeRasterizeJob const * const	toEndOfJobs,				// in
			ThreeDFiles &					threeDFilesPerTimeOfDay,	// uniform in
			TimeOfDay const					timeOfDay					// uniform in
		);
		template void rasterize<true>(
			Rasterizer &					rasterizer,					// uniform out
			ShapeRasterizeJob const *		toNextJob,					// in
			ShapeRasterizeJob const * const	toEndOfJobs,				// in
			ThreeDFiles &					threeDFilesPerTimeOfDay,	// uniform in
			TimeOfDay const					timeOfDay					// uniform in
		);


	} // namespace ADF


	// Draws the place names from "lev\campaign.trg". The renderer must be in text mode.
	void drawTargetNames(
		libTFX::ADF::Rasterizer &			rasterizer,
		libTFX::Point3D const &				eyesPosition,
		Math::Similarity<float, 3> const &	worldToView,
		libTFX::Length const				terrainsTileSidelength,
		UnsignedInt const					viewingRangeInTiles,
		libTFX::Target const *				toTargets,
		libTFX::Target const * const		toEndOfTargets
	) {
		assert("must not be called without target names", toTargets < toEndOfTargets);

		do {

			// Skip any target beyond viewing range. Compute the distance in tiles to avoid integer overflows.
			if(Math::squared(viewingRangeInTiles) < UnsignedInt(squaredAbsoluteOf(Math::vectorFromXY(
				SignedInt(toTargets->xTile) - eyesPosition.x / terrainsTileSidelength,
				SignedInt(toTargets->zTile) - eyesPosition.z / terrainsTileSidelength
			)))) {
				continue;
			}

			auto const viewSpacePosition = pointFrom(transformed(Math::vectorFromXYZ(
				libTFX::inUnits(toTargets->xTile * terrainsTileSidelength + terrainsTileSidelength / 2 - eyesPosition.x),
				libTFX::inUnits(-eyesPosition.y),
				libTFX::inUnits(toTargets->zTile * terrainsTileSidelength + terrainsTileSidelength / 2 - eyesPosition.z)
			), worldToView));

			if(0.0f < viewSpacePosition.z) { // skip all text behind the eye
				rasterizer.rasterizeUserMessage(
					range(toTargets->zeroTerminatedName, Text::lengthOf(toTargets->zeroTerminatedName)),
					rasterizer.projectedToPixels(viewSpacePosition),
					libTFX::ADF::Rasterizer::TextAlignment::center
				);
			}

		} while(++toTargets < toEndOfTargets);
	}

	// Creates a length from the given value, in TFX units (eight feet). The value must be below 2��.
	Length const lengthInUnits(
		SignedInt4B const inUnits
	) {
		assert("length out-of-range", (1 << 21) > inUnits);
		Length const result = { inUnits << 11 };
		return result;
	}

	// Expresses the given length as a floating-point number in TFX units (eight feet). Consider that a loss of precision
	//	might occur.
	float inUnits(
		Length const & delta
	) {
		return delta.i21f11 / 2048.0f;
	}

	// Expresses the given length as an integer number in TFX units (eight feet), rounded towards negative infinity. The
	//	value will always be in the range of (-2��, 2��).
	SignedInt4B truncatedToUnits(
		Length const & length
	) {
		return length.i21f11 / 2048; // cannot use right-shifting here, is implementation-defined for signed integers
	}

	// Expresses the given length as an integer number in TFX units (eight feet), rounded to nearest. The value will always
	//	be in the range of (-2��, 2��).
	SignedInt4B roundedToUnits(
		Length const & length
	) {
		return (length.i21f11 + 1024) / 2048; // cannot use right-shifting here, is implementation-defined for signed integers
	}

	// Creates a coordinate from the given value, in TFX units (eight feet).
	Coordinate const coordinateInUnits(
		SignedInt4B const inUnits
	) {
		assert("length out-of-range", (1 << 21) > inUnits);
		Coordinate const result = { inUnits << 11 };
		return result;
	}

	// Expresses the given coordinate as a floating-point number in TFX units (eight feet). Consider that a loss of
	//	precision might occur.
	float inUnits(
		Coordinate const & coordinate
	) {
		return coordinate.i21f11 / 2048.0f;
	}

	// Expresses the given coordinate as a floating-point number in meters. Consider that a loss of precision might occur.
	float inMeters(
		Coordinate const & coordinate
	) {
		return coordinate.i21f11 * 0.001190625f; // / 2048 * 8 * 0.3048
	}

	// Expresses the given coordinate as an integer number in TFX units (eight feet), rounded towards negative infinity.
	//	The value will always be below 2��.
	SignedInt4B truncatedToUnits(
		Coordinate const & coordinate
	) {
		return coordinate.i21f11 / 2048; // cannot use right-shifting here, is implementation-defined for signed integers
	}

	// Expresses the given coordinate as an integer number in TFX units (eight feet), rounded to nearest. The value will
	//	always be below 2��.
	SignedInt4B roundedToUnits(
		Coordinate const & coordinate
	) {
		return (coordinate.i21f11 + 1024) / 2048; // cannot use right-shifting here, is implementation-defined for signed integers
	}

	Length const absoluteOf(
		Length const & value
	) {
		Length const result = { Math::absoluteOf(value.i21f11) };
		return result;
	}

	Length const operator + (
		Length const & a,
		Length const & b
	) {
		Length const result = { a.i21f11 + b.i21f11 };
		return result;
	}

	Length const operator - (
		Length const & a,
		Length const & b
	) {
		Length const result = { a.i21f11 - b.i21f11 };
		return result;
	}

	Length const operator * (
		SignedInt4B const & a,
		Length const & b
	) {
		Length const result = { a * b.i21f11 };
		return result;
	}

	Length const operator * (
		Length const & a,
		SignedInt4B const & b
	) {
		Length const result = { a.i21f11 * b };
		return result;
	}

	Length const operator / (
		Length const & a,
		SignedInt4B const & b
	) {
		Length const result = { a.i21f11 / b };
		return result;
	}

	Length const operator - (
		Coordinate const & a,
		Coordinate const & b
	) {
		Length const result = { a.i21f11 - b.i21f11 };
		return result;
	}

	Coordinate const operator + (
		Coordinate const &	a,
		Length const &		b
	) {
		Coordinate const result = { a.i21f11 + b.i21f11 };
		return result;
	}

	Coordinate const operator - (
		Coordinate const & a,
		Length const & b
	) {
		Coordinate const result = { a.i21f11 - b.i21f11 };
		return result;
	}

	Length const operator - ( // TODO necessary?
		Length const &		a,
		Coordinate const &	b
	) {
		Length const result = { a.i21f11 - b.i21f11 };
		return result;
	}

	SignedInt4B operator / (
		Coordinate const &	a,
		Length const &		b
	) {
		return a.i21f11 / b.i21f11;
	}

	Coordinate const operator % (
		Coordinate const &	a,
		Length const &		b
	) {
		Coordinate const result = { a.i21f11 % b.i21f11 };
		return result;
	}

	// Returns a point from the three given integer coordinates, in TFX scenario units (eight feet).
	Point3D const pointFromXYZInUnits(
		SignedInt4B const x,
		SignedInt4B const y,
		SignedInt4B const z
	) {
		Point3D const result = {
			{ x << 11 },
			{ y << 11 },
			{ z << 11 }
		};
		return result;
	}

	// Returns a point from the three given coordinates, in TFX scenario units (eight feet).
	Point3D const pointFromXYZInUnits(
		float const x,
		float const y,
		float const z
	) {
		Point3D const result = {
			{ rounded(x * 2048.0f) },
			{ rounded(y * 2048.0f) },
			{ rounded(z * 2048.0f) }
		};
		return result;
	}
	Point3D const pointFromUnits(
		Math::Point<float, 3> const & point
	) {
		return pointFromXYZInUnits(point.x, point.y, point.z);
	}

	// Returns a point from the three given coordinates.
	Point3D const pointFromXYZ(
		Coordinate const & x,
		Coordinate const & y,
		Coordinate const & z
	) {
		Point3D const result = { x, y, z };
		return result;
	}

	// Returns a vector from the three given integer components, in TFX scenarion units (eight feet).
	Vector3D const vectorFromXYZInUnits(
		SignedInt4B const x,
		SignedInt4B const y,
		SignedInt4B const z
	) {
		Vector3D const result = {
			{ x << 11 },
			{ y << 11 },
			{ z << 11 }
		};
		return result;
	}

	// Returns a vector from the three given integer components, in TFX scenarion units (eight feet).
	Vector3D const vectorFromXYZInUnits(
		float const x,
		float const y,
		float const z
	) {
		Vector3D const result = {
			{ rounded(x * 2048.0f) },
			{ rounded(y * 2048.0f) },
			{ rounded(z * 2048.0f) }
		};
		return result;
	}

	Vector3D const operator - (
		Point3D const & a,
		Point3D const & b
	) {
		Vector3D const result = {
			a.x - b.x,
			a.y - b.y,
			a.z - b.z
		};
		return result;
	}

	Point3D const operator + (
		Point3D const &		a,
		Vector3D const &	b
	) {
		Point3D const result = {
			a.x + b.x,
			a.y + b.y,
			a.z + b.z
		};
		return result;
	}

	Vector3D const operator * (
		Vector3D const &	a,
		SignedInt4B const	b
	) {
		Vector3D const result = {
			a.x * b,
			a.y * b,
			a.z * b
		};
		return result;
	}

	Vector3D const operator / (
		Vector3D const &	a,
		SignedInt4B const	b
	) {
		Vector3D const result = {
			a.x / b,
			a.y / b,
			a.z / b
		};
		return result;
	}

	Math::Point<float, 3> const inUnits(
		Point3D const & point
	) {
		Math::Point<float, 3> const result = {
			point.x.i21f11 / 2048.0f,
			point.y.i21f11 / 2048.0f,
			point.z.i21f11 / 2048.0f
		};
		return result;
	}

	Math::Vector<float, 3> const inUnits(
		Vector3D const & vector
	) {
		Math::Vector<float, 3> const result = {
			vector.x.i21f11 / 2048.0f,
			vector.y.i21f11 / 2048.0f,
			vector.z.i21f11 / 2048.0f
		};
		return result;
	}

	PrintedCompassAngle const compassAngleToDigits(
		Math::Angle const angle
	) {
		PrintedCompassAngle result;

		auto inDegrees = roundedToDegrees(angle);
		assert("angle not converted correctly", 359u >= inDegrees);

		// x86 computes division and modulo in a single instruction. It is therefore fast to reorder the printing back-to-front,
		//	thereby combining each division by ten with the same modulo.
		result.digits[2] = '0' + inDegrees % 10u;
		inDegrees /= 10u;
		result.digits[1] = '0' + inDegrees % 10u;
		inDegrees /= 10u;
		result.digits[0] = '0' + inDegrees % 10u;

		return result;
	}


} // namespace libTFX
