/* ui_carob.c: sets up the 3D car model a menu shows (\fr3\source\ui\ui_3d.c is its caller): the livery, and which of the model's parts
   are visible. Header name is ours. */
#ifndef UI_CAROB_H
#define UI_CAROB_H

#include <3dobjdb.h>
#include <ent_data.h>
#include <inst3d.h>

extern void set_ui_car_livery(int livery, DATABASE_CAR *car, OBJECT_3D_INSTANCE *instance);
extern void set_ui_car_sub_objects(OBJECT_3D_INSTANCE *instance, object_3d_id_number id);

#endif
