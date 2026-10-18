#include "libTFX.hpp"
#include "FileSystem.hpp"
#include "ADF Rasterizer.hpp"
#include "ADF INI.hpp"

#include "../framework/Text.hpp"
#include "../framework/Memory.hpp"
#include "../framework/output streams.hpp"


namespace libTFX {


	namespace ADF {


		namespace INI {


			// Reads a section name, enclosed in brackets. Upon completion, the given range's beginning will point to just
			//	behind the closing bracket. If no opening bracket is found at the initial position, or if the section name is
			//	invalid, an exception is thrown.
			SectionName const readSectionName(
				Range<ASCIICharacter const> & text
			) {
				SectionName result;

				// There must be at least an opening bracket, one character and a closing bracket.
				if(3u > lengthOf(text)) {
					throw Text::SyntaxError("unexpected end of text in section name");
				}

				// Skip the opening bracket.
				if('[' != *text.toBeginning) {
					throw Text::SyntaxError("expected '[' in section name");
				}
				++text.toBeginning;

				// Read the first character, which must be alphabetical.
				if(false == Text::isAlphabetical(*text.toBeginning)) {
					throw Text::SyntaxError("invalid section name (not alphabetical)");
				}
				result.length = 1u;
				result.lowerCaseCharacters[0] = Text::lowerCase(*text.toBeginning);
				++text.toBeginning;

				// Read the following characters, which may be alphabetical or numerical.
				while(']' != *text.toBeginning) {

					if(maximalSectionNameLength <= result.length) {
						throw Text::SyntaxError("invalid section name (too long)");
					}
					if(false == Text::isAlphabetical(*text.toBeginning) && false == Text::isDecimalDigit(*text.toBeginning)) {
						throw Text::SyntaxError("invalid section name (not alphabetical or numerical)");
					}

					result.lowerCaseCharacters[result.length] = Text::lowerCase(*text.toBeginning);
					++result.length;
					++text.toBeginning;

					if(isEmpty(text)) {
						throw Text::SyntaxError("unexpected end of text in section name");
					}
				}

				// Skip the closing bracket.
				++text.toBeginning;

				return result;
			}

			// Reads a property name. Upon completion, the given range's beginning will point to just behind the name. No
			//	whitespace is skipped. If the name is invalid, an exception is thrown.
			PropertyName const readPropertyName(
				Range<ASCIICharacter const> & text
			) {
				PropertyName result;

				if(isEmpty(text)) {
					throw Text::SyntaxError("unexpected end of text in property name");
				}

				if(Text::isAlphabetical(*text.toBeginning)) {
					result.length = 1u;
					result.lowerCaseCharacters[0] = Text::lowerCase(*text.toBeginning);
					++text.toBeginning;

					while(hasAny(text) && (
						Text::isAlphabetical(*text.toBeginning) || Text::isDecimalDigit(*text.toBeginning)
						|| '_' == *text.toBeginning || '.' == *text.toBeginning
					)) {
						if(maximalPropertyNameLength <= result.length) {
							throw Text::SyntaxError("invalid property name (too long)");
						}

						result.lowerCaseCharacters[result.length] = Text::lowerCase(*text.toBeginning);
						++result.length;
						++text.toBeginning;
					}

				} else if(Text::isDecimalDigit(*text.toBeginning)) {
					result.length = 1u;
					result.lowerCaseCharacters[0] = *text.toBeginning;
					++text.toBeginning;

					while(hasAny(text) && Text::isDecimalDigit(*text.toBeginning)) {
						if(maximalPropertyNameLength <= result.length) {
							throw Text::SyntaxError("invalid property name (too long)");
						}

						result.lowerCaseCharacters[result.length] = Text::lowerCase(*text.toBeginning);
						++result.length;
						++text.toBeginning;
					}

				} else {
					throw Text::SyntaxError("expected a property name");
				}

				return result;
			}

			// Reads a property value. Upon completion, the given range's beginning will point to just behind the value. No
			//	whitespace is skipped before the value begins. If the value is invalid, an exception is thrown.
			Value const readValue(
				Range<ASCIICharacter const> & text
			) {
				Value result;
				result.length = 0u;

				if(isEmpty(text)) {
					throw Text::SyntaxError("unexpected end of text in value");
				}

				while(hasAny(text) && '\n' != *text.toBeginning) {

					if(maximalValueLength <= result.length) {
						throw Text::SyntaxError("invalid value (too long)");
					}

					if('\r' == *text.toBeginning) {
						++text.toBeginning;
						continue;
					}

					result.characters[result.length] = *text.toBeginning;
					++result.length;
					++text.toBeginning;
				}

				return result;
			}


		} // namespace INI








