/* The parts of the DirectX 9 SDK's d3d9.h that the game uses. The methods are in the SDK's order; the ones the game doesn't call have no parameters
   here. The SDK's interfaces are IDirect3D9, IDirect3DDevice9 and so on. A D3D_BUFFER is a vertex or an index buffer: their methods are the same. */
#ifndef D3D9_H
#define D3D9_H

typedef struct D3D_OBJECT D3D_OBJECT;
typedef struct D3D_DEVICE D3D_DEVICE;
typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct D3D_TEXTURE D3D_TEXTURE;
typedef struct D3D_CUBE_TEXTURE D3D_CUBE_TEXTURE;
typedef struct D3D_SURFACE D3D_SURFACE;
typedef struct D3D_SHADER D3D_SHADER;
typedef struct D3D_QUERY D3D_QUERY;

typedef struct
{
	int DeviceType;
	unsigned int AdapterOrdinal;
	unsigned int Caps;
	unsigned int Caps2;
	unsigned int Caps3;
	unsigned int PresentationIntervals;
	unsigned int CursorCaps;
	unsigned int DevCaps;
	unsigned int PrimitiveMiscCaps;
	unsigned int RasterCaps;
	unsigned int ZCmpCaps;
	unsigned int SrcBlendCaps;
	unsigned int DestBlendCaps;
	unsigned int AlphaCmpCaps;
	unsigned int ShadeCaps;
	unsigned int TextureCaps;
	unsigned int TextureFilterCaps;
	unsigned int CubeTextureFilterCaps;
	unsigned int VolumeTextureFilterCaps;
	unsigned int TextureAddressCaps;
	unsigned int VolumeTextureAddressCaps;
	unsigned int LineCaps;
	unsigned int MaxTextureWidth;
	unsigned int MaxTextureHeight;
	unsigned int MaxVolumeExtent;
	unsigned int MaxTextureRepeat;
	unsigned int MaxTextureAspectRatio;
	unsigned int MaxAnisotropy;
	float MaxVertexW;
	float GuardBandLeft;
	float GuardBandTop;
	float GuardBandRight;
	float GuardBandBottom;
	float ExtentsAdjust;
	unsigned int StencilCaps;
	unsigned int FVFCaps;
	unsigned int TextureOpCaps;
	unsigned int MaxTextureBlendStages;
	unsigned int MaxSimultaneousTextures;
	unsigned int VertexProcessingCaps;
	unsigned int MaxActiveLights;
	unsigned int MaxUserClipPlanes;
	unsigned int MaxVertexBlendMatrices;
	unsigned int MaxVertexBlendMatrixIndex;
	float MaxPointSize;
	unsigned int MaxPrimitiveCount;
	unsigned int MaxVertexIndex;
	unsigned int MaxStreams;
	unsigned int MaxStreamStride;
	unsigned int VertexShaderVersion;
	unsigned int MaxVertexShaderConst;
	unsigned int PixelShaderVersion;
	float PixelShader1xMaxValue;
	unsigned int DevCaps2;
	float MaxNpatchTessellationLevel;
	unsigned int Reserved5;
	unsigned int MasterAdapterOrdinal;
	unsigned int AdapterOrdinalInGroup;
	unsigned int NumberOfAdaptersInGroup;
	unsigned int DeclTypes;
	unsigned int NumSimultaneousRTs;
	unsigned int StretchRectFilterCaps;
	unsigned int VS20Caps[4];
	unsigned int PS20Caps[5];
	unsigned int VertexTextureFilterCaps;
	unsigned int MaxVShaderInstructionsExecuted;
	unsigned int MaxPShaderInstructionsExecuted;
	unsigned int MaxVertexShader30InstructionSlots;
	unsigned int MaxPixelShader30InstructionSlots;
} D3DCAPS9;

typedef struct
{
	unsigned int Width;
	unsigned int Height;
	unsigned int RefreshRate;
	int Format;
} D3DDISPLAYMODE;

typedef struct
{
	char Driver[512];
	char Description[512];
	char DeviceName[32];
	unsigned int DriverVersion[2];
	unsigned int VendorId;
	unsigned int DeviceId;
	unsigned int SubSysId;
	unsigned int Revision;
	unsigned char DeviceIdentifier[16];
	unsigned int WHQLLevel;
} D3DADAPTER_IDENTIFIER9;

