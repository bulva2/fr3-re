/* Device contexts and fonts of gdi32 and user32, as the SDK headers have them; only what texfont.c uses. Header name is ours. */
#ifndef GDI_H
#define GDI_H

#include <stddef.h>
#include <windows.h>

#define DEFAULT_CHARSET 1
#define OUT_TT_PRECIS 4
#define CLIP_DEFAULT_PRECIS 0
#define DEFAULT_QUALITY 0
#define VARIABLE_PITCH 2
#define FF_SCRIPT (4 << 4)
#define DEFAULT_GUI_FONT 17
#define GGO_METRICS 0
#define GGO_GRAY8_BITMAP 6

typedef struct { WORD fract; short value; } FIXED;
typedef struct { FIXED eM11; FIXED eM12; FIXED eM21; FIXED eM22; } MAT2;
typedef struct { UINT gmBlackBoxX; UINT gmBlackBoxY; POINT gmptGlyphOrigin; short gmCellIncX; short gmCellIncY; } GLYPHMETRICS;
typedef struct { int abcA; UINT abcB; int abcC; } ABC;
typedef struct { WORD wFirst; WORD wSecond; int iKernAmount; } KERNINGPAIR;
typedef struct
{
	LONG tmHeight; LONG tmAscent; LONG tmDescent; LONG tmInternalLeading; LONG tmExternalLeading; LONG tmAveCharWidth;
	LONG tmMaxCharWidth; LONG tmWeight; LONG tmOverhang; LONG tmDigitizedAspectX; LONG tmDigitizedAspectY; BYTE tmFirstChar;
	BYTE tmLastChar; BYTE tmDefaultChar; BYTE tmBreakChar; BYTE tmItalic; BYTE tmUnderlined; BYTE tmStruckOut;
	BYTE tmPitchAndFamily; BYTE tmCharSet;
} TEXTMETRICA;

/* kernel32 */
DWORD WINAPI GetLastError(void);

/* user32 */
HDC WINAPI GetDC(HWND hWnd);
int WINAPI ReleaseDC(HWND hWnd, HDC hDC);

/* gdi32 */
HGDIOBJ WINAPI CreateFontW(int cHeight, int cWidth, int cEscapement, int cOrientation, int cWeight, DWORD bItalic, DWORD bUnderline,
	DWORD bStrikeOut, DWORD iCharSet, DWORD iOutPrecision, DWORD iClipPrecision, DWORD iQuality, DWORD iPitchAndFamily,
	const wchar_t *pszFaceName);
BOOL WINAPI DeleteObject(HGDIOBJ ho);
HGDIOBJ WINAPI SelectObject(HDC hdc, HGDIOBJ h);
int WINAPI GetTextFaceW(HDC hdc, int c, wchar_t *lpName);
DWORD WINAPI GetKerningPairsA(HDC hdc, DWORD nPairs, KERNINGPAIR *lpKernPair);
BOOL WINAPI GetTextMetricsA(HDC hdc, TEXTMETRICA *lptm);
BOOL WINAPI GetCharABCWidthsA(HDC hdc, UINT wFirst, UINT wLast, ABC *lpABC);
BOOL WINAPI GetCharABCWidthsW(HDC hdc, UINT wFirst, UINT wLast, ABC *lpABC);
DWORD WINAPI GetGlyphOutlineW(HDC hdc, UINT uChar, UINT fuFormat, GLYPHMETRICS *lpgm, DWORD cjBuffer, LPVOID pvBuffer,
	const MAT2 *lpmat2);

#endif
