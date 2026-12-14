/* Debug, error and log output: the error location set by the error macro, the fatal error box, DEBUG.LOG and
   general log files. Original range 0x40a170-0x40a8eb; file name unknown (FR2 has a PS2 debug.c with a different
   design; the suppress_* and initialise_debug_system names come from it, the rest are ours). */

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <io.h>
#include <windows.h>

typedef void (*SHUTDOWN_FUNCTION)(void);

extern int application_quitting;
extern char last_error_message[];
extern int error_message_pending;
extern volatile int system_ticks;
extern void exit_application(void);
extern void add_shutdown_function(SHUTDOWN_FUNCTION function);
extern int file_exists(const char *filename);

int debug_unused = 0;
int debug_box_mode = 0;
int debug_log_enabled = 0;
int debug_timing_info_suppressed = 0;
int debug_source_file_info_suppressed = 0;
char errors_enabled = 1;

char error_file[2048];
char error_timestamp[128];
char debug_log_filename[128];
char debug_fil_name[128];
unsigned int debug_colour_table[24];
int error_line;
int error_extra;
int debug_overlay_mode;

void deinitialise_debug_system(void);

// FUNCTION: 0x40a170
void set_debug_box_mode(int mode)
{
	debug_box_mode = mode == 2;
}

// FUNCTION: 0x40a190
void set_debug_overlay_mode(int mode)
{
	debug_overlay_mode = mode == 2;
}

// FUNCTION: 0x40a1b0
void set_debug_log_enabled(int flag)
{
	debug_log_enabled = flag;
}

// FUNCTION: 0x40a1c0
void suppress_debug_log_timing_info(int flag)
{
	debug_timing_info_suppressed = flag;
}

// FUNCTION: 0x40a1d0
void suppress_debug_log_source_file_info(int flag)
{
	debug_source_file_info_suppressed = flag;
}

// FUNCTION: 0x40a1e0
void initialise_debug_system(int log_enabled)
{
	strcpy(debug_log_filename, "DEBUG.LOG");
	strcpy(debug_fil_name, "DEBUG.FIL");
	unlink(debug_fil_name);
	add_shutdown_function(deinitialise_debug_system);
	debug_log_enabled = log_enabled;
	debug_colour_table[0] = 0x000000;
	debug_colour_table[1] = 0xff0000;
	debug_colour_table[2] = 0x00ff00;
	debug_colour_table[3] = 0xffff00;
	debug_colour_table[4] = 0x0000ff;
	debug_colour_table[5] = 0xff00ff;
	debug_colour_table[6] = 0x00ffff;
	debug_colour_table[7] = 0xffffff;
	debug_colour_table[8] = 0xebce87;
	debug_colour_table[9] = 0x908070;
	debug_colour_table[10] = 0x228b22;
	debug_colour_table[11] = 0x8f0012;
	debug_colour_table[12] = 0xbe825a;
	debug_colour_table[13] = 0xd4ff7f;
	debug_colour_table[14] = 0x00d7ff;
	debug_colour_table[15] = 0xc8c8c8;
	debug_colour_table[16] = 0x9696ff;
	debug_colour_table[17] = 0x000096;
	debug_colour_table[18] = 0x009600;
	debug_colour_table[19] = 0x640000;
	debug_colour_table[20] = 0x963232;
	debug_colour_table[21] = 0x3232ff;
	debug_colour_table[22] = 0x60a4f4;
	debug_colour_table[23] = 0x0080ff;
}

// FUNCTION: 0x40a350
void deinitialise_debug_system(void)
{
}

// FUNCTION: 0x40a360
static void format_debug_line(char *message, char *line)
{
	char time[128];
	int tabs;
	int time_tabs;
	int i;

	if (debug_source_file_info_suppressed)
		*line = '\0';
	else
	{
		sprintf(line, "%s%d: ", error_file, error_line);
		tabs = 6 - strlen(line) / 3;
		for (i = 0; i < tabs; i++)
			strcat(line, "\t");
	}
	if (!debug_timing_info_suppressed)
	{
		sprintf(time, "%s ", error_timestamp);
		strcat(line, time);
		time_tabs = 4 - strlen(time) / 3;
		for (i = 0; i < time_tabs; i++)
			strcat(line, "\t");
	}
	strcat(line, message);
}

// FUNCTION: 0x40a4e0
void debug_printf(const char *format, ...)
{
	static char message[1024];
	static char line[1024];
	va_list args;
	FILE *fp;

	va_start(args, format);
	vsprintf(message, format, args);
	va_end(args);
	format_debug_line(message, line);
	fp = fopen(debug_log_filename, "a");
	if (fp)
	{
		fwrite(line, 1, strlen(line), fp);
		fwrite("\n", 1, 1, fp);
		fclose(fp);
	}
}

// FUNCTION: 0x40a580
void set_error_location(char *file, int line, int extra)
{
	char *p;

	p = file + strlen(file);
	while (p > file && *p != '\\')
		p--;
	if (*p == '\\')
		p++;
	strcpy(error_file, p);
	for (p = error_file; *p; p++)
	{
		*p = toupper(*p);
		if (*p == '.')
		{
			p[0] = ':';
			p[1] = '\0';
		}
	}
	error_line = line;
	error_extra = extra;
	sprintf(error_timestamp, "%.2f:", system_ticks * 0.01);
}

// FUNCTION: 0x40a640
void error_printf(const char *format, ...)
{
	char line[1024];
	char message[1024];
	va_list args;
	FILE *fp;

	if (!errors_enabled)
		return;
	va_start(args, format);
	vsprintf(message, format, args);
	va_end(args);
	format_debug_line(message, line);
	if (debug_log_enabled)
	{
		fp = fopen(debug_log_filename, "a");
		if (fp)
		{
			fputs("************************************ FATAL ***********************************\n", fp);
			fputs(line, fp);
			fputs("\n", fp);
			fclose(fp);
		}
	}
	error_message_pending = 1;
	sprintf(last_error_message, "%s%d: %s", error_file, error_line, message);
	if (application_quitting)
	{
		MessageBoxA(GetDesktopWindow(), last_error_message, "ERROR", MB_SETFOREGROUND | MB_TOPMOST);
		error_message_pending = 0;
	}
	else
		exit_application();
}

// FUNCTION: 0x40a750
void flush_debug_log(void)
{
}

// FUNCTION: 0x40a760
void set_debug_log_filename(char *filename)
{
	FILE *fp;

	if (file_exists(filename))
		unlink(filename);
	if (!file_exists(debug_log_filename))
	{
		fp = fopen(debug_log_filename, "w");
		if (fp)
			fclose(fp);
	}
	rename(debug_log_filename, filename);
	strcpy(debug_log_filename, filename);
}

// FUNCTION: 0x40a7d0
void reset_log_file(char *filename)
{
	char header[128];
	FILE *fp;

	fp = fopen(filename, "w");
	if (fp)
	{
		sprintf(header, "// ************* Logfile %s Created *************", filename);
		fwrite(header, 1, strlen(header), fp);
		fwrite("\n", 1, 1, fp);
		fclose(fp);
	}
}

// FUNCTION: 0x40a860
void log_printf(char *filename, const char *format, ...)
{
	static char buffer[1024];
	va_list args;
	FILE *fp;

	va_start(args, format);
	vsprintf(buffer, format, args);
	va_end(args);
	fp = fopen(filename, "a");
	if (fp)
	{
		fwrite(buffer, 1, strlen(buffer), fp);
		fwrite("\n", 1, 1, fp);
		fclose(fp);
	}
}
