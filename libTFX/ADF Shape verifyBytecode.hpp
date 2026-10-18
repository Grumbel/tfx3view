namespace libTFX {


	namespace ADF {


		// Local helpers.
		namespace {


			typedef Shape::Word Word;


			// Shifts the given pointer by the given offset, in bytes.
			// Used to save multiplications in high-performance code on arrays. Although x86-type CPUs can usually minimize
			//	dependencies on such multiplications using the 'load effective address' instruction, and minimize their latency
			//	with out-of-order execution, this will improve code locality on high-end systems (e.g. Intel Core i7, 4 %
			//	performance improvement in some sections), and reduce address generation unit pressure on low-end systems (e.g.
			//	Intel Atom).
			template <
				typename Type
			> Type * shifted(
				Type * const	pointer,
				Size const		offset
			) {
				static_assert(TypeTraits<Type>::isPOD, "only POD can be addressed byte-wise!");
				assert("invalid array byte index", 0 == (offset % sizeof(Type)));
				return reinterpret_cast<Type *>(reinterpret_cast<Byte *>(pointer) + offset);
			}
			template <
				typename Type
			> Type const * shifted(
				Type const * const	pointer,
				Size const			offset
			) {
				static_assert(TypeTraits<Type>::isPOD, "only POD can be addressed byte-wise!");
				assert("invalid array byte index", 0 == (offset % sizeof(Type)));
				return reinterpret_cast<Type const *>(reinterpret_cast<Byte const *>(pointer) + offset);
			}

			// Reads an operand of the given type from the given instruction pointer. If there is insufficient room, an
			//	exception is thrown.
			template <
				Opcode opcode
			> Operand<opcode> & readOperand(
				Word * &		instructionPointer,
				Word * const	toBytecodesEnd
			) {
				static_assert(0u == (sizeof(Operand<opcode>) % sizeof(Word)), "operand's size is not a multiple of the word size");
				static_assert(__is_pod(Operand<opcode>), "bytecode must be POD");

				// We want to return a pointer the words the instruction pointer points to, casted to an operand.
				auto const toResult = reinterpret_cast<Operand<opcode> *>(instructionPointer);

				// TODO: This is not standard C++ (any pointer must not point behind the end of an array). However, bytecode is
				//	so volatile that no compiler will ever notice.
				instructionPointer = shifted(instructionPointer, sizeof(Operand<opcode>));
				if(instructionPointer > toBytecodesEnd) {
					throw ErrorType::unexpectedEndOfBytecode;
				}

				return *toResult;
			}
			template <
				Opcode opcode
			> Operand<opcode> const & readOperand(
				Word const * & instructionPointer
			) {
				static_assert(0u == (sizeof(Operand<opcode>) % sizeof(Word)), "operand's size is not a multiple of the word size");
				static_assert(__is_pod(Operand<opcode>), "bytecode must be POD");

				// We want to return a pointer the words the instruction pointer points to, casted to an operand.
				auto const toResult = reinterpret_cast<Operand<opcode> const *>(instructionPointer);

				instructionPointer = shifted(instructionPointer, sizeof(Operand<opcode>));

				return *toResult;
			}

			void verifyPositionIndex(
				UnsignedInt const index,
				UnsignedInt const expectedNumberOfXYZs
			) {
				if(index >= expectedNumberOfXYZs) {
					throw ErrorType::invalidXYZIndex;
				}
			}

			void patchTransformedPositionIndex(
				UnsignedInt2B &		index,
				UnsignedInt const	expectedNumberOfXYZs
			) {
				if(index >= expectedNumberOfXYZs) {
					throw ErrorType::invalidXYZIndex;
				}
				index = index * sizeof(Math::Point<float, 3>);
			}

			void patchRawPositionIndex(
				UnsignedInt2B &		index,
				UnsignedInt const	expectedNumberOfXYZs
			) {
				if(index >= expectedNumberOfXYZs) {
					throw ErrorType::invalidXYZIndex;
				}
				index = index * sizeof(Math::Point<SignedInt2B, 3>);
			}

			void verifyColorPaletteIndex(
				UnsignedInt const index
			) {
				if(255u < index) {
					throw ErrorType::invalidColorPaletteIndex;
				}
			}

			void verifyNumberOfVerticesPerPolygon(
				UnsignedInt const number
			) {
				if(false == isWithin<UnsignedInt>(3u, number, maximalNumberOfVerticesPerPolygon)) {
					throw ErrorType::invalidNumberOfVerticesPerPolygon;
				}
			}

			void patchJumpAddress(
				Word const * const	toBytecodesBeginning,
				Word const * const	toCurrentWord,
				SignedInt2B &		offset,
				Word const * const	toBytecodesEnd
			) {
				// Jumps are only valid to word-aligned addresses.
				if(0u != (offset % sizeof(Word))) {
					throw ErrorType::invalidJumpOrCall;
				}

				// The jump points to the instruction's data, but we want to jump to its opcode.
				offset = offset - sizeof(Word);

				auto const toDestinationOfJump = shifted(toCurrentWord, offset);

				// The jump's destination must be within the bytecode.
				// TODO: This is not standard C++ (any pointer must not point behind the end of an array). However, bytecode is
				//	so volatile that no compiler will ever notice.
				if(false == isWithin(toBytecodesBeginning, toDestinationOfJump, toBytecodesEnd)) {
					throw ErrorType::invalidJumpOrCall;
				}
			}

			void verifySufficientRoom(
				Word const * const	toCurrentWord,
				Size const			requiredSize,
				Word const * const	toBytecodesEnd
			) {
				// TODO: This is not standard C++ (any pointer must not point behind the end of an array). However, bytecode is
				//	so volatile that no compiler will ever notice.
				if(shifted(toCurrentWord, requiredSize) > toBytecodesEnd) {
					throw ErrorType::unexpectedEndOfBytecode;
				}
			}


			// Verifies the given bytecode and returns a pointer to the first word behind it. This function serves two purposes:
			//	— Not all .3 files have valid LOD bytecode offsets in their header. This function can be used to parse the file
			//	  and to list the location of each LOD's bytecode.
			//	— Verifying the bytecode's integrity (e.g. all jumps must be in valid range, no unknown instructions must occur)
			//	  omits the need to check the integrity at the time of execution, and therefore greatly enhances performance.
			template <
				bool printDebugOutput	// whether debug output is printed — static evaluation with one copy per function gives
										//	almost five percent performance gain
			> Word * verifyBytecode(
				Word * const		toBytecodesBeginning,
				Word * const		toBytecodesEnd,
				UnsignedInt const	expectedNumberOfXYZs
			) {
				assert("empty bytecode", toBytecodesEnd > toBytecodesBeginning);

				// For performance, raw error types are thrown as exceptions. If an exception actually occurs, they are converted to a
				//	proper static exception at the end of this function.
				try {

					// Parse the entire bytecode.
					auto toCurrentWord = toBytecodesBeginning;
					do {

						// Read the next word. If we reached the end of an LOD, return.
						auto const currentOpcode = *toCurrentWord;
						if(0xFFFF == currentOpcode) {
							*toCurrentWord = Opcode::abort;
							break;
						}
						// Otherwise, interpret it as an opcode.
						if(printDebugOutput) {
							print(currentOpcode);
						}
						++toCurrentWord;

						switch(currentOpcode) {

							// 0000
							case Opcode::_0000Return: {
								if(printDebugOutput) {
									out << "return\n";
								}
							} break;

							// 0001 <color> <position0> <position1>
							case Opcode::_0001DrawFlatShadedLine: {
								auto & operand = readOperand<Opcode::_0001DrawFlatShadedLine>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw flat-shaded line\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
							} break;

							// 005A <color> <position0> <position1> <position2>
							case Opcode::_005A:
							// 0002 <color> <position0> <position1> <position2>
							case Opcode::_0002DrawFlatShadedTriangle: {
								auto & operand = readOperand<Opcode::_0002DrawFlatShadedTriangle>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw flat-shaded triangle\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
							} break;

							// 0003 <color> <position0> <position1> <position2> <position3>
							// 0038 <color> <position0> <position1> <position2> <position3>
							// 007D <color> <position0> <position1> <position2> <position3>
							// 00A2 <color> <position0> <position1> <position2> <position3>
							case Opcode::_0003DrawFlatShadedQuad:
							case Opcode::_0038DrawFlatShadedDisc:
							case Opcode::_007DDrawFlatShadedDisc:
							case Opcode::_00A2ShadowCaster: {
								auto & operand = readOperand<Opcode::_0003DrawFlatShadedQuad>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw flat-shaded quad\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[3], expectedNumberOfXYZs);
							} break;

							// 0004 <color> <vertices> <position>[<vertices>]
							case Opcode::_0004DrawFlatShadedPolygon: {
								auto & operand = readOperand<Opcode::_0004DrawFlatShadedPolygon>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw flat-shaded polygon\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								verifyNumberOfVerticesPerPolygon(operand.numberOfVertices);
								verifySufficientRoom(toCurrentWord, operand.numberOfVertices * sizeof(UnsignedInt2B), toBytecodesEnd);

								// Verify all position indices.
								auto const toPositionIndices = toCurrentWord;
								toCurrentWord += operand.numberOfVertices;
								auto currentIndexsIndex = 0u;
								do {
									patchTransformedPositionIndex(toPositionIndices[currentIndexsIndex], expectedNumberOfXYZs);
								} while(++currentIndexsIndex < operand.numberOfVertices);

							} break;

							// 0007 <offset>
							case Opcode::_0007Jump: {
								auto & operand = readOperand<Opcode::_0007Jump>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0008 <offset>
							case Opcode::_0008Call: {
								auto & operand = readOperand<Opcode::_0008Call>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "call\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0015 <position0> <position1> <position2> <offset>
							case Opcode::_0015JumpIfTriangleIsVisible: {
								auto & operand = readOperand<Opcode::_0015JumpIfTriangleIsVisible>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if triangle is invisible\n";
								}
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 001A <opacity> <color> <position0> <position1> <position2>
							case Opcode::_001ADrawTransparentTriangle: {
								auto & operand = readOperand<Opcode::_001ADrawTransparentTriangle>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw semi-transparent triangle\n";
								}
								if((0x0000 != operand.opacity) && (0x000E != operand.opacity)) {
									// TODO: this happens too often in EF2000
									// throw ErrorType::undiscoveredInstructionLayout;
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
							} break;

							// 001B <opacity> <color> <position0> <position1> <position2> <position3>
							// 003E <opacity> <color> <position0> <position1> <position2> <position3>
							// 007E <opacity> <color> <position0> <position1> <position2> <position3>
							case Opcode::_001BDrawTransparentQuad:
							case Opcode::_003EDrawTransparentDisc:
							case Opcode::_007EDrawTransparentDisc: {
								auto & operand = readOperand<Opcode::_001BDrawTransparentQuad>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw semi-transparent quad\n";
								}
								if((0x0000 != operand.opacity) && (0x000E != operand.opacity)) {
									// TODO: this happens too often in EF2000
									// throw ErrorType::undiscoveredInstructionLayout;
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[3], expectedNumberOfXYZs);
							} break;

							// 001F <unknown> 0000 0000 0000 0000 <unknown> 0000 <unknown> 0000
							case Opcode::_001FStare:
							// 0077 0000 0000 0000 0000 0000 0000 0000 0000 0000
							case Opcode::_0077StareShaky: {
								auto & operand = readOperand<Opcode::_0077StareShaky>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "stare (shaky)\n";
								}

								if(
									(0 != operand.zeroes[1])
								 || (0 != operand.zeroes[2])
								 || (0 != operand.zeroes[3])
								 || (0 != operand.zeroes[4])

								 || (0 != operand.zeroes[6])

								 || (0 != operand.zeroes[8])
								) {
									throw ErrorType::undiscoveredInstructionLayout;
								}

							} break;

							// 0020 <reference> <offset>
							case Opcode::_0020JumpIfParameterIsBelow: {
								auto & operand = readOperand<Opcode::_0020JumpIfParameterIsBelow>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if parameter is below\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0021 <reference> <offset>
							case Opcode::_0021JumpIfParameterEquals: {
								auto & operand = readOperand<Opcode::_0021JumpIfParameterEquals>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if parameter equals\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0022 <reference> <offset>
							case Opcode::_0022JumpIfParameterIsAbove: {
								auto & operand = readOperand<Opcode::_0022JumpIfParameterIsAbove>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if parameter is above\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0024 <reference> <offset>
							case Opcode::_0024DrawSubmeshIfParameterEquals: {
								auto & operand = readOperand<Opcode::_0024DrawSubmeshIfParameterEquals>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw submesh if parameter equals\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0025 <reference> <offset>
							case Opcode::_0025DrawSubmeshIfParameterIsAbove: {
								auto & operand = readOperand<Opcode::_0025DrawSubmeshIfParameterIsAbove>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw submesh if parameter is above\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0026 <threshold> <offset>
							case Opcode::_0026JumpIfDistanceIsBelow: {
								auto & operand = readOperand<Opcode::_0026JumpIfDistanceIsBelow>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if distance is below\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0027 <threshold> <offset>
							case Opcode::_0027JumpIfDistanceIsAboveOrEquals: {
								auto & operand = readOperand<Opcode::_0027JumpIfDistanceIsAboveOrEquals>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if distance is above or equals\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 002D <translation> <offset>
							case Opcode::_002DDrawDisplacedSubmesh: {
								auto & operand = readOperand<Opcode::_002DDrawDisplacedSubmesh>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw submesh with XYZ offset\n";
								}
								patchRawPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 002E <texture> <number> for each <number>[<u> <v>]
							// 0047 <texture> <number> for each <number>[<u> <v>]
							case Opcode::_002EFetchPolygonUV:
							case Opcode::_0047FetchPolygonUV: {
								auto & operand = readOperand<Opcode::_002EFetchPolygonUV>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write polygon UV\n";
								}

								// There must always be at least one UV to read or the instruction would be needless.
								if(false == isWithin<UnsignedInt>(1u, operand.size, maximalNumberOfVerticesPerPolygon)) {
									throw ErrorType::invalidNumberOfVerticesPerPolygon;
								}
								verifySufficientRoom(toCurrentWord, operand.size * 2 * sizeof(UnsignedInt2B), toBytecodesEnd);

								// The number of UVs is fine, but for faster pointer math in our innermost loop we'd rather
								//	compare to the size, in bytes.
								operand.size = operand.size * 2 * sizeof(UnsignedInt2B);

								// In 002E, the texture index must be zero. In 0047, the texture index is relative to the first
								//	*static* texture in the 3D file, i.e., must be incremented.
								if(Opcode::_002EFetchPolygonUV == currentOpcode) {
									if(0 != operand.textureIndex) {
										throw ErrorType::undiscoveredInstructionLayout;
									}
								} else {
									if(operand.textureIndex >= ThreeDFile::capacity - 1u) {
										throw ErrorType::invalidTextureIndex;
									}
									++operand.textureIndex;
								}

								toCurrentWord = shifted(toCurrentWord, operand.size);
							} break;

							// 002F <vertices> for each <vertices>[<index>]
							// 008E <vertices> for each <vertices>[<index>]
							// 0088 <vertices> for each <vertices>[<index>]
							case Opcode::_002FDrawSolidTexturedPolygon:
							case Opcode::_008EDrawMaskedTexturedPolygon:
							case Opcode::_0088DrawBlendedTexturedPolygon: {
								auto & operand = readOperand<Opcode::_002FDrawSolidTexturedPolygon>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw textured polygon\n";
								}
								verifyNumberOfVerticesPerPolygon(operand.numberOfVertices);
								verifySufficientRoom(toCurrentWord, operand.numberOfVertices * sizeof(UnsignedInt2B), toBytecodesEnd);

								// Verify all position indices.
								auto const toPositionIndices = toCurrentWord;
								toCurrentWord += operand.numberOfVertices;
								auto currentIndexsIndex = 0u;
								do {
									patchTransformedPositionIndex(toPositionIndices[currentIndexsIndex], expectedNumberOfXYZs);
								} while(++currentIndexsIndex < operand.numberOfVertices);

							} break;

							// 0030 <unit length>
							case Opcode::_0030DefineUnitLength: {
								auto & operand = readOperand<Opcode::_0030DefineUnitLength>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "define unit length\n";
								}

								if(0 == operand.unitLength) {
									throw ErrorType::invalidUnitLength;
								}
							} break;

							// 0031 <number> (<color>)[<number>]
							case Opcode::_0031PushPolygonColors: {
								auto & operand = readOperand<Opcode::_0031PushPolygonColors>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "push polygon colors\n";
								}
								verifyNumberOfVerticesPerPolygon(operand.numberOfVertices);
								verifySufficientRoom(toCurrentWord, sizeof(Word) * operand.numberOfVertices, toBytecodesEnd);
								auto i = operand.numberOfVertices - 1u;
								do {
									verifyColorPaletteIndex(*toCurrentWord);
									++toCurrentWord;
								} while(0 != i--);
							} break;

							// 0032 <vertices> (<index>)[<vertices>]
							case Opcode::_0032DrawGouraudShadedPolygon: {
								auto & operand = readOperand<Opcode::_0032DrawGouraudShadedPolygon>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw Gouraud-shaded polygon\n";
								}
								verifyNumberOfVerticesPerPolygon(operand.numberOfVertices);
								verifySufficientRoom(toCurrentWord, sizeof(Word) * operand.numberOfVertices, toBytecodesEnd);
								auto i = operand.numberOfVertices - 1u;
								do {
									patchTransformedPositionIndex(*toCurrentWord, expectedNumberOfXYZs);
									++toCurrentWord;
								} while(0 != i--);
							} break;

							// 0033 <color> <position>
							case Opcode::_0033DrawPoint: {
								auto & operand = readOperand<Opcode::_0033DrawPoint>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw point\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
							} break;

							// 0034 <unknown> <color> <position>
							case Opcode::_0034DrawLargePoint: {
								auto & operand = readOperand<Opcode::_0034DrawLargePoint>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw large point\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
							} break;

							// 0037 <divisor>
							case Opcode::_0037PushFogDistance: {
								auto & operand = readOperand<Opcode::_0037PushFogDistance>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "push fog distance (legacy, skipped)\n";
								}

								// Prevent division by zero. TAW would crash then.
								if(0 >= operand.fogDistanceDivisor) {
									throw ErrorType::invalidFogDistance;
								}

							} break;

							// 0039 <unknown> <color> <position0> <position1>
							case Opcode::_0039DrawPoints: {
								auto & operand = readOperand<Opcode::_0039DrawPoints>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw points\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								operand.number /= 4u;
								if(false == isWithin(
									Rasterizer::minimalNumberOfDotsPerLineSegment,
									UnsignedInt(operand.number),
									Rasterizer::maximalNumberOfDotsPerLineSegment
								)) {
									throw ErrorType::invalidNumberOfVerticesPerPolygon;
								}
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
							} break;

							// 003F <time> <offset>
							case Opcode::_003FDrawSubmeshIfTODEquals: {
								auto & operand = readOperand<Opcode::_003FDrawSubmeshIfTODEquals>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "call a routine at specific time of day\n";
								}

								// The test is:
								//
								//		auto const timeOfDay = 1u << encodedTimeOfDay;
								//		if(operand.time == timeOfDay) {
								//
								// The first forumla can be resolved for any encoded time of day:
								//
								//		(TOD)	(operand.time)
								//		0		1
								//		1		2
								//		2		4
								//		3		8
								//		4		16
								//		5		32
								//		6		64
								//		7		128
								//		8		256
								//
								// All we need to do is reverse the conversion.
									   if(  1u == operand.time) {
									operand.time = 0u;
								} else if(  2u == operand.time) {
									operand.time = 1u;
								} else if(  4u == operand.time) {
									operand.time = 2u;
								} else if(  8u == operand.time) {
									operand.time = 3u;
								} else if( 16u == operand.time) {
									operand.time = 4u;
								} else if( 32u == operand.time) {
									operand.time = 5u;
								} else if( 64u == operand.time) {
									operand.time = 6u;
								} else if(128u == operand.time) {
									operand.time = 7u;
								} else if(256u == operand.time) {
									operand.time = 8u;
								} else {
									throw ErrorType::undiscoveredInstructionLayout;
								}

								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0040 <time> <offset>
							// 0042 <time> <offset>
							case Opcode::_0040DrawSubmeshIfTODIsAbove:
							case Opcode::_0042DrawSubmeshIfTODIsAbove: {
								auto & operand = readOperand<Opcode::_003FDrawSubmeshIfTODEquals>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "call a routine at some time of day\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0043 <time> <offset>
							// 0045 <time> <offset>
							case Opcode::_0043JumpIfTODIsAbove:
							case Opcode::_0045JumpIfTODIsAbove: {
								auto & operand = readOperand<Opcode::_0043JumpIfTODIsAbove>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if time of day is above or equals\n";
								}

								// The test is:
								//
								//		auto const timeOfDay = (2u << encodedTimeOfDay) - 1u;
								//		if(operand.time <= timeOfDay)
								//
								// The first forumla can be resolved for any encoded time of day:
								//
								//		(TOD)	(operand.time)
								//		0		1
								//		1		3
								//		2		7
								//		3		15
								//		4		31
								//		5		63
								//		6		127
								//		7		255
								//		8		511
								//
								// All we need to do is reverse the conversion.
									   if(511u <= operand.time) {
									operand.time = 8u;
								} else if(255u <= operand.time) {
									operand.time = 7u;
								} else if(127u <= operand.time) {
									operand.time = 6u;
								} else if( 63u <= operand.time) {
									operand.time = 5u;
								} else if( 31u <= operand.time) {
									operand.time = 4u;
								} else if( 15u <= operand.time) {
									operand.time = 3u;
								} else if(  7u <= operand.time) {
									operand.time = 2u;
								} else if(  3u <= operand.time) {
									operand.time = 1u;
								} else if(  1u <= operand.time) {
									operand.time = 0u;
								} else {
									throw ErrorType::undiscoveredInstructionLayout;
								}

								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0048 <index>
							case Opcode::_0048SelectActiveParameter: {
								auto & operand = readOperand<Opcode::_0048SelectActiveParameter>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "select parameter\n";
								}
								if(19u <= operand.parametersIndex) {
									throw ErrorType::invalidParameterSelected;
								}
							} break;

							// 0049 <xRotation> <yRotation> <zRotation> 0000 0000 0000 0000 0000 0000 <translation> <offset>
							case Opcode::_0049DrawTransformedSubmesh: {
								auto & operand = readOperand<Opcode::_0049DrawTransformedSubmesh>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw submesh with ZXY rotation degrees; translate\n";
								}
								// These seem to be zero always. Might be some scratch memory to build up a 3×3 matrix.
								if( (0 != operand.zeroes[0])
								 || (0 != operand.zeroes[1])
								 || (0 != operand.zeroes[2])
								 || (0 != operand.zeroes[3])
								 || (0 != operand.zeroes[4])
								 || (0 != operand.zeroes[5])
								) {
									throw ErrorType::undiscoveredInstructionLayout;
								}

								operand.yaw = UnsignedInt2B(0u - operand.yaw); // this one is negated for us

								patchRawPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 004B <mask> <offset>
							case Opcode::_004BDrawStaringSubmesh: {
								auto & operand = readOperand<Opcode::_004BDrawStaringSubmesh>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw a staring submesh if sprites are enabled\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 004C <color0|color1> <zero|color2>
							case Opcode::_004CFetchTriangleColors: {
								auto & operand = readOperand<Opcode::_004CFetchTriangleColors>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "fetch triangle colors\n";
								}
								if(0 != operand.zero) {
									throw ErrorType::undiscoveredInstructionLayout;
								}
								// No need to test for out-of-bounds accesses as the palette indices are only 8 bits large.
							} break;

							// 004D <position0> <position1> <position2>
							// 0080 <position0> <position1> <position2>
							case Opcode::_004DDrawGouraudShadedTriangle:
							case Opcode::_0080DrawGouraudShadedTriangle: {
								auto & operand = readOperand<Opcode::_0080DrawGouraudShadedTriangle>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw Gouraud-shaded triangle\n";
								}
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
							} break;

							// 004E <color0|color1> <color3|color2>
							case Opcode::_004EFetchQuadColors: {
								readOperand<Opcode::_004EFetchQuadColors>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "fetch quad colors\n";
								}
								// No need to test for out-of-bounds accesses as the palette indices are only 8 bits large.
							} break;

							// 004F <position0> <position1> <position2> <position3>
							// 0081 <position0> <position1> <position2> <position3>
							case Opcode::_004FDrawGouraudShadedQuad:
							case Opcode::_0081DrawGouraudShadedQuad: {
								auto & operand = readOperand<Opcode::_0081DrawGouraudShadedQuad>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw Gouraud-shaded quad\n";
								}
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[3], expectedNumberOfXYZs);
							} break;

							// 0053 <number> <base index> (<x> <y> <z>)[<number>]
							case Opcode::_0053WriteXYZs: {
								auto & operand = readOperand<Opcode::_0053WriteXYZs>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ's\n";
								}
								if(0 == operand.endOffset) {
									throw ErrorType::undiscoveredInstructionLayout;
								}
								auto const baseIndex = operand.startOffset;
								auto const numberOfRawXYZs = operand.endOffset;

								verifyPositionIndex(baseIndex + numberOfRawXYZs - 1u, expectedNumberOfXYZs);
								// Convert the base index to a size to save address computation.
								patchRawPositionIndex(operand.startOffset, expectedNumberOfXYZs);
								// Convert the number to a size offset to save address computation.
								operand.endOffset = 3u * sizeof(SignedInt2B) * (baseIndex + numberOfRawXYZs);

								verifySufficientRoom(toCurrentWord, 3 * sizeof(Word) * numberOfRawXYZs, toBytecodesEnd);
								toCurrentWord += 3u * numberOfRawXYZs;
							} break;

							// 005C <color> <position> <radius>
							case Opcode::_005CDrawSphere: {
								auto & operand = readOperand<Opcode::_005CDrawSphere>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw sphere\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
							} break;

							// 005D <unknown> <color> <position> <radius>
							case Opcode::_005DDrawSemiTransparentSphere: {
								auto & operand = readOperand<Opcode::_005DDrawSemiTransparentSphere>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw semi-transparent flat-shaded sphere\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
							} break;

							// 005F <number> (<color> <position> <radius>)[<number>]
							case Opcode::_005FDrawSpheres: {
								auto & operand = readOperand<Opcode::_005FDrawSpheres>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw spheres\n";
								}
								if(false == isWithin<UnsignedInt>(1, operand.number, maximalNumberOfVerticesPerPolygon)) {
									throw ErrorType::invalidNumberOfVerticesPerPolygon;
								}

								// Verify each sphere.
								auto i = operand.number - 1u;
								do {
									auto & sphereData = readOperand<Opcode::_005CDrawSphere>(toCurrentWord, toBytecodesEnd);
									verifyColorPaletteIndex(sphereData.colorPaletteIndex);
									patchTransformedPositionIndex(sphereData.positionIndex, expectedNumberOfXYZs);
								} while(0 != i--);

							} break;

							// 0060 <number> (<unknown> <color> <position> <radius>)[<number>]
							case Opcode::_0060DrawSemiTransparentSpheres: {
								auto & operand = readOperand<Opcode::_0060DrawSemiTransparentSpheres>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw semi-transparent spheres\n";
								}
								if(false == isWithin<UnsignedInt>(1, operand.number, maximalNumberOfVerticesPerPolygon)) {
									throw ErrorType::invalidNumberOfVerticesPerPolygon;
								}

								// Verify each sphere.
								auto i = operand.number - 1u;
								do {
									auto & sphereData = readOperand<Opcode::_005DDrawSemiTransparentSphere>(toCurrentWord, toBytecodesEnd);
									verifyColorPaletteIndex(sphereData.colorPaletteIndex);
									patchTransformedPositionIndex(sphereData.positionIndex, expectedNumberOfXYZs);
								} while(0 != i--);

							} break;

							// 0061 <number> <offset>
							case Opcode::_0061TransformXYZ: {
								auto & operand = readOperand<Opcode::_0061TransformXYZ>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "transform XYZ's\n";
								}
								if(0u == operand.endIndex) {
									throw ErrorType::undiscoveredInstructionLayout;
								}
								operand.endIndex = operand.startIndex + operand.endIndex;
								verifyPositionIndex(operand.endIndex - 1u, expectedNumberOfXYZs);
								// patchRawPositionIndex(operand.offset, expectedNumberOfXYZs); we need the index here
							} break;

							// 0062 <index> <x> <y> <z>
							case Opcode::_0062WriteRandomXYZ: {
								auto & operand = readOperand<Opcode::_0062WriteRandomXYZ>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 0063 <x> <y> <z>
							case Opcode::_0063WriteNextXYZWithXYZDelta: {
								readOperand<Opcode::_0063WriteNextXYZWithXYZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write next XYZ with XYZ delta: ";
								}
							} break;

							// 0064 <x>
							case Opcode::_0064WriteNextXYZWithXDelta: {
								readOperand<Opcode::_0064WriteNextXYZWithXDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write next XYZ with X delta\n";
								}
							} break;

							// 0065 <y>
							case Opcode::_0065WriteNextXYZWithYDelta: {
								readOperand<Opcode::_0065WriteNextXYZWithYDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write next XYZ with Y delta\n";
								}
							} break;

							// 0066 <z>
							case Opcode::_0066WriteNextXYZWithZDelta: {
								readOperand<Opcode::_0066WriteNextXYZWithZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write next XYZ with Z delta\n";
								}
							} break;

							// 0067 <x> <y>
							case Opcode::_0067WriteNextXYZWithXYDelta: {
								readOperand<Opcode::_0067WriteNextXYZWithXYDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write next XYZ with XY delta\n";
								}
							} break;

							// 0068 <x> <z>
							case Opcode::_0068WriteNextXYZWithXZDelta: {
								readOperand<Opcode::_0068WriteNextXYZWithXZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write next XYZ with XZ delta\n";
								}
							} break;

							// 0069 <y> <z>
							case Opcode::_0069WriteNextXYZWithYZDelta: {
								readOperand<Opcode::_0069WriteNextXYZWithYZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write next XYZ with YZ delta\n";
								}
							} break;

							// 006A <x> <y> <z> <index>
							case Opcode::_006AWriteRandomXYZWithXYZDelta: {
								auto & operand = readOperand<Opcode::_006AWriteRandomXYZWithXYZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ with XYZ delta\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 006B <x> <index>
							case Opcode::_006BWriteRandomXYZWithXDelta: {
								auto & operand = readOperand<Opcode::_006BWriteRandomXYZWithXDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ with X delta\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 006C <y> <index>
							case Opcode::_006CWriteRandomXYZWithYDelta: {
								auto & operand = readOperand<Opcode::_006CWriteRandomXYZWithYDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ with Y delta\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 006D <z> <index>
							case Opcode::_006DWriteRandomXYZWithZDelta: {
								auto & operand = readOperand<Opcode::_006DWriteRandomXYZWithZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ with Z delta\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 006E <x> <y> <index>
							case Opcode::_006EWriteRandomXYZWithXYDelta: {
								auto & operand = readOperand<Opcode::_006EWriteRandomXYZWithXYDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ with XY delta:\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 006F <x> <z> <index>
							case Opcode::_006FWriteRandomXYZWithXZDelta: {
								auto & operand = readOperand<Opcode::_006FWriteRandomXYZWithXZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ with XZ delta\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 0070 <y> <z> <index>
							case Opcode::_0070WriteRandomXYZWithYZDelta: {
								auto & operand = readOperand<Opcode::_0070WriteRandomXYZWithYZDelta>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write XYZ with YZ delta\n";
								}
								patchRawPositionIndex(operand.index, expectedNumberOfXYZs);
							} break;

							// 0071 <position0> <position1> <position2>
							// 009D <position0> <position1> <position2>
							case Opcode::_0071DrawNextFlatShadedTriangle:
							case Opcode::_009DDrawMaterialShadedTriangle: {
								auto & operand = readOperand<Opcode::_0071DrawNextFlatShadedTriangle>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw flat/material-shaded triangle\n";
								}
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
							} break;

							// 0072 <position0> <position1> <position2> <position3>
							// 009E <position0> <position1> <position2> <position3>
							case Opcode::_0072DrawNextFlatShadedQuad:
							case Opcode::_009EDrawMaterialShadedQuad: {
								auto & operand = readOperand<Opcode::_0072DrawNextFlatShadedQuad>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw flat/material-shaded quad\n";
								}
								patchTransformedPositionIndex(operand.positionIndices[0], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[1], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[2], expectedNumberOfXYZs);
								patchTransformedPositionIndex(operand.positionIndices[3], expectedNumberOfXYZs);
							} break;

							// 0073 <vertices> (<position>)[<vertices>]
							case Opcode::_0073DrawNextFlatShadedPolygon: {
								auto & operand = readOperand<Opcode::_0073DrawNextFlatShadedPolygon>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw flat-shaded polygon\n";
								}
								verifyNumberOfVerticesPerPolygon(operand.numberOfVertices);
								verifySufficientRoom(toCurrentWord, operand.numberOfVertices * sizeof(UnsignedInt2B), toBytecodesEnd);

								// Verify all position indices.
								auto const toPositionIndices = toCurrentWord;
								toCurrentWord += operand.numberOfVertices;
								auto currentIndexsIndex = 0u;
								do {
									patchTransformedPositionIndex(toPositionIndices[currentIndexsIndex], expectedNumberOfXYZs);
								} while(++currentIndexsIndex < operand.numberOfVertices);

							} break;

							// 007F 0000 <number> (<index> <x> <y> <z>)[<number>] 0000
							case Opcode::_007FWriteRandomXYZs: {
								auto & operand = readOperand<Opcode::_007FWriteRandomXYZs>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "write " << operand.number << " XYZ positions:\n";
								}
								UnsignedInt const number = operand.number;

								if(maximalNumberOfVerticesPerPolygon < number) {
									throw ErrorType::invalidNumberOfVerticesPerPolygon;
								}
								verifySufficientRoom(toCurrentWord, sizeof(Operand<Opcode::_0062WriteRandomXYZ>) * number, toBytecodesEnd);

								for(auto i = 0u; i < number; ++i) {
									auto & position = readOperand<Opcode::_0062WriteRandomXYZ>(toCurrentWord, toBytecodesEnd);
									if(printDebugOutput) {
										out << position.index << ": " << position.x << ' ' << position.y << ' ' << position.z << '\n';
									}
									patchRawPositionIndex(position.index, expectedNumberOfXYZs);
								} // for each raw position

								if(0u < number) {
									verifySufficientRoom(toCurrentWord, sizeof(Word) * number, toBytecodesEnd);
									if(0x0000 != *toCurrentWord) {
										throw ErrorType::undiscoveredInstructionLayout;
									}
									++toCurrentWord;
								}

							} break;

							// 0083 <uBase> <vBase> <uDimension> <vDimension>
							case Opcode::_0083UseTexturePortion: {
								auto & operand = readOperand<Opcode::_0083UseTexturePortion>(toCurrentWord, toBytecodesEnd);

								if(0 == operand.uDimension || 0 == operand.vDimension) {
									throw ErrorType::undiscoveredInstructionLayout;
								}

								if(printDebugOutput) {
									out << "use texture portion\n";
								}

							} break;

							// 0084
							case Opcode::_0084UseWholeTexture: {
								if(printDebugOutput) {
									out << "use whole texture\n";
								}
							} break;

							// 008D <number> (<position>)[<number>]
							case Opcode::_008DDrawAfterburnerPolygon: {
								auto & operand = readOperand<Opcode::_008DDrawAfterburnerPolygon>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw afterburner polygon\n";
								}
								verifyNumberOfVerticesPerPolygon(operand.numberOfVertices);
								verifySufficientRoom(toCurrentWord, sizeof(Word) * operand.numberOfVertices, toBytecodesEnd);
								auto i = operand.numberOfVertices - 1u;
								do {
									patchTransformedPositionIndex(*toCurrentWord, expectedNumberOfXYZs);
									++toCurrentWord;
								} while(0 != i--);
							} break;

							// 0095 <unknown> <color> <position>
							case Opcode::_0095DrawPoint: {
								auto & operand = readOperand<Opcode::_0095DrawPoint>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw point\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
							} break;

							// 0096 <unknown> <color> <position>
							case Opcode::_0096DrawLargePoint: {
								auto & operand = readOperand<Opcode::_0096DrawLargePoint>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "draw large point\n";
								}
								verifyColorPaletteIndex(operand.colorPaletteIndex);
								patchTransformedPositionIndex(operand.positionIndex, expectedNumberOfXYZs);
							} break;

							// 0098 <coverage>
							case Opcode::_0098Set0088Coverage: {
								auto & operand = readOperand<Opcode::_0098Set0088Coverage>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "set 0088 coverage\n";
								}
								if(false == isWithin<SignedInt>(-31, operand.coverage, 31)) {
									throw ErrorType::invalidColorValue;
								}
								// TODO: I'm not exactly sure on this one …
								operand.coverage = Graphics::_5to8(UnsignedInt1B(31 + operand.coverage) % 32u);
							} break;

							// 00A3 <offset>
							case Opcode::_00A3JumpIfAGPAvailable: {
								auto & operand = readOperand<Opcode::_00A3JumpIfAGPAvailable>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if AGP is available\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 00A7 <r> <g> <b>
							case Opcode::_00A7Set0088Color: {
								auto & operand = readOperand<Opcode::_00A7Set0088Color>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "set 0088 color\n";
								}
								// The colors must be within the 0…255 range.
								if((255u < operand.red) || (255u < operand.green) || (255u < operand.blue)) {
									throw ErrorType::invalidColorValue;
								}
							} break;

							// 00A8
							case Opcode::_00A8Reset0088Color: {
								if(printDebugOutput) {
									out << "reset 0088 color\n";
								}
							} break;

							// 0041 <unknown> <offset>
							// 0094 <unknown> <offset>
							case Opcode::_0041:
							case Opcode::_0094: {
								auto & operand = readOperand<Opcode::_0041>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "jump if ???\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0051 <position> <unknown>
							case Opcode::_0051MarkPylonPosition: {
								auto & operand = readOperand<Opcode::_0051MarkPylonPosition>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "mark pylon position\n";
								}
								if(operand.positionIndex >= expectedNumberOfXYZs) {
									throw ErrorType::invalidXYZIndex;
								}
							} break;

							// 0075 <position>
							case Opcode::_0075TransformSpawnPosition: {
								readOperand<Opcode::_0075TransformSpawnPosition>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "transform spawn position\n";
								}
							} break;

							// 0076 <offset>
							// 007B <offset>
							// 007C <offset>
							// 0087 <offset>
							// 0093 <offset>
							case Opcode::_0076:
							case Opcode::_007B:
							case Opcode::_007C:
							case Opcode::_0087:
							case Opcode::_0093: {
								auto & operand = readOperand<Opcode::_0076>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "call routine if ???\n";
								}
								patchJumpAddress(toBytecodesBeginning, toCurrentWord, operand.jumpOffsetInBytes, toBytecodesEnd);
							} break;

							// 0086 <position> <unknown>
							case Opcode::_0086MarkJointPosition: {
								auto & operand = readOperand<Opcode::_0086MarkJointPosition>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "mark joint\n";
								}
								if(operand.positionIndex >= expectedNumberOfXYZs) {
									throw ErrorType::invalidXYZIndex;
								}
							} break;

							// 009F <unknown> <surface> <type>
							//	— 0103 <color>: one color is fetched for a flat-shaded quad.
							//	— 0301 <color>[3]: three colors are fetched for a Gouraud-shaded triangle.
							//	— 0401 <color>[4]: four colors are fetched for a Gouraud-shaded quad.
							//	— 0900 FFFF (<U> <V>)[4]: four texture positions are fetched for a textured quad.
							case Opcode::_009FFetchPolygonMaterial: {
								auto & operand = readOperand<Opcode::_009FFetchPolygonMaterial>(toCurrentWord, toBytecodesEnd);

								if(0x0103 == operand.type) {
									if(operand.surfaceIndex >= ThreeDFile::capacity - 1u) {
										throw ErrorType::invalidTextureIndex;
									}
									operand.type = 0u;
									++operand.surfaceIndex;
									verifyColorPaletteIndex(*(toCurrentWord++));
								} else if(0x0301 == operand.type) {
									verifySufficientRoom(toCurrentWord, 3 * sizeof(UnsignedInt2B), toBytecodesEnd);

									if(operand.surfaceIndex >= ThreeDFile::capacity - 1u) {
										throw ErrorType::invalidTextureIndex;
									}
									operand.type = 1u;
									++operand.surfaceIndex;
									auto const toColorPaletteIndices = toCurrentWord;
									verifyColorPaletteIndex(toColorPaletteIndices[0]);
									verifyColorPaletteIndex(toColorPaletteIndices[1]);
									verifyColorPaletteIndex(toColorPaletteIndices[2]);
									toCurrentWord += 3;

								} else if(0x0401 == operand.type) {
									verifySufficientRoom(toCurrentWord, 4 * sizeof(UnsignedInt2B), toBytecodesEnd);

									if(operand.surfaceIndex >= ThreeDFile::capacity - 1u) {
										throw ErrorType::invalidTextureIndex;
									}
									operand.type = 2u;
									++operand.surfaceIndex;
									auto const toColorPaletteIndices = toCurrentWord;
									verifyColorPaletteIndex(toColorPaletteIndices[0]);
									verifyColorPaletteIndex(toColorPaletteIndices[1]);
									verifyColorPaletteIndex(toColorPaletteIndices[2]);
									verifyColorPaletteIndex(toColorPaletteIndices[3]);
									toCurrentWord += 4;

								} else if(0x0900 == operand.type) {
									verifySufficientRoom(toCurrentWord, 9 * sizeof(Word), toBytecodesEnd);

									if(0xFFFF != *toCurrentWord) {
										throw ErrorType::undiscoveredInstructionLayout;
									}
									operand.type = 3u;
									++toCurrentWord;

									// Load the color palette index of each vertex. Those must be in the range of [0, 255].
									auto const toUVPositions = reinterpret_cast<UnsignedInt2B *>(toCurrentWord);

									if( (255u < toUVPositions[0]) || (191u < toUVPositions[1])
									 || (255u < toUVPositions[2]) || (191u < toUVPositions[3])
									 || (255u < toUVPositions[4]) || (191u < toUVPositions[5])
									 || (255u < toUVPositions[6]) || (191u < toUVPositions[7])
									) {
										throw ErrorType::invalidTextureCoordinate;
									}
									toCurrentWord += 8;

								} else {
									throw ErrorType::undiscoveredInstructionLayout;
								}

							} break;

							// UNKNOWN INSTRUCTIONS

							// 002C <unknown>
							case Opcode::_002C: {
								readOperand<Opcode::_002C>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "???\n";
								}
							} break;

							// 0036 <unknown>
							case Opcode::_0036:
							// 004A <unknown>
							case Opcode::_004A:
							// 0085 <unknown>
							case Opcode::_0085: {
								readOperand<Opcode::_004A>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "???\n";
								}
							} break;

							// 0052 <unknown>[3]
							case Opcode::_0052: {
								readOperand<Opcode::_0052>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "legacy?\n";
								}
							} break;

							// 0054
							case Opcode::_0054:
							// 0074
							case Opcode::_0074:
							// 008B
							case Opcode::_008B:
							// 008C
							case Opcode::_008C: {
								if(printDebugOutput) {
									out << "???\n";
								}
							} break;

							// 0097 <unknown>[2]
							case Opcode::_0097: {
								readOperand<Opcode::_0097>(toCurrentWord, toBytecodesEnd);
								if(printDebugOutput) {
									out << "???\n";
								}
							} break;

							default:
								throw ErrorType::unknownInstruction;

						} // switch current opcode
					} while(toCurrentWord < toBytecodesEnd);

					if(printDebugOutput) {
						out << "bytecode successfully verified\n";
					}

					return toCurrentWord;
				} catch(
					ErrorType const errorsType
				) {
					assert("invalid error type", ErrorType::_number >= errorsType);
					errors << errorText[errorsType] << '\n';
					throw Shape::StaticException();
				}
			}


			// Searches the given (preprocessed) bytecode for references to shape parameters. If a parameter is used, the
			//	corresponding bit in the result is set.
			// 3View uses this function in its user interface to only show parameters which are actually used.
			UnsignedInt4B gatherParameterUsage(
				Word const * const toBytecodesBeginning,
				Word const * const toBytecodesEnd
			) {
				assert("empty bytecode", toBytecodesEnd > toBytecodesBeginning);

				UnsignedInt4B result = 0;

				// Parse the entire bytecode.
				auto toCurrentWord = toBytecodesBeginning;
				do switch(*toCurrentWord++) {

					// These operands are of interest for us: They use parameter indices.

					case Opcode::_0020JumpIfParameterIsBelow:
					case Opcode::_0021JumpIfParameterEquals:
					case Opcode::_0022JumpIfParameterIsAbove:
						if(0 == result) { // no active parameter selected, so '0' will be the active parameter
							result = result | 1u;
						}
						toCurrentWord += 2;
						break;

					case Opcode::_0024DrawSubmeshIfParameterEquals:
					case Opcode::_0025DrawSubmeshIfParameterIsAbove:
						if(0 == result) { // no active parameter selected, so '0' will be the active parameter
							result = result | 1u;
						}
						toCurrentWord += 2;
						break;

					case Opcode::_0048SelectActiveParameter: {
						auto & operand = readOperand<Opcode::_0048SelectActiveParameter>(toCurrentWord);
						result = result | (1u << operand.parametersIndex);
					} break;

					// All other operands will just be skipped.

					case Opcode::_0000Return:
					case Opcode::_0054:
					case Opcode::_0074:
					case Opcode::_0084UseWholeTexture:
					case Opcode::_008B:
					case Opcode::_008C:
					case Opcode::_00A8Reset0088Color:
						break;
					case Opcode::abort:
						return result;

					case Opcode::_0007Jump:
					case Opcode::_0008Call:
					case Opcode::_002C:
					case Opcode::_0030DefineUnitLength:
					case Opcode::_0036:
					case Opcode::_0037PushFogDistance:
					case Opcode::_004A:
					case Opcode::_0064WriteNextXYZWithXDelta:
					case Opcode::_0065WriteNextXYZWithYDelta:
					case Opcode::_0066WriteNextXYZWithZDelta:
					case Opcode::_0075TransformSpawnPosition:
					case Opcode::_0076:
					case Opcode::_007B:
					case Opcode::_007C:
					case Opcode::_0085:
					case Opcode::_0087:
					case Opcode::_0093:
					case Opcode::_0098Set0088Coverage:
					case Opcode::_00A3JumpIfAGPAvailable:
						toCurrentWord += 1;
						break;

					case Opcode::_0026JumpIfDistanceIsBelow:
					case Opcode::_0027JumpIfDistanceIsAboveOrEquals:
					case Opcode::_002DDrawDisplacedSubmesh:
					case Opcode::_0033DrawPoint:
					case Opcode::_0034DrawLargePoint:
					case Opcode::_003FDrawSubmeshIfTODEquals:
					case Opcode::_0040DrawSubmeshIfTODIsAbove:
					case Opcode::_0041:
					case Opcode::_0042DrawSubmeshIfTODIsAbove:
					case Opcode::_0043JumpIfTODIsAbove:
					case Opcode::_0045JumpIfTODIsAbove:
					case Opcode::_004BDrawStaringSubmesh:
					case Opcode::_004CFetchTriangleColors:
					case Opcode::_004EFetchQuadColors:
					case Opcode::_0051MarkPylonPosition:
					case Opcode::_0061TransformXYZ:
					case Opcode::_0067WriteNextXYZWithXYDelta:
					case Opcode::_0068WriteNextXYZWithXZDelta:
					case Opcode::_0069WriteNextXYZWithYZDelta:
					case Opcode::_006BWriteRandomXYZWithXDelta:
					case Opcode::_006CWriteRandomXYZWithYDelta:
					case Opcode::_006DWriteRandomXYZWithZDelta:
					case Opcode::_0086MarkJointPosition:
					case Opcode::_0094:
					case Opcode::_0097:
						toCurrentWord += 2;
						break;

					case Opcode::_0001DrawFlatShadedLine:
					case Opcode::_004DDrawGouraudShadedTriangle:
					case Opcode::_0052:
					case Opcode::_005CDrawSphere:
					case Opcode::_0063WriteNextXYZWithXYZDelta:
					case Opcode::_006EWriteRandomXYZWithXYDelta:
					case Opcode::_006FWriteRandomXYZWithXZDelta:
					case Opcode::_0070WriteRandomXYZWithYZDelta:
					case Opcode::_0071DrawNextFlatShadedTriangle:
					case Opcode::_0080DrawGouraudShadedTriangle:
					case Opcode::_0095DrawPoint:
					case Opcode::_009DDrawMaterialShadedTriangle:
					case Opcode::_0096DrawLargePoint:
					case Opcode::_00A7Set0088Color:
						toCurrentWord += 3;
						break;

					case Opcode::_0002DrawFlatShadedTriangle:
					case Opcode::_0015JumpIfTriangleIsVisible:
					case Opcode::_0039DrawPoints:
					case Opcode::_004FDrawGouraudShadedQuad:
					case Opcode::_005A:
					case Opcode::_005DDrawSemiTransparentSphere:
					case Opcode::_0062WriteRandomXYZ:
					case Opcode::_006AWriteRandomXYZWithXYZDelta:
					case Opcode::_0072DrawNextFlatShadedQuad:
					case Opcode::_0081DrawGouraudShadedQuad:
					case Opcode::_0083UseTexturePortion:
					case Opcode::_009EDrawMaterialShadedQuad:
						toCurrentWord += 4;
						break;

					case Opcode::_0003DrawFlatShadedQuad:
					case Opcode::_001ADrawTransparentTriangle:
					case Opcode::_0038DrawFlatShadedDisc:
					case Opcode::_007DDrawFlatShadedDisc:
					case Opcode::_00A2ShadowCaster:
						toCurrentWord += 5;
						break;

					case Opcode::_001BDrawTransparentQuad:
					case Opcode::_003EDrawTransparentDisc:
					case Opcode::_007EDrawTransparentDisc:
						toCurrentWord += 6;
						break;

					case Opcode::_001FStare:
					case Opcode::_0077StareShaky:
						toCurrentWord += 9;
						break;

					case Opcode::_0049DrawTransformedSubmesh:
						toCurrentWord += 11;
						break;

					// Variable-length operands:
					case Opcode::_0004DrawFlatShadedPolygon: {
						auto & operand = readOperand<Opcode::_0004DrawFlatShadedPolygon>(toCurrentWord);
						toCurrentWord += operand.numberOfVertices;
					} break;

					case Opcode::_002EFetchPolygonUV:
					case Opcode::_0047FetchPolygonUV: {
						auto & operand = readOperand<Opcode::_002EFetchPolygonUV>(toCurrentWord);
						toCurrentWord = shifted(toCurrentWord, operand.size);
					} break;

					case Opcode::_002FDrawSolidTexturedPolygon:
					case Opcode::_008EDrawMaskedTexturedPolygon:
					case Opcode::_0088DrawBlendedTexturedPolygon: {
						auto & operand = readOperand<Opcode::_002FDrawSolidTexturedPolygon>(toCurrentWord);
						toCurrentWord += operand.numberOfVertices;
					} break;

					case Opcode::_0031PushPolygonColors: {
						auto & operand = readOperand<Opcode::_0031PushPolygonColors>(toCurrentWord);
						toCurrentWord += operand.numberOfVertices;
					} break;

					case Opcode::_0032DrawGouraudShadedPolygon: {
						auto & operand = readOperand<Opcode::_0032DrawGouraudShadedPolygon>(toCurrentWord);
						toCurrentWord += operand.numberOfVertices;
					} break;

					case Opcode::_0053WriteXYZs: {
						auto & operand = readOperand<Opcode::_0053WriteXYZs>(toCurrentWord);
						auto const wordsToSkip = (operand.endOffset - operand.startOffset) / sizeof(Word);
						toCurrentWord += wordsToSkip;
					} break;

					case Opcode::_005FDrawSpheres: {
						auto & operand = readOperand<Opcode::_005FDrawSpheres>(toCurrentWord);
						toCurrentWord += 3 * operand.number;
					} break;

					case Opcode::_0060DrawSemiTransparentSpheres: {
						auto & operand = readOperand<Opcode::_0060DrawSemiTransparentSpheres>(toCurrentWord);
						toCurrentWord += 4 * operand.number;
					} break;

					case Opcode::_0073DrawNextFlatShadedPolygon: {
						auto & operand = readOperand<Opcode::_0073DrawNextFlatShadedPolygon>(toCurrentWord);
						toCurrentWord += operand.numberOfVertices;
					} break;

					case Opcode::_007FWriteRandomXYZs: {
						auto & operand = readOperand<Opcode::_007FWriteRandomXYZs>(toCurrentWord);
						if(0 < operand.number) {
							toCurrentWord += 1 + 4 * operand.number;
						}
					} break;

					case Opcode::_008DDrawAfterburnerPolygon: {
						auto & operand = readOperand<Opcode::_008DDrawAfterburnerPolygon>(toCurrentWord);
						toCurrentWord += operand.numberOfVertices;
					} break;

					case Opcode::_009FFetchPolygonMaterial: {
						auto & operand = readOperand<Opcode::_009FFetchPolygonMaterial>(toCurrentWord);
						if(0u == operand.type) {
							toCurrentWord++;
						} else if(1u == operand.type) {
							toCurrentWord += 3;
						} else if(2u == operand.type) {
							toCurrentWord += 4;
						} else if(3u == operand.type) {
							toCurrentWord += 9;
						} else {
							UNREACHABLE;
						}
					} break;

					default:
						UNREACHABLE;

				} while(toCurrentWord < toBytecodesEnd);

				return result;
			}


		} // namespace


	} // namespace ADF


} // namespace libTFX