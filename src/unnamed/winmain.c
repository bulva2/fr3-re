/* Windows start-up: WinMain, the main window and its message handler tables, the game thread, the crash log and
   the DirectX DLL probe. Original range 0x408ec0-0x409e45; the file name is unknown (no __FILE__ use). All names
   are ours. The message table still carries Total Immersion Racing's texts. */

#include <stdio.h>
#include <string.h>
#include <windows.h>

#define MAX_HANDLERS 256
#define NUM_LANGUAGES 5
#define NUM_STARTUP_MESSAGES 6

typedef LRESULT (*MESSAGE_HANDLER)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
typedef int (*USER_MESSAGE_HANDLER)(LPARAM lparam);
typedef void (*ACTIVATE_CALLBACK)(int active);
typedef void (*SHUTDOWN_FUNCTION)(void);

typedef struct { UINT msg; MESSAGE_HANDLER handler; } MESSAGE_HANDLER_ENTRY;
typedef struct { int id; USER_MESSAGE_HANDLER handler; } USER_MESSAGE_HANDLER_ENTRY;
typedef struct { int done; SHUTDOWN_FUNCTION function; } SHUTDOWN_ENTRY;
typedef struct { DWORD code; char *name; } EXCEPTION_NAME;

extern int safe_sprintf(char *dst, int size, const char *fmt, ...);
extern void safe_strcpy(char *dst, int size, const char *src);
extern void safe_strcat(char *dst, int size, const char *src);
extern FILE *safe_fopen(const char *filename, const char *mode);
extern int safe_fclose(FILE *fp);
extern void initialise_memory_pools(void);
extern void initialise_zlib_memory_pool(void);
extern int initialise_language(void);
extern void initialise_memory_status(void);
extern int GetDXVersion(DWORD *version, char *version_string, int size);
extern void initialise_cd_audio(void);
extern void initialise_thread_messages(void);
extern int allocate_user_message(void);
extern void set_fpu_control_word(void);
extern void initialise_floating_point(void);
extern int initialise_system_ticks(void);
extern int initialise_file_system(void);
extern void initialise_memory_card(void);
extern void game_main(int argc, char **argv);
extern int current_language;

SHUTDOWN_ENTRY exit_functions[MAX_HANDLERS];
MESSAGE_HANDLER_ENTRY message_handler_table[MAX_HANDLERS];
USER_MESSAGE_HANDLER_ENTRY user_message_handlers[MAX_HANDLERS];
ACTIVATE_CALLBACK activateapp_callbacks[MAX_HANDLERS];
ACTIVATE_CALLBACK activate_callbacks[MAX_HANDLERS];
char module_path[1024];
RECT client_rect;
char last_error_message[2048];
int quit_message_id;
HANDLE game_thread_handle;
char *game_command_line;
int error_message_pending;
HWND main_window;
HINSTANCE application_instance;

