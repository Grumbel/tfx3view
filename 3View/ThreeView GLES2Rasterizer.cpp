#include "../framework/framework.hpp"
#include "../framework/Math.hpp"
#include "../framework/output streams.hpp"
#include "../libTFX/libTFX.hpp"
#include "../libTFX/COL.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "ThreeView GLES2Rasterizer.hpp"
#include <SDL.h>
#include <SDL_opengles2.h>
#include <cmath>
#include <cstring>

extern ASCIIStreamWriter out;
extern ASCIIStreamWriter errors;

namespace ThreeView {
namespace {
	char const * vsSrc =
		"attribute vec3 aPos;\nattribute vec4 aCol;\nvarying vec4 vCol;\n"
		"void main(){gl_Position=vec4(aPos,1.0);vCol=aCol;}\n";
	char const * fsSrc =
		"precision mediump float;\nvarying vec4 vCol;\n"
		"void main(){gl_FragColor=vCol;}\n";
	UnsignedInt compile(UnsignedInt type, char const * src) {
		UnsignedInt s = glCreateShader(type);
		glShaderSource(s, 1, &src, nullptr);
		glCompileShader(s);
		return s;
	}
	// TFX view space: +Z is in front of the camera (see libTFX text culling: skip if z <= 0).
	// Map eye-space point to GLES NDC with a simple perspective divide.
	void project(Math::Point<float,3> const & e, float zoom, float aspect,
	             float & nx, float & ny, float & nz) {
		float z = e.z < 0.05f ? 0.05f : e.z; // near plane
		float inv = (1.0f / z) * zoom;
		nx = (e.x * inv) / aspect;
		ny = -(e.y * inv); // OpenGL Y-up vs TFX view Y
		// Map depth so nearer geometry wins; keep a usable range for typical distances.
		nz = 1.0f - (1.0f / (1.0f + z * 0.01f));
	}
}

GLES2Rasterizer::GLES2Rasterizer(libTFX::FileSystem const & files, SDL_Window * window,
		UnsignedInt, UnsignedInt)
	: myWindow(window), myGLContext(nullptr), myW(800), myH(600), myZoom(1.f)
	, myProgram(0), myVbo(0), myReady(false), myNight(false), myCount(0)
{
	myTexColor[0]=myTexColor[1]=myTexColor[2]=myTexColor[3]=1.f;
	// Default greyscale; overwritten if a .col palette is found in the game data.
	for (UnsignedInt i=0;i<256;++i) {
		float v=i/255.f; myPalette[i][0]=v; myPalette[i][1]=v; myPalette[i][2]=v;
	}
	myPalette[1][0]=1; myPalette[1][1]=0; myPalette[1][2]=0;
	myPalette[2][0]=0; myPalette[2][1]=1; myPalette[2][2]=0;
	myPalette[3][0]=0; myPalette[3][1]=0; myPalette[3][2]=1;
	myPalette[15][0]=1; myPalette[15][1]=1; myPalette[15][2]=1;
	loadPaletteFrom(files);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	myGLContext = SDL_GL_CreateContext(myWindow);
	if (!myGLContext) Exception::raise("failed to create GLES2 context");
	SDL_GL_MakeCurrent(myWindow, static_cast<SDL_GLContext>(myGLContext));
	SDL_GL_SetSwapInterval(1);
	int w=0,h=0; SDL_GL_GetDrawableSize(myWindow,&w,&h);
	myW = w>0?w:800; myH = h>0?h:600;
	glViewport(0,0,(GLsizei)myW,(GLsizei)myH);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	ensureProgram();
	out << "GLES2 rasterizer ready\n";
}

GLES2Rasterizer::~GLES2Rasterizer() NOEXCEPT {
	if (myProgram) glDeleteProgram(myProgram);
	if (myVbo) glDeleteBuffers(1,&myVbo);
	if (myGLContext) SDL_GL_DeleteContext(static_cast<SDL_GLContext>(myGLContext));
}

void GLES2Rasterizer::ensureProgram() {
	if (myReady) return;
	UnsignedInt vs=compile(GL_VERTEX_SHADER,vsSrc);
	UnsignedInt fs=compile(GL_FRAGMENT_SHADER,fsSrc);
	myProgram=glCreateProgram();
	glAttachShader(myProgram,vs); glAttachShader(myProgram,fs);
	glBindAttribLocation(myProgram,0,"aPos");
	glBindAttribLocation(myProgram,1,"aCol");
	glLinkProgram(myProgram);
	glDeleteShader(vs); glDeleteShader(fs);
	glGenBuffers(1,&myVbo);
	myReady=true;
}

void GLES2Rasterizer::loadPaletteFrom(libTFX::FileSystem const & files) {
	// Prefer EF2000 / TAW daytime palette paths; channels in .col are 6-bit (0..63).
	static char const * const candidates[] = {
		"colours\\1400pal.col",
		"colours\\1200pal.col",
		"colours\\1000pal.col",
		"colours\\0800pal.col",
		"colours\\efa.col",
		"colours\\palette.col",
		"colours\\std.col",
		"mp_col\\1400pal.col",
		nullptr
	};
	for (int c = 0; candidates[c]; ++c) {
		try {
			auto const data = files[candidates[c]];
			if (lengthOf(data) < 768u) continue;
			auto const * rgb = reinterpret_cast<libTFX::COL::RGB const *>(toBeginningOf(data));
			for (UnsignedInt i = 0; i < 256; ++i) {
				// Expand 6-bit TFX channels to 8-bit float
				myPalette[i][0] = float(rgb[i].r) / 63.f;
				myPalette[i][1] = float(rgb[i].g) / 63.f;
				myPalette[i][2] = float(rgb[i].b) / 63.f;
			}
			out << "loaded palette " << candidates[c] << "\n";
			return;
		} catch (...) {
			// try next
		}
	}
	out << "warning: no .col palette found; using greyscale defaults\n"
	       "  (extract colours\\*.col or keep did.dat in the working directory)\n";
}

void GLES2Rasterizer::colorFromPalette(UnsignedInt1B i, float &r, float &g, float &b) const {
	r=myPalette[i][0]; g=myPalette[i][1]; b=myPalette[i][2];
	if (myNight) { float y=0.299f*r+0.587f*g+0.114f*b; r=0; g=y; b=0; }
}

void GLES2Rasterizer::pushTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b,
		Math::Point<float,3> const &c, float r, float g, float bl, float al) {
	if (myCount+3>maxV) flushTriangles();
	float aspect = float(myW)/float(myH?myH:1);
	Math::Point<float,3> const pts[3]={a,b,c};
	for (int i=0;i<3;++i) {
		float nx,ny,nz; project(pts[i],myZoom,aspect,nx,ny,nz);
		myPos[myCount*3+0]=nx; myPos[myCount*3+1]=ny; myPos[myCount*3+2]=nz;
		myCol[myCount*4+0]=r; myCol[myCount*4+1]=g; myCol[myCount*4+2]=bl; myCol[myCount*4+3]=al;
		++myCount;
	}
}

