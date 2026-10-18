#include "../framework/framework.hpp"
#include "../framework/Math.hpp"
#include "../framework/Text.hpp"
#include "../framework/output streams.hpp"
#include "../framework/posix/StandardOutputStream.hpp"
#include "../framework/platform.hpp"
#include "../framework/RangeWithCapacity.hpp"
#include "../libTFX/libTFX.hpp"
#include "../libTFX/FileSystem.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"
#include "../libTFX/ADF Shape.hpp"
#include "../libTFX/ShapeList.hpp"
#include "../libTFX/ADF Supershape.hpp"
#include "../libTFX/EF2000 SupershapeList.hpp"
#include "../libTFX/EF2000 World.hpp"
#include "../libTFX/EF2000 TargetList.hpp"
#include "../3View/ThreeView GLES2Rasterizer.hpp"
#include "TFXplorer.hpp"
#include <SDL.h>
#include <cmath>
#include <cstdio>
#include <cstring>

POSIX::StandardOutputStream stdOut(false);
POSIX::StandardOutputStream stdErr(true);
ASCIIStreamWriter out(stdOut);
ASCIIStreamWriter errors(stdErr);

#ifndef TFX3VIEW_BUILD_STAMP
#	define TFX3VIEW_BUILD_STAMP "unknown"
#endif

namespace Math {
	namespace Similarities {
		Similarity<float, 3> const rotationOfPolarViewer(Angle const & x, Angle const & y);
	}
}

namespace {

	struct Keys {
		bool w=false, a=false, s=false, d=false, q=false, e=false, shift=false;
		bool rmb=false;
	};

	void clampPitch(Math::Angle & rotX) {
		// Mirror TFX2Session clamp: keep pitch out of upside-down zones.
		if (isWithin(0x80000000u, rotX.unorm, 0xBFFFFFFFu)) {
			rotX.unorm = 0xC0000001u;
		} else if (isWithin(0x40000000u, rotX.unorm, 0x7FFFFFFFu)) {
			rotX.unorm = 0x3FFFFFFFu;
		}
	}

} // namespace

