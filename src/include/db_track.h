/* \fr3\source\database\db_track.c: the tracks. Header name is ours. */
#ifndef DB_TRACK_H
#define DB_TRACK_H

#define ICON_FILENAME_LENGTH 32
#define NUMBER_OF_DIFFICULTY_LEVELS 4

typedef struct DATABASE_TRACK_STRUCT
{
	char track_id;
	char name[20];
	char icon_filename[ICON_FILENAME_LENGTH];
	int reverse;
	int unlocked;
	int car_headlights_required;
	int default_track_surface;
	int text_enum;
	int track_group_type;
	int in_use;
	int terrain_type;
	int speech_type;
	float difficulty_data[3][NUMBER_OF_DIFFICULTY_LEVELS];
	float unknown[24];
} DATABASE_TRACK_STRUCT;

typedef DATABASE_TRACK_STRUCT DATABASE_TRACK;

extern char *track_group_type_names[];
extern DATABASE_TRACK *get_database_track_data(char *name);

#endif
