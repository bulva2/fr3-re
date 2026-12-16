/* The data of each entity type (ENTITY.data), as far as it is known: the ends of the lists. Sizes are the original ones, from
   entity_type_database. Header and struct names are ours, member names after the list types. */
#ifndef ENT_DATA_H
#define ENT_DATA_H

#include <entity.h>
#include <vector.h>

typedef struct
{
	LIST_LINK update_link;
} MOBILE_ENTITY;

typedef struct
{
	LIST_LINK bonus_link;
	LIST_LINK update_link;
	char data_18[0x14];
	VIEWPOINT viewpoint;
	char data_6c[0x14];
	char *object;
	char data_84[0x4];
} BONUS_ENTITY;

typedef struct
{
	char data_0[0x7c];
	LIST_ROOT camera_mounting_root;
	LIST_LINK director_camera_active_link;
	LIST_LINK director_camera_history_link;
	LIST_LINK director_camera_link;
	char data_a8[0xcc];
} CAMERA_ENTITY;

typedef struct
{
	char data_0[0x88];
	LIST_ROOT ghost_root;
	LIST_LINK director_active_subject_link;
	LIST_LINK director_subject_history_link;
	LIST_LINK session_car_link;
	LIST_LINK car_link;
	char data_c0[0x28c];
} CAR_ENTITY;

typedef struct
{
	LIST_ROOT director_active_subject_root;
	LIST_ROOT director_camera_active_root;
	LIST_ROOT director_camera_history_root;
	LIST_ROOT director_camera_root;
	LIST_ROOT director_subject_history_root;
	LIST_LINK director_link;
	LIST_LINK update_link;
	char data_40[0xd8];
} DIRECTOR_ENTITY;

typedef struct
{
	LIST_ROOT car_root;
	LIST_LINK driver_link;
	LIST_LINK update_link;
	char data_20[0x20];
} DRIVER_ENTITY;

typedef struct
{
	LIST_LINK gameplay_link;
	LIST_LINK update_link;
	char data_18[0x350];
} GAMEPLAY_ENTITY;

typedef struct
{
	char data_0[0x88];
	LIST_LINK director_active_subject_link;
	char data_94[0xc];
	LIST_LINK ghost_link;
	char data_ac[0x8e3c];
} GHOST_ENTITY;

typedef struct
{
	char data_0[0x88];
	LIST_LINK camera_mounting_link;
	LIST_LINK mounting_link;
	char data_a0[0x3c];
} MOUNTING_ENTITY;

typedef struct
{
	char data_0[0x7c];
	LIST_ROOT fragment_root;
	LIST_LINK fragment_link;
	LIST_LINK obstacle_link;
	LIST_LINK obstacle_gameplay_link;
	char data_a8[0x88];
} OBSTACLE_ENTITY;

typedef struct
{
	LIST_ROOT obstacle_root;
	char data_8[0xc];
} SECTOR_ENTITY;

typedef struct
{
	LIST_ROOT director_root;
	LIST_ROOT session_car_root;
	LIST_ROOT session_sound_effect_root;
	LIST_ROOT session_team_root;
	LIST_ROOT track_root;
	LIST_LINK session_link;
	LIST_LINK update_link;
	char data_40[0x17c];
} SESSION_ENTITY;

typedef struct
{
	char data_0[0xc];
	int sub_type;
	char data_10[0x6c];
	LIST_LINK session_sound_effect_link;
	char data_88[0x8];
} SOUND_EFFECT_ENTITY;

typedef struct
{
	LIST_ROOT driver_root;
	LIST_LINK team_link;
	LIST_LINK session_team_link;
	LIST_LINK update_link;
	char data_2c[0x4];
} TEAM_ENTITY;

typedef struct
{
	LIST_ROOT trigs_root;
	LIST_ROOT bonus_root;
	LIST_ROOT mounting_root;
	LIST_ROOT obstacle_gameplay_root;
	LIST_LINK track_link;
	LIST_LINK update_link;
	char data_38[0x8];
} TRACK_ENTITY;

typedef struct
{
	LIST_LINK trigs_link;
	LIST_LINK update_link;
	char data_18[0x30];
} TRIGS_ENTITY;

typedef struct
{
	LIST_ROOT update_root;
	LIST_LINK update_link;
	int sub_type;
} UPDATE_ENTITY;

typedef struct
{
	LIST_ROOT team_root;
	LIST_ROOT update_root;
	LIST_ROOT session_root;
	LIST_ROOT gameplay_root;
	int driver_rating_score[7];
	int difficulty_level_points[4];
} WORLD_ENTITY;

#endif
