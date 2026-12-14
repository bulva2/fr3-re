/* \fr3\source\entity\gameplay\gameplay.c - the gameplay entity: a message list that the game rules (one set per
   game mode) consume through callbacks. Original range 0x4efef0-0x4f05e7. Names from FR2's gameplay.c stabs.
   FR3 has two callbacks FR2 doesn't (offsets 0x360, 0x364) and numbers its message types differently; the cases
   below are named after the callback they call. */

#include <string.h>
#include <debug.h>
#include <entity.h>

#define MAX_GAMEPLAY_MESSAGES 50
#define GAMEFLOW_STATE_6 6

typedef void (*GAMEPLAY_FUNCTION)(void);
typedef void (*GAMEPLAY_FUNCTION_WITH_SENDER)(ENTITY *sender);
typedef void (*GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET)(ENTITY *sender, ENTITY *target);
typedef void (*GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE)(ENTITY *sender, ENTITY *target, float force);

typedef enum MESSAGE_TYPES
{
	MESSAGE_TYPE_ALL,
	MESSAGE_TYPE_LINK_CHILD,
	MESSAGE_TYPE_LINK_PARENT,
	MESSAGE_TYPE_UNLINK_CHILD,
	MESSAGE_TYPE_UNLINK_PARENT,
	MESSAGE_TYPE_GAMEPLAY_END_RACE,
	MESSAGE_TYPE_GAMEPLAY_PAUSE_RACE,
	MESSAGE_TYPE_GAMEPLAY_PER_LAP,
	MESSAGE_TYPE_GAMEPLAY_PER_CHECKPOINT,
	MESSAGE_TYPE_GAMEPLAY_PER_CAR_COLLISION,
	MESSAGE_TYPE_GAMEPLAY_PER_OBSTACLE_COLLISION,
	MESSAGE_TYPE_GAMEPLAY_DRAFTING,
	MESSAGE_TYPE_GAMEPLAY_PER_FRAME,
	NUM_MESSAGE_TYPES
} message_types;

typedef struct GAMEPLAY_MESSAGE
{
	message_types message;
	ENTITY *sender;
	ENTITY *target;
	float force;
} GAMEPLAY_MESSAGE;

typedef struct GAMEPLAY
{
	char list[0x18];
	int gameplay_message_list_counter;
	GAMEPLAY_MESSAGE gameplay_message_list[MAX_GAMEPLAY_MESSAGES];
	GAMEPLAY_FUNCTION gameplay_end_race_function_ptr;
	GAMEPLAY_FUNCTION gameplay_per_frame_function_ptr;
	GAMEPLAY_FUNCTION gameplay_end_of_messages_function_ptr;
	GAMEPLAY_FUNCTION_WITH_SENDER gameplay_per_lap_function_ptr;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET gameplay_per_checkpoint_function_ptr;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET gameplay_drafting_function_ptr;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET gameplay_per_car_collision_function_ptr;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET gameplay_ai_function_ptr;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE gameplay_per_obstacle_collision_function_ptr;
	void *gameplay_function_ptr_360;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE gameplay_function_ptr_364;
} GAMEPLAY;

#define ERROR1(fmt, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(fmt, a); }

extern void notify_entity(int message, ...);
extern int func_49c660(void);
extern ENTITY *func_4eb3c0(void);
extern void func_49c7e0(void);
extern void func_49f150(void);
extern void func_4e6c20(int game_type);
extern void func_52dac0(void *function);
extern void func_4f3e90(int a);
extern int func_492a30(void);
extern void func_4f69c0(void);
extern void func_4f1a10(void);
extern void func_4f5bb0(float a, float b);
extern void func_4f2310(void);
extern void func_4f27b0(void);
extern void func_4f2db0(void);
extern void func_4f36d0(void);
extern void func_4f44d0(void);
extern void func_4f53f0(void);
extern void func_4f6590(void);

