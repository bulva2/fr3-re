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
#define DIK_1 0x02
#define DIK_2 0x03
#define DIK_3 0x04
#define DIK_4 0x05
#define DIK_5 0x06
#define DIK_6 0x07
#define DIK_7 0x08
#define DIK_8 0x09
#define DIK_9 0x0a
#define DIK_0 0x0b
#define DIK_MINUS 0x0c
#define DIK_EQUALS 0x0d
#define DIK_BACK 0x0e
#define DIK_TAB 0x0f
#define DIK_Q 0x10
#define DIK_W 0x11
#define DIK_E 0x12
#define DIK_R 0x13
#define DIK_T 0x14
#define DIK_Y 0x15
#define DIK_U 0x16
#define DIK_I 0x17
#define DIK_O 0x18
#define DIK_P 0x19
#define DIK_LBRACKET 0x1a
#define DIK_RBRACKET 0x1b
#define DIK_RETURN 0x1c
#define DIK_LCONTROL 0x1d
#define DIK_A 0x1e
#define DIK_S 0x1f
#define DIK_D 0x20
#define DIK_F 0x21
#define DIK_G 0x22
#define DIK_H 0x23
#define DIK_J 0x24
#define DIK_K 0x25
#define DIK_L 0x26
#define DIK_SEMICOLON 0x27
#define DIK_APOSTROPHE 0x28
#define DIK_GRAVE 0x29
#define DIK_LSHIFT 0x2a
#define DIK_BACKSLASH 0x2b
#define DIK_Z 0x2c
#define DIK_X 0x2d
#define DIK_C 0x2e
#define DIK_V 0x2f
#define DIK_B 0x30
#define DIK_N 0x31
#define DIK_M 0x32
#define DIK_COMMA 0x33
#define DIK_PERIOD 0x34
#define DIK_SLASH 0x35
#define DIK_RSHIFT 0x36
#define DIK_MULTIPLY 0x37
#define DIK_LMENU 0x38
#define DIK_SPACE 0x39
#define DIK_CAPITAL 0x3a
#define DIK_F1 0x3b
#define DIK_F2 0x3c
#define DIK_F3 0x3d
#define DIK_F4 0x3e
#define DIK_F5 0x3f
#define DIK_F6 0x40
#define DIK_F7 0x41
#define DIK_F8 0x42
#define DIK_F9 0x43
#define DIK_F10 0x44
#define DIK_NUMLOCK 0x45
#define DIK_SCROLL 0x46
#define DIK_NUMPAD7 0x47
#define DIK_NUMPAD8 0x48
#define DIK_NUMPAD9 0x49
#define DIK_SUBTRACT 0x4a
#define DIK_NUMPAD4 0x4b
#define DIK_NUMPAD5 0x4c
#define DIK_NUMPAD6 0x4d
#define DIK_ADD 0x4e
#define DIK_NUMPAD1 0x4f
#define DIK_NUMPAD2 0x50
#define DIK_NUMPAD3 0x51
#define DIK_NUMPAD0 0x52
#define DIK_DECIMAL 0x53
#define DIK_OEM_102 0x56
#define DIK_F11 0x57
#define DIK_F12 0x58
#define DIK_F13 0x64
#define DIK_F14 0x65
#define DIK_F15 0x66
#define DIK_KANA 0x70
#define DIK_ABNT_C1 0x73
#define DIK_CONVERT 0x79
#define DIK_NOCONVERT 0x7b
#define DIK_YEN 0x7d
#define DIK_ABNT_C2 0x7e
#define DIK_NUMPADEQUALS 0x8d
#define DIK_PREVTRACK 0x90
#define DIK_AT 0x91
#define DIK_COLON 0x92
#define DIK_UNDERLINE 0x93
#define DIK_KANJI 0x94
#define DIK_STOP 0x95
#define DIK_AX 0x96
#define DIK_UNLABELED 0x97
#define DIK_NEXTTRACK 0x99
#define DIK_NUMPADENTER 0x9c
#define DIK_RCONTROL 0x9d
#define DIK_MUTE 0xa0
#define DIK_NUMPADCOMMA 0xb3
#define DIK_DIVIDE 0xb5
#define DIK_SYSRQ 0xb7
#define DIK_RMENU 0xb8
#define DIK_PAUSE 0xc5
#define DIK_HOME 0xc7
#define DIK_UP 0xc8
#define DIK_PRIOR 0xc9
#define DIK_LEFT 0xcb
#define DIK_RIGHT 0xcd
#define DIK_END 0xcf
#define DIK_DOWN 0xd0
#define DIK_NEXT 0xd1
#define DIK_INSERT 0xd2
#define DIK_DELETE 0xd3
#define DIK_LWIN 0xdb
#define DIK_RWIN 0xdc
#define DIK_APPS 0xdd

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
