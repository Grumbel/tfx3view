namespace libTFX {


	namespace ADF {


		// In TFX3, 'borders.txt' defines geological and political borders, no-fly zones and controlled airspace of all nations
		//	in the scenario. It is crucial to classify the nationality of a given point in the scenario.
		class Borders {
		public:

			// Constructor. Loads the given borders file.
			explicit Borders(
				Range<ASCIICharacter const> itsFile
			);

			Nationality nationalityOfAirspaceAt(
				Point3D const & point
			) const;

			bool isInNoFlyZone(
				Point3D const & point
			) const;

		private:

			// Limits on file content. These are used to verify file integrity and to pre-allocate memory.
			static Number const pointsPerBorderLimit = 38;	// taken from TFX3
			static Number const pointsPerZoneLimit = 5;		// all zones are rectangular, some triangular
			static Number const CASPNameLimit = 17;			// taken from TFX3 ("Military Northern" in Saudi Arabia)
			static Number const NFZNameLimit = 7;			// taken from TFX3 ("Medinah" in Saudi Arabia)
			static Number const CASPsPerNationLimit = 6;	// taken from TFX3
			static Number const NFZsPerNationLimit = 2;		// taken from TFX3
			static Number const AWACSPerNationLimit = 4;	// without reason
			static Number const JSTARSPerNationLimit = 4;	// without reason


			struct Point {
				UnsignedInt2B tileX;
				UnsignedInt2B tileZ;

				bool operator != (
					Point const & reference
				) const {
					return tileX != reference.tileX || tileZ != reference.tileZ;
				}

			};


			// According to documentation in 'borders.txt',
			//		"Borders are defined as a countries area in which ac of any other allegiance  will be intercepted and asked
			//		 to leave, (if peace exists between the 2 countries), or will be shot down, (if any kind of tension or
			//		 hostilities exist between the 2 countries)."
			struct Border {
				// The points in the border are given clockwise. The last point of a border always equals the first point
				//	(which makes it easier to set up the line segments that make up the border line).
				UnsignedInt		numberOfPoints;
				Point			points[pointsPerBorderLimit];
			};


			// In contrast to borders, which are complex polygons of up to 38 vertices, controlled airspace and no-fly zones are
			//	just simple triangular or rectangular border lines. They are encapsulated here as "zones".
			struct Zone {
				UnsignedInt		numberOfPoints;
				Point			points[pointsPerZoneLimit];
			};


			// Controlled airspace. According to documentation in 'borders.txt',
			//		"[Controlled airspace] is defined as an area in which ac of any other allegiance will be intercepted, asked
			//		 to leave (twice), and shot down, (in peacetime or war).
			//		 Or if the ac is the same allegiance would (in peacetime and war), be intercepted, escorted by 2 ac of that
			//		 country."
			struct CASP {
				ASCIICharacter	name[CASPNameLimit + 1]; // zero-terminated
				Zone			border;
			};


			// No-fly zone. According to doccumentation in 'borders.txt',
			//		"[No-fly zone] is defined as an area in which ac of any allegiance will be intercepted, asked to leave
			//		 (once), and then shot down, (in peacetime or war) by ac of that country."
			struct NFZ {
				ASCIICharacter	name[NFZNameLimit + 1]; // zero-terminated
				Zone			border;
			};


			// Gathers all border data on a specific nation.
			struct Nation {
				UnsignedInt		maximalNumberOfAWACS;
				UnsignedInt		maximalNumberOfJSTARS;
				Border			geographicalBorder;
				Border			politicalBorder;
				UnsignedInt		numberOfCASPs;
				CASP			CASPs[CASPsPerNationLimit];
				UnsignedInt		numberOfNFZs;
				NFZ				NFZs[NFZsPerNationLimit];
			};


			static // instance-independent
			bool isInBorder(
				Point3D const &				point,
				Range<Point const> const &	border
			);

			// Per-nation border data. Since there are nations which cannot be reached in the scenarion (e.g. US and UK) and
			//	even nations without any occurance in the scenario (e.g. Russia and China), many of the entries will be empty,
			//	i.e. no border lines, no CASP's or NFZ's, no AWACS or JSTAR's.
			Nation nations[Nationality::_number_];
		};


	} // namespace ADF


} // namespace libTFX