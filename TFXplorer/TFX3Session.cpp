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
#include "../libTFX/ADF ASC.hpp"
#include "../libTFX/ADF SupershapeList.hpp"
#include "../libTFX/ADF World.hpp"
#include "../libTFX/ADF TargetList.hpp"
#include "../libTFX/ADF Borders.hpp"

#include "../3View/ThreeView D3D9Rasterizer.hpp"		// 'myRasterizer'

#include "../framework/WinAPI RawInput.hpp"				// for 'WinAPI::RawInput::Map'

#include "../framework/Windows WindowWithContext.hpp"	// base class


#include "TFXplorer.hpp"
#include "TFX3Session.hpp"



INLINE_CODE // called just once
void F22Physics(
	Math::Vector<float, 3> &	velocity,
	Math::Quaternion<float> &	rotation,
	Math::Vector<float, 3> &	gForce,
	float const					relativeDensityOfAir,
	float const					rollInput,
	float const					yawInput,
	float const					pitchInput,
	float const					throttleInput,
	float const					airBreakInput,
	float const					dt
) {
	// The higher this number is, the faster will the nose adapt actual wind direction
	auto const _80Knots = 80.0f * 0.51444444f;
	auto const _80To300_0To1 = (absoluteOf(velocity) - _80Knots) / ((300.0f - 80.0f) * 0.51444444f);
	auto const antiStallCoefficient = minimumOf(Math::interpolateLinearly(
		0.03f,
		maximumOf(0.0f, minimumOf(_80To300_0To1, 1.0f)),
		0.95f
	), 1.0f); //0.1f;//1.0f - minimumOf(1.0f, 1.0f / (squaredAbsoluteOf(velocity) * squaredAbsoluteOf(velocity)));

	rotation = rotation * Math::quaternionFromYawPitchRoll(
					dt * antiStallCoefficient * 5.0f * rollInput,
					dt * antiStallCoefficient * 1.0f * pitchInput,
					dt * antiStallCoefficient * 0.5f * yawInput
				 );

	auto const planesDirection = zAxisOf(rotation);

	// air density (p): kg/m/m/m	= ~1.25 for air at 10°
	auto const p			= 1.25f * relativeDensityOfAir;
	// air resistance area (A): m*m	= 5 frontal, 50 sideways (guess)
	auto A					= 0.1f > absoluteOf(velocity) ? 0.0f : Math::interpolateLinearly(
								10.0f,
								dotProductOf(velocity, planesDirection) / absoluteOf(velocity),
								1.75f
							);
	A						= A + (Math::absoluteOf(pitchInput) + Math::absoluteOf(rollInput) + Math::absoluteOf(yawInput)) * 0.5f * A; // rudders increase air resistance
	A						= A + antiStallCoefficient * 15.0f * airBreakInput;
	// drag coefficient (Cd):		= ~0.25 to 0.45 for a car; 0.2 guessed
	auto const Cd			= 1.0f;
	// mass: 19,700 kg empty; 29,300 loaded
	auto const m			= 23000.0f;

	// force (F): kg*m/s/s			= m * a
	auto const f_air		= -0.5f * p * velocity * absoluteOf(velocity) * Cd * A;
	auto const f_throttle	= relativeDensityOfAir * throttleInput * planesDirection; // 2 • 156 kN

	// acceleration (a): m/s/s		= F / m
	auto const a_lift		= yAxisOf(rotation) * (relativeDensityOfAir * antiStallCoefficient * -9.81f * Math::interpolateLinearly(1.0f, 10.0f * pitchInput, 0.0f <= pitchInput ? 1.99f : 1.45f));
	static Math::Vector<float, 3> const a_gravity = { 0.0f, 9.81f, 0.0f };
	auto const a_air		= f_air / m;
	auto const a_throttle	= f_throttle / m;
	auto const a_rudder		= xAxisOf(rotation) * (relativeDensityOfAir * antiStallCoefficient * 15.0f * yawInput);
	auto const a			= a_lift + a_gravity + a_air + a_throttle + a_rudder;

	gForce = rotated(a - a_gravity, inverted(rotation)) / -9.81f;

	// final velocity (v): m/s		= v + a * dt
	velocity				= velocity + a * dt;

	if(isValidDirection(velocity)) {
		auto const dot = dotProductOf(normalized(planesDirection), normalized(velocity));
		auto const angle = Math::arcusCosineOf(maximumOf(minimumOf(1.0f, dot), -1.0f));
		auto axis = crossProductOf(planesDirection, velocity);
		if(isValidDirection(axis)) {
			axis = normalized(axis);
			rotation = Math::quaternionRotationAboutAxis(axis, (1.0f - Math::raisedToPower(1.0f - antiStallCoefficient, dt)) * angle) * rotation;
			rotation = normalized(rotation);
		}
	}
}


namespace TFXplorer {