typedef struct
{
	unsigned int BackBufferWidth;
	unsigned int BackBufferHeight;
	int BackBufferFormat;
	unsigned int BackBufferCount;
	int MultiSampleType;
	unsigned int MultiSampleQuality;
	int SwapEffect;
	void *hDeviceWindow;
	int Windowed;
	int EnableAutoDepthStencil;
	int AutoDepthStencilFormat;
	unsigned int Flags;
	unsigned int FullScreen_RefreshRateInHz;
	unsigned int PresentationInterval;
} D3DPRESENT_PARAMETERS;

typedef struct
{
	unsigned long X;
	unsigned long Y;
	unsigned long Width;
	unsigned long Height;
	float MinZ;
	float MaxZ;
} D3DVIEWPORT9;

typedef struct
{
	int Pitch;
	unsigned char *pBits;
} D3DLOCKED_RECT;

typedef struct
{
	int Format;
	int Type;
	unsigned int Usage;
	int Pool;
	int MultiSampleType;
	unsigned int MultiSampleQuality;
	unsigned int Width;
	unsigned int Height;
} D3DSURFACE_DESC;

typedef struct
{
	unsigned short Stream;
	unsigned short Offset;
	unsigned char Type;
	unsigned char Method;
	unsigned char Usage;
	unsigned char UsageIndex;
} D3DVERTEXELEMENT9;

typedef struct
{
	float r;
	float g;
	float b;
	float a;
} D3DCOLORVALUE;

#ifndef D3DVECTOR_DEFINED
#define D3DVECTOR_DEFINED
typedef struct
{
	float x;
	float y;
	float z;
} D3DVECTOR;
#endif

typedef struct
{
	D3DCOLORVALUE Diffuse;
	D3DCOLORVALUE Ambient;
	D3DCOLORVALUE Specular;
	D3DCOLORVALUE Emissive;
	float Power;
} D3DMATERIAL9;

typedef struct
{
	int Type;
	D3DCOLORVALUE Diffuse;
	D3DCOLORVALUE Specular;
	D3DCOLORVALUE Ambient;
	D3DVECTOR Position;
	D3DVECTOR Direction;
	float Range;
	float Falloff;
	float Attenuation0;
	float Attenuation1;
	float Attenuation2;
	float Theta;
	float Phi;
} D3DLIGHT9;

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	long (__stdcall *Release)(D3D_OBJECT *d3d);
	void *RegisterSoftwareDevice;
	int (__stdcall *GetAdapterCount)(D3D_OBJECT *d3d);
	long (__stdcall *GetAdapterIdentifier)(D3D_OBJECT *d3d, int adapter, int flags, D3DADAPTER_IDENTIFIER9 *identifier);
	int (__stdcall *GetAdapterModeCount)(D3D_OBJECT *d3d, int adapter, int format);
	long (__stdcall *EnumAdapterModes)(D3D_OBJECT *d3d, int adapter, int format, int mode, D3DDISPLAYMODE *display_mode);
	long (__stdcall *GetAdapterDisplayMode)(D3D_OBJECT *d3d, int adapter, D3DDISPLAYMODE *mode);
	long (__stdcall *CheckDeviceType)(D3D_OBJECT *d3d, int adapter, int device_type, int display_format, int back_buffer_format, int windowed);
	long (__stdcall *CheckDeviceFormat)(D3D_OBJECT *d3d, int adapter, int device_type, int adapter_format, int usage, int resource_type, int format);
	void *CheckDeviceMultiSampleType;
	long (__stdcall *CheckDepthStencilMatch)(D3D_OBJECT *d3d, int adapter, int device_type, int adapter_format, int target_format, int depth_format);
	void *CheckDeviceFormatConversion;
	long (__stdcall *GetDeviceCaps)(D3D_OBJECT *d3d, int adapter, int device_type, D3DCAPS9 *caps);
	void *GetAdapterMonitor;
	long (__stdcall *CreateDevice)(D3D_OBJECT *d3d, int adapter, int type, void *window, int flags, D3DPRESENT_PARAMETERS *present, D3D_DEVICE **device);
} D3D_OBJECT_VTBL;

