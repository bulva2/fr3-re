/* \modules5\input\pc\inputsys.c: starts DirectInput and the keyboard, mouse and joystick devices. */

#include <dinput.h>
#include <frametime.h>
#include <winmain.h>
#include <debug.h>
#include <control.h>
#include <inputsys.h>

#define INPUT_JOYSTICK 1
#define INPUT_KEYBOARD 2
#define INPUT_MOUSE 4

extern HRESULT (__stdcall *DirectInput8Create_function)(HANDLE instance, DWORD version, const void *iid, void **object, void *outer);
extern const char IID_IDirectInput8A[];

void deinitialise_input_system(void);

HWND input_window = 0;
int input_system_initialised = 0;
int input_devices = 0;
IDirectInput8 *direct_input = 0;
float input_system_idle_time = 0.0f;
int mouse_cooperative_mode = 1;

// FUNCTION: 0x477e10
void initialise_input_system(int devices)
{
	HRESULT result;

	if (input_system_initialised)
	{
#line 55 "\modules5\input\pc\inputsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Input System already initialised");
	}
	input_devices = devices;
	result = DirectInput8Create_function(application_instance, DIRECTINPUT_VERSION, IID_IDirectInput8A, (void **)&direct_input, 0);
	if (result < 0)
	{
#line 69 "\modules5\input\pc\inputsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create DirectInput Object (0x%lx)", result);
	}
	input_system_initialised = 1;
	initialise_event_system();
	initialise_control_object_system();
	if (input_devices & INPUT_KEYBOARD)
		initialise_keyboard();
	if (input_devices & INPUT_MOUSE)
		initialise_mouse();
	if (input_devices & INPUT_JOYSTICK)
		initialise_joysticks();
	add_shutdown_function(deinitialise_input_system);
}

// FUNCTION: 0x477ef0
int get_input_system_initialised(void)
{
	return input_system_initialised;
}

// FUNCTION: 0x477f00
void update_input_system(void)
{
	set_events_enabled(1);
	if (input_devices & INPUT_KEYBOARD)
		update_keyboard();
	if (input_devices & INPUT_MOUSE)
		update_mouse();
	if (input_devices & INPUT_JOYSTICK)
		update_joysticks();
	input_system_idle_time += frame_time;
}

// FUNCTION: 0x477f60
void deinitialise_input_system(void)
{
	if (input_devices & INPUT_KEYBOARD)
		deinitialise_keyboard();
	if (input_devices & INPUT_MOUSE)
		deinitialise_mouse();
	if (input_devices & INPUT_JOYSTICK)
		deinitialise_joysticks();
	deinitialise_control_object_system();
	if (direct_input)
		direct_input->lpVtbl->Release(direct_input);
}

// FUNCTION: 0x477fb0
float get_input_system_idle_time(void)
{
	return input_system_idle_time;
}

// FUNCTION: 0x477fc0
void reset_input_system_idle_time(void)
{
	input_system_idle_time = 0.0f;
}

// FUNCTION: 0x477fd0
void set_input_window(HWND window)
{
	input_window = window;
	if (input_devices & INPUT_KEYBOARD)
		set_keyboard_window();
	if (input_devices & INPUT_JOYSTICK)
		set_joysticks_window();
	if (input_devices & INPUT_MOUSE)
		set_mouse_window();
}

// FUNCTION: 0x478010
HWND get_input_window(void)
{
	return input_window ? input_window : main_window;
}

// FUNCTION: 0x478030
void set_input_unread_value(int x)
{
	mouse_cooperative_mode = x;
}
