#pragma once

#pragma comment(lib, "d3d9.lib")


// TODO
namespace WinAPI {

	struct RegionData;

	struct PaletteEntry;

} // namespace WinAPI


#define DIRECT3D_VERSION 0x0900


#ifdef D3D_DEBUG_INFO
#	define D3D_SDK_VERSION	 (32 | 0x80000000)
#	define D3D9b_SDK_VERSION (31 | 0x80000000)
#else
#	define D3D_SDK_VERSION	 32
#	define D3D9b_SDK_VERSION 31
#endif


struct IDirect3D9;
struct IDirect3DDevice9;
struct IDirect3DStateBlock9;
struct IDirect3DSwapChain9;
struct IDirect3DResource9;
struct IDirect3DVertexDeclaration9;
struct IDirect3DVertexShader9;
struct IDirect3DPixelShader9;
struct IDirect3DBaseTexture9;
struct IDirect3DTexture9;
struct IDirect3DVolumeTexture9;
struct IDirect3DCubeTexture9;
struct IDirect3DVertexBuffer9;
struct IDirect3DIndexBuffer9;
struct IDirect3DSurface9;
struct IDirect3DVolume9;
struct IDirect3DQuery9;


#if defined COMPILED_FOR_X86
#	pragma pack(4)
#endif


// D3DCOLOR is equivalent to D3DFMT_A8R8G8B8
typedef UnsignedInt4B D3DCOLOR;

// maps unsigned 8 bits/channel to D3DCOLOR
#define D3DCOLOR_ARGB(a,r,g,b)	(D3DCOLOR((((a)&0xff)<<24)|(((r)&0xff)<<16)|(((g)&0xff)<<8)|((b)&0xff)))
#define D3DCOLOR_RGBA(r,g,b,a)	D3DCOLOR_ARGB(a,r,g,b)
#define D3DCOLOR_XRGB(r,g,b)	D3DCOLOR_ARGB(0xff,r,g,b)

#define D3DCOLOR_XYUV(y,u,v)	D3DCOLOR_ARGB(0xff,y,u,v)
#define D3DCOLOR_AYUV(a,y,u,v)	D3DCOLOR_ARGB(a,y,u,v)

// maps floating point channels (0.f to 1.f range) to D3DCOLOR
#define D3DCOLOR_COLORVALUE(r,g,b,a) \
	D3DCOLOR_RGBA(UnsignedInt4B((r)*255.f),UnsignedInt4B((g)*255.f),UnsignedInt4B((b)*255.f),UnsignedInt4B((a)*255.f))


struct D3DVECTOR {
	float x;
	float y;
	float z;
};

struct D3DCOLORVALUE {
	float r;
	float g;
	float b;
	float a;
};

struct D3DRECT {
	UnsignedInt4B x1;
	UnsignedInt4B y1;
	UnsignedInt4B x2;
	UnsignedInt4B y2;
};

union D3DMATRIX {
	struct oneByOne {
		float	_11, _12, _13, _14;
		float	_21, _22, _23, _24;
		float	_31, _32, _33, _34;
		float	_41, _42, _43, _44;
	};
	float	m[4][4];
};

struct D3DVIEWPORT9 {
	UnsignedInt4B	X;
	UnsignedInt4B	Y;		// Viewport Top left
	UnsignedInt4B	Width;
	UnsignedInt4B	Height;	// Viewport Dimensions
	float			MinZ;	// Min/max of clip Volum
	float			MaxZ;
};

// Values for clip fields.

// Max number of user clipping planes, supported in D3D.
UnsignedInt4B const D3DMAXUSERCLIPPLANES = 32;

// These bits could be ORed together to use with D3DRS_CLIPPLANEENABLE
UnsignedInt4B const D3DCLIPPLANE0 = 1 << 0;
UnsignedInt4B const D3DCLIPPLANE1 = 1 << 1;
UnsignedInt4B const D3DCLIPPLANE2 = 1 << 2;
UnsignedInt4B const D3DCLIPPLANE3 = 1 << 3;
UnsignedInt4B const D3DCLIPPLANE4 = 1 << 4;
UnsignedInt4B const D3DCLIPPLANE5 = 1 << 5;

// The following bits are used in the ClipUnion and ClipIntersection members of the D3DCLIPSTATUS9
UnsignedInt4B const D3DCS_LEFT			= 0x00000001;
UnsignedInt4B const D3DCS_RIGHT			= 0x00000002;
UnsignedInt4B const D3DCS_TOP			= 0x00000004;
UnsignedInt4B const D3DCS_BOTTOM		= 0x00000008;
UnsignedInt4B const D3DCS_FRONT			= 0x00000010;
UnsignedInt4B const D3DCS_BACK			= 0x00000020;
UnsignedInt4B const D3DCS_PLANE0		= 0x00000040;
UnsignedInt4B const D3DCS_PLANE1		= 0x00000080;
UnsignedInt4B const D3DCS_PLANE2		= 0x00000100;
UnsignedInt4B const D3DCS_PLANE3		= 0x00000200;
UnsignedInt4B const D3DCS_PLANE4		= 0x00000400;
UnsignedInt4B const D3DCS_PLANE5		= 0x00000800;
UnsignedInt4B const D3DCS_ALL			= D3DCS_LEFT | D3DCS_RIGHT | D3DCS_TOP | D3DCS_BOTTOM | D3DCS_FRONT | D3DCS_BACK
										| D3DCS_PLANE0 | D3DCS_PLANE1 | D3DCS_PLANE2 | D3DCS_PLANE3 | D3DCS_PLANE4
										| D3DCS_PLANE5;

struct D3DCLIPSTATUS9 {
	UnsignedInt4B ClipUnion;
	UnsignedInt4B ClipIntersection;
};

struct D3DMATERIAL9 {
	D3DCOLORVALUE	Diffuse;	// Diffuse color RGBA
	D3DCOLORVALUE	Ambient;	// Ambient color RGB
	D3DCOLORVALUE	Specular;	// Specular 'shininess'
	D3DCOLORVALUE	Emissive;	// Emissive color RGB
	float			Power;		// Sharpness if specular highlight
};

enum D3DLIGHTTYPE : UnsignedInt4B {
	D3DLIGHT_POINT		= 1,
	D3DLIGHT_SPOT		= 2,
	D3DLIGHT_DIRECTIONAL= 3
};

struct D3DLIGHT9 {
	D3DLIGHTTYPE	Type;			// Type of light source
	D3DCOLORVALUE	Diffuse;		// Diffuse color of light
	D3DCOLORVALUE	Specular;		// Specular color of light
	D3DCOLORVALUE	Ambient;		// Ambient color of light
	D3DVECTOR		Position;		// Position in world space
	D3DVECTOR		Direction;		// Direction in world space
	float			Range;			// Cutoff range
	float			Falloff;		// Falloff
	float			Attenuation0;	// Constant attenuation
	float			Attenuation1;	// Linear attenuation
	float			Attenuation2;	// Quadratic attenuation
	float			Theta;			// Inner angle of spotlight cone
	float			Phi;			// Outer angle of spotlight cone
};

// Options for clearing
namespace D3DCLEAR {
	UnsignedInt4B const TARGET	= 0x00000001; // clear target surface
	UnsignedInt4B const ZBUFFER	= 0x00000002; // clear target z buffer
	UnsignedInt4B const STENCIL	= 0x00000004; // clear stencil planes
}

// The following defines the rendering states

enum D3DSHADEMODE : UnsignedInt4B {
	D3DSHADE_FLAT		= 1,
	D3DSHADE_GOURAUD	= 2,
	D3DSHADE_PHONG		= 3
};

enum D3DFILLMODE : UnsignedInt4B {
	D3DFILL_POINT		= 1,
	D3DFILL_WIREFRAME	= 2,
	D3DFILL_SOLID		= 3
};

enum D3DBLEND : UnsignedInt4B {
	D3DBLEND_ZERO			= 1,
	D3DBLEND_ONE			= 2,
	D3DBLEND_SRCCOLOR		= 3,
	D3DBLEND_INVSRCCOLOR	= 4,
	D3DBLEND_SRCALPHA		= 5,
	D3DBLEND_INVSRCALPHA	= 6,
	D3DBLEND_DESTALPHA		= 7,
	D3DBLEND_INVDESTALPHA	= 8,
	D3DBLEND_DESTCOLOR		= 9,
	D3DBLEND_INVDESTCOLOR	= 10,
	D3DBLEND_SRCALPHASAT	= 11,
	D3DBLEND_BOTHSRCALPHA	= 12,
	D3DBLEND_BOTHINVSRCALPHA= 13,
	D3DBLEND_BLENDFACTOR	= 14, // only supported if D3DPBLENDCAPS_BLENDFACTOR is on
	D3DBLEND_INVBLENDFACTOR	= 15 // only supported if D3DPBLENDCAPS_BLENDFACTOR is on
};

enum D3DBLENDOP : UnsignedInt4B {
	D3DBLENDOP_ADD			= 1,
	D3DBLENDOP_SUBTRACT		= 2,
	D3DBLENDOP_REVSUBTRACT	= 3,
	D3DBLENDOP_MIN			= 4,
	D3DBLENDOP_MAX			= 5
};

enum D3DTEXTUREADDRESS : UnsignedInt4B {
	D3DTADDRESS_WRAP		= 1,
	D3DTADDRESS_MIRROR		= 2,
	D3DTADDRESS_CLAMP		= 3,
	D3DTADDRESS_BORDER		= 4,
	D3DTADDRESS_MIRRORONCE	= 5
};

enum D3DCULL : UnsignedInt4B {
	D3DCULL_NONE= 1,
	D3DCULL_CW	= 2,
	D3DCULL_CCW	= 3
};

enum D3DCMPFUNC : UnsignedInt4B {
	D3DCMP_NEVER		= 1,
	D3DCMP_LESS			= 2,
	D3DCMP_EQUAL		= 3,
	D3DCMP_LESSEQUAL	= 4,
	D3DCMP_GREATER		= 5,
	D3DCMP_NOTEQUAL		= 6,
	D3DCMP_GREATEREQUAL	= 7,
	D3DCMP_ALWAYS		= 8
};

enum D3DSTENCILOP : UnsignedInt4B {
	D3DSTENCILOP_KEEP		= 1,
	D3DSTENCILOP_ZERO		= 2,
	D3DSTENCILOP_REPLACE	= 3,
	D3DSTENCILOP_INCRSAT	= 4,
	D3DSTENCILOP_DECRSAT	= 5,
	D3DSTENCILOP_INVERT		= 6,
	D3DSTENCILOP_INCR		= 7,
	D3DSTENCILOP_DECR		= 8
};

enum D3DFOGMODE : UnsignedInt4B {
	D3DFOG_NONE,
	D3DFOG_EXP,
	D3DFOG_EXP2,
	D3DFOG_LINEAR
};

enum D3DZBUFFERTYPE : UnsignedInt4B {
	D3DZB_FALSE,
	D3DZB_TRUE,	// Z buffering
	D3DZB_USEW	// W buffering
};

// Primitives supported by draw-primitive API
enum D3DPRIMITIVETYPE : UnsignedInt4B {
	D3DPT_POINTLIST		= 1,
	D3DPT_LINELIST		= 2,
	D3DPT_LINESTRIP		= 3,
	D3DPT_TRIANGLELIST	= 4,
	D3DPT_TRIANGLESTRIP	= 5,
	D3DPT_TRIANGLEFAN	= 6
};

enum D3DTRANSFORMSTATETYPE : UnsignedInt4B {
	D3DTS_VIEW			= 2,
	D3DTS_PROJECTION	= 3,
	D3DTS_TEXTURE0		= 16,
	D3DTS_TEXTURE1		= 17,
	D3DTS_TEXTURE2		= 18,
	D3DTS_TEXTURE3		= 19,
	D3DTS_TEXTURE4		= 20,
	D3DTS_TEXTURE5		= 21,
	D3DTS_TEXTURE6		= 22,
	D3DTS_TEXTURE7		= 23
};

#define D3DTS_WORLDMATRIX(index) (D3DTRANSFORMSTATETYPE)(index + 256)
#define D3DTS_WORLD  D3DTS_WORLDMATRIX(0)
#define D3DTS_WORLD1 D3DTS_WORLDMATRIX(1)
#define D3DTS_WORLD2 D3DTS_WORLDMATRIX(2)
#define D3DTS_WORLD3 D3DTS_WORLDMATRIX(3)

enum D3DRENDERSTATETYPE : UnsignedInt4B {
	D3DRS_ZENABLE					= 7,	// D3DZBUFFERTYPE (or TRUE/FALSE for legacy)
	D3DRS_FILLMODE					= 8,	// D3DFILLMODE
	D3DRS_SHADEMODE					= 9,	// D3DSHADEMODE
	D3DRS_ZWRITEENABLE				= 14,	// TRUE to enable z writes
	D3DRS_ALPHATESTENABLE			= 15,	// TRUE to enable alpha tests
	D3DRS_LASTPIXEL					= 16,	// TRUE for last-pixel on lines
	D3DRS_SRCBLEND					= 19,	// D3DBLEND
	D3DRS_DESTBLEND					= 20,	// D3DBLEND
	D3DRS_CULLMODE					= 22,	// D3DCULL
	D3DRS_ZFUNC						= 23,	// D3DCMPFUNC
	D3DRS_ALPHAREF					= 24,	// D3DFIXED
	D3DRS_ALPHAFUNC					= 25,	// D3DCMPFUNC
	D3DRS_DITHERENABLE				= 26,	// TRUE to enable dithering
	D3DRS_ALPHABLENDENABLE			= 27,	// TRUE to enable alpha blending
	D3DRS_FOGENABLE					= 28,	// TRUE to enable fog blending
	D3DRS_SPECULARENABLE			= 29,	// TRUE to enable specular
	D3DRS_FOGCOLOR					= 34,	// D3DCOLOR
	D3DRS_FOGTABLEMODE				= 35,	// D3DFOGMODE
	D3DRS_FOGSTART					= 36,	// Fog start (for both vertex and pixel fog)
	D3DRS_FOGEND					= 37,	// Fog end
	D3DRS_FOGDENSITY				= 38,	// Fog density
	D3DRS_RANGEFOGENABLE			= 48,	// Enables range-based fog
	D3DRS_STENCILENABLE				= 52,	// SignedInt4B enable/disable stenciling
	D3DRS_STENCILFAIL				= 53,	// D3DSTENCILOP to do if stencil test fails
	D3DRS_STENCILZFAIL				= 54,	// D3DSTENCILOP to do if stencil test passes and Z test fails
	D3DRS_STENCILPASS				= 55,	// D3DSTENCILOP to do if both stencil and Z tests pass
	D3DRS_STENCILFUNC				= 56,	// D3DCMPFUNC fn.  Stencil Test passes if ((ref & mask) stencilfn (stencil & mask)) is true
	D3DRS_STENCILREF				= 57,	// Reference value used in stencil test
	D3DRS_STENCILMASK				= 58,	// Mask value used in stencil test
	D3DRS_STENCILWRITEMASK			= 59,	// Write mask applied to values written to stencil buffer
	D3DRS_TEXTUREFACTOR				= 60,	// D3DCOLOR used for multi-texture blend
	D3DRS_WRAP0						= 128,	// wrap for 1st texture coord. set
	D3DRS_WRAP1						= 129,	// wrap for 2nd texture coord. set
	D3DRS_WRAP2						= 130,	// wrap for 3rd texture coord. set
	D3DRS_WRAP3						= 131,	// wrap for 4th texture coord. set
	D3DRS_WRAP4						= 132,	// wrap for 5th texture coord. set
	D3DRS_WRAP5						= 133,	// wrap for 6th texture coord. set
	D3DRS_WRAP6						= 134,	// wrap for 7th texture coord. set
	D3DRS_WRAP7						= 135,	// wrap for 8th texture coord. set
	D3DRS_CLIPPING					= 136,
	D3DRS_LIGHTING					= 137,
	D3DRS_AMBIENT					= 139,
	D3DRS_FOGVERTEXMODE				= 140,
	D3DRS_COLORVERTEX				= 141,
	D3DRS_LOCALVIEWER				= 142,
	D3DRS_NORMALIZENORMALS			= 143,
	D3DRS_DIFFUSEMATERIALSOURCE		= 145,
	D3DRS_SPECULARMATERIALSOURCE	= 146,
	D3DRS_AMBIENTMATERIALSOURCE		= 147,
	D3DRS_EMISSIVEMATERIALSOURCE	= 148,
	D3DRS_VERTEXBLEND				= 151,
	D3DRS_CLIPPLANEENABLE			= 152,
	D3DRS_POINTSIZE					= 154,	// float point size
	D3DRS_POINTSIZE_MIN				= 155,	// float point size min threshold
	D3DRS_POINTSPRITEENABLE			= 156,	// int point texture coord control
	D3DRS_POINTSCALEENABLE			= 157,	// int point size scale enable
	D3DRS_POINTSCALE_A				= 158,	// float point attenuation A value
	D3DRS_POINTSCALE_B				= 159,	// float point attenuation B value
	D3DRS_POINTSCALE_C				= 160,	// float point attenuation C value
	D3DRS_MULTISAMPLEANTIALIAS		= 161,	// SignedInt4B - set to do FSAA with multisample buffer
	D3DRS_MULTISAMPLEMASK			= 162,	// UnsignedInt4B - per-sample enable/disable
	D3DRS_PATCHEDGESTYLE			= 163,	// Sets whether patch edges will use float style tessellation
	D3DRS_DEBUGMONITORTOKEN			= 165,	// DEBUG ONLY - token to debug monitor
	D3DRS_POINTSIZE_MAX				= 166,	// float point size max threshold
	D3DRS_INDEXEDVERTEXBLENDENABLE	= 167,
	D3DRS_COLORWRITEENABLE			= 168,	// per-channel write enable
	D3DRS_TWEENFACTOR				= 170,	// float tween factor
	D3DRS_BLENDOP					= 171,	// D3DBLENDOP setting
	D3DRS_POSITIONDEGREE			= 172,	// NPatch position interpolation degree. D3DDEGREE_LINEAR or D3DDEGREE_CUBIC (default)
	D3DRS_NORMALDEGREE				= 173,	// NPatch normal interpolation degree. D3DDEGREE_LINEAR (default) or D3DDEGREE_QUADRATIC
	D3DRS_SCISSORTESTENABLE			= 174,
	D3DRS_SLOPESCALEDEPTHBIAS		= 175,
	D3DRS_ANTIALIASEDLINEENABLE		= 176,
	D3DRS_MINTESSELLATIONLEVEL		= 178,
	D3DRS_MAXTESSELLATIONLEVEL		= 179,
	D3DRS_ADAPTIVETESS_X			= 180,
	D3DRS_ADAPTIVETESS_Y			= 181,
	D3DRS_ADAPTIVETESS_Z			= 182,
	D3DRS_ADAPTIVETESS_W			= 183,
	D3DRS_ENABLEADAPTIVETESSELLATION= 184,
	D3DRS_TWOSIDEDSTENCILMODE		= 185,	// SignedInt4B enable/disable 2 sided stenciling
	D3DRS_CCW_STENCILFAIL			= 186,	// D3DSTENCILOP to do if ccw stencil test fails
	D3DRS_CCW_STENCILZFAIL			= 187,	// D3DSTENCILOP to do if ccw stencil test passes and Z test fails
	D3DRS_CCW_STENCILPASS			= 188,	// D3DSTENCILOP to do if both ccw stencil and Z tests pass
	D3DRS_CCW_STENCILFUNC			= 189,	// D3DCMPFUNC fn.  ccw Stencil Test passes if ((ref & mask) stencilfn (stencil & mask)) is true
	D3DRS_COLORWRITEENABLE1			= 190,	// Additional ColorWriteEnables for the devices that support D3DPMISCCAPS_INDEPENDENTWRITEMASKS
	D3DRS_COLORWRITEENABLE2			= 191,	// Additional ColorWriteEnables for the devices that support D3DPMISCCAPS_INDEPENDENTWRITEMASKS
	D3DRS_COLORWRITEENABLE3			= 192,	// Additional ColorWriteEnables for the devices that support D3DPMISCCAPS_INDEPENDENTWRITEMASKS
	D3DRS_BLENDFACTOR				= 193,	// D3DCOLOR used for a constant blend factor during alpha blending for devices that support D3DPBLENDCAPS_BLENDFACTOR
	D3DRS_SRGBWRITEENABLE			= 194,	// Enable rendertarget writes to be DE-linearized to SRGB (for formats that expose D3DUSAGE_QUERY_SRGBWRITE)
	D3DRS_DEPTHBIAS					= 195,
	D3DRS_WRAP8						= 198,	// Additional wrap states for vs_3_0+ attributes with D3DDECLUSAGE_TEXCOORD
	D3DRS_WRAP9						= 199,
	D3DRS_WRAP10					= 200,
	D3DRS_WRAP11					= 201,
	D3DRS_WRAP12					= 202,
	D3DRS_WRAP13					= 203,
	D3DRS_WRAP14					= 204,
	D3DRS_WRAP15					= 205,
	D3DRS_SEPARATEALPHABLENDENABLE	= 206,	// TRUE to enable a separate blending function for the alpha channel
	D3DRS_SRCBLENDALPHA				= 207,	// SRC blend factor for the alpha channel when D3DRS_SEPARATEDESTALPHAENABLE is TRUE
	D3DRS_DESTBLENDALPHA			= 208,	// DST blend factor for the alpha channel when D3DRS_SEPARATEDESTALPHAENABLE is TRUE
	D3DRS_BLENDOPALPHA				= 209	// Blending operation for the alpha channel when D3DRS_SEPARATEDESTALPHAENABLE is TRUE
};

