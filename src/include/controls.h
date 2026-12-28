/* controls.c: the bindings of keys, buttons and axes to the game's actions. Header name is ours. */
#ifndef _CONTROLS_H
#define _CONTROLS_H

#include <guid.h>
#include <control.h>
#include <entity.h>
#include <ent_data.h>
#include <ent_data.h>

/* A key, button or axis set for an action. */
typedef struct CONTROL_BINDING_STRUCT
{
	CONTROL_TYPE control_type;
	int control_item_index;
	int key;
	float input_data;
	int action;
	struct CONTROL_BINDING_STRUCT *next;
} CONTROL_BINDING;

extern CONTROL_BINDING *find_control_binding(int player, int index, int mapping, int action);
extern void set_user_defined_control(int player, int action, EVENT *ev);
extern void get_controller_action_binding(int *control_item_index, int *button, GUID *guid, char *name);
extern int get_user_defined_mapping_count(int player);
extern int get_user_defined_mapping_index(int player);

extern void add_user_defined_controls_to_save_list(int driver_profile_index);
extern void initialise_application_controls(void);
extern void deinitialise_application_controls(void);
extern void create_application_control_objects(int player, int mapping);
extern void set_boost_start_function(void (*function)(ENTITY *car));
extern void set_boost_stop_function(void (*function)(ENTITY *car));
extern void set_boost_use_function(void (*function)(ENTITY *car));
extern void reset_user_defined_controls(int driver_profile_index);
extern void model_clutch_on(CAR_MODEL *car_model, EVENT *ev);
extern void model_clutch_off(CAR_MODEL *car_model, EVENT *ev);

#endif
