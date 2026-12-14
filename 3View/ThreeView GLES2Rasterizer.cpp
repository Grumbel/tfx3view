#include "../framework/framework.hpp"
#include "../framework/Math.hpp"
#include "../framework/output streams.hpp"
#include "../libTFX/libTFX.hpp"
#include "../libTFX/COL.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"
#include "ThreeView GLES2Rasterizer.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengles2.h>
#include <cmath>
#include <cstring>
#include <vector>
#include <cstdio>

extern ASCIIStreamWriter out;
extern ASCIIStreamWriter errors;

namespace ThreeView {
namespace {
	// Eye-space TFX (+Z in front). Match D3D9 onProjectionChanged:
	//   zoomScaleX = zoom * height/width, zoomScaleY = zoom
	//   clip = (zoomX * x, -zoomY * y, z - near, z) → NDC xy = (zoomX*x/z, -zoomY*y/z)
	// Perspective divide in the GPU gives correct UV interpolation (unlike CPU-projected verts).
	char const * vsFlat =
		"uniform vec2 uZoom;\n"
		"attribute vec3 aPos;\nattribute vec4 aCol;\nvarying vec4 vCol;\n"
		"void main(){\n"
		"  float z = max(aPos.z, 0.05);\n"
		"  gl_Position = vec4(uZoom.x * aPos.x, -uZoom.y * aPos.y, z - 0.05, z);\n"
		"  vCol = aCol;\n"
		"}\n";
	char const * fsFlat =
		"precision mediump float;\nvarying vec4 vCol;\n"
		"void main(){gl_FragColor=vCol;}\n";
	char const * vsTex =
		"uniform vec2 uZoom;\n"
		"attribute vec3 aPos;\nattribute vec4 aCol;\nattribute vec2 aUV;\n"
		"varying vec4 vCol;\nvarying vec2 vUV;\n"
		"void main(){\n"
		"  float z = max(aPos.z, 0.05);\n"
		"  gl_Position = vec4(uZoom.x * aPos.x, -uZoom.y * aPos.y, z - 0.05, z);\n"
		"  vCol = aCol;\n"
		"  vUV = aUV;\n"
		"}\n";
	char const * fsTex =
		"precision mediump float;\nvarying vec4 vCol;\nvarying vec2 vUV;\n"
		"uniform sampler2D uTex;\n"
		"void main(){vec4 t=texture2D(uTex,vUV);gl_FragColor=t*vCol;}\n";
	// Pixel-space orthographic text (origin top-left). aPos.xy = pixel coords.
	char const * vsFont =
		"uniform vec2 uScreen;\n"
		"attribute vec2 aPos;\nattribute vec4 aCol;\nattribute vec2 aUV;\n"
		"varying vec2 vUV;\nvarying vec4 vCol;\n"
		"void main(){\n"
		"  vec2 ndc = vec2(aPos.x / uScreen.x * 2.0 - 1.0, 1.0 - aPos.y / uScreen.y * 2.0);\n"
		"  gl_Position = vec4(ndc, 0.0, 1.0);\n"
		"  vUV = aUV; vCol = aCol;\n"
		"}\n";
	char const * fsFont =
		"precision mediump float;\nvarying vec2 vUV;\nvarying vec4 vCol;\n"
		"uniform sampler2D uFont;\n"
		"void main(){\n"
		"  float a = texture2D(uFont, vUV).a;\n"
		"  gl_FragColor = vec4(vCol.rgb, vCol.a * a);\n"
		"}\n";

	UnsignedInt compileShader(UnsignedInt type, char const * src) {
		UnsignedInt s = glCreateShader(type);
		glShaderSource(s, 1, &src, nullptr);
		glCompileShader(s);
		GLint ok = 0;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if (!ok) {
			char log[512];
			glGetShaderInfoLog(s, 512, nullptr, log);
			errors << "GLES2 shader compile: " << log << "\n";
		}
		return s;
	}
	UnsignedInt linkProgram(char const * vs, char const * fs) {
		UnsignedInt p = glCreateProgram();
		UnsignedInt v = compileShader(GL_VERTEX_SHADER, vs);
		UnsignedInt f = compileShader(GL_FRAGMENT_SHADER, fs);
		glAttachShader(p, v);
		glAttachShader(p, f);
		glBindAttribLocation(p, 0, "aPos");
		glBindAttribLocation(p, 1, "aCol");
		glBindAttribLocation(p, 2, "aUV");
		glLinkProgram(p);
		GLint ok = 0;
		glGetProgramiv(p, GL_LINK_STATUS, &ok);
		if (!ok) {
			char log[512];
			glGetProgramInfoLog(p, 512, nullptr, log);
			errors << "GLES2 program link: " << log << "\n";
		}
		glDeleteShader(v);
		glDeleteShader(f);
		return p;
	}

	// D3D9-equivalent projection (see onProjectionChanged).
	// zoomScaleX = zoom * h/w, zoomScaleY = zoom; NDC after divide by z.
	void projectEye(Math::Point<float,3> const & e, float zoom, UnsignedInt w, UnsignedInt h,
	                float & ndcX, float & ndcY, float & ndcZ) {
		float const z = e.z < 0.05f ? 0.05f : e.z;
		float const zoomX = zoom * float(h ? h : 1) / float(w ? w : 1);
		float const zoomY = zoom;
		ndcX = (zoomX * e.x) / z;
		ndcY = (-zoomY * e.y) / z;
		// Matches clip.z/clip.w with clip = (..., z - 0.05, z).
		ndcZ = (z - 0.05f) / z;
	}

	void zoomScales(float zoom, UnsignedInt w, UnsignedInt h, float & zoomX, float & zoomY) {
		zoomX = zoom * float(h ? h : 1) / float(w ? w : 1);
		zoomY = zoom;
	}

