/* \modules5\effects\parteff.c: the types of particle effects, read from scripts. The file name is the original's, the other names are ours. */

#include <stdio.h>
#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <mfile.h>
#include <safemem.h>
#include <safestr.h>
#include <partsys.h>
#include <parteff.h>

#define MAX_LINE_LENGTH 256

typedef struct
{
	char name[16];
} PARTICLE_EFFECT_PROPERTY;

typedef struct
{
	char name[0x40];
	void (*function)(char *text);
} SCRIPT_COMMAND;

/* the properties an effect in the script has set, in the order of particle_effect_property_names */
typedef struct
{
	unsigned int name : 1;
	unsigned int texture_slot : 1;
	unsigned int start_colour : 1;
	unsigned int end_colour : 1;
	unsigned int start_size : 1;
	unsigned int end_size : 1;
	unsigned int life : 1;
	unsigned int spread : 1;
	unsigned int rate : 1;
	unsigned int gravity : 1;
	unsigned int growth : 1;
	unsigned int growth_origin : 1;
	unsigned int colour_change : 1;
	unsigned int fade : 1;
	unsigned int additive : 1;
	unsigned int zwrite : 1;
	unsigned int bounce : 1;
	unsigned int roll : 1;
	unsigned int drag : 1;
} PARTICLE_EFFECT_PROPERTIES;

static void begin_particle_effect_command(char *text);
static void end_particle_effect_command(char *text);
static void name_command(char *text);
static void texture_slot_command(char *text);
static void start_colour_command(char *text);
static void end_colour_command(char *text);
static void start_size_command(char *text);
static void end_size_command(char *text);
static void life_command(char *text);
static void spread_command(char *text);
static void rate_command(char *text);
static void gravity_command(char *text);
static void growth_command(char *text);
static void growth_origin_command(char *text);
static void colour_change_command(char *text);
static void fade_command(char *text);
static void roll_command(char *text);
static void bounce_command(char *text);
static void drag_command(char *text);
static void fade_distance_command(char *text);
static void update_radius_command(char *text);
static void additive_command(char *text);
static void zwrite_command(char *text);

PARTICLE_EFFECT_PROPERTY particle_effect_property_names[] =
{
	{"name"},
	{"texture_slot"},
	{"start_colour"},
	{"end_colour"},
	{"start_size"},
	{"end_size"},
	{"life"},
	{"spread"},
	{"rate"},
	{"gravity"},
	{"growth"},
	{"growth_origin"},
	{"colour_change"},
	{"fade"},
	{"additive"},
	{"zwrite"},
	{"bounce"},
	{"roll"},
	{"drag"}
};
unsigned int number_of_particle_effect_properties = sizeof(particle_effect_property_names) / sizeof(particle_effect_property_names[0]);
SCRIPT_COMMAND particle_effect_commands[] =
{
	{"BEGIN:EFFECT", begin_particle_effect_command},
	{"END:EFFECT", end_particle_effect_command},
	{"NAME:", name_command},
	{"TEXTURE_SLOT:", texture_slot_command},
	{"START_COLOUR:", start_colour_command},
	{"END_COLOUR:", end_colour_command},
	{"START_SIZE:", start_size_command},
	{"END_SIZE:", end_size_command},
	{"LIFE:", life_command},
	{"SPREAD:", spread_command},
	{"RATE:", rate_command},
	{"GRAVITY:", gravity_command},
	{"GROWTH:", growth_command},
	{"GROWTH_ORIGIN:", growth_origin_command},
	{"COLOUR_CHANGE:", colour_change_command},
	{"FADE:", fade_command},
	{"ADDITIVE:", additive_command},
	{"ZWRITE:", zwrite_command},
	{"BOUNCE:", bounce_command},
	{"ROLL:", roll_command},
	{"DRAG:", drag_command},
	{"FADE_DISTANCE:", fade_distance_command},
	{"UPDATE_RADIUS:", update_radius_command}
};
int number_of_particle_effect_commands = sizeof(particle_effect_commands) / sizeof(particle_effect_commands[0]);
int number_of_particle_effects = 0;

char particle_effect_file_name[MAX_LINE_LENGTH];
PARTICLE_EFFECT particle_effects[MAX_PARTICLE_EFFECTS];
int particle_effect_begun;
PARTICLE_EFFECT_PROPERTIES particle_effect_properties;
int particle_effect_line_number;

