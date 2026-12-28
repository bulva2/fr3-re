/* The window of Razorworks' development tool: tabs of Windows controls around the game's window. All names but the file's
   are ours. */

#include <math.h>
#include <string.h>
#include <windows.h>
#include <wintool.h>
#include <control.h>
#include <debug.h>
#include <inputsys.h>
#include <memalloc.h>
#include <safemem.h>
#include <safestr.h>
#include <soundsys.h>
#include <tool.h>
#include <winmain.h>

#define CBN_SELCHANGE 1
#define LBN_SELCHANGE 1

#define MAX_TOOL_TABS 10

typedef struct
{
	HWND window;
	TOOL_MESSAGE_FUNCTION function;
} TOOL_TAB_CONTROL;

typedef struct
{
	HWND window;
	TOOL_MESSAGE_FUNCTION function;
	TOOL_TAB_CONTROL *controls;
	int number_of_controls;
} TOOL_TAB;

extern void set_display_window(HWND window);

char *tool_control_class_names[NUM_TOOL_CONTROLS] =
{
	"",
	"BUTTON",
	"BUTTON",
	"COMBOBOX",
	"EDIT",
	"LISTBOX",
	"SysListView32",
	"SCROLLBAR",
	"SCROLLBAR",
	"msctls_trackbar32",
	"msctls_trackbar32",
	"STATIC",
	""
};

int tool_control_styles[NUM_TOOL_CONTROLS] =
{
	0,
	0x50010000,
	0x50010003,
	0x50300003,
	0x50800000,
	0x50000000,
	0x50000001,
	0x50000000,
	0x50000001,
	0x50000018,
	0x50000018,
	0x50000000,
	0
};

HWND tool_window = 0;
HWND tool_tab_window = 0;
HWND tool_game_window = 0;
HWND tool_saved_input_window = 0;
int current_tool_tab = 0;
int number_of_tool_tabs = 0;
void (*tool_start_function)(void) = 0;
void (*tool_update_function)(void) = 0;
void (*tool_mouse_move_function)(int x, int y, int keys) = 0;
void (*tool_mouse_button_function)(int x, int y, int left_down, int right_down, int left_up, int right_up, int control,
	int shift) = 0;
void (*tool_mouse_wheel_function)(int keys) = 0;
void *tool_unread_pointer = 0;

TOOL_TAB tool_tabs[MAX_TOOL_TABS];
MEMORY_POOL tool_memory_pool;

void run_tool_thread(void);
LRESULT CALLBACK tool_game_window_procedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK tool_tab_window_procedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
TOOL_TAB_CONTROL *get_tool_tab_control(HWND window, int tab);
void notify_tool_mouse_move(EVENT *event);
void notify_tool_mouse_button(EVENT *event);
void select_tool_tab(int tab);
void set_tool_window_font(HWND window);

