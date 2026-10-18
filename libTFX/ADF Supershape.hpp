namespace libTFX {


	class ShapeList;


	namespace ADF {


		struct ShapeParameters;
		class Shape;

		class ThreeDFile;

		struct Rasterizer;


		// Data structures, functions and classes as used in .ssd files.
		class Supershape {
		public:

			static Number const maximalNumberOfFiles = 1024u; // 999 in original TFX3
			static Number const maximalNumberOfPositions = 64u;
			static Number const maximalNumberOfShapes = 49u; // TFX3's 'brdm2'
			static Number const maximalNumberOfActions = 173u; // TFX3's 'f22'
			static Number const maximalNumberOfCollisionTriangles = 256u;


			struct Block1 {
				UnsignedInt1B sizeOfLocalVariables;
				UnsignedInt1B numberOfShapes;
				UnsignedInt2B unknown0;
				UnsignedInt1B unknown1;
				UnsignedInt1B tfxVersion;
				UnsignedInt2B unknownAlwaysFFFF;
				UnsignedInt1B numberOfActions;
				UnsignedInt1B numberOfPositions;
			};

			// Only present in TFX3.
			struct Block2 {
				UnsignedInt2B unknown[50];
			};

			// A list of these makes up block 3.
			struct Position {
				SignedInt2B x;
				SignedInt2B y;
				SignedInt2B z;
			};

			// A list of these, terminated by a 007A value, makes up block 4.
			struct Pointer {
				UnsignedInt2B offset;
			};

			// A list of these, terminated by an FFFF value, makes up block 5.
			struct ShapeIndex {
				UnsignedInt2B indexInShapeList;
			};

			struct SimpleTransformation {
				UnsignedInt2B block5Index;
				UnsignedInt2B indexInShapeList;
			};

			struct ComplexTransformation {
				UnsignedInt2B	block5Index;
				UnsignedInt2B	indexInShapeList;
				SignedInt2B		scale;
				UnsignedInt2B	pitch;
				UnsignedInt2B	yaw;
				UnsignedInt2B	roll;
			};

			struct Shape {
				//FileIdentifier	name;
				UnsignedInt2B	indexInShapeList;
				SignedInt2B		scale;
				UnsignedInt2B	pitch;
				UnsignedInt2B	yaw;
				UnsignedInt2B	roll;
			};

			struct Object {
				ADF::Shape *				toShapeOrNull;
				UnsignedInt2B				indexInShapeList;
				Position					xyz;
				SignedInt2B					scale;
				UnsignedInt2B				pitch;
				UnsignedInt2B				yaw;
				UnsignedInt2B				roll;
				Math::Similarity<float, 3>	shapeToWorld;
				Math::Sphere<float, 3>		boundingSphere;
			};

			struct RenderObject {
				ADF::Shape *				toShape;
				Math::Similarity<float, 3>	shapeToWorld;
				Math::Sphere<float, 3>		boundingSphere;
			};

			// The property table at the end of the file, in what could be called block 7.
			struct PropertyPointer {
				UnsignedInt2B	ID; // TODO: in ssinfo.lab?
				UnsignedInt2B	fileOffsetInBytes;
			};

			// An entry in the 'COLLISION_TRIANGLES' property.
			struct RawCollisionTriangle {
				Math::Point<SignedInt2B, 3>		vertices[3];
				SignedInt2B						xMinimum;
				SignedInt2B						xMaximum;
				SignedInt2B						zMinimum;
				SignedInt2B						zMaximum;
				SignedInt2B						yMinimum;
				SignedInt2B						yMaximum;
				Math::Vector<SignedInt2B, 2>	verticesOnTexture[3];
				Math::Vector<SignedInt2B, 3>	normal; // normalized to 32767
				SignedInt2B						planesDistanceFromOrigin;
				UnsignedInt2B					unknown[6];
				UnsignedInt2B					zero[2];
				UnsignedInt2B					unknownAgain[3];
				UnsignedInt2B					zeroTerminator;
			};
			static_assert(74 == sizeof(RawCollisionTriangle), "collision triangle size mismatch");

			// A triangle which has been converted for use with the engine.
			struct CollisionTriangle {
				Math::Point<SignedInt2B, 3>		vertexA;
				Math::Vector<SignedInt2B, 3>	aToB;
				Math::Vector<SignedInt2B, 3>	aToC;
				Math::Vector<SignedInt2B, 3>	normal; // normalized to 32767
			};

			struct BoundingBox {
				SignedInt2B					xMinimum;
				SignedInt2B					xMaximum;
				SignedInt2B					zMinimum;
				SignedInt2B					zMaximum;
				SignedInt2B					yMinimum;
				SignedInt2B					yMaximum;
			};

			Block1						myBlock1;
			Block2						myBlock2;
			Position					myBlock3[maximalNumberOfPositions];
			Pointer						myBlock4[maximalNumberOfActions];
			ShapeIndex					myBlock5[maximalNumberOfShapes];
			Shape						myBlock6[maximalNumberOfShapes];

			BoundingSphere3D			myObjectBoundingSpheres[maximalNumberOfShapes];
			RangeWithCapacity<Object, maximalNumberOfShapes> myObjects;

			// Rendering information on all objects, sorted by rendering priority (highest first).
			RenderObject				myRenderObjectBuffer[maximalNumberOfShapes];
			// All objects with equal rendering priority grouped together; groups sorted by rendering priority (highest first).
			RangeWithCapacity<Range<RenderObject const>, maximalNumberOfShapes> myRenderGroupBuffer;

			struct CollisionTriangles {
				RangeWithCapacity<BoundingBox, maximalNumberOfCollisionTriangles> boundingBoxes;
				CollisionTriangle			triangles[maximalNumberOfCollisionTriangles];
			}							myCollisionTriangles;

			Supershape(
				Range<Byte const> const &	itsFile,
				ShapeList const &			SSInfo
			);

			TFXVersion tfxVersion() const;

			INLINE_CODE // called just once
			void loadBlock1(
				Range<Byte const> & remainingBytes
			);

			INLINE_CODE // called just once
			void loadBlock2(
				Range<Byte const> & remainingBytes
			);

			INLINE_CODE // called just once
			void loadBlock3(
				Range<Byte const> & remainingBytes
			);

			INLINE_CODE // called just once
			void loadBlock4(
				Range<Byte const> & remainingBytes
			);

			INLINE_CODE // called just once
			void loadBlock5(
				Range<Byte const> & remainingBytes
			);

			INLINE_CODE // called just once
			void loadBlock6(
				Range<Byte const> & remainingBytes
			);

			INLINE_CODE // called just once
			void loadBlock7(
				Byte const *		toFilesBeginning,
				Range<Byte const> &	remainingBytes
			);

			INLINE_CODE // called just once
			void loadCollisionTriangles(
				Range<Byte const> remainingBytes
			);

			INLINE_CODE // called just once
			void loadBlock4Pointer1(
				Range<Byte const> block
			);

			// The given pointer is filled and incremented with the dependencies in rasterizing each visible shape in the
			//	supershape, with the correct level of detail in correct rendering order.
			// The caller must allocate space for 'maximalNumberOfShapes' shape rasterize jobs before calling this function.
			//	Consider that some or all shapes may be ignored because of distance.
			// If you suspect the supershape not to be entirely on-screen, use 'preparePartlyCulledRasterization()' instead.
			void prepareEntireRasterization(
				struct ShapeRasterizeJob * &		toJobsToBeFilled,
				TimeOfDay							timeOfDay,
				ShapeParameters const &				parameters,
				Math::Similarity<float, 3> const &	superObjectToView,
				float								distanceScale,
				Math::Vector<float, 3> const &		offset
			) const;

			// The given pointer is filled and incremented with the dependencies in rasterizing each visible shape in the
			//	supershape, with the correct level of detail in correct rendering order.
			// The caller must allocate space for 'maximalNumberOfShapes' shape rasterize jobs before calling this function.
			//	Consider that some or all shapes may be ignored because of distance.
			// If you suspect the supershape to be entirely on-screen, use 'prepareEntireRasterization()' instead.
			void preparePartlyCulledRasterization(
				struct ShapeRasterizeJob * &		toJobsToBeFilled,
				TimeOfDay							timeOfDay,
				ShapeParameters const &				parameters,
				Math::Similarity<float, 3> const &	superObjectToView,
				float								distanceScale,
				Math::Vector<float, 3> const &		offset,
				Math::Frustum3D<float> const &		frustum
			) const;

			Range<RenderObject const> const * toBeginningOfRenderGroups() const;
			Range<RenderObject const> const * toEndOfRenderGroups() const;

			static
			Supershape * tryToLoadFile(
				ShapeList const &					SSInfo,
				Range<ASCIICharacter const> const &	itsName,
				FileSystem const &					files
			);

			// Sorts this supershape's objects into render groups according to their priority.
			void buildRenderGroups();

		}; // class Supershape


	} // namespace ADF


} // namespace libTFX