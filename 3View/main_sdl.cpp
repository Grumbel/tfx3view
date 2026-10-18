#include "../framework/framework.hpp"
#include "../framework/Math.hpp"
#include "../framework/Text.hpp"
#include "../framework/output streams.hpp"
#include "../framework/posix/StandardOutputStream.hpp"
#include "../framework/platform.hpp"
#include "../libTFX/libTFX.hpp"
#include "../libTFX/FileSystem.hpp"
#include "../libTFX/ADF INI.hpp"
#include "../libTFX/ADF Shape.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "ThreeView GLES2Rasterizer.hpp"
#include <SDL.h>
#include <cmath>
#include <cstring>
#include <cstdio>

POSIX::StandardOutputStream stdOut(false);
POSIX::StandardOutputStream stdErr(true);
ASCIIStreamWriter out(stdOut);
ASCIIStreamWriter errors(stdErr);

#ifndef TFX3VIEW_BUILD_STAMP
#	define TFX3VIEW_BUILD_STAMP "unknown"
#endif
ASCIICharacter const buildDateAndTime[] = TFX3VIEW_BUILD_STAMP;

namespace {

	struct ViewerState {
		float rotationX = -0.4f; // pitch: negative = upright with Y-flipped projection
		float rotationY = 3.4f;
		float distance = 200.0f;
		float zoom = 1.75f;
		float panX = 0.0f; // view-space translation (middle-mouse drag)
		float panY = 0.0f;
		bool running = true;
		bool nightVision = false;
		bool leftDown = false;
		bool rightDown = false;
		bool middleDown = false;
		int lastMouseX = 0;
		int lastMouseY = 0;
		bool isInDebugMode = false;
		libTFX::ADF::TimeOfDay timeOfDay = libTFX::ADF::TimeOfDay::_1200to1400;
		libTFX::ADF::ShapeParameters parameters;
		UnsignedInt4B parameterUsageFlags = 0;
		UnsignedInt currentParameterSelection = 0;
	};

	void handleEvent(SDL_Event const & e, ViewerState & s, ThreeView::GLES2Rasterizer & rast) {
		switch (e.type) {
		case SDL_QUIT:
			s.running = false;
			break;
		case SDL_KEYDOWN:
			switch (e.key.keysym.sym) {
			case SDLK_ESCAPE:
			case SDLK_q:
				s.running = false;
				break;
			case SDLK_n:
				s.nightVision = !s.nightVision;
				break;
			case SDLK_F2: {
				UnsignedInt t = static_cast<UnsignedInt>(s.timeOfDay) + 1u;
				if (t >= static_cast<UnsignedInt>(libTFX::ADF::TimeOfDay::_number)) {
					t = 0;
				}
				s.timeOfDay = static_cast<libTFX::ADF::TimeOfDay>(t);
				out << "time of day: " << libTFX::ADF::asString(s.timeOfDay) << "\n";
				break;
			}
			case SDLK_F5:
				rast.takeScreenshot();
				break;
			case SDLK_F12:
				s.isInDebugMode = true;
				break;
			default:
				break;
			}
			break;
		case SDL_MOUSEBUTTONDOWN:
			if (e.button.button == SDL_BUTTON_LEFT) {
				s.leftDown = true;
				s.lastMouseX = e.button.x;
				s.lastMouseY = e.button.y;
			} else if (e.button.button == SDL_BUTTON_RIGHT) {
				s.rightDown = true;
				s.lastMouseX = e.button.x;
				s.lastMouseY = e.button.y;
			} else if (e.button.button == SDL_BUTTON_MIDDLE) {
				s.middleDown = true;
				s.lastMouseX = e.button.x;
				s.lastMouseY = e.button.y;
			}
			break;
		case SDL_MOUSEBUTTONUP:
			if (e.button.button == SDL_BUTTON_LEFT) s.leftDown = false;
			if (e.button.button == SDL_BUTTON_RIGHT) s.rightDown = false;
			if (e.button.button == SDL_BUTTON_MIDDLE) s.middleDown = false;
			break;
		case SDL_MOUSEMOTION:
			if (s.leftDown) {
				s.rotationY -= (e.motion.x - s.lastMouseX) / 256.0f;
				s.rotationX += (e.motion.y - s.lastMouseY) / 256.0f;
				s.lastMouseX = e.motion.x;
				s.lastMouseY = e.motion.y;
			} else if (s.rightDown) {
				s.distance *= Math::raisedToPower(1.05f, (e.motion.y - s.lastMouseY) / 10.0f);
				if (s.distance < 0.1f) s.distance = 0.1f;
				if (s.distance > 1.0e6f) s.distance = 1.0e6f;
				s.lastMouseX = e.motion.x;
				s.lastMouseY = e.motion.y;
			} else if (s.middleDown) {
				// Pan in view space; scale with distance/zoom so drag tracks the model on screen.
				float const scale = s.distance / (s.zoom * 256.0f);
				s.panX += float(e.motion.x - s.lastMouseX) * scale;
				s.panY += float(e.motion.y - s.lastMouseY) * scale;
				s.lastMouseX = e.motion.x;
				s.lastMouseY = e.motion.y;
			}
			break;
		case SDL_MOUSEWHEEL:
			s.zoom *= (e.wheel.y > 0) ? 1.15f : (1.0f / 1.15f);
			if (s.zoom < 0.01f) s.zoom = 0.01f;
			if (s.zoom > 500.0f) s.zoom = 500.0f;
			break;
		case SDL_WINDOWEVENT:
			if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
			    e.window.event == SDL_WINDOWEVENT_RESIZED) {
				rast.onWindowResized();
			}
			break;
		default:
			break;
		}
	}

	Math::Similarity<float, 3> computeWorldToView(ViewerState const & s) {
		auto result = Math::Similarities::rotationAboutYAxis(s.rotationY)
					+ Math::Similarities::rotationAboutXAxis(s.rotationX);
		result.columns[3].x = s.panX;
		result.columns[3].y = s.panY;
		result.columns[3].z = s.distance;
		return result;
	}

} // namespace

