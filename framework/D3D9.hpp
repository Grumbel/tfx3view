#pragma once

#include "COM.hpp"

#if defined _DEBUG
#	define D3D_DEBUG_INFO // enable Direct3D 9 debugging (MSDN — "Enabling Direct3D Debug Information (Direct3D 9) (Windows)")
#endif
#include "WinAPI.hpp"
#include "internal/Direct3D 9.hpp"


// Encapsulates wrappers and helpers for Microsoft's Direct3D 9 API.
namespace D3D9 {

	void guardCall(
		ASCIICharacter const *	toAPIFunctionsName,
		SignedInt4B				resultOfCall
	);


	// Wraps the 'IDirect3D9' (Direct3D client) interface.
	class D3D
		: public COM::Reference<IDirect3D9>
	{
	public:

		// Default constructor. Throws an exception if Direct3D 9 is not installed on this machine.
		D3D();

	};


	// Some call it "device", others call it "adapter". Anyway, it wraps the 'IDirect3DDevice9' interface.
	class GPU
		: public COM::Reference<IDirect3DDevice9>
	{
	public:
		D3DADAPTER_IDENTIFIER9 const	identifier;
		D3DCAPS9 const					capabilities;

		// Default constructor. Throws an exception if Direct3D 9 is not installed on this machine or if the back buffer's
		//	format is unavailable.
		// For "MultiSampling", pass
		//	• 0 to choose highest multisample anti-aliasing quality available
		//	• 1 to disable multisample anti-aliasing
		//	• n to request n× multisample anti-aliasing (if unavailable, anti-aliasing is disabled and a warning is printed).
		// You can disable automatic depth-stencil setup by passing "D3DFMT_UNKNOWN" for "depthBuffersFormat".
		GPU(
			D3D &					Direct3D,
			WinAPI::WindowHandle	outputWindow,
			bool					windowed,
			D3DFORMAT				backbuffersFormat, // ignored in windowed mode
			UnsignedInt				multiSampling,
			D3DFORMAT				depthBuffersFormat
		);

		// Checks whether the GPU supports automatic mip map generation.
		bool canGenerateMipMaps() const;

		// Returns the best texture filter below or equal to the given preference which is available on the GPU. Accepts
		//	• 1 for trilinear filtering
		//	• n for n× anisotropic filtering
		UnsignedInt bestTextureFilter(
			UnsignedInt
		) const;

	};


	// Basically wraps 'IDirect3DDevice9::CreateXXXShader()' for all shader types.
	template <
		typename IShader
	> HResult createShaderFromBytecode(
		IDirect3DDevice9 &		GPU,
		IShader * &				toShaderToBeCreated,
		UnsignedInt4B const *	toItsBytecode
	);


	// A shader. Can be instantiated with:
	//	• 'IDirect3DVertexShader9' (typedef'd as 'VertexShader')
	//	• 'IDirect3DPixelShader9' (typedef'd as 'PixelShader')
	template <
		typename ShaderInterface
	> class Shader
		: public COM::Reference<ShaderInterface>
	{
	public:

		// Creates a shader from the given bytecode.
		Shader(
			IDirect3DDevice9 &	itsGPU,
			Byte const *		toItsBytecode
		)
			: COM::Reference<ShaderInterface>(fromBytecode(itsGPU, reinterpret_cast<UnsignedInt4B const *>(toItsBytecode)))
		{
		}

		// Creates a shader from the given bytecode.
		Shader(
			IDirect3DDevice9 &		itsGPU,
			UnsignedInt4B const *	toItsBytecode
		)
			: COM::Reference<ShaderInterface>(fromBytecode(itsGPU, toItsBytecode))
		{
		}

		// Binds the shader to the rendering pipeline.
		void bindTo(
			IDirect3DDevice9 & GPU
		);

	private:

		// Maps all functions to create a shader, so a reference can be used internally.
		static // instance-independent; used in constructor initializer list
		ShaderInterface & fromBytecode(
			IDirect3DDevice9 &		itsGPU,
			UnsignedInt4B const *	toItsBytecode
		) {
			ShaderInterface * toResult = nullptr;

			// "CreateShaderFromBytecode()" uses a return value for reasons of simplicity.
			guardCall("IDirect3DDevice9::Create***Shader", createShaderFromBytecode(itsGPU, toResult, toItsBytecode));

			assert("IDirect3DDevice9::Create***Shader() error", nullptr != toResult);
			return *toResult;
		}

	};
	typedef Shader<IDirect3DVertexShader9> VertexShader;
	typedef Shader<IDirect3DPixelShader9 > PixelShader;


	// Wraps the 'IDirect3DVertexDeclaration9' interface.
	class VertexDeclaration
		: public COM::Reference<IDirect3DVertexDeclaration9>
	{
	public:

		VertexDeclaration(
			IDirect3DDevice9 &			itsGPU,
			D3DVERTEXELEMENT9 const *	toItsElements
		);

		// Binds the vertex declaration to the given GPU.
		void bindTo(
			IDirect3DDevice9 & GPU
		);

	};


	// A two-dimensional texture.
	class Texture
		: public COM::Reference<IDirect3DTexture9>
	{
	public:

		// Constructor. Creates a texture of the given properties on the given GPU.
		// Pass 0 for "ItsNumberOfMipLevelsOrZero" to auto-generate all mip levels.
		Texture(
			IDirect3DDevice9 &	itsGPU,
			Number				itsWidth,
			Number				itsHeight,
			Number				itsNumberOfMipLevelsOrZero,
			UnsignedInt4B		itsUsage,
			D3DFORMAT			itsFormat,
			D3DPOOL				itsPool
		);

	};


	// A mip level of a texture.
	class Surface
		: public COM::Reference<IDirect3DSurface9>
	{
	public:

		// Initializes the surface to the given mip level of the given texture.
		explicit Surface(
			IDirect3DTexture9 &	texture,
			UnsignedInt			mipLevel
		);

	};


	// This correspondents to an automatic 'D3DLOCKED_RECT'. It is used to read or write mapped texture levels.
	class MappedSurface
		: NonCopyAssignable
	{
	public:

		// Maps the entire surface.
		MappedSurface(
			IDirect3DSurface9 &	surfaceToBeMapped,
			UnsignedInt4B		flags // MSDN — "D3DLOCK (Windows)"
		);

		// Returns the surface's dimensions, in pixels.
		Number width() const;
		Number height() const;

		// Returns the surface's format.
		D3DFORMAT format() const;

		// Returns the surface's pitch, in bytes.
		Size pitch() const;

		// Returns a pointer to the line at the given, zero-based index.
		Byte * line(
			Number
		);

		// Unmaps the surface.
		~MappedSurface() NOEXCEPT;

	private:
		IDirect3DSurface9 &	myMappedSurface;
		// Describes width, height and format of the mapped surface. Necessary to check for out-of-range indices when
		//	accessing individual lines.
		D3DSURFACE_DESC		myMappedSurfacesDescription;
		// Points to the memory region where the surface is mapped and contains the map's pitch.
		D3DLOCKED_RECT		myMap;
	};


} // namespace D3D9