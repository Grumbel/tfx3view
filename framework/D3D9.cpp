#include "D3D9.hpp"

#include "Windows.hpp" // 'clientDimensionsOf()'

#include "output streams.hpp" // 'out' and 'errors'



// Encapsulates wrappers and helpers for Microsoft's Direct3D 9 API.
namespace D3D9 {


	namespace {


		__declspec(noinline noreturn)
		void throwErrorOfCall(
			ASCIICharacter const * const toAPIFunctionsName
		) {
			errors << toAPIFunctionsName << "() failed\n";
			throw Exception();
		}


	} // namespace


	void guardCall(
		ASCIICharacter const * const	toAPIFunctionsName,
		SignedInt4B const				resultOfCall
	) {
		if(0 > resultOfCall) {
			throwErrorOfCall(toAPIFunctionsName);
		}
	}


	// Direct3D provides no way to initialize its objects in initializer lists, so we need a bunch of wrapper functions.
	namespace {


		// Wraps 'Direct3DCreate9()'.
		INLINE_CODE // called only once (in 'D3D's constructor)
		IDirect3D9 & createDirect3D9() {

			// Converts a macro's value to a string literal. Useful for efficient debug output of compile-time constants:
			//	#define VAL 123
			//	char string[] = "val is " STRING_LITERAL_FROM_MACRO(VAL); // "val is 123"
#			define ASCII_LITERAL_FROM_MACRO_INTERNAL(text) #text
#			define ASCII_LITERAL_FROM_MACRO(macro) ASCII_LITERAL_FROM_MACRO_INTERNAL(macro)

			IDirect3D9 * toResult
				// This function is extremely unlikely to fail — the application is linked against the runtime, and if a proper
				//	version wasn't installed on the machine, we would never have gotten this far ("D3D9_xx.dll is missing" error
				//	at startup).
				= Direct3DCreate9(D3D_SDK_VERSION);

			if(nullptr != toResult) {
				out << "\n\nDirect3D 9 (SDK version " ASCII_LITERAL_FROM_MACRO(D3D_SDK_VERSION) ")\n";
				return *toResult;
			} else {
				Exception::raise("could not initialize Direct3D 9");
			}
		}

