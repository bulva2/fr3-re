/* \modules5\system\asyncfc.c - asynchronous file update callbacks (platform independent part).
   Original range 0x401010-0x401177. Function names are ours; the original's are unknown. */

#include <debug.h>

#define NULL ((void *)0)
#define MAX_ASYNCHRONOUS_FILE_UPDATES 16

typedef void (*ASYNC_UPDATE_FUNCTION)(void *data);

typedef struct
{
	ASYNC_UPDATE_FUNCTION fn;
	void *data;
} ASYNC_UPDATE;

#define ERROR(msg) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg); }

static ASYNC_UPDATE asynchronous_file_updates[MAX_ASYNCHRONOUS_FILE_UPDATES];

// FUNCTION: 0x401010
void initialise_asynchronous_file_updates(void)
{
	int i;

	for (i = 0; i < MAX_ASYNCHRONOUS_FILE_UPDATES; i++)
	{
		asynchronous_file_updates[i].fn = NULL;
		asynchronous_file_updates[i].data = NULL;
	}
}

// FUNCTION: 0x401030
void add_asynchronous_file_update(ASYNC_UPDATE_FUNCTION fn, void *data)
{
	int i;

	for (i = 0; i < MAX_ASYNCHRONOUS_FILE_UPDATES; i++)
	{
		if (asynchronous_file_updates[i].fn == fn)
		{
#line 69 "\modules5\system\asyncfc.c"
			ERROR("Unable to add an asynchronous file update function - it already exists");
		}
	}
	i = 0;
	while (asynchronous_file_updates[i].fn != NULL)
	{
		i++;
		if (i >= MAX_ASYNCHRONOUS_FILE_UPDATES)
		{
#line 93
			ERROR("Unable to add asynchronous file update function");
			return;
		}
	}
	asynchronous_file_updates[i].fn = fn;
	asynchronous_file_updates[i].data = data;
}

// FUNCTION: 0x4010c0
void remove_asynchronous_file_update(ASYNC_UPDATE_FUNCTION fn)
{
	int i;
	int removed;

	removed = 0;
	for (i = 0; i < MAX_ASYNCHRONOUS_FILE_UPDATES; i++)
	{
		if (asynchronous_file_updates[i].fn == fn)
		{
			asynchronous_file_updates[i].fn = NULL;
			asynchronous_file_updates[i].data = NULL;
			removed++;
		}
	}
	if (removed < 1)
	{
#line 122
		ERROR("Unable to find asynchronous file update function to remove");
	}
	else if (removed > 1)
	{
#line 126
		ERROR("Removed more than one occurance of an asynchronous file update function");
	}
}

// FUNCTION: 0x401140
void call_asynchronous_file_updates(void)
{
	int i;

	for (i = 0; i < MAX_ASYNCHRONOUS_FILE_UPDATES; i++)
	{
		if (asynchronous_file_updates[i].fn != NULL)
			asynchronous_file_updates[i].fn(asynchronous_file_updates[i].data);
	}
}
