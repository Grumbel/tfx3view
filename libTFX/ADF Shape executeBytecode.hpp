// Visual C++ intrinsic functions. On Clang and GCC, the '__builtin_' counterparts are used, so no declaration is required.
#if defined COMPILED_BY_VISUAL_CPP

	// Copied from <intrin.h>:
	extern "C" UnsignedInt8B __rdtsc();

#endif


namespace libTFX {


	namespace ADF {


		// Local helpers.
		namespace {


			// Returns the element of the given array at the given offset, in bytes.
			// Used to save multiplications in high-performance code using arrays.
			template <
				typename	Element,
				Number		length
			> Element & atByteOffset(
				Element			(&array)[length],
				Size const		offset
			) {
				static_assert(TypeTraits<Element>::isPOD, "only POD can be addressed byte-wise!");
				assert("invalid array byte index", 0 == (offset % sizeof(Element)));
				assert("array byte index out-of-range", offset <= sizeof(Element) * (length - 1u));
				return *reinterpret_cast<Element *>(reinterpret_cast<Byte *>(array) + offset);
			}


			typedef Shape::Word Word;


			// A routine of a shape. An array of routines makes up the call stack.
			struct Routine {
				// Transformation of an integer coordinate to the rotated, translated, scaled and billboarded position in view
				//	space.
				Math::Similarity<float, 3>	rawToView;
				// The address of the first instruction after the calling instruction.
				Byte const *				returnAddress;
			};


			// Prints the given word to the standard output stream.
			void print(
				Word const word
			) {
				// Print the opcode hexadecimally.
				ASCIICharacter text[5] = {
					("0123456789ABCDEF"[(word >> 12u) & 0x0F]),
					("0123456789ABCDEF"[(word >>  8u) & 0x0F]),
					("0123456789ABCDEF"[(word >>  4u) & 0x0F]),
					("0123456789ABCDEF"[(word >>  0u) & 0x0F]),
					' '
				};
				out.append(range(text));
			}

			// Determines whether the triangle of the given three points is visible to the viewer with backface culling enabled.
			// 45 % of all triangles TFX3 draws are invisible. This test can be used to omit them quickly instead of sending
			//	them to the rendering pipeline anyway, thereby saving data transfer costs, batching overhead and API calls.
			INLINE_CODE // performance-critical
			bool isVisible(
				Math::Point<float, 3u> const & a,
				Math::Point<float, 3u> const & b,
				Math::Point<float, 3u> const & c
			) {
				// Perform a visibility test with the triangle:
				//	— Compute the triangle's normal. This is done via a cross product of its edges.
				//	— Perform a dot product of the normal with the viewing direction. Since the coordinates are given in viewer
				//		space, the viewer can always be found at 0, 0, 0 and the viewing direction is the negated position of an
				//		arbitrary point on the triangle, e.g. a vertex.
				//	— If the dot product has a negative result, then the triangle faces the viewer and is therefore visible.
				//		Else, the triangle is invisible.
				// Consider:
				//	— To avoid the cost of negating the position of a vertex, the sign of the dot product is flipped and the
				//		position is used directly.
				//	— No need to normalize normals: All we want to know is whether the dot product is positive or
				//		negative. The length of the vectors does not matter.
				//
				//		return 0.0f >= dotProductOf(crossProductOf(a - b, c - b), vectorFrom(b));
				//
				// This formula equals the triple product, which gives the signed volume of the parallelepiped defined by the
				//	three vectors given (see http://en.wikipedia.org/wiki/Triple_product):
				//
				//		return 0.0f >= tripleProductOf(a - b, c - b, b);
				//
				// The triple product, again, equals the determinant of a 3×3 matrix built up by the three vectors:
				//
				//										(a - b).x  (a - b).y  (a - b).z
				//		tripleProductOf(a, c, b) = det(	(c - b).x  (c - b).y  (c - b).z )
				//										   b.x		  b.y		 b.z
				//
				// According to http://en.wikipedia.org/wiki/Determinant#3-by-3_matrices, the determinant can be found using
				//
				//		a.x * b.y * c.z + a.y * b.z * c.x + a.z * b.x * c.y - a.z * b.y * c.x - a.y * b.x * c.z - a.x * b.z * c.y
				//
				// Reordering the subtractions for higher numerical precision and less data dependency gives:
				//
				//		(a.y * b.z * c.x - a.y * b.x * c.z) + (a.x * b.y * c.z - a.z * b.y * c.x) + (a.z * b.x * c.y - a.x * b.z * c.y)
				//
				// The common factors can be further simplified to:
				// return
				// Even faster; more accurate than the determinant, but not as accurate as with substractions
				//
				//		return 0.0f >= dotProductOf(crossProductOf(vectorFrom(a), vectorFrom(c)), vectorFrom(b)); 0.0f < (b.z * c.x - b.x * c.z) * a.y + (a.x * c.z - a.z * c.x) * b.y + (a.z * b.x - a.x * b.z) * c.y;
				//

				// FULL STOP: Accuracy problems, some tiny triangles will disappear completely. Use the classic approach instead.
				//
				//		return 0.0f >= dotProductOf(crossProductOf(a - b, c - b), vectorFrom(b));
				//
				//	equals:
				//
				//		return 0.0f >= (a.x - b.x) * (c.y - b.y) * c.z
				//					 + (a.y - b.y) * (c.z - b.z) * c.x
				//					 + (a.z - b.z) * (c.x - b.x) * c.y
				//					 - (a.z - b.z) * (c.y - b.y) * c.x
				//					 - (a.y - b.y) * (c.x - b.x) * c.z
				//					 - (a.x - b.x) * (c.z - b.z) * c.y;
				//
				// simplifies to:
				return 0.0f >= ((a.x - b.x) * (c.y - b.y) - (a.y - b.y) * (c.x - b.x)) * c.z
							 + ((a.y - b.y) * (c.z - b.z) - (a.z - b.z) * (c.y - b.y)) * c.x
							 + ((a.z - b.z) * (c.x - b.x) - (a.x - b.x) * (c.z - b.z)) * c.y;
			}

			// Pushes a routine onto the given call stack.
			INLINE_CODE // performance-critical
			void beginRoutine(
				Byte const * const					returnAddress,
				Routine const						(&callStack)[maximalStackSize],
				Routine * &							toCurrentRoutine,
				Math::Similarity<float, 3> const	rawToView
			) {
				if(toCurrentRoutine < callStack + maximalStackSize - 1u) {

					++toCurrentRoutine;
					toCurrentRoutine->rawToView = rawToView;
					toCurrentRoutine->returnAddress = returnAddress;

				} else {
					throw ErrorType::stackOverrun;
				}
			}

			// Pushes a routine onto the stack. The transformation is copied from the previous entry.
			// Must not be called if the call stack is empty.
			INLINE_CODE // performance-critical
			void beginRoutine(
				Byte const * const	returnAddress,
				Routine const		(&callStack)[maximalStackSize],
				Routine * &			toCurrentRoutine
			) {
				return beginRoutine(
					returnAddress,
					callStack,
					toCurrentRoutine,
					toCurrentRoutine->rawToView
				);
			}

			// Interprets the context's next words as an operand of the given type and moves the instruction pointer behind
			//	them. Will throw an exception if there is insufficient bytecode.
			template <
				Opcode opcode
			> Operand<opcode>
			INLINE_CODE // performance-critical
			fetchOperand(
				Byte const * & instructionPointer
			) {
				// We want to return a pointer the words the instruction pointer points to, casted to an operand.
				auto const toResult = reinterpret_cast<Operand<opcode> const *>(instructionPointer);

				instructionPointer += sizeof(Operand<opcode>);

				return *toResult;
			}

		} // namespace


		// Executes the given bytecode with the given parameters and sends the resulting geometries to the given rasterizer for
		//	drawing. This function is responsible for almost every triangle visible on the screen.
		template <
			bool printDebugOutput	// whether debug output is printed — static evaluation with one copy per function gives
										//	almost five percent performance gain
		> void executeBytecode(
			Shape::Word const * const			toBytecodesBeginning,
			Shape::Word const * const			toBytecodesEnd,
			SignedInt const						viewersDistance,
			UnsignedInt const					encodedTimeOfDay,
			ShapeParameters const &				parameters,
			Rasterizer &						rasterizer,
			Math::Similarity<float, 3> const &	worldViewMatrix
		) {
			// There must be at least one instruction to execute; otherwise, we cannot even return.
			assert("no bytecode to execute", toBytecodesEnd > toBytecodesBeginning);

			// An array of all object-space 3D positions written by the program. These positions include spawn points, rotation
			//	origins and other data which is not actually visible on the screen, but used for intermediate data.
			Math::Point<SignedInt2B, 3>	rawXYZs[maximalNumberOfXYZ];
			// A pointer to the last raw object space position written by the program. Required to resolve delta compression.
			auto						toLastRawXYZ = rawXYZs;

			// Value of the parameter which is currently selected by 0048. Initialized to the first parameter.
			auto						currentParameter = parameters.parameters[0];

			// Index of the texture which was selected by the last 002E or 0047 ("fetch polygon UV") instruction and is used
			//	with the next primitive. Zero to address the hard-coded texture, nonzero to address a texture in the
			//	[globaltextures] section of the d3dinit file.
			UnsignedInt					currentTexturesIndex = 0u;
			// A color to modulate the current texture with. Used only by the 0088 ("draw textured polygon") instruction with
			//	true color texture maps when AGP is enabled; set by the 0098, 00A7 and 00A8 instructions.
			RAW::BGRC					currentTextureColor = { 255u, 255u, 255u, 255u };
			// Texture positions which were written by the last 002E or 0047 ("fetch polygon UV") instruction and are used to
			//	texture the next primitive. The largest possible case is a textured polygon with the maximal number of vertices.
			Rasterizer::UV				UVs[maximalNumberOfVerticesPerPolygon];
			// Color palette indices which were written by the last 0001, 0002, 0003, 0004, 0038, 0039, 004C, 004E or 009F
			//	("draw flat-shaded / Gouraud-shaded point / line / triangle / quad / polygon") instruction and are used to color
			//	the next primitive.
			// Since every fetch instruction writes to index 0, the highest possible number of simultaneous color indices equals
			//	the maximal number of colors in a Gouraud-shaded polygon.
			UnsignedInt1B				colorPaletteIndexBuffer[maximalNumberOfVerticesPerPolygon];
			// The outcome of the last 009F ("fetch material-shaded quad") instruction, which will be used by the next 009D /
			//	/ 009E ("draw material-shaded triangle / quad") instruction.
			auto						currentMaterialMode = materialMode::flatShaded;

			// A list of *transformed* view space positions written by the program. This is an equivalent of the raw XYZ buffer
			//	with positions which are actually used for drawing (and for external interaction, e.g. as spawn points). A
			//	transformed position is computed from a raw position by multiplying with all transformations on the call stack.
			Math::Point<float, 3>		transformedXYZs[maximalNumberOfXYZ];

			// Scale factors for vertex transformation. Initialized to 1 and overwritten by 0030 instructions.
			auto						scaleFactor = 1.0f;

			// Type of the instruction which is currently being processed.
			Opcode						currentOpcode;

			auto						instructionPointer = reinterpret_cast<Byte const *>(toBytecodesBeginning);

			// The call stack — one instruction pointer and one transformation matrix per active routine.
			Routine						callStack[maximalStackSize];
			// Initialize the call stack to execute the first instruction without any transformation.
			callStack[0].returnAddress		= nullptr;
			callStack[0].rawToView			= worldViewMatrix;
			auto						toCurrentRoutine = callStack;

			// For performance, raw error types are thrown as exceptions. If an exception actually occurs, they are converted to
			//	a proper run-time exception at the end of this function.
			try {
				// Our aim is to run the bytecode until it returns to the caller, i.e. its call stack is empty. This can be
				//	reached only just after a "0000 return" instruction has been executed; therefore, the loop condition is
				//	moved to the handling of this opcode.
				processOpcode:

					// If the verification pass worked correctly, there should have been no invalid jumps.
					assert("instruction pointer out-of-range", isWithin(reinterpret_cast<Byte const *>(toBytecodesBeginning), instructionPointer, reinterpret_cast<Byte const *>(toBytecodesEnd)));

					if(printDebugOutput) {
						// Indentation.
						static ASCIICharacter const spaces[] = "                                                       ";
						static_assert(maximalStackSize == sizeof spaces, "forgot to adjust spaces");
						out.append(range(spaces, toCurrentRoutine - toBeginningOf(callStack)));

						print(*reinterpret_cast<Word const *>(instructionPointer));
					}

					// Read the next opcode. The bytecode patching will already have replaced numerical values (e.g. 0x0030)
					//	with logical values (e.g. the position of 'define unit length' in ).
					currentOpcode = Opcode(*reinterpret_cast<Word const *>(instructionPointer));
					instructionPointer += sizeof(Word);

					switch(currentOpcode) {

						// FFFF
						// Abort execution.
						case Opcode::abort: {
							goto finished; // break execution immediately; TFX3 does it that way, too
						}

						// 0000
						// Return to caller by popping the current routine from the call stack.
						case Opcode::_0000Return: {
							if(printDebugOutput) {
								out << "return\n";
							}

							// Return to caller by resuming execution at the point where the caller left. If no return address
							//	is given, this must be the main function and rendering is complete (this is the outer loop's
							//	condition).
							if(nullptr != toCurrentRoutine->returnAddress) {
								instructionPointer = toCurrentRoutine->returnAddress;
								--toCurrentRoutine;
							} else {
								if(printDebugOutput) {
									out << "\nCOMPLETE\n\n";
								}
								goto finished;
							}

						} break;

						// 0001 <color> <position0> <position1>
						// Draw a flat-shaded line of the color at palette index <color> between the <position0>'th and
						//	<position1>'th (transformed) position.
						case Opcode::_0001DrawFlatShadedLine: {
							auto const & operand = fetchOperand<Opcode::_0001DrawFlatShadedLine>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded line with color " << operand.colorPaletteIndex << ": "
									<< operand.positionIndices[0] << '-' << operand.positionIndices[1] << '\n';
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							rasterizer.rasterizeFlatShadedLineSegment(
								atByteOffset(transformedXYZs, operand.positionIndices[0]),
								atByteOffset(transformedXYZs, operand.positionIndices[1]),
								UnsignedInt1B(operand.colorPaletteIndex)
							);

							colorPaletteIndexBuffer[0] = UnsignedInt1B(operand.colorPaletteIndex);

						} break;

						// 005A <color> <position0> <position1> <position2>
						// Not used in TFX3. Used in EF2000's 'disc' and 'disk2'.
						case Opcode::_005A:
						// 0002 <color> <position0> <position1> <position2>
						// Draw a flat-shaded triangle with the color at palette index <color>. The indices of its vertices'
						//	(transformed) positions are given in clockwise order by <position0>, <position1> and <position2>.
						case Opcode::_0002DrawFlatShadedTriangle: {
							auto const & operand = fetchOperand<Opcode::_0002DrawFlatShadedTriangle>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded triangle with color " << operand.colorPaletteIndex << ": "
									<< operand.positionIndices[0] << '-' << operand.positionIndices[1] << '-'
									<< operand.positionIndices[2] << '\n';
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							// Draw the triangle only if it faces the viewer. (20–30 % of triangles do not face the viewer, and
							//	the rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								rasterizer.rasterizeFlatShadedTriangle(a, b, c, UnsignedInt1B(operand.colorPaletteIndex));
							}

							colorPaletteIndexBuffer[0] = UnsignedInt1B(operand.colorPaletteIndex);

						} break;

						// 0003 <color> <position0> <position1> <position2> <position3>
						// Draw a flat-shaded quad with the color at palette index <color>. The indices of its vertices'
						//	(transformed) positions are given in clockwise order.
						case Opcode::_0003DrawFlatShadedQuad: {
							auto const & operand = fetchOperand<Opcode::_0003DrawFlatShadedQuad>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded quad with color " << operand.colorPaletteIndex << ": "
									<< operand.positionIndices[0] << '-' << operand.positionIndices[1] << '-'
									<< operand.positionIndices[2] << '\n';
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							// Draw the quad as two triangles, if it faces the viewer. (20–30 % of quads do not face the viewer,
							//	and the renderer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								rasterizer.rasterizeFlatShadedQuad(
									a, b, c, atByteOffset(transformedXYZs, operand.positionIndices[3]),
									UnsignedInt1B(operand.colorPaletteIndex)
								);
							}

							colorPaletteIndexBuffer[0] = UnsignedInt1B(operand.colorPaletteIndex);

						} break;

