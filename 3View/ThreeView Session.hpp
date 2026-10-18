namespace ThreeView {


	// Base class for shape sessions and supershape sessions:
	//	• a window
	//	• a renderer
	//	• did.dat
	//	• mouse and keyboard controls for rotation / time of day / etc.
	extern UTF16Unit const sessionWindowsZeroTerminatedClassName[];
	class Session
		: public Windows::WindowWithContext<Session,
			Windows::WindowConcepts::Activation::Track,
			Windows::WindowConcepts::Size::DispatchAndTrack,
			Windows::WindowConcepts::CursorMovement::DispatchDelta,
			Windows::WindowConcepts::Scrolling::DispatchDelta,
			Windows::WindowConcepts::MouseKeyInput::DispatchAsKeyboard,
			Windows::WindowConcepts::KeyInput::DispatchDownRepeatAndUp,
			Windows::WindowConcepts::RawInput::Ignore,
			Windows::WindowConcepts::PowerManagement::Ignore,
			Windows::WindowConcepts::Painting::Ignore,
			sessionWindowsZeroTerminatedClassName
		>
	{
	protected:

		Session();

	public:

		bool processWindowAndUserInput();

		void correctProposedWindowSize(
			WinAPI::MinMaxInfo &
		);

		void onMinimize();

		void onRestoreOrResize(
			Windows::WindowDimensions const & oldClientDimensions
		);

		void onMaximize(
			Windows::WindowDimensions const & oldClientDimensions
		);

		void onCursorMoved(
			SignedInt xDeltaInPixels,
			SignedInt yDeltaInPixels
		);

		void onScrolled(
			SignedInt const delta
		);

		void onKeyDown(
			WinAPI::VirtualKeyCode
		);

		void onKeyUp(
			WinAPI::VirtualKeyCode
		);

		void onKeyRepeat(
			WinAPI::VirtualKeyCode
		);

	protected:

		void beginDraw();

		Math::Similarity<float, 3> const computeWorldToViewMatrix() const;

		void endDraw();

		// 'did.dat', or the according extracted files.
		libTFX::FileSystem				files;
		// The texture set for each time of day.
		libTFX::ADF::ThreeDFiles		threeDFilesPerTimeOfDay;
		// The shape which is to be shown.
		D3D9Rasterizer					myRasterizer;
		libTFX::ADF::TimeOfDay			timeOfDay;
		// Rotation of the viewer in Euler angles.
		float							rotationX;
		float							rotationY;
		float							myViewersZoomScale;
		// The distance of the viewer from the center of the shape, in shape coordinates.
		float							distance;
		// Whether the program runs in debug mode. This will effectively cause a shitload of debug information being flushed to
		//	the output stream and cause significandly worse performance, so it should only be activated for single frames.
		bool							isInDebugMode;
		bool							isNightVisionEnabled;
		// Index of the parameter which is currently chosen by the user.
		SignedInt						currentParameterSelection;
	public:
		// The parameters of all shapes which are drawn by the viewer.
		libTFX::ADF::ShapeParameters	parameters;
	protected:
		// For all 19 shape parameters: If parameter n is actually used in the shape (this can be determined upon
		//	verification), the n'th bit is 1.
		UnsignedInt4B					parameterUsageFlags;
	};


} // namespace ThreeView