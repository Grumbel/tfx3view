#pragma once
#include "framework.hpp"


// Whatever function is imported from COM (or passed to one of its functions) requires the standard calling convention. Since
//	the standard calling convention is different for each architecture, it is handled via macro.
#if defined COMPILED_FOR_X86
#	define COM_CALL __stdcall
#elif defined COMPILED_FOR_X86_64
#	define COM_CALL // the Windows x64 ABI supports only one calling convention
#else
#	error TODO
#endif


// http://en.wikipedia.org/wiki/HRESULT
typedef SignedInt4B HResult;


struct GUID {
	UnsignedInt4B Data1;
	UnsignedInt2B Data2;
	UnsignedInt2B Data3;
	UnsignedInt1B Data4[8];
};


struct IUnknown {

	virtual HResult COM_CALL QueryInterface(
		GUID const &	riid,
		void * *		ppvObject
	) = 0;

	virtual UnsignedInt4B COM_CALL AddRef() = 0;

	virtual UnsignedInt4B COM_CALL Release() = 0;

};


// Utilities for automatic Component Object Model (COM) handling. See http://en.wikipedia.org/wiki/Component_Object_Model.
namespace COM {


	// 'COINIT_*' constants for 'CoInitialize()'.
	namespace InitializationFlags {
		UnsignedInt4B const apartmentThreaded	= 0x2; // COINIT_APARTMENTTHREADED
		UnsignedInt4B const multithreaded		= 0x0; // COINIT_MULTITHREADED
		UnsignedInt4B const disableOLE1DDE		= 0x4; // COINIT_DISABLE_OLE1DDE
		UnsignedInt4B const speedOverMemory		= 0x8; // COINIT_SPEED_OVER_MEMORY
	};


	// 'CLSCTX_*' constants for 'CoCreateInstance()'.
	namespace Context {
		UnsignedInt4B const INPROC_SERVER			= 0x00000001;
		UnsignedInt4B const INPROC_HANDLER			= 0x00000002;
		UnsignedInt4B const LOCAL_SERVER			= 0x00000004;
		UnsignedInt4B const INPROC_SERVER16			= 0x00000008;
		UnsignedInt4B const REMOTE_SERVER			= 0x00000010;
		UnsignedInt4B const INPROC_HANDLER16		= 0x00000020;
		UnsignedInt4B const RESERVED1				= 0x00000040;
		UnsignedInt4B const RESERVED2				= 0x00000080;
		UnsignedInt4B const RESERVED3				= 0x00000100;
		UnsignedInt4B const RESERVED4				= 0x00000200;
		UnsignedInt4B const NO_CODE_DOWNLOAD		= 0x00000400;
		UnsignedInt4B const RESERVED5				= 0x00000800;
		UnsignedInt4B const NO_CUSTOM_MARSHAL		= 0x00001000;
		UnsignedInt4B const ENABLE_CODE_DOWNLOAD	= 0x00002000;
		UnsignedInt4B const NO_FAILURE_LOG			= 0x00004000;
		UnsignedInt4B const DISABLE_AAA				= 0x00008000;
		UnsignedInt4B const ENABLE_AAA				= 0x00010000;
		UnsignedInt4B const FROM_DEFAULT_CONTEXT	= 0x00020000;
		UnsignedInt4B const ACTIVATE_32_BIT_SERVER	= 0x00040000;
		UnsignedInt4B const ACTIVATE_64_BIT_SERVER	= 0x00080000;
		UnsignedInt4B const ENABLE_CLOAKING			= 0x00100000;
		UnsignedInt4B const PS_DLL					= 0x80000000;
	};


	// Some libraries (like XAudio) require the user to open and close the COM library manually. With this object, the process
	//	can be automated.
	struct Client
		: NonCopyAssignable
	{

		// Constructor. Calls 'CoInitializeEx()' with the given initialization options.
		explicit Client(
			UnsignedInt4B options // see 'InitializationFlags'
		);

		// Destructor. Calls 'CoUninitialize()'.
		~Client() NOEXCEPT;

	};


	// Reference to a COM interface. Cannot be instantiated directly; a deriving class must implement the interface's
	//	construction.
	template <
		typename Interface
	> class Reference {
	public:

		// Returns a member of the referenced object.
		Interface * operator -> () const {
			return &myInterface;
		}

		// Address operator. Returns a pointer to the referenced object.
		// Allows to pass this class directly to functions which expect a pointer to a COM interface.
		Interface * operator & () const {
			return &myInterface;
		}

		// Automatically dereferences this class, if necessary.
		// Allows to pass this class directly to function which expect a reference to a COM interface.
		operator Interface & () const {
			return myInterface;
		}

	protected:
		Interface & myInterface; // "protected" is alright — references cannot be manipulated

		// Takes ownership of the given instance.
		// Will not call "AddRef()". Do NOT explicity "Release()" the instance yourself. This is perfectly exception-safe
		//	because this constructor cannot fail.
		explicit Reference(
			Interface & itsInstance
		)
			: myInterface(itsInstance)
		{
		}

		Reference(
			Reference<Interface> const & reference
		)
			: myInterface(reference.myInterface)
		{
			myInterface.AddRef();
		}

		// Releases the reference.
		~Reference() NOEXCEPT {
			myInterface.Release();
		}

	private:
		Reference & operator = (Reference const &); // references cannot be assigned
	};


} // namespace COM