#include "../framework/framework.hpp"
#include "../framework/RangeWithCapacity.hpp"	// the rasterizer's job queue
#include "../framework/Graphics.hpp"			// color space conversion in the rasterizer
#include "../framework/Windows.hpp"				// for the Window the rasterizer uses
#include "../framework/D3D9.hpp"				// rasterizer objects

#include "../libTFX/libTFX.hpp"
#include "../libTFX/FileSystem.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"
#include "../libTFX/ADF Shape.hpp"

#include "ThreeView D3D9Rasterizer.hpp"

#include "../framework/Text.hpp"
#include "../framework/output streams.hpp"

#include "../framework/Windows WindowWithContext.hpp"

#include "ThreeView Session.hpp" // base class
#include "ThreeView ShapeSession.hpp" // this class



namespace ThreeView {


	extern UTF16Unit const sessionWindowsZeroTerminatedClassName[] = UTF16("3View");

	Session::Session()
		: WindowWithContext(UTF16("3View — initializing …"))
		// Initialize the file system. Since we're reading an extracted file, assume all other resources extracted, too, and do
		//	not load 'did.dat'.
		, files()
		, threeDFilesPerTimeOfDay(files)
		, myRasterizer(
			files, handle(),
			0, // highest multisampling level available
			0) // highest anisotropic filtering level available
		, timeOfDay(libTFX::ADF::TimeOfDay::_1200to1400)
		, distance(1.0f)
		, rotationX(0.4f)
		, rotationY(3.4f)
		, myViewersZoomScale(1.75f)
		, isInDebugMode(false)
		, isNightVisionEnabled(false)
		, parameterUsageFlags(0)
		, currentParameterSelection(0)
		, parameters()
	{
		// Assign a nice title with version info to our window.
		UTF16Unit const * const titlePerVersion[] = {
			UTF16("3View 1.1 (TFX)"),
			UTF16("3View 1.1 (Inferno)"),
			UTF16("3View 1.1 (EF2000)"),
			UTF16("3View 1.1 (Super EF2000)"),
			UTF16("3View 1.1 (EF2000 v2.0)"),
			UTF16("3View 1.1 (F-22 Air Dominance Fighter)"),
			UTF16("3View 1.1 (F-22 Total Air War)")
		}; static_assert(libTFX::TFXVersion::_number == sizeof(titlePerVersion) / sizeof(*titlePerVersion), "forgot to add a title");
		Windows::setTextOf(handle(), titlePerVersion[files.tfxVersion()]);
	}

	bool Session::processWindowAndUserInput() {
		// Wait for any queued messages and process them once they arrive. If the thread is requested to terminate, or if the
		//	window has been closed, abort the program.
		return Windows::waitForWindowUpdates() && isOpen();
	}

	void Session::correctProposedWindowSize(
		WinAPI::MinMaxInfo & proposedSize
	) {
		// Prevent the window from being resized to less than 128² pixels.
		proposedSize.ptMinTrackSize.x = Windows::SystemMetrics::getMinimumBorderWidthInPixels() + 128;
		proposedSize.ptMinTrackSize.y = Windows::SystemMetrics::getMinimumBorderHeightInPixels() + 128;
	}

	void Session::onMinimize() {
		// Don't do anything. The old swap chain and dependent buffers can probably be re-used when the window is restored.
	}