// Maximum number of simultaneous render targets D3D supports
#define D3D_MAX_SIMULTANEOUS_RENDERTARGETS 4

// Values for material source
enum D3DMATERIALCOLORSOURCE : UnsignedInt4B {
	D3DMCS_MATERIAL,	// Color from material is used
	D3DMCS_COLOR1,		// Diffuse vertex color is used
	D3DMCS_COLOR2		// Specular vertex color is used
};

// Bias to apply to the texture coordinate set to apply a wrap to.
UnsignedInt4B const D3DRENDERSTATE_WRAPBIAS = 128;

namespace D3DWRAP {
	// Flags to construct the WRAP render states
	UnsignedInt4B const D3DWRAP_U	= 0x00000001;
	UnsignedInt4B const D3DWRAP_V	= 0x00000002;
	UnsignedInt4B const D3DWRAP_W	= 0x00000004;
	// Flags to construct the WRAP render states for 1D thru 4D texture coordinates
	UnsignedInt4B const COORD_0		= 0x00000001; // same as D3DWRAP_U
	UnsignedInt4B const COORD_1		= 0x00000002; // same as D3DWRAP_V
	UnsignedInt4B const COORD_2		= 0x00000004; // same as D3DWRAP_W
	UnsignedInt4B const COORD_3		= 0x00000008;
}

// Flags to construct D3DRS_COLORWRITEENABLE
namespace D3DCOLORWRITEENABLE {
	UnsignedInt4B const RED		= 1 << 0;
	UnsignedInt4B const GREEN	= 1 << 1;
	UnsignedInt4B const BLUE	= 1 << 2;
	UnsignedInt4B const ALPHA	= 1 << 3;
}

// State enumerants for per-stage processing of fixed function pixel processing
// Two of these affect fixed function vertex processing as well: TEXTURETRANSFORMFLAGS and TEXCOORDINDEX.
enum D3DTEXTURESTAGESTATETYPE : UnsignedInt4B {
	D3DTSS_COLOROP					=  1,	// D3DTEXTUREOP - per-stage blending controls for color channels
	D3DTSS_COLORARG1				=  2,	// D3DTA_* (texture arg)
	D3DTSS_COLORARG2				=  3,	// D3DTA_* (texture arg)
	D3DTSS_ALPHAOP					=  4,	// D3DTEXTUREOP - per-stage blending controls for alpha channel
	D3DTSS_ALPHAARG1				=  5,	// D3DTA_* (texture arg)
	D3DTSS_ALPHAARG2				=  6,	// D3DTA_* (texture arg)
	D3DTSS_BUMPENVMAT00				=  7,	// float (bump mapping matrix)
	D3DTSS_BUMPENVMAT01				=  8,	// float (bump mapping matrix)
	D3DTSS_BUMPENVMAT10				=  9,	// float (bump mapping matrix)
	D3DTSS_BUMPENVMAT11				= 10,	// float (bump mapping matrix)
	D3DTSS_TEXCOORDINDEX			= 11,	// identifies which set of texture coordinates index this texture
	D3DTSS_BUMPENVLSCALE			= 22,	// float scale for bump map luminance
	D3DTSS_BUMPENVLOFFSET			= 23,	// float offset for bump map luminance
	D3DTSS_TEXTURETRANSFORMFLAGS	= 24,	// D3DTEXTURETRANSFORMFLAGS controls texture transform
	D3DTSS_COLORARG0				= 26,	// D3DTA_* third arg for triadic ops
	D3DTSS_ALPHAARG0				= 27,	// D3DTA_* third arg for triadic ops
	D3DTSS_RESULTARG				= 28,	// D3DTA_* arg for result (CURRENT or TEMP)
	D3DTSS_CONSTANT					= 32	// Per-stage constant D3DTA_CONSTANT
};

// State enumerants for per-sampler texture processing.
enum D3DSAMPLERSTATETYPE : UnsignedInt4B {
	D3DSAMP_ADDRESSU				= 1,	// D3DTEXTUREADDRESS for U coordinate
	D3DSAMP_ADDRESSV				= 2,	// D3DTEXTUREADDRESS for V coordinate
	D3DSAMP_ADDRESSW				= 3,	// D3DTEXTUREADDRESS for W coordinate
	D3DSAMP_BORDERCOLOR				= 4,	// D3DCOLOR
	D3DSAMP_MAGFILTER				= 5,	// D3DTEXTUREFILTER filter to use for magnification
	D3DSAMP_MINFILTER				= 6,	// D3DTEXTUREFILTER filter to use for minification
	D3DSAMP_MIPFILTER				= 7,	// D3DTEXTUREFILTER filter to use between mipmaps during minification
	D3DSAMP_MIPMAPLODBIAS			= 8,	// float Mipmap LOD bias
	D3DSAMP_MAXMIPLEVEL				= 9,	// UnsignedInt4B 0..(n-1) LOD index of largest map to use (0 == largest)
	D3DSAMP_MAXANISOTROPY			= 10,	// UnsignedInt4B maximum anisotropy
	D3DSAMP_SRGBTEXTURE				= 11,	// Default = 0 (which means Gamma 1.0, no correction required.) else correct for Gamma = 2.2
	D3DSAMP_ELEMENTINDEX			= 12,	// When multi-element texture is assigned to sampler, this indicates which element index to use.  Default = 0.
	D3DSAMP_DMAPOFFSET				= 13	// Offset in vertices in the pre-sampled displacement map. Only valid for D3DDMAPSAMPLER sampler
};

// Special sampler which is used in the tesselator
#define D3DDMAPSAMPLER 256

// Samplers used in vertex shaders
#define D3DVERTEXTEXTURESAMPLER0 (D3DDMAPSAMPLER + 1)
#define D3DVERTEXTEXTURESAMPLER1 (D3DDMAPSAMPLER + 2)
#define D3DVERTEXTEXTURESAMPLER2 (D3DDMAPSAMPLER + 3)
#define D3DVERTEXTEXTURESAMPLER3 (D3DDMAPSAMPLER + 4)

// Values, used with D3DTSS_TEXCOORDINDEX, to specify that the vertex data(position
// and normal in the camera space) should be taken as texture coordinates
// Low 16 bits are used to specify texture coordinate index, to take the WRAP mode from
//
#define D3DTSS_TCI_PASSTHRU						0x00000000
#define D3DTSS_TCI_CAMERASPACENORMAL			0x00010000
#define D3DTSS_TCI_CAMERASPACEPOSITION			0x00020000
#define D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR	0x00030000
#define D3DTSS_TCI_SPHEREMAP					0x00040000

// Enumerations for COLOROP and ALPHAOP texture blending operations set in texture processing stage controls in D3DTSS.
enum D3DTEXTUREOP : UnsignedInt4B {
	// Control
	D3DTOP_DISABLE					= 1,	// disables stage
	D3DTOP_SELECTARG1				= 2,	// the default
	D3DTOP_SELECTARG2				= 3,

	// Modulate
	D3DTOP_MODULATE					= 4,	// multiply args together
	D3DTOP_MODULATE2X				= 5,	// multiply and  1 bit
	D3DTOP_MODULATE4X				= 6,	// multiply and  2 bits

	// Add
	D3DTOP_ADD						=  7,	// add arguments together
	D3DTOP_ADDSIGNED				=  8,	// add with -0.5 bias
	D3DTOP_ADDSIGNED2X				=  9,	// as above but left  1 bit
	D3DTOP_SUBTRACT					= 10,	// Arg1 - Arg2, with no saturation
	D3DTOP_ADDSMOOTH				= 11,	// add 2 args, subtract product Arg1 + Arg2 - Arg1 * Arg2 = Arg1 + (1 - Arg1) * Arg2

	// Linear alpha blend: Arg1*(Alpha) + Arg2*(1-Alpha)
	D3DTOP_BLENDDIFFUSEALPHA		= 12,	// iterated alpha
	D3DTOP_BLENDTEXTUREALPHA		= 13,	// texture alpha
	D3DTOP_BLENDFACTORALPHA			= 14,	// alpha from D3DRS_TEXTUREFACTOR

	// Linear alpha blend with pre-multiplied arg1 input: Arg1 + Arg2*(1-Alpha)
	D3DTOP_BLENDTEXTUREALPHAPM		= 15,	// texture alpha
	D3DTOP_BLENDCURRENTALPHA		= 16,	// by alpha of current color

	// Specular mapping
	D3DTOP_PREMODULATE				= 17,	// modulate with next texture before use
	D3DTOP_MODULATEALPHA_ADDCOLOR	= 18,	// Arg1.RGB + Arg1.A*Arg2.RGB COLOROP only
	D3DTOP_MODULATECOLOR_ADDALPHA	= 19,	// Arg1.RGB*Arg2.RGB + Arg1.A COLOROP only
	D3DTOP_MODULATEINVALPHA_ADDCOLOR= 20,	// (1-Arg1.A)*Arg2.RGB + Arg1.RGB COLOROP only
	D3DTOP_MODULATEINVCOLOR_ADDALPHA= 21,	// (1-Arg1.RGB)*Arg2.RGB + Arg1.A COLOROP only

	// Bump mapping
	D3DTOP_BUMPENVMAP				= 22,	// per pixel env map perturbation
	D3DTOP_BUMPENVMAPLUMINANCE		= 23,	// with luminance channel

	// This can do either diffuse or specular bump mapping with correct input. Performs the function (Arg1.R*Arg2.R +
	//	Arg1.G*Arg2.G + Arg1.B*Arg2.B) where each component has been scaled and offset to make it signed. The result is
	//	replicated into all four (including alpha) channels.  This is a valid COLOROP only.
	D3DTOP_DOTPRODUCT3				= 24,

	// Triadic ops
	D3DTOP_MULTIPLYADD				= 25,	// Arg0 + Arg1*Arg2
	D3DTOP_LERP						= 26	// (Arg0)*Arg1 + (1-Arg0)*Arg2
};

// Values for COLORARG0,1,2, ALPHAARG0,1,2, and RESULTARG texture blending operations set in texture processing stage controls
//	in D3DRENDERSTATE.
namespace D3DTA {
	UnsignedInt4B const SELECTMASK		= 0x0000000f; // mask for arg selector
	UnsignedInt4B const DIFFUSE			= 0x00000000; // select diffuse color (read only)
	UnsignedInt4B const CURRENT			= 0x00000001; // select stage destination register (read/write)
	UnsignedInt4B const TEXTURE			= 0x00000002; // select texture color (read only)
	UnsignedInt4B const TFACTOR			= 0x00000003; // select D3DRS_TEXTUREFACTOR (read only)
	UnsignedInt4B const SPECULAR		= 0x00000004; // select specular color (read only)
	UnsignedInt4B const TEMP			= 0x00000005; // select temporary register color (read/write)
	UnsignedInt4B const CONSTANT		= 0x00000006; // select texture stage constant
	UnsignedInt4B const COMPLEMENT		= 0x00000010; // take 1.0 - x (read modifier)
	UnsignedInt4B const ALPHAREPLICATE	= 0x00000020; // replicate alpha to color components (read modifier)
}

// Values for D3DSAMP_***FILTER texture stage states
enum D3DTEXTUREFILTERTYPE : UnsignedInt4B {
	D3DTEXF_NONE					= 0,	// filtering disabled (valid for mip filter only)
	D3DTEXF_POINT					= 1,	// nearest
	D3DTEXF_LINEAR					= 2,	// linear interpolation
	D3DTEXF_ANISOTROPIC				= 3,	// anisotropic
	D3DTEXF_PYRAMIDALQUAD			= 6,	// 4-sample tent
	D3DTEXF_GAUSSIANQUAD			= 7		// 4-sample gaussian
};

/* Bits for Flags in ProcessVertices call */

UnsignedInt4B const D3DPV_DONOTCOPYDATA = 1 << 0;

// Flexible vertex format bits
namespace D3DFVF {
	UnsignedInt4B const RESERVED0			= 0x001;
	UnsignedInt4B const POSITION_MASK		= 0x400E;
	UnsignedInt4B const XYZ					= 0x002;
	UnsignedInt4B const XYZRHW				= 0x004;
	UnsignedInt4B const XYZB1				= 0x006;
	UnsignedInt4B const XYZB2				= 0x008;
	UnsignedInt4B const XYZB3				= 0x00a;
	UnsignedInt4B const XYZB4				= 0x00c;
	UnsignedInt4B const XYZB5				= 0x00e;
	UnsignedInt4B const XYZW				= 0x4002;

	UnsignedInt4B const NORMAL				= 0x010;
	UnsignedInt4B const PSIZE				= 0x020;
	UnsignedInt4B const DIFFUSE				= 0x040;
	UnsignedInt4B const SPECULAR			= 0x080;

	UnsignedInt4B const TEXCOUNT_MASK		= 0xf00;
	UnsignedInt4B const TEXCOUNT_SHIFT		= 8;
	UnsignedInt4B const TEX0				= 0x000;
	UnsignedInt4B const TEX1				= 0x100;
	UnsignedInt4B const TEX2				= 0x200;
	UnsignedInt4B const TEX3				= 0x300;
	UnsignedInt4B const TEX4				= 0x400;
	UnsignedInt4B const TEX5				= 0x500;
	UnsignedInt4B const TEX6				= 0x600;
	UnsignedInt4B const TEX7				= 0x700;
	UnsignedInt4B const TEX8				= 0x800;

	UnsignedInt4B const LASTBETA_UBYTE4		= 0x1000;
	UnsignedInt4B const LASTBETA_D3DCOLOR	= 0x8000;

	UnsignedInt4B const RESERVED2			= 0x6000; // 2 reserved bits
}

//---------------------------------------------------------------------
// Vertex Shaders
//

// Vertex shader declaration

// Vertex element semantics
enum D3DDECLUSAGE {
	D3DDECLUSAGE_POSITION,
	D3DDECLUSAGE_BLENDWEIGHT,
	D3DDECLUSAGE_BLENDINDICES,
	D3DDECLUSAGE_NORMAL,
	D3DDECLUSAGE_PSIZE,
	D3DDECLUSAGE_TEXCOORD,
	D3DDECLUSAGE_TANGENT,
	D3DDECLUSAGE_BINORMAL,
	D3DDECLUSAGE_TESSFACTOR,
	D3DDECLUSAGE_POSITIONT,
	D3DDECLUSAGE_COLOR,
	D3DDECLUSAGE_FOG,
	D3DDECLUSAGE_DEPTH,
	D3DDECLUSAGE_SAMPLE
};

#define MAXD3DDECLUSAGE			D3DDECLUSAGE_SAMPLE
#define MAXD3DDECLUSAGEINDEX	15
#define MAXD3DDECLLENGTH		64 // does not include "end" marker vertex element

enum D3DDECLMETHOD {
	D3DDECLMETHOD_DEFAULT,
	D3DDECLMETHOD_PARTIALU,
	D3DDECLMETHOD_PARTIALV,
	D3DDECLMETHOD_CROSSUV,			// Normal
	D3DDECLMETHOD_UV,
	D3DDECLMETHOD_LOOKUP,			// Lookup a displacement map
	D3DDECLMETHOD_LOOKUPPRESAMPLED	// Lookup a pre-sampled displacement map
};

#define MAXD3DDECLMETHOD D3DDECLMETHOD_LOOKUPPRESAMPLED

// Declarations for _Type fields
//
enum D3DDECLTYPE {
	D3DDECLTYPE_FLOAT1,		// 1D float expanded to (value, 0., 0., 1.)
	D3DDECLTYPE_FLOAT2,		// 2D float expanded to (value, value, 0., 1.)
	D3DDECLTYPE_FLOAT3,		// 3D float expanded to (value, value, value, 1.)
	D3DDECLTYPE_FLOAT4,		// 4D float
	D3DDECLTYPE_D3DCOLOR,	// 4D packed unsigned bytes mapped to 0. to 1. range; input is in D3DCOLOR format (ARGB) expanded to (R, G, B, A)
	D3DDECLTYPE_UBYTE4,		// 4D unsigned byte
	D3DDECLTYPE_SHORT2,		// 2D signed short expanded to (value, value, 0., 1.)
	D3DDECLTYPE_SHORT4,		// 4D signed short
	// The following types are valid only with vertex shaders >= 2.0
	D3DDECLTYPE_UBYTE4N,	// Each of 4 bytes is normalized by dividing to 255.0
	D3DDECLTYPE_SHORT2N,	// 2D signed short normalized (v[0]/32767.0,v[1]/32767.0,0,1)
	D3DDECLTYPE_SHORT4N,	// 4D signed short normalized (v[0]/32767.0,v[1]/32767.0,v[2]/32767.0,v[3]/32767.0)
	D3DDECLTYPE_USHORT2N,	// 2D unsigned short normalized (v[0]/65535.0,v[1]/65535.0,0,1)
	D3DDECLTYPE_USHORT4N,	// 4D unsigned short normalized (v[0]/65535.0,v[1]/65535.0,v[2]/65535.0,v[3]/65535.0)
	D3DDECLTYPE_UDEC3,		// 3D unsigned 10 10 10 format expanded to (value, value, value, 1)
	D3DDECLTYPE_DEC3N,		// 3D signed 10 10 10 format normalized and expanded to (v[0]/511.0, v[1]/511.0, v[2]/511.0, 1)
	D3DDECLTYPE_FLOAT16_2,	// Two 16-bit floating point values, expanded to (value, value, 0, 1)
	D3DDECLTYPE_FLOAT16_4,	// Four 16-bit floating point values
	D3DDECLTYPE_UNUSED		// When the type field in a decl is unused.
};

