/* \modules5\input\pc\joystick.c: finds the joysticks, raises their events, and does force feedback and calibration. */

#include <string.h>
#include <math.h>
#include <joystick.h>
#include <safemem.h>
#include <safestr.h>
#include <debug.h>
#include <control.h>
#include <inputsys.h>
#include <dxerror.h>
#include <frametime.h>
#include <flag582ab0.h>
#include <version.h>

#define MAX_JOYSTICKS 16
#define NUM_JOYSTICK_AXES 8
#define NUM_BUTTONS 128
#define NAME_LENGTH 512
#define FORCE_UPDATE_TIME 100

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, low, high) ((low) > (x) ? (low) : (x) > (high) ? (high) : (x))

typedef struct
{
	int minimum;
	int maximum;
} AXIS_RANGE;

typedef struct
{
	IDirectInputDevice8 *device;
	IDirectInputEffect *effect;
	int number_of_axes;
	int number_of_buttons;
	int number_of_povs;
	char name[NAME_LENGTH];
	GUID instance;
	GUID product;
	AXIS_RANGE *range;
	DIJOYSTATE2 state;
	int enabled;
	int force_feedback;
	int force_feedback_enabled;
} JOYSTICK;

typedef struct
{
	int flags;
	int unread_4;
	int state_offset;
} JOYSTICK_AXIS;

extern const char GUID_ConstantForce[];
extern const char c_dfDIJoystick2[];

BOOL __stdcall add_joystick(const DIDEVICEINSTANCE *instance, void *ref);
BOOL __stdcall get_axis_range(const DIDEVICEOBJECTINSTANCE *object, void *ref);
void create_force_effect(JOYSTICK *joystick);
int add_joystick_force(int i, float force);
void set_joystick_force(int i, float force);

unsigned int number_of_forces = 0;
int calibrating = 0;
JOYSTICK_AXIS joystick_axes[] =
{
	{ 0x00100100, 8, 0 },
	{ 0x00200100, 12, 4 },
	{ 0x01000100, 16, 8 },
	{ 0x02000100, 20, 12 },
	{ 0x04000100, 24, 16 },
	{ 0x08000100, 28, 20 }
};

JOYSTICK joysticks[MAX_JOYSTICKS];
float accumulated_force[MAX_JOYSTICKS];
DWORD last_force_time[MAX_JOYSTICKS];
MEMORY_POOL joystick_pool;
int number_of_joysticks;

