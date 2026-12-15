/* \modules5\input\pc\ctrl_db.c: the controller database, a text file that says which button or axis of each known
   controller does what. Function names are ours. */

#include <stdio.h>
#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <files.h>
#include <debug.h>
#include <control.h>
#include <ctrl_db.h>

#define LINE_LENGTH 256
#define TAG_LENGTH 64

/* The joystick control numbers of create_control_object. */
enum
{
	JOYSTICK_X_AXIS,
	JOYSTICK_Y_AXIS,
	JOYSTICK_Z_AXIS,
	JOYSTICK_X_ROTATION_AXIS,
	JOYSTICK_Y_ROTATION_AXIS,
	JOYSTICK_Z_ROTATION_AXIS,
	JOYSTICK_SLIDER_1,
	JOYSTICK_SLIDER_2,
	JOYSTICK_BUTTON = 9
};

MEMORY_POOL controller_database_pool = NO_MEMORY_POOL;
CONTROLLER *controller_database = 0;
int controller_database_loaded = 0;

CONTROLLER *add_controller(void);
void destroy_all_controllers(void);
CONTROLLER_ACTION *add_controller_action(CONTROLLER *controller);
void destroy_controller_actions(CONTROLLER *controller);

// FUNCTION: 0x47bc70
void load_controller_database(const char *filename)
{
	char line[LINE_LENGTH];
	char tag[LINE_LENGTH];
	int data0;
	int data1;
	int data2;
	int data3;
	int data4;
	int data5;
	int data6;
	int data7;
	CONTROLLER *controller;
	CONTROLLER_ACTION *action;
	int line_number = 0;
	int in_controller = 0;
	FILE *fp;
	char *end;

	controller_database_pool = create_memory_pool("Controller Database");
	fp = safe_fopen(filename, "r");
	if (!fp)
	{
#line 128 "\modules5\input\pc\ctrl_db.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to open controller database file (%s)", filename);
	}
	while (safe_fgets(line, LINE_LENGTH, fp))
	{
		line_number++;
		end = strrchr(line, '\n');
		if (end)
			*end = 0;
		end = strstr(line, "//");
		if (end)
			*end = 0;
		safe_strcpy(tag, LINE_LENGTH, "BEGIN:");
		if (strncmp(line, tag, strlen(tag)) == 0)
		{
			controller = add_controller();
			memset(controller, 0, sizeof(GUID));
			sscanf(line, "BEGIN:%ld-%d-%d-%d,%d,%d,%d,%d,%d,%d,%d", &controller->guid.Data1, &controller->guid.Data2,
				&controller->guid.Data3, &data0, &data1, &data2, &data3, &data4, &data5, &data6,
				&data7);
			controller->guid.Data4[0] = data0;
			controller->guid.Data4[1] = data1;
			controller->guid.Data4[2] = data2;
			controller->guid.Data4[3] = data3;
			controller->guid.Data4[4] = data4;
			controller->guid.Data4[5] = data5;
			controller->guid.Data4[6] = data6;
			controller->guid.Data4[7] = data7;
			in_controller = 1;
			continue;
		}
		safe_strcpy(tag, LINE_LENGTH, "END");
		if (strncmp(line, tag, strlen(tag)) == 0)
		{
			controller = 0;
			in_controller = 0;
			continue;
		}
		if (line[0] != '\t')
			continue;
		if (!strchr(line, ':'))
			continue;
		if (!in_controller)
		{
#line 213 "\modules5\input\pc\ctrl_db.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Error in database file, line %d: Not within controller block!", line_number);
		}
		action = add_controller_action(controller);
		sscanf(line, "\t%[^:]:%s", action->name, action->tag);
	}
	safe_fclose(fp);
	controller_database_loaded = 1;
}

// FUNCTION: 0x47bed0
void unload_controller_database(void)
{
	destroy_all_controllers();
}

