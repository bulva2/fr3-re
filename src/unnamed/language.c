/* Language selection. The Czech build always reports language 7; the international one takes the Windows language its installer wrote to
   the registry. The second function's result is unused by the game.
   Original range 0x40c1c0-0x40c1d6; file name unknown, names are ours. */

#ifdef FR3_INT
#include <stddef.h>
#include <winreg.h>

#define ERROR_SUCCESS 0
#endif
#include <version.h>

int system_language;

// FUNCTION: 0x40c1c0
int initialise_language(void)
{
#ifdef FR3_INT
	DWORD type;
	DWORD language;
	HKEY software_key;
	HKEY company_key;
	HKEY game_key;
	DWORD size;

	size = sizeof(language);
	if (RegOpenKeyA(HKEY_LOCAL_MACHINE, "Software", &software_key) != ERROR_SUCCESS)
	{
		system_language = 0;
		return system_language;
	}
	if (RegOpenKeyA(software_key, "Empire Interactive", &company_key) == ERROR_SUCCESS)
	{
		if (RegOpenKeyA(company_key, "Ford Racing 3", &game_key) == ERROR_SUCCESS)
		{
			if (RegQueryValueExA(game_key, "Language", NULL, &type, (BYTE *)&language, &size) == ERROR_SUCCESS)
			{
				switch (language)
				{
					case LANG_GERMAN:
						system_language = 3;
						return system_language;
					case LANG_ENGLISH:
						system_language = 0;
						return system_language;
					case LANG_FRENCH:
						system_language = 2;
						return system_language;
					case LANG_ITALIAN:
						system_language = 4;
						return system_language;
					case LANG_SPANISH:
						system_language = 5;
						return system_language;
				}
			}
			RegCloseKey(game_key);
		}
		RegCloseKey(company_key);
	}
	RegCloseKey(software_key);
	system_language = 0;
	return system_language;
#else
	system_language = 7;
	return system_language;
#endif
}

// FUNCTION: 0x40c1d0
int get_default_language(void)
{
	return VERSION(4, 2);
}