	void dimensionsForType(libTFX::ADF::TextureType type, UnsignedInt & w, UnsignedInt & h) {
		using libTFX::ADF::TextureType;
		switch (type) {
		case TextureType::i8_256x192:    w = 256; h = 192; break;
		case TextureType::r8g8b8_64x64:  w = 64;  h = 64;  break;
		case TextureType::b8g8r8c8_64x64:w = 64;  h = 64;  break;
		case TextureType::r8g8b8_128x128:w = 128; h = 128; break;
		case TextureType::r8g8b8_256x256:w = 256; h = 256; break;
		case TextureType::r8g8b8_512x256:w = 512; h = 256; break;
		case TextureType::r8g8b8_512x512:w = 512; h = 512; break;
		default:                         w = 1;   h = 1;   break;
		}
	}
}

GLES2Rasterizer::GLES2Rasterizer(libTFX::FileSystem const & files, SDL_Window * window,
		UnsignedInt, UnsignedInt)
	: myWindow(window), myGLContext(nullptr), myW(800), myH(600), myZoom(1.f)
	, myProgram(0), myTexProgram(0), myFontProgram(0), myFontTex(0), myVbo(0), myFontScale(2)
	, myReady(false), myNight(false)
	, myFiles(&files), myTimeOfDay(libTFX::ADF::TimeOfDay::_1200to1400)
	, myPaletteLoaded(false)
	, myCount(0), myTexCount(0), myTo3DFile(nullptr), myBoundTexture(nullptr)
	, myTextureCacheCount(0)
{
	myTexColor[0]=myTexColor[1]=myTexColor[2]=myTexColor[3]=1.f;
	myCurrentTexturePortion.asInteger = 0;
	for (UnsignedInt i=0;i<256;++i) {
		float v=i/255.f; myPalette[i][0]=v; myPalette[i][1]=v; myPalette[i][2]=v;
	}
	myPalette[1][0]=1; myPalette[1][1]=0; myPalette[1][2]=0;
	myPalette[2][0]=0; myPalette[2][1]=1; myPalette[2][2]=0;
	myPalette[3][0]=0; myPalette[3][1]=0; myPalette[3][2]=1;
	myPalette[15][0]=1; myPalette[15][1]=1; myPalette[15][2]=1;
	loadPaletteFor(myTimeOfDay, false);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	myGLContext = SDL_GL_CreateContext(window);
	if (!myGLContext) {
		errors << "SDL_GL_CreateContext failed: " << SDL_GetError() << "\n";
		return;
	}
	SDL_GL_MakeCurrent(window, static_cast<SDL_GLContext>(myGLContext));
	onWindowResized();
	glGenBuffers(1, &myVbo);
	myReady = true;
}

GLES2Rasterizer::~GLES2Rasterizer() NOEXCEPT {
	if (myGLContext) {
		SDL_GL_MakeCurrent(myWindow, static_cast<SDL_GLContext>(myGLContext));
		clearTextureCache();
		if (myVbo) glDeleteBuffers(1, &myVbo);
		if (myProgram) glDeleteProgram(myProgram);
		if (myTexProgram) glDeleteProgram(myTexProgram);
		if (myFontProgram) glDeleteProgram(myFontProgram);
		if (myFontTex) glDeleteTextures(1, &myFontTex);
		SDL_GL_DestroyContext(static_cast<SDL_GLContext>(myGLContext));
	}
}

void GLES2Rasterizer::clearTextureCache() {
	for (UnsignedInt i = 0; i < myTextureCacheCount; ++i) {
		if (myTextureCache[i].glTexture)
			glDeleteTextures(1, &myTextureCache[i].glTexture);
	}
	myTextureCacheCount = 0;
	myBoundTexture = nullptr;
}

char const * GLES2Rasterizer::palettePathFor(libTFX::ADF::TimeOfDay timeOfDay, bool nightVision) const {
	// Paths match ThreeView D3D9Rasterizer::beginPureRasterization (version-specific).
	using libTFX::TFXMajorVersion;
	using libTFX::ADF::TimeOfDay;
	if (!myFiles) return nullptr;
	UnsignedInt tod = UnsignedInt(timeOfDay);
	if (tod >= UnsignedInt(TimeOfDay::_number)) tod = UnsignedInt(TimeOfDay::_1200to1400);

	switch (myFiles->tfxMajorVersion()) {
	case TFXMajorVersion::tfx2: {
		if (nightVision) {
			// Night + NVG: single EF2000 night-vision palette.
			bool const isNight =
				timeOfDay == TimeOfDay::moonlitNight ||
				timeOfDay == TimeOfDay::moonlessNight;
			if (isNight) return "colours\\p_ev.col";
		}
		static char const * const dayPalettePaths[] = {
			"colours\\pn_cd.col",  // 0600
			"colours\\pt_cr.col",  // 0800
			"colours\\pt_cd.col",  // 1000
			"colours\\d_cr1.col",  // 1200
			"colours\\d_cr2.col",  // 1400
			"colours\\d_cr3.col",  // 1600
			"colours\\pt_crh.col", // 1800
			"colours\\pn_cd.col",  // 2000
			"colours\\pn_rn.col",  // moonlit
			"colours\\pn_cr.col"   // moonless
		};
		static_assert(sizeof dayPalettePaths / sizeof dayPalettePaths[0] == UnsignedInt(TimeOfDay::_number),
			"palette path table must match TimeOfDay::_number");
		return dayPalettePaths[tod];
	}
	case TFXMajorVersion::tfx3: {
		if (nightVision) {
			bool const isNight =
				timeOfDay == TimeOfDay::moonlitNight ||
				timeOfDay == TimeOfDay::moonlessNight;
			if (isNight) return "colours\\nvgpal.col";
		}
		static char const * const dayPalettePaths[] = {
			"colours\\0600pal.col",
			"colours\\0800pal.col",
			"colours\\1000pal.col",
			"colours\\1200pal.col",
			"colours\\1400pal.col",
			"colours\\1600pal.col",
			"colours\\1800pal.col",
			"colours\\2000pal.col",
			"colours\\moonpal.col",
			"colours\\nomopal.col"
		};
		static_assert(sizeof dayPalettePaths / sizeof dayPalettePaths[0] == UnsignedInt(TimeOfDay::_number),
			"palette path table must match TimeOfDay::_number");
		return dayPalettePaths[tod];
	}
	default:
		// TFX1: no known path table in the original 3View path; try a few common names.
		return "colours\\palette.col";
	}
}

void GLES2Rasterizer::loadPaletteFor(libTFX::ADF::TimeOfDay timeOfDay, bool nightVision) {
	char const * path = palettePathFor(timeOfDay, nightVision);
	if (!path || !myFiles) {
		out << "warning: no palette path for this TFX version; using greyscale defaults\n";
		myPaletteLoaded = false;
		return;
	}
	try {
		auto const data = (*myFiles)[path];
		if (lengthOf(data) < 768u) {
			out << "warning: palette " << path << " too small (" << lengthOf(data) << " B)\n";
			myPaletteLoaded = false;
			return;
		}
		auto const * rgb = reinterpret_cast<libTFX::COL::RGB const *>(toBeginningOf(data));
		// Index 0 is treated as fully transparent by textured expand; keep RGB for flat shading.
		for (UnsignedInt i = 0; i < 256; ++i) {
			myPalette[i][0] = float(rgb[i].r) / 63.f;
			myPalette[i][1] = float(rgb[i].g) / 63.f;
			myPalette[i][2] = float(rgb[i].b) / 63.f;
		}
		out << "loaded palette " << path << "\n";
		myPaletteLoaded = true;
		myTimeOfDay = timeOfDay;
		myNight = nightVision;
		// Palette-dependent textures must be rebuilt (same as D3D9).
		if (myGLContext) clearTextureCache();
	} catch (...) {
		out << "warning: could not load palette " << path << "; using greyscale defaults\n"
		       "  (ensure did.dat is in the working directory, or extract colours\\*.col)\n";
		myPaletteLoaded = false;
	}
}

void GLES2Rasterizer::colorFromPalette(UnsignedInt1B i, float &r, float &g, float &b) const {
	r=myPalette[i][0]; g=myPalette[i][1]; b=myPalette[i][2];
	if (myNight) { float y=0.299f*r+0.587f*g+0.114f*b; r=0; g=y; b=0; }
}

void GLES2Rasterizer::ensurePrograms() {
	if (myProgram && myTexProgram) return;
	if (!myProgram) myProgram = linkProgram(vsFlat, fsFlat);
	if (!myTexProgram) myTexProgram = linkProgram(vsTex, fsTex);
}

void GLES2Rasterizer::pushTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b,
		Math::Point<float,3> const &c, float r, float g, float bl, float al) {
	pushGouraudTriangle(a, b, c, r, g, bl, r, g, bl, r, g, bl, al);
}

