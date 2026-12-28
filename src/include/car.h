/* \fr3\source\entity\mobile\vehicle\car\car.c: moving the parts of a car's model (wheels, hubs, spoiler, lights, exhausts), and the
   small things a car does besides driving. Header name is ours. */
#ifndef CAR_H
#define CAR_H

#include <3dobjdb.h>
#include <carlight.h>
#include <ent_data.h>
#include <entity.h>
#include <inst3d.h>
#include <race.h>
#include <stddef.h>

extern void animate_car_object(ENTITY *car_en, float time);
extern void reset_car_effects(ENTITY *car_en);
extern void compare_and_set_current_ghost_record_with_best_ghost_record(ENTITY *car_en);
extern int get_valid_car_livery_type_for_car(RACE_PARTICIPANT *participant_list, int number_of_players, DATABASE_CAR *car_data, int mode);
extern void sort_session_cars(void);
extern void update_car_engine_effects(ENTITY *car_en);
extern void use_car_boost(ENTITY *car_en);	/* use_car_boost */
extern void update_car_boost(ENTITY *car_en);
extern int get_car_player_names_visible(void);
extern wchar_t *get_car_player_name(ENTITY *car_en);
extern int get_car_needs_target_icon(ENTITY *camera_en, ENTITY *en);
extern int get_car_needs_player_icon(ENTITY *camera_en, ENTITY *en);
extern OBJECT_3D_SUB_INSTANCE **init_sub_object(object_3d_id_number database_id, OBJECT_3D_INSTANCE *inst3d, char *sub_object_name,
	unsigned char *sub_inst3d_depth, int visible);
extern void init_wheel_and_hub_sub_objects(object_3d_id_number database_id, int loop, OBJECT_3D_INSTANCE *inst3d, WHEEL_OBJECT_LISTS *cached_data);
extern CAR_LIGHT *init_light_flare_list(OBJECT_3D_INSTANCE *inst3d, char *light_name);
extern void set_sub_object_visibility(object_3d_id_number database_id, OBJECT_3D_INSTANCE *inst3d, char *sub_object_name, int visible);
extern void update_session_car_translucencies(void);
extern void fade_network_cars(void);

#endif
