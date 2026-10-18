#include "../framework/framework.hpp"
#include "../framework/Text.hpp"
#include "../framework/output streams.hpp"

#include "../libTFX/libTFX.hpp"
#include "../libTFX/FileSystem.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"

#include "../framework/Windows.hpp"				// for the Window the rasterizer uses
#include "../framework/RangeWithCapacity.hpp"	// the rasterizer's job queue
#include "../framework/Graphics.hpp"			// color space conversion in the rasterizer
#include "../framework/D3D9.hpp"				// rasterizer objects

#include "../libTFX/ADF Shape.hpp"
#include "../libTFX/ShapeList.hpp"
#include "../libTFX/ADF Supershape.hpp"
#include "../libTFX/ADF SupershapeList.hpp"
#include "../libTFX/EF2000 SupershapeList.hpp"
#include "../libTFX/EF2000 World.hpp"
#include "../libTFX/EF2000 TargetList.hpp"

#include "../3View/ThreeView D3D9Rasterizer.hpp"		// 'myRasterizer'

#include "../framework/Windows WindowWithContext.hpp"	// base class
#include "../framework/WinAPI RawInput.hpp"				// for 'Windows::WindowWithContext'


#include "TFXplorer.hpp"
#include "TFX2Session.hpp"



namespace TFXplorer {


	extern UTF16Unit const tfx2SessionWindowsZeroTerminatedClassName[] = UTF16("TFX2 viewer window");

	TFX2Session::TFX2Session(
		libTFX::FileSystem & files
	)
		: WindowWithContext(UTF16("TFXplorer (EF2000)"))
		, myFiles(files)
		// Fetch the texture files.
		, my3DFilesPerTimeOfDay(files)
		// Load the shapes.
		, myShapeList(reinterpreted<ASCIICharacter const>(files["ss\\ssinfo.fn"]), my3DFilesPerTimeOfDay, files, nullptr)
		// Load the supershapes for terrain and clouds.
		, myTerrainSupershapes(myShapeList, files["lev\\norway.dat"], files)
		// Generate the terrain and the clouds according to the tile maps in .env files.
		, myTerrain(files["lev\\norway.4ev"], files["lev\\norway.4e2"], myTerrainSupershapes)
		// Load the target list.
		, myTargets(reinterpreted<ASCIICharacter const>(files["lev\\norway.trg"]))
		, myEditorInputConfiguration()
		// Create the Direct3D 9 rasterizer and attach it to the window.
		, myRasterizer(
			files, handle(),
			0u, // choose highest multi sample level available
			0u) // choose best texture filter available
		, myState(State::exploring)
		// Begin at afternoon.
		, myClock(14u * 60u * 60u * 32768u)
		, myShowTargetNames(true)
		, myIsScreenshotBeingTaken(false)
		, myIsLeavingNorth(false)
		, myIsLeavingEast(false)
		, myIsLeavingSouth(false)
		, myIsLeavingWest(false)
		, myViewersPosition(libTFX::pointFromXYZInUnits( // start near 'Bergen', that's randomly good-looking
			45u * 2048u + 1024u,
			-512,
			84u * 2048u + 1024u))
		, myViewersRotationX(Math::angleFromDegrees(0.00000001f)) // MSVC can't optimize zero
		, myViewersRotationY(Math::angleFromDegrees(0.00000001f)) // MSVC can't optimize zero
		, myViewersSpeed(0.0f)
		, myViewersZoomScale(1.75f)
		, myViewingRangeInTiles(7)
		, myFarthestVisibleTileOffset(findFarthestVisibleTileOffset(myViewingRangeInTiles))
	{
		assert("started a TFX2 session with TFX3 files", libTFX::TFXMajorVersion::tfx2 == files.tfxMajorVersion());

		myRasterizer.onProjectionChanged(myViewersZoomScale);

		// Declare interest in the HIDs attached to the system:
		{ using namespace WinAPI::RawInput;

			Device const devs[] = {
				{ // any keyboards attached to the system
					UsagePage::genericDesktopControls,
					Usage::generic_keyboard,
					0x00000000, // RawInput::DeviceFlags::noLegacy could be used, but it would disable system keys like ALT+F4
					handle()
				}, { // any mice attached to the system
					UsagePage::genericDesktopControls,
					Usage::generic_mouse,
					0x00000000, // RawInput::DeviceFlags::noLegacy could be used, but it would disable buttons and title bars
					handle()
				}
			};
			if(false == tryToListenTo(toBeginningOf(devs), toEndOf(devs))) {
				errors << "error: RawInput not available; joysticks won't be recognized\n";
			}
		}
	}