struct D3D_OBJECT
{
	D3D_OBJECT_VTBL *lpVtbl;
};

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	unsigned long (__stdcall *Release)(D3D_DEVICE *device);
	long (__stdcall *TestCooperativeLevel)(D3D_DEVICE *device);
	void *GetAvailableTextureMem;
	void *EvictManagedResources;
	void *GetDirect3D;
	long (__stdcall *GetDeviceCaps)(D3D_DEVICE *device, D3DCAPS9 *caps);
	void *GetDisplayMode;
	void *GetCreationParameters;
	void *SetCursorProperties;
	void *SetCursorPosition;
	void *ShowCursor;
	void *CreateAdditionalSwapChain;
	void *GetSwapChain;
	void *GetNumberOfSwapChains;
	long (__stdcall *Reset)(D3D_DEVICE *device, D3DPRESENT_PARAMETERS *present);
	long (__stdcall *Present)(D3D_DEVICE *device, void *source, void *destination, void *window, void *region);
	long (__stdcall *GetBackBuffer)(D3D_DEVICE *device, int swap_chain, int index, int type, void *surface);
	void *GetRasterStatus;
	void *SetDialogBoxMode;
	void (__stdcall *SetGammaRamp)(D3D_DEVICE *device, int swap_chain, int flags, void *ramp);
	void *GetGammaRamp;
	long (__stdcall *CreateTexture)(D3D_DEVICE *device, int width, int height, int levels, int usage, int format, int pool, void *texture, void *handle);
	void *CreateVolumeTexture;
	long (__stdcall *CreateCubeTexture)(D3D_DEVICE *device, int size, int levels, int usage, int format, int pool, void *texture, void *handle);
	long (__stdcall *CreateVertexBuffer)(D3D_DEVICE *device, int length, int usage, int fvf, int pool, D3D_BUFFER **buffer, void *handle);
	long (__stdcall *CreateIndexBuffer)(D3D_DEVICE *device, int length, int usage, int format, int pool, D3D_BUFFER **buffer, void *handle);
	long (__stdcall *CreateRenderTarget)(D3D_DEVICE *device, int width, int height, int format, int multisample, int quality, int lockable, void *surface,
		void *handle);
	long (__stdcall *CreateDepthStencilSurface)(D3D_DEVICE *device, int width, int height, int format, int multisample, int quality, int discard,
		void *surface, void *handle);
	void *UpdateSurface;
	void *UpdateTexture;
	void *GetRenderTargetData;
	long (__stdcall *GetFrontBufferData)(D3D_DEVICE *device, int swap_chain, D3D_SURFACE *surface);
	void *StretchRect;
	void *ColorFill;
	long (__stdcall *CreateOffscreenPlainSurface)(D3D_DEVICE *device, int width, int height, int format, int pool, D3D_SURFACE **surface, void *handle);
	long (__stdcall *SetRenderTarget)(D3D_DEVICE *device, int index, void *surface);
	long (__stdcall *GetRenderTarget)(D3D_DEVICE *device, int index, void *surface);
	long (__stdcall *SetDepthStencilSurface)(D3D_DEVICE *device, void *surface);
	long (__stdcall *GetDepthStencilSurface)(D3D_DEVICE *device, void *surface);
	long (__stdcall *BeginScene)(D3D_DEVICE *device);
	long (__stdcall *EndScene)(D3D_DEVICE *device);
	long (__stdcall *Clear)(D3D_DEVICE *device, unsigned long count, void *rectangles, unsigned long flags, unsigned long colour, float z,
		unsigned long stencil);
	long (__stdcall *SetTransform)(D3D_DEVICE *device, int state, void *matrix);
	void *GetTransform;
	void *MultiplyTransform;
	long (__stdcall *SetViewport)(D3D_DEVICE *device, D3DVIEWPORT9 *viewport);
	void *GetViewport;
	long (__stdcall *SetMaterial)(D3D_DEVICE *device, D3DMATERIAL9 *material);
	void *GetMaterial;
	long (__stdcall *SetLight)(D3D_DEVICE *device, int index, D3DLIGHT9 *light);
	void *GetLight;
	long (__stdcall *LightEnable)(D3D_DEVICE *device, unsigned long index, int enable);
	void *GetLightEnable;
	void *SetClipPlane;
	void *GetClipPlane;
	long (__stdcall *SetRenderState)(D3D_DEVICE *device, int state, unsigned long value);
	long (__stdcall *GetRenderState)(D3D_DEVICE *device, int state, unsigned long *value);
	void *CreateStateBlock;
	void *BeginStateBlock;
	void *EndStateBlock;
	void *SetClipStatus;
	void *GetClipStatus;
	void *GetTexture;
	long (__stdcall *SetTexture)(D3D_DEVICE *device, unsigned long stage, void *texture);
	long (__stdcall *GetTextureStageState)(D3D_DEVICE *device, unsigned long stage, int state, unsigned long *value);
	long (__stdcall *SetTextureStageState)(D3D_DEVICE *device, unsigned long stage, int state, unsigned long value);
	void *GetSamplerState;
	long (__stdcall *SetSamplerState)(D3D_DEVICE *device, unsigned long stage, int state, unsigned long value);
	long (__stdcall *ValidateDevice)(D3D_DEVICE *device, unsigned long *number_of_passes);
	long (__stdcall *SetPaletteEntries)(D3D_DEVICE *device, unsigned int palette, void *entries);
	void *GetPaletteEntries;
	long (__stdcall *SetCurrentTexturePalette)(D3D_DEVICE *device, unsigned int palette);
	void *GetCurrentTexturePalette;
	void *SetScissorRect;
	void *GetScissorRect;
	long (__stdcall *SetSoftwareVertexProcessing)(D3D_DEVICE *device, int software);
	void *GetSoftwareVertexProcessing;
	void *SetNPatchMode;
	void *GetNPatchMode;
	long (__stdcall *DrawPrimitive)(D3D_DEVICE *device, int type, int first_vertex, int number_of_primitives);
	long (__stdcall *DrawIndexedPrimitive)(D3D_DEVICE *device, int type, int base_vertex, int first_vertex, int number_of_vertices, int first_index,
		int number_of_primitives);
	long (__stdcall *DrawPrimitiveUP)(D3D_DEVICE *device, int type, unsigned int number_of_primitives, void *vertices, unsigned int vertex_size);
	void *DrawIndexedPrimitiveUP;
	void *ProcessVertices;
	long (__stdcall *CreateVertexDeclaration)(D3D_DEVICE *device, D3DVERTEXELEMENT9 *elements, void **declaration);
	long (__stdcall *SetVertexDeclaration)(D3D_DEVICE *device, void *declaration);
	void *GetVertexDeclaration;
	long (__stdcall *SetFVF)(D3D_DEVICE *device, unsigned long format);
	void *GetFVF;
	long (__stdcall *CreateVertexShader)(D3D_DEVICE *device, void *function, void **shader);
	long (__stdcall *SetVertexShader)(D3D_DEVICE *device, void *shader);
	void *GetVertexShader;
	long (__stdcall *SetVertexShaderConstantF)(D3D_DEVICE *device, int first, void *constants, int count);
	long (__stdcall *GetVertexShaderConstantF)(D3D_DEVICE *device, int first, void *constants, int count);
	void *SetVertexShaderConstantI;
	void *GetVertexShaderConstantI;
	void *SetVertexShaderConstantB;
	void *GetVertexShaderConstantB;
	long (__stdcall *SetStreamSource)(D3D_DEVICE *device, unsigned long stream, D3D_BUFFER *buffer, unsigned long offset, unsigned long stride);
	void *GetStreamSource;
	void *SetStreamSourceFreq;
	void *GetStreamSourceFreq;
	long (__stdcall *SetIndices)(D3D_DEVICE *device, D3D_BUFFER *indices);
	void *GetIndices;
	long (__stdcall *CreatePixelShader)(D3D_DEVICE *device, void *function, void **shader);
	long (__stdcall *SetPixelShader)(D3D_DEVICE *device, void *shader);
	void *GetPixelShader;
	long (__stdcall *SetPixelShaderConstantF)(D3D_DEVICE *device, int first, void *constants, int count);
	void *GetPixelShaderConstantF;
	void *SetPixelShaderConstantI;
	void *GetPixelShaderConstantI;
	void *SetPixelShaderConstantB;
	void *GetPixelShaderConstantB;
	void *DrawRectPatch;
	void *DrawTriPatch;
	void *DeletePatch;
	long (__stdcall *CreateQuery)(D3D_DEVICE *device, int type, D3D_QUERY **query);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	unsigned long (__stdcall *Release)(D3D_BUFFER *buffer);
	void *GetDevice;
	void *SetPrivateData;
	void *GetPrivateData;
	void *FreePrivateData;
	void *SetPriority;
	void *GetPriority;
	void (__stdcall *PreLoad)(D3D_BUFFER *buffer);
	void *GetType;
	long (__stdcall *Lock)(D3D_BUFFER *buffer, int offset, int size, void **data, int flags);
	long (__stdcall *Unlock)(D3D_BUFFER *buffer);
	void *GetDesc;
} D3D_BUFFER_VTBL;

