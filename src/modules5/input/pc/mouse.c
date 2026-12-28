/* \modules5\input\pc\mouse.c: reads the mouse through DirectInput and raises its events. */

#include <dinput.h>
#include <winevent.h>
#include <winmain.h>
#include <callback.h>
#include <debug.h>
#include <winsize.h>
#include <control.h>
#include <inputsys.h>
#include <dxerror.h>

#define MOUSE_BUFFER_SIZE 16

extern int mouse_cooperative_mode;
extern const char GUID_SysMouse[];
extern const char c_dfDIMouse[];

extern void draw_mouse_pointer_graphic(float x, float y);

void mouse_activate_callback(int active);
void update_mouse_pointer(void);

IDirectInputDevice8 *mouse_device = 0;
HANDLE mouse_event = 0;
int left_button_down = 0;
int right_button_down = 0;
float mouse_x = 0.0f;
float mouse_y = 0.0f;
float mouse_wheel = 0.0f;

// FUNCTION: 0x47a240
void initialise_mouse(void)
{
	HWND window = get_input_window();
	HRESULT result = direct_input->lpVtbl->CreateDevice(direct_input, GUID_SysMouse, &mouse_device, 0);
	DIPROPDWORD property;

	if (result < 0)
	{
#line 62 "\modules5\input\pc\mouse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create mouse device (0x%lx)", result);
	}
	result = mouse_device->lpVtbl->SetDataFormat(mouse_device, c_dfDIMouse);
	if (result < 0)
	{
		mouse_device = 0;
		return;
	}
	switch (mouse_cooperative_mode)
	{
		case 0:
			result = mouse_device->lpVtbl->SetCooperativeLevel(mouse_device, window,
				DISCL_EXCLUSIVE | DISCL_BACKGROUND | DISCL_NOWINKEY);
			break;
		case 1:
			result = mouse_device->lpVtbl->SetCooperativeLevel(mouse_device, window,
				DISCL_EXCLUSIVE | DISCL_FOREGROUND | DISCL_NOWINKEY);
			break;
		default:
#line 99 "\modules5\input\pc\mouse.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown input system mode");
	}

	if (result < 0)
	{
#line 106 "\modules5\input\pc\mouse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("SetCooperativeLevel failed (0x%lx)", result);
	}
	mouse_event = CreateEventA(0, 0, 0, 0);
	if (!mouse_event)
	{
#line 116 "\modules5\input\pc\mouse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed creating event");
	}
	result = mouse_device->lpVtbl->SetEventNotification(mouse_device, mouse_event);
	if (result < 0)
	{
#line 126 "\modules5\input\pc\mouse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("SetEventNotification failed (0x%lx)", result);
	}
	property.diph.dwSize = sizeof(DIPROPDWORD);
	property.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	property.diph.dwObj = 0;
	property.diph.dwHow = DIPH_DEVICE;
	property.dwData = MOUSE_BUFFER_SIZE;
	result = mouse_device->lpVtbl->SetProperty(mouse_device, DIPROP_BUFFERSIZE, &property.diph);
	if (result < 0)
	{
#line 142 "\modules5\input\pc\mouse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("SetProperty failed (0x%lx)", result);
	}
	mouse_x = application_video_width * 0.5f;
	mouse_y = application_video_height * 0.5f;
	add_activate_callback(mouse_activate_callback);
}

// FUNCTION: 0x47a440
void set_mouse_window(void)
{
	HWND window = get_input_window();
	HRESULT result = mouse_device->lpVtbl->Unacquire(mouse_device);

	if (result < 0)
	{
#line 177 "\modules5\input\pc\mouse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to unacquire mouse device (%s)", get_dx_error_name(result));
	}
	result = mouse_device->lpVtbl->SetCooperativeLevel(mouse_device, window,
		DISCL_EXCLUSIVE | DISCL_FOREGROUND | DISCL_NOWINKEY);
	if (result < 0)
	{
#line 187 "\modules5\input\pc\mouse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("SetCooperativeLevel failed (0x%lx)", result);
	}
	mouse_device->lpVtbl->Acquire(mouse_device);
}