#define MAXD3DDECLTYPE D3DDECLTYPE_UNUSED

struct D3DVERTEXELEMENT9 {
	UnsignedInt2B Stream;		// Stream index
	UnsignedInt2B Offset;		// Offset in the stream in bytes
	UnsignedInt1B Type;			// Data type
	UnsignedInt1B Method;		// Processing method
	UnsignedInt1B Usage;		// Semantics
	UnsignedInt1B UsageIndex;	// Semantic index
};

// This is used to initialize the last vertex element in a vertex declaration array
#define D3DDECL_END() {0xFF,0,D3DDECLTYPE_UNUSED,0,0,0}

// Maximum supported number of texture coordinate sets
#define D3DDP_MAXTEXCOORD 8

// Values for IDirect3DDevice9::SetStreamSourceFreq's Setting parameter
#define D3DSTREAMSOURCE_INDEXEDDATA  (1<<30)
#define D3DSTREAMSOURCE_INSTANCEDATA (2<<30)


// The internal format of Pixel Shader (PS) & Vertex Shader (VS) Instruction Tokens is defined in the Direct3D Device Driver Kit

// Instruction Token Bit Definitions
#define D3DSI_OPCODE_MASK			0x0000FFFF

#define D3DSI_INSTLENGTH_MASK		0x0F000000
#define D3DSI_INSTLENGTH_SHIFT		24

enum D3DSHADER_INSTRUCTION_OPCODE_TYPE : UnsignedInt4B {
	D3DSIO_NOP= 0,
	D3DSIO_MOV,
	D3DSIO_ADD,
	D3DSIO_SUB,
	D3DSIO_MAD,
	D3DSIO_MUL,
	D3DSIO_RCP,
	D3DSIO_RSQ,
	D3DSIO_DP3,
	D3DSIO_DP4,
	D3DSIO_MIN,
	D3DSIO_MAX,
	D3DSIO_SLT,
	D3DSIO_SGE,
	D3DSIO_EXP,
	D3DSIO_LOG,
	D3DSIO_LIT,
	D3DSIO_DST,
	D3DSIO_LRP,
	D3DSIO_FRC,
	D3DSIO_M4x4,
	D3DSIO_M4x3,
	D3DSIO_M3x4,
	D3DSIO_M3x3,
	D3DSIO_M3x2,
	D3DSIO_CALL,
	D3DSIO_CALLNZ,
	D3DSIO_LOOP,
	D3DSIO_RET,
	D3DSIO_ENDLOOP,
	D3DSIO_LABEL,
	D3DSIO_DCL,
	D3DSIO_POW,
	D3DSIO_CRS,
	D3DSIO_SGN,
	D3DSIO_ABS,
	D3DSIO_NRM,
	D3DSIO_SINCOS,
	D3DSIO_REP,
	D3DSIO_ENDREP,
	D3DSIO_IF,
	D3DSIO_IFC,
	D3DSIO_ELSE,
	D3DSIO_ENDIF,
	D3DSIO_BREAK,
	D3DSIO_BREAKC,
	D3DSIO_MOVA,
	D3DSIO_DEFB,
	D3DSIO_DEFI,

	D3DSIO_TEXCOORD	= 64,
	D3DSIO_TEXKILL,
	D3DSIO_TEX,
	D3DSIO_TEXBEM,
	D3DSIO_TEXBEML,
	D3DSIO_TEXREG2AR,
	D3DSIO_TEXREG2GB,
	D3DSIO_TEXM3x2PAD,
	D3DSIO_TEXM3x2TEX,
	D3DSIO_TEXM3x3PAD,
	D3DSIO_TEXM3x3TEX,
	D3DSIO_RESERVED0,
	D3DSIO_TEXM3x3SPEC,
	D3DSIO_TEXM3x3VSPEC,
	D3DSIO_EXPP,
	D3DSIO_LOGP,
	D3DSIO_CND,
	D3DSIO_DEF,
	D3DSIO_TEXREG2RGB,
	D3DSIO_TEXDP3TEX,
	D3DSIO_TEXM3x2DEPTH,
	D3DSIO_TEXDP3,
	D3DSIO_TEXM3x3,
	D3DSIO_TEXDEPTH,
	D3DSIO_CMP,
	D3DSIO_BEM,
	D3DSIO_DP2ADD,
	D3DSIO_DSX,
	D3DSIO_DSY,
	D3DSIO_TEXLDD,
	D3DSIO_SETP,
	D3DSIO_TEXLDL,
	D3DSIO_BREAKP,

	D3DSIO_PHASE	= 0xFFFD,
	D3DSIO_COMMENT	= 0xFFFE,
	D3DSIO_END		= 0xFFFF
};

// Use these constants with D3DSIO_SINCOS macro as SRC2, SRC3
#define D3DSINCOSCONST1 -1.5500992e-006f, -2.1701389e-005f,  0.0026041667f, 0.00026041668f
#define D3DSINCOSCONST2 -0.020833334f, -0.12500000f, 1.0f, 0.50000000f

// Co-Issue Instruction Modifier - if set then this instruction is to be issued in parallel with the previous instruction(s) for
//	which this bit is not set.
#define D3DSI_COISSUE 0x40000000

// Opcode specific controls

#define D3DSP_OPCODESPECIFICCONTROL_MASK  0x00ff0000
#define D3DSP_OPCODESPECIFICCONTROL_SHIFT 16

// ps_2_0 texld controls
#define D3DSI_TEXLD_PROJECT	(0x01 << D3DSP_OPCODESPECIFICCONTROL_SHIFT)
#define D3DSI_TEXLD_BIAS	(0x02 << D3DSP_OPCODESPECIFICCONTROL_SHIFT)

// Comparison for dynamic conditional instruction opcodes (i.e. if, breakc)
enum D3DSHADER_COMPARISON {
							// < = >
	D3DSPC_RESERVED0= 0,	// 0 0 0
	D3DSPC_GT		= 1,	// 0 0 1
	D3DSPC_EQ		= 2,	// 0 1 0
	D3DSPC_GE		= 3,	// 0 1 1
	D3DSPC_LT		= 4,	// 1 0 0
	D3DSPC_NE		= 5,	// 1 0 1
	D3DSPC_LE		= 6,	// 1 1 0
	D3DSPC_RESERVED1= 7		// 1 1 1
};

// Comparison is part of instruction opcode token:
#define D3DSHADER_COMPARISON_SHIFT	D3DSP_OPCODESPECIFICCONTROL_SHIFT
#define D3DSHADER_COMPARISON_MASK	(0x7<<D3DSHADER_COMPARISON_SHIFT)

// Predication flags on instruction token
#define D3DSHADER_INSTRUCTION_PREDICATED (0x1 << 28)

// DCL Info Token Controls

// For dcl info tokens requiring a semantic (usage + index)
#define D3DSP_DCL_USAGE_SHIFT 0
#define D3DSP_DCL_USAGE_MASK  0x0000000f

#define D3DSP_DCL_USAGEINDEX_SHIFT 16
#define D3DSP_DCL_USAGEINDEX_MASK  0x000f0000

// DCL pixel shader sampler info token.
#define D3DSP_TEXTURETYPE_SHIFT 27
#define D3DSP_TEXTURETYPE_MASK  0x78000000

enum D3DSAMPLER_TEXTURE_TYPE : UnsignedInt4B {
	D3DSTT_UNKNOWN	= 0<<D3DSP_TEXTURETYPE_SHIFT,	// uninitialized value
	D3DSTT_2D		= 2<<D3DSP_TEXTURETYPE_SHIFT,	// dcl_2d s# (for declaring a 2-D texture)
	D3DSTT_CUBE		= 3<<D3DSP_TEXTURETYPE_SHIFT,	// dcl_cube s# (for declaring a cube texture)
	D3DSTT_VOLUME	= 4<<D3DSP_TEXTURETYPE_SHIFT,	// dcl_volume s# (for declaring a volume texture)
};

// Parameter Token Bit Definitions
#define D3DSP_REGNUM_MASK		0x000007FF

// destination parameter write mask
#define D3DSP_WRITEMASK_0	0x00010000  // Component 0 (X;Red)
#define D3DSP_WRITEMASK_1	0x00020000  // Component 1 (Y;Green)
#define D3DSP_WRITEMASK_2	0x00040000  // Component 2 (Z;Blue)
#define D3DSP_WRITEMASK_3	0x00080000  // Component 3 (W;Alpha)
#define D3DSP_WRITEMASK_ALL	0x000F0000  // All Components

// destination parameter modifiers
#define D3DSP_DSTMOD_SHIFT	20
#define D3DSP_DSTMOD_MASK	0x00F00000

// Bit masks for destination parameter modifiers
#define D3DSPDM_NONE				(0<<D3DSP_DSTMOD_SHIFT)	// nop
#define D3DSPDM_SATURATE			(1<<D3DSP_DSTMOD_SHIFT)	// clamp to 0. to 1. range
#define D3DSPDM_PARTIALPRECISION	(2<<D3DSP_DSTMOD_SHIFT)	// Partial precision hint
#define D3DSPDM_MSAMPCENTROID		(4<<D3DSP_DSTMOD_SHIFT)	// Relevant to multisampling only: When the pixel center is not
															//	covered, sample attribute or compute gradients/LOD using
															//	multisample "centroid" location. "Centroid" is some location
															//	within the covered region of the pixel.

// destination parameter
#define D3DSP_DSTSHIFT_SHIFT	24
#define D3DSP_DSTSHIFT_MASK		0x0F000000

// destination/source parameter register type
#define D3DSP_REGTYPE_SHIFT		28
#define D3DSP_REGTYPE_SHIFT2	8
#define D3DSP_REGTYPE_MASK		0x70000000
#define D3DSP_REGTYPE_MASK2		0x00001800

enum D3DSHADER_PARAM_REGISTER_TYPE : UnsignedInt4B {
	D3DSPR_TEMP			=  0,	// Temporary Register File
	D3DSPR_INPUT		=  1,	// Input Register File
	D3DSPR_CONST		=  2,	// Constant Register File
	D3DSPR_ADDR			=  3,	// Address Register (VS)
	D3DSPR_TEXTURE		=  3,	// Texture Register File (PS)
	D3DSPR_RASTOUT		=  4,	// Rasterizer Register File
	D3DSPR_ATTROUT		=  5,	// Attribute Output Register File
	D3DSPR_TEXCRDOUT	=  6,	// Texture Coordinate Output Register File
	D3DSPR_OUTPUT		=  6,	// Output register file for VS3.0+
	D3DSPR_CONSTINT		=  7,	// Constant Integer Vector Register File
	D3DSPR_COLOROUT		=  8,	// Color Output Register File
	D3DSPR_DEPTHOUT		=  9,	// Depth Output Register File
	D3DSPR_SAMPLER		= 10,	// Sampler State Register File
	D3DSPR_CONST2		= 11,	// Constant Register File  2048 - 4095
	D3DSPR_CONST3		= 12,	// Constant Register File  4096 - 6143
	D3DSPR_CONST4		= 13,	// Constant Register File  6144 - 8191
	D3DSPR_CONSTBOOL	= 14,	// Constant bool register file
	D3DSPR_LOOP			= 15,	// Loop counter register file
	D3DSPR_TEMPFLOAT16	= 16,	// 16-bit float temp register file
	D3DSPR_MISCTYPE		= 17,	// Miscellaneous (single) registers.
	D3DSPR_LABEL		= 18,	// Label
	D3DSPR_PREDICATE	= 19,	// Predicate register
};

// The miscellaneous register file (D3DSPR_MISCTYPES)
// contains register types for which there is only ever one
// register (i.e. the register # is not needed).
// Rather than use up additional register types for such
// registers, they are defined
// as particular offsets into the misc. register file:
enum D3DSHADER_MISCTYPE_OFFSETS {
	D3DSMO_POSITION, // Input position x,y,z,rhw (PS)
	D3DSMO_FACE // Floating point primitive area (PS)
};

// Register offsets in the Rasterizer Register File
enum D3DVS_RASTOUT_OFFSETS : UnsignedInt4B {
	D3DSRO_POSITION ,
	D3DSRO_FOG,
	D3DSRO_POINT_SIZE
};

// Source operand addressing modes

#define D3DVS_ADDRESSMODE_SHIFT		13
#define D3DVS_ADDRESSMODE_MASK		(1 << D3DVS_ADDRESSMODE_SHIFT)

enum D3DVS_ADDRESSMODE_TYPE {
	D3DVS_ADDRMODE_ABSOLUTE			= (0 << D3DVS_ADDRESSMODE_SHIFT),
	D3DVS_ADDRMODE_RELATIVE			= (1 << D3DVS_ADDRESSMODE_SHIFT),
	D3DVS_ADDRMODE_FORCE_DWORD		= 0x7fffffff, // force 32-bit size enum
};

#define D3DSHADER_ADDRESSMODE_SHIFT	13
#define D3DSHADER_ADDRESSMODE_MASK	(1 << D3DSHADER_ADDRESSMODE_SHIFT)

enum D3DSHADER_ADDRESSMODE_TYPE {
	D3DSHADER_ADDRMODE_ABSOLUTE		= (0 << D3DSHADER_ADDRESSMODE_SHIFT),
	D3DSHADER_ADDRMODE_RELATIVE		= (1 << D3DSHADER_ADDRESSMODE_SHIFT),
	D3DSHADER_ADDRMODE_FORCE_DWORD	= 0x7fffffff, // force 32-bit size enum
};

// Source operand swizzle definitions
#define D3DVS_SWIZZLE_SHIFT			16
#define D3DVS_SWIZZLE_MASK			0x00FF0000

// The following bits define where to take component X from:
#define D3DVS_X_X (0 << D3DVS_SWIZZLE_SHIFT)
#define D3DVS_X_Y (1 << D3DVS_SWIZZLE_SHIFT)
#define D3DVS_X_Z (2 << D3DVS_SWIZZLE_SHIFT)
#define D3DVS_X_W (3 << D3DVS_SWIZZLE_SHIFT)

// The following bits define where to take component Y from:
#define D3DVS_Y_X (0 << (D3DVS_SWIZZLE_SHIFT + 2))
#define D3DVS_Y_Y (1 << (D3DVS_SWIZZLE_SHIFT + 2))
#define D3DVS_Y_Z (2 << (D3DVS_SWIZZLE_SHIFT + 2))
#define D3DVS_Y_W (3 << (D3DVS_SWIZZLE_SHIFT + 2))

// The following bits define where to take component Z from:
#define D3DVS_Z_X (0 << (D3DVS_SWIZZLE_SHIFT + 4))
#define D3DVS_Z_Y (1 << (D3DVS_SWIZZLE_SHIFT + 4))
#define D3DVS_Z_Z (2 << (D3DVS_SWIZZLE_SHIFT + 4))
#define D3DVS_Z_W (3 << (D3DVS_SWIZZLE_SHIFT + 4))

// The following bits define where to take component W from:
#define D3DVS_W_X (0 << (D3DVS_SWIZZLE_SHIFT + 6))
#define D3DVS_W_Y (1 << (D3DVS_SWIZZLE_SHIFT + 6))
#define D3DVS_W_Z (2 << (D3DVS_SWIZZLE_SHIFT + 6))
#define D3DVS_W_W (3 << (D3DVS_SWIZZLE_SHIFT + 6))

// Value when there is no swizzle (X is taken from X, Y is taken from Y, Z is taken from Z, W is taken from W
#define D3DVS_NOSWIZZLE (D3DVS_X_X | D3DVS_Y_Y | D3DVS_Z_Z | D3DVS_W_W)

// source parameter swizzle
#define D3DSP_SWIZZLE_SHIFT	16
#define D3DSP_SWIZZLE_MASK	0x00FF0000

#define D3DSP_NOSWIZZLE \
	( (0 << (D3DSP_SWIZZLE_SHIFT + 0)) | \
	  (1 << (D3DSP_SWIZZLE_SHIFT + 2)) | \
	  (2 << (D3DSP_SWIZZLE_SHIFT + 4)) | \
	  (3 << (D3DSP_SWIZZLE_SHIFT + 6)) )

// pixel-shader swizzle ops
#define D3DSP_REPLICATERED \
	( (0 << (D3DSP_SWIZZLE_SHIFT + 0)) | \
	  (0 << (D3DSP_SWIZZLE_SHIFT + 2)) | \
	  (0 << (D3DSP_SWIZZLE_SHIFT + 4)) | \
	  (0 << (D3DSP_SWIZZLE_SHIFT + 6)) )

#define D3DSP_REPLICATEGREEN \
	( (1 << (D3DSP_SWIZZLE_SHIFT + 0)) | \
	  (1 << (D3DSP_SWIZZLE_SHIFT + 2)) | \
	  (1 << (D3DSP_SWIZZLE_SHIFT + 4)) | \
	  (1 << (D3DSP_SWIZZLE_SHIFT + 6)) )

#define D3DSP_REPLICATEBLUE \
	( (2 << (D3DSP_SWIZZLE_SHIFT + 0)) | \
	  (2 << (D3DSP_SWIZZLE_SHIFT + 2)) | \
	  (2 << (D3DSP_SWIZZLE_SHIFT + 4)) | \
	  (2 << (D3DSP_SWIZZLE_SHIFT + 6)) )

#define D3DSP_REPLICATEALPHA \
	( (3 << (D3DSP_SWIZZLE_SHIFT + 0)) | \
	  (3 << (D3DSP_SWIZZLE_SHIFT + 2)) | \
	  (3 << (D3DSP_SWIZZLE_SHIFT + 4)) | \
	  (3 << (D3DSP_SWIZZLE_SHIFT + 6)) )

// source parameter modifiers
#define D3DSP_SRCMOD_SHIFT			24
#define D3DSP_SRCMOD_MASK			0x0F000000