		// Wraps 'IDirect3D9::CreateDevice()'.
		INLINE_CODE // called only once (in 'GPU's constructor)
		IDirect3DDevice9 & createDirect3DDevice9(
			IDirect3D9 &				Direct3D,
			WinAPI::WindowHandle const	outputWindow,
			bool const					windowed,
			D3DFORMAT const				backBuffersFormat, // ignored in windowed mode
			UnsignedInt const			multisampling,
			D3DFORMAT const				depthBuffersFormat // can be "D3DFMT_UNKNOWN" to disable automatic depth-stencil setup
		) {
			IDirect3DDevice9 * toResult = nullptr;

			// Always use the default adapter for the D3D device:
			//		o almost all systems have only one adapter (it's not 1997 any more);
			//		o in notebooks with a 3D accelerator and a seperate 2D accelerator, 3D is always the default adapter; and
			//		o there is currently no infrastructure (configuration tool, registry key, INI file) to set the index.
			static UnsignedInt4B const adaptersIndex = 0u;

			// Does the adapter provide hardware acceleration ('D3DDEVTYPE_HAL')?
			if(0 > Direct3D.CheckDeviceType(adaptersIndex, D3DDEVTYPE_HAL, backBuffersFormat, backBuffersFormat, windowed)) {
				Exception::raise("no Direct3D 9 hardware acceleration available from the system default adapter\n");
			}

			// An output window width and height is only necessary in fullscreen mode. Otherwise, if width and height are
			//	zeroed, Direct3D will automatically compute the window's dimensions.
			assert("Direct3D 9 requires an output window", nullptr != outputWindow);
			Windows::WindowDimensions outputWindowsDimensions;
			if(windowed) {
				outputWindowsDimensions.widthInPixels  = 0u;
				outputWindowsDimensions.heightInPixels = 0u;
			} else {
				outputWindowsDimensions = Windows::clientDimensionsOf(outputWindow);
				assert("output window too small", 4 <= outputWindowsDimensions.widthInPixels);
				assert("output window too small", 4 <= outputWindowsDimensions.heightInPixels);
			}

			// Must be non-'const' because D3D9 sucks, so it is uninitialized and will be filled over the rest of this function.
			D3DPRESENT_PARAMETERS presentationParameters = {
				outputWindowsDimensions.widthInPixels,	// BackBufferWidth
				outputWindowsDimensions.heightInPixels,	// BackBufferHeight
				backBuffersFormat,						// BackBufferFormat
				1u,										// BackBufferCount — best for most apps
				D3DMULTISAMPLE_NONE,					// MultiSampleType — default, always supported
				0u,										// MultiSampleQuality — default, always supported
				D3DSWAPEFFECT_DISCARD,					// SwapEffect — best chosen by driver
				outputWindow,							// hDeviceWindow
				windowed,								// Windowed
				D3DFMT_UNKNOWN != depthBuffersFormat,	// EnableAutoDepthStencil
				depthBuffersFormat,						// AutoDepthStencilFormat
				0u,										// Flags
				windowed ? 0u : 85u,					// FullScreen_RefreshRateInHz — !TODO!
				D3DPRESENT_INTERVAL::ONE,				// PresentationInterval — vertically synchronized
			};

			if(presentationParameters.EnableAutoDepthStencil) {
				// Does the adapter support the given depth-stencil format with the given back buffer format?
				if(0 > Direct3D.CheckDepthStencilMatch(
					adaptersIndex, D3DDEVTYPE_HAL,
					presentationParameters.BackBufferFormat,
					presentationParameters.BackBufferFormat,
					presentationParameters.AutoDepthStencilFormat
				)) {
					errors << "system default adapter does not support the depth-stencil format "
						   << presentationParameters.AutoDepthStencilFormat << " with the back buffer format "
						   << presentationParameters.BackBufferFormat << '\n';
					throw Exception();
				}
			}

			// Check the multisample level.
			if(0 == multisampling) { // Highest supported?
				for(UnsignedInt SamplesPerPixel = 2; SamplesPerPixel < 16; ++SamplesPerPixel) {
					if(0 <= Direct3D.CheckDeviceMultiSampleType(
						adaptersIndex, D3DDEVTYPE_HAL,
						presentationParameters.BackBufferFormat, presentationParameters.Windowed,
						D3DMULTISAMPLE_TYPE(SamplesPerPixel), nullptr)
					 && 0 <= Direct3D.CheckDeviceMultiSampleType(
						adaptersIndex, D3DDEVTYPE_HAL,
						presentationParameters.BackBufferFormat, presentationParameters.Windowed,
						D3DMULTISAMPLE_TYPE(SamplesPerPixel), nullptr)
					) {
						presentationParameters.MultiSampleType = D3DMULTISAMPLE_TYPE(SamplesPerPixel);
					}
				} // for each multisample level
				out << "auto-selected " << maximumOf(UnsignedInt1B(1u), UnsignedInt1B(presentationParameters.MultiSampleType))
					<< "x AA\n";
			} else if(1 == multisampling) {
				// No multi-sampling is always supported.
				presentationParameters.MultiSampleType = D3DMULTISAMPLE_NONE;
			} else {
				if(0 > Direct3D.CheckDeviceMultiSampleType(
					adaptersIndex, D3DDEVTYPE_HAL,
					presentationParameters.BackBufferFormat, presentationParameters.Windowed,
					D3DMULTISAMPLE_TYPE(multisampling), nullptr)
				 || 0 > Direct3D.CheckDeviceMultiSampleType(
					adaptersIndex, D3DDEVTYPE_HAL,
					presentationParameters.BackBufferFormat, presentationParameters.Windowed,
					D3DMULTISAMPLE_TYPE(multisampling), nullptr)
				) {
					errors << "the Direct3D device does not support the requested multi-sample level; using default\n";
				} else {
					presentationParameters.MultiSampleType = D3DMULTISAMPLE_TYPE(multisampling);
				}
			}

			D3DCAPS9 devicesCapabilities = { };
			Direct3D.GetDeviceCaps(adaptersIndex, D3DDEVTYPE_HAL, &devicesCapabilities);

			// Enable vertical synchronization (disabling it is nonsense for anything but benchmarking).
			// 'D3DPRESENT_INTERVAL_ONE' is generelly to be preferred over 'D3DPRESENT_INTERVAL_DEFAULT' for it suppresses
			//	tearing more effectively:
			//
			//		"I found a note in the Dx9 docs that is quite illuminating. They mention that if you use
			//		 PRESENT_INTERVAL_DEFAULT, the action is to sync to vblank. If you use PRESENT_INTERVAL_ONE, the action is
			//		 the same - but there is a difference, it automatically does a timeBeginPeriod(1) for you to help you hit
			//		 vsync more precisely."
			//	(cbloom rants — "03-02-09 - Sleep Sucks and VSync Woes")
			//
			if(devicesCapabilities.PresentationIntervals & D3DPRESENT_INTERVAL::ONE) {
				presentationParameters.PresentationInterval = D3DPRESENT_INTERVAL::ONE;
			} else {
				out << "the Direct3D device cannot synchronize vertically; tearing might occur\n";
				presentationParameters.PresentationInterval = D3DPRESENT_INTERVAL::IMMEDIATE;
			}

			// Check whether the device supports hardware vertexprocessing.
			UnsignedInt4B const vertexProcessing = (0u != devicesCapabilities.VertexProcessingCaps)
													? D3DCREATE::HARDWARE_VERTEXPROCESSING
													: D3DCREATE::SOFTWARE_VERTEXPROCESSING;
			out << "auto-selected " << (0u != devicesCapabilities.VertexProcessingCaps ? "pure hard" : "soft") << "ware vertex"
				   " processing\n";

			// Create the device:
			out << "trying to create a Direct3D 9 device (" << UnsignedInt2B(presentationParameters.BackBufferWidth) << 'x'
				<< UnsignedInt2B(presentationParameters.BackBufferHeight) << ", "
				<< UnsignedInt1B(presentationParameters.MultiSampleType) << "x AA, "
				<< (presentationParameters.Windowed ? "windowed" : "fullscreen") << ")\n";

			// Final notes: Use a pure device where available. If the CPU load is already high, we don't need additional CPU
			//	load due to the Direct3D runtime trying to optimize the rare state changes.
			// Never let D3D change operation mode of the FPU globally. According to Chuck Walbourn, this may even happen on
			//	x64, where the SSE status is set to flush denorms.
			UnsignedInt4B behaviorFlags = D3DCREATE::FPU_PRESERVE | vertexProcessing;
			if(D3DCREATE::HARDWARE_VERTEXPROCESSING == vertexProcessing) {
				behaviorFlags = behaviorFlags | D3DCREATE::PUREDEVICE;
			}

			guardCall("IDirect3D9::CreateDevice", Direct3D.CreateDevice(
				D3DADAPTER_DEFAULT,
				D3DDEVTYPE_HAL,
				outputWindow,
				behaviorFlags,
				&presentationParameters,
				&toResult
			));

			assert("IDirect3D9::CreateDevice() failure", nullptr != toResult);
			return *toResult;
		}

