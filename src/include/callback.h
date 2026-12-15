/* More of winmain.c: handlers and callbacks. Kept out of winmain.h, where more declarations would move files.c's
   globals. Header name is ours. */
#ifndef CALLBACK_H
#define CALLBACK_H

#include <windows.h>

extern void remove_message_handler(UINT msg);
extern int add_activateapp_callback(void (*callback)(int active));
extern int add_activate_callback(void (*callback)(int active));

#endif
