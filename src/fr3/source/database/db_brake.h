/* \fr3\source\database\db_brake.c: the brake database's types. Header name is ours. */
#ifndef DB_BRAKE_H
#define DB_BRAKE_H

#include "database.h"

typedef struct DATABASE_BRAKE_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	float brake_speed;
	float brake_radius[3];
	float brake_max_force[3];
	float additional_braking;
} DATABASE_BRAKE_STRUCT;

typedef DATABASE_BRAKE_STRUCT DATABASE_BRAKE;

extern void initialise_brake_database(void);
extern void deinitialise_brake_database(void);
extern void initialise_brake_database(void);
extern void deinitialise_brake_database(void);

#endif
