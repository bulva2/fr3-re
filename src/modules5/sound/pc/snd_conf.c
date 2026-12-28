/* \modules5\sound\pc\snd_conf.c: a dialog to set up 3d sound, from a DLL of the developers. Nothing calls it. */

#include <debug.h>
#include <dialog.h>

#define SOUND_DIALOG 101
#define SOUND_DIALOG_MIN_DISTANCE 1001
#define SOUND_DIALOG_MAX_DISTANCE 1002
#define SOUND_DIALOG_FACTOR 1003
#define SOUND_DIALOG_CONE_INSIDE_ANGLE 1004
#define SOUND_DIALOG_CONE_OUTSIDE_ANGLE 1005
#define SOUND_DIALOG_CONE_OUTSIDE_VOLUME 1006
#define SOUND_DIALOG_VALUE_1007 1007
#define SOUND_DIALOG_VALUE_1008 1008

BOOL CALLBACK sound_dialog_procedure(HWND dialog, UINT msg, WPARAM wparam, LPARAM lparam);

// FUNCTION: 0x475370
DWORD WINAPI sound_dialog_thread(LPVOID param)
{
	HMODULE library = LoadLibraryA("w:\\modules4\\linklib\\soundres.dll");

	if (DialogBoxParamA(library, MAKEINTRESOURCE(SOUND_DIALOG), 0, sound_dialog_procedure, 0) == -1)
	{
#line 55 "\modules5\sound\pc\snd_conf.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create dialog");
	}
	FreeLibrary(library);
	return 1;
}

// FUNCTION: 0x4753e0
void open_sound_dialog(void)
{
	DWORD id;

	CreateThread(0, 0, sound_dialog_thread, 0, 0, &id);
}

// FUNCTION: 0x475410
void position_sound_dialog(HWND dialog)
{
	RECT rect;

	GetWindowRect(dialog, &rect);
	SetWindowPos(dialog, 0, 0, 740, rect.right - rect.left, rect.bottom - rect.top, 0);
}

// FUNCTION: 0x475450
void initialise_sound_dialog(HWND dialog)
{
	SendDlgItemMessageA(dialog, SOUND_DIALOG_MIN_DISTANCE, WM_SETTEXT, 0, (LPARAM)"1");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_MAX_DISTANCE, WM_SETTEXT, 0, (LPARAM)"1000");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_FACTOR, WM_SETTEXT, 0, (LPARAM)"1.0");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_VALUE_1007, WM_SETTEXT, 0, (LPARAM)"0.0");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_VALUE_1008, WM_SETTEXT, 0, (LPARAM)"0.0");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_CONE_INSIDE_ANGLE, WM_SETTEXT, 0, (LPARAM)"360");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_CONE_OUTSIDE_ANGLE, WM_SETTEXT, 0, (LPARAM)"360");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_CONE_OUTSIDE_VOLUME, WM_SETTEXT, 0, (LPARAM)"0");
}

// FUNCTION: 0x475500
void read_sound_dialog(HWND dialog)
{
	char text[64];

	SendDlgItemMessageA(dialog, SOUND_DIALOG_MIN_DISTANCE, WM_GETTEXT, sizeof(text), (LPARAM)text);
	SendDlgItemMessageA(dialog, SOUND_DIALOG_MIN_DISTANCE, WM_GETTEXT, 0, (LPARAM)"1");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_MAX_DISTANCE, WM_GETTEXT, 0, (LPARAM)"1000");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_FACTOR, WM_GETTEXT, 0, (LPARAM)"1.0");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_VALUE_1007, WM_GETTEXT, 0, (LPARAM)"0.0");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_VALUE_1008, WM_GETTEXT, 0, (LPARAM)"0.0");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_CONE_INSIDE_ANGLE, WM_GETTEXT, 0, (LPARAM)"360");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_CONE_OUTSIDE_ANGLE, WM_GETTEXT, 0, (LPARAM)"360");
	SendDlgItemMessageA(dialog, SOUND_DIALOG_CONE_OUTSIDE_VOLUME, WM_GETTEXT, 0, (LPARAM)"0");
}

// FUNCTION: 0x4755d0
BOOL CALLBACK sound_dialog_procedure(HWND dialog, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg)
	{
		case WM_COMMAND:
			switch (LOWORD(wparam))
			{
				case IDOK:
				case IDCANCEL:
					PostQuitMessage(0);
					break;
			}

			return 1;
		case WM_INITDIALOG:
			position_sound_dialog(dialog);
			initialise_sound_dialog(dialog);
			break;
	}

	return 0;
}
