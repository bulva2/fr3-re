/* \fr3\source\database\db_ctrl.c: the control database's types. Header name is ours. */
#ifndef DB_CTRL_H
#define DB_CTRL_H

#include "database.h"

#define CONTROL_ARRAY_SIZE 10

typedef struct DATABASE_CONTROL_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	struct DATABASE_CONTROL_STRUCT *inherit_data;
	float steering_angle_scale;
	float steering_speed_scale;
	float dpad_input_array[CONTROL_ARRAY_SIZE];
	float joypad_input_array[CONTROL_ARRAY_SIZE];
	float wheel_input_array[CONTROL_ARRAY_SIZE];
	float wheel_angle_array[CONTROL_ARRAY_SIZE];
	float steering_angle_array[CONTROL_ARRAY_SIZE];
	float steering_angle_max_speed;
	float steering_speed_array[CONTROL_ARRAY_SIZE];
	float steering_speed_max_speed;
	float steering_return_speed;
} DATABASE_CONTROL_STRUCT;

typedef DATABASE_CONTROL_STRUCT DATABASE_CONTROL;

extern void initialise_control_database(void);
extern void deinitialise_control_database(void);
extern DATABASE_CONTROL *get_database_control_data(char *name);
extern float *get_database_control_wheel_input_array(DATABASE_CONTROL *control_data);
extern float *get_database_control_wheel_angle_array(DATABASE_CONTROL *control_data, float *max_speed);
extern float *get_database_control_steering_angle_array(DATABASE_CONTROL *control_data, float *max_speed);
extern float *get_database_control_steering_speed_array(DATABASE_CONTROL *control_data, float *max_speed);
extern float *get_database_control_dpad_input_array(DATABASE_CONTROL *control_data);
extern float *get_database_control_joypad_input_array(DATABASE_CONTROL *control_data);

#endif
