/* \modules5\input\pc\event.c: passes the events of the keyboard, mouse and joysticks to the functions set for them: the
   global ones first, then the input capture function, then the control objects'. */

#include <string.h>
#include <debug.h>
#include <winsize.h>
#include <control.h>
#include <ev_stack.h>

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern float mouse_x;

int input_capture_mode = 0;
int event_system_initialised = 0;
int events_enabled = 1;

int global_event_active[MAX_INPUT_PLAYERS][NUM_EVENT_TYPES];
INPUT_EVENT_FUNCTION global_event_handler[MAX_INPUT_PLAYERS][NUM_EVENT_TYPES];
int global_event_pass_through[MAX_INPUT_PLAYERS][NUM_EVENT_TYPES];
EVENT global_event_data[MAX_INPUT_PLAYERS][NUM_EVENT_TYPES];
CONTROL_OBJECT *mouse_control_object[NUM_MOUSE_SLOTS];
CONTROL_OBJECT *keys_control_object[MAX_INPUT_PLAYERS][NUM_KEY_SLOTS];
CONTROL_OBJECT *joystick_control_object[MAX_INPUT_PLAYERS][NUM_JOYSTICK_SLOTS];
EVENT capture_event;
INPUT_EVENT_FUNCTION capture_function;
EVENT current_event;

extern float mouse_y;
extern float mouse_wheel;
void activate_global_input_event(int player_index, EVENT_TYPE event_type, INPUT_EVENT_FUNCTION function,
	int custom_data, int pass_on);
void deactivate_global_input_event(int player_index, EVENT_TYPE event_type);

// FUNCTION: 0x47a970
void initialise_event_system(void)
{
	int player;

	if (event_system_initialised)
	{
#line 52 "\modules5\input\pc\event.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Event System already initialised");
	}

	for (player = 0; player < MAX_INPUT_PLAYERS; player++)
	{
		memset(keys_control_object[player], 0, sizeof(keys_control_object[player]));
		memset(joystick_control_object[player], 0, sizeof(joystick_control_object[player]));
		memset(global_event_active[player], 0, sizeof(global_event_active[player]));
	}

	memset(mouse_control_object, 0, sizeof(mouse_control_object));
	initialise_event_stack();
	events_enabled = 1;
	event_system_initialised = 1;
}

// FUNCTION: 0x47aa40
void start_input_capture_mode(INPUT_EVENT_FUNCTION function, int custom_data)
{
	memset(&capture_event, 0, sizeof(EVENT));
	capture_event.custom_data = custom_data;
	capture_function = function;
	input_capture_mode = 1;
}

// FUNCTION: 0x47aa80
void stop_input_capture_mode(void)
{
	input_capture_mode = 0;
}

// FUNCTION: 0x47aa90
void set_global_input_event(int player_index, EVENT_TYPE event_type, INPUT_EVENT_FUNCTION function, int custom_data,
	int pass_on)
{
	if (!function)
		deactivate_global_input_event(player_index, event_type);
	else
		activate_global_input_event(player_index, event_type, function, custom_data, pass_on);
}

// FUNCTION: 0x47aab0
void activate_global_input_event(int player_index, EVENT_TYPE event_type, INPUT_EVENT_FUNCTION function,
	int custom_data, int pass_on)
{
	memset(&global_event_data[player_index][event_type], 0, sizeof(EVENT));
	global_event_data[player_index][event_type].custom_data = custom_data;
	global_event_handler[player_index][event_type] = function;
	global_event_active[player_index][event_type] = 1;
	global_event_pass_through[player_index][event_type] = pass_on;
}

// FUNCTION: 0x47ab40
void deactivate_global_input_event(int player_index, EVENT_TYPE event_type)
{
	global_event_active[player_index][event_type] = 0;
}

