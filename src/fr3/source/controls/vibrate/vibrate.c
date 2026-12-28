/* \fr3\source\controls\vibrate\vibrate.c: controller vibration. Each rumble type is a list of steps read from vibrate\pc;
   playing vibrations take a slot from a pool of ten, and every frame the strongest step decides each controller's force.
   Names are ours except remove_looping_vibration_from_vibration_list (from its error message). */

#include <string.h>
#include <debug.h>
#include <safemem.h>
#include <gamepool.h>
#include <file_tag.h>
#include <entity.h>
#include <ent_data.h>
#include <gametype.h>
#include <gameflow.h>
#include <frametime.h>
#include <flag582ab0.h>
#include "../../database/surface.h"

#define NUMBER_OF_CONTROLLERS 2
#define NUMBER_OF_VIBRATIONS 10
#define MAX_VIBRATION_STEPS 10

typedef struct VIBRATION_STEP_STRUCT
{
	int motor;
	float start;
	float strength;
	float duration;
} VIBRATION_STEP;

typedef struct VIBRATION_TYPE_STRUCT
{
	int type;
	char data_4[0x40];
	int number_of_steps;
	int active[NUMBER_OF_CONTROLLERS];
	float length;
	VIBRATION_STEP steps[MAX_VIBRATION_STEPS];
} VIBRATION_TYPE;

typedef struct VIBRATION_STRUCT
{
	unsigned char looping;
	int controller;
	float time;
	float length;
	float strength;
	VIBRATION_TYPE *type;
	struct VIBRATION_STRUCT *next;
	struct VIBRATION_STRUCT *prev;
} VIBRATION;

typedef struct
{
	char data_0[0xf8];
	void *terrain_cache;
	unsigned char collision;
	char data_fd[0xb];
	unsigned char surface;
	char data_109[3];
} VIBRATION_WHEEL;

typedef struct
{
	char data_0[0xc];
	ENTITY *en;
	char data_10[0x8c];
	VIBRATION_WHEEL *wheels;
} VIBRATION_CAR_MODEL;

typedef struct
{
	VIBRATION_CAR_MODEL *model;
	char data_4[0xd];
	signed char gear;
	char data_12[0x7a];
	float rpm;
	char data_90[0x54];
	float speed;
} VIBRATION_CAR;

typedef struct
{
	char data_0[0x28];
	float *data_28;
} VIBRATION_GEAR_TABLE;

typedef struct
{
	char data_0[0x30];
	float maximum_rpm;
} VIBRATION_ENGINE;

typedef struct
{
	char data_0[0x1a8];
	VIBRATION_ENGINE *engine;
} VIBRATION_CAR_DATA_208;

extern int get_driver_profile_controller_vibration(int controller);
extern int get_driver_profile_force_feedback_enabled(int controller);
extern int get_driver_profile_controller_type(int controller);
extern int get_gameflow_number_of_players(void);
extern int get_replay_mode(void);
extern unsigned int get_3d_ground_last_elevation_system_texture(void *terrain_cache);
extern float get_car_offset_from_centre_line(ENTITY *car);
extern int get_car_model_moving(VIBRATION_CAR *car);
extern int texture_surface_types[];
extern VIBRATION_GEAR_TABLE *do_not_use_externd_ai_track;
extern ENTITY *get_session_entity(void);
extern void set_joystick_force(int i, float force);

int vibrate_enabled[NUMBER_OF_CONTROLLERS];
VIBRATION *skid_vibrations[NUMBER_OF_CONTROLLERS][4];
VIBRATION *surface_vibrations[NUMBER_OF_CONTROLLERS][2];
float last_force[NUMBER_OF_CONTROLLERS];
VIBRATION *high_rpm_vibrations[NUMBER_OF_CONTROLLERS];
float force[NUMBER_OF_CONTROLLERS];
VIBRATION *vibration_pool;
VIBRATION_TYPE vibration_types[NUM_RUMBLE_TYPES];
VIBRATION *vibration_free_list;
VIBRATION *playing_vibrations;

extern void set_force_feedback_enabled(int i, int enabled);

void set_vibration_enabled(int controller, int enabled);
void reset_vibrations(void);
void load_vibration_types(void);
void update_surface_vibrations(int number_of_controllers);
void update_controller_force(int controller);

// FUNCTION: 0x497970
void initialise_vibration_system(void)
{
	int i;

	for (i = 0; i < NUMBER_OF_CONTROLLERS; i++)
		set_vibration_enabled(i, 1);
	vibration_pool = safe_malloc_aligned_memory(get_game_memory_pool(0x4a), sizeof(VIBRATION) * NUMBER_OF_VIBRATIONS, 0);
	memset(vibration_pool, 0, sizeof(VIBRATION) * NUMBER_OF_VIBRATIONS);
	vibration_free_list = vibration_pool;
	playing_vibrations = 0;
	memset(vibration_types, 0, sizeof(vibration_types));
	load_vibration_types();
	reset_vibrations();
}

