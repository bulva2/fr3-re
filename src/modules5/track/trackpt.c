/* \modules5\track\trackpt.c: particle emitters of the track's objects, described by a script. The file name is the original's,
   the other names are ours. */

#include <stdio.h>
#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <mfile.h>
#include <obj3d.h>
#include <safemem.h>
#include <safestr.h>
#include <trackpt.h>
#include <vector.h>
#include <trackdb.h>
#include <matrix.h>

#define MAX_TRACK_PARTICLE_EFFECTS 32
#define MAX_LINE_LENGTH 256

typedef struct
{
	unsigned int valid : 1;
	unsigned int unknown : 31;
} PARTICLE_TYPE;

typedef struct
{
	PARTICLE_TYPE type;
	char name[0x40];
	char object_name[0x40];
	object_3d_id_number object_id;
	char unknown_88[0x24];
	float velocity;
	char unknown_b0[0x10];
} TRACK_PARTICLE_EFFECT;

/* known members only */
typedef struct
{
	object_3d_id_number id;
	unsigned int sub_object_id;
	int unknown_8;
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
} SCENE_OBJECT;

typedef struct SCENE
{
	char unknown_0[8];
	short number_of_objects;
	char unknown_a[0x26];
	SCENE_OBJECT *objects;
} SCENE;

typedef struct
{
	char name[0x40];
	void (*function)(char *text);
} SCRIPT_COMMAND;

extern object_3d_id_number get_object_3d_scene_link_type_id_from_name(int database_id, char *name);
extern SCENE *get_object_3d_scene_ptr(int id);
extern int get_particle_system_initialised(void);
extern PARTICLE_TYPE get_particle_effect_type(char *name);
extern void *create_particle_emitter(char *name, int number_of_types);
extern void *add_particle_emitter_type(void *emitter, PARTICLE_TYPE type);
extern void destroy_particle_emitter(void *emitter);
extern void particle_emitter_enable(void *emitter);
extern void particle_emitter_set_velocity(void *emitter, VECTOR *velocity);
extern void particle_emitter_set_position(void *emitter, VECTOR *position);

static void begin_effect_command(char *text);
static void end_effect_command(char *text);
static void effect_name_command(char *text);
static void maya_name_command(char *text);
static void velocity_magnitude_command(char *text);
void load_track_particle_effects(char *filename);
TRACK_PARTICLE_EFFECT *get_track_particle_effect(unsigned int object_number);

SCRIPT_COMMAND track_particle_commands[] =
{
	{"BEGIN:EFFECT", begin_effect_command},
	{"END:EFFECT", end_effect_command},
	{"EFFECT_NAME:", effect_name_command},
	{"MAYA_NAME:", maya_name_command},
	{"VELOCITY_MAGNITUDE:", velocity_magnitude_command}
};
unsigned int number_of_track_particle_commands = sizeof(track_particle_commands) / sizeof(track_particle_commands[0]);
unsigned int number_of_track_particle_effects = 0;
unsigned int track_particle_line_number = 0;
int track_particles_initialised = 0;
int track_particle_effect_begun = 0;
int track_particles_enabled = 1;

TRACK_PARTICLE_EFFECT track_particle_effects[MAX_TRACK_PARTICLE_EFFECTS];
MEMORY_POOL track_particle_memory_pool;
TRACK_PARTICLES *track_particles;

// FUNCTION: 0x468f30
void initialise_track_particles(TRACK_PARTICLES *particles, char *filename)
{
	track_particles = particles;
	track_particle_memory_pool = create_memory_pool("Track Particle Effect Memory");
	memset(track_particles, 0, sizeof(TRACK_PARTICLES));
	track_particles->id.database_id = 0xff;
	track_particles->id.database_index = 0xf;
	track_particles->id.type = 0xf;
	track_particles->id.index = 0xffff;
	load_track_particle_effects(filename);
	track_particles_initialised = 1;
}

