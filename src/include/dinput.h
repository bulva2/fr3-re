/* The parts of DirectInput 8's dinput.h that are used (the SDK's header isn't in the repository). */
#ifndef DINPUT_H
#define DINPUT_H

#include <windows.h>

typedef long HRESULT;
typedef unsigned long ULONG;

#define DIRECTINPUT_VERSION 0x800

#define DIERR_INPUTLOST ((HRESULT)0x8007001e)
#define DIERR_NOTACQUIRED ((HRESULT)0x8007000c)

#define DISCL_EXCLUSIVE 1
#define DISCL_NONEXCLUSIVE 2
#define DISCL_FOREGROUND 4
#define DISCL_BACKGROUND 8
#define DISCL_NOWINKEY 16

#define DIPROP_BUFFERSIZE ((const void *)1)
#define DIPH_DEVICE 0

#define DIMOFS_X 0
#define DIMOFS_Y 4
#define DIMOFS_Z 8
#define DIMOFS_BUTTON0 12
#define DIMOFS_BUTTON1 13

#define DIK_LCONTROL 0x1d
#define DIK_LSHIFT 0x2a
#define DIK_LMENU 0x38

typedef struct
{
	DWORD dwOfs;
	DWORD dwData;
	DWORD dwTimeStamp;
	DWORD dwSequence;
	UINT uAppData;
} DIDEVICEOBJECTDATA;

typedef struct
{
	DWORD dwSize;
	DWORD dwHeaderSize;
	DWORD dwObj;
	DWORD dwHow;
} DIPROPHEADER;

typedef struct
{
	DIPROPHEADER diph;
	DWORD dwData;
} DIPROPDWORD;

typedef struct IDirectInput8 IDirectInput8;
typedef struct IDirectInputDevice8 IDirectInputDevice8;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectInput8 *self, const void *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectInput8 *self);
	ULONG (__stdcall *Release)(IDirectInput8 *self);
	HRESULT (__stdcall *CreateDevice)(IDirectInput8 *self, const void *guid, IDirectInputDevice8 **device, void *outer);
} IDirectInput8Vtbl;

struct IDirectInput8
{
	const IDirectInput8Vtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectInputDevice8 *self, const void *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectInputDevice8 *self);
	ULONG (__stdcall *Release)(IDirectInputDevice8 *self);
	HRESULT (__stdcall *GetCapabilities)(IDirectInputDevice8 *self, void *caps);
	HRESULT (__stdcall *EnumObjects)(IDirectInputDevice8 *self, void *callback, void *ref, DWORD flags);
	HRESULT (__stdcall *GetProperty)(IDirectInputDevice8 *self, const void *guid, DIPROPHEADER *header);
	HRESULT (__stdcall *SetProperty)(IDirectInputDevice8 *self, const void *guid, const DIPROPHEADER *header);
	HRESULT (__stdcall *Acquire)(IDirectInputDevice8 *self);
	HRESULT (__stdcall *Unacquire)(IDirectInputDevice8 *self);
	HRESULT (__stdcall *GetDeviceState)(IDirectInputDevice8 *self, DWORD size, void *data);
	HRESULT (__stdcall *GetDeviceData)(IDirectInputDevice8 *self, DWORD size, DIDEVICEOBJECTDATA *data, DWORD *count, DWORD flags);
	HRESULT (__stdcall *SetDataFormat)(IDirectInputDevice8 *self, const void *format);
	HRESULT (__stdcall *SetEventNotification)(IDirectInputDevice8 *self, HANDLE event);
	HRESULT (__stdcall *SetCooperativeLevel)(IDirectInputDevice8 *self, HWND window, DWORD flags);
} IDirectInputDevice8Vtbl;

struct IDirectInputDevice8
{
	const IDirectInputDevice8Vtbl *lpVtbl;
};

#endif
