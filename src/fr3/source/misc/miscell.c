/* \fr3\source\misc\miscell.c (path assumed): time as hours, minutes, seconds and hundredths, and as text.
   Original range 0x4f7aa0-0x4f7c8e. Names from TIR's wsc/source/misc/miscell.c. */

#include <safestr.h>
#include <wstring.h>

extern float func_42ab60(float value);

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

// FUNCTION: 0x4f7aa0
void get_hours_minutes_seconds_from_time(float source_time, int *hours, int *minutes, int *seconds, int *hundredths)
{
	int time = source_time;
	int fraction;
	int h = time / 3600;
	int m = time / 60;

	*hours = h;
	*minutes = m - h * 60;
	*seconds = time - m * 60;
	fraction = (int)(func_42ab60(source_time) * 100.0f);
	*hundredths = CLAMP(fraction, 0, 99);
}

// FUNCTION: 0x4f7b50
void get_hours_minutes_seconds_string_from_time(float source_time, wchar_t *buffer, int size)
{
	int hours;
	int minutes;
	int seconds;
	int hundredths;

	get_hours_minutes_seconds_from_time(source_time, &hours, &minutes, &seconds, &hundredths);
	safe_swprintf(buffer, size, L"%02d:%02d:%02d", hours, minutes, seconds);
}

// FUNCTION: 0x4f7ba0
char *get_time_string(float source_time, char *buffer, int size)
{
	int hours;
	int minutes;
	int seconds;
	int hundredths;

	get_hours_minutes_seconds_from_time(source_time, &hours, &minutes, &seconds, &hundredths);
	if (!minutes && !seconds && !hundredths)
		safe_sprintf(buffer, size, "0:00.00");
	else if (hours > 9)
		safe_sprintf(buffer, size, "9:59:59.99");
	else if (hours > 0)
		safe_sprintf(buffer, size, "%d:%02d:%02d.%02d", hours, minutes, seconds, hundredths);
	else
		safe_sprintf(buffer, size, "%d:%02d.%02d", minutes, seconds, hundredths);
	return buffer;
}

// FUNCTION: 0x4f7c60
wchar_t *get_time_wstring(float source_time, wchar_t *buffer)
{
	char time_str[64];

	get_time_string(source_time, time_str, 64);
	char_to_wchar(buffer, time_str);
	return buffer;
}
