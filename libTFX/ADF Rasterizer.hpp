namespace libTFX {


	namespace ADF {


		// Interface for a rasterizer TFX uses for drawing to the screen. One could also call it a 'renderer', but since TFX
		//	processes all vertices in software, this interface doesn't do anything but projection, rasterization and texture
		//	mapping. There is no depth / stencil buffering or any other transformation.
		// This interface is mostly used by shapes, but components like the font rendering system and the HUD system use it,
		//	too.
		struct Rasterizer
			: NonCopyAssignable
		{

			// A unique identifier for a texture. Since TFX texture file names are limited to eight characters, this is not a
			//	whole bunch of information to manage, and the ID is in fact just an eight-character array.
			union TextureIdentifier {
				ASCIICharacter	asCharacters[8];
				// Alias the ASCII representation with a 64-bit integer. This permits comparisons (for sorting and searching) to
				//	be done in a single integer instruction instead of many branch instructions a string comparison required.
				UnsignedInt8B	asInteger;

				static // named constructor
				TextureIdentifier const from(
					Range<ASCIICharacter const> const & name
				);

				// Checks whether the identifier is empty.
				bool isEmpty() const;

			};


			// The maximal number of points per dotted line segment.
			static UnsignedInt const maximalNumberOfDotsPerLineSegment = 64u;
			static UnsignedInt const minimalNumberOfDotsPerLineSegment =  1u;


			// A texture coordinate. TFX's coordinates are usually in the range of [0/0, 255/192]; but when duplicating texture
			//	portions, or when using AGP-accelerated textures, values in the range of [0/0, 380/380] may occur.
			// The coordinates address pixel centers (so you might have to add a half-pixel offset if you render using Direct3D
			//	< 10).
			struct UV {
				UnsignedInt2B u;
				UnsignedInt2B v;
			};


			// Projects the given point from eye space to pixel coordinates with their origin in the top-left corner.
			Math::Point<SignedInt, 2> const projectedToPixels(
				Math::Point<float, 3> const &
			) const;

			// Sets a color which is modulated with textured primitives.
			// Used to color RGB textures like signal lights or to fade textures, e.g. for fading smoke puffs.
			void textureColorIs(
				UnsignedInt1B red,
				UnsignedInt1B green,
				UnsignedInt1B blue,
				UnsignedInt1B coverage
			);

			void useTexture(
				UnsignedInt	itsIndex,
				bool		isReinterpreted
			);

			// Selects a rectangular portion of a texture for rendering.
			// TAW uses this technique to tile portions of a texture atlas, e.g. to select a single window from a texture and
			//	duplicate it over a whole building.
			void useTexturePortion(
				UnsignedInt uMin,
				UnsignedInt vMin,
				UnsignedInt width,
				UnsignedInt height
			);

			void rasterizePoint(
				Math::Point<float, 3> const &	xyz,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeLargePoint(
				Math::Point<float, 3> const &	xyz,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeFlatShadedLineSegment(
				Math::Point<float, 3> const &	a,
				Math::Point<float, 3> const &	b,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeDottedLineSegment(
				Math::Point<float, 3> const &	a,
				Math::Point<float, 3> const &	b,
				UnsignedInt1B					numberOfDots,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeFlatShadedTriangle(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeSemiTransparentFlatShadedTriangle(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeGouraudShadedTriangle(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				UnsignedInt1B					asColorPaletteIndex,
				UnsignedInt1B					bsColorPaletteIndex,
				UnsignedInt1B					csColorPaletteIndex
			);
			void rasterizeTexturedTriangle(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				UV const &						asUV,
				UV const &						bsUV,
				UV const &						csUV
			);
			void rasterizeFlatShadedQuad(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				Math::Point<float, 3> const &	d,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeSemiTransparentFlatShadedQuad(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				Math::Point<float, 3> const &	d,
				UnsignedInt1B					colorsPaletteIndex
			);
			void rasterizeGouraudShadedQuad(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				Math::Point<float, 3> const &	d,
				UnsignedInt1B					asColorPaletteIndex,
				UnsignedInt1B					bsColorPaletteIndex,
				UnsignedInt1B					csColorPaletteIndex,
				UnsignedInt1B					dsColorPaletteIndex
			);
			void rasterizeTexturedQuad(
				Math::Point<float, 3> const &	a, // clockwise
				Math::Point<float, 3> const &	b,
				Math::Point<float, 3> const &	c,
				Math::Point<float, 3> const &	d,
				UV const &						asUV,
				UV const &						bsUV,
				UV const &						csUV,
				UV const &						dsUV
			);
			void rasterizeSphere(
				Math::Point<float, 3> const &	xyz,
				float							radius,
				UnsignedInt1B					color
			);
			void rasterizeSemiTransparentSphere(
				Math::Point<float, 3> const &	xyz,
				float							radius,
				UnsignedInt1B					color
			);
			void rasterizeDisc(
				Math::Point<float, 3> const &	xyz,
				Math::Vector<float, 3> const &	xAxis,
				Math::Vector<float, 3> const &	yAxis,
				UnsignedInt1B					color
			);
			void rasterizeSemiTransparentDisc(
				Math::Point<float, 3> const &	xyz,
				Math::Vector<float, 3> const &	xAxis,
				Math::Vector<float, 3> const &	yAxis,
				UnsignedInt1B					color
			);

			// Clears all render states so they don't interfere with the next shape to be rendered.
			void nextShape();

			enum TextAlignment {
				center,
				left,
				topLeft,
				top,
				topRight,
				right,
				bottomRight,
				bottom,
				bottomLeft
			};

			void rasterize(
				Range<ASCIICharacter const> const &	text,
				Math::Point<SignedInt, 2> const &	position,
				UnsignedInt1B						paletteIndex,
				TextAlignment						alignment
			);
			void rasterizeUserMessage(
				Range<ASCIICharacter const> const &	text,
				Math::Point<SignedInt, 2> const &	position,
				TextAlignment						alignment
			);

		}; // struct Rasterizer


		struct ShapeRasterizeJob;
		class ThreeDFiles;
		template <
			bool printDebugOutput
		> void rasterize(
			Rasterizer &					rasterizer,					// uniform out
			ShapeRasterizeJob const *		toNextJob,					// in
			ShapeRasterizeJob const * const	toEndOfJobs,				// in
			ThreeDFiles &					threeDFilesPerTimeOfDay,	// uniform in
			TimeOfDay						timeOfDay					// uniform in
		);


	} // namespace ADF


	// Draws the place names from "lev\campaign.trg". The renderer must be in text mode.
	void drawTargetNames(
		ADF::Rasterizer &					rasterizer,
		Point3D const &						eyesPosition,
		Math::Similarity<float, 3> const &	worldToView,
		Length								terrainsTileSidelength,
		UnsignedInt							viewingRangeInTiles,
		Target const *						toTargets,
		Target const *						toEndOfTargets
	);


} // namespace libTFX