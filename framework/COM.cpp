#include "COM.hpp"



#pragma comment(lib, "ole32.lib")
extern "C" {

	HResult COM_CALL CoInitializeEx(
		void *			pvReserved,
		UnsignedInt4B	dwCoInit
	);

	HResult COM_CALL CoCreateInstance(
		GUID const &	rclsid,
		IUnknown *		pUnkOuter,
		UnsignedInt4B	dwClsContext,
		GUID const &	riid,
		void * *		ppv
	);

	void COM_CALL CoUninitialize();

} // extern "C"


// Global COM options. See MSDN — "IGlobalOptions interface (COM)".
// Useful to suppress automatic error handling; see The Old New Thing — "How to turn off the exception handler that COM
//	'helpfully' wraps around your server".
struct IGlobalOptions
	: IUnknown
{

	// 'COMGLB_*' constants.
	struct Properties {

		enum Value {
			exceptionHandling		= 1, // 'COMGLB_EXCEPTION_HANDLING'
			APPID					= 2, // 'COMGLB_APPID'
			RPC_THREADPOOL_SETTING	= 3	 // 'COMGLB_RPC_THREADPOOL_SETTING'
		};

		enum ExceptionHandling { // 'OMGLB_EXCEPTION_*'
			handle,							// 'COMGLB_EXCEPTION_HANDLE'
			doNotHandleFatals,				// 'COMGLB_EXCEPTION_DONOT_HANDLE_FATAL'
			doNotHandle = doNotHandleFatals,// 'COMGLB_EXCEPTION_DONOT_HANDLE'
			doNotHandleAny					// 'COMGLB_EXCEPTION_DONOT_HANDLE_ANY'
		};

	};

	virtual HResult COM_CALL Set(
		Properties::Value	dwProperty,
		UnsignedAddress		dwValue
	) = 0;

	virtual HResult COM_CALL Query(
		Properties::Value	dwProperty,
		UnsignedAddress		dwValue
	) = 0;

};


// Required to load Windows' 'IGlobalOptions' implementation.
#pragma comment(lib, "uuid.lib")
extern "C" GUID const IID_IGlobalOptions;
extern "C" GUID const CLSID_GlobalOptions;


namespace COM {


	// Constructor. Calls 'CoInitializeEx()' with the given initialization options.
	Client::Client(
		UnsignedInt4B const options
	) {
		CoInitializeEx(nullptr, options);

		// Disable automatic COM error handling — see The Old New Thing — "How to turn off the exception handler that COM
		//	'helpfully' wraps around your server". The code is copied from MSDN — "IGlobalOptions interface (COM)".
		IGlobalOptions * toGlobalCOMOptions;
		if(0 <= CoCreateInstance(
			CLSID_GlobalOptions,
			nullptr,
			Context::INPROC_SERVER, // load the COM object into this process's space
			IID_IGlobalOptions,
			reinterpret_cast<void * *>(&toGlobalCOMOptions)
		)) {
			toGlobalCOMOptions->Set(
				IGlobalOptions::Properties::exceptionHandling,
				IGlobalOptions::Properties::ExceptionHandling::doNotHandleAny
			);
			toGlobalCOMOptions->Release();
		}
	}

	// Destructor. Calls 'CoUninitialize()'.
	Client::~Client() NOEXCEPT {
		CoUninitialize();
	}


} // namespace COM