SignedInt main(int argc, char ** argv) {
	out << "3View (SDL/GLES2 Linux port)\n"
	       "based on 3View 1.1 by Pjotr Krycztij\n"
	       "build " << buildDateAndTime << "\n\n";

	if (argc < 2) {
		out << "usage: 3view <path-to-.3-file>\n"
		       "\n"
		       "Run with the current directory set to the game PROGRAM folder\n"
		       "(the one that contains did.dat and/or extracted 3/).\n"
		       "Extract archives with: tfxdat extract did.dat -o . 3/shape.3\n";
		return 1;
	}

	if (0 != SDL_Init(SDL_INIT_VIDEO)) {
		errors << "SDL_Init failed: " << SDL_GetError() << "\n";
		return 1;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	SDL_Window * window = SDL_CreateWindow(
		"3View (GLES2)",
		SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		1024, 768,
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
	);
	if (!window) {
		errors << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
		SDL_Quit();
		return 1;
	}

	try {
		libTFX::FileSystem files;
		out << "file system ready (major version "
		    << UnsignedInt(files.tfxMajorVersion()) << ")\n";

		// ThreeDFiles loads palette/texture INI tables from the game tree.
		// Required for shape texture slots; without game data this throws.
		libTFX::ADF::ThreeDFiles threeDFilesPerTimeOfDay(files);

		out << "opening shape: " << argv[1] << "\n";
		Platform::ReadablyMappedFile shapeFile(argv[1]);
		out << "loaded shape (" << lengthOf(shapeFile.range()) << " bytes)\n";

		libTFX::ADF::Shape shape(
			shapeFile.range(),
			threeDFilesPerTimeOfDay,
			files,
			&out
		);

		ThreeView::GLES2Rasterizer rasterizer(files, window, 0, 0);

		ViewerState state;
		// 3× radius leaves room to orbit; floor of 8 avoids starting inside tiny shapes.
		state.distance = float(maximumOf(8u, shape.logicalRadius() * 3u));
		state.parameterUsageFlags = shape.computeParameterUsage();
		while (Number(state.currentParameterSelection) < capacityOf(state.parameters.parameters)) {
			if (0u != (state.parameterUsageFlags & (1u << state.currentParameterSelection))) {
				break;
			}
			++state.currentParameterSelection;
		}
		state.parameters.flag0076DrawTerrain = true;
		state.parameters.flag007B = true;
		state.parameters.flag007C = true;
		state.parameters.flag0087DrawPlanes = true;
		state.parameters.flag0093DrawDetailedTerrain = true;
		state.parameters.flag0094 = true;
		state.parameters.isAGPAvailable = true;
		state.parameters.BUILD_TEXTURES = false;

		out << "logical radius: " << shape.logicalRadius() << "\n";
		out << "controls: LMB rotate, MMB pan, RMB distance, wheel zoom, N night, F2 time, F5 screenshot, F12 debug, Q/Esc quit\n";

		while (state.running) {
			SDL_Event e;
			while (SDL_PollEvent(&e)) {
				handleEvent(e, state, rasterizer);
			}

			if (!rasterizer.canRasterize()) {
				SDL_Delay(16);
				continue;
			}

			rasterizer.onProjectionChanged(state.zoom);
			rasterizer.beginPureRasterization(state.timeOfDay, state.nightVision, true,
				&threeDFilesPerTimeOfDay[state.timeOfDay]);

			auto const worldToView = computeWorldToView(state);
			auto const viewersDistance = SignedInt2B(rounded(originOf(worldToView).z));

			libTFX::ADF::ShapeRasterizeJob jobBuffer[1];
			auto jobs = range(toBeginningOf(jobBuffer), toBeginningOf(jobBuffer));
			shape.prepareRasterization(
				jobs.toEnd,
				state.parameters,
				viewersDistance,
				state.timeOfDay,
				worldToView
			);

			if (hasAny(jobs)) {
				if (state.isInDebugMode) {
					libTFX::ADF::rasterize<true>(
						rasterizer,
						jobs.toBeginning,
						jobs.toEnd,
						threeDFilesPerTimeOfDay,
						state.timeOfDay
					);
					state.isInDebugMode = false;
				} else {
					libTFX::ADF::rasterize<false>(
						rasterizer,
						jobs.toBeginning,
						jobs.toEnd,
						threeDFilesPerTimeOfDay,
						state.timeOfDay
					);
				}
			}

			// On-screen HUD so font/text path is exercised in the shape viewer.
			{
				char line[192];
				std::snprintf(line, sizeof line, "%s  ToD:%s  NV:%s",
					argv[1],
					libTFX::ADF::asString(state.timeOfDay),
					state.nightVision ? "on" : "off");
				rasterizer.rasterizeUserMessage(
					Text::range(line),
					Math::Point<SignedInt, 2>{ 8, 8 },
					libTFX::ADF::Rasterizer::TextAlignment::topLeft
				);
				char help[] = "LMB rot  MMB pan  RMB dist  wheel zoom  F5 shot  F2 time  N nvg  Q quit";
				rasterizer.rasterizeUserMessage(
					Text::range(help),
					Math::Point<SignedInt, 2>{ 8, 20 },
					libTFX::ADF::Rasterizer::TextAlignment::topLeft
				);
			}

			rasterizer.completeRasterization();
			SDL_Delay(16);
		}
	} catch (...) {
		errors << "\n"
		          "3view failed.\n"
		          "Typical causes:\n"
		          "  • shape path wrong or unreadable (see 'cannot open file' above)\n"
		          "  • working directory is not the game PROGRAM folder\n"
		          "  • did.dat missing and no extracted 3/init3d.txt or 3/red*.ini\n"
		          "  • shape extracted without palette/INI tables\n"
		          "\n"
		          "Try:\n"
		          "  cd /path/to/game/PROGRAM\n"
		          "  tfxdat extract did.dat -o . --paths /path/to/ef2000-shapes.paths\n"
		          "  3view 3/efa.3\n"
		          "or pass an absolute path to a .3 file while cwd is the game root.\n";
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