// FUNCTION: 0x4979e0
void deinitialise_vibration_system(void)
{
	if (vibration_pool)
	{
		safe_free(get_game_memory_pool(0x4a), vibration_pool);
		vibration_pool = 0;
	}
}

// FUNCTION: 0x497a10
int get_vibration_enabled(int controller)
{
	return vibrate_enabled[controller];
}

// FUNCTION: 0x497a20
void set_vibration_enabled(int controller, int enabled)
{
	vibrate_enabled[controller] = enabled;
}

// FUNCTION: 0x497a30
void reset_vibrations(void)
{
	int i;
	int j;

	memset(force, 0, sizeof(force));
	memset(last_force, 0, sizeof(last_force));
	memset(high_rpm_vibrations, 0, sizeof(high_rpm_vibrations));
	memset(skid_vibrations, 0, sizeof(skid_vibrations));
	memset(surface_vibrations, 0, sizeof(surface_vibrations));
	vibration_free_list = vibration_pool;
	for (i = 0; i < NUMBER_OF_VIBRATIONS; i++)
	{
		if (i < NUMBER_OF_VIBRATIONS - 1)
			vibration_free_list[i].next = &vibration_free_list[i + 1];
		if (i > 1)
			vibration_free_list[i].prev = &vibration_free_list[i - 1];
	}
	playing_vibrations = 0;
	for (i = 0; i < NUM_RUMBLE_TYPES; i++)
		for (j = 0; j < NUMBER_OF_CONTROLLERS; j++)
			vibration_types[i].active[j] = 0;
}

// FUNCTION: 0x497b10
void load_vibration_types(void)
{
	TAG_MEMORY_FILE *file_ptr = load_tag_memory_file(get_game_memory_pool(0x4a), "vibrate\\pc", 0, application_file_tags, 0x16b);
	int type = 0;
	float maximum[3];

	memset(maximum, 0, sizeof(maximum));
	while (1)
	{
		switch (get_next_file_tag(file_ptr, 2))
		{
			case FILE_TAG_BEGIN_VIBRATION:
				type = get_next_file_enum(file_ptr, rumble_type_names, NUM_RUMBLE_TYPES);
				vibration_types[type].type = type;
				break;
			case FILE_TAG_END_VIBRATION:
				break;
			case FILE_TAG_STEP:
				if (vibration_types[type].number_of_steps < MAX_VIBRATION_STEPS)
				{
					int motor;
					float start;
					float end;

					vibration_types[type].steps[vibration_types[type].number_of_steps].motor = get_next_file_int(file_ptr);
					motor = vibration_types[type].steps[vibration_types[type].number_of_steps].motor;
					vibration_types[type].steps[vibration_types[type].number_of_steps].start = get_next_file_float(file_ptr);
					start = vibration_types[type].steps[vibration_types[type].number_of_steps].start;
					if (start >= maximum[motor])
						maximum[motor] = start;
					vibration_types[type].steps[vibration_types[type].number_of_steps].duration = get_next_file_float(file_ptr);
					end = vibration_types[type].steps[vibration_types[type].number_of_steps].duration + start;
					if (end > vibration_types[type].length)
						vibration_types[type].length = end;
					vibration_types[type].steps[vibration_types[type].number_of_steps].strength = get_next_file_float(file_ptr);
					vibration_types[type].number_of_steps++;
				}
				else
				{
					get_next_file_int(file_ptr);
					get_next_file_float(file_ptr);
					get_next_file_float(file_ptr);
					get_next_file_float(file_ptr);
				}
				break;
			case FILE_TAG_END:
				close_tag_memory_file(get_game_memory_pool(0x4a), file_ptr);
				return;
			default:
#line 422 "\fr3\source\controls\vibrate\vibrate.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid file tag while parsing vibration script");
				break;
		}
	}
}

// FUNCTION: 0x497cf0
VIBRATION *get_free_vibration(void)
{
	VIBRATION *vibration = 0;

	if (vibration_free_list)
	{
		vibration = vibration_free_list;
		vibration_free_list = vibration_free_list->next;
		if (vibration_free_list)
			vibration_free_list->prev = 0;
		vibration->next = 0;
		vibration->prev = 0;
	}
	return vibration;
}

// FUNCTION: 0x497d30
void add_vibration_to_list(VIBRATION **list, VIBRATION *vibration)
{
	vibration->prev = 0;
	vibration->next = *list;
	*list = vibration;
	if (vibration->next)
		vibration->next->prev = vibration;
}

