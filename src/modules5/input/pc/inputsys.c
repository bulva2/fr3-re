/* \modules5\input\pc\inputsys.c: starts DirectInput and the keyboard, mouse and joystick devices. */

#include <winmain.h>
#include <debug.h>

typedef long HRESULT;
typedef unsigned long ULONG;

#define DIRECTINPUT_VERSION 0x800

#define INPUT_JOYSTICK 1
#define INPUT_KEYBOARD 2
#define INPUT_MOUSE 4

/* The start of the IDirectInput8 interface, as much as is used here. */
typedef struct IDirectInput8 IDirectInput8;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectInput8 *self, const void *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectInput8 *self);
	ULONG (__stdcall *Release)(IDirectInput8 *self);
} IDirectInput8Vtbl;

struct IDirectInput8
{
	const IDirectInput8Vtbl *lpVtbl;
};

extern HANDLE application_instance;
extern float frame_time;
extern HRESULT (__stdcall *DirectInput8Create_function)(HANDLE instance, DWORD version, const void *iid, void **object, void *outer);
extern const char data_597024[];

extern void func_47a970(void);
extern void func_479b50(void);
extern void func_478040(void);
extern void func_47a240(void);
extern void func_4784d0(void);
extern void func_47bc60(int x);
extern void func_47a4e0(void);
extern void func_478230(void);
extern void func_478840(void);
extern void func_47a750(void);
extern void func_478e30(void);
extern void func_47a230(void);
extern void func_4781e0(void);
extern void func_478780(void);
extern void func_47a440(void);
extern void func_478140(void);

void deinitialise_input_system(void);

HWND input_window = 0;
int input_system_initialised = 0;
int input_devices = 0;
IDirectInput8 *direct_input = 0;
float input_system_idle_time = 0.0f;
int data_59075c = 1;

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
	result = DirectInput8Create_function(application_instance, DIRECTINPUT_VERSION, data_597024, (void **)&direct_input, 0);
	if (result < 0)
	{
#line 69 "\modules5\input\pc\inputsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create DirectInput Object (0x%lx)", result);
	}
	input_system_initialised = 1;
	func_47a970();
	func_479b50();
	if (input_devices & INPUT_KEYBOARD)
		func_478040();
	if (input_devices & INPUT_MOUSE)
		func_47a240();
	if (input_devices & INPUT_JOYSTICK)
		func_4784d0();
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
	func_47bc60(1);
	if (input_devices & INPUT_KEYBOARD)
		func_478230();
	if (input_devices & INPUT_MOUSE)
		func_47a4e0();
	if (input_devices & INPUT_JOYSTICK)
		func_478840();
	input_system_idle_time += frame_time;
}

// FUNCTION: 0x477f60
void deinitialise_input_system(void)
{
	if (input_devices & INPUT_KEYBOARD)
		func_4781e0();
	if (input_devices & INPUT_MOUSE)
		func_47a750();
	if (input_devices & INPUT_JOYSTICK)
		func_478e30();
	func_47a230();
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
		func_478140();
	if (input_devices & INPUT_JOYSTICK)
		func_478780();
	if (input_devices & INPUT_MOUSE)
		func_47a440();
}

// FUNCTION: 0x478010
HWND get_input_window(void)
{
	return input_window ? input_window : main_window;
}

// FUNCTION: 0x478030
void func_478030(int x)
{
	data_59075c = x;
}