		ThreeDFile::ThreeDFile(
			Range<ASCIICharacter const>	text,
			FileSystem const &				files
		)
			: dir() // default initialization for POD is zero initialization
			, globaltextures() // default initialization for POD is zero initialization
		{
			using namespace INI;

			// Save a pointer to the first character of the text. It will be needed for error messages (which must count the
			//	number of lines).
			auto const toTextsBeginning = text.toBeginning;

			try {
				SectionName		currentSectionsName = { }; // zero initialization
				PropertyName	currentPropertysName = { }; // zero initialization

				while(hasAny(text)) {
					Text::skipWhitespace(text);

					if(isEmpty(text)) {
						break;
					}

					if('[' == *text.toBeginning) {

						currentSectionsName = readSectionName(text);

					} else {

						currentPropertysName = readPropertyName(text);
						Text::skipWhitespace(text);
						if(hasAny(text) && '=' == *text.toBeginning) {

							++text.toBeginning; // skip '='
							auto propertyValue = readValue(text);

							if(Text::equal(
								range(currentSectionsName.lowerCaseCharacters, currentSectionsName.length),
								Text::range("globaltextures")
							)) {

								readProperty_globaltextures(currentPropertysName, propertyValue, files);

							} else if(Text::equal(
								range(currentSectionsName.lowerCaseCharacters, currentSectionsName.length),
								Text::range("dir")
							)) {

								readProperty_dir(currentPropertysName, propertyValue, files);

							} else {

								// TODO: error

							}

						}
					}

				} // until end of text

			} catch(Text::SyntaxError const toZeroTerminatedErrorDescription) {
				errors << "syntax error in 3D file, line " << Text::countLinesIn(range(toTextsBeginning, text.toBeginning))
					   << ": " << toZeroTerminatedErrorDescription << '\n';
				throw Exception();
			}
		}

		ThreeDFile::TextureSlot const ThreeDFile::createTMSlot(
			Range<ASCIICharacter const> const &	name,
			FileSystem const &					files
		) const {
			ThreeDFile::TextureSlot result;
			result.id = Rasterizer::TextureIdentifier::from(name);

			// All standard texture maps are stored as .tm files in the directory given in the 'tm' property of the 3D file's
			//	[dir] section; and are of type 256�192, indexed.
			ASCIICharacter pathBuffer[256];
			auto const dirNameLength = Text::lengthOf(dir.tm);
			auto const nameLength = lengthOf(name);
			Memory::copy(pathBuffer, dir.tm, dir.tm + dirNameLength);
			pathBuffer[dirNameLength] = '\\';
			Memory::copy(pathBuffer + dirNameLength + 1, name.toBeginning, name.toEnd);
			pathBuffer[dirNameLength + 1 + nameLength + 0] = '.';
			pathBuffer[dirNameLength + 1 + nameLength + 1] = 't';
			pathBuffer[dirNameLength + 1 + nameLength + 2] = 'm';
			result.texels = files[range(pathBuffer, pathBuffer + dirNameLength + 1 + nameLength + 3)];

			// 256�192 i8 => 49,152�B
			if(49152u != sizeOf(result.texels)) {
				Exception::raise(".tm file size not 48 KiB");
			}
			result.type = TextureType::i8_256x192;

			return result;
		}

		ThreeDFile::TextureSlot const ThreeDFile::createAGPSlot(
			Range<ASCIICharacter const> const &	name,
			FileSystem const &					files
		) const {
			ThreeDFile::TextureSlot result;
			result.id = Rasterizer::TextureIdentifier::from(name);

			// All AGP texture maps are stored as .raw files in the ".agp" directory.
			ASCIICharacter pathBuffer[256];
			auto const nameLength = lengthOf(name);
			pathBuffer[0] = 'a';
			pathBuffer[1] = 'g';
			pathBuffer[2] = 'p';
			pathBuffer[3] = '\\';
			Memory::copy(pathBuffer + 4u, name.toBeginning, name.toEnd);
			pathBuffer[4 + nameLength + 0] = '.';
			pathBuffer[4 + nameLength + 1] = 'r';
			pathBuffer[4 + nameLength + 2] = 'a';
			pathBuffer[4 + nameLength + 3] = 'w';
			result.texels = files[range(pathBuffer, pathBuffer + 4 + nameLength + 4)];

			// The file size determines what kind of texture this is.
			switch(sizeOf(result.texels)) {
				case  12288: result.type = TextureType::r8g8b8_64x64;   break;
				case  16384: result.type = TextureType::b8g8r8c8_64x64; break;
				case  49152: result.type = TextureType::r8g8b8_128x128; break;
				case 196608: result.type = TextureType::r8g8b8_256x256; break;
				case 393216: result.type = TextureType::r8g8b8_512x256; break;
				case 786432: result.type = TextureType::r8g8b8_512x512; break;
				default:	 Exception::raise("unknown texture format");
			}

			return result;
		}

		void ThreeDFile::readProperty_dir(
			INI::PropertyName const &	name,
			INI::Value const &			value,
			FileSystem const &
		) {
			if(Text::equal(
				range(name.lowerCaseCharacters, name.length),
				Text::range("tm")
			)) {
				if('\0' != dir.tm[0]) {
					throw Text::SyntaxError("[dir].tm duplicate");
				}
				Memory::copy(dir.tm, value.characters, value.characters + value.length);
				dir.tm[value.length] = '\0';
			}
		}

