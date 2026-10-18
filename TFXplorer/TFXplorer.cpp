#include "../framework/framework.hpp"
#include "../framework/Math.hpp"
#include "../framework/Windows.hpp"

#include "../libTFX/libTFX.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "../libTFX/ADF Shape.hpp"

#include "../framework/Windows WindowWithContext.hpp"

#include "TFXplorer.hpp"



namespace TFXplorer {

#	include "TFXplorer tileOffsetsFarToNear.hpp"

	// The parameters of all shapes which are drawn by the viewer. Global because they can be set through the DLL interface.
	libTFX::ADF::ShapeParameters parameters = {
		true,	// flag0076 (true; otherwise, terrain won't draw)
		true,	// flag007B (true; otherwise, terrain won't draw)
		true,	// flag007C
		true,	// flag0087DrawPlanes
		true,	// flag0093DrawTerrain
		true,	// flag0094
		true,	// isAGPAvailable
		false,	// BUILD_TEXTURES
		{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
	};

	// Static for the run-time of the program.
	double const tickDuration = 1.0 / double(Windows::performanceCounterFrequency());


	// These are the helpers used for back-to-front rendering of the terrain:

	// This function finds the offset that is farthest away but still visible with the given viewing range. Then, all visible
	//	tiles are within the offset this function finds and the end of the offset array.
	TileOffset const * findFarthestVisibleTileOffset(
		UnsignedInt const viewingRangeInTiles
	) {
		auto result = toBeginningOf(tileOffsetsFarToNear);
		auto const squaredViewingRange = Math::squared(viewingRangeInTiles);

		while(UnsignedInt(Math::squared(result->east) + Math::squared(result->north)) > squaredViewingRange) {
			++result;
		}

		return result;
	}


	// TFX's horizon appears infinitely far away. This is, however, the result of drawing it first and locking it to the viewer.
	// This function computes the according similarity transformation for the horizon shapes. It can be given a vertical offset
	//	because the horizon shapes of TFX2 and TFX3 have their centers at different heights.
	Math::Similarity<float, 3> const computeSkyToViewTransformation(
		Math::Similarity<float, 3> const &	worldToView,
		float const							skysVerticalOffset
	) {
		// The horizon is locked to the viewer: It must only rotate about X and Z, but never about Y. Also, it is never moved,
		//	which makes it seem like being infinitely far away.
		// This can be achieved by:
		//		1) Get the world's Y axis (the direction the sky is locked to). (It can be found in row [1] of the world-to-view
		//		   matrix.)
		//		2) Get the viewer's Z axis (the direction the sky must be rotated to).
		//		3) The horizon's X axis in viewer space is the cross product of 1) and 2). Consider that the result is not
		//		   necessarily normalized because the vectors are not necessarily perpendicular.
		//		4) The horizon's Y axis equals the world's Y axis.
		//		5) The horizon's Z axis is the cross product of 3) and 4).
		//
		//	For 3), consider that the cross product can be simplified greatly since one of the vectors is static:
		//
		//		  crossProductOf(skyY, (0, 0, 1))
		//		= (skyY.y, -skyY.x, 0)
		//
		//	Since the vector contains only two coordinates, the normalization can be simplified:
		//
		//		  normalized(crossProductOf(skyY, (0, 0, 1))
		//		= (skyY.y / (skyY² + skyX²), -skyY.x / (skyY² + skyX²), 0)
		//
		//	For 5), consider that one component of one of the input vectors is fully known:
		//
		//		  crossProductOf(xAxis, skyY)
		//		= crossProductOf((skyY.y / (skyY² + skyX²), -skyY.x / (skyY² + skyX²), 0), skyY)
		//		= -skyY.x / (skyY² + skyX²) * skyY.z - 0 * skyY.y,
		//		  0 * skyY.x - skyY.y / (skyY² + skyX²) * skyY.z,
		//		  skyY.y / (skyY² + skyX²) * skyY.y - -skyY.x / (skyY² + skyX²) * skyY.x
		//		= -skyY.x * skyY.z / (skyY² + skyX²),
		//		  -skyY.y * skyY.z / (skyY² + skyX²),
		//		  (skyY.y² + skyY.x²) / (skyY² + skyX²)
		//
		// Finally, the horizon must be translated vertically by a small amount; otherwise, flickering might occur:
		//
		//		  skyTransformation = translation(0, -skysVerticalOffset, 0) * skyRotation
		//
		//	To maximize efficiency in this case, the function 'preTranslated()' has been written. With further knowledge on the
		//	translation, it can be inlined to improve efficiency:
		//
		//		  translation =
		//			x * r0x + y * r1x + z * r2x + 0
		//			x * r0y + y * r1y + z * r2y + 0
		//			x * r0z + y * r1z + z * r2z + 0
		//		=	0 * r0x - 128 * r1x + 0 * r2x + 0
		//			0 * r0y - 128 * r1y + 0 * r2y + 0
		//			0 * r0z - 128 * r1z + 0 * r2z + 0
		//		=	skysVerticalOffset * r1x
		//			skysVerticalOffset * r1y
		//			skysVerticalOffset * r1z
		//
		//	where 'rx' is row [x] of the rotation matrix, i.e., 'skyX' for 'r0'.
		auto const yAxisInViewSpace = yAxisOf(worldToView);
		auto const horizonAxisLength = Math::squareRootOf(Math::squared(yAxisInViewSpace.x) + Math::squared(yAxisInViewSpace.y));
		Math::Similarity<float, 3> const skyToView = { {
			{
				yAxisInViewSpace.y / horizonAxisLength,
				-(yAxisInViewSpace.x / horizonAxisLength),
				0.0f
			}, {
				yAxisInViewSpace.x,
				yAxisInViewSpace.y,
				yAxisInViewSpace.z
			}, {
				-yAxisInViewSpace.z * (yAxisInViewSpace.x / horizonAxisLength),
				-yAxisInViewSpace.z * (yAxisInViewSpace.y / horizonAxisLength),
				(Math::squared(yAxisInViewSpace.y) + Math::squared(yAxisInViewSpace.x)) / horizonAxisLength
			},
			skysVerticalOffset * yAxisInViewSpace
		} };

		return skyToView;
	}

	// Converts the time of the given clock to a logical time of day.
	libTFX::ADF::TimeOfDay timeOfDayFromClock(
		UnsignedInt4B const clock
	) {
		assert("invalid clock", (24u * 60u * 60u * 32768u) > clock);

		using namespace libTFX::ADF;
		static TimeOfDay const timeOfDayPerTwoHourInterval[] = {
			TimeOfDay::moonlessNight, //  0:00– 2:00
			TimeOfDay::moonlitNight,  //  2:00– 4:00
			TimeOfDay::moonlitNight,  //  4:00– 6:00
			TimeOfDay::_0600to0800,
			TimeOfDay::_0800to1000,
			TimeOfDay::_1000to1200,
			TimeOfDay::_1200to1400,
			TimeOfDay::_1400to1600,
			TimeOfDay::_1600to1800,
			TimeOfDay::_1800to2000,
			TimeOfDay::_2000to2200,
			TimeOfDay::moonlessNight  // 22:00–24:00
		}; static_assert(12 == sizeof timeOfDayPerTwoHourInterval / sizeof timeOfDayPerTwoHourInterval[0], "forgot a time of day");

		return timeOfDayPerTwoHourInterval[clock / (2u * 60u * 60u * 32768u)];
	}


	EditorInputConfiguration::EditorInputConfiguration() {
		using namespace WinAPI;

		// Discrete editor commands never change. They can be precomputed statically.
		static Windows::RawInput::DiscreteMapping<DiscreteEditorCommand> const discreteList[] = {
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::f1, Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::toggleWireframe },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::f2, Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::takeScreenshot },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::f3, Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::toggleAGP },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::f4, Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::toggleShowTargetNames },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::f5, Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::switchToGame },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::n , Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::toggleNightVision },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::s , Windows::RawInput::FunctionSwitch::shift } } }, DiscreteEditorCommand::nextTimeOfDay },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::s , Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::increaseViewingRange },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::x , Windows::RawInput::FunctionSwitch::none  } } }, DiscreteEditorCommand::decreaseViewingRange }
		};

		static UnsignedInt1B const continuousSourceNumbers[] = {
			1, // horizontalView_relative
			1, // verticalView_relative
			1, // zoom_relative
			2, // glideEW_relative
			2, // glideNS_relative
			1  // glideForward
		};
		static_assert(ContinuousEditorCommandType::_number_ == sizeof continuousSourceNumbers / sizeof *continuousSourceNumbers, "forgot a command?");

		static Windows::RawInput::ContinuousMapping const continuousSourceList[] = {
			// horizontalView_relative
			{ { RawInput::Type::mouse   , { { VirtualKeyCode(0)														   } } },  0.00083f, false },
			// verticalView_relative
			{ { RawInput::Type::mouse   , { { VirtualKeyCode(1)														   } } }, -0.00083f, false },
			// zoom_relative
			{ { RawInput::Type::mouse   , { { VirtualKeyCode(2)														   } } }, 1.0f, false },
			// glideEW_relative: Movement speed is 40 tiles per second, so the entire map can be passed in 10 seconds.
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::numpad4        , Windows::RawInput::FunctionSwitch::none } } }, -40.0f, false },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::numpad6        , Windows::RawInput::FunctionSwitch::none } } },  40.0f, false },
			// glideNS_relative
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::numpad2        , Windows::RawInput::FunctionSwitch::none } } }, -40.0f, false },
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::numpad8        , Windows::RawInput::FunctionSwitch::none } } },  40.0f, false },
			// glideForward
			{ { RawInput::Type::keyboard, { { VirtualKeyCode::leftMouseButton, Windows::RawInput::FunctionSwitch::none } } },  1.0f, false }
		};

		discrete							= range(discreteList);
		numberOfSourcesPerContinuousCommand	= range(continuousSourceNumbers);
		continuousSources					= range(continuousSourceList);
	}


} // namespace TFXplorer
