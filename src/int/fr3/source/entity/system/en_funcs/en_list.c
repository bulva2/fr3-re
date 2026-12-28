/* \fr3\source\entity\system\en_funcs\en_list.c: the lists that link entities to their parents. Each type has its own functions for
   each list (xx_list.c). Names from FR2. */

#include <msgresp.h>
#include <debug.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

typedef struct
{
	char *name;
} LIST_TYPE_DATA;

static int check_no_parent_on_insert_flag = 1;

LIST_TYPE_DATA list_type_database[NUM_LIST_TYPES] =
{
	{ "LIST_TYPE_INVALID" },
	{ "LIST_TYPE_ALL" },
	{ "LIST_TYPE_BONUS" },
	{ "LIST_TYPE_CAMERA_MOUNTING" },
	{ "LIST_TYPE_CAR" },
	{ "LIST_TYPE_DIRECTOR" },
	{ "LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT" },
	{ "LIST_TYPE_DIRECTOR_CAMERA" },
	{ "LIST_TYPE_DIRECTOR_CAMERA_ACTIVE" },
	{ "LIST_TYPE_DIRECTOR_CAMERA_HISTORY" },
	{ "LIST_TYPE_DIRECTOR_SUBJECT_HISTORY" },
	{ "LIST_TYPE_DRIVER" },
	{ "LIST_TYPE_FRAGMENT" },
	{ "LIST_TYPE_GAMEPLAY" },
	{ "LIST_TYPE_GHOST" },
	{ "LIST_TYPE_MOUNTING" },
	{ "LIST_TYPE_OBSTACLE" },
	{ "LIST_TYPE_OBSTACLE_GAMEPLAY" },
	{ "LIST_TYPE_SESSION" },
	{ "LIST_TYPE_SESSION_CAR" },
	{ "LIST_TYPE_SESSION_SOUND_EFFECT" },
	{ "LIST_TYPE_SESSION_TEAM" },
	{ "LIST_TYPE_TEAM" },
	{ "LIST_TYPE_TRACK" },
	{ "LIST_TYPE_TRIGS" },
	{ "LIST_TYPE_UPDATE" }
};

char *overload_invalid_list_type_message = "Overloaded entity function invoked with invalid list type";
char *debug_fatal_invalid_list_type_message =
	"Invalid list type (entity type = %s, index = %d, list type = %s, file = %s, line = %d)";

