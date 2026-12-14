/* \modules5\input\pc\control.c: the objects that link keys, buttons and axes to event functions. */

#include <string.h>
#include <safemem.h>
#include <debug.h>
#include <control.h>

#define NUM_KEY_SLOTS 256
#define NUM_JOYSTICK_SLOTS 150
#define NUM_MOUSE_SLOTS 16

/* The joystick control whose slot also depends on the key (button number). */
#define JOYSTICK_BUTTONS 9

MEMORY_POOL control_object_pool = NO_MEMORY_POOL;
CONTROL_OBJECT *last_control_object = 0;
int control_objects_initialised = 0;
int control_objects_changed = 0;

CONTROL_OBJECT *mouse_control_objects[NUM_MOUSE_SLOTS];
CONTROL_OBJECT *key_control_objects[MAX_INPUT_PLAYERS][NUM_KEY_SLOTS];
CONTROL_OBJECT *joystick_control_objects[MAX_INPUT_PLAYERS][NUM_JOYSTICK_SLOTS];

void destroy_control_object(CONTROL_OBJECT *control);
void clear_control_events(CONTROL_OBJECT *control);
CONTROL_OBJECT *add_control_object(CONTROL_OBJECT *control);
CONTROL_EVENTS *add_control_events(CONTROL_OBJECT *control);
void destroy_all_control_objects(void);

// FUNCTION: 0x479b50
void func_479b50(void)
{
	if (control_objects_initialised)
	{
#line 40 "\modules5\input\pc\control.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Control Object System already initialised");
	}
	control_object_pool = create_memory_pool("Control Object System");
	control_objects_initialised = 1;
}

// FUNCTION: 0x479ba0
CONTROL_OBJECT *create_control_object(int action_name_tag, CONTROL_TYPE control_type, int index, int key, int player)
{
	CONTROL_OBJECT new_control;
	CONTROL_OBJECT *control;
	int modifiers;

	control_objects_changed = 1;
	new_control.action_name_tag = action_name_tag;
	new_control.control_type = control_type;
	new_control.minimum = 0.0f;
	new_control.maximum = 0.0f;
	new_control.flags = 2;
	new_control.events = 0;
	new_control.key = key;
	switch (control_type)
	{
		case CONTROL_TYPE_KEYBOARD:
			modifiers = (key >> KEY_CODE_BITS) << KEY_CODE_BITS;
			key ^= modifiers;
			control = key_control_objects[player][key];
			while (control)
			{
				if (control->key_modifiers == modifiers)
				{
					if (control->next)
						control->next->prev = control->prev;
					else
						key_control_objects[player][key] = control->prev;
					if (control->prev)
						control->prev->next = control->next;
					safe_free(control_object_pool, control);
					break;
				}
				control = control->prev;
			}
			control = key_control_objects[player][key];
			if (control)
			{
				control->next = safe_malloc_aligned_memory(control_object_pool, sizeof(CONTROL_OBJECT), 0);
				memcpy(control->next, &new_control, sizeof(CONTROL_OBJECT));
				control->next->next = 0;
				control->next->prev = control;
				control = control->next;
			}
			else
			{
				control = safe_malloc_aligned_memory(control_object_pool, sizeof(CONTROL_OBJECT), 0);
				memcpy(control, &new_control, sizeof(CONTROL_OBJECT));
				control->next = 0;
				control->prev = 0;
			}
			control->key_modifiers = modifiers;
			key_control_objects[player][key] = control;
			return control;
		case CONTROL_TYPE_MOUSE:
			if (mouse_control_objects[index])
				destroy_control_object(mouse_control_objects[index]);
			mouse_control_objects[index] = add_control_object(&new_control);
			return mouse_control_objects[index];
		case CONTROL_TYPE_JOYSTICK:
			if (index == JOYSTICK_BUTTONS)
				control = joystick_control_objects[player][index + key];
			else
				control = joystick_control_objects[player][index];
			if (control)
			{
				new_control.next = control->next;
				new_control.prev = control->prev;
				memcpy(control, &new_control, sizeof(CONTROL_OBJECT));
			}
			else
			{
				control = add_control_object(&new_control);
				if (index == JOYSTICK_BUTTONS)
					joystick_control_objects[player][index + key] = control;
				else
					joystick_control_objects[player][index] = control;
			}
			return control;
	}
	return 0;
}

// FUNCTION: 0x479e30
CONTROL_OBJECT *get_control_object(CONTROL_TYPE control_type, int index, int key, int player)
{
	CONTROL_OBJECT *control;
	int modifiers;

	switch (control_type)
	{
		case CONTROL_TYPE_KEYBOARD:
			modifiers = (key >> KEY_CODE_BITS) << KEY_CODE_BITS;
			key ^= modifiers;
			control = key_control_objects[player][key];
			while (control)
			{
				if (modifiers == control->key_modifiers)
					break;
				control = control->prev;
			}
			return control;
		case CONTROL_TYPE_MOUSE:
			return mouse_control_objects[index];
		case CONTROL_TYPE_JOYSTICK:
			return joystick_control_objects[player][index + key];
	}
	return 0;
}