// FUNCTION: 0x47bee0
void clear_controller_controls(GUID *guid)
{
	CONTROLLER *controller = controller_database;

	while (controller)
	{
		if (memcmp(guid, &controller->guid, sizeof(GUID)) == 0)
		{
			CONTROLLER_ACTION *action = controller->actions;

			while (action)
			{
				action->control = 0;
				action = action->prev;
			}
			return;
		}
		controller = controller->prev;
	}
}

// FUNCTION: 0x47bf40
int set_controller_action_event(GUID *guid, const char *name, INPUT_EVENT_FUNCTION function, EVENT_TYPE event_type, int player)
{
	CONTROLLER *controller = controller_database;

	while (controller)
	{
		if (memcmp(guid, &controller->guid, sizeof(GUID)) == 0)
		{
			CONTROLLER_ACTION *action = controller->actions;

			while (action)
			{
				if (strcmp(name, action->name) == 0)
				{
					char tag[TAG_LENGTH];
					int index = -1;
					int button = 0;

					safe_strcpy(tag, TAG_LENGTH, "BUTTON");
					if (strncmp(action->tag, tag, strlen(tag)) == 0)
					{
						index = JOYSTICK_BUTTON;
						sscanf(action->tag + strlen(tag), "%d", &button);
					}
					if (strcmp(action->tag, "XAXIS") == 0)
						index = JOYSTICK_X_AXIS;
					if (strcmp(action->tag, "YAXIS") == 0)
						index = JOYSTICK_Y_AXIS;
					if (strcmp(action->tag, "ZAXIS") == 0)
						index = JOYSTICK_Z_AXIS;
					if (strcmp(action->tag, "X_RAXIS") == 0)
						index = JOYSTICK_X_ROTATION_AXIS;
					if (strcmp(action->tag, "Y_RAXIS") == 0)
						index = JOYSTICK_Y_ROTATION_AXIS;
					if (strcmp(action->tag, "Z_RAXIS") == 0)
						index = JOYSTICK_Z_ROTATION_AXIS;
					if (strcmp(action->tag, "SLIDER1") == 0)
						index = JOYSTICK_SLIDER_1;
					if (strcmp(action->tag, "SLIDER2") == 0)
						index = JOYSTICK_SLIDER_2;
					if (index == -1)
					{
#line 447 "\modules5\input\pc\ctrl_db.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Invalid tag in controller database");
					}
					if (!action->control)
						action->control = create_control_object(-1, CONTROL_TYPE_JOYSTICK, index, button, player);
					set_control_event(action->control, event_type, function, 0);
					return 0;
				}
				action = action->prev;
			}
			return 2;
		}
		controller = controller->prev;
	}
	return 1;
}

// FUNCTION: 0x47c160
int get_controller_action(GUID *guid, const char *name, int *index, int *button)
{
	CONTROLLER *controller = controller_database;

	while (controller)
	{
		if (memcmp(guid, &controller->guid, sizeof(GUID)) == 0)
		{
			CONTROLLER_ACTION *action = controller->actions;

			while (action)
			{
				if (strcmp(name, action->name) == 0)
				{
					char tag[TAG_LENGTH];

					safe_strcpy(tag, TAG_LENGTH, "BUTTON");
					if (strncmp(action->tag, tag, strlen(tag)) == 0)
					{
						*index = JOYSTICK_BUTTON;
						sscanf(action->tag + strlen(tag), "%d", button);
						return 0;
					}
					if (strcmp(action->tag, "XAXIS") == 0)
					{
						*index = JOYSTICK_X_AXIS;
						return 0;
					}
					if (strcmp(action->tag, "YAXIS") == 0)
					{
						*index = JOYSTICK_Y_AXIS;
						return 0;
					}
					if (strcmp(action->tag, "ZAXIS") == 0)
					{
						*index = JOYSTICK_Z_AXIS;
						return 0;
					}
					if (strcmp(action->tag, "X_RAXIS") == 0)
					{
						*index = JOYSTICK_X_ROTATION_AXIS;
						return 0;
					}
					if (strcmp(action->tag, "Y_RAXIS") == 0)
					{
						*index = JOYSTICK_Y_ROTATION_AXIS;
						return 0;
					}
					if (strcmp(action->tag, "Z_RAXIS") == 0)
					{
						*index = JOYSTICK_Z_ROTATION_AXIS;
						return 0;
					}
					if (strcmp(action->tag, "SLIDER1") == 0)
					{
						*index = JOYSTICK_SLIDER_1;
						return 0;
					}
					if (strcmp(action->tag, "SLIDER2") == 0)
					{
						*index = JOYSTICK_SLIDER_2;
						return 0;
					}
					return 2;
				}
				action = action->prev;
			}
		}
		controller = controller->prev;
	}
	return 1;
}