// FUNCTION: 0x4784d0
void initialise_joysticks(void)
{
	HWND window;
	HRESULT result;
	int i;

	joystick_pool = create_memory_pool("Joystick System");
	window = get_input_window();
	memset(joysticks, 0, sizeof(joysticks));
	number_of_joysticks = 0;
	result = direct_input->lpVtbl->EnumDevices(direct_input, DI8DEVCLASS_GAMECTRL, add_joystick, 0, DIEDFL_ATTACHEDONLY);
	if (result < 0)
	{
#line VERSION(202, 200) "\modules5\input\pc\joystick.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to enumerate joystick devices (0x%lx)", result);
	}

	for (i = 0; i < MAX_JOYSTICKS; i++)
	{
		if (joysticks[i].device)
		{
			DIDEVCAPS caps;
			int j;

			result = joysticks[i].device->lpVtbl->SetDataFormat(joysticks[i].device, c_dfDIJoystick2);
			if (result < 0)
			{
#line VERSION(220, 218) "\modules5\input\pc\joystick.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to set data format for joystick device index %d (0x%lx)", i, result);
			}
			result = joysticks[i].device->lpVtbl->SetCooperativeLevel(joysticks[i].device, window,
				DISCL_EXCLUSIVE | DISCL_FOREGROUND);
			if (result < 0)
			{
#line VERSION(230, 228) "\modules5\input\pc\joystick.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to set cooperative level for joystick device index %d (0x%lx)", i, result);
			}
			joysticks[i].device->lpVtbl->Acquire(joysticks[i].device);
			memset(&caps, 0, sizeof(DIDEVCAPS));
			caps.dwSize = sizeof(DIDEVCAPS);
			result = joysticks[i].device->lpVtbl->GetCapabilities(joysticks[i].device, &caps);
			if (result < 0)
			{
#line VERSION(245, 243) "\modules5\input\pc\joystick.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to get device capabilities for joystick device index %d (0x%lx)", i, result);
			}
			joysticks[i].number_of_axes = caps.dwAxes;
			joysticks[i].number_of_buttons = caps.dwButtons;
			joysticks[i].number_of_povs = caps.dwPOVs;
			joysticks[i].force_feedback = caps.dwFlags & DIDC_FORCEFEEDBACK;

			for (j = 0; j < NUM_BUTTONS; j++)
				joysticks[i].state.rgbButtons[j] = 0;

			joysticks[i].range = safe_malloc_aligned_memory(joystick_pool, NUM_JOYSTICK_AXES * sizeof(AXIS_RANGE), 0);

			for (j = 0; j < NUM_JOYSTICK_AXES; j++)
			{
				joysticks[i].range[j].minimum = 0;
				joysticks[i].range[j].maximum = 0xffff;
			}

			if (joysticks[i].device->lpVtbl->EnumObjects(joysticks[i].device, get_axis_range, &i, DIDFT_AXIS) < 0)
			{
#line VERSION(273, 271) "\modules5\input\pc\joystick.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to enumerate device objects");
			}
			if (joysticks[i].force_feedback)
			{
				create_force_effect(&joysticks[i]);
				add_joystick_force(i, 0.0f);
			}
		}
	}
}

// FUNCTION: 0x478780
void set_joysticks_window(void)
{
	HWND window = get_input_window();
	int i;

	for (i = 0; i < maximum_local_players; i++)
	{
		if (joysticks[i].device)
		{
			HRESULT result = joysticks[i].device->lpVtbl->Unacquire(joysticks[i].device);

			if (result < 0)
			{
#line VERSION(321, 319) "\modules5\input\pc\joystick.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to unacquire joystick device (%s)", get_dx_error_name(result));
			}
			result = joysticks[i].device->lpVtbl->SetCooperativeLevel(joysticks[i].device, window,
				DISCL_EXCLUSIVE | DISCL_FOREGROUND);
			if (result < 0)
			{
#line VERSION(331, 329) "\modules5\input\pc\joystick.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to set cooperative level for joystick device index %d (0x%lx)", i, result);
			}
			joysticks[i].device->lpVtbl->Acquire(joysticks[i].device);
		}
	}
}

