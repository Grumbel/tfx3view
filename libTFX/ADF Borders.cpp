#include "libTFX.hpp"
#include "ADF Borders.hpp"

#include "../framework/Text.hpp"
#include "../framework/Memory.hpp"
#include "../framework/output streams.hpp"


namespace libTFX {


	namespace ADF {


		bool Borders::isInBorder(
			Point3D const &				point,
			Range<Point const> const &	border
		) {
			// Test according to the Jordan curve theorem: Spawn a ray from the point with random direction. If the number
			//	of intersections with the polygon's outline is odd, the point is inside.
			UnsignedInt numberOfIntersections = 0u;

			// As 'random' direction, the X axis is chosen — this will cause the computation to be simplified greatly.

			// Instead of using scenario coordinates and transforming all checkpoints' map coordinates to scenario coordinates,
			//	everything will be computed in map coordinates.
			Math::Point<SignedInt, 2> const rayOrigin = {
				point.x / lengthInUnits(2048),
				point.z / lengthInUnits(2048)
			};

			// This yields an interesting effect: For accurate computation, the ray origin must be offset by half a unit
			//	relative to the grid of border points. Otherwise, the beginnings and ends of many lines will just touch the ray.

			auto const numberOfBorderPoints = lengthOf(border);
			assert("invalid border -- not even a triangle", 4u <= numberOfBorderPoints);
			assert("invalid border -- not closed", border[0].tileX == border[numberOfBorderPoints - 1u].tileX && border[0].tileZ == border[numberOfBorderPoints - 1u].tileZ);
			for(auto toPoint = toBeginningOf(border); toPoint < toEndOf(border) - 1u; ++toPoint) {
				auto const & a = toPoint[0];
				auto const & b = toPoint[1];

				// Since the ray is spawned along the X axis, a collision will occur only if start point and ending point of the
				//	line are both on the same side of the axis.
				// TODO: Sort border line segments by Z coordinate so this becomes much faster!
				if(rayOrigin.y >= a.tileZ && rayOrigin.y >= b.tileZ) {
					continue;
				}
				if(rayOrigin.y < a.tileZ && rayOrigin.y < b.tileZ) {
					continue;
				}
				// Parallel lines cannot collide.
				// TODO: Omit these border line segments so this check is eliminated!
				if(b.tileZ == a.tileZ) {
					continue;
				}

				// TODO: Double the coordinates at loading so the data dependency is eliminated here!
				Math::Vector<SignedInt, 2> const lineSegmentDirection = {
					Math::doubled(SignedInt(b.tileX) - SignedInt(a.tileX)),
					Math::doubled(SignedInt(b.tileZ) - SignedInt(a.tileZ))
				};

				Math::Point<SignedInt, 2> const rayOriginToLineOrigin = {
					Math::doubled(rayOrigin.x - SignedInt(a.tileX)) + 1,
					Math::doubled(rayOrigin.y - SignedInt(a.tileZ)) + 1
				};

				// The crossing point must be on the positive side of the ray (i.e. have the same Y direction).
				// TODO: Swap border line segments' start and end points so their Y direction is always positive; this will
				//	eliminate the need to multiply!
				auto const r = rayOriginToLineOrigin.y * lineSegmentDirection.x - rayOriginToLineOrigin.x * lineSegmentDirection.y;
				if(0 > r * lineSegmentDirection.y) {
					continue;
				}
				// The crossing point must be within bounds of the line segment:
				//		isWithin(0, r2lo.y / l.y, 1)
				//	for integers, which don't have a fraction, this can be written as:
				//		isWithin(0, r2lo.y * l.y, l.y * l.y)
				if(isWithin(0, rayOriginToLineOrigin.y * lineSegmentDirection.y, lineSegmentDirection.y * lineSegmentDirection.y)) {
					++numberOfIntersections;
				}

			} // for each border line segment

			if(1u == (numberOfIntersections % 2u)) {
				return true;
			} else {
				return false;
			}
		}