// FUNCTION: 0x469a20
void load_particle_effect_include_file(char *filename)
{
	char line[MAX_LINE_LENGTH];
	char buffer[MAX_LINE_LENGTH];
	char name[MAX_LINE_LENGTH];
	char path[MAX_LINE_LENGTH];
	char directory[MAX_LINE_LENGTH];
	MEMORY_FILE *file;
	char *text;

	safe_strcpy(directory, MAX_LINE_LENGTH, filename);
	text = strrchr(directory, '\\');
	if (!text)
		directory[0] = 0;
	else
		*text = 0;
	file = safe_memory_file_open(particle_mem_pool, filename);
	if (!file)
	{
#line 218 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to load particle effect file \"%s\"", filename);
	}
	while (sgets(line, MAX_LINE_LENGTH, file))
	{
		text = strchr(line, '\n');
		if (text)
			*text = 0;
		text = line;
		while (*text == '\t')
			text++;
		safe_strcpy(buffer, MAX_LINE_LENGTH, text);
		safe_strcpy(line, MAX_LINE_LENGTH, buffer);
		text = strstr(line, "//");
		if (text)
			*text = 0;
		if (!line[0])
			continue;
		if (!strncmp("#include", line, strlen("#include")))
		{
			sscanf(line, "#include \"%[^\"]", name);
			safe_sprintf(path, MAX_LINE_LENGTH, "%s\\%s", directory, name);
			load_particle_effect_file(path);
		}
	}
	safe_memory_file_close(particle_mem_pool, file);
}

// FUNCTION: 0x469bd0
PARTICLE_TYPE load_particle_effect_file(char *filename)
{
	char line[MAX_LINE_LENGTH];
	char buffer[MAX_LINE_LENGTH];
	MEMORY_FILE *file;
	char *text;
	unsigned int property;
	PARTICLE_TYPE type;

	particle_effect_begun = 0;
	particle_effect_line_number = 0;
	memset(&particle_effect_properties, 0, sizeof(PARTICLE_EFFECT_PROPERTIES));
	safe_strcpy(particle_effect_file_name, MAX_LINE_LENGTH, filename);
	memset(&particle_effects[number_of_particle_effects], 0, sizeof(PARTICLE_EFFECT));
	file = safe_memory_file_open(particle_mem_pool, filename);
	if (!file)
	{
#line 331 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to load particle effect file \"%s\"", filename);
	}
	while (sgets(line, MAX_LINE_LENGTH, file))
	{
		int loop;

		particle_effect_line_number++;
		text = strchr(line, '\n');
		if (text)
			*text = 0;
		text = line;
		while (*text == '\t')
			text++;
		safe_strcpy(buffer, MAX_LINE_LENGTH, text);
		safe_strcpy(line, MAX_LINE_LENGTH, buffer);
		text = strstr(line, "//");
		if (text)
			*text = 0;
		if (!line[0])
			continue;
		for (loop = 0; loop < number_of_particle_effect_commands; loop++)
		{
			if (!strncmp(particle_effect_commands[loop].name, line, strlen(particle_effect_commands[loop].name)))
			{
				particle_effect_commands[loop].function(line + strlen(particle_effect_commands[loop].name));
				break;
			}
		}
		if (loop == number_of_particle_effect_commands)
		{
#line 402 "\modules5\effects\parteff.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown command", particle_effect_file_name, particle_effect_line_number);
		}
	}
	safe_memory_file_close(particle_mem_pool, file);
	for (property = 0; property < number_of_particle_effect_properties; property++)
	{
		unsigned int properties = *(unsigned int *)&particle_effect_properties;

		if ((1 << property) & ~properties)
		{
#line 422 "\modules5\effects\parteff.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s) - Missing mandatory property (%s)", particle_effect_file_name, particle_effect_property_names[property].name);
		}
	}
	type.index = number_of_particle_effects++;
	return type;
}

// FUNCTION: 0x469e80
PARTICLE_TYPE get_particle_effect_type(char *name)
{
	PARTICLE_TYPE type;
	int loop;

	for (loop = 0; loop < number_of_particle_effects; loop++)
	{
		if (!strcmp(particle_effects[loop].name, name))
		{
			type.valid = 1;
			type.index = loop;
			return type;
		}
	}
	type.valid = 0;
	return type;
}

// FUNCTION: 0x469ef0
static void begin_particle_effect_command(char *text)
{
	if (particle_effect_begun)
	{
#line 470 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Cannot nest effect blocks", particle_effect_file_name, particle_effect_line_number);
	}
	particle_effect_begun = 1;
}

