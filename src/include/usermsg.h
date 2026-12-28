/* threadmsg.c and winmain.c: having a function called in the main thread, and handling the window's own messages. Header name is ours. */
#ifndef USERMSG_H
#define USERMSG_H

#include <windows.h>

typedef int (*THREAD_FUNCTION)(LPARAM arg);
typedef int (*USER_MESSAGE_HANDLER)(LPARAM lparam);

extern int call_in_main_thread(THREAD_FUNCTION function, LPARAM arg);
extern int add_user_message_handler(int id, USER_MESSAGE_HANDLER handler);

#endif
