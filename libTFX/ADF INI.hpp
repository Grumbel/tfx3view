namespace libTFX {


	class FileSystem;


	namespace ADF {


		namespace INI {
			// Shown by tests with "3\red0600.ini". Exceeding this length will crash TAW.
			Number const maximalSectionNameLength = 105u;
			// Shown by tests with "3\red0600.ini". Exceeding this length by one character will make TAW quit with an error
			//	message; exceeding it by more than one character will crash TAW.
			Number const maximalPropertyNameLength = 19u;
			// The value which has been determined by tests with "3\red0600.ini" is useless here. We try to use a uniform
			//	approach even for the longest values; so 72 is chosen.
			Number const maximalValueLength = 72u;

			// An INI file as used by Total Air War.
			// For a general introduction to .ini files, see http://en.wikipedia.org/wiki/INI_file.
			//	Tests with "3\red0600.ini" indicate the following extensions:
			//		— Names are never case sensitive.
			//		— Blank lines are permitted.
			//		— Sections may appear more than once.
			//		— Comments are not limited to the beginning of lines.
			//		— The left handside of the equals sign may be preceded by whitespace of arbitrary length.
			//		— Properties can have no value assigned (in this case, the equals sign is omitted).
			//	Limits for property names:
			//		— Property names are not case-sensitive.
			//		— If a property name begins with an alphabetic character, it may be followed by up to 18 alphabetical
			//			characters, underscores or digits.
			//		— If a property name begins with a digit, it may be followed by up to 18 digits.
			//	Limits for values:
			//		— Any whitespace at the right handside of the equals sign becomes part of the first value.
			//	There are no constraints for section names (apart from the maximal length).


			struct SectionName {
				UnsignedInt1B	length;
				ASCIICharacter	lowerCaseCharacters[maximalSectionNameLength];
			};

			// Reads a section name, enclosed in brackets. Upon completion, the given range's beginning will point to just
			//	behind the closing bracket. If no opening bracket is found at the initial position, or if the section name is
			//	invalid, an exception is thrown.
			SectionName const readSectionName(
				Range<ASCIICharacter const> & text
			);


			struct PropertyName {
				UnsignedInt1B	length;
				ASCIICharacter	lowerCaseCharacters[maximalPropertyNameLength];
			};

			// Reads a property name. Upon completion, the given range's beginning will point to just behind the name. No
			//	whitespace is skipped. If the name is invalid, an exception is thrown.
			PropertyName const readPropertyName(
				Range<ASCIICharacter const> &
			);


			struct Value {
				UnsignedInt1B	length;
				ASCIICharacter	characters[maximalValueLength];
			};

			// Reads a property value. Upon completion, the given range's beginning will point to just behind the value. No
			//	whitespace is skipped before the value begins. If the value is invalid, an exception is thrown.
			Value const readValue(
				Range<ASCIICharacter const> &
			);

		} // namespace INI


		class ThreeDFile {
		public:

			static Number const capacity = 406;

			// The [dir] section.
			struct DirSection {
				// The the name of the directory from which .tm files must be loaded, as a zero-terminated string.
				ASCIICharacter					tm[INI::maximalPropertyNameLength + 1u];
			}								dir;

			// The [globaltextures] section.
			struct TextureSlot {
				// Eight-character identifier of the texture in the slot.
				Rasterizer::TextureIdentifier	id;
				// One cannot distinct the textures types by size alone (256×192 i8 has the same size as 128×128 r8g8b8), so the
				//	type must be stored additionally.
				TextureType						type;
				// The raw texel data, in whatever format they are. Depending on the texture type, this range is either
				//	• a TM structure;
				//	• a RAW::RAW4KiB structure;
				//	• a RAW::RAW12KiB structure;
				//	• a RAW::RAW16KiB structure;
				//	• a RAW::RAW48KiB structure;
				//	• a RAW::RAW192KiB structure;
				//	• a RAW::RAW384KiB structure; or
				//	• a RAW::RAW768KiB structure.
				Range<Byte const>				texels;
			}								globaltextures[capacity];

			ThreeDFile(
				Range<ASCIICharacter const>	text,
				FileSystem const &			files
			);

			TextureSlot const createTMSlot(
				Range<ASCIICharacter const> const &	name,
				FileSystem const &					files
			) const;

		private:

			INLINE_CODE // just one caller
			TextureSlot const createAGPSlot(
				Range<ASCIICharacter const> const &	name,
				FileSystem const &					files
			) const;

			INLINE_CODE // just one caller
			void readProperty_dir(
				INI::PropertyName const &	name,
				INI::Value const &			value,
				FileSystem const &			files
			);

			INLINE_CODE // just one caller
			void readProperty_globaltextures(
				INI::PropertyName const &	name,
				INI::Value const &			value,
				FileSystem const &			files
			);

		};


		// A collection of 3D files, one per time of day.
		class ThreeDFiles {
		public:

			// Constructor. Loads all 3D files according to the TFX version of the given file system.
			explicit ThreeDFiles(
				FileSystem & files
			);

			// Returns the 3D file that belongs to the given time of day.
			ThreeDFile & operator [] (
				TimeOfDay const timeOfDay
			);
			ThreeDFile const & operator [] (
				TimeOfDay const timeOfDay
			) const;

		private:
			ThreeDFile my0600to0800;
			ThreeDFile my0800to1000;
			ThreeDFile my1000to1200;
			ThreeDFile my1200to1400;
			ThreeDFile my1400to1600;
			ThreeDFile my1600to1800;
			ThreeDFile my1800to2000;
			ThreeDFile my2000to2200;
			ThreeDFile myMoonlitNight;
			ThreeDFile myMoonlessNight;
		};


	} // namespace ADF


} // namespace libTFX