void install_crash_handler(void);
void set_current_directory_to_executable(void);
int initialise_application(HINSTANCE instance, int show);
void show_error_message(void);
int create_main_window(HINSTANCE instance, int show);
void game_thread(void);
int add_message_handler(UINT msg, MESSAGE_HANDLER handler);
int add_user_message_handler(int id, USER_MESSAGE_HANDLER handler);
LRESULT handle_user_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT handle_move(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT handle_setcursor(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT handle_close(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT handle_paint(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT handle_syscommand(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT handle_activate(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT handle_activateapp(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
int quit_message_handler(LPARAM lparam);
void run_shutdown_functions(void);
LONG WINAPI crash_handler(EXCEPTION_POINTERS *info);
int load_directx_libraries(void);
void free_directx_libraries(void);
void display_message(char *text, char *extra, UINT type, int separate);

char startup_messages[NUM_STARTUP_MESSAGES][NUM_LANGUAGES][512] = {
	{
		"TIR's Configuration program must be run before running the game.",
		"Vous devez configurer TIR avant de lancer le jeu.",
		"Prima di giocare, è necessario avviare il programma di configurazione di TIR.",
		"TIRs Konfigurationsprogramm muss gestartet werden, bevor das Spiel gestartet werden kann.",
		"Debe ejecutarse el programa de configuración de TIR antes del juego."
	},
	{
		"Would you like to run the configuration program now?",
		"Voulez-vous lancer le programme de configuration~?",
		"Vuoi avviare ora il programma di configurazione?",
		"Möchten Sie nun die Konfigurierung vornehmen?",
		"¿Quieres ejecutar el programa de configuración ahora?"
	},
	{
		"Please insert the Total Immersion Racing CD in your CDROM drive.",
		"Veuillez insérer le CD Total Immersion Racing dans le lecteur de CD-ROM.",
		"Inserisci il CD di Total Immersion Racing nel tuo lettore CD-ROM.",
		"Bitte legen Sie die Spiel-CD von Total Immersion Racing in Ihr CD-ROM-Laufwerk.",
		"Inserta el CD de Total Immersion Racing en la unidad de CD-ROM."
	},
	{
		" is already running.",
		" est déjà ouvert.",
		" è già in esecuzione.",
		" wurde bereits gestartet.",
		" ya se está ejecutando."
	},
	{
		"DirectX 8.1b must be installed to run the game.",
		"DirectX 8.1b doit être installé pour lancer Total Immersion Racing.",
		"DirectX 8.1b deve essere installato perché il gioco funzioni.",
		"DirectX 8.1b muss installiert werden, damit das Spiel gestartet werden kann.",
		"Debe instalarse DirectX 8.1b para ejecutar el juego."
	},
	{
		"This can be run from the game set-up CD.",
		"Ce programme peut être lancé depuis le CD.",
		"Può essere eseguito dal CD di installazione.",
		"Sie können dieses von der Spiel-CD installieren.",
		"Puede ejecutarse desde el CD de instalación del juego."
	}
};
int application_active = 1;
int application_quitting = 0;
DWORD game_thread_id = 0;
DWORD main_thread_id = 0;
int num_message_handlers = 0;
int num_user_message_handlers = 0;
int num_activate_callbacks = 0;
int num_activateapp_callbacks = 0;
int num_shutdown_functions = 0;
HMODULE ddraw_library = NULL;
HMODULE dinput8_library = NULL;
HMODULE d3d9_library = NULL;
HMODULE dsound_library = NULL;
int close_requested = 0;
FARPROC Direct3DCreate9_function = NULL;
FARPROC DirectDrawCreateEx_function = NULL;
FARPROC DirectDrawEnumerateExA_function = NULL;
FARPROC DirectInput8Create_function = NULL;
FARPROC DirectSoundCreate8_function = NULL;
EXCEPTION_NAME exception_names[20] = {
	{ EXCEPTION_ACCESS_VIOLATION, "Access violation" },
	{ EXCEPTION_ARRAY_BOUNDS_EXCEEDED, "Array bounds exceeded" },
	{ EXCEPTION_BREAKPOINT, "Breakpoint" },
	{ EXCEPTION_DATATYPE_MISALIGNMENT, "Datatype misalignment" },
	{ EXCEPTION_FLT_DENORMAL_OPERAND, "Float: Denormal operand" },
	{ EXCEPTION_FLT_DIVIDE_BY_ZERO, "Float: Divide by zero" },
	{ EXCEPTION_FLT_INEXACT_RESULT, "Float: Inexact result" },
	{ EXCEPTION_FLT_INVALID_OPERATION, "Float: Invalid operation" },
	{ EXCEPTION_FLT_OVERFLOW, "Float: Overflow" },
	{ EXCEPTION_FLT_STACK_CHECK, "Float: Stack check" },
	{ EXCEPTION_FLT_UNDERFLOW, "Float: Underflow" },
	{ EXCEPTION_ILLEGAL_INSTRUCTION, "Illegal instruction" },
	{ EXCEPTION_IN_PAGE_ERROR, "In page error" },
	{ EXCEPTION_INT_DIVIDE_BY_ZERO, "Integer: Divide by zero" },
	{ EXCEPTION_INT_OVERFLOW, "Integer: Overflow" },
	{ EXCEPTION_INVALID_DISPOSITION, "Invalid disposition" },
	{ EXCEPTION_NONCONTINUABLE_EXCEPTION, "Non-continuable exception" },
	{ EXCEPTION_PRIV_INSTRUCTION, "Privilaged instruction" },
	{ EXCEPTION_SINGLE_STEP, "Single step" },
	{ EXCEPTION_STACK_OVERFLOW, "Stack overflow" }
};

// FUNCTION: 0x408ec0
int PASCAL WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR cmdline, int show)
{
	MSG msg;
	DWORD version;

	initialise_language();
	if (OpenMutexA(MUTEX_ALL_ACCESS, FALSE, "RAZORWORKS-FR3"))
	{
		display_message("FR3", " is already running.", MB_ICONEXCLAMATION, 0);
		return 0;
	}
	CreateMutexA(NULL, FALSE, "RAZORWORKS-FR3");
	CoInitializeEx(NULL, 0);
	initialise_memory_pools();
	install_crash_handler();
	set_current_directory_to_executable();
	unlink("debug.log");
	main_thread_id = GetCurrentThreadId();
	error_message_pending = 0;
	application_active = 1;
	initialise_memory_status();
	if (!load_directx_libraries())
	{
		free_directx_libraries();
		display_message("DirectX 8.1b must be installed to run the game.", "This can be run from the game set-up CD.",
			MB_ICONEXCLAMATION, 1);
		return 0;
	}
	GetDXVersion(&version, NULL, 0);
	if (version < 0x90000)
		display_message("DirectX 9.0 must be installed to run the game.", "This can be run from the game set-up CD.",
			MB_ICONEXCLAMATION, 1);
	if (!initialise_application(instance, show))
	{
		free_directx_libraries();
		show_error_message();
		return 0;
	}
	application_instance = instance;
	num_user_message_handlers = 0;
	num_message_handlers = 0;
	num_activate_callbacks = 0;
	num_activateapp_callbacks = 0;
	add_message_handler(WM_USER, handle_user_message);
	add_message_handler(WM_SETCURSOR, handle_setcursor);
	add_message_handler(WM_PAINT, handle_paint);
	add_message_handler(WM_MOVE, handle_move);
	add_message_handler(WM_SYSCOMMAND, handle_syscommand);
	add_message_handler(WM_CLOSE, handle_close);
	add_message_handler(WM_ACTIVATE, handle_activate);
	add_message_handler(WM_ACTIVATEAPP, handle_activateapp);
	initialise_cd_audio();
	initialise_thread_messages();
	quit_message_id = allocate_user_message();
	add_user_message_handler(quit_message_id, quit_message_handler);
	set_fpu_control_word();
	initialise_floating_point();
	initialise_system_ticks();
	initialise_zlib_memory_pool();
	initialise_file_system();
	initialise_memory_card();
	game_command_line = cmdline;
	game_thread_handle = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)game_thread, NULL, 0, &game_thread_id);
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
	while (GetMessageA(&msg, main_window, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}
	free_directx_libraries();
	CoUninitialize();
	return msg.wParam;
}

// FUNCTION: 0x409110
void set_current_directory_to_executable(void)
{
	char *p;

	GetModuleFileNameA(NULL, module_path, sizeof(module_path));
	p = module_path + strlen(module_path);
	while (*p != '\\' && p > module_path)
		p--;
	if (*p == '\\')
	{
		*p = '\0';
		SetCurrentDirectoryA(module_path);
	}
}

// FUNCTION: 0x409170
LRESULT CALLBACK window_procedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	int i;

	if (!application_quitting)
	{
		for (i = 0; i < num_message_handlers; i++)
		{
			if (msg == message_handler_table[i].msg)
			{
				if (application_quitting)
					return 0;
				return message_handler_table[i].handler(hwnd, msg, wparam, lparam);
			}
		}
	}
	return DefWindowProcA(hwnd, msg, wparam, lparam);
}

// FUNCTION: 0x4091e0
void show_error_message(void)
{
	if (error_message_pending)
		MessageBoxA(main_window, last_error_message, "ERROR", MB_OK);
}

// FUNCTION: 0x409210
int initialise_application(HINSTANCE instance, int show)
{
	return create_main_window(instance, show) != 0;
}

// FUNCTION: 0x409220
void exit_application(void)
{
	SendMessageA(main_window, WM_USER, quit_message_id, 0);
	Sleep(INFINITE);
}

// FUNCTION: 0x409250
int create_main_window(HINSTANCE instance, int show)
{
	WNDCLASSA wc;
	char title[1024];

	wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = window_procedure;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = instance;
	wc.hIcon = LoadIconA(instance, IDI_APPLICATION);
	wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
	wc.hbrBackground = GetStockObject(NULL_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = "FR3";
	RegisterClassA(&wc);
	safe_sprintf(title, sizeof(title), "%s", "FR3");
	main_window = CreateWindowExA(0, "FR3", title, WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX, 0, 0, 200, 20, NULL,
		NULL, instance, NULL);
	if (!main_window)
		return 0;
	ShowWindow(main_window, show);
	SetForegroundWindow(main_window);
	UpdateWindow(main_window);
	return 1;
}

// FUNCTION: 0x409340
void game_thread(void)
{
	char arguments[32][64];
	char *argv[32];
	int argc;
	int len;
	char *p;

	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
	safe_strcpy(arguments[0], 64, "APPLICATION");
	argv[0] = arguments[0];
	argc = 1;
	p = game_command_line;
	len = 0;
	while (*p)
	{
		while (*p != ' ' && *p != '\0')
		{
			arguments[argc][len] = *p;
			len++;
			p++;
		}
		if (*p == ' ')
			p++;
		arguments[argc][len] = '\0';
		argv[argc] = arguments[argc];
		argc++;
		len = 0;
	}
	set_fpu_control_word();
	initialise_floating_point();
	game_main(argc, argv);
}

// FUNCTION: 0x409410
int add_message_handler(UINT msg, MESSAGE_HANDLER handler)
{
	int i;

	for (i = 0; i < num_message_handlers; i++)
	{
		if (msg == message_handler_table[i].msg)
			return 0;
	}
	message_handler_table[num_message_handlers].handler = handler;
	message_handler_table[num_message_handlers].msg = msg;
	num_message_handlers++;
	return 1;
}

// FUNCTION: 0x409470
void remove_message_handler(UINT msg)
{
	int i;

	for (i = 0; i < num_message_handlers; i++)
	{
		if (message_handler_table[i].msg == msg)
		{
			int size = (num_message_handlers - (i + 1)) * sizeof(MESSAGE_HANDLER_ENTRY);
			if (size)
				memcpy(&message_handler_table[i], &message_handler_table[i + 1], size);
			num_message_handlers--;
		}
	}
}

// FUNCTION: 0x4094f0
int add_user_message_handler(int id, USER_MESSAGE_HANDLER handler)
{
	int i;

	for (i = 0; i < num_user_message_handlers; i++)
	{
		if (id == user_message_handlers[i].id)
			return 0;
	}
	user_message_handlers[num_user_message_handlers].handler = handler;
	user_message_handlers[num_user_message_handlers].id = id;
	num_user_message_handlers++;
	return 1;
}

// FUNCTION: 0x409550
int add_activate_callback(ACTIVATE_CALLBACK callback)
{
	int i;

	for (i = 0; i < num_activate_callbacks; i++)
	{
		if (callback == activate_callbacks[i])
			return 0;
	}
	activate_callbacks[num_activate_callbacks] = callback;
	num_activate_callbacks++;
	return 1;
}

// FUNCTION: 0x4095a0
int add_activateapp_callback(ACTIVATE_CALLBACK callback)
{
	int i;

	for (i = 0; i < num_activateapp_callbacks; i++)
	{
		if (callback == activateapp_callbacks[i])
			return 0;
	}
	activateapp_callbacks[num_activateapp_callbacks] = callback;
	num_activateapp_callbacks++;
	return 1;
}

// FUNCTION: 0x4095f0
void add_shutdown_function(SHUTDOWN_FUNCTION function)
{
	int i;

	for (i = 0; i < num_shutdown_functions; i++)
	{
		if (function == exit_functions[i].function)
			return;
	}
	exit_functions[num_shutdown_functions].function = function;
	exit_functions[num_shutdown_functions].done = 0;
	num_shutdown_functions++;
}

// FUNCTION: 0x409640
LRESULT handle_user_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	int i;

	for (i = 0; i < num_user_message_handlers; i++)
	{
		if (wparam == user_message_handlers[i].id)
			return user_message_handlers[i].handler(lparam);
	}
	return 0;
}

// FUNCTION: 0x409670
LRESULT handle_move(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	GetClientRect(main_window, &client_rect);
	ClientToScreen(main_window, (POINT *)&client_rect.left);
	ClientToScreen(main_window, (POINT *)&client_rect.right);
	return 0;
}

// FUNCTION: 0x4096b0
LRESULT handle_setcursor(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	SetCursor(NULL);
	return 1;
}

// FUNCTION: 0x4096c0
LRESULT handle_close(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	close_requested = 1;
	return 0;
}

// FUNCTION: 0x4096d0
LRESULT handle_paint(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	PAINTSTRUCT ps;

	BeginPaint(hwnd, &ps);
	EndPaint(hwnd, &ps);
	return 1;
}

// FUNCTION: 0x409700
LRESULT handle_syscommand(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (LOWORD(wparam))
	{
		case SC_SCREENSAVE:
		case SC_MONITORPOWER:
			return 0;
	}
	return DefWindowProcA(main_window, msg, wparam, lparam);
}

// FUNCTION: 0x409730
LRESULT handle_activate(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	int active;
	int i;

	active = LOWORD(wparam) != WA_INACTIVE;
	for (i = 0; i < num_activate_callbacks; i++)
	{
		if (activate_callbacks[i])
			activate_callbacks[i](active);
	}
	application_active = active;
	if (active)
		SetActiveWindow(main_window);
	return 0;
}

// FUNCTION: 0x409790
LRESULT handle_activateapp(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	int active;
	int i;

	active = LOWORD(wparam) != 0;
	for (i = 0; i < num_activateapp_callbacks; i++)
	{
		if (activateapp_callbacks[i])
			activateapp_callbacks[i](active);
	}
	if (active)
		application_active = 1;
	return 0;
}

// FUNCTION: 0x4097f0
int quit_message_handler(LPARAM lparam)
{
	run_shutdown_functions();
	if (error_message_pending)
		MessageBoxA(GetDesktopWindow(), last_error_message, "ERROR", MB_TOPMOST | MB_SETFOREGROUND);
	PostMessageA(main_window, WM_QUIT, 0, 0);
	PostQuitMessage(0);
	return 0;
}

// FUNCTION: 0x409840
void run_shutdown_functions(void)
{
	int i;

	application_quitting = 1;
	SetThreadPriority(game_thread_handle, THREAD_PRIORITY_IDLE);
	for (i = num_shutdown_functions - 1; i >= 0; i--)
	{
		if (!exit_functions[i].done)
		{
			exit_functions[i].function();
			exit_functions[i].done = 1;
		}
	}
}

// FUNCTION: 0x4098b0
void install_crash_handler(void)
{
	SetUnhandledExceptionFilter(crash_handler);
}

// FUNCTION: 0x4098c0
LONG WINAPI crash_handler(EXCEPTION_POINTERS *info)
{
	FILE *fp;
	EXCEPTION_RECORD *record;
	CONTEXT *context;
	DWORD *stack;
	int i;

	fp = safe_fopen("crash.log", "w");
	if (fp)
	{
		/* __DATE__ and __TIME__ of the original build */
		fprintf(fp, "Executable build date: %s\n", "Dec 20 2004");
		fprintf(fp, "Executable build time: %s\n\n", "15:50:31");
		fprintf(fp, "Crash details:\n\n");
		record = info->ExceptionRecord;
		context = info->ContextRecord;
		fprintf(fp, "Location: %08x\n", record->ExceptionAddress);
		for (i = 0; i < 20; i++)
		{
			if (exception_names[i].code == record->ExceptionCode)
				fprintf(fp, "Reason: %s\n", exception_names[i].name);
		}
		switch (record->ExceptionCode)
		{
			case EXCEPTION_ACCESS_VIOLATION:
				if (record->NumberParameters == 2)
				{
					if (record->ExceptionInformation[0] == 0)
						fprintf(fp, "Tried to read from memory location: 0x%08x", record->ExceptionInformation[1]);
					else
						fprintf(fp, "Tried to write to memory location: 0x%08x", record->ExceptionInformation[1]);
				}
				break;
		}
		fprintf(fp, "\n\n");
		fprintf(fp, "Register dump:\n");
		fprintf(fp, "EAX: 0x%08x\n", context->Eax);
		fprintf(fp, "EBX: 0x%08x\n", context->Ebx);
		fprintf(fp, "ECX: 0x%08x\n", context->Ecx);
		fprintf(fp, "EDX: 0x%08x\n", context->Edx);
		fprintf(fp, "EDI: 0x%08x\n", context->Edi);
		fprintf(fp, "ESI: 0x%08x\n", context->Esi);
		fprintf(fp, "EBP: 0x%08x\n", context->Ebp);
		fprintf(fp, "ESP: 0x%08x\n", context->Esp);
		fprintf(fp, "EIP: 0x%08x\n", context->Eip);
		fprintf(fp, "\n\n");
		fprintf(fp, "Floating point details:\n");
		fprintf(fp, "Control word: 0x%08x\n", context->FloatSave.ControlWord);
		fprintf(fp, "Status word: 0x%08x\n", context->FloatSave.StatusWord);
		for (i = 0; i < 8; i++)
			fprintf(fp, "ST(%d): %02x%02x%02x%02x%02x%02x%02x%02x%02x%02x\n", i,
				context->FloatSave.RegisterArea[i * 10 + 0], context->FloatSave.RegisterArea[i * 10 + 1],
				context->FloatSave.RegisterArea[i * 10 + 2], context->FloatSave.RegisterArea[i * 10 + 3],
				context->FloatSave.RegisterArea[i * 10 + 4], context->FloatSave.RegisterArea[i * 10 + 5],
				context->FloatSave.RegisterArea[i * 10 + 6], context->FloatSave.RegisterArea[i * 10 + 7],
				context->FloatSave.RegisterArea[i * 10 + 8], context->FloatSave.RegisterArea[i * 10 + 9]);
		fprintf(fp, "\n\nStack dump:\n");
		stack = (DWORD *)context->Esp;
		for (i = 0; i < 16; i++)
		{
			if (!IsBadReadPtr(stack, 4))
				fprintf(fp, "%08x\n", *stack);
			else
				fprintf(fp, "Invalid\n");
			stack++;
		}
		fflush(fp);
		safe_fclose(fp);
	}
	return 0;
}

// FUNCTION: 0x409b80
int load_directx_libraries(void)
{
	ddraw_library = LoadLibraryA("ddraw.dll");
	if (!ddraw_library)
		return 0;
	dinput8_library = LoadLibraryA("dinput8.dll");
	if (!dinput8_library)
		return 0;
	d3d9_library = LoadLibraryA("d3d9.dll");
	if (!d3d9_library)
		return 0;
	dsound_library = LoadLibraryA("dsound.dll");
	if (!dsound_library)
		return 0;
	DirectDrawCreateEx_function = GetProcAddress(ddraw_library, "DirectDrawCreateEx");
	DirectDrawEnumerateExA_function = GetProcAddress(ddraw_library, "DirectDrawEnumerateExA");
	DirectInput8Create_function = GetProcAddress(dinput8_library, "DirectInput8Create");
	Direct3DCreate9_function = GetProcAddress(d3d9_library, "Direct3DCreate9");
	DirectSoundCreate8_function = GetProcAddress(dsound_library, "DirectSoundCreate8");
	return 1;
}

// FUNCTION: 0x409c50
void free_directx_libraries(void)
{
	DirectDrawCreateEx_function = NULL;
	DirectDrawEnumerateExA_function = NULL;
	DirectInput8Create_function = NULL;
	Direct3DCreate9_function = NULL;
	DirectSoundCreate8_function = NULL;
	if (ddraw_library)
	{
		FreeLibrary(ddraw_library);
		ddraw_library = NULL;
	}
	if (dinput8_library)
	{
		FreeLibrary(dinput8_library);
		dinput8_library = NULL;
	}
	if (d3d9_library)
	{
		FreeLibrary(d3d9_library);
		d3d9_library = NULL;
	}
	if (dsound_library)
	{
		FreeLibrary(dsound_library);
		dsound_library = NULL;
	}
}

// FUNCTION: 0x409d00
void display_message(char *text, char *extra, UINT type, int separate)
{
	char buffer[1024];
	int offset;
	int i;

	switch (current_language)
	{
		case 0:
		case 1:
			offset = 0;
			break;
		default:
			offset = 0;
			break;
		case 3:
			offset = 0x600;
			break;
		case 2:
			offset = 0x200;
			break;
		case 4:
			offset = 0x400;
			break;
		case 5:
			offset = 0x800;
			break;
	}
	for (i = 0; i < sizeof(startup_messages) / sizeof(startup_messages[0]); i++)
	{
		if (!strcmp(text, startup_messages[i][0]))
		{
			safe_strcpy(buffer, sizeof(buffer), startup_messages[i][0] + offset);
			break;
		}
	}
	if (i == sizeof(startup_messages) / sizeof(startup_messages[0]))
		safe_strcpy(buffer, sizeof(buffer), text);
	if (extra)
	{
		for (i = 0; i < sizeof(startup_messages) / sizeof(startup_messages[0]); i++)
		{
			if (!strcmp(extra, startup_messages[i][0]))
			{
				if (separate)
					safe_strcat(buffer, sizeof(buffer), "\n\n");
				safe_strcat(buffer, sizeof(buffer), startup_messages[i][0] + offset);
				break;
			}
		}
	}
	MessageBoxA(NULL, buffer, "", type);
}
