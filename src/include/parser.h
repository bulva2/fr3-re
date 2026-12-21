/* \fr3\source\parser\parser.c: difficulty multipliers, target times and challenge files. Header name is ours. */
#ifndef PARSER_H
#define PARSER_H

#include <db_game.h>
#include <db_track.h>

/* what the challenge script of a car is played on */
typedef struct CHALLENGE_INFO_STRUCT
{
	DATABASE_GAMEPLAY *gameplay_data;
	DATABASE_TRACK *track_data;
} CHALLENGE_INFO;

extern void load_difficulty_multipliers(void);
extern float get_difficulty_multiplier(int game_type, int difficulty, int index);
extern void load_target_lap_times(void);
extern float get_target_lap_time(DATABASE_TRACK *track_data, int car_group, int difficulty);
extern void initialise_challenge_ptr_array(void);
extern void deinitialise_challenge_ptr_array(void);
extern CHALLENGE_INFO *get_challenge_info_array_ptr(int element_id);

#endif
