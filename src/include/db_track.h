/* \fr3\source\database\db_track.c: the tracks. Header name is ours. */
#ifndef DB_TRACK_H
#define DB_TRACK_H

#include <gametype.h>

#define ICON_FILENAME_LENGTH 32

#define NUMBER_OF_HIGHSCORES 5

typedef struct
{
	char valid;
	char latest;								/* made in the last race */
	char player_flag;
	int score;									/* lap time in ms */
	int car_name_enum;
	unsigned short name[4];
} HIGHSCORE_ITEM;

typedef struct TRACK_HIGHSCORES_STRUCT
{
	HIGHSCORE_ITEM items[NUMBER_OF_HIGHSCORES];
} TRACK_HIGHSCORES;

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
	struct TRACK_HIGHSCORES_STRUCT *highscores;	/* one per car group */
	int terrain_type;
	int speech_type;
	float difficulty_data[3][NUM_DIFFICULTY_LEVEL_TYPES];
	float target_lap_time[6][4];					/* by car group and difficulty */
} DATABASE_TRACK_STRUCT;

typedef DATABASE_TRACK_STRUCT DATABASE_TRACK;

extern DATABASE_TRACK *get_database_track_data(char *name);

#endif
