/* \modules5\input\pc\keyboard.c: reads the keyboard through DirectInput and raises its events. */

#include <string.h>
#include <dinput.h>
#include <winmain.h>
#include <callback.h>
#include <debug.h>
#include <control.h>

#define NUM_KEYS 256

extern IDirectInput8 *direct_input;
extern const char data_596eb4[];
extern const char data_59b2f4[];
extern int data_582ab0;

extern HWND get_input_window(void);
extern void reset_input_system_idle_time(void);
extern char *get_dx_error_name(long code);
extern void func_47ab70(int player, EVENT_TYPE event_type, int key, int modifiers, int down);

void keyboard_activate_callback(int active);

unsigned char keyboard_state[NUM_KEYS];
unsigned char previous_keyboard_state[NUM_KEYS];
IDirectInputDevice8 *keyboard_device;

// FUNCTION: 0x478040
void func_478040(void)
{
	HWND window = get_input_window();
	HRESULT result;

	result = direct_input->lpVtbl->CreateDevice(direct_input, data_596eb4, &keyboard_device, 0);
	if (result < 0)
	{
#line 46 "\modules5\input\pc\keyboard.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create keyboard device (0x%lx)", result);
	}
	result = keyboard_device->lpVtbl->SetDataFormat(keyboard_device, data_59b2f4);
	if (result < 0)
	{
#line 56 "\modules5\input\pc\keyboard.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set the data format (0x%lx)", result);
	}
	result = keyboard_device->lpVtbl->SetCooperativeLevel(keyboard_device, window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
	if (result < 0)
	{
#line 66 "\modules5\input\pc\keyboard.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set cooperative level (0x%lx)", result);
	}
	keyboard_device->lpVtbl->Acquire(keyboard_device);
	memset(keyboard_state, 0, sizeof(keyboard_state));
	memset(previous_keyboard_state, 0, sizeof(previous_keyboard_state));
	add_activate_callback(keyboard_activate_callback);
}

// FUNCTION: 0x478140
void func_478140(void)
{
	HWND window = get_input_window();
	HRESULT result;

	result = keyboard_device->lpVtbl->Unacquire(keyboard_device);
	if (result < 0)
	{
#line 111 "\modules5\input\pc\keyboard.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to unacquire keyboard device (%s)", get_dx_error_name(result));
	}
	result = keyboard_device->lpVtbl->SetCooperativeLevel(keyboard_device, window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
	if (result < 0)
	{
#line 121 "\modules5\input\pc\keyboard.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set cooperative level (0x%lx)", result);
	}
	keyboard_device->lpVtbl->Acquire(keyboard_device);
}

// FUNCTION: 0x4781e0
void func_4781e0(void)
{
	if (keyboard_device)
	{
		keyboard_device->lpVtbl->Unacquire(keyboard_device);
		keyboard_device->lpVtbl->Release(keyboard_device);
	}
}

// FUNCTION: 0x478210
void keyboard_activate_callback(int active)
{
	if (active)
		keyboard_device->lpVtbl->Acquire(keyboard_device);
}

// FUNCTION: 0x478230
void func_478230(void)
{
	HRESULT result;
	int modifiers;
	int key;
	int player;

	result = keyboard_device->lpVtbl->GetDeviceState(keyboard_device, sizeof(keyboard_state), keyboard_state);
	if (result < 0)
	{
		if (result == DIERR_NOTACQUIRED || result == DIERR_INPUTLOST)
		{
			keyboard_device->lpVtbl->Acquire(keyboard_device);
			return;
		}
	}
	modifiers = 0;
	if (keyboard_state[DIK_LMENU])
		modifiers |= KEY_ALT;
	if (keyboard_state[DIK_LSHIFT])
		modifiers |= KEY_SHIFT;
	if (keyboard_state[DIK_LCONTROL])
		modifiers |= KEY_CONTROL;
	keyboard_state[DIK_LMENU] = 0;
	keyboard_state[DIK_LSHIFT] = 0;
	keyboard_state[DIK_LCONTROL] = 0;
	for (key = 0; key < NUM_KEYS; key++)
	{
		if (keyboard_state[key] != previous_keyboard_state[key])
		{
			reset_input_system_idle_time();
			if (keyboard_state[key])
			{
				for (player = 0; player < data_582ab0; player++)
					func_47ab70(player, EVENT_TYPE_PRESSED, key, modifiers, 1);
			}
			else
			{
				for (player = 0; player < data_582ab0; player++)
					func_47ab70(player, EVENT_TYPE_RELEASED, key, modifiers, 0);
			}
		}
		else
		{
			for (player = 0; player < data_582ab0; player++)
			{
				if (keyboard_state[key] && previous_keyboard_state[key])
					func_47ab70(player, EVENT_TYPE_DOWN, key, modifiers, 1);
				if (!keyboard_state[key] && !previous_keyboard_state[key])
					func_47ab70(player, EVENT_TYPE_UP, key, modifiers, 0);
			}
		}
		for (player = 0; player < data_582ab0; player++)
			func_47ab70(player, EVENT_TYPE_ALWAYS, key, modifiers, keyboard_state[key] != 0);
	}
	memcpy(previous_keyboard_state, keyboard_state, sizeof(previous_keyboard_state));
}

// FUNCTION: 0x478430
int is_key_down(int key)
{
	keyboard_device->lpVtbl->Acquire(keyboard_device);
	if (keyboard_device->lpVtbl->GetDeviceState(keyboard_device, sizeof(keyboard_state), keyboard_state) == 0 && keyboard_state[key])
		return 1;
	return 0;
}

// FUNCTION: 0x478480
void add_character_handler(LRESULT (*handler)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam))
{
	if (!add_message_handler(WM_CHAR, handler))
	{
#line 342 "\modules5\input\pc\keyboard.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to register user message function");
	}
}

// FUNCTION: 0x4784c0
void remove_character_handler(void)
{
	remove_message_handler(WM_CHAR);
}
