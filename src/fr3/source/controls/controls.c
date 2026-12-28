/* What the player's keys, buttons and axes do in a race and in the menus: the standard and the player's own mappings, and the
   event functions that pass them to the car model. The model_ functions have their names from FR2, the rest is ours. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <gamepool.h>
#include <dinput.h>
#include <control.h>
#include <ctrl_db.h>
#include <entity.h>
#include <ent_data.h>

#define NUM_DRIVER_PROFILES 3
#define NUM_PLAYERS 2
#define NUM_USER_DEFINED_MAPPINGS 10
#define NUM_USER_DEFINED_BINDINGS 20
#define CONTROLS_POOL 0x17
#define CAR_CONTROL_TYPE_PLAYER 5
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define CAR_STATE_PTR(id) ((id) > -1 ? &car_states[id] : NULL)

typedef enum
{
	CONTROLLER_TYPE_KEYBOARD,
	CONTROLLER_TYPE_1,
	CONTROLLER_TYPE_JOYPAD,
	CONTROLLER_TYPE_WHEEL
} CONTROLLER_TYPE;

typedef enum
{
	CONTROL_MAPPING_INVALID,
	CONTROL_MAPPING_KEYBOARD_1,
	CONTROL_MAPPING_KEYBOARD_2,
	CONTROL_MAPPING_RACE,
	CONTROL_MAPPING_CONTROLLER,
	CONTROL_MAPPING_UI,
	CONTROL_MAPPING_CUSTOM,
	NUM_CONTROL_MAPPINGS
} CONTROL_MAPPING;

typedef enum
{
	CONTROL_ACTION_INVALID,
	CONTROL_ACTION_ACCELERATOR,
	CONTROL_ACTION_BRAKE,
	CONTROL_ACTION_CHANGE_VIEW,
	CONTROL_ACTION_GEAR_DOWN,
	CONTROL_ACTION_GEAR_UP,
	CONTROL_ACTION_HANDBRAKE,
	CONTROL_ACTION_LOOK_BEHIND,
	CONTROL_ACTION_STEER_LEFT,
	CONTROL_ACTION_STEER_RIGHT,
	CONTROL_ACTION_BOOST,
	CONTROL_ACTION_UI_BACK,
	CONTROL_ACTION_UI_CHEAT,
	CONTROL_ACTION_UI_DOWN,
	CONTROL_ACTION_EXIT,
	CONTROL_ACTION_UI_LEFT,
	CONTROL_ACTION_PAUSE,
	CONTROL_ACTION_UI_RIGHT,
	CONTROL_ACTION_UI_SELECT,
	CONTROL_ACTION_UI_UP,
	CONTROL_ACTION_UI_POV,
	NUM_CONTROL_ACTIONS
} CONTROL_ACTION;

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

/* A player's own mapping for one controller. */
typedef struct
{
	int controller_type;
	GUID guid;
	CONTROL_BINDING bindings[NUM_USER_DEFINED_BINDINGS];
} USER_DEFINED_CONTROLS;

/* known members only */
typedef struct
{
	signed char index;
} CAR_PHYSICS;

typedef struct
{
	CAR_PHYSICS *physics;
	unsigned char unknown_4_0 : 1;
	unsigned char steer_left : 1;
	unsigned char steer_right : 1;
	unsigned char accelerate : 1;
	unsigned char brake : 1;
	unsigned char hand_brake : 1;
	unsigned char clutch : 1;
	unsigned char gear_up : 1;
	unsigned char gear_down : 1;
	unsigned char unknown_5_1 : 1;
	unsigned char boost_start : 1;
	unsigned char boost : 1;
	char unknown_6[0xc];
	signed char clutch_disabled;
	char unknown_13;
	float digital_accelerator_max;
	float digital_brake_max;
	float combined_accelerator_brake_position;
	float digital_accelerator_position;
	float digital_brake_position;
	char unknown_28[0x18];
	float raw_steering_position;
	float steering_position;
	char unknown_48[0x6c];
	float gear_change_timer;
} CAR_MODEL;

typedef struct
{
	char unknown_0[0x200];
	int controller;
	char unknown_204[0x94];
	struct DATABASE_CONTROL_STRUCT *control;
	char unknown_29c[0x80];
} CAR_STATE;

extern CAR_STATE car_states[];

extern void add_to_save_list(void *data, char *name, int size, int driver_profile_index);
extern int get_current_driver_profile_index(void);
extern int get_driver_profile_controller_mapping_type(int player);
extern int get_driver_profile_controller_type(int player);
extern GUID *get_driver_profile_device_guid(int player);
extern int get_driver_profile_pressure_sensitive_button_enabled(int player);
extern void get_joystick_product(int player, GUID *guid);
extern int find_controller(GUID *guid);
extern void clear_controller_controls(GUID *guid);
extern int set_controller_action_event(GUID *guid, const char *name, INPUT_EVENT_FUNCTION function, EVENT_TYPE event_type, int player);
extern int get_controller_action(GUID *guid, const char *name, int *index, int *button);
extern int get_gameflow_number_of_players(void);
extern void play_application_2d_sound_effect(int sound);
extern int get_car_model_automatic_gearbox_enabled(CAR_MODEL *car_model);
extern int get_car_controller_type(ENTITY *en);
extern float get_model_dpad_steering_input(struct DATABASE_CONTROL_STRUCT *control, float input);
extern float get_model_joypad_steering_input(struct DATABASE_CONTROL_STRUCT *control, float input);
extern void reverse_camera_event(EVENT *ev);
extern void change_camera_event(EVENT *ev);
extern void ui_back(EVENT *ev);
extern void ui_select(EVENT *ev);
extern void ui_up(EVENT *ev);
extern void ui_down(EVENT *ev);
extern void ui_left(EVENT *ev);
extern void ui_right(EVENT *ev);
extern void ui_analogue_up_down_function(EVENT *ev);
extern void ui_analogue_left_right_function(EVENT *ev);
extern void initialise_cheat_system(EVENT *ev);
extern void deinitialise_cheat_system(EVENT *ev);
extern void exit_gameloop(EVENT *ev);
extern void gameflow_pause_race_with_ev(EVENT *ev);