// FUNCTION: 0x47ab70
void notify_keyboard_event(int player, EVENT_TYPE event_type, int key, int modifiers, int down)
{
	CONTROL_OBJECT *control;

	if (!events_enabled)
		return;
	if (global_event_active[player][event_type])
	{
		memset(&global_event_data[player][event_type], 0, sizeof(EVENT));
		if (event_type == EVENT_TYPE_PRESSED || event_type == EVENT_TYPE_DOWN)
			global_event_data[player][event_type].input_data = 1.0f;
		else
			global_event_data[player][event_type].input_data = 0.0f;
		global_event_data[player][event_type].event_type = event_type;
		global_event_data[player][event_type].player_index = player;
		global_event_data[player][event_type].key = key;
		global_event_data[player][event_type].control_type = CONTROL_TYPE_KEYBOARD;
		global_event_data[player][event_type].control_item_index = 0;
		global_event_handler[player][event_type](&global_event_data[player][event_type]);
		if (!global_event_pass_through[player][event_type])
			return;
	}
	if (input_capture_mode)
	{
		if (event_type == EVENT_TYPE_PRESSED || event_type == EVENT_TYPE_DOWN)
			capture_event.input_data = 1.0f;
		else
			capture_event.input_data = 0.0f;
		capture_event.player_index = player;
		capture_event.event_type = event_type;
		capture_event.key = key;
		capture_event.control_type = CONTROL_TYPE_KEYBOARD;
		capture_event.control_item_index = 0;
		capture_function(&capture_event);
		return;
	}
	control = keys_control_object[player][key];

	while (control)
	{
		int control_modifiers = (control->key_modifiers >> KEY_CODE_BITS) << KEY_CODE_BITS;

		if (control_modifiers == modifiers || control_modifiers & KEY_ANY_MODIFIERS)
		{
			CONTROL_EVENTS *events = control->events;

			switch (event_type)
			{
				case EVENT_TYPE_PRESSED:
					memset(&current_event, 0, sizeof(EVENT));
					current_event.player_index = player;
					current_event.event_type = EVENT_TYPE_PRESSED;
					current_event.input_data = 1.0f;
					current_event.key = key;
					current_event.control_type = CONTROL_TYPE_KEYBOARD;
					current_event.control_item_index = 0;
					control_objects_changed = 0;

					while (events)
					{
						if (events->function[EVENT_TYPE_PRESSED])
						{
							current_event.custom_data = events->custom_data[EVENT_TYPE_PRESSED];
							events->function[EVENT_TYPE_PRESSED](&current_event);
							if (control_objects_changed)
								return;
						}
						events = events->prev;
					}

					break;
				case EVENT_TYPE_RELEASED:
					memset(&current_event, 0, sizeof(EVENT));
					current_event.player_index = player;
					current_event.event_type = EVENT_TYPE_RELEASED;
					current_event.input_data = 0.0f;
					current_event.key = key;
					current_event.control_type = CONTROL_TYPE_KEYBOARD;
					current_event.control_item_index = 0;
					control_objects_changed = 0;

					while (events)
					{
						if (events->function[EVENT_TYPE_RELEASED])
						{
							current_event.custom_data = events->custom_data[EVENT_TYPE_RELEASED];
							events->function[EVENT_TYPE_RELEASED](&current_event);
							if (control_objects_changed)
								return;
						}
						events = events->prev;
					}

					break;
				case EVENT_TYPE_DOWN:
					memset(&current_event, 0, sizeof(EVENT));
					current_event.player_index = player;
					current_event.event_type = EVENT_TYPE_DOWN;
					current_event.input_data = 1.0f;
					current_event.key = key;
					current_event.control_type = CONTROL_TYPE_KEYBOARD;
					current_event.control_item_index = 0;
					control_objects_changed = 0;

					while (events)
					{
						if (events->function[EVENT_TYPE_DOWN])
						{
							current_event.custom_data = events->custom_data[EVENT_TYPE_DOWN];
							events->function[EVENT_TYPE_DOWN](&current_event);
							if (control_objects_changed)
								return;
						}
						events = events->prev;
					}

					break;
				case EVENT_TYPE_UP:
					memset(&current_event, 0, sizeof(EVENT));
					current_event.player_index = player;
					current_event.event_type = EVENT_TYPE_UP;
					current_event.input_data = 0.0f;
					current_event.key = key;
					current_event.control_type = CONTROL_TYPE_KEYBOARD;
					current_event.control_item_index = 0;
					control_objects_changed = 0;

					while (events)
					{
						if (events->function[EVENT_TYPE_UP])
						{
							current_event.custom_data = events->custom_data[EVENT_TYPE_UP];
							events->function[EVENT_TYPE_UP](&current_event);
							if (control_objects_changed)
								return;
						}
						events = events->prev;
					}

					break;
				case EVENT_TYPE_ALWAYS:
					memset(&current_event, 0, sizeof(EVENT));
					current_event.player_index = player;
					current_event.event_type = EVENT_TYPE_ALWAYS;
					current_event.input_data = down;
					current_event.key = key;
					current_event.control_type = CONTROL_TYPE_KEYBOARD;
					current_event.control_item_index = 0;
					control_objects_changed = 0;

					while (events)
					{
						if (events->function[EVENT_TYPE_ALWAYS])
						{
							current_event.custom_data = events->custom_data[EVENT_TYPE_ALWAYS];
							events->function[EVENT_TYPE_ALWAYS](&current_event);
							if (control_objects_changed)
								return;
						}
						events = events->prev;
					}

					break;
			}
		}
		control = control->prev;
	}
}