		// Wraps 'IDirect3D9::GetAdapterIdentifier()'.
		INLINE_CODE // called only once (in 'GPU's constructor)
		D3DADAPTER_IDENTIFIER9 const getAdapterIdentifier(
			IDirect3D9 &		Direct3D,
			UnsignedInt const	adaptersIndex
		) {
			D3DADAPTER_IDENTIFIER9 identifier;

			// Cannot fail:
			//
			//		"D3DERR_INVALIDCALL is returned if Adapter is out of range, if Flags contains unrecognized parameters, or if
			//		 pIdentifier is NULL or points to unwriteable memory."
			//			(MSDN — "IDirect3D9::GetAdapterIdentifier method (Windows)")
			//
			//	• If the adapter's index was invalid, this would not be reached at all;
			//	• 0 is a valid flag; and
			//	• the result is reserved on the heap, so it is non-'nullptr' and writable.
			Direct3D.GetAdapterIdentifier(adaptersIndex, 0, &identifier);

			return identifier;
		}

		// Wraps 'IDirect3D9::GetDeviceCaps()'.
		INLINE_CODE // called only once (in 'GPU's constructor)
		D3DCAPS9 const getDeviceCaps(
			IDirect3D9 &		Direct3D,
			UnsignedInt const	adaptersIndex
		) {
			D3DCAPS9 capabilities;

			Direct3D.GetDeviceCaps(adaptersIndex, D3DDEVTYPE_HAL, &capabilities);

			return capabilities;
		}

		// Wraps 'IDirect3DDevice9::CreateVertexDeclaration()'.
		INLINE_CODE // called only once (in 'VertexDeclaration's constructor)
		IDirect3DVertexDeclaration9 & createVertexDeclaration(
			IDirect3DDevice9 &				itsGPU,
			D3DVERTEXELEMENT9 const * const	itsElements
		) {
			assert("cannot create an empty vertex declaration", nullptr != itsElements);

			IDirect3DVertexDeclaration9 * toResult = nullptr;

			guardCall("IDirect3DDevice9::CreateVertexDeclaration", itsGPU.CreateVertexDeclaration(itsElements, &toResult));

			assert("IDirect3DDevice9::CreateVertexDeclaration() error", nullptr != toResult);
			return *toResult;
		}