struct D3D_BUFFER
{
	D3D_BUFFER_VTBL *lpVtbl;
};

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	long (__stdcall *Release)(D3D_TEXTURE *texture);
	void *GetDevice;
	void *SetPrivateData;
	void *GetPrivateData;
	void *FreePrivateData;
	void *SetPriority;
	void *GetPriority;
	void (__stdcall *PreLoad)(D3D_TEXTURE *texture);
	void *GetType;
	void *SetLOD;
	void *GetLOD;
	void *GetLevelCount;
	void *SetAutoGenFilterType;
	void *GetAutoGenFilterType;
	void *GenerateMipSubLevels;
	void *GetLevelDesc;
	long (__stdcall *GetSurfaceLevel)(D3D_TEXTURE *texture, unsigned int level, void *surface);
	long (__stdcall *LockRect)(D3D_TEXTURE *texture, int level, D3DLOCKED_RECT *locked, void *rectangle, int flags);
	long (__stdcall *UnlockRect)(D3D_TEXTURE *texture, int level);
	void *AddDirtyRect;
} D3D_TEXTURE_VTBL;

struct D3D_TEXTURE
{
	D3D_TEXTURE_VTBL *lpVtbl;
};

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	void *Release;
	void *GetDevice;
	void *SetPrivateData;
	void *GetPrivateData;
	void *FreePrivateData;
	void *SetPriority;
	void *GetPriority;
	void *PreLoad;
	void *GetType;
	void *SetLOD;
	void *GetLOD;
	void *GetLevelCount;
	void *SetAutoGenFilterType;
	void *GetAutoGenFilterType;
	void *GenerateMipSubLevels;
	void *GetLevelDesc;
	void *GetCubeMapSurface;
	long (__stdcall *LockRect)(D3D_CUBE_TEXTURE *texture, int face, int level, D3DLOCKED_RECT *locked, void *rectangle, int flags);
	long (__stdcall *UnlockRect)(D3D_CUBE_TEXTURE *texture, int face, int level);
	void *AddDirtyRect;
} D3D_CUBE_TEXTURE_VTBL;