void GLES2Rasterizer::flushTriangles() {
	if (!myCount) return;
	ensureProgram();
	glUseProgram(myProgram);
	glBindBuffer(GL_ARRAY_BUFFER, myVbo);
	Size pb=myCount*3*sizeof(float), cb=myCount*4*sizeof(float);
	glBufferData(GL_ARRAY_BUFFER, pb+cb, nullptr, GL_STREAM_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, pb, myPos);
	glBufferSubData(GL_ARRAY_BUFFER, pb, cb, myCol);
	glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
	glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,0,(void*)0);
	glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,0,(void*)(uintptr_t)pb);
	glDrawArrays(GL_TRIANGLES,0,(GLsizei)myCount);
	glDisableVertexAttribArray(0); glDisableVertexAttribArray(1);
	myCount=0;
}

void GLES2Rasterizer::onWindowResized() {
	int w=0,h=0; SDL_GL_GetDrawableSize(myWindow,&w,&h);
	myW=w>0?w:1; myH=h>0?h:1;
	glViewport(0,0,(GLsizei)myW,(GLsizei)myH);
}
void GLES2Rasterizer::onProjectionChanged(float z){ myZoom=z; }
void GLES2Rasterizer::takeScreenshot(){ out << "screenshot: not implemented\n"; }
bool GLES2Rasterizer::canRasterize(){ return myGLContext!=nullptr; }

