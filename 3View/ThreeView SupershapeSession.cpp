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
#include "../libTFX/ShapeList.hpp"
#include "../libTFX/ADF Supershape.hpp"

#include "ThreeView D3D9Rasterizer.hpp"

#include "../framework/output streams.hpp"

#include "../framework/Windows WindowWithContext.hpp"

#include "ThreeView Session.hpp" // base class
#include "ThreeView SupershapeSession.hpp" // this class



namespace libTFX {

	namespace ADF {


		float computeVisibleRadiusInUnitsOf(
			Supershape const & supershape
		);


	} // namespace ADF

} // namespace libTFX


namespace ThreeView {


	SupershapeSession::SupershapeSession(
		Range<Byte const> const & supershapeFile
	)
		: Session()
		// Initialize the file system. Since we're reading an extracted file, assume all other resources extracted, too, and do
		//	not load 'did.dat'.
		, myShapeList(
			reinterpreted<ASCIICharacter const>(files["ss\\ssinfo.fn"]),
			threeDFilesPerTimeOfDay,
			files,
			&out)
		, supershape(supershapeFile, myShapeList)
	{
		parameterUsageFlags = 0;
		for(auto toObject = toBeginningOf(supershape.myObjects); toObject < toEndOf(supershape.myObjects); ++toObject) {
			if(nullptr != toObject->toShapeOrNull) { // skip any shape that could not be loaded
				parameterUsageFlags |= toObject->toShapeOrNull->computeParameterUsage();
			}
		}
		// Select the very first parameter the supershape actually uses.
		while(Number(currentParameterSelection) < capacityOf(parameters.parameters)) {
			if(0u != (parameterUsageFlags & (1u << currentParameterSelection))) {
				break;
			} else {
				++currentParameterSelection;
			}
		}

		// We want to render it, and we require render groups for that.
		supershape.buildRenderGroups();

		// Initialize the viewer to look at the model from 1.5 times its distance. Otherwise, he would spawn inside the shape.
		//	Consider that some models (especially in EF2000) have a zero radius, and in such cases the user couldn't zoom in and
		//	out if its distance was initialized to zero.
		distance = maximumOf(1.0f, 1.5f * computeVisibleRadiusInUnitsOf(supershape));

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

	void SupershapeSession::draw() {

		// Do not draw if the window is minimized or in the background.
		if(false == isActive()) {
			return;
		}

		// If the rasterizer has lost GPU context (e.g. due to a focus change), retry later.
		if(false == myRasterizer.canRasterize()) {
			return;
		}

		beginDraw();

		auto const worldToView = computeWorldToViewMatrix();

		RangeWithCapacity<
			libTFX::ADF::ShapeRasterizeJob,
			libTFX::ADF::Supershape::maximalNumberOfShapes
		> shapeRasterizeJobs;

		supershape.prepareEntireRasterization(
			shapeRasterizeJobs.toEnd,
			timeOfDay,
			parameters,
			worldToView,
			1.0f,
			Math::Vector<float, 3>::zero
		);

		libTFX::ADF::rasterize<false>(
			myRasterizer,
			shapeRasterizeJobs.toBeginning, shapeRasterizeJobs.toEnd,
			threeDFilesPerTimeOfDay,
			timeOfDay
		);

		endDraw();
	}


} // namespace ThreeView