void initialise_application_control_mappings(void);
void add_control_binding(int mapping, int action, CONTROL_TYPE control_type, int control_item_index, int key);
CONTROL_BINDING *get_first_control_binding(int player, int index, int mapping);
CONTROL_BINDING *find_next_control_binding(CONTROL_BINDING *binding);
INPUT_EVENT_FUNCTION *get_control_action_functions(int action);
void create_and_bind_application_control_object(int player, CONTROL_BINDING *binding, INPUT_EVENT_FUNCTION *functions);
void get_controller_action_binding(int *control_item_index, int *button, GUID *guid, char *name);
void copy_mapping_to_user_defined_controls(int player, int index);
int get_user_defined_mapping_index(int player);
void ui_pov_event(EVENT *ev);
void model_accelerate_off_event(EVENT *ev);
void model_accelerate_on_event(EVENT *ev);
void model_boost_off_event(EVENT *ev);
void model_boost_on_event(EVENT *ev);
void model_boost_start_event(EVENT *ev);
void model_brake_off_event(EVENT *ev);
void model_brake_on_event(EVENT *ev);
void model_geardown_off_event(EVENT *ev);
void model_geardown_on_event(EVENT *ev);
void model_gearup_off_event(EVENT *ev);
void model_gearup_on_event(EVENT *ev);
void model_hand_brake_off_event(EVENT *ev);
void model_hand_brake_on_event(EVENT *ev);
void model_joystick_accelerator_brake_event(EVENT *ev);
void model_joystick_steering_event(EVENT *ev);
void model_steer_left_off_event(EVENT *ev);
void model_steer_left_on_event(EVENT *ev);
void model_steer_right_off_event(EVENT *ev);
void model_steer_right_on_event(EVENT *ev);
void model_gearup_on(CAR_MODEL *car_model, EVENT *ev);
void model_gearup_off(CAR_MODEL *car_model, EVENT *ev);
void model_geardown_on(CAR_MODEL *car_model, EVENT *ev);
void model_geardown_off(CAR_MODEL *car_model, EVENT *ev);
void model_clutch_on(CAR_MODEL *car_model, EVENT *ev);
void model_clutch_off(CAR_MODEL *car_model, EVENT *ev);
void apply_accelerator_limits(CAR_MODEL *car_model, float value, float *position);
void apply_brake_limits(CAR_MODEL *car_model, float value, float *position);
void model_accelerate_on(CAR_MODEL *car_model, EVENT *ev);
void model_accelerate_off(CAR_MODEL *car_model, EVENT *ev);
void model_brake_on(CAR_MODEL *car_model, EVENT *ev);
void model_brake_off(CAR_MODEL *car_model, EVENT *ev);
void model_hand_brake_on(CAR_MODEL *car_model, EVENT *ev);
void model_hand_brake_off(CAR_MODEL *car_model, EVENT *ev);
void model_joypad_steering(CAR_MODEL *car_model, EVENT *ev);
void model_wheel_steering(CAR_MODEL *car_model, EVENT *ev);
void model_steer_left_on(CAR_MODEL *car_model, EVENT *ev);
void model_steer_left_off(CAR_MODEL *car_model, EVENT *ev);
void model_steer_right_on(CAR_MODEL *car_model, EVENT *ev);
void model_steer_right_off(CAR_MODEL *car_model, EVENT *ev);

/* dead zones at the start and the end of each pedal's and the steering's way */
float joystick_accelerator_deadzone = 0.1f;
float joystick_accelerator_nullzone = 0.22f;
float joystick_brake_nullzone = 0.22f;
float joystick_brake_deadzone = 0.01f;
float accelerator_deadzone = 0.8f;
float accelerator_nullzone = 0.05f;
float brake_deadzone = 0.8f;
float brake_nullzone = 0.05f;
float dpad_steering_maximum = 1.0f;
float dpad_steering_deadzone = 0.02f;
float joypad_steering_maximum = 1.0f;
float joypad_steering_deadzone = 0.1f;
float wheel_steering_maximum = 1.0f;
float wheel_steering_deadzone = 0.01f;

char *controller_action_names[NUM_CONTROL_ACTIONS] =
{
	"INVALID",
	"ACCELERATOR",
	"BRAKE",
	"CHANGE_VIEW",
	"GEAR_DOWN",
	"GEAR_UP",
	"HANDBRAKE",
	"LOOK_BEHIND",
	"STEER_LEFT",
	"STEER_RIGHT",
	"BOOST",
	"BACK",
	"CHEAT",
	"DOWN",
	"EXIT",
	"LEFT",
	"PAUSE",
	"RIGHT",
	"SELECT",
	"UP",
	"POV"
};

int user_defined_mapping_count[NUM_DRIVER_PROFILES][NUM_PLAYERS];
USER_DEFINED_CONTROLS user_defined_controls_array[NUM_DRIVER_PROFILES][NUM_PLAYERS][NUM_USER_DEFINED_MAPPINGS];
void (*boost_start_function)(ENTITY *car);
void (*boost_stop_function)(ENTITY *car);
void (*boost_use_function)(ENTITY *car);
CONTROL_BINDING *control_lists[NUM_CONTROL_MAPPINGS];
INPUT_EVENT_FUNCTION control_action_functions[NUM_CONTROL_ACTIONS][NUM_EVENT_TYPES];

// FUNCTION: 0x495a30
void add_user_defined_controls_to_save_list(int driver_profile_index)
{
	add_to_save_list(user_defined_mapping_count[driver_profile_index], "user_defined_mapping_count [driver_profile_index]",
		sizeof(user_defined_mapping_count[driver_profile_index]), driver_profile_index);
	add_to_save_list(user_defined_controls_array[driver_profile_index], "user_defined_controls_array [driver_profile_index]",
		sizeof(user_defined_controls_array[driver_profile_index]), driver_profile_index);
}

// FUNCTION: 0x495a70
void initialise_application_controls(void)
{
	boost_start_function = NULL;
	boost_stop_function = NULL;
	boost_use_function = NULL;
	memset(control_action_functions, 0, sizeof(control_action_functions));
	memset(control_lists, 0, sizeof(control_lists));
	memset(user_defined_mapping_count, 0, sizeof(user_defined_mapping_count));
	memset(user_defined_controls_array, 0, sizeof(user_defined_controls_array));
	initialise_application_control_mappings();
}