SignedInt main(int, char **) {
	out << "TFXplorer (SDL/GLES2 Linux port)\n"
	       "based on TFXplorer by Pjotr Krycztij\n"
	       "build " << TFX3VIEW_BUILD_STAMP << "\n\n";

	if (0 != SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) {
		errors << "SDL_Init failed: " << SDL_GetError() << "\n";
		return 1;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	SDL_Window * window = SDL_CreateWindow(
		"TFXplorer (GLES2)",
		SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		1280, 720,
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

		if (libTFX::TFXMajorVersion::tfx2 != files.tfxMajorVersion()) {
			errors << "TFXplorer Linux currently supports EF2000 / Super EF2000 (TFX2) only.\n"
			          "Detected major version is not TFX2. For ADF/TAW, use the Windows build for now.\n"
			          "cwd must be the game PROGRAM folder containing did.dat.\n";
			SDL_DestroyWindow(window);
			SDL_Quit();
			return 1;
		}

		out << "loading textures / materials...\n";
		libTFX::ADF::ThreeDFiles threeDFiles(files);

		out << "loading shape list (ss\\ssinfo.fn) — may take a while...\n";
		libTFX::ShapeList shapeList(
			reinterpreted<ASCIICharacter const>(files[Text::range("ss\\ssinfo.fn")]),
			threeDFiles, files, &out
		);
		out << "shapes: " << UnsignedInt(shapeList.numberOfShapes()) << "\n";

		out << "loading terrain supershapes (lev\\norway.dat)...\n";
		libTFX::EF2000::SupershapeList terrainSupershapes(
			shapeList, files[Text::range("lev\\norway.dat")], files
		);

		out << "building Norway world (lev\\norway.4ev / .4e2)...\n";
		libTFX::EF2000::World terrain(
			files[Text::range("lev\\norway.4ev")],
			files[Text::range("lev\\norway.4e2")],
			terrainSupershapes
		);
		out << "map " << terrain.widthInTiles() << " x " << terrain.heightInTiles()
		    << " tiles, side " << libTFX::truncatedToUnits(terrain.tileSidelength()) << " units\n";

		out << "loading targets (lev\\norway.trg)...\n";
		libTFX::EF2000::TargetList targets(
			reinterpreted<ASCIICharacter const>(files[Text::range("lev\\norway.trg")])
		);

		ThreeView::GLES2Rasterizer rasterizer(files, window, 0, 0);

		// Start near Bergen (same as Windows TFX2Session).
		libTFX::Point3D viewersPosition = libTFX::pointFromXYZInUnits(
			45u * 2048u + 1024u, -512, 84u * 2048u + 1024u
		);
		Math::Angle viewersRotationX = Math::angleFromDegrees(0.00000001f);
		Math::Angle viewersRotationY = Math::angleFromDegrees(0.00000001f);
		float viewersSpeed = 0.f;
		float viewersZoomScale = 1.75f;
		UnsignedInt viewingRangeInTiles = 7u;
		TFXplorer::TileOffset const * farthestVisible =
			TFXplorer::findFarthestVisibleTileOffset(viewingRangeInTiles);
		UnsignedInt4B clock = 14u * 60u * 60u * 32768u;
		bool showTargetNames = true;
		bool nightVision = false;
		bool takeShot = false;
		bool running = true;
		bool fullscreen = false;
		Keys keys;
		int lastMx = 0, lastMy = 0;

		RangeWithCapacity<libTFX::ADF::ShapeRasterizeJob, 16384> jobs;

		rasterizer.onProjectionChanged(viewersZoomScale);

		out << "controls: RMB look, WASD move, Q/E altitude, wheel zoom,\n"
		       "          F2 shot, F3 time, +/- range, T names, N nvg, F11 full, Esc quit\n";

		Uint32 prevTicks = SDL_GetTicks();
		while (running) {
			Uint32 const now = SDL_GetTicks();
			float dt = float(now - prevTicks) * (1.f / 1000.f);
			prevTicks = now;
			if (dt < 0.f) dt = 0.f;
			if (dt > 0.1f) dt = 0.1f;

			SDL_Event e;
			while (SDL_PollEvent(&e)) {
				switch (e.type) {
				case SDL_QUIT:
					running = false;
					break;
				case SDL_KEYDOWN:
					switch (e.key.keysym.sym) {
					case SDLK_ESCAPE: running = false; break;
					case SDLK_w: keys.w = true; break;
					case SDLK_a: keys.a = true; break;
					case SDLK_s: keys.s = true; break;
					case SDLK_d: keys.d = true; break;
					case SDLK_q: keys.q = true; break;
					case SDLK_e: keys.e = true; break;
					case SDLK_LSHIFT: case SDLK_RSHIFT: keys.shift = true; break;
					case SDLK_F2: takeShot = true; break;
					case SDLK_F3:
						clock = (clock + 2u * 60u * 60u * 32768u) % (24u * 60u * 60u * 32768u);
						break;
					case SDLK_t: showTargetNames = !showTargetNames; break;
					case SDLK_n: nightVision = !nightVision; break;
					case SDLK_EQUALS: case SDLK_PLUS:
						if (viewingRangeInTiles < 48u) {
							++viewingRangeInTiles;
							farthestVisible = TFXplorer::findFarthestVisibleTileOffset(viewingRangeInTiles);
						}
						break;
					case SDLK_MINUS:
						if (viewingRangeInTiles > 7u) {
							--viewingRangeInTiles;
							farthestVisible = TFXplorer::findFarthestVisibleTileOffset(viewingRangeInTiles);
						}
						break;
					case SDLK_F11:
						fullscreen = !fullscreen;
						SDL_SetWindowFullscreen(window,
							fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
						rasterizer.onWindowResized();
						rasterizer.onProjectionChanged(viewersZoomScale);
						break;
					default: break;
					}
					break;
				case SDL_KEYUP:
					switch (e.key.keysym.sym) {
					case SDLK_w: keys.w = false; break;
					case SDLK_a: keys.a = false; break;
					case SDLK_s: keys.s = false; break;
					case SDLK_d: keys.d = false; break;
					case SDLK_q: keys.q = false; break;
					case SDLK_e: keys.e = false; break;
					case SDLK_LSHIFT: case SDLK_RSHIFT: keys.shift = false; break;
					default: break;
					}
					break;
				case SDL_MOUSEBUTTONDOWN:
					if (e.button.button == SDL_BUTTON_RIGHT) {
						keys.rmb = true;
						lastMx = e.button.x; lastMy = e.button.y;
						SDL_SetRelativeMouseMode(SDL_TRUE);
					}
					break;
				case SDL_MOUSEBUTTONUP:
					if (e.button.button == SDL_BUTTON_RIGHT) {
						keys.rmb = false;
						SDL_SetRelativeMouseMode(SDL_FALSE);
					}
					break;
				case SDL_MOUSEMOTION:
					if (keys.rmb) {
						float const sens = 0.0025f / viewersZoomScale;
						viewersRotationY = viewersRotationY
							+ Math::angleFromRadians(-float(e.motion.xrel) * sens);
						viewersRotationX = viewersRotationX
							+ Math::angleFromRadians(float(e.motion.yrel) * sens);
						clampPitch(viewersRotationX);
					}
					break;
				case SDL_MOUSEWHEEL:
					viewersZoomScale *= (e.wheel.y > 0) ? 1.1f : (1.f / 1.1f);
					if (viewersZoomScale < 0.2f) viewersZoomScale = 0.2f;
					if (viewersZoomScale > 8.f) viewersZoomScale = 8.f;
					rasterizer.onProjectionChanged(viewersZoomScale);
					break;
				case SDL_WINDOWEVENT:
					if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED
						|| e.window.event == SDL_WINDOWEVENT_RESIZED) {
						rasterizer.onWindowResized();
						rasterizer.onProjectionChanged(viewersZoomScale);
					}
					break;
				default: break;
				}
			}

			// Movement (same basis as Windows TFX2Session continuous editor glide)
			{
				auto const tileSidelength = terrain.tileSidelength();
				auto const csX = Math::cosineAndSineOf(viewersRotationX);
				auto const csY = Math::cosineAndSineOf(viewersRotationY);
				if (keys.w) {
					viewersSpeed += 0.5f * dt * (keys.shift ? 3.f : 1.f);
					float const speed = inUnits(tileSidelength) * dt * viewersSpeed;
					viewersPosition = viewersPosition + libTFX::vectorFromXYZInUnits(
						speed * csX.cosine * csY.sine,
						speed * -csX.sine,
						speed * csX.cosine * csY.cosine
					);
				} else {
					viewersSpeed = 0.f;
				}
				float const strafe = inUnits(tileSidelength) * dt * (keys.shift ? 1.2f : 0.4f);
				if (keys.s) {
					viewersPosition = viewersPosition + libTFX::vectorFromXYZInUnits(
						-strafe * csX.cosine * csY.sine,
						-strafe * -csX.sine,
						-strafe * csX.cosine * csY.cosine
					);
				}
				if (keys.a) {
					viewersPosition = viewersPosition + libTFX::vectorFromXYZInUnits(
						-strafe * csY.cosine, 0.f, strafe * csY.sine);
				}
				if (keys.d) {
					viewersPosition = viewersPosition + libTFX::vectorFromXYZInUnits(
						strafe * csY.cosine, 0.f, -strafe * csY.sine);
				}
				if (keys.q) {
					viewersPosition = viewersPosition + libTFX::vectorFromXYZInUnits(0.f, -strafe, 0.f);
				}
				if (keys.e) {
					viewersPosition = viewersPosition + libTFX::vectorFromXYZInUnits(0.f, strafe, 0.f);
				}

				SignedInt4B const side = libTFX::truncatedToUnits(tileSidelength);
				SignedInt4B const maxXUnits = SignedInt4B(terrain.widthInTiles()) * side - 1;
				SignedInt4B const maxZUnits = SignedInt4B(terrain.heightInTiles()) * side - 1;
				if (viewersPosition.x.i21f11 < 0) {
					viewersPosition.x = libTFX::coordinateInUnits(0);
				}
				if (viewersPosition.z.i21f11 < 0) {
					viewersPosition.z = libTFX::coordinateInUnits(0);
				}
				if (libTFX::truncatedToUnits(libTFX::Length{ viewersPosition.x.i21f11 }) > maxXUnits) {
					viewersPosition.x = libTFX::coordinateInUnits(maxXUnits);
				}
				if (libTFX::truncatedToUnits(libTFX::Length{ viewersPosition.z.i21f11 }) > maxZUnits) {
					viewersPosition.z = libTFX::coordinateInUnits(maxZUnits);
				}
			}

			if (!rasterizer.canRasterize()) {
				SDL_Delay(16);
				continue;
			}

			auto const timeOfDay = TFXplorer::timeOfDayFromClock(clock);
			float const distanceScale = 3.0f / float(SignedInt(viewingRangeInTiles));

			jobs.toEnd = jobs.toBeginning;
			rasterizer.beginPureRasterization(
				timeOfDay, nightVision, false, &threeDFiles[timeOfDay]);

			auto const worldToView =
				Math::Similarities::rotationOfPolarViewer(viewersRotationX, viewersRotationY);

			// --- Sky / horizon ---
			{
				auto const skyToView = TFXplorer::computeSkyToViewTransformation(worldToView, 1.0f);
				auto const viewersDistance = SignedInt2B(1);
				if (441u < shapeList.numberOfShapes() && nullptr != shapeList[441]) {
					rasterizer.nextShape();
					shapeList[441]->prepareRasterization(
						jobs.toEnd, TFXplorer::parameters, viewersDistance, timeOfDay, skyToView);
				}
				if (hasAny(jobs)) {
					libTFX::ADF::rasterize<false>(
						rasterizer, jobs.toBeginning, jobs.toEnd, threeDFiles, timeOfDay);
					jobs.toEnd = jobs.toBeginning;
				}
			}

			rasterizer.switchToScenarioRasterization(
				inUnits(viewingRangeInTiles * terrain.tileSidelength()));

			// --- Terrain tiles ---
			{
				Math::Frustum3D<float> const frustum(
					viewersZoomScale,
					float(rasterizer.screenWidth()),
					float(rasterizer.screenHeight()));
				auto const tileSidelength = terrain.tileSidelength();
				auto const closestX = viewersPosition.x / tileSidelength;
				auto const closestZ = viewersPosition.z / tileSidelength;
				auto const offsetInTileX = viewersPosition.x % tileSidelength;
				auto const offsetInTileZ = viewersPosition.z % tileSidelength;

				auto toOff = farthestVisible;
				do {
					auto const tileX = closestX + toOff->east;
					auto const tileY = closestZ + toOff->north;
					if (terrain.widthInTiles() <= UnsignedInt(tileX)
						|| terrain.heightInTiles() <= UnsignedInt(tileY)) {
						continue;
					}
					auto const & currentTile =
						terrain.tileAt(UnsignedInt2B(tileX), UnsignedInt2B(tileY));
					if (nullptr == currentTile.toSupershapeOrNull) continue;

					libTFX::Vector3D const tileOffset = {
						toOff->east * tileSidelength + tileSidelength / 2 - offsetInTileX,
						-viewersPosition.y,
						toOff->north * tileSidelength + tileSidelength / 2 - offsetInTileZ
					};
					auto tileOffsetAsFloat = inUnits(tileOffset);
					auto const classification = frustum.classify(
						transformed(pointFrom(tileOffsetAsFloat), worldToView),
						currentTile.visibleRadiusInUnits
					);
					if (Math::FrustumClassification::invisible == classification) {
						continue;
					} else if (Math::FrustumClassification::visible == classification) {
						currentTile.toSupershapeOrNull->prepareEntireRasterization(
							jobs.toEnd, timeOfDay, TFXplorer::parameters,
							worldToView, distanceScale, tileOffsetAsFloat);
					} else {
						currentTile.toSupershapeOrNull->preparePartlyCulledRasterization(
							jobs.toEnd, timeOfDay, TFXplorer::parameters,
							worldToView, distanceScale, tileOffsetAsFloat, frustum);
					}
					if (jobs.toEnd > jobs.toBeginning + jobs.capacity
						- libTFX::ADF::Supershape::maximalNumberOfShapes) {
						break;
					}
				} while (++toOff < toEndOf(TFXplorer::tileOffsetsFarToNear));

				if (hasAny(jobs)) {
					libTFX::ADF::rasterize<false>(
						rasterizer, jobs.toBeginning, jobs.toEnd, threeDFiles, timeOfDay);
					jobs.toEnd = jobs.toBeginning;
				}
			}

			rasterizer.switchToTextRasterization();

			if (showTargetNames && targets.toEnd() > targets.toBeginning()) {
				libTFX::drawTargetNames(
					rasterizer, viewersPosition, worldToView,
					terrain.tileSidelength(), viewingRangeInTiles,
					targets.toBeginning(), targets.toEnd());
			}

			// HUD
			{
				auto const tileSidelength = terrain.tileSidelength();
				auto const tileW = viewersPosition.x / tileSidelength;
				auto const tileN = viewersPosition.z / tileSidelength;
				auto const hours   =  clock / 32768u / 60u / 60u;
				auto const minutes = (clock / 32768u / 60u) % 60u;
				auto const seconds = (clock / 32768u) % 60u;
				char line[256];
				std::snprintf(line, sizeof line,
					"tile %dW %dN  %02u:%02u:%02u  range %u  %s",
					int(tileW), int(tileN),
					UnsignedInt(hours), UnsignedInt(minutes), UnsignedInt(seconds),
					viewingRangeInTiles,
					nightVision ? "NVG" : "day");
				SignedInt const margin = 8;
				rasterizer.rasterizeUserMessage(
					Text::range(line),
					Math::Point<SignedInt, 2>{ margin, margin },
					libTFX::ADF::Rasterizer::TextAlignment::topLeft
				);
				char help[] = "RMB look  WASD move  Q/E alt  wheel zoom  F3 time  +/- range  Esc quit";
				SignedInt const bottomY = SignedInt(rasterizer.screenHeight()) - margin;
				rasterizer.rasterizeUserMessage(
					Text::range(help),
					Math::Point<SignedInt, 2>{ margin, bottomY > margin ? bottomY : margin },
					libTFX::ADF::Rasterizer::TextAlignment::bottomLeft
				);
				rasterizer.rasterizeUserMessage(
					range(libTFX::compassAngleToDigits(viewersRotationY).digits),
					Math::Point<SignedInt, 2>{
						SignedInt(rasterizer.screenWidth() / 2),
						SignedInt(rasterizer.screenHeight() / 16)
					},
					libTFX::ADF::Rasterizer::TextAlignment::top
				);
			}

			if (takeShot) {
				rasterizer.takeScreenshot();
				takeShot = false;
			}

			rasterizer.completeRasterization();
			SDL_Delay(1);
		}
	} catch (...) {
		errors << "\nTFXplorer failed. cwd must be the EF2000 PROGRAM folder with did.dat\n"
		          "(needs lev\\norway.* and ss\\ssinfo.fn).\n";
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