// FUNCTION: 0x47a4e0
void update_mouse(void)
{
	DIDEVICEOBJECTDATA data[MOUSE_BUFFER_SIZE];
	DWORD count = MOUSE_BUFFER_SIZE;
	HRESULT result;
	DWORD i;

	if (!mouse_device)
		return;
	update_mouse_pointer();
	result = mouse_device->lpVtbl->GetDeviceData(mouse_device, sizeof(DIDEVICEOBJECTDATA), data, &count, 0);
	if (result < 0)
	{
		if (result != DIERR_INPUTLOST && result != DIERR_NOTACQUIRED)
			return;
		result = mouse_device->lpVtbl->Acquire(mouse_device);
		if (result < 0)
			return;
		result = mouse_device->lpVtbl->GetDeviceData(mouse_device, sizeof(DIDEVICEOBJECTDATA), data, &count, 0);
		if (result < 0)
			return;
	}
	for (i = 0; i < count; i++)
	{
		switch (data[i].dwOfs)
		{
			case DIMOFS_X:
				mouse_x += (int)data[i].dwData;
				notify_mouse_event(MOUSE_X_AXIS, EVENT_TYPE_ALWAYS);
				break;
			case DIMOFS_Y:
				mouse_y += (int)data[i].dwData;
				notify_mouse_event(MOUSE_Y_AXIS, EVENT_TYPE_ALWAYS);
				break;
			case DIMOFS_Z:
				if ((int)data[i].dwData > 0)
					mouse_wheel = 1.0f;
				else
					mouse_wheel = -1.0f;
				notify_mouse_event(MOUSE_WHEEL, EVENT_TYPE_ALWAYS);
				break;
			case DIMOFS_BUTTON0:
				if (data[i].dwData & 0x80)
				{
					notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_PRESSED);
					left_button_down = 1;
				}
				else
				{
					notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_RELEASED);
					left_button_down = 0;
				}
				break;
			case DIMOFS_BUTTON1:
				if (data[i].dwData & 0x80)
				{
					notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_PRESSED);
					right_button_down = 1;
				}
				else
				{
					notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_RELEASED);
					right_button_down = 0;
				}
				break;
		}
	}
	if (left_button_down)
		notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_DOWN);
	else
		notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_UP);
	if (right_button_down)
		notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_DOWN);
	else
		notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_UP);
}

// FUNCTION: 0x47a730
void mouse_activate_callback(int active)
{
	if (active)
		mouse_device->lpVtbl->Acquire(mouse_device);
}

// FUNCTION: 0x47a750
void deinitialise_mouse(void)
{
	if (mouse_event)
		CloseHandle(mouse_event);
	if (mouse_device)
	{
		mouse_device->lpVtbl->Unacquire(mouse_device);
		mouse_device->lpVtbl->Release(mouse_device);
	}
}

// FUNCTION: 0x47a7a0
void get_mouse_position(float *x, float *y)
{
	if (mouse_device)
	{
		if (!application_video_width || !application_video_height)
		{
			*x = 0.0f;
			*y = 0.0f;
		}
		else
		{
			*x = mouse_x / application_video_width;
			*y = mouse_y / application_video_height;
		}
	}
	else
	{
		*x = 0.0f;
		*y = 0.0f;
	}
}

// FUNCTION: 0x47a800
void update_mouse_pointer(void)
{
	float x;
	float y;

	get_mouse_position(&x, &y);
	draw_mouse_pointer_graphic(x, y);
}

// FUNCTION: 0x47a840
void set_mouse_control(MOUSE_CONTROL index, float value)
{
	switch (index)
	{
		case MOUSE_LEFT_BUTTON:
			if ((int)value)
			{
				notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_PRESSED);
				left_button_down = 1;
			}
			else
			{
				notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_RELEASED);
				left_button_down = 0;
			}
			break;
		case MOUSE_RIGHT_BUTTON:
			if ((int)value)
			{
				notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_PRESSED);
				right_button_down = 1;
			}
			else
			{
				notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_RELEASED);
				right_button_down = 0;
			}
			break;
		case MOUSE_X_AXIS:
			mouse_x = value;
			notify_mouse_event(index, EVENT_TYPE_ALWAYS);
			break;
		case MOUSE_Y_AXIS:
			mouse_y = value;
			notify_mouse_event(index, EVENT_TYPE_ALWAYS);
			break;
		case MOUSE_WHEEL:
			mouse_wheel = value;
			notify_mouse_event(MOUSE_WHEEL, EVENT_TYPE_ALWAYS);
			break;
	}

	if (left_button_down)
		notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_DOWN);
	else
		notify_mouse_event(MOUSE_LEFT_BUTTON, EVENT_TYPE_UP);
	if (right_button_down)
		notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_DOWN);
	else
		notify_mouse_event(MOUSE_RIGHT_BUTTON, EVENT_TYPE_UP);
}