// FUNCTION: 0x48f790
void initialise_tool(void (*function)(void))
{
	WNDCLASSEXA window_class;

	memset(tool_tabs, 0, sizeof(tool_tabs));
	tool_memory_pool = create_memory_pool("TOOL");
	tool_start_function = function;

	memset(&window_class, 0, sizeof(window_class));
	window_class.cbSize = sizeof(window_class);
	window_class.style = CS_NOCLOSE;
	window_class.lpfnWndProc = tool_game_window_procedure;
	window_class.cbClsExtra = 0;
	window_class.cbWndExtra = 0;
	window_class.hInstance = application_instance;
	window_class.hIcon = LoadIconA(0, IDI_APPLICATION);
	window_class.hCursor = LoadCursorA(0, IDC_ARROW);
	window_class.hbrBackground = GetStockObject(GRAY_BRUSH);
	window_class.lpszMenuName = 0;
	window_class.lpszClassName = "TOOL_WIN_CLASS";
	window_class.hIconSm = LoadIconA(0, IDI_APPLICATION);
	if (!RegisterClassExA(&window_class))
	{
#line 194 "\modules5\tool\tool.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to register class");
	}

	memset(&window_class, 0, sizeof(window_class));
	window_class.cbSize = sizeof(window_class);
	window_class.style = 0;
	window_class.lpfnWndProc = tool_tab_window_procedure;
	window_class.cbClsExtra = 0;
	window_class.cbWndExtra = 0;
	window_class.hInstance = application_instance;
	window_class.hIcon = LoadIconA(0, IDI_APPLICATION);
	window_class.hCursor = LoadCursorA(0, IDC_ARROW);
	window_class.hbrBackground = (HBRUSH)(COLOR_SCROLLBAR + 1);
	window_class.lpszMenuName = 0;
	window_class.lpszClassName = "TOOL_TAB_CLASS";
	window_class.hIconSm = LoadIconA(0, IDI_APPLICATION);
	if (!RegisterClassExA(&window_class))
	{
#line 218 "\modules5\tool\tool.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to register class");
	}

	memset(&window_class, 0, sizeof(window_class));
	window_class.cbSize = sizeof(window_class);
	window_class.style = 0;
	window_class.lpfnWndProc = tool_game_window_procedure;
	window_class.cbClsExtra = 0;
	window_class.cbWndExtra = 0;
	window_class.hInstance = application_instance;
	window_class.hIcon = LoadIconA(0, IDI_APPLICATION);
	window_class.hCursor = LoadCursorA(0, IDC_ARROW);
	window_class.hbrBackground = (HBRUSH)(COLOR_SCROLLBAR + 1);
	window_class.lpszMenuName = 0;
	window_class.lpszClassName = "GAME_WINDOW_CLASS";
	window_class.hIconSm = LoadIconA(0, IDI_APPLICATION);
	if (!RegisterClassExA(&window_class))
	{
#line 242 "\modules5\tool\tool.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to register class");
	}

	CreateThread(0, 0, (LPTHREAD_START_ROUTINE)run_tool_thread, 0, 0, 0);
}

// FUNCTION: 0x48f9d0
void deinitialise_tool(void)
{
	int tab;

	for (tab = 0; tab < MAX_TOOL_TABS; tab++)
	{
		if (tool_tabs[tab].controls)
		{
			safe_free(tool_memory_pool, tool_tabs[tab].controls);
			tool_tabs[tab].controls = 0;
			tool_tabs[tab].number_of_controls = 0;
		}
	}
}