	// Processes all WinAPI messages which are sent to the window; including input, resizing, and closing.
	void TFX2Session::run() {

		UnsignedInt8B ticksAtFramesBeginning = Windows::performanceCounter();
		// Prevent the first frame from having zero duration, which could damage the physics. Just pretend it took the 64th
		//	of a second.
		ticksAtFramesBeginning -= SignedInt8B(1.0f / 64.0f / TFXplorer::tickDuration);

		for(;;) {
			auto const lastTicks = ticksAtFramesBeginning;
			ticksAtFramesBeginning = Windows::performanceCounter();
			auto const F22_FrameTime = float(double(ticksAtFramesBeginning - lastTicks) * TFXplorer::tickDuration);
			assert("frame times must be positive", 0.0f < F22_FrameTime);

			// Check if there are any queued messages. Consider messages for any window, not just for the one we're rendering
			//	to — see The Old New Thing — "The dangers of filtering window messages".
			// If the session is in the background, use blocking calls so the thread is only alerted on actual input.
			bool proceed;
			if(isActive()) {
				proceed = Windows::pollForWindowUpdates();
			} else {
				proceed = Windows::waitForWindowUpdates();
			}

			// If one of the windows messages indicated that the program should be closed, or if the main window has been
			//	closed, abort running.
			if(false == proceed || false == isOpen()) {
#				if defined _DEBUG
					// Ensure clean shutdown — leaks or crashes can find bugs and ugly code.
					return;
#				else
					// The house is being demolished; no sense in housecleaning!
					Windows::terminateProcess(0u);
#				endif
			}

			switch(myState) {

				case State::exploring:
					processContinuousEditorCommands(F22_FrameTime);
					drawFrame();
					break;

				default:
					UNREACHABLE;
			}

		} // while not asked to quit

#		if !defined _DEBUG // release builds won't reach shutdown code
			UNREACHABLE;
#		endif
	}

	void TFX2Session::correctProposedWindowSize(
		WinAPI::MinMaxInfo & proposedSize
	) const {
		// Prevent the window from being resized to less than 128² pixels.
		proposedSize.ptMinTrackSize.x = Windows::SystemMetrics::getMinimumBorderWidthInPixels() + 128;
		proposedSize.ptMinTrackSize.y = Windows::SystemMetrics::getMinimumBorderHeightInPixels() + 128;
	}

	void TFX2Session::onActivate() {
		// If the left mouse button is down (because the user clicked on the window), then it would look like it was down all
		//	the time. This would cause the viewer to glide hundreds of kilometers just by suspending the window. To avoid such
		//	errors, abandon all pending input.
		finishInputPolling();
	}

	void TFX2Session::onDeactivate() {
	}

	void TFX2Session::onMinimize() {
		// Don't do anything. The old swap chain and dependent buffers can probably be re-used when the window is restored.
	}

	void TFX2Session::onRestoreOrResize(
		Windows::WindowDimensions const & oldClientDimensions
	) {
		assert("window has become too small; message loop (minmaxinfo) fucked up?!", 8u <= clientDimensions().widthInPixels);
		assert("window has become too small; message loop (minmaxinfo) fucked up?!", 8u <= clientDimensions().heightInPixels);

		if(clientDimensions() != oldClientDimensions) {
			// If the window dimensions have changed, the rasterizer's internal buffers as well as projection transformations need to be
			//	updated before the next frame can be drawn.
			myRasterizer.onWindowResized();
			myRasterizer.onProjectionChanged(myViewersZoomScale);
		}
	}

	void TFX2Session::onMaximize(
		Windows::WindowDimensions const & oldClientDimensions
	) {
		return onRestoreOrResize(oldClientDimensions);
	}

	void TFX2Session::onKeyDown(
		WinAPI::VirtualKeyCode const key
	) {
		using namespace WinAPI;

		switch(myState) {

			case State::exploring:
				if(auto const toCommand = Windows::RawInput::onKeyDown(key, myEditorInputConfiguration.discrete.toBeginning, myEditorInputConfiguration.discrete.toEnd)) {
					process(*toCommand);
				}
				break;

			default:
				UNREACHABLE; // forgot a game state
		}
	}