// FUNCTION: 0x469f50
static void end_particle_effect_command(char *text)
{
	if (!particle_effect_begun)
	{
#line 484 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - END:EFFECT without a BEGIN_EFFECT", particle_effect_file_name, particle_effect_line_number);
	}
	particle_effect_begun = 0;
}

// FUNCTION: 0x469fa0
static void name_command(char *text)
{
	sscanf(text, "\"%[^\"]\"", particle_effects[number_of_particle_effects].name);
	particle_effect_properties.name = 1;
}

// FUNCTION: 0x469fe0
static void texture_slot_command(char *text)
{
	char name[0x40];
	int slot;

	sscanf(text, "\"%[^\"]\"", name);
	slot = get_particle_texture_slot_index(name);
	if (slot < 0)
	{
#line 518 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Texture slot specified in particle effect file not found.  Note that the app must create the texture slot before loading the effect file.");
	}
	particle_effects[number_of_particle_effects].texture_slot = slot;
	particle_effect_properties.texture_slot = 1;
}

// FUNCTION: 0x46a050
static void start_colour_command(char *text)
{
	int red;
	int green;
	int blue;
	int alpha;
	char *value = text;
	int number = 1;

	sscanf(text, "(%d,%d,%d,%d)", &red, &green, &blue, &alpha);
	particle_effects[number_of_particle_effects].start_colour[0].r = red;
	particle_effects[number_of_particle_effects].start_colour[0].g = green;
	particle_effects[number_of_particle_effects].start_colour[0].b = blue;
	particle_effects[number_of_particle_effects].start_colour[0].a = alpha;
	while ((value = strchr(value, ':')) != NULL)
	{
		value++;
		sscanf(value, "(%d,%d,%d,%d)", &red, &green, &blue, &alpha);
		particle_effects[number_of_particle_effects].start_colour[number].r = red;
		particle_effects[number_of_particle_effects].start_colour[number].g = green;
		particle_effects[number_of_particle_effects].start_colour[number].b = blue;
		particle_effects[number_of_particle_effects].start_colour[number].a = alpha;
		number++;
	}
	if (particle_effects[number_of_particle_effects].number_of_colours && number != particle_effects[number_of_particle_effects].number_of_colours)
	{
#line 575 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - START_COLOUR and END_COLOUR must have the same number of values", particle_effect_file_name, particle_effect_line_number);
	}
	particle_effects[number_of_particle_effects].number_of_colours = number;
	particle_effect_properties.start_colour = 1;
}

// FUNCTION: 0x46a1a0
static void end_colour_command(char *text)
{
	int red;
	int green;
	int blue;
	int alpha;
	char *value = text;
	int number = 1;

	sscanf(text, "(%d,%d,%d,%d)", &red, &green, &blue, &alpha);
	particle_effects[number_of_particle_effects].end_colour[0].r = red;
	particle_effects[number_of_particle_effects].end_colour[0].g = green;
	particle_effects[number_of_particle_effects].end_colour[0].b = blue;
	particle_effects[number_of_particle_effects].end_colour[0].a = alpha;
	while ((value = strchr(value, ':')) != NULL)
	{
		value++;
		sscanf(value, "(%d,%d,%d,%d)", &red, &green, &blue, &alpha);
		particle_effects[number_of_particle_effects].end_colour[number].r = red;
		particle_effects[number_of_particle_effects].end_colour[number].g = green;
		particle_effects[number_of_particle_effects].end_colour[number].b = blue;
		particle_effects[number_of_particle_effects].end_colour[number].a = alpha;
		number++;
	}
	if (particle_effects[number_of_particle_effects].number_of_colours && number != particle_effects[number_of_particle_effects].number_of_colours)
	{
#line 633 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - END_COLOUR and END_COLOUR must have the same number of values", particle_effect_file_name, particle_effect_line_number);
	}
	particle_effects[number_of_particle_effects].number_of_colours = number;
	particle_effect_properties.end_colour = 1;
}

// FUNCTION: 0x46a2f0
static void start_size_command(char *text)
{
	char *value = text;
	int number = 1;

	sscanf(text, "(%f)", &particle_effects[number_of_particle_effects].start_size[0]);
	while ((value = strchr(value, ':')) != NULL)
	{
		value++;
		sscanf(value, "(%f)", &particle_effects[number_of_particle_effects].start_size[number++]);
	}
	if (particle_effects[number_of_particle_effects].number_of_sizes && number != particle_effects[number_of_particle_effects].number_of_sizes)
	{
#line 674 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - START_SIZE and END_SIZE must have the same number of values", particle_effect_file_name, particle_effect_line_number);
	}
	particle_effects[number_of_particle_effects].number_of_sizes = number;
	particle_effect_properties.start_size = 1;
}