// FUNCTION: 0x47b030
void notify_mouse_event(MOUSE_CONTROL index, EVENT_TYPE event_type)
{
	CONTROL_EVENTS *events;
	float height;
	CONTROL_OBJECT *control;

	if (!mouse_control_object[index] && !global_event_active[0][event_type])
		return;
	control = mouse_control_object[index];
	if (control)
		events = mouse_control_object[index]->events;
	else
		events = 0;
	switch (event_type)
	{
		case EVENT_TYPE_PRESSED:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.event_type = EVENT_TYPE_PRESSED;
			current_event.input_data = 1.0f;
			current_event.key = 0;
			if (global_event_active[0][event_type])
			{
				global_event_data[0][event_type].player_index = 0;
				global_event_data[0][event_type].event_type = event_type;
				global_event_data[0][event_type].input_data = 1.0f;
				global_event_data[0][event_type].key = 0;
				global_event_data[0][event_type].control_type = CONTROL_TYPE_MOUSE;
				global_event_data[0][event_type].control_item_index = index;
				global_event_handler[0][event_type](&global_event_data[0][event_type]);
			}

			while (events)
			{
				if (events->function[EVENT_TYPE_PRESSED])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_PRESSED];
					events->function[EVENT_TYPE_PRESSED](&current_event);
				}
				events = events->prev;
			}

			break;
		case EVENT_TYPE_RELEASED:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.event_type = EVENT_TYPE_RELEASED;
			current_event.input_data = 0.0f;
			current_event.key = 0;
			current_event.control_type = CONTROL_TYPE_MOUSE;
			current_event.control_item_index = index;
			if (global_event_active[0][event_type])
			{
				global_event_data[0][event_type].player_index = 0;
				global_event_data[0][event_type].event_type = event_type;
				global_event_data[0][event_type].input_data = 0.0f;
				global_event_data[0][event_type].key = 0;
				global_event_data[0][event_type].control_type = CONTROL_TYPE_MOUSE;
				global_event_data[0][event_type].control_item_index = index;
				global_event_handler[0][event_type](&global_event_data[0][event_type]);
			}

			while (events)
			{
				if (events->function[EVENT_TYPE_RELEASED])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_RELEASED];
					events->function[EVENT_TYPE_RELEASED](&current_event);
				}
				events = events->prev;
			}

			break;
		case EVENT_TYPE_DOWN:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.event_type = EVENT_TYPE_DOWN;
			current_event.input_data = 1.0f;
			current_event.key = 0;
			current_event.control_type = CONTROL_TYPE_MOUSE;
			current_event.control_item_index = index;
			if (global_event_active[0][event_type])
			{
				global_event_data[0][event_type].player_index = 0;
				global_event_data[0][event_type].event_type = event_type;
				global_event_data[0][event_type].input_data = 1.0f;
				global_event_data[0][event_type].key = 0;
				global_event_data[0][event_type].control_type = CONTROL_TYPE_MOUSE;
				global_event_data[0][event_type].control_item_index = index;
				global_event_handler[0][event_type](&global_event_data[0][event_type]);
			}

			while (events)
			{
				if (events->function[EVENT_TYPE_DOWN])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_DOWN];
					events->function[EVENT_TYPE_DOWN](&current_event);
				}
				events = events->prev;
			}

			break;
		case EVENT_TYPE_UP:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.event_type = EVENT_TYPE_UP;
			current_event.input_data = 0.0f;
			current_event.key = 0;
			current_event.control_type = CONTROL_TYPE_MOUSE;
			current_event.control_item_index = index;
			if (global_event_active[0][event_type])
			{
				global_event_data[0][event_type].player_index = 0;
				global_event_data[0][event_type].event_type = event_type;
				global_event_data[0][event_type].input_data = 0.0f;
				global_event_data[0][event_type].key = 0;
				global_event_data[0][event_type].control_type = CONTROL_TYPE_MOUSE;
				global_event_data[0][event_type].control_item_index = index;
				global_event_handler[0][event_type](&global_event_data[0][event_type]);
			}

			while (events)
			{
				if (events->function[EVENT_TYPE_UP])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_UP];
					events->function[EVENT_TYPE_UP](&current_event);
				}
				events = events->prev;
			}

			break;
		case EVENT_TYPE_ALWAYS:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.event_type = EVENT_TYPE_ALWAYS;
			current_event.key = 0;
			current_event.control_type = CONTROL_TYPE_MOUSE;
			current_event.control_item_index = index;
			switch (index)
			{
				case MOUSE_X_AXIS:
				{
					float width = application_video_width;

					if (control && control->flags & 2)
					{
						float x = MAX(0.0f, mouse_x);

						mouse_x = MIN(x, width);
					}
					current_event.input_data = mouse_x / width;
					break;
				}
				case MOUSE_Y_AXIS:
					height = application_video_height;
					if (control && control->flags & 2)
					{
						float y = MAX(0.0f, mouse_y);

						mouse_y = MIN(y, height);
					}
					current_event.input_data = mouse_y / height;
					break;
				case MOUSE_WHEEL:
					current_event.input_data = mouse_wheel;
					break;
			}

			if (global_event_active[0][event_type])
			{
				global_event_data[0][event_type].player_index = 0;
				global_event_data[0][event_type].event_type = event_type;
				global_event_data[0][event_type].input_data = current_event.input_data;
				global_event_data[0][event_type].key = current_event.key;
				global_event_data[0][event_type].control_type = CONTROL_TYPE_MOUSE;
				global_event_data[0][event_type].control_item_index = index;
				global_event_handler[0][event_type](&global_event_data[0][event_type]);
			}

			while (events)
			{
				if (events->function[EVENT_TYPE_ALWAYS])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_ALWAYS];
					events->function[EVENT_TYPE_ALWAYS](&current_event);
				}
				events = events->prev;
			}

			break;
	}
}

