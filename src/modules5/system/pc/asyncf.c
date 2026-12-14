/* \modules5\system\pc\asyncf.c - asynchronous file loading (PC). Original range 0x408920-0x408eb6.
   Names from FR2's PS2 asyncf.c where it has them (add_asynchronous_file_load, update_asynchronous_file_system,
   remove_queued_asynchronous_file, begin_file_loading, ...); the PC adds a memory pool, memory-file loading and
   a few functions of ours. On the PC the "asynchronous" load is a plain read once the file reaches the queue head. */

#include <string.h>
#include "../memalloc.h"
#include "../mfile.h"
#include <debug.h>

#define MAX_ASYNCHRONOUS_FILES 32
#define ASYNCHRONOUS_FILE_DELAY 0

typedef struct ASYNC_FILE
{
	char filename[256];
	MEMORY_POOL pool;
	int in_use;
	int started;
	int finished;
	int cancelled;
	int counter;
	void *data;
	int memory_file;
	MEMORY_FILE mfile;
	struct ASYNC_FILE *succ;
	struct ASYNC_FILE *pred;
} async_file;

extern void safe_strcpy(char *dst, int size, const char *src);
extern void *safe_malloc_aligned_memory(MEMORY_POOL pool, int size, int alignment);
extern int file_size(const char *filename);
extern void *safe_fopen(const char *filename, const char *mode);
extern int safe_fread(void *data, int element_size, int number_of_elements, void *fp);
extern int safe_fclose(void *fp);
extern int safe_mopen_function(MEMORY_POOL pool, const char *filename, MEMORY_FILE *mfp, int compressed, int alignment);
extern int get_movie_streaming_in_progress(void);
extern void initialise_asynchronous_file_updates(void);
extern void call_asynchronous_file_updates(void);

static void remove_queued_asynchronous_file(async_file *file);
static void begin_file_loading(async_file *file);
static void abort_file_loading(async_file *file);

static async_file queued_files_array[MAX_ASYNCHRONOUS_FILES];
static async_file *queued_files_tail;
static async_file *queued_files_head;
static int queued_files_activity;
static int asynchronous_file_mode = 0;

// FUNCTION: 0x408920
void initialise_asynchronous_file_system(void)
{
	memset(queued_files_array, 0, sizeof(queued_files_array));
	queued_files_head = NULL;
	queued_files_tail = NULL;
	queued_files_activity = 0;
	initialise_asynchronous_file_updates();
}

// FUNCTION: 0x408950
void set_asynchronous_file_mode(int mode)
{
	asynchronous_file_mode = mode;
}

// FUNCTION: 0x408960
async_file *add_asynchronous_file_load(MEMORY_POOL pool, const char *filename, int memory_file, void *location)
{
	int file_index;
	int count;
	async_file *file;

	file_index = -1;
	for (count = 0; count < MAX_ASYNCHRONOUS_FILES; count++)
	{
		if (queued_files_array[count].in_use && !queued_files_array[count].cancelled &&
			!stricmp(queued_files_array[count].filename, filename))
		{
#line 149 "\modules5\system\pc\asyncf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Trying to asynchronously load the same file more than once!\n\nFilename: %s\n\n", filename);
		}
	}
	for (count = 0; count < MAX_ASYNCHRONOUS_FILES; count++)
	{
		if (!queued_files_array[count].in_use)
		{
			file_index = count;
			break;
		}
	}
	if (file_index == -1)
	{
#line 171 "\modules5\system\pc\asyncf.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to have more than %d asynchronous files loading at once", MAX_ASYNCHRONOUS_FILES);
	}
	file = &queued_files_array[file_index];
	file->in_use = 1;
	file->started = 0;
	file->finished = 0;
	file->cancelled = 0;
	file->pool = pool;
	file->memory_file = memory_file;
	file->data = location;
	file->counter = 0;
	safe_strcpy(file->filename, sizeof(file->filename), filename);
	file->succ = NULL;
	file->pred = queued_files_tail;
	if (queued_files_tail)
	{
		queued_files_tail->succ = file;
		queued_files_tail = file;
	}
	else
	{
		queued_files_head = file;
		queued_files_tail = file;
	}
	if (file == queued_files_head)
		begin_file_loading(file);
	queued_files_activity = 1;
	return file;
}