void set_gameplay_entity(ENTITY *en);
ENTITY *get_gameplay_entity(void);
void sort_gameplay_message_list(void);
void reset_gameplay_message_list(void);
void set_all_gameplay_function_ptrs_to_null(void);
void set_gameplay_per_frame_function_ptr(GAMEPLAY_FUNCTION function);
void set_gameplay_per_obstacle_collision_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE function);
void set_gameplay_per_car_collision_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function);
void set_gameplay_ai_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function);
void set_gameplay_function_ptr_364(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE function);
void set_gameplay_drafting_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function);
void set_gameplay_per_lap_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER function);
void set_gameplay_per_checkpoint_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function);
void set_gameplay_end_race_function_ptr(GAMEPLAY_FUNCTION function);
void set_gameplay_function_ptr_360(void *function);
void set_gameplay_end_of_messages_function_ptr(GAMEPLAY_FUNCTION function);

static ENTITY *gameplay_entity = NULL;

// FUNCTION: 0x4efef0
void create_gameplay_entity(void)
{
	set_gameplay_entity(create_entity(ENTITY_TYPE_GAMEPLAY, 2));
}

// FUNCTION: 0x4eff10
void destroy_gameplay_entity(void)
{
	destroy_entity_family_functions[gameplay_entity->type](gameplay_entity);
	set_gameplay_entity(NULL);
}

// FUNCTION: 0x4eff30
void set_gameplay_entity(ENTITY *en)
{
	gameplay_entity = en;
}

// FUNCTION: 0x4eff40
ENTITY *get_gameplay_entity(void)
{
	return gameplay_entity;
}

// FUNCTION: 0x4eff80
void initialise_gameplay_system(int game_type)
{
	set_all_gameplay_function_ptrs_to_null();
	switch (game_type)
	{
		case 1:
			func_4f3e90(0);
			if (func_492a30())
				goto online; /* the block sits after case 7 in the original */
			break;
		case 6:
			func_4f1a10();
			break;
		case 9:
			func_4f5bb0(0.0f, 0.0f);
			break;
		case 5:
			func_4f2310();
			break;
		case 3:
			func_4f27b0();
			break;
		case 4:
			func_4f2db0();
			break;
		case 7:
			func_4f36d0();
			break;
		online:
			func_4f69c0();
			break;
		case 2:
			func_4f3e90(1);
			break;
		case 8:
			func_4f44d0();
			break;
		case 10:
			func_4f53f0();
			break;
		case 11:
			func_4f6590();
			break;
		default:
#line 176 "\fr3\source\entity\gameplay\gameplay.c"
			ERROR1("GAMEFLOW: Unknown game type %d", game_type);
			break;
	}
	func_4e6c20(game_type);
	reset_gameplay_message_list();
}

// FUNCTION: 0x4f0090
void deinitialise_gameplay_system(void)
{
	ENTITY *gameplay_en;

	gameplay_en = get_gameplay_entity();
	set_gameplay_function_ptr_360(NULL);
	set_gameplay_per_lap_function_ptr(NULL);
	set_gameplay_per_checkpoint_function_ptr(NULL);
	set_gameplay_end_race_function_ptr(NULL);
	set_gameplay_per_frame_function_ptr(NULL);
	set_gameplay_end_of_messages_function_ptr(NULL);
	set_gameplay_per_car_collision_function_ptr(NULL);
	set_gameplay_ai_function_ptr(NULL);
	set_gameplay_function_ptr_364(NULL);
}

// FUNCTION: 0x4f00e0
void add_to_gameplay_message_list(message_types message_type, ENTITY *sender, ENTITY *target, float force)
{
	ENTITY *gameplay_en;
	GAMEPLAY *raw;
	int gameplay_message_list_counter;

	gameplay_en = get_gameplay_entity();
	raw = gameplay_en->data;
	gameplay_message_list_counter = raw->gameplay_message_list_counter;
	raw->gameplay_message_list[gameplay_message_list_counter].message = message_type;
	raw->gameplay_message_list[gameplay_message_list_counter].sender = sender;
	raw->gameplay_message_list[gameplay_message_list_counter].target = target;
	/* copied as an int: a plain float store lets Watcom spill message_type instead of target */
	*(int *)&raw->gameplay_message_list[gameplay_message_list_counter].force = *(int *)&force;
	gameplay_message_list_counter = ((GAMEPLAY *)gameplay_en->data)->gameplay_message_list_counter + 1;
	if (gameplay_message_list_counter < 0)
		gameplay_message_list_counter = 0;
	else if (gameplay_message_list_counter > MAX_GAMEPLAY_MESSAGES - 1)
		gameplay_message_list_counter = MAX_GAMEPLAY_MESSAGES - 1;
	((GAMEPLAY *)gameplay_en->data)->gameplay_message_list_counter = gameplay_message_list_counter;
}