	void TFX2Session::onKeyUp(
		WinAPI::VirtualKeyCode const //key
	) {
	}

	void TFX2Session::onRawCursorMoved(
		SignedInt const ,//xDelta,
		SignedInt const //yDelta
	) {
	}

	void TFX2Session::onScrolled(
		SignedInt const //delta
	) {
	}

	void TFX2Session::onHIDAxisChange(
		Windows::RawInput::HIDState const * const	,//toHID,
		Windows::RawInput::UsageID const			//axis
	) {
	}

	void TFX2Session::onHIDButtonDown(
		Windows::RawInput::HIDState const * const	,//toHID,
		Windows::RawInput::UsageID const			//button
	) {
	}

	void TFX2Session::onHIDButtonUp(
		Windows::RawInput::HIDState const * const	,//toHID,
		Windows::RawInput::UsageID const			//button
	) {
	}

	void TFX2Session::process(
		DiscreteEditorCommand const command
	) {
		switch(command) {

			case DiscreteEditorCommand::toggleWireframe:
				myRasterizer.drawWireframe = !myRasterizer.drawWireframe;
				return;

			case DiscreteEditorCommand::takeScreenshot:
				myIsScreenshotBeingTaken = true;
				return;

			case DiscreteEditorCommand::toggleAGP:
				parameters.isAGPAvailable = !parameters.isAGPAvailable;
				return;

			case DiscreteEditorCommand::toggleShowTargetNames:
				myShowTargetNames = !myShowTargetNames;
				return;

			case DiscreteEditorCommand::switchToGame:
				// TODO
				return;

			case DiscreteEditorCommand::toggleNightVision:
				// TODO
				return;

			case DiscreteEditorCommand::increaseViewingRange:
				if(48u > myViewingRangeInTiles) { // this is the maximum available through 'tileOffsetsFarToNear'
					++myViewingRangeInTiles;
					myFarthestVisibleTileOffset = findFarthestVisibleTileOffset(myViewingRangeInTiles);
				}
				return;

			case DiscreteEditorCommand::decreaseViewingRange:
				if(7u < myViewingRangeInTiles) { // the viewing range of vanilla TAW, no sense in less
					--myViewingRangeInTiles;
					myFarthestVisibleTileOffset = findFarthestVisibleTileOffset(myViewingRangeInTiles);
				}
				return;

			case DiscreteEditorCommand::nextTimeOfDay:
				myClock = (myClock + 2u * 60u * 60u * 32768u) % (24u * 60u * 60u * 32768u);
				return;

			default:
				UNREACHABLE;
		}
	}