		void ThreeDFile::readProperty_globaltextures(
			INI::PropertyName const &	name,
			INI::Value const &			value,
			FileSystem const &			files
		) {
			// Without having a texture directory specified, the files paths cannot be computed.
			if('\0' == dir.tm[0]) {
				throw Text::SyntaxError("3D file must define [dir] prior to [globaltextures]");
			}

			// Verify the index of the texture slot.
			Range<ASCIICharacter const> indexAsText = range(name.lowerCaseCharacters, name.length);
			auto const index = UnsignedInt4B(Text::uInt4BfromDecimal(indexAsText));
			if(capacityOf(globaltextures) <= index) {
				throw Text::SyntaxError("[globaltextures] index out-of-range");
			}
			if(false == globaltextures[index].id.isEmpty()) {
				throw Text::SyntaxError("[globaltextures] entry duplicate");
			}
			if(8u < value.length) {
				throw Text::SyntaxError("[globaltextures] entry too long");
			}

			if(index <= 100u) {
				globaltextures[index] = createTMSlot(range(value.characters, value.length), files);
			} else {
				globaltextures[index] = createAGPSlot(range(value.characters, value.length), files);
			}
		}


		namespace {

			Range<ASCIICharacter const> const find3DFile(
				FileSystem &	files,
				TimeOfDay const	timeOfDay
			) {
				assert("invalid time of day", TimeOfDay::_number > timeOfDay);

				static ASCIICharacter const filesPathsPerMajorVersionAndTimeOfDay[3][TimeOfDay::_number][15] = {
					{
						"<unknown>",
						"<unknown>",
						"<unknown>",
						"<unknown>",
						"<unknown>",
						"<unknown>",
						"<unknown>",
						"<unknown>",
						"<unknown>",
						"<unknown>"
					}, {
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt",
						"3\\init3d.txt"
					}, {
						"3\\red0600.ini",
						"3\\red0800.ini",
						"3\\red1000.ini",
						"3\\red1200.ini",
						"3\\red1400.ini",
						"3\\red1600.ini",
						"3\\red1800.ini",
						"3\\red2000.ini",
						"3\\redmoon.ini",
						"3\\rednomo.ini"
					}
				};
				assert("invalid TFX version", capacityOf(filesPathsPerMajorVersionAndTimeOfDay) > files.tfxMajorVersion());
				auto const toFilename = filesPathsPerMajorVersionAndTimeOfDay[files.tfxMajorVersion()][timeOfDay];

				if(Text::equal(Text::range(toFilename), Text::range("<unknown>"))) {
					Exception::raise(
						"cannot load palette/texture tables: game version was not detected "
						"(need did.dat or extracted 3/init3d.txt / 3/red*.ini next to the working directory)"
					);
				}

				try {
					// The file system will return raw bytes, while the file is actually ASCII.
					return reinterpreted<ASCIICharacter const>(files[toFilename]);
				} catch(...) {
					errors << "missing required table file: " << toFilename << "\n"
					          "  (EF2000 expects 3\\init3d.txt; TAW expects 3\\red*.ini)\n";
					throw;
				}
			}

		} // namespace

		// Constructor. Loads all 3D files according to the TFX version of the given file system.
		ThreeDFiles::ThreeDFiles(
			FileSystem & files
		)
			: my0600to0800(find3DFile(files, TimeOfDay::_0600to0800), files)
			, my0800to1000(find3DFile(files, TimeOfDay::_0800to1000), files)
			, my1000to1200(find3DFile(files, TimeOfDay::_1000to1200), files)
			, my1200to1400(find3DFile(files, TimeOfDay::_1200to1400), files)
			, my1400to1600(find3DFile(files, TimeOfDay::_1400to1600), files)
			, my1600to1800(find3DFile(files, TimeOfDay::_1600to1800), files)
			, my1800to2000(find3DFile(files, TimeOfDay::_1800to2000), files)
			, my2000to2200(find3DFile(files, TimeOfDay::_2000to2200), files)
			, myMoonlitNight(find3DFile(files, TimeOfDay::moonlitNight), files)
			, myMoonlessNight(find3DFile(files, TimeOfDay::moonlessNight), files)
		{
		}

		// Returns the 3D file that belongs to the given time of day.
		ThreeDFile & ThreeDFiles::operator [] (
			TimeOfDay const timeOfDay
		) {
			assert("invalid time of day", libTFX::ADF::TimeOfDay::_number > timeOfDay);
			return (&my0600to0800)[timeOfDay];
		}
		ThreeDFile const & ThreeDFiles::operator [] (
			TimeOfDay const timeOfDay
		) const {
			assert("invalid time of day", libTFX::ADF::TimeOfDay::_number > timeOfDay);
			return (&my0600to0800)[timeOfDay];
		}


	} // namespace ADF


} // namespace libTFX
