#if defined COMPILED_BY_VISUAL_CPP
#	define RESTRICT __restrict
#elif defined COMPILED_BY_CLANG
#	define RESTRICT // Not yet supported? Strange warnings :(
#else
#	error TODO
#endif



namespace ThreeView {


	class D3D9Rasterizer
		: public libTFX::ADF::Rasterizer
	{
	public:

		// Initializes Direct3D 9 for rendering to the given window.
		D3D9Rasterizer(
			libTFX::FileSystem const &	files,
			WinAPI::WindowHandle		outputWindow,
			UnsignedInt					multisampleLevel,	// 0 for highest available
			UnsignedInt					textureFilter		// 0 for best available; 1 for trilinear; n for n-times anisotropic
		);

		void onWindowResized();

		void onProjectionChanged(
			float zoomScale
		);

		void takeScreenshot();

		// Checks whether the renderer can currently render. If not, the caller should retry later.
		// For special cases like focus changes, or Vista's secure desktop popping up.
		bool canRasterize();

		// Projects the given point from eye space to screen space.
		Math::Point<float, 3> const projected(
			Math::Point<float, 3> const &
		) const;

		// Projects the given point from eye space to pixel coordinates with their origin in the top-left corner.
		Math::Point<SignedInt, 2> const projectedToPixels(
			Math::Point<float, 3> const &
		) const;

		// Prepares for the GPU for rendering the next frame.
		// Terrain states (like fog colors) will not yet be set (because you may want to draw the sky first). Call
		//	'switchToScenarioRasterization()' to set them.
		void beginPureRasterization(
			libTFX::ADF::TimeOfDay			timeOfDay,
			bool							isNightVisionEnabled,
			bool							backgroundColorMustBeSky,
			libTFX::ADF::ThreeDFile const &	threeDFile
		);

		// Switches from pure rasterization (as it is required for showrooms and for the sky) to scenario rasterization (e.g. by
		//	activating fog).
		void switchToScenarioRasterization(
			float viewingRangeInUnits
		);

		// Clears all render states so they don't interfere with the next shape to be rendered.
		void nextShape();

		void switchToCloudRasterization();

		void switchToTextRasterization();

		// Completes the current frame and sends it to the monitor.
		void completeRasterization();

		void useTexturePortion(
			UnsignedInt uMin,
			UnsignedInt vMin,
			UnsignedInt width,
			UnsignedInt height
		);

		void useTexture(
			UnsignedInt	itsGlobalIndex,
			bool		isReinterpreted
		);

		// Sets a color (given in 8-bit sRGBC) which is modulated with textured triangles. The implicit default color is
		//	opaque white.
		// Used to color textures like signal lights.
		void textureColorIs(
			UnsignedInt1B red,
			UnsignedInt1B green,
			UnsignedInt1B blue,
			UnsignedInt1B coverage
		);

		void rasterizePoint(
			Math::Point<float, 3> const &	xyz,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeLargePoint(
			Math::Point<float, 3> const &	xyz,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeFlatShadedLineSegment(
			Math::Point<float, 3> const &	a,
			Math::Point<float, 3> const &	b,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeDottedLineSegment(
			Math::Point<float, 3> const &	a,
			Math::Point<float, 3> const &	b,
			UnsignedInt1B					numberOfDots,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeFlatShadedTriangle(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeSemiTransparentFlatShadedTriangle(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeGouraudShadedTriangle(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			UnsignedInt1B					asColorPaletteIndex,
			UnsignedInt1B					bsColorPaletteIndex,
			UnsignedInt1B					csColorPaletteIndex
		) RESTRICT;

		void rasterizeTexturedTriangle(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			UV const &						asUV,
			UV const &						bsUV,
			UV const &						csUV
		) RESTRICT;

		void rasterizeFlatShadedQuad(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			Math::Point<float, 3> const &	d,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeSemiTransparentFlatShadedQuad(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			Math::Point<float, 3> const &	d,
			UnsignedInt1B					colorsPaletteIndex
		) RESTRICT;

		void rasterizeGouraudShadedQuad(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			Math::Point<float, 3> const &	d,
			UnsignedInt1B					asColorPaletteIndex,
			UnsignedInt1B					bsColorPaletteIndex,
			UnsignedInt1B					csColorPaletteIndex,
			UnsignedInt1B					dsColorPaletteIndex
		) RESTRICT;

		void rasterizeTexturedQuad(
			Math::Point<float, 3> const &	a, // clockwise
			Math::Point<float, 3> const &	b,
			Math::Point<float, 3> const &	c,
			Math::Point<float, 3> const &	d,
			UV const &						asUV,
			UV const &						bsUV,
			UV const &						csUV,
			UV const &						dsUV
		) RESTRICT;

		void rasterizeSphere(
			Math::Point<float, 3> const &	xyz,
			float							radius,
			UnsignedInt1B					color
		) RESTRICT;

		void rasterizeSemiTransparentSphere(
			Math::Point<float, 3> const &	xyz,
			float							radius,
			UnsignedInt1B					color
		) RESTRICT;

		void rasterizeDisc(
			Math::Point<float, 3> const &	xyz,
			Math::Vector<float, 3> const &	xAxis,
			Math::Vector<float, 3> const &	yAxis,
			UnsignedInt1B					color
		) RESTRICT;

		void rasterizeSemiTransparentDisc(
			Math::Point<float, 3> const &	xyz,
			Math::Vector<float, 3> const &	xAxis,
			Math::Vector<float, 3> const &	yAxis,
			UnsignedInt1B					color
		) RESTRICT;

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

		// Draws the dark overlay which is used in the 'end mission' screen.
		void darkOverlay();

		// Draws a semi-transparent white full-screen quad with the given coverage, simulating the flight through a cloud layer.
		void drawCloud(
			float coverage,
			float zoomScale
		);

		bool drawWireframe; // TODO: quite ugly
	private:

		// A rectangular portion of a texture. Required to handle the 0083 instruction.
		union TexturePortion {
			struct Rectangle {
				UnsignedInt2B	left;
				UnsignedInt2B	top;
				UnsignedInt2B	width;
				UnsignedInt2B	height;
			}				asRectangle;
			// Alias the rectangle representation with a 64-bit integer. This permits comparisons (for sorting and searching) to
			//	be done in a single integer instruction instead of four 16-bit comparisons.
			UnsignedInt8B	asInteger;
		};

		// Unique identifier for the portion of a texture.
		struct TexturePortionIdentification {
			TextureIdentifier	id;
			TexturePortion		portion;

			bool operator < (
				TexturePortionIdentification const & reference
			) const {
				if(id.asInteger < reference.id.asInteger) {
					return true;
				} else if(id.asInteger > reference.id.asInteger) {
					return false;
				} else { // equals
					return portion.asInteger < reference.portion.asInteger;
				}
			}
			bool operator == (
				TexturePortionIdentification const & reference
			) const {
				return (id.asInteger == reference.id.asInteger) && (portion.asInteger == reference.portion.asInteger);
			}

		};

		libTFX::FileSystem const &		myFiles;
		D3D9::D3D						myD3D;
		D3D9::GPU						myGPU;
		// The best texture filter the GPU supports.
		UnsignedInt const				myFilterLevel;
		D3DTEXTUREFILTERTYPE const		myMinificationFilter;
		D3DTEXTUREFILTERTYPE const		myMagnificationFilter;
		// Fonts cannot be easily enlarged because linear filtering would cause severe bleeding. The hardware must support point
		//	filtering for this feature.
		bool const						amSupportingPointFilter;
		// Whether the GPU supports sRGB-correct rendering.
		bool const						amSupportingLinearShading;
		Windows::WindowDimensions		myScreenSize;
		// Back in 1997, when games were run in 800×600 resolution, single pixels could be spotted easily. Today, however,
		//	pixels have become significandly smaller. Therefore, scale points to screen_height ÷ 600_pixels; they will then have
		//	similar size to points in original TFX. (The screen height is chosen because monitor's heights have been almost
		//	constant over the past decades while they grew wider and wider.)
		float							myPixelSize;
		// The matrix which projects eye space coordinates to homogeneous right-handed screen space.
		Math::Matrix4x4<float>			myProjection;
		// The scale factor for text must be an integer for reasons of texture layout.
		UnsignedInt						myFontScaleFactor;
		// Shaders.
		D3D9::VertexShader				myVertexShader;
		D3D9::PixelShader				myColoredPixelShader;
		D3D9::PixelShader				myTexturedPixelShader;
		D3D9::PixelShader				myWireframePixelShader;
		D3D9::PixelShader				myFontPixelShader;
		// A 128×64 premultiplied 'D3DFMT_A8R8G8B8' texture with the default font characters, 8×8 pixels each. The first of 128
		//	ASCII characters can be found in the top-left.
		// Using an RGBA texture is actually a big waste of space since there are only three colors in the texture: opaque
		//	black, opaque white, and transparency. However, very few video cards support 'D3DFMT_L4A4', and 32-bit ARGB is the
		//	only format which can be assumed present on any hardware.
		D3D9::Texture					myFontTexture;
		// The current color palette. Defines the colors of nearly everything drawn; from flat-shaded polygons to textures.
		Graphics::BGRC					myColorPalette[256];
		Graphics::BGRC					myTextureColor;
		// The texture cache. Maps a texture ID and the corresponding portion to GPU data.
		struct TextureCache {

			// Textures are identified by their identifier (an 8-byte value) and their portion (another 8-byte value, as there
			//	can be multiple portions of the same texture). Most often, there are about 100 textures in the cache.
			// 100 elements is roughly the break-even point of linear vs binary search on integers. As there are multiple
			//	integer comparisons to find a texture portion, and the corresponding values are huge (16 B total), binary search
			//	is clearly superiour.
			// Binary search will thrash our caches and prefetching, so there is also no point in seperating IDs from texture
			//	data.
			struct Slot {
				TexturePortionIdentification	id;
				// A texture portion, loaded to Direct3D as premultiplied B8G8R8C8 in sRGB color space.
				//	• Color palettes are not supported by modern hardware, so an RGBA format must be used. Using premultiplied
				//	  blending avoids color bleeding on chroma keying. BGRC must be used because it's the most widely supported
				//	  32-bit format on Direct3D 9-level cards (its actual name is 'A8R8G8B8', but this terminology inverts the
				//	  channel order).
				//	• Since there are two palette-dependent interpretations of texture maps, two texture objects must be kept.
				//	• Sometimes, even true color textures are drawn re-interpretedly (TFX3's clouds are a good example of that).
				//	  The purpose of this is unknown; but in this case the re-interpreted texture should look just like the
				//	  original. Therefore, if no reinterpretation is given, it just points to the original.
				IDirect3DTexture9 *				toTexture;
				IDirect3DTexture9 *				toReinterpretation;

				// Required for binary search.
				friend bool operator < (
					Slot const &						 a,
					TexturePortionIdentification const & b
				) {
					return a.id < b;
				}
				friend bool operator < (
					TexturePortionIdentification const & a,
					Slot const &						 b
				) {
					return a < b.id;
				}

			};

			// There is no handling of overwrites, i.e. when there are more textures in use than the cache has slots, this is a
			//	critical exception. Therefore, it must be sufficiently large.
			RangeWithCapacity<Slot, 512u> slots;

			~TextureCache() NOEXCEPT;

		}								myTextureCache;
		// The current texture portion, as selected by shape's 0083 opcode.
		TexturePortion					myCurrentTexturePortion;
		// Name and portion of the last texture, and whether it was reinterpreted. Used to save texture state changes.
		TextureIdentifier				myLastTexturesID;
		bool							myWasLastTextureReinterpreted;
		TexturePortion					myLastTexturesPortion;
		// Last time of day so the palette is only switched if necessary.
		libTFX::ADF::TimeOfDay			myTimeOfDay;
		bool							myIsNightVisionEnabled;

		libTFX::ADF::ThreeDFile const *	myTo3DFile;

		// Initializes render states which are used for all rendering steps; i.e. linear color space rendering.
		void setOmnipresentRenderStates();

		// Returns the texture of the given name, portion and type. If it is not yet cached, it is loaded from disk.
		TextureCache::Slot const & findTextureInCache(
			libTFX::ADF::ThreeDFile::TextureSlot const &	itsSlot,
			TexturePortion const &							itsPortion
		);

		// Replaces the current palette with a new one for the given time of day, Moon and night vision presets.
		// This will cause all textures to be re-loaded from disk.
		INLINE_CODE // called just once
		void switchPalette(
			libTFX::ADF::TimeOfDay	timeOfDay,
			bool					isNightVisionEnabled
		);

		// TFX was developed at a time when GPUs were used for rasterization only. Therefore, its rendering approach is not
		//	efficient on modern hardware: each vertex is transformed on the CPU and each primitive is sent to the GPU in a
		//	distinct draw call.
		// To render efficiently on modern hardware, batching is fundamental — as many primitives as possible are gathered and
		//	sent to the GPU in a single common draw call. This will typically improve performance by two orders of magnitude.
		// However, since there is no depth buffering, batching is limited to subsequent geometry of the same topology and
		//	material type.
		// In order to maximize batching performance, state changes must be reduced to a minimum. Therefore, all primitives
		//	(points, line segments, triangles; flat-shaded, Gouraud-shaded, textured) will use the same vertex format and the
		//	same shader. This eliminates the need to manage six or more parallel batches and allows similar primitives (e.g.
		//	flat-shaded triangles and Gouraud-shaded triangles) to be drawn in the same pass.

		// A shaded vertex as it is sent to the GPU. Can be used for flat shading as well as for Gouraud shading, and for
		//	transparent as well as for solid geometry.
		struct Vertex {
			Math::Point<float, 3>	xyz;
			Graphics::BGRC			color;
			float					u;
			float					v;
		};

		enum Material {
			flatOrGouraudShadedSolid,		// flat shading and Gouraud shading can be treated equally
			flatOrGouraudShadedBlended,
			texturedSolid,
			texturedBlended,				// blended texturing is considerably slower, so it should be treated seperately
			wireframe,
			_number							// forces a state change
		};
		Material						myMaterialState;

		enum PointSize {
			normal,							// point size equals 'myPixelSize'
			large,							// twice the normal size
			_number_						// forces a state change
		};
		PointSize						myPointSizeState;

#		if defined _DEBUG
			UnsignedInt						_stats_numPoints;
			UnsignedInt						_stats_numLineSegments;
			UnsignedInt						_stats_numTriangles;
			UnsignedInt						_stats_numDiscs;
			UnsignedInt						_stats_numSpheres;
			UnsignedInt						_stats_numMaterialChanges;
			UnsignedInt						_stats_numTopologyChanges;
			UnsignedInt						_stats_numTextureChanges;
			UnsignedInt						_stats_numDrawCalls;
#		endif

		// Switches the render state and flushes the current batch, if necessary.
		void switchTo(
			Material
		);
		void switchTo(
			PointSize
		);

		// The actual sphere drawing function, to which opaque and semi-transparent spheres are forwarded after their colors are
		//	computed.
		// The caller must have switched to the correct render state according to whether the disc is solid or semi-transparent.
		void rasterizeSphere(
			Math::Point<float, 3> const &	xyz,
			float							radius,
			Graphics::BGRC					color
		);

		// The actual disc drawing function, to which opaque and semi-transparent discs are forwarded after their colors are
		//	computed.
		void rasterizeDisc(
			Math::Point<float, 3> const &	xyz,
			Math::Vector<float, 3> const &	xAxis,
			Math::Vector<float, 3> const &	yAxis,
			Graphics::BGRC					color
		);


		// Graphical primitives are first pumped into the rasterizer by shape interpretation. The rasterizer tracks internal
		//	state to minimize state changes. Actual drawing is deferred to when shape interpretation has finished.
		// The primary reason for this is locality. Other side effects of the data-oriented design are less internal state and
		//	more compact text. One can expect about 5 % performance improvement from that.
		//
		//		shape interpreter:
		//		   .3 bytecode
		//				|
		//				V
		//		   rasterizer:
		//		texture resources,
		//		 state management
		//				|
		//				V
		//		   command list

		// A Direct3D command to be performed. This is most often a draw call or a change of state, texture, or shader.
		enum Command : UnsignedInt1B {
			end,					// end of the command list (see http://en.wikipedia.org/wiki/Sentinel_value)
			setPointSize_normal,
			setPointSize_large,
			setFillMode_solid,
			setFillMode_wireframe,
			setPixelShader_wireframe,
			setPixelShader_colored,
			setPixelShader_textured,
			setAlpha_on,
			setAlpha_off,
			setTexture,				// + IDirect3DTexture9 *
			setTexturePortion,		// + float[4]
			drawPoint,				// + Vertex
			drawLineSegment,		// + Vertex[2]
			drawTriangle,			// + Vertex[3]
			draw16sidedPolygon		// + Vertex[16]
		};

		// The command list.
		RangeWithCapacity<Command, 2048>	myCommands;
		// Additional data for commands. This is most often vertices, texture pointers, or constant data.
		// EF2000's "an_225.3" draws almost 200 discs with gear out, totalling about than 100 KiB in vertices.
		RangeWithCapacity<Byte, 110000>		myCommandParameters;

		void enqueuePointSize_normal();

		void enqueuePointSize_large();

		void enqueueFilling_solid();

		void enqueueFilling_wireframe();

		void enqueueShader_wireframe();

		void enqueueShader_colored();

		void enqueueShader_textured();

		void enqueueBlending_transparent();

		void enqueueBlending_opaque();

		void enqueueTexture(
			IDirect3DTexture9 &	texture
		);

		void enqueueTexturePortion(
			float const reciprocalWidth,
			float const reciprocalHeight,
			float const offsetX,
			float const offsetY
		);

		// The returned pointer must be filled with the point's four vertices.
		Vertex * enqueuePoint();

		// The returned pointer must be filled with the line segment's two vertices.
		Vertex * enqueueLineSegment();

		// The returned pointer must be filled with the quad's three vertices.
		Vertex * enqueueTriangle();

		// The returned pointer must be filled with the quad's four vertices.
		Vertex * enqueueQuad();

		// Required for disks and spheres. The returned pointer must be filled with the polygon's 16 vertices.
		Vertex * enqueue16sidedPolygon();

		// Executes and clears the command list.
		void runCommandList();

	};


} // namespace ThreeView