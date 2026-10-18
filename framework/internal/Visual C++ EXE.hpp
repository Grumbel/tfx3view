// EXE-specific code, e.g. the entry point. Any code that is used in EXEs as well as in DLLs (e.g. static initialization) is
//	defined in the compiler-specific shared "internal/Visual C++ run-time library.hpp".


SignedInt main(); // the program


#if defined COMPILED_BY_VISUAL_CPP


#	if defined COMPILED_FOR_X86
		extern "C" void __cpuid(int[4], int); // to check the user's CPU for SSE2 support
#	endif


	// Set function to be executed on exit. See cppreference.com — "atexit".
	int atexit(
		StaticFunctionPointer const toNewDestructor
	) {
		assert("invalid 'atexit' function specified", nullptr != toNewDestructor);

		if(toEndOfDestructorsToBeExecuted < toEndOf(destructorsToBeExecuted)) {
			*toEndOfDestructorsToBeExecuted = toNewDestructor;
			++toEndOfDestructorsToBeExecuted;
			return 0;
		} else {
			return 0xBADA110C;
		}
	}

	// The entry point of the EXE. Prepares the environment for user code to run (e.g. by static initialization); calls the main
	//	function; and performs cleanup.
#	if defined COMPILED_FOR_X86_64
#		pragma comment(linker, "/ENTRY:CRTMain") // See MSDN — "/ENTRY (Entry-Point Symbol)"
#	elif defined COMPILED_FOR_X86
#		pragma comment(linker, "/ENTRY:CRTMain@0") // See MSDN — "/ENTRY (Entry-Point Symbol)"
#	else
#		error TODO
#	endif
	extern "C" void WINAPI_CALL CRTMain() {

#		if defined COMPILED_FOR_X86
			// Check for SSE2 availability, which is crucial since many operations in the framework are realized with SSE2. Any
			//	Intel CPU produced after 2001 (2003 for AMD) should support these extensions, but in case we find one without,
			//	showing an error message is certainly better than crashing in seemingly random places.

			// Directly use the CPUID instruction. See MSDN — "__cpuid".
			int CPUInfo[4];
			__cpuid(CPUInfo, 1);
			if(0 == (CPUInfo[3] & 0x04000000)) {
				MessageBoxA(nullptr,
					"SSE2-compliant CPU required",
					"CPU too old",
					  0x00000010 // MB_ICONERROR
					| 0x00010000 // MB_SETFOREGROUND
					| 0x00002000 // MB_TASKMODAL
				);
				TerminateProcess(GetCurrentProcess(), 0x8000055E); // '055E' == "no SSE"
			}
#		elif defined COMPILED_FOR_X86_64
			// x64 requires SSE2 in its basic instruction set, so there is no need to check for it.
#		else
#			error TODO
#		endif

		try {

			// Initialize all C/C++ objects with static storage duration.
			// Consider: The very first elements of 'toCInitSectionsBegin' and 'toCppInitSectionsBegin' have been defined to be
			//	'nullptr' upon declaration, so they can be skipped safely.
			executeConstructorTable(toCInitSectionsBegin + 1, toCInitSectionsEnd);
			executeConstructorTable(toCppInitSectionsBegin + 1, toCppInitSectionsEnd);

			auto result = main();

			// Execute static destructors in reverse order before terminating the process.
			executeDestructorTable(destructorsToBeExecuted, toEndOfDestructorsToBeExecuted);

			ExitProcess(result);

		} catch(...) {
			// An unhandled exception occurred, probably at static initialization. C++ standards require 'std::terminate()'
			//	being called, but fuck that.
			TerminateProcess(GetCurrentProcess(), 0x8000DEAD);
			UNREACHABLE;
		}
	}

#endif