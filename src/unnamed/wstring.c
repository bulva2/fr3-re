/* Wide-string helpers. Names from FR2's equivalent file (witoa, swprintf_function, get_string_start_position,
   get_wstring_length, char_to_wchar, wchar_to_char, wtoi, wtof, wcs*); FR3 has only these six, with the
   destination first in the conversions. Original range 0x40c930-0x40ca4b. */

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

// FUNCTION: 0x40c930
char *get_string_start_position(char *str)
{
	while (str)
	{
		if (*str != ' ' && *str != '\t')
			return str;
		str++;
	}
	return NULL;
}

// FUNCTION: 0x40c950
int get_wstring_length(wchar_t *wstring)
{
	int len;
	wchar_t *p;

	len = 0;
	for (p = wstring; *p; p++)
		len++;
	return len;
}

// FUNCTION: 0x40c980
wchar_t *char_to_wchar(wchar_t *wstring, unsigned char *string)
{
	int count;
	int len;

	for (count = 0, len = strlen((char *)string); count < len; count++)
		wstring[count] = string[count];
	wstring[count] = 0;
	return wstring;
}

// FUNCTION: 0x40c9d0
char *wchar_to_char(char *string, wchar_t *wstring)
{
	int count;
	int len;

	for (count = 0, len = get_wstring_length(wstring); count < len; count++)
		string[count] = wstring[count];
	string[count] = 0;
	return string;
}

// FUNCTION: 0x40ca10
int wtoi(wchar_t *wstring)
{
	static char buffer[128];

	wchar_to_char(buffer, wstring);
	return atoi(buffer);
}

// FUNCTION: 0x40ca30
double wtof(wchar_t *wstring)
{
	static char buffer[128];

	wchar_to_char(buffer, wstring);
	return strtod(buffer, NULL);
}
