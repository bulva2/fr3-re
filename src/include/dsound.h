/* The parts of DirectSound 8's dsound.h that are used (the SDK's header isn't in the repository). */
#ifndef DSOUND_H
#define DSOUND_H

#include <objbase.h>
#include <mmreg.h>

typedef struct IDirectSound8 IDirectSound8;
typedef struct IDirectSoundBuffer8 IDirectSoundBuffer8;
typedef struct IDirectSoundBuffer8 IDirectSoundBuffer;
typedef struct IDirectSound3DListener8 IDirectSound3DListener8;
typedef struct IDirectSound3DBuffer8 IDirectSound3DBuffer8;

#define DSSCL_PRIORITY 2

#define DSBCAPS_PRIMARYBUFFER 0x00000001
#define DSBCAPS_LOCHARDWARE 0x00000004
#define DSBCAPS_CTRL3D 0x00000010
#define DSBCAPS_CTRLFREQUENCY 0x00000020
#define DSBCAPS_CTRLPAN 0x00000040
#define DSBCAPS_CTRLVOLUME 0x00000080
#define DSBCAPS_CTRLFX 0x00000200
#define DSBCAPS_LOCDEFER 0x00040000

#define DSBVOLUME_MIN (-10000)
#define DSBVOLUME_MAX 0
#define DSBPLAY_LOOPING 1
#define DSBSTATUS_PLAYING 1
#define DSBLOCK_ENTIREBUFFER 2

#define DS3D_IMMEDIATE 0
#define DS3D_DEFERRED 1
#define DS3DMODE_HEADRELATIVE 1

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
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwMinSecondarySampleRate;
	DWORD dwMaxSecondarySampleRate;
	DWORD dwPrimaryBuffers;
	DWORD dwMaxHwMixingAllBuffers;
	DWORD dwMaxHwMixingStaticBuffers;
	DWORD dwMaxHwMixingStreamingBuffers;
	DWORD dwFreeHwMixingAllBuffers;
	DWORD dwFreeHwMixingStaticBuffers;
	DWORD dwFreeHwMixingStreamingBuffers;
	DWORD dwMaxHw3DAllBuffers;
	DWORD dwMaxHw3DStaticBuffers;
	DWORD dwMaxHw3DStreamingBuffers;
	DWORD dwFreeHw3DAllBuffers;
	DWORD dwFreeHw3DStaticBuffers;
	DWORD dwFreeHw3DStreamingBuffers;
	DWORD dwTotalHwMemBytes;
	DWORD dwFreeHwMemBytes;
	DWORD dwMaxContigFreeHwMemBytes;
	DWORD dwUnlockTransferRateHwBuffers;
	DWORD dwPlayCpuOverheadSwBuffers;
	DWORD dwReserved1;
	DWORD dwReserved2;
} DSCAPS;

typedef struct
{
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwBufferBytes;
	DWORD dwReserved;
	WAVEFORMATEX *lpwfxFormat;
	GUID guid3DAlgorithm;
} DSBUFFERDESC;

typedef struct
{
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwBufferBytes;
	DWORD dwUnlockTransferRate;
	DWORD dwPlayCpuOverhead;
} DSBCAPS;

typedef struct
{
	DWORD dwSize;
	DWORD dwFlags;
	GUID guidDSFXClass;
	DWORD dwReserved1;
	DWORD dwReserved2;
} DSEFFECTDESC;

typedef struct
{
	DWORD dwSize;
	D3DVECTOR vPosition;
	D3DVECTOR vVelocity;
	DWORD dwInsideConeAngle;
	DWORD dwOutsideConeAngle;
	D3DVECTOR vConeOrientation;
	LONG lConeOutsideVolume;
	float flMinDistance;
	float flMaxDistance;
	DWORD dwMode;
} DS3DBUFFER;

typedef struct
{
	float fWetDryMix;
	float fFeedback;
	float fLeftDelay;
	float fRightDelay;
	LONG lPanDelay;
} DSFXEcho;

typedef struct
{
	float fGain;
	float fEdge;
	float fPostEQCenterFrequency;
	float fPostEQBandwidth;
	float fPreLowpassCutoff;
} DSFXDistortion;

typedef struct
{
	LONG lRoom;
	LONG lRoomHF;
	float flRoomRolloffFactor;
	float flDecayTime;
	float flDecayHFRatio;
	LONG lReflections;
	float flReflectionsDelay;
	LONG lReverb;
	float flReverbDelay;
	float flDiffusion;
	float flDensity;
	float flHFReference;
} DSFXI3DL2Reverb;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectSound8 *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectSound8 *self);
	ULONG (__stdcall *Release)(IDirectSound8 *self);
	HRESULT (__stdcall *CreateSoundBuffer)(IDirectSound8 *self, const DSBUFFERDESC *desc, IDirectSoundBuffer **buffer,
		IUnknown *outer);
	HRESULT (__stdcall *GetCaps)(IDirectSound8 *self, DSCAPS *caps);
	HRESULT (__stdcall *DuplicateSoundBuffer)(IDirectSound8 *self, IDirectSoundBuffer *original,
		IDirectSoundBuffer **duplicate);
	HRESULT (__stdcall *SetCooperativeLevel)(IDirectSound8 *self, HWND hwnd, DWORD level);
} IDirectSound8Vtbl;