enum D3DSHADER_PARAM_SRCMOD_TYPE : UnsignedInt4B {
	D3DSPSM_NONE	=  0 << D3DSP_SRCMOD_SHIFT,	// nop
	D3DSPSM_NEG		=  1 << D3DSP_SRCMOD_SHIFT,	// negate
	D3DSPSM_BIAS	=  2 << D3DSP_SRCMOD_SHIFT,	// bias
	D3DSPSM_BIASNEG	=  3 << D3DSP_SRCMOD_SHIFT,	// bias and negate
	D3DSPSM_SIGN	=  4 << D3DSP_SRCMOD_SHIFT,	// sign
	D3DSPSM_SIGNNEG	=  5 << D3DSP_SRCMOD_SHIFT,	// sign and negate
	D3DSPSM_COMP	=  6 << D3DSP_SRCMOD_SHIFT,	// complement
	D3DSPSM_X2		=  7 << D3DSP_SRCMOD_SHIFT,	// *2
	D3DSPSM_X2NEG	=  8 << D3DSP_SRCMOD_SHIFT,	// *2 and negate
	D3DSPSM_DZ		=  9 << D3DSP_SRCMOD_SHIFT,	// divide through by z component
	D3DSPSM_DW		= 10 << D3DSP_SRCMOD_SHIFT,	// divide through by w component
	D3DSPSM_ABS		= 11 << D3DSP_SRCMOD_SHIFT,	// abs()
	D3DSPSM_ABSNEG	= 12 << D3DSP_SRCMOD_SHIFT,	// -abs()
	D3DSPSM_NOT		= 13 << D3DSP_SRCMOD_SHIFT,	// for predicate register: "!p0"
};

// pixel shader version token
#define D3DPS_VERSION(_Major,_Minor) (0xFFFF0000|((_Major)<<8)|(_Minor))

// vertex shader version token
#define D3DVS_VERSION(_Major,_Minor) (0xFFFE0000|((_Major)<<8)|(_Minor))

// extract major/minor from version cap
#define D3DSHADER_VERSION_MAJOR(_Version) (((_Version)>>8)&0xFF)
#define D3DSHADER_VERSION_MINOR(_Version) (((_Version)>>0)&0xFF)

// destination/source parameter register type
#define D3DSI_COMMENTSIZE_SHIFT		16
#define D3DSI_COMMENTSIZE_MASK		0x7FFF0000
#define D3DSHADER_COMMENT(_DWordSize) \
	((((_DWordSize)<<D3DSI_COMMENTSIZE_SHIFT)&D3DSI_COMMENTSIZE_MASK)|D3DSIO_COMMENT)

// pixel/vertex shader end token
#define D3DPS_END() 0x0000FFFF
#define D3DVS_END() 0x0000FFFF

// High order surfaces
enum D3DBASISTYPE : UnsignedInt4B {
	D3DBASIS_BEZIER,
	D3DBASIS_BSPLINE,
	D3DBASIS_CATMULL_ROM // In D3D8 this used to be D3DBASIS_INTERPOLATE
};

enum D3DDEGREETYPE : UnsignedInt4B {
	D3DDEGREE_LINEAR	= 1,
	D3DDEGREE_QUADRATIC	= 2,
	D3DDEGREE_CUBIC		= 3,
	D3DDEGREE_QUINTIC	= 5
};

enum D3DPATCHEDGESTYLE : UnsignedInt4B {
	D3DPATCHEDGE_DISCRETE	= 0,
	D3DPATCHEDGE_CONTINUOUS	= 1
};

enum D3DSTATEBLOCKTYPE : UnsignedInt4B {
	D3DSBT_ALL			= 1, // capture all state
	D3DSBT_PIXELSTATE	= 2, // capture pixel state
	D3DSBT_VERTEXSTATE	= 3	 // capture vertex state
};

// The D3DVERTEXBLENDFLAGS type is used with D3DRS_VERTEXBLEND state.
enum D3DVERTEXBLENDFLAGS : UnsignedInt4B {
	D3DVBF_DISABLE	= 0,	// Disable vertex blending
	D3DVBF_1WEIGHTS	= 1,	// 2 matrix blending
	D3DVBF_2WEIGHTS	= 2,	// 3 matrix blending
	D3DVBF_3WEIGHTS	= 3,	// 4 matrix blending
	D3DVBF_TWEENING	= 255,	// blending using D3DRS_TWEENFACTOR
	D3DVBF_0WEIGHTS	= 256	// one matrix is used with weight 1.0
};

enum D3DTEXTURETRANSFORMFLAGS : UnsignedInt4B {
	D3DTTFF_DISABLE		= 0,	// texture coordinates are passed directly
	D3DTTFF_COUNT1		= 1,	// rasterizer should expect 1-D texture coords
	D3DTTFF_COUNT2		= 2,	// rasterizer should expect 2-D texture coords
	D3DTTFF_COUNT3		= 3,	// rasterizer should expect 3-D texture coords
	D3DTTFF_COUNT4		= 4,	// rasterizer should expect 4-D texture coords
	D3DTTFF_PROJECTED	= 256	// texcoords to be divided by COUNTth element
};

// Macros to set texture coordinate format bits in the FVF id

#define D3DFVF_TEXTUREFORMAT2 0 // Two floating point values
#define D3DFVF_TEXTUREFORMAT1 3 // One floating point value
#define D3DFVF_TEXTUREFORMAT3 1 // Three floating point values
#define D3DFVF_TEXTUREFORMAT4 2 // Four floating point values

#define D3DFVF_TEXCOORDSIZE3(CoordIndex) (D3DFVF_TEXTUREFORMAT3 << (CoordIndex*2 + 16))
#define D3DFVF_TEXCOORDSIZE2(CoordIndex) (D3DFVF_TEXTUREFORMAT2)
#define D3DFVF_TEXCOORDSIZE4(CoordIndex) (D3DFVF_TEXTUREFORMAT4 << (CoordIndex*2 + 16))
#define D3DFVF_TEXCOORDSIZE1(CoordIndex) (D3DFVF_TEXTUREFORMAT1 << (CoordIndex*2 + 16))


// Direct3D9 Device types */
enum D3DDEVTYPE {
	D3DDEVTYPE_HAL			= 1,
	D3DDEVTYPE_REF			= 2,
	D3DDEVTYPE_SW			= 3,
	D3DDEVTYPE_NULLREF		= 4,
	D3DDEVTYPE_FORCE_DWORD	= 0x7FFFFFFF
};

// Multi-Sample buffer types
enum D3DMULTISAMPLE_TYPE : UnsignedInt4B {
	D3DMULTISAMPLE_NONE,
	D3DMULTISAMPLE_NONMASKABLE,
	D3DMULTISAMPLE_2_SAMPLES,
	D3DMULTISAMPLE_3_SAMPLES,
	D3DMULTISAMPLE_4_SAMPLES,
	D3DMULTISAMPLE_5_SAMPLES,
	D3DMULTISAMPLE_6_SAMPLES,
	D3DMULTISAMPLE_7_SAMPLES,
	D3DMULTISAMPLE_8_SAMPLES,
	D3DMULTISAMPLE_9_SAMPLES,
	D3DMULTISAMPLE_10_SAMPLES,
	D3DMULTISAMPLE_11_SAMPLES,
	D3DMULTISAMPLE_12_SAMPLES,
	D3DMULTISAMPLE_13_SAMPLES,
	D3DMULTISAMPLE_14_SAMPLES,
	D3DMULTISAMPLE_15_SAMPLES,
	D3DMULTISAMPLE_16_SAMPLES
};

// Formats
// Most of these names have the following convention:
//		A = Alpha
//		R = Red
//		G = Green
//		B = Blue
//		X = Unused Bits
//		P = Palette
//		L = Luminance
//		U = dU coordinate for BumpMap
//		V = dV coordinate for BumpMap
//		S = Stencil
//		D = Depth (e.g. Z or W buffer)
//		C = Computed from other channels (typically on certain read operations)
//
//		Further, the order of the pieces are from MSB first; hence
//		D3DFMT_A8L8 indicates that the high byte of this two byte
//		format is alpha.
//
//		D3DFMT_D16_LOCKABLE indicates:
//			- An integer 16-bit value.
//			- An app-lockable surface.
//
//		D3DFMT_D32F_LOCKABLE indicates:
//			- An IEEE 754 floating-point value.
//			- An app-lockable surface.
//
//		All Depth/Stencil formats except D3DFMT_D16_LOCKABLE and D3DFMT_D32F_LOCKABLE indicate:
//			- no particular bit ordering per pixel, and
//			- are not app lockable, and
//			- the driver is allowed to consume more than the indicated
//			  number of bits per Depth channel (but not Stencil channel).
#ifndef MAKEFOURCC
	#define MAKEFOURCC(ch0, ch1, ch2, ch3)\
				((UnsignedInt4B)(UnsignedInt1B)(ch0) | ((UnsignedInt4B)(UnsignedInt1B)(ch1) << 8) |\
				((UnsignedInt4B)(UnsignedInt1B)(ch2) << 16) | ((UnsignedInt4B)(UnsignedInt1B)(ch3) << 24 ))
#endif


enum D3DFORMAT : UnsignedInt4B {
	D3DFMT_UNKNOWN			=  0,

	D3DFMT_R8G8B8			= 20,
	D3DFMT_A8R8G8B8			= 21,
	D3DFMT_X8R8G8B8			= 22,
	D3DFMT_R5G6B5			= 23,
	D3DFMT_X1R5G5B5			= 24,
	D3DFMT_A1R5G5B5			= 25,
	D3DFMT_A4R4G4B4			= 26,
	D3DFMT_R3G3B2			= 27,
	D3DFMT_A8				= 28,
	D3DFMT_A8R3G3B2			= 29,
	D3DFMT_X4R4G4B4			= 30,
	D3DFMT_A2B10G10R10		= 31,
	D3DFMT_A8B8G8R8			= 32,
	D3DFMT_X8B8G8R8			= 33,
	D3DFMT_G16R16			= 34,
	D3DFMT_A2R10G10B10		= 35,
	D3DFMT_A16B16G16R16		= 36,

	D3DFMT_A8P8				= 40,
	D3DFMT_P8				= 41,

	D3DFMT_L8				= 50,
	D3DFMT_A8L8				= 51,
	D3DFMT_A4L4				= 52,

	D3DFMT_V8U8				= 60,
	D3DFMT_L6V5U5			= 61,
	D3DFMT_X8L8V8U8			= 62,
	D3DFMT_Q8W8V8U8			= 63,
	D3DFMT_V16U16			= 64,
	D3DFMT_A2W10V10U10		= 67,

	D3DFMT_UYVY				= MAKEFOURCC('U', 'Y', 'V', 'Y'),
	D3DFMT_R8G8_B8G8		= MAKEFOURCC('R', 'G', 'B', 'G'),
	D3DFMT_YUY2				= MAKEFOURCC('Y', 'U', 'Y', '2'),
	D3DFMT_G8R8_G8B8		= MAKEFOURCC('G', 'R', 'G', 'B'),
	D3DFMT_DXT1				= MAKEFOURCC('D', 'X', 'T', '1'),
	D3DFMT_DXT2				= MAKEFOURCC('D', 'X', 'T', '2'),
	D3DFMT_DXT3				= MAKEFOURCC('D', 'X', 'T', '3'),
	D3DFMT_DXT4				= MAKEFOURCC('D', 'X', 'T', '4'),
	D3DFMT_DXT5				= MAKEFOURCC('D', 'X', 'T', '5'),

	D3DFMT_D16_LOCKABLE		= 70,
	D3DFMT_D32				= 71,
	D3DFMT_D15S1			= 73,
	D3DFMT_D24S8			= 75,
	D3DFMT_D24X8			= 77,
	D3DFMT_D24X4S4			= 79,
	D3DFMT_D16				= 80,

	D3DFMT_D32F_LOCKABLE	= 82,
	D3DFMT_D24FS8			= 83,

	D3DFMT_L16				= 81,

	D3DFMT_VERTEXDATA		= 100,
	D3DFMT_INDEX16			= 101,
	D3DFMT_INDEX32			= 102,

	D3DFMT_Q16W16V16U16		= 110,

	D3DFMT_MULTI2_ARGB8		= MAKEFOURCC('M','E','T','1'),

	// Floating point surface formats

	// s10e5 formats (16-bits per channel)
	D3DFMT_R16F				= 111,
	D3DFMT_G16R16F			= 112,
	D3DFMT_A16B16G16R16F	= 113,

	// IEEE s23e8 formats (32-bits per channel)
	D3DFMT_R32F				= 114,
	D3DFMT_G32R32F			= 115,
	D3DFMT_A32B32G32R32F	= 116,

	D3DFMT_CxV8U8			= 117
};

// Display Modes
struct D3DDISPLAYMODE {
	UnsignedInt4B	Width;
	UnsignedInt4B	Height;
	UnsignedInt4B	RefreshRate;
	D3DFORMAT		Format;
};

// Creation Parameters
struct D3DDEVICE_CREATION_PARAMETERS {
	UnsignedInt4B	AdapterOrdinal;
	D3DDEVTYPE		DeviceType;
	void *			hFocusWindow;
	UnsignedInt4B	BehaviorFlags;
};


// SwapEffects
enum D3DSWAPEFFECT : UnsignedInt4B {
	D3DSWAPEFFECT_DISCARD	= 1,
	D3DSWAPEFFECT_FLIP		= 2,
	D3DSWAPEFFECT_COPY		= 3
};

// Pool types
enum D3DPOOL : UnsignedInt4B {
	D3DPOOL_DEFAULT,
	D3DPOOL_MANAGED,
	D3DPOOL_SYSTEMMEM,
	D3DPOOL_SCRATCH
};


// RefreshRate pre-defines
#define D3DPRESENT_RATE_DEFAULT 0x00000000


// Resize Optional Parameters
struct D3DPRESENT_PARAMETERS {
	UnsignedInt4B			BackBufferWidth;
	UnsignedInt4B			BackBufferHeight;
	D3DFORMAT				BackBufferFormat;
	UnsignedInt4B			BackBufferCount;

	D3DMULTISAMPLE_TYPE		MultiSampleType;
	UnsignedInt4B			MultiSampleQuality;

	D3DSWAPEFFECT			SwapEffect;
	WinAPI::WindowHandle	hDeviceWindow;
	SignedInt4B				Windowed;
	SignedInt4B				EnableAutoDepthStencil;
	D3DFORMAT				AutoDepthStencilFormat;
	UnsignedInt4B			Flags;

	// FullScreen_RefreshRateInHz must be zero for Windowed mode
	UnsignedInt4B			FullScreen_RefreshRateInHz;
	UnsignedInt4B			PresentationInterval;
};

// Values for D3DPRESENT_PARAMETERS.Flags

#define D3DPRESENTFLAG_LOCKABLE_BACKBUFFER		0x00000001
#define D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL		0x00000002
#define D3DPRESENTFLAG_DEVICECLIP				0x00000004
#define D3DPRESENTFLAG_VIDEO					0x00000010

// Gamma Ramp: Same as DX7
struct D3DGAMMARAMP {
	UnsignedInt2B red  [256];
	UnsignedInt2B green[256];
	UnsignedInt2B blue [256];
};

// Back buffer types
enum D3DBACKBUFFER_TYPE : UnsignedInt4B {
	D3DBACKBUFFER_TYPE_MONO,
	D3DBACKBUFFER_TYPE_LEFT,
	D3DBACKBUFFER_TYPE_RIGHT
};

// Types
enum D3DRESOURCETYPE : UnsignedInt4B {
	D3DRTYPE_SURFACE		=  1,
	D3DRTYPE_VOLUME			=  2,
	D3DRTYPE_TEXTURE		=  3,
	D3DRTYPE_VOLUMETEXTURE	=  4,
	D3DRTYPE_CUBETEXTURE	=  5,
	D3DRTYPE_VERTEXBUFFER	=  6,
	D3DRTYPE_INDEXBUFFER	=  7 // if this changes, change _D3DDEVINFO_RESOURCEMANAGER definition
};

/* Usages */
#define D3DUSAGE_RENDERTARGET		0x00000001
#define D3DUSAGE_DEPTHSTENCIL		0x00000002
#define D3DUSAGE_DYNAMIC			0x00000200

// When passed to CheckDeviceFormat, D3DUSAGE_AUTOGENMIPMAP may return D3DOK_NOAUTOGEN if the device doesn't support
//	autogeneration for that format. D3DOK_NOAUTOGEN is a success code, not a failure code... the SUCCEEDED and FAILED macros
//	will return true and false respectively for this code.
#define D3DUSAGE_AUTOGENMIPMAP		0x00000400
#define D3DUSAGE_DMAP				0x00004000

// The following usages are valid only for querying CheckDeviceFormat
#define D3DUSAGE_QUERY_LEGACYBUMPMAP			0x00008000
#define D3DUSAGE_QUERY_SRGBREAD					0x00010000
#define D3DUSAGE_QUERY_FILTER					0x00020000
#define D3DUSAGE_QUERY_SRGBWRITE				0x00040000
#define D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING	0x00080000
#define D3DUSAGE_QUERY_VERTEXTEXTURE			0x00100000
#define D3DUSAGE_QUERY_WRAPANDMIP				0x00200000

// Usages for Vertex/Index buffers
#define D3DUSAGE_WRITEONLY			0x00000008
#define D3DUSAGE_SOFTWAREPROCESSING	0x00000010
#define D3DUSAGE_DONOTCLIP			0x00000020
#define D3DUSAGE_POINTS				0x00000040
#define D3DUSAGE_RTPATCHES			0x00000080
#define D3DUSAGE_NPATCHES			0x00000100


// CubeMap Face identifiers
enum D3DCUBEMAP_FACES : UnsignedInt4B {
	D3DCUBEMAP_FACE_POSITIVE_X = 0,
	D3DCUBEMAP_FACE_NEGATIVE_X = 1,
	D3DCUBEMAP_FACE_POSITIVE_Y = 2,
	D3DCUBEMAP_FACE_NEGATIVE_Y = 3,
	D3DCUBEMAP_FACE_POSITIVE_Z = 4,
	D3DCUBEMAP_FACE_NEGATIVE_Z = 5
};


// Lock flags
#define D3DLOCK_READONLY			0x00000010
#define D3DLOCK_DISCARD				0x00002000
#define D3DLOCK_NOOVERWRITE			0x00001000
#define D3DLOCK_NOSYSLOCK			0x00000800
#define D3DLOCK_DONOTWAIT			0x00004000
#define D3DLOCK_NO_DIRTY_UPDATE		0x00008000




// Vertex Buffer Description
struct D3DVERTEXBUFFER_DESC {
	D3DFORMAT			Format;
	D3DRESOURCETYPE		Type;
	UnsignedInt4B		Usage;
	D3DPOOL				Pool;
	UnsignedInt4B		Size;
	UnsignedInt4B		FVF;
};

// Index Buffer Description
struct D3DINDEXBUFFER_DESC {
	D3DFORMAT			Format;
	D3DRESOURCETYPE		Type;
	UnsignedInt4B		Usage;
	D3DPOOL				Pool;
	UnsignedInt4B		Size;
};


// Surface Description
struct D3DSURFACE_DESC {
	D3DFORMAT			Format;
	D3DRESOURCETYPE		Type;
	UnsignedInt4B		Usage;
	D3DPOOL				Pool;

