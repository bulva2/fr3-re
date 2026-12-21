/* The names of the game's types, as they are written in the database files, and what the menus show for some of them.
   Names from FR2 except the trophy types, game_type_names and rumble_type_names; header name is ours. */
#ifndef GAMETYPE_H
#define GAMETYPE_H

#define NUM_AI_BEHAVIOUR_TYPES 15
#define NUM_MASS_TYPES 8
#define NUM_AEROFOIL_TYPES 14
#define NUM_CAR_CONTROL_TYPES 7
#define NUM_CAR_GROUP_TYPES 6
#define NUM_CAR_LIVERY_TYPES 13
#define NUM_CAR_BODY_POSITIONS 14
#define NUM_CHALLENGE_THEME_TYPES 8
#define NUM_DRIVER_RATING_TYPES 7
#define NUM_RACE_STATE_TYPES 7
#define NUM_TROPHY_TYPES 5
#define NUM_CHALLENGE_TROPHY_TYPES 2
#define NUM_COMPETITION_TROPHY_TYPES 3
#define NUM_DIFFICULTY_LEVEL_TYPES 4
#define NUM_GAME_TYPES 12
#define NUM_CAR_CROSSFADE_TYPES 5
#define NUM_VOLUME_BALANCE_MODE_TYPES 4
#define NUM_TRACK_GROUP_TYPES 7
#define NUM_TRACK_TERRAIN_TYPES 4
#define NUM_RUMBLE_TYPES 11
#define NUM_SPEECH_EVENT_TYPES 226

/* the game types; macros, so they take no symbol handles */
#define GAME_TYPE_INVALID 0
#define GAME_TYPE_RACING 1
#define GAME_TYPE_RACING_BOOST 2
#define GAME_TYPE_ELIMINATION 3
#define GAME_TYPE_OVERTAKE 4
#define GAME_TYPE_DUEL 5
#define GAME_TYPE_DRAFTING 6
#define GAME_TYPE_RACELINE 7
#define GAME_TYPE_RELAY 8
#define GAME_TYPE_DRIVING_SKILLS 9
#define GAME_TYPE_SECONDS_OUT 10
#define GAME_TYPE_TIMEATTACK 11

typedef struct CAR_GROUP_INFO_STRUCT
{
	int car_group_type;
	int car_group_enum;
	int car_group_des_enum;
	int default_track_type;
	int valid_track_types;		/* a bit for each track group type */
} CAR_GROUP_INFO;

typedef struct CHALLENGE_THEME_INFO_STRUCT
{
	int challenge_theme_type;
	int challenge_theme_enum;
	int challenge_theme_des_enum;
	char icon_filename[16];
	char texture_name[16];
} CHALLENGE_THEME_INFO;

typedef struct DRIVER_RATING_INFO_STRUCT
{
	int text_enum;
	int des_text_enum;
	char icon_filename[16];
} DRIVER_RATING_INFO;

extern char *ai_behaviour_type_names[];
extern char *mass_type_names[];
extern char *aerofoil_type_names[];
extern char *car_control_type_names[];
extern char *car_group_type_names[];
extern char *car_livery_type_names[];
extern char *car_body_position_names[];
extern CAR_GROUP_INFO car_group_info[];
extern char *challenge_theme_type_names[];
extern CHALLENGE_THEME_INFO challenge_theme_info[];
extern char *driver_rating_type_names[];
extern DRIVER_RATING_INFO driver_rating_info[];
extern char *race_state_type_names[];
extern char *trophy_type_names[];
extern char *challenge_trophy_type_names[];
extern char *competition_trophy_type_names[];
extern char *difficulty_level_type_names[];
extern char *game_type_names[];
extern char *car_crossfade_type_names[];
extern char *volume_balance_mode_type_names[];
extern char *track_group_type_names[];
extern char *track_terrain_type_names[];
extern int track_group_type_text_enums[];
extern char *rumble_type_names[];
extern char *speech_event_type_names[];

extern int check_car_group_valid_track(int car_type, int track_type);

#endif