// FUNCTION: 0x497d50
void remove_vibration_from_list(VIBRATION **list, VIBRATION *vibration)
{
	if (vibration->prev)
		vibration->prev->next = vibration->next;
	else
		*list = vibration->next;
	if (vibration->next)
		vibration->next->prev = vibration->prev;
}

// FUNCTION: 0x497d90
VIBRATION *start_vibration(int controller, int type, unsigned char looping)
{
	VIBRATION *vibration = 0;

	if (!get_driver_profile_controller_vibration(controller))
		return 0;
	if (get_replay_mode() == 3)
		return 0;
	if (vibration_types[type].active[controller] < 1)
	{
		vibration_types[type].active[controller]++;
		vibration = get_free_vibration();
		if (!vibration)
			return 0;
		vibration->strength = 1.0f;
		vibration->looping = looping;
		vibration->controller = controller;
		vibration->type = &vibration_types[type];
		vibration->time = vibration_types[type].length;
		vibration->length = vibration_types[type].length;
		add_vibration_to_list(&playing_vibrations, vibration);
	}
	return vibration;
}

// FUNCTION: 0x497e30
VIBRATION *remove_looping_vibration_from_vibration_list(VIBRATION *vibration)
{
	if (vibration)
	{
		if (!vibration->looping)
		{
#line 613 "\fr3\source\controls\vibrate\vibrate.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("remove_looping_vibration_from_vibration_list (): You can only remove a looping vibration from the vibration_list");
		}
		vibration->type->active[vibration->controller]--;
		remove_vibration_from_list(&playing_vibrations, vibration);
		add_vibration_to_list(&vibration_free_list, vibration);
	}
	return 0;
}

// FUNCTION: 0x497e90
void set_vibration_strength(VIBRATION *vibration, float strength)
{
	vibration->strength = strength;
}

// FUNCTION: 0x497ea0
VIBRATION *get_surface_vibration(int controller, int wheel)
{
	return surface_vibrations[controller][wheel];
}

// FUNCTION: 0x497eb0
void update_vibrations(void)
{
	ENTITY *session;
	int number_of_controllers;
	VIBRATION *vibration;

	if (get_gameflow_race_state() != 3)
		return;
	session = get_session_entity();
	if (!session)
		return;
	{
		int paused = ((SESSION_ENTITY *)session->data)->ingame_paused_flag;

		if (paused)
			return;
	}
	number_of_controllers = get_gameflow_number_of_players();
	update_surface_vibrations(number_of_controllers);
	memset(force, 0, sizeof(force));
	vibration = playing_vibrations;
	while (vibration)
	{
		VIBRATION_TYPE *type = vibration->type;
		int i;

		for (i = 0; i < type->number_of_steps; i++)
		{
			float time = vibration->length - vibration->time;

			if (time >= type->steps[i].start && type->steps[i].start + type->steps[i].duration > time
				&& type->steps[i].strength > force[vibration->controller])
				force[vibration->controller] = type->steps[i].strength * vibration->strength;
		}
		vibration->time -= frame_time;
		if (vibration->time <= 0.0f)
		{
			if (vibration->looping)
				vibration->time = vibration->length;
			else
			{
				VIBRATION *next = vibration->next;

				vibration->type->active[vibration->controller]--;
				remove_vibration_from_list(&playing_vibrations, vibration);
				add_vibration_to_list(&vibration_free_list, vibration);
				vibration = next;
				continue;
			}
		}
		vibration = vibration->next;
	}
	if (number_of_controllers > 0)
		update_controller_force(0);
	if (number_of_controllers > 1)
		update_controller_force(1);
}