	void Session::onRestoreOrResize(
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

	void Session::onMaximize(
		Windows::WindowDimensions const & oldClientDimensions
	) {
		return onRestoreOrResize(oldClientDimensions);
	}

	void Session::onCursorMoved(
		SignedInt const xDeltaInPixels,
		SignedInt const yDeltaInPixels
	) {
		// While pressing the left mouse button, the user can move the mouse to rotate the model.
		if(Windows::wasKeyPressedAtCurrentMessage(WinAPI::VirtualKeyCode::leftMouseButton)) {
			// The direction must be inverted — if the mouse is moved to the left, its delta is negative, but a counter-
			//	-clockwise rotation is requested. A counter-clockwise rotation has a positive rotation angle.
			// Also, the axes must be swapped — moving the mouse along the X axis should cause a rotation around the Y axis.
			rotationY -= xDeltaInPixels / 256.0f;
			rotationX += yDeltaInPixels / 256.0f;
		}

		// While pressing the right mouse button, the user can move the mouse vertically to move closer or farther.
		else if(Windows::wasKeyPressedAtCurrentMessage(WinAPI::VirtualKeyCode::rightMouseButton)) {
			distance *= Math::raisedToPower(1.05f, yDeltaInPixels / 10.0f);
		}
	}

	void Session::onScrolled(
		SignedInt const delta
	) {
		// The mouse wheel lets the viewer zoom in and out.
		myViewersZoomScale *= Math::raisedToPower(1.05f, delta / 100.0f);
	}

	void Session::onKeyDown(
		WinAPI::VirtualKeyCode const key
	) {
		switch(key) {

			// The ESC key quits the process.
			case WinAPI::VirtualKeyCode::escape:
				Windows::destroy(handle());
				break;

			// F1 toggles wireframe on/off.
			case WinAPI::VirtualKeyCode::f1:
				myRasterizer.drawWireframe = !myRasterizer.drawWireframe;
				break;

			// F2 cycles the time of day.
			case WinAPI::VirtualKeyCode::f2:
				timeOfDay = libTFX::ADF::TimeOfDay((timeOfDay + 1) % libTFX::ADF::TimeOfDay::_number);
				break;

			// F3 toggles AGP on/off.
			case WinAPI::VirtualKeyCode::f3:
				parameters.isAGPAvailable = !parameters.isAGPAvailable;
				break;

			// F12 toggles debug mode.
			case WinAPI::VirtualKeyCode::f12:
				isInDebugMode = !isInDebugMode;
				break;

			// N toggles night vision.
			case WinAPI::VirtualKeyCode::n:
				isNightVisionEnabled = !isNightVisionEnabled;
				break;

			// Left and right arrow keys cycle the current shape parameter. Skip inactive parameters.
			case WinAPI::VirtualKeyCode::rightArrow:
				if(0 != parameterUsageFlags) {
					do {
						currentParameterSelection = (currentParameterSelection + 1) % capacityOf(parameters.parameters);
					} while(0u == (parameterUsageFlags & (1u << currentParameterSelection)));
				}
				break;
			case WinAPI::VirtualKeyCode::leftArrow:
				if(0 != parameterUsageFlags) {
					do {
						currentParameterSelection = currentParameterSelection - 1;
						if(0 > currentParameterSelection) {
							currentParameterSelection = SignedInt(currentParameterSelection + capacityOf(parameters.parameters));
						}
					} while(0u == (parameterUsageFlags & (1u << currentParameterSelection)));
				}
				break;

			// F—L toggle various flags we have not yet decoded.
			case WinAPI::VirtualKeyCode::f:
				parameters.flag0076DrawTerrain = !parameters.flag0076DrawTerrain;
				break;
			case WinAPI::VirtualKeyCode::g:
				parameters.flag007B = !parameters.flag007B;
				break;
			case WinAPI::VirtualKeyCode::h:
				parameters.flag007C = !parameters.flag007C;
				break;
			case WinAPI::VirtualKeyCode::j:
				parameters.flag0087DrawPlanes = !parameters.flag0087DrawPlanes;
				break;
			case WinAPI::VirtualKeyCode::k:
				parameters.flag0093DrawDetailedTerrain = !parameters.flag0093DrawDetailedTerrain;
				break;
			case WinAPI::VirtualKeyCode::l:
				parameters.flag0094 = !parameters.flag0094;
				break;

			default:
				break;
		}
	}

	void Session::onKeyUp(
		WinAPI::VirtualKeyCode const // key
	) {
	}

	void Session::onKeyRepeat(
		WinAPI::VirtualKeyCode const key
	) {
		switch(key) {

			// A and Y increase and decrease the current shape parameter.
			case WinAPI::VirtualKeyCode::a:
				if(0 != parameterUsageFlags) {
					++parameters.parameters[currentParameterSelection];
				}
				break;

			case WinAPI::VirtualKeyCode::y:
				if(0 != parameterUsageFlags) {
					--parameters.parameters[currentParameterSelection];
				}
				break;

			default:
				break;
		}
	}

	void Session::beginDraw() {
		assert("drawing inactive window", isActive());
		assert("lost device", myRasterizer.canRasterize());

		auto const toCurrentINI = &threeDFilesPerTimeOfDay[timeOfDay];

		// Set up the graphics pipeline for a new frame and clear the image with the sky color. Then prepare rendering a model.
		myRasterizer.onProjectionChanged(myViewersZoomScale);
		myRasterizer.beginPureRasterization(timeOfDay, isNightVisionEnabled, true, *toCurrentINI);

	}

	Math::Similarity<float, 3> const Session::computeWorldToViewMatrix() const {

		// Set up the view transformation:
		//	Place the viewer in an orbit around the model, just like in the TAW unit preview screen.
		auto result = Math::Similarities::rotationAboutYAxis(rotationY)
					+ Math::Similarities::rotationAboutXAxis(rotationX);
		result.columns[3].x = 0.0f;
		result.columns[3].y = 0.0f;
		result.columns[3].z = distance;

		return result;
	}

	void Session::endDraw() {

		myRasterizer.switchToTextRasterization();

		// If the model uses parameters, print additional parameter information.
		ASCIICharacter parameterInfoBuffer[22];
		Range<ASCIICharacter> parameterInfo = { };
		if(0 != parameterUsageFlags) {
			parameterInfo = Text::format(
				range(parameterInfoBuffer),
				"parameter: %d - %04X",
				currentParameterSelection,
				parameters.parameters[currentParameterSelection]
			);
			assert("parameter info format string too short", 22u >= lengthOf(parameterInfo));
			*parameterInfo.toEnd = '\0'; // 'Text::format()' does not zero-terminate
			++parameterInfo.toEnd;
		}

		ASCIICharacter textBuffer[512];
		myRasterizer.rasterizeUserMessage(Text::format(range(textBuffer),
				"time:      %s\n"
				"version:   %s\n"
				"distance:  %f\n"
				"%s",
				libTFX::ADF::asString(timeOfDay),
				parameters.isAGPAvailable ? "Glide" : "Direct3D",
				distance,
				0 == parameterUsageFlags ? "no parameters" : parameterInfoBuffer
			),
			Math::pointFromXY(4, 4), D3D9Rasterizer::TextAlignment::topLeft
		);

		// Complete the frame and send it to the screen.
		myRasterizer.completeRasterization();

		// Limit debug mode to one frame.
		if(isInDebugMode) {
			isInDebugMode = false;
		}

	}








	ShapeSession::ShapeSession(
		Range<Byte const> const & shapeFile
	)
		: Session()
		, shape(shapeFile, threeDFilesPerTimeOfDay, files, &out)
	{
		// Initialize the viewer to look at the model from 1.5 times its distance. Otherwise, he would spawn inside the shape.
		//	Consider that some models (especially in EF2000) have a zero radius, and in such cases the user couldn't zoom in and
		//	out if its distance was initialized to zero.
		distance = float(maximumOf(1u, shape.logicalRadius() + shape.logicalRadius() / 2u));

		// Select the very first parameter the shape actually uses.
		parameterUsageFlags = shape.computeParameterUsage();
		while(Number(currentParameterSelection) < capacityOf(parameters.parameters)) {
			if(0u != (parameterUsageFlags & (1u << currentParameterSelection))) {
				break;
			} else {
				++currentParameterSelection;
			}
		}

		parameters.flag0076DrawTerrain			= true; // otherwise, terrain won't draw
		parameters.flag007B						= true; // otherwise, terrain won't draw
		parameters.flag007C						= true;
		parameters.flag0087DrawPlanes			= true;
		parameters.flag0093DrawDetailedTerrain	= true;
		parameters.flag0094						= true;
		parameters.isAGPAvailable				= true;
		parameters.BUILD_TEXTURES				= false; // not yet implemented

		out << '\n';
	}

	void ShapeSession::draw() {

		// Do not draw if the window is minimized or in the background.
		if(false == isActive()) {
			return;
		}

		// If the rasterizer has lost GPU context (e.g. due to a focus change), retry later.
		if(false == myRasterizer.canRasterize()) {
			return;
		}

		Session::beginDraw();

		auto const worldToView = computeWorldToViewMatrix();

		// TFX uses the Z coordinate of the model's origin in viewer space to determine the level of detail. The Z coordinate of
		//	the model's origin equals the Z coordinate of the view matrix' translation in the 3rd row.
		auto const viewersDistance = SignedInt2B(rounded(originOf(worldToView).z));

		// Prepare the shape for rasterizing by determining level of detail and gathering all dependencies.
		libTFX::ADF::ShapeRasterizeJob rasterizeJobBuffer[1];
		auto rasterizeJobs = range(toBeginningOf(rasterizeJobBuffer), toBeginningOf(rasterizeJobBuffer));
		shape.prepareRasterization(rasterizeJobs.toEnd, parameters, viewersDistance, timeOfDay, worldToView);

		if(hasAny(rasterizeJobs)) { // LOD available?
			if(isInDebugMode) {
				libTFX::ADF::rasterize<true>(myRasterizer, rasterizeJobs.toBeginning, rasterizeJobs.toEnd, threeDFilesPerTimeOfDay, timeOfDay);
			} else {
				libTFX::ADF::rasterize<false>(myRasterizer, rasterizeJobs.toBeginning, rasterizeJobs.toEnd, threeDFilesPerTimeOfDay, timeOfDay);
			}
		}

		Session::endDraw();
	}


} // namespace ThreeView
