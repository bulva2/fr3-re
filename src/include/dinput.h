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

#define DIK_ESCAPE 0x01
#define DIK_F1 0x3b
#define DIK_F2 0x3c
#define DIK_RETURN 0x1c
#define DIK_LCONTROL 0x1d
#define DIK_LSHIFT 0x2a
#define DIK_C 0x2e
#define DIK_LMENU 0x38
#define DIK_UP 0xc8
#define DIK_LEFT 0xcb
#define DIK_RIGHT 0xcd
#define DIK_DOWN 0xd0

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
	HRESULT (__stdcall *EnumDevices)(IDirectInput8 *self, DWORD type, void *callback, void *ref, DWORD flags);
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
	HRESULT (__stdcall *GetObjectInfo)(IDirectInputDevice8 *self, void *object, DWORD id, DWORD how);
	HRESULT (__stdcall *GetDeviceInfo)(IDirectInputDevice8 *self, void *instance);
	HRESULT (__stdcall *RunControlPanel)(IDirectInputDevice8 *self, HWND owner, DWORD flags);
	HRESULT (__stdcall *Initialize)(IDirectInputDevice8 *self, HINSTANCE instance, DWORD version, const void *guid);
	HRESULT (__stdcall *CreateEffect)(IDirectInputDevice8 *self, const void *guid, const void *effect, void **object,
		void *outer);
	HRESULT (__stdcall *EnumEffects)(IDirectInputDevice8 *self, void *callback, void *ref, DWORD type);
	HRESULT (__stdcall *GetEffectInfo)(IDirectInputDevice8 *self, void *info, const void *guid);
	HRESULT (__stdcall *GetForceFeedbackState)(IDirectInputDevice8 *self, DWORD *state);
	HRESULT (__stdcall *SendForceFeedbackCommand)(IDirectInputDevice8 *self, DWORD flags);
	HRESULT (__stdcall *EnumCreatedEffectObjects)(IDirectInputDevice8 *self, void *callback, void *ref, DWORD flags);
	HRESULT (__stdcall *Escape)(IDirectInputDevice8 *self, void *escape);
	HRESULT (__stdcall *Poll)(IDirectInputDevice8 *self);
} IDirectInputDevice8Vtbl;

struct IDirectInputDevice8
{
	const IDirectInputDevice8Vtbl *lpVtbl;
};

#endif
