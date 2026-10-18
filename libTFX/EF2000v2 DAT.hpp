namespace libTFX {


	namespace EF2000v2 {


		namespace DAT {


			namespace RA = EF2000::DAT::RA;


			using EF2000::DAT::Hash;


			// Many important values in EF2000's .dat are obfuscated to hide the structure of the file (e.g. the directory
			//	list). These functions compute the original values.
			// In fact, the obfuscation is just an XOR with the magic value 0x35812B85.
			ASCIICharacter deobfuscated(
				ASCIICharacter value
			);
			UnsignedInt2B deobfuscated(
				UnsignedInt2B value
			);
			UnsignedInt4B deobfuscated(
				UnsignedInt4B value
			);


			struct Directory {
				UnsignedInt2B	obfuscatedNumberOfFiles;
				UnsignedInt2B	obfuscatedNumberOfDirectoryNames;
				UnsignedInt2B	obfuscatedNumberOfFileExtensions;
				UnsignedInt2B	obfuscatedDataSizeInBytes;
			};


			struct FileEntry {
				Hash			obfuscatedHash;
				UnsignedInt4B	obfuscatedOffsetInBytes;
				UnsignedInt4B	obfuscatedSizeInBytes;
			};


			using EF2000::DAT::Path;


		} // namespace DAT


	} // namespace EF2000v2


} // namespace libTFX