/* \fr3\source\entity\mobile\soundeff\se_load.c: reading the sounds of a track. Function names are ours. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <safestr.h>
#include <gamepool.h>
#include <file_tag.h>
#include <db_track.h>
#include <soundsys.h>
#include <soundeff.h>
#include <trackdb.h>

extern char *track_animating_object_type_names[];

SOUND_BANK sound_effect_banks[NUM_SOUND_EFFECT_SUB_TYPES];

int load_sound_effect_file(ENTITY *en, char *filename);
int load_sound_effect(ENTITY *en, TAG_MEMORY_FILE *file_ptr);
int load_static_sound(ENTITY *en, TAG_MEMORY_FILE *file_ptr);
void load_static_sound_position(STATIC_SOUND *sound, TAG_MEMORY_FILE *file_ptr);
void load_static_sound_lap_play(STATIC_SOUND *sound, TAG_MEMORY_FILE *file_ptr);
int load_animated_sounds(ENTITY *en, TAG_MEMORY_FILE *file_ptr);
int get_track_has_sound_effects(char *track_name);
void get_sound_effect_bank_name(int sub_type, char *buffer, int size);
void get_sound_effect_bank_directory(int sub_type, char *track_name, char *buffer, int size);
int get_sound_effect_sub_type_has_bank(int sub_type);
void get_sound_effect_filename(ENTITY *en, char *track_name, char *buffer, int size);
void get_sound_effect_sub_type_name(int sub_type, char *buffer, int size);
int load_reverb_range(ENTITY *en, TAG_MEMORY_FILE *file_ptr);

// FUNCTION: 0x4db850
void load_sound_effect_banks(void)
{
	char *track_name = get_gameflow_track_name();

	if (get_track_has_sound_effects(track_name) == 1)
	{
		int loop;

		for (loop = 1; loop < NUM_SOUND_EFFECT_SUB_TYPES; loop++)
		{
			if (get_sound_effect_sub_type_has_bank(loop) == 1)
			{
				char directory[SOUND_EFFECT_NAME_LENGTH];
				char name[SOUND_EFFECT_NAME_LENGTH];

				get_sound_effect_bank_directory(loop, track_name, directory, sizeof(directory));
				get_sound_effect_bank_name(loop, name, sizeof(name));
				sound_effect_banks[loop] = load_sound_bank_file(directory, name);
				get_sound_bank_valid(sound_effect_banks[loop]);
			}
		}
	}
}

// FUNCTION: 0x4db8e0
int load_sound_effect_entity(ENTITY *en)
{
	char *track_name = get_gameflow_track_name();
	int loaded = 1;
	int errors = 0;

	if (get_track_has_sound_effects(track_name) == 1)
	{
		int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;
		SOUND_BANK bank = sound_effect_banks[sub_type];
		int has_bank = get_sound_effect_sub_type_has_bank(sub_type);
		int valid = get_sound_bank_valid(bank);

		if (!has_bank || valid == 1)
		{
			char filename[SOUND_EFFECT_NAME_LENGTH];

			get_sound_effect_filename(en, track_name, filename, sizeof(filename));
			errors = load_sound_effect_file(en, filename);
		}
	}
	if (errors > 0)
		loaded = 0;
	return loaded;
}

// FUNCTION: 0x4db960
int load_sound_effect_file(ENTITY *en, char *filename)
{
	MEMORY_POOL pool = get_game_memory_pool(0x2c);
	int errors = 0;
	TAG_MEMORY_FILE *file_ptr = load_tag_memory_file(pool, filename, 0, application_file_tags, NUMBER_OF_APPLICATION_FILE_TAGS);
	int done = 0;

	while (!done)
	{
		int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_SOUND_EFFECT:
				if (!load_sound_effect(en, file_ptr))
				{
					errors++;
					done = 1;
				}
				break;
			case FILE_TAG_END:
				done = 1;
				break;
			default:
#line 278 "\fr3\source\entity\mobile\soundeff\se_load.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("SE_LOAD: Invalid File Tag");
				break;
		}
	}

	close_tag_memory_file(pool, file_ptr);
	return errors;
}

// FUNCTION: 0x4dba00
int load_sound_effect(ENTITY *en, TAG_MEMORY_FILE *file_ptr)
{
	int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;
	int loaded = 0;

	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_REVERB:
			loaded = load_reverb_range(en, file_ptr);
			break;
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
			loaded = load_animated_sounds(en, file_ptr);
			break;
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			loaded = load_static_sound(en, file_ptr);
			break;
		case SOUND_EFFECT_SUB_TYPE_INVALID:
		default:
#line 344 "\fr3\source\entity\mobile\soundeff\se_load.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Sound Effect Entity Sub Type %d", sub_type);
			break;
	}

	return loaded;
}

// FUNCTION: 0x4dba70
void load_sound_effect_sample_volume(SOUND_EFFECT_SAMPLE *sample, TAG_MEMORY_FILE *file_ptr)
{
	sample->volume = get_next_file_float(file_ptr);
	sample->volume_fade_start_distance = get_next_file_float(file_ptr);
	sample->volume_fade_end_distance = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4dbaa0
int load_static_sound(ENTITY *en, TAG_MEMORY_FILE *file_ptr)
{
	char name[SOUND_EFFECT_NAME_LENGTH];
	SOUND_EFFECT_SAMPLE sample;
	STATIC_SOUND sound;

	get_next_file_string(file_ptr, name, sizeof(name));
	sample.data_10 = get_next_file_int(file_ptr);
	load_static_sound_position(&sound, file_ptr);
	load_sound_effect_sample_volume(&sample, file_ptr);
	sound.play_type = get_next_file_int(file_ptr);
	load_static_sound_lap_play(&sound, file_ptr);
	sample.sound = find_sound_effect_sample(en, name);
	get_sound_id_valid(sample.sound);
	create_static_sound(en, &sample.sound, sample.data_10, &sound.position, sound.interpolant, sample.volume,
		sample.volume_fade_start_distance, sample.volume_fade_end_distance, sound.play_type, sound.lap_play_type,
		sound.number_of_laps);
	return 1;
}

// FUNCTION: 0x4dbb40
void load_static_sound_position(STATIC_SOUND *sound, TAG_MEMORY_FILE *file_ptr)
{
	sound->position.x = get_next_file_float(file_ptr);
	sound->position.y = get_next_file_float(file_ptr);
	sound->position.z = get_next_file_float(file_ptr);
	sound->interpolant = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4dbb70
void load_static_sound_lap_play(STATIC_SOUND *sound, TAG_MEMORY_FILE *file_ptr)
{
	sound->lap_play_type = get_next_file_int(file_ptr);
	sound->number_of_laps = 0;
	if (sound->lap_play_type == SOUND_EFFECT_LAP_PLAY_EVERY_N_LAPS)
		sound->number_of_laps = get_next_file_int(file_ptr);
}

/* One sound in the file is for all the objects of a type. */
// FUNCTION: 0x4dbba0
int load_animated_sounds(ENTITY *en, TAG_MEMORY_FILE *file_ptr)
{
	int loaded = 0;
	TRACK_ANIMATING_OBJECT *objects = get_track_animating_objects();

	if (objects)
	{
		int number_of_objects = get_track_number_of_animating_objects();
		char name[SOUND_EFFECT_NAME_LENGTH];
		SOUND_EFFECT_SAMPLE sample;
		int type;
		SOUND_ID sound;
		int loop;

		loaded = 1;
		type = get_next_file_enum(file_ptr, track_animating_object_type_names, 0x11);
		get_next_file_string(file_ptr, name, sizeof(name));
		sound = find_sound_effect_sample(en, name);
		get_sound_id_valid(sound);
		load_sound_effect_sample_volume(&sample, file_ptr);

		for (loop = 0; loop < number_of_objects; loop++)
		{
			if (objects[loop].type == type)
				create_animated_sound(en, &sound, sample.volume, sample.volume_fade_start_distance,
					sample.volume_fade_end_distance, loop);
		}
	}
	return loaded;
}