	D3DMULTISAMPLE_TYPE	MultiSampleType;
	UnsignedInt4B		MultiSampleQuality;
	UnsignedInt4B		Width;
	UnsignedInt4B		Height;
};

struct D3DVOLUME_DESC {
	D3DFORMAT			Format;
	D3DRESOURCETYPE		Type;
	UnsignedInt4B		Usage;
	D3DPOOL				Pool;

	UnsignedInt4B		Width;
	UnsignedInt4B		Height;
	UnsignedInt4B		Depth;
};

// Structure for LockRect
struct D3DLOCKED_RECT {
	SignedInt4B			Pitch;
	void *				pBits;
};

// Structures for LockBox
struct D3DBOX {
	UnsignedInt4B		Left;
	UnsignedInt4B		Top;
	UnsignedInt4B		Right;
	UnsignedInt4B		Bottom;
	UnsignedInt4B		Front;
	UnsignedInt4B		Back;
};

struct D3DLOCKED_BOX {
	SignedInt4B			RowPitch;
	SignedInt4B			SlicePitch;
	void *				pBits;
};

// Structures for LockRange
struct D3DRANGE {
	UnsignedInt4B		Offset;
	UnsignedInt4B		Size;
};

// Structures for high order primitives
struct D3DRECTPATCH_INFO {
	UnsignedInt4B		StartVertexOffsetWidth;
	UnsignedInt4B		StartVertexOffsetHeight;
	UnsignedInt4B		Width;
	UnsignedInt4B		Height;
	UnsignedInt4B		Stride;
	D3DBASISTYPE		Basis;
	D3DDEGREETYPE		Degree;
};

struct D3DTRIPATCH_INFO {
	UnsignedInt4B		StartVertexOffset;
	UnsignedInt4B		NumVertices;
	D3DBASISTYPE		Basis;
	D3DDEGREETYPE		Degree;
};

// Adapter Identifier
#define MAX_DEVICE_IDENTIFIER_STRING 512
struct D3DADAPTER_IDENTIFIER9 {
	ASCIICharacter	Driver[MAX_DEVICE_IDENTIFIER_STRING];
	ASCIICharacter	Description[MAX_DEVICE_IDENTIFIER_STRING];
	ASCIICharacter	DeviceName[32];			// Device name for GDI (ex. \\.DISPLAY1)

	UnsignedInt8B	DriverVersion;			// Defined for 32 bit components

	UnsignedInt4B	VendorId;
	UnsignedInt4B	DeviceId;
	UnsignedInt4B	SubSysId;
	UnsignedInt4B	Revision;

	GUID			DeviceIdentifier;

	UnsignedInt4B	WHQLLevel;
};


// Raster Status structure returned by GetRasterStatus
struct D3DRASTER_STATUS {
	SignedInt4B		InVBlank;
	UnsignedInt4B	ScanLine;
};


// Debug monitor tokens (DEBUG only)
//
// Note that if D3DRS_DEBUGMONITORTOKEN is set, the call is treated as
// passing a token to the debug monitor.  For example, if, after passing
// D3DDMT_ENABLE/DISABLE to D3DRS_DEBUGMONITORTOKEN other token values
// are passed in, the enabled/disabled state of the debug
// monitor will still persist.
//
// The debug monitor defaults to enabled.
//
// Calling GetRenderState on D3DRS_DEBUGMONITORTOKEN is not of any use.
enum D3DDEBUGMONITORTOKENS : UnsignedInt4B {
	D3DDMT_ENABLE, // enable debug monitor
	D3DDMT_DISABLE // disable debug monitor
};

// Async feedback

enum D3DQUERYTYPE {
	D3DQUERYTYPE_VCACHE				=  4, // D3DISSUE_END
	D3DQUERYTYPE_RESOURCEMANAGER	=  5, // D3DISSUE_END
	D3DQUERYTYPE_VERTEXSTATS		=  6, // D3DISSUE_END
	D3DQUERYTYPE_EVENT				=  8, // D3DISSUE_END
	D3DQUERYTYPE_OCCLUSION			=  9, // D3DISSUE_BEGIN, D3DISSUE_END
	D3DQUERYTYPE_TIMESTAMP			= 10, // D3DISSUE_END
	D3DQUERYTYPE_TIMESTAMPDISJOINT	= 11, // D3DISSUE_BEGIN, D3DISSUE_END
	D3DQUERYTYPE_TIMESTAMPFREQ		= 12, // D3DISSUE_END
	D3DQUERYTYPE_PIPELINETIMINGS	= 13, // D3DISSUE_BEGIN, D3DISSUE_END
	D3DQUERYTYPE_INTERFACETIMINGS	= 14, // D3DISSUE_BEGIN, D3DISSUE_END
	D3DQUERYTYPE_VERTEXTIMINGS		= 15, // D3DISSUE_BEGIN, D3DISSUE_END
	D3DQUERYTYPE_PIXELTIMINGS		= 16, // D3DISSUE_BEGIN, D3DISSUE_END
	D3DQUERYTYPE_BANDWIDTHTIMINGS	= 17, // D3DISSUE_BEGIN, D3DISSUE_END
	D3DQUERYTYPE_CACHEUTILIZATION	= 18, // D3DISSUE_BEGIN, D3DISSUE_END
};

// Flags field for Issue
#define D3DISSUE_END (1 << 0) // Tells the runtime to issue the end of a query, changing it's state to "non-signaled".
#define D3DISSUE_BEGIN (1 << 1) // Tells the runtime to issue the beginng of a query.


// Flags field for GetData
#define D3DGETDATA_FLUSH (1 << 0) // Tells the runtime to flush if the query is outstanding.


struct D3DRESOURCESTATS {
	// Data collected since last Present()
	SignedInt4B		bThrashing;				// indicates if thrashing
	UnsignedInt4B	ApproxBytesDownloaded;	// Approximate number of bytes downloaded by resource manager
	UnsignedInt4B	NumEvicts;				// number of objects evicted
	UnsignedInt4B	NumVidCreates;			// number of objects created in video memory
	UnsignedInt4B	LastPri;				// priority of last object evicted
	UnsignedInt4B	NumUsed;				// number of objects set to the device
	UnsignedInt4B	NumUsedInVidMem;		// number of objects set to the device, which are already in video memory
	// Persistent data
	UnsignedInt4B	WorkingSet;				// number of objects in video memory
	UnsignedInt4B	WorkingSetBytes;		// number of bytes in video memory
	UnsignedInt4B	TotalManaged;			// total number of managed objects
	UnsignedInt4B	TotalBytes;				// total number of bytes of managed objects
};

#define D3DRTYPECOUNT (D3DRTYPE_INDEXBUFFER+1)

struct D3DDEVINFO_RESOURCEMANAGER {
#ifndef WOW64_ENUM_WORKAROUND
	D3DRESOURCESTATS stats[D3DRTYPECOUNT];
#else
	D3DRESOURCESTATS stats[8];
#endif
};

struct D3DDEVINFO_D3DVERTEXSTATS {
	UnsignedInt4B NumRenderedTriangles;		// total number of triangles that are not clipped in this frame
	UnsignedInt4B NumExtraClippingTriangles;	// Number of new triangles generated by clipping
};


struct D3DDEVINFO_VCACHE {
	UnsignedInt4B Pattern;		// bit pattern, return value must be FOUR_CC('C', 'A', 'C', 'H')
	UnsignedInt4B OptMethod;	// optimization method 0 means longest strips, 1 means vertex cache based
	UnsignedInt4B CacheSize;	// cache size to optimize for  (only required if type is 1)
	UnsignedInt4B MagicNumber;	// used to determine when to restart strips (only required if type is 1)
};

struct D3DDEVINFO_D3D9PIPELINETIMINGS {
	float VertexProcessingTimePercent;
	float PixelProcessingTimePercent;
	float OtherGPUProcessingTimePercent;
	float GPUIdleTimePercent;
};

struct D3DDEVINFO_D3D9INTERFACETIMINGS {
	float WaitingForGPUToUseApplicationResourceTimePercent;
	float WaitingForGPUToAcceptMoreCommandsTimePercent;
	float WaitingForGPUToStayWithinLatencyTimePercent;
	float WaitingForGPUExclusiveResourceTimePercent;
	float WaitingForGPUOtherTimePercent;
};

struct D3DDEVINFO_D3D9STAGETIMINGS {
	float MemoryProcessingPercent;
	float ComputationProcessingPercent;
};

struct D3DDEVINFO_D3D9BANDWIDTHTIMINGS {
	float MaxBandwidthUtilized;
	float FrontEndUploadMemoryUtilizedPercent;
	float VertexRateUtilizedPercent;
	float TriangleSetupRateUtilizedPercent;
	float FillRateUtilizedPercent;
};

struct D3DDEVINFO_D3D9CACHEUTILIZATION {
	float TextureCacheHitRate; // Percentage of cache hits
	float PostTransformVertexCacheHitRate;
};

struct D3DVSHADERCAPS2_0 {
	UnsignedInt4B Caps;
	SignedInt4B DynamicFlowControlDepth;
	SignedInt4B NumTemps;
	SignedInt4B StaticFlowControlDepth;
};

UnsignedInt4B const D3DVS20CAPS_PREDICATION = 1 << 0;

UnsignedInt4B const D3DVS20_MAX_DYNAMICFLOWCONTROLDEPTH	= 24;
UnsignedInt4B const D3DVS20_MIN_DYNAMICFLOWCONTROLDEPTH	= 0;
UnsignedInt4B const D3DVS20_MAX_NUMTEMPS				= 32;
UnsignedInt4B const D3DVS20_MIN_NUMTEMPS				= 12;
UnsignedInt4B const D3DVS20_MAX_STATICFLOWCONTROLDEPTH	= 4;
UnsignedInt4B const D3DVS20_MIN_STATICFLOWCONTROLDEPTH	= 1;

struct D3DPSHADERCAPS2_0 {
	UnsignedInt4B Caps;
	SignedInt4B DynamicFlowControlDepth;
	SignedInt4B NumTemps;
	SignedInt4B StaticFlowControlDepth;
	SignedInt4B NumInstructionSlots;
};

namespace D3DPS20CAPS {
	UnsignedInt4B const ARBITRARYSWIZZLE		= 1 << 0;
	UnsignedInt4B const GRADIENTINSTRUCTIONS	= 1 << 1;
	UnsignedInt4B const PREDICATION				= 1 << 2;
	UnsignedInt4B const NODEPENDENTREADLIMIT	= 1 << 3;
	UnsignedInt4B const NOTEXINSTRUCTIONLIMIT	= 1 << 4;
}

UnsignedInt4B const D3DPS20_MAX_DYNAMICFLOWCONTROLDEPTH	= 24;
UnsignedInt4B const D3DPS20_MIN_DYNAMICFLOWCONTROLDEPTH	= 0;
UnsignedInt4B const D3DPS20_MAX_NUMTEMPS				= 32;
UnsignedInt4B const D3DPS20_MIN_NUMTEMPS				= 12;
UnsignedInt4B const D3DPS20_MAX_STATICFLOWCONTROLDEPTH	= 4;
UnsignedInt4B const D3DPS20_MIN_STATICFLOWCONTROLDEPTH	= 0;
UnsignedInt4B const D3DPS20_MAX_NUMINSTRUCTIONSLOTS		= 512;
UnsignedInt4B const D3DPS20_MIN_NUMINSTRUCTIONSLOTS		= 96;

UnsignedInt4B const D3DMIN30SHADERINSTRUCTIONS = 512;
UnsignedInt4B const D3DMAX30SHADERINSTRUCTIONS = 32768;


struct D3DCAPS9 {
	// Device Info
	D3DDEVTYPE		DeviceType;
	UnsignedInt4B	AdapterOrdinal;

	// Caps from DX7 Draw
	UnsignedInt4B	Caps;
	UnsignedInt4B	Caps2;
	UnsignedInt4B	Caps3;
	UnsignedInt4B	PresentationIntervals;

	// Cursor Caps
	UnsignedInt4B	CursorCaps;

	// 3D Device Caps
	UnsignedInt4B	DevCaps;

	UnsignedInt4B	PrimitiveMiscCaps;
	UnsignedInt4B	RasterCaps;
	UnsignedInt4B	ZCmpCaps;
	UnsignedInt4B	SrcBlendCaps;
	UnsignedInt4B	DestBlendCaps;
	UnsignedInt4B	AlphaCmpCaps;
	UnsignedInt4B	ShadeCaps;
	UnsignedInt4B	TextureCaps;
	UnsignedInt4B	TextureFilterCaps;				// D3DPTFILTERCAPS for IDirect3DTexture9's
	UnsignedInt4B	CubeTextureFilterCaps;			// D3DPTFILTERCAPS for IDirect3DCubeTexture9's
	UnsignedInt4B	VolumeTextureFilterCaps;		// D3DPTFILTERCAPS for IDirect3DVolumeTexture9's
	UnsignedInt4B	TextureAddressCaps;				// D3DPTADDRESSCAPS for IDirect3DTexture9's
	UnsignedInt4B	VolumeTextureAddressCaps;		// D3DPTADDRESSCAPS for IDirect3DVolumeTexture9's

	UnsignedInt4B	LineCaps;						// D3DLINECAPS

	UnsignedInt4B	MaxTextureWidth, MaxTextureHeight;
	UnsignedInt4B	MaxVolumeExtent;

	UnsignedInt4B	MaxTextureRepeat;
	UnsignedInt4B	MaxTextureAspectRatio;
	UnsignedInt4B	MaxAnisotropy;
	float			MaxVertexW;

	float			GuardBandLeft;
	float			GuardBandTop;
	float			GuardBandRight;
	float			GuardBandBottom;

	float			ExtentsAdjust;
	UnsignedInt4B	StencilCaps;

	UnsignedInt4B	FVFCaps;
	UnsignedInt4B	TextureOpCaps;
	UnsignedInt4B	MaxTextureBlendStages;
	UnsignedInt4B	MaxSimultaneousTextures;

	UnsignedInt4B	VertexProcessingCaps;
	UnsignedInt4B	MaxActiveLights;
	UnsignedInt4B	MaxUserClipPlanes;
	UnsignedInt4B	MaxVertexBlendMatrices;
	UnsignedInt4B	MaxVertexBlendMatrixIndex;

	float			MaxPointSize;

	UnsignedInt4B	MaxPrimitiveCount;				// max number of primitives per DrawPrimitive call
	UnsignedInt4B	MaxVertexIndex;
	UnsignedInt4B	MaxStreams;
	UnsignedInt4B	MaxStreamStride;				// max stride for SetStreamSource

	UnsignedInt4B	VertexShaderVersion;
	UnsignedInt4B	MaxVertexShaderConst;			// number of vertex shader constant registers

	UnsignedInt4B	PixelShaderVersion;
	float			PixelShader1xMaxValue;			// max value storable in registers of ps.1.x shaders

	// Here are the DX9 specific ones
	UnsignedInt4B	DevCaps2;

	float			MaxNpatchTessellationLevel;
	UnsignedInt4B	Reserved5;

	UnsignedInt4B	MasterAdapterOrdinal;			// ordinal of master adaptor for adapter group
	UnsignedInt4B	AdapterOrdinalInGroup;			// ordinal inside the adapter group
	UnsignedInt4B	NumberOfAdaptersInGroup;		// number of adapters in this adapter group (only if master)
	UnsignedInt4B	DeclTypes;						// Data types, supported in vertex declarations
	UnsignedInt4B	NumSimultaneousRTs;				// Will be at least 1
	UnsignedInt4B	StretchRectFilterCaps;			// Filter caps supported by StretchRect
	D3DVSHADERCAPS2_0 VS20Caps;
	D3DPSHADERCAPS2_0 PS20Caps;
	UnsignedInt4B	VertexTextureFilterCaps;		// D3DPTFILTERCAPS for IDirect3DTexture9's for texture, used in vertex shaders
	UnsignedInt4B	MaxVShaderInstructionsExecuted;	// maximum number of vertex shader instructions that can be executed
	UnsignedInt4B	MaxPShaderInstructionsExecuted;	// maximum number of pixel shader instructions that can be executed
	UnsignedInt4B	MaxVertexShader30InstructionSlots;
	UnsignedInt4B	MaxPixelShader30InstructionSlots;
};

// BIT DEFINES FOR D3DCAPS9 UnsignedInt4B MEMBERS

// Caps
namespace D3DCAPS {
	UnsignedInt4B const OVERLAY			= 0x00000800;
	UnsignedInt4B const READ_SCANLINE	= 0x00020000;
}

// Caps2
namespace D3DCAPS2 {
	UnsignedInt4B const FULLSCREENGAMMA		= 0x00020000;
	UnsignedInt4B const CANCALIBRATEGAMMA	= 0x00100000;
	UnsignedInt4B const RESERVED			= 0x02000000;
	UnsignedInt4B const CANMANAGERESOURCE	= 0x10000000;
	UnsignedInt4B const DYNAMICTEXTURES		= 0x20000000;
	UnsignedInt4B const CANAUTOGENMIPMAP	= 0x40000000;
}

// Caps3
namespace D3DCAPS3 {
	UnsignedInt4B const RESERVED					= 0x8000001f;
	// Indicates that the device can respect the ALPHABLENDENABLE render state when fullscreen while using the FLIP or DISCARD
	//	swap effect. COPY and COPYVSYNC swap effects work whether or not this flag is set.
	UnsignedInt4B const ALPHA_FULLSCREEN_FLIP_OR_DISCARD= 0x00000020;
	// Indicates that the device can perform a gamma correction from a windowed back buffer containing linear content to the
	//	sRGB desktop.
	UnsignedInt4B const LINEAR_TO_SRGB_PRESENTATION = 0x00000080;
	UnsignedInt4B const COPY_TO_VIDMEM				= 0x00000100; // device can accelerate copies from sysmem to local vidmem
	UnsignedInt4B const COPY_TO_SYSTEMMEM			= 0x00000200; // device can accelerate copies from local vidmem to sysmem
	UnsignedInt4B const DXVAHD						= 0x00000400;
}

// PresentationIntervals
namespace D3DPRESENT_INTERVAL {
	UnsignedInt4B const DEFAULT		= 0x00000000;
	UnsignedInt4B const ONE			= 0x00000001;
	UnsignedInt4B const TWO			= 0x00000002;
	UnsignedInt4B const THREE		= 0x00000004;
	UnsignedInt4B const FOUR		= 0x00000008;
	UnsignedInt4B const IMMEDIATE	= 0x80000000;
}

// CursorCaps
// Driver supports HW color cursor in at least hi-res modes(height >=400)
UnsignedInt4B const D3DCURSORCAPS_COLOR = 0x00000001;
// Driver supports HW cursor also in low-res modes(height < 400)
UnsignedInt4B const D3DCURSORCAPS_LOWRES = 0x00000002;