	void TFX2Session::processContinuousEditorCommands(
		float const timeDelta
	) {
		float continuousEditorCommands[ContinuousEditorCommandType::_number_];
		finishInputPolling(
			myEditorInputConfiguration.numberOfSourcesPerContinuousCommand.toBeginning,
			myEditorInputConfiguration.numberOfSourcesPerContinuousCommand.toEnd,
			myEditorInputConfiguration.continuousSources.toBeginning,
			myEditorInputConfiguration.continuousSources.toEnd,
			continuousEditorCommands
		);

		if(Math::isNumber(continuousEditorCommands[ContinuousEditorCommandType::horizontalView_relative])) {
			myViewersRotationY = myViewersRotationY + Math::angleFromRadians(continuousEditorCommands[ContinuousEditorCommandType::horizontalView_relative] / myViewersZoomScale);
		}

		if(Math::isNumber(continuousEditorCommands[ContinuousEditorCommandType::verticalView_relative])) {
			myViewersRotationX = myViewersRotationX + Math::angleFromRadians(continuousEditorCommands[ContinuousEditorCommandType::verticalView_relative] / myViewersZoomScale);
		}

		if(Math::isNumber(continuousEditorCommands[ContinuousEditorCommandType::zoom_relative])) {
			myViewersZoomScale *= Math::raisedToPower(1.00025f, continuousEditorCommands[ContinuousEditorCommandType::zoom_relative]);
			myRasterizer.onProjectionChanged(myViewersZoomScale);
		}

		// Clamp the viewer's yaw angle to (+90°, -90°) to prevent upside-down views. Do not allow 90° or -90° exactly, or
		//	there will be errors with the sky transformation. Looks a little ugly because of the wraparounds in angle math.
		if(isWithin(0x80000000u, myViewersRotationX.unorm, 0xBFFFFFFFu)) {
			myViewersRotationX.unorm = 0xC0000001;
		} else if(isWithin(0x40000000u, myViewersRotationX.unorm, 0x7FFFFFFFu)) {
			myViewersRotationX.unorm = 0x3FFFFFFF;
		}

		auto const tileSidelength = myTerrain.tileSidelength();
		if(Math::isNumber(continuousEditorCommands[ContinuousEditorCommandType::glideForward])) {
			myViewersSpeed += 0.5f * timeDelta;

			// The viewer's local Z axis can be read from the view-to-world transformation:
			//
			//		zAxisOf(Similarities::rotationAboutXAxis(myViewersRotationX)
			//			  + Similarities::rotationAboutYAxis(myViewersRotationY));
			//
			auto const cosineAndSineX = Math::cosineAndSineOf(myViewersRotationX);
			auto const cosineAndSineY = Math::cosineAndSineOf(myViewersRotationY);
			auto const speed = inUnits(tileSidelength) * timeDelta * myViewersSpeed;
			myViewersPosition = myViewersPosition + libTFX::vectorFromXYZInUnits(
				speed * cosineAndSineX.cosine * cosineAndSineY.sine,
				speed * -cosineAndSineX.sine,
				speed * cosineAndSineX.cosine * cosineAndSineY.cosine
			);

		} else {
			myViewersSpeed = 0.0f;
		}

		// Several features are disabled if the player reaches the edge of the map — e.g., scrolling in that specific direction
		//	is disabled (so one does not get loat beyond the edge of the map); time warp is disabled (so one does not
		//	accidentially quit a mission).
		// For this behaviour, we do not only need to know *if* the player leaves the scenario, but also *in which direction*.
		auto const leavingDistanceInTiles = 5;
		myIsLeavingNorth = SignedInt(myTerrain.heightInTiles()) - 1 - leavingDistanceInTiles < myViewersPosition.z / tileSidelength;
		myIsLeavingEast  = SignedInt(myTerrain.widthInTiles() ) - 1 - leavingDistanceInTiles < myViewersPosition.x / tileSidelength;
		myIsLeavingSouth = leavingDistanceInTiles > myViewersPosition.z / tileSidelength;
		myIsLeavingWest  = leavingDistanceInTiles > myViewersPosition.x / tileSidelength;

		if(Math::isNumber(continuousEditorCommands[ContinuousEditorCommandType::glideNS_relative])) {
			auto const speed = timeDelta * continuousEditorCommands[ContinuousEditorCommandType::glideNS_relative];
			if((0.0 > speed && false == myIsLeavingSouth) || (0.0 < speed && false == myIsLeavingNorth)) {
				myViewersPosition.z.i21f11 += rounded(speed * tileSidelength.i21f11);
			}
		}
		if(Math::isNumber(continuousEditorCommands[ContinuousEditorCommandType::glideEW_relative])) {
			auto const speed = timeDelta * continuousEditorCommands[ContinuousEditorCommandType::glideEW_relative];
			if((0.0 > speed && false == myIsLeavingWest) || (0.0 < speed && false == myIsLeavingEast)) {
				myViewersPosition.x.i21f11 += rounded(speed * tileSidelength.i21f11);
			}
		}

	}

	// Draws the sky according to the given world-to-view matrix.
	INLINE_CODE
	void TFX2Session::drawSky(
		libTFX::ADF::TimeOfDay const		timeOfDay,
		Math::Similarity<float, 3> const &	worldToView
	) {
		assert("invalid time of day", libTFX::ADF::TimeOfDay::_number > timeOfDay); // could cause an out-of-bounds access

		// Translate the sky by 1. This avoids flickering and looks quite like the original TFX2.
		auto const skyToView = computeSkyToViewTransformation(worldToView, 1.0f);

		// The distance to the sky is always one so nothing is ever culled. Zero had, in some rare cases, caused problems with
		//	accidential culling.
		auto const viewersDistance = SignedInt2B(1);

		// Render the horizon.
		if(441u < myShapeList.numberOfShapes() && nullptr != myShapeList[441]) {
			auto const & horizon = *myShapeList[441];

			myRasterizer.nextShape(); // clear previous render states

			horizon.prepareRasterization(myRasterizationJobs.toEnd, parameters, viewersDistance, timeOfDay, skyToView);
		}

		libTFX::ADF::rasterize<false>(
			myRasterizer,
			myRasterizationJobs.toBeginning, myRasterizationJobs.toEnd,
			my3DFilesPerTimeOfDay,
			timeOfDay
		);
		myRasterizationJobs.toEnd = myRasterizationJobs.toBeginning;

	}

