#pragma once
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/FileSystem.hpp"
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
		Math::Point<float, 3> const projected(Math::Point<float, 3> const &) const;
		Math::Point<SignedInt, 2> const projectedToPixels(Math::Point<float, 3> const &) const;
		void beginPureRasterization(libTFX::ADF::TimeOfDay, bool nightVision, bool bgSky);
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
		void ensureProgram();
		void flushTriangles();
		void pushTriangle(Math::Point<float, 3> const &, Math::Point<float, 3> const &, Math::Point<float, 3> const &, float, float, float, float);
		void loadPaletteFrom(libTFX::FileSystem const &);
		void colorFromPalette(UnsignedInt1B, float &, float &, float &) const;
		SDL_Window * myWindow;
		void * myGLContext;
		UnsignedInt myW, myH;
		float myZoom;
		float myTexColor[4];
		UnsignedInt myProgram, myVbo;
		bool myReady, myNight;
		static UnsignedInt const maxV = 12288;
		float myPos[maxV * 3], myCol[maxV * 4];
		UnsignedInt myCount;
		float myPalette[256][3];
	};
}
