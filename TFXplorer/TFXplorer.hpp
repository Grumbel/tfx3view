namespace libTFX {
	namespace ADF {
		struct ShapeParameters;
	}
}

template <
	typename Scalar
> Scalar const speedOfSound(
	Scalar const & temperatureInDegreesCelsius
) {
	return Scalar(331.3) + Scalar(0.606) * temperatureInDegreesCelsius;
}

template <
	typename Scalar
> Scalar const densityOfAir(
	Scalar const & ,//temperatureInDegreesCelsius,
	Scalar const & heightInMeters
) {
	// The scale height of 7994 m is taken from "Display of The Earth Taking into Account Atmospheric Scattering" (Nishita et
	//	al., SIGGRAPH 1993) (http://nis-lab.is.s.u-tokyo.ac.jp/~nis/abs_sig.html#sig93).
	return Math::eRaisedToPower(heightInMeters / Scalar(7994));
}


namespace TFXplorer {


	// These are the helpers used for back-to-front rendering of the terrain:

	// A list of 7213 offsets which form a disc. They are sorted far-to-near. This list is essential for rendering the visible
	//	tiles in back-to-front order.
	extern struct TileOffset {
		SignedInt1B east;
		SignedInt1B north;
	} const tileOffsetsFarToNear[7213];

	// This function finds the offset that is farthest away but still visible with the given viewing range. Then, all visible
	//	tiles are within the offset this function finds and the end of the offset array.
	TileOffset const * findFarthestVisibleTileOffset(
		UnsignedInt viewingRangeInTiles
	);

	// TFX's horizon appears infinitely far away. This is, however, the result of drawing it first and locking it to the viewer.
	// This function computes the according similarity transformation for the horizon shapes. It can be given a vertical offset
	//	because the horizon shapes of TFX2 and TFX3 have their centers at different heights.
	Math::Similarity<float, 3> const computeSkyToViewTransformation(
		Math::Similarity<float, 3> const &	worldToView,
		float								skysVerticalOffset
	);


	// The parameters of all shapes which are drawn by the viewer. Global because they can be set through the DLL interface.
	extern libTFX::ADF::ShapeParameters parameters;

	// Static for the run-time of the program.
	extern double const tickDuration;

	// Converts the time of the given clock to a logical time of day.
	libTFX::ADF::TimeOfDay timeOfDayFromClock(
		UnsignedInt4B
	);


	enum DiscreteEditorCommand : UnsignedInt1B {
		toggleWireframe,
		takeScreenshot,
		toggleAGP,
		toggleShowTargetNames,
		switchToGame,
		toggleNightVision,
		increaseViewingRange,
		decreaseViewingRange,
		nextTimeOfDay,
		_number
	};
	enum ContinuousEditorCommandType {
		horizontalView_relative,
		verticalView_relative,
		zoom_relative,
		glideEW_relative,
		glideNS_relative,
		glideForward,
		_number_
	};


	// Maps input from mouse, keyboard, and HIDs to commands while in editor mode. Actual input processing will read the mapping
	//	data from here.
	// Since editor mode does not use HID input but instead relies on keyboard and mouse entirely, this map can be compiled
	//	statically. This class will merely point to the precompiled tables.
	struct EditorInputConfiguration
		: NonCopyAssignable
	{
		// Maps all discrete commands.
		Range<Windows::RawInput::DiscreteMapping<DiscreteEditorCommand> const> discrete;
		// For each polled command, the number of mapped input sources.
		Range<UnsignedInt1B const>							numberOfSourcesPerContinuousCommand;
		Range<Windows::RawInput::ContinuousMapping const>	continuousSources;

		EditorInputConfiguration();

	};


} // namespace TFXplorer