// FUNCTION: 0x495ad0
void deinitialise_application_controls(void)
{
	int i;

	for (i = 0; i < NUM_CONTROL_MAPPINGS; i++)
	{
		CONTROL_BINDING *binding = control_lists[i];

		while (binding)
		{
			CONTROL_BINDING *current = binding;

			binding = binding->next;
			safe_free(get_game_memory_pool(CONTROLS_POOL), current);
		}
	}
}

// FUNCTION: 0x495b10
void initialise_application_control_mappings(void)
{
	control_action_functions[CONTROL_ACTION_ACCELERATOR][EVENT_TYPE_ALWAYS] = model_joystick_accelerator_brake_event;
	control_action_functions[CONTROL_ACTION_ACCELERATOR][EVENT_TYPE_DOWN] = model_accelerate_on_event;
	control_action_functions[CONTROL_ACTION_ACCELERATOR][EVENT_TYPE_UP] = model_accelerate_off_event;
	control_action_functions[CONTROL_ACTION_BRAKE][EVENT_TYPE_ALWAYS] = model_joystick_accelerator_brake_event;
	control_action_functions[CONTROL_ACTION_BRAKE][EVENT_TYPE_DOWN] = model_brake_on_event;
	control_action_functions[CONTROL_ACTION_BRAKE][EVENT_TYPE_UP] = model_brake_off_event;
	control_action_functions[CONTROL_ACTION_CHANGE_VIEW][EVENT_TYPE_PRESSED] = change_camera_event;
	control_action_functions[CONTROL_ACTION_GEAR_DOWN][EVENT_TYPE_PRESSED] = model_geardown_on_event;
	control_action_functions[CONTROL_ACTION_GEAR_DOWN][EVENT_TYPE_UP] = model_geardown_off_event;
	control_action_functions[CONTROL_ACTION_GEAR_UP][EVENT_TYPE_PRESSED] = model_gearup_on_event;
	control_action_functions[CONTROL_ACTION_GEAR_UP][EVENT_TYPE_UP] = model_gearup_off_event;
	control_action_functions[CONTROL_ACTION_HANDBRAKE][EVENT_TYPE_DOWN] = model_hand_brake_on_event;
	control_action_functions[CONTROL_ACTION_HANDBRAKE][EVENT_TYPE_UP] = model_hand_brake_off_event;
	control_action_functions[CONTROL_ACTION_LOOK_BEHIND][EVENT_TYPE_DOWN] = reverse_camera_event;
	control_action_functions[CONTROL_ACTION_LOOK_BEHIND][EVENT_TYPE_UP] = reverse_camera_event;
	control_action_functions[CONTROL_ACTION_STEER_LEFT][EVENT_TYPE_ALWAYS] = model_joystick_steering_event;
	control_action_functions[CONTROL_ACTION_STEER_LEFT][EVENT_TYPE_DOWN] = model_steer_left_on_event;
	control_action_functions[CONTROL_ACTION_STEER_LEFT][EVENT_TYPE_UP] = model_steer_left_off_event;
	control_action_functions[CONTROL_ACTION_STEER_RIGHT][EVENT_TYPE_ALWAYS] = model_joystick_steering_event;
	control_action_functions[CONTROL_ACTION_STEER_RIGHT][EVENT_TYPE_DOWN] = model_steer_right_on_event;
	control_action_functions[CONTROL_ACTION_STEER_RIGHT][EVENT_TYPE_UP] = model_steer_right_off_event;
	control_action_functions[CONTROL_ACTION_BOOST][EVENT_TYPE_PRESSED] = model_boost_start_event;
	control_action_functions[CONTROL_ACTION_BOOST][EVENT_TYPE_UP] = model_boost_off_event;
	control_action_functions[CONTROL_ACTION_BOOST][EVENT_TYPE_DOWN] = model_boost_on_event;
	control_action_functions[CONTROL_ACTION_UI_BACK][EVENT_TYPE_PRESSED] = ui_back;
	control_action_functions[CONTROL_ACTION_UI_CHEAT][EVENT_TYPE_PRESSED] = initialise_cheat_system;
	control_action_functions[CONTROL_ACTION_UI_CHEAT][EVENT_TYPE_RELEASED] = deinitialise_cheat_system;
	control_action_functions[CONTROL_ACTION_UI_DOWN][EVENT_TYPE_ALWAYS] = ui_analogue_up_down_function;
	control_action_functions[CONTROL_ACTION_UI_DOWN][EVENT_TYPE_PRESSED] = ui_down;
	control_action_functions[CONTROL_ACTION_UI_DOWN][EVENT_TYPE_DOWN] = ui_down;
	control_action_functions[CONTROL_ACTION_EXIT][EVENT_TYPE_PRESSED] = exit_gameloop;
	control_action_functions[CONTROL_ACTION_UI_LEFT][EVENT_TYPE_ALWAYS] = ui_analogue_left_right_function;
	control_action_functions[CONTROL_ACTION_UI_LEFT][EVENT_TYPE_PRESSED] = ui_left;
	control_action_functions[CONTROL_ACTION_UI_LEFT][EVENT_TYPE_DOWN] = ui_left;
	control_action_functions[CONTROL_ACTION_PAUSE][EVENT_TYPE_PRESSED] = gameflow_pause_race_with_ev;
	control_action_functions[CONTROL_ACTION_UI_RIGHT][EVENT_TYPE_ALWAYS] = ui_analogue_left_right_function;
	control_action_functions[CONTROL_ACTION_UI_RIGHT][EVENT_TYPE_PRESSED] = ui_right;
	control_action_functions[CONTROL_ACTION_UI_RIGHT][EVENT_TYPE_DOWN] = ui_right;
	control_action_functions[CONTROL_ACTION_UI_SELECT][EVENT_TYPE_PRESSED] = ui_select;
	control_action_functions[CONTROL_ACTION_UI_UP][EVENT_TYPE_ALWAYS] = ui_analogue_up_down_function;
	control_action_functions[CONTROL_ACTION_UI_UP][EVENT_TYPE_PRESSED] = ui_up;
	control_action_functions[CONTROL_ACTION_UI_UP][EVENT_TYPE_DOWN] = ui_up;
	control_action_functions[CONTROL_ACTION_UI_POV][EVENT_TYPE_PRESSED] = ui_pov_event;
	control_action_functions[CONTROL_ACTION_UI_POV][EVENT_TYPE_DOWN] = ui_pov_event;

	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_ACCELERATOR, CONTROL_TYPE_KEYBOARD, 0, DIK_UP);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_BRAKE, CONTROL_TYPE_KEYBOARD, 0, DIK_DOWN);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_CHANGE_VIEW, CONTROL_TYPE_KEYBOARD, 0, DIK_RETURN);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_GEAR_DOWN, CONTROL_TYPE_KEYBOARD, 0, DIK_COMMA);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_GEAR_UP, CONTROL_TYPE_KEYBOARD, 0, DIK_PERIOD);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_HANDBRAKE, CONTROL_TYPE_KEYBOARD, 0, DIK_SPACE);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_LOOK_BEHIND, CONTROL_TYPE_KEYBOARD, 0, DIK_BACK);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_STEER_LEFT, CONTROL_TYPE_KEYBOARD, 0, DIK_LEFT);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_STEER_RIGHT, CONTROL_TYPE_KEYBOARD, 0, DIK_RIGHT);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_1, CONTROL_ACTION_BOOST, CONTROL_TYPE_KEYBOARD, 0, DIK_RCONTROL);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_ACCELERATOR, CONTROL_TYPE_KEYBOARD, 0, DIK_Q);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_BRAKE, CONTROL_TYPE_KEYBOARD, 0, DIK_A);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_CHANGE_VIEW, CONTROL_TYPE_KEYBOARD, 0, DIK_1);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_GEAR_DOWN, CONTROL_TYPE_KEYBOARD, 0, DIK_C);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_GEAR_UP, CONTROL_TYPE_KEYBOARD, 0, DIK_V);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_HANDBRAKE, CONTROL_TYPE_KEYBOARD, 0, DIK_S);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_LOOK_BEHIND, CONTROL_TYPE_KEYBOARD, 0, DIK_TAB);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_STEER_LEFT, CONTROL_TYPE_KEYBOARD, 0, DIK_Z);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_STEER_RIGHT, CONTROL_TYPE_KEYBOARD, 0, DIK_X);
	add_control_binding(CONTROL_MAPPING_KEYBOARD_2, CONTROL_ACTION_BOOST, CONTROL_TYPE_KEYBOARD, 0, DIK_W);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_ACCELERATOR, CONTROL_TYPE_JOYSTICK, JOYSTICK_Y_AXIS, 0);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_BRAKE, CONTROL_TYPE_JOYSTICK, JOYSTICK_Y_AXIS, 0);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_STEER_LEFT, CONTROL_TYPE_JOYSTICK, JOYSTICK_X_AXIS, 0);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_STEER_RIGHT, CONTROL_TYPE_JOYSTICK, JOYSTICK_X_AXIS, 0);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_HANDBRAKE, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 0);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_LOOK_BEHIND, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 1);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_CHANGE_VIEW, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 2);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_BOOST, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 4);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_GEAR_UP, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 5);
	add_control_binding(CONTROL_MAPPING_CONTROLLER, CONTROL_ACTION_GEAR_DOWN, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 6);
	add_control_binding(CONTROL_MAPPING_RACE, CONTROL_ACTION_PAUSE, CONTROL_TYPE_KEYBOARD, 0, DIK_P);
	add_control_binding(CONTROL_MAPPING_RACE, CONTROL_ACTION_PAUSE, CONTROL_TYPE_KEYBOARD, 0, DIK_ESCAPE);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_BACK, CONTROL_TYPE_KEYBOARD, 0, DIK_ESCAPE);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_SELECT, CONTROL_TYPE_KEYBOARD, 0, DIK_RETURN);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_CHEAT, CONTROL_TYPE_KEYBOARD, 0, DIK_C);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_UP, CONTROL_TYPE_KEYBOARD, 0, DIK_UP);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_DOWN, CONTROL_TYPE_KEYBOARD, 0, DIK_DOWN);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_LEFT, CONTROL_TYPE_KEYBOARD, 0, DIK_LEFT);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_RIGHT, CONTROL_TYPE_KEYBOARD, 0, DIK_RIGHT);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_BACK, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 1);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_SELECT, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 0);
	add_control_binding(CONTROL_MAPPING_UI, CONTROL_ACTION_UI_POV, CONTROL_TYPE_JOYSTICK, JOYSTICK_POV, 0);
}