void GLES2Rasterizer::pushGouraudTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b,
		Math::Point<float,3> const &c,
		float ra, float ga, float ba, float rb, float gb, float bb, float rc, float gc, float bc, float alpha) {
	if (myTexCount) flushTexturedTriangles();
	if (myCount+3>maxV) flushTriangles();
	Math::Point<float,3> const pts[3]={a,b,c};
	float const cols[3][3]={{ra,ga,ba},{rb,gb,bb},{rc,gc,bc}};
	for (int i=0;i<3;++i) {
		// Eye-space; vertex shader applies D3D9-matching projection.
		// Per-vertex colours interpolate in the fragment shader (true Gouraud).
		myPos[myCount*3+0]=pts[i].x; myPos[myCount*3+1]=pts[i].y; myPos[myCount*3+2]=pts[i].z;
		myCol[myCount*4+0]=cols[i][0]; myCol[myCount*4+1]=cols[i][1];
		myCol[myCount*4+2]=cols[i][2]; myCol[myCount*4+3]=alpha;
		++myCount;
	}
}

void GLES2Rasterizer::pushTexturedTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b,
		Math::Point<float,3> const &c, UV const &ua, UV const &ub, UV const &uc) {
	if (myCount) flushTriangles();
	if (myTexCount+3>maxV) flushTexturedTriangles();
	if (!myBoundTexture) {
		// No texture bound — fall back to flat magenta so the miss is visible.
		pushTriangle(a,b,c,1,0,1,1);
		return;
	}
	Math::Point<float,3> const pts[3]={a,b,c};
	UV const uvs[3]={ua,ub,uc};
	float const pl = float(myBoundTexture->portionLeft);
	float const pt = float(myBoundTexture->portionTop);
	float const pw = float(myBoundTexture->width);
	float const ph = float(myBoundTexture->height);
	for (int i=0;i<3;++i) {
		myPos[myTexCount*3+0]=pts[i].x; myPos[myTexCount*3+1]=pts[i].y; myPos[myTexCount*3+2]=pts[i].z;
		myCol[myTexCount*4+0]=myTexColor[0];
		myCol[myTexCount*4+1]=myTexColor[1];
		myCol[myTexCount*4+2]=myTexColor[2];
		myCol[myTexCount*4+3]=myTexColor[3];
		// Pixel-centre UV in full texture → map into portion [0,1] range of the uploaded image.
		float fu = (float(uvs[i].u) + 0.5f - pl) / pw;
		float fv = (float(uvs[i].v) + 0.5f - pt) / ph;
		myUV[myTexCount*2+0]=fu;
		myUV[myTexCount*2+1]=fv;
		++myTexCount;
	}
}

void GLES2Rasterizer::flushTriangles() {
	if (!myCount) return;
	ensurePrograms();
	glUseProgram(myProgram);
	float zx, zy; zoomScales(myZoom, myW, myH, zx, zy);
	GLint loc = glGetUniformLocation(myProgram, "uZoom");
	if (loc >= 0) glUniform2f(loc, zx, zy);
	glBindBuffer(GL_ARRAY_BUFFER, myVbo);
	Size pb=myCount*3*sizeof(float), cb=myCount*4*sizeof(float);
	glBufferData(GL_ARRAY_BUFFER, pb+cb, nullptr, GL_STREAM_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, pb, myPos);
	glBufferSubData(GL_ARRAY_BUFFER, pb, cb, myCol);
	glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
	glDisableVertexAttribArray(2);
	glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,(void*)0);
	glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,0,(void*)(uintptr_t)pb);
	glDrawArrays(GL_TRIANGLES,0,(GLsizei)myCount);
	glDisableVertexAttribArray(0); glDisableVertexAttribArray(1);
	myCount=0;
}

void GLES2Rasterizer::flushTexturedTriangles() {
	if (!myTexCount || !myBoundTexture) { myTexCount = 0; return; }
	ensurePrograms();
	glUseProgram(myTexProgram);
	float zx, zy; zoomScales(myZoom, myW, myH, zx, zy);
	GLint locZ = glGetUniformLocation(myTexProgram, "uZoom");
	if (locZ >= 0) glUniform2f(locZ, zx, zy);
	GLint loc = glGetUniformLocation(myTexProgram, "uTex");
	if (loc >= 0) glUniform1i(loc, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, myBoundTexture->glTexture);
	glBindBuffer(GL_ARRAY_BUFFER, myVbo);
	Size pb=myTexCount*3*sizeof(float), cb=myTexCount*4*sizeof(float), ub=myTexCount*2*sizeof(float);
	glBufferData(GL_ARRAY_BUFFER, pb+cb+ub, nullptr, GL_STREAM_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, pb, myPos);
	glBufferSubData(GL_ARRAY_BUFFER, pb, cb, myCol);
	glBufferSubData(GL_ARRAY_BUFFER, pb+cb, ub, myUV);
	glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
	glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,(void*)0);
	glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,0,(void*)(uintptr_t)pb);
	glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,0,(void*)(uintptr_t)(pb+cb));
	glDrawArrays(GL_TRIANGLES,0,(GLsizei)myTexCount);
	glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
	myTexCount=0;
}