// FUNCTION: 0x4dbc70
int get_track_has_sound_effects(char *track_name)
{
	int found = 0;
	MEMORY_POOL pool = get_game_memory_pool(0x2c);
	TAG_MEMORY_FILE *file_ptr = load_tag_memory_file(pool, "sound\\snd_trks", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	int number_of_tracks = get_next_file_int(file_ptr);
	int loop;

	for (loop = 0; loop < number_of_tracks; loop++)
	{
		char name[SOUND_EFFECT_NAME_LENGTH];

		get_next_file_string(file_ptr, name, sizeof(name));
		if (stricmp(name, track_name) == 0)
		{
			found = 1;
			break;
		}
	}

	close_tag_memory_file(pool, file_ptr);
	return found;
}

// FUNCTION: 0x4dbd00
void get_sound_effect_bank_name(int sub_type, char *buffer, int size)
{
	get_sound_effect_sub_type_name(sub_type, buffer, size);
}

// FUNCTION: 0x4dbd10
void get_sound_effect_bank_directory(int sub_type, char *track_name, char *buffer, int size)
{
	DATABASE_TRACK *track = get_database_track_data(track_name);
	char name[SOUND_EFFECT_NAME_LENGTH];

	get_sound_effect_sub_type_name(sub_type, name, sizeof(name));
	safe_sprintf(buffer, size, "SND\\TRACK\\%s\\%s\\%s", track_group_type_names[track->track_group_type], track_name, name);
}

// FUNCTION: 0x4dbd70
int get_sound_effect_sub_type_has_bank(int sub_type)
{
	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			return 1;
	}

	return 0;
}