// FUNCTION: 0x47c350
int find_controller(GUID *guid)
{
	CONTROLLER *controller = controller_database;

	while (controller)
	{
		if (memcmp(guid, &controller->guid, sizeof(GUID)) == 0)
			return 0;
		controller = controller->prev;
	}
	return 1;
}

// FUNCTION: 0x47c390
CONTROLLER *add_controller(void)
{
	if (controller_database)
	{
		controller_database->next = safe_malloc_aligned_memory(controller_database_pool, sizeof(CONTROLLER), 0);
		memset(controller_database->next, 0, sizeof(CONTROLLER));
		controller_database->next->next = 0;
		controller_database->next->prev = controller_database;
		controller_database = controller_database->next;
	}
	else
	{
		controller_database = safe_malloc_aligned_memory(controller_database_pool, sizeof(CONTROLLER), 0);
		memset(controller_database, 0, sizeof(CONTROLLER));
		controller_database->next = 0;
		controller_database->prev = 0;
	}
	controller_database->actions = 0;
	return controller_database;
}

// FUNCTION: 0x47c440
void unlink_controller(CONTROLLER *controller)
{
	if (controller->next)
		controller->next->prev = controller->prev;
	else
		controller_database = controller->prev;
	if (controller->prev)
		controller->prev->next = controller->next;
}

// FUNCTION: 0x47c480
void destroy_all_controllers(void)
{
	CONTROLLER *controller = controller_database;

	while (controller)
	{
		CONTROLLER *prev = controller->prev;

		destroy_controller_actions(controller);
		safe_free(controller_database_pool, controller);
		controller = prev;
	}
	controller_database = 0;
}

// FUNCTION: 0x47c4c0
CONTROLLER_ACTION *add_controller_action(CONTROLLER *controller)
{
	if (controller->actions)
	{
		controller->actions->next = safe_malloc_aligned_memory(controller_database_pool, sizeof(CONTROLLER_ACTION), 0);
		memset(controller->actions->next, 0, sizeof(CONTROLLER_ACTION));
		controller->actions->next->next = 0;
		controller->actions->next->prev = controller->actions;
		controller->actions = controller->actions->next;
	}
	else
	{
		controller->actions = safe_malloc_aligned_memory(controller_database_pool, sizeof(CONTROLLER_ACTION), 0);
		memset(controller->actions, 0, sizeof(CONTROLLER_ACTION));
		controller->actions->next = 0;
		controller->actions->prev = 0;
	}
	return controller->actions;
}

// FUNCTION: 0x47c570
void unlink_controller_action(CONTROLLER *controller, CONTROLLER_ACTION *action)
{
	if (action->next)
		action->next->prev = action->prev;
	else
		controller->actions = action->prev;
	if (action->prev)
		action->prev->next = action->next;
}

// FUNCTION: 0x47c5c0
void destroy_controller_actions(CONTROLLER *controller)
{
	CONTROLLER_ACTION *action = controller->actions;

	while (action)
	{
		CONTROLLER_ACTION *prev = action->prev;

		safe_free(controller_database_pool, action);
		action = prev;
	}
	controller->actions = 0;
}