// FUNCTION: 0x478840
void update_joysticks(void)
{
	int i;

	if (calibrating)
		return;

	for (i = 0; i < maximum_local_players; i++)
	{
		int button;
		float maximum;
		float minimum;
		float value;
		DIJOYSTATE2 state;

		if (!joysticks[i].device || !joysticks[i].enabled)
			continue;
		if (joysticks[i].device->lpVtbl->Poll(joysticks[i].device) < 0)
		{
			if (joysticks[i].device->lpVtbl->Acquire(joysticks[i].device) < 0)
				return;
		}
		if (joysticks[i].device->lpVtbl->GetDeviceState(joysticks[i].device, sizeof(DIJOYSTATE2), &state) < 0)
			return;
		if (state.lX != joysticks[i].state.lX)
		{
			minimum = joysticks[i].range[0].minimum;
			maximum = joysticks[i].range[0].maximum;
			value = (state.lX - minimum) / (maximum - minimum);
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_X_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[0].minimum;
			maximum = joysticks[i].range[0].maximum;
			value = (joysticks[i].state.lX - minimum) / (maximum - minimum);
			notify_joystick_event(i, JOYSTICK_X_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		if (state.lY != joysticks[i].state.lY)
		{
			minimum = joysticks[i].range[1].minimum;
			maximum = joysticks[i].range[1].maximum;
			value = (state.lY - minimum) / (maximum - minimum);
			value = 1.0f - value;
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_Y_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[1].minimum;
			maximum = joysticks[i].range[1].maximum;
			value = (joysticks[i].state.lY - minimum) / (maximum - minimum);
			value = 1.0f - value;
			notify_joystick_event(i, JOYSTICK_Y_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		if (state.lZ != joysticks[i].state.lZ)
		{
			minimum = joysticks[i].range[2].minimum;
			maximum = joysticks[i].range[2].maximum;
			value = (state.lZ - minimum) / (maximum - minimum);
			value = 1.0f - value;
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_Z_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[2].minimum;
			maximum = joysticks[i].range[2].maximum;
			value = (joysticks[i].state.lZ - minimum) / (maximum - minimum);
			value = 1.0f - value;
			notify_joystick_event(i, JOYSTICK_Z_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		/* (sic) the X rotation sends the Z rotation's value when it changes */
		if (state.lRx != joysticks[i].state.lRx)
		{
			minimum = joysticks[i].range[3].minimum;
			maximum = joysticks[i].range[3].maximum;
			value = (state.lRz - minimum) / (maximum - minimum);
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_X_ROTATION_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[3].minimum;
			maximum = joysticks[i].range[3].maximum;
			value = (joysticks[i].state.lRx - minimum) / (maximum - minimum);
			notify_joystick_event(i, JOYSTICK_X_ROTATION_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		if (state.lRy != joysticks[i].state.lRy)
		{
			minimum = joysticks[i].range[4].minimum;
			maximum = joysticks[i].range[4].maximum;
			value = (state.lRy - minimum) / (maximum - minimum);
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_Y_ROTATION_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[4].minimum;
			maximum = joysticks[i].range[4].maximum;
			value = (joysticks[i].state.lRy - minimum) / (maximum - minimum);
			notify_joystick_event(i, JOYSTICK_Y_ROTATION_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		if (state.lRz != joysticks[i].state.lRz)
		{
			minimum = joysticks[i].range[5].minimum;
			maximum = joysticks[i].range[5].maximum;
			value = (state.lRz - minimum) / (maximum - minimum);
			value = 1.0f - value;
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_Z_ROTATION_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[5].minimum;
			maximum = joysticks[i].range[5].maximum;
			value = (joysticks[i].state.lRz - minimum) / (maximum - minimum);
			value = 1.0f - value;
			notify_joystick_event(i, JOYSTICK_Z_ROTATION_AXIS, EVENT_TYPE_ALWAYS, value);
		}
		if (state.rglSlider[0] != joysticks[i].state.rglSlider[0])
		{
			minimum = joysticks[i].range[6].minimum;
			maximum = joysticks[i].range[6].maximum;
			value = (state.rglSlider[0] - minimum) / (maximum - minimum);
			value = 1.0f - value;
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_SLIDER_1, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[6].minimum;
			maximum = joysticks[i].range[6].maximum;
			value = (joysticks[i].state.rglSlider[0] - minimum) / (maximum - minimum);
			value = 1.0f - value;
			notify_joystick_event(i, JOYSTICK_SLIDER_1, EVENT_TYPE_ALWAYS, value);
		}
		if (state.rglSlider[1] != joysticks[i].state.rglSlider[1])
		{
			minimum = joysticks[i].range[7].minimum;
			maximum = joysticks[i].range[7].maximum;
			value = (state.rglSlider[1] - minimum) / (maximum - minimum);
			value = 1.0f - value;
			reset_input_system_idle_time();
			notify_joystick_event(i, JOYSTICK_SLIDER_2, EVENT_TYPE_ALWAYS, value);
		}
		else
		{
			minimum = joysticks[i].range[7].minimum;
			maximum = joysticks[i].range[7].maximum;
			value = (joysticks[i].state.rglSlider[1] - minimum) / (maximum - minimum);
			value = 1.0f - value;
			notify_joystick_event(i, JOYSTICK_SLIDER_2, EVENT_TYPE_ALWAYS, value);
		}
		if (state.rgdwPOV[0] != joysticks[i].state.rgdwPOV[0])
		{
			value = (int)state.rgdwPOV[0];
			notify_joystick_event(i, JOYSTICK_POV, EVENT_TYPE_PRESSED, value);
		}

		for (button = 0; button < NUM_BUTTONS; button++)
		{
			if (state.rgbButtons[button] != joysticks[i].state.rgbButtons[button])
			{
				reset_input_system_idle_time();
				if (state.rgbButtons[button])
					notify_joystick_event(i, JOYSTICK_BUTTONS, EVENT_TYPE_PRESSED, button);
				else
					notify_joystick_event(i, JOYSTICK_BUTTONS, EVENT_TYPE_RELEASED, button);
			}
			else if (state.rgbButtons[button] && joysticks[i].state.rgbButtons[button])
				notify_joystick_event(i, JOYSTICK_BUTTONS, EVENT_TYPE_DOWN, button);
			else
				notify_joystick_event(i, JOYSTICK_BUTTONS, EVENT_TYPE_UP, button);
		}

		memcpy(&joysticks[i].state, &state, sizeof(DIJOYSTATE2));
	}
}

// FUNCTION: 0x478e30
void deinitialise_joysticks(void)
{
	int i;

	for (i = 0; i < number_of_joysticks; i++)
	{
		if (joysticks[i].device)
		{
			joysticks[i].device->lpVtbl->Unacquire(joysticks[i].device);
			joysticks[i].device->lpVtbl->Release(joysticks[i].device);
			joysticks[i].device = 0;
			if (joysticks[i].effect)
			{
				joysticks[i].effect->lpVtbl->Release(joysticks[i].effect);
				joysticks[i].effect = 0;
			}
			safe_free(joystick_pool, joysticks[i].range);
			joysticks[i].range = 0;
		}
	}
}

// FUNCTION: 0x478ec0
BOOL __stdcall add_joystick(const DIDEVICEINSTANCE *instance, void *ref)
{
	HRESULT result;

	result = direct_input->lpVtbl->CreateDevice(direct_input, &instance->guidInstance,
		&joysticks[number_of_joysticks].device, 0);
	if (result < 0)
	{
#line VERSION(768, 766) "\modules5\input\pc\joystick.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create device (0x%lx)", result);
	}
	safe_strcpy(joysticks[number_of_joysticks].name, NAME_LENGTH, instance->tszInstanceName);
	memcpy(&joysticks[number_of_joysticks].instance, &instance->guidInstance, sizeof(GUID));
	memcpy(&joysticks[number_of_joysticks].product, &instance->guidProduct, sizeof(GUID));
	number_of_joysticks++;
	return DIENUM_CONTINUE;
}

// FUNCTION: 0x478fc0
BOOL __stdcall get_axis_range(const DIDEVICEOBJECTINSTANCE *object, void *ref)
{
	DIPROPRANGE range;
	int i = *(int *)ref;
	int axis;

	switch (object->dwOfs)
	{
		case 0:
			axis = 0;
			break;
		case 4:
			axis = 1;
			break;
		case 8:
			axis = 2;
			break;
		case 12:
			axis = 3;
			break;
		case 16:
			axis = 4;
			break;
		case 20:
			axis = 5;
			break;
	}

	range.diph.dwSize = sizeof(DIPROPRANGE);
	range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	range.diph.dwObj = 0;
	range.diph.dwHow = DIPH_BYOFFSET;
	range.diph.dwObj = object->dwOfs;
	if (joysticks[i].device->lpVtbl->GetProperty(joysticks[i].device, DIPROP_RANGE, &range.diph) >= 0)
	{
		joysticks[i].range[axis].minimum = range.lMin;
		joysticks[i].range[axis].maximum = range.lMax;
	}
	else
	{
		joysticks[i].range[axis].minimum = 0;
		joysticks[i].range[axis].maximum = 0xffff;
	}
	return DIENUM_CONTINUE;
}

// FUNCTION: 0x4790d0
void create_force_effect(JOYSTICK *joystick)
{
	DIEFFECT effect;
	DICONSTANTFORCE force;
	DWORD axis = 0;
	LONG direction = 0;

	force.lMagnitude = 0;
	memset(&effect, 0, sizeof(DIEFFECT));
	effect.dwSize = sizeof(DIEFFECT);
	effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
	effect.dwDuration = INFINITE;
	effect.dwSamplePeriod = 0;
	effect.dwGain = DI_FFNOMINALMAX;
	effect.dwTriggerButton = DIEB_NOTRIGGER;
	effect.dwTriggerRepeatInterval = 0;
	effect.cAxes = 1;
	effect.rgdwAxes = &axis;
	effect.rglDirection = &direction;
	effect.lpEnvelope = 0;
	effect.cbTypeSpecificParams = sizeof(DICONSTANTFORCE);
	effect.lpvTypeSpecificParams = &force;
	if (joystick->device->lpVtbl->CreateEffect(joystick->device, GUID_ConstantForce, &effect, (void **)&joystick->effect, 0) < 0)
		return;
	joystick->effect->lpVtbl->Start(joystick->effect, INFINITE, DIES_SOLO);
	joystick->force_feedback_enabled = 1;
}

// FUNCTION: 0x479190
int get_joystick_force_feedback(int i)
{
	return joysticks[i].force_feedback;
}

// FUNCTION: 0x4791a0
int get_force_feedback_by_guid(const GUID *guid)
{
	int i;

	for (i = 0; i < MAX_JOYSTICKS; i++)
	{
		if (joysticks[i].device && memcmp(&joysticks[i].instance, guid, sizeof(GUID)) == 0)
			return joysticks[i].force_feedback;
	}

#line VERSION(976, 974) "\modules5\input\pc\joystick.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Input device not found with that GUID");
	return 0;
}

// FUNCTION: 0x479220
void set_force_feedback_enabled(int i, int enabled)
{
	if (enabled != joysticks[i].force_feedback_enabled)
	{
		set_joystick_force(i, 0.0f);
		joysticks[i].force_feedback_enabled = enabled;
	}
}

// FUNCTION: 0x479240
int get_force_feedback_enabled(int i)
{
	return joysticks[i].force_feedback_enabled;
}

// FUNCTION: 0x479250
int add_joystick_force(int i, float force)
{
	DWORD time;

	if (i < 0 || i >= maximum_local_players || !joysticks[i].force_feedback_enabled)
		return 0;
	number_of_forces++;
	time = get_time_in_milliseconds();
	accumulated_force[i] += force;
	if (time - last_force_time[i] < FORCE_UPDATE_TIME)
		return 1;
	last_force_time[i] = time;
	set_joystick_force(i, -accumulated_force[i] / number_of_forces);
	number_of_forces = 0;
	accumulated_force[i] = 0.0f;
	return 1;
}

// FUNCTION: 0x479320
void set_joystick_force(int i, float force)
{
	DIEFFECT effect;
	DICONSTANTFORCE constant_force;
	DWORD axis;
	DWORD status;
	LONG direction;
	HWND window;
	HRESULT result;

	if (!joysticks[i].force_feedback_enabled || !joysticks[i].force_feedback || !joysticks[i].effect)
		return;
	window = get_input_window();
	constant_force.lMagnitude = force * 10000.0f;
	axis = 0;
	direction = 0;
	memset(&effect, 0, sizeof(DIEFFECT));
	effect.dwSize = sizeof(DIEFFECT);
	effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
	effect.dwDuration = INFINITE;
	effect.dwSamplePeriod = 0;
	effect.dwGain = DI_FFNOMINALMAX;
	effect.dwTriggerButton = DIEB_NOTRIGGER;
	effect.dwTriggerRepeatInterval = 0;
	effect.cAxes = 1;
	effect.rgdwAxes = &axis;
	effect.rglDirection = &direction;
	effect.lpEnvelope = 0;
	effect.cbTypeSpecificParams = sizeof(DICONSTANTFORCE);
	effect.lpvTypeSpecificParams = &constant_force;
	result = joysticks[i].effect->lpVtbl->GetEffectStatus(joysticks[i].effect, &status);
	if (result < 0)
	{
		switch (result)
		{
			case DIERR_NOTDOWNLOADED:
				if (joysticks[i].effect->lpVtbl->Download(joysticks[i].effect) < 0)
				{
#line VERSION(1137, 1135) "\modules5\input\pc\joystick.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to download effect");
				}
				return;
			case DIERR_NOTEXCLUSIVEACQUIRED:
				result = joysticks[i].device->lpVtbl->SetCooperativeLevel(joysticks[i].device, window,
					DISCL_EXCLUSIVE | DISCL_FOREGROUND);
				if (result < 0)
				{
#line VERSION(1151, 1149) "\modules5\input\pc\joystick.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to set cooperative level for joystick device index %d (0x%lx)", i, result);
				}
				if (joysticks[i].device->lpVtbl->Acquire(joysticks[i].device) < 0)
					return;
				if (joysticks[i].effect->lpVtbl->GetEffectStatus(joysticks[i].effect, &status) < 0)
					return;
				break;
			default:
				return;
		}
	}
	if (joysticks[i].effect->lpVtbl->SetParameters(joysticks[i].effect, &effect, DIEP_TYPESPECIFICPARAMS) < 0)
	{
#line VERSION(1203, 1201) "\modules5\input\pc\joystick.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set force feedback parameters");
	}
}

// FUNCTION: 0x479510
int get_number_of_joysticks(void)
{
	return number_of_joysticks;
}

// FUNCTION: 0x479520
int get_joystick_number_of_buttons(int i)
{
	return joysticks[i].number_of_buttons;
}

// FUNCTION: 0x479530
int get_joystick_number_of_povs(int i)
{
	return joysticks[i].number_of_povs;
}

// FUNCTION: 0x479540
void get_joystick_name(int i, GUID *guid, char *name, int size)
{
	int length = MIN(size, NAME_LENGTH);

	if (guid)
		memcpy(guid, &joysticks[i].instance, sizeof(GUID));
	if (name)
		safe_strcpy(name, length, joysticks[i].name);
}

// FUNCTION: 0x4795c0
void get_joystick_product(int i, GUID *guid)
{
	memcpy(guid, &joysticks[i].product, sizeof(GUID));
}

// FUNCTION: 0x479610
int get_device_type(const GUID *guid)
{
	DIDEVICEINSTANCE instance;
	int i;

	if (!guid)
		return 0;

	for (i = 0; i < number_of_joysticks; i++)
	{
		if (memcmp(guid, &joysticks[i].instance, sizeof(GUID)) == 0)
		{
			HRESULT result;

			instance.dwSize = sizeof(DIDEVICEINSTANCE);
			result = joysticks[i].device->lpVtbl->GetDeviceInfo(joysticks[i].device, &instance);
			if (result < 0)
			{
#line VERSION(1316, 1314) "\modules5\input\pc\joystick.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to get device info (0x%lx)", result);
			}
			switch ((BYTE)instance.dwDevType)
			{
				case DI8DEVTYPE_MOUSE:
					return 1;
				case DI8DEVTYPE_KEYBOARD:
					return 0;
				case DI8DEVTYPE_JOYSTICK:
					return 2;
				case DI8DEVTYPE_DRIVING:
					return 3;
			}
		}
	}

	return 2;
}

// FUNCTION: 0x479720
int assign_joystick(int i, const GUID *guid)
{
	int j;

	if (!guid)
	{
		joysticks[i].enabled = 0;
		return 1;
	}

	for (j = 0; j < number_of_joysticks || j < maximum_local_players; j++)
	{
		if (memcmp(guid, &joysticks[j].instance, sizeof(GUID)) == 0)
		{
			if (j != i)
			{
				JOYSTICK swap;

				memcpy(&swap, &joysticks[i], sizeof(JOYSTICK));
				memcpy(&joysticks[i], &joysticks[j], sizeof(JOYSTICK));
				memcpy(&joysticks[j], &swap, sizeof(JOYSTICK));
			}
			joysticks[i].enabled = 1;
			return 1;
		}
	}

	return 0;
}

// FUNCTION: 0x479830
void start_joystick_calibration(int i)
{
	DIPROPDWORD property;
	HRESULT result;

	calibrating = 1;
	memset(&property, 0, sizeof(DIPROPDWORD));
	property.diph.dwSize = sizeof(DIPROPDWORD);
	property.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	property.diph.dwObj = 0;
	property.diph.dwHow = DIPH_DEVICE;
	property.dwData = 1;
	result = joysticks[i].device->lpVtbl->SetProperty(joysticks[i].device, DIPROP_CALIBRATIONMODE, &property.diph);
	if (result < 0)
	{
#line VERSION(1436, 1434) "\modules5\input\pc\joystick.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set input mode to use raw data (0x%lx)", result);
	}
}

// FUNCTION: 0x4798d0
void stop_joystick_calibration(int i)
{
	DIPROPDWORD property;
	HRESULT result;

	calibrating = 0;
	memset(&property, 0, sizeof(DIPROPDWORD));
	property.diph.dwSize = sizeof(DIPROPDWORD);
	property.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	property.diph.dwObj = 0;
	property.diph.dwHow = DIPH_DEVICE;
	property.dwData = 0;
	result = joysticks[i].device->lpVtbl->SetProperty(joysticks[i].device, DIPROP_CALIBRATIONMODE, &property.diph);
	if (result < 0)
	{
#line VERSION(1468, 1466) "\modules5\input\pc\joystick.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set input mode to use raw data (0x%lx)", result);
	}
}

// FUNCTION: 0x479960
float calibrate_joystick_axis(int i, int axis, int *minimum, int *maximum, int *position)
{
	float result;
	DIJOYSTATE2 state;
	float range;
	float position_value;
	int value;

	if (joysticks[i].device->lpVtbl->GetDeviceState(joysticks[i].device, sizeof(DIJOYSTATE2), &state) < 0)
		return 0.5f;
	value = *(int *)((char *)&state + joystick_axes[axis].state_offset);
	*minimum = MIN(value, *minimum);
	*maximum = MAX(value, *maximum);
	*position = value;
	position_value = value;
	range = (float)fabs(*maximum - *minimum);
	if (range == 0.0f)
		result = 0.5f;
	else
		result = CLAMP((position_value - (float)*minimum) / range, 0.0f, 1.0f);
	return result;
}

// FUNCTION: 0x479a90
void set_joystick_calibration(int i, int axis, int minimum, int maximum, int centre)
{
	DIPROPCAL property;
	HRESULT result;

	memset(&property, 0, sizeof(DIPROPCAL));
	property.diph.dwSize = sizeof(DIPROPCAL);
	property.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	property.diph.dwHow = DIPH_BYOFFSET;
	property.diph.dwObj = joystick_axes[axis].state_offset;
	property.lMin = minimum;
	property.lCenter = (minimum + maximum) / 2;
	property.lMax = maximum;
	result = joysticks[i].device->lpVtbl->SetProperty(joysticks[i].device, DIPROP_CALIBRATION, &property.diph);
	if (result < 0 && result != DIERR_OBJECTNOTFOUND)
	{
#line VERSION(1576, 1574) "\modules5\input\pc\joystick.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set device properties (0x%lx)", result);
	}
}
