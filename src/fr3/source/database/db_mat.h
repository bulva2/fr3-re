/* \fr3\source\database\db_mat.c: the material database's types. Header name is ours. */
#ifndef DB_MAT_H
#define DB_MAT_H

#include <rgb.h>
#include "database.h"
#include "car_parts.h"

typedef struct DATABASE_MATERIAL_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	char sparkable;
	char moveable;
	float mass_scaling_factor;
	OBJECT_3D_ID_BITS sub_object_id;
	OBJECT_3D_ID_BITS resettable_sub_object_id;
	RGB_COLOUR colour;
} DATABASE_MATERIAL;

extern DATABASE_MATERIAL *get_database_material_data(char *name);
extern DATABASE_MATERIAL *get_database_material_data_from_sub_object_id(OBJECT_3D_ID_BITS sub_object_id);

extern void initialise_material_database(void);
extern void deinitialise_material_database(void);
extern void initialise_material_database_sub_object_ids(int database_id);
extern void initialise_material_database(void);
extern void deinitialise_material_database(void);
extern void initialise_material_database_sub_object_ids(int database_id);

#endif