// FUNCTION: 0x408af0
int all_asynchronous_file_loading_finished(void)
{
	if (queued_files_head)
		return 0;
	queued_files_activity = 0;
	return 1;
}

// FUNCTION: 0x408b10
int is_asynchronous_file_load_finished(void *void_file)
{
	async_file *file = void_file;

	if (file->started && file->finished)
	{
		remove_queued_asynchronous_file(file);
		return 1;
	}
	return 0;
}

// FUNCTION: 0x408b30
void *get_asynchronous_file_data(async_file *file)
{
	if (file->started && file->finished)
	{
		if (file->memory_file)
			return (void *)file->mfile.file_start;
		return file->data;
	}
	return NULL;
}

// FUNCTION: 0x408b60
void cancel_asynchronous_file_load(void *void_file)
{
	async_file *file = void_file;

	if (file->started)
	{
		if (!file->finished)
			abort_file_loading(file);
		file->cancelled = 1;
	}
	else
	{
		file->finished = 1;
		file->started = 1;
		file->cancelled = 1;
		remove_queued_asynchronous_file(file);
	}
	queued_files_activity = 1;
}

// FUNCTION: 0x408bd0
void update_asynchronous_file_system(int allow_new_file_load)
{
	int size;
	void *fp;

	if (queued_files_head)
	{
		async_file *file = queued_files_head;

		if (file->started)
		{
			if (!file->finished)
			{
				file->counter++;
				if (file->counter >= (file->cancelled ? 0 : ASYNCHRONOUS_FILE_DELAY))
				{
					file->finished = 1;
					if (!file->cancelled)
					{
						if (file->memory_file)
							safe_mopen_function(file->pool, file->filename, &file->mfile, 0, 0);
						else
						{
							size = file_size(file->filename);
							fp = safe_fopen(file->filename, "rb");
							if (!file->data)
								file->data = safe_malloc_aligned_memory(file->pool, size, 0);
							safe_fread(file->data, 1, size, fp);
							safe_fclose(fp);
						}
					}
				}
			}
			if (file->finished)
			{
				if (!file->cancelled)
				{
					if (file->succ)
						file->succ->pred = file->pred;
					if (file->pred)
						file->pred->succ = file->succ;
					queued_files_head = file->succ;
					if (file == queued_files_tail)
						queued_files_tail = file->pred;
					file->succ = NULL;
					file->pred = NULL;
				}
				else
				{
					file->in_use = 0;
					remove_queued_asynchronous_file(file);
				}
			}
		}
		else
		{
			if (allow_new_file_load)
				begin_file_loading(file);
		}
	}
	call_asynchronous_file_updates();
}

// FUNCTION: 0x408d80
static void remove_queued_asynchronous_file(async_file *file)
{
	file->in_use = 0;
	file->started = 0;
	file->finished = 0;
	file->cancelled = 0;
	file->counter = 0;
	file->data = NULL;
	if (file->succ)
		file->succ->pred = file->pred;
	if (file->pred)
		file->pred->succ = file->succ;
	if (file == queued_files_head)
		queued_files_head = file->succ;
	if (file == queued_files_tail)
		queued_files_tail = file->pred;
	file->succ = NULL;
	file->pred = NULL;
}

// FUNCTION: 0x408e40
static void begin_file_loading(async_file *file)
{
	if (get_movie_streaming_in_progress())
	{
#line 521 "\modules5\system\pc\asyncf.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Open Error (%s) - Movie Streaming Currently In Progress", file->filename);
	}
	file->started = 1;
	file->counter = 0;
}

// FUNCTION: 0x408e90
static void abort_file_loading(async_file *file)
{
	file->cancelled = 1;
	file->counter = 0;
}

// FUNCTION: 0x408eb0
int asynchronous_file_system_idle(void)
{
	return 1;
}
