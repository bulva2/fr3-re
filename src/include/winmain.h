/* The application's window, message handlers and shutdown functions (src/unnamed/winmain.c). Header name is ours. */
#ifndef WINMAIN_H
#define WINMAIN_H

#include <windows.h>

extern HWND main_window;
extern HINSTANCE application_instance;
extern int application_quitting;

extern int add_message_handler(UINT msg, LRESULT (*handler)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam));
extern void add_shutdown_function(void (*function)(void));
extern void exit_application(void);

#endif