	INLINE_CODE
	void TFX2Session::drawTerrain(
		libTFX::ADF::TimeOfDay const		timeOfDay,
		Math::Similarity<float, 3> const &	worldToView,
		float const							distanceScale
	) {
		Math::Frustum3D<float> const frustum(myViewersZoomScale, float(clientDimensions().widthInPixels), float(clientDimensions().heightInPixels));

		// Find the tile that is closest to the viewer.
		auto const tileSidelength = myTerrain.tileSidelength();
		auto const closestTilesIndexWestToEast = myViewersPosition.x / tileSidelength;
		auto const closestTilesZIndexSouthToNorth = myViewersPosition.z / tileSidelength;

		auto const offsetInTileX = myViewersPosition.x % tileSidelength;
		auto const offsetInTileZ = myViewersPosition.z % tileSidelength;

		// For back-to-front rendering of tiles, there is a buffer of tile offsets — sorted back to front — that is being
		//	iterated. The front-most tiles are most often out of viewing range and can therefore be skipped; this is what
		//	'myFarthestVisibleTileOffset' is for. Any visible tile offset lies between this pointer and the end of the offset
		//	array.
		// There will always be a t least one visible tile as the visible radius must not be zero, so a do-while loop is used.
		auto toTileOffsetInTileSpace = myFarthestVisibleTileOffset;
		do {
			// Do not render tiles which are outside of the scenario.
			auto const tileX = closestTilesIndexWestToEast + toTileOffsetInTileSpace->east;
			auto const tileY = closestTilesZIndexSouthToNorth + toTileOffsetInTileSpace->north;
			// Consider: Instead of testing a signed integer for the range of [0, x], make it unsigned. In C++, this conversion
			//	is guaranteed to use two's complement, so negative numbers will become very large and the number of conditional
			//	branches is halved.
			if(myTerrain.widthInTiles() <= UnsignedInt(tileX) || myTerrain.heightInTiles() <= UnsignedInt(tileY)) {
				continue;
			}

			// Try to find the tile's supershape.
			auto const & currentTile = myTerrain.tileAt(UnsignedInt2B(tileX), UnsignedInt2B(tileY));
			if(nullptr == currentTile.toSupershapeOrNull) { // don't crash if a tile could not be loaded
				continue;
			}

			libTFX::Vector3D const tileOffset = {
				toTileOffsetInTileSpace->east * tileSidelength + tileSidelength / 2 - offsetInTileX,
				-myViewersPosition.y,
				toTileOffsetInTileSpace->north * tileSidelength + tileSidelength / 2 - offsetInTileZ
			};
			auto tileOffsetAsFloat = inUnits(tileOffset);

			// Frustum culling: Omit any tile whose visible radius (i.e. bounding sphere) is outside the view frustum.
			auto const classification = frustum.classify(
				transformed(pointFrom(tileOffsetAsFloat), worldToView),
				currentTile.visibleRadiusInUnits
			);
			if(Math::FrustumClassification::invisible == classification) {
				continue;
			} else if(Math::FrustumClassification::visible == classification) {
				currentTile.toSupershapeOrNull->prepareEntireRasterization(
					myRasterizationJobs.toEnd,
					timeOfDay,
					parameters,
					worldToView,
					distanceScale,
					tileOffsetAsFloat
				);
			} else { // if the bounding sphere is partly visible, test each object's visibility individually
				currentTile.toSupershapeOrNull->preparePartlyCulledRasterization(
					myRasterizationJobs.toEnd,
					timeOfDay,
					parameters,
					worldToView,
					distanceScale,
					tileOffsetAsFloat,
					frustum
				);
			}

			// Too many shapes queried for drawing? In debug builds, this means the limit must be raised. In release builds, the
			//	excess is just skipped (which is bad, but not as bad as crashing).
			if(myRasterizationJobs.toEnd > myRasterizationJobs.toBeginning + myRasterizationJobs.capacity - libTFX::ADF::Supershape::maximalNumberOfShapes) {
#				if defined _DEBUG
					INVOKE_DEBUGGER();
#				else
					break;
#				endif
			}
		} while(++toTileOffsetInTileSpace < toEndOf(tileOffsetsFarToNear));

		if(myRasterizationJobs.toEnd > myRasterizationJobs.toBeginning) {
			libTFX::ADF::rasterize<false>(
				myRasterizer,
				myRasterizationJobs.toBeginning, myRasterizationJobs.toEnd,
				my3DFilesPerTimeOfDay,
				timeOfDay
			);
		}

	}