// FUNCTION: 0x479ea0
void destroy_control_object(CONTROL_OBJECT *control)
{
	control_objects_changed = 1;
	clear_control_events(control);
	if (control->next)
		control->next->prev = control->prev;
	else
		last_control_object = control->prev;
	if (control->prev)
		control->prev->next = control->next;
	safe_free(control_object_pool, control);
}

// FUNCTION: 0x479ef0
void clear_input_events(void)
{
	int player;

	control_objects_changed = 1;
	destroy_all_control_objects();
	for (player = 0; player < MAX_INPUT_PLAYERS; player++)
	{
		memset(key_control_objects[player], 0, sizeof(key_control_objects[player]));
		memset(joystick_control_objects[player], 0, sizeof(joystick_control_objects[player]));
	}
	memset(mouse_control_objects, 0, sizeof(mouse_control_objects));
}

// FUNCTION: 0x479f70
void set_control_event(CONTROL_OBJECT *control, EVENT_TYPE event_type, void (*function)(), int custom_data)
{
	CONTROL_EVENTS *events;

	control_objects_changed = 1;
	switch (event_type)
	{
		case EVENT_TYPE_ALWAYS:
			events = add_control_events(control);
			events->function[EVENT_TYPE_ALWAYS] = function;
			events->custom_data[EVENT_TYPE_ALWAYS] = custom_data;
			break;
		case EVENT_TYPE_PRESSED:
			events = add_control_events(control);
			events->function[EVENT_TYPE_PRESSED] = function;
			events->custom_data[EVENT_TYPE_PRESSED] = custom_data;
			break;
		case EVENT_TYPE_RELEASED:
			events = add_control_events(control);
			events->function[EVENT_TYPE_RELEASED] = function;
			events->custom_data[EVENT_TYPE_RELEASED] = custom_data;
			break;
		case EVENT_TYPE_DOWN:
			events = add_control_events(control);
			events->function[EVENT_TYPE_DOWN] = function;
			events->custom_data[EVENT_TYPE_DOWN] = custom_data;
			break;
		case EVENT_TYPE_UP:
			events = add_control_events(control);
			events->function[EVENT_TYPE_UP] = function;
			events->custom_data[EVENT_TYPE_UP] = custom_data;
			break;
		default:
#line 448 "\modules5\input\pc\control.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid event_type");
	}
}

// FUNCTION: 0x479fe0
void clear_control_events(CONTROL_OBJECT *control)
{
	CONTROL_EVENTS *events = control->events;

	control_objects_changed = 1;
	while (events)
	{
		CONTROL_EVENTS *prev = events->prev;

		safe_free(control_object_pool, events);
		events = prev;
	}
	control->events = 0;
}

// FUNCTION: 0x47a030
void set_control_object_option(CONTROL_OBJECT *control, int option, int value)
{
	switch (option)
	{
		case 1:
		case 2:
			if (value)
				control->flags |= option;
			else if (control->flags & option)
				control->flags ^= option;
			break;
		case 3:
			control->minimum = value;
			break;
		case 4:
			control->maximum = value;
			break;
	}
}

// FUNCTION: 0x47a090
CONTROL_OBJECT *add_control_object(CONTROL_OBJECT *control)
{
	if (last_control_object)
	{
		last_control_object->next = safe_malloc_aligned_memory(control_object_pool, sizeof(CONTROL_OBJECT), 0);
		memcpy(last_control_object->next, control, sizeof(CONTROL_OBJECT));
		last_control_object->next->next = 0;
		last_control_object->next->prev = last_control_object;
		last_control_object->next->events = 0;
		last_control_object = last_control_object->next;
	}
	else
	{
		last_control_object = safe_malloc_aligned_memory(control_object_pool, sizeof(CONTROL_OBJECT), 0);
		memcpy(last_control_object, control, sizeof(CONTROL_OBJECT));
		last_control_object->next = 0;
		last_control_object->prev = 0;
		last_control_object->events = 0;
	}
	return last_control_object;
}

// FUNCTION: 0x47a160
CONTROL_EVENTS *add_control_events(CONTROL_OBJECT *control)
{
	CONTROL_EVENTS *events = control->events;

	if (events)
	{
		events->next = safe_malloc_aligned_memory(control_object_pool, sizeof(CONTROL_EVENTS), 0);
		memset(events->next, 0, sizeof(CONTROL_EVENTS));
		events->next->prev = events;
		events = events->next;
	}
	else
	{
		events = safe_malloc_aligned_memory(control_object_pool, sizeof(CONTROL_EVENTS), 0);
		memset(events, 0, sizeof(CONTROL_EVENTS));
	}
	control->events = events;
	return events;
}

// FUNCTION: 0x47a1d0
void destroy_all_control_objects(void)
{
	CONTROL_OBJECT *control = last_control_object;

	while (control)
	{
		CONTROL_EVENTS *events = control->events;
		CONTROL_OBJECT *prev = control->prev;

		while (events)
		{
			CONTROL_EVENTS *prev_events = events->prev;

			safe_free(control_object_pool, events);
			events = prev_events;
		}
		safe_free(control_object_pool, control);
		control = prev;
	}
	last_control_object = 0;
}

// FUNCTION: 0x47a230
void func_47a230(void)
{
	destroy_all_control_objects();
}