void GLES2Rasterizer::onWindowResized() {
	int w=0,h=0;
	if (!SDL_GetWindowSizeInPixels(myWindow,&w,&h) || w<1 || h<1) { w=1; h=1; }
	myW=w; myH=h;
	glViewport(0,0,(GLsizei)myW,(GLsizei)myH);
}
void GLES2Rasterizer::onProjectionChanged(float z){ myZoom=z; }
void GLES2Rasterizer::takeScreenshot() {
	if (!myGLContext || myW == 0 || myH == 0) {
		errors << "screenshot: no GL context or empty window\n";
		return;
	}
	SDL_GL_MakeCurrent(myWindow, static_cast<SDL_GLContext>(myGLContext));
	// Read back buffer (RGBA). GLES2 default framebuffer is what we just drew.
	std::vector<UnsignedInt1B> rgba(size_t(myW) * size_t(myH) * 4u);
	glReadPixels(0, 0, (GLsizei)myW, (GLsizei)myH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	GLenum err = glGetError();
	if (err != GL_NO_ERROR) {
		errors << "screenshot: glReadPixels failed (0x" << UnsignedInt(err) << ")\n";
		return;
	}

	// Pick a free filename screenshot-NNN.bmp
	char filename[64];
	FILE * f = nullptr;
	for (int n = 1; n < 1000; ++n) {
		std::snprintf(filename, sizeof filename, "screenshot-%03d.bmp", n);
		f = std::fopen(filename, "rb");
		if (f) { std::fclose(f); f = nullptr; continue; }
		f = std::fopen(filename, "wb");
		break;
	}
	if (!f) {
		errors << "screenshot: cannot open output file\n";
		return;
	}

	// Uncompressed 24-bit BMP, bottom-up (matches GL origin).
	UnsignedInt const width = myW;
	UnsignedInt const height = myH;
	UnsignedInt const rowStride = (width * 3u + 3u) & ~3u; // 4-byte aligned
	UnsignedInt const pixelBytes = rowStride * height;
	UnsignedInt1B header[54];
	std::memset(header, 0, sizeof header);
	header[0] = 'B'; header[1] = 'M';
	auto put32 = [](UnsignedInt1B * p, UnsignedInt v) {
		p[0] = UnsignedInt1B(v); p[1] = UnsignedInt1B(v >> 8);
		p[2] = UnsignedInt1B(v >> 16); p[3] = UnsignedInt1B(v >> 24);
	};
	auto put16 = [](UnsignedInt1B * p, UnsignedInt v) {
		p[0] = UnsignedInt1B(v); p[1] = UnsignedInt1B(v >> 8);
	};
	put32(header + 2, 54u + pixelBytes);
	put32(header + 10, 54u);
	put32(header + 14, 40u); // DIB size
	put32(header + 18, width);
	put32(header + 22, height); // positive = bottom-up
	put16(header + 26, 1u);  // planes
	put16(header + 28, 24u); // bpp
	put32(header + 34, pixelBytes);

	std::fwrite(header, 1, 54, f);
	std::vector<UnsignedInt1B> row(rowStride, 0);
	for (UnsignedInt y = 0; y < height; ++y) {
		// GL read is bottom-up already for y=0 at bottom; BMP bottom-up wants same order.
		UnsignedInt1B const * src = rgba.data() + size_t(y) * width * 4u;
		for (UnsignedInt x = 0; x < width; ++x) {
			row[x * 3u + 0] = src[x * 4u + 2]; // B
			row[x * 3u + 1] = src[x * 4u + 1]; // G
			row[x * 3u + 2] = src[x * 4u + 0]; // R
		}
		std::fwrite(row.data(), 1, rowStride, f);
	}
	std::fclose(f);
	out << "screenshot written: " << filename << " (" << width << "x" << height << ")\n";
}
bool GLES2Rasterizer::canRasterize(){ return myGLContext!=nullptr; }

Math::Point<float,3> const GLES2Rasterizer::projected(Math::Point<float,3> const &p) const {
	float nx, ny, nz;
	projectEye(p, myZoom, myW, myH, nx, ny, nz);
	return Math::Point<float,3>{nx, ny, nz};
}
Math::Point<SignedInt,2> const GLES2Rasterizer::projectedToPixels(Math::Point<float,3> const &p) const {
	// Match D3D9Rasterizer::projectedToPixels:
	//   screen.x = halfW + (proj.x * halfW / proj.z) with proj from eye * projection matrix
	// which is equivalent to halfW * (1 + ndcX) with ndcX = zoomX*x/z.
	float ndcX, ndcY, ndcZ;
	projectEye(p, myZoom, myW, myH, ndcX, ndcY, ndcZ);
	float const halfW = float(myW) * 0.5f;
	float const halfH = float(myH) * 0.5f;
	return Math::Point<SignedInt,2>{
		SignedInt(halfW + ndcX * halfW + 0.5f),
		SignedInt(halfH - ndcY * halfH + 0.5f)
	};
}

void GLES2Rasterizer::beginPureRasterization(libTFX::ADF::TimeOfDay timeOfDay, bool nv, bool,
		libTFX::ADF::ThreeDFile const * threeDFile) {
	if (!myPaletteLoaded || myTimeOfDay != timeOfDay || myNight != nv) {
		loadPaletteFor(timeOfDay, nv);
	}
	myNight = nv;
	myTimeOfDay = timeOfDay;
	myCount=0; myTexCount=0;
	myTo3DFile = threeDFile;
	myBoundTexture = nullptr;
	myCurrentTexturePortion.asInteger = 0;
	SDL_GL_MakeCurrent(myWindow, static_cast<SDL_GLContext>(myGLContext));
	glViewport(0,0,(GLsizei)myW,(GLsizei)myH);
	// TFX draws back-to-front (painter's algorithm). Depth testing fights that and can
	// wipe whole terrain tiles when eye-space Z is coarse or coplanar.
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	if (nv) glClearColor(0,0.05f,0,1); else glClearColor(0.15f,0.2f,0.3f,1);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
void GLES2Rasterizer::switchToScenarioRasterization(float){
	flushTriangles();
	flushTexturedTriangles();
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
}
void GLES2Rasterizer::nextShape(){ flushTriangles(); flushTexturedTriangles(); }
void GLES2Rasterizer::switchToCloudRasterization(){ flushTriangles(); flushTexturedTriangles(); }
void GLES2Rasterizer::switchToTextRasterization(){ flushTriangles(); flushTexturedTriangles(); }
void GLES2Rasterizer::completeRasterization(){
	flushTriangles();
	flushTexturedTriangles();
	SDL_GL_SwapWindow(myWindow);
}

void GLES2Rasterizer::useTexturePortion(UnsignedInt uMin, UnsignedInt vMin, UnsignedInt width, UnsignedInt height){
	myCurrentTexturePortion.asRectangle.left = UnsignedInt2B(uMin);
	myCurrentTexturePortion.asRectangle.top = UnsignedInt2B(vMin);
	myCurrentTexturePortion.asRectangle.width = UnsignedInt2B(width);
	myCurrentTexturePortion.asRectangle.height = UnsignedInt2B(height);
}

void GLES2Rasterizer::textureColorIs(UnsignedInt1B r,UnsignedInt1B g,UnsignedInt1B b,UnsignedInt1B a){
	myTexColor[0]=r/255.f; myTexColor[1]=g/255.f; myTexColor[2]=b/255.f; myTexColor[3]=a/255.f;
}

void GLES2Rasterizer::expandI8ToRGBA(Byte const * src, UnsignedInt srcW, UnsignedInt /*srcH*/,
		UnsignedInt left, UnsignedInt top, UnsignedInt w, UnsignedInt h,
		bool reinterpreted, UnsignedInt1B * rgbaOut) const {
	for (UnsignedInt y = 0; y < h; ++y) {
		for (UnsignedInt x = 0; x < w; ++x) {
			UnsignedInt1B idx = src[(top + y) * srcW + (left + x)];
			UnsignedInt1B * px = rgbaOut + (y * w + x) * 4;
			if (reinterpreted) {
				// 0..31 → transparent→black; 32..63 → transparent→white; higher treated like white with alpha.
				if (idx < 32) {
					px[0] = 0; px[1] = 0; px[2] = 0;
					px[3] = UnsignedInt1B((UnsignedInt(idx) * 255u) / 31u);
				} else {
					px[0] = 255; px[1] = 255; px[2] = 255;
					UnsignedInt a = idx <= 63u ? ((UnsignedInt(idx) - 32u) * 255u) / 31u : 255u;
					px[3] = UnsignedInt1B(a);
				}
			} else {
				if (idx == 0) {
					px[0] = px[1] = px[2] = px[3] = 0;
				} else {
					float r, g, b;
					colorFromPalette(idx, r, g, b);
					px[0] = UnsignedInt1B(r * 255.f + 0.5f);
					px[1] = UnsignedInt1B(g * 255.f + 0.5f);
					px[2] = UnsignedInt1B(b * 255.f + 0.5f);
					px[3] = 255;
				}
			}
		}
	}
}

void GLES2Rasterizer::expandTrueColorToRGBA(libTFX::ADF::TextureType type, Byte const * src,
		UnsignedInt srcW, UnsignedInt /*srcH*/,
		UnsignedInt left, UnsignedInt top, UnsignedInt w, UnsignedInt h,
		UnsignedInt1B * rgbaOut) const {
	using libTFX::ADF::TextureType;
	for (UnsignedInt y = 0; y < h; ++y) {
		for (UnsignedInt x = 0; x < w; ++x) {
			UnsignedInt1B * px = rgbaOut + (y * w + x) * 4;
			UnsignedInt sx = left + x;
			UnsignedInt sy = top + y;
			if (type == TextureType::b8g8r8c8_64x64) {
				Byte const * s = src + (sy * srcW + sx) * 4;
				// BGRC
				px[2] = s[0]; px[1] = s[1]; px[0] = s[2]; px[3] = s[3];
			} else {
				// packed RGB
				Byte const * s = src + (sy * srcW + sx) * 3;
				px[0] = s[0]; px[1] = s[1]; px[2] = s[2]; px[3] = 255;
			}
		}
	}
}

GLES2Rasterizer::TextureCacheEntry * GLES2Rasterizer::findOrCreateTexture(
		libTFX::ADF::ThreeDFile::TextureSlot const & slot,
		UnsignedInt portionLeft, UnsignedInt portionTop, UnsignedInt portionW, UnsignedInt portionH,
		bool reinterpreted) {
	UnsignedInt8B portionKey = 0;
	{
		// Pack portion into key for cache lookup.
		portionKey = (UnsignedInt8B(portionLeft) << 48)
		           | (UnsignedInt8B(portionTop) << 32)
		           | (UnsignedInt8B(portionW) << 16)
		           | UnsignedInt8B(portionH);
	}
	for (UnsignedInt i = 0; i < myTextureCacheCount; ++i) {
		auto & e = myTextureCache[i];
		if (e.idAsInteger == slot.id.asInteger
		 && e.portionAsInteger == portionKey
		 && e.reinterpreted == reinterpreted)
			return &e;
	}
	if (myTextureCacheCount >= maxCacheEntries) {
		// Evict oldest.
		if (myTextureCache[0].glTexture)
			glDeleteTextures(1, &myTextureCache[0].glTexture);
		for (UnsignedInt i = 1; i < myTextureCacheCount; ++i)
			myTextureCache[i - 1] = myTextureCache[i];
		--myTextureCacheCount;
	}

	UnsignedInt srcW = 1, srcH = 1;
	dimensionsForType(slot.type, srcW, srcH);
	if (portionW == 0 || portionH == 0) {
		portionLeft = 0; portionTop = 0;
		portionW = srcW; portionH = srcH;
	}
	if (portionLeft + portionW > srcW) portionW = srcW - portionLeft;
	if (portionTop + portionH > srcH) portionH = srcH - portionTop;
	if (portionW == 0 || portionH == 0) return nullptr;

	std::vector<UnsignedInt1B> rgba(size_t(portionW) * portionH * 4);
	Byte const * src = toBeginningOf(slot.texels);
	if (slot.type == libTFX::ADF::TextureType::i8_256x192) {
		expandI8ToRGBA(src, srcW, srcH, portionLeft, portionTop, portionW, portionH, reinterpreted, rgba.data());
	} else {
		expandTrueColorToRGBA(slot.type, src, srcW, srcH, portionLeft, portionTop, portionW, portionH, rgba.data());
	}

	UnsignedInt tex = 0;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)portionW, (GLsizei)portionH, 0,
	             GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());

	auto & e = myTextureCache[myTextureCacheCount++];
	e.idAsInteger = slot.id.asInteger;
	e.portionAsInteger = portionKey;
	e.reinterpreted = reinterpreted;
	e.glTexture = tex;
	e.width = portionW;
	e.height = portionH;
	e.srcWidth = srcW;
	e.srcHeight = srcH;
	e.portionLeft = portionLeft;
	e.portionTop = portionTop;
	return &e;
}