						// 0004 <color> <vertices> <position>[<vertices>]
						// Draw a flat-shaded <vertices>-sided polygon with the color at palette index <color>. It consists of
						//	at least three vertices; its (transformed) position's indices are given in clockwise order.
						case Opcode::_0004DrawFlatShadedPolygon: {
							auto const & operand = fetchOperand<Opcode::_0004DrawFlatShadedPolygon>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded polygon: ";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);
							assert("invalid number of vertices in polygon", isWithin<Number>(3, operand.numberOfVertices, maximalNumberOfVerticesPerPolygon));

							auto const toPositionIndices = reinterpret_cast<Word const *>(instructionPointer);

							// Print all XYZ indices.
							if(printDebugOutput) {
								for(auto currentIndexsIndex = 0u;
									currentIndexsIndex < operand.numberOfVertices;
									++currentIndexsIndex
								) {
									auto const positionIndex(toPositionIndices[currentIndexsIndex]);
									assert("invalid point index", positionIndex < maximalNumberOfXYZ);

									if(0u < currentIndexsIndex)
										out << '-';
									out << positionIndex;
								} // for each vertex
								out << '\n';
							}

							// Any polygon has three or more vertices. Use them to test whether the polygon faces the viewer
							//	(20–30 % of polygons don't, so the renderer setup can be saved in this case).
							auto const & a = atByteOffset(transformedXYZs, toPositionIndices[0u]);
							auto const & b = atByteOffset(transformedXYZs, toPositionIndices[1u]);
							auto const & c = atByteOffset(transformedXYZs, toPositionIndices[2u]);
							if(isVisible(a, b, c)) {

								// Triangulate the polygon to a triangle fan. See http://en.wikipedia.org/wiki/Triangle_fan.
								auto currentTrianglesIndex = operand.numberOfVertices - 3u;
								do {
									rasterizer.rasterizeFlatShadedTriangle(
										// 0-1-2; 0-2-3; 0-3-4; …
										atByteOffset(transformedXYZs, toPositionIndices[0u                        ]),
										atByteOffset(transformedXYZs, toPositionIndices[1u + currentTrianglesIndex]),
										atByteOffset(transformedXYZs, toPositionIndices[2u + currentTrianglesIndex]),
										UnsignedInt1B(operand.colorPaletteIndex)
									);
								} while(0 != currentTrianglesIndex--);

							}

							colorPaletteIndexBuffer[0] = UnsignedInt1B(operand.colorPaletteIndex);

							instructionPointer += operand.numberOfVertices * sizeof(Word);
						} break;

						// 0007 <offset>
						// Jump to the instruction at <offset> - 2 B relative to this instruction's end.
						case Opcode::_0007Jump: {
							auto const & operand = fetchOperand<Opcode::_0007Jump>(instructionPointer);
							if(printDebugOutput) {
								out << "jump to " << operand.jumpOffsetInBytes << " B\n";
							}

							instructionPointer += operand.jumpOffsetInBytes; // verified

						} break;

						// 0008 <offset>
						// Call the routine at <offset> - 2 B relative to this instruction's end.
						case Opcode::_0008Call: {
							auto const & operand = fetchOperand<Opcode::_0008Call>(instructionPointer);
							if(printDebugOutput) {
								out << "call " << operand.jumpOffsetInBytes << " B\n";
							}

							// Push the new routine with the current transformation onto the stack.
							beginRoutine(instructionPointer, callStack, toCurrentRoutine);
							instructionPointer += operand.jumpOffsetInBytes;

						} break;

						// 0015 <position0> <position1> <position2> <offset>
						// If the triangle of the (transformed) vertices at the given positions (clockwise) faces the viewer,
						//	jump <offset> - 2 bytes relative to the end of the instruction.
						// TFX must strictly obtain a back-to-front draw order because there is no Z buffering; that's what
						//	these jumps are for.
						case Opcode::_0015JumpIfTriangleIsVisible: {
							auto const & operand = fetchOperand<Opcode::_0015JumpIfTriangleIsVisible>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes << " B if triangle " << operand.positionIndices[0]
									<< '-' << operand.positionIndices[1] << '-' << operand.positionIndices[2] << " is visible ";
							}

							if(isVisible(
								atByteOffset(transformedXYZs, operand.positionIndices[0]),
								atByteOffset(transformedXYZs, operand.positionIndices[1]),
								atByteOffset(transformedXYZs, operand.positionIndices[2])
							)) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								instructionPointer += operand.jumpOffsetInBytes; // verified

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 001A <opacity> <color> <position0> <position1> <position2>
						// Draw a flat-shaded, transparent triangle with the color at palette index <color>. If <opacity> equals
						//	0000, the trianle is semi-transparent. If <opacity> equals 000E, it is fully transparent. The
						//	indices of its vertices' (transformed) positions are given in clockwise order by <position0>,
						//	<position1> and <position2>.
						// Used to cover textured terrain with dust. Other values than 0000 and 000E could not yet be tested
						//	because we have no untouched Glide / Direct3D mode available and the software mode doesn't support
						//	transparency.
						case Opcode::_001ADrawTransparentTriangle: {
							auto const & operand = fetchOperand<Opcode::_001ADrawTransparentTriangle>(instructionPointer);
							if(printDebugOutput) {
								out << "draw semi-transparent triangle: " << operand.positionIndices[0] << '-'
									<< operand.positionIndices[1] << '-' << operand.positionIndices[2] << '\n';
							}
							// this happens too often in EF2000
							// assert((0x0000 == operand.opacity) || (0x000E == operand.opacity));
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							// Draw the triangle if it faces the viewer. (20–30 % of triangles do not face the viewer, and
							//	rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {

								if(0x0000 == operand.opacity) {

									rasterizer.rasterizeSemiTransparentFlatShadedTriangle(
										a, b, c, UnsignedInt1B(operand.colorPaletteIndex)
									);

								} else {

									// no visible effect in the game with software rendering or glide

								}

							}

						} break;

