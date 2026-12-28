/* \fr3\source\database\db_comp.c: the competitions. Header name is ours. */
#ifndef DB_COMP_H
#define DB_COMP_H

#include <linklist.h>

#define COMPETITION_NAME_LENGTH 32
#define COMPETITION_FILENAME_LENGTH 16
#define MAX_COMPETITION_CARS 5
#define MAX_COMPETITION_TRACKS 6

typedef struct DATABASE_COMPETITION_STRUCT
{
	int id;
	char name[COMPETITION_NAME_LENGTH];
	char icon_filename[COMPETITION_FILENAME_LENGTH];
	char cup_filename[COMPETITION_FILENAME_LENGTH];
	int text;
	struct DATABASE_CAR_STRUCT *car_type;
	struct DATABASE_CAR_STRUCT *cars[MAX_COMPETITION_CARS];
	int tracks[MAX_COMPETITION_TRACKS];
	int number_of_cars;
	int number_of_tracks;
	int track_laps[MAX_COMPETITION_TRACKS];
	int difficulty_level;
	int track_game_types[MAX_COMPETITION_TRACKS];
	int speech_type;
} DATABASE_COMPETITION_STRUCT;

typedef DATABASE_COMPETITION_STRUCT DATABASE_COMPETITION;

extern LINKED_LIST *get_competition_database(void);
extern DATABASE_COMPETITION *get_current_competition(void);		/* competit.c */

#endif
