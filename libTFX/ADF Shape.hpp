class ASCIIStreamWriter;


namespace libTFX {


	class FileSystem;


	namespace ADF {


		// Parameters for execution of a shape program.
		struct ShapeParameters {
			bool			flag0076DrawTerrain;
			bool			flag007B;
			bool			flag007C;
			bool			flag0087DrawPlanes;
			bool			flag0093DrawDetailedTerrain;
			bool			flag0094;
			bool			isAGPAvailable;
			bool			BUILD_TEXTURES;
			UnsignedInt2B	parameters[19];
		};


		struct ShapeRasterizeJob;


		// .3 files are containers for scripts the engine executes to draw objects, and can be found in the "3\" folder (EF2000,
		//	ADF & TAW).
		// The architecture is rather complicated. Basically, .3 files contain compiled bytecode for a virtual machine which
		//	sends commands to the rasterizer. There is one stream of bytecode for every LOD. The bytecode expects external
		//	parameters, e.g. the viewer's distance, to obtain back-to-front drawing order (because TFX, EF2000, ADF and TAW
		//	don't use depth buffering), to fade details with distance, to enable lights depending on the current time of day,
		//	and much more.
		class Shape {
		public:


			// An error as it may occur while loading a .3 file, e.g. a malformed header or invalid bytecode.
			struct StaticException
				: Exception
			{ };


			// An error as it may occur while processing a shape's bytecode, e.g. an invalid jump in the bytecode.
			struct RuntimeException
				: Exception
			{ };


			// A word of bytecode. Always two bytes large and two-byte aligned.
			typedef UnsignedInt2B Word;


			// Constructor. Loads the given .3 file. Throws an exception if the file is ill-formed.
			explicit Shape(
				Range<Byte const> const &	file,
				ThreeDFiles const &			threeDFilesPerTimeOfDay,
				FileSystem const &			files,
				ASCIIStreamWriter *			toDiagnosticsOrNull
			);

			// Returns the shape's logical diameter. This is not necessary the actual diameter, but some value the artist
			//	defined for the model. It is extensively used in culling, where it serves as radius for the bounding sphere of
			//	the model.
			UnsignedInt logicalRadius() const;

			SignedInt renderingPriority() const;

			// Searches all LODs for references to shape parameters. If a parameter is used, the corresponding bit in the result
			//	is set.
			// 3View uses this function in its user interface to only show parameters which are actually used.
			UnsignedInt4B computeParameterUsage() const;

			// Determines level of detail and gathers all dependencies required in rasterizing the shape. If the shape is
			//	rasterizable (consider it might be culled because of distance), then the job at the given pointer is filled and
			//	the pointer is incremented.
			// The caller must allocate space for the job before calling this function.
			void prepareRasterization(
				ShapeRasterizeJob * &				toJobToBeFilled,
				ShapeParameters const &				parameters,
				SignedInt2B							viewersDistance,
				libTFX::ADF::TimeOfDay				timeOfDay,
				Math::Similarity<float, 3> const &	worldViewMatrix
			) const;

		private:

			// The maximal number of levels of detail in a .3 file. There has to be some upper border to identify malformed
			//	files.
			// This value was determined by examination of TFX3's .3 files. A few EF2000 files seem to use five or six LODs,
			//	but these look like experiments only.
			static Number const maximalNumberOfLODs = 4u;

			// Reads the header, which usually contains LOD distance data, from the word block.
			// The caller must ensure that the file's size is at least 16 bytes.
			INLINE_CODE // called just once
			void readHeader(
				ASCIIStreamWriter *	toDiagnosticsOrNull
			);

			// Reads the type header, which usually contains type information, hard-coded texture data and the offset of the
			//	first LOD, from the word block.
			// The caller must ensure that the file's size is at least 40 bytes.
			INLINE_CODE // called just once
			void readClassHeader(
				ThreeDFiles const &	threeDFilesPerTimeOfDay,
				FileSystem const &	files,
				ASCIIStreamWriter *	toDiagnosticsOrNull
			);

			// All words of the .3 file, converted to the endianness of the host system.
			Range<Word>				myWords;
			// Many shapes files have a hard-coded texture name.
			ThreeDFile::TextureSlot	myTexturePerTimeOfDay[TimeOfDay::_number];
			// Suspected to be the rendering priority to guarantee bottom-to-top order upon rendering.
			SignedInt				myRenderingPriority;
			// The shape's LODs. At least one, at most 'maximalNumberOfLODs'.
			struct LevelOfDetail {
				// The minimal and maximal coordinate on the viewer's local Z axe for this LOD. To avoid accidental clipping,
				//	the first LOD's minimal distance roughly corresponds to the model's diameter.
				SignedInt2B				minimalDistance;
				SignedInt2B				maximalDistance;
				// The maximal number of vertices the model uses simultaneously. Used by the engine to set up buffers in the
				//	rasterizer, but we use static arrays instead. This number might be zero (in TFX3) or negative (in TFX2) for
				//	unknown reasons.
				SignedInt2B				XYZLimit;
				Word *					toBeginning;
				Word *					toEnd;
			};
			RangeWithCapacity<LevelOfDetail, maximalNumberOfLODs> myLODs;
		};


		// All dependencies required in rasterizing a shape.
		struct ShapeRasterizeJob {
			Math::Similarity<float, 3>	objectToView;
			Range<Shape::Word const>	bytecode;
			ShapeParameters				parameters;
			SignedInt2B					viewersDistanceInUnits;
			ThreeDFile::TextureSlot		defaultTexture;
		};

		// Executes the given bytecode with the given parameters and sends the resulting geometries to the given rasterizer for
		//	drawing. This function is responsible for almost every triangle visible on the screen.
		template <
			bool printDebugOutput	// whether debug output is printed — static evaluation with one copy per function
									//	gives almost five percent performance gain
		> void executeBytecode(
			Shape::Word const *					toBytecodesBeginning,
			Shape::Word const *					toBytecodesEnd,
			SignedInt							viewersDistance,
			UnsignedInt							encodedTimeOfDay,
			ShapeParameters const &				parameters,
			Rasterizer &						rasterizer,
			Math::Similarity<float, 3> const &	worldViewMatrix
		);


	} // namespace ADF


} // namespace libTFX


#include "EF2000 Shape.hpp"