// FUNCTION: 0x4960a0
void add_control_binding(int mapping, int action, CONTROL_TYPE control_type, int control_item_index, int key)
{
	CONTROL_BINDING *binding = safe_malloc_aligned_memory(get_game_memory_pool(CONTROLS_POOL), sizeof(CONTROL_BINDING), 0);

	memset(binding, 0, sizeof(CONTROL_BINDING));
	binding->action = action;
	binding->control_type = control_type;
	binding->control_item_index = control_item_index;
	binding->key = key;
	binding->next = control_lists[mapping];
	control_lists[mapping] = binding;
}

// FUNCTION: 0x496110
void create_application_control_objects(int player, int mapping)
{
CONTROL_BINDING *binding = NULL;
int button;
GUID guid;
int index;
int event_type;
int use_list = 0;
int use_array = 0;
int control_item_index;
int i;

if (mapping == CONTROL_MAPPING_CUSTOM)
	{
		index = get_user_defined_mapping_index(player);

		if (index == -1)
		{
			if (player == 0)
				binding = control_lists[CONTROL_MAPPING_KEYBOARD_1];
			else if (player == 1)
				binding = control_lists[CONTROL_MAPPING_KEYBOARD_2];

			use_list = 1;
		}
		else
		{
			binding = user_defined_controls_array[get_current_driver_profile_index()][player][index].bindings;
			use_array = 1;
		}
	}
	else if (mapping == CONTROL_MAPPING_CONTROLLER)
	{
		get_joystick_product(player, &guid);

		if (find_controller(&guid))
		{
			binding = control_lists[mapping];
			use_list = 1;
		}
		else
		{
			int action;

			clear_controller_controls(&guid);

			for (action = 1; action < NUM_CONTROL_ACTIONS; action++)
			{
				INPUT_EVENT_FUNCTION *functions = get_control_action_functions(action);
								
				if (functions && !get_controller_action(&guid, controller_action_names[action], &control_item_index, &button))
				{
					
					for (event_type = 0; event_type < NUM_EVENT_TYPES; event_type++)
					{
						if (functions[event_type])
						{
							if (event_type == EVENT_TYPE_ALWAYS && control_item_index < JOYSTICK_POV
								|| event_type != EVENT_TYPE_ALWAYS && control_item_index >= JOYSTICK_POV)
								set_controller_action_event(&guid, controller_action_names[action], functions[event_type],
									event_type, player);
						}
					}
				}
			}
		}
	}
	else
	{
		binding = control_lists[mapping];
		use_list = 1;
	}

	if (use_list)
	{
		while (binding)
		{
			create_and_bind_application_control_object(player, binding, get_control_action_functions(binding->action));
			binding = binding->next;
		}
	}
	else if (use_array)
	{
		for (i = 0; i < NUM_USER_DEFINED_BINDINGS; i++)
		{
			if (binding[i].action)
				create_and_bind_application_control_object(player, &binding[i], get_control_action_functions(binding[i].action));
		}
	}
}

