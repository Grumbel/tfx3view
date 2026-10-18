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

	// Deadzone for analog sticks (SDL axis is −32768…32767).
	float axisNorm(Sint16 value, float deadzone = 0.18f) {
		float n = float(value) / 32767.0f;
		if (n > 1.0f) n = 1.0f;
		if (n < -1.0f) n = -1.0f;
		if (n > -deadzone && n < deadzone) return 0.0f;
		// Rescale so motion starts at 0 just outside the deadzone.
		float const sign = n < 0.0f ? -1.0f : 1.0f;
		return sign * (std::fabs(n) - deadzone) / (1.0f - deadzone);
	}

	float triggerNorm(Sint16 value) {
		// Triggers are 0…32767 on most controllers via GameController API.
		float n = float(value) / 32767.0f;
		if (n < 0.05f) return 0.0f;
		if (n > 1.0f) n = 1.0f;
		return n;
	}

	struct Gamepad {
		SDL_GameController * pad = nullptr;
		SDL_JoystickID instanceId = -1;
		// Edge detection for buttons
		bool prevA = false, prevB = false, prevX = false, prevY = false;
		bool prevBack = false, prevStart = false;
		bool prevDpadL = false, prevDpadR = false;
		bool prevDpadU = false, prevDpadD = false;
		bool prevLB = false, prevRB = false;

		void close() {
			if (pad) {
				SDL_GameControllerClose(pad);
				pad = nullptr;
				instanceId = -1;
			}
		}

		bool openIndex(int index) {
			if (!SDL_IsGameController(index)) return false;
			SDL_GameController * c = SDL_GameControllerOpen(index);
			if (!c) return false;
			close();
			pad = c;
			instanceId = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
			out << "gamepad: " << SDL_GameControllerName(c) << "\n";
			return true;
		}

		void openFirst() {
			int const n = SDL_NumJoysticks();
			for (int i = 0; i < n; ++i) {
				if (openIndex(i)) return;
			}
		}
	};

	void cycleTimeOfDay(ViewerState & s) {
		UnsignedInt t = static_cast<UnsignedInt>(s.timeOfDay) + 1u;
		if (t >= static_cast<UnsignedInt>(libTFX::ADF::TimeOfDay::_number)) {
			t = 0;
		}
		s.timeOfDay = static_cast<libTFX::ADF::TimeOfDay>(t);
		out << "time of day: " << libTFX::ADF::asString(s.timeOfDay) << "\n";
	}

	void cycleTimeOfDayBack(ViewerState & s) {
		UnsignedInt t = static_cast<UnsignedInt>(s.timeOfDay);
		if (t == 0) {
			t = static_cast<UnsignedInt>(libTFX::ADF::TimeOfDay::_number) - 1u;
		} else {
			--t;
		}
		s.timeOfDay = static_cast<libTFX::ADF::TimeOfDay>(t);
		out << "time of day: " << libTFX::ADF::asString(s.timeOfDay) << "\n";
	}

	// Continuous axes + edge-triggered buttons. Call once per frame after PollEvent.
	void applyGamepad(Gamepad & gp, ViewerState & s, ThreeView::GLES2Rasterizer & rast, float dt) {
		if (!gp.pad) return;
		if (!SDL_GameControllerGetAttached(gp.pad)) {
			gp.close();
			return;
		}

		// --- Analog: left stick = rotate (LMB), right stick = pan (MMB) ---
		float const lx = axisNorm(SDL_GameControllerGetAxis(gp.pad, SDL_CONTROLLER_AXIS_LEFTX));
		float const ly = axisNorm(SDL_GameControllerGetAxis(gp.pad, SDL_CONTROLLER_AXIS_LEFTY));
		float const rx = axisNorm(SDL_GameControllerGetAxis(gp.pad, SDL_CONTROLLER_AXIS_RIGHTX));
		float const ry = axisNorm(SDL_GameControllerGetAxis(gp.pad, SDL_CONTROLLER_AXIS_RIGHTY));

		float const rotSpeed = 1.8f * dt; // rad/s at full deflection
		s.rotationY -= lx * rotSpeed;
		s.rotationX += ly * rotSpeed;

		float const panSpeed = (s.distance / (s.zoom * 2.5f)) * dt;
		s.panX += rx * panSpeed;
		s.panY += ry * panSpeed;

		// --- Triggers: L2 closer, R2 farther (RMB distance) ---
		float const l2 = triggerNorm(SDL_GameControllerGetAxis(gp.pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT));
		float const r2 = triggerNorm(SDL_GameControllerGetAxis(gp.pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
		if (l2 > 0.0f || r2 > 0.0f) {
			float const factor = Math::raisedToPower(1.0f + 2.5f * dt, r2 - l2);
			s.distance *= factor;
			if (s.distance < 0.1f) s.distance = 0.1f;
			if (s.distance > 1.0e6f) s.distance = 1.0e6f;
		}

		// --- Buttons (edge triggered) ---
		auto pressed = [&](SDL_GameControllerButton b) -> bool {
			return SDL_GameControllerGetButton(gp.pad, b) != 0;
		};
		bool const a = pressed(SDL_CONTROLLER_BUTTON_A);
		bool const b = pressed(SDL_CONTROLLER_BUTTON_B);
		bool const x = pressed(SDL_CONTROLLER_BUTTON_X);
		bool const y = pressed(SDL_CONTROLLER_BUTTON_Y);
		bool const back = pressed(SDL_CONTROLLER_BUTTON_BACK);
		bool const start = pressed(SDL_CONTROLLER_BUTTON_START);
		bool const dL = pressed(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
		bool const dR = pressed(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
		bool const dU = pressed(SDL_CONTROLLER_BUTTON_DPAD_UP);
		bool const dD = pressed(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
		bool const lb = pressed(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
		bool const rb = pressed(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);

		if (a && !gp.prevA) cycleTimeOfDay(s);
		if (b && !gp.prevB) {
			s.nightVision = !s.nightVision;
			out << "night vision: " << (s.nightVision ? "on" : "off") << "\n";
		}
		if (x && !gp.prevX) rast.takeScreenshot();
		if (y && !gp.prevY) s.isInDebugMode = true;
		if (start && !gp.prevStart) s.running = false;
		if (back && !gp.prevBack) {
			// Reset view translation / modest recentre of rotation.
			s.panX = 0.0f;
			s.panY = 0.0f;
			out << "pan reset\n";
		}
		if (dR && !gp.prevDpadR) cycleTimeOfDay(s);
		if (dL && !gp.prevDpadL) cycleTimeOfDayBack(s);
		if (dU && !gp.prevDpadU) {
			s.zoom *= 1.15f;
			if (s.zoom > 500.0f) s.zoom = 500.0f;
		}
		if (dD && !gp.prevDpadD) {
			s.zoom *= (1.0f / 1.15f);
			if (s.zoom < 0.01f) s.zoom = 0.01f;
		}
		// Shoulders also zoom (held = continuous)
		if (lb) {
			s.zoom *= Math::raisedToPower(1.0f / 1.15f, dt * 4.0f);
			if (s.zoom < 0.01f) s.zoom = 0.01f;
		}
		if (rb) {
			s.zoom *= Math::raisedToPower(1.15f, dt * 4.0f);
			if (s.zoom > 500.0f) s.zoom = 500.0f;
		}

		gp.prevA = a; gp.prevB = b; gp.prevX = x; gp.prevY = y;
		gp.prevBack = back; gp.prevStart = start;
		gp.prevDpadL = dL; gp.prevDpadR = dR;
		gp.prevDpadU = dU; gp.prevDpadD = dD;
		gp.prevLB = lb; gp.prevRB = rb;
	}


	void handleEvent(SDL_Event const & e, ViewerState & s, ThreeView::GLES2Rasterizer & rast, Gamepad & gp) {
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
			case SDLK_F2:
				cycleTimeOfDay(s);
				break;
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
		case SDL_CONTROLLERDEVICEADDED:
			if (!gp.pad) {
				gp.openIndex(e.cdevice.which);
			}
			break;
		case SDL_CONTROLLERDEVICEREMOVED:
			if (gp.pad && e.cdevice.which == gp.instanceId) {
				out << "gamepad disconnected\n";
				gp.close();
				gp.openFirst(); // try another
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

	if (0 != SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) {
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
		out << "gamepad: L-stick rotate, R-stick pan, L2/R2 distance, LB/RB or D-pad zoom,\n"
		       "         A/D-pad ToD, B night, X screenshot, Y debug, Back reset pan, Start quit\n";

		Gamepad gamepad;
		gamepad.openFirst();

		Uint32 prevTicks = SDL_GetTicks();
		while (state.running) {
			Uint32 const now = SDL_GetTicks();
			float dt = float(now - prevTicks) * (1.0f / 1000.0f);
			prevTicks = now;
			if (dt < 0.0f) dt = 0.0f;
			if (dt > 0.1f) dt = 0.1f; // avoid jumps after stalls

			SDL_Event e;
			while (SDL_PollEvent(&e)) {
				handleEvent(e, state, rasterizer, gamepad);
			}
			applyGamepad(gamepad, state, rasterizer, dt);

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
				char help[] = "LMB rot MMB pan RMB dist | pad: L rot R pan L2/R2 dist A ToD B nvg X shot Start quit";
				rasterizer.rasterizeUserMessage(
					Text::range(help),
					Math::Point<SignedInt, 2>{ 8, 20 },
					libTFX::ADF::Rasterizer::TextAlignment::topLeft
				);
			}

			rasterizer.completeRasterization();
			SDL_Delay(16);
		}
		gamepad.close();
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
