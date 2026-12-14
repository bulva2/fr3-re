/* Object 552 (0x523980-0x523d28), between db_track.c and db_tun.c: a list of up to 20 body models (name,
   object filename, loaded 3d object) that is loaded, attached to the body database and unloaded as a set.
   No __FILE__ reference; file and all names ours. */

#include <string.h>
#include <stdlib.h>

#define MAX_BODY_MODELS 20
#define BODY_MODEL_NAME_LENGTH 32
#define BODY_MODEL_FILENAME_LENGTH 64
#define BODY_MODEL_MEMORY_POOL 6

enum
{
	BODY_MODEL_LIST_EMPTY = 1,
	BODY_MODEL_LIST_CHANGED,
	BODY_MODEL_LIST_LOADED
};

typedef struct
{
	char name[BODY_MODEL_NAME_LENGTH];
	char filename[BODY_MODEL_FILENAME_LENGTH];
	int object;
} BODY_MODEL;

typedef struct
{
	BODY_MODEL models[MAX_BODY_MODELS];
	int number_of_models;
	int state;
} BODY_MODEL_LIST;

extern char *safe_strcpy(char *dst, int size, const char *src);
extern void *get_game_memory_pool(int pool);
extern int func_438740(void *pool, char *filename);
extern void func_43aaa0(void *pool, int object, int flags);
extern int func_43d500(int object, char *name);
extern char *get_database_body_data_from_database_name(char *name);
extern void set_body_database_dimensions(char *body, int data);

int get_number_of_body_models(BODY_MODEL_LIST *list);
void set_number_of_body_models(BODY_MODEL_LIST *list, int number);
void set_body_model_list_state(BODY_MODEL_LIST *list, int state);
char *get_body_model_filename(BODY_MODEL_LIST *list, int index);
void set_body_model_filename(BODY_MODEL_LIST *list, int index, char *filename);
void set_body_model_name(BODY_MODEL_LIST *list, int index, char *name);
void sort_body_models(BODY_MODEL_LIST *list);
void attach_body_models(BODY_MODEL_LIST *list);

// FUNCTION: 0x523980
int find_body_model(BODY_MODEL_LIST *list, char *filename)
{
	int number;
	int i;
	int found;

	number = get_number_of_body_models(list);
	found = -1;
	for (i = 0; i < number; i++)
	{
		if (!strcmp(get_body_model_filename(list, i), filename))
		{
			found = i;
			break;
		}
	}
	return found;
}

// FUNCTION: 0x5239e0
void add_body_model(BODY_MODEL_LIST *list, char *filename, char *name)
{
	int number;

	if (find_body_model(list, filename) != -1)
		return;
	number = get_number_of_body_models(list);
	set_body_model_filename(list, number, filename);
	set_body_model_name(list, number, name);
	set_number_of_body_models(list, number + 1);
	set_body_model_list_state(list, BODY_MODEL_LIST_CHANGED);
}

// FUNCTION: 0x523a40
void remove_body_model(BODY_MODEL_LIST *list, char *filename)
{
	int index = find_body_model(list, filename);

	if (index > -1)
	{
		set_body_model_filename(list, index, "");
		sort_body_models(list);
	}
}

// FUNCTION: 0x523a70
int count_body_models(BODY_MODEL_LIST *list)
{
	int number;
	int i;

	number = 0;
	for (i = 0; i < MAX_BODY_MODELS; i++)
	{
		if (strlen(list->models[i].filename) > 0)
			number++;
	}
	set_number_of_body_models(list, number);
	return number;
}

// FUNCTION: 0x523ac0
int compare_body_models(const void *a, const void *b)
{
	return strcmp(a, b);
}

// FUNCTION: 0x523ad0
void sort_body_models(BODY_MODEL_LIST *list)
{
	qsort(list, count_body_models(list), sizeof(BODY_MODEL), compare_body_models);
}

// FUNCTION: 0x523b00
char *get_body_model_filename(BODY_MODEL_LIST *list, int index)
{
	return list->models[index].filename;
}

// FUNCTION: 0x523b20
char *get_body_model_name(BODY_MODEL_LIST *list, int index)
{
	return list->models[index].name;
}

// FUNCTION: 0x523b40
int get_body_model_object(BODY_MODEL_LIST *list, int index)
{
	return list->models[index].object;
}

// FUNCTION: 0x523b60
void set_body_model_filename(BODY_MODEL_LIST *list, int index, char *filename)
{
	safe_strcpy(list->models[index].filename, BODY_MODEL_FILENAME_LENGTH, filename);
}

// FUNCTION: 0x523b90
void set_body_model_name(BODY_MODEL_LIST *list, int index, char *name)
{
	safe_strcpy(list->models[index].name, BODY_MODEL_NAME_LENGTH, name);
}

// FUNCTION: 0x523bc0
void set_body_model_object(BODY_MODEL_LIST *list, int index, int object)
{
	list->models[index].object = object;
}

// FUNCTION: 0x523be0
void clear_body_model_list(BODY_MODEL_LIST *list)
{
	memset(list, 0, sizeof(BODY_MODEL_LIST));
	list->state = BODY_MODEL_LIST_EMPTY;
}

// FUNCTION: 0x523c00
void load_body_models(BODY_MODEL_LIST *list)
{
	int number;
	int i;

	number = get_number_of_body_models(list);
	sort_body_models(list);
	for (i = 0; i < number; i++)
		set_body_model_object(list, i, func_438740(get_game_memory_pool(BODY_MODEL_MEMORY_POOL), get_body_model_filename(list, i)));
	set_body_model_list_state(list, BODY_MODEL_LIST_LOADED);
	attach_body_models(list);
}

// FUNCTION: 0x523c60
void unload_body_models(BODY_MODEL_LIST *list)
{
	int i;

	for (i = get_number_of_body_models(list) - 1; i >= 0; i--)
		func_43aaa0(get_game_memory_pool(BODY_MODEL_MEMORY_POOL), get_body_model_object(list, i), 0);
	clear_body_model_list(list);
}

// FUNCTION: 0x523ca0
int get_number_of_body_models(BODY_MODEL_LIST *list)
{
	return list->number_of_models;
}

// FUNCTION: 0x523cb0
void set_number_of_body_models(BODY_MODEL_LIST *list, int number)
{
	list->number_of_models = number;
}

// FUNCTION: 0x523cc0
void set_body_model_list_state(BODY_MODEL_LIST *list, int state)
{
	list->state = state;
}

// FUNCTION: 0x523cd0
void attach_body_models(BODY_MODEL_LIST *list)
{
	int number;
	int i;

	number = get_number_of_body_models(list);
	for (i = 0; i < number; i++)
	{
		char *name = get_body_model_name(list, i);
		char *body = get_database_body_data_from_database_name(name);

		*(int *)(body + 0x70) = get_body_model_object(list, i);
		set_body_database_dimensions(body, func_43d500(*(int *)(body + 0x70), name));
	}
}