// FUNCTION: 0x4962f0
CONTROL_BINDING *find_control_binding(int player, int index, int mapping, int action)
{
	CONTROL_BINDING *binding;
	int i;

	if (mapping == CONTROL_MAPPING_CUSTOM)
	{
		int profile = get_current_driver_profile_index();
for (i = 0; i < NUM_USER_DEFINED_BINDINGS; i++)
{
binding = &user_defined_controls_array[profile][player][index].bindings[i];
if (binding->action == action)
break;
}
}
else
	{
		binding = control_lists[mapping];

		while (binding && binding->action != action)
			binding = binding->next;
	}

	return binding;
}

// FUNCTION: 0x496370
CONTROL_BINDING *find_next_control_binding(CONTROL_BINDING *binding)
{
	CONTROL_BINDING *next = binding->next;

	while (next && next->action != binding->action)
		next = next->next;

	return next;
}

// FUNCTION: 0x496390
CONTROL_BINDING *get_first_control_binding(int player, int index, int mapping)
{
	if (mapping == CONTROL_MAPPING_CUSTOM)
		return user_defined_controls_array[get_current_driver_profile_index()][player][index].bindings;

	return control_lists[mapping];
}

// FUNCTION: 0x4963e0
INPUT_EVENT_FUNCTION *get_control_action_functions(int action)
{
	return control_action_functions[action];
}

// FUNCTION: 0x496400
void create_and_bind_application_control_object(int player, CONTROL_BINDING *binding, INPUT_EVENT_FUNCTION *functions)
{
	int bound = 0;
	CONTROL_OBJECT *control = create_control_object(-1, binding->control_type, binding->control_item_index, binding->key, player);

	if (binding->control_type == CONTROL_TYPE_JOYSTICK && binding->control_item_index < JOYSTICK_POV)
	{
		if (functions[EVENT_TYPE_ALWAYS])
		{
			set_control_event(control, EVENT_TYPE_ALWAYS, functions[EVENT_TYPE_ALWAYS], player);
			bound++;
		}
	}
	else
	{
		if (functions[EVENT_TYPE_PRESSED])
		{
			set_control_event(control, EVENT_TYPE_PRESSED, functions[EVENT_TYPE_PRESSED], player);
			bound++;
		}

		if (functions[EVENT_TYPE_RELEASED])
		{
			set_control_event(control, EVENT_TYPE_RELEASED, functions[EVENT_TYPE_RELEASED], player);
			bound++;
		}

		if (functions[EVENT_TYPE_DOWN])
		{
			set_control_event(control, EVENT_TYPE_DOWN, functions[EVENT_TYPE_DOWN], player);
			bound++;
		}

		if (functions[EVENT_TYPE_UP])
		{
			set_control_event(control, EVENT_TYPE_UP, functions[EVENT_TYPE_UP], player);
			bound++;
		}
	}

	if (!bound)
	{
#line 1236 "\fr3\source\controls\controls.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("create_and_bind_application_control_object (): a control object has been created but no events have been bound to it");
	}
}

// FUNCTION: 0x496510
void set_boost_start_function(void (*function)(ENTITY *car))
{
	boost_start_function = function;
}

// FUNCTION: 0x496520
void set_boost_stop_function(void (*function)(ENTITY *car))
{
	boost_stop_function = function;
}

// FUNCTION: 0x496530
void set_boost_use_function(void (*function)(ENTITY *car))
{
	boost_use_function = function;
}

// FUNCTION: 0x496540
void copy_mapping_to_user_defined_controls(int player, int index)
{
int driver_profile_index = get_current_driver_profile_index();
int mapping = get_driver_profile_controller_mapping_type(player);
int button;
int count;
GUID guid;
int control_item_index;
int controller_type;
CONTROL_BINDING *binding;
int found;
int action;
int i;

for (i = 0; i < NUM_USER_DEFINED_BINDINGS; i++)
user_defined_controls_array[driver_profile_index][player][index].bindings[i].action = 0;
if (mapping != CONTROL_MAPPING_CUSTOM)
{
get_joystick_product(player, &guid);
found = find_controller(&guid);
controller_type = get_driver_profile_controller_type(player);
if (!found && (controller_type == CONTROLLER_TYPE_JOYPAD || controller_type == CONTROLLER_TYPE_WHEEL))
{
count = 0;
for (action = 0; action < NUM_CONTROL_ACTIONS; action++)
{
control_item_index = -1;
button = -1;
get_controller_action_binding(&control_item_index, &button, &guid, controller_action_names[action]);
if (control_item_index > -1)
{
CONTROL_BINDING *destination = &user_defined_controls_array[driver_profile_index][player][index].bindings[count];
destination->control_type = CONTROL_TYPE_JOYSTICK;
destination->action = action;
destination->control_item_index = control_item_index;
destination->key = button;
destination->input_data = 0.0f;
count++;
}
}
}
else
{
binding = control_lists[mapping];
count = 0;
while (binding)
{
CONTROL_BINDING *destination = &user_defined_controls_array[driver_profile_index][player][index].bindings[count];
destination->action = binding->action;
destination->control_type = binding->control_type;
destination->control_item_index = binding->control_item_index;
destination->key = binding->key;
destination->input_data = 0.0f;
count++;
binding = binding->next;
}
}
}
}

