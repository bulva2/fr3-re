/* The joysticks that were connected when the game started: their identifiers and names. Original range 0x51c7f0-0x51c9c7; file name
   and function names are unknown, these are ours. */

#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <joystick.h>

#define JOYSTICK_NAME_LENGTH 64
#define JOYSTICK_LIST_MEMORY_POOL 0x42

typedef struct
{
	GUID guid;
	char name[JOYSTICK_NAME_LENGTH];
} JOYSTICK_LIST_ENTRY;

extern int get_number_of_joysticks(void);

JOYSTICK_LIST_ENTRY *joystick_list = 0;
int joystick_list_count = 0;

int get_joystick_list_count(void);
GUID *get_joystick_list_guid(int index);

// FUNCTION: 0x51c7f0
void initialise_joystick_list(void)
{
	int loop;

	joystick_list_count = get_number_of_joysticks();
	if (joystick_list_count > 0)
	{
		joystick_list = safe_malloc_aligned_memory(get_game_memory_pool(JOYSTICK_LIST_MEMORY_POOL),
			joystick_list_count * sizeof(JOYSTICK_LIST_ENTRY), 0);
		memset(joystick_list, 0, joystick_list_count * sizeof(JOYSTICK_LIST_ENTRY));
		for (loop = 0; loop < joystick_list_count; loop++)
		{
			GUID guid;
			char name[JOYSTICK_NAME_LENGTH];

			get_joystick_name(loop, &guid, name, JOYSTICK_NAME_LENGTH);
			memcpy(&joystick_list[loop].guid, &guid, sizeof(GUID));
			safe_strcpy(joystick_list[loop].name, JOYSTICK_NAME_LENGTH, name);
		}
	}
	else
		joystick_list = 0;
}

// FUNCTION: 0x51c8e0
void deinitialise_joystick_list(void)
{
	if (joystick_list)
	{
		safe_free(get_game_memory_pool(JOYSTICK_LIST_MEMORY_POOL), joystick_list);
		joystick_list = 0;
	}
}

// FUNCTION: 0x51c910
int get_joystick_list_count(void)
{
	return joystick_list_count;
}

// FUNCTION: 0x51c920
GUID *get_joystick_list_guid(int index)
{
	if (joystick_list)
		return &joystick_list[index].guid;
	return 0;
}

// FUNCTION: 0x51c950
char *get_joystick_list_name(int index)
{
	if (joystick_list)
		return joystick_list[index].name;
	return 0;
}

// FUNCTION: 0x51c980
int find_joystick_in_list(GUID *guid)
{
	int loop;

	for (loop = 0; loop < get_joystick_list_count(); loop++)
		if (memcmp(get_joystick_list_guid(loop), guid, sizeof(GUID)) == 0)
			return loop;
	return -1;
}