// FUNCTION: 0x468f80
void set_track_particles_enabled(int enabled)
{
	track_particles_enabled = enabled;
}

// FUNCTION: 0x468f90
void find_track_particle_effects(void)
{
	unsigned int loop;

	for (loop = 0; loop < number_of_track_particle_effects; loop++)
	{
		PARTICLE_TYPE type = get_particle_effect_type(track_particle_effects[loop].name);

		if (!type.valid)
		{
#line 166 "\modules5\track\trackpt.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Couldn't find track particle effect: %s", track_particle_effects[loop].name);
		}
		track_particle_effects[loop].type = type;
		track_particle_effects[loop].object_id = get_object_3d_scene_link_type_id_from_name(get_track_database_id(), track_particle_effects[loop].object_name);
		if (!OBJECT_3D_ID_VALID(track_particle_effects[number_of_track_particle_effects].object_id))
		{
#line 178 "\modules5\track\trackpt.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Maya name in track particle effect file doesn't exist: %s", track_particle_effects[loop].object_name);
		}
	}
}

// FUNCTION: 0x4690c0
void destroy_track_particle_emitters(void)
{
	if (track_particles->number_of_emitters)
	{
		int loop;

		for (loop = 0; loop < track_particles->number_of_emitters; loop++)
		{
			destroy_particle_emitter(track_particles->emitters[loop]);
			track_particles->emitters[loop] = 0;
			track_particles->types[loop] = 0;
		}
		safe_free(track_particle_memory_pool, track_particles->emitters);
		safe_free(track_particle_memory_pool, track_particles->types);
		track_particles->emitters = 0;
		track_particles->types = 0;
	}
	track_particles->number_of_emitters = 0;
}

// FUNCTION: 0x469150
void create_track_particle_emitters(void)
{
	int loop;
	VIEWPOINT vp;
	SCENE_OBJECT *instance;
	int count;
	int index;

	if (get_particle_system_initialised() && track_particles->scene)
	{
		track_particles->number_of_emitters = 0;
		for (loop = 0; loop < track_particles->scene->number_of_objects; loop++)
		{
			SCENE *object = get_object_3d_scene_ptr(track_particles->scene->objects[loop].id);

			track_particles->number_of_emitters += object->number_of_objects;
		}
		track_particles->emitters = safe_malloc_aligned_memory(track_particle_memory_pool, track_particles->number_of_emitters * sizeof(void *), 0);
		track_particles->types = safe_malloc_aligned_memory(track_particle_memory_pool, track_particles->number_of_emitters * sizeof(void *), 0);
		memset(track_particles->emitters, 0, track_particles->number_of_emitters * sizeof(void *));
		memset(track_particles->types, 0, track_particles->number_of_emitters * sizeof(void *));
		track_particles->number_of_emitters = 0;
		for (index = 0; index < track_particles->scene->number_of_objects; index++)
		{
			SCENE *object = get_object_3d_scene_ptr(track_particles->scene->objects[index].id);

			for (count = 0; count < object->number_of_objects; count++)
			{
				TRACK_PARTICLE_EFFECT *effect;

				instance = &object->objects[count];
				effect = get_track_particle_effect(instance->sub_object_id >> 16);
				if (effect)
				{
					void *emitter = create_particle_emitter("Track Emitter", 1);
					VECTOR velocity;
					void *type = add_particle_emitter_type(emitter, effect->type);

					get_4d_transformation_matrix(&vp, -instance->heading, -instance->pitch, instance->roll, instance->x, instance->y, instance->z);
					velocity.x = vp.yv.x * effect->velocity;
					velocity.y = vp.yv.y * effect->velocity;
					velocity.z = vp.yv.z * effect->velocity;
					velocity.w = vp.yv.w * effect->velocity;
					particle_emitter_set_position(type, &vp.position);
					particle_emitter_set_velocity(type, &velocity);
					particle_emitter_enable(type);
					track_particles->emitters[track_particles->number_of_emitters] = emitter;
					track_particles->types[track_particles->number_of_emitters] = type;
					track_particles->number_of_emitters++;
				}
			}
		}
	}
}