void GLES2Rasterizer::useTexture(UnsignedInt itsGlobalIndex, bool isReinterpreted) {
	flushTriangles();
	flushTexturedTriangles();
	myBoundTexture = nullptr;
	if (!myTo3DFile) return;
	if (itsGlobalIndex >= libTFX::ADF::ThreeDFile::capacity) return;
	auto const & slot = myTo3DFile->globaltextures[itsGlobalIndex];
	if (slot.id.isEmpty() || !hasAny(slot.texels)) return;

	UnsignedInt left = 0, top = 0, w = 0, h = 0;
	if (myCurrentTexturePortion.asInteger != 0) {
		left = myCurrentTexturePortion.asRectangle.left;
		top = myCurrentTexturePortion.asRectangle.top;
		w = myCurrentTexturePortion.asRectangle.width;
		h = myCurrentTexturePortion.asRectangle.height;
	}
	myBoundTexture = findOrCreateTexture(slot, left, top, w, h, isReinterpreted);
}

void GLES2Rasterizer::rasterizePoint(Math::Point<float,3> const &xyz, UnsignedInt1B idx){
	float r,g,b; colorFromPalette(idx,r,g,b);
	float s=0.5f;
	pushTriangle({xyz.x-s,xyz.y-s,xyz.z},{xyz.x+s,xyz.y-s,xyz.z},{xyz.x,xyz.y+s,xyz.z},r,g,b,1);
}
void GLES2Rasterizer::rasterizeLargePoint(Math::Point<float,3> const &xyz, UnsignedInt1B idx){ rasterizePoint(xyz,idx); }
void GLES2Rasterizer::rasterizeFlatShadedLineSegment(Math::Point<float,3> const &a, Math::Point<float,3> const &b, UnsignedInt1B idx){
	float r,g,bl; colorFromPalette(idx,r,g,bl);
	Math::Vector<float,3> d{b.x-a.x,b.y-a.y,b.z-a.z};
	float len=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z); if(len<1e-6f) return;
	float t=0.3f/len;
	Math::Point<float,3> p0{a.x-d.y*t,a.y+d.x*t,a.z}, p1{a.x+d.y*t,a.y-d.x*t,a.z};
	Math::Point<float,3> p2{b.x+d.y*t,b.y-d.x*t,b.z}, p3{b.x-d.y*t,b.y+d.x*t,b.z};
	pushTriangle(p0,p1,p2,r,g,bl,1); pushTriangle(p0,p2,p3,r,g,bl,1);
}
void GLES2Rasterizer::rasterizeDottedLineSegment(Math::Point<float,3> const &a, Math::Point<float,3> const &b, UnsignedInt1B, UnsignedInt1B idx){
	rasterizeFlatShadedLineSegment(a,b,idx);
}
void GLES2Rasterizer::rasterizeFlatShadedTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, UnsignedInt1B idx){
	float r,g,bl; colorFromPalette(idx,r,g,bl); pushTriangle(a,b,c,r,g,bl,1);
}
void GLES2Rasterizer::rasterizeSemiTransparentFlatShadedTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, UnsignedInt1B idx){
	float r,g,bl; colorFromPalette(idx,r,g,bl); pushTriangle(a,b,c,r,g,bl,0.5f);
}
void GLES2Rasterizer::rasterizeGouraudShadedTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, UnsignedInt1B ia, UnsignedInt1B ib, UnsignedInt1B ic){
	float ra,ga,ba, rb,gb,bb, rc,gc,bc;
	colorFromPalette(ia, ra,ga,ba);
	colorFromPalette(ib, rb,gb,bb);
	colorFromPalette(ic, rc,gc,bc);
	pushGouraudTriangle(a,b,c, ra,ga,ba, rb,gb,bb, rc,gc,bc, 1.f);
}
void GLES2Rasterizer::rasterizeTexturedTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, UV const &ua, UV const &ub, UV const &uc){
	pushTexturedTriangle(a,b,c,ua,ub,uc);
}
void GLES2Rasterizer::rasterizeFlatShadedQuad(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, Math::Point<float,3> const &d, UnsignedInt1B idx){
	rasterizeFlatShadedTriangle(a,b,c,idx); rasterizeFlatShadedTriangle(a,c,d,idx);
}
void GLES2Rasterizer::rasterizeSemiTransparentFlatShadedQuad(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, Math::Point<float,3> const &d, UnsignedInt1B idx){
	rasterizeSemiTransparentFlatShadedTriangle(a,b,c,idx); rasterizeSemiTransparentFlatShadedTriangle(a,c,d,idx);
}
void GLES2Rasterizer::rasterizeGouraudShadedQuad(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, Math::Point<float,3> const &d, UnsignedInt1B ia, UnsignedInt1B ib, UnsignedInt1B ic, UnsignedInt1B id){
	float ra,ga,ba, rb,gb,bb, rc,gc,bc, rd,gd,bd;
	colorFromPalette(ia, ra,ga,ba);
	colorFromPalette(ib, rb,gb,bb);
	colorFromPalette(ic, rc,gc,bc);
	colorFromPalette(id, rd,gd,bd);
	pushGouraudTriangle(a,b,c, ra,ga,ba, rb,gb,bb, rc,gc,bc, 1.f);
	pushGouraudTriangle(a,c,d, ra,ga,ba, rc,gc,bc, rd,gd,bd, 1.f);
}
void GLES2Rasterizer::rasterizeTexturedQuad(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, Math::Point<float,3> const &d, UV const &ua, UV const &ub, UV const &uc, UV const &ud){
	rasterizeTexturedTriangle(a,b,c,ua,ub,uc); rasterizeTexturedTriangle(a,c,d,ua,uc,ud);
}
void GLES2Rasterizer::rasterizeSphere(Math::Point<float,3> const &xyz, float radius, UnsignedInt1B color){
	rasterizeDisc(xyz,{radius,0,0},{0,radius,0},color);
}
void GLES2Rasterizer::rasterizeSemiTransparentSphere(Math::Point<float,3> const &xyz, float radius, UnsignedInt1B color){
	rasterizeSemiTransparentDisc(xyz,{radius,0,0},{0,radius,0},color);
}
void GLES2Rasterizer::rasterizeDisc(Math::Point<float,3> const &xyz, Math::Vector<float,3> const &xA, Math::Vector<float,3> const &yA, UnsignedInt1B color){
	float r,g,bl; colorFromPalette(color,r,g,bl);
	for (UnsignedInt i=0;i<12;++i) {
		float a0=i/12.f*6.2831853f, a1=(i+1)/12.f*6.2831853f;
		Math::Point<float,3> p0{xyz.x+std::cos(a0)*xA.x+std::sin(a0)*yA.x, xyz.y+std::cos(a0)*xA.y+std::sin(a0)*yA.y, xyz.z+std::cos(a0)*xA.z+std::sin(a0)*yA.z};
		Math::Point<float,3> p1{xyz.x+std::cos(a1)*xA.x+std::sin(a1)*yA.x, xyz.y+std::cos(a1)*xA.y+std::sin(a1)*yA.y, xyz.z+std::cos(a1)*xA.z+std::sin(a1)*yA.z};
		pushTriangle(xyz,p0,p1,r,g,bl,1);
	}
}
void GLES2Rasterizer::rasterizeSemiTransparentDisc(Math::Point<float,3> const &xyz, Math::Vector<float,3> const &xA, Math::Vector<float,3> const &yA, UnsignedInt1B color){
	float r,g,bl; colorFromPalette(color,r,g,bl);
	for (UnsignedInt i=0;i<12;++i) {
		float a0=i/12.f*6.2831853f, a1=(i+1)/12.f*6.2831853f;
		Math::Point<float,3> p0{xyz.x+std::cos(a0)*xA.x+std::sin(a0)*yA.x, xyz.y+std::cos(a0)*xA.y+std::sin(a0)*yA.y, xyz.z+std::cos(a0)*xA.z+std::sin(a0)*yA.z};
		Math::Point<float,3> p1{xyz.x+std::cos(a1)*xA.x+std::sin(a1)*yA.x, xyz.y+std::cos(a1)*xA.y+std::sin(a1)*yA.y, xyz.z+std::cos(a1)*xA.z+std::sin(a1)*yA.z};
		pushTriangle(xyz,p0,p1,r,g,bl,0.5f);
	}
}
void GLES2Rasterizer::ensureFont() {
	// Prefer readable size on modern displays (D3D9 used height/600).
	if (myH > 0) {
		UnsignedInt s = myH / 400u;
		if (s < 1u) s = 1u;
		if (s > 4u) s = 4u;
		myFontScale = s;
	}
	if (myFontTex && myFontProgram) return;
	ensurePrograms();
	if (!myFontProgram) {
		myFontProgram = linkProgram(vsFont, fsFont);
	}
	if (!myFontTex) {
#include "font128_texels.inc"
		std::vector<UnsignedInt1B> rgba(128u * 64u * 4u);
		for (UnsignedInt y = 0; y < 64; ++y) {
			for (UnsignedInt x = 0; x < 128; ++x) {
				UnsignedInt1B v = fontTexels[y][x];
				size_t i = (size_t(y) * 128u + x) * 4u;
				rgba[i + 0] = 255;
				rgba[i + 1] = 255;
				rgba[i + 2] = 255;
				rgba[i + 3] = v;
			}
		}
		glGenTextures(1, &myFontTex);
		glBindTexture(GL_TEXTURE_2D, myFontTex);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 128, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	}
}