// FUNCTION: 0x46a3e0
static void end_size_command(char *text)
{
	char *value = text;
	int number = 1;

	sscanf(text, "(%f)", &particle_effects[number_of_particle_effects].end_size[0]);
	while ((value = strchr(value, ':')) != NULL)
	{
		value++;
		sscanf(value, "(%f)", &particle_effects[number_of_particle_effects].end_size[number++]);
	}
	if (particle_effects[number_of_particle_effects].number_of_sizes && number != particle_effects[number_of_particle_effects].number_of_sizes)
	{
#line 715 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - START_SIZE and END_SIZE must have the same number of values", particle_effect_file_name, particle_effect_line_number);
	}
	particle_effects[number_of_particle_effects].number_of_sizes = number;
	particle_effect_properties.end_size = 1;
}

// FUNCTION: 0x46a4d0
static void life_command(char *text)
{
	char *value = text;
	int number;

	sscanf(text, "(%f)", &particle_effects[number_of_particle_effects].life[0]);
	particle_effects[number_of_particle_effects].inverse_life[0] = 1.0f / particle_effects[number_of_particle_effects].life[0];
	number = 1;
	while ((value = strchr(value, ':')) != NULL)
	{
		value++;
		sscanf(value, "(%f)", &particle_effects[number_of_particle_effects].life[number]);
		particle_effects[number_of_particle_effects].inverse_life[number] = 1.0f / particle_effects[number_of_particle_effects].life[number];
		number++;
	}
	particle_effects[number_of_particle_effects].number_of_lives = number;
	particle_effect_properties.life = 1;
}

// FUNCTION: 0x46a5a0
static void spread_command(char *text)
{
	sscanf(text, "%f", &particle_effects[number_of_particle_effects].spread);
	particle_effects[number_of_particle_effects].spread *= 0.017453292f;
	particle_effect_properties.spread = 1;
}

// FUNCTION: 0x46a600
static void rate_command(char *text)
{
	sscanf(text, "%f", &particle_effects[number_of_particle_effects].rate);
	particle_effect_properties.rate = 1;
}

// FUNCTION: 0x46a640
static void gravity_command(char *text)
{
	sscanf(text, "%f", &particle_effects[number_of_particle_effects].gravity);
	particle_effect_properties.gravity = 1;
}