		// Wraps 'IDirect3DDevice9::CreateTexture()'.
		INLINE_CODE // called only once (in 'Texture's constructor)
		IDirect3DTexture9 & createTexture(
			IDirect3DDevice9 &		itsGPU,
			Number const			itsWidth,
			Number const			itsHeight,
			Number const			itsNumberOfMipLevelsOrZero,
			UnsignedInt4B const		itsUsage,
			D3DFORMAT const			itsFormat,
			D3DPOOL const			itsPool
		) {
			IDirect3DTexture9 * toResult = nullptr;

			guardCall("IDirect3DDevice9::CreateTexture", itsGPU.CreateTexture(
				UnsignedInt4B(itsWidth),
				UnsignedInt4B(itsHeight),
				UnsignedInt4B(itsNumberOfMipLevelsOrZero),
				itsUsage, itsFormat, itsPool,
				&toResult, nullptr
			));

			assert("IDirect3DDevice9::CreateTexture() error", nullptr != toResult);
			return *toResult;
		}

		// Wraps 'IDirect3DSurface9::GetDesc()'.
		INLINE_CODE // called only once (in 'MappedSurface's constructor)
		D3DSURFACE_DESC getSurfaceDesc(
			IDirect3DSurface9 & surface
		) {
			D3DSURFACE_DESC result;

			// Will not fail, "&result" is always valid.
			surface.GetDesc(&result);

			return result;
		}

		// Wraps "IDirect3DTexture9::GetSurfaceLevel()".
		INLINE_CODE // called only once (in 'MappedSurface's constructor)
		IDirect3DSurface9 & getSurfaceLevel(
			IDirect3DTexture9 &	texture,
			UnsignedInt const	mipLevel
		) {
			IDirect3DSurface9 * toResult = nullptr;

			guardCall("IDirect3DTexture9::GetSurfaceLevel", texture.GetSurfaceLevel(mipLevel, &toResult));

			assert("IDirect3DTexture9::GetSurfaceLevel() error", nullptr != toResult);
			return *toResult;
		}

	} // namespace


	// Default constructor. Throws an exception if Direct3D 9 is not installed on this machine.
	D3D::D3D()
		: COM::Reference<IDirect3D9>(createDirect3D9())
	{
	}


	// Default constructor. Throws an exception if Direct3D 9 is not installed on this machine or if the back buffer's
	//	format is unavailable.
	// For "MultiSampling", pass
	//	• 0 to choose highest multisample anti-aliasing quality available
	//	• 1 to disable multisample anti-aliasing
	//	• n to request n× multisample anti-aliasing (if unavailable, anti-aliasing is disabled and a warning is printed).
	// You can disable automatic depth-stencil setup by passing "D3DFMT_UNKNOWN" for "depthBuffersFormat".
	GPU::GPU(
		D3D &						Direct3D,
		WinAPI::WindowHandle const	outputWindow,
		bool const					windowed,
		D3DFORMAT const				backbuffersFormat, // ignored in windowed mode
		UnsignedInt const			multiSampling,
		D3DFORMAT const				depthBuffersFormat
	)
		: COM::Reference<IDirect3DDevice9>(createDirect3DDevice9(
			Direct3D,
			outputWindow, windowed,
			backbuffersFormat, multiSampling, depthBuffersFormat))
		, identifier(getAdapterIdentifier(Direct3D, 0u))
		, capabilities(getDeviceCaps(Direct3D, 0u))
	{
		out << "successfully created a Direct3D device on " << identifier.Description << '\n';
	}

	// Checks whether the GPU supports automatic mip map generation.
	bool GPU::canGenerateMipMaps() const {
		// See MSDN — "D3DCAPS2 (Windows)".
		return 0u != (capabilities.Caps2 & D3DCAPS2::CANAUTOGENMIPMAP);
	}

	// Returns the best texture filter below or equal to the given preference which is available on the GPU. Accepts
	//	• 1 for trilinear filtering
	//	• n for n× anisotropic filtering
	UnsignedInt GPU::bestTextureFilter(
		UnsignedInt const preference
	) const {
		assert("invalid Direct3D 9 anisotropy level", 16u >= preference);
		if(1u == preference) { // Is only trilinear filtering requested?
			return 1u;
		} else if(0u == (capabilities.RasterCaps & D3DPRASTERCAPS::ANISOTROPY)) { // Is anisotropy requested, but not supported?
			return 1u; // trilinear
		} else if(0u == preference) { // Is the highest anisotropic filter available requested?
			return capabilities.MaxAnisotropy;
		} else {
			// Return the highest level of anistropy below or equal to the preferred level.
			return minimumOf<UnsignedInt>(preference, capabilities.MaxAnisotropy);
		}
	}