	// Draws to the bottom-left:
	//	• the airspace the viewer is currently in;
	//	• whether AGP textures are enabled;
	//	• the tile the viewer is currently above; and
	//	• the current time.
	void TFX2Session::drawEditorUserInformation() {
		auto const tileSidelength = myTerrain.tileSidelength();

//		// • The nationality of the current airspace.
//		auto const nationality = myBorders.nationalityOfAirspaceAt(myViewersPosition);
		// • Whether true-color textures are enabled.
		auto const isAGPEnabled = parameters.isAGPAvailable;
		// • The current tile, counted East-to-West and South-to-North.
		auto const tileW = myViewersPosition.x / tileSidelength;
		auto const tileN = myViewersPosition.z / tileSidelength;
		// • The current time.
		auto const hours   =  myClock / 32768u / 60u / 60u;
		auto const minutes = (myClock / 32768u / 60u) % 60u;
		auto const seconds = (myClock / 32768u) % 60u;

		ASCIICharacter textBuffer[512];
		myRasterizer.rasterizeUserMessage(Text::format(range(textBuffer),
				"press F2 for a snapshot\n"
				"\n"//"airspace:  %s\n"
				"version:   %s\n"
				"tile:      %dW %dN\n"
				"%02d:%02d:%02d",
				//libTFX::ADF::asString(nationality).toBeginning,
				isAGPEnabled ? "Glide" : "Direct3D",
				tileW, tileN,
				hours, minutes, seconds
			),
			Math::pointFromXY(4, SignedInt(clientDimensions().heightInPixels - 4)),
			libTFX::ADF::Rasterizer::TextAlignment::bottomLeft
		);

		// Compass at the top of the screen.
		myRasterizer.rasterizeUserMessage(
			range(libTFX::compassAngleToDigits(myViewersRotationY).digits),
			Math::pointFromXY(SignedInt(clientDimensions().widthInPixels / 2), SignedInt(clientDimensions().heightInPixels / 16)),
			libTFX::ADF::Rasterizer::TextAlignment::top
		);
	}

	void TFX2Session::drawFrame() {

		// If the rasterizer has lost GPU context (e.g. due to a focus change), retry later.
		if(false == myRasterizer.canRasterize()) {
			return;
		}

		auto const timeOfDay = timeOfDayFromClock(myClock);

		// Vanilla values are made for a viewing range of 3 tiles. Converting signed integers to floating-point numbers is
		//	faster due to hardware support.
		auto const distanceScale = 3.0f / SignedInt(myViewingRangeInTiles);

		myRasterizationJobs.toEnd = myRasterizationJobs.toBeginning;

		myRasterizer.beginPureRasterization(timeOfDay, false, false, my3DFilesPerTimeOfDay[timeOfDay]);

		if(State::exploring == myState) {

			auto const worldToView = Math::Similarities::rotationOfPolarViewer(myViewersRotationX, myViewersRotationY);

			drawSky(timeOfDay, worldToView);

			myRasterizer.switchToScenarioRasterization(inUnits(myViewingRangeInTiles * myTerrain.tileSidelength()));

			drawTerrain(timeOfDay, worldToView, distanceScale);

			myRasterizer.switchToTextRasterization();

			if(myShowTargetNames && myTargets.toEnd() > myTargets.toBeginning()) {
				drawTargetNames(
					myRasterizer,
					myViewersPosition, worldToView,
					myTerrain.tileSidelength(), myViewingRangeInTiles,
					myTargets.toBeginning(), myTargets.toEnd()
				);
			}

			drawEditorUserInformation();

			if(myIsScreenshotBeingTaken) {

				myRasterizer.takeScreenshot();

				// Screenshots must be over after one frame!
				myIsScreenshotBeingTaken = false;

			}

		}

		// Complete the frame and send it to the screen.
		myRasterizer.completeRasterization();
	}


} // namespace TFXplorer