// FUNCTION: 0x47b550
void notify_joystick_event(int player, int index, EVENT_TYPE event_type, float value)
{
	CONTROL_OBJECT **controls;
	CONTROL_EVENTS *events;
	int key;

	if (!events_enabled)
		return;
	if (player >= MAX_INPUT_PLAYERS)
		return;
	controls = joystick_control_object[player];
	if (index == JOYSTICK_BUTTONS)
	{
		if (!controls[index + (int)value])
		{
			if (!global_event_active[player][event_type])
				return;
			events = 0;
		}
		else
			events = controls[index + (int)value]->events;
		key = value;
	}
	else
	{
		if (!controls[index])
		{
			if (!global_event_active[player][event_type])
				return;
			events = 0;
		}
		else
			events = controls[index]->events;
		key = 0;
	}
	switch (event_type)
	{
		case EVENT_TYPE_ALWAYS:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.player_index = player;
			current_event.event_type = EVENT_TYPE_ALWAYS;
			current_event.input_data = value;
			current_event.key = key;
			current_event.control_type = CONTROL_TYPE_JOYSTICK;
			current_event.control_item_index = index;
			if (global_event_active[player][event_type])
			{
				global_event_data[player][event_type].player_index = player;
				global_event_data[player][event_type].event_type = EVENT_TYPE_ALWAYS;
				global_event_data[player][event_type].input_data = value;
				global_event_data[player][event_type].key = key;
				global_event_data[player][event_type].control_type = CONTROL_TYPE_JOYSTICK;
				global_event_data[player][event_type].control_item_index = index;
				control_objects_changed = 0;
				global_event_handler[player][event_type](&global_event_data[player][event_type]);
				if (control_objects_changed)
					return;
			}
			control_objects_changed = 0;

			while (events)
			{
				if (events->function[EVENT_TYPE_ALWAYS])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_ALWAYS];
					events->function[EVENT_TYPE_ALWAYS](&current_event);
				}
				if (control_objects_changed)
					return;
				events = events->prev;
			}

			break;
		case EVENT_TYPE_PRESSED:
		{
			float pressed_value;

			memset(&current_event, 0, sizeof(EVENT));
			current_event.player_index = player;
			current_event.event_type = EVENT_TYPE_PRESSED;
			if (index == JOYSTICK_POV)
				pressed_value = value;
			else
				pressed_value = 1.0f;
			current_event.input_data = pressed_value;
			current_event.key = key;
			current_event.control_type = CONTROL_TYPE_JOYSTICK;
			current_event.control_item_index = index;
			if (global_event_active[player][event_type])
			{
				global_event_data[player][event_type].player_index = current_event.player_index;
				global_event_data[player][event_type].event_type = current_event.event_type;
				global_event_data[player][event_type].input_data = pressed_value;
				global_event_data[player][event_type].key = key;
				global_event_data[player][event_type].control_type = CONTROL_TYPE_JOYSTICK;
				global_event_data[player][event_type].control_item_index = index;
				control_objects_changed = 0;
				global_event_handler[player][event_type](&global_event_data[player][event_type]);
				if (control_objects_changed)
					return;
			}
			control_objects_changed = 0;

			while (events)
			{
				if (events->function[EVENT_TYPE_PRESSED])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_PRESSED];
					events->function[EVENT_TYPE_PRESSED](&current_event);
					if (control_objects_changed)
						return;
				}
				events = events->prev;
			}

			break;
		}
		case EVENT_TYPE_RELEASED:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.player_index = player;
			current_event.event_type = EVENT_TYPE_RELEASED;
			current_event.input_data = 0.0f;
			current_event.key = key;
			current_event.control_type = CONTROL_TYPE_JOYSTICK;
			current_event.control_item_index = index;
			if (global_event_active[player][event_type])
			{
				global_event_data[player][event_type].player_index = player;
				global_event_data[player][event_type].event_type = EVENT_TYPE_RELEASED;
				global_event_data[player][event_type].input_data = 0.0f;
				global_event_data[player][event_type].key = key;
				global_event_data[player][event_type].control_type = CONTROL_TYPE_JOYSTICK;
				global_event_data[player][event_type].control_item_index = index;
				control_objects_changed = 0;
				global_event_handler[player][event_type](&global_event_data[player][event_type]);
				if (control_objects_changed)
					return;
			}
			control_objects_changed = 0;

			while (events)
			{
				if (events->function[EVENT_TYPE_RELEASED])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_RELEASED];
					events->function[EVENT_TYPE_RELEASED](&current_event);
					if (control_objects_changed)
						return;
				}
				events = events->prev;
			}

			break;
		case EVENT_TYPE_DOWN:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.player_index = player;
			current_event.event_type = EVENT_TYPE_DOWN;
			current_event.input_data = 1.0f;
			current_event.key = key;
			current_event.control_type = CONTROL_TYPE_JOYSTICK;
			current_event.control_item_index = index;
			if (global_event_active[player][event_type])
			{
				global_event_data[player][event_type].player_index = player;
				global_event_data[player][event_type].event_type = EVENT_TYPE_DOWN;
				global_event_data[player][event_type].input_data = 1.0f;
				global_event_data[player][event_type].key = key;
				global_event_data[player][event_type].control_type = CONTROL_TYPE_JOYSTICK;
				global_event_data[player][event_type].control_item_index = index;
				control_objects_changed = 0;
				global_event_handler[player][event_type](&global_event_data[player][event_type]);
				if (control_objects_changed)
					return;
			}
			control_objects_changed = 0;

			while (events)
			{
				if (events->function[EVENT_TYPE_DOWN])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_DOWN];
					events->function[EVENT_TYPE_DOWN](&current_event);
					if (control_objects_changed)
						return;
				}
				events = events->prev;
			}

			break;
		case EVENT_TYPE_UP:
			memset(&current_event, 0, sizeof(EVENT));
			current_event.player_index = player;
			current_event.event_type = EVENT_TYPE_UP;
			current_event.input_data = 0.0f;
			current_event.key = key;
			current_event.control_type = CONTROL_TYPE_JOYSTICK;
			current_event.control_item_index = index;
			if (global_event_active[player][event_type])
			{
				global_event_data[player][event_type].player_index = player;
				global_event_data[player][event_type].event_type = EVENT_TYPE_UP;
				global_event_data[player][event_type].input_data = 0.0f;
				global_event_data[player][event_type].key = key;
				global_event_data[player][event_type].control_type = CONTROL_TYPE_JOYSTICK;
				global_event_data[player][event_type].control_item_index = index;
				control_objects_changed = 0;
				global_event_handler[player][event_type](&global_event_data[player][event_type]);
				if (control_objects_changed)
					return;
			}
			control_objects_changed = 0;

			while (events)
			{
				if (events->function[EVENT_TYPE_UP])
				{
					current_event.custom_data = events->custom_data[EVENT_TYPE_UP];
					events->function[EVENT_TYPE_UP](&current_event);
					if (control_objects_changed)
						return;
				}
				events = events->prev;
			}

			break;
	}
}

// FUNCTION: 0x47bc50
void disable_events(void)
{
	events_enabled = 0;
}

// FUNCTION: 0x47bc60
void set_events_enabled(int enabled)
{
	events_enabled = enabled;
}
