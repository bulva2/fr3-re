/* \modules5\input\pc\joystick.c and the rest of DirectInput it needs. Header name is ours. */
#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <dinput.h>
#include <guid.h>

#define DI8DEVCLASS_GAMECTRL 4
#define DIEDFL_ATTACHEDONLY 1
#define DIENUM_CONTINUE 1
#define DIDFT_AXIS 3
#define DIDC_FORCEFEEDBACK 0x100

#define DIPROP_RANGE ((const void *)4)
#define DIPROP_CALIBRATIONMODE ((const void *)10)
#define DIPROP_CALIBRATION ((const void *)11)
#define DIPH_BYOFFSET 1

#define DI8DEVTYPE_MOUSE 0x12
#define DI8DEVTYPE_KEYBOARD 0x13
#define DI8DEVTYPE_JOYSTICK 0x14
#define DI8DEVTYPE_DRIVING 0x16

#define DIEFF_OBJECTOFFSETS 2
#define DIEFF_CARTESIAN 0x10
#define DIEB_NOTRIGGER 0xffffffff
#define DI_FFNOMINALMAX 10000
#define DIEP_TYPESPECIFICPARAMS 0x100
#define DIES_SOLO 1

#define DIERR_OBJECTNOTFOUND ((HRESULT)0x80070002)
#define DIERR_NOTDOWNLOADED ((HRESULT)0x80040203)
#define DIERR_NOTEXCLUSIVEACQUIRED ((HRESULT)0x80040205)

typedef struct
{
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwDevType;
	DWORD dwAxes;
	DWORD dwButtons;
	DWORD dwPOVs;
	DWORD dwFFSamplePeriod;
	DWORD dwFFMinTimeResolution;
	DWORD dwFirmwareRevision;
	DWORD dwHardwareRevision;
	DWORD dwFFDriverVersion;
} DIDEVCAPS;

typedef struct
{
	DWORD dwSize;
	GUID guidInstance;
	GUID guidProduct;
	DWORD dwDevType;
	char tszInstanceName[MAX_PATH];
	char tszProductName[MAX_PATH];
	GUID guidFFDriver;
	WORD wUsagePage;
	WORD wUsage;
} DIDEVICEINSTANCE;

/* as much of it as is used */
typedef struct
{
	DWORD dwSize;
	GUID guidType;
	DWORD dwOfs;
} DIDEVICEOBJECTINSTANCE;

typedef struct
{
	DIPROPHEADER diph;
	LONG lMin;
	LONG lMax;
} DIPROPRANGE;

typedef struct
{
	DIPROPHEADER diph;
	LONG lMin;
	LONG lCenter;
	LONG lMax;
} DIPROPCAL;

typedef struct
{
	LONG lX;
	LONG lY;
	LONG lZ;
	LONG lRx;
	LONG lRy;
	LONG lRz;
	LONG rglSlider[2];
	DWORD rgdwPOV[4];
	BYTE rgbButtons[128];
	LONG velocity[8];
	LONG acceleration[8];
	LONG force[8];
} DIJOYSTATE2;

typedef struct
{
	LONG lMagnitude;
} DICONSTANTFORCE;

typedef struct
{
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwDuration;
	DWORD dwSamplePeriod;
	DWORD dwGain;
	DWORD dwTriggerButton;
	DWORD dwTriggerRepeatInterval;
	DWORD cAxes;
	DWORD *rgdwAxes;
	LONG *rglDirection;
	void *lpEnvelope;
	DWORD cbTypeSpecificParams;
	void *lpvTypeSpecificParams;
	DWORD dwStartDelay;
} DIEFFECT;

typedef struct IDirectInputEffect IDirectInputEffect;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectInputEffect *self, const void *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectInputEffect *self);
	ULONG (__stdcall *Release)(IDirectInputEffect *self);
	HRESULT (__stdcall *Initialize)(IDirectInputEffect *self, HINSTANCE instance, DWORD version, const GUID *guid);
	HRESULT (__stdcall *GetEffectGuid)(IDirectInputEffect *self, GUID *guid);
	HRESULT (__stdcall *GetParameters)(IDirectInputEffect *self, DIEFFECT *effect, DWORD flags);
	HRESULT (__stdcall *SetParameters)(IDirectInputEffect *self, const DIEFFECT *effect, DWORD flags);
	HRESULT (__stdcall *Start)(IDirectInputEffect *self, DWORD iterations, DWORD flags);
	HRESULT (__stdcall *Stop)(IDirectInputEffect *self);
	HRESULT (__stdcall *GetEffectStatus)(IDirectInputEffect *self, DWORD *flags);
	HRESULT (__stdcall *Download)(IDirectInputEffect *self);
	HRESULT (__stdcall *Unload)(IDirectInputEffect *self);
} IDirectInputEffectVtbl;

struct IDirectInputEffect
{
	const IDirectInputEffectVtbl *lpVtbl;
};

extern void get_joystick_name(int i, GUID *guid, char *name, int size);
extern int assign_joystick(int i, const GUID *guid);

extern int get_force_feedback_by_guid(const GUID *guid);
extern void set_force_feedback_enabled(int i, int enabled);
extern int add_joystick_force(int i, float force);
extern void set_joystick_force(int i, float force);
extern int get_number_of_joysticks(void);
extern void get_joystick_product(int i, GUID *guid);
extern int get_device_type(const GUID *guid);
extern void start_joystick_calibration(int i);
extern void stop_joystick_calibration(int i);
extern float calibrate_joystick_axis(int i, int axis, int *minimum, int *maximum, int *position);
extern void set_joystick_calibration(int i, int axis, int minimum, int maximum, int centre);

#endif
