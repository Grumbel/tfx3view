#include "../framework/framework.hpp"

#include "../framework/RangeWithCapacity.hpp"

#include "../framework/Memory.hpp"
#include "../framework/Text.hpp"

#include "../framework/Graphics.hpp"	// color space conversion in the rasterizer
#include "../framework/Windows.hpp"		// for the Window the rasterizer uses
#include "../framework/D3D9.hpp"		// rasterizer objects

#include "../libTFX/libTFX.hpp"
#include "../libTFX/ADF Rasterizer.hpp"

#include "../libTFX/FileSystem.hpp"						// sessions load did.dat
#include "../libTFX/ADF INI.hpp"						// sessions store textures here
#include "ThreeView D3D9Rasterizer.hpp"					// sessions use this to render
#include "../framework/Windows WindowWithContext.hpp"	// sessions use this for user interface
#include "../libTFX/ADF Shape.hpp"						// sessions save parameters with this
#include "ThreeView Session.hpp"						// base class of all sessions

#include "ThreeView ShapeSession.hpp"					// show .3 files

#include "../libTFX/ShapeList.hpp"
#include "../libTFX/ADF Supershape.hpp"
#include "ThreeView SupershapeSession.hpp"				// show .ssd files

#include "../framework/WinAPI.hpp"							// console handling
#include "../framework/Windows StandardOutputStream.hpp"	// console output



Windows::StandardOutputStream stdOut(false); // 'GetStdHandle()' resides in 'Kernel32.dll', safe for DLL initialization
Windows::StandardOutputStream stdErr(true);
ASCIIStreamWriter out(stdOut);
ASCIIStreamWriter errors(stdErr);


// Compilation date and time as a zero-terminated ASCII string in the format "YYYY-MM-DD hh:mm" (Seconds are useless because
//	there will not be any deployments within the same minute).
extern ASCIICharacter const buildDateAndTime[];


