/* \modules5\system\pc\memcard.c - the PC stand-in for the console memory card: "cards" are directories, files are
   plain files, every card query succeeds, and the asynchronous load/save do the work at once and then report
   "busy" (-60) for ten polls. Original range 0x40c1e0-0x40c752.
   Names from FR2's PS2 memcard.c; FR3's PC version drops the slot parameter. The six empty icon-file setters are
   matched to FR2's names by their call sites only (a guess). The two globals' names are ours. */

#include <stdio.h>
#include <windows.h>
#include <debug.h>

typedef struct
{
	WORD wYear;
	WORD wMonth;
	WORD wDayOfWeek;
	WORD wDay;
	WORD wHour;
	WORD wMinute;
	WORD wSecond;
	WORD wMilliseconds;
} SYSTEMTIME;

HANDLE WINAPI CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, void *lpSecurityAttributes,
	DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);
BOOL WINAPI GetFileTime(HANDLE hFile, FILETIME *lpCreationTime, FILETIME *lpLastAccessTime, FILETIME *lpLastWriteTime);
BOOL WINAPI CloseHandle(HANDLE hObject);
BOOL WINAPI FileTimeToLocalFileTime(const FILETIME *lpFileTime, FILETIME *lpLocalFileTime);
BOOL WINAPI FileTimeToSystemTime(const FILETIME *lpFileTime, SYSTEMTIME *lpSystemTime);

extern int safe_sprintf(char *dst, int size, const char *fmt, ...);
extern int file_exists(const char *filename);
extern int file_size(const char *filename);
extern FILE *safe_fopen(const char *filename, const char *mode);
extern int safe_fclose(FILE *fp);
extern int safe_fread(void *data, int element_size, int number_of_elements, FILE *fp);
extern int safe_fwrite(void *data, int element_size, int number_of_elements, FILE *fp);

#define MEMORY_CARD_BUSY -60
#define MEMORY_CARD_NO_FILE -110

int memory_card_busy_polls = 0;
int memory_card_batch_processing = 0;

static char memory_card_pathname[128];

// FUNCTION: 0x40c1e0
void initialise_memory_card(void)
{
	memory_card_batch_processing = 0;
	memory_card_busy_polls = 0;
}

// FUNCTION: 0x40c200
int get_memory_card_system_enabled(void)
{
	return 1;
}

// FUNCTION: 0x40c210
void memory_card_begin_batch_processing(int port)
{
	memory_card_batch_processing = 1;
}

// FUNCTION: 0x40c220
void memory_card_end_batch_processing(int port)
{
	memory_card_batch_processing = 0;
}

// FUNCTION: 0x40c230
int memory_card_get_number_of_ports(void)
{
	return 1;
}

// FUNCTION: 0x40c240
int memory_card_get_number_of_slots(void)
{
	return 1;
}

// FUNCTION: 0x40c250
int memory_card_format(int port)
{
	return 1;
}

// FUNCTION: 0x40c260
int memory_card_check_formatted(int port)
{
	return 1;
}

// FUNCTION: 0x40c270
int memory_card_get_free_blocks(int port)
{
	return 0x2000;
}

// FUNCTION: 0x40c280
int memory_card_calculate_blocks_required(int number_of_files, int *file_size_array)
{
	int loop;
	int total_size;

	total_size = 0;
	if (number_of_files > 0) /* this guard and the size temporary are both needed for the original code */
	{
		for (loop = 0; loop < number_of_files; loop++)
		{
			int size = file_size_array[loop];
			total_size += size;
		}
	}
	return (total_size + 1023) / 1024;
}

// FUNCTION: 0x40c2c0
int memory_card_file_exist(int port, const char *pathname, const char *filename)
{
	safe_sprintf(memory_card_pathname, sizeof(memory_card_pathname), "%s\\%s", pathname, filename);
	if (file_exists(memory_card_pathname))
		return 1;
	return MEMORY_CARD_NO_FILE;
}

// FUNCTION: 0x40c300
int memory_card_file_delete(int port, const char *pathname, const char *filename)
{
	return 1;
}

// FUNCTION: 0x40c310
int memory_card_load_data(int port, const char *pathname, const char *filename, void *buffer, int buffer_size)
{
	FILE *fp;
	int size;

	safe_sprintf(memory_card_pathname, sizeof(memory_card_pathname), "%s\\%s", pathname, filename);
	if (!file_exists(memory_card_pathname))
		return MEMORY_CARD_NO_FILE;
	size = file_size(memory_card_pathname);
	fp = safe_fopen(memory_card_pathname, "rb");
	safe_fread(buffer, 1, size, fp);
	safe_fclose(fp);
	return size;
}