// FUNCTION: 0x4966f0
void set_user_defined_control(int player, int action, EVENT *ev)
{
	int driver_profile_index = get_current_driver_profile_index();
	int index = get_user_defined_mapping_index(player);
int controller_type;
GUID *guid;
int i;
CONTROL_BINDING *binding;

if (index == -1)
	{
		index = user_defined_mapping_count[driver_profile_index][player];
		user_defined_mapping_count[driver_profile_index][player]++;

		if (user_defined_mapping_count[driver_profile_index][player] >= NUM_USER_DEFINED_MAPPINGS)
			user_defined_mapping_count[driver_profile_index][player] = 0;
	}

	if (get_driver_profile_controller_mapping_type(player) != CONTROL_MAPPING_CUSTOM)
		copy_mapping_to_user_defined_controls(player, index);

	if (ev->event_type == EVENT_TYPE_ALWAYS && !get_control_action_functions(action)[EVENT_TYPE_ALWAYS])
	{
		play_application_2d_sound_effect(9);
		return;
	}

	for (i = 0; i < NUM_USER_DEFINED_BINDINGS; i++)
	{
		binding = &user_defined_controls_array[driver_profile_index][player][index].bindings[i];

		if (binding->action == action || binding->action == 0)
			break;
	}

	binding->action = action;
	binding->control_type = ev->control_type;
	binding->control_item_index = ev->control_item_index;
	binding->key = ev->key;
	binding->input_data = ev->input_data;
	binding->next = NULL;
	controller_type = get_driver_profile_controller_type(player);
guid = get_driver_profile_device_guid(player);
user_defined_controls_array[driver_profile_index][player][index].controller_type = controller_type;
memcpy(&user_defined_controls_array[driver_profile_index][player][index].guid, guid, sizeof(GUID));
}

// FUNCTION: 0x496880
void reset_user_defined_controls(int driver_profile_index)
{
	memset(user_defined_mapping_count[driver_profile_index], 0, sizeof(user_defined_mapping_count[driver_profile_index]));
	memset(user_defined_controls_array[driver_profile_index], 0, sizeof(user_defined_controls_array[driver_profile_index]));
}

// FUNCTION: 0x4968c0
void get_controller_action_binding(int *control_item_index, int *button, GUID *guid, char *name)
{
	int index;
	int key;

	if (!get_controller_action(guid, name, &index, &key))
	{
		*control_item_index = index;
		*button = key;
	}
	else
	{
		*control_item_index = -1;
		*button = -1;
	}
}

// FUNCTION: 0x496910
int get_user_defined_mapping_count(int player)
{
	return user_defined_mapping_count[get_current_driver_profile_index()][player];
}

// FUNCTION: 0x496930
int get_user_defined_mapping_index(int player)
{
	int driver_profile_index = get_current_driver_profile_index();
	int controller_type = get_driver_profile_controller_type(player);
	GUID *guid = get_driver_profile_device_guid(player);
	int i;
int found = 0;

for (i = 0; i < NUM_USER_DEFINED_MAPPINGS; i++)
{
if (user_defined_controls_array[driver_profile_index][player][i].controller_type == controller_type)
{
if (controller_type == CONTROLLER_TYPE_1)
{
found = 1;
break;
}
if (!memcmp(&user_defined_controls_array[driver_profile_index][player][i].guid, guid, sizeof(GUID)))
{
found = 1;
break;
}
}
}

return found ? i : -1;
}

// FUNCTION: 0x4969f0
void model_events(void)
{
	int number_of_players = get_gameflow_number_of_players();

	if (number_of_players > 0)
		create_application_control_objects(0, get_driver_profile_controller_mapping_type(0));

	if (number_of_players > 1)
		create_application_control_objects(1, get_driver_profile_controller_mapping_type(1));

	create_application_control_objects(0, CONTROL_MAPPING_RACE);
}

// FUNCTION: 0x496a50
void ui_pov_event(EVENT *ev)
{
	if (ev->input_data == 9000.0f)
		ui_right(ev);
	else if (ev->input_data == 27000.0f)
		ui_left(ev);
	else if (ev->input_data == 0.0f)
		ui_up(ev);
	else if (ev->input_data == 18000.0f)
		ui_down(ev);
}

// FUNCTION: 0x496aa0
void model_geardown_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_geardown_on(car_model, ev);
		}
	}
}

// FUNCTION: 0x496ae0
void model_geardown_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_geardown_off(car_model, ev);
		}
	}
}

// FUNCTION: 0x496b20
void model_gearup_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_gearup_on(car_model, ev);
		}
	}
}

// FUNCTION: 0x496b60
void model_gearup_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_gearup_off(car_model, ev);
		}
	}
}

// FUNCTION: 0x496ba0
void model_gearup_on(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model && !get_car_model_automatic_gearbox_enabled(car_model))
	{
		car_model->gear_up = 1;
		model_clutch_on(car_model, NULL);
		car_model->gear_change_timer = 0.0f;
	}
}

// FUNCTION: 0x496bd0
void model_gearup_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model && !get_car_model_automatic_gearbox_enabled(car_model))
	{
		if (car_model->gear_up && !car_model->clutch_disabled)
		{
			car_model->gear_up = 0;
			model_clutch_off(car_model, NULL);
		}
	}
}

// FUNCTION: 0x496c10
void model_geardown_on(CAR_MODEL *car_model, EVENT *ev)
{
	if (!get_car_model_automatic_gearbox_enabled(car_model))
	{
		car_model->gear_down = 1;
		model_clutch_on(car_model, NULL);
		car_model->gear_change_timer = 0.0f;
	}
}