SignedInt main() {

	// Expand the console to 1024 lines. This should be enough for debug output of most not-so-complex models.
	WinAPI::ConsoleCoordinate const consoleSize = { 128, 1024 };
	Windows::resizeConsole(Windows::getStdout(), consoleSize);


	try {
		out << "3View 1.1\n"
			"by Pjotr Krycztij "<< buildDateAndTime << "\n"
			"\n"
			"special thanks to:\n"
			"    mikew\n"
			"    DrKevDog\n"
			"    Home Fries\n"
			"    Wombat1940\n"
			"\n"
			"thanks to\n"
			"    Benjamin Haisch (RA decompression code)\n"
			"    ... and the COMBATSIM.COM community\n"
			"\n";


		Range<UTF16Unit const> const commandLine = Text::range(Windows::commandLine());
		if(0u == lengthOf(commandLine)) {
			out << "restart the program with a .3 or .ssd file as a parameter; press any key to quit\n";
			Windows::waitForStdIn();
			return UnsignedInt(-1);
		}

		// The command line will be in the format
		//		"directory\program.exe" "path1\file1" "path2\file2" …
		//	or, if called from the command line
		//		program.exe "path1\file1" "path2\file2" …
		// Since only the path of the executable and the first parameter are required, the string can easily be parsed by
		//	matching double quote characters.
		Range<UTF16Unit const> programPath = { };
		Range<UTF16Unit const> firstParameter = { };
		if(L'\"' == commandLine[0]) { // Executable's name and path?

			programPath.toBeginning = commandLine.toBeginning + 1u; // skip the double quote
			programPath.toEnd = programPath.toBeginning;
			while(programPath.toEnd < commandLine.toEnd && L'\"' != *programPath.toEnd) {
				++programPath.toEnd;
			}

			if(programPath.toEnd < commandLine.toEnd) {
				firstParameter.toBeginning = firstParameter.toEnd = programPath.toEnd + 1u; // skip the closing double quote
			}

		} else { // Just the executable's name?

			programPath.toBeginning = commandLine.toBeginning;
			programPath.toEnd = programPath.toBeginning;
			while(programPath.toEnd < commandLine.toEnd && L' ' != *programPath.toEnd) {
				++programPath.toEnd;
			}

			firstParameter.toBeginning = firstParameter.toEnd = programPath.toEnd;
		}

		// Skip the whitespace.
		while(firstParameter.toBeginning < commandLine.toEnd && L' ' == *firstParameter.toBeginning) {
			++firstParameter.toBeginning;
			++firstParameter.toEnd;
		}

		if(firstParameter.toBeginning < commandLine.toEnd) {
			if(L'\"' == *firstParameter.toBeginning) { // Path?

				// Skip the double quote.
				++firstParameter.toBeginning;
				++firstParameter.toEnd;

				// Find the final double quote.
				while(firstParameter.toEnd < commandLine.toEnd && L'\"' != *firstParameter.toEnd) {
					++firstParameter.toEnd;
				}

			} else {

				// Find the terminating white space.
				while(firstParameter.toEnd < commandLine.toEnd && L' ' != *firstParameter.toEnd) {
					++firstParameter.toEnd;
				}

			}
		}

		if(isEmpty(firstParameter)) {

			out << "restart the program with a .3 or .ssd file as a parameter; press any key to quit\n";
			Windows::waitForStdIn();
			return UnsignedInt(-1);

		}

		// 'programPath' now keeps the path and name of the program; 'firstParameter' keeps the path and name of the file we
		//	are asked to open.
		// One of the two will later be used to adjust the current working directory. Therefore, it is absolutely crucial that
		//	the file is opened BEFORE: After the working directory is adjusted, the path will be invalid.
		// Consider that the WinAPI expects the file name zero-terminated.
		auto const & filesName = firstParameter;
		UTF16Unit filesPathZeroTerminated[256];
		if(capacityOf(filesPathZeroTerminated) - 1u < lengthOf(filesName)) {
			out << "file path too long\n";
			return UnsignedInt(-1);
		}
		Memory::copy(filesPathZeroTerminated, filesName.toBeginning, filesName.toEnd);
		filesPathZeroTerminated[lengthOf(filesName)] = L'\0';

		Windows::ReadablyMappedFile file(filesPathZeroTerminated);

		// The Current Directory determines where we load our resources (textures, configuration files, etc) from. There are
		//	two use cases affecting our choice:
		//	— If the program is run to open a file, and the folder that file is in is called "3" or "ss", then the user tries to
		//		display a file in a TFX installation and the super directory should be used. Note that the executable's
		//		directory must not be used: If the user installed two games into seperate directories, the wrong directory would
		//		be chosen for one of the games.
		//	— If the program is run to open a file in an arbitrary folder, we cannot tell where we should get our resources
		//		from. Just use the executable's directory then; it'll be the right choice for most users.
		// So, it boils down to choosing either
		//	— the given file's super directory, if the file given via command line is in a ".3" or ".ss" directory; or
		//	— the executable's directory otherwise.
		Range<UTF16Unit const> directoryPath;

		// Find the first backslash. This will be the end of the directory path.
		directoryPath = firstParameter;
		while(directoryPath.toEnd > directoryPath.toBeginning && (L'\\' != *directoryPath.toEnd)) {
			--directoryPath.toEnd;
		}

		// It is very likely that a file in the "\3" or "\ss" directory is opened. Choose the superior folder then.
		if(3u <= lengthOf(directoryPath) && L'\\' == directoryPath.toEnd[-2] && L'3' == directoryPath.toEnd[-1]) {

			directoryPath.toEnd -= 2;

		} else if(4u <= lengthOf(directoryPath) && L'\\' == directoryPath.toEnd[-3]
			&& L's' == Text::lowerCase(directoryPath.toEnd[-2]) && L's' == Text::lowerCase(directoryPath.toEnd[-1])
		) {

			directoryPath.toEnd -= 3;

		} else {

			// Find the first backslash. This will be the end of the directory path.
			directoryPath = programPath;
			while(directoryPath.toEnd > directoryPath.toBeginning && (L'\\' != *directoryPath.toEnd)) {
				--directoryPath.toEnd;
			}

		}

		// The WinAPI expects a zero-terminated string as path. In order to add the terminating zero, copy the path to a local
		//	buffer.
		{
			UTF16Unit executableDirectoryPathZeroTerminated[256];
			if(capacityOf(executableDirectoryPathZeroTerminated) - 1u < lengthOf(directoryPath)) {
				out << "'PROGRAM' directory path too long\n";
				return UnsignedInt(-1);
			}

			// Copy the path …
			Memory::copy(executableDirectoryPathZeroTerminated, directoryPath.toBeginning, directoryPath.toEnd);
			// … and set the terminating zero.
			executableDirectoryPathZeroTerminated[lengthOf(directoryPath)] = L'\0';

			out << "expecting TFX 'PROGRAM' directory at " << executableDirectoryPathZeroTerminated << "\n\n";
			Windows::processWorkingDirectoryIs(executableDirectoryPathZeroTerminated);
		}

		// Determine the parameter's file type — .ssd files must be handled different than .3 files.
		bool const is3File = L'.' == filesName.toEnd[-2] && L'3' == filesName.toEnd[-1];
		if(is3File) {

			ThreeView::ShapeSession session(file.range());
			while(session.processWindowAndUserInput()) {
				session.draw();
			}

		} else {

			ThreeView::SupershapeSession session(file.range());
			while(session.processWindowAndUserInput()) {
				session.draw();
			}

		}

		return 0;

	} catch(...) {
		errors << "\nThe program crashed. Check the above output for information on the error; then press any key to quit\n";
		Windows::waitForStdIn();
		return 0xDEADBABE;
	}
}