void GLES2Rasterizer::drawText2D(Range<ASCIICharacter const> const & text,
		Math::Point<SignedInt, 2> const & position,
		float r, float g, float b, float a,
		TextAlignment alignment) {
	if (isEmpty(text) || !myGLContext) return;
	ensureFont();
	flushTriangles();
	flushTexturedTriangles();

	Number numberOfLines = 1;
	Number longest = 0;
	{
		Number cur = 0;
		for (auto p = text.toBeginning; p < text.toEnd; ++p) {
			if (*p == '\n') {
				++numberOfLines;
				cur = 0;
			} else {
				++cur;
				if (cur > longest) longest = cur;
			}
		}
	}

	SignedInt const cellW = SignedInt(8u * myFontScale);
	SignedInt const cellH = SignedInt(8u * myFontScale);
	SignedInt const textW = cellW * SignedInt(longest);
	SignedInt const textH = cellH * SignedInt(numberOfLines);

	Math::Point<SignedInt, 2> topLeft = position;
	using TA = TextAlignment;
	if (alignment == TA::center) {
		topLeft.x = position.x - textW / 2; topLeft.y = position.y - textH / 2;
	} else if (alignment == TA::left) {
		topLeft.x = position.x; topLeft.y = position.y - textH / 2;
	} else if (alignment == TA::topLeft) {
		topLeft.x = position.x; topLeft.y = position.y;
	} else if (alignment == TA::top) {
		topLeft.x = position.x - textW / 2; topLeft.y = position.y;
	} else if (alignment == TA::topRight) {
		topLeft.x = position.x - textW; topLeft.y = position.y;
	} else if (alignment == TA::right) {
		topLeft.x = position.x - textW; topLeft.y = position.y - textH / 2;
	} else if (alignment == TA::bottomRight) {
		topLeft.x = position.x - textW; topLeft.y = position.y - textH;
	} else if (alignment == TA::bottom) {
		topLeft.x = position.x - textW / 2; topLeft.y = position.y - textH;
	} else if (alignment == TA::bottomLeft) {
		topLeft.x = position.x; topLeft.y = position.y - textH;
	}

	UnsignedInt vertCount = 0;
	UnsignedInt currentLine = 0;
	UnsignedInt currentColumn = 0;
	for (auto p = text.toBeginning; p < text.toEnd; ++p) {
		UnsignedInt1B code = UnsignedInt1B(*p);
		if (code <= 0x20u) {
			if (*p == '\n') { ++currentLine; currentColumn = 0; }
			else { ++currentColumn; }
			continue;
		}
		if (code >= 0x7Fu) continue;
		if (vertCount + 6 > maxV) break;

		float const u0 = float(code % 16u) / 16.f;
		float const v0 = float(code / 16u) / 8.f;
		float const u1 = u0 + 1.f / 16.f;
		float const v1 = v0 + 1.f / 8.f;
		float const x0 = float(topLeft.x + SignedInt(currentColumn) * cellW);
		float const y0 = float(topLeft.y + SignedInt(currentLine) * cellH);
		float const x1 = x0 + float(cellW);
		float const y1 = y0 + float(cellH);

		float const xs[6] = { x0, x1, x1, x0, x1, x0 };
		float const ys[6] = { y0, y0, y1, y0, y1, y1 };
		float const us[6] = { u0, u1, u1, u0, u1, u0 };
		float const vs[6] = { v0, v0, v1, v0, v1, v1 };
		for (int i = 0; i < 6; ++i) {
			myPos[vertCount * 3 + 0] = xs[i];
			myPos[vertCount * 3 + 1] = ys[i];
			myPos[vertCount * 3 + 2] = 0.f;
			myUV[vertCount * 2 + 0] = us[i];
			myUV[vertCount * 2 + 1] = vs[i];
			myCol[vertCount * 4 + 0] = r;
			myCol[vertCount * 4 + 1] = g;
			myCol[vertCount * 4 + 2] = b;
			myCol[vertCount * 4 + 3] = a;
			++vertCount;
		}
		++currentColumn;
	}
	if (!vertCount) return;

	glDisable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glUseProgram(myFontProgram);
	GLint locS = glGetUniformLocation(myFontProgram, "uScreen");
	if (locS >= 0) glUniform2f(locS, float(myW), float(myH));
	GLint locF = glGetUniformLocation(myFontProgram, "uFont");
	if (locF >= 0) glUniform1i(locF, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, myFontTex);

	Size pb = vertCount * 3 * sizeof(float);
	Size ub = vertCount * 2 * sizeof(float);
	Size cb = vertCount * 4 * sizeof(float);
	glBindBuffer(GL_ARRAY_BUFFER, myVbo);
	glBufferData(GL_ARRAY_BUFFER, pb + ub + cb, nullptr, GL_STREAM_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, pb, myPos);
	glBufferSubData(GL_ARRAY_BUFFER, pb, ub, myUV);
	glBufferSubData(GL_ARRAY_BUFFER, pb + ub, cb, myCol);
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	// aPos (xy from stride-3), aCol, aUV — matches linkProgram bind order
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)(pb + ub));
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)pb);
	glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertCount);
	glDisableVertexAttribArray(0);
	glDisableVertexAttribArray(1);
	glDisableVertexAttribArray(2);
	// depth stays off (painter algorithm)
}