						// 001B <opacity> <color> <position0> <position1> <position2> <position3>
						// Draw a flat-shaded, transparent quad with the color at palette index <color>. If <opacity> equals
						//	0000, the quad is semi-transparent. If <opacity> equals 000E, it is fully transparent. The indices
						//	of its vertices' (transformed) positions are given in clockwise order by <position0>, <position1>,
						//	<position2> and <position3>.
						// 001B is used to cover textured terrain with dust; 003E is used in 'dust' only. Other values than
						//	0000 and 000E could not yet be tested because we have no untouched glide / Direct3D mode available
						//	and the software mode doesn't support transparency.
						case Opcode::_001BDrawTransparentQuad: {
							auto const & operand = fetchOperand<Opcode::_001BDrawTransparentQuad>(instructionPointer);
							if(printDebugOutput) {
								out << "draw semi-transparent quad: " << operand.positionIndices[0] << '-'
									<< operand.positionIndices[1] << '-' << operand.positionIndices[2]
									<< operand.positionIndices[3] << '\n';
							}
							// this happens too often in EF2000d
							// assert((0x0000 == operand.opacity) || (0x000E == operand.opacity));
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							// Draw the quad if it faces the viewer. (20–30 % of quads do not face the viewer, and rasterizer
							//	setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {

								if(0x0000 == operand.opacity) {

									rasterizer.rasterizeSemiTransparentFlatShadedQuad(
										a, b, c, atByteOffset(transformedXYZs, operand.positionIndices[3]),
										UnsignedInt1B(operand.colorPaletteIndex)
									);

								} else {

									// no visible effect in the game with software rendering or glide

								}
							}

						} break;

						// 001F <unknown> 0000 0000 0000 0000 <unknown> 0000 <unknown> 0000
						// Used in EF2000's 'explode' and 'explode2'.
						case Opcode::_001FStare:
						// 0077 0000 0000 0000 0000 0000 0000 0000 0000 0000
						// The upper three rows of the current transformation's world and view matrix are set to identity, which
						//	causes subsequent geometry of the current routine to always face the viewer. The 4th row's X and
						//	Y coordinate is displaced by random numbers, which causes any subsequent geometry to shake.
						// Used in the same way as 004B ("draw staring submesh"), but for special effects like animated splashs
						//	in breaking dams and for dust trails.
						case Opcode::_0077StareShaky: {
							auto const & operand = fetchOperand<Opcode::_0077StareShaky>(instructionPointer);
							if(printDebugOutput) {
								out << "stare\n";
							}

							assert("unknown instruction layout", 0u == operand.zeroes[1]);
							assert("unknown instruction layout", 0u == operand.zeroes[2]);
							assert("unknown instruction layout", 0u == operand.zeroes[3]);
							assert("unknown instruction layout", 0u == operand.zeroes[4]);

							assert("unknown instruction layout", 0u == operand.zeroes[6]);

							assert("unknown instruction layout", 0u == operand.zeroes[8]);

							// Keep the scale factor for the sprites.
							toCurrentRoutine->rawToView.columns[0].x = scaleFactor;
							toCurrentRoutine->rawToView.columns[0].y = 0.0f;
							toCurrentRoutine->rawToView.columns[0].z = 0.0f;

							toCurrentRoutine->rawToView.columns[1].x = 0.0f;
							toCurrentRoutine->rawToView.columns[1].y = scaleFactor;
							toCurrentRoutine->rawToView.columns[1].z = 0.0f;

							toCurrentRoutine->rawToView.columns[2].x = 0.0f;
							toCurrentRoutine->rawToView.columns[2].y = 0.0f;
							toCurrentRoutine->rawToView.columns[2].z = scaleFactor;

							// Add random offset to the sprites.
							// A 'real' random number generator would have to retain its state to output different numbers on
							//	every call. This would require high cost either for storage on a per-shape basis or for
							//	synchronization when all shapes access a global random number generator.
							// Instead, the CPU's time stamp counter will be used. Though its use for timing purposes is
							//	discouraged, it is perfect four us: It does not modify global program state and it increases
							//	rapidly enough so the numbers differ between two subsequent 0077 instructions.
							auto const randomSeed = Windows::cpuCounter();
							// Generate almost uniformly-distributed random numbers in the interval of [-1, +1].
							auto const randomOffset = Math::vectorFromXY(
								(SignedInt((randomSeed ^ (randomSeed >> 11u)) & 0xFFF) - 2048) * (1.0f / 2047.0f),
								(SignedInt((randomSeed ^ (randomSeed >> 17u)) & 0xFFF) - 2048) * (1.0f / 2047.0f)
							);
							// Add f²-distributed random numbers to the current offset.
							// Fuck Visual C++’ RVO
							//	toCurrentRoutine->rawToView = translated(
							//		toCurrentRoutine->rawToView,
							//		Math::vectorFromXY0(
							//			Math::squared(randomOffset.x) * scaleFactor,
							//			Math::squared(randomOffset.y) * scaleFactor
							//		)
							//	);
							toCurrentRoutine->rawToView.columns[3].x += Math::squared(randomOffset.x) * scaleFactor;
							toCurrentRoutine->rawToView.columns[3].y += Math::squared(randomOffset.y) * scaleFactor;

						} break;

						// 0020 <reference> <offset>
						// If the currently active parameter is below <reference>, jump <offset> - 2 bytes.
						case Opcode::_0020JumpIfParameterIsBelow: {
							auto const & operand = fetchOperand<Opcode::_0020JumpIfParameterIsBelow>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes << " B if parameter is below " << operand.reference;
							}

							if(currentParameter < operand.reference) {
								if(printDebugOutput) {
									out << " (true)\n";
								}

								instructionPointer += operand.jumpOffsetInBytes; // verified

							} else {
								if(printDebugOutput) {
									out << " (false)\n";
								}
							}

						} break;

						// 0021 <reference> <offset>
						// If the currently active parameter equals <reference>, jump <offset> - 2 bytes.
						case Opcode::_0021JumpIfParameterEquals: {
							auto const & operand = fetchOperand<Opcode::_0021JumpIfParameterEquals>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes << " B if parameter equals " << operand.reference;
							}

							if(currentParameter == operand.reference) {
								if(printDebugOutput) {
									out << " (true)\n";
								}

								instructionPointer += operand.jumpOffsetInBytes; // verified

							} else {
								if(printDebugOutput) {
									out << " (false)\n";
								}
							}

						} break;

						// 0022 <reference> <offset>
						// If the currently active parameter is above <reference>, jump <offset> - 2 bytes.
						case Opcode::_0022JumpIfParameterIsAbove: {
							auto const & operand = fetchOperand<Opcode::_0022JumpIfParameterIsAbove>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes << " B if parameter is above " << operand.reference;
							}

							if(currentParameter > operand.reference) {
								if(printDebugOutput) {
									out << " (true)\n";
								}

								instructionPointer += operand.jumpOffsetInBytes; // verified

							} else {
								if(printDebugOutput) {
									out << " (false)\n";
								}
							}

						} break;

						// 0024 <reference> <offset>
						// If the currently active parameter equals <reference>, draw the submesh at <offset> - 2 bytes.
						case Opcode::_0024DrawSubmeshIfParameterEquals: {
							auto const & operand = fetchOperand<Opcode::_0024DrawSubmeshIfParameterEquals>(instructionPointer);
							if(printDebugOutput) {
								out << "draw submesh at " << operand.jumpOffsetInBytes << " B if parameter equals "
									<< operand.reference;
							}

							if(currentParameter == operand.reference) {
								if(printDebugOutput) {
									out << " (true)\n";
								}

								beginRoutine(instructionPointer, callStack, toCurrentRoutine); // verified
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << " (false)\n";
								}
							}

						} break;

						// 0025 <reference> <offset>
						// If the currently active parameter is above or equals <reference>, draw the submesh at <offset> - 2 bytes.
						case Opcode::_0025DrawSubmeshIfParameterIsAbove: {
							auto const & operand = fetchOperand<Opcode::_0025DrawSubmeshIfParameterIsAbove>(instructionPointer);
							if(printDebugOutput) {
								out << "draw submesh at " << operand.jumpOffsetInBytes << " B if parameter is above "
									<< operand.reference;
							}

							if(currentParameter > operand.reference) {
								if(printDebugOutput) {
									out << " (true)\n";
								}

								beginRoutine(instructionPointer, callStack, toCurrentRoutine); // verified
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << " (false)\n";
								}
							}

						} break;

						// 0026 <threshold> <offset>
						// If the object's distance from the viewer is below <threshold>, jump <offset> - 2 bytes.
						// Used to cull shapes, with distance.
						case Opcode::_0026JumpIfDistanceIsBelow: {
							auto const & operand = fetchOperand<Opcode::_0026JumpIfDistanceIsBelow>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes << " B if distance is below " << operand.threshold;
							}

							if(viewersDistance <= operand.threshold) {
								if(printDebugOutput) {
									out << " (true)\n";
								}

								instructionPointer += operand.jumpOffsetInBytes; // verified

							} else {
								if(printDebugOutput) {
									out << " (false)\n";
								}
							}

						} break;

						// 0027 <threshold> <offset>
						// If the object's distance from the viewer is above or equals <threshold>, jump <offset> - 2 bytes.
						// Used to fade details, e.g. shadows, with distance.
						case Opcode::_0027JumpIfDistanceIsAboveOrEquals: {
							auto const & operand = fetchOperand<Opcode::_0027JumpIfDistanceIsAboveOrEquals>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes << " B if distance is above or equals " << operand.threshold;
							}

							if(viewersDistance >= operand.threshold) {
								if(printDebugOutput) {
									out << " (true)\n";
								}

								instructionPointer += operand.jumpOffsetInBytes; // verified

							} else {
								if(printDebugOutput) {
									out << " (false)\n";
								}
							}

						} break;

						// 002D <translation> <offset>
						// A translation to the <translation>'th raw position is pushed onto the stack and the routine at
						//	<offset> - 2 B is called. The transformation is popped when the routine returns.
						// Used to draw instances of the same sub-mesh at multiple locations, e.g. jet engines of airliners.
						case Opcode::_002DDrawDisplacedSubmesh: {
							auto const & operand = fetchOperand<Opcode::_002DDrawDisplacedSubmesh>(instructionPointer);
							if(printDebugOutput) {
								out << "draw submesh at " << operand.jumpOffsetInBytes << " B with XYZ offset ";
							}

							auto const & XYZoffset = atByteOffset(rawXYZs, operand.positionIndex);
							if(printDebugOutput) {
								out << XYZoffset.x << ' ' << XYZoffset.y << ' ' << XYZoffset.z << '\n';
							}

							// Push a translation by the given amount and push the new instruction pointer.
							auto const translation = Math::vectorFromXYZ<float>(XYZoffset.x, XYZoffset.y, XYZoffset.z);
							beginRoutine(
								instructionPointer,
								callStack,
								toCurrentRoutine,
								preTranslated(translation, toCurrentRoutine->rawToView)
							);
							instructionPointer += operand.jumpOffsetInBytes;

						} break;

						// 002E <texture> <number> for each <number>[<u> <v>]
						// 0047 <texture> <number> for each <number>[<u> <v>]
						// Write <number> texture coordinates of a polygon. If <texture> is nonzero, the texture's name must be
						//	looked up in "red****.ini"'s [globaltextures] section. Otherwise, the texture of the hard-coded name is
						//	used.
						// Most texture positions are in the range of [0, 255] in the U direction and [0, 191] in the V
						//	direction. There are, however, exceptions (especially when duplicating texture portions). The
						//	largest UV coordinates of TAW are found in the air HQ and in the high F-22 LODs ([0, 320] in the U
						//	and [0, 258] in the V direction); but EF2000's coordinates are even larger.
						case Opcode::_002EFetchPolygonUV:
						case Opcode::_0047FetchPolygonUV: {
							auto const & operand = fetchOperand<Opcode::_002EFetchPolygonUV>(instructionPointer);
							if(printDebugOutput) {
								out << "write polygon UV: texture " << operand.textureIndex << ';';
							}

							currentTexturesIndex = operand.textureIndex;

							// Copy the UV coordinates as whole structures at once (one four-byte copy is twice as fast as two
							//	two-byte copies).
							auto toDestination		 = toBeginningOf(UVs);
							auto toSource			 = reinterpret_cast<Rasterizer::UV const *>(instructionPointer);
							auto const toEndOfSource = reinterpret_cast<Rasterizer::UV const *>(instructionPointer + operand.size);
							do {
								*toDestination = *toSource;
								if(printDebugOutput) {
									out << ' ' << toDestination->u << '/' << toDestination->v;
								}
								++toDestination;
								++toSource;
							} while(toSource < toEndOfSource);
							if(printDebugOutput) {
								out << '\n';
							}

							instructionPointer = reinterpret_cast<Byte const *>(toSource);
						} break;

						// 002F <vertices> for each <vertices>[<index>]
						// 008E <vertices> for each <vertices>[<index>]
						// Draw a textured <vertices>-sided polygon with the last set of texture coordinates. It consists of at
						//	least three vertices; its (transformed) position indices are given in clockwise order. The texture's
						//	bytes are interpreted as indices to the current color palette.
						case Opcode::_002FDrawSolidTexturedPolygon:
						case Opcode::_008EDrawMaskedTexturedPolygon:
						// 0088 <vertices> for each <vertices>[<index>]
						// Draw a textured <vertices>-sided polygon with the last set of texture coordinates. It consists of at
						//	least three vertices; its (transformed) position indices are given in clockwise order. The texture's
						//	bytes are interpreted as transculency information:
						//		— transparent (0) to opaque (31) black (used for oil spills)
						//		— transparent (32) to opaque (63) white (used for missile trails)
						//	and the current texture color from 0098, 00A7 and 00A8 instructions is used as a multiplier.
						case Opcode::_0088DrawBlendedTexturedPolygon: {
							auto const & operand = fetchOperand<Opcode::_002FDrawSolidTexturedPolygon>(instructionPointer);
							if(printDebugOutput) {
								out << "draw textured polygon: ";
							}
							assert("invalid number of vertices in polygon", isWithin<Number>(3, operand.numberOfVertices, maximalNumberOfVerticesPerPolygon));

							auto const toPositionIndices = reinterpret_cast<UnsignedInt2B const *>(instructionPointer);

							// Print all XYZ indices.
							if(printDebugOutput) {
								for(auto currentIndexsIndex = 0u; currentIndexsIndex < operand.numberOfVertices; ++currentIndexsIndex) {
									if(0u < currentIndexsIndex)
										out << '-';
									out << toPositionIndices[currentIndexsIndex];
								} // for each vertex
								out << '\n';
							}

							// Any polygon has three or more vertices. Use them to test whether the polygon faces the viewer
							//	(20–30 % of polygons don't, so the renderer setup can be saved in this case).
							auto const & a = atByteOffset(transformedXYZs, toPositionIndices[0u]);
							auto const & b = atByteOffset(transformedXYZs, toPositionIndices[1u]);
							auto const & c = atByteOffset(transformedXYZs, toPositionIndices[2u]);
							if(isVisible(a, b, c)) {

								if(Opcode::_0088DrawBlendedTexturedPolygon == currentOpcode) {
									rasterizer.useTexture(currentTexturesIndex, true);
									rasterizer.textureColorIs(
										currentTextureColor.r,
										currentTextureColor.g,
										currentTextureColor.b,
										currentTextureColor.c
									);
								} else {
									rasterizer.useTexture(currentTexturesIndex, false);
								}

								// Triangulate the polygon to a triangle fan. See http://en.wikipedia.org/wiki/Triangle_fan.
								auto currentTrianglesIndex = operand.numberOfVertices - 3u;
								do {
									// 0-1-2; 0-2-3; 0-3-4; …
									auto const vertex0 = 0u;
									auto const vertex1 = 1u + currentTrianglesIndex;
									auto const vertex2 = 2u + currentTrianglesIndex;
									rasterizer.rasterizeTexturedTriangle(
										atByteOffset(transformedXYZs, toPositionIndices[vertex0]),
										atByteOffset(transformedXYZs, toPositionIndices[vertex1]),
										atByteOffset(transformedXYZs, toPositionIndices[vertex2]),
										UVs[vertex0],
										UVs[vertex1],
										UVs[vertex2]
									);
								} while(0 != currentTrianglesIndex--);

								// Reset the coverage factor for the next draw instruction.
								if(Opcode::_0088DrawBlendedTexturedPolygon == currentOpcode) {
									rasterizer.textureColorIs(255u, 255u, 255u, 255u);
								}

							}

							instructionPointer += operand.numberOfVertices * sizeof(UnsignedInt2B);
						} break;

						// 0030 <unit length>
						// Scale the following transformed positions by 1 ÷ <unit length>.
						case Opcode::_0030DefineUnitLength: {
							auto const & operand = fetchOperand<Opcode::_0030DefineUnitLength>(instructionPointer);
							if(printDebugOutput) {
								out << "one length unit covers " << operand.unitLength << " discrete coordinates (prev: " << 1.0f / scaleFactor << ")\n";
							}
							assert("invalid unit length", 0u < operand.unitLength);

							// Before the new scale factor is applied, the previous scaling must be reversed. This can be
							//	achieved through a relative scale factor.
							auto const relativeScaleFactor = 1.0f / (float(operand.unitLength) * scaleFactor);
							xAxisOf(toCurrentRoutine->rawToView) = relativeScaleFactor * xAxisOf(toCurrentRoutine->rawToView);
							yAxisOf(toCurrentRoutine->rawToView) = relativeScaleFactor * yAxisOf(toCurrentRoutine->rawToView);
							zAxisOf(toCurrentRoutine->rawToView) = relativeScaleFactor * zAxisOf(toCurrentRoutine->rawToView);
							// Now save the new scale factor.
							scaleFactor = 1.0f / float(operand.unitLength);
						} break;

						// 0031 <number> (<color>)[<number>]
						// Pushes the given number of vertex colors for a polygon.
						// TAW uses this instruction in 'ses' only; tests have shown that it just ignores it.
						// EF2000 uses this instruction in nine files: 'bcontwr1', 'boom', 'carr2', 'fx_bang', 'fx_boom',
						//	'ian_bang', 'ian_boom', 'ian_fash' and 'ianboom'.
						case Opcode::_0031PushPolygonColors: {
							auto const & operand = fetchOperand<Opcode::_0031PushPolygonColors>(instructionPointer);
							if(printDebugOutput) {
								out << "push vertex colors\n";
							}
							assert("invalid number of colors in polygon", isWithin<Number>(1, operand.numberOfVertices, maximalNumberOfVerticesPerPolygon));
							auto i = 0u;
							do {
								colorPaletteIndexBuffer[i] = UnsignedInt1B(*reinterpret_cast<Word const *>(instructionPointer));
								instructionPointer += sizeof(Word);
							} while(++i < operand.numberOfVertices);
						} break;

						// 0032 <vertices> (<index>)[<vertices>]
						// Draw a Gouraud-shaded <vertices>-sided polygon with the colors in the color palette index buffer. It
						//	consists of at least three vertices; its (transformed) position's indices are given in clockwise
						//	order.
						// TFX3 does not use this instruction.
						// EF2000 uses this instruction in nine files: 'bcontwr1', 'boom', 'carr2', 'fx_bang', 'fx_boom',
						//	'ian_bang', 'ian_boom', 'ian_fash' and 'ianboom'.
						case Opcode::_0032DrawGouraudShadedPolygon: {
							auto const & operand = fetchOperand<Opcode::_0031PushPolygonColors>(instructionPointer);
							if(printDebugOutput) {
								out << "draw Gouraud-shaded polygon\n";
							}
							assert("invalid number of vertices in polygon", isWithin<Number>(3, operand.numberOfVertices, maximalNumberOfVerticesPerPolygon));

							auto const toPositionIndices = reinterpret_cast<Word const *>(instructionPointer);

							// Print all XYZ indices.
							if(printDebugOutput) {
								for(auto currentIndexsIndex = 0u;
									currentIndexsIndex < operand.numberOfVertices;
									++currentIndexsIndex
								) {
									auto const positionIndex = toPositionIndices[currentIndexsIndex];

									if(0u < currentIndexsIndex)
										out << '-';
									out << positionIndex;
								} // for each vertex
								out << '\n';
							}

							// Any polygon has three or more vertices. Use them to test whether the polygon faces the viewer
							//	(20–30 % of polygons don't, so the renderer setup can be saved in this case).
							auto const & a = atByteOffset(transformedXYZs, toPositionIndices[0u]);
							auto const & b = atByteOffset(transformedXYZs, toPositionIndices[1u]);
							auto const & c = atByteOffset(transformedXYZs, toPositionIndices[2u]);
							if(isVisible(a, b, c)) {

								// Triangulate the polygon to a triangle fan. See http://en.wikipedia.org/wiki/Triangle_fan.
								auto currentTrianglesIndex = operand.numberOfVertices - 3u;
								do {
									rasterizer.rasterizeGouraudShadedTriangle(
										// 0-1-2; 0-2-3; 0-3-4; …
										atByteOffset(transformedXYZs, toPositionIndices[0u                        ]),
										atByteOffset(transformedXYZs, toPositionIndices[1u + currentTrianglesIndex]),
										atByteOffset(transformedXYZs, toPositionIndices[2u + currentTrianglesIndex]),
										colorPaletteIndexBuffer[0u                        ],
										colorPaletteIndexBuffer[1u + currentTrianglesIndex],
										colorPaletteIndexBuffer[2u + currentTrianglesIndex]
									);
								} while(0 != currentTrianglesIndex--);

							}

							instructionPointer += operand.numberOfVertices * sizeof(Word);
						} break;

						// 0033 <color> <position>
						// Draw a point at the <position>'th (transformed) position with the color at palette index <color>.
						// Used for runway lights. Probably the static counterpart to 0096.
						case Opcode::_0033DrawPoint: {
							auto const & operand = fetchOperand<Opcode::_0033DrawPoint>(instructionPointer);
							if(printDebugOutput) {
								out << "draw point (color " << operand.colorPaletteIndex << ", position "
									<< operand.positionIndex << ")\n";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							rasterizer.rasterizePoint(
								atByteOffset(transformedXYZs, operand.positionIndex),
								UnsignedInt1B(operand.colorPaletteIndex)
							);

						} break;

						// 0034 <color> <position>
						// Draw a large point at the <position>'th (transformed) position with the color at palette index
						//	<color>.
						// Used for lights on buildings.
						case Opcode::_0034DrawLargePoint: {
							auto const & operand = fetchOperand<Opcode::_0034DrawLargePoint>(instructionPointer);
							if(printDebugOutput) {
								out << "draw large point (color " << operand.colorPaletteIndex << "; position "
									<< operand.positionIndex << ")\n";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							rasterizer.rasterizeLargePoint(
								atByteOffset(transformedXYZs, operand.positionIndex),
								UnsignedInt1B(operand.colorPaletteIndex)
							);

						} break;

						// 0037 <divisor>
						// Push a new fog distance on the stack which is divided by <divisor>. It will be popped when the
						//	routine returns. This instruction is legacy in TFX3; 'a50' and 'awc_a50' are the only shapes using
						//	it and it gives them a buggy appearance.
						case Opcode::_0037PushFogDistance: {
							auto const & operand = fetchOperand<Opcode::_0037PushFogDistance>(instructionPointer);
							if(printDebugOutput) {
								out << "push fog distance: 1 / " << operand.fogDistanceDivisor << " (legacy, skipped)\n";
							}
							assert("invalid fog distance", 0u < operand.fogDistanceDivisor);

						} break;

						// 0039 <unknown> <color> <position0> <position1>
						// Draw <number ÷ 4> points of the color at palette index <color> between the <position0>'th and
						//	<position1>'th position.
						case Opcode::_0039DrawPoints: {
							auto const & operand = fetchOperand<Opcode::_0039DrawPoints>(instructionPointer);
							if(printDebugOutput) {
								out << "draw " << operand.number << " points (color " << operand.colorPaletteIndex
									<< ") between ";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);
							assert("too many dots in line segment", Rasterizer::maximalNumberOfDotsPerLineSegment >= operand.number);

							colorPaletteIndexBuffer[0] = UnsignedInt1B(operand.colorPaletteIndex);

							auto const & startPosition = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & endPosition   = atByteOffset(transformedXYZs, operand.positionIndices[1]);

							rasterizer.rasterizeDottedLineSegment(
								startPosition,
								endPosition,
								UnsignedInt1B(operand.number), UnsignedInt1B(operand.colorPaletteIndex)
							);

							if(printDebugOutput) {
								out << startPosition.x << ' ' << startPosition.y << ' ' << startPosition.z << " and "
									<< endPosition.x << ' ' << endPosition.y << ' ' << endPosition.z << '\n';
							}

						} break;

						// 003E <opacity> <color> <position0> <position1> <position2> <position3>
						// Draw a flat-shaded, transparent disc with the color at palette index <color> enclosing the given quad.
						// 007E <opacity> <color> <position0> <position1> <position2> <position3>
						// Draw a flat-shaded, transparent disc with the color at palette index <color> covering the given quad.
						// If <opacity> equals 0000, the disc is semi-transparent. If <opacity> equals 000E, it is fully
						//	transparent. The indices of its underlying quad vertices' (transformed) positions are given in
						//	clockwise order by <position0>, <position1>, <position2> and <position3>.
						// Used to render low-LOD helicopter rotors. Other values than 0000 and 000E could not yet be tested
						//	because we have no untouched glide / Direct3D mode available and the software mode doesn't support
						//	transparency.
						case Opcode::_003EDrawTransparentDisc:
						case Opcode::_007EDrawTransparentDisc: {
							auto const & operand = fetchOperand<Opcode::_001BDrawTransparentQuad>(instructionPointer);
							if(printDebugOutput) {
								out << "draw semi-transparent disc: " << operand.positionIndices[0] << '-'
									<< operand.positionIndices[1] << '-' << operand.positionIndices[2]
									<< operand.positionIndices[3] << '\n';
							}
							//assert((0x0000 == operand.opacity) || (0x000E == operand.opacity)); // EF2000 compatibility
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							Math::Point<float, 3>  xyz;
							Math::Vector<float, 3> xAxis;
							Math::Vector<float, 3> yAxis;

							// Compute the disc's mid by averaging the four vertices.
							auto const & vertex0 = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & vertex1 = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & vertex2 = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							auto const & vertex3 = atByteOffset(transformedXYZs, operand.positionIndices[3]);
							xyz.x = 0.25f * ((vertex0.x + vertex1.x) + (vertex2.x + vertex3.x));
							xyz.y = 0.25f * ((vertex0.y + vertex1.y) + (vertex2.y + vertex3.y));
							xyz.z = 0.25f * ((vertex0.z + vertex1.z) + (vertex2.z + vertex3.z));

							// Compute the disc's X and Y axis. These equal the vectors from the mid to two consecutive vertices.
							//	For the 0038 version, they are additionally scaled.
							auto const & axisPoint0 = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & axisPoint1 = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							if(Opcode::_007EDrawTransparentDisc == currentOpcode) {
								xAxis.x = 0.70710678118654752440084436210485f * (xyz.x - axisPoint0.x);
								xAxis.y = 0.70710678118654752440084436210485f * (xyz.y - axisPoint0.y);
								xAxis.z = 0.70710678118654752440084436210485f * (xyz.z - axisPoint0.z);
								yAxis.x = 0.70710678118654752440084436210485f * (xyz.x - axisPoint1.x);
								yAxis.y = 0.70710678118654752440084436210485f * (xyz.y - axisPoint1.y);
								yAxis.z = 0.70710678118654752440084436210485f * (xyz.z - axisPoint1.z);
							} else {
								xAxis.x = xyz.x - axisPoint0.x;
								xAxis.y = xyz.y - axisPoint0.y;
								xAxis.z = xyz.z - axisPoint0.z;
								yAxis.x = xyz.x - axisPoint1.x;
								yAxis.y = xyz.y - axisPoint1.y;
								yAxis.z = xyz.z - axisPoint1.z;
							}

							if(0x0000 == operand.opacity) {
								rasterizer.rasterizeSemiTransparentDisc(xyz, xAxis, yAxis, UnsignedInt1B(operand.colorPaletteIndex));
							} else {
								// no visible effect in the game with software rendering or glide
							}

						} break;

						// 003F <time> <offset>
						// If (1 << time of day) equals <time>, draw the submesh at <offset> - 2 B.
						// Used to enable building lights and street lights at 22:00–06:00.
						case Opcode::_003FDrawSubmeshIfTODEquals:{
							auto const & operand = fetchOperand<Opcode::_003FDrawSubmeshIfTODEquals>(instructionPointer);
							if(printDebugOutput) {
								out << "call the routine at " << operand.jumpOffsetInBytes << " B at specific time of day ";
							}

							if(operand.time == encodedTimeOfDay) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								// Push the new routine with the current transformation onto the stack.
								beginRoutine(instructionPointer, callStack, toCurrentRoutine); // TODO: seems to be a jump in EF2000
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 0040 <time> <offset>
						// 0042 <time> <offset>
						// If a bitwise AND of (1 << time of day) and <time> evaluates nonzero, draw the submesh at <offset> - 2 B.
						// Used to enable building lights at 20:00–08:00. 0042 is used to enable high-quality glare in TFX3's 'air_hq' and 'oilrig'.
						case Opcode::_0040DrawSubmeshIfTODIsAbove:
						case Opcode::_0042DrawSubmeshIfTODIsAbove: {
							auto const & operand = fetchOperand<Opcode::_003FDrawSubmeshIfTODEquals>(instructionPointer);
							if(printDebugOutput) {
								out << "call the routine at " << operand.jumpOffsetInBytes << " B at some time of day ";
							}

							auto const timeOfDay = 1u << encodedTimeOfDay;
							if(operand.time & timeOfDay) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								// Push the new routine with the current transformation onto the stack.
								beginRoutine(instructionPointer, callStack, toCurrentRoutine); // verified
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 0043 <time> <offset>
						// 0045 <time> <offset>
						// If (2 << time of day) - 1 is above or equals <time>, jump <offset> - 2 B.
						// Used to select shadows and to enable landing gear lights on planes at night.
						case Opcode::_0043JumpIfTODIsAbove:
						case Opcode::_0045JumpIfTODIsAbove: {
							auto const & operand = fetchOperand<Opcode::_0043JumpIfTODIsAbove>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes - 2u << " B if time of day is above or equals ";
							}

							if(operand.time <= encodedTimeOfDay) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								instructionPointer = instructionPointer + operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 0048 <index>
						// Choose parameter <index> as the current active parameter for 0020, 0021 and 0022 instructions.
						case Opcode::_0048SelectActiveParameter: {
							auto const & operand = fetchOperand<Opcode::_0048SelectActiveParameter>(instructionPointer);
							if(printDebugOutput) {
								out << "select parameter " << operand.parametersIndex << '\n';
							}
							assert("invalid shape parameter index", capacityOf(parameters.parameters) > operand.parametersIndex);

							currentParameter = parameters.parameters[operand.parametersIndex];
						} break;

						// 0049 <yRotation> <xRotation> <zRotation> 0000 0000 0000 0000 0000 0000 <translation> <offset>
						// A transformation is pushed onto the stack and the routine at <offset> - 2 B is called.
						//	The transformation is popped when the routine returns. It consists of (in that order):
						//	— a rotation about the z axis by 2pi - <zRotation> ÷ 65536 × 2pi
						//	— a rotation about the y axis by 2pi - <yRotation> ÷ 65536 × 2pi
						//	— a rotation about the x axis by <xRotation> ÷ 65536 × 2pi
						//	— a translation to the <translation>'th position.
						// Used to draw rotated sub-meshes, e.g. turrets. The zeroes in the header are probably scratch space to
						//	store three sines and three cosines, in order to build a 3×3 rotation matrix.
						case Opcode::_0049DrawTransformedSubmesh: {
							auto const & operand = fetchOperand<Opcode::_0049DrawTransformedSubmesh>(instructionPointer);
							if(printDebugOutput) {
								auto const zRotationInDegrees = operand.roll  * 9.5873799242852576857380474343247e-5f; // 2 × pi ÷ 65536
								auto const yRotationInDegrees = operand.pitch * 9.5873799242852576857380474343247e-5f;
								auto const xRotationInDegrees = operand.yaw   * 9.5873799242852576857380474343247e-5f;
								out << "draw submesh at " << operand.jumpOffsetInBytes << " B with ZYX rotation "
									<< zRotationInDegrees << ' ' << yRotationInDegrees << ' ' << xRotationInDegrees
									<< " degrees; translate by ";
							}

							auto const & XYZoffset = atByteOffset(rawXYZs, operand.positionIndex);
							if(printDebugOutput) {
								out << XYZoffset.x << ' ' << XYZoffset.y << ' ' << XYZoffset.z << '\n';
							}

							// Push a translation by the given amount and the new instruction pointer.
							Math::Angle const roll  = { 65536u * operand.roll  };
							Math::Angle const pitch = { 65536u * operand.pitch };
							Math::Angle const yaw   = { 65536u * operand.yaw   };
							auto transformation = Math::Similarities::rollPitchYaw(roll, pitch, yaw);
							transformation.columns[3].x = XYZoffset.x;
							transformation.columns[3].y = XYZoffset.y;
							transformation.columns[3].z = XYZoffset.z;

							beginRoutine( // verified
								instructionPointer,
								callStack,
								toCurrentRoutine,
								transformation + toCurrentRoutine->rawToView
							);
							instructionPointer += operand.jumpOffsetInBytes;

						} break;

						// 004B <mask> <offset>
						// A transformation is pushed onto the stack and the routine at <offset> - 2 B is called. The
						//	transformation sets the upper three rows of the world and view matrix to identity, which causes the
						//	submesh to always face the viewer. It is popped when the routine returns.
						// This instruction is used to check if sprites are enabled and, if so, to draw them. Sprites can be
						//	smoke puffs or pilots' heads. Animated sprites like splash effects, however, use the 0077
						//	instruction instead.
						case Opcode::_004BDrawStaringSubmesh: {
							auto const & operand = fetchOperand<Opcode::_004BDrawStaringSubmesh>(instructionPointer);
							if(printDebugOutput) {
								out << "draw a staring submesh at " << operand.jumpOffsetInBytes << " B if sprites are enabled ";
							}

							if(true) { // meaning is unknown
								if(printDebugOutput) {
									out << "(true)\n";
								}

								// Keep the scale factor for the sprites.
								Math::Similarity<float, 3> const newTransformation = { {
									{ scaleFactor, 0.0f, 0.0f },
									{ 0.0f, scaleFactor, 0.0f },
									{ 0.0f, 0.0f, scaleFactor },
									toCurrentRoutine->rawToView.columns[3]
								} };

								// Push the transformation and the new instruction pointer.
								beginRoutine(
									instructionPointer,
									callStack,
									toCurrentRoutine,
									newTransformation
								); // verified
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 004C <color0|color1> <zero|color2>
						// Fetch three one-byte color indices for the next Gouraud-shaded triangle. Consider endianness!
						case Opcode::_004CFetchTriangleColors: {
							auto const & operand = fetchOperand<Opcode::_004CFetchTriangleColors>(instructionPointer);
							if(printDebugOutput) {
								out << "fetch triangle colors\n";
							}
							assert("undiscovered instruction layout", 0u == operand.zero);

							// No need to test for out-of-bounds accesses as they are only 8 bits large.
							colorPaletteIndexBuffer[0] = operand.colorPaletteIndex0;
							colorPaletteIndexBuffer[1] = operand.colorPaletteIndex1;
							colorPaletteIndexBuffer[2] = operand.colorPaletteIndex2;

						} break;

						// 004D <position0> <position1> <position2>
						// 0080 <position0> <position1> <position2>
						// Draw a Gouraud-shaded triangle with the last three color palette indices. The indices of its vertices'
						//	(transformed) positions are given in clockwise order by <position0>, <position1> and <position2>.
						case Opcode::_004DDrawGouraudShadedTriangle:
						case Opcode::_0080DrawGouraudShadedTriangle: {
							auto const & operand = fetchOperand<Opcode::_0080DrawGouraudShadedTriangle>(instructionPointer);
							if(printDebugOutput) {
								out << "draw Gouraud-shaded triangle "
									<< operand.positionIndices[0] << '-' << operand.positionIndices[1] << '-'
									<< operand.positionIndices[2] << " with colors " << colorPaletteIndexBuffer[0]
									<< ", " << colorPaletteIndexBuffer[1] << ", " << colorPaletteIndexBuffer[2] << '\n';
							}

							// Draw the triangle only if it faces the viewer. (20–30 % of triangles do not face the viewer, and
							//	the rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								rasterizer.rasterizeGouraudShadedTriangle(
									a, b, c,
									colorPaletteIndexBuffer[0],
									colorPaletteIndexBuffer[1],
									colorPaletteIndexBuffer[2]
								);
							}

						} break;

						// 004E <color0|color1> <color3|color2>
						// Fetch four one-byte color indices for the next Gouraud-shaded quad. Consider endianness!
						case Opcode::_004EFetchQuadColors: {
							auto const & operand = fetchOperand<Opcode::_004EFetchQuadColors>(instructionPointer);
							if(printDebugOutput) {
								out << "fetch quad colors\n";
							}

							// No need to test for out-of-bounds accesses as they are only 8 bits large.
							colorPaletteIndexBuffer[0] = operand.colorPaletteIndex0;
							colorPaletteIndexBuffer[1] = operand.colorPaletteIndex1;
							colorPaletteIndexBuffer[2] = operand.colorPaletteIndex2;
							colorPaletteIndexBuffer[3] = operand.colorPaletteIndex3;

						} break;

						// 004F <position0> <position1> <position2> <position3>
						// 0081 <position0> <position1> <position2> <position3>
						// Draw a Gouraud-shaded quad with the last four color palette indices. The indices of its vertices'
						//	(transformed) positions are given in clockwise order by <position0>, <position1>, <position2> and
						//	<position3>.
						case Opcode::_004FDrawGouraudShadedQuad:
						case Opcode::_0081DrawGouraudShadedQuad: {
							auto const & operand = fetchOperand<Opcode::_0081DrawGouraudShadedQuad>(instructionPointer);
							if(printDebugOutput) {
								out << "draw Gouraud-shaded quad "
									<< operand.positionIndices[0] << '-' << operand.positionIndices[1] << '-'
									<< operand.positionIndices[2] << '-' << operand.positionIndices[3] << " with colors "
									<< colorPaletteIndexBuffer[0] << ", " << colorPaletteIndexBuffer[1] << ", "
									<< colorPaletteIndexBuffer[2] << ", " << colorPaletteIndexBuffer[3] << '\n';
							}

							// Draw the quad if it faces the viewer. (20–30 % of quads do not face the viewer, and the
							//	rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								rasterizer.rasterizeGouraudShadedQuad(
									a, b, c, atByteOffset(transformedXYZs, operand.positionIndices[3]),
									colorPaletteIndexBuffer[0],
									colorPaletteIndexBuffer[1],
									colorPaletteIndexBuffer[2],
									colorPaletteIndexBuffer[3]
								);
							}

						} break;

						// 0053 <number> <base index> (<x> <y> <z>)[<number>]
						// Write <number> 3D positions starting at <base index>.
						case Opcode::_0053WriteXYZs: {
							auto const & operand = fetchOperand<Opcode::_0053WriteXYZs>(instructionPointer);
							if(printDebugOutput) {
								out << "write " << (operand.endOffset - operand.startOffset) / (3u * sizeof(SignedInt2B))
									<< " XYZ's starting at #" << operand.startOffset / (3u * sizeof(SignedInt2B)) << '\n';
							}

							auto		toNewRawXYZ = shifted(rawXYZs, operand.startOffset);
							auto const	toEndOfNewSequence = shifted(rawXYZs, operand.endOffset);

							do {
								toNewRawXYZ->x = reinterpret_cast<Word const *>(instructionPointer)[0];
								toNewRawXYZ->y = reinterpret_cast<Word const *>(instructionPointer)[1];
								toNewRawXYZ->z = reinterpret_cast<Word const *>(instructionPointer)[2];
								instructionPointer += 3u * sizeof(Word);
								if(printDebugOutput) {
									out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
								}
							} while(++toNewRawXYZ < toEndOfNewSequence);

						} break;

						// 005C <color> <position> <radius>
						// Draw a flat-shaded sphere of the color at palette index <color> and a radius of <radius> at the
						//	<position>'th (transformed) position.
						// Used for radar domes, simple smoke puffs, heads and other spherical objects.
						case Opcode::_005CDrawSphere: {
							auto const & operand = fetchOperand<Opcode::_005CDrawSphere>(instructionPointer);
							if(printDebugOutput) {
								out << "draw sphere\n";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							rasterizer.rasterizeSphere(
								atByteOffset(transformedXYZs, operand.positionIndex),
								operand.radius * scaleFactor,
								UnsignedInt1B(operand.colorPaletteIndex)
							);

						} break;

						// 005D <unknown> <color> <position> <radius>
						// Draw a semi-transparent flat-shaded sphere of the color at palette index <color> and a radius of <radius>
						//	at the <position>'th position.
						case Opcode::_005DDrawSemiTransparentSphere: {
							auto const & operand = fetchOperand<Opcode::_005DDrawSemiTransparentSphere>(instructionPointer);
							if(printDebugOutput) {
								out << "draw semi-transparent flat-shaded sphere\n";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							rasterizer.rasterizeSemiTransparentSphere(
								atByteOffset(transformedXYZs, operand.positionIndex),
								operand.radius * scaleFactor,
								UnsignedInt1B(operand.colorPaletteIndex)
							);

						} break;

						// 005F <number> (<color> <position> <radius>)[<number>]
						// Draw <number> flat-shaded spheres, with of the color at palette index <color> and a radius of <radius> at
						//	the <position>'th (transformed) position each.
						case Opcode::_005FDrawSpheres: {
							auto const & operand = fetchOperand<Opcode::_005FDrawSpheres>(instructionPointer);
							if(printDebugOutput) {
								out << "draw " << operand.number << " spheres\n";
							}
							assert("insufficient spheres", 1u <= operand.number);
							assert("too many spheres", maximalNumberOfVerticesPerPolygon >= operand.number);

							// Draw the spheres. Each individual sphere has the same layout as the 005C opcode.
							auto currentSpheresIndex = operand.number - 1u;
							do {
								auto const sphereData = fetchOperand<Opcode::_005CDrawSphere>(instructionPointer);

								assert("invalid color palette index", 255u >= sphereData.colorPaletteIndex);

								rasterizer.rasterizeSphere(
									atByteOffset(transformedXYZs, sphereData.positionIndex),
									sphereData.radius * scaleFactor,
									UnsignedInt1B(sphereData.colorPaletteIndex)
								);

							} while(0 != currentSpheresIndex--);

						} break;

						// 0060 <number> (<unknown> <color> <position> <radius>)[<number>]
						// Draw <number> semi-transparent flat-shaded spheres, with of the color at palette index <color> and a
						//	radius of <radius> at the <position>'th position each.
						case Opcode::_0060DrawSemiTransparentSpheres: {
							auto const & operand = fetchOperand<Opcode::_0060DrawSemiTransparentSpheres>(instructionPointer);
							if(printDebugOutput) {
								out << "draw " << operand.number << " semi-transparent spheres\n";
							}
							assert("insufficient semi-transparent spheres", 1u <= operand.number);
							assert("too many semi-transparent spheres", maximalNumberOfVerticesPerPolygon >= operand.number);

							// Draw the spheres. Each individual sphere has the same layout as the 005C opcode.
							auto currentSpheresIndex = operand.number - 1u;
							do {
								auto const sphereData = fetchOperand<Opcode::_005DDrawSemiTransparentSphere>(instructionPointer);

								assert("invalid color palette index", 255u >= sphereData.colorPaletteIndex);

								rasterizer.rasterizeSemiTransparentSphere(
									atByteOffset(transformedXYZs, sphereData.positionIndex),
									sphereData.radius * scaleFactor,
									UnsignedInt1B(sphereData.colorPaletteIndex)
								);

							} while(0 != currentSpheresIndex--);

						} break;

						// 0061 <number> <offset>
						// Transform <number> raw XYZ positions starting at index <offset> for future use.
						case Opcode::_0061TransformXYZ: {
							auto const & operand = fetchOperand<Opcode::_0061TransformXYZ>(instructionPointer);
							if(printDebugOutput) {
								out << "transform XYZ's #" << operand.startIndex << '-' << operand.endIndex << '\n';
							}

							auto toCurrentRawXYZ = rawXYZs + operand.startIndex;
							auto toEndOfRawXYZ = rawXYZs + operand.endIndex;
							auto toCurrentTransformedXYZ = transformedXYZs + operand.startIndex;
							// So, Visual C++ won't cache the transformation matrix but instead reload it from memory for each
							//	and every operation. We don't want that.
							auto const xAxisX = toCurrentRoutine->rawToView.columns[0].x;
							auto const xAxisY = toCurrentRoutine->rawToView.columns[0].y;
							auto const xAxisZ = toCurrentRoutine->rawToView.columns[0].z;
							auto const yAxisX = toCurrentRoutine->rawToView.columns[1].x;
							auto const yAxisY = toCurrentRoutine->rawToView.columns[1].y;
							auto const yAxisZ = toCurrentRoutine->rawToView.columns[1].z;
							auto const zAxisX = toCurrentRoutine->rawToView.columns[2].x;
							auto const zAxisY = toCurrentRoutine->rawToView.columns[2].y;
							auto const zAxisZ = toCurrentRoutine->rawToView.columns[2].z;
							auto const offstX = toCurrentRoutine->rawToView.columns[3].x;
							auto const offstY = toCurrentRoutine->rawToView.columns[3].y;
							auto const offstZ = toCurrentRoutine->rawToView.columns[3].z;
							do {
								auto const x = float(toCurrentRawXYZ->x);
								auto const y = float(toCurrentRawXYZ->y);
								auto const z = float(toCurrentRawXYZ->z);
								// parantheses for less data dependencies
								toCurrentTransformedXYZ->x = (xAxisX * x + yAxisX * y) + (zAxisX * z + offstX);
								toCurrentTransformedXYZ->y = (xAxisY * x + yAxisY * y) + (zAxisY * z + offstY);
								toCurrentTransformedXYZ->z = (xAxisZ * x + yAxisZ * y) + (zAxisZ * z + offstZ);
							} while(++toCurrentTransformedXYZ, ++toCurrentRawXYZ < toEndOfRawXYZ);

						} break;

						// 0062 <index> <x> <y> <z>
						// Write the given raw XYZ position to the given index.
						case Opcode::_0062WriteRandomXYZ: {
							auto const & operand = fetchOperand<Opcode::_0062WriteRandomXYZ>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << ": " << operand.x << ' ' << operand.y << ' ' << operand.z << '\n';
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = operand.x;
							toNewRawXYZ->y = operand.y;
							toNewRawXYZ->z = operand.z;

							toLastRawXYZ = toNewRawXYZ;

						} break;

						// 0063 <x> <y> <z>
						// Write the next raw XYZ position with the given delta to the lastly-written one.
						case Opcode::_0063WriteNextXYZWithXYZDelta: {
							auto const & operand = fetchOperand<Opcode::_0063WriteNextXYZWithXYZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << toLastRawXYZ - rawXYZs + 1u << " with XYZ delta: ";
							}

							if(toLastRawXYZ == toEndOf(rawXYZs)) {
								throw ErrorType::invalidXYZIndex;
							}

							auto const toNewRawXYZ = toLastRawXYZ + 1u;
							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0064 <x>
						// Write the next raw XYZ position with the given delta to the lastly-written one.
						case Opcode::_0064WriteNextXYZWithXDelta: {
							auto const & operand = fetchOperand<Opcode::_0064WriteNextXYZWithXDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << toLastRawXYZ - rawXYZs + 1u << " with X delta: ";
							}

							if(toLastRawXYZ == toEndOf(rawXYZs)) {
								throw ErrorType::invalidXYZIndex;
							}

							auto const toNewRawXYZ = toLastRawXYZ + 1u;
							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y;
							toNewRawXYZ->z = toLastRawXYZ->z;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0065 <y>
						// Write the next raw XYZ position with the given delta to the lastly-written one.
						case Opcode::_0065WriteNextXYZWithYDelta: {
							auto const & operand = fetchOperand<Opcode::_0065WriteNextXYZWithYDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << toLastRawXYZ - rawXYZs + 1u << " with Y delta: ";
							}

							if(toLastRawXYZ == toEndOf(rawXYZs)) {
								throw ErrorType::invalidXYZIndex;
							}

							auto const toNewRawXYZ = toLastRawXYZ + 1u;
							toNewRawXYZ->x = toLastRawXYZ->x;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0066 <z>
						// Write the next raw XYZ position with the given delta to the lastly-written one.
						case Opcode::_0066WriteNextXYZWithZDelta: {
							auto const & operand = fetchOperand<Opcode::_0066WriteNextXYZWithZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << toLastRawXYZ - rawXYZs + 1u << " with Z delta: ";
							}

							if(toLastRawXYZ == toEndOf(rawXYZs)) {
								throw ErrorType::invalidXYZIndex;
							}

							auto const toNewRawXYZ = toLastRawXYZ + 1u;
							toNewRawXYZ->x = toLastRawXYZ->x;
							toNewRawXYZ->y = toLastRawXYZ->y;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0067 <x> <y>
						// Write the next raw XYZ position with the given delta to the lastly-written one.
						case Opcode::_0067WriteNextXYZWithXYDelta: {
							auto const & operand = fetchOperand<Opcode::_0067WriteNextXYZWithXYDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << toLastRawXYZ - rawXYZs + 1u << " with XY delta: ";
							}

							if(toLastRawXYZ == toEndOf(rawXYZs)) {
								throw ErrorType::invalidXYZIndex;
							}

							auto const toNewRawXYZ = toLastRawXYZ + 1u;
							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0068 <x> <z>
						// Write the next raw XYZ position with the given delta to the lastly-written one.
						case Opcode::_0068WriteNextXYZWithXZDelta: {
							auto const & operand = fetchOperand<Opcode::_0068WriteNextXYZWithXZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << toLastRawXYZ - rawXYZs + 1u << " with XZ delta: ";
							}

							if(toLastRawXYZ == toEndOf(rawXYZs)) {
								throw ErrorType::invalidXYZIndex;
							}

							auto const toNewRawXYZ = toLastRawXYZ + 1u;
							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0069 <y> <z>
						// Write the next raw XYZ position with the given delta to the lastly-written one.
						case Opcode::_0069WriteNextXYZWithYZDelta: {
							auto const & operand = fetchOperand<Opcode::_0069WriteNextXYZWithYZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << toLastRawXYZ - rawXYZs + 1u << " with YZ delta: ";
							}

							if(toLastRawXYZ == toEndOf(rawXYZs)) {
								throw ErrorType::invalidXYZIndex;
							}

							auto const toNewRawXYZ = toLastRawXYZ + 1u;
							toNewRawXYZ->x = toLastRawXYZ->x;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 006A <x> <y> <z> <index>
						// Write the raw XYZ position at the given index with the given delta to the lastly-written one.
						case Opcode::_006AWriteRandomXYZWithXYZDelta: {
							auto const & operand = fetchOperand<Opcode::_006AWriteRandomXYZWithXYZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << " with XYZ delta: ";
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 006B <x> <index>
						// Write the raw XYZ position at the given index with the given delta to the lastly-written one.
						case Opcode::_006BWriteRandomXYZWithXDelta: {
							auto const & operand = fetchOperand<Opcode::_006BWriteRandomXYZWithXDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << " with X delta: ";
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y;
							toNewRawXYZ->z = toLastRawXYZ->z;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 006C <y> <index>
						// Write the raw XYZ position at the given index with the given delta to the lastly-written one.
						case Opcode::_006CWriteRandomXYZWithYDelta: {
							auto const & operand = fetchOperand<Opcode::_006CWriteRandomXYZWithYDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << " with Y delta: ";
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = toLastRawXYZ->x;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 006D <z> <index>
						// Write the raw XYZ position at the given index with the given delta to the lastly-written one.
						case Opcode::_006DWriteRandomXYZWithZDelta: {
							auto const & operand = fetchOperand<Opcode::_006DWriteRandomXYZWithZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << " with Z delta: ";
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = toLastRawXYZ->x;
							toNewRawXYZ->y = toLastRawXYZ->y;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 006E <x> <y> <index>
						// Write the raw XYZ position at the given index with the given delta to the lastly-written one.
						case Opcode::_006EWriteRandomXYZWithXYDelta: {
							auto const & operand = fetchOperand<Opcode::_006EWriteRandomXYZWithXYDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << " with XY delta: ";
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 006F <x> <z> <index>
						// Write the raw XYZ position at the given index with the given delta to the lastly-written one.
						case Opcode::_006FWriteRandomXYZWithXZDelta: {
							auto const & operand = fetchOperand<Opcode::_006FWriteRandomXYZWithXZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << " with XZ delta: ";
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = toLastRawXYZ->x + operand.xDelta;
							toNewRawXYZ->y = toLastRawXYZ->y;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0070 <y> <z> <index>
						// Write the raw XYZ position at the given index with the given delta to the lastly-written one.
						case Opcode::_0070WriteRandomXYZWithYZDelta: {
							auto const & operand = fetchOperand<Opcode::_0070WriteRandomXYZWithYZDelta>(instructionPointer);
							if(printDebugOutput) {
								out << "write XYZ #" << operand.index << " with YZ delta: ";
							}

							auto const toNewRawXYZ = shifted(rawXYZs, operand.index);

							toNewRawXYZ->x = toLastRawXYZ->x;
							toNewRawXYZ->y = toLastRawXYZ->y + operand.yDelta;
							toNewRawXYZ->z = toLastRawXYZ->z + operand.zDelta;

							toLastRawXYZ = toNewRawXYZ;

							if(printDebugOutput) {
								out << toNewRawXYZ->x << ' ' << toNewRawXYZ->y << ' ' << toNewRawXYZ->z << '\n';
							}
						} break;

						// 0071 <position0> <position1> <position2>
						// Draw a flat-shaded triangle from the (transformed) positions at the given indices (clockwise) with the
						//	same color as the last flat-shaded primitive.
						case Opcode::_0071DrawNextFlatShadedTriangle: {
							auto const & operand = fetchOperand<Opcode::_0071DrawNextFlatShadedTriangle>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded triangle " << operand.positionIndices[0] << '-'
									<< operand.positionIndices[1] << '-' << operand.positionIndices[2] << '\n';
							}

							// Draw the triangle only if it faces the viewer. (20–30 % of triangles do not face the viewer, and
							//	the rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								rasterizer.rasterizeFlatShadedTriangle(a, b, c, colorPaletteIndexBuffer[0]);
							}

						} break;

						// 0072 <position0> <position1> <position2> <position3>
						// Draw a flat-shaded quad from the (transformed) positions at the given indices (clockwise) with the same
						//	color as the last flat-shaded primitive.
						case Opcode::_0072DrawNextFlatShadedQuad: {
							auto const & operand = fetchOperand<Opcode::_0072DrawNextFlatShadedQuad>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded quad " << operand.positionIndices[0] << '-'
									<< operand.positionIndices[1] << '-' << operand.positionIndices[2] << '-'
									<< operand.positionIndices[3] << '\n';
							}

							// Draw the quad only if it faces the viewer. (20–30 % of quads do not face the viewer, and the
							//	rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								rasterizer.rasterizeFlatShadedQuad(
									a, b, c, atByteOffset(transformedXYZs, operand.positionIndices[3]),
									colorPaletteIndexBuffer[0]
								);
							}

						} break;

						// 0073 <vertices> (<position>)[<vertices>]
						// Draw a flat-shaded <vertices>-sided polygon with the same color as the last flat-shaded primitive. It
						//	consists of at least three vertices; its (transformed) position's indices are given in clockwise order.
						case Opcode::_0073DrawNextFlatShadedPolygon: {
							auto const & operand = fetchOperand<Opcode::_0073DrawNextFlatShadedPolygon>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded polygon ";
							}
							assert("invalid number of vertices in polygon", isWithin<Number>(3, operand.numberOfVertices, maximalNumberOfVerticesPerPolygon));

							auto const toPositionIndices = reinterpret_cast<Word const *>(instructionPointer);

							// Print all XYZ indices.
							if(printDebugOutput) {
								for(auto currentIndexsIndex = 0u;
									currentIndexsIndex < operand.numberOfVertices;
									++currentIndexsIndex
								) {
									auto const positionIndex = toPositionIndices[currentIndexsIndex];

									if(0u < currentIndexsIndex)
										out << '-';
									out << positionIndex;
								} // for each vertex
								out << '\n';
							}

							// Any polygon has three or more vertices. Use them to test whether the polygon faces the viewer
							//	(20–30 % of polygons don't, so rasterizer setup can be saved in this case).
							auto const & a = atByteOffset(transformedXYZs, toPositionIndices[0u]);
							auto const & b = atByteOffset(transformedXYZs, toPositionIndices[1u]);
							auto const & c = atByteOffset(transformedXYZs, toPositionIndices[2u]);
							if(isVisible(a, b, c)) {

								// Triangulate the polygon to a triangle fan. See http://en.wikipedia.org/wiki/Triangle_fan.
								auto const colorPaletteIndex = colorPaletteIndexBuffer[0];
								auto currentTrianglesIndex = operand.numberOfVertices - 3u;
								do {
									rasterizer.rasterizeFlatShadedTriangle(
										// 0-1-2; 0-2-3; 0-3-4; …
										atByteOffset(transformedXYZs, toPositionIndices[0u                        ]),
										atByteOffset(transformedXYZs, toPositionIndices[1u + currentTrianglesIndex]),
										atByteOffset(transformedXYZs, toPositionIndices[2u + currentTrianglesIndex]),
										colorPaletteIndex
									);
								} while(0 != currentTrianglesIndex--);

							}

							instructionPointer += operand.numberOfVertices * sizeof(Word);
						} break;

						// 0038 <color> <position0> <position1> <position2> <position3>
						// Draw a flat-shaded disc with the color at palette index <color> which is enclosed in a quad. The
						//	indices of the quad vertices' (transformed) positions are given in clockwise order.
						// Used to draw the insides of airplane's tires.
						case Opcode::_0038DrawFlatShadedDisc:
						// 007D <color> <position0> <position1> <position2> <position3>
						// Draw a flat-shaded disc with the color at palette index <color> which covers a quad. The indices of
						//	the quad vertices' (transformed) positions are given in clockwise order.
						// Used to draw the wheels of ground vehicles.
						case Opcode::_007DDrawFlatShadedDisc: {
							auto const & operand = fetchOperand<Opcode::_0003DrawFlatShadedQuad>(instructionPointer);
							if(printDebugOutput) {
								out << "draw flat-shaded disc with color " << operand.colorPaletteIndex << ": "
									<< operand.positionIndices[0] << '-' << operand.positionIndices[1] << '-'
									<< operand.positionIndices[2] << '\n';
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							Math::Point<float, 3>  xyz;
							Math::Vector<float, 3> xAxis;
							Math::Vector<float, 3> yAxis;

							// Compute the disc's mid by averaging the four vertices.
							auto const & vertex0 = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & vertex1 = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & vertex2 = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							auto const & vertex3 = atByteOffset(transformedXYZs, operand.positionIndices[3]);
							xyz.x = 0.25f * ((vertex0.x + vertex1.x) + (vertex2.x + vertex3.x));
							xyz.y = 0.25f * ((vertex0.y + vertex1.y) + (vertex2.y + vertex3.y));
							xyz.z = 0.25f * ((vertex0.z + vertex1.z) + (vertex2.z + vertex3.z));

							// Compute the disc's X and Y axis. These equal the vectors from the mid to two consecutive vertices.
							//	For the 0038 version, they are additionally scaled.
							auto const & axisPoint0 = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & axisPoint1 = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							if(Opcode::_0038DrawFlatShadedDisc == currentOpcode) {
								xAxis.x = 0.70710678118654752440084436210485f * (xyz.x - axisPoint0.x);
								xAxis.y = 0.70710678118654752440084436210485f * (xyz.y - axisPoint0.y);
								xAxis.z = 0.70710678118654752440084436210485f * (xyz.z - axisPoint0.z);
								yAxis.x = 0.70710678118654752440084436210485f * (xyz.x - axisPoint1.x);
								yAxis.y = 0.70710678118654752440084436210485f * (xyz.y - axisPoint1.y);
								yAxis.z = 0.70710678118654752440084436210485f * (xyz.z - axisPoint1.z);
							} else {
								xAxis.x = xyz.x - axisPoint0.x;
								xAxis.y = xyz.y - axisPoint0.y;
								xAxis.z = xyz.z - axisPoint0.z;
								yAxis.x = xyz.x - axisPoint1.x;
								yAxis.y = xyz.y - axisPoint1.y;
								yAxis.z = xyz.z - axisPoint1.z;
							}

							rasterizer.rasterizeDisc(xyz, xAxis, yAxis, UnsignedInt1B(operand.colorPaletteIndex));

						} break;

						// 007F <unknown> <number> (<index> <x> <y> <z>)[<number>] 0000
						// Write <number> raw XYZ positions.
						// Used in TFX2 only. <unknown> is 0000 in 'frigate2' and 0004 in 'iftri'. <number> can be zero; in this
						//	case, the terminating 0000 is abandoned.
						case Opcode::_007FWriteRandomXYZs: {
							auto const & operand = fetchOperand<Opcode::_007FWriteRandomXYZs>(instructionPointer);
							if(printDebugOutput) {
								out << "write " << operand.number << " XYZ positions:\n";
							}

							assert("too many points", maximalNumberOfVerticesPerPolygon >= operand.number);
							for(auto i = 0u; i < operand.number; ++i) { // Can be zero!
								auto const & position = fetchOperand<Opcode::_0062WriteRandomXYZ>(instructionPointer);
								if(printDebugOutput) {
									out << position.index << ": " << position.x << ' ' << position.y << ' ' << position.z << '\n';
								}

								auto const toNewRawXYZ = shifted(rawXYZs, position.index);

								toNewRawXYZ->x = position.x;
								toNewRawXYZ->y = position.y;
								toNewRawXYZ->z = position.z;

								toLastRawXYZ = toNewRawXYZ;
							}

							if(0u < operand.number) {
								assert("unknown instruction layout", 0u == *reinterpret_cast<Word const *>(instructionPointer));
								instructionPointer += sizeof(Word);
							}

						} break;

						// 0083 <uBase> <vBase> <uDimension> <vDimension>
						// Limit texture sampling to the given portion (given in pixels). Out-of-bounds accesses are tiled. This is
						//	achieved by computing sample positions through uv % (<uDimension>, <vDimension>) + (<uBase>, <vBase>).
						// Used to duplicate texture portions over large areas, e.g. single windows over entire buildings.
						case Opcode::_0083UseTexturePortion: {
							auto const & operand = fetchOperand<Opcode::_0083UseTexturePortion>(instructionPointer);
							if(printDebugOutput) {
								out << "use texture portion " << operand.uDimension << 'x' << operand.vDimension << " with base "
									<< operand.uBase << '/' << operand.vBase << '\n';
							}

							rasterizer.useTexturePortion(
								operand.uBase, operand.vBase,
								operand.uDimension, operand.vDimension
							);

						} break;

						// 0084
						// Use the whole texture for sampling again. Used to terminate 0083 blocks.
						case Opcode::_0084UseWholeTexture: {
							if(printDebugOutput) {
								out << "use whole texture\n";
							}

							rasterizer.useTexturePortion(0u, 0u, 0u, 0u);

						} break;

						// 008D <number> (<position>)[<number>]
						// Draw a semi-transparent flat-shaded polygon of the given number of vertices with palette color #152.
						// Used to draw afterburner triangles in TAW, and to draw quads of unknown purpose in EF2000.
						case Opcode::_008DDrawAfterburnerPolygon: {
							auto const operand = fetchOperand<Opcode::_008DDrawAfterburnerPolygon>(instructionPointer);
							if(printDebugOutput) {
								out << "draw afterburner triangle:\n";
							}
							assert("invalid number of vertices in polygon", isWithin<Number>(3, operand.numberOfVertices, maximalNumberOfVerticesPerPolygon));

							auto const toPositionIndices = reinterpret_cast<UnsignedInt2B const *>(instructionPointer);

							// Print all XYZ indices.
							if(printDebugOutput) {
								for(auto currentIndexsIndex = 0u;
									currentIndexsIndex < operand.numberOfVertices;
									++currentIndexsIndex
								) {
									auto const positionIndex = toPositionIndices[currentIndexsIndex];

									if(0u < currentIndexsIndex)
										out << '-';
									out << positionIndex;
								} // for each vertex
								out << '\n';
							}

							// Triangulate the polygon to a triangle fan. See http://en.wikipedia.org/wiki/Triangle_fan.
							auto currentTrianglesIndex = operand.numberOfVertices - 3u;
							do {

								rasterizer.rasterizeSemiTransparentFlatShadedTriangle(
									// 0-1-2, 0-2-3, 0-3-4, …
									atByteOffset(transformedXYZs, toPositionIndices[0u                        ]),
									atByteOffset(transformedXYZs, toPositionIndices[1u + currentTrianglesIndex]),
									atByteOffset(transformedXYZs, toPositionIndices[2u + currentTrianglesIndex]),
									152u // exhaust palette color
								);

							} while(0 != currentTrianglesIndex--);

							instructionPointer += operand.numberOfVertices * sizeof(Word);
						} break;

						// 0095 <unknown> <color> <position>
						// Draw a point at the <position>'th (transformed) position with the color at palette index <color>.
						//	<unknown> seems to be legacy; changing it had no visible effect on the game.
						// Used for lights on planes. Probably the dynamic counterpart to 0033.
						case Opcode::_0095DrawPoint: {
							auto const & operand = fetchOperand<Opcode::_0095DrawPoint>(instructionPointer);
							if(printDebugOutput) {
								out << "draw point (color " << operand.colorPaletteIndex << "; position "
									<< operand.positionIndex << ")\n";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							rasterizer.rasterizePoint(
								atByteOffset(transformedXYZs, operand.positionIndex),
								UnsignedInt1B(operand.colorPaletteIndex)
							);

						} break;

						// 0096 <unknown> <color> <position>
						// Draw a large point at the <position>'th (transformed) position with the color at palette index <color>.
						//	<unknown> seems to be legacy; changing it had no visible effect on the game.
						// Used for lights on planes. Probably the dynamic counterpart to 0034.
						case Opcode::_0096DrawLargePoint: {
							auto const & operand = fetchOperand<Opcode::_0096DrawLargePoint>(instructionPointer);
							if(printDebugOutput) {
								out << "draw large point (color " << operand.colorPaletteIndex << "; position "
									<< operand.positionIndex << ")\n";
							}
							assert("invalid color palette index", 255u >= operand.colorPaletteIndex);

							rasterizer.rasterizeLargePoint(
								atByteOffset(transformedXYZs, operand.positionIndex),
								UnsignedInt1B(operand.colorPaletteIndex)
							);

						} break;

						// 0098 <coverage>
						// Multiply the texture's coverage with the factor 31 + <coverage> (in the range of [0, 31]).
						// Used to fade smoke puffs and building shadows.
						case Opcode::_0098Set0088Coverage: {
							auto const & operand = fetchOperand<Opcode::_0098Set0088Coverage>(instructionPointer);
							if(printDebugOutput) {
								out << "set 0088 coverage (";
							}

							currentTextureColor.c = UnsignedInt1B(operand.coverage); // converted upon verification

							if(printDebugOutput) {
								out << currentTextureColor.c << "/255)\n";
							}
						} break;

						// 00A2 <unknown> <position0> <position1> <position2> <position3>
						// Define a four-sided polygon as a shadow caster for the rest of the shape. The indices of its
						//	vertices' (transformed) positions are given in clockwise order.
						case Opcode::_00A2ShadowCaster: {
							auto const & operand = fetchOperand<Opcode::_0003DrawFlatShadedQuad>(instructionPointer); // same format
							if(printDebugOutput) {
								out << "shadow caster " << operand.colorPaletteIndex << " (SKIPPED: unknown): "
									<< operand.positionIndices[0] << '-' << operand.positionIndices[1] << '-'
									<< operand.positionIndices[2] << '\n';
							}
						} break;

						// 00A3 <offset>
						// If true-color textures are available, jump <offset> - 2 bytes.
						case Opcode::_00A3JumpIfAGPAvailable: {
							auto const & operand = fetchOperand<Opcode::_00A3JumpIfAGPAvailable>(instructionPointer);
							if(printDebugOutput) {
								out << "jump " << operand.jumpOffsetInBytes << " B if AGP is available ";
							}

							if(parameters.isAGPAvailable) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								instructionPointer += operand.jumpOffsetInBytes; // verified

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 00A7 <r> <g> <b>
						// Enables blending of 0088 textures with the given 8-bpc sRGB color. Available with true-color textures
						//	only; usually followed by a 00A8 terminator.
						case Opcode::_00A7Set0088Color: {
							auto const & operand = fetchOperand<Opcode::_00A7Set0088Color>(instructionPointer);
							if(printDebugOutput) {
								out << "set 0088 color (" << operand.red << ' ' << operand.green << ' ' << operand.blue << ")\n";
							}
							assert("invalid color value", 255u >= operand.red);
							assert("invalid color value", 255u >= operand.green);
							assert("invalid color value", 255u >= operand.blue);

							currentTextureColor.r = UnsignedInt1B(operand.red);
							currentTextureColor.g = UnsignedInt1B(operand.green);
							currentTextureColor.b = UnsignedInt1B(operand.blue);
							// Preserve coverage; it's set by 0098.

						} break;

						// 00A8
						// Disables 00A7.
						case Opcode::_00A8Reset0088Color: {
							if(printDebugOutput) {
								out << "reset 0088 color\n";
							}

							currentTextureColor.r =
							currentTextureColor.g =
							currentTextureColor.b = 255u;
							// Preserve coverage; it's set by 0098.

						} break;

						// UNCERTAIN INSTRUCTIONS

						// 0041 <unknown> <offset>
						// 'barracks': Same form as 003f, Is the only test value 128 ???
						case Opcode::_0041: {
							auto const & operand = fetchOperand<Opcode::_0041>(instructionPointer);
							if(printDebugOutput) {
								out << "jump if ??? ";
							};

							if(true) { // !TODO!
								if(printDebugOutput) {
									out << "(true)\n";
								}

								// Push the new routine with the current transformation onto the stack.
								//beginRoutine(toDestinationOfJump); // !TODO! decide whether jump or call
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 0051 <position> <unknown>
						// Mark the position at the given index as the base position for a weapon pylon.
						case Opcode::_0051MarkPylonPosition: {
							fetchOperand<Opcode::_0051MarkPylonPosition>(instructionPointer);
							if(printDebugOutput) {
								out << "mark pylon position ";
							}
						} break;

						// 0075 <position>
						// Mark the position at index <position> to spawn a weapon, chaff, smoke, etc.
						case Opcode::_0075TransformSpawnPosition: {
							auto const operand = fetchOperand<Opcode::_0075TransformSpawnPosition>(instructionPointer);
							if(printDebugOutput) {
								out << "transform spawn position ";
							}

							auto const x = float(rawXYZs[operand.positionIndex].x);
							auto const y = float(rawXYZs[operand.positionIndex].y);
							auto const z = float(rawXYZs[operand.positionIndex].z);
							// So, Visual C++ won't cache the transformation matrix but instead reload it from memory for each
							//	and every operation.
							auto const xAxisX = toCurrentRoutine->rawToView.columns[0].x;
							auto const xAxisY = toCurrentRoutine->rawToView.columns[0].y;
							auto const xAxisZ = toCurrentRoutine->rawToView.columns[0].z;
							auto const yAxisX = toCurrentRoutine->rawToView.columns[1].x;
							auto const yAxisY = toCurrentRoutine->rawToView.columns[1].y;
							auto const yAxisZ = toCurrentRoutine->rawToView.columns[1].z;
							auto const zAxisX = toCurrentRoutine->rawToView.columns[2].x;
							auto const zAxisY = toCurrentRoutine->rawToView.columns[2].y;
							auto const zAxisZ = toCurrentRoutine->rawToView.columns[2].z;
							auto const offstX = toCurrentRoutine->rawToView.columns[3].x;
							auto const offstY = toCurrentRoutine->rawToView.columns[3].y;
							auto const offstZ = toCurrentRoutine->rawToView.columns[3].z;
							// Parantheses for less data dependencies.
							transformedXYZs[operand.positionIndex].x = (xAxisX * x + yAxisX * y) + (zAxisX * z + offstX);
							transformedXYZs[operand.positionIndex].y = (xAxisY * x + yAxisY * y) + (zAxisY * z + offstY);
							transformedXYZs[operand.positionIndex].z = (xAxisZ * x + yAxisZ * y) + (zAxisZ * z + offstZ);

							if(printDebugOutput) {
								out << rawXYZs[operand.positionIndex].x << ' ' << rawXYZs[operand.positionIndex].y << ' '
									<< rawXYZs[operand.positionIndex].z << '\n';
							}
						} break;

						// 0076 <offset>
						// If ???, jump <offset> - 2 bytes.
						// 'abtw_1ra': (assume true)
						case Opcode::_0076: {
							auto const & operand = fetchOperand<Opcode::_0076>(instructionPointer);
							if(printDebugOutput) {
								out << "call routine at " << operand.jumpOffsetInBytes << " B if ??? ";
							}

							if(parameters.flag0076DrawTerrain) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

							//	beginRoutine(toDestinationOfJump, callStack, toCurrentRoutine);
								instructionPointer += operand.jumpOffsetInBytes; // !TODO! somehow sure, verification difficult

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 007B <offset>
						// If ???, jump <offset> - 2 bytes.
						// 'abtw_1ra': (assume true)
						case Opcode::_007B: {
							auto const & operand = fetchOperand<Opcode::_007B>(instructionPointer);
							if(printDebugOutput) {
								out << "call routine at " << operand.jumpOffsetInBytes << " B if ??? ";
							}

							if(parameters.flag007B) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

							//	beginRoutine(toDestinationOfJump, callStack, toCurrentRoutine);
								instructionPointer += operand.jumpOffsetInBytes; // !TODO! somehow sure, verification difficult

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 007C <offset>
						// If ???, jump <offset> - 2 bytes.
						// Enables and disables the transparent polygons of the F-22 canopy. Assume true.
						case Opcode::_007C: {
							auto const & operand = fetchOperand<Opcode::_007C>(instructionPointer);
							if(printDebugOutput) {
								out << "call routine at " << operand.jumpOffsetInBytes << " B if ??? ";
							}

							if(parameters.flag007C) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

							//	beginRoutine(toDestinationOfJump, callStack, toCurrentRoutine);
								instructionPointer += operand.jumpOffsetInBytes; // !TODO! somehow sure, verification difficult

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 0086 <position> <unknown>
						// Mark the position at index <position> as a joint to sub-entities, like rudders in the high-detail
						//	F-22 LODs.
						case Opcode::_0086MarkJointPosition: {
							fetchOperand<Opcode::_0086MarkJointPosition>(instructionPointer);
							if(printDebugOutput) {
								out << "mark joint ";
							}
						} break;

						// 0087 <offset>
						// If ???, jump <offset> - 2 bytes. Seems to enable or disable planes.
						// 'a101': (assume true)
						case Opcode::_0087: {
							auto const & operand = fetchOperand<Opcode::_0087>(instructionPointer);
							if(printDebugOutput) {
								out << "call routine at " << operand.jumpOffsetInBytes << " B if ??? ";
							}

							if(parameters.flag0087DrawPlanes) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								beginRoutine(instructionPointer, callStack, toCurrentRoutine); // verified
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 0093 <offset>
						// If ???, jump <offset> - 2 bytes. Seems to enable or disable terrain.
						// 'abtw_1ra': (assume true)
						case Opcode::_0093: {
							auto const & operand = fetchOperand<Opcode::_0093>(instructionPointer);
							if(printDebugOutput) {
								out << "call routine at " << operand.jumpOffsetInBytes << " B if ??? ";
							}

							if(parameters.flag0093DrawDetailedTerrain) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								beginRoutine(instructionPointer, callStack, toCurrentRoutine); // verified
								instructionPointer += operand.jumpOffsetInBytes;

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}

						} break;

						// 0094 <unknown>[2]
						// 'awc_f14': May need to move to unknown jumps section ???
						// http://community.combatsim.com/topic/25920-taw-terrain-format/page__view__findpost__p__5124540
						case Opcode::_0094: {
							auto const & operand = fetchOperand<Opcode::_0094>(instructionPointer);
							if(printDebugOutput) {
								out << "call routine at " << operand.jumpOffsetInBytes << " B if ??? ";
							}

							if(parameters.flag0094) {
								if(printDebugOutput) {
									out << "(true)\n";
								}

								beginRoutine(instructionPointer, callStack, toCurrentRoutine); // GUESS
								instructionPointer += operand.jumpOffsetInBytes;

							//	Rasterizer::Point const point = {
							//		transformedXYZs[operand.unknown],
							//		UnsignedInt1B(operand.unknown)
							//	};
							//	rasterizer.rasterize(point);

							} else {
								if(printDebugOutput) {
									out << "(false)\n";
								}
							}
						} break;

						// 009D <position0> <position1> <position2>
						// Draw a triangle. The indices of its vertices' (transformed) positions are given in clockwise order by
						//	<position0>, <position1> and <position2>. Whether the triangle is flat-shaded, Gouraud-shaded or
						//	textured depends on the material mode set by the last 009F instruction.
						case Opcode::_009DDrawMaterialShadedTriangle: {
							auto const & operand = fetchOperand<Opcode::_009DDrawMaterialShadedTriangle>(instructionPointer);

							if(printDebugOutput) {
								out << "draw material-shaded triangle " << operand.positionIndices[0] << '-'
									<< operand.positionIndices[1] << '-' << operand.positionIndices[2] << " with colors "
									<< colorPaletteIndexBuffer[0] << ", " << colorPaletteIndexBuffer[1] << ", "
									<< colorPaletteIndexBuffer[2] << '\n';
							}

							// Draw the triangle only if it faces the viewer. (20–30 % of triangles do not face the viewer, and
							//	the rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								switch(currentMaterialMode) {

									case materialMode::textured:
										rasterizer.useTexture(currentTexturesIndex, false);
										rasterizer.rasterizeTexturedTriangle(
											a, b, c,
											UVs[0], UVs[1], UVs[2]
										);
										break;

									case materialMode::colored:
									case materialMode::GouraudShaded:
										rasterizer.rasterizeGouraudShadedTriangle(
											a, b, c,
											colorPaletteIndexBuffer[0],
											colorPaletteIndexBuffer[1],
											colorPaletteIndexBuffer[2]
										);
										break;

									case materialMode::flatShaded:
										rasterizer.rasterizeFlatShadedTriangle(a, b, c, colorPaletteIndexBuffer[0]);
										break;

									default:
										assert("forgot a material mode", false);
								} // switch current material mode
							}

						} break;

						// 009E <position0> <position1> <position2> <position3>
						// Draw a quad. The indices of its vertices' (transformed) positions are given in clockwise order by
						//	<position0>, <position1>, <position2> and <position3>. Whether the triangle is flat-shaded,
						//	Gouraud-shaded or textured depends on the material mode set by the last 009F instruction.
						case Opcode::_009EDrawMaterialShadedQuad: {
							auto const & operand = fetchOperand<Opcode::_009EDrawMaterialShadedQuad>(instructionPointer);

							// !TODO! implement surface materials instead of drawing Gouraud-shaded
							if(printDebugOutput) {
								out << "draw material-shaded quad " << operand.positionIndices[0] << '-'
									<< operand.positionIndices[1] << '-' << operand.positionIndices[2] << '-'
									<< operand.positionIndices[3] << " with colors "
									<< colorPaletteIndexBuffer[0] << ", " << colorPaletteIndexBuffer[1] << ", "
									<< colorPaletteIndexBuffer[1] << ", " << colorPaletteIndexBuffer[3] << '\n';
							}

							// Draw the quad as two triangles, if it faces the viewer. (20–30 % of quads do not face the
							//	viewer, and the rasterizer setup can be saved if they are culled right here.)
							auto const & a = atByteOffset(transformedXYZs, operand.positionIndices[0]);
							auto const & b = atByteOffset(transformedXYZs, operand.positionIndices[1]);
							auto const & c = atByteOffset(transformedXYZs, operand.positionIndices[2]);
							if(isVisible(a, b, c)) {
								auto const & d = atByteOffset(transformedXYZs, operand.positionIndices[3]);
								switch(currentMaterialMode) {

									case materialMode::textured:
										rasterizer.useTexture(currentTexturesIndex, false);
										rasterizer.rasterizeTexturedQuad(
											a, b, c, d,
											UVs[0], UVs[1], UVs[2], UVs[3]
										);
										break;

									case materialMode::colored:
									case materialMode::GouraudShaded:
										rasterizer.rasterizeGouraudShadedQuad(
											a, b, c, d,
											colorPaletteIndexBuffer[0],
											colorPaletteIndexBuffer[1],
											colorPaletteIndexBuffer[2],
											colorPaletteIndexBuffer[3]
										);
										break;

									case materialMode::flatShaded:
										rasterizer.rasterizeFlatShadedQuad(
											a, b, c, d,
											colorPaletteIndexBuffer[0]
										);
										break;

									default:
										UNREACHABLE; // forgot a material mode
								} // switch current material mode
							}

						} break;

						// 009F <unknown> <surface> <type>
						// Fetch the next triangle's or quad's material. Whether it is flat-shaded, Gouraud-shaded or textured
						//	depends on the global 'BUILD_TEXTURES' flag as well as on the instruction's type:
						//	• with BUILD_TEXTURES enabled, the rendering mode is read from 'red****.ini'.
						//	• with BUILD_TEXTURES disabled, the rendering mode depends on the instruction's type:
						//		— 0103 <color>: one color is fetched for a flat-shaded quad.
						//		— 0301 <color>[3]: three colors are fetched for a Gouraud-shaded triangle.
						//		— 0401 <color>[4]: four colors are fetched for a Gouraud-shaded quad.
						//		— 0900 FFFF (<U> <V>)[4]: four texture positions are fetched for a textured quad.
						case Opcode::_009FFetchPolygonMaterial: {
							auto const & operand = fetchOperand<Opcode::_009FFetchPolygonMaterial>(instructionPointer);

							if(parameters.BUILD_TEXTURES) {
								UNREACHABLE; // TODO: not yet implemented
							} else {

								switch(operand.type) {

									case 0u: { // was 0x0103 before preprocessing

										currentTexturesIndex = operand.surfaceIndex;
										currentMaterialMode = materialMode::flatShaded;
										if(printDebugOutput) {
											out << "(0103) fetch monochrome quad material " << operand.surfaceIndex;
										}

										// Load the color palette index of the vertex. Must be in the range of [0, 255].
										auto const colorsPaletteIndex = *reinterpret_cast<Word const *>(instructionPointer);
										assert("invalid color palette index", 255u >= colorsPaletteIndex);
										colorPaletteIndexBuffer[0] = UnsignedInt1B(colorsPaletteIndex);
										colorPaletteIndexBuffer[1] = UnsignedInt1B(colorsPaletteIndex);
										colorPaletteIndexBuffer[2] = UnsignedInt1B(colorsPaletteIndex);
										colorPaletteIndexBuffer[3] = UnsignedInt1B(colorsPaletteIndex);

										instructionPointer += sizeof(Word);
									} break;

									case 1u: { // was 0x0301 before preprocessing

										currentTexturesIndex = operand.surfaceIndex;
										currentMaterialMode = materialMode::GouraudShaded;
										if(printDebugOutput) {
											out << "(0301) fetch triangle material " << operand.surfaceIndex;
										}

										// Load the color palette index of each vertex. Those must be in the range of [0, 255].
										auto const toColorsPaletteIndices = reinterpret_cast<Word const *>(instructionPointer);
										assert("invalid color palette index", 255u >= toColorsPaletteIndices[0]);
										assert("invalid color palette index", 255u >= toColorsPaletteIndices[1]);
										assert("invalid color palette index", 255u >= toColorsPaletteIndices[2]);
										colorPaletteIndexBuffer[0] = UnsignedInt1B(toColorsPaletteIndices[0]);
										colorPaletteIndexBuffer[1] = UnsignedInt1B(toColorsPaletteIndices[1]);
										colorPaletteIndexBuffer[2] = UnsignedInt1B(toColorsPaletteIndices[2]);

										instructionPointer += 3u * sizeof(Word);
									} break;

									case 2u: { // was 0x0401 before preprocessing

										currentTexturesIndex = operand.surfaceIndex;
										currentMaterialMode = materialMode::GouraudShaded;
										if(printDebugOutput) {
											out << "(0401) fetch quad material " << operand.surfaceIndex;
										}

										// Load the color palette index of each vertex. Those must be in the range of [0, 255].
										auto const toColorsPaletteIndices = reinterpret_cast<Word const *>(instructionPointer);
										assert("invalid color palette index", 255u >= toColorsPaletteIndices[0]);
										assert("invalid color palette index", 255u >= toColorsPaletteIndices[1]);
										assert("invalid color palette index", 255u >= toColorsPaletteIndices[2]);
										assert("invalid color palette index", 255u >= toColorsPaletteIndices[3]);
										colorPaletteIndexBuffer[0] = UnsignedInt1B(toColorsPaletteIndices[0]);
										colorPaletteIndexBuffer[1] = UnsignedInt1B(toColorsPaletteIndices[1]);
										colorPaletteIndexBuffer[2] = UnsignedInt1B(toColorsPaletteIndices[2]);
										colorPaletteIndexBuffer[3] = UnsignedInt1B(toColorsPaletteIndices[3]);

										instructionPointer += 4u * sizeof(Word);
									} break;

									case 3u: { // was 0x0900 before preprocessing

										currentTexturesIndex = 0u;
										currentMaterialMode = materialMode::textured;
										if(printDebugOutput) {
											out << "(0900) fetch quad UV 0";
										}

										assert("undiscovered instruction layout", 0xFFFF == *reinterpret_cast<Word const *>(instructionPointer));
										instructionPointer += sizeof(Word);

										auto const toUVPositions = reinterpret_cast<UnsignedInt2B const *>(instructionPointer);

										assert("invalid UV coordinate", (255u >= toUVPositions[0]) && (191u >= toUVPositions[1]));
										assert("invalid UV coordinate", (255u >= toUVPositions[2]) && (191u >= toUVPositions[3]));
										assert("invalid UV coordinate", (255u >= toUVPositions[4]) && (191u >= toUVPositions[5]));
										assert("invalid UV coordinate", (255u >= toUVPositions[6]) && (191u >= toUVPositions[7]));
										UVs[0].u = toUVPositions[0];
										UVs[0].v = toUVPositions[1];
										UVs[1].u = toUVPositions[2];
										UVs[1].v = toUVPositions[3];
										UVs[2].u = toUVPositions[4];
										UVs[2].v = toUVPositions[5];
										UVs[3].u = toUVPositions[6];
										UVs[3].v = toUVPositions[7];

										instructionPointer += 8u * sizeof(Word);
									} break;

									default:
										UNREACHABLE;

								} // switch

							} // if 'BUILD_TEXTURES' flag is disabled

							if(printDebugOutput) {
								out << '\n';
							}
						} break;

						// UNKNOWN INSTRUCTIONS

						// 002C <unknown>[6]
						// Used in EF2000 ('frigate2') only.
						case Opcode::_002C: {
							fetchOperand<Opcode::_002C>(instructionPointer);
							if(printDebugOutput) {
								out << "???\n";
							}
						} break;

						// 0036 <unknown>
						// Used in EF2000's 'apc2' only.
						case Opcode::_0036:
						// 004A <unknown>
						// Probably some vertex operation. Changing the value did not have any visible effect on the game.
						// Postponed.
						case Opcode::_004A:
						// 0085 <unknown>
						// Used in EF2000's 'basecol' only.
						case Opcode::_0085: {
							fetchOperand<Opcode::_004A>(instructionPointer);
							if(printDebugOutput) {
								out << "???\n";
							}
						} break;

						// 0052 <unknown>[3]
						// "I can change this line: 0052000e000c000e to 0052000000000000 or 0052ffffffffffff and it makes absolutely
						//	no visible difference in software or Glide mode. So, on this evidence, 0052 does nothing in TAW."
						// http://community.combatsim.com/topic/25920-taw-terrain-format/page__view__findpost__p__5124406
						// http://community.combatsim.com/topic/25920-taw-terrain-format/page__view__findpost__p__5124457
						case Opcode::_0052: {
							fetchOperand<Opcode::_0052>(instructionPointer);
							if(printDebugOutput) {
								out << "legacy?\n";
							}
						} break;

						// 0054
						// 'newhoriz': 'Found at start of certain files. Ignore unless it expects a terminator.'
						// http://community.combatsim.com/topic/25920-taw-terrain-format/page__view__findpost__p__5124626
						case Opcode::_0054:
						// 0074
						// Does not occur in TFX3. Used in EF2000's 'cptefa_h', 'cpttest', 'efa_hold', 'efa_scl', 'efa_shad',
						//	'efacpt', 'efacpt_4', 'efacpt_s' and 'efatast'.
						case Opcode::_0074:
						// 008B
						// Does not occur in TFX3. Used in EF2000's 'efa', 'efa_egl', 'efa_ian', 'new_efa' and 'new_efa1'.
						case Opcode::_008B:
						// 008C
						// Does not occur in TFX3. Used in EF2000's 'efa', 'efa_egl', 'efa_ian', 'new_efa' and 'new_efa1'.
						case Opcode::_008C: {
							if(printDebugOutput) {
								out << "???\n";
							}
						} break;

						// 0097 <unknown>[2]
						// 'ian_*'
						case Opcode::_0097: {
							auto const & operand = fetchOperand<Opcode::_0097>(instructionPointer);
							if(printDebugOutput) {
								out << "???" << operand.unknown[0] << ' ' << operand.unknown[1] << '\n';
							}

							assert("unexpected instruction layout", operand.unknown[0] < maximalNumberOfXYZ);
							assert("unexpected instruction layout", operand.unknown[1] < maximalNumberOfXYZ);

						//	Rasterizer::FlatShadedLineSegment const newLine = {
						//		transformedXYZs[operand.unknown[0]],
						//		transformedXYZs[operand.unknown[1]],
						//		4u
						//	};
						//	rasterizer.rasterize(newLine);

						} break;

						default:
							// If the opcode was unknown, the verification pass would have failed.
							UNREACHABLE;

					} // switch current opcode

					goto processOpcode;

			} catch(
				ErrorType const errorsType
			) {
				assert("call stack corrupted", nullptr != toCurrentRoutine);
				assert("invalid error type", ErrorType::_number >= errorsType);

				ASCIICharacter message[1024];
				errors << Text::format(range(message),
					"rule violated: %s\n"
					"at word #%d (%d B in bytecode)\n"
					"\ncontext:\n"
					"\topcode:\t%04Xh\n",
					errorText[errorsType],
					reinterpret_cast<Word const *>(instructionPointer) - toBytecodesBeginning,
					instructionPointer - reinterpret_cast<Byte const *>(toBytecodesBeginning),
					currentOpcode
				);

				throw Shape::RuntimeException();
			}

			finished:
				return;
		}

		// Instantiate the template so it is found by other modules.
		template void executeBytecode<true>(
			Word const *						toBytecodesBeginning,
			Word const *						toBytecodesEnd,
			SignedInt							viewersDistance,
			UnsignedInt							encodedTimeOfDay,
			ShapeParameters const &				parameters,
			Rasterizer &						rasterizer,
			Math::Similarity<float, 3> const &	worldViewMatrix
		);
		template void executeBytecode<false>(
			Word const *						toBytecodesBeginning,
			Word const *						toBytecodesEnd,
			SignedInt							viewersDistance,
			UnsignedInt							encodedTimeOfDay,
			ShapeParameters const &				parameters,
			Rasterizer &						rasterizer,
			Math::Similarity<float, 3> const &	worldViewMatrix
		);


	} // namespace ADF


} // namespace libTFX