// FUNCTION: 0x497ff0
void update_surface_vibrations(int number_of_controllers)
{
	ENTITY *session = get_session_entity();
	int i;

	if (session)
		for (i = 0; i < number_of_controllers; i++)
		{
			ENTITY *car = ((SESSION_ENTITY *)session->data)->player_cars[i];

			if (((CAR_ENTITY *)car->data)->control_type == 5)
			{
				SURFACE_STRUCT *surface;
				VIBRATION_CAR *state = (VIBRATION_CAR *)((CAR_ENTITY *)car->data)->car_model;
				int wheel;

				for (wheel = 0; wheel < 2; wheel++)
				{
					unsigned int texture = get_3d_ground_last_elevation_system_texture(state->model->wheels[wheel].terrain_cache);

					if (!((texture & 0xff) != 0xff && (texture & 0xf00) != 0xf00 && (texture & 0xf000) != 0xf000
						&& (texture & 0xffff0000) != 0xffff0000) || !state->model->wheels[wheel].collision)
						surface_vibrations[i][wheel] = remove_looping_vibration_from_vibration_list(surface_vibrations[i][wheel]);
					else
					{
						surface = get_database_track_surface_info_data(texture_surface_types[texture >> 16]);
						if (surface)
						{
							if (surface->rumble_type > 0)
							{
								if (!surface_vibrations[i][wheel])
									surface_vibrations[i][wheel] = start_vibration(i, surface->rumble_type, 1);
								else if (surface_vibrations[i][wheel]->type->type != surface->rumble_type)
								{
									surface_vibrations[i][wheel] = remove_looping_vibration_from_vibration_list(surface_vibrations[i][wheel]);
									surface_vibrations[i][wheel] = start_vibration(i, surface->rumble_type, 1);
								}
								if (surface_vibrations[i][wheel])
								{
									float strength = state->speed * 0.04f;

									if (surface->surface_scale_bumps)
									{
										int vertex = ((CAR_ENTITY *)car->data)->current_vertex;
										float offset = get_car_offset_from_centre_line(car);
										float width = do_not_use_externd_ai_track->data_28[vertex];

										offset /= width;
										strength *= offset;
									}
									set_vibration_strength(surface_vibrations[i][wheel], strength < 0 ? 0 : strength > 1.0f ? 1.0f : strength);
								}
							}
							else
								surface_vibrations[i][wheel] = remove_looping_vibration_from_vibration_list(surface_vibrations[i][wheel]);
						}
						else
							surface_vibrations[i][wheel] = remove_looping_vibration_from_vibration_list(surface_vibrations[i][wheel]);
					}
				}
			}
		}
}

// FUNCTION: 0x498260
void update_car_vibrations(VIBRATION_CAR *state)
{
	int controller = ((DRIVER_ENTITY *)fn_get_entity_parent[state->model->en->type][LIST_TYPE_CAR](state->model->en, LIST_TYPE_CAR)->data)->player_index;
	ENTITY *director;
	CAR_ENTITY *raw;
	float rpm;
	float strength;
	int wheel;

	if (controller < 0 || controller >= maximum_local_players)
		return;
	director = fn_get_entity_parent[state->model->en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](state->model->en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	if (director)
	{
		ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

		fn_get_entity_first_child[camera->type][LIST_TYPE_CAMERA_MOUNTING](camera, LIST_TYPE_CAMERA_MOUNTING);
	}
	raw = state->model->en->data;
	rpm = ((VIBRATION_CAR_DATA_208 *)raw->car_data)->engine->maximum_rpm;
	strength = (state->rpm - rpm * 0.99f) / (rpm * 0.01f);
	strength = strength < 0 ? 0 : strength > 1.0f ? 1.0f : strength;
	if (strength > 0)
	{
		if (!high_rpm_vibrations[controller])
			high_rpm_vibrations[controller] = start_vibration(controller, 8, 1);
		if (high_rpm_vibrations[controller])
			set_vibration_strength(high_rpm_vibrations[controller], strength);
	}
	else
		high_rpm_vibrations[controller] = remove_looping_vibration_from_vibration_list(high_rpm_vibrations[controller]);
	for (wheel = 0; wheel < 4; wheel++)
	{
		if (state->gear <= 2)
		{
			switch (state->model->wheels[wheel].surface)
			{
				case 1:
				case 2:
				case 3:
					if (get_car_model_moving(state) && !skid_vibrations[controller][wheel])
						skid_vibrations[controller][wheel] = start_vibration(controller, 9, 1);
					break;
				default:
					skid_vibrations[controller][wheel] = remove_looping_vibration_from_vibration_list(skid_vibrations[controller][wheel]);
					break;
			}
		}
		else
			skid_vibrations[controller][wheel] = remove_looping_vibration_from_vibration_list(skid_vibrations[controller][wheel]);
	}
}

// FUNCTION: 0x4984a0
void update_controller_force(int controller)
{
	if (get_vibration_enabled(controller))
	{
		if (force[controller] != last_force[controller])
		{
			set_joystick_force(controller, force[controller]);
			last_force[controller] = force[controller];
		}
	}
	else
		set_joystick_force(controller, 0);
}

// FUNCTION: 0x4984f0
void set_controller_vibration(int controller, int enabled)
{
	int force_feedback;

	set_vibration_enabled(controller, enabled);
	force_feedback = 0;
	if (enabled)
	{
		ENTITY *session;

		force_feedback = get_driver_profile_force_feedback_enabled(controller);
		if (get_driver_profile_controller_type(controller) == 1)
			force_feedback = 0;
		session = get_session_entity();
		if (session)
		{
			ENTITY *car = ((SESSION_ENTITY *)session->data)->player_cars[controller];

			if (car)
			{
				int control_type = ((CAR_ENTITY *)car->data)->control_type;

				if (control_type != 5)
					force_feedback = 0;
			}
		}
	}
	set_joystick_force(controller, 0);
	set_force_feedback_enabled(controller, force_feedback);
}