// FUNCTION: 0x496c40
void model_geardown_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (!get_car_model_automatic_gearbox_enabled(car_model))
	{
		if (car_model->gear_down && !car_model->clutch_disabled)
		{
			car_model->gear_down = 0;
			model_clutch_off(car_model, NULL);
		}
	}
}

// FUNCTION: 0x496c70
void model_clutch_on(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model && !car_model->clutch_disabled)
		car_model->clutch = 1;
}

// FUNCTION: 0x496c80
void model_clutch_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model && !car_model->clutch_disabled)
		car_model->clutch = 0;
}

// FUNCTION: 0x496c90
void model_joystick_accelerator_brake_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;
float value = ev->input_data;
value *= 2.0f;
value -= 1.0f;

			if (value > 0.0f)
				apply_accelerator_limits(car_model, value, &car_model->combined_accelerator_brake_position);
			else if (value < 0.0f)
			{
				value *= -1.0f;
				apply_brake_limits(car_model, value, &car_model->combined_accelerator_brake_position);
				car_model->combined_accelerator_brake_position *= -1.0f;
			}
		}
	}
}

// FUNCTION: 0x496d30
void model_accelerate_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (!get_driver_profile_pressure_sensitive_button_enabled(ev->player_index))
				ev->input_data = 1.0f;

			if (car_model)
				model_accelerate_on(car_model, ev);
		}
	}
}

// FUNCTION: 0x496d80
void model_accelerate_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_accelerate_off(car_model, ev);
		}
	}
}

// FUNCTION: 0x496dc0
void model_brake_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (!get_driver_profile_pressure_sensitive_button_enabled(ev->player_index))
				ev->input_data = 1.0f;

			if (car_model)
				model_brake_on(car_model, ev);
		}
	}
}

// FUNCTION: 0x496e10
void model_brake_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_brake_off(car_model, ev);
		}
	}
}

// FUNCTION: 0x496e50
void model_hand_brake_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_hand_brake_on(car_model, ev);
		}
	}
}

// FUNCTION: 0x496e90
void model_hand_brake_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
				model_hand_brake_off(car_model, ev);
		}
	}
}

// FUNCTION: 0x496ed0
void apply_accelerator_limits(CAR_MODEL *car_model, float value, float *position)
{
	*position = (value - joystick_accelerator_nullzone) / (1.0f - joystick_accelerator_deadzone - joystick_accelerator_nullzone);
	*position = CLAMP(*position, 0.0f, 1.0f);
}

// FUNCTION: 0x496f50
void apply_brake_limits(CAR_MODEL *car_model, float value, float *position)
{
	*position = (value - joystick_brake_nullzone) / (1.0f - joystick_brake_deadzone - joystick_brake_nullzone);
	*position = CLAMP(*position, 0.0f, 1.0f);
}

// FUNCTION: 0x496fd0
void model_accelerate_on(CAR_MODEL *car_model, EVENT *ev)
{
	car_model->accelerate = 1;
	car_model->digital_accelerator_max = (ev->input_data - accelerator_nullzone) / (1.0f - accelerator_deadzone - accelerator_nullzone);
	car_model->digital_accelerator_max = CLAMP(car_model->digital_accelerator_max, 0.0f, 1.0f);
}

// FUNCTION: 0x497050
void model_accelerate_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model->accelerate)
	{
		car_model->accelerate = 0;
		car_model->digital_accelerator_position = 0.0f;
	}
}

// FUNCTION: 0x497070
void model_brake_on(CAR_MODEL *car_model, EVENT *ev)
{
	car_model->brake = 1;
	car_model->digital_brake_max = (ev->input_data - brake_nullzone) / (1.0f - brake_deadzone - brake_nullzone);
	car_model->digital_brake_max = CLAMP(car_model->digital_brake_max, 0.0f, 1.0f);
}

// FUNCTION: 0x4970f0
void model_brake_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model->brake)
	{
		car_model->brake = 0;
		car_model->digital_brake_position = 0.0f;
	}
}

// FUNCTION: 0x497110
void model_hand_brake_on(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model)
	{
		car_model->hand_brake = 1;
		model_clutch_on(car_model, NULL);
	}
}

// FUNCTION: 0x497120
void model_hand_brake_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model->hand_brake && !car_model->clutch_disabled)
	{
		car_model->hand_brake = 0;
		model_clutch_off(car_model, NULL);
	}
}

// FUNCTION: 0x497150
void model_boost_start_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			car_model->boost_start = 1;
		}
	}
}

// FUNCTION: 0x497190
void model_boost_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			car_model->boost_start = 0;
			car_model->boost = 0;
		}
	}
}

// FUNCTION: 0x4971d0
void model_boost_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			car_model->boost_start = 0;
			car_model->boost = 1;
		}
	}
}

// FUNCTION: 0x497220
void call_boost_start_function(ENTITY *car)
{
	if (boost_start_function)
		boost_start_function(car);
}

// FUNCTION: 0x497240
void call_boost_stop_function(ENTITY *car)
{
	if (boost_stop_function)
		boost_stop_function(car);
}

// FUNCTION: 0x497260
void call_boost_use_function(ENTITY *car)
{
	if (boost_use_function)
		boost_use_function(car);
}

// FUNCTION: 0x497280
void model_joystick_steering_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
			{
				int controller_type = get_car_controller_type(car_en);

				switch (controller_type)
				{
					case CONTROLLER_TYPE_JOYPAD:
						model_joypad_steering(car_model, ev);
						break;

					case CONTROLLER_TYPE_WHEEL:
						model_wheel_steering(car_model, ev);
						break;

					default:
#line 3233
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Calling model_joystick_steering with an unsupported controller_type %d", controller_type);
						break;
				}
			}
		}
	}
}

// FUNCTION: 0x497310
void model_steer_left_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
			{
				if (!get_driver_profile_pressure_sensitive_button_enabled(ev->player_index))
					ev->input_data = 1.0f;

				car_model->raw_steering_position = ev->input_data;
				model_steer_left_on(car_model, ev);
			}
		}
	}
}

// FUNCTION: 0x497370
void model_steer_left_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
			{
				car_model->raw_steering_position = ev->input_data;
				model_steer_left_off(car_model, ev);
			}
		}
	}
}

