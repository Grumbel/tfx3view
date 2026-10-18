#pragma once
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/FileSystem.hpp"
#include "../libTFX/ADF INI.hpp"
struct SDL_Window;
namespace ThreeView {
	class GLES2Rasterizer : public libTFX::ADF::Rasterizer {
	public:
		GLES2Rasterizer(libTFX::FileSystem const & files, SDL_Window * window,
			UnsignedInt multisampleLevel, UnsignedInt textureFilter);
		~GLES2Rasterizer() NOEXCEPT;
		void onWindowResized();
		void onProjectionChanged(float zoomScale);
		void takeScreenshot();
		bool canRasterize();
		UnsignedInt screenWidth() const { return myW; }
		UnsignedInt screenHeight() const { return myH; }
		// Current 8×8 glyph height in pixels (scales with window).
		UnsignedInt fontCellHeight() const { return 8u * (myFontScale ? myFontScale : 1u); }
		Math::Point<float, 3> const projected(Math::Point<float, 3> const &) const;
		Math::Point<SignedInt, 2> const projectedToPixels(Math::Point<float, 3> const &) const;
		// threeDFile supplies [globaltextures] slots for useTexture(); may be null when only flat colours are needed.
		void beginPureRasterization(libTFX::ADF::TimeOfDay, bool nightVision, bool bgSky,
			libTFX::ADF::ThreeDFile const * threeDFile = nullptr);
		void switchToScenarioRasterization(float);
		void nextShape();
		void switchToCloudRasterization();
		void switchToTextRasterization();
		void completeRasterization();
		void useTexturePortion(UnsignedInt, UnsignedInt, UnsignedInt, UnsignedInt);
		void useTexture(UnsignedInt, bool);
		void textureColorIs(UnsignedInt1B, UnsignedInt1B, UnsignedInt1B, UnsignedInt1B);
		void rasterizePoint(Math::Point<float, 3> const &, UnsignedInt1B);
		void rasterizeLargePoint(Math::Point<float, 3> const &, UnsignedInt1B);
		void rasterizeFlatShadedLineSegment(Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B);
		void rasterizeDottedLineSegment(Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B, UnsignedInt1B);
		void rasterizeFlatShadedTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B);
		void rasterizeSemiTransparentFlatShadedTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B);
		void rasterizeGouraudShadedTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B, UnsignedInt1B, UnsignedInt1B);
		void rasterizeTexturedTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UV const &, UV const &, UV const &);
		void rasterizeFlatShadedQuad(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B);
		void rasterizeSemiTransparentFlatShadedQuad(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B);
		void rasterizeGouraudShadedQuad(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UnsignedInt1B, UnsignedInt1B, UnsignedInt1B, UnsignedInt1B);
		void rasterizeTexturedQuad(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, UV const &, UV const &, UV const &, UV const &);
		void rasterizeSphere(Math::Point<float, 3> const &, float, UnsignedInt1B);
		void rasterizeSemiTransparentSphere(Math::Point<float, 3> const &, float, UnsignedInt1B);
		void rasterizeDisc(Math::Point<float, 3> const &, Math::Vector<float, 3> const &, Math::Vector<float, 3> const &, UnsignedInt1B);
		void rasterizeSemiTransparentDisc(Math::Point<float, 3> const &, Math::Vector<float, 3> const &, Math::Vector<float, 3> const &, UnsignedInt1B);
		void rasterize(Range<ASCIICharacter const> const &, Math::Point<SignedInt, 2> const &, UnsignedInt1B, TextAlignment);
		void rasterizeUserMessage(Range<ASCIICharacter const> const &, Math::Point<SignedInt, 2> const &, TextAlignment);
	private:
		struct TextureCacheEntry {
			UnsignedInt8B	idAsInteger;
			UnsignedInt8B	portionAsInteger;
			bool			reinterpreted;
			UnsignedInt		glTexture;
			UnsignedInt		width;
			UnsignedInt		height;
			UnsignedInt		srcWidth;
			UnsignedInt		srcHeight;
			UnsignedInt		portionLeft;
			UnsignedInt		portionTop;
		};

		void ensurePrograms();
		void flushTriangles();
		void flushTexturedTriangles();
		void pushTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, float, float, float, float);
		void pushGouraudTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &,
			float ra, float ga, float ba, float rb, float gb, float bb, float rc, float gc, float bc, float alpha);
		void pushTexturedTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &,
			UV const &, UV const &, UV const &);
		void loadPaletteFor(libTFX::ADF::TimeOfDay, bool nightVision);
		char const * palettePathFor(libTFX::ADF::TimeOfDay, bool nightVision) const;
		void colorFromPalette(UnsignedInt1B, float &, float &, float &) const;
		TextureCacheEntry * findOrCreateTexture(libTFX::ADF::ThreeDFile::TextureSlot const & slot,
			UnsignedInt portionLeft, UnsignedInt portionTop, UnsignedInt portionW, UnsignedInt portionH,
			bool reinterpreted);
		void expandI8ToRGBA(Byte const * src, UnsignedInt srcW, UnsignedInt srcH,
			UnsignedInt left, UnsignedInt top, UnsignedInt w, UnsignedInt h,
			bool reinterpreted, UnsignedInt1B * rgbaOut) const;
		void expandTrueColorToRGBA(libTFX::ADF::TextureType type, Byte const * src,
			UnsignedInt srcW, UnsignedInt srcH,
			UnsignedInt left, UnsignedInt top, UnsignedInt w, UnsignedInt h,
			UnsignedInt1B * rgbaOut) const;
		void clearTextureCache();
		void ensureFont();
		void drawText2D(Range<ASCIICharacter const> const & text,
			Math::Point<SignedInt, 2> const & position,
			float r, float g, float b, float a,
			TextAlignment alignment);

		SDL_Window * myWindow;
		void * myGLContext;
		UnsignedInt myW, myH;
		float myZoom;
		float myTexColor[4];
		UnsignedInt myProgram;
		UnsignedInt myTexProgram;
		UnsignedInt myFontProgram;
		UnsignedInt myFontTex;
		UnsignedInt myVbo;
		UnsignedInt myFontScale;
		bool myReady, myNight;
		libTFX::FileSystem const * myFiles;
		libTFX::ADF::TimeOfDay myTimeOfDay;
		bool myPaletteLoaded;
		static UnsignedInt const maxV = 12288;
		float myPos[maxV * 3], myCol[maxV * 4];
		float myUV[maxV * 2];
		UnsignedInt myCount;
		UnsignedInt myTexCount;
		float myPalette[256][3];

		libTFX::ADF::ThreeDFile const * myTo3DFile;
		union {
			struct {
				UnsignedInt2B left, top, width, height;
			} asRectangle;
			UnsignedInt8B asInteger;
		} myCurrentTexturePortion;
		TextureCacheEntry * myBoundTexture;
		static UnsignedInt const maxCacheEntries = 256;
		TextureCacheEntry myTextureCache[maxCacheEntries];
		UnsignedInt myTextureCacheCount;
	};
}