// FUNCTION: 0x48fa20
void run_tool_thread(void)
{
	MSG msg;
	HMENU menu;
	HMENU file_menu;
	HMENU edit_menu;
	HMENU help_menu;

	tool_window = CreateWindowExA(0, "TOOL_WIN_CLASS", "The Tool", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 1280, 996, 0, 0,
		application_instance, 0);
	set_tool_window_font(tool_window);
	tool_tab_window = CreateWindowExA(0, "TOOL_TAB_CLASS", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 1280, 996,
		tool_window, 0, application_instance, 0);
	set_tool_window_font(tool_tab_window);
	tool_tab_window = CreateWindowExA(0, "SysTabControl32", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 1280, 996,
		tool_tab_window, 0, application_instance, 0);
	set_tool_window_font(tool_tab_window);
	tool_game_window = CreateWindowExA(0, "GAME_WINDOW_CLASS", "", WS_CHILD | WS_VISIBLE, 8, 64, 1024, 768,
		tool_tab_window, 0, application_instance, 0);

	file_menu = CreatePopupMenu();
	AppendMenuA(file_menu, MF_STRING, 0, "Load Track ...");
	AppendMenuA(file_menu, MF_STRING, 0, "Exit");

	edit_menu = CreatePopupMenu();
	AppendMenuA(edit_menu, MF_STRING, 0, "Undo");
	AppendMenuA(edit_menu, MF_STRING, 0, "Redo");
	AppendMenuA(edit_menu, MF_STRING, 0, "Cut");
	AppendMenuA(edit_menu, MF_STRING, 0, "Copy");
	AppendMenuA(edit_menu, MF_STRING, 0, "Paste");
	AppendMenuA(edit_menu, MF_STRING, 0, "Delete");
	AppendMenuA(edit_menu, MF_STRING, 0, "Select All");
	AppendMenuA(edit_menu, MF_STRING, 0, "Goto ...");

	help_menu = CreatePopupMenu();
	AppendMenuA(help_menu, MF_STRING, 0, "Load Track ...");
	AppendMenuA(help_menu, MF_STRING, 0, "Exit");

	help_menu = CreatePopupMenu();
	AppendMenuA(help_menu, MF_STRING, 0, "Contents");
	AppendMenuA(help_menu, MF_STRING, 0, "Index");
	AppendMenuA(help_menu, MF_STRING, 0, "Search");
	AppendMenuA(help_menu, MF_STRING, 0, "About ...");

	menu = CreateMenu();
	AppendMenuA(menu, MF_POPUP, (UINT)file_menu, "File");
	AppendMenuA(menu, MF_POPUP, (UINT)edit_menu, "Edit");
	AppendMenuA(menu, MF_POPUP, (UINT)help_menu, "Help");
	SetMenu(tool_window, menu);

	Sleep(500);
	set_display_window(tool_game_window);
	set_input_window(tool_window);
	set_sound_system_window(tool_window);
	if (tool_start_function)
		tool_start_function();
	while (GetMessageA(&msg, 0, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}
}

/* source uncertain: only three of the four button tests are cast, which gives the original's registers */
// FUNCTION: 0x48fce0
LRESULT CALLBACK tool_game_window_procedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg)
	{
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		case WM_LBUTTONDOWN:
		case WM_RBUTTONDOWN:
			{
				int x = LOWORD(lparam);
				int y = HIWORD(lparam);
				int left = (unsigned char)(msg == WM_LBUTTONDOWN);
				int right = (unsigned char)(msg == WM_RBUTTONDOWN);

				if (tool_mouse_button_function)
					tool_mouse_button_function(x, y, left, right, 0, 0, wparam & MK_CONTROL, wparam & MK_SHIFT);
				break;
			}
		case WM_LBUTTONUP:
		case WM_RBUTTONUP:
			{
				int x = LOWORD(lparam);
				int y = HIWORD(lparam);
				int left = (unsigned char)(msg == WM_LBUTTONUP);
				int right = msg == WM_RBUTTONUP;

				if (tool_mouse_button_function)
					tool_mouse_button_function(x, y, 0, 0, left, right, wparam & MK_CONTROL, wparam & MK_SHIFT);
				break;
			}
		case WM_MOUSEWHEEL:
			if (tool_mouse_wheel_function)
				tool_mouse_wheel_function(wparam);
			break;
		case WM_CLOSE:
			return DefWindowProcA(hwnd, msg, wparam, lparam);
		case WM_USER:
			break;
		case WM_KEYDOWN:
		default:
			return DefWindowProcA(hwnd, msg, wparam, lparam);
		case WM_MOUSEMOVE:
			{
				int x = LOWORD(lparam);
				int y = HIWORD(lparam);

				if (tool_mouse_move_function)
					tool_mouse_move_function(x, y, wparam);
				break;
			}
	}
	return 0;
}