// DevCaps
namespace D3DDEVCAPS {
	UnsignedInt4B const EXECUTESYSTEMMEMORY		= 0x00000010; // device can use execute buffers from system memory
	UnsignedInt4B const EXECUTEVIDEOMEMORY		= 0x00000020; // device can use execute buffers from video memory
	UnsignedInt4B const TLVERTEXSYSTEMMEMORY	= 0x00000040; // device can use TL buffers from system memory
	UnsignedInt4B const TLVERTEXVIDEOMEMORY		= 0x00000080; // device can use TL buffers from video memory
	UnsignedInt4B const TEXTURESYSTEMMEMORY		= 0x00000100; // device can texture from system memory
	UnsignedInt4B const TEXTUREVIDEOMEMORY		= 0x00000200; // device can texture from device memory
	UnsignedInt4B const DRAWPRIMTLVERTEX		= 0x00000400; // device can draw TLVERTEX primitives
	UnsignedInt4B const CANRENDERAFTERFLIP		= 0x00000800; // device can render without waiting for flip to complete
	UnsignedInt4B const TEXTURENONLOCALVIDMEM	= 0x00001000; // device can texture from nonlocal video memory
	UnsignedInt4B const DRAWPRIMITIVES2			= 0x00002000; // device can support DrawPrimitives2
	UnsignedInt4B const SEPARATETEXTUREMEMORIES	= 0x00004000; // device is texturing from separate memory pools
	UnsignedInt4B const DRAWPRIMITIVES2EX		= 0x00008000; // device can support Extended DrawPrimitives2 i.e. DX7 compliant driver*/
	UnsignedInt4B const HWTRANSFORMANDLIGHT		= 0x00010000; // device can support transformation and lighting in hardware and DRAWPRIMITIVES2EX must be also
	UnsignedInt4B const CANBLTSYSTONONLOCAL		= 0x00020000; // device supports a Tex Blt from system memory to non-local vidmem
	UnsignedInt4B const HWRASTERIZATION			= 0x00080000; // device has HW acceleration for rasterization
	UnsignedInt4B const PUREDEVICE				= 0x00100000; // device supports D3DCREATE_PUREDEVICE
	UnsignedInt4B const QUINTICRTPATCHES		= 0x00200000; // device supports quintic Beziers and BSplines
	UnsignedInt4B const RTPATCHES				= 0x00400000; // device supports Rect and Tri patches
	UnsignedInt4B const RTPATCHHANDLEZERO		= 0x00800000; // indicates that RT Patches may be drawn efficiently using handle 0
	UnsignedInt4B const NPATCHES				= 0x01000000; // device supports N-Patches
}

// PrimitiveMiscCaps
namespace D3DPMISCCAPS {
	UnsignedInt4B const MASKZ						= 0x00000002;
	UnsignedInt4B const CULLNONE					= 0x00000010;
	UnsignedInt4B const CULLCW						= 0x00000020;
	UnsignedInt4B const CULLCCW						= 0x00000040;
	UnsignedInt4B const COLORWRITEENABLE			= 0x00000080;
	UnsignedInt4B const CLIPPLANESCALEDPOINTS		= 0x00000100; // device correctly clips scaled points to clip planes
	UnsignedInt4B const CLIPTLVERTS					= 0x00000200; // device will clip post-transformed vertex primitives
	UnsignedInt4B const TSSARGTEMP					= 0x00000400; // device supports D3DTA_TEMP for temporary register
	UnsignedInt4B const BLENDOP						= 0x00000800; // device supports D3DRS_BLENDOP
	UnsignedInt4B const NULLREFERENCE				= 0x00001000; // reference Device that doesnt render
	UnsignedInt4B const INDEPENDENTWRITEMASKS		= 0x00004000; // device supports independent write masks for MET or MRT
	UnsignedInt4B const PERSTAGECONSTANT			= 0x00008000; // device supports per-stage constants
	UnsignedInt4B const FOGANDSPECULARALPHA			= 0x00010000; // device supports separate fog and specular alpha (many devices use the specular alpha channel to store fog factor)
	UnsignedInt4B const SEPARATEALPHABLEND			= 0x00020000; // device supports separate blend settings for the alpha channel
	UnsignedInt4B const MRTINDEPENDENTBITDEPTHS		= 0x00040000; // device supports different bit depths for MRT
	UnsignedInt4B const MRTPOSTPIXELSHADERBLENDING	= 0x00080000; // device supports post-pixel shader operations for MRT
	UnsignedInt4B const FOGVERTEXCLAMPED			= 0x00100000; // device clamps fog blend factor per vertex
}

// LineCaps
namespace D3DLINECAPS {
	UnsignedInt4B const TEXTURE		= 0x00000001;
	UnsignedInt4B const ZTEST		= 0x00000002;
	UnsignedInt4B const BLEND		= 0x00000004;
	UnsignedInt4B const ALPHACMP	= 0x00000008;
	UnsignedInt4B const FOG			= 0x00000010;
	UnsignedInt4B const ANTIALIAS	= 0x00000020;
}

// RasterCaps
namespace D3DPRASTERCAPS {
	UnsignedInt4B const DITHER				= 0x00000001;
	UnsignedInt4B const ZTEST				= 0x00000010;
	UnsignedInt4B const FOGVERTEX			= 0x00000080;
	UnsignedInt4B const FOGTABLE			= 0x00000100;
	UnsignedInt4B const MIPMAPLODBIAS		= 0x00002000;
	UnsignedInt4B const ZBUFFERLESSHSR		= 0x00008000;
	UnsignedInt4B const FOGRANGE			= 0x00010000;
	UnsignedInt4B const ANISOTROPY			= 0x00020000;
	UnsignedInt4B const WBUFFER				= 0x00040000;
	UnsignedInt4B const WFOG				= 0x00100000;
	UnsignedInt4B const ZFOG				= 0x00200000;
	UnsignedInt4B const COLORPERSPECTIVE	= 0x00400000; // Device iterates colors perspective correct
	UnsignedInt4B const SCISSORTEST			= 0x01000000;
	UnsignedInt4B const SLOPESCALEDEPTHBIAS	= 0x02000000;
	UnsignedInt4B const DEPTHBIAS			= 0x04000000;
	UnsignedInt4B const MULTISAMPLE_TOGGLE	= 0x08000000;
}

// ZCmpCaps, AlphaCmpCaps
namespace D3DPCMPCAPS {
	UnsignedInt4B const D3DPCMPCAPS_NEVER			= 0x00000001;
	UnsignedInt4B const D3DPCMPCAPS_LESS			= 0x00000002;
	UnsignedInt4B const D3DPCMPCAPS_EQUAL			= 0x00000004;
	UnsignedInt4B const D3DPCMPCAPS_LESSEQUAL		= 0x00000008;
	UnsignedInt4B const D3DPCMPCAPS_GREATER			= 0x00000010;
	UnsignedInt4B const D3DPCMPCAPS_NOTEQUAL		= 0x00000020;
	UnsignedInt4B const D3DPCMPCAPS_GREATEREQUAL	= 0x00000040;
	UnsignedInt4B const D3DPCMPCAPS_ALWAYS			= 0x00000080;
}

// SourceBlendCaps, DestBlendCaps
namespace D3DPBLENDCAPS {
	UnsignedInt4B const ZERO			= 0x00000001;
	UnsignedInt4B const ONE				= 0x00000002;
	UnsignedInt4B const SRCCOLOR		= 0x00000004;
	UnsignedInt4B const INVSRCCOLOR		= 0x00000008;
	UnsignedInt4B const SRCALPHA		= 0x00000010;
	UnsignedInt4B const INVSRCALPHA		= 0x00000020;
	UnsignedInt4B const DESTALPHA		= 0x00000040;
	UnsignedInt4B const INVDESTALPHA	= 0x00000080;
	UnsignedInt4B const DESTCOLOR		= 0x00000100;
	UnsignedInt4B const INVDESTCOLOR	= 0x00000200;
	UnsignedInt4B const SRCALPHASAT		= 0x00000400;
	UnsignedInt4B const BOTHSRCALPHA	= 0x00000800;
	UnsignedInt4B const BOTHINVSRCALPHA	= 0x00001000;
	UnsignedInt4B const BLENDFACTOR		= 0x00002000; // Supports both D3DBLEND_BLENDFACTOR and D3DBLEND_INVBLENDFACTOR
}

// ShadeCaps
namespace D3DPSHADECAPS {
	UnsignedInt4B const COLORGOURAUDRGB		= 0x00000008;
	UnsignedInt4B const SPECULARGOURAUDRGB	= 0x00000200;
	UnsignedInt4B const ALPHAGOURAUDBLEND	= 0x00004000;
	UnsignedInt4B const FOGGOURAUD			= 0x00080000;
}

// TextureCaps
namespace D3DPTEXTURECAPS {
	UnsignedInt4B const PERSPECTIVE					= 0x00000001; // perspective-correct texturing is supported
	UnsignedInt4B const POW2						= 0x00000002; // power-of-2 texture dimensions are required - applies to non-Cube/Volume textures only.
	UnsignedInt4B const ALPHA						= 0x00000004; // alpha in texture pixels is supported
	UnsignedInt4B const SQUAREONLY					= 0x00000020; // only square textures are supported
	UnsignedInt4B const TEXREPEATNOTSCALEDBYSIZE	= 0x00000040; // texture indices are not scaled by the texture size prior to interpolation
	UnsignedInt4B const ALPHAPALETTE				= 0x00000080; // device can draw alpha from texture palettes
	// Device can use non-POW2 textures if:
	//  1) D3DTEXTURE_ADDRESS is set to CLAMP for this texture's stage
	//  2) D3DRS_WRAP(N) is zero for this texture's coordinates
	//  3) mip mapping is not enabled (use magnification filter only)
	UnsignedInt4B const NONPOW2CONDITIONAL	= 0x00000100;
	UnsignedInt4B const PROJECTED			= 0x00000400; // device can do D3DTTFF_PROJECTED
	UnsignedInt4B const CUBEMAP				= 0x00000800; // device can do cubemap textures
	UnsignedInt4B const VOLUMEMAP			= 0x00002000; // device can do volume textures
	UnsignedInt4B const MIPMAP				= 0x00004000; // device can do mipmapped textures
	UnsignedInt4B const MIPVOLUMEMAP		= 0x00008000; // device can do mipmapped volume textures
	UnsignedInt4B const MIPCUBEMAP			= 0x00010000; // device can do mipmapped cube maps
	UnsignedInt4B const CUBEMAP_POW2		= 0x00020000; // device requires that cubemaps be power-of-2 dimension
	UnsignedInt4B const VOLUMEMAP_POW2		= 0x00040000; // device requires that volume maps be power-of-2 dimension
	UnsignedInt4B const NOPROJECTEDBUMPENV	= 0x00200000; // device does not support projected bump env lookup operation in programmable and fixed function pixel shaders
}

// TextureFilterCaps, StretchRectFilterCaps
namespace D3DPTFILTERCAPS {
	UnsignedInt4B const MINFPOINT			= 0x00000100; // Min Filter
	UnsignedInt4B const MINFLINEAR			= 0x00000200;
	UnsignedInt4B const MINFANISOTROPIC		= 0x00000400;
	UnsignedInt4B const MINFPYRAMIDALQUAD	= 0x00000800;
	UnsignedInt4B const MINFGAUSSIANQUAD	= 0x00001000;
	UnsignedInt4B const MIPFPOINT			= 0x00010000; // Mip Filter
	UnsignedInt4B const MIPFLINEAR			= 0x00020000;
	UnsignedInt4B const MAGFPOINT			= 0x01000000; // Mag Filter
	UnsignedInt4B const MAGFLINEAR			= 0x02000000;
	UnsignedInt4B const MAGFANISOTROPIC		= 0x04000000;
	UnsignedInt4B const MAGFPYRAMIDALQUAD	= 0x08000000;
	UnsignedInt4B const MAGFGAUSSIANQUAD	= 0x10000000;
}

// TextureAddressCaps
namespace D3DPTADDRESSCAPS {
	UnsignedInt4B const WRAP			= 0x00000001;
	UnsignedInt4B const MIRROR			= 0x00000002;
	UnsignedInt4B const CLAMP			= 0x00000004;
	UnsignedInt4B const BORDER			= 0x00000008;
	UnsignedInt4B const INDEPENDENTUV	= 0x00000010;
	UnsignedInt4B const MIRRORONCE		= 0x00000020;
}

// StencilCaps
namespace D3DSTENCILCAPS {
	UnsignedInt4B const KEEP		= 0x00000001;
	UnsignedInt4B const ZERO		= 0x00000002;
	UnsignedInt4B const REPLACE		= 0x00000004;
	UnsignedInt4B const INCRSAT		= 0x00000008;
	UnsignedInt4B const DECRSAT		= 0x00000010;
	UnsignedInt4B const INVERT		= 0x00000020;
	UnsignedInt4B const INCR		= 0x00000040;
	UnsignedInt4B const DECR		= 0x00000080;
	UnsignedInt4B const TWOSIDED	= 0x00000100;
}

// TextureOpCaps
namespace D3DTEXOPCAPS {
	UnsignedInt4B const DISABLE						= 0x00000001;
	UnsignedInt4B const SELECTARG1					= 0x00000002;
	UnsignedInt4B const SELECTARG2					= 0x00000004;
	UnsignedInt4B const MODULATE					= 0x00000008;
	UnsignedInt4B const MODULATE2X					= 0x00000010;
	UnsignedInt4B const MODULATE4X					= 0x00000020;
	UnsignedInt4B const ADD							= 0x00000040;
	UnsignedInt4B const ADDSIGNED					= 0x00000080;
	UnsignedInt4B const ADDSIGNED2X					= 0x00000100;
	UnsignedInt4B const SUBTRACT					= 0x00000200;
	UnsignedInt4B const ADDSMOOTH					= 0x00000400;
	UnsignedInt4B const BLENDDIFFUSEALPHA			= 0x00000800;
	UnsignedInt4B const BLENDTEXTUREALPHA			= 0x00001000;
	UnsignedInt4B const BLENDFACTORALPHA			= 0x00002000;
	UnsignedInt4B const BLENDTEXTUREALPHAPM			= 0x00004000;
	UnsignedInt4B const BLENDCURRENTALPHA			= 0x00008000;
	UnsignedInt4B const PREMODULATE					= 0x00010000;
	UnsignedInt4B const MODULATEALPHA_ADDCOLOR		= 0x00020000;
	UnsignedInt4B const MODULATECOLOR_ADDALPHA		= 0x00040000;
	UnsignedInt4B const MODULATEINVALPHA_ADDCOLOR	= 0x00080000;
	UnsignedInt4B const MODULATEINVCOLOR_ADDALPHA	= 0x00100000;
	UnsignedInt4B const BUMPENVMAP					= 0x00200000;
	UnsignedInt4B const BUMPENVMAPLUMINANCE			= 0x00400000;
	UnsignedInt4B const DOTPRODUCT3					= 0x00800000;
	UnsignedInt4B const MULTIPLYADD					= 0x01000000;
	UnsignedInt4B const LERP						= 0x02000000;
}

// FVFCaps
namespace D3DFVFCAPS {
	UnsignedInt4B const TEXCOORDCOUNTMASK	= 0x0000FFFF; // mask for texture coordinate count field
	UnsignedInt4B const DONOTSTRIPELEMENTS	= 0x00080000; // Device prefers that vertex elements not be stripped
	UnsignedInt4B const PSIZE				= 0x00100000; // Device can receive point size
}

// VertexProcessingCaps
namespace D3DVTXCAPS {
	UnsignedInt4B const TEXGEN						= 0x00000001; // device can do texgen
	UnsignedInt4B const MATERIALSOURCE7				= 0x00000002; // device can do DX7-level colormaterialsource ops
	UnsignedInt4B const DIRECTIONALLIGHTS			= 0x00000008; // device can do directional lights
	UnsignedInt4B const POSITIONALLIGHTS			= 0x00000010; // device can do positional lights (includes point and spot)
	UnsignedInt4B const LOCALVIEWER					= 0x00000020; // device can do local viewer
	UnsignedInt4B const TWEENING					= 0x00000040; // device can do vertex tweening
	UnsignedInt4B const TEXGEN_SPHEREMAP			= 0x00000100; // device supports D3DTSS_TCI_SPHEREMAP
	UnsignedInt4B const NO_TEXGEN_NONLOCALVIEWER	= 0x00000200; // device does not support TexGen in non-local viewer mode
}

// DevCaps2
namespace D3DDEVCAPS2 {
	UnsignedInt4B const STREAMOFFSET						= 0x00000001; // Device supports offsets in streams. Must be set by DX9 drivers
	UnsignedInt4B const DMAPNPATCH							= 0x00000002; // Device supports displacement maps for N-Patches*/
	UnsignedInt4B const ADAPTIVETESSRTPATCH					= 0x00000004; // Device supports adaptive tesselation of RT-patches*/
	UnsignedInt4B const ADAPTIVETESSNPATCH					= 0x00000008; // Device supports adaptive tesselation of N-patches*/
	UnsignedInt4B const CAN_STRETCHRECT_FROM_TEXTURES		= 0x00000010; // Device supports StretchRect calls with a texture as the source*/
	UnsignedInt4B const PRESAMPLEDDMAPNPATCH				= 0x00000020; // Device supports presampled displacement maps for N-Patches
	UnsignedInt4B const VERTEXELEMENTSCANSHARESTREAMOFFSET	= 0x00000040; // Vertex elements in a vertex declaration can share the same stream offset
}

// DeclTypes
namespace D3DDTCAPS {
	UnsignedInt4B const UBYTE4		= 0x00000001;
	UnsignedInt4B const UBYTE4N		= 0x00000002;
	UnsignedInt4B const SHORT2N		= 0x00000004;
	UnsignedInt4B const SHORT4N		= 0x00000008;
	UnsignedInt4B const USHORT2N	= 0x00000010;
	UnsignedInt4B const USHORT4N	= 0x00000020;
	UnsignedInt4B const UDEC3		= 0x00000040;
	UnsignedInt4B const DEC3N		= 0x00000080;
	UnsignedInt4B const FLOAT16_2	= 0x00000100;
	UnsignedInt4B const FLOAT16_4	= 0x00000200;
}


#pragma pack()