// FUNCTION: 0x4f0150
void sort_gameplay_message_list(void)
{
	int source_index;
	int gameplay_message_list_counter;
	GAMEPLAY *raw;
	GAMEPLAY_MESSAGE *messages;
	GAMEPLAY_MESSAGE message;

	raw = get_gameplay_entity()->data;
	gameplay_message_list_counter = raw->gameplay_message_list_counter;
	messages = raw->gameplay_message_list;
	for (source_index = 1; source_index < gameplay_message_list_counter; source_index++)
	{
		int compare_index;
		memcpy(&message, &messages[source_index], sizeof(GAMEPLAY_MESSAGE));
		compare_index = source_index;
		while (compare_index > 0 && messages[compare_index - 1].message < message.message)
		{
			memcpy(&messages[compare_index], &messages[compare_index - 1], sizeof(GAMEPLAY_MESSAGE));
			compare_index--;
		}
		memcpy(&messages[compare_index], &message, sizeof(GAMEPLAY_MESSAGE));
	}
}

// FUNCTION: 0x4f0240
void call_gameplay_end_race_function(void)
{
	GAMEPLAY_FUNCTION function;

	function = ((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_end_race_function_ptr;
	if (function)
		function();
}

// FUNCTION: 0x4f0290
void process_gameplay_message_list(void)
{
	int process_loop;
	GAMEPLAY *raw;
	GAMEPLAY_FUNCTION function;
	GAMEPLAY_FUNCTION_WITH_SENDER function_with_sender;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function_with_sender_and_target;
	GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE function_with_sender_and_target_and_force;

	raw = get_gameplay_entity()->data;
	if (func_49c660() == GAMEFLOW_STATE_6)
	{
		for (process_loop = 0; process_loop < MAX_GAMEPLAY_MESSAGES; process_loop++)
		{
			if (raw->gameplay_message_list[process_loop].message <= 6)
			{
				memset(raw->gameplay_message_list, 0, process_loop * sizeof(int));
				break;
			}
		}
	}
	sort_gameplay_message_list();
	for (process_loop = 0; process_loop < raw->gameplay_message_list_counter; process_loop++)
	{
		switch (raw->gameplay_message_list[process_loop].message)
		{
			case 0:
			case 1:
			case 2:
			case 3:
			case 4:
			case 6:
				break;
			case 7:
				function = raw->gameplay_per_frame_function_ptr;
				if (function)
					function();
				break;
			case 11:
				function_with_sender_and_target_and_force = raw->gameplay_function_ptr_364;
				if (function_with_sender_and_target_and_force)
					function_with_sender_and_target_and_force(raw->gameplay_message_list[process_loop].sender, raw->gameplay_message_list[process_loop].target, raw->gameplay_message_list[process_loop].force);
				break;
			case 12:
				function_with_sender_and_target_and_force = raw->gameplay_per_obstacle_collision_function_ptr;
				if (function_with_sender_and_target_and_force)
					function_with_sender_and_target_and_force(raw->gameplay_message_list[process_loop].sender, raw->gameplay_message_list[process_loop].target, raw->gameplay_message_list[process_loop].force);
				break;
			case 9:
				function_with_sender_and_target = raw->gameplay_per_car_collision_function_ptr;
				if (function_with_sender_and_target)
					function_with_sender_and_target(raw->gameplay_message_list[process_loop].sender, raw->gameplay_message_list[process_loop].target);
				break;
			case 10:
				function_with_sender_and_target = raw->gameplay_ai_function_ptr;
				if (function_with_sender_and_target)
					function_with_sender_and_target(raw->gameplay_message_list[process_loop].sender, raw->gameplay_message_list[process_loop].target);
				break;
			case 8:
				function_with_sender = raw->gameplay_per_lap_function_ptr;
				if (function_with_sender)
					function_with_sender(raw->gameplay_message_list[process_loop].sender);
				break;
			case 13:
				function_with_sender_and_target = raw->gameplay_drafting_function_ptr;
				if (function_with_sender_and_target)
					function_with_sender_and_target(raw->gameplay_message_list[process_loop].sender, raw->gameplay_message_list[process_loop].target);
				break;
			case MESSAGE_TYPE_GAMEPLAY_END_RACE:
				function = raw->gameplay_end_race_function_ptr;
				func_4eb3c0();
				if (function)
				{
					func_49c7e0();
					function();
					func_49f150();
				}
				reset_gameplay_message_list();
				break;
		}
	}
	reset_gameplay_message_list();
	function = raw->gameplay_end_of_messages_function_ptr;
	if (function)
		function();
}

// FUNCTION: 0x4f03e0
void reset_gameplay_message_list(void)
{
	GAMEPLAY *raw;

	raw = get_gameplay_entity()->data;
	raw->gameplay_message_list_counter = 0;
	memset(raw->gameplay_message_list, 0, MAX_GAMEPLAY_MESSAGES * sizeof(int));
}

// FUNCTION: 0x4f0410
void set_gameplay_per_frame_function_ptr(GAMEPLAY_FUNCTION function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_per_frame_function_ptr = function;
}

// FUNCTION: 0x4f0430
void set_gameplay_per_obstacle_collision_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_per_obstacle_collision_function_ptr = function;
}

// FUNCTION: 0x4f0450
void set_gameplay_per_car_collision_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_per_car_collision_function_ptr = function;
}