Math::Point<float,3> const GLES2Rasterizer::projected(Math::Point<float,3> const &p) const {
	float a=float(myW)/float(myH?myH:1), nx,ny,nz;
	project(p,myZoom,a,nx,ny,nz);
	return Math::Point<float,3>{nx,ny,nz};
}
Math::Point<SignedInt,2> const GLES2Rasterizer::projectedToPixels(Math::Point<float,3> const &p) const {
	auto n=projected(p);
	return Math::Point<SignedInt,2>{
		SignedInt((n.x*0.5f+0.5f)*myW),
		SignedInt((1.f-(n.y*0.5f+0.5f))*myH)
	};
}

void GLES2Rasterizer::beginPureRasterization(libTFX::ADF::TimeOfDay, bool nv, bool) {
	myNight=nv; myCount=0;
	SDL_GL_MakeCurrent(myWindow, static_cast<SDL_GLContext>(myGLContext));
	glViewport(0,0,(GLsizei)myW,(GLsizei)myH);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	if (nv) glClearColor(0,0.05f,0,1); else glClearColor(0.15f,0.2f,0.3f,1);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
void GLES2Rasterizer::switchToScenarioRasterization(float){}
void GLES2Rasterizer::nextShape(){ flushTriangles(); }
void GLES2Rasterizer::switchToCloudRasterization(){ flushTriangles(); }
void GLES2Rasterizer::switchToTextRasterization(){ flushTriangles(); }
void GLES2Rasterizer::completeRasterization(){ flushTriangles(); SDL_GL_SwapWindow(myWindow); }
void GLES2Rasterizer::useTexturePortion(UnsignedInt,UnsignedInt,UnsignedInt,UnsignedInt){}
void GLES2Rasterizer::useTexture(UnsignedInt,bool){}
void GLES2Rasterizer::textureColorIs(UnsignedInt1B r,UnsignedInt1B g,UnsignedInt1B b,UnsignedInt1B a){
	myTexColor[0]=r/255.f; myTexColor[1]=g/255.f; myTexColor[2]=b/255.f; myTexColor[3]=a/255.f;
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
void GLES2Rasterizer::rasterizeGouraudShadedTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, UnsignedInt1B ia, UnsignedInt1B, UnsignedInt1B){
	rasterizeFlatShadedTriangle(a,b,c,ia);
}
void GLES2Rasterizer::rasterizeTexturedTriangle(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, UV const&, UV const&, UV const&){
	pushTriangle(a,b,c,myTexColor[0],myTexColor[1],myTexColor[2],myTexColor[3]);
}
void GLES2Rasterizer::rasterizeFlatShadedQuad(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, Math::Point<float,3> const &d, UnsignedInt1B idx){
	rasterizeFlatShadedTriangle(a,b,c,idx); rasterizeFlatShadedTriangle(a,c,d,idx);
}
void GLES2Rasterizer::rasterizeSemiTransparentFlatShadedQuad(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, Math::Point<float,3> const &d, UnsignedInt1B idx){
	rasterizeSemiTransparentFlatShadedTriangle(a,b,c,idx); rasterizeSemiTransparentFlatShadedTriangle(a,c,d,idx);
}
void GLES2Rasterizer::rasterizeGouraudShadedQuad(Math::Point<float,3> const &a, Math::Point<float,3> const &b, Math::Point<float,3> const &c, Math::Point<float,3> const &d, UnsignedInt1B ia, UnsignedInt1B, UnsignedInt1B, UnsignedInt1B){
	rasterizeFlatShadedQuad(a,b,c,d,ia);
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
void GLES2Rasterizer::rasterize(Range<ASCIICharacter const> const&, Math::Point<SignedInt,2> const&, UnsignedInt1B, TextAlignment){}
void GLES2Rasterizer::rasterizeUserMessage(Range<ASCIICharacter const> const&, Math::Point<SignedInt,2> const&, TextAlignment){}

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