		// Single-line comments in 'borders.txt' begin with either a semicolon or the 'REM' identifier. They can occur anywhere
		//	in the file.
		void skipWhitespaceAndComments(
			Range<ASCIICharacter const> & text
		) {
			while(text.toEnd > text.toBeginning) {

				if(Text::isWhitespace(*text.toBeginning)) {
					Text::skipWhitespace(text);
					if(text.toBeginning >= text.toEnd) {
						return; // end of text encountered
					}
				}

				if(';' == *text.toBeginning
				 || (3u <= lengthOf(text) && Text::equalCaseInsensitive(range(text.toBeginning, 3u), range("REM", 3u)))
				) {
					Text::skipLine(text);
					continue; // see if the end is reached or if there is more white space or comments to skip
				} else {
					return; // neither whitespace nor line breaks nor comment encountered
				}
			}
			// end of text encountered
		}


		// Checks whether the given character is allowed as the first character of a C identifier; i.e.: if it is alphabetical
		//	(case insensitive) or the underscore character.
		bool isFirstIdentifierCharacter(
			ASCIICharacter const character
		) {
			return Text::isAlphabetical(character) || '_' == character;
		}

		// Checks whether the given character is allowed as second or n'th character of a C identifier; i.e.: if it is a valid
		//	first character or a decimal digit.
		bool isFurtherIdentifierCharacter(
			ASCIICharacter const character
		) {
			return isFirstIdentifierCharacter(character) || Text::isDecimalDigit(character);
		}

		// Reads a C identifier from the given string. When the function completes, 'text.toBeginning' will point just behind
		//	the identifier. If no valid identifier is found at the initial position, a syntax error is raised.
		Range<ASCIICharacter const> const readIdentifier(
			Range<ASCIICharacter const> & text
		) {
			if(isEmpty(text)) {
				throw Text::SyntaxError("expected an identifier");
			}
			if(false == isFirstIdentifierCharacter(text[0])) {
				throw Text::SyntaxError("expected an identifier");
			}

			auto const toIdentifiersBeginning = text.toBeginning;
			do {
				++text.toBeginning;
			} while(isFurtherIdentifierCharacter(*text.toBeginning));

			return range(toIdentifiersBeginning, text.toBeginning);
		}