// FUNCTION: 0x48feb0
LRESULT CALLBACK tool_tab_window_procedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg)
	{
		case WM_ACTIVATE:
			break;
		case WM_HSCROLL:
		case WM_VSCROLL:
			{
				TOOL_TAB_CONTROL *control;
				HWND window = (HWND)lparam;
				SCROLLINFO scroll_info;

				control = get_tool_tab_control(window, current_tool_tab);
				if (control)
				{
					scroll_info.cbSize = sizeof(scroll_info);
					scroll_info.fMask = SIF_ALL;
					GetScrollInfo(window, SB_CTL, &scroll_info);
					switch (LOWORD(wparam))
					{
						case SB_LINEUP:
							scroll_info.nPos--;
							break;
						case SB_LINEDOWN:
							scroll_info.nPos++;
							break;
						case SB_PAGEUP:
							scroll_info.nPos -= scroll_info.nPage;
							break;
						case SB_PAGEDOWN:
							scroll_info.nPos += scroll_info.nPage;
							break;
						case SB_THUMBTRACK:
							scroll_info.nPos = scroll_info.nTrackPos;
							break;
					}
					scroll_info.fMask = SIF_POS;
					SetScrollInfo(window, SB_CTL, &scroll_info, 1);
					GetScrollInfo(window, SB_CTL, &scroll_info);
					if (control->function)
					{
						TOOL_MESSAGE message;

						memset(&message, 0, sizeof(message));
						message.unknown_00 = 0;
						message.type = TOOL_MESSAGE_CHANGED;
						message.unknown_08 = 0;
						message.unknown_0c = 0;
						message.unknown_10 = 0;
						message.scroll_position = (float)(scroll_info.nPos - scroll_info.nMin) / (float)(scroll_info.nMax - scroll_info.nMin);
						message.unknown_18 = 0;
						control->function(&message);
					}
				}
				break;
			}
		case WM_LBUTTONDOWN:
		case WM_USER:
			break;
		default:
			return DefWindowProcA(hwnd, msg, wparam, lparam);
		case WM_NOTIFY:
			if (((NMHDR *)lparam)->code == TCN_SELCHANGE)
				select_tool_tab(SendMessageA(tool_tab_window, TCM_GETCURSEL, 0, 0));
			break;
		case WM_COMMAND:
			{
				int id = LOWORD(wparam);
				int code = HIWORD(wparam);

				if (id >= 0 && id < tool_tabs[current_tool_tab].number_of_controls)
				{
					if (code == BN_CLICKED || code == CBN_SELCHANGE || code == LBN_SELCHANGE || code == EN_CHANGE)
					{
						if (id < tool_tabs[current_tool_tab].number_of_controls
							&& tool_tabs[current_tool_tab].controls[id].window == (HWND)lparam
							&& tool_tabs[current_tool_tab].controls[id].function)
						{
							TOOL_MESSAGE message;

							memset(&message, 0, sizeof(message));
							message.unknown_00 = 0;
							message.type = TOOL_MESSAGE_CHANGED;
							message.unknown_08 = 0;
							message.unknown_0c = 0;
							message.unknown_10 = 0;
							message.scroll_position = 0;
							message.unknown_18 = 0;
							tool_tabs[current_tool_tab].controls[id].function(&message);
						}
					}
					else if (code == EN_SETFOCUS)
					{
						tool_saved_input_window = get_input_window();
						set_input_window(main_window);
					}
					else if (code == EN_KILLFOCUS)
					{
						set_input_window(tool_saved_input_window);
						tool_saved_input_window = 0;
					}
				}
				break;
			}
	}
	return 0;
}

// FUNCTION: 0x490180
TOOL_TAB_CONTROL *get_tool_tab_control(HWND window, int tab)
{
	int control;

	for (control = 0; control < tool_tabs[tab].number_of_controls; control++)
	{
		if (tool_tabs[tab].controls[control].window == window)
			return &tool_tabs[tab].controls[control];
	}
	return 0;
}

// FUNCTION: 0x4901c0
void tool_stub_4901c0(void)
{
}