// FUNCTION: 0x4973b0
void model_steer_right_on_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
			{
				if (!get_driver_profile_pressure_sensitive_button_enabled(ev->player_index))
					ev->input_data = 1.0f;

				car_model->raw_steering_position = ev->input_data;
				model_steer_right_on(car_model, ev);
			}
		}
	}
}

// FUNCTION: 0x497410
void model_steer_right_off_event(EVENT *ev)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = ((SESSION_ENTITY *)session->data)->player_cars[ev->player_index];

	if (car_en)
	{
		CAR_ENTITY *raw = car_en->data;

		if (raw->control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;

			if (car_model)
			{
				car_model->raw_steering_position = ev->input_data;
				model_steer_right_off(car_model, ev);
			}
		}
	}
}

// FUNCTION: 0x497450
void model_joypad_steering(CAR_MODEL *car_model, EVENT *ev)
{
int controller_type;
float desired_steering;
float deadzone;
float steering_position;
CAR_STATE *physics_data;
float steering;
float maximum;

physics_data = CAR_STATE_PTR(car_model->physics->index);
controller_type = get_driver_profile_controller_type(physics_data->controller);
deadzone = joypad_steering_deadzone;
steering_position = ev->input_data;
steering_position = steering_position * 2.0f - 1.0f;
car_model->raw_steering_position = steering_position;
maximum = joypad_steering_maximum;
if (steering_position > deadzone)
desired_steering = (steering_position - deadzone) / (maximum - deadzone);
else if (steering_position < -deadzone)
desired_steering = (steering_position + deadzone) / (maximum - deadzone);
else
desired_steering = 0.0f;
desired_steering = CLAMP(desired_steering, -1.0f, 1.0f);
steering = get_model_joypad_steering_input(physics_data->control, desired_steering);
steering_position = CLAMP(steering, -1.0f, 1.0f);
car_model->steering_position = steering_position;
}

// FUNCTION: 0x4975a0
void model_wheel_steering(CAR_MODEL *car_model, EVENT *ev)
{
int controller_type;
float steering_position;
float maximum;
float upper1;
float steering;
float deadzone;
float desired_steering;
CAR_STATE *physics_data;

physics_data = CAR_STATE_PTR(car_model->physics->index);
controller_type = get_driver_profile_controller_type(physics_data->controller);
deadzone = wheel_steering_deadzone;
steering_position = ev->input_data;
steering_position = steering_position * 2.0f - 1.0f;
car_model->raw_steering_position = steering_position;
maximum = wheel_steering_maximum;
if (steering_position > deadzone)
desired_steering = (steering_position - deadzone) / (maximum - deadzone);
else if (steering_position < -deadzone)
desired_steering = (steering_position + deadzone) / (maximum - deadzone);
else
desired_steering = 0.0f;
if (desired_steering < -1.0f)
desired_steering = -1.0f;
else
{
if (desired_steering > 1.0f)
upper1 = 1.0f;
else
upper1 = desired_steering;
desired_steering = upper1;
}
steering = CLAMP(desired_steering, -1.0f, 1.0f);
car_model->steering_position = steering;
}

// FUNCTION: 0x4976d0
void model_steer_left_on(CAR_MODEL *car_model, EVENT *ev)
{
	CAR_STATE *physics_data;

	car_model->steer_left = 1;
	car_model->steering_position = -((ev->input_data - dpad_steering_deadzone) / (dpad_steering_maximum - dpad_steering_deadzone));
	car_model->steering_position = CLAMP(car_model->steering_position, -1.0f, 0.0f);
	physics_data = CAR_STATE_PTR(car_model->physics->index);
	car_model->steering_position = get_model_dpad_steering_input(physics_data->control, car_model->steering_position);
	car_model->steering_position = CLAMP(car_model->steering_position, -1.0f, 0.0f);
}

// FUNCTION: 0x4977b0
void model_steer_left_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model->steer_left)
	{
		car_model->steer_left = 0;
		car_model->steering_position = 0.0f;
	}
}

// FUNCTION: 0x4977d0
void model_steer_right_on(CAR_MODEL *car_model, EVENT *ev)
{
	CAR_STATE *physics_data;

	car_model->steer_right = 1;
	car_model->steering_position = (ev->input_data - dpad_steering_deadzone) / (dpad_steering_maximum - dpad_steering_deadzone);
	car_model->steering_position = CLAMP(car_model->steering_position, 0.0f, 1.0f);
	physics_data = CAR_STATE_PTR(car_model->physics->index);
	car_model->steering_position = get_model_dpad_steering_input(physics_data->control, car_model->steering_position);
	car_model->steering_position = CLAMP(car_model->steering_position, 0.0f, 1.0f);
}

// FUNCTION: 0x4978b0
void model_steer_right_off(CAR_MODEL *car_model, EVENT *ev)
{
	if (car_model->steer_right)
	{
		car_model->steer_right = 0;
		car_model->steering_position = 0.0f;
	}
}

// FUNCTION: 0x4978d0
float get_joystick_accelerator_nullzone(void)
{
	return joystick_accelerator_nullzone;
}

// FUNCTION: 0x4978e0
float get_joystick_brake_nullzone(void)
{
	return joystick_brake_nullzone;
}

// FUNCTION: 0x4978f0
float get_joystick_accelerator_deadzone(void)
{
	return joystick_accelerator_deadzone;
}

// FUNCTION: 0x497900
float get_joystick_brake_deadzone(void)
{
	return joystick_brake_deadzone;
}

// FUNCTION: 0x497910
float get_accelerator_nullzone(void)
{
	return accelerator_nullzone;
}

// FUNCTION: 0x497920
float get_brake_nullzone(void)
{
	return brake_nullzone;
}

// FUNCTION: 0x497930
float get_accelerator_deadzone(void)
{
	return accelerator_deadzone;
}

// FUNCTION: 0x497940
float get_brake_deadzone(void)
{
	return brake_deadzone;
}

// FUNCTION: 0x497950
float get_dpad_steering_maximum(void)
{
	return dpad_steering_maximum;
}

// FUNCTION: 0x497960
float get_dpad_steering_deadzone(void)
{
	return dpad_steering_deadzone;
}