struct IDirectSound8
{
	const IDirectSound8Vtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectSound3DListener8 *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectSound3DListener8 *self);
	ULONG (__stdcall *Release)(IDirectSound3DListener8 *self);
	HRESULT (__stdcall *GetAllParameters)(IDirectSound3DListener8 *self, void *parameters);
	HRESULT (__stdcall *GetDistanceFactor)(IDirectSound3DListener8 *self, float *factor);
	HRESULT (__stdcall *GetDopplerFactor)(IDirectSound3DListener8 *self, float *factor);
	HRESULT (__stdcall *GetOrientation)(IDirectSound3DListener8 *self, D3DVECTOR *front, D3DVECTOR *top);
	HRESULT (__stdcall *GetPosition)(IDirectSound3DListener8 *self, D3DVECTOR *position);
	HRESULT (__stdcall *GetRolloffFactor)(IDirectSound3DListener8 *self, float *factor);
	HRESULT (__stdcall *GetVelocity)(IDirectSound3DListener8 *self, D3DVECTOR *velocity);
	HRESULT (__stdcall *SetAllParameters)(IDirectSound3DListener8 *self, const void *parameters, DWORD apply);
	HRESULT (__stdcall *SetDistanceFactor)(IDirectSound3DListener8 *self, float factor, DWORD apply);
	HRESULT (__stdcall *SetDopplerFactor)(IDirectSound3DListener8 *self, float factor, DWORD apply);
	HRESULT (__stdcall *SetOrientation)(IDirectSound3DListener8 *self, float front_x, float front_y, float front_z,
		float top_x, float top_y, float top_z, DWORD apply);
	HRESULT (__stdcall *SetPosition)(IDirectSound3DListener8 *self, float x, float y, float z, DWORD apply);
	HRESULT (__stdcall *SetRolloffFactor)(IDirectSound3DListener8 *self, float factor, DWORD apply);
	HRESULT (__stdcall *SetVelocity)(IDirectSound3DListener8 *self, float x, float y, float z, DWORD apply);
	HRESULT (__stdcall *CommitDeferredSettings)(IDirectSound3DListener8 *self);
} IDirectSound3DListener8Vtbl;

struct IDirectSound3DListener8
{
	const IDirectSound3DListener8Vtbl *lpVtbl;
};

/* The effect objects of a buffer: only the parameters are used, with the same functions in each. */
#define DECLARE_EFFECT_INTERFACE(name, parameters_type) \
	typedef struct name name; \
	typedef struct \
	{ \
		HRESULT (__stdcall *QueryInterface)(name *self, const GUID *iid, void **object); \
		ULONG (__stdcall *AddRef)(name *self); \
		ULONG (__stdcall *Release)(name *self); \
		HRESULT (__stdcall *SetAllParameters)(name *self, const parameters_type *parameters); \
		HRESULT (__stdcall *GetAllParameters)(name *self, parameters_type *parameters); \
	} name##Vtbl; \
	struct name \
	{ \
		const name##Vtbl *lpVtbl; \
	}

DECLARE_EFFECT_INTERFACE(IDirectSoundFXEcho8, DSFXEcho);
DECLARE_EFFECT_INTERFACE(IDirectSoundFXDistortion8, DSFXDistortion);
DECLARE_EFFECT_INTERFACE(IDirectSoundFXI3DL2Reverb8, DSFXI3DL2Reverb);

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectSoundBuffer8 *self, const void *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectSoundBuffer8 *self);
	ULONG (__stdcall *Release)(IDirectSoundBuffer8 *self);
	HRESULT (__stdcall *GetCaps)(IDirectSoundBuffer8 *self, void *caps);
	HRESULT (__stdcall *GetCurrentPosition)(IDirectSoundBuffer8 *self, DWORD *play, DWORD *write);
	HRESULT (__stdcall *GetFormat)(IDirectSoundBuffer8 *self, void *format, DWORD size, DWORD *written);
	HRESULT (__stdcall *GetVolume)(IDirectSoundBuffer8 *self, LONG *volume);
	HRESULT (__stdcall *GetPan)(IDirectSoundBuffer8 *self, LONG *pan);
	HRESULT (__stdcall *GetFrequency)(IDirectSoundBuffer8 *self, DWORD *frequency);
	HRESULT (__stdcall *GetStatus)(IDirectSoundBuffer8 *self, DWORD *status);
	HRESULT (__stdcall *Initialize)(IDirectSoundBuffer8 *self, void *direct_sound, const void *desc);
	HRESULT (__stdcall *Lock)(IDirectSoundBuffer8 *self, DWORD offset, DWORD size, void **data1, DWORD *size1, void **data2,
		DWORD *size2, DWORD flags);
	HRESULT (__stdcall *Play)(IDirectSoundBuffer8 *self, DWORD reserved, DWORD priority, DWORD flags);
	HRESULT (__stdcall *SetCurrentPosition)(IDirectSoundBuffer8 *self, DWORD position);
	HRESULT (__stdcall *SetFormat)(IDirectSoundBuffer8 *self, const void *format);
	HRESULT (__stdcall *SetVolume)(IDirectSoundBuffer8 *self, LONG volume);
	HRESULT (__stdcall *SetPan)(IDirectSoundBuffer8 *self, LONG pan);
	HRESULT (__stdcall *SetFrequency)(IDirectSoundBuffer8 *self, DWORD frequency);
	HRESULT (__stdcall *Stop)(IDirectSoundBuffer8 *self);
	HRESULT (__stdcall *Unlock)(IDirectSoundBuffer8 *self, void *data1, DWORD size1, void *data2, DWORD size2);
	HRESULT (__stdcall *Restore)(IDirectSoundBuffer8 *self);
	HRESULT (__stdcall *SetFX)(IDirectSoundBuffer8 *self, DWORD count, void *effects, DWORD *results);
	HRESULT (__stdcall *AcquireResources)(IDirectSoundBuffer8 *self, DWORD flags, DWORD count, DWORD *results);
	HRESULT (__stdcall *GetObjectInPath)(IDirectSoundBuffer8 *self, const void *object, DWORD index, const void *iid,
		void **result);
} IDirectSoundBuffer8Vtbl;