	template <>
	SignedInt4B createShaderFromBytecode(
		IDirect3DDevice9 &			GPU,
		IDirect3DVertexShader9 * &	toShaderToBeCreated,
		UnsignedInt4B const *		toItsBytecode
	) {
		return GPU.CreateVertexShader(toItsBytecode, &toShaderToBeCreated);
	}
	template <>
	SignedInt4B createShaderFromBytecode(
		IDirect3DDevice9 &			GPU,
		IDirect3DPixelShader9 * &	toShaderToBeCreated,
		UnsignedInt4B const *		toItsBytecode
	) {
		return GPU. CreatePixelShader(toItsBytecode, &toShaderToBeCreated);
	}

	// Binds the shader to the rendering pipeline.
	template <>
	void Shader<IDirect3DVertexShader9>::bindTo(
		IDirect3DDevice9 & GPU
	) {
		GPU.SetVertexShader(&myInterface);
	}
	template <>
	void Shader<IDirect3DPixelShader9>::bindTo(
		IDirect3DDevice9 & GPU
	) {
		GPU.SetPixelShader(&myInterface);
	}

	// Constructor.
	VertexDeclaration::VertexDeclaration(
		IDirect3DDevice9 &				itsGPU,
		D3DVERTEXELEMENT9 const * const	toItsElements
	)
		: COM::Reference<IDirect3DVertexDeclaration9>(createVertexDeclaration(itsGPU, toItsElements))
	{
	}

	// Binds the vertex declaration to the given GPU.
	void VertexDeclaration::bindTo(
		IDirect3DDevice9 & GPU
	) {
		GPU.SetVertexDeclaration(&myInterface);
	}

	// Constructor. Creates a texture of the given properties on the given GPU.
	// Pass 0 for "ItsNumberOfMipLevelsOrZero" to auto-generate all mip levels.
	Texture::Texture(
		IDirect3DDevice9 &	itsGPU,
		Number const		itsWidth,
		Number const		itsHeight,
		Number const		itsNumberOfMipLevelsOrZero,
		UnsignedInt4B const	itsUsage,
		D3DFORMAT const		itsFormat,
		D3DPOOL const		itsPool
	)
		: COM::Reference<IDirect3DTexture9>(createTexture(itsGPU,
			itsWidth, itsHeight, itsNumberOfMipLevelsOrZero,
			itsUsage, itsFormat, itsPool
		))
	{
	}

	// Constructor. Initializes the surface to the given mip level of the given texture.
	Surface::Surface(
		IDirect3DTexture9 &	texture,
		UnsignedInt const	mipLevel
	)
		: COM::Reference<IDirect3DSurface9>(getSurfaceLevel(texture, mipLevel))
	{
	}

	// Constructor. Maps the entire surface.
	MappedSurface::MappedSurface(
		IDirect3DSurface9 &	surfaceToBeMapped,
		UnsignedInt4B const	flags
	)
		: myMappedSurface(surfaceToBeMapped)
		, myMappedSurfacesDescription(getSurfaceDesc(surfaceToBeMapped))
	{
		guardCall("IDirect3DSurface9::LockRect", surfaceToBeMapped.LockRect(&myMap, nullptr, flags));
		assert("IDirect3DSurface9::LockRect() error", nullptr != myMap.pBits);
		assert("IDirect3DSurface9::LockRect() error", 0 < myMap.Pitch);
	}

	// Returns the surface's dimensions, in pixels.
	Number MappedSurface::width() const {
		return myMappedSurfacesDescription.Width;
	}
	Number MappedSurface::height() const {
		return myMappedSurfacesDescription.Height;
	}

	// Returns the surface's format.
	D3DFORMAT MappedSurface::format() const {
		return myMappedSurfacesDescription.Format;
	}

	// Returns the surface's pitch, in bytes.
	Size MappedSurface::pitch() const {
		return myMap.Pitch;
	}

	// Returns a pointer to the line at the given, zero-based index.
	Byte * MappedSurface::line(
		Number const itsIndex
	) {
		assert("mapped surface line access out-of-range", itsIndex < myMappedSurfacesDescription.Height);
		return reinterpret_cast<Byte *>(myMap.pBits) + (itsIndex * myMap.Pitch);
	}

	// Destructor. Unmaps the surface.
	MappedSurface::~MappedSurface() NOEXCEPT {
		myMappedSurface.UnlockRect();
	}

} // namespace D3D9
