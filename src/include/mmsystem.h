/* Our minimal mmsystem.h: MCI declarations for the CD audio code. */
#ifndef _MMSYSTEM_H
#define _MMSYSTEM_H
#include <windows.h>

DWORD WINAPI timeGetTime(void);

/* mmsystem (winmm): MCI */
typedef UINT MCIDEVICEID;
typedef DWORD MCIERROR;
#define MCI_OPEN   0x0803
#define MCI_CLOSE  0x0804
#define MCI_PLAY   0x0806
#define MCI_PAUSE  0x0809
#define MCI_SET    0x080D
#define MCI_STATUS 0x0814
#define MCI_NOTIFY 0x00000001L
#define MCI_WAIT   0x00000002L
#define MCI_FROM   0x00000004L
#define MCI_TO     0x00000008L
#define MCI_TRACK  0x00000010L
#define MCI_OPEN_SHAREABLE 0x00000100L
#define MCI_OPEN_ELEMENT   0x00000200L
#define MCI_OPEN_ALIAS     0x00000400L
#define MCI_OPEN_TYPE_ID   0x00001000L
#define MCI_OPEN_TYPE      0x00002000L
#define MCI_STATUS_ITEM    0x00000100L
#define MCI_SET_TIME_FORMAT 0x00000400L
#define MCI_STATUS_LENGTH  0x00000001L
#define MCI_STATUS_POSITION 0x00000002L
#define MCI_STATUS_NUMBER_OF_TRACKS 0x00000003L
#define MCI_FORMAT_MILLISECONDS 0
#define MCI_FORMAT_TMSF 10
#define MCI_DEVTYPE_CD_AUDIO 516
#define MCI_MSF_MINUTE(msf) ((BYTE)(msf))
#define MCI_MSF_SECOND(msf) ((BYTE)(((WORD)(msf)) >> 8))
#define MCI_MSF_FRAME(msf)  ((BYTE)((msf) >> 16))
#define MCI_MAKE_TMSF(t, m, s, f) ((DWORD)(((BYTE)(t) | ((WORD)(m) << 8)) | (((DWORD)(BYTE)(s) | ((WORD)(f) << 8)) << 16)))
typedef struct { DWORD dwCallback; } MCI_GENERIC_PARMS;
typedef struct { DWORD dwCallback; MCIDEVICEID wDeviceID; LPCSTR lpstrDeviceType; LPCSTR lpstrElementName;
	LPCSTR lpstrAlias; } MCI_OPEN_PARMSA;
typedef struct { DWORD dwCallback; DWORD dwFrom; DWORD dwTo; } MCI_PLAY_PARMS;
typedef struct { DWORD dwCallback; DWORD dwTimeFormat; DWORD dwAudio; } MCI_SET_PARMS;
typedef struct { DWORD dwCallback; DWORD dwReturn; DWORD dwItem; DWORD dwTrack; } MCI_STATUS_PARMS;
MCIERROR WINAPI mciSendCommandA(MCIDEVICEID mciId, UINT uMsg, DWORD dwParam1, DWORD dwParam2);
/* kernel32, kept here: every declaration added to windows.h shifts the BSS layout of files that include it */
#define DRIVE_CDROM 5
UINT WINAPI GetDriveTypeA(LPCSTR lpRootPathName);

#endif
