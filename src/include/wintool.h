/* The parts of winuser.h, wingdi.h, commctrl.h and commdlg.h that only tool.c uses (the SDK's headers aren't in the
   repository). Header name is ours. */
#ifndef WINTOOL_H
#define WINTOOL_H

#include <windows.h>

#define WM_DESTROY 0x0002
#define WM_SETFONT 0x0030
#define WM_NOTIFY 0x004E
#define WM_KEYDOWN 0x0100
#define WM_HSCROLL 0x0114
#define WM_VSCROLL 0x0115
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_MOUSEWHEEL 0x020A
#define MK_SHIFT 0x0004
#define MK_CONTROL 0x0008

#define CS_NOCLOSE 0x0200
#define WS_OVERLAPPEDWINDOW 0x00CF0000L
#define WS_CHILD 0x40000000L
#define WS_VISIBLE 0x10000000L
#define WS_CLIPSIBLINGS 0x04000000L
#define SW_HIDE 0
#define SW_SHOW 5
#define GRAY_BRUSH 2
#define COLOR_SCROLLBAR 0
#define MF_STRING 0
#define MF_POPUP 0x0010

#define BN_CLICKED 0
#define BN_PAINT 1
#define BM_SETCHECK 0x00F1
#define EN_SETFOCUS 0x0100
#define EN_KILLFOCUS 0x0200
#define EN_CHANGE 0x0300
#define CB_ADDSTRING 0x0143
#define CB_GETCURSEL 0x0147
#define CB_SETCURSEL 0x014E
#define LB_ADDSTRING 0x0180

#define SB_CTL 2
#define SB_LINEUP 0
#define SB_LINEDOWN 1
#define SB_PAGEUP 2
#define SB_PAGEDOWN 3
#define SB_THUMBPOSITION 4
#define SB_THUMBTRACK 5
#define SIF_POS 0x0004
#define SIF_ALL 0x0017

#define LVM_GETITEMCOUNT 0x1004
#define LVM_SETITEM 0x1006
#define LVM_INSERTITEM 0x1007
#define LVM_INSERTCOLUMN 0x101B
#define LVIF_TEXT 1
#define LVCF_WIDTH 2
#define LVCF_TEXT 4
#define TCM_INSERTITEM 0x1307
#define TCM_GETCURSEL 0x130B
#define TCM_SETCURSEL 0x130C
#define TCM_ADJUSTRECT 0x1328
#define TCIF_TEXT 1
#define TCN_SELCHANGE (-551)

#define FW_THIN 100
#define PROOF_QUALITY 2

#define OFN_NOCHANGEDIR 0x00000008
#define OFN_FILEMUSTEXIST 0x00001000
#define OFN_NONETWORKBUTTON 0x00020000
#define OFN_NOLONGNAMES 0x00040000

typedef struct
{
	UINT cbSize; UINT style; WNDPROC lpfnWndProc; int cbClsExtra; int cbWndExtra; HINSTANCE hInstance; HICON hIcon;
	HCURSOR hCursor; HBRUSH hbrBackground; LPCSTR lpszMenuName; LPCSTR lpszClassName; HICON hIconSm;
} WNDCLASSEXA;
typedef struct { HWND hwndFrom; UINT idFrom; int code; } NMHDR;
typedef struct { UINT cbSize; UINT fMask; int nMin; int nMax; UINT nPage; int nPos; int nTrackPos; } SCROLLINFO;
typedef struct
{
	UINT length; UINT flags; UINT showCmd; POINT ptMinPosition; POINT ptMaxPosition; RECT rcNormalPosition;
} WINDOWPLACEMENT;
typedef struct
{
	LONG lfHeight; LONG lfWidth; LONG lfEscapement; LONG lfOrientation; LONG lfWeight; BYTE lfItalic; BYTE lfUnderline;
	BYTE lfStrikeOut; BYTE lfCharSet; BYTE lfOutPrecision; BYTE lfClipPrecision; BYTE lfQuality; BYTE lfPitchAndFamily;
	char lfFaceName[32];
} LOGFONTA;
typedef struct
{
	UINT mask; DWORD dwState; DWORD dwStateMask; LPSTR pszText; int cchTextMax; int iImage; LPARAM lParam;
} TCITEMA;
typedef struct
{
	UINT mask; int iItem; int iSubItem; UINT state; UINT stateMask; LPSTR pszText; int cchTextMax; int iImage; LPARAM lParam;
} LVITEMA;
typedef struct { UINT mask; int fmt; int cx; LPSTR pszText; int cchTextMax; int iSubItem; } LVCOLUMNA;
typedef struct
{
	DWORD lStructSize; HWND hwndOwner; HINSTANCE hInstance; LPCSTR lpstrFilter; LPSTR lpstrCustomFilter;
	DWORD nMaxCustFilter; DWORD nFilterIndex; LPSTR lpstrFile; DWORD nMaxFile; LPSTR lpstrFileTitle; DWORD nMaxFileTitle;
	LPCSTR lpstrInitialDir; LPCSTR lpstrTitle; DWORD Flags; WORD nFileOffset; WORD nFileExtension; LPCSTR lpstrDefExt;
	LPARAM lCustData; void *lpfnHook; LPCSTR lpTemplateName;
} OPENFILENAMEA;

/* user32 */
WORD WINAPI RegisterClassExA(const WNDCLASSEXA *lpwcx);
HMENU WINAPI CreateMenu(void);
HMENU WINAPI CreatePopupMenu(void);
BOOL WINAPI AppendMenuA(HMENU hMenu, UINT uFlags, UINT uIDNewItem, LPCSTR lpNewItem);
BOOL WINAPI SetMenu(HWND hWnd, HMENU hMenu);
BOOL WINAPI GetScrollInfo(HWND hwnd, int nBar, SCROLLINFO *lpsi);
int WINAPI SetScrollInfo(HWND hwnd, int nBar, const SCROLLINFO *lpsi, BOOL redraw);
BOOL WINAPI SetScrollRange(HWND hWnd, int nBar, int nMinPos, int nMaxPos, BOOL bRedraw);
BOOL WINAPI CopyRect(RECT *lprcDst, const RECT *lprcSrc);
BOOL WINAPI GetWindowRect(HWND hWnd, RECT *lpRect);
BOOL WINAPI GetWindowPlacement(HWND hWnd, WINDOWPLACEMENT *lpwndpl);
int WINAPI GetClassNameA(HWND hWnd, LPSTR lpClassName, int nMaxCount);

/* gdi32 */
HGDIOBJ WINAPI CreateFontIndirectA(const LOGFONTA *lplf);

/* comdlg32 */
BOOL WINAPI GetOpenFileNameA(OPENFILENAMEA *lpofn);
BOOL WINAPI GetSaveFileNameA(OPENFILENAMEA *lpofn);

#endif