		Borders::Borders(
			Range<ASCIICharacter const> text
		)
			: nations() // default initialization for POD is Zero Initialization
		{
			// Save a pointer to the first character of the file. It will be needed for error messages (which must count the
			//	number of lines).
			auto const toTextsBeginning = text.toBeginning;

			try {
				// The file parser is realized as a finite state machine and parses its input token by token. Consider that
				//	comments may occur anywhere in the file; they are always filtered before any processing is done.
				enum State {
					// state:				allowed keywords:
					idle,					// NUM_BORDERS
					inBorders,				// GBPL, PBPL, BCOL, BNAME, NUM_CASP, NO_CASP, NUM_NFZ, NO_NFZ, MAX_AWACS, MAX_JSTARS, END_BORDER
					inBorder_geographical,	// GBP
					inBorder_political,		// PBP
					inBorder_inCASPs,		// CASPL, END_CASP
					inBorder_inCASP,		// CP, END_CASPL
					inBorder_inNFZs,		// NFZL, END_NFZ
					inBorder_inNFZ,			// NP, END_NFZL, END_NFLZ
				};

				State		currentState = State::idle;
				// In any other state than 'idle', this will hold the expected number of nation descriptors in the file.
				// 'toCurrentNation' will then point to the nation which is currently being defined (this is faster than
				//	re-computing it on each access).
				Nation *	 toCurrentNation = nullptr;
				// In any other state than 'idle' or 'inBorders', this will hold the expected number of geographical, political
				//	borders; controlled airspaces; no-fly zones.
				Number		 expectedNumberOfPointsInCurrentBorder = 0;
				Border *	 toCurrentBorder = nullptr;
				Zone *		 toCurrentZone = nullptr;

				// Until the file is entirely parsed …
				while(hasAny(text)) {

					// Comments may occur at any line …
					skipWhitespaceAndComments(text);
					if(isEmpty(text)) {
						break;
					}

					auto const currentToken = readIdentifier(text);

					// Most tokens will be followed by whitespace, so it can well be skipped right here.
					if(hasAny(text)) {
						Text::skipWhitespace(text);
					}

					switch(currentState) {
						case State::idle: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("num_borders"))) {

								// NUM_BORDERS <number>
								auto const numberOfNations = Text::uInt2BfromDecimal(text);
								if(Nationality::_number_ <= numberOfNations) {
									throw Text::SyntaxError("too many nations");
								}
								currentState = State::inBorders;

							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						case State::inBorders: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("gbpl"))) {
								// GBPL "<name>" <length>

								// Read the name of the border and assign the corresponding nation dataset.
								auto const borderName = Text::readIdentifier(text);
								if(Text::equalCaseInsensitive(borderName, Text::range("Saudi"))) {
									toCurrentNation = &nations[Nationality::Saudi];
								} else if(Text::equalCaseInsensitive(borderName, Text::range("Yemen"))) {
									toCurrentNation = &nations[Nationality::Yemeni];
								} else if(Text::equalCaseInsensitive(borderName, Text::range("Egypt"))) {
									toCurrentNation = &nations[Nationality::Egyptian];
								} else if(Text::equalCaseInsensitive(borderName, Text::range("Sudan"))) {
									toCurrentNation = &nations[Nationality::Sudanese];
								} else if(Text::equalCaseInsensitive(borderName, Text::range("Ethiopia"))) {
									toCurrentNation = &nations[Nationality::Ethiopian];
								} else if(Text::equalCaseInsensitive(borderName, Text::range("Eritrea"))) {
									toCurrentNation = &nations[Nationality::Eritrean];
								} else if(Text::equalCaseInsensitive(borderName, Text::range("Djibouti"))) {
									toCurrentNation = &nations[Nationality::Djiboutian];
								} else if(Text::equalCaseInsensitive(borderName, Text::range("Somalia"))) {
									toCurrentNation = &nations[Nationality::Somalian];
								} else {
									throw Text::SyntaxError("unexpected border name");
								}

								// Read the expected number of border points. In TFX, this number is pretty much ignored — but
								//	we will use it anyway because it simplifies parsing greatly.
								Text::skipWhitespace(text);
								auto const numberOfPoints = Text::uInt2BfromDecimal(text);
								if(pointsPerBorderLimit < numberOfPoints) {
									throw Text::SyntaxError("geographical border too long");
								}
								expectedNumberOfPointsInCurrentBorder = numberOfPoints;
								toCurrentBorder = &toCurrentNation->geographicalBorder;
								currentState = State::inBorder_geographical;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("pbpl"))) {
								// PBPL <lenght>

								// Read the expected number of points. Just like in geographical borders, this number seems to
								//	be ignored in TFX; but we will use it anyway to simplify parsing.
								auto const numberOfPoints = Text::uInt2BfromDecimal(text);
								if(pointsPerBorderLimit < numberOfPoints) {
									throw Text::SyntaxError("political border too long");
								}
								expectedNumberOfPointsInCurrentBorder = numberOfPoints;
								toCurrentBorder = &toCurrentNation->politicalBorder;
								currentState = State::inBorder_political;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("bcol"))) {
								// BCOL <color index>

								// Read the color index of the border.
								auto const colorIndex = Text::uInt2BfromDecimal(text);
								if(255u < colorIndex) {
									throw Text::SyntaxError("invalid border color index");
								}

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("bname"))) {
								// BNAME <unknown number> <unknown number>

								// Read an unknown number. TODO: is this a string index?
								Text::uInt2BfromDecimal(text);

								// Read an unknown number. TODO: is this a string index?
								Text::skipWhitespace(text);
								Text::uInt2BfromDecimal(text);

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("num_casp"))) {
								// NUM_CASP <number>

								// Read the expected number of controlled airspaces. TODO: is this number evaluated by TFX?
								auto const numberOfCASPs = Text::uInt2BfromDecimal(text);
								if(CASPsPerNationLimit < numberOfCASPs) {
									throw Text::SyntaxError("too many CASPs");
								}
								currentState = State::inBorder_inCASPs;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("no_casp"))) {
								// NO_CASP

								// The airspaces of the nation are already zeroed.

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("num_nfz"))) {
								// NUM_NFZ <number>

								// Read the expected number of no-fly zones. TODO: is this number evaluated by TFX?
								auto const numberOfNFZs = Text::uInt2BfromDecimal(text);
								if(CASPsPerNationLimit < numberOfNFZs) {
									throw Text::SyntaxError("too many NFZs");
								}
								currentState = State::inBorder_inNFZs;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("no_nfz"))) {
								// NO_NFZ

								// The no-fly zones of the nation are already zeroed.

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("max_awacs"))) {
								// MAX_AWACS <number>

								auto const number = Text::uInt2BfromDecimal(text);
								if(AWACSPerNationLimit < number) {
									throw Text::SyntaxError("AWACS limit too high");
								}
								toCurrentNation->maximalNumberOfAWACS = number;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("max_jstars"))) {
								// MAX_JSTARS <number>

								auto const number = Text::uInt2BfromDecimal(text);
								if(JSTARSPerNationLimit < number) {
									throw Text::SyntaxError("JSTARS limit too high");
								}
								toCurrentNation->maximalNumberOfJSTARS = number;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("end_border"))) {
								// END_BORDER

								currentState = State::inBorders;

							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						case State::inBorder_geographical: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("gbp"))) {
								// GBP <x coordinate> <z coordinate>

								auto const x = Text::uInt2BfromDecimal(text);
								Text::skipWhitespace(text);
								auto const z = Text::uInt2BfromDecimal(text);
								if(400u <= x || 400u <= z) {
									throw Text::SyntaxError("invalid border point");
								}
								toCurrentBorder->points[toCurrentBorder->numberOfPoints].tileX = x;
								toCurrentBorder->points[toCurrentBorder->numberOfPoints].tileZ = z;
								++toCurrentBorder->numberOfPoints;

								// All border points gathered?
								if(toCurrentBorder->numberOfPoints == expectedNumberOfPointsInCurrentBorder) {
									// The last point must match the first point; otherwise, the border check won't work.
									if(toCurrentBorder->points[0] != toCurrentBorder->points[expectedNumberOfPointsInCurrentBorder - 1]) {
										throw Text::SyntaxError("border not closed");
									}
									// Complete the geographical border. If more border points follow, they will trigger a
									//	syntax error while parsing the general border.
									currentState = State::inBorders;
								}
							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						case State::inBorder_political: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("pbp"))) {
								// PBP <x coordinate> <z coordinate>

								auto const x = Text::uInt2BfromDecimal(text);
								Text::skipWhitespace(text);
								auto const z = Text::uInt2BfromDecimal(text);
								if(400u <= x || 400u <= z) {
									throw Text::SyntaxError("invalid border point");
								}
								toCurrentBorder->points[toCurrentBorder->numberOfPoints].tileX = x;
								toCurrentBorder->points[toCurrentBorder->numberOfPoints].tileZ = z;
								++toCurrentBorder->numberOfPoints;

								// All border points gathered?
								if(toCurrentBorder->numberOfPoints == expectedNumberOfPointsInCurrentBorder) {
									// The last point must match the first point; otherwise, the border check won't work.
									if(toCurrentBorder->points[0] != toCurrentBorder->points[expectedNumberOfPointsInCurrentBorder - 1]) {
										throw Text::SyntaxError("border not closed");
									}
									// Complete the geographical border. If more border points follow, they will trigger a
									//	syntax error while parsing the general border.
									currentState = State::inBorders;
								}
							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						case State::inBorder_inCASPs: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("caspl"))) {
								// CASPL "<identifier>" <length>

								if(toCurrentNation->numberOfCASPs >= CASPsPerNationLimit) {
									throw Text::SyntaxError("too many CASP's");
								}
								auto & currentCASP = toCurrentNation->CASPs[toCurrentNation->numberOfCASPs];
								toCurrentZone = &currentCASP.border;

								// Read the name of the controlled airspace and assign the corresponding dataset.
								auto const CASPsName = Text::readIdentifier(text);
								if(lengthOf(CASPsName) > CASPNameLimit) {
									throw Text::SyntaxError("CASP name too long");
								}
								Memory::copy(toBeginningOf(currentCASP.name), CASPsName.toBeginning, CASPsName.toEnd);
								// No need to append a terminating zero since everything is zeroed by default.

								// Read the expected number of border points. TODO: is this number evaluated by TFX?
								Text::skipWhitespace(text);
								auto const CASPsLength = Text::uInt2BfromDecimal(text);
								if(pointsPerZoneLimit < CASPsLength) {
									throw Text::SyntaxError("CASP too long");
								}
								expectedNumberOfPointsInCurrentBorder = CASPsLength;

								currentState = State::inBorder_inCASP;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("end_casp"))) {
								// END_CASP

								currentState = State::inBorders;

							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						case State::inBorder_inCASP: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("cp"))) {
								// CP <x coordinate> <z coordinate>

								if(toCurrentZone->numberOfPoints >= expectedNumberOfPointsInCurrentBorder) {
									throw Text::SyntaxError("CASP too long");
								}

								auto const x = Text::uInt2BfromDecimal(text);
								Text::skipWhitespace(text);
								auto const z = Text::uInt2BfromDecimal(text);
								if(400u <= x || 400u <= z) {
									throw Text::SyntaxError("invalid border point");
								}
								toCurrentZone->points[toCurrentZone->numberOfPoints].tileX = x;
								toCurrentZone->points[toCurrentZone->numberOfPoints].tileZ = z;
								++toCurrentZone->numberOfPoints;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("end_caspl"))) {

								if(toCurrentZone->numberOfPoints != expectedNumberOfPointsInCurrentBorder) {
									throw Text::SyntaxError("CASP too short");
								} else {

									// The last point must match the first point; otherwise, the border check won't work.
									if(toCurrentZone->points[0] != toCurrentZone->points[expectedNumberOfPointsInCurrentBorder - 1]) {
										throw Text::SyntaxError("border not closed");
									}
									++toCurrentNation->numberOfCASPs;
									// Complete the zone. If more border points follow, they will trigger a syntax error while
									//	parsing the general border.
									currentState = State::inBorder_inCASPs;
								}

							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						case State::inBorder_inNFZs: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("NFZl"))) {
								// NFZL "<identifier>" <length>

								if(toCurrentNation->numberOfNFZs >= NFZsPerNationLimit) {
									throw Text::SyntaxError("too many NFZ's");
								}
								auto & currentNFZ = toCurrentNation->NFZs[toCurrentNation->numberOfNFZs];
								toCurrentZone = &currentNFZ.border;

								// Read the name of the no-fly zone and assign the corresponding dataset.
								auto const NFZsName = Text::readIdentifier(text);
								if(lengthOf(NFZsName) > NFZNameLimit) {
									throw Text::SyntaxError("NFZ name too long");
								}
								Memory::copy(toBeginningOf(currentNFZ.name), NFZsName.toBeginning, NFZsName.toEnd);
								// No need to append a terminating zero since everything is zeroed by default.

								// Read the expected number of border points. TODO: is this number evaluated by TFX?
								Text::skipWhitespace(text);
								auto const NFZsLength = Text::uInt2BfromDecimal(text);
								if(pointsPerZoneLimit < NFZsLength) {
									throw Text::SyntaxError("NFZ too long");
								}
								expectedNumberOfPointsInCurrentBorder = NFZsLength;

								currentState = State::inBorder_inNFZ;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("end_nfz"))) {
								// END_NFZ

								currentState = State::inBorders;

							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						case State::inBorder_inNFZ: {

							if(Text::equalCaseInsensitive(currentToken, Text::range("np"))) {
								// NP <x coordinate> <z coordinate>

								if(toCurrentZone->numberOfPoints >= expectedNumberOfPointsInCurrentBorder) {
									throw Text::SyntaxError("CASP too long");
								}

								auto const x = Text::uInt2BfromDecimal(text);
								Text::skipWhitespace(text);
								auto const z = Text::uInt2BfromDecimal(text);
								if(400u <= x || 400u <= z) {
									throw Text::SyntaxError("invalid border point");
								}
								toCurrentZone->points[toCurrentZone->numberOfPoints].tileX = x;
								toCurrentZone->points[toCurrentZone->numberOfPoints].tileZ = z;
								++toCurrentZone->numberOfPoints;

							} else if(Text::equalCaseInsensitive(currentToken, Text::range("end_nfzl"))
								|| Text::equalCaseInsensitive(currentToken, Text::range("end_nflz")) // actual typo in TFX3
							) {
								// [END_NFZL|END_NFLZ]

								if(toCurrentZone->numberOfPoints != expectedNumberOfPointsInCurrentBorder) {
									throw Text::SyntaxError("CASP too short");
								} else {

									// The last point must match the first point; otherwise, the border check won't work.
									if(toCurrentZone->points[0] != toCurrentZone->points[expectedNumberOfPointsInCurrentBorder - 1]) {
										throw Text::SyntaxError("border not closed");
									}
									++toCurrentNation->numberOfNFZs;
									currentState = State::inBorder_inNFZs;
								}

							} else {
								throw Text::SyntaxError("unexpected token");
							}

						} break;
						default:
							UNREACHABLE;
					} // switch current state
				} // while end of text not reached

			} catch(Text::SyntaxError const toZeroTerminatedErrorDescription) {
				errors << "syntax error in borders file, line " << Text::countLinesIn(range(toTextsBeginning, text.toBeginning))
					   << ": " << toZeroTerminatedErrorDescription << '\n';
				throw Exception();
			}
		}

		Nationality Borders::nationalityOfAirspaceAt(
			Point3D const & point
		) const {
			for(auto toCurrentNation = toBeginningOf(nations); toCurrentNation < toEndOf(nations); ++toCurrentNation) {

				auto const numberOfBorderPoints = toCurrentNation->geographicalBorder.numberOfPoints;
				// Skip empty borders — these may occur for nations without geographical representation in the scenario, e.g.
				//	the U.S. or China.
				if(0u == numberOfBorderPoints) {
					continue;
				}

				if(isInBorder(point, range(toCurrentNation->geographicalBorder.points, numberOfBorderPoints))) {
					// The index in the nation array equals the integer value of the according nation's enumeration.
					return Nationality(toCurrentNation - toBeginningOf(nations));
				}

			} // for each nation

			// No border identified?
			return Nationality::neutral;
		}

		bool Borders::isInNoFlyZone(
			Point3D const & point
		) const {
			for(auto toCurrentNation = toBeginningOf(nations); toCurrentNation < toEndOf(nations); ++toCurrentNation) {

				for(auto toCurrentNoFlyZone = toBeginningOf(toCurrentNation->NFZs);
					toCurrentNoFlyZone < toBeginningOf(toCurrentNation->NFZs) + toCurrentNation->numberOfNFZs;
					++toCurrentNoFlyZone
				) {

					auto const border = range(toCurrentNoFlyZone->border.points, toCurrentNoFlyZone->border.numberOfPoints);
					if(isInBorder(point, border)) {
						return true;
					}

				} // for each no-fly zone

			} // for each nation

			// No no-fly zone identified?
			return false;
		}


	} // namespace ADF


} // namespace libTFX
