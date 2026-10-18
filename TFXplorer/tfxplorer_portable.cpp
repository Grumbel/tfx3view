#include "../framework/framework.hpp"
#include "../framework/Math.hpp"
#include "../libTFX/libTFX.hpp"
#include "../libTFX/ADF Rasterizer.hpp"
#include "../libTFX/ADF INI.hpp"
#include "../framework/RangeWithCapacity.hpp"
#include "../libTFX/ADF Shape.hpp"
#include "TFXplorer.hpp"

namespace TFXplorer {

#include "TFXplorer tileOffsetsFarToNear.hpp"

libTFX::ADF::ShapeParameters parameters = {
	true,	// flag0076DrawTerrain
	true,	// flag007B
	true,	// flag007C
	true,	// flag0087DrawPlanes
	true,	// flag0093DrawDetailedTerrain
	true,	// flag0094
	true,	// isAGPAvailable
	false,	// BUILD_TEXTURES
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};

double const tickDuration = 1.0 / 1000.0;

TileOffset const * findFarthestVisibleTileOffset(UnsignedInt const viewingRangeInTiles) {
	auto result = toBeginningOf(tileOffsetsFarToNear);
	auto const squaredViewingRange = Math::squared(viewingRangeInTiles);
	while (UnsignedInt(Math::squared(result->east) + Math::squared(result->north)) > squaredViewingRange) {
		++result;
	}
	return result;
}

Math::Similarity<float, 3> const computeSkyToViewTransformation(
	Math::Similarity<float, 3> const & worldToView,
	float skysVerticalOffset
) {
	auto const yAxisInViewSpace = yAxisOf(worldToView);
	auto const horizonAxisLength = Math::squareRootOf(
		Math::squared(yAxisInViewSpace.x) + Math::squared(yAxisInViewSpace.y));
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

libTFX::ADF::TimeOfDay timeOfDayFromClock(UnsignedInt4B const clock) {
	using namespace libTFX::ADF;
	static TimeOfDay const timeOfDayPerTwoHourInterval[] = {
		TimeOfDay::moonlessNight,
		TimeOfDay::moonlitNight,
		TimeOfDay::moonlitNight,
		TimeOfDay::_0600to0800,
		TimeOfDay::_0800to1000,
		TimeOfDay::_1000to1200,
		TimeOfDay::_1200to1400,
		TimeOfDay::_1400to1600,
		TimeOfDay::_1600to1800,
		TimeOfDay::_1800to2000,
		TimeOfDay::_2000to2200,
		TimeOfDay::moonlessNight
	};
	return timeOfDayPerTwoHourInterval[clock / (2u * 60u * 60u * 32768u)];
}

} // namespace TFXplorer
