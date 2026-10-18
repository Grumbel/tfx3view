namespace TFXplorer {


	extern UTF16Unit const tfx2SessionWindowsZeroTerminatedClassName[];


	class TFX2Session
		: public Windows::WindowWithContext<
				TFX2Session,
				Windows::WindowConcepts::Activation::TrackAndDispatch,
				Windows::WindowConcepts::Size::DispatchAndTrack,
				Windows::WindowConcepts::CursorMovement::Ignore,
				Windows::WindowConcepts::Scrolling::Ignore,
				Windows::WindowConcepts::MouseKeyInput::Ignore,
				Windows::WindowConcepts::KeyInput::Ignore,
				Windows::WindowConcepts::RawInput::DispatchAndBuffer,
				Windows::WindowConcepts::PowerManagement::Ignore,
				Windows::WindowConcepts::Painting::Ignore,
				tfx2SessionWindowsZeroTerminatedClassName
			>
	{
	public:

		explicit TFX2Session(
			libTFX::FileSystem &
		);

		void run();

		void correctProposedWindowSize(
			WinAPI::MinMaxInfo & proposedSize
		) const;

		void onActivate();

		void onDeactivate();

		void onMinimize();

		void onRestoreOrResize(
			Windows::WindowDimensions const & oldClientDimensions
		);

		void onMaximize(
			Windows::WindowDimensions const & oldClientDimensions
		);

		void onKeyDown(
			WinAPI::VirtualKeyCode
		);

		void onKeyUp(
			WinAPI::VirtualKeyCode
		);

		void onRawCursorMoved(
			SignedInt xDelta,
			SignedInt yDelta
		);

		void onScrolled(
			SignedInt delta
		);

		void onHIDAxisChange(
			Windows::RawInput::HIDState const *	toHID,
			Windows::RawInput::UsageID			axis
		);

		void onHIDButtonDown(
			Windows::RawInput::HIDState const *	toHID,
			Windows::RawInput::UsageID			button
		);

		void onHIDButtonUp(
			Windows::RawInput::HIDState const *	toHID,
			Windows::RawInput::UsageID			button
		);

	private:

		enum State {
			exploring
		};

		void process(
			DiscreteEditorCommand
		);
		void processContinuousEditorCommands(
			float timeDelta
		);

		// Draws the sky according to the given world-to-view matrix.
		INLINE_CODE // called just once
		void drawSky(
			libTFX::ADF::TimeOfDay				timeOfDay,
			Math::Similarity<float, 3> const &	worldToView
		);

		INLINE_CODE // called just once
		void drawTerrain(
			libTFX::ADF::TimeOfDay				timeOfDay,
			Math::Similarity<float, 3> const &	worldToView,
			float								distanceScale
		);

		// Draws to the bottom-left:
		//	• whether AGP textures are enabled;
		//	• the tile the viewer is currently above; and
		//	• the current time.
		INLINE_CODE // called just once
		void drawEditorUserInformation();

		INLINE_CODE // called just once
		void drawFrame();

		libTFX::FileSystem &					myFiles;
		// A list of all textures and materials used by the scenario, for each time of day.
		libTFX::ADF::ThreeDFiles				my3DFilesPerTimeOfDay;
		// A list of all shapes used by the scenario, usually found at "ssssinfo.fn".
		libTFX::ShapeList const					myShapeList;
// Probably needless for TFX2:
//		libTFX::ADF::ASC const					myTerrainASC;
//		libTFX::ADF::ASC const					myCloudsASC;
		// Lists of all supershapes used by the terrain and its clouds.
		libTFX::EF2000::SupershapeList const	myTerrainSupershapes;
// Don't know how to interpret that:
//		libTFX::EF2000::SupershapeList const	myCloudSupershapes;
		// The tile map of the terrain and its clouds.
		libTFX::EF2000::World const				myTerrain;
// Don't know how to interpret that:
//		libTFX::EF2000::World const				myClouds;
		// A list of all targets and their names in the terrain.
		libTFX::EF2000::TargetList const		myTargets;
		// Keyboard and mouse mapping in editor mode.
		EditorInputConfiguration const			myEditorInputConfiguration;
//		// Information on political and geographical borders of nations, and also no-fly-zones.
//		libTFX::ADF::Borders const				myBorders;
		// The Direct3D9 rasterizer attached to the window.
		ThreeView::D3D9Rasterizer				myRasterizer;

		State					myState;
		// The current time of day and a high-precision counter for the current time of day in 32768th of a second.
		UnsignedInt4B			myClock;
		bool					myShowTargetNames		: 1;
		bool					myIsScreenshotBeingTaken: 1;
		// Several features are disabled if the player reaches the edge of the map — e.g., scrolling in that specific direction
		//	is disabled (so one does not get lost beyond the edge of the map); time warp is disabled (so one does not
		//	accidentially quit a mission).
		// For this behaviour, we do not only need to know *if* the player leaves the scenario, but also *in which direction*.
		bool					myIsLeavingNorth		: 1;
		bool					myIsLeavingEast			: 1;
		bool					myIsLeavingSouth		: 1;
		bool					myIsLeavingWest			: 1;
		// The position of the viewer. In in-game mode, this is the position of the plane.
		libTFX::Point3D			myViewersPosition;
		// The rotation of the viewer relative to looking along the Z axis, in radians. In in-game mode, this is the rotation
		//	relative to the cockpit; otherwise, it's the absolute rotation.
		Math::Angle				myViewersRotationX;
		Math::Angle				myViewersRotationY;
		// In editor mode, while gliding forward, the viewer starts slow and gets faster and faster the longer you click. This
		//	requires carrying movement speed from frame to frame.
		float					myViewersSpeed;
		// If the viewer looks at the center of the screen from a distance of one meter, how much is the upper screen corner
		//	elevated? Also known as field of view.
		float					myViewersZoomScale;
		UnsignedInt				myViewingRangeInTiles;
		// See 'findFarthestVisibleTileOffset()'.
		TileOffset const *		myFarthestVisibleTileOffset;
		// Culling, sorting, LOD determination, and rasterization are rather complex tasks involving thousands of lines of code.
		// To improve locality and to reduce complexity, rasterization is performed seperately in a later step. First, all
		//	shapes which actually need to be rendered are gathered in this array, sorted back-to-front.
		// The maximal number of rasterization jobs I ever counted, with extreme field of view and maximal viewing range in the
		//	densest area, was 13,222. Therefore, a limit of 16,384 should be enough for any situation.
		RangeWithCapacity<
			libTFX::ADF::ShapeRasterizeJob,
			16384
		>						myRasterizationJobs;
	};


} // namespace TFXplorer