	TFX3Session::GameInputConfiguration::GameInputConfiguration(
		Windows::RawInput::HIDStates const & hids
	) {

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::f1;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
		discrete.toEnd->command								= DiscreteGameCommand::player_switchToCockpitView;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::numpadMultiply;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
		discrete.toEnd->command								= DiscreteGameCommand::player_maximalThrottle;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::b;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
		discrete.toEnd->command								= DiscreteGameCommand::player_toggleToeBrakes;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::plus;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
		discrete.toEnd->command								= DiscreteGameCommand::player_toggleLeftEngine;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::oem1;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
		discrete.toEnd->command								= DiscreteGameCommand::player_toggleRightEngine;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::s;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::shift;
		discrete.toEnd->command								= DiscreteGameCommand::player_skip;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::n;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
		discrete.toEnd->command								= DiscreteGameCommand::toggleNightVision;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::p;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
		discrete.toEnd->command								= DiscreteGameCommand::togglePause;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::t;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::shift;
		discrete.toEnd->command								= DiscreteGameCommand::toggleTimeWarp;
		++discrete.toEnd;

		discrete.toEnd->source.type							= WinAPI::RawInput::Type::keyboard;
		discrete.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::q;
		discrete.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::shift;
		discrete.toEnd->command								= DiscreteGameCommand::quit;
		++discrete.toEnd;

		////////////////////////////////////////////////////////////////////////////////////////////////////////

		numberOfSourcesPerContinuousCommand[ContinuousGameCommand::horizontalView_absolute] = 0;

		numberOfSourcesPerContinuousCommand[ContinuousGameCommand::verticalView_absolute] = 0;

		numberOfSourcesPerContinuousCommand[ContinuousGameCommand::horizontalView_relative] = 1;
			continuousSources.toEnd->source.type				= WinAPI::RawInput::Type::mouse;
			continuousSources.toEnd->source.asMouse.xOrYOrWheel	= 0;
			continuousSources.toEnd->factor						= 0.00083f;
			continuousSources.toEnd->invert						= false;
			++continuousSources.toEnd;

		numberOfSourcesPerContinuousCommand[ContinuousGameCommand::verticalView_relative] = 1;
			continuousSources.toEnd->source.type				= WinAPI::RawInput::Type::mouse;
			continuousSources.toEnd->source.asMouse.xOrYOrWheel	= 1;
			continuousSources.toEnd->factor						= -0.00083f;
			continuousSources.toEnd->invert						= false;
			++continuousSources.toEnd;

		numberOfSourcesPerContinuousCommand[ContinuousGameCommand::zoom_relative] = 1;
			continuousSources.toEnd->source.type				= WinAPI::RawInput::Type::mouse;
			continuousSources.toEnd->source.asMouse.xOrYOrWheel	= 2;
			continuousSources.toEnd->factor						= 1.0f;
			continuousSources.toEnd->invert						= false;
			++continuousSources.toEnd;

		// If a flight control device or joystick is attached, use it. Otherwise, use the arrow keys.
		if(auto const toHID = hids.have(Windows::RawInput::UsageID::generic_x)) {

			numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_stickX_absolute] = 1;
			continuousSources.toEnd->source.type			= WinAPI::RawInput::Type::hid;
			continuousSources.toEnd->source.asHID.toHID		= toHID;
			continuousSources.toEnd->source.asHID.usageID	= Windows::RawInput::UsageID::generic_x;
			continuousSources.toEnd->factor					= 1.0f; // TODO; make -1
			continuousSources.toEnd->invert					= false;
			++continuousSources.toEnd;

		} else {

			numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_stickX_absolute] = 2;
				continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
				continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::leftArrow;
				continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
				continuousSources.toEnd->factor								= 0.0f; // TODO; make -1
				continuousSources.toEnd->invert								= false;
				++continuousSources.toEnd;
				continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
				continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::rightArrow;
				continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
				continuousSources.toEnd->factor								= 1.0f;
				continuousSources.toEnd->invert								= false;
				++continuousSources.toEnd;

		}

		// If a flight control device or joystick is attached, use it. Otherwise, use the arrow keys.
		if(auto const toHID = hids.have(Windows::RawInput::UsageID::generic_y)) {

			numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_stickY_absolute] = 1;
			continuousSources.toEnd->source.type			= WinAPI::RawInput::Type::hid;
			continuousSources.toEnd->source.asHID.toHID		= toHID;
			continuousSources.toEnd->source.asHID.usageID	= Windows::RawInput::UsageID::generic_y;
			continuousSources.toEnd->factor					= 1.0f;
			continuousSources.toEnd->invert					= false;
			++continuousSources.toEnd;

		} else {

			numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_stickY_absolute] = 2;
				continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
				continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::upArrow;
				continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
				continuousSources.toEnd->factor								= 0.0f; // TODO; make -1
				continuousSources.toEnd->invert								= false;
				++continuousSources.toEnd;
				continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
				continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::downArrow;
				continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
				continuousSources.toEnd->factor								= 1.0f;
				continuousSources.toEnd->invert								= false;
				++continuousSources.toEnd;

		}

		if(auto const toHID = hids.have(Windows::RawInput::UsageID::generic_z)) {

			numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_throttle_absolute] = 1;
			continuousSources.toEnd->source.type			= WinAPI::RawInput::Type::hid;
			continuousSources.toEnd->source.asHID.toHID		= toHID;
			continuousSources.toEnd->source.asHID.usageID	= Windows::RawInput::UsageID::generic_z;
			continuousSources.toEnd->factor					= 1.0f;
			continuousSources.toEnd->invert					= true;
			++continuousSources.toEnd;

		} else {
			numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_throttle_absolute] = 0;
		}

		numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_throttle_relative] = 2;
			continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
			continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::numpadSubtract;
			continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
			continuousSources.toEnd->factor								= -0.125f;
			continuousSources.toEnd->invert								= false;
			++continuousSources.toEnd;
			continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
			continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::numpadAdd;
			continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
			continuousSources.toEnd->factor								= 0.125f;
			continuousSources.toEnd->invert								= false;
			++continuousSources.toEnd;

		numberOfSourcesPerContinuousCommand[ContinuousGameCommand::player_yaw_absolute] = 2;
			continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
			continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::comma;
			continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
			continuousSources.toEnd->factor								= 0.0f; // TODO: -1
			continuousSources.toEnd->invert								= false;
			++continuousSources.toEnd;
			continuousSources.toEnd->source.type						= WinAPI::RawInput::Type::keyboard;
			continuousSources.toEnd->source.asKeyboard.virtualKeyCode	= WinAPI::VirtualKeyCode::period;
			continuousSources.toEnd->source.asKeyboard.functionSwitch	= Windows::RawInput::FunctionSwitch::none;
			continuousSources.toEnd->factor								= 1.0f;
			continuousSources.toEnd->invert								= false;
			++continuousSources.toEnd;

	}


	extern UTF16Unit const tfx3SessionWindowsZeroTerminatedClassName[] = UTF16("TFX3 viewer window");

	TFX3Session::TFX3Session(
		libTFX::FileSystem & files
	)
		: WindowWithContext(libTFX::TFXVersion::adf == files.tfxVersion()
				? UTF16("TFXplorer (F-22 Air Dominance Fighter)")
				: UTF16("TFXplorer (F-22 Total Air War)")
			)
		, myFiles(files)
		// Fetch the texture files.
		, my3DFilesPerTimeOfDay(files)
		// Load the shapes.
		, myShapeList(reinterpreted<ASCIICharacter const>(files["ss\\ssinfo.fn"]), my3DFilesPerTimeOfDay, files, nullptr)
		// Load the number of supershapes for terrain and clouds.
		, myTerrainASC(reinterpreted<ASCIICharacter const>(files["lev\\redsea.asc"]))
		, myCloudsASC(reinterpreted<ASCIICharacter const>(files["lev\\clds1000.asc"]))
		// Load the supershapes for terrain and clouds.
		, myTerrainSupershapes(myTerrainASC, myShapeList, files["lev\\redsea.lst"], files)
		, myCloudSupershapes(myCloudsASC, myShapeList, files["lev\\clds1000.lst"], files)
		// Generate the terrain and the clouds according to the tile maps in .env files.
		, myTerrain(files["lev\\redsea.env"], myTerrainSupershapes)
		, myClouds(files["lev\\clds1000.env"], myCloudSupershapes)
		// Load the target list.
		, myTargets(reinterpreted<ASCIICharacter const>(files["lev\\campaign.trg"]))
		// Load borders, nationalities and no-fly zones.
		, myBorders(reinterpreted<ASCIICharacter const>(files["f22data\\borders.txt"]))
		, myEditorInputConfiguration()
		, myGameInputConfiguration(myHIDStates)
		// Create the Direct3D 9 rasterizer and attach it to the window.
		, myRasterizer(
			files, handle(),
			0u, // choose highest multi sample level available
			0u) // choose best texture filter available
		, myState(State::ingame) // start in-game, just like TAW's Custom Combat mode
		, myIsPaused(false)
		, myIsTimeWarping(false)
		, myIsSuspended(false)
		, myIsNightVisionEnabled(false)
		, myShowTargetNames(false)
		, myIsScreenshotBeingTaken(false)
		, myIsLeavingNorth(false)
		, myIsLeavingEast(false)
		, myIsLeavingSouth(false)
		, myIsLeavingWest(false)
		// Begin at noon.
		, myClock(12u * 60u * 60u * 32768u)
		// Start at TAW's custom combat position. Some other locations:
		//	• Aswan: 73/309 × 2048
		//	• Maverick mobile attack: 156/66 × 2048
		, myViewersPosition(libTFX::pointFromXYZInUnits(
				171u * 2048u + 1024u,
				-274,
				58u * 2048u + 1024u
			))
		// Look forward to where the plane flies. TFX3 by default looks down by three degrees.
		, myViewersRotationX(Math::angleFromDegrees(-3.0f))
		, myViewersRotationY(Math::angleFromDegrees(0.00000001f)) // MSVC can't optimize zero
		, myViewersSpeed(0.0f)
		, myViewersZoomScale(1.75f)
		// Begin with TAW's viewing range.
		, myViewingRangeInTiles(7)
		, myFarthestVisibleTileOffset(findFarthestVisibleTileOffset(myViewingRangeInTiles))
		, myF22() // Default Initialization for POD is Zero Initialization
	{
		assert("started a TFX3 session with TFX2 files", libTFX::TFXMajorVersion::tfx3 == files.tfxMajorVersion());

		// Fly West, just like in TAW's custom combat.
		myF22.rotation = Math::quaternionRotationAboutYAxis(Math::Constants<float>::pi / 2.0f);
		// Start with 558 knots (287 m÷s) at 95 % throttle, just like TAW's Custom Combat.
		myF22.velocity = 287.0f * zAxisOf(myF22.rotation);
		myF22.throttleStickPosition = 0.95f;
		myF22.isLeftEngineOn = true;
		myF22.isRightEngineOn = true;
		myF22.leftTurbineThrottle = 0.95f;
		myF22.rightTurbineThrottle = 0.95f;

		myRasterizer.onProjectionChanged(myViewersZoomScale);

		// Declare interest in the HIDs attached to the system:
		{ using namespace WinAPI::RawInput;

			Device const devs[] = {
				{ // any flight controls attached to the system
					UsagePage::simulationControls,
					Usage::simulation_flightSimulationDevice,
					0x00000000,
					handle()
				}, { // any joysticks attached to the system
					UsagePage::genericDesktopControls,
					Usage::generic_joystick,
					0x00000000,
					handle()
				}, { // any keyboards attached to the system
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

		myF22.rollInput = 0.5f;
		myF22.pitchInput = 0.5f;
		myF22.yawInput = 0.5f;

		Windows::setThreadExecutionState(true, true, true); // do not allow system standby
	}

	void TFX3Session::run() {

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

			if(myIsSuspended) {
				// No rendering; nothing. Just wait for resume from stand-by.
			} else switch(myState) {

				case State::exploring:
					processContinuousEditorCommands(F22_FrameTime);
					drawFrame();
					break;

				case State::ingame:
					processContinuousGameCommands(F22_FrameTime);
					if(false == myIsPaused) {
						if(myIsTimeWarping) {
							for(int i = 0; i < 8; ++i) {
								advancePhysics(F22_FrameTime);
							}
						} else {
							advancePhysics(F22_FrameTime);
						}
					}
					drawFrame();
					break;

				case State::ingameQuitting:
					// There are no continuous input commands in this mode. To preserve valid state, however, input polling
					//	must be completed anyway.
					finishInputPolling();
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

	void TFX3Session::correctProposedWindowSize(
		WinAPI::MinMaxInfo & proposedSize
	) const {
		// Prevent the window from being resized to less than 128² pixels.
		proposedSize.ptMinTrackSize.x = Windows::SystemMetrics::getMinimumBorderWidthInPixels() + 128;
		proposedSize.ptMinTrackSize.y = Windows::SystemMetrics::getMinimumBorderHeightInPixels() + 128;
	}

	void TFX3Session::onActivate() {
		// If the left mouse button is down (because the user clicked on the window), then it would look like it was down all
		//	the time. This would cause the viewer to glide hundreds of kilometers just by suspending the window. To avoid such
		//	errors, abandon all pending input.
		finishInputPolling();
	}

	void TFX3Session::onDeactivate() {
		if(State::ingame == myState && false == myIsPaused) {
			// The game is running but another task or message box has popped to foreground. Pause the game so the user doesn't
			//	crash into a mountain just because some download has finished.
			out << "\nlost focus; auto pause\n\n";
			Windows::setThreadExecutionState(true, false, false); // allow system standby
			myIsPaused = true;
		}
		finishInputPolling();
	}

	void TFX3Session::onMinimize() {
		// Don't do anything. The old swap chain and dependent buffers can probably be re-used when the window is restored.
	}

	void TFX3Session::onRestoreOrResize(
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

	void TFX3Session::onMaximize(
		Windows::WindowDimensions const & oldClientDimensions
	) {
		return onRestoreOrResize(oldClientDimensions);
	}

	void TFX3Session::onKeyDown(
		WinAPI::VirtualKeyCode const key
	) {
		assert("energy suspended message missing", false == myIsSuspended);

		switch(myState) {

			// Check if a descrete command is mapped to the key, and if so, process it.
			case State::exploring:
				if(auto const toCommand = Windows::RawInput::onKeyDown(key, myEditorInputConfiguration.discrete.toBeginning, myEditorInputConfiguration.discrete.toEnd)) {
					process(*toCommand);
				}
				break;

			// Check if a descrete command is mapped to the key, and if so, process it.
			case State::ingame:
				if(auto const toCommand = Windows::RawInput::onKeyDown(key, myGameInputConfiguration.discrete.toBeginning, myGameInputConfiguration.discrete.toEnd)) {
					process(*toCommand);
				}
				break;

			// This mode is fairly simple with only three keys one can press. No need to use a mapping here.
			case State::ingameQuitting:
				switch(key) {

					case WinAPI::VirtualKeyCode::c:
						myState = State::ingame;
						Windows::setThreadExecutionState(true, true, true); // do not allow system standby
						break;

					case WinAPI::VirtualKeyCode::e:
						Windows::quitMessageLoop();
						break;

					case WinAPI::VirtualKeyCode::x:
						myShowTargetNames = true;
						myIsPaused = false;
						myState = State::exploring;
						break;

				} // switch key
				break;

			default:
				UNREACHABLE; // forgot a game state
		} // switch state
	}

	void TFX3Session::onKeyUp(
		WinAPI::VirtualKeyCode const //key
	) {
		assert("energy suspended message missing", false == myIsSuspended);
	}

	void TFX3Session::onRawCursorMoved(
		SignedInt const ,//xDelta,
		SignedInt const //yDelta
	) {
		assert("energy suspended message missing", false == myIsSuspended);
	}

	void TFX3Session::onScrolled(
		SignedInt const //delta
	) {
		assert("energy suspended message missing", false == myIsSuspended);
	}

	void TFX3Session::onPowerSuspend() {
		assert("suspended message arrived twice", false == myIsSuspended);

		switch(myState) {

			case State::exploring:
				// Pause simulation and rendering to speed up suspending and resuming.
				out << "system suspending; going to sleep ...\n";
				myIsSuspended = true;
				return;

			case State::ingame:
				// Pause simulation and rendering to speed up suspending and resuming.
				out << "system suspending; going to sleep ...\n";
				myIsSuspended = true;
				return;

			case State::ingameQuitting:
				// Pause simulation and rendering to speed up suspending and resuming.
				out << "system suspending; going to sleep ...\n";
				myIsSuspended = true;
				return;

			default:
				UNREACHABLE; // 'myState' is broken
		} // switch state
	}

	void TFX3Session::onPowerResume() {
		assert("missing resume message", true == myIsSuspended);

		switch(myState) {

			case State::exploring:
				out << "\nsystem resuming\n\n";
				myIsSuspended = false;
				return;

			case State::ingame:
				// System resume usually takes quite a while. Wait for the user to be ready by pausing the simulation.
				out << "\nsystem resuming; auto pause\n\n";
				myIsPaused = true;
				Windows::setThreadExecutionState(true, false, false); // allow system standby
				myIsSuspended = false;
				return;

			case State::ingameQuitting:
				// Waiting for the user anyway. Just restore the previous state.
				out << "\nsystem resuming\n\n";
				myIsSuspended = false;
				return;

			default:
				UNREACHABLE; // 'myState' is broken
		} // switch state
	}

	void TFX3Session::onHIDAxisChange(
		Windows::RawInput::HIDState const * const,
		Windows::RawInput::UsageID const
	) {
		assert("energy suspended message missing", false == myIsSuspended);
	}

	void TFX3Session::onHIDButtonDown(
		Windows::RawInput::HIDState const * const,
		Windows::RawInput::UsageID const
	) {
		assert("energy suspended message missing", false == myIsSuspended);
	}

	void TFX3Session::onHIDButtonUp(
		Windows::RawInput::HIDState const * const,
		Windows::RawInput::UsageID const
	) {
		assert("energy suspended message missing", false == myIsSuspended);
	}

	void TFX3Session::process(
		DiscreteGameCommand::Value const command
	) {
		switch(command) {

			case DiscreteGameCommand::player_switchToCockpitView:
				// Look forward to where the plane flies. TFX3 by default looks down by three degrees.
				myViewersRotationX = Math::angleFromDegrees(-3.0f);
				myViewersRotationY = Math::angleFromDegrees(0.00000001f); // MSVC can't optimize zero
				myViewersZoomScale = 1.75f;
				myRasterizer.onProjectionChanged(myViewersZoomScale);
				return;

			case DiscreteGameCommand::player_maximalThrottle:
				myF22.throttleStickPosition = 1.4f;
				return;

			case DiscreteGameCommand::player_toggleToeBrakes:
				if(0.5f > myF22.airBreakInput) {
					myF22.airBreakInput = 1.0f;
				} else {
					myF22.airBreakInput = 0.0f;
				}
				return;

			case DiscreteGameCommand::player_toggleLeftEngine:
				myF22.isLeftEngineOn = !myF22.isLeftEngineOn;
				return;

			case DiscreteGameCommand::player_toggleRightEngine:
				myF22.isRightEngineOn = !myF22.isRightEngineOn;
				return;

			case DiscreteGameCommand::player_skip:
				// Until actual gameplay is implemented, just move to the next time of day (two hours away).
				myClock = (myClock + 2u * 60u * 60u * 32768u) % (24u * 60u * 60u * 32768u);
				return;

			case DiscreteGameCommand::toggleNightVision:
				myIsNightVisionEnabled = !myIsNightVisionEnabled;
				return;

			case DiscreteGameCommand::togglePause:
				if(myIsPaused) {
					Windows::setThreadExecutionState(true, true, true); // do not allow system standby
				} else {
					Windows::setThreadExecutionState(true, false, false); // allow system standby
				}
				myIsPaused = !myIsPaused;
				return;

			case DiscreteGameCommand::toggleTimeWarp:
				if(myIsTimeWarping) {
					myIsTimeWarping = false;
				} else if(false == (myIsLeavingNorth | myIsLeavingWest | myIsLeavingSouth | myIsLeavingEast)) {
					myIsTimeWarping = true;
				}
				return;

			case DiscreteGameCommand::quit:
				myState = State::ingameQuitting;
				Windows::setThreadExecutionState(true, false, false); // allow system standby
				return;

			default:
				UNREACHABLE;
		}
	}

	void TFX3Session::processContinuousGameCommands(
		float const timeDelta
	) {
		assert("must not process input while suspended", false == myIsSuspended);

		// Get the accumumlated values according to the current mapping. If a command is not set, its value is NaN.
		float commandValues[ContinuousGameCommand::_number];
		finishInputPolling(
			toBeginningOf(myGameInputConfiguration.numberOfSourcesPerContinuousCommand),
			toEndOf(myGameInputConfiguration.numberOfSourcesPerContinuousCommand),
			myGameInputConfiguration.continuousSources.toBeginning,
			myGameInputConfiguration.continuousSources.toEnd,
			commandValues
		);

		if(Math::isNumber(commandValues[ContinuousGameCommand::horizontalView_absolute])) {
			myViewersRotationY = Math::angleFromRadians(commandValues[ContinuousGameCommand::horizontalView_absolute]);
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::verticalView_absolute])) {
			myViewersRotationX = Math::angleFromRadians(commandValues[ContinuousGameCommand::verticalView_absolute]);
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::horizontalView_relative])) {
			myViewersRotationY = myViewersRotationY + Math::angleFromRadians(commandValues[ContinuousGameCommand::horizontalView_relative] / myViewersZoomScale);
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::verticalView_relative])) {
			myViewersRotationX = myViewersRotationX + Math::angleFromRadians(commandValues[ContinuousGameCommand::verticalView_relative] / myViewersZoomScale);
		}

		// TODO: view dir

		if(Math::isNumber(commandValues[ContinuousGameCommand::zoom_relative])) {
			myViewersZoomScale *= Math::raisedToPower(1.00025f, commandValues[ContinuousGameCommand::zoom_relative]);
			myRasterizer.onProjectionChanged(myViewersZoomScale);
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::player_stickX_absolute])) {
			myF22.rollInput = commandValues[ContinuousGameCommand::player_stickX_absolute];
		} else {
			myF22.rollInput = 0.5f;
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::player_stickY_absolute])) {
			myF22.pitchInput = commandValues[ContinuousGameCommand::player_stickY_absolute];
		} else {
			myF22.pitchInput = 0.5f;
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::player_throttle_absolute])) {
			// The input is in the range of [0; 1] but we need [0.5, 1.4].
			myF22.throttleStickPosition = 0.5f + (1.4f - 0.5f) * commandValues[ContinuousGameCommand::player_throttle_absolute];
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::player_throttle_relative])) {
			myF22.throttleStickPosition += timeDelta * commandValues[ContinuousGameCommand::player_throttle_relative];
		}

		if(Math::isNumber(commandValues[ContinuousGameCommand::player_yaw_absolute])) {
			myF22.yawInput = commandValues[ContinuousGameCommand::player_yaw_absolute];
		} else {
			myF22.yawInput = 0.5f; // TODO: make 0.0f
		}

		auto const tileSidelength = myTerrain.tileSidelength();

		// Several features are disabled if the player reaches the edge of the map — e.g., scrolling in that specific direction
		//	is disabled (so one does not get loat beyond the edge of the map); time warp is disabled (so one does not
		//	accidentially quit a mission).
		// For this behaviour, we do not only need to know *if* the player leaves the scenario, but also *in which direction*.
		auto const leavingDistanceInTiles = 5;
		myIsLeavingNorth = SignedInt(myTerrain.heightInTiles()) - 1 - leavingDistanceInTiles < myViewersPosition.z / tileSidelength;
		myIsLeavingEast  = SignedInt(myTerrain.widthInTiles() ) - 1 - leavingDistanceInTiles < myViewersPosition.x / tileSidelength;
		myIsLeavingSouth = leavingDistanceInTiles > myViewersPosition.z / tileSidelength;
		myIsLeavingWest  = leavingDistanceInTiles > myViewersPosition.x / tileSidelength;
		if(myIsTimeWarping && (myIsLeavingNorth | myIsLeavingEast | myIsLeavingSouth | myIsLeavingWest)) {
			myIsTimeWarping = false;
		}

		// Limit the throttle stick to [50 %, 140 %].
		myF22.throttleStickPosition = clamped(0.50f, myF22.throttleStickPosition, 1.40f);

		// Mouse movement lets the viewer look around.
		myViewersRotationY = myViewersRotationY + Math::angleFromRadians(0.07f * myF22.lookRight);
		myViewersRotationX = myViewersRotationX + Math::angleFromRadians(0.07f * myF22.lookUp);

		// Clamp the viewer's yaw angle to (+90°, -90°) to prevent upside-down views. Do not allow 90° or -90° exactly, or there
		//	will be errors with the sky transformation. Looks a little ugly because of the wraparounds in angle math.
		if(isWithin(0x80000000u, myViewersRotationX.unorm, 0xBFFFFFFFu)) {
			myViewersRotationX.unorm = 0xC0000001;
		} else if(isWithin(0x40000000u, myViewersRotationX.unorm, 0x7FFFFFFFu)) {
			myViewersRotationX.unorm = 0x3FFFFFFF;
		}
	}

	void TFX3Session::process(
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
				myShowTargetNames = false;

				// If the user is currently out of terrain (which is not supported by in-game mode), move him back.
				myViewersPosition = limitedToTerrain(myViewersPosition);

				// Fly to the direction the user currently looks to.
				myF22.rotation = inverted(Math::quaternionFromPolarViewer(myViewersRotationX, myViewersRotationY));

				// Start with 558 knots (287 m÷s) at 95 % throttle, just like TAW's Custom Combat.
				myF22.velocity = 287.0f * zAxisOf(myF22.rotation);
				myF22.throttleStickPosition = 0.95f;
				myF22.isLeftEngineOn = true;
				myF22.isRightEngineOn = true;

				// Look forward to where the plane flies! TFX3's view by default looks down by three degrees.
				myViewersRotationX = Math::angleFromDegrees(-3.0f);
				myViewersRotationY = Math::angleFromDegrees(0.00000001f); // MSVC can't optimize zero

				// Clear unknown flags to prevent "I pressed something, now my terrain is gone!".
				parameters.flag0076DrawTerrain			= true;
				parameters.flag007B						= true;
				parameters.flag007C						= true;
				parameters.flag0087DrawPlanes			= true;
				parameters.flag0093DrawDetailedTerrain	= true;
				parameters.flag0094						= true;

				myState = State::ingame;
				return;

			case DiscreteEditorCommand::toggleNightVision:
				myIsNightVisionEnabled = !myIsNightVisionEnabled;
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

	void TFX3Session::processContinuousEditorCommands(
		float const timeDelta
	) {
		assert("must not process input while suspended", false == myIsSuspended);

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

		// Clamp the viewer's yaw angle to (+90°, -90°) to prevent upside-down views. Do not allow 90° or -90° exactly, or there
		//	will be errors with the sky transformation. Looks a little ugly because of the wraparounds in angle math.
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

	void TFX3Session::advancePhysics(
		float const timeStep
	) {
		myClock = (myClock + rounded(32768.0f * timeStep)) % (24u * 60u * 60u * 32768u);

		// Both engines spin toward their desire thrust asymptotically.
		{
			// Desired turbofan throttle in the range of [0.5, 1.0].
			auto const desiredTurbofanThrottle = minimumOf(myF22.throttleStickPosition, 1.0f);
			auto const desiredLeftTurbofanThrottle  = myF22.isLeftEngineOn  ? desiredTurbofanThrottle : 0.0f;
			auto const desiredRightTurbofanThrottle = myF22.isRightEngineOn ? desiredTurbofanThrottle : 0.0f;

			// 1 for 0 seconds; 0.5 for 1 second; 0.25 for 2 seconds; …
			auto const factor = 1.0f - Math::raisedToPower(0.5f, timeStep);

			auto leftTurbofanDelta  = (desiredLeftTurbofanThrottle  - myF22.leftTurbineThrottle ) * factor;
			auto rightTurbofanDelta = (desiredRightTurbofanThrottle - myF22.rightTurbineThrottle) * factor;
			myF22.leftTurbineThrottle  = myF22.leftTurbineThrottle  + leftTurbofanDelta;
			myF22.rightTurbineThrottle = myF22.rightTurbineThrottle + rightTurbofanDelta;
		}

		// Desired afterburner throttle multiplier in the range of [1, 1.4]. Immediate feedback.
		auto const desiredAfterburnerFactor = maximumOf(myF22.throttleStickPosition, 1.0f);
		auto const leftAfterburnerFactor  = myF22.isLeftEngineOn  ? desiredAfterburnerFactor : 1.0f;
		auto const rightAfterburnerFactor = myF22.isRightEngineOn ? desiredAfterburnerFactor : 1.0f;

		myF22.leftThrottle  = leftAfterburnerFactor  * myF22.leftTurbineThrottle;
		myF22.rightThrottle = rightAfterburnerFactor * myF22.rightTurbineThrottle;

		auto const u = myF22.velocity;
		F22Physics(
			myF22.velocity,
			myF22.rotation,
			myF22.gForce,
			densityOfAir(30.0f, inMeters(myViewersPosition.y)),
			Math::doubled(myF22.rollInput) - 1.0f,
			Math::doubled(myF22.yawInput) - 1.0f,
			Math::doubled(myF22.pitchInput) - 1.0f,
			// Actual thrust of the fans, in Newtons. Consider:
			//		o  50 % throttle == 0 N thrust
			//		o 100 % throttle == 111.5 kN thrust
			111500.0f * 2.0f * (maximumOf(myF22.leftThrottle - 0.5f, 0.0f) + maximumOf(myF22.rightThrottle - 0.5f, 0.0f)),
			myF22.airBreakInput,
			timeStep
		);

		// average velocity (dx):		= (u + v) / 2 * dt
		auto offset				= ((u + myF22.velocity) / 2.0f) * timeStep;

		// Convert m/s to scenario coordinates.
		offset = offset / (0.3048f * 8.0f);


		auto const collision = terrainCollision(myTerrain, myViewersPosition, libTFX::vectorFromXYZInUnits(
			offset.x, offset.y, offset.z
		));
		if(collision.isValid) {
			auto const normal_float = Math::vectorFromXYZ<float>(
				collision.normal.x.i21f11 / 2048.0f,
				collision.normal.y.i21f11 / 2048.0f,
				collision.normal.z.i21f11 / 2048.0f
			);
			myF22.velocity = -2.0f * dotProductOf(myF22.velocity, normal_float) * normal_float + myF22.velocity;
			offset = -2.0f * dotProductOf(offset, normal_float) * normal_float + offset;
			myViewersPosition = myViewersPosition + collision.offset;
		}

		// position (x):				= p + dx
		myViewersPosition = myViewersPosition + libTFX::vectorFromXYZInUnits(offset.x, offset.y, offset.z);

		myViewersPosition = limitedToTerrain(myViewersPosition);
	}

	void TFX3Session::drawFrame() {

		// If the rasterizer has lost GPU context (e.g. due to a focus change), retry later.
		if(false == myRasterizer.canRasterize()) {
			return;
		}

		auto const timeOfDay = timeOfDayFromClock(myClock);

		// Vanilla values are made for a viewing range of 3 tiles. Converting signed integers to floating-point numbers is
		//	faster due to hardware support.
		auto const distanceScale = 3.0f / SignedInt(myViewingRangeInTiles);

		myRasterizationJobs.toEnd = myRasterizationJobs.toBeginning;

		myRasterizer.beginPureRasterization(timeOfDay, myIsNightVisionEnabled, false, my3DFilesPerTimeOfDay[timeOfDay]);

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

		} else {

			// Compute the transformation from the plane to the pilot's eyes. It includes:
			//		• translation according to g forces to simulate head movement;
			//		• slight rotation according to g forces to simulate head rotation; and
			//		• slight displacement (6 cm forwards) to add parallax to head movement.
			// Since this does not involve scaling, it can be done using rigid motions. Consider that this is the inverse of the
			//	pilot head's transformation, i.e. all transformations are performed in reverse order with negated parameters:
			//		1) translate by the negated g force (with scale factors applied, e.g. the head moves left and right more
			//		   than up and down);
			//		2) rotate about the y axis by the negated yaw (adjusted for g force);
			//		3) rotate about the x axis by the negated pitch (adjusted for g force); and
			//		4) translate by -0.025 (the offset of the eyes relative to the center of the head).
			//	Step 1) does not involve rotation (so it can be expressed with vector math), and steps 2) and 3) do not involve
			//	translation (so they can be expressed with quaternions) — which makes a rigid motion, i.e., the three steps can
			//	be baken into one rigid motion.
			Math::RigidMotion<float, 3> const steps123 = {
				// Rotational part of the rigid motion: steps 2) and 3).
				quaternionFromPolarViewer(
					myViewersRotationX + Math::angleFromRadians(myF22.gForce.y / -256.0f),
					myViewersRotationY + Math::angleFromRadians(myF22.gForce.x / 32.0f)
				),
				// Vector part of the rigid motion: Step 1).
				myF22.gForce / Math::vectorFromXYZ(-512.0f, -2048.0f, -512.0f)
			};
			auto const cockpitToView = steps123 + Math::RigidMotions::translation(Math::vectorFromXYZ(0.0f, 0.0f, -0.025f));

			// Compute the transformation from the world to the pilot's eyes. This is the plane to view transformation after the
			//	plane's rotation (the plane's translation relative to the world is modeled seperately because of extreme
			//	requirements to precision above a huge terrain).
			auto const worldToView = Math::similarityFrom(inverted(myF22.rotation) + cockpitToView);

			// Draw everything beyond the horizon …
			drawSky(timeOfDay, worldToView);

			// … then the landscape and the units in it, including the cockpit …
			myRasterizer.switchToScenarioRasterization(inUnits(myViewingRangeInTiles * myTerrain.tileSidelength()));

			drawTerrain(timeOfDay, worldToView, distanceScale);

			drawCockpit(timeOfDay, similarityFrom(cockpitToView));

			// … and finally HUD and texts.
			myRasterizer.switchToTextRasterization();

			drawHelmetMountedHUD(worldToView);

			drawIngameAirspaceInformation();

			drawIngameClock();

			if(State::ingameQuitting == myState) {

				myRasterizer.darkOverlay();

				myRasterizer.rasterizeUserMessage(
					Text::range("e - end mission\n\nc - cancel menu\n\nx - explore"),
					Math::pointFromXY(
						SignedInt(clientDimensions().widthInPixels / 2u),
						SignedInt(clientDimensions().heightInPixels / 2u)
					),
					libTFX::ADF::Rasterizer::TextAlignment::center
				);

			} else if(myIsPaused) {

				myRasterizer.rasterizeUserMessage(
					Text::range("paused"),
					Math::pointFromXY(SignedInt(clientDimensions().widthInPixels / 2u), SignedInt(clientDimensions().heightInPixels / 2u)),
					libTFX::ADF::Rasterizer::TextAlignment::center
				);

			}

		}

		// Complete the frame and send it to the screen.
		myRasterizer.completeRasterization();
	}

	// Draws the sky according to the given world-to-view matrix.
	void TFX3Session::drawSky(
		libTFX::ADF::TimeOfDay const		timeOfDay,
		Math::Similarity<float, 3> const &	worldToView
	) {
		auto const toHeaven = myShapeList[2];
		auto const toHorizon = myShapeList[3];

		assert("invalid time of day", libTFX::ADF::TimeOfDay::_number > timeOfDay); // could cause an out-of-bounds access

		auto skyParameters(parameters);

		// Parameter [0] of heavenly.3 controls the time of day it draws:
		//		0	 6:00– 8:00
		//		1	 8:00–10:00
		//		2	10:00–12:00
		//		3	12:00–14:00
		//		4	14:00–16:00
		//		5	16:00–18:00
		//		6	18:00–20:00
		//		7	20:00–22:00
		//		8	22:00– 6:00 (with Moon)
		//		9	22:00– 6:00 (moonless)
		skyParameters.parameters[0] = UnsignedInt2B(timeOfDay);

		// Translate the sky by -128. This avoids flickering and looks quite like the original TFX3.
		// TODO: TAW actually lifts the sky the deeper you get. The formula is something like
		//		-128 - 0.15 * viewer.y
		//	and it should be implemented once I find the time!
		auto const skyToView = computeSkyToViewTransformation(worldToView, -128.0f);

		// The distance to the sky is always one so nothing is ever culled. Zero had, in some rare cases, caused problems with
		//	accidential culling.
		auto const viewersDistance = SignedInt2B(1);

		// Render the horizon.
		if(nullptr != toHorizon) {

			myRasterizer.nextShape(); // clear previous render states

			toHorizon->prepareRasterization(myRasterizationJobs.toEnd, skyParameters, viewersDistance, timeOfDay, skyToView);
		}

		// Render the Sun, the Moon and stars.
		if(nullptr != toHeaven) {
			myRasterizer.nextShape(); // clear previous render states

			// The translation in the matrix should be set to zero, but due to the nature of the scene management, it is zero
			//	anyway.
			toHeaven->prepareRasterization(myRasterizationJobs.toEnd, skyParameters, viewersDistance, timeOfDay, worldToView);
		}

		libTFX::ADF::rasterize<false>(
			myRasterizer,
			myRasterizationJobs.toBeginning, myRasterizationJobs.toEnd,
			my3DFilesPerTimeOfDay,
			timeOfDay
		);
		myRasterizationJobs.toEnd = myRasterizationJobs.toBeginning;
	}



	namespace {

		// Gathers a list of all tiles near the viewer, with pointers to their respective supershapes and their clouds'
		//	supershapes, sorted back-to-front, for later culling.
		struct TileCullingJob {
			libTFX::ADF::Supershape *	toSupershape;
			libTFX::ADF::Supershape *	toCloudSupershapeOrNull;
			// Vertical offset is always the same: "-viewersPosition.y". No need to store it for each job individually.
			Math::Vector<float, 2>		offsetFromViewer;
			float						boundingRadiusInUnits;
		};
		INLINE_CODE // just one call site
		void gatherTerrainTilesToCull(
			TileCullingJob * &					toDestination,		// out
			TileOffset const *					toNextJob,			// in
			TileOffset const * const			toEndOfJobs,		// in
			libTFX::Point3D const &				viewersPosition,	// uniform in
			libTFX::ADF::World const &			terrain,			// uniform in
			libTFX::ADF::World const * const	toCloudsOrNull		// uniform in
		) {
			assert("The visible tile radius must not be zero!", toNextJob < toEndOfJobs);
			assert("Terrain and clouds not compatible!", nullptr == toCloudsOrNull || terrain.tileSidelength().i21f11 == toCloudsOrNull->tileSidelength().i21f11);
			assert("Terrain and clouds not compatible!", nullptr == toCloudsOrNull || terrain.widthInTiles() == toCloudsOrNull->widthInTiles());
			assert("Terrain and clouds not compatible!", nullptr == toCloudsOrNull || terrain.heightInTiles() == toCloudsOrNull->heightInTiles());

			// Find the tile that is closest to the viewer.
			auto const tileSidelength = terrain.tileSidelength();
			auto const closestTilesIndexWestToEast = viewersPosition.x / tileSidelength;
			auto const closestTilesZIndexSouthToNorth = viewersPosition.z / tileSidelength;

			auto const offsetInTileX = viewersPosition.x % tileSidelength;
			auto const offsetInTileZ = viewersPosition.z % tileSidelength;

			do {
				auto const tileX = closestTilesIndexWestToEast + toNextJob->east;
				auto const tileY = closestTilesZIndexSouthToNorth + toNextJob->north;

				// Do not rasterize tiles which are outside of the scenario.
				// Consider: Instead of testing a signed integer for the range of [0, x], make it unsigned. In C++, this
				//	conversion is guaranteed to use two's complement, so negative numbers will become very large and the number
				//	of conditional branches is halved.
				if(terrain.widthInTiles() <= UnsignedInt(tileX) || terrain.heightInTiles() <= UnsignedInt(tileY)) {
					continue;
				}

				// Find the tile's supershape. If, for some reason, the tile could not be loaded, skip it.
				auto const & currentTile = terrain.tileAt(UnsignedInt2B(tileX), UnsignedInt2B(tileY));
				if(nullptr == currentTile.toSupershapeOrNull) {
					continue;
				}

				toDestination->toSupershape				= currentTile.toSupershapeOrNull;
				toDestination->offsetFromViewer.x		= inUnits(toNextJob->east * tileSidelength + tileSidelength / 2 - offsetInTileX);
				toDestination->offsetFromViewer.y		= inUnits(toNextJob->north * tileSidelength + tileSidelength / 2 - offsetInTileZ);
				toDestination->boundingRadiusInUnits	= currentTile.visibleRadiusInUnits;
				if(nullptr == toCloudsOrNull) {
					toDestination->toCloudSupershapeOrNull = nullptr;
				} else {
					toDestination->toCloudSupershapeOrNull = toCloudsOrNull->tileAt(UnsignedInt2B(tileX), UnsignedInt2B(tileY)).toSupershapeOrNull;
				}
				++toDestination;

			} while(++toNextJob < toEndOfJobs);
		}


		// Gathers a list of all tiles in the given array which are visible by the given frustum for later rasterization.
		// The procedure must not be called with an empty array.
		struct TileRasterizationJob {
			libTFX::ADF::Supershape *	toSupershape;
			libTFX::ADF::Supershape *	toCloudSupershapeOrNull;
			Math::Vector<float, 2>		offsetFromViewer;
			// Most of the visible tiles also entirely visible. This information is somewhat important, because for tiles which
			//	are entirely visible, none of its sub-objects need not to be tested for visibility individually.
			bool						isEntirelyVisible;
		};
		INLINE_CODE // just one call site
		void gatherTerrainTilesToRasterize(
			TileRasterizationJob * &			toDestination,			// out
			TileCullingJob const *				toNextJob,				// in
			TileCullingJob const * const		toEndOfJobs,			// in
			Math::Frustum3D<float> const &		frustum,				// uniform in
			Math::Similarity<float, 3> const &	worldToView,			// uniform in
			float const							viewersHeightInUnits	// uniform in
		) {
			assert("There must be tiles to be culled!", toNextJob < toEndOfJobs);

			auto const verticalOffset = -viewersHeightInUnits;

			do {
				auto const boundingSphereCenter = Math::pointFromXYZ(
					toNextJob->offsetFromViewer.x,
					verticalOffset,
					toNextJob->offsetFromViewer.y
				);

				// Frustum culling: Omit any tile whose bounding sphere is outside the view frustum.
				auto const classification = frustum.classify(
					transformed(boundingSphereCenter, worldToView),
					toNextJob->boundingRadiusInUnits
				);
				if(Math::FrustumClassification::invisible == classification) {
					continue;
				}

				toDestination->toSupershape				= toNextJob->toSupershape;
				toDestination->toCloudSupershapeOrNull	= toNextJob->toCloudSupershapeOrNull;
				toDestination->offsetFromViewer			= toNextJob->offsetFromViewer;
				toDestination->isEntirelyVisible		= Math::FrustumClassification::visible == classification;
				++toDestination;
			} while(++toNextJob < toEndOfJobs);
		}


		// Gathers a list of visible objects from the given superobjects, sorted back-to-front, for later rasterization.
		// The procedure must not be called with an empty array.
		INLINE_CODE // just one call site
		void gatherShapesToRasterize(
			libTFX::ADF::ShapeRasterizeJob * &	toDestination,			// out
			libTFX::ADF::ShapeRasterizeJob *	toFinalDestination,		// in
			TileRasterizationJob const *		toNextJob,				// in
			TileRasterizationJob const * const 	toEndOfJobs,			// in
			float const							viewerHeightInUnits,	// uniform in
			Math::Similarity<float, 3> const &	worldToView,			// uniform in
			Math::Frustum3D<float> const &		frustum,				// uniform in
			float const							cloudHeightInUnits,		// uniform in
			float const							LODFactor,				// uniform in
			libTFX::ADF::TimeOfDay const		timeOfDay				// uniform in
		) {
			assert("There must be tiles to be rasterized!", toNextJob < toEndOfJobs);
			assert("There must be room for at least one tile to rasterize!", toFinalDestination > toDestination + libTFX::ADF::Supershape::maximalNumberOfShapes);

			toFinalDestination -= libTFX::ADF::Supershape::maximalNumberOfShapes;

			auto const verticalOffset = -viewerHeightInUnits;
			auto const verticalCloudOffset = -viewerHeightInUnits - cloudHeightInUnits;

			do {

				auto offset = Math::vectorFromXYZ(
					toNextJob->offsetFromViewer.x,
					verticalOffset,
					toNextJob->offsetFromViewer.y
				);

				if(toNextJob->isEntirelyVisible) {

					toNextJob->toSupershape->prepareEntireRasterization(
						toDestination,
						timeOfDay,
						parameters,
						worldToView,
						LODFactor,
						offset
					);

				} else {

					toNextJob->toSupershape->preparePartlyCulledRasterization(
						toDestination,
						timeOfDay,
						parameters,
						worldToView,
						LODFactor,
						offset,
						frustum
					);

				}

				if(nullptr != toNextJob->toCloudSupershapeOrNull) { // EXPERIMENTAL — not related to the way TAW draws clouds

					// No frustum culling necessary because clouds have no sub objects.
					offset.y = verticalCloudOffset;
					toNextJob->toCloudSupershapeOrNull->prepareEntireRasterization(
						toDestination,
						timeOfDay,
						parameters,
						worldToView,
						LODFactor,
						offset
					);

				}

				if(toDestination >= toFinalDestination) { // No capacity for more render jobs?
#					if defined _DEBUG
						INVOKE_DEBUGGER();
#					else
						return;
#					endif
				}
			} while(++toNextJob < toEndOfJobs);
		}


	} // namespace


	void TFX3Session::drawTerrain(
		libTFX::ADF::TimeOfDay				timeOfDay,
		Math::Similarity<float, 3> const &	worldToView,
		float const							distanceScale
	) {
		// TAW doesn't have clouds between 20:00 and 6:00 (probably because of their bright color palette).
		auto const hasClouds = false == isWithin(libTFX::ADF::TimeOfDay::_2000to2200, timeOfDay, libTFX::ADF::TimeOfDay::moonlessNight);

		// Gather a list of all tiles in visible radius for potential rasterization.
		RangeWithCapacity<TileCullingJob, 2u * sizeof tileOffsetsFarToNear / sizeof *tileOffsetsFarToNear> tileCullingJobs;
		gatherTerrainTilesToCull(
			tileCullingJobs.toEnd,
			// For back-to-front rendering of tiles, there is a buffer of tile offsets — sorted back to front — that is being
			//	iterated. The front-most tiles are most often out of viewing range and can therefore be skipped; this is what
			//	'myFarthestVisibleTileOffset' is for. Any visible tile offset is between this pointer and the end of the offset
			//	array.
			myFarthestVisibleTileOffset, toEndOf(tileOffsetsFarToNear),
			myViewersPosition,
			myTerrain,
			hasClouds ? &myClouds : nullptr
		);
		if(isEmpty(tileCullingJobs)) {
			return;
		}

		// Remove about 70 % of those tiles by frustum culling.
		Math::Frustum3D<float> const frustum(
			myViewersZoomScale,
			float(SignedInt4B(clientDimensions().widthInPixels)), float(SignedInt4B(clientDimensions().heightInPixels))
		);
		RangeWithCapacity<TileRasterizationJob, tileCullingJobs.capacity> culledTileRasterizationJobs;
		gatherTerrainTilesToRasterize(
			culledTileRasterizationJobs.toEnd,
			tileCullingJobs.toBeginning, tileCullingJobs.toEnd,
			frustum,
			worldToView,
			inUnits(myViewersPosition.y)
		);
		if(isEmpty(culledTileRasterizationJobs)) {
			return;
		}

		// Resolve each visible tile into rasterization jobs for their clouds and their respective sub-objects.
		gatherShapesToRasterize(
			myRasterizationJobs.toEnd,
			toCapacityEndOf(myRasterizationJobs),
			culledTileRasterizationJobs.toBeginning, culledTileRasterizationJobs.toEnd,
			inUnits(myViewersPosition.y),
			worldToView,
			frustum,
			1500.0f,
			distanceScale,
			timeOfDay
		);
		if(hasAny(myRasterizationJobs)) {

			// Actually draw the shapes!
			libTFX::ADF::rasterize<false>(
				myRasterizer,
				myRasterizationJobs.toBeginning, myRasterizationJobs.toEnd,
				my3DFilesPerTimeOfDay,
				timeOfDay
			);
			myRasterizationJobs.toEnd = myRasterizationJobs.toBeginning;

			// Find the tile that is closest to the viewer.
			auto const tileSidelength = myTerrain.tileSidelength();
			auto const closestTilesIndexWestToEast = myViewersPosition.x / tileSidelength;
			auto const closestTilesZIndexSouthToNorth = myViewersPosition.z / tileSidelength;

			if(hasClouds																					// Clouds enabled?
				&& myViewersPosition.y.i21f11 < -1400 * 2048 && myViewersPosition.y.i21f11 > -1600 * 2048	// Within cloud layer?
				&& isWithin(0, closestTilesIndexWestToEast, SignedInt(myTerrain.widthInTiles() - 1u))		// Inside terrain?
				&& isWithin(0, closestTilesZIndexSouthToNorth, SignedInt(myTerrain.heightInTiles() - 1u))	// Inside terrain?
			) {

				// Find the overall cloud coverage in the region. This is required to fade in and out clouds smoothly.
				float cloudCoverage;
				auto const & cloudTile = myClouds.tileAt(UnsignedInt2B(closestTilesIndexWestToEast), UnsignedInt2B(closestTilesZIndexSouthToNorth));
				if(nullptr != cloudTile.toSupershapeOrNull) {
					// If there is a cloud tile just beyond the viewer, the case is pretty clear: full coverage here.
					cloudCoverage = 1.0f;
				} else {
					return; // no need to draw anything
				}

				auto const distanceFromCloudLayer = libTFX::coordinateInUnits(-1500) - myViewersPosition.y;
				// We want the cloud intensity to be 0 at a distance of 100 units, and 1 at a distance of 0 units. The formula
				//		clamped(0, 100 - absoluteOf(d), 100) / 100
				//	suffices for that. Clamping to 0 can be omitted if we guarantee that the distance will never be above 100 units
				//	(we do that in the initial condition to render clouds). Clamping to 100 can be omitted if we guarantee that the
				//	distance will never be negative (we do that with the absolute value). So, the final formula is
				//		(100 - absoluteOf(d)) / 100
				// A scaling factor of two thirds can be added to the final division, and also the conversion from fixed-point to
				//	floating-point by dividing by 2048.
				auto const cloudIntensity = float((libTFX::lengthInUnits(100) - absoluteOf(distanceFromCloudLayer)).i21f11)
										  * (cloudCoverage * (1.0f / 2048.0f / 100.0f / 1.5f));

				// Generate random noise for slight (one third) fluctuations in cloud density.
				// Use an XOR of the position bits for that. Although these are pretty weak, they have one big advantage: Position
				//	changes with speed, so the clouds will flicker faster if one moves faster through them; and they won't flicker
				//	at all in pause mode.
				// The last ten bits provide a sufficient flicker rate, i.e. the clouds will flicker every four feet.
				// TODO: The texture coordinates and texel coverages would be much more valuable here.
				auto const rand = ((myViewersPosition.x.i21f11 ^ myViewersPosition.y.i21f11 ^ myViewersPosition.z.i21f11) >> 10u) & 0xFF;
				auto const intensityFluctuation = rand / (256.0f * 3.0f);

				myRasterizer.drawCloud((1.0f + intensityFluctuation) * cloudIntensity, myViewersZoomScale);
			}

		}
	}

	// Draws the cockpit according to the given cockpit-to-view matrix.
	void TFX3Session::drawCockpit(
		libTFX::ADF::TimeOfDay				timeOfDay,
		Math::Similarity<float, 3> const &	cockpitToView
	) {
		// The distance to the cockpit is always one so nothing is ever culled. Zero had, in some rare cases, caused problems
		//	with accidential culling.
		auto const viewersDistance = SignedInt2B(1);
		if(auto const toPlane = myShapeList[450]) {
			myRasterizer.nextShape(); // clear previous render states

			toPlane->prepareRasterization(
				myRasterizationJobs.toEnd,
				parameters, viewersDistance,
				timeOfDay,
				Math::Similarities::translation(Math::vectorFromXYZ(0.0f, 0.5f, -3.14f)) + cockpitToView
			);
		}

		if(auto const toCockpit = myShapeList[448]) {
			myRasterizer.nextShape(); // clear previous render states

			// Activate cockpit reflections by setting parameter 0 to 0001.
			auto const previousParameter0 = parameters.parameters[0];
			parameters.parameters[0] = 0x0001;

			toCockpit->prepareRasterization(
				myRasterizationJobs.toEnd,
				parameters, viewersDistance,
				timeOfDay,
				Math::Similarities::translation(Math::vectorFromXYZ(0.0f, 0.5f, -3.25f)) + cockpitToView
			);

			parameters.parameters[0] = previousParameter0;
		}

		if(hasAny(myRasterizationJobs)) {
			libTFX::ADF::rasterize<false>(
				myRasterizer,
				myRasterizationJobs.toBeginning, myRasterizationJobs.toEnd,
				my3DFilesPerTimeOfDay,
				timeOfDay
			);
			myRasterizationJobs.toEnd = myRasterizationJobs.toBeginning;
		}
	}

	// Draws the helmet-mounted HUD with the information from 'myF22'.
	void TFX3Session::drawHelmetMountedHUD(
		Math::Similarity<float, 3> const & worldToView
	) {
		// HUD coordinates must not be computed screen width and height, but only one of them: otherwise, the HUD would be
		//	stretched depending on aspect ratio. By using one of the sidelengths, the HUD's sidelength remains constant.
		// Furthermore, the smaller of width and height should be used so no HUD elements ever go off-screen.
		SignedInt const radiusInPixels = minimumOf(clientDimensions().widthInPixels / 2, clientDimensions().heightInPixels / 2);
		auto const centerInPixels = Math::pointFromXY<SignedInt>(
										clientDimensions().widthInPixels / 2,
										clientDimensions().heightInPixels / 2
									);

		ASCIICharacter HUDBuffer[512];

		// Helmet-mounted text on the lower right.
		auto const speed = absoluteOf(myF22.velocity);
		auto const g = Math::absoluteOf(rounded(myF22.gForce.y * 10.0f));
		myRasterizer.rasterize(
			Text::format(range(HUDBuffer),
				"\n" // padding
				"0 CANNON\n"
				"\n"
				"SINGLE FIRE\n"
				"\n"
				"AUTO CYCLE\n"
				"\n"
				"LANT SLAVED\n"
				"\n"
				"\n"
				"\n"
				"ENG %d%%\n"
				"\n"
				"ABK %s\n"
				"\n"
				"%c%c.%cG",
				// Show the average (/2) of both engines' throttle, scaled to percent (*100). Always round up — otherwise, the
				//	player could be flying with slight afterburner without noticing it.
				rounded((myF22.leftThrottle + myF22.rightThrottle) * 50.0f + 0.49f),
				0.05f <= myF22.airBreakInput ? "ON" : "OFF",
				0.0f > myF22.gForce.y ? '-' : ((100u <= g) ? ('0' + (g / 100u % 10u)) : ' '), '0' + (g / 10u % 10u), '0' + (g % 10u)
			),
			Math::pointFromXY(
				centerInPixels.x + radiusInPixels * 2 / 3,
				centerInPixels.y
			),
			8, // guessing 8 (red) is the standard HUD color
			libTFX::ADF::Rasterizer::TextAlignment::topLeft
		);

		// Helmet-mounted speed indicator.
		auto const mach = UnsignedInt(rounded(speed / (speedOfSound(20.0f) / 100.0f)));
		myRasterizer.rasterize(
			Text::format(range(HUDBuffer),
				" %d\n"
				"\n"
				"\n"
				"%c.%c%cM",
				rounded(speed * 1.943844f), // m/s to knots
				'0' + (mach / 100u % 10u), '0' + (mach / 10u % 10u), '0' + (mach % 10u)
			),
			Math::pointFromXY(
				centerInPixels.x - radiusInPixels * 3 / 8,
				centerInPixels.y - radiusInPixels / 24
			),
			8, // guessing 8 (red) is the standard HUD color
			libTFX::ADF::Rasterizer::TextAlignment::center
		);

		// Helmet-mounted height indicator.

		// Height above mean sea level is used for great height. Since TFX' sea level is 0, and the Y axis points towards the
		//	ground, 0 - pos.y equals the height above sea level.
		auto const heightAboveSeaLevel = libTFX::lengthInUnits(0) - myViewersPosition.y;

		// Radar height is the actual height above the ground. It is only shown if it is below or equal 5000 ft (625 units), and
		//	it is prefixed with the letter 'R'.
		auto const radarHeight = elevationAt(myTerrain, myViewersPosition) - myViewersPosition.y;

		bool useRadarHeight = radarHeight.i21f11 < libTFX::lengthInUnits(625).i21f11;
		myRasterizer.rasterize(
			Text::format(range(HUDBuffer),
				"%s%d\n"
				"\n"
				"\n",
				useRadarHeight ? "R" : "" ,
				rounded((useRadarHeight ? radarHeight : heightAboveSeaLevel).i21f11 / 2560.0f) * 10 // fixed-point to units (×2048); units to feet (×8), rounded to ten (×10)
			),
			Math::pointFromXY(
				centerInPixels.x + radiusInPixels * 3 / 8,
				centerInPixels.y - radiusInPixels / 24
			),
			8, // guessing 8 (red) is the standard HUD color
			libTFX::ADF::Rasterizer::TextAlignment::center
		);

		// Helmet-mounted pitch indicator.
		auto const velocityInViewSpace = transformed(myF22.velocity, worldToView);
		if(0.0f < velocityInViewSpace.z) {

			auto const halfWidth  = float(clientDimensions().widthInPixels / 2);
			auto const halfHeight = float(clientDimensions().heightInPixels / 2);
			auto const projectedPosition = myRasterizer.projected(pointFrom(velocityInViewSpace));
			// Screen coordinates have their origin in the top-left corner, whereas the projected position has its origin in the
			//	center.
			auto const rasterPosition = Math::pointFromXY(
				rounded(halfWidth  + (projectedPosition.x * halfWidth  / projectedPosition.z)),
				rounded(halfHeight - (projectedPosition.y * halfHeight / projectedPosition.z))
			);

			// TODO: draw as lines, not as text
			myRasterizer.rasterize(
				(0.05f <= myF22.airBreakInput && 0 != (myClock & 32768u)) ? Text::range("-Y-") : Text::range("-o-"),
				rasterPosition, 8,
				libTFX::ADF::Rasterizer::TextAlignment::center
			);

		}

		// Helmet-mounted compass.
		{
			Math::Angle heading;

			// Project the direction of the plane's nose (its Z axis) onto the world's X/Z plane. Then compute the clockwise
			//	angle to the world's Z axis.
			auto const directionInWorldSpace = zAxisOf(myF22.rotation);
			if(0.0f == directionInWorldSpace.x && 0.0f == directionInWorldSpace.z) { // Exactly up or down?
				heading.unorm = 0u;
			} else {
				// The polar angle of (x, z) is computed in counter-clockwise direction from the X axis. To make it clockwise,
				//	mirror the direction: (-x, z). To rotate the direction by 90 degrees, swap X & Z and invert the new Z:
				//	(z, x). The polar angle of this vector is counted clockwise to the world's Z axis.
				heading = Math::polarAngleOf(directionInWorldSpace.z, directionInWorldSpace.x);
			}

			myRasterizer.rasterize(
				range(libTFX::compassAngleToDigits(heading).digits),
				Math::pointFromXY(
					centerInPixels.x,
					centerInPixels.y - radiusInPixels * 3 / 4
				),
				8, // guessing 8 (red) is the standard HUD color
				libTFX::ADF::Rasterizer::TextAlignment::center
			);
		}

		// Ground proximity.
		{
			// If the plane proceeds with its current velocity for two seconds, will there be a collision?
			auto const collision = terrainCollision(myTerrain, myViewersPosition, libTFX::vectorFromXYZInUnits(
				myF22.velocity.x * (0.410105f * 2.0f),
				myF22.velocity.y * (0.410105f * 2.0f),
				myF22.velocity.z * (0.410105f * 2.0f)
			));
			if(collision.isValid && 0 != (myClock & 32768u)) {
				myRasterizer.rasterize(
					Text::range("PULL UP"),
					Math::pointFromXY(
						centerInPixels.x,
						centerInPixels.y
					),
					8, // guessing 8 (red) is the standard HUD color
					libTFX::ADF::Rasterizer::TextAlignment::center
				);
			}
		}
	}

	// Draws to the bottom-left:
	//	• the airspace the viewer is currently in;
	//	• whether AGP textures are enabled;
	//	• the tile the viewer is currently above; and
	//	• the current time.
	// Draws to the top:
	//	• the compass.
	void TFX3Session::drawEditorUserInformation() {
		auto const tileSidelength = myTerrain.tileSidelength();

		// • The nationality of the current airspace.
		auto const nationality = myBorders.nationalityOfAirspaceAt(myViewersPosition);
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
				"press F5 for in-game mode\n"
				"or F2 for a snapshot\n"
				"\n"
				"airspace:  %s\n"
				"version:   %s\n"
				"tile:      %dE %dN\n"
				"%02d:%02d:%02d",
				libTFX::ADF::asString(nationality),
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

	// Draws the current clock time to the bottom-left.
	void TFX3Session::drawIngameClock() {
		auto const hours   = (myClock / (60u * 60u * 32768u));
		auto const minutes = (myClock / (60u * 32768u)) % 60u;
		auto const seconds = (myClock / 32768u) % 60u;

		// The text coordinates are counted from the top-left character. There is one line, eight pixels high. An additional
		//	4-pixel spacing to the screen edges is applied.
		auto const textPosition = Math::pointFromXY(4, SignedInt(clientDimensions().heightInPixels - 4));

		ASCIICharacter textBuffer[512];
		myRasterizer.rasterizeUserMessage(
			Text::format(range(textBuffer),
				"%02d:%02d:%02d %c",
				hours, minutes, seconds, (myIsTimeWarping && 0 != (myClock & 65536u)) ? 't' : ' '
			),
			textPosition,
			libTFX::ADF::Rasterizer::TextAlignment::bottomLeft
		);

	}

	// Draws in-game information on airspace violation:
	//	• "you are entering restricted airspace - leave immediately"
	//	• "warning: you are heading out of UN airspace - turn back"
	//	• "out of UN airspace"
	void TFX3Session::drawIngameAirspaceInformation() {

		// These are the messages shown in the middle of the screen upon leaving the scenario.
		Range<ASCIICharacter const> airspaceMessage = { }; // empty

		if(myIsLeavingNorth || myIsLeavingEast || myIsLeavingSouth || myIsLeavingWest) {
			airspaceMessage = Text::range("warning: you are heading out of UN airspace - turn back");
		}

		else if(myBorders.isInNoFlyZone(myViewersPosition)) {
			airspaceMessage = Text::range("you are entering restricted airspace - leave immediately");
		}

		if(hasAny(airspaceMessage)) {

			myRasterizer.rasterizeUserMessage(
				airspaceMessage,
				Math::pointFromXY(SignedInt(clientDimensions().widthInPixels / 2u), SignedInt(clientDimensions().heightInPixels / 2u)),
				libTFX::ADF::Rasterizer::TextAlignment::center
			);

		}
	}

	// Limits the given position to within the terrain (with a certain buffer, so even moving objects will never leave). This
	//	removes "What if we're outside of the terrain?" from the rest of the code.
	libTFX::Point3D const TFX3Session::limitedToTerrain(
		libTFX::Point3D position
	) const {
		auto const minimumX = libTFX::coordinateInUnits(2048);
		auto const minimumZ = libTFX::coordinateInUnits(2048);
		auto const maximumX = libTFX::coordinateInUnits(0) + myTerrain.widthInTiles() * myTerrain.tileSidelength() - libTFX::lengthInUnits(2048);
		auto const maximumZ = libTFX::coordinateInUnits(0) + myTerrain.heightInTiles() * myTerrain.tileSidelength() - libTFX::lengthInUnits(2048);
		if(position.x.i21f11 < minimumX.i21f11) {
			position.x = minimumX;
		} else if(position.x.i21f11 > maximumX.i21f11) {
			position.x = maximumX;
		}
		if(position.z.i21f11 < minimumZ.i21f11) {
			position.z = minimumX;
		} else if(position.z.i21f11 > maximumZ.i21f11) {
			position.z = maximumX;
		}

		return position;
	}


} // namespace TFXplorer
