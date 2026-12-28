/* The input system (inputsys.c) and the parts of the device files it drives. Header name is ours. */
#ifndef INPUTSYS_H
#define INPUTSYS_H

#include <dinput.h>

extern IDirectInput8 *direct_input;

extern void update_input_system(void);
extern void set_input_window(HWND window);
extern HWND get_input_window(void);
extern void reset_input_system_idle_time(void);

/* keyboard.c */
extern void initialise_keyboard(void);
extern void set_keyboard_window(void);
extern void deinitialise_keyboard(void);
extern void update_keyboard(void);
extern void add_character_handler(LRESULT (*handler)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam));
extern void remove_character_handler(void);

/* mouse.c */
extern void initialise_mouse(void);
extern void set_mouse_window(void);
extern void update_mouse(void);
extern void deinitialise_mouse(void);

/* joystick.c */
extern void initialise_joysticks(void);
extern void set_joysticks_window(void);
extern void update_joysticks(void);
extern void deinitialise_joysticks(void);
extern void initialise_input_system(int devices);
extern float get_input_system_idle_time(void);

#endif