// FUNCTION: 0x40c390
int memory_card_save_data(int port, const char *pathname, const char *filename, void *buffer, int size)
{
	FILE *fp;

	safe_sprintf(memory_card_pathname, sizeof(memory_card_pathname), "%s\\%s", pathname, filename);
	fp = safe_fopen(memory_card_pathname, "wb");
	safe_fwrite(buffer, 1, size, fp);
	safe_fclose(fp);
	return 1;
}

// FUNCTION: 0x40c3f0
void memory_card_begin_asynchronous_load(int port, const char *pathname, const char *filename, void *buffer,
	int buffer_size)
{
	memory_card_load_data(port, pathname, filename, buffer, buffer_size);
	memory_card_busy_polls = 10;
}

// FUNCTION: 0x40c410
void memory_card_begin_asynchronous_save(int port, const char *pathname, const char *filename, void *buffer, int size)
{
	memory_card_save_data(port, pathname, filename, buffer, size);
	memory_card_busy_polls = 10;
}

// FUNCTION: 0x40c430
int memory_card_check_asynchronous_load(void)
{
	if (memory_card_busy_polls > 0)
	{
		memory_card_busy_polls--;
		return MEMORY_CARD_BUSY;
	}
	return 1;
}

// FUNCTION: 0x40c460
int memory_card_check_asynchronous_save(void)
{
	if (memory_card_busy_polls > 0)
	{
		memory_card_busy_polls--;
		return MEMORY_CARD_BUSY;
	}
	return 1;
}

// FUNCTION: 0x40c490
void set_memory_card_icon_file_list_name(const char *name)
{
}

// FUNCTION: 0x40c4a0
void set_memory_card_icon_file_copying_name(const char *name)
{
}

// FUNCTION: 0x40c4b0
void set_memory_card_icon_file_deleting_name(const char *name)
{
}

// FUNCTION: 0x40c4c0
void set_memory_card_icon_file_title(const char *title)
{
}

// FUNCTION: 0x40c4d0
void set_memory_card_icon_file_linebreak(int linebreak)
{
}

// FUNCTION: 0x40c4e0
void initialise_memory_card_icon_files(void)
{
}

// FUNCTION: 0x40c4f0
int memory_card_get_file_creation_date(int port, const char *pathname, const char *filename, int *hours, int *minutes,
	int *seconds, int *day, int *month, int *year)
{
	char full_pathname[256];
	HANDLE handle;
	FILETIME local_time;
	FILETIME creation_time;
	FILETIME last_access_time;
	FILETIME last_write_time;
	SYSTEMTIME system_time;

	safe_sprintf(full_pathname, sizeof(full_pathname), "%s\\%s", pathname, filename);
	handle = CreateFileA(full_pathname, 0, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (handle == INVALID_HANDLE_VALUE)
	{
#line 425 "\modules5\system\pc\memcard.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to create file");
		return 0;
	}
	if (!GetFileTime(handle, &creation_time, &last_access_time, &last_write_time))
	{
#line 432
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to get file's timestamp");
		return 0;
	}
	CloseHandle(handle);
	FileTimeToLocalFileTime(&creation_time, &local_time);
	FileTimeToSystemTime(&local_time, &system_time);
	if (hours)
		*hours = system_time.wHour;
	if (minutes)
		*minutes = system_time.wMinute;
	if (seconds)
		*seconds = system_time.wSecond;
	*day = system_time.wDay;
	*month = system_time.wMonth;
	*year = system_time.wYear;
	return 1;
}

// FUNCTION: 0x40c620
int memory_card_get_file_modification_date(int port, const char *pathname, const char *filename, int *hours,
	int *minutes, int *seconds, int *day, int *month, int *year)
{
	char full_pathname[256];
	HANDLE handle;
	FILETIME local_time;
	FILETIME creation_time;
	FILETIME last_access_time;
	FILETIME last_write_time;
	SYSTEMTIME system_time;

	safe_sprintf(full_pathname, sizeof(full_pathname), "%s\\%s", pathname, filename);
	handle = CreateFileA(full_pathname, 0, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (handle == INVALID_HANDLE_VALUE)
	{
#line 491
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to create file");
		return 0;
	}
	if (!GetFileTime(handle, &creation_time, &last_access_time, &last_write_time))
	{
#line 498
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to get file's timestamp");
		return 0;
	}
	CloseHandle(handle);
	FileTimeToLocalFileTime(&last_write_time, &local_time);
	FileTimeToSystemTime(&local_time, &system_time);
	if (hours)
		*hours = system_time.wHour;
	if (minutes)
		*minutes = system_time.wMinute;
	if (seconds)
		*seconds = system_time.wSecond;
	*day = system_time.wDay;
	*month = system_time.wMonth;
	*year = system_time.wYear;
	return 1;
}

// FUNCTION: 0x40c750
int memory_card_get_system_file_size(void)
{
	return 0;
}
