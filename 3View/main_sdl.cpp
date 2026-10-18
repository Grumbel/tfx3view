#include "../framework/framework.hpp"
#include "../framework/Math.hpp"
#include "../framework/Text.hpp"
#include "../framework/output streams.hpp"
#include "../framework/posix/StandardOutputStream.hpp"
#include "../framework/posix/MappedFile.hpp"
#include "../libTFX/libTFX.hpp"
#include "../libTFX/FileSystem.hpp"
#include "ThreeView GLES2Rasterizer.hpp"
#include <SDL.h>
#include <cmath>
#include <cstring>

POSIX::StandardOutputStream stdOut(false);
POSIX::StandardOutputStream stdErr(true);
ASCIIStreamWriter out(stdOut);
ASCIIStreamWriter errors(stdErr);

#ifndef TFX3VIEW_BUILD_STAMP
#	define TFX3VIEW_BUILD_STAMP "unknown"
#endif
ASCIICharacter const buildDateAndTime[] = TFX3VIEW_BUILD_STAMP;

namespace {
	struct State {
		float rotX = 0.3f, rotY = 0.5f, distance = 200.f, zoom = 1.f;
		bool running = true, night = false, lmb = false, rmb = false;
		int mx = 0, my = 0;
		libTFX::ADF::TimeOfDay tod = libTFX::ADF::TimeOfDay::_1200to1400;
	};
	void onEvent(SDL_Event const & e, State & s, ThreeView::GLES2Rasterizer & rast) {
		switch (e.type) {
		case SDL_QUIT: s.running = false; break;
		case SDL_KEYDOWN:
			if (e.key.keysym.sym == SDLK_ESCAPE || e.key.keysym.sym == SDLK_q) s.running = false;
			if (e.key.keysym.sym == SDLK_n) s.night = !s.night;
			break;
		case SDL_MOUSEBUTTONDOWN:
			if (e.button.button == SDL_BUTTON_LEFT) { s.lmb = true; s.mx = e.button.x; s.my = e.button.y; }
			if (e.button.button == SDL_BUTTON_RIGHT) { s.rmb = true; s.mx = e.button.x; s.my = e.button.y; }
			break;
		case SDL_MOUSEBUTTONUP:
			if (e.button.button == SDL_BUTTON_LEFT) s.lmb = false;
			if (e.button.button == SDL_BUTTON_RIGHT) s.rmb = false;
			break;
		case SDL_MOUSEMOTION:
			if (s.lmb) {
				s.rotY += (e.motion.x - s.mx) * 0.01f;
				s.rotX += (e.motion.y - s.my) * 0.01f;
				s.mx = e.motion.x; s.my = e.motion.y;
			} else if (s.rmb) {
				s.distance += (e.motion.y - s.my) * 2.f;
				if (s.distance < 10.f) s.distance = 10.f;
				s.mx = e.motion.x; s.my = e.motion.y;
			}
			break;
		case SDL_MOUSEWHEEL:
			s.zoom *= (e.wheel.y > 0) ? 1.1f : (1.f / 1.1f);
			if (s.zoom < 0.05f) s.zoom = 0.05f;
			if (s.zoom > 20.f) s.zoom = 20.f;
			break;
		case SDL_WINDOWEVENT:
			if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
			    e.window.event == SDL_WINDOWEVENT_RESIZED)
				rast.onWindowResized();
			break;
		default: break;
		}
	}
	Math::Point<float,3> rot(Math::Point<float,3> p, float rx, float ry) {
		float cy=std::cos(ry), sy=std::sin(ry);
		float cx=std::cos(rx), sx=std::sin(rx);
		Math::Point<float,3> q{ p.x*cy + p.z*sy, p.y, -p.x*sy + p.z*cy };
		return Math::Point<float,3>{ q.x, q.y*cx - q.z*sx, q.y*sx + q.z*cx };
	}
}

SignedInt main(int argc, char ** argv) {
	out << "3View (SDL/GLES2 Linux port)\n"
	       "based on 3View 1.1 by Pjotr Krycztij\n"
	       "build " << buildDateAndTime << "\n\n";
	if (argc < 2) {
		out << "usage: 3view <path-to-.3-file>\n"
		       "Run from a game directory with did.dat or extracted 3/ files.\n";
		return 1;
	}
	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		errors << "SDL_Init: " << SDL_GetError() << "\n";
		return 1;
	}
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_Window * win = SDL_CreateWindow("3View (GLES2)",
		SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1024, 768,
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
	if (!win) {
		errors << "SDL_CreateWindow: " << SDL_GetError() << "\n";
		SDL_Quit();
		return 1;
	}
	try {
		libTFX::FileSystem files;
		ThreeView::GLES2Rasterizer rast(files, win, 0, 0);
		State st;
		out << "loading " << argv[1] << "\n";
		POSIX::ReadablyMappedFile shapeFile(argv[1]);
		out << "file size: " << lengthOf(shapeFile.range()) << " bytes\n";
		out << "controls: LMB rotate, RMB distance, wheel zoom, N night, Q/Esc quit\n";
		while (st.running) {
			SDL_Event e;
			while (SDL_PollEvent(&e)) onEvent(e, st, rast);
			rast.onProjectionChanged(st.zoom);
			rast.beginPureRasterization(st.tod, st.night, true);
			{
				float d = st.distance * 0.01f;
				auto a = rot({-50.f,-40.f,-d}, st.rotX, st.rotY);
				auto b = rot({ 50.f,-40.f,-d}, st.rotX, st.rotY);
				auto c = rot({  0.f, 50.f,-d}, st.rotX, st.rotY);
				rast.rasterizeFlatShadedTriangle(a,b,c,15);
				rast.rasterizeFlatShadedLineSegment(a,b,1);
				rast.rasterizeFlatShadedLineSegment(b,c,2);
				rast.rasterizeFlatShadedLineSegment(c,a,3);
			}
			rast.completeRasterization();
			SDL_Delay(16);
		}
	} catch (...) {
		errors << "fatal error\n";
		SDL_DestroyWindow(win); SDL_Quit();
		return 1;
	}
	SDL_DestroyWindow(win); SDL_Quit();
	return 0;
}