GET_LIST_ROOT_FUNCTION fn_get_entity_root_data[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
SET_LIST_ENTITY_FUNCTION fn_set_entity_child_succ[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
GET_LIST_ENTITY_FUNCTION fn_get_entity_first_child[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
SET_LIST_ENTITY_FUNCTION fn_set_entity_child_pred[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
GET_LIST_ENTITY_FUNCTION fn_get_entity_child_succ[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
GET_LIST_ENTITY_FUNCTION fn_get_entity_child_pred[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
GET_LIST_ENTITY_FUNCTION fn_get_entity_parent[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
GET_LIST_LINK_FUNCTION fn_get_entity_link_data[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
SET_LIST_ENTITY_FUNCTION fn_set_entity_first_child[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
SET_LIST_ENTITY_FUNCTION fn_set_entity_parent[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
char **list_type_names;

// FUNCTION: 0x4edb10
void initialise_list_type_names(void)
{
	int loop;

	list_type_names = safe_malloc_aligned_memory(get_game_memory_pool(0x2d), (NUM_LIST_TYPES + 1) * sizeof(char *), 0);

	for (loop = 0; loop < NUM_LIST_TYPES; loop++)
		list_type_names[loop] = list_type_database[loop].name;

	list_type_names[NUM_LIST_TYPES] = "NUM_LIST_TYPES";
}

// FUNCTION: 0x4edb60
void deinitialise_list_type_names(void)
{
	safe_free(get_game_memory_pool(0x2d), list_type_names);
}

// FUNCTION: 0x4edb80
void default_set_entity_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
{
#line 135 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
}

// FUNCTION: 0x4edba0
ENTITY *default_get_entity_first_child(ENTITY *en, LIST_TYPES type)
{
#line 144 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
	return 0;
}

// FUNCTION: 0x4edbc0
void default_set_entity_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
{
#line 155 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
}

// FUNCTION: 0x4edbe0
ENTITY *default_get_entity_parent(ENTITY *en, LIST_TYPES type)
{
#line 164 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
	return 0;
}

// FUNCTION: 0x4edc00
void default_set_entity_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
{
#line 175 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
}

// FUNCTION: 0x4edc20
ENTITY *default_get_entity_child_succ(ENTITY *en, LIST_TYPES type)
{
#line 184 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
	return 0;
}

// FUNCTION: 0x4edc40
void default_set_entity_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
{
#line 195 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
}

// FUNCTION: 0x4edc60
ENTITY *default_get_entity_child_pred(ENTITY *en, LIST_TYPES type)
{
#line 204 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
	return 0;
}

// FUNCTION: 0x4edc80
LIST_LINK *default_get_entity_link_data(ENTITY *en, LIST_TYPES type)
{
#line 215 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
	return 0;
}

// FUNCTION: 0x4edca0
LIST_ROOT *default_get_entity_root_data(ENTITY *en, LIST_TYPES type)
{
#line 226 "\fr3\source\entity\system\en_funcs\en_list.c"
	debug_fatal_invalid_list_type_function(en, type, __FILE__, __LINE__);
	return 0;
}

// FUNCTION: 0x4edcc0
void initialise_entity_list_default_functions(void)
{
	int i, j;

	for (i = 0; i < NUM_ENTITY_TYPES; i++)
		for (j = 0; j < NUM_LIST_TYPES; j++)
		{
			fn_set_entity_first_child[i][j] = default_set_entity_first_child;
			fn_get_entity_first_child[i][j] = default_get_entity_first_child;
			fn_set_entity_parent[i][j] = default_set_entity_parent;
			fn_get_entity_parent[i][j] = default_get_entity_parent;
			fn_set_entity_child_succ[i][j] = default_set_entity_child_succ;
			fn_get_entity_child_succ[i][j] = default_get_entity_child_succ;
			fn_set_entity_child_pred[i][j] = default_set_entity_child_pred;
			fn_get_entity_child_pred[i][j] = default_get_entity_child_pred;
			fn_get_entity_link_data[i][j] = default_get_entity_link_data;
			fn_get_entity_root_data[i][j] = default_get_entity_root_data;
		}
}

// FUNCTION: 0x4edd50
void insert_entity_into_parents_child_list(ENTITY *en, LIST_TYPES type, ENTITY *parent, ENTITY *pred)
{
	ENTITY *succ;

	if (pred)
		succ = fn_get_entity_child_succ[pred->type][type](pred, type);
	else
		succ = fn_get_entity_first_child[parent->type][type](parent, type);
	fn_set_entity_child_succ[en->type][type](en, type, succ);
	fn_set_entity_child_pred[en->type][type](en, type, pred);
	fn_set_entity_parent[en->type][type](en, type, parent);
	if (succ)
		fn_set_entity_child_pred[succ->type][type](succ, type, en);
	if (pred)
		fn_set_entity_child_succ[pred->type][type](pred, type, en);
	else
		fn_set_entity_first_child[parent->type][type](parent, type, en);
	notify_entity(MESSAGE_TYPE_LINK_CHILD, parent, en, type);
	notify_entity(MESSAGE_TYPE_LINK_PARENT, en, parent, type);
	fn_get_entity_root_data[parent->type][type](parent, type)->list_size++;
}

// FUNCTION: 0x4edf10
void delete_entity_from_parents_child_list(ENTITY *en, LIST_TYPES type)
{
	ENTITY *parent = fn_get_entity_parent[en->type][type](en, type);
	ENTITY *succ;
	ENTITY *pred;

	if (!parent)
		return;
	notify_entity(MESSAGE_TYPE_UNLINK_CHILD, parent, en, type);
	notify_entity(MESSAGE_TYPE_UNLINK_PARENT, en, parent, type);
	succ = fn_get_entity_child_succ[en->type][type](en, type);
	pred = fn_get_entity_child_pred[en->type][type](en, type);
	if (pred)
		fn_set_entity_child_succ[pred->type][type](pred, type, succ);
	else
		fn_set_entity_first_child[parent->type][type](parent, type, succ);
	if (succ)
		fn_set_entity_child_pred[succ->type][type](succ, type, pred);
	fn_set_entity_parent[en->type][type](en, type, 0);
	fn_set_entity_child_succ[en->type][type](en, type, 0);
	fn_set_entity_child_pred[en->type][type](en, type, 0);
	fn_get_entity_root_data[parent->type][type](parent, type)->list_size--;
}

// FUNCTION: 0x4ee100
void unlink_entity_children(ENTITY *en, LIST_TYPES list)
{
	ENTITY *child;

	while ((child = fn_get_entity_first_child[en->type][list](en, list)) != 0)
		delete_entity_from_parents_child_list(child, list);
}

// FUNCTION: 0x4ee140
ENTITY *get_entity_child_succ_circular(ENTITY *en, LIST_TYPES type)
{
	ENTITY *succ = fn_get_entity_child_succ[en->type][type](en, type);

	if (!succ)
	{
		ENTITY *parent = fn_get_entity_parent[en->type][type](en, type);

		succ = fn_get_entity_first_child[parent->type][type](parent, type);
	}
	return succ;
}

// FUNCTION: 0x4ee1c0
ENTITY *get_entity_child_pred_circular(ENTITY *en, LIST_TYPES type)
{
	ENTITY *pred = fn_get_entity_child_pred[en->type][type](en, type);

	if (!pred)
	{
		ENTITY *parent = fn_get_entity_parent[en->type][type](en, type);
		ENTITY *succ;

		pred = fn_get_entity_first_child[parent->type][type](parent, type);

		while ((succ = fn_get_entity_child_succ[pred->type][type](pred, type)) != 0)
			pred = succ;
	}
	return pred;
}

// FUNCTION: 0x4ee260
int count_entity_list_size(ENTITY *parent, LIST_TYPES type)
{
	int count = 0;
	ENTITY *child = fn_get_entity_first_child[parent->type][type](parent, type);

	while (child)
	{
		count++;
		child = fn_get_entity_child_succ[child->type][type](child, type);
	}

	return count;
}

// FUNCTION: 0x4ee2c0
int get_entity_list_size(ENTITY *en, LIST_TYPES type)
{
	return fn_get_entity_root_data[en->type][type](en, type)->list_size;
}

// FUNCTION: 0x4ee2f0
ENTITY *get_entity_last_child(ENTITY *parent, LIST_TYPES type)
{
	ENTITY *child = fn_get_entity_first_child[parent->type][type](parent, type);

	while (child && fn_get_entity_child_succ[child->type][type](child, type))
		child = fn_get_entity_child_succ[child->type][type](child, type);

	return child;
}

// FUNCTION: 0x4ee360
void debug_fatal_invalid_list_type_function(ENTITY *en, LIST_TYPES list_type, char *file, int line)
{
#line 644 "\fr3\source\entity\system\en_funcs\en_list.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf(debug_fatal_invalid_list_type_message, entity_type_database[en->type].name, en - entities,
		list_type_database[list_type].name, file, line);
}

// FUNCTION: 0x4ee3c0
void set_entity_list_no_parent_on_insert_flag(int flag)
{
	check_no_parent_on_insert_flag = flag;
}

// FUNCTION: 0x4ee3d0
int get_entity_list_no_parent_on_insert_flag(void)
{
	return check_no_parent_on_insert_flag;
}
