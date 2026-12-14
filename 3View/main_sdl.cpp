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
#include <SDL3/SDL.h>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <vector>
#include <string>
#include <memory>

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
		float lastMouseX = 0.f;
		float lastMouseY = 0.f;
		bool isInDebugMode = false;
		libTFX::ADF::TimeOfDay timeOfDay = libTFX::ADF::TimeOfDay::_1200to1400;
		libTFX::ADF::ShapeParameters parameters;
		UnsignedInt4B parameterUsageFlags = 0;
		UnsignedInt currentParameterSelection = 0;
		// Shape browser (did.dat / ss\ssinfo.fn)
		std::vector<std::string> shapeNames;
		std::vector<char> shapeDead; // non-zero = failed to load; keep index stable
		size_t shapeIndex = 0;
		bool shapeDirty = false; // request load of shapeNames[shapeIndex]
		bool browserMode = false;
		int shapeNavDir = +1; // +1 forward / -1 backward when skipping unloadable entries
		bool fullscreen = false;
		float lastShapeRadius = 8.f; // for F = refit distance
	};

	// Parse ss\ssinfo.fn: decimal count then quoted identifiers ("EFA1").
	std::vector<std::string> parseSsinfoCatalog(Range<Byte const> const & bytes) {
		std::vector<std::string> names;
		Range<ASCIICharacter const> text = reinterpreted<ASCIICharacter const>(bytes);
		while (hasAny(text)) {
			Text::skipWhitespace(text);
			if (!hasAny(text)) break;
			if (*text.toBeginning == '"') {
				try {
					auto id = Text::readIdentifier(text);
					if (lengthOf(id) > 0 && lengthOf(id) <= 9) {
						names.emplace_back(id.toBeginning, id.toEnd);
					}
				} catch (...) {
					if (hasAny(text)) ++text.toBeginning;
				}
			} else {
				// Skip the leading count or any non-quoted token.
				++text.toBeginning;
			}
		}
		return names;
	}
	std::string shapePathFor(std::string const & id) {
		return std::string("3\\") + id + ".3";
	}

	UnsignedInt const shapeBatchStep = 10; // Page Up/Down and held-skip size

	bool shapeIsLive(ViewerState const & s, size_t index) {
		return index < s.shapeNames.size()
			&& (index >= s.shapeDead.size() || !s.shapeDead[index]);
	}

	// Move |delta| live entries in the given direction; skip known-dead slots.
	// While a load is already pending, only strengthen direction — do not walk
	// further so hold-repeat cannot jump past holes before they are marked dead.
	void selectShapeDelta(ViewerState & s, int delta) {
		if (s.shapeNames.empty() || delta == 0) return;
		int const step = (delta > 0) ? +1 : -1;
		s.shapeNavDir = step;
		if (s.shapeDirty) {
			return; // load/skip in progress; direction updated for the skipper
		}
		size_t const n = s.shapeNames.size();
		int left = (delta > 0) ? delta : -delta;
		size_t idx = s.shapeIndex;
		size_t guard = n;
		while (left > 0 && guard-- > 0) {
			idx = (step > 0) ? (idx + 1) % n : (idx + n - 1) % n;
			if (shapeIsLive(s, idx)) {
				--left;
			}
		}
		s.shapeIndex = idx;
		s.shapeDirty = true;
	}

	void markShapeDead(ViewerState & s, size_t index) {
		if (index >= s.shapeNames.size()) return;
		if (s.shapeDead.size() < s.shapeNames.size()) {
			s.shapeDead.resize(s.shapeNames.size(), 0);
		}
		s.shapeDead[index] = 1;
	}

	// ss\ssinfo.fn is a flat list (no official categories). Names often cluster by
	// prefix; this is a best-effort UI hint only.
	char const * categoryHintFor(std::string const & id) {
		auto starts = [&](char const * p) -> bool {
			size_t n = std::strlen(p);
			if (id.size() < n) return false;
			for (size_t i = 0; i < n; ++i) {
				char a = id[i], b = p[i];
				if (a >= 'A' && a <= 'Z') a = char(a - 'A' + 'a');
				if (b >= 'A' && b <= 'Z') b = char(b - 'A' + 'a');
				if (a != b) return false;
			}
			return true;
		};
		// Aircraft / fighters
		if (starts("efa") || starts("new_efa") || starts("mig") || starts("su2") || starts("su3")
			|| starts("f15") || starts("f16") || starts("f18") || starts("f22") || starts("f117")
			|| starts("torn") || starts("jagu") || starts("harr") || starts("mirage")
			|| starts("rafale") || starts("typh") || starts("gripen") || starts("a10")
			|| starts("b52") || starts("b1") || starts("b2") || starts("c130") || starts("c5")
			|| starts("kc") || starts("awac") || starts("e3") || starts("an12") || starts("an24")
			|| starts("il76") || starts("tu16") || starts("tu22") || starts("tu95")
			|| starts("bear") || starts("backfire") || starts("foxbat") || starts("foxhound"))
			return "aircraft";
		if (starts("hind") || starts("hip") || starts("hokum") || starts("havoc")
			|| starts("apache") || starts("cobra") || starts("chino") || starts("huey")
			|| starts("blackh") || starts("lynx") || starts("puma") || starts("heli"))
			return "helicopter";
		if (starts("tank") || starts("t80") || starts("t72") || starts("m1") || starts("bradley")
			|| starts("bmp") || starts("apc") || starts("truck") || starts("jeeb") || starts("jeep")
			|| starts("sam") || starts("aaa") || starts("zsu") || starts("scud") || starts("arty"))
			return "ground";
		if (starts("ship") || starts("boat") || starts("frigate") || starts("carrier")
			|| starts("cruiser") || starts("sub") || starts("oilrig") || starts("tanker"))
			return "naval";
		if (starts("air_") || starts("bldg") || starts("build") || starts("tower")
			|| starts("hangar") || starts("runway") || starts("rwy") || starts("taxi")
			|| starts("ctrl") || starts("twr") || starts("fuel") || starts("depot")
			|| starts("bridge") || starts("road") || starts("tree") || starts("rock")
			|| starts("house") || starts("barn") || starts("tent") || starts("camp"))
			return "scenery";
		if (starts("bomb") || starts("miss") || starts("mssl") || starts("rocket")
			|| starts("agm") || starts("aim") || starts("aam") || starts("gbu")
			|| starts("flare") || starts("chaff") || starts("smoke") || starts("explo"))
			return "ordnance";
		return "other";
	}

	void applyDefaultShapeFlags(libTFX::ADF::ShapeParameters & p) {
		p.flag0076DrawTerrain = true;
		p.flag007B = true;
		p.flag007C = true;
		p.flag0087DrawPlanes = true;
		p.flag0093DrawDetailedTerrain = true;
		p.flag0094 = true;
		p.isAGPAvailable = true;
		p.BUILD_TEXTURES = false;
	}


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
		// Triggers are 0…32767 on most controllers via the Gamepad API.
		float n = float(value) / 32767.0f;
		if (n < 0.05f) return 0.0f;
		if (n > 1.0f) n = 1.0f;
		return n;
	}

	struct Gamepad {
		SDL_Gamepad * pad = nullptr;
		SDL_JoystickID instanceId = 0;
		// Edge detection for buttons
		bool prevA = false, prevB = false, prevX = false, prevY = false;
		bool prevBack = false, prevStart = false;
		bool prevDpadL = false, prevDpadR = false;
		bool prevDpadU = false, prevDpadD = false;
		bool prevLB = false, prevRB = false;
		// Hold-to-repeat for shape D-pad (seconds until next step)
		float dpadLRepeat = 0.f;
		float dpadRRepeat = 0.f;

		void close() {
			if (pad) {
				SDL_CloseGamepad(pad);
				pad = nullptr;
				instanceId = 0;
			}
		}

		// SDL3 identifies gamepads by joystick instance id, not a device index.
		bool openId(SDL_JoystickID id) {
			if (!SDL_IsGamepad(id)) return false;
			SDL_Gamepad * c = SDL_OpenGamepad(id);
			if (!c) return false;
			close();
			pad = c;
			instanceId = SDL_GetGamepadID(c);
			char const * name = SDL_GetGamepadName(c);
			out << "gamepad: " << (name ? name : "unknown") << "\n";
			return true;
		}

		void openFirst() {
			int count = 0;
			SDL_JoystickID * ids = SDL_GetGamepads(&count);
			if (!ids) return;
			for (int i = 0; i < count; ++i) {
				if (openId(ids[i])) break;
			}
			SDL_free(ids);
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
	// Continuous axes + edge-triggered buttons. Call once per frame after PollEvent.
	void applyGamepad(Gamepad & gp, ViewerState & s, ThreeView::GLES2Rasterizer & rast, float dt) {
		if (!gp.pad) return;
		if (!SDL_GamepadConnected(gp.pad)) {
			gp.close();
			return;
		}

		// --- Analog: left stick = rotate (LMB), right stick = pan (MMB) ---
		float const lx = axisNorm(SDL_GetGamepadAxis(gp.pad, SDL_GAMEPAD_AXIS_LEFTX));
		float const ly = axisNorm(SDL_GetGamepadAxis(gp.pad, SDL_GAMEPAD_AXIS_LEFTY));
		float const rx = axisNorm(SDL_GetGamepadAxis(gp.pad, SDL_GAMEPAD_AXIS_RIGHTX));
		float const ry = axisNorm(SDL_GetGamepadAxis(gp.pad, SDL_GAMEPAD_AXIS_RIGHTY));

		float const rotSpeed = 1.8f * dt; // rad/s at full deflection
		s.rotationY -= lx * rotSpeed;
		s.rotationX += ly * rotSpeed;

		float const panSpeed = (s.distance / (s.zoom * 2.5f)) * dt;
		s.panX += rx * panSpeed;
		s.panY += ry * panSpeed;

		// --- Triggers: L2 closer, R2 farther (RMB distance) ---
		float const l2 = triggerNorm(SDL_GetGamepadAxis(gp.pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER));
		float const r2 = triggerNorm(SDL_GetGamepadAxis(gp.pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
		if (l2 > 0.0f || r2 > 0.0f) {
			float const factor = Math::raisedToPower(1.0f + 2.5f * dt, r2 - l2);
			s.distance *= factor;
			if (s.distance < 0.1f) s.distance = 0.1f;
			if (s.distance > 1.0e6f) s.distance = 1.0e6f;
		}

		// --- Buttons (edge triggered) ---
		auto pressed = [&](SDL_GamepadButton b) -> bool {
			return SDL_GetGamepadButton(gp.pad, b);
		};
		// Face buttons are positional: south/east/west/north = Xbox A/B/X/Y.
		bool const a = pressed(SDL_GAMEPAD_BUTTON_SOUTH);
		bool const b = pressed(SDL_GAMEPAD_BUTTON_EAST);
		bool const x = pressed(SDL_GAMEPAD_BUTTON_WEST);
		bool const y = pressed(SDL_GAMEPAD_BUTTON_NORTH);
		bool const back = pressed(SDL_GAMEPAD_BUTTON_BACK);
		bool const start = pressed(SDL_GAMEPAD_BUTTON_START);
		bool const dL = pressed(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
		bool const dR = pressed(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
		bool const dU = pressed(SDL_GAMEPAD_BUTTON_DPAD_UP);
		bool const dD = pressed(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
		bool const lb = pressed(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
		bool const rb = pressed(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);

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
		// D-pad L/R: shape step with hold-to-repeat (keyboard keys use OS auto-repeat).
		auto holdStep = [&](bool down, bool prev, float & timer, int delta) {
			if (!down) {
				timer = 0.f;
				return;
			}
			if (!prev) {
				selectShapeDelta(s, delta);
				timer = 0.35f; // initial delay before auto-repeat
				return;
			}
			timer -= dt;
			while (timer <= 0.f) {
				selectShapeDelta(s, delta);
				timer += 0.07f; // repeat interval while held
			}
		};
		holdStep(dL, gp.prevDpadL, gp.dpadLRepeat, -1);
		holdStep(dR, gp.prevDpadR, gp.dpadRRepeat, +1);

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


	void handleEvent(SDL_Event const & e, ViewerState & s, ThreeView::GLES2Rasterizer & rast, Gamepad & gp, SDL_Window * window) {
		switch (e.type) {
		case SDL_EVENT_QUIT:
			s.running = false;
			break;
		case SDL_EVENT_KEY_DOWN:
			switch (e.key.key) {
			case SDLK_ESCAPE:
			case SDLK_Q:
				s.running = false;
				break;
			case SDLK_N:
				s.nightVision = !s.nightVision;
				break;
			case SDLK_F2:
				cycleTimeOfDay(s);
				break;
			case SDLK_F5:
				rast.takeScreenshot();
				break;
			case SDLK_F11:
				s.fullscreen = !s.fullscreen;
				SDL_SetWindowFullscreen(window, s.fullscreen);
				rast.onWindowResized();
				break;
			case SDLK_RETURN:
			case SDLK_KP_ENTER:
				if (e.key.mod & SDL_KMOD_ALT) {
					s.fullscreen = !s.fullscreen;
					SDL_SetWindowFullscreen(window, s.fullscreen);
					rast.onWindowResized();
				}
				break;
			case SDLK_F:
				// Refit orbit distance to current shape (keeps zoom / FOV).
				s.distance = float(maximumOf(8u, UnsignedInt(s.lastShapeRadius * 3.f + 0.5f)));
				s.panX = 0.f;
				s.panY = 0.f;
				break;
			case SDLK_F12:
				s.isInDebugMode = true;
				break;
			case SDLK_LEFTBRACKET:
			case SDLK_COMMA:
			case SDLK_LEFT:
				selectShapeDelta(s, -1);
				break;
			case SDLK_RIGHTBRACKET:
			case SDLK_PERIOD:
			case SDLK_RIGHT:
				selectShapeDelta(s, +1);
				break;
			case SDLK_PAGEUP:
				selectShapeDelta(s, -int(shapeBatchStep));
				break;
			case SDLK_PAGEDOWN:
				selectShapeDelta(s, +int(shapeBatchStep));
				break;
			case SDLK_HOME:
				if (!s.shapeNames.empty()) {
					s.shapeNavDir = -1;
					s.shapeIndex = 0;
					s.shapeDirty = true;
				}
				break;
			case SDLK_END:
				if (!s.shapeNames.empty()) {
					s.shapeNavDir = +1;
					s.shapeIndex = s.shapeNames.size() - 1;
					s.shapeDirty = true;
				}
				break;
			default:
				break;
			}
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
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
		case SDL_EVENT_MOUSE_BUTTON_UP:
			if (e.button.button == SDL_BUTTON_LEFT) s.leftDown = false;
			if (e.button.button == SDL_BUTTON_RIGHT) s.rightDown = false;
			if (e.button.button == SDL_BUTTON_MIDDLE) s.middleDown = false;
			break;
		case SDL_EVENT_MOUSE_MOTION:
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
		case SDL_EVENT_MOUSE_WHEEL:
			// integer_y is whole notches; fractional precision wheels stay at 0 until then.
			if (e.wheel.integer_y != 0) {
				s.zoom *= (e.wheel.integer_y > 0) ? 1.15f : (1.0f / 1.15f);
				if (s.zoom < 0.01f) s.zoom = 0.01f;
				if (s.zoom > 500.0f) s.zoom = 500.0f;
			}
			break;
		case SDL_EVENT_WINDOW_RESIZED:
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
			rast.onWindowResized();
			break;
		case SDL_EVENT_GAMEPAD_ADDED:
			if (!gp.pad) {
				gp.openId(e.gdevice.which);
			}
			break;
		case SDL_EVENT_GAMEPAD_REMOVED:
			if (gp.pad && e.gdevice.which == gp.instanceId) {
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

	// Args:
	//   3view                  — browser mode (did.dat + ss\ssinfo.fn)
	//   3view <shape.3>        — open one shape; still enables browser if ssinfo exists
	//   3view --list           — print catalog and exit
	bool listOnly = false;
	char const * initialShapeArg = nullptr;
	for (int i = 1; i < argc; ++i) {
		if (0 == std::strcmp(argv[i], "--list") || 0 == std::strcmp(argv[i], "-l")) {
			listOnly = true;
		} else if (0 == std::strcmp(argv[i], "--help") || 0 == std::strcmp(argv[i], "-h")) {
			out << "usage: 3view [shape.3 | --list]\n"
			       "\n"
			       "cwd must be the game PROGRAM folder (did.dat and/or extracted files).\n"
			       "With no arguments, loads ss\\ssinfo.fn and lets you switch models in-app.\n"
			       "Keys: [ ] or Left/Right — previous/next shape\n";
			return 0;
		} else {
			initialShapeArg = argv[i];
		}
	}

	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
		errors << "SDL_Init failed: " << SDL_GetError() << "\n";
		return 1;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	SDL_Window * window = SDL_CreateWindow(
		"3View (GLES2)",
		1024, 768,
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
	);
	if (!window) {
		errors << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
		SDL_Quit();
		return 1;
	}
	SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

	try {
		libTFX::FileSystem files;
		out << "file system ready (major version "
		    << UnsignedInt(files.tfxMajorVersion()) << ")\n";

		libTFX::ADF::ThreeDFiles threeDFilesPerTimeOfDay(files);

		ViewerState state;
		applyDefaultShapeFlags(state.parameters);

		// Build shape catalog from ss\ssinfo.fn when available.
		try {
			auto const ssinfo = files[Text::range("ss\\ssinfo.fn")];
			state.shapeNames = parseSsinfoCatalog(ssinfo);
			state.shapeDead.assign(state.shapeNames.size(), 0);
			out << "catalog: " << UnsignedInt(state.shapeNames.size())
			    << " shapes from ss\\ssinfo.fn\n";
			state.browserMode = !state.shapeNames.empty();
		} catch (...) {
			out << "ss\\ssinfo.fn not found; shape browser limited\n";
		}

		if (listOnly) {
			if (state.shapeNames.empty()) {
				errors << "no catalog to list\n";
				SDL_DestroyWindow(window);
				SDL_Quit();
				return 1;
			}
			for (size_t i = 0; i < state.shapeNames.size(); ++i) {
				out << UnsignedInt(i) << "  3\\" << state.shapeNames[i].c_str() << ".3\n";
			}
			SDL_DestroyWindow(window);
			SDL_Quit();
			return 0;
		}

		std::unique_ptr<libTFX::ADF::Shape> shape;
		std::string currentLabel;

		auto tryLoadIndex = [&](size_t index) -> bool {
			if (index >= state.shapeNames.size()) return false;
			std::string const path = shapePathFor(state.shapeNames[index]);
			try {
				auto const data = files[Text::range(path.c_str())];
				shape.reset(new libTFX::ADF::Shape(data, threeDFilesPerTimeOfDay, files, &out));
				currentLabel = path;
				state.shapeIndex = index;
				state.distance = float(maximumOf(8u, shape->logicalRadius() * 3u));
				state.panX = 0.0f;
				state.panY = 0.0f;
				state.parameterUsageFlags = shape->computeParameterUsage();
				state.lastShapeRadius = float(shape->logicalRadius());
				state.currentParameterSelection = 0;
				while (Number(state.currentParameterSelection) < capacityOf(state.parameters.parameters)) {
					if (0u != (state.parameterUsageFlags & (1u << state.currentParameterSelection))) {
						break;
					}
					++state.currentParameterSelection;
				}
				out << "loaded " << path.c_str() << " (" << shape->logicalRadius() << " radius)\n";
				SDL_SetWindowTitle(window, (std::string("3View — ") + path).c_str());
				return true;
			} catch (...) {
				out << "skip " << path.c_str() << " (load failed)\n";
				return false;
			}
		};

		auto tryLoadFilesystemPath = [&](char const * fsPath) -> bool {
			try {
				Platform::ReadablyMappedFile shapeFile(fsPath);
				shape.reset(new libTFX::ADF::Shape(
					shapeFile.range(), threeDFilesPerTimeOfDay, files, &out));
				currentLabel = fsPath;
				state.distance = float(maximumOf(8u, shape->logicalRadius() * 3u));
				state.panX = 0.0f;
				state.panY = 0.0f;
				state.parameterUsageFlags = shape->computeParameterUsage();
				state.lastShapeRadius = float(shape->logicalRadius());
				state.currentParameterSelection = 0;
				out << "loaded " << fsPath << " (" << shape->logicalRadius() << " radius)\n";
				SDL_SetWindowTitle(window, (std::string("3View — ") + fsPath).c_str());
				// If catalog has a matching id, sync index.
				{
					char const * base = fsPath;
					for (char const * p = fsPath; *p; ++p) {
						if (*p == '/' || *p == '\\') base = p + 1;
					}
					std::string id = base;
					if (id.size() > 2 && (id[id.size()-2] == '.' || id.find(".3") != std::string::npos)) {
						auto dot = id.rfind('.');
						if (dot != std::string::npos) id.resize(dot);
					}
					for (size_t i = 0; i < state.shapeNames.size(); ++i) {
						if (state.shapeNames[i] == id) {
							state.shapeIndex = i;
							state.browserMode = true;
							break;
						}
					}
				}
				return true;
			} catch (...) {
				return false;
			}
		};

		bool loaded = false;
		if (initialShapeArg) {
			loaded = tryLoadFilesystemPath(initialShapeArg);
			if (!loaded) {
				// Treat as shape id or game path
				std::string arg = initialShapeArg;
				std::string id = arg;
				if (id.size() > 2 && id[0] == '3' && (id[1] == '/' || id[1] == '\\')) {
					id = id.substr(2);
				}
				auto dot = id.rfind('.');
				if (dot != std::string::npos) id.resize(dot);
				if (state.shapeNames.empty()) {
					state.shapeNames.push_back(id);
					state.shapeDead.push_back(0);
					state.browserMode = true;
				}
				for (size_t i = 0; i < state.shapeNames.size(); ++i) {
					if (state.shapeNames[i] == id) {
						loaded = tryLoadIndex(i);
						break;
					}
				}
				if (!loaded) {
					state.shapeNames.insert(state.shapeNames.begin(), id);
					state.shapeDead.insert(state.shapeDead.begin(), 0);
					loaded = tryLoadIndex(0);
				}
			}
		} else if (!state.shapeNames.empty()) {
			// Browser mode: first successfully loadable shape
			for (size_t i = 0; i < state.shapeNames.size(); ++i) {
				if (tryLoadIndex(i)) { loaded = true; break; }
			}
		}

		if (!loaded || !shape) {
			errors << "no shape could be loaded\n"
			          "cwd should be the game PROGRAM folder with did.dat (or extracted 3/)\n";
			SDL_DestroyWindow(window);
			SDL_Quit();
			return 1;
		}

		ThreeView::GLES2Rasterizer rasterizer(files, window, 0, 0);

		out << "controls: LMB rotate, MMB pan, RMB distance, wheel zoom,\n"
		       "          [ ] shape, PgUp/Dn x10, Home/End, F11/Alt+Enter fullscreen, F refit, N night, F2 ToD, F5 shot, Q quit\n";
		out << "gamepad: L-stick rotate, R-stick pan, L2/R2 distance, LB/RB zoom,\n"
		       "         D-pad L/R shape (hold to repeat), A ToD, B night, X shot, Y debug, Back pan-reset, Start quit\n";

		Gamepad gamepad;
		gamepad.openFirst();

		Uint64 prevTicks = SDL_GetTicks();
		while (state.running) {
			Uint64 const now = SDL_GetTicks();
			float dt = float(now - prevTicks) * (1.0f / 1000.0f);
			prevTicks = now;
			if (dt < 0.0f) dt = 0.0f;
			if (dt > 0.1f) dt = 0.1f; // avoid jumps after stalls

			SDL_Event e;
			while (SDL_PollEvent(&e)) {
				handleEvent(e, state, rasterizer, gamepad, window);
			}
			applyGamepad(gamepad, state, rasterizer, dt);

			if (state.shapeDirty && state.browserMode && !state.shapeNames.empty()) {
				state.shapeDirty = false;
				int const step = (state.shapeNavDir >= 0) ? +1 : -1;
				size_t const n = state.shapeNames.size();
				size_t attempts = n;
				bool ok = false;
				while (attempts-- > 0) {
					if (state.shapeIndex >= n) state.shapeIndex = 0;
					if (!shapeIsLive(state, state.shapeIndex)) {
						state.shapeIndex = (step > 0)
							? (state.shapeIndex + 1) % n
							: (state.shapeIndex + n - 1) % n;
						continue;
					}
					std::string const path = shapePathFor(state.shapeNames[state.shapeIndex]);
					try {
						auto const data = files[Text::range(path.c_str())];
						shape.reset(new libTFX::ADF::Shape(data, threeDFilesPerTimeOfDay, files, &out));
						currentLabel = path;
						state.panX = 0.0f;
						state.panY = 0.0f;
						state.parameterUsageFlags = shape->computeParameterUsage();
						state.lastShapeRadius = float(shape->logicalRadius());
						out << "loaded " << path.c_str() << " (" << shape->logicalRadius() << " radius)\n";
						SDL_SetWindowTitle(window, (std::string("3View — ") + path).c_str());
						ok = true;
						break;
					} catch (...) {
						out << "skip (marked dead): " << path.c_str() << "\n";
						markShapeDead(state, state.shapeIndex);
						state.shapeIndex = (step > 0)
							? (state.shapeIndex + 1) % n
							: (state.shapeIndex + n - 1) % n;
					}
				}
				if (!ok) {
					errors << "no further shapes could be loaded\n";
				}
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
			shape->prepareRasterization(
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
				if (state.browserMode && !state.shapeNames.empty()) {
					char const * cat = categoryHintFor(state.shapeNames[state.shapeIndex]);
					std::snprintf(line, sizeof line, "[%u/%u] %s (%s)  ToD:%s  NV:%s",
						UnsignedInt(state.shapeIndex + 1),
						UnsignedInt(state.shapeNames.size()),
						currentLabel.c_str(),
						cat,
						libTFX::ADF::asString(state.timeOfDay),
						state.nightVision ? "on" : "off");
				} else {
					std::snprintf(line, sizeof line, "%s  ToD:%s  NV:%s",
						currentLabel.c_str(),
						libTFX::ADF::asString(state.timeOfDay),
						state.nightVision ? "on" : "off");
				}
				// Status at top-left; help anchored to bottom-left so scaled fonts never collide.
				SignedInt const margin = 8;
				rasterizer.rasterizeUserMessage(
					Text::range(line),
					Math::Point<SignedInt, 2>{ margin, margin },
					libTFX::ADF::Rasterizer::TextAlignment::topLeft
				);
				char help[] = "[ ] shape  PgUp/Dn  F11 full  F fit | pad: D-pad L/R hold  A ToD  Start quit";
				SignedInt const bottomY = SignedInt(rasterizer.screenHeight()) - margin;
				rasterizer.rasterizeUserMessage(
					Text::range(help),
					Math::Point<SignedInt, 2>{ margin, bottomY > margin ? bottomY : margin },
					libTFX::ADF::Rasterizer::TextAlignment::bottomLeft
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