// FUNCTION: 0x4dbd90
void get_sound_effect_filename(ENTITY *en, char *track_name, char *buffer, int size)
{
	DATABASE_TRACK *track = get_database_track_data(track_name);
	char name[SOUND_EFFECT_NAME_LENGTH];

	get_sound_effect_sub_type_name(((SOUND_EFFECT_ENTITY *)en->data)->sub_type, name, sizeof(name));
	safe_sprintf(buffer, size, "SOUND\\%s\\%s\\%s", track_group_type_names[track->track_group_type], track_name, name);
}

// FUNCTION: 0x4dbe00
void get_sound_effect_sub_type_name(int sub_type, char *buffer, int size)
{
	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_REVERB:
			safe_sprintf(buffer, size, "REVERB");
			break;
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
			safe_sprintf(buffer, size, "ANIMATED");
			break;
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			safe_sprintf(buffer, size, "STATIC");
			break;
		case SOUND_EFFECT_SUB_TYPE_INVALID:
		default:
#line 791 "\fr3\source\entity\mobile\soundeff\se_load.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Sound Effect Sub Type %d", sub_type);
			break;
	}
}

// FUNCTION: 0x4dbe70
SOUND_BANK get_sound_effect_bank(ENTITY *en)
{
	return sound_effect_banks[((SOUND_EFFECT_ENTITY *)en->data)->sub_type];
}

// FUNCTION: 0x4dbe80
int load_reverb_range(ENTITY *en, TAG_MEMORY_FILE *file_ptr)
{
	float x = get_next_file_float(file_ptr);
	VECTOR position;
	float z;
	float y = get_next_file_float(file_ptr);
	float radius;

	z = get_next_file_float(file_ptr);
	position.x = x;
	position.y = y;
	position.z = z;
	position.w = 0.0f;
	radius = get_next_file_float(file_ptr);
	create_reverb_range(en, &position, radius);
	return 1;
}
