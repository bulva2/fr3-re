/* \fr3\source\database\db_car.c: the car database's types. Header name is ours. */
#ifndef DB_CAR_H
#define DB_CAR_H

#include "database.h"
#include "car_parts.h"

#define CAR_NAME_LENGTH 32
#define CAR_FILENAME_LENGTH 16
#define LIVERY_NAME_LENGTH 16
#define MAX_CAR_LIVERIES 13

typedef struct CAR_LIVERY_STRUCT
{
	char name[LIVERY_NAME_LENGTH];
	int type;
} CAR_LIVERY;

typedef struct DATABASE_CAR_STRUCT
{
	char car_id;
	char approved;
	char number_of_liveries;
	char name[CAR_NAME_LENGTH];
	char token_filename[CAR_FILENAME_LENGTH];
	char challenge_filename[CAR_FILENAME_LENGTH];
	int text_enum;
	int token_text_enum;
	int short_text_enum;
	CAR_LIVERY liveries[MAX_CAR_LIVERIES];
	int car_group_type;
	int time_car_group_type;
	int challenge_theme_type;
	int speech_type;
	float approximate_top_speed;
	float ai_lateral_grip_modifier;
	float camera_collision_sphere_radius;
	float performance[8];
	short model_year;
	DATABASE_BODY *body;
	struct DATABASE_BRAKE_STRUCT *brake;
	DATABASE_SETUP *setup;
	struct DATABASE_CAR_SOUND_STRUCT *sound;
	struct DATABASE_CONTROL_STRUCT *control;
	DATABASE_ENGINE *engine;
	DATABASE_GEARBOX *gearbox;
	int unknown;
	DATABASE_TYRE *front_tyre;
	DATABASE_TYRE *back_tyre;
} DATABASE_CAR_STRUCT;

typedef DATABASE_CAR_STRUCT DATABASE_CAR;

#endif