// FUNCTION: 0x46a680
static void growth_command(char *text)
{
	particle_effect_properties.growth = 1;
	if (!strcmp("PARTICLE_ANIM_NONE", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_NONE;
	else if (!strcmp("PARTICLE_ANIM_LINEAR_UP", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_LINEAR_UP;
	else if (!strcmp("PARTICLE_ANIM_LINEAR_DOWN", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_LINEAR_DOWN;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_ACC", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SQUARE_UP_ACC;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_DEC", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SQUARE_UP_DEC;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_DOWN", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SQUARE_DOWN;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_DOWN_20", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SQUARE_UP_DOWN_20;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_20", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SQUARE_UP_20;
	else if (!strcmp("PARTICLE_ANIM_SIN", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SIN;
	else if (!strcmp("PARTICLE_ANIM_SIN_HS", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SIN_HS;
	else if (!strcmp("PARTICLE_ANIM_SIN_RAMP_SUSTAIN", text))
		particle_effects[number_of_particle_effects].growth = PARTICLE_ANIM_SIN_RAMP_SUSTAIN;
	else
	{
#line 884 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}

// FUNCTION: 0x46a8a0
static void growth_origin_command(char *text)
{
	particle_effect_properties.growth_origin = 1;
	if (!strcmp("PARTICLE_GROWTH_ORIGIN_CENTRE", text))
		particle_effects[number_of_particle_effects].growth_origin = 0;
	else if (!strcmp("PARTICLE_GROWTH_ORIGIN_BASE", text))
		particle_effects[number_of_particle_effects].growth_origin = 1;
	else
	{
#line 907 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}

// FUNCTION: 0x46a940
static void colour_change_command(char *text)
{
	particle_effect_properties.colour_change = 1;
	if (!strcmp("PARTICLE_ANIM_NONE", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_NONE;
	else if (!strcmp("PARTICLE_ANIM_LINEAR_UP", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_LINEAR_UP;
	else if (!strcmp("PARTICLE_ANIM_LINEAR_DOWN", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_LINEAR_DOWN;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_ACC", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_SQUARE_UP_ACC;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_DEC", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_SQUARE_UP_DEC;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_DOWN", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_SQUARE_DOWN;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_DOWN_20", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_SQUARE_UP_DOWN_20;
	else if (!strcmp("PARTICLE_ANIM_SIN", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_SIN;
	else if (!strcmp("PARTICLE_ANIM_SIN_HS", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_SIN_HS;
	else if (!strcmp("PARTICLE_ANIM_SIN_RAMP_SUSTAIN", text))
		particle_effects[number_of_particle_effects].colour_change = PARTICLE_ANIM_SIN_RAMP_SUSTAIN;
	else
	{
#line 978 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}

// FUNCTION: 0x46ab30
static void fade_command(char *text)
{
	particle_effect_properties.fade = 1;
	if (!strcmp("PARTICLE_ANIM_NONE", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_NONE;
	else if (!strcmp("PARTICLE_ANIM_LINEAR_UP", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_LINEAR_UP;
	else if (!strcmp("PARTICLE_ANIM_LINEAR_DOWN", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_LINEAR_DOWN;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_ACC", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_SQUARE_UP_ACC;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_DEC", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_SQUARE_UP_DEC;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_DOWN", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_SQUARE_DOWN;
	else if (!strcmp("PARTICLE_ANIM_SQUARE_UP_DOWN_20", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_SQUARE_UP_DOWN_20;
	else if (!strcmp("PARTICLE_ANIM_SIN", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_SIN;
	else if (!strcmp("PARTICLE_ANIM_SIN_HS", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_SIN_HS;
	else if (!strcmp("PARTICLE_ANIM_SIN_RAMP_SUSTAIN", text))
		particle_effects[number_of_particle_effects].fade = PARTICLE_ANIM_SIN_RAMP_SUSTAIN;
	else
	{
#line 1049 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}

// FUNCTION: 0x46ad20
static void roll_command(char *text)
{
	particle_effect_properties.roll = 1;
	particle_effects[number_of_particle_effects].roll = 0;
}

// FUNCTION: 0x46ad40
static void bounce_command(char *text)
{
	particle_effect_properties.bounce = 1;
	if (!strcmp(text, "TRUE"))
		particle_effects[number_of_particle_effects].bounce = 1;
	else if (!strcmp(text, "FALSE"))
		particle_effects[number_of_particle_effects].bounce = 0;
	else
	{
#line 1104 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}

// FUNCTION: 0x46ade0
static void drag_command(char *text)
{
	particle_effect_properties.drag = 1;
	if (!strcmp(text, "TRUE"))
		particle_effects[number_of_particle_effects].drag = 1;
	else if (!strcmp(text, "FALSE"))
		particle_effects[number_of_particle_effects].drag = 0;
	else
	{
#line 1127 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}

// FUNCTION: 0x46ae80
static void fade_distance_command(char *text)
{
	float distance;

	sscanf(text, "%f", &distance);
	if (distance != 0.0f)
	{
		particle_effects[number_of_particle_effects].fade_distance = distance;
		particle_effects[number_of_particle_effects].inverse_fade_distance = 1.0f / distance;
	}
}

// FUNCTION: 0x46aee0
static void update_radius_command(char *text)
{
	float radius;

	sscanf(text, "%f", &radius);
	particle_effects[number_of_particle_effects].update_radius_squared = radius * radius;
}

// FUNCTION: 0x46af20
static void additive_command(char *text)
{
	particle_effect_properties.additive = 1;
	if (!strcmp(text, "TRUE"))
		particle_effects[number_of_particle_effects].additive = 1;
	else if (!strcmp(text, "FALSE"))
		particle_effects[number_of_particle_effects].additive = 0;
	else
	{
#line 1197 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}

// FUNCTION: 0x46afc0
static void zwrite_command(char *text)
{
	particle_effect_properties.zwrite = 1;
	if (!strcmp(text, "TRUE"))
		particle_effects[number_of_particle_effects].zwrite = 1;
	else if (!strcmp(text, "FALSE"))
		particle_effects[number_of_particle_effects].zwrite = 0;
	else
	{
#line 1220 "\modules5\effects\parteff.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown parameter", particle_effect_file_name, particle_effect_line_number);
	}
}
