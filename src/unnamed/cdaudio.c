/* CD audio through MCI: find the drive holding the game CD, open it, play a track (looping through MM_MCINOTIFY),
   pause/resume/stop, and a total-length check of the disc. Original range 0x40a8f0-0x40afa9; file name unknown.
   All names are ours (the MCI alias "CD Apache Havoc" is left over from an earlier Razorworks game). */

#include <string.h>
#include <windows.h>
#include <mmsystem.h>

typedef LRESULT (*MESSAGE_HANDLER)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

extern HWND main_window;
extern int safe_sprintf(char *dst, int size, const char *format, ...);
extern int file_exists(const char *filename);
extern int add_message_handler(UINT msg, MESSAGE_HANDLER handler);
extern void add_shutdown_function(void (*function)(void));
extern int call_in_main_thread(int (*function)(LPARAM arg), LPARAM arg);

int cd_drives_scanned = 0;
int cd_track = -1;
int cd_loop = 0;
int cd_playing = 0;
int cd_drive_index = -1;
int cd_open = 0;
MCIDEVICEID cd_device = 0;

int cd_drive_letters[33];
int num_cd_drives;

LRESULT cd_notify_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
void scan_cd_drives(void);
void close_cd_audio(void);

// FUNCTION: 0x40a8f0
void initialise_cd_audio(void)
{
	add_message_handler(MM_MCINOTIFY, cd_notify_handler);
}

// FUNCTION: 0x40a910
int find_cd_drive(char *filename)
{
	char path[1024];
	int i;

	if (!cd_drives_scanned)
		scan_cd_drives();
	for (i = 0; i < num_cd_drives; i++)
	{
		safe_sprintf(path, sizeof(path), "%c:\\%s", cd_drive_letters[i + 1], filename);
		if (file_exists(path))
		{
			cd_drive_index = i;
			return cd_drive_letters[i + 1];
		}
	}
	return 0;
}

// FUNCTION: 0x40a9a0
void scan_cd_drives(void)
{
	char root[16];
	int letter;

	num_cd_drives = 0;
	for (letter = 'A'; letter <= 'Z'; letter++)
	{
		safe_sprintf(root, sizeof(root), "%c:\\", letter);
		if (GetDriveTypeA(root) == DRIVE_CDROM)
			cd_drive_letters[++num_cd_drives] = letter;
	}
	cd_drives_scanned = 1;
}

// FUNCTION: 0x40aa10
int open_cd_audio(void)
{
	MCI_OPEN_PARMSA open;
	MCI_SET_PARMS set;
	char element[4];
	DWORD flags;

	memset(&open, 0, sizeof(open));
	open.lpstrDeviceType = (LPCSTR)MCI_DEVTYPE_CD_AUDIO;
	if (cd_drive_index == -1)
		flags = MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID | MCI_OPEN_SHAREABLE;
	else
	{
		safe_sprintf(element, sizeof(element), "%c:", cd_drive_letters[cd_drive_index + 1]);
		open.lpstrElementName = element;
		open.lpstrAlias = "CD Apache Havoc";
		flags = MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID | MCI_OPEN_ALIAS | MCI_OPEN_ELEMENT | MCI_OPEN_SHAREABLE | MCI_WAIT;
	}
	if (mciSendCommandA(0, MCI_OPEN, flags, (DWORD)&open))
		return 0;
	cd_device = open.wDeviceID;
	set.dwTimeFormat = MCI_FORMAT_TMSF;
	if (mciSendCommandA(open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set))
	{
		mciSendCommandA(cd_device, MCI_CLOSE, 0, 0);
		return 0;
	}
	cd_open = 1;
	add_shutdown_function(close_cd_audio);
	return 1;
}

// FUNCTION: 0x40ab00
void close_cd_audio(void)
{
	if (!cd_open)
		return;
	mciSendCommandA(cd_device, MCI_CLOSE, 0, 0);
	cd_open = 0;
}

int play_cd_track_function(LPARAM arg);

// FUNCTION: 0x40ab40
void play_cd_track_looped(int track)
{
	cd_track = track;
	cd_loop = 0;
	call_in_main_thread(play_cd_track_function, (LPARAM)&track);
	cd_loop = 1;
}

// FUNCTION: 0x40ab80
void play_cd_track(int track)
{
	cd_track = track;
	cd_loop = 0;
	call_in_main_thread(play_cd_track_function, (LPARAM)&track);
	cd_loop = 0;
}

