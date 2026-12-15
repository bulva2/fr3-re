/* The Win32 dialog functions. Apart from windows.h, where more declarations would move other files' globals. */
#ifndef DIALOG_H
#define DIALOG_H

#include <windows.h>

typedef BOOL (CALLBACK *DLGPROC)(HWND, UINT, WPARAM, LPARAM);

int WINAPI DialogBoxParamA(HINSTANCE hInstance, LPCSTR lpTemplateName, HWND hWndParent, DLGPROC lpDialogFunc,
	LPARAM dwInitParam);
LONG WINAPI SendDlgItemMessageA(HWND hDlg, int nIDDlgItem, UINT Msg, WPARAM wParam, LPARAM lParam);
BOOL WINAPI GetWindowRect(HWND hWnd, RECT *lpRect);
BOOL WINAPI SetWindowPos(HWND hWnd, HWND hWndInsertAfter, int X, int Y, int cx, int cy, UINT uFlags);

#endif