// FUNCTION: 0x469370
TRACK_PARTICLE_EFFECT *get_track_particle_effect(unsigned int object_number)
{
	unsigned int loop;

	for (loop = 0; loop < number_of_track_particle_effects; loop++)
	{
		if (object_number == (unsigned int)track_particle_effects[loop].object_id >> 16)
			return &track_particle_effects[loop];
	}
	return 0;
}

// FUNCTION: 0x4693c0
void load_track_particle_effects(char *filename)
{
	char line[MAX_LINE_LENGTH];
	char buffer[MAX_LINE_LENGTH];
	MEMORY_FILE *file;

	track_particle_line_number = 0;
	track_particle_effect_begun = 0;
	number_of_track_particle_effects = 0;
	file = safe_memory_file_open(track_particle_memory_pool, filename);
	if (!file)
	{
#line 395 "\modules5\track\trackpt.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Failed to load track particle effect file \"%s\"", filename);
	}
	while (sgets(line, MAX_LINE_LENGTH, file))
	{
		unsigned int loop;
		char *text;

		track_particle_line_number++;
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
		for (loop = 0; loop < number_of_track_particle_commands; loop++)
		{
			if (!strncmp(track_particle_commands[loop].name, line, strlen(track_particle_commands[loop].name)))
			{
				track_particle_commands[loop].function(line + strlen(track_particle_commands[loop].name));
				break;
			}
		}
		if (loop == number_of_track_particle_commands)
		{
#line 466 "\modules5\track\trackpt.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("ERROR IN PARTICLE EFFECT SCRIPT (%s:%d) - Unknown command", filename, track_particle_line_number);
		}
	}
	safe_memory_file_close(track_particle_memory_pool, file);
}

// FUNCTION: 0x4695a0
static void begin_effect_command(char *text)
{
	if (track_particle_effect_begun)
	{
#line 485 "\modules5\track\trackpt.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Error in track particle effect file (line %u) - Cannot nest BEGIN:EFFECT commands", track_particle_line_number);
	}
	track_particle_effect_begun = 1;
}

// FUNCTION: 0x4695f0
static void end_effect_command(char *text)
{
	if (!track_particle_effect_begun)
	{
#line 499 "\modules5\track\trackpt.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Error in track particle effect file (line %u) - END:EFFECT without a matching BEGIN:EFFECT", track_particle_line_number);
	}
	track_particle_effect_begun = 0;
	number_of_track_particle_effects++;
}

// FUNCTION: 0x469640
static void effect_name_command(char *text)
{
	if (!track_particle_effect_begun)
	{
#line 515 "\modules5\track\trackpt.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Error in track particle effect file (line %u) - Command must be within BEGIN:EFFECT and END:EFFECT commands", track_particle_line_number);
	}
	sscanf(text, "\"%[^\"]\"", track_particle_effects[number_of_track_particle_effects].name);
}

// FUNCTION: 0x4696b0
static void maya_name_command(char *text)
{
	if (!track_particle_effect_begun)
	{
#line 529 "\modules5\track\trackpt.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Error in track particle effect file (line %u) - Command must be within BEGIN:EFFECT and END:EFFECT commands", track_particle_line_number);
	}
	sscanf(text, "\"%[^\"]\"", track_particle_effects[number_of_track_particle_effects].object_name);
}

// FUNCTION: 0x469720
static void velocity_magnitude_command(char *text)
{
	if (!track_particle_effect_begun)
	{
#line 543 "\modules5\track\trackpt.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Error in track particle effect file (line %u) - Command must be within BEGIN:EFFECT and END:EFFECT commands", track_particle_line_number);
	}
	sscanf(text, "%f", &track_particle_effects[number_of_track_particle_effects].velocity);
}