// FUNCTION: 0x4f0470
void set_gameplay_ai_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_ai_function_ptr = function;
}

// FUNCTION: 0x4f0490
void set_gameplay_function_ptr_364(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_function_ptr_364 = function;
}

// FUNCTION: 0x4f04b0
void set_gameplay_drafting_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_drafting_function_ptr = function;
}

// FUNCTION: 0x4f04d0
void set_gameplay_per_lap_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_per_lap_function_ptr = function;
}

// FUNCTION: 0x4f04f0
void set_gameplay_per_checkpoint_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_per_checkpoint_function_ptr = function;
}

// FUNCTION: 0x4f0510
GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET get_gameplay_per_checkpoint_function_ptr(void)
{
	return ((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_per_checkpoint_function_ptr;
}

// FUNCTION: 0x4f0520
void set_gameplay_end_race_function_ptr(GAMEPLAY_FUNCTION function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_end_race_function_ptr = function;
}

// FUNCTION: 0x4f0540
void set_gameplay_function_ptr_360(void *function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_function_ptr_360 = function;
}

// FUNCTION: 0x4f0560
void set_all_gameplay_function_ptrs_to_null(void)
{
	set_gameplay_per_frame_function_ptr(NULL);
	set_gameplay_per_car_collision_function_ptr(NULL);
	set_gameplay_function_ptr_364(NULL);
	set_gameplay_drafting_function_ptr(NULL);
	set_gameplay_per_lap_function_ptr(NULL);
	set_gameplay_per_checkpoint_function_ptr(NULL);
	set_gameplay_end_race_function_ptr(NULL);
	func_52dac0(NULL);
	set_gameplay_function_ptr_360(NULL);
	set_gameplay_end_of_messages_function_ptr(NULL);
}

// FUNCTION: 0x4f05b0
void set_gameplay_end_of_messages_function_ptr(GAMEPLAY_FUNCTION function)
{
	((GAMEPLAY *)get_gameplay_entity()->data)->gameplay_end_of_messages_function_ptr = function;
}

// FUNCTION: 0x4f05d0
void notify_gameplay_entity_to_end_race(void)
{
	notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
}