void GLES2Rasterizer::rasterize(Range<ASCIICharacter const> const & text,
		Math::Point<SignedInt, 2> const & position,
		UnsignedInt1B paletteIndex,
		TextAlignment alignment) {
	float r, g, b;
	colorFromPalette(paletteIndex, r, g, b);
	drawText2D(text, position, r, g, b, 1.f, alignment);
}

void GLES2Rasterizer::rasterizeUserMessage(Range<ASCIICharacter const> const & text,
		Math::Point<SignedInt, 2> const & position,
		TextAlignment alignment) {
	// Soft drop-shadow so labels stay readable on bright or dark backgrounds.
	Math::Point<SignedInt, 2> shadow{ position.x + 1, position.y + 1 };
	drawText2D(text, shadow, 0.f, 0.f, 0.f, 0.85f, alignment);
	drawText2D(text, position, 1.f, 1.f, 0.85f, 1.f, alignment);
}


namespace {
	GLES2Rasterizer & asG(libTFX::ADF::Rasterizer & r){ return static_cast<GLES2Rasterizer&>(r); }
	GLES2Rasterizer const & asG(libTFX::ADF::Rasterizer const & r){ return static_cast<GLES2Rasterizer const&>(r); }
}
} // ThreeView

namespace libTFX { namespace ADF {
	Math::Point<SignedInt,2> const Rasterizer::projectedToPixels(Math::Point<float,3> const &p) const { return ThreeView::asG(*this).projectedToPixels(p); }
	void Rasterizer::textureColorIs(UnsignedInt1B r,UnsignedInt1B g,UnsignedInt1B b,UnsignedInt1B a){ ThreeView::asG(*this).textureColorIs(r,g,b,a); }
	void Rasterizer::useTexture(UnsignedInt i,bool x){ ThreeView::asG(*this).useTexture(i,x); }
	void Rasterizer::useTexturePortion(UnsignedInt u,UnsignedInt v,UnsignedInt w,UnsignedInt h){ ThreeView::asG(*this).useTexturePortion(u,v,w,h); }
	void Rasterizer::rasterizePoint(Math::Point<float,3> const &p,UnsignedInt1B c){ ThreeView::asG(*this).rasterizePoint(p,c); }
	void Rasterizer::rasterizeLargePoint(Math::Point<float,3> const &p,UnsignedInt1B c){ ThreeView::asG(*this).rasterizeLargePoint(p,c); }
	void Rasterizer::rasterizeFlatShadedLineSegment(Math::Point<float,3> const &a,Math::Point<float,3> const &b,UnsignedInt1B c){ ThreeView::asG(*this).rasterizeFlatShadedLineSegment(a,b,c); }
	void Rasterizer::rasterizeDottedLineSegment(Math::Point<float,3> const &a,Math::Point<float,3> const &b,UnsignedInt1B n,UnsignedInt1B c){ ThreeView::asG(*this).rasterizeDottedLineSegment(a,b,n,c); }
	void Rasterizer::rasterizeFlatShadedTriangle(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,UnsignedInt1B col){ ThreeView::asG(*this).rasterizeFlatShadedTriangle(a,b,c,col); }
	void Rasterizer::rasterizeSemiTransparentFlatShadedTriangle(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,UnsignedInt1B col){ ThreeView::asG(*this).rasterizeSemiTransparentFlatShadedTriangle(a,b,c,col); }
	void Rasterizer::rasterizeGouraudShadedTriangle(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,UnsignedInt1B ca,UnsignedInt1B cb,UnsignedInt1B cc){ ThreeView::asG(*this).rasterizeGouraudShadedTriangle(a,b,c,ca,cb,cc); }
	void Rasterizer::rasterizeTexturedTriangle(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,UV const &ua,UV const &ub,UV const &uc){ ThreeView::asG(*this).rasterizeTexturedTriangle(a,b,c,ua,ub,uc); }
	void Rasterizer::rasterizeFlatShadedQuad(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,Math::Point<float,3> const &d,UnsignedInt1B col){ ThreeView::asG(*this).rasterizeFlatShadedQuad(a,b,c,d,col); }
	void Rasterizer::rasterizeSemiTransparentFlatShadedQuad(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,Math::Point<float,3> const &d,UnsignedInt1B col){ ThreeView::asG(*this).rasterizeSemiTransparentFlatShadedQuad(a,b,c,d,col); }
	void Rasterizer::rasterizeGouraudShadedQuad(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,Math::Point<float,3> const &d,UnsignedInt1B ca,UnsignedInt1B cb,UnsignedInt1B cc,UnsignedInt1B cd){ ThreeView::asG(*this).rasterizeGouraudShadedQuad(a,b,c,d,ca,cb,cc,cd); }
	void Rasterizer::rasterizeTexturedQuad(Math::Point<float,3> const &a,Math::Point<float,3> const &b,Math::Point<float,3> const &c,Math::Point<float,3> const &d,UV const &ua,UV const &ub,UV const &uc,UV const &ud){ ThreeView::asG(*this).rasterizeTexturedQuad(a,b,c,d,ua,ub,uc,ud); }
	void Rasterizer::rasterizeSphere(Math::Point<float,3> const &p,float r,UnsignedInt1B c){ ThreeView::asG(*this).rasterizeSphere(p,r,c); }
	void Rasterizer::rasterizeSemiTransparentSphere(Math::Point<float,3> const &p,float r,UnsignedInt1B c){ ThreeView::asG(*this).rasterizeSemiTransparentSphere(p,r,c); }
	void Rasterizer::rasterizeDisc(Math::Point<float,3> const &p,Math::Vector<float,3> const &x,Math::Vector<float,3> const &y,UnsignedInt1B c){ ThreeView::asG(*this).rasterizeDisc(p,x,y,c); }
	void Rasterizer::rasterizeSemiTransparentDisc(Math::Point<float,3> const &p,Math::Vector<float,3> const &x,Math::Vector<float,3> const &y,UnsignedInt1B c){ ThreeView::asG(*this).rasterizeSemiTransparentDisc(p,x,y,c); }
	void Rasterizer::nextShape(){ ThreeView::asG(*this).nextShape(); }
	void Rasterizer::rasterize(Range<ASCIICharacter const> const &t,Math::Point<SignedInt,2> const &p,UnsignedInt1B i,TextAlignment a){ ThreeView::asG(*this).rasterize(t,p,i,a); }
	void Rasterizer::rasterizeUserMessage(Range<ASCIICharacter const> const &t,Math::Point<SignedInt,2> const &p,TextAlignment a){ ThreeView::asG(*this).rasterizeUserMessage(t,p,a); }
}}
