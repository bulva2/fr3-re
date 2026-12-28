/* Loading the fonts of the game. Original range 0x51c6f0-0x51c7e9; file name unknown. Function name is FR2's. */

#include <stddef.h>
#include <gamepool.h>
#include <fontsys.h>
#include <texfont.h>
#include <wstring.h>
#include <initsys.h>
#include <fontdata.h>

#define NUMBER_OF_FONTS 6
#define FONT_MEMORY_POOL 0x34


wchar_t *application_font_names[NUMBER_OF_FONTS] =
{
	L"Trebuchet MS Bold",
#ifdef FR3_INT
	L"Legal IssuesRegular",
	L"Legal IssuesRegular",
	L"Legal IssuesRegular",
	L"Legal IssuesRegular",
	L"Legal IssuesRegular"
#else
	L"MS UI Gothic",
	L"MS UI Gothic",
	L"MS UI Gothic",
	L"MS UI Gothic",
	L"MS UI Gothic"
#endif
};

// FUNCTION: 0x51c6f0
void initialise_application_fonts(void)
{
	int sizes[NUMBER_OF_FONTS];
	int x[NUMBER_OF_FONTS];
	float scales[NUMBER_OF_FONTS];
	int loop;

	scales[0] = 1.0f;
	scales[1] = 1.0f;
	scales[2] = 1.0f;
	scales[3] = 1.0f;
	scales[4] = 1.0f;
	scales[5] = 1.0f;
	sizes[0] = 26;
	sizes[1] = 22;
	sizes[2] = 15;
	sizes[3] = 19;
	sizes[4] = 48;
	sizes[5] = 12;
	x[0] = 1;
	x[1] = 1;
	x[2] = 1;
	x[3] = 1;
	x[4] = 1;
	x[5] = 1;

	initialise_font_system(NUMBER_OF_FONTS);
	set_ui_system_font_names_array(application_font_names, NUMBER_OF_FONTS);
#ifdef FR3_INT
	begin_font_loading_system("fonts\\fontbase.dat", "fonts\\fontdata.dat");
#else
	begin_font_loading_system("fonts\\czech\\fontbase.dat", "fonts\\czech\\fontdata.dat");
#endif

	for (loop = 0; loop < NUMBER_OF_FONTS; loop++)
	{
		char name[64];

		wchar_to_char(name, application_font_names[loop]);
		load_font(get_game_memory_pool(FONT_MEMORY_POOL), loop, name, x[loop], 0, sizes[loop], scales[loop], 0);
	}

	end_font_loading_system();
	set_font_type(1);
}