extern "C" {

	IDirect3D9 * COM_CALL Direct3DCreate9(
		UnsignedInt4B SDKVersion
	);

	// Stubs for graphics profiling.
	SignedInt4B COM_CALL	D3DPERF_BeginEvent(D3DCOLOR col, NativeCodeUnit const * wszName);
	SignedInt4B COM_CALL	D3DPERF_EndEvent();
	void COM_CALL			D3DPERF_SetMarker(D3DCOLOR col, NativeCodeUnit const * wszName);
	void COM_CALL			D3DPERF_SetRegion(D3DCOLOR col, NativeCodeUnit const * wszName);
	SignedInt4B COM_CALL	D3DPERF_QueryRepeatFrame();
	void COM_CALL			D3DPERF_SetOptions(UnsignedInt4B dwOptions);
	UnsignedInt4B COM_CALL	D3DPERF_GetStatus();


	struct IDirect3D9
		: IUnknown
	{

		// IDirect3D9 methods
		virtual HResult COM_CALL RegisterSoftwareDevice(void* pInitializeFunction) = 0;
		virtual UnsignedInt4B COM_CALL GetAdapterCount() = 0;
		virtual HResult COM_CALL GetAdapterIdentifier(UnsignedInt4B Adapter,UnsignedInt4B Flags,D3DADAPTER_IDENTIFIER9* pIdentifier) = 0;
		virtual UnsignedInt4B COM_CALL GetAdapterModeCount(UnsignedInt4B Adapter,D3DFORMAT Format) = 0;
		virtual HResult COM_CALL EnumAdapterModes(UnsignedInt4B Adapter,D3DFORMAT Format,UnsignedInt4B Mode,D3DDISPLAYMODE* pMode) = 0;
		virtual HResult COM_CALL GetAdapterDisplayMode(UnsignedInt4B Adapter,D3DDISPLAYMODE* pMode) = 0;
		virtual HResult COM_CALL CheckDeviceType(UnsignedInt4B Adapter,D3DDEVTYPE DevType,D3DFORMAT AdapterFormat,D3DFORMAT BackBufferFormat,SignedInt4B bWindowed) = 0;
		virtual HResult COM_CALL CheckDeviceFormat(UnsignedInt4B Adapter,D3DDEVTYPE DeviceType,D3DFORMAT AdapterFormat,UnsignedInt4B Usage,D3DRESOURCETYPE RType,D3DFORMAT CheckFormat) = 0;
		virtual HResult COM_CALL CheckDeviceMultiSampleType(UnsignedInt4B Adapter,D3DDEVTYPE DeviceType,D3DFORMAT SurfaceFormat,SignedInt4B Windowed,D3DMULTISAMPLE_TYPE MultiSampleType,UnsignedInt4B* pQualityLevels) = 0;
		virtual HResult COM_CALL CheckDepthStencilMatch(UnsignedInt4B Adapter,D3DDEVTYPE DeviceType,D3DFORMAT AdapterFormat,D3DFORMAT RenderTargetFormat,D3DFORMAT DepthStencilFormat) = 0;
		virtual HResult COM_CALL CheckDeviceFormatConversion(UnsignedInt4B Adapter,D3DDEVTYPE DeviceType,D3DFORMAT SourceFormat,D3DFORMAT TargetFormat) = 0;
		virtual HResult COM_CALL GetDeviceCaps(UnsignedInt4B Adapter,D3DDEVTYPE DeviceType,D3DCAPS9* pCaps) = 0;
		virtual WinAPI::MonitorHandle COM_CALL GetAdapterMonitor(UnsignedInt4B Adapter) = 0;
		virtual HResult COM_CALL CreateDevice(UnsignedInt4B Adapter,D3DDEVTYPE DeviceType,WinAPI::WindowHandle hFocusWindow,UnsignedInt4B BehaviorFlags,D3DPRESENT_PARAMETERS* pPresentationParameters,IDirect3DDevice9** ppReturnedDeviceInterface) = 0;

#		if defined D3D_DEBUG_INFO
			NativeCodeUnit const * Version;
#		endif
	};


	struct IDirect3DDevice9
		: IUnknown
	{
		virtual HResult COM_CALL TestCooperativeLevel() = 0;
		virtual UnsignedInt4B COM_CALL GetAvailableTextureMem() = 0;
		virtual HResult COM_CALL EvictManagedResources() = 0;
		virtual HResult COM_CALL GetDirect3D(IDirect3D9** ppD3D9) = 0;
		virtual HResult COM_CALL GetDeviceCaps(D3DCAPS9* pCaps) = 0;
		virtual HResult COM_CALL GetDisplayMode(UnsignedInt4B iSwapChain,D3DDISPLAYMODE* pMode) = 0;
		virtual HResult COM_CALL GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters) = 0;
		virtual HResult COM_CALL SetCursorProperties(UnsignedInt4B XHotSpot,UnsignedInt4B YHotSpot,IDirect3DSurface9* pCursorBitmap) = 0;
		virtual void COM_CALL SetCursorPosition(SignedInt4B X,SignedInt4B Y,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL ShowCursor(SignedInt4B bShow) = 0;
		virtual HResult COM_CALL CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS* pPresentationParameters,IDirect3DSwapChain9** pSwapChain) = 0;
		virtual HResult COM_CALL GetSwapChain(UnsignedInt4B iSwapChain,IDirect3DSwapChain9** pSwapChain) = 0;
		virtual UnsignedInt4B COM_CALL GetNumberOfSwapChains() = 0;
		virtual HResult COM_CALL Reset(D3DPRESENT_PARAMETERS* pPresentationParameters) = 0;
		virtual HResult COM_CALL Present(WinAPI::Rectangle const * pSourceRect,WinAPI::Rectangle const * pDestRect,WinAPI::WindowHandle hDestWindowOverride,WinAPI::RegionData const * pDirtyRegion) = 0;
		virtual HResult COM_CALL GetBackBuffer(UnsignedInt4B iSwapChain,UnsignedInt4B iBackBuffer,D3DBACKBUFFER_TYPE Type,IDirect3DSurface9** ppBackBuffer) = 0;
		virtual HResult COM_CALL GetRasterStatus(UnsignedInt4B iSwapChain,D3DRASTER_STATUS* pRasterStatus) = 0;
		virtual HResult COM_CALL SetDialogBoxMode(SignedInt4B bEnableDialogs) = 0;
		virtual void COM_CALL SetGammaRamp(UnsignedInt4B iSwapChain,UnsignedInt4B Flags,D3DGAMMARAMP const * pRamp) = 0;
		virtual void COM_CALL GetGammaRamp(UnsignedInt4B iSwapChain,D3DGAMMARAMP* pRamp) = 0;
		virtual HResult COM_CALL CreateTexture(UnsignedInt4B Width,UnsignedInt4B Height,UnsignedInt4B Levels,UnsignedInt4B Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DTexture9** ppTexture,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL CreateVolumeTexture(UnsignedInt4B Width,UnsignedInt4B Height,UnsignedInt4B Depth,UnsignedInt4B Levels,UnsignedInt4B Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DVolumeTexture9** ppVolumeTexture,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL CreateCubeTexture(UnsignedInt4B EdgeLength,UnsignedInt4B Levels,UnsignedInt4B Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DCubeTexture9** ppCubeTexture,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL CreateVertexBuffer(UnsignedInt4B Length,UnsignedInt4B Usage,UnsignedInt4B FVF,D3DPOOL Pool,IDirect3DVertexBuffer9** ppVertexBuffer,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL CreateIndexBuffer(UnsignedInt4B Length,UnsignedInt4B Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DIndexBuffer9** ppIndexBuffer,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL CreateRenderTarget(UnsignedInt4B Width,UnsignedInt4B Height,D3DFORMAT Format,D3DMULTISAMPLE_TYPE MultiSample,UnsignedInt4B MultisampleQuality,SignedInt4B Lockable,IDirect3DSurface9** ppSurface,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL CreateDepthStencilSurface(UnsignedInt4B Width,UnsignedInt4B Height,D3DFORMAT Format,D3DMULTISAMPLE_TYPE MultiSample,UnsignedInt4B MultisampleQuality,SignedInt4B Discard,IDirect3DSurface9** ppSurface,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL UpdateSurface(IDirect3DSurface9* pSourceSurface,WinAPI::Rectangle const * pSourceRect,IDirect3DSurface9* pDestinationSurface,WinAPI::Point const * pDestPoint) = 0;
		virtual HResult COM_CALL UpdateTexture(IDirect3DBaseTexture9* pSourceTexture,IDirect3DBaseTexture9* pDestinationTexture) = 0;
		virtual HResult COM_CALL GetRenderTargetData(IDirect3DSurface9* pRenderTarget,IDirect3DSurface9* pDestSurface) = 0;
		virtual HResult COM_CALL GetFrontBufferData(UnsignedInt4B iSwapChain,IDirect3DSurface9* pDestSurface) = 0;
		virtual HResult COM_CALL StretchRect(IDirect3DSurface9* pSourceSurface,WinAPI::Rectangle const * pSourceRect,IDirect3DSurface9* pDestSurface,WinAPI::Rectangle const * pDestRect,D3DTEXTUREFILTERTYPE Filter) = 0;
		virtual HResult COM_CALL ColorFill(IDirect3DSurface9* pSurface,WinAPI::Rectangle const * pRect,D3DCOLOR color) = 0;
		virtual HResult COM_CALL CreateOffscreenPlainSurface(UnsignedInt4B Width,UnsignedInt4B Height,D3DFORMAT Format,D3DPOOL Pool,IDirect3DSurface9** ppSurface,WinAPI::Handle* pSharedHandle) = 0;
		virtual HResult COM_CALL SetRenderTarget(UnsignedInt4B RenderTargetIndex,IDirect3DSurface9* pRenderTarget) = 0;
		virtual HResult COM_CALL GetRenderTarget(UnsignedInt4B RenderTargetIndex,IDirect3DSurface9** ppRenderTarget) = 0;
		virtual HResult COM_CALL SetDepthStencilSurface(IDirect3DSurface9* pNewZStencil) = 0;
		virtual HResult COM_CALL GetDepthStencilSurface(IDirect3DSurface9** ppZStencilSurface) = 0;
		virtual HResult COM_CALL BeginScene() = 0;
		virtual HResult COM_CALL EndScene() = 0;
		virtual HResult COM_CALL Clear(UnsignedInt4B Count,D3DRECT const * pRects,UnsignedInt4B Flags,D3DCOLOR Color,float Z,UnsignedInt4B Stencil) = 0;
		virtual HResult COM_CALL SetTransform(D3DTRANSFORMSTATETYPE State,const D3DMATRIX* pMatrix) = 0;
		virtual HResult COM_CALL GetTransform(D3DTRANSFORMSTATETYPE State,D3DMATRIX* pMatrix) = 0;
		virtual HResult COM_CALL MultiplyTransform(D3DTRANSFORMSTATETYPE,const D3DMATRIX*) = 0;
		virtual HResult COM_CALL SetViewport(D3DVIEWPORT9 const * pViewport) = 0;
		virtual HResult COM_CALL GetViewport(D3DVIEWPORT9* pViewport) = 0;
		virtual HResult COM_CALL SetMaterial(D3DMATERIAL9 const * pMaterial) = 0;
		virtual HResult COM_CALL GetMaterial(D3DMATERIAL9* pMaterial) = 0;
		virtual HResult COM_CALL SetLight(UnsignedInt4B Index,D3DLIGHT9 const *) = 0;
		virtual HResult COM_CALL GetLight(UnsignedInt4B Index,D3DLIGHT9*) = 0;
		virtual HResult COM_CALL LightEnable(UnsignedInt4B Index,SignedInt4B Enable) = 0;
		virtual HResult COM_CALL GetLightEnable(UnsignedInt4B Index,SignedInt4B* pEnable) = 0;
		virtual HResult COM_CALL SetClipPlane(UnsignedInt4B Index,float const * pPlane) = 0;
		virtual HResult COM_CALL GetClipPlane(UnsignedInt4B Index,float* pPlane) = 0;
		virtual HResult COM_CALL SetRenderState(D3DRENDERSTATETYPE State,UnsignedInt4B Value) = 0;
		virtual HResult COM_CALL GetRenderState(D3DRENDERSTATETYPE State,UnsignedInt4B* pValue) = 0;
		virtual HResult COM_CALL CreateStateBlock(D3DSTATEBLOCKTYPE Type,IDirect3DStateBlock9** ppSB) = 0;
		virtual HResult COM_CALL BeginStateBlock() = 0;
		virtual HResult COM_CALL EndStateBlock(IDirect3DStateBlock9** ppSB) = 0;
		virtual HResult COM_CALL SetClipStatus(const D3DCLIPSTATUS9* pClipStatus) = 0;
		virtual HResult COM_CALL GetClipStatus(D3DCLIPSTATUS9* pClipStatus) = 0;
		virtual HResult COM_CALL GetTexture(UnsignedInt4B Stage,IDirect3DBaseTexture9** ppTexture) = 0;
		virtual HResult COM_CALL SetTexture(UnsignedInt4B Stage,IDirect3DBaseTexture9* pTexture) = 0;
		virtual HResult COM_CALL GetTextureStageState(UnsignedInt4B Stage,D3DTEXTURESTAGESTATETYPE Type,UnsignedInt4B* pValue) = 0;
		virtual HResult COM_CALL SetTextureStageState(UnsignedInt4B Stage,D3DTEXTURESTAGESTATETYPE Type,UnsignedInt4B Value) = 0;
		virtual HResult COM_CALL GetSamplerState(UnsignedInt4B Sampler,D3DSAMPLERSTATETYPE Type,UnsignedInt4B* pValue) = 0;
		virtual HResult COM_CALL SetSamplerState(UnsignedInt4B Sampler,D3DSAMPLERSTATETYPE Type,UnsignedInt4B Value) = 0;
		virtual HResult COM_CALL ValidateDevice(UnsignedInt4B* pNumPasses) = 0;
		virtual HResult COM_CALL SetPaletteEntries(UnsignedInt4B PaletteNumber,const WinAPI::PaletteEntry* pEntries) = 0;
		virtual HResult COM_CALL GetPaletteEntries(UnsignedInt4B PaletteNumber,WinAPI::PaletteEntry* pEntries) = 0;
		virtual HResult COM_CALL SetCurrentTexturePalette(UnsignedInt4B PaletteNumber) = 0;
		virtual HResult COM_CALL GetCurrentTexturePalette(UnsignedInt4B *PaletteNumber) = 0;
		virtual HResult COM_CALL SetScissorRect(WinAPI::Rectangle const * pRect) = 0;
		virtual HResult COM_CALL GetScissorRect(WinAPI::Rectangle* pRect) = 0;
		virtual HResult COM_CALL SetSoftwareVertexProcessing(SignedInt4B bSoftware) = 0;
		virtual HResult COM_CALL GetSoftwareVertexProcessing() = 0;
		virtual HResult COM_CALL SetNPatchMode(float nSegments) = 0;
		virtual float COM_CALL GetNPatchMode() = 0;
		virtual HResult COM_CALL DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType,UnsignedInt4B StartVertex,UnsignedInt4B PrimitiveCount) = 0;
		virtual HResult COM_CALL DrawIndexedPrimitive(D3DPRIMITIVETYPE,SignedInt4B BaseVertexIndex,UnsignedInt4B MinVertexIndex,UnsignedInt4B NumVertices,UnsignedInt4B startIndex,UnsignedInt4B primCount) = 0;
		virtual HResult COM_CALL DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType,UnsignedInt4B PrimitiveCount,void const * pVertexStreamZeroData,UnsignedInt4B VertexStreamZeroStride) = 0;
		virtual HResult COM_CALL DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType,UnsignedInt4B MinVertexIndex,UnsignedInt4B NumVertices,UnsignedInt4B PrimitiveCount,void const * pIndexData,D3DFORMAT IndexDataFormat,void const * pVertexStreamZeroData,UnsignedInt4B VertexStreamZeroStride) = 0;
		virtual HResult COM_CALL ProcessVertices(UnsignedInt4B SrcStartIndex,UnsignedInt4B DestIndex,UnsignedInt4B VertexCount,IDirect3DVertexBuffer9* pDestBuffer,IDirect3DVertexDeclaration9* pVertexDecl,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL CreateVertexDeclaration(D3DVERTEXELEMENT9 const * pVertexElements,IDirect3DVertexDeclaration9** ppDecl) = 0;
		virtual HResult COM_CALL SetVertexDeclaration(IDirect3DVertexDeclaration9* pDecl) = 0;
		virtual HResult COM_CALL GetVertexDeclaration(IDirect3DVertexDeclaration9** ppDecl) = 0;
		virtual HResult COM_CALL SetFVF(UnsignedInt4B FVF) = 0;
		virtual HResult COM_CALL GetFVF(UnsignedInt4B* pFVF) = 0;
		virtual HResult COM_CALL CreateVertexShader(UnsignedInt4B const * pFunction,IDirect3DVertexShader9** ppShader) = 0;
		virtual HResult COM_CALL SetVertexShader(IDirect3DVertexShader9* pShader) = 0;
		virtual HResult COM_CALL GetVertexShader(IDirect3DVertexShader9** ppShader) = 0;
		virtual HResult COM_CALL SetVertexShaderConstantF(UnsignedInt4B StartRegister,float const * pConstantData,UnsignedInt4B Vector4fCount) = 0;
		virtual HResult COM_CALL GetVertexShaderConstantF(UnsignedInt4B StartRegister,float* pConstantData,UnsignedInt4B Vector4fCount) = 0;
		virtual HResult COM_CALL SetVertexShaderConstantI(UnsignedInt4B StartRegister,SignedInt4B const * pConstantData,UnsignedInt4B Vector4iCount) = 0;
		virtual HResult COM_CALL GetVertexShaderConstantI(UnsignedInt4B StartRegister,SignedInt4B* pConstantData,UnsignedInt4B Vector4iCount) = 0;
		virtual HResult COM_CALL SetVertexShaderConstantB(UnsignedInt4B StartRegister,SignedInt4B const * pConstantData,UnsignedInt4B  BoolCount) = 0;
		virtual HResult COM_CALL GetVertexShaderConstantB(UnsignedInt4B StartRegister,SignedInt4B* pConstantData,UnsignedInt4B BoolCount) = 0;
		virtual HResult COM_CALL SetStreamSource(UnsignedInt4B StreamNumber,IDirect3DVertexBuffer9* pStreamData,UnsignedInt4B OffsetInBytes,UnsignedInt4B Stride) = 0;
		virtual HResult COM_CALL GetStreamSource(UnsignedInt4B StreamNumber,IDirect3DVertexBuffer9** ppStreamData,UnsignedInt4B* pOffsetInBytes,UnsignedInt4B* pStride) = 0;
		virtual HResult COM_CALL SetStreamSourceFreq(UnsignedInt4B StreamNumber,UnsignedInt4B Setting) = 0;
		virtual HResult COM_CALL GetStreamSourceFreq(UnsignedInt4B StreamNumber,UnsignedInt4B* pSetting) = 0;
		virtual HResult COM_CALL SetIndices(IDirect3DIndexBuffer9* pIndexData) = 0;
		virtual HResult COM_CALL GetIndices(IDirect3DIndexBuffer9** ppIndexData) = 0;
		virtual HResult COM_CALL CreatePixelShader(UnsignedInt4B const * pFunction,IDirect3DPixelShader9** ppShader) = 0;
		virtual HResult COM_CALL SetPixelShader(IDirect3DPixelShader9* pShader) = 0;
		virtual HResult COM_CALL GetPixelShader(IDirect3DPixelShader9** ppShader) = 0;
		virtual HResult COM_CALL SetPixelShaderConstantF(UnsignedInt4B StartRegister,float const * pConstantData,UnsignedInt4B Vector4fCount) = 0;
		virtual HResult COM_CALL GetPixelShaderConstantF(UnsignedInt4B StartRegister,float* pConstantData,UnsignedInt4B Vector4fCount) = 0;
		virtual HResult COM_CALL SetPixelShaderConstantI(UnsignedInt4B StartRegister,SignedInt4B const * pConstantData,UnsignedInt4B Vector4iCount) = 0;
		virtual HResult COM_CALL GetPixelShaderConstantI(UnsignedInt4B StartRegister,SignedInt4B* pConstantData,UnsignedInt4B Vector4iCount) = 0;
		virtual HResult COM_CALL SetPixelShaderConstantB(UnsignedInt4B StartRegister,SignedInt4B const * pConstantData,UnsignedInt4B  BoolCount) = 0;
		virtual HResult COM_CALL GetPixelShaderConstantB(UnsignedInt4B StartRegister,SignedInt4B* pConstantData,UnsignedInt4B BoolCount) = 0;
		virtual HResult COM_CALL DrawRectPatch(UnsignedInt4B Handle,float const * pNumSegs,D3DRECTPATCH_INFO const * pRectPatchInfo) = 0;
		virtual HResult COM_CALL DrawTriPatch(UnsignedInt4B Handle,float const * pNumSegs,D3DTRIPATCH_INFO const * pTriPatchInfo) = 0;
		virtual HResult COM_CALL DeletePatch(UnsignedInt4B Handle) = 0;
		virtual HResult COM_CALL CreateQuery(D3DQUERYTYPE Type,IDirect3DQuery9** ppQuery) = 0;

#		ifdef D3D_DEBUG_INFO
			D3DDEVICE_CREATION_PARAMETERS	CreationParameters;
			D3DPRESENT_PARAMETERS			PresentParameters;
			D3DDISPLAYMODE					DisplayMode;
			D3DCAPS9						Caps;

			UnsignedInt4B					AvailableTextureMem;
			UnsignedInt4B					SwapChains;
			UnsignedInt4B					Textures;
			UnsignedInt4B					VertexBuffers;
			UnsignedInt4B					IndexBuffers;
			UnsignedInt4B					VertexShaders;
			UnsignedInt4B					PixelShaders;

			D3DVIEWPORT9					Viewport;
			D3DMATRIX						ProjectionMatrix;
			D3DMATRIX						ViewMatrix;
			D3DMATRIX						WorldMatrix;
			D3DMATRIX						TextureMatrices[8];

			UnsignedInt4B					FVF;
			UnsignedInt4B					VertexSize;
			UnsignedInt4B					VertexShaderVersion;
			UnsignedInt4B					PixelShaderVersion;
			SignedInt4B						SoftwareVertexProcessing;

			D3DMATERIAL9					Material;
			D3DLIGHT9						Lights[16];
			SignedInt4B						LightsEnabled[16];

			D3DGAMMARAMP					GammaRamp;
			WinAPI::Rectangle				ScissorRect;
			SignedInt4B						DialogBoxMode;
#		endif
	};


	struct IDirect3DStateBlock9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL Capture() = 0;
		virtual HResult COM_CALL Apply() = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const * CreationCallStack;
#		endif
	};


	struct IDirect3DSwapChain9
		: IUnknown
	{
		virtual HResult COM_CALL Present(WinAPI::Rectangle const * pSourceRect,WinAPI::Rectangle const * pDestRect,WinAPI::WindowHandle hDestWindowOverride,WinAPI::RegionData const * pDirtyRegion,UnsignedInt4B dwFlags) = 0;
		virtual HResult COM_CALL GetFrontBufferData(IDirect3DSurface9* pDestSurface) = 0;
		virtual HResult COM_CALL GetBackBuffer(UnsignedInt4B iBackBuffer,D3DBACKBUFFER_TYPE Type,IDirect3DSurface9** ppBackBuffer) = 0;
		virtual HResult COM_CALL GetRasterStatus(D3DRASTER_STATUS* pRasterStatus) = 0;
		virtual HResult COM_CALL GetDisplayMode(D3DDISPLAYMODE* pMode) = 0;
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL GetPresentParameters(D3DPRESENT_PARAMETERS* pPresentationParameters) = 0;

#		ifdef D3D_DEBUG_INFO
			D3DPRESENT_PARAMETERS	PresentParameters;
			D3DDISPLAYMODE			DisplayMode;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DResource9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL SetPrivateData(GUID const & refguid,void const * pData,UnsignedInt4B SizeOfData,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL GetPrivateData(GUID const & refguid,void* pData,UnsignedInt4B* pSizeOfData) = 0;
		virtual HResult COM_CALL FreePrivateData(GUID const & refguid) = 0;
		virtual UnsignedInt4B COM_CALL SetPriority(UnsignedInt4B PriorityNew) = 0;
		virtual UnsignedInt4B COM_CALL GetPriority() = 0;
		virtual void COM_CALL PreLoad() = 0;
		virtual D3DRESOURCETYPE COM_CALL GetType() = 0;
	};


	struct IDirect3DVertexDeclaration9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL GetDeclaration(D3DVERTEXELEMENT9* pElement,UnsignedInt4B* pNumElements) = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const * CreationCallStack;
#		endif
	};


	struct IDirect3DVertexShader9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL GetFunction(void*,UnsignedInt4B* pSizeOfData) = 0;

#		ifdef D3D_DEBUG_INFO
			UnsignedInt4B			Version;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DPixelShader9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL GetFunction(void*,UnsignedInt4B* pSizeOfData) = 0;

#		ifdef D3D_DEBUG_INFO
			UnsignedInt4B			Version;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DBaseTexture9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL SetPrivateData(GUID const & refguid,void const * pData,UnsignedInt4B SizeOfData,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL GetPrivateData(GUID const & refguid,void* pData,UnsignedInt4B* pSizeOfData) = 0;
		virtual HResult COM_CALL FreePrivateData(GUID const & refguid) = 0;
		virtual UnsignedInt4B COM_CALL SetPriority(UnsignedInt4B PriorityNew) = 0;
		virtual UnsignedInt4B COM_CALL GetPriority() = 0;
		virtual void COM_CALL PreLoad() = 0;
		virtual D3DRESOURCETYPE COM_CALL GetType() = 0;
		virtual UnsignedInt4B COM_CALL SetLOD(UnsignedInt4B LODNew) = 0;
		virtual UnsignedInt4B COM_CALL GetLOD() = 0;
		virtual UnsignedInt4B COM_CALL GetLevelCount() = 0;
		virtual HResult COM_CALL SetAutoGenFilterType(D3DTEXTUREFILTERTYPE FilterType) = 0;
		virtual D3DTEXTUREFILTERTYPE COM_CALL GetAutoGenFilterType() = 0;
		virtual void COM_CALL GenerateMipSubLevels() = 0;
	};


	struct IDirect3DTexture9
		: IDirect3DBaseTexture9
	{
		virtual HResult COM_CALL GetLevelDesc(UnsignedInt4B Level,D3DSURFACE_DESC *pDesc) = 0;
		virtual HResult COM_CALL GetSurfaceLevel(UnsignedInt4B Level,IDirect3DSurface9** ppSurfaceLevel) = 0;
		virtual HResult COM_CALL LockRect(UnsignedInt4B Level,D3DLOCKED_RECT* pLockedRect,WinAPI::Rectangle const * pRect,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL UnlockRect(UnsignedInt4B Level) = 0;
		virtual HResult COM_CALL AddDirtyRect(WinAPI::Rectangle const * pDirtyRect) = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const *	Name;
			UnsignedInt4B			Width;
			UnsignedInt4B			Height;
			UnsignedInt4B			Levels;
			UnsignedInt4B			Usage;
			D3DFORMAT				Format;
			D3DPOOL					Pool;
			UnsignedInt4B			Priority;
			UnsignedInt4B			LOD;
			D3DTEXTUREFILTERTYPE	FilterType;
			UnsignedInt4B			LockCount;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DVolumeTexture9
		: IDirect3DBaseTexture9
	{
		virtual HResult COM_CALL GetLevelDesc(UnsignedInt4B Level,D3DVOLUME_DESC *pDesc) = 0;
		virtual HResult COM_CALL GetVolumeLevel(UnsignedInt4B Level,IDirect3DVolume9** ppVolumeLevel) = 0;
		virtual HResult COM_CALL LockBox(UnsignedInt4B Level,D3DLOCKED_BOX* pLockedVolume,D3DBOX const * pBox,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL UnlockBox(UnsignedInt4B Level) = 0;
		virtual HResult COM_CALL AddDirtyBox(D3DBOX const * pDirtyBox) = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const *	Name;
			UnsignedInt4B			Width;
			UnsignedInt4B			Height;
			UnsignedInt4B			Depth;
			UnsignedInt4B			Levels;
			UnsignedInt4B			Usage;
			D3DFORMAT				Format;
			D3DPOOL					Pool;
			UnsignedInt4B			Priority;
			UnsignedInt4B			LOD;
			D3DTEXTUREFILTERTYPE	FilterType;
			UnsignedInt4B			LockCount;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DCubeTexture9
		: IDirect3DBaseTexture9
	{
		virtual HResult COM_CALL GetLevelDesc(UnsignedInt4B Level,D3DSURFACE_DESC *pDesc) = 0;
		virtual HResult COM_CALL GetCubeMapSurface(D3DCUBEMAP_FACES FaceType,UnsignedInt4B Level,IDirect3DSurface9** ppCubeMapSurface) = 0;
		virtual HResult COM_CALL LockRect(D3DCUBEMAP_FACES FaceType,UnsignedInt4B Level,D3DLOCKED_RECT* pLockedRect,WinAPI::Rectangle const * pRect,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL UnlockRect(D3DCUBEMAP_FACES FaceType,UnsignedInt4B Level) = 0;
		virtual HResult COM_CALL AddDirtyRect(D3DCUBEMAP_FACES FaceType,WinAPI::Rectangle const * pDirtyRect) = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const *	Name;
			UnsignedInt4B			Width;
			UnsignedInt4B			Height;
			UnsignedInt4B			Levels;
			UnsignedInt4B			Usage;
			D3DFORMAT				Format;
			D3DPOOL					Pool;
			UnsignedInt4B			Priority;
			UnsignedInt4B			LOD;
			D3DTEXTUREFILTERTYPE	FilterType;
			UnsignedInt4B			LockCount;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DVertexBuffer9
		: IDirect3DResource9
	{
		virtual HResult COM_CALL Lock(UnsignedInt4B OffsetToLock,UnsignedInt4B SizeToLock,void** ppbData,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL Unlock() = 0;
		virtual HResult COM_CALL GetDesc(D3DVERTEXBUFFER_DESC *pDesc) = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const *	Name;
			UnsignedInt4B			Length;
			UnsignedInt4B			Usage;
			UnsignedInt4B			FVF;
			D3DPOOL					Pool;
			UnsignedInt4B			Priority;
			UnsignedInt4B			LockCount;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DIndexBuffer9
		: IDirect3DResource9
	{
		virtual HResult COM_CALL Lock(UnsignedInt4B OffsetToLock,UnsignedInt4B SizeToLock,void** ppbData,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL Unlock() = 0;
		virtual HResult COM_CALL GetDesc(D3DINDEXBUFFER_DESC *pDesc) = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const *	Name;
			UnsignedInt4B			Length;
			UnsignedInt4B			Usage;
			D3DFORMAT				Format;
			D3DPOOL					Pool;
			UnsignedInt4B			Priority;
			UnsignedInt4B			LockCount;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DSurface9
		: IDirect3DResource9
	{
		virtual HResult COM_CALL GetContainer(GUID const & riid,void** ppContainer) = 0;
		virtual HResult COM_CALL GetDesc(D3DSURFACE_DESC *pDesc) = 0;
		virtual HResult COM_CALL LockRect(D3DLOCKED_RECT* pLockedRect,WinAPI::Rectangle const * pRect,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL UnlockRect() = 0;
		virtual HResult COM_CALL GetDC(WinAPI::DeviceContextHandle *phdc) = 0;
		virtual HResult COM_CALL ReleaseDC(WinAPI::DeviceContextHandle hdc) = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const *	Name;
			UnsignedInt4B			Width;
			UnsignedInt4B			Height;
			UnsignedInt4B			Usage;
			D3DFORMAT				Format;
			D3DPOOL					Pool;
			D3DMULTISAMPLE_TYPE		MultiSampleType;
			UnsignedInt4B			MultiSampleQuality;
			UnsignedInt4B			Priority;
			UnsignedInt4B			LockCount;
			UnsignedInt4B			DCCount;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DVolume9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual HResult COM_CALL SetPrivateData(GUID const & refguid,void const * pData,UnsignedInt4B SizeOfData,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL GetPrivateData(GUID const & refguid,void* pData,UnsignedInt4B* pSizeOfData) = 0;
		virtual HResult COM_CALL FreePrivateData(GUID const & refguid) = 0;
		virtual HResult COM_CALL GetContainer(GUID const & riid,void** ppContainer) = 0;
		virtual HResult COM_CALL GetDesc(D3DVOLUME_DESC * pDesc) = 0;
		virtual HResult COM_CALL LockBox(D3DLOCKED_BOX * pLockedVolume,D3DBOX const * pBox,UnsignedInt4B Flags) = 0;
		virtual HResult COM_CALL UnlockBox() = 0;

#		ifdef D3D_DEBUG_INFO
			NativeCodeUnit const *	Name;
			UnsignedInt4B			Width;
			UnsignedInt4B			Height;
			UnsignedInt4B			Depth;
			UnsignedInt4B			Usage;
			D3DFORMAT				Format;
			D3DPOOL					Pool;
			UnsignedInt4B			LockCount;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};


	struct IDirect3DQuery9
		: IUnknown
	{
		virtual HResult COM_CALL GetDevice(IDirect3DDevice9** ppDevice) = 0;
		virtual D3DQUERYTYPE COM_CALL GetType() = 0;
		virtual UnsignedInt4B COM_CALL GetDataSize() = 0;
		virtual HResult COM_CALL Issue(UnsignedInt4B dwIssueFlags) = 0;
		virtual HResult COM_CALL GetData(void* pData,UnsignedInt4B dwSize,UnsignedInt4B dwGetDataFlags) = 0;

#		ifdef D3D_DEBUG_INFO
			D3DQUERYTYPE			Type;
			UnsignedInt4B			DataSize;
			NativeCodeUnit const *	CreationCallStack;
#		endif
	};



	// Flags for SetPrivateData method on all D3D9 interfaces
	//
	// The passed pointer is an IUnknown ptr. The SizeOfData argument to SetPrivateData must be set to sizeof(IUnknown*).
	//	Direct3D will call AddRef through this pointer and Release when the private data is destroyed. The data will be
	//	destroyed when another SetPrivateData with the same GUID is set, when FreePrivateData is called, or when the D3D9 object
	//	is freed.
	UnsignedInt4B const D3DSPD_IUNKNOWN = 0x00000001;

	// Flags for IDirect3D9::CreateDevice's BehaviorFlags
	namespace D3DCREATE {
		UnsignedInt4B const FPU_PRESERVE				= 0x00000002;
		UnsignedInt4B const MULTITHREADED				= 0x00000004;

		UnsignedInt4B const PUREDEVICE					= 0x00000010;
		UnsignedInt4B const SOFTWARE_VERTEXPROCESSING	= 0x00000020;
		UnsignedInt4B const HARDWARE_VERTEXPROCESSING	= 0x00000040;
		UnsignedInt4B const MIXED_VERTEXPROCESSING		= 0x00000080;

		UnsignedInt4B const DISABLE_DRIVER_MANAGEMENT	= 0x00000100;
		UnsignedInt4B const ADAPTERGROUP_DEVICE			= 0x00000200;
		UnsignedInt4B const DISABLE_DRIVER_MANAGEMENT_EX= 0x00000400;

		// This flag causes the D3D runtime not to alter the focus window in any way. Use with caution- the burden of supporting
		//	focus management events (alt-tab, etc.) falls on the application, and appropriate responses (switching display mode,
		//	etc.) should be coded.
		UnsignedInt4B const NOWINDOWCHANGES				= 0x00000800;
	}

	// Parameter for IDirect3D9::CreateDevice's Adapter argument
	UnsignedInt4B const D3DADAPTER_DEFAULT = 0;

	// Flags for IDirect3D9::EnumAdapters
	// The D3DENUM_WHQL_LEVEL value has been retired for 9Ex and future versions, but it needs to be defined here for
	//	compatibility with DX9 and earlier versions. See the DirectX SDK for sample code on discovering driver signatures.
	UnsignedInt4B const D3DENUM_WHQL_LEVEL = 0x00000002;

	// Flags for IDirect3DDevice9::SetGammaRamp
	namespace D3DSGR {
		UnsignedInt4B const NO_CALIBRATION	= 0x00000000;
		UnsignedInt4B const CALIBRATE		= 0x00000001;
	}

	// Flags for IDirect3DDevice9::SetCursorPosition
	namespace D3DCURSOR {
		UnsignedInt4B const IMMEDIATE_UPDATE = 0x00000001;
	}

	// Flags for IDirect3DSwapChain9::Present
	namespace D3DPRESENT {
		UnsignedInt4B const BACK_BUFFERS_MAX	= 3u; // Maximum number of back-buffers supported in DX9
		UnsignedInt4B const DONOTWAIT			= 0x00000001;
		UnsignedInt4B const LINEAR_CONTENT		= 0x00000002;
	}

	namespace D3DOK {
		HResult const OK		= 0;
		HResult const NOAUTOGEN	= HResult(0x08760000 | 2159);
	}

	namespace D3DERR {
		auto const WRONGTEXTUREFORMAT			= HResult(0x88760000 | 2072);
		auto const UNSUPPORTEDCOLOROPERATION	= HResult(0x88760000 | 2073);
		auto const UNSUPPORTEDCOLORARG			= HResult(0x88760000 | 2074);
		auto const UNSUPPORTEDALPHAOPERATION	= HResult(0x88760000 | 2075);
		auto const UNSUPPORTEDALPHAARG			= HResult(0x88760000 | 2076);
		auto const TOOMANYOPERATIONS			= HResult(0x88760000 | 2077);
		auto const CONFLICTINGTEXTUREFILTER		= HResult(0x88760000 | 2078);
		auto const UNSUPPORTEDFACTORVALUE		= HResult(0x88760000 | 2079);
		auto const CONFLICTINGRENDERSTATE		= HResult(0x88760000 | 2081);
		auto const UNSUPPORTEDTEXTUREFILTER		= HResult(0x88760000 | 2082);
		auto const CONFLICTINGTEXTUREPALETTE	= HResult(0x88760000 | 2086);
		auto const DRIVERINTERNALERROR			= HResult(0x88760000 | 2087);
		auto const NOTFOUND						= HResult(0x88760000 | 2150);
		auto const MOREDATA						= HResult(0x88760000 | 2151);
		auto const DEVICELOST					= HResult(0x88760000 | 2152);
		auto const DEVICENOTRESET				= HResult(0x88760000 | 2153);
		auto const NOTAVAILABLE					= HResult(0x88760000 | 2154);
		auto const OUTOFVIDEOMEMORY				= HResult(0x88760000 |  380);
		auto const INVALIDDEVICE				= HResult(0x88760000 | 2155);
		auto const INVALIDCALL					= HResult(0x88760000 | 2156);
		auto const DRIVERINVALIDCALL			= HResult(0x88760000 | 2157);
		auto const WASSTILLDRAWING				= HResult(0x88760000 |  540);
	}


} // extern "C"