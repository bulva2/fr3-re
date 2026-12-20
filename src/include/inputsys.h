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
extern void func_478040(void);
extern void func_478140(void);
extern void func_4781e0(void);
extern void func_478230(void);
extern void add_character_handler(LRESULT (*handler)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam));
extern void remove_character_handler(void);

/* mouse.c */
extern void func_47a240(void);
extern void func_47a440(void);
extern void func_47a4e0(void);
extern void func_47a750(void);

/* joystick.c */
extern void func_4784d0(void);
extern void func_478780(void);
extern void func_478840(void);
extern void func_478e30(void);

#endif
