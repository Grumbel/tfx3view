namespace TFXplorer {


	namespace DiscreteGameCommand { enum Value : UnsignedInt1B {
		player_switchToCockpitView,	// if already in the cockpit, look forward again
		player_maximalThrottle,
		player_toggleToeBrakes,		// for users without pedals
		player_toggleLeftEngine,
		player_toggleRightEngine,
		player_skip,
		toggleNightVision,
		togglePause,
		toggleTimeWarp,
		quit,
		_number
	}; }
	namespace ContinuousGameCommand { enum Value {
		horizontalView_absolute,	// for game pads and head tracking
		verticalView_absolute,		// for game pads and head tracking
		horizontalView_relative,	// for mice
		verticalView_relative,		// for mice
		zoom_relative,
		player_stickX_absolute,
		player_stickY_absolute,
		player_throttle_absolute,
		player_throttle_relative,
		player_yaw_absolute,
		_number
	}; }


	extern UTF16Unit const tfx3SessionWindowsZeroTerminatedClassName[];


	class TFX3Session
		: public Windows::WindowWithContext<
				TFX3Session,
				Windows::WindowConcepts::Activation::TrackAndDispatch,
				Windows::WindowConcepts::Size::DispatchAndTrack,
				Windows::WindowConcepts::CursorMovement::Ignore,
				Windows::WindowConcepts::Scrolling::Ignore,
				Windows::WindowConcepts::MouseKeyInput::Ignore,
				Windows::WindowConcepts::KeyInput::Ignore,
				Windows::WindowConcepts::RawInput::DispatchAndBuffer,
				Windows::WindowConcepts::PowerManagement::DispatchSuspendAndResume,
				Windows::WindowConcepts::Painting::Ignore,
				tfx3SessionWindowsZeroTerminatedClassName
			>
	{
	public:

		explicit TFX3Session(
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
			SignedInt
		);

		void onPowerSuspend();

		void onPowerResume();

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
			exploring,
			ingame,
			ingameQuitting
		};

		void process(
			DiscreteGameCommand::Value
		);
		void processContinuousGameCommands(
			float timeDelta
		);

		void process(
			DiscreteEditorCommand
		);
		void processContinuousEditorCommands(
			float timeDelta
		);

		void advancePhysics(
			float timeStep
		);

		void drawFrame();

		// Draws the sky according to the given world-to-view matrix.
		void drawSky(
			libTFX::ADF::TimeOfDay				timeOfDay,
			Math::Similarity<float, 3> const &	worldToView
		);

		void drawTerrain(
			libTFX::ADF::TimeOfDay				timeOfDay,
			Math::Similarity<float, 3> const &	worldToView,
			float								distanceScale
		);

		// Draws the cockpit according to the given cockput-to-view matrix.
		INLINE_CODE // called just once
		void drawCockpit(
			libTFX::ADF::TimeOfDay				timeOfDay,
			Math::Similarity<float, 3> const &	cockpitToView
		);

		// Draws the helmet-mounted HUD with the information from 'myF22'. The renderer must be in text mode.
		INLINE_CODE // called just once
		void drawHelmetMountedHUD(
			Math::Similarity<float, 3> const & worldToView
		);

		// Draws to the bottom-left:
		//	• the airspace the viewer is currently in;
		//	• whether AGP textures are enabled;
		//	• the tile the viewer is currently above; and
		//	• the current time.
		// Draws to the top:
		//	• the compass.
		INLINE_CODE // called just once
		void drawEditorUserInformation();

		// Draws the current clock time to the bottom-left.
		INLINE_CODE // called just once
		void drawIngameClock();

		// Draws in-game information on airspace violation:
		//	• "you are entering restricted airspace - leave immediately"
		//	• "warning: you are heading out of UN airspace - turn back"
		//	• "out of UN airspace"
		INLINE_CODE // called just once
		void drawIngameAirspaceInformation();

		// Limits the given position to within the terrain (with a certain buffer, so even moving objects will never leave).
		//	This removes "What if we're outside of the terrain?" from the rest of the code.
		libTFX::Point3D const limitedToTerrain(
			libTFX::Point3D
		) const;

		libTFX::FileSystem &				myFiles;
		// A list of all textures and materials used by the scenario, for each time of day.
		libTFX::ADF::ThreeDFiles			my3DFilesPerTimeOfDay;
		// A list of all shapes used by the scenario, usually found at "ss\ssinfo.fn".
		libTFX::ShapeList const				myShapeList;
		// Links to the source code of the supershapes of the Red Sea terrain and its clouds. Required to determine the number
		//	of supershapes to come.
		libTFX::ADF::ASC const				myTerrainASC;
		libTFX::ADF::ASC const				myCloudsASC;
		// Lists of all supershapes used by the terrain and its clouds.
		libTFX::ADF::SupershapeList const	myTerrainSupershapes;
		libTFX::ADF::SupershapeList const	myCloudSupershapes;
		// The tile map of the terrain and its clouds.
		libTFX::ADF::World const			myTerrain;
		libTFX::ADF::World const			myClouds;
		// A list of all targets and their names in the terrain.
		libTFX::ADF::TargetList const		myTargets;
		// Information on political and geographical borders of nations, and also no-fly-zones.
		libTFX::ADF::Borders const			myBorders;
		// Keyboard and mouse mapping in editor mode.
		EditorInputConfiguration const		myEditorInputConfiguration;
		// Maps input from mouse, keyboard, and HIDs to commands while in the game. Actual input processing will read the
		//	mapping data from here.
		// The mappings must be generated according to the HIDs currently attached to the system. Later, this class may be
		//	responsible for saving and loading them.
		struct GameInputConfiguration {
			// Maps all discrete commands.
			RangeWithCapacity<Windows::RawInput::DiscreteMapping<DiscreteGameCommand::Value>, 256>	discrete;
			// Maps all polled commands.
			UnsignedInt1B numberOfSourcesPerContinuousCommand[ContinuousGameCommand::_number];
			RangeWithCapacity<Windows::RawInput::ContinuousMapping, 256> continuousSources;

			explicit GameInputConfiguration(
				Windows::RawInput::HIDStates const & hids
			);

		} const								myGameInputConfiguration;
		// The Direct3D9 rasterizer attached to the window.
		ThreeView::D3D9Rasterizer			myRasterizer;

		State								myState;
		bool								myIsPaused				: 1; // in-game only
		bool								myIsTimeWarping			: 1; // in-game only (TODO: is it? Observers may warp too)
		// Has the system entered power saving state?
		bool								myIsSuspended;
		// Whether the night vision system is enabled. This is only allowed at night time.
		bool								myIsNightVisionEnabled	: 1;
		bool								myShowTargetNames		: 1;
		bool								myIsScreenshotBeingTaken: 1;
		// Several features are disabled if the player reaches the edge of the map — e.g., scrolling in that specific direction
		//	is disabled (so one does not get lost beyond the edge of the map); time warp is disabled (so one does not
		//	accidentially quit a mission).
		// For this behaviour, we do not only need to know *if* the player leaves the scenario, but also *in which direction*.
		bool								myIsLeavingNorth		: 1;
		bool								myIsLeavingEast			: 1;
		bool								myIsLeavingSouth		: 1;
		bool								myIsLeavingWest			: 1;
		// The current time of day and a high-precision counter for the current time of day in 32768th of a second.
		UnsignedInt4B						myClock;
		// The position of the viewer. In in-game mode, this is the position of the plane.
		libTFX::Point3D						myViewersPosition;
		// The rotation of the viewer relative to looking along the Z axis, in radians. In in-game mode, this is the rotation
		//	relative to the cockpit; otherwise, it's the absolute rotation.
		Math::Angle							myViewersRotationX;
		Math::Angle							myViewersRotationY;
		// In editor mode, while gliding forward, the viewer starts slow and gets faster and faster the longer you click. This
		//	requires carrying movement speed from frame to frame.
		float								myViewersSpeed;
		// If the viewer looks at the center of the screen from a distance of one meter, how much is the upper screen corner
		//	elevated? Also known as field of view.
		float								myViewersZoomScale;
		UnsignedInt							myViewingRangeInTiles;
		// See 'findFarthestVisibleTileOffset()'.
		TileOffset const *					myFarthestVisibleTileOffset;
		// Culling, sorting, LOD determination, and rasterization are rather complex tasks involving thousands of lines of code.
		// To improve locality and to reduce complexity, rasterization is performed seperately in a later step. First, all
		//	shapes which actually need to be rendered are gathered in this array, sorted back-to-front.
		// The maximal number of rasterization jobs I ever counted, with extreme field of view and maximal viewing range in the
		//	densest area, was 13,222. Therefore, a limit of 16,384 should be enough for any situation.
		RangeWithCapacity<
			libTFX::ADF::ShapeRasterizeJob,
			16384
		>									myRasterizationJobs;

		struct F22 {
			Math::Vector<float, 3>	velocity; // TODO
			Math::Vector<float, 3>	gForce; // TODO
			Math::Quaternion<float>	rotation; // TODO
			float					lookRight; // TODO
			float					lookUp; // TODO
			float					rollInput; // TODO
			float					pitchInput; // TODO
			float					yawInput; // TODO
			float					airBreakInput; // TODO
			// Throttle stick position:
			//		• 0.5 for idle;
			//		• 1.0 for maximal throttle;
			//		• 1.4 for maximal throttle + afterburner.
			float					throttleStickPosition;
			// How fast the throttle stick is moved by the pilot, in percent per second:
			bool					isLeftEngineOn;
			bool					isRightEngineOn;
			// Thrust of the fans, in percents (0: off; 50: idle; 100: full). Seperate from afterburner because the afterburner
			//	gives instant throttle while fans have spin-up time.
			float					leftTurbineThrottle;
			float					rightTurbineThrottle;
			// Combined thrust of fans and afterburner, in percents (0: off; 50: idle; 100: full; 140: full afterburner).
			float					leftThrottle;
			float					rightThrottle;
		}						myF22;

	};

} // namespace TFXplorer