// FUNCTION: 0x4901d0
void add_tool_tab(char *name, TOOL_CONTROL *controls, int number_of_controls, TOOL_MESSAGE_FUNCTION function)
{
	TOOL_TAB *tab;
	TCITEMA item;
	RECT window_rectangle;
	RECT rectangle;
	int control;
	int x;
	int y;
	int width;
	int height;

	tab = &tool_tabs[number_of_tool_tabs];
	number_of_tool_tabs++;
	item.mask = TCIF_TEXT;
	item.pszText = name;
	item.cchTextMax = strlen(name);
	SendMessageA(tool_tab_window, TCM_INSERTITEM, number_of_tool_tabs, (LPARAM)&item);
	GetWindowRect(tool_tab_window, &window_rectangle);
	CopyRect(&rectangle, &window_rectangle);
	SendMessageA(tool_tab_window, TCM_ADJUSTRECT, 0, (LPARAM)&rectangle);
	x = rectangle.right - 376;
	y = rectangle.top - window_rectangle.top;
	width = rectangle.right - rectangle.left;
	height = rectangle.bottom - rectangle.top;
	tab->window = CreateWindowExA(0, "TOOL_TAB_CLASS", "", WS_CHILD, x, y,
		width, height, tool_tab_window, 0, application_instance, 0);
	set_tool_window_font(tab->window);
	if (number_of_tool_tabs == 1)
		ShowWindow(tab->window, SW_SHOW);
	tab->number_of_controls = number_of_controls;
	tab->function = function;
	tab->controls = safe_malloc_aligned_memory(tool_memory_pool, number_of_controls * sizeof(TOOL_TAB_CONTROL), 0);
	for (control = 0; control < tab->number_of_controls; control++)
	{
		TOOL_CONTROL_TYPE type;
		char *class_name;
		TOOL_MESSAGE_FUNCTION control_function;

		type = controls[control].type;
		class_name = tool_control_class_names[type];
		tab->controls[control].window = CreateWindowExA(0, class_name,
			controls[control].text, tool_control_styles[type], controls[control].x, controls[control].y,
			controls[control].width, controls[control].height, tab->window, (HMENU)control, application_instance, 0);
		controls[control].window = tab->controls[control].window;
		control_function = controls[control].function;
		tab->controls[control].function = control_function;
		set_tool_window_font(tab->controls[control].window);
		if (controls[control].type == TOOL_CONTROL_HORIZONTAL_SCROLL_BAR
			|| controls[control].type == TOOL_CONTROL_VERTICAL_SCROLL_BAR)
			SetScrollRange(tab->controls[control].window, SB_CTL, 0, 1000, 0);
	}
}

// FUNCTION: 0x4903a0
void set_tool_mouse_events(void)
{
	CONTROL_OBJECT *control;

	control = create_control_object(-1, CONTROL_TYPE_MOUSE, MOUSE_X_AXIS, 0, 0);
	set_control_object_option(control, 2, 0);
	set_control_event(control, EVENT_TYPE_ALWAYS, notify_tool_mouse_move, MOUSE_X_AXIS);
	control = create_control_object(-1, CONTROL_TYPE_MOUSE, MOUSE_Y_AXIS, 0, 0);
	set_control_object_option(control, 2, 0);
	set_control_event(control, EVENT_TYPE_ALWAYS, notify_tool_mouse_move, MOUSE_Y_AXIS);
	control = create_control_object(-1, CONTROL_TYPE_MOUSE, MOUSE_LEFT_BUTTON, 0, 0);
	set_control_event(control, EVENT_TYPE_RELEASED, notify_tool_mouse_button, 0);
}

// FUNCTION: 0x490450
void notify_tool_mouse_move(EVENT *event)
{
	switch (event->custom_data)
	{
		case MOUSE_X_AXIS:
			break;
		case MOUSE_Y_AXIS:
			break;
		default:
#line 1019 "\modules5\tool\tool.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Mouse Move Type");
			break;
	}
}

// FUNCTION: 0x490490
void notify_tool_mouse_button(EVENT *event)
{
}

// FUNCTION: 0x4904a0
void set_tool_input(int enabled)
{
	if (enabled)
		set_input_window(tool_window);
	else
		set_input_window(0);
}

// FUNCTION: 0x4904c0
void set_tool_check_box(HWND window, int checked)
{
	int state = checked != 0;

	SendMessageA(window, BM_SETCHECK, state, 0);
}

// FUNCTION: 0x4904e0
void add_tool_control_text(HWND window, char *text)
{
	char class_name[256];

	GetClassNameA(window, class_name, sizeof(class_name));
	if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_BUTTON]))
		return;
	if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_COMBO_BOX]))
		SendMessageA(window, CB_ADDSTRING, 0, (LPARAM)text);
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_EDIT]))
		SendMessageA(window, WM_SETTEXT, 0, (LPARAM)text);
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_LIST_BOX]))
		SendMessageA(window, LB_ADDSTRING, 0, (LPARAM)text);
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_LIST_VIEW]))
	{
		LVITEMA item;

		item.mask = LVIF_TEXT;
		item.iItem = SendMessageA(window, LVM_GETITEMCOUNT, 0, 0);
		item.iSubItem = 0;
		item.pszText = text;
		item.cchTextMax = strlen(text);
		SendMessageA(window, LVM_INSERTITEM, 0, (LPARAM)&item);
	}
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_HORIZONTAL_SCROLL_BAR]))
		return;
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_VERTICAL_SCROLL_BAR]))
		return;
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_HORIZONTAL_TRACK_BAR]))
		return;
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_VERTICAL_TRACK_BAR]))
		return;
	else if (!stricmp(class_name, tool_control_class_names[TOOL_CONTROL_STATIC]))
		return;
	else
	{
#line 1131 "\modules5\tool\tool.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("unhandled class name %s", class_name);
	}
}

// FUNCTION: 0x4906b0
void add_tool_list_view_column(HWND window, char *text, int width)
{
	LVCOLUMNA column;

	column.mask = LVCF_WIDTH | LVCF_TEXT;
	column.cx = width;
	column.pszText = text;
	column.cchTextMax = strlen(text);
	SendMessageA(window, LVM_INSERTCOLUMN, 0, (LPARAM)&column);
}

// FUNCTION: 0x490700
void set_tool_list_view_text(HWND window, char *text, int item_index, int column)
{
	LVITEMA item;

	item.mask = LVIF_TEXT;
	item.iItem = item_index;
	item.iSubItem = column;
	item.pszText = text;
	item.cchTextMax = strlen(text);
	SendMessageA(window, LVM_SETITEM, 0, (LPARAM)&item);
}

// FUNCTION: 0x490750
int get_tool_combo_box_selection(HWND window)
{
	return SendMessageA(window, CB_GETCURSEL, 0, 0);
}

// FUNCTION: 0x490770
void set_tool_combo_box_selection(HWND window, int selection)
{
	SendMessageA(window, CB_SETCURSEL, selection, 0);
}

// FUNCTION: 0x490790
void set_tool_unread_pointer(void *x)
{
	tool_unread_pointer = x;
}

// FUNCTION: 0x4907a0
void set_tool_mouse_move_function(void (*function)(int x, int y, int keys))
{
	tool_mouse_move_function = function;
}

// FUNCTION: 0x4907b0
void set_tool_mouse_button_function(void (*function)(int x, int y, int left_down, int right_down, int left_up, int right_up,
	int control, int shift))
{
	tool_mouse_button_function = function;
}

// FUNCTION: 0x4907c0
void set_tool_mouse_wheel_function(void (*function)(int keys))
{
	tool_mouse_wheel_function = function;
}

// FUNCTION: 0x4907d0
void set_tool_update_function(void (*function)(void))
{
	tool_update_function = function;
}

// FUNCTION: 0x4907e0
void update_tool(void)
{
	if (tool_update_function)
		tool_update_function();
}

// FUNCTION: 0x490800
char *get_tool_filename(int open, char *filename, int size, char *filter, char *extension, char *title)
{
	OPENFILENAMEA file;

	file.lStructSize = sizeof(file);
	file.hwndOwner = tool_window;
	file.hInstance = application_instance;
	file.lpstrFilter = filter;
	file.lpstrCustomFilter = 0;
	file.nMaxCustFilter = 0;
	file.nFilterIndex = 1;
	file.lpstrFile = filename;
	file.nMaxFile = size;
	file.lpstrFileTitle = 0;
	file.nMaxFileTitle = 0;
	file.lpstrInitialDir = 0;
	file.lpstrTitle = 0;
	file.Flags = OFN_NOLONGNAMES | OFN_NONETWORKBUTTON | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
	file.nFileOffset = 0;
	file.nFileExtension = 0;
	file.lpstrDefExt = extension;
	file.lCustData = 0;
	file.lpfnHook = 0;
	file.lpTemplateName = 0;
	return (open ? GetOpenFileNameA(&file) : GetSaveFileNameA(&file)) ? filename : 0;
}

// FUNCTION: 0x4908b0
int get_tool_game_window_width(void)
{
	WINDOWPLACEMENT placement;
	int width = 0;

	if (GetWindowPlacement(tool_game_window, &placement))
		width = placement.rcNormalPosition.right - placement.rcNormalPosition.left;
	else
	{
#line 1315 "\modules5\tool\tool.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("unable to get window info from game window");
	}
	return width;
}

// FUNCTION: 0x490910
int get_tool_game_window_height(void)
{
	WINDOWPLACEMENT placement;
	int height = 0;

	if (GetWindowPlacement(tool_game_window, &placement))
		height = placement.rcNormalPosition.bottom - placement.rcNormalPosition.top;
	else
	{
#line 1341 "\modules5\tool\tool.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("unable to get window info from game window");
	}
	return height;
}

// FUNCTION: 0x490970
void select_tool_tab(int tab)
{
	TOOL_MESSAGE message;

	memset(&message, 0, sizeof(message));
	message.unknown_00 = 0;
	message.type = TOOL_MESSAGE_CHANGED;
	message.unknown_08 = 0;
	message.unknown_0c = 0;
	message.unknown_10 = 0;
	message.scroll_position = 0;
	message.unknown_18 = 0;
	if (tool_tabs[current_tool_tab].function)
	{
		message.type = TOOL_MESSAGE_CHANGED;
		tool_tabs[current_tool_tab].function(&message);
	}
	ShowWindow(tool_tabs[current_tool_tab].window, SW_HIDE);
	current_tool_tab = tab;
	SendMessageA(tool_tab_window, TCM_SETCURSEL, tab, 0);
	if (tool_tabs[current_tool_tab].function)
	{
		message.type = TOOL_MESSAGE_SHOW;
		tool_tabs[current_tool_tab].function(&message);
	}
	ShowWindow(tool_tabs[current_tool_tab].window, SW_SHOW);
}

// FUNCTION: 0x490a40
void set_tool_window_font(HWND window)
{
	LOGFONTA log_font;
	HGDIOBJ font;

	log_font.lfHeight = 14;
	log_font.lfWidth = 0;
	log_font.lfEscapement = 0;
	log_font.lfOrientation = 0;
	log_font.lfWeight = FW_THIN;
	log_font.lfItalic = 0;
	log_font.lfUnderline = 0;
	log_font.lfStrikeOut = 0;
	log_font.lfCharSet = 0;
	log_font.lfOutPrecision = 0;
	log_font.lfClipPrecision = 0;
	log_font.lfQuality = PROOF_QUALITY;
	log_font.lfPitchAndFamily = 0;
	safe_strcpy(log_font.lfFaceName, sizeof(log_font.lfFaceName), "");
	font = CreateFontIndirectA(&log_font);
	if (!font)
	{
#line 1432 "\modules5\tool\tool.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create font");
	}
	SendMessageA(window, WM_SETFONT, (WPARAM)font, 1);
}

// FUNCTION: 0x490b00
HWND get_tool_window(void)
{
	return tool_window;
}

// FUNCTION: 0x490b10
void set_tool_scroll_bar_position(HWND window, float position)
{
	SCROLLINFO scroll_info;

	scroll_info.cbSize = sizeof(scroll_info);
	scroll_info.fMask = SIF_ALL;
	GetScrollInfo(window, SB_CTL, &scroll_info);
	position = position * (scroll_info.nMax - scroll_info.nMin) + scroll_info.nMin;
	scroll_info.nPos = (int)floor(position + 0.5f);
	SetScrollInfo(window, SB_CTL, &scroll_info, 0);
}
