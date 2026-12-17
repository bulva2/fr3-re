/* \fr3\source\game\ga_cheat.c: the cheat codes, sequences of arrow keys entered while the cheat button is held. FR3 has one
   code, which unlocks everything (FR2 had one each for cars, game modes and tracks). Names from FR2;
   cheat_unlock_everything is ours. */

#include <control.h>
#include <debug.h>
#include <dinput.h>
#include <ev_push.h>
#include <ga_cheat.h>
#include <unlock.h>
#include <snd_init.h>
#include <as_spch.h>

#define CHEAT_CODE_LENGTH 10
#define MAX_DRIVER_PROFILES 3
#define UI_MODULE_STATE_DONE 2
#define UI_MODULE_GAME_FLOW 19

typedef enum CHEAT_CODE_TYPES
{
	CHEAT_CODE_INVALID,
	CHEAT_CODE_UNLOCK_EVERYTHING,
	NUM_CHEAT_CODE_TYPES
} cheat_code_types;

typedef struct CHEAT_DATA_STRUCT
{
	int code[CHEAT_CODE_LENGTH];
	void (*function)(void);
} cheat_data_struct;

extern int get_gameflow_current_ui_module_type(void);
extern void func_49ca30(int x);
extern int get_current_driver_profile_index(void);
extern int get_game_flow_ui_module_state(void);
extern void debug_printf(const char *format, ...);

void game_cheat_events(void);
void game_cheat_function(EVENT *ev);
void cheat_unlock_everything(void);
void game_cheat_blank_function(EVENT *ev);

cheat_data_struct cheat_code[NUM_CHEAT_CODE_TYPES] =
{
	{
		{ DIK_UP, DIK_UP, DIK_UP, DIK_UP, DIK_UP, DIK_UP, DIK_UP, DIK_UP, DIK_UP, DIK_UP },
		0 // This one seems to be a dead stub, perhaps they just had it as an example
	},
	{
		{ DIK_UP, DIK_DOWN, DIK_LEFT, DIK_RIGHT, DIK_LEFT, DIK_DOWN, DIK_UP, DIK_RIGHT, DIK_DOWN, DIK_UP },
		cheat_unlock_everything // ↑ ↓ ← → ← ↓ ↑ → ↓ ↑ (Here is the Unlock Everything cheat code)
	}
};

static int cheat_system_active = 0;
static int current_cheat_sequence_position = 0;
static cheat_code_types current_cheat_code = CHEAT_CODE_UNLOCK_EVERYTHING;

// FUNCTION: 0x49ff40
void initialise_cheat_system(EVENT *ev)
{
	if (get_game_flow_ui_module_state() == UI_MODULE_STATE_DONE
		|| get_gameflow_current_ui_module_type() != UI_MODULE_GAME_FLOW)
		return;
	cheat_system_active = 1;
	current_cheat_code = CHEAT_CODE_INVALID;
	current_cheat_sequence_position = 0;
	push_events(game_cheat_events, "Cheat Events");
#line 139 "\fr3\source\game\ga_cheat.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("Starting cheats");
}

// FUNCTION: 0x49ffb0
void deinitialise_cheat_system(EVENT *ev)
{
	if (!cheat_system_active)
		return;
	cheat_system_active = 0;
	current_cheat_code = CHEAT_CODE_INVALID;
	current_cheat_sequence_position = 0;
	pop_events(game_cheat_events);
#line 167 "\fr3\source\game\ga_cheat.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("Stopping cheats");
}

// FUNCTION: 0x4a0000
int get_cheat_system_active(void)
{
	return cheat_system_active;
}

// FUNCTION: 0x4a0010
void game_cheat_events(void)
{
	CONTROL_OBJECT *ctrl_obj;

	ctrl_obj = create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_UP, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_PRESSED, game_cheat_function, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_DOWN, game_cheat_blank_function, 0);
	ctrl_obj = create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_DOWN, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_PRESSED, game_cheat_function, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_DOWN, game_cheat_blank_function, 0);
	ctrl_obj = create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_LEFT, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_PRESSED, game_cheat_function, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_DOWN, game_cheat_blank_function, 0);
	ctrl_obj = create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_RIGHT, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_PRESSED, game_cheat_function, 0);
	set_control_event(ctrl_obj, EVENT_TYPE_DOWN, game_cheat_blank_function, 0);
	ctrl_obj = create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_C, 0); // C key (Has to be held down for the cheat to run.)
	set_control_event(ctrl_obj, EVENT_TYPE_RELEASED, deinitialise_cheat_system, 0);
}

// FUNCTION: 0x4a0130
void game_cheat_function(EVENT *ev)
{
	int key = ev->key;

	if (current_cheat_code == CHEAT_CODE_INVALID)
	{
		int loop;

		for (loop = CHEAT_CODE_INVALID + 1; loop < NUM_CHEAT_CODE_TYPES; loop++)
		{
			if (key == cheat_code[loop].code[0])
			{
				current_cheat_code = loop;
				current_cheat_sequence_position = 1;
#line 238 "\fr3\source\game\ga_cheat.c"
				set_error_location(__FILE__, __LINE__, 0);
				debug_printf("Starting cheat code %d", loop);
				break;
			}
		}
	}
	else if (key == cheat_code[current_cheat_code].code[current_cheat_sequence_position])
	{
		current_cheat_sequence_position++;
		if (current_cheat_sequence_position >= CHEAT_CODE_LENGTH)
		{
			cheat_code[current_cheat_code].function();
			current_cheat_code = CHEAT_CODE_INVALID;
			current_cheat_sequence_position = 0;
#line 258 "\fr3\source\game\ga_cheat.c"
			set_error_location(__FILE__, __LINE__, 0);
			debug_printf("Completed cheat code %d", current_cheat_code);
		}
		else
		{
#line 262 "\fr3\source\game\ga_cheat.c"
			set_error_location(__FILE__, __LINE__, 0);
			debug_printf("Continuing cheat code %d. position %d", current_cheat_code, current_cheat_sequence_position);
		}
	}
	else
	{
		current_cheat_code = CHEAT_CODE_INVALID;
		current_cheat_sequence_position = 0;
#line 271 "\fr3\source\game\ga_cheat.c"
		set_error_location(__FILE__, __LINE__, 0);
		debug_printf("Resetting cheat code");
	}
}

// FUNCTION: 0x4a0280
void cheat_unlock_everything(void)
{
	int index;

#line 285 "\fr3\source\game\ga_cheat.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("Unlocking everything");
	index = get_current_driver_profile_index();
	if (index < 0 || index >= MAX_DRIVER_PROFILES)
		return;
	unlock_all_rewards(1, index);
	unlock_all_rewards(2, index);
	unlock_all_rewards(3, index);
	unlock_all_rewards(4, index);
	unlock_all_rewards(5, index);
	unlock_all_rewards(6, index);
	unlock_all_rewards(9, index);
	unlock_all_rewards(10, index);
	unlock_all_rewards(11, index);
	unlock_all_rewards(12, index);
	play_application_2d_sound_effect(SOUND_EFFECT_2D_TYPE_UI_POSITIVE);
	play_application_direct_speech(SPEECH_EVENT_TYPE_UI_MAIN_CHEAT_ACTIVATED);
	func_49ca30(1);
}

// FUNCTION: 0x4a0350
void game_cheat_blank_function(EVENT *ev)
{
}
