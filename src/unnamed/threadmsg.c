/* Thread messages: user message ids for the main window, and a way for the game thread to run a function on the
   main (window) thread. Original range 0x409e50-0x409eee; file name unknown. All names are ours. */

#include <windows.h>

typedef int (*THREAD_FUNCTION)(LPARAM arg);

extern HWND main_window;
extern DWORD main_thread_id;
extern int add_user_message_handler(int id, int (*handler)(LPARAM lparam));

int last_user_message = 0;
THREAD_FUNCTION thread_function = 0;
int thread_result;
int thread_message_id;

int thread_message_handler(LPARAM arg);

// FUNCTION: 0x409e50
int allocate_user_message(void)
{
	return ++last_user_message;
}

// FUNCTION: 0x409e70
void initialise_thread_messages(void)
{
	thread_message_id = allocate_user_message();
	add_user_message_handler(thread_message_id, thread_message_handler);
}

// FUNCTION: 0x409e90
int call_in_main_thread(THREAD_FUNCTION function, LPARAM arg)
{
	if (GetCurrentThreadId() == main_thread_id)
		thread_result = function(arg);
	else
	{
		thread_function = function;
		SendMessageA(main_window, WM_USER, thread_message_id, arg);
	}
	return thread_result;
}

// FUNCTION: 0x409ee0
int thread_message_handler(LPARAM arg)
{
	thread_result = thread_function(arg);
	return 0;
}