struct D3D_CUBE_TEXTURE
{
	D3D_CUBE_TEXTURE_VTBL *lpVtbl;
};

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	void *Release;
	void *GetDevice;
	void *SetPrivateData;
	void *GetPrivateData;
	void *FreePrivateData;
	void *SetPriority;
	void *GetPriority;
	void *PreLoad;
	void *GetType;
	void *GetContainer;
	long (__stdcall *GetDesc)(D3D_SURFACE *surface, D3DSURFACE_DESC *description);
	long (__stdcall *LockRect)(D3D_SURFACE *surface, D3DLOCKED_RECT *locked, void *rectangle, int flags);
	long (__stdcall *UnlockRect)(D3D_SURFACE *surface);
	void *GetDC;
	void *ReleaseDC;
} D3D_SURFACE_VTBL;

struct D3D_SURFACE
{
	D3D_SURFACE_VTBL *lpVtbl;
};

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	unsigned long (__stdcall *Release)(D3D_SHADER *shader);
	void *GetDevice;
	void *GetFunction;
} D3D_SHADER_VTBL;

struct D3D_SHADER
{
	D3D_SHADER_VTBL *lpVtbl;
};

typedef struct
{
	void *QueryInterface;
	void *AddRef;
	unsigned long (__stdcall *Release)(D3D_QUERY *query);
	void *GetDevice;
	void *GetType;
	void *GetDataSize;
	long (__stdcall *Issue)(D3D_QUERY *query, int flags);
	long (__stdcall *GetData)(D3D_QUERY *query, void *data, int size, int flags);
} D3D_QUERY_VTBL;

struct D3D_QUERY
{
	D3D_QUERY_VTBL *lpVtbl;
};

#endif