// FUNCTION: 0x40abc0
int play_cd_track_function(LPARAM arg)
{
	MCI_STATUS_PARMS status;
	MCI_PLAY_PARMS play;
	int track;
	int minutes;
	int seconds;
	int frames;

	track = *(int *)arg;
	if (cd_open)
	{
		status.dwItem = MCI_STATUS_LENGTH;
		status.dwTrack = track;
		if (mciSendCommandA(cd_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&status) == 0)
		{
			minutes = MCI_MSF_MINUTE(status.dwReturn);
			seconds = MCI_MSF_SECOND(status.dwReturn);
			frames = MCI_MSF_FRAME(status.dwReturn);
			play.dwFrom = MCI_MAKE_TMSF(track, 0, 0, 0);
			play.dwTo = MCI_MAKE_TMSF(track, minutes, seconds, frames);
			play.dwCallback = (DWORD)main_window;
			if (mciSendCommandA(cd_device, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD)&play) == 0)
				cd_playing = 1;
			else
				close_cd_audio();
		}
	}
	return 1;
}

// FUNCTION: 0x40acb0
void pause_cd_audio(void)
{
	MCI_PLAY_PARMS generic;

	if (!cd_open)
		return;
	generic.dwCallback = 0;
	if (mciSendCommandA(cd_device, MCI_PAUSE, 0, (DWORD)&generic))
		close_cd_audio();
}

// FUNCTION: 0x40ad00
void resume_cd_audio(void)
{
	MCI_PLAY_PARMS generic;

	if (!cd_open)
		return;
	generic.dwCallback = 0;
	if (mciSendCommandA(cd_device, MCI_PLAY, 0, (DWORD)&generic))
		close_cd_audio();
}

// FUNCTION: 0x40ad50
void stop_cd_audio(void)
{
	MCI_PLAY_PARMS generic;

	if (!cd_open)
		return;
	generic.dwCallback = 0;
	cd_loop = 0;
	if (mciSendCommandA(cd_device, MCI_PAUSE, 0, (DWORD)&generic))
		close_cd_audio();
}

// FUNCTION: 0x40ada0
int get_cd_playing(void)
{
	return cd_playing;
}

// FUNCTION: 0x40adb0
LRESULT cd_notify_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	MCI_STATUS_PARMS status;
	MCI_PLAY_PARMS play;
	int minutes;
	int seconds;
	int frames;

	if (cd_loop)
	{
		status.dwItem = MCI_STATUS_LENGTH;
		status.dwTrack = cd_track;
		if (mciSendCommandA(cd_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&status) == 0)
		{
			minutes = MCI_MSF_MINUTE(status.dwReturn);
			seconds = MCI_MSF_SECOND(status.dwReturn);
			frames = MCI_MSF_FRAME(status.dwReturn);
			play.dwFrom = 0;
			play.dwFrom = MCI_MAKE_TMSF(cd_track, 0, 0, 0);
			play.dwTo = 0;
			play.dwTo = MCI_MAKE_TMSF(cd_track, minutes, seconds, frames);
			play.dwCallback = (DWORD)main_window;
			mciSendCommandA(cd_device, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD)&play);
		}
	}
	else
		cd_playing = 0;
	return 1;
}

// FUNCTION: 0x40ae90
int check_cd_audio_length(void)
{
	MCI_STATUS_PARMS status;
	MCI_SET_PARMS set;
	int tracks;
	int start;
	int length;

	if (!cd_open)
		return 0;
	status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	if (mciSendCommandA(cd_device, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status))
		return 0;
	set.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
	tracks = status.dwReturn;
	if (mciSendCommandA(cd_device, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set))
		return 0;
	status.dwItem = MCI_STATUS_POSITION;
	status.dwTrack = tracks;
	if (mciSendCommandA(cd_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&status))
		return 0;
	start = status.dwReturn;
	status.dwItem = MCI_STATUS_LENGTH;
	status.dwTrack = tracks;
	if (mciSendCommandA(cd_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&status))
		return 0;
	set.dwTimeFormat = MCI_FORMAT_TMSF;
	length = status.dwReturn;
	mciSendCommandA(cd_device, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set);
	if ((start + length) / 1000 / 60 < 75)
		return 0;
	return 1;
}