struct IDirectSoundBuffer8
{
	const IDirectSoundBuffer8Vtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectSound3DBuffer8 *self, const void *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectSound3DBuffer8 *self);
	ULONG (__stdcall *Release)(IDirectSound3DBuffer8 *self);
	HRESULT (__stdcall *GetAllParameters)(IDirectSound3DBuffer8 *self, DS3DBUFFER *parameters);
	HRESULT (__stdcall *GetConeAngles)(IDirectSound3DBuffer8 *self, DWORD *inside, DWORD *outside);
	HRESULT (__stdcall *GetConeOrientation)(IDirectSound3DBuffer8 *self, D3DVECTOR *orientation);
	HRESULT (__stdcall *GetConeOutsideVolume)(IDirectSound3DBuffer8 *self, LONG *volume);
	HRESULT (__stdcall *GetMaxDistance)(IDirectSound3DBuffer8 *self, float *distance);
	HRESULT (__stdcall *GetMinDistance)(IDirectSound3DBuffer8 *self, float *distance);
	HRESULT (__stdcall *GetMode)(IDirectSound3DBuffer8 *self, DWORD *mode);
	HRESULT (__stdcall *GetPosition)(IDirectSound3DBuffer8 *self, D3DVECTOR *position);
	HRESULT (__stdcall *GetVelocity)(IDirectSound3DBuffer8 *self, D3DVECTOR *velocity);
	HRESULT (__stdcall *SetAllParameters)(IDirectSound3DBuffer8 *self, const DS3DBUFFER *parameters, DWORD apply);
	HRESULT (__stdcall *SetConeAngles)(IDirectSound3DBuffer8 *self, DWORD inside, DWORD outside, DWORD apply);
	HRESULT (__stdcall *SetConeOrientation)(IDirectSound3DBuffer8 *self, float x, float y, float z, DWORD apply);
	HRESULT (__stdcall *SetConeOutsideVolume)(IDirectSound3DBuffer8 *self, LONG volume, DWORD apply);
	HRESULT (__stdcall *SetMaxDistance)(IDirectSound3DBuffer8 *self, float distance, DWORD apply);
	HRESULT (__stdcall *SetMinDistance)(IDirectSound3DBuffer8 *self, float distance, DWORD apply);
	HRESULT (__stdcall *SetMode)(IDirectSound3DBuffer8 *self, DWORD mode, DWORD apply);
	HRESULT (__stdcall *SetPosition)(IDirectSound3DBuffer8 *self, float x, float y, float z, DWORD apply);
	HRESULT (__stdcall *SetVelocity)(IDirectSound3DBuffer8 *self, float x, float y, float z, DWORD apply);
} IDirectSound3DBuffer8Vtbl;

struct IDirectSound3DBuffer8
{
	const IDirectSound3DBuffer8Vtbl *lpVtbl;
};

extern const GUID DS3DALG_HRTF_LIGHT;
extern const GUID GUID_DSFX_STANDARD_ECHO;
extern const GUID GUID_DSFX_STANDARD_DISTORTION;
extern const GUID GUID_DSFX_STANDARD_I3DL2REVERB;
extern const GUID IID_IDirectSoundBuffer8;
extern const GUID IID_IDirectSound3DListener8;
extern const GUID IID_IDirectSound3DBuffer8;
extern const GUID IID_IDirectSoundFXEcho8;
extern const GUID IID_IDirectSoundFXDistortion8;
extern const GUID IID_IDirectSoundFXI3DL2Reverb8;

HRESULT WINAPI DirectSoundCreate8(const GUID *device, IDirectSound8 **direct_sound, IUnknown *outer);
HRESULT WINAPI DirectSoundEnumerateA(BOOL (CALLBACK *callback)(GUID *device, LPCSTR description, LPCSTR module,
	LPVOID context), LPVOID context